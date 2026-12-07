#include "data.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <vector>
#endif

#ifdef SUM3_WITH_VIEWER
namespace sum3 { int showViewer(const Dataset& dataset, float pointSize); }
#endif

namespace
{
void help()
{
    std::cout <<
        "SumOf3Cubes Viewer - standalone C++ scientific lattice renderer\n"
        "Usage: sumof3cubes [--db path] [--analyze] [--inspect-index N]\n"
        "                   [--global-scale] [--max-points N] [--point-size pixels]\n"
        "                   [--slice-spacing positive-number]\n"
        "                   [--exclude-percent fraction] [--highlight-k nonnegative |K|]\n"
        "                   [--sample-stride N] (1=all rows; 8=~1/8 for economy)\n"
        "                   [--preview-low-k N] (0..1024 exact minima per branch)\n"
        "                   [--branch-separated] display sign(X)*|K|, NOT true signed K\n"
        "                   [--true-k] display actual signed K (default)\n"
        "                   [--view-branch scientific|legacy-original]\n"
        "The default database is data/examine.db (beside the project) or\n"
        "examine.db in the current directory. --analyze needs no graphics.\n";
}
}

int main(int argc, char** argv)
{
    try
    {
#ifdef _WIN32
        // Double-clicking the viewer binary without arguments must enter the
        // startup Scan / Load / Save interface, not bypass it.
        if (argc == 1)
        {
            std::vector<wchar_t> executable(32768);
            const DWORD count = GetModuleFileNameW(nullptr,executable.data(),
                static_cast<DWORD>(executable.size()));
            if(!count || count>=executable.size())
                throw std::runtime_error("Could not locate application executable");
            const auto scanner=std::filesystem::path(
                std::wstring(executable.data(),count)).parent_path()/L"sum3_scanner_ui.exe";
            if(!std::filesystem::exists(scanner))
                throw std::runtime_error("Startup interface not found: sum3_scanner_ui.exe");
            std::wstring command=L"\""+scanner.wstring()+L"\"";
            std::vector<wchar_t> arguments(command.begin(),command.end());
            arguments.push_back(0);
            STARTUPINFOW startup{}; startup.cb=sizeof(startup);
            PROCESS_INFORMATION process{};
            const auto directory=scanner.parent_path().wstring();
            if(!CreateProcessW(scanner.c_str(),arguments.data(),nullptr,nullptr,
                    FALSE,0,nullptr,directory.c_str(),&startup,&process))
                throw std::runtime_error("Failed to open startup scanner window");
            CloseHandle(process.hThread);
            CloseHandle(process.hProcess);
            return 0;
        }
#endif
        std::filesystem::path database;
        sum3::Settings settings;
        sum3::ViewBranch viewBranch = sum3::ViewBranch::Scientific;
        bool analyze = false;
        bool inspect = false;
        std::size_t inspectIndex = 0;
        float pointSize = 2.0f;
        for (int i = 1; i < argc; ++i)
        {
            const std::string arg = argv[i];
            if (arg == "--help" || arg == "-h")
            {
                help();
                return 0;
            }
            auto next = [&]() -> std::string
            {
                if (i + 1 >= argc) throw std::runtime_error("missing value for " + arg);
                return argv[++i];
            };
            if (arg == "--db") database = next();
            else if (arg == "--analyze") analyze = true;
            else if (arg == "--inspect-index")
            {
                inspect = true;
                inspectIndex = static_cast<std::size_t>(std::stoull(next()));
            }
            else if (arg == "--view-branch")
            {
                const auto value = next();
                if (value == "scientific") viewBranch = sum3::ViewBranch::Scientific;
                else if (value == "legacy-original") viewBranch = sum3::ViewBranch::LegacyPython;
                else throw std::runtime_error("view-branch must be scientific or legacy-original");
            }
            else if (arg == "--global-scale") settings.perSliceScaling = false;
            else if (arg == "--branch-separated")
                settings.verticalMapping = sum3::VerticalMapping::BranchSignedAbsK;
            else if (arg == "--true-k")
                settings.verticalMapping = sum3::VerticalMapping::ActualK;
            else if (arg == "--slice-spacing") settings.sliceSpacing = std::stod(next());
            else if (arg == "--max-points") settings.maxPoints = std::stoull(next());
            else if (arg == "--point-size") pointSize = std::stof(next());
            else if (arg == "--sample-stride") settings.sampleStride=std::stoull(next());
            else if (arg == "--preview-low-k") settings.previewLowKPerBranch=std::stoull(next());
            else if (arg == "--exclude-percent") settings.excludeAboveMaxKPercent = std::stod(next());
            else if (arg == "--highlight-k")
            {
                settings.kHighlightThreshold = std::stoll(next());
                if (settings.kHighlightThreshold < 0)
                    throw std::invalid_argument("highlight-k must be nonnegative (absolute K)");
            }
            else throw std::runtime_error("unknown option: " + arg);
        }
        if (!(pointSize >= 1.0f && pointSize <= 32.0f))
        {
            throw std::runtime_error("point size must be 1..32 pixels");
        }
        if (database.empty())
        {
            database = std::filesystem::exists("data/examine.db")
                ? "data/examine.db" : "examine.db";
        }
        // The same native viewer executable hosts two deliberately isolated
        // conversion branches. Switching modes closes only the OpenGL scene;
        // the input SQLite database is re-opened read-only for the other method.
        while (true)
        {
            const std::size_t legacyCap = settings.sampleStride > 1
                ? std::min<std::size_t>(settings.maxPoints,150'000)
                : settings.maxPoints;
            const auto dataset = viewBranch == sum3::ViewBranch::Scientific
                ? sum3::loadDataset(database, settings)
                : sum3::loadLegacyPythonDataset(database, legacyCap);
            if (viewBranch == sum3::ViewBranch::Scientific && settings.sampleStride > 1)
                std::cerr << "DISPLAY SUBSAMPLE 1/" << settings.sampleStride
                          << " independently within each X-sign branch. "
                          << "Source-calibrated reference observations: " << dataset.referenceRows
                          << ", exact low-|K| anchors: " << dataset.previewLowKAnchorsAdded
                          << ". Preview density is not source population density.\n";
            if (viewBranch == sum3::ViewBranch::LegacyPython)
                std::cerr << "LEGACY ORIGINAL PYTHON CONVERSION: unverified baseline, "
                          << "stored float XYRatio and historical SQLite ordering. "
                          << "Native rendering is shared; conversion is intentionally lossy."
                          << (settings.sampleStride > 1 ? " Limited to first 150000 query rows for preview." : "")
                          << "\n";
            std::cout << sum3::analysisJson(dataset) << '\n';
            if (inspect)
            {
                if (inspectIndex >= dataset.metadata.size())
                    throw std::runtime_error("inspection index outside dataset");
                std::cout << "Point #" << inspectIndex << '\n'
                          << sum3::inspectionText(dataset.metadata[inspectIndex]) << '\n';
            }
            if (analyze || inspect) return 0;
#ifdef SUM3_WITH_VIEWER
            const int action = sum3::showViewer(dataset, pointSize);
            if (action == 101) viewBranch = sum3::ViewBranch::LegacyPython;
            else if (action == 100) viewBranch = sum3::ViewBranch::Scientific;
            else return action;
#else
            break;
#endif
        }
        std::cerr << "Graphics viewer is Windows-only. "
                     "This platform builds the scientific CLI.\n";
        return 2;
    }
    catch (const std::exception& exception)
    {
        std::cerr << "Error: " << exception.what() << '\n';
        return 1;
    }
}
