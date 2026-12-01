// Standalone dependency-free Windows scan frontend. The original scientific
// viewer and its read-only database loader are not modified by scanner writes.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <commdlg.h>
#include <commctrl.h>
#include <shellapi.h>

#include "scanner_storage.hpp"
#include "viewer_settings.hpp"
#include "sqlite_windows.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cmath>
#include <filesystem>
#include <limits>
#include <string_view>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace
{
constexpr int idX=2001,idY=2002,idWidth=2003,idHeight=2004,idPath=2005,
    idBrowse=2006,idStart=2007,idStop=2008,idOpen=2009,idView=2010,
    idPreset=2011,idEcoView=2012,idBundled=2013,idSave=2014,idHelp=2015,idResume=2016,
    idReport=2017,idReportFull=2018,idManual=2019,idAudit=2020,idCensus=2021,
    idVerticalBranch=2022,idVerticalTrueK=2023,
    idRootExact=2024,idRootPottus=2025;
constexpr UINT progressMessage=WM_APP+20,doneMessage=WM_APP+21,reportMessage=WM_APP+22;
const COLORREF background=RGB(15,22,34),foreground=RGB(226,234,247);
const COLORREF editSurface=RGB(31,42,59);

std::wstring toWide(const std::string& utf8)
{
    if(utf8.empty()) return {};
    const int length=MultiByteToWideChar(CP_UTF8,0,utf8.c_str(),-1,nullptr,0);
    if(!length) return L"The scan failed; see console diagnostics.";
    std::wstring result(static_cast<std::size_t>(length),L'\0');
    MultiByteToWideChar(CP_UTF8,0,utf8.c_str(),-1,result.data(),length);
    result.pop_back();
    return result;
}

std::filesystem::path programDirectory()
{
    std::vector<wchar_t> path(32768);
    const DWORD length=GetModuleFileNameW(nullptr,path.data(),static_cast<DWORD>(path.size()));
    if(length==0 || length>=path.size()) throw std::runtime_error("Unable to locate application directory");
    return std::filesystem::path(std::wstring(path.data(),length)).parent_path();
}

std::uint64_t readInteger(HWND field,const char* name)
{
    wchar_t content[128]{};
    GetWindowTextW(field,content,128);
    const std::wstring s(content);
    if(s.empty() || s.find_first_not_of(L"0123456789")!=std::wstring::npos)
        throw std::invalid_argument(std::string(name)+" must contain a positive decimal integer");
    std::size_t parsed=0;
    const auto result=std::stoull(s,&parsed,10);
    if(parsed!=s.size() || result==0) throw std::invalid_argument(std::string(name)+" must be positive");
    return result;
}

std::wstring textOf(HWND field)
{
    const int count=GetWindowTextLengthW(field);
    std::wstring value(static_cast<std::size_t>(count)+1,L'\0');
    GetWindowTextW(field,value.data(),count+1);
    value.resize(static_cast<std::size_t>(count));
    return value;
}

class ScanWindow
{
public:
    int run(HINSTANCE instance)
    {
        InitCommonControls();
        WNDCLASSEXW klass{};
        klass.cbSize=sizeof(klass);
        klass.lpfnWndProc=&ScanWindow::procedure;
        klass.hInstance=instance;
        klass.hCursor=LoadCursorW(nullptr,IDC_ARROW);
        klass.hIcon=LoadIconW(nullptr,IDI_APPLICATION);
        klass.lpszClassName=L"Sum3ScientificScannerWindow";
        if(!RegisterClassExW(&klass)) throw std::runtime_error("Could not register scanner window");
        RECT available{};
        if(!SystemParametersInfoW(SPI_GETWORKAREA,0,&available,0))
            available={0,0,1080,850};
        const int formW=std::min(1060,std::max(870,static_cast<int>(available.right-available.left)-40));
        const int formH=std::min(830,std::max(540,static_cast<int>(available.bottom-available.top)-38));
        window=CreateWindowExW(0,klass.lpszClassName,
            L"SumOf3Cubes | Scan Laboratory",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN|WS_VSCROLL,
            CW_USEDEFAULT,CW_USEDEFAULT,formW,formH,nullptr,nullptr,instance,this);
        if(!window) throw std::runtime_error("Could not create scanner window");
        createMenu();
        ShowWindow(window,SW_SHOW);
        UpdateWindow(window);
        MSG msg{};
        while(GetMessageW(&msg,nullptr,0,0)>0)
        {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if(worker.joinable())
        {
            cancellation.store(true);
            worker.join();
        }
        if(reportWorker.joinable())reportWorker.join();
        if(font) DeleteObject(font);
        if(headerFont) DeleteObject(headerFont);
        if(backgroundBrush) DeleteObject(backgroundBrush);
        if(editBrush) DeleteObject(editBrush);
        return static_cast<int>(msg.wParam);
    }

private:
    HWND window=nullptr,fieldX=nullptr,fieldY=nullptr,fieldWidth=nullptr,
         fieldHeight=nullptr,fieldPath=nullptr,progress=nullptr,labelTop=nullptr,
         labelSub=nullptr,labelXY=nullptr,labelInfo=nullptr,labelStatus=nullptr,
         labelCount=nullptr,buttonStart=nullptr,buttonStop=nullptr,
         buttonBrowse=nullptr,buttonOpen=nullptr,buttonView=nullptr,
         buttonEco=nullptr,buttonPreset=nullptr,buttonBundled=nullptr,buttonSave=nullptr,buttonResume=nullptr;
    HWND groupInput=nullptr,groupOutput=nullptr;
    HWND labelX=nullptr,labelY=nullptr,labelWidth=nullptr,labelHeight=nullptr,labelPath=nullptr,labelMethod=nullptr,labelFooter=nullptr;
    HFONT font=nullptr,headerFont=nullptr;
    HBRUSH backgroundBrush=nullptr,editBrush=nullptr;
    std::thread worker, reportWorker;
    std::atomic_bool cancellation{false},active{false},reportActive{false};
    std::wstring reportOutput;
    bool reportIsAudit=false;
    bool reportIsCensus=false;
    DWORD reportExitCode=1;
    bool closeAfterReport=false;
    std::atomic<std::uint32_t> completedRows{0};
    std::atomic<std::uint64_t> produced{0},considered{0};
    std::uint32_t totalRows=1000;
    sum3::scan::Stats lastStats{};
    std::wstring lastDatabase;
    std::uint64_t lastRowCount=0;
    bool showBranchSeparated=true; // User-requested default; actual K remains available.
    sum3::scan::RootMethod selectedRootMethod=sum3::scan::RootMethod::ExactGmpCeiling;
    std::string lastError;
    bool closeWhenFinished=false;
    bool initializing=true, updatingSuggestedPath=false, customizedPath=false;
    int scrollY=0;
    static constexpr int mapCols=32, mapRows=9;
    std::array<unsigned char,mapCols*mapRows> previewCounts{};
    bool previewValid=false;
    std::chrono::steady_clock::time_point scanStarted{};

    HWND control(const wchar_t* type,const wchar_t* caption,DWORD styles,int id=0,DWORD ex=0)
    {
        HWND child=CreateWindowExW(ex,type,caption,WS_CHILD|WS_VISIBLE|styles,
            0,0,100,28,window,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
            GetModuleHandleW(nullptr),nullptr);
        if(!child)throw std::runtime_error("Could not create UI control");
        SendMessageW(child,WM_SETFONT,reinterpret_cast<WPARAM>(font),TRUE);
        return child;
    }
    HWND label(const wchar_t* caption)
    {
        return control(L"STATIC",caption,SS_LEFT|SS_NOPREFIX);
    }
    HWND edit(const wchar_t* content,int id)
    {
        return control(L"EDIT",content,WS_TABSTOP|ES_AUTOHSCROLL,id,WS_EX_CLIENTEDGE);
    }
    HWND button(const wchar_t* caption,int id)
    {
        return control(L"BUTTON",caption,BS_PUSHBUTTON|WS_TABSTOP,id);
    }
    void move(HWND c,int x,int y,int width,int height)
    {
        // Keep all controls in native Windows UI; the entire form can scroll
        // on smaller displays, without clipping the bottom actions.
        if(c) MoveWindow(c,x,y-scrollY,std::max(8,width),height,TRUE);
    }
    void setScroll(int desired)
    {
        RECT bounds{};GetClientRect(window,&bounds);
        const int viewport=std::max(1,static_cast<int>(bounds.bottom-bounds.top));
        const int bottom=780;
        scrollY=std::clamp(desired,0,std::max(0,bottom-viewport));
        SCROLLINFO scroll{};
        scroll.cbSize=sizeof(scroll);
        scroll.fMask=SIF_RANGE|SIF_PAGE|SIF_POS;
        scroll.nMin=0;scroll.nMax=bottom-1;
        scroll.nPage=static_cast<UINT>(viewport);
        scroll.nPos=scrollY;
        SetScrollInfo(window,SB_VERT,&scroll,TRUE);
        layout();
        InvalidateRect(window,nullptr,TRUE);
    }

    void createMenu()
    {
        const HMENU top=CreateMenu();
        const auto attach=[&](const wchar_t* title)
        {
            const HMENU menu=CreatePopupMenu();
            AppendMenuW(top,MF_POPUP,reinterpret_cast<UINT_PTR>(menu),title);
            return menu;
        };
        const HMENU file=attach(L"&File / Data");
        AppendMenuW(file,MF_STRING,idOpen,L"&Open existing database...");
        AppendMenuW(file,MF_STRING,idBundled,L"&Open included example");
        AppendMenuW(file,MF_STRING,idSave,L"&Save selected dataset as copy...");
        AppendMenuW(file,MF_STRING,idAudit,L"&Verify dataset (exact arithmetic, read-only)...");
        AppendMenuW(file,MF_STRING,idCensus,L"Export &complete slice statistics (CSV, low RAM)...");
        AppendMenuW(file,MF_SEPARATOR,0,nullptr);
        AppendMenuW(file,MF_STRING,idReport,L"Export lightweight scientific report (HTML)...");
        AppendMenuW(file,MF_STRING,idReportFull,L"Export full scientific report (high RAM)...");
        const HMENU scan=attach(L"&Scan");
        AppendMenuW(scan,MF_STRING,idStart,L"&Start 2-million-branch scan");
        AppendMenuW(scan,MF_STRING,idStop,L"&Cancel scan");
        AppendMenuW(scan,MF_STRING,idResume,L"&Resume selected interrupted scan...");
        AppendMenuW(scan,MF_STRING,idPreset,L"&Reset example coordinates");
        AppendMenuW(scan,MF_SEPARATOR,0,nullptr);
        AppendMenuW(scan,MF_STRING|MF_CHECKED,idRootExact,L"Z method: exact GMP ceiling root (default)");
        AppendMenuW(scan,MF_STRING,idRootPottus,L"Z method: Legacy Original (Pottus C++ loop, GMP seed)");
        const HMENU view=attach(L"&Visualize");
        AppendMenuW(view,MF_STRING,idEcoView,L"&Lightweight preview (recommended)");
        AppendMenuW(view,MF_STRING,idView,L"&Entire dataset (high memory)");
        AppendMenuW(view,MF_SEPARATOR,0,nullptr);
        AppendMenuW(view,MF_STRING|MF_CHECKED,idVerticalBranch,
                    L"Vertical: branch-separated sign(X)*|K| (NOT true K)");
        AppendMenuW(view,MF_STRING,idVerticalTrueK,
                    L"Vertical: actual signed K (both Pottus branches >= 0)");
        const HMENU help=attach(L"&Help");
        AppendMenuW(help,MF_STRING,idManual,L"&Open illustrated user manual (PDF)...");
        AppendMenuW(help,MF_STRING,idHelp,L"&Scanning and rounding methods...");
        if(!SetMenu(window,top))
        {
            DestroyMenu(top);
            throw std::runtime_error("Could not install Scan Laboratory menu");
        }
        DrawMenuBar(window);
    }

    std::filesystem::path includedDatabase() const
    {
        const auto exeFolder=programDirectory();
        for(const auto& candidate:{exeFolder/L"data"/L"examine.db",
             exeFolder.parent_path().parent_path()/L"data"/L"examine.db"})
        {
            if(std::filesystem::exists(candidate))return candidate;
        }
        return {};
    }

    // Read-only source validation before enabling View / Save. An empty or
    // incompatible SQLite file must not replace the last valid selection.
    std::uint64_t rowCountFor(const std::filesystem::path& path)
    {
        sqlite3* db=nullptr;
        const auto utf8=path.u8string();
        if(sqlite3_open_v2(reinterpret_cast<const char*>(utf8.c_str()),
             &db,SQLITE_OPEN_READONLY,nullptr)!=SQLITE_OK)
        {
            if(db)sqlite3_close(db);
            throw std::runtime_error("Cannot open the selected SQLite database read-only");
        }
        sqlite3_stmt* statement=nullptr;
        if(sqlite3_prepare_v2(db,"SELECT COUNT(*) FROM scannedrange",-1,
             &statement,nullptr)!=SQLITE_OK)
        {
            const std::string message=std::string("Missing scannedrange table: ")+sqlite3_errmsg(db);
            sqlite3_close(db);
            throw std::runtime_error(message);
        }
        std::uint64_t n=0;
        if(sqlite3_step(statement)==SQLITE_ROW)
        {
            const auto* value=sqlite3_column_text(statement,0);
            if(value)n=std::stoull(reinterpret_cast<const char*>(value));
        }
        else
        {
            sqlite3_finalize(statement);
            sqlite3_close(db);
            throw std::runtime_error("Cannot count selected dataset rows");
        }
        sqlite3_finalize(statement);
        sqlite3_close(db);
        return n;
    }

    void loadDatabase(const std::filesystem::path& path)
    {
        if(active)return;
        try
        {
            const auto count=rowCountFor(path);
            lastDatabase=path.wstring();
            lastRowCount=count;
            EnableWindow(buttonView,count!=0);
            EnableWindow(buttonEco,count!=0);
            EnableWindow(buttonSave,TRUE);
            const auto saved=sum3::scan::readCheckpoint(path);
            const bool canResume=saved && saved->status!="completed" &&
                saved->stats.finishedX < saved->options.xSteps;
            EnableWindow(buttonResume,canResume);
            std::wstring note=L"SELECTED: "+path.filename().wstring()+L"  /  "+
                std::to_wstring(count)+L" records";
            if(saved)
            {
                note+=L"  /  "+toWide(saved->status)+L"  Start X="+
                    std::to_wstring(saved->options.startX)+L", Y="+
                    std::to_wstring(saved->options.startY)+L"  /  X steps="+
                    std::to_wstring(saved->options.xSteps)+L", Y steps="+
                    std::to_wstring(saved->options.ySteps)+L"  /  X rows finished="+
                    std::to_wstring(saved->stats.finishedX);
                if(canResume) note+=L"  /  RESUME AVAILABLE";
            }
            else note+=L"  /  legacy dataset (view only)";
            SetWindowTextW(labelStatus,note.c_str());
        }
        catch(const std::exception& e){showError(e.what());}
    }

    void loadIncluded()
    {
        const auto path=includedDatabase();
        if(path.empty())
        {
            MessageBoxW(window,L"Bundled examine.db was not found.",
                L"Example dataset missing",MB_OK|MB_ICONWARNING);
            return;
        }
        loadDatabase(path);
    }

    void saveCopy()
    {
        if(active || lastDatabase.empty())return;
        wchar_t filename[32768]{};
        OPENFILENAMEW dialog{};
        dialog.lStructSize=sizeof(dialog);
        dialog.hwndOwner=window;
        dialog.lpstrFilter=L"SQLite database (*.db)\0*.db\0All files (*.*)\0*.*\0";
        dialog.lpstrFile=filename;
        dialog.nMaxFile=32768;
        dialog.lpstrDefExt=L"db";
        dialog.Flags=OFN_EXPLORER|OFN_PATHMUSTEXIST|OFN_OVERWRITEPROMPT;
        if(!GetSaveFileNameW(&dialog))return;
        try
        {
            SetWindowTextW(labelStatus,L"Saving consistent SQLite snapshot. Source is read-only...");
            UpdateWindow(window);
            sum3::scan::saveDatabaseCopy(std::filesystem::path(lastDatabase),
                std::filesystem::path(filename));
            SetWindowTextW(labelStatus,L"COPY SAVED. Original database was not modified.");
        }
        catch(const std::exception& e){showError(e.what());}
    }

    void showManual()
    {
        // The PDF ships at the project root, two levels above build-win32/Release.
        // A second location supports redistributing the executable with its manual.
        const auto folder=programDirectory();
        const auto rootManual=folder.parent_path().parent_path()/L"USER_MANUAL.pdf";
        const auto portableManual=folder/L"USER_MANUAL.pdf";
        const auto& manual=std::filesystem::exists(rootManual)?rootManual:portableManual;
        if(!std::filesystem::exists(manual))
        {
            MessageBoxW(window,L"USER_MANUAL.pdf was not found. Keep the PDF in the project root.",
                L"Manual missing",MB_OK|MB_ICONINFORMATION);
            return;
        }
        const auto result=reinterpret_cast<INT_PTR>(ShellExecuteW(window,L"open",
            manual.c_str(),nullptr,nullptr,SW_SHOWNORMAL));
        if(result<=32)
            MessageBoxW(window,L"Windows could not open the PDF. Open USER_MANUAL.pdf manually.",
                L"PDF viewer unavailable",MB_OK|MB_ICONWARNING);
    }

    void showMethod()
    {
        MessageBoxW(window,
          L"SCAN: enter positive |X| and |Y| start values, plus X/Y steps.\n"
          L"1,000 x 1,000 generates 2,000,000 signed branch checks.\n\n"
          L"RATIO: -cuberoot(2) < X/Y < -1 (both strict).\n"
          L"Checked as |X| > |Y| and |X|^3 < 2*|Y|^3 exactly.\n\n"
          L"STEP 1: Z = Pottus CalculateZTest: integer ceiling cbrt(-(X^3+Y^3)).\n"
          L"STEP 2: K = X^3 + Y^3 + Z^3 (exact GMP integers).\n"
          L"Each branch uses the SAME Y=startY+j; no Y-1 offset.\n\n"
          L"Each completed X row and its checkpoint commit atomically.\n"
          L"On cancellation, restart or power loss, Resume a current GMP DB.\n"
          L"Older databases remain viewable, but are not safe to resume.\n"
          L"PREVIEW displays up to about 150,000 sampled records, not all.\n"
          L"FULL opens every record; 2 million can require substantial RAM.\n"
          L"Rendering ALWAYS starts in Economy mode with glow OFF.\n\n"
          L"CalculateZTest was provided: signed cube-root truncation,\n"
          L"then increment Z until K >= 0; this is implemented with\n"
          L"the exact GMP floor/ceiling integer cube root, no floats.\n"
          L"Use Scan menu for exact GMP or Legacy Original C++ root loop.\n"
          L"The loop uses an exact GMP root seed instead of unspecified fast_float.\n"
          L"Both methods give the same exact X,Y,Z,K for every valid scan pair.\n"
          L"Resume always uses the method stored in the database.\n"
          L"Both branches produce K >= 0; Z is not a mirrored pair.",
          L"SumOf3Cubes: methods and instructions",MB_OK|MB_ICONINFORMATION);
    }

    void updatePreview()
    {
        // Avoid recomputing hundreds of exact GMP ratios inside WM_PAINT.
        // Recompute only when a scan bound changes, not on window exposure.
        previewCounts.fill(0);
        previewValid=false;
        try
        {
            const auto opts=readOptions();
            for(int j=0;j<mapRows;++j)
            {
                for(int i=0;i<mapCols;++i)
                {
                    int passes=0;
                    const auto xx=opts.startX+
                        (std::uint64_t(opts.xSteps-1)*i)/(mapCols-1);
                    const auto yy=opts.startY+
                        (std::uint64_t(opts.ySteps-1)*j)/(mapRows-1);
                    if(sum3::scan::allowedRatio(xx,yy))passes=2;
                    previewCounts[j*mapCols+i]=static_cast<unsigned char>(passes);
                }
            }
            previewValid=true;
        }
        catch(const std::exception&) {}
    }

    void drawHeaderArt(HDC dc)
    {
        if(scrollY>0)return;
        RECT bounds{};GetClientRect(window,&bounds);
        const int x=bounds.right-277, y=15;
        SetBkMode(dc,TRANSPARENT);
        SetTextColor(dc,RGB(143,187,207));
        const std::wstring heading=L"X / Y   ELIGIBILITY MAP";
        TextOutW(dc,x,y,heading.c_str(),int(heading.size()));
        // This is a sampled preview of the strict mathematical domain,
        // NOT a simulated K field. Cyan=both signed branches accepted,
        // gold=one branch, dark=none. Each cell tests exact integer cubes.
        HBRUSH none=CreateSolidBrush(RGB(43,55,72));
        HBRUSH one=CreateSolidBrush(RGB(220,172,87));
        HBRUSH both=CreateSolidBrush(RGB(53,195,179));
        for(int j=0;j<mapRows;++j)
        {
            for(int i=0;i<mapCols;++i)
            {
                const int passes=previewCounts[j*mapCols+i];
                const int xx=x+i*8, yy=y+24+j*6;
                RECT cell{xx,yy,xx+7,yy+5};
                FillRect(dc,&cell,passes==2?both:(passes==1?one:none));
            }
        }
        DeleteObject(none);DeleteObject(one);DeleteObject(both);
        SetTextColor(dc,RGB(203,217,236));
        const std::wstring legend=previewValid?
            L"cyan: both valid   gray: neither valid":L"Enter valid X/Y scan bounds";
        TextOutW(dc,x,y+82,legend.c_str(),int(legend.size()));
    }

    void createChildren()
    {
        backgroundBrush=CreateSolidBrush(background);
        editBrush=CreateSolidBrush(editSurface);
        font=CreateFontW(-18,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,
            DEFAULT_PITCH|FF_DONTCARE,L"Segoe UI");
        headerFont=CreateFontW(-32,0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,
            DEFAULT_PITCH|FF_DONTCARE,L"Segoe UI");
        labelTop=label(L"SUM / THREE CUBES  -  SCAN LABORATORY");
        SendMessageW(labelTop,WM_SETFONT,reinterpret_cast<WPARAM>(headerFont),TRUE);
        labelSub=label(L"01  Scan new coordinates     02  Load an existing dataset     03  Fly through the field");
        groupInput=label(L"01   SEARCH WINDOW");
        labelX=label(L"Start |X|");
        labelY=label(L"Start |Y|");
        labelWidth=label(L"X steps");
        labelHeight=label(L"Y steps");
        fieldX=edit(L"2642071652785000",idX);
        fieldY=edit(L"2641770614653000",idY);
        fieldWidth=edit(L"1000",idWidth);
        fieldHeight=edit(L"1000",idHeight);
        buttonPreset=button(L"High-range preset",idPreset);
        labelXY=label(L"2,000,000 branch checks: (+X, -Y) and (-X, +Y); same Y");
        labelInfo=label(L"RATIO GATE    -1.259921049894873... < X/Y < -1.0    (strict exact integer checks)");
        labelMethod=label(L"Z METHOD: exact GMP ceiling (default)    |    K = X^3 + Y^3 + Z^3");
        groupOutput=label(L"02   SAVE NEW SCAN  /  SELECT FILE");
        labelPath=label(L"Every scan creates a NEW database. Existing files cannot be overwritten.");
        fieldPath=edit(L"",idPath);
        buttonBrowse=button(L"Browse...",idBrowse);
        progress=control(PROGRESS_CLASSW,L"",PBS_SMOOTH);
        SendMessageW(progress,PBM_SETRANGE32,0,1000);
        labelCount=label(L"Ready / zero candidates evaluated");
        labelStatus=label(L"Loading the included example dataset...");
        buttonStart=button(L"Start scan",idStart);
        buttonStop=button(L"Cancel",idStop);
        buttonView=button(L"View ALL (heavy)",idView);
        buttonEco=button(L"Preview (fast)",idEcoView);
        buttonOpen=button(L"Load database...",idOpen);
        buttonBundled=button(L"Included example",idBundled);
        buttonSave=button(L"Save a copy...",idSave);
        buttonResume=button(L"Resume saved scan",idResume);
        labelFooter=label(L"STARTUP: Economy / 30 FPS / Glow OFF / Grid OFF / Floor OFF. Choose higher graphics in viewer's Performance menu.");
        EnableWindow(buttonStop,FALSE);
        EnableWindow(buttonView,FALSE);
        EnableWindow(buttonEco,FALSE);
        EnableWindow(buttonSave,FALSE);
        EnableWindow(buttonResume,FALSE);
        initializing=false;
        updateSuggestedFile();
        updateCandidateLabel();
        updatePreview();
        layout();
        loadIncluded();
    }

    void updateSuggestedFile()
    {
        if(customizedPath || !fieldPath || !fieldX || !fieldY) return;
        const std::wstring x=textOf(fieldX), y=textOf(fieldY);
        if(x.empty() || y.empty() ||
           x.find_first_not_of(L"0123456789")!=std::wstring::npos ||
           y.find_first_not_of(L"0123456789")!=std::wstring::npos) return;
        const auto exeFolder=programDirectory();
        const auto project=exeFolder.parent_path().parent_path();
        const auto base=std::filesystem::exists(project/L"data"/L"examine.db")
            ? project/L"data"/L"scans" : exeFolder/L"data"/L"scans";
        const std::wstring stem=L"scan_"+x+L"_"+y+
            (selectedRootMethod==sum3::scan::RootMethod::PottusOriginalLoop?L"_pottus":L"");
        auto path=base/(stem+L".db");
        for(std::uint32_t version=2;std::filesystem::exists(path);++version)
            path=base/(stem+L"_"+std::to_wstring(version)+L".db");
        updatingSuggestedPath=true;
        SetWindowTextW(fieldPath,path.c_str());
        updatingSuggestedPath=false;
    }
    void updateCandidateLabel()
    {
        if(!fieldWidth || !fieldHeight || !labelXY) return;
        try
        {
            const std::uint64_t x=readInteger(fieldWidth,"X steps");
            const std::uint64_t y=readInteger(fieldHeight,"Y steps");
            if(x>10000 || y>10000 || x*y>10'000'000) throw std::out_of_range("bounds");
            const std::wstring labelText=std::to_wstring(x*y*2)+
                L" branch checks, before ratio filtering  /  +-- and -++";
            SetWindowTextW(labelXY,labelText.c_str());
        }
        catch(...)
        {
            SetWindowTextW(labelXY,L"Enter valid X/Y steps (maximum 10 million XY pairs).");
        }
    }
    void layout()
    {
        if(!labelTop)return;
        RECT rect{};GetClientRect(window,&rect);
        const int w=rect.right-rect.left;
        const int x=35,usable=w-70,half=(usable-20)/2;
        move(labelTop,x,18,usable-260,43);
        move(labelSub,x,67,usable-260,29);
        move(groupInput,x,114,usable,28);
        move(labelX,x,157,115,25);
        move(fieldX,x+112,149,half-125,34);
        move(labelY,x+half+20,157,115,25);
        move(fieldY,x+half+132,149,half-132,34);
        move(labelWidth,x,211,115,25);
        move(fieldWidth,x+112,204,half-230,34);
        move(labelHeight,x+half+20,211,115,25);
        move(fieldHeight,x+half+132,204,half-279,34);
        move(buttonPreset,x+usable-153,203,153,36);
        move(labelXY,x,253,usable,27);
        move(labelInfo,x,282,usable,25);
        move(labelMethod,x,311,usable,27);
        move(groupOutput,x,358,usable,26);
        move(labelPath,x,391,usable,26);
        move(fieldPath,x,425,usable-145,35);
        move(buttonBrowse,x+usable-133,425,133,35);
        move(progress,x,484,usable,22);
        move(labelCount,x,518,usable,25);
        move(labelStatus,x,548,usable,40);
        const int gap=12,bw=(usable-3*gap)/4;
        move(buttonStart,x,601,bw,43);
        move(buttonStop,x+(bw+gap),601,bw,43);
        move(buttonEco,x+2*(bw+gap),601,bw,43);
        move(buttonView,x+3*(bw+gap),601,bw,43);
        const int bw2=(usable-3*gap)/4;
        move(buttonOpen,x,660,bw2,44);
        move(buttonBundled,x+bw2+gap,660,bw2,44);
        move(buttonSave,x+2*(bw2+gap),660,bw2,44);
        move(buttonResume,x+3*(bw2+gap),660,bw2,44);
        move(labelFooter,x,716,usable,27);
    }
    void updateRootMethodMenu()
    {
        HMENU scan=GetSubMenu(GetMenu(window),1);
        if(scan)
        {
            CheckMenuItem(scan,idRootExact,MF_BYCOMMAND|
                (selectedRootMethod==sum3::scan::RootMethod::ExactGmpCeiling?MF_CHECKED:MF_UNCHECKED));
            CheckMenuItem(scan,idRootPottus,MF_BYCOMMAND|
                (selectedRootMethod==sum3::scan::RootMethod::PottusOriginalLoop?MF_CHECKED:MF_UNCHECKED));
        }
        if(labelMethod)
            SetWindowTextW(labelMethod,selectedRootMethod==sum3::scan::RootMethod::ExactGmpCeiling?
                L"Z METHOD: exact GMP ceiling (default)    |    K = X^3 + Y^3 + Z^3":
                L"Z METHOD: Legacy Original (Pottus C++ loop, exact GMP seed)");
    }

    sum3::scan::Options readOptions() const
    {
        sum3::scan::Options options;
        options.startX=readInteger(fieldX,"Start X");
        options.startY=readInteger(fieldY,"Start Y");
        const auto width=readInteger(fieldWidth,"X steps");
        const auto height=readInteger(fieldHeight,"Y steps");
        if(width>std::numeric_limits<std::uint32_t>::max() ||
           height>std::numeric_limits<std::uint32_t>::max())
            throw std::invalid_argument("scan dimensions are too large");
        options.xSteps=static_cast<std::uint32_t>(width);
        options.ySteps=static_cast<std::uint32_t>(height);
        options.rootMethod=selectedRootMethod;
        sum3::scan::validate(options);
        return options;
    }
    void showError(const std::string& message)
    {
        MessageBoxW(window,toWide(message).c_str(),L"Scan could not start",MB_OK|MB_ICONERROR);
    }
    bool chooseFile(bool saving)
    {
        wchar_t filename[32768]{};
        if(saving)
        {
            const std::wstring current=textOf(fieldPath);
            wcsncpy_s(filename,current.c_str(),_TRUNCATE);
        }
        OPENFILENAMEW dialog{};
        dialog.lStructSize=sizeof(dialog);
        dialog.hwndOwner=window;
        dialog.lpstrFilter=L"SQLite database (*.db)\0*.db\0All files (*.*)\0*.*\0";
        dialog.lpstrFile=filename;
        dialog.nMaxFile=32768;
        dialog.lpstrDefExt=L"db";
        dialog.Flags=OFN_EXPLORER|OFN_PATHMUSTEXIST|
            (saving ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
        const BOOL ok=saving ? GetSaveFileNameW(&dialog):GetOpenFileNameW(&dialog);
        if(!ok) return false;
        if(saving) SetWindowTextW(fieldPath,filename);
        else
        {
            loadDatabase(std::filesystem::path(filename));
        }
        return true;
    }
    void launchViewer(bool lightweight=false)
    {
        if(active || lastDatabase.empty()) return;
        if(!lightweight && lastRowCount>500'000)
        {
            if(MessageBoxW(window,
                L"Opening ALL observations can require substantial system and GPU memory.\n"
                L"The 2-million-record example used approximately 1.8 GB peak RAM\n"
                L"on a Linux reference system. This can be slower on older PCs.\n\n"
                L"Use Preview (fast) for a low-memory sampled view.\n"
                L"Continue with the COMPLETE dataset?",
                L"Full dataset - memory warning",MB_YESNO|MB_DEFBUTTON2|MB_ICONWARNING)!=IDYES)
                return;
        }
        const auto viewer=programDirectory()/L"sumof3cubes.exe";
        if(!std::filesystem::exists(viewer))
        {
            MessageBoxW(window,L"Viewer executable missing beside scanner. Run BUILD_WINDOWS.cmd.",
                L"Cannot open viewer",MB_OK|MB_ICONERROR);
            return;
        }
        std::wstring command=L"\""+viewer.wstring()+L"\" --db \""+lastDatabase+L"\"";
        command+=showBranchSeparated ? L" --branch-separated" : L" --true-k";
        if(lightweight)
        {
            // The low-end preview has a strict display budget; all original
            // SQLite observations remain available for later full inspection.
            const auto stride=sum3::ui::previewStride(lastRowCount);
            command+=L" --sample-stride "+std::to_wstring(stride);
        }
        std::vector<wchar_t> mutableCommand(command.begin(),command.end());
        mutableCommand.push_back(0);
        STARTUPINFOW startup{}; startup.cb=sizeof(startup);
        PROCESS_INFORMATION process{};
        const auto directory=programDirectory().wstring();
        if(!CreateProcessW(viewer.c_str(),mutableCommand.data(),nullptr,nullptr,FALSE,
            0,nullptr,directory.c_str(),&startup,&process))
        {
            MessageBoxW(window,L"Unable to launch the viewer (Windows CreateProcess failed).",
                L"Launch failed",MB_OK|MB_ICONERROR);
            return;
        }
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
    }
    void auditDataset()
    {
        if(active || reportActive) return;
        if(lastDatabase.empty())
        {
            MessageBoxW(window,L"Load a dataset before running the arithmetic audit.",
                L"No dataset selected",MB_OK|MB_ICONINFORMATION);
            return;
        }
        const auto auditor=programDirectory()/L"sum3_audit.exe";
        if(!std::filesystem::exists(auditor))
        {
            showError("Dataset auditor is missing. Rebuild the project.");
            return;
        }
        wchar_t filename[32768]{};
        const std::wstring suggested=std::filesystem::path(lastDatabase).stem().wstring()+
            L"_audit.txt";
        wcsncpy_s(filename,suggested.c_str(),_TRUNCATE);
        OPENFILENAMEW dialog{};
        dialog.lStructSize=sizeof(dialog);
        dialog.hwndOwner=window;
        dialog.lpstrFilter=L"Scientific audit report (*.txt)\0*.txt\0All files (*.*)\0*.*\0";
        dialog.lpstrFile=filename;
        dialog.nMaxFile=32768;
        dialog.lpstrDefExt=L"txt";
        dialog.Flags=OFN_EXPLORER|OFN_PATHMUSTEXIST|OFN_OVERWRITEPROMPT;
        if(!GetSaveFileNameW(&dialog))return;
        const std::filesystem::path output(filename);
        auto json=output;
        json.replace_extension(L".json");
        // Refuse either existing file: an old audit must not be silently
        // replaced, and the text/JSON pair must describe the same database.
        if(std::filesystem::exists(output) || std::filesystem::exists(json))
        {
            showError("Audit output already exists (text or JSON). Choose a new filename.");
            return;
        }
        const std::wstring command=L"\""+auditor.wstring()+L"\" --db \""+
            lastDatabase+L"\" --report \""+output.wstring()+L"\" --json \""+
            json.wstring()+L"\"";
        std::vector<wchar_t> arguments(command.begin(),command.end());
        arguments.push_back(0);
        STARTUPINFOW startup{}; startup.cb=sizeof(startup);
        PROCESS_INFORMATION process{};
        const auto directory=programDirectory().wstring();
        if(!CreateProcessW(auditor.c_str(),arguments.data(),nullptr,nullptr,FALSE,
                           CREATE_NO_WINDOW,nullptr,directory.c_str(),&startup,&process))
        {
            showError("Unable to start the read-only dataset auditor.");
            return;
        }
        CloseHandle(process.hThread);
        reportOutput=output.wstring();
        reportIsAudit=true;
        reportIsCensus=false;
        reportActive.store(true);
        SetWindowTextW(labelStatus,
            L"Verifying exact cubic identities and stored observations. Source is read-only...");
        reportWorker=std::thread([this,handle=process.hProcess]()
        {
            const DWORD wait=WaitForSingleObject(handle,INFINITE);
            DWORD code=1;
            if(wait==WAIT_OBJECT_0 && !GetExitCodeProcess(handle,&code))code=1;
            CloseHandle(handle);
            reportExitCode=code;
            PostMessageW(window,reportMessage,0,0);
        });
    }

    void exportCompleteSliceStats()
    {
        if(active || reportActive)return;
        if(lastDatabase.empty())
        {
            MessageBoxW(window,L"Load a dataset before exporting complete slice statistics.",
                        L"No dataset selected",MB_OK|MB_ICONINFORMATION);
            return;
        }
        const auto executable=programDirectory()/L"sum3_slice_stats.exe";
        if(!std::filesystem::exists(executable))
        {
            showError("Complete slice statistics utility missing. Rebuild the entire project.");
            return;
        }
        wchar_t filename[32768]{};
        const auto suggested=std::filesystem::path(lastDatabase).stem().wstring()+
            L"_complete_slice_census.csv";
        wcsncpy_s(filename,suggested.c_str(),_TRUNCATE);
        OPENFILENAMEW dialog{};
        dialog.lStructSize=sizeof(dialog);
        dialog.hwndOwner=window;
        dialog.lpstrFilter=L"Scientific CSV (*.csv)\0*.csv\0All files (*.*)\0*.*\0";
        dialog.lpstrFile=filename;
        dialog.nMaxFile=32768;
        dialog.lpstrDefExt=L"csv";
        dialog.Flags=OFN_EXPLORER|OFN_PATHMUSTEXIST|OFN_OVERWRITEPROMPT;
        if(!GetSaveFileNameW(&dialog))return;
        const std::filesystem::path destination(filename);
        if(std::filesystem::exists(destination))
        {
            showError("Output already exists. Choose a new name to preserve the previous census.");
            return;
        }
        const std::wstring command=L"\""+executable.wstring()+L"\" --db \""+
            lastDatabase+L"\" --output \""+destination.wstring()+L"\"";
        std::vector<wchar_t> arguments(command.begin(),command.end());
        arguments.push_back(0);
        STARTUPINFOW startup{};startup.cb=sizeof(startup);
        PROCESS_INFORMATION process{};
        const auto directory=programDirectory().wstring();
        if(!CreateProcessW(executable.c_str(),arguments.data(),nullptr,nullptr,FALSE,
              CREATE_NO_WINDOW,nullptr,directory.c_str(),&startup,&process))
        {
            showError("Could not launch full-source slice census utility.");
            return;
        }
        CloseHandle(process.hThread);
        reportOutput=destination.wstring();
        reportIsAudit=false;
        reportIsCensus=true;
        reportActive.store(true);
        SetWindowTextW(labelStatus,
            L"Reading ALL source records for exact observed |K| minima (low memory, no sampling)...");
        reportWorker=std::thread([this,handle=process.hProcess]()
        {
            const DWORD wait=WaitForSingleObject(handle,INFINITE);
            DWORD code=1;
            if(wait==WAIT_OBJECT_0 && !GetExitCodeProcess(handle,&code))code=1;
            CloseHandle(handle);
            reportExitCode=code;
            PostMessageW(window,reportMessage,0,0);
        });
    }

    void exportReport(bool full=false)
    {
        if(active || reportActive)return;
        if(lastDatabase.empty())
        {
            MessageBoxW(window,L"Choose a SQLite dataset first, then export its scientific report.",
                        L"No dataset selected",MB_OK|MB_ICONINFORMATION);
            return;
        }
        if(full && lastRowCount>500'000)
        {
            if(MessageBoxW(window,L"Full reports load every observation and may consume gigabytes of RAM.\n"
                L"A lightweight report is recommended for older systems.\n\n"
                L"Continue with a full report?",L"Full report memory warning",
                MB_YESNO|MB_DEFBUTTON2|MB_ICONWARNING)!=IDYES)return;
        }
        const auto reportExe=programDirectory()/L"sum3_report.exe";
        if(!std::filesystem::exists(reportExe))
        {
            showError("Report utility not found. Rebuild the complete project with BUILD_WINDOWS.cmd");
            return;
        }
        wchar_t filename[32768]{};
        const std::wstring suggestion=std::filesystem::path(lastDatabase).stem().wstring()+
            (full?L"_complete_report.html":L"_preview_report.html");
        wcsncpy_s(filename,suggestion.c_str(),_TRUNCATE);
        OPENFILENAMEW dialog{};
        dialog.lStructSize=sizeof(dialog);
        dialog.hwndOwner=window;
        dialog.lpstrFilter=L"Offline HTML report (*.html)\0*.html\0All files (*.*)\0*.*\0";
        dialog.lpstrFile=filename;
        dialog.nMaxFile=32768;
        dialog.lpstrDefExt=L"html";
        dialog.Flags=OFN_EXPLORER|OFN_PATHMUSTEXIST|OFN_OVERWRITEPROMPT;
        if(!GetSaveFileNameW(&dialog))return;
        const std::filesystem::path destination(filename);
        if(std::filesystem::exists(destination))
        {
            showError("The report file already exists. Choose a new filename to preserve previous analysis.");
            return;
        }
        const auto stride=full ? 1ULL : sum3::ui::previewStride(lastRowCount);
        const std::wstring command=L"\""+reportExe.wstring()+L"\" --db \""+
            lastDatabase+L"\" --output \""+destination.wstring()+L"\""
            +L" --sample-stride "+std::to_wstring(stride);
        std::vector<wchar_t> arguments(command.begin(),command.end());
        arguments.push_back(0);
        STARTUPINFOW startup{};startup.cb=sizeof(startup);
        PROCESS_INFORMATION process{};
        const auto directory=programDirectory().wstring();
        if(!CreateProcessW(reportExe.c_str(),arguments.data(),nullptr,nullptr,FALSE,
              CREATE_NO_WINDOW,nullptr,directory.c_str(),&startup,&process))
        {
            showError("Could not launch the report utility. Check Windows permissions and executable path.");
            return;
        }
        CloseHandle(process.hThread);
        reportOutput=destination.wstring();
        reportIsAudit=false;
        reportIsCensus=false;
        reportActive.store(true);
        SetWindowTextW(labelStatus,full?
            L"Building COMPLETE report (high memory). Source database unchanged.":
            L"Building LIGHTWEIGHT report from a labelled display sample. Source database unchanged.");
        // Wait outside the UI thread. Complex databases can take seconds to
        // summarize; the native form stays responsive, and the report opens
        // only after the exporter has completed successfully.
        reportWorker=std::thread([this, handle=process.hProcess]()
        {
            const DWORD wait=WaitForSingleObject(handle,INFINITE);
            DWORD exit=1;
            if(wait==WAIT_OBJECT_0 && !GetExitCodeProcess(handle,&exit))exit=1;
            CloseHandle(handle);
            reportExitCode=exit;
            PostMessageW(window,reportMessage,0,0);
        });
    }
    void finishReport()
    {
        if(reportWorker.joinable())reportWorker.join();
        reportActive.store(false);
        const bool success=reportIsAudit ? (reportExitCode==0 || reportExitCode==2)
                                         : reportExitCode==0;
        if(success && std::filesystem::exists(reportOutput))
        {
            SetWindowTextW(labelStatus,reportIsAudit ?
                (reportExitCode==2 ? L"Arithmetic audit found discrepancies. Inspect the report." :
                                     L"Arithmetic audit completed; report and JSON written.") :
                reportIsCensus ? L"Complete source slice statistics exported (no sampling)." :
                L"Scientific report exported successfully and opened in the browser.");
            ShellExecuteW(window,L"open",reportOutput.c_str(),nullptr,nullptr,SW_SHOWNORMAL);
        }
        else
        {
            SetWindowTextW(labelStatus,reportIsAudit ?
                L"Dataset audit failed; original SQLite file unchanged." :
                reportIsCensus ? L"Full-source slice census failed; source remains unchanged." :
                L"Report export failed; dataset remains unchanged.");
            showError(reportIsAudit ?
                "The audit could not finish. Check dataset access and report path." :
                reportIsCensus ? "The slice census could not finish. Check database access and CSV output path." :
                "Report export failed. Check the chosen path and available memory/disk space.");
        }
        if(closeAfterReport && !active)DestroyWindow(window);
    }
    void start(bool resume=false)
    {
        if(active || reportActive) return;
        sum3::scan::Options options;
        std::filesystem::path path;
        sum3::scan::Stats initial{};
        try
        {
            if(resume)
            {
                if(lastDatabase.empty()) throw std::invalid_argument("Load a previous scan database first");
                path=lastDatabase;
                const auto saved=sum3::scan::readCheckpoint(path);
                if(!saved || saved->status=="completed" ||
                    saved->stats.finishedX>=saved->options.xSteps)
                    throw std::invalid_argument("This database does not contain an interrupted v8 scan");
                options=saved->options;
                initial=saved->stats;
                // Resume is pinned to the method recorded when the scan began.
                selectedRootMethod=options.rootMethod;
                updateRootMethodMenu();
                SetWindowTextW(fieldX,std::to_wstring(options.startX).c_str());
                SetWindowTextW(fieldY,std::to_wstring(options.startY).c_str());
                SetWindowTextW(fieldWidth,std::to_wstring(options.xSteps).c_str());
                SetWindowTextW(fieldHeight,std::to_wstring(options.ySteps).c_str());
            }
            else
            {
                options=readOptions();
                path=std::filesystem::path(textOf(fieldPath));
                if(path.empty()) throw std::invalid_argument("Select a database output file");
                if(std::filesystem::exists(path))
                    throw std::invalid_argument("That file already exists. Choose a NEW file to protect past scans.");
                if(path.filename()==L"examine.db")
                    throw std::invalid_argument("Choose another name; examine.db is a protected source dataset.");
            }
        }
        catch(const std::exception& e) {showError(e.what());return;}
        lastError.clear();
        lastDatabase=path.wstring();
        lastStats={};
        completedRows.store(initial.finishedX);
        produced.store(initial.produced);
        considered.store(initial.candidateBranches);
        totalRows=options.xSteps;
        cancellation.store(false);
        active=true;
        scanStarted=std::chrono::steady_clock::now();
        closeWhenFinished=false;
        EnableWindow(buttonStart,FALSE);EnableWindow(buttonStop,TRUE);
        EnableWindow(buttonView,FALSE);
        EnableWindow(buttonEco,FALSE);
        EnableWindow(buttonResume,FALSE);
        EnableWindow(buttonOpen,FALSE);
        EnableWindow(buttonBundled,FALSE);EnableWindow(buttonSave,FALSE);
        for(HWND control:{fieldX,fieldY,fieldWidth,fieldHeight,fieldPath,buttonBrowse,buttonPreset})
            EnableWindow(control,FALSE);
        EnableMenuItem(GetSubMenu(GetMenu(window),1),idRootExact,MF_BYCOMMAND|MF_GRAYED);
        EnableMenuItem(GetSubMenu(GetMenu(window),1),idRootPottus,MF_BYCOMMAND|MF_GRAYED);
        SetWindowTextW(labelStatus,resume?
            L"Verifying every previously saved record before resuming (cancel is available).":
            L"Scanning. Each eligible signed branch is saved with exact integer K.");
        SendMessageW(progress,PBM_SETPOS,static_cast<WPARAM>(1000ULL*initial.finishedX/totalRows),0);
        worker=std::thread([this,options,path,resume]()
        {
            try
            {
                const auto report=[this](const sum3::scan::Stats& stats)
                {
                    completedRows.store(stats.finishedX,std::memory_order_relaxed);
                    considered.store(stats.candidateBranches,std::memory_order_relaxed);
                    produced.store(stats.produced,std::memory_order_relaxed);
                    if(stats.finishedX%5==0 || stats.finishedX==totalRows)
                        PostMessageW(window,progressMessage,0,0);
                };
                lastStats=resume?
                    sum3::scan::resumeDatabase(path,report,&cancellation):
                    sum3::scan::writeDatabase(options,path,report,&cancellation);
                lastDatabase=path.wstring();
            }
            catch(const std::exception& e) {lastError=e.what();}
            PostMessageW(window,doneMessage,0,0);
        });
    }
    void refreshProgress()
    {
        const std::uint64_t complete=completedRows.load();
        SendMessageW(progress,PBM_SETPOS,static_cast<WPARAM>(1000*complete/totalRows),0);
        std::wstring labelText=std::to_wstring(complete)+L" / "+std::to_wstring(totalRows)+
            L" X rows    |    "+std::to_wstring(considered.load())+
            L" checks    |    "+std::to_wstring(produced.load())+L" stored";
        if(active && complete>0 && complete<totalRows)
        {
            const auto seconds=std::chrono::duration_cast<std::chrono::seconds>(
                std::chrono::steady_clock::now()-scanStarted).count();
            const std::uint64_t eta=std::uint64_t(seconds)*
                std::uint64_t(totalRows-complete)/complete;
            labelText+=L"    |    ETA ~"+std::to_wstring(eta)+L"s";
        }
        SetWindowTextW(labelCount,labelText.c_str());
    }
    void finish()
    {
        if(worker.joinable()) worker.join();
        active=false;
        refreshProgress();
        EnableWindow(buttonStart,TRUE);
        EnableWindow(buttonStop,FALSE);
        EnableWindow(buttonOpen,TRUE);
        EnableWindow(buttonBundled,TRUE);
        EnableWindow(buttonResume,FALSE);
        for(HWND control:{fieldX,fieldY,fieldWidth,fieldHeight,fieldPath,buttonBrowse,buttonPreset})
            EnableWindow(control,TRUE);
        EnableMenuItem(GetSubMenu(GetMenu(window),1),idRootExact,MF_BYCOMMAND|MF_ENABLED);
        EnableMenuItem(GetSubMenu(GetMenu(window),1),idRootPottus,MF_BYCOMMAND|MF_ENABLED);
        if(!lastError.empty())
        {
            SetWindowTextW(labelStatus,L"Scan interrupted. Committed X rows are recoverable when the checkpoint is valid.");
            showError(lastError);
            if(!lastDatabase.empty() && std::filesystem::exists(lastDatabase))
                loadDatabase(lastDatabase);
        }
        else
        {
            EnableWindow(buttonView,lastStats.produced>0);
            EnableWindow(buttonEco,lastStats.produced>0);
            EnableWindow(buttonSave,!lastDatabase.empty());
            lastRowCount=lastStats.produced;
            std::wstring status=lastStats.cancelled?
                L"Cancelled. Completed rows were saved in a partial scan database.":
                L"Finished. Choose Preview (recommended) or View ALL (high RAM).";
            if(lastStats.produced==0) status=L"No rows passed the strict signed-ratio gate. Choose different starting values.";
            status+=L"  Stored: "+std::to_wstring(lastStats.produced);
            SetWindowTextW(labelStatus,status.c_str());
            EnableWindow(buttonResume,lastStats.cancelled &&
                lastStats.finishedX<totalRows);
            if(!lastStats.cancelled) SendMessageW(progress,PBM_SETPOS,1000,0);
        }
        // Auto-suggest a new filename after a completed scan. Never allow a
        // second Start to accidentally target the previous result.
        if(!closeWhenFinished && !customizedPath) updateSuggestedFile();
        if(closeWhenFinished && !reportActive) DestroyWindow(window);
    }

    LRESULT handle(UINT msg,WPARAM wp,LPARAM lp)
    {
        switch(msg)
        {
            case WM_CREATE: createChildren();return 0;
            case WM_SIZE: setScroll(scrollY);return 0;
            case WM_VSCROLL:
            {
                SCROLLINFO info{};info.cbSize=sizeof(info);info.fMask=SIF_TRACKPOS;
                GetScrollInfo(window,SB_VERT,&info);
                const int action=LOWORD(wp);
                const int next=action==SB_LINEUP?scrollY-38:
                    action==SB_LINEDOWN?scrollY+38:
                    action==SB_PAGEUP?scrollY-240:
                    action==SB_PAGEDOWN?scrollY+240:
                    action==SB_THUMBPOSITION||action==SB_THUMBTRACK?info.nTrackPos:scrollY;
                setScroll(next);return 0;
            }
            case WM_MOUSEWHEEL:
                setScroll(scrollY-GET_WHEEL_DELTA_WPARAM(wp)/WHEEL_DELTA*65);
                return 0;
            case WM_PAINT:
            {
                PAINTSTRUCT ps{};
                HDC dc=BeginPaint(window,&ps);
                drawHeaderArt(dc);
                EndPaint(window,&ps);
                return 0;
            }
            case WM_GETMINMAXINFO:
            {
                auto* info=reinterpret_cast<MINMAXINFO*>(lp);
                info->ptMinTrackSize={870,540};return 0;
            }
            case WM_CTLCOLORSTATIC:
                SetBkColor(reinterpret_cast<HDC>(wp),background);
                SetTextColor(reinterpret_cast<HDC>(wp),foreground);
                return reinterpret_cast<LRESULT>(backgroundBrush);
            case WM_CTLCOLOREDIT:
                SetBkColor(reinterpret_cast<HDC>(wp),editSurface);
                SetTextColor(reinterpret_cast<HDC>(wp),foreground);
                return reinterpret_cast<LRESULT>(editBrush);
            case WM_ERASEBKGND:
            {
                RECT rect{};GetClientRect(window,&rect);
                FillRect(reinterpret_cast<HDC>(wp),&rect,backgroundBrush);
                return TRUE;
            }
            case WM_COMMAND:
            {
                const int id=LOWORD(wp);
                const int notice=HIWORD(wp);
                if(notice==EN_CHANGE)
                {
                    if(!initializing && !active)
                    {
                        if(id==idPath && !updatingSuggestedPath) customizedPath=true;
                        if(id==idX || id==idY)updateSuggestedFile();
                        if(id==idWidth || id==idHeight)updateCandidateLabel();
                        if(id==idX || id==idY || id==idWidth || id==idHeight)
                        {
                            updatePreview();
                            RECT header{};GetClientRect(window,&header);
                            header.left=std::max(0,static_cast<int>(header.right)-286);
                            header.bottom=115;
                            InvalidateRect(window,&header,TRUE);
                        }
                    }
                    return 0;
                }
                if(notice!=BN_CLICKED && notice!=0) break;
                if(id==idRootExact || id==idRootPottus)
                {
                    if(!active && !reportActive)
                    {
                        selectedRootMethod=id==idRootExact?
                            sum3::scan::RootMethod::ExactGmpCeiling:
                            sum3::scan::RootMethod::PottusOriginalLoop;
                        updateRootMethodMenu();
                        updateSuggestedFile();
                        SetWindowTextW(labelStatus,selectedRootMethod==sum3::scan::RootMethod::ExactGmpCeiling?
                            L"New scans: exact GMP ceiling. Existing datasets remain unchanged.":
                            L"New scans: Legacy Original C++ root loop; exact GMP seed; identical Z.");
                    }
                }
                else if(id==idStart)start();
                else if(id==idResume)start(true);
                else if(id==idStop && active)
                {
                    cancellation.store(true);
                    SetWindowTextW(labelStatus,L"Cancelling at next row boundary...");
                }
                else if(id==idBrowse)chooseFile(true);
                else if(id==idOpen)chooseFile(false);
                else if(id==idView)launchViewer();
                else if(id==idEcoView)launchViewer(true);
                else if(id==idVerticalBranch || id==idVerticalTrueK)
                {
                    showBranchSeparated=id==idVerticalBranch;
                    HMENU visual=GetSubMenu(GetMenu(window),2);
                    CheckMenuItem(visual,idVerticalBranch,MF_BYCOMMAND|
                        (showBranchSeparated?MF_CHECKED:MF_UNCHECKED));
                    CheckMenuItem(visual,idVerticalTrueK,MF_BYCOMMAND|
                        (showBranchSeparated?MF_UNCHECKED:MF_CHECKED));
                    SetWindowTextW(labelStatus,showBranchSeparated?
                        L"Viewer: BRANCH sign(X)*|K| (display only; not true K).":
                        L"Viewer: true K. Both Pottus branches have nonnegative K.");
                }
                else if(id==idBundled)loadIncluded();
                else if(id==idSave)saveCopy();
                else if(id==idReport)exportReport();
                else if(id==idReportFull)exportReport(true);
                else if(id==idAudit)auditDataset();
                else if(id==idCensus)exportCompleteSliceStats();
                else if(id==idManual)showManual();
                else if(id==idHelp)showMethod();
                else if(id==idPreset)
                {
                    SetWindowTextW(fieldX,L"2642071652785000");SetWindowTextW(fieldY,L"2641770614653000");
                    SetWindowTextW(fieldWidth,L"1000");SetWindowTextW(fieldHeight,L"1000");
                }
                return 0;
            }
            case progressMessage:refreshProgress();return 0;
            case doneMessage:finish();return 0;
            case reportMessage:finishReport();return 0;
            case WM_CLOSE:
                if(reportActive)
                {
                    closeAfterReport=true;
                    SetWindowTextW(labelStatus,L"Finishing the report before closing to avoid leaving an incomplete export...");
                    return 0;
                }
                if(active)
                {
                    cancellation.store(true);
                    closeWhenFinished=true;
                    SetWindowTextW(labelStatus,L"Cancelling. Closing after saved rows are committed...");
                    return 0;
                }
                DestroyWindow(window);return 0;
            case WM_DESTROY:PostQuitMessage(0);return 0;
            default:break;
        }
        return DefWindowProcW(window,msg,wp,lp);
    }
    static LRESULT CALLBACK procedure(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp)
    {
        if(msg==WM_NCCREATE)
        {
            const auto* creation=reinterpret_cast<CREATESTRUCTW*>(lp);
            auto* self=static_cast<ScanWindow*>(creation->lpCreateParams);
            self->window=hwnd;
            SetWindowLongPtrW(hwnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(self));
        }
        auto* self=reinterpret_cast<ScanWindow*>(GetWindowLongPtrW(hwnd,GWLP_USERDATA));
        return self?self->handle(msg,wp,lp):DefWindowProcW(hwnd,msg,wp,lp);
    }
};
}

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR,int)
{
    SetProcessDPIAware();
    try {ScanWindow app;return app.run(instance);}
    catch(const std::exception& error)
    {
        MessageBoxW(nullptr,toWide(error.what()).c_str(),L"Scanner startup error",MB_OK|MB_ICONERROR);
        return 1;
    }
}
