#include "scanner_core.hpp"
#include "scanner_storage.hpp"

#include <cassert>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <vector>
#ifdef _WIN32
#include "sqlite_windows.hpp"
#else
#include <sqlite3.h>
#endif

using namespace sum3::scan;
int main(int argc,char** argv)
{
    const auto verify=[](const std::string& label,bool good)
    {
        if(!good) throw std::runtime_error("Scanner test failed: "+label);
    };
    verify("cube 0",UInt256::cube(0).decimal()=="0");
    verify("cube 2",UInt256::cube(2).decimal()=="8");
    // A high-limb product must fail closed rather than silently wrap to 0.
    UInt256 highBit;
    highBit.words[7]=1;
    bool overflowRejected=false;
    try { static_cast<void>(UInt256::multiply(highBit,highBit)); }
    catch(const std::overflow_error&) { overflowRejected=true; }
    verify("out-of-range 256-bit product rejected",overflowRejected);
    UInt256 lowBit=UInt256::from64(1);
    verify("high-limb multiply by one preserved",
           UInt256::multiply(highBit,lowBit).compare(highBit)==0);

    verify("cube huge",UInt256::cube(8'053'873'881'207'5000ULL).decimal()==
        "522413599036960196761716882008097852921875000000000");
    // Even a mathematically valid 256-bit magnitude can be too large for
    // the signed-64-bit scanner's root domain. Never narrow it silently.
    bool oversizedRootRejected=false;
    try
    {
        const auto upper=UInt256::cube(
            static_cast<std::uint64_t>(std::numeric_limits<long long>::max()));
        static_cast<void>(nearestCubeRoot(UInt256::add(upper,UInt256::from64(1))));
    }
    catch(const std::out_of_range&) { oversizedRootRejected=true; }
    verify("out-of-domain integer root rejected",oversizedRootRejected);
    verify("nearest 27",nearestCubeRoot(UInt256::from64(27))==3);
    verify("nearest 15",nearestCubeRoot(UInt256::from64(15))==2);
    verify("nearest 16",nearestCubeRoot(UInt256::from64(16))==3);
    // Independently exercise CalculateZTest's asymmetric signed ceiling rule.
    verify("Pottus positive sum",calculateZPottus("5","-4")=="-3");
    verify("Pottus negative sum",calculateZPottus("-5","4")=="4");
    verify("Pottus positive perfect cube",calculateZPottus("3","0")=="-3");
    verify("Pottus negative perfect cube",calculateZPottus("-3","0")=="3");
    verify("Pottus zero sum",calculateZPottus("-3","3")=="0");
    verify("Pottus noncube negative sum",calculateZPottus("-2","1")=="2");
    verify("Pottus noncube positive sum",calculateZPottus("2","-1")=="-1");
    verify("ratio 5/4",allowedRatio(5,4));
    verify("ratio 6/4 rejected",!allowedRatio(6,4));
    verify("ratio 5/5 rejected",!allowedRatio(5,5));
    verify("ratio 4/5 rejected",!allowedRatio(4,5));
    verify("exact ratio boundary 126/100",!allowedRatio(126,100));
    verify("sample high magnitudes",allowedRatio(3334456000ULL,3313345000ULL));
    verify("huge accepted",allowedRatio(80538738812075000ULL,80435758145817000ULL));
    verify("signed diff",signedDifference(UInt256::from64(2),UInt256::from64(5))=="-3");
    verify("signed diff zero",signedDifference(UInt256::from64(5),UInt256::from64(5))=="0");
    std::vector<Sample> rows;
    const Options small{5,4,2,2};
    const auto stats=generate(small,[&](const Sample& r){rows.push_back(r);});
    verify("evaluated 2 branches per XY",stats.candidateBranches==8);
    verify("produced count",stats.produced==rows.size());
    const auto seed=generate(Options{5,4,1,1},[&](const Sample& r){rows.push_back(r);});
    verify("same signed point gating",seed.candidateBranches==2 && seed.produced==2);
    const auto& control=rows[rows.size()-2];
    verify("exact Pottus +-- K=34",control.x=="5" && control.y=="-4" &&
           control.z=="-3" && control.k=="34" && control.kpm=="1");
    verify("exact Pottus -++ K=3",rows.back().x=="-5" && rows.back().y=="4" &&
           rows.back().z=="4" && rows.back().k=="3");
    for(const auto& row:rows)
    {
        verify("strict ratio",row.xyRatio < -1.0 && row.xyRatio > -std::cbrt(2.0));
    }
    // Census regression for the precise user-reported low-magnitude window.
    // 1,000x1,000 evaluates 2 million signed checks, NOT 2 million stored
    // records, and must not duplicate/mirror extra plotted observations.
    std::uint64_t firstCount=0, secondCount=0;
    bool waitingForOpposite=false;
    Sample previous;
    const auto lowCensus=generate(Options{1,1,1000,1000}, [&](const Sample& r)
    {
        const auto x=std::stoll(r.x), y=std::stoll(r.y);
        const auto z=std::stoll(r.z), k=std::stoll(r.k);
        const auto cube=[](long long n){return n*n*n;};
        verify("independent branch signed cube identity",
               cube(x)+cube(y)+cube(z)==k);
        // The actual CalculateZTest contract selects the LEAST INTEGER Z
        // with K>=0; the preceding Z must give K<0. This exact inequality
        // verifies the root independently without a floating cube root.
        verify("Pottus K is nonnegative", k>=0);
        verify("Pottus previous integer Z gives negative K",
               cube(x)+cube(y)+cube(z-1)<0);
        if(x>0)
        {
            verify("branch pairs start +",!waitingForOpposite);
            previous=r;
            waitingForOpposite=true;
            ++firstCount;
            verify("+-- signs",y<0 && z<0);
        }
        else
        {
            verify("branch pairs follow -",waitingForOpposite);
            verify("paired X",r.x=="-"+previous.x);
            verify("paired Y",r.y==previous.y.substr(1));
            // The mirrored branch is NOT the same |Z|: for a noncube
            // it advances one integer to make the residual nonnegative.
            const auto root=-std::stoll(previous.z);
            const auto magnitude=cube(-x)-cube(y);
            verify("paired Z uses ceiling root, independently",
                z==root+(cube(root)<magnitude ? 1 : 0));
            verify("paired residuals straddle adjacent cubes",
                std::stoll(previous.k)==magnitude-cube(root) &&
                k==cube(z)-magnitude);
            waitingForOpposite=false;
            ++secondCount;
            verify("-++ signs",y>0 && z>0);
        }
    });
    verify("low magnitude branch pairs complete",!waitingForOpposite);
    verify("low magnitude branch checks",lowCensus.candidateBranches==2'000'000);
    verify("low magnitude exact stored rows",lowCensus.produced==205'508);
    verify("low magnitude +-- count",firstCount==102'754);
    verify("low magnitude -++ count",secondCount==102'754);

    std::atomic_bool stopped=true;
    const auto cancelStats=generate(small,[](const Sample&){},{},&stopped);
    verify("cancel immediate",cancelStats.cancelled && cancelStats.candidateBranches==0);
    try { validate(Options{std::numeric_limits<std::uint64_t>::max(),4,1000,1000});
        throw std::runtime_error("expected overflow validation failure"); }
    catch(const std::invalid_argument&) {}
    if(argc>1)
    {
        const std::filesystem::path temp=std::filesystem::path(argv[1])/"scanner_test_output.db";
        std::filesystem::remove(temp);
        const auto result=writeDatabase(Options{100,90,3,4},temp);
        verify("output exists",std::filesystem::exists(temp));
        sqlite3* db=nullptr;
        verify("open output",sqlite3_open_v2(temp.string().c_str(),&db,SQLITE_OPEN_READONLY,nullptr)==SQLITE_OK);
        sqlite3_stmt* stmt=nullptr;
        verify("prepare read",sqlite3_prepare_v2(db,"SELECT COUNT(*) FROM scannedrange",-1,&stmt,nullptr)==SQLITE_OK);
        verify("count row",sqlite3_step(stmt)==SQLITE_ROW);
        const unsigned char* count=sqlite3_column_text(stmt,0);
        verify("storage parity",std::stoull(reinterpret_cast<const char*>(count))==result.produced);
        sqlite3_finalize(stmt);
        sqlite3_close(db);
        const std::filesystem::path clone=std::filesystem::path(argv[1])/"scanner_test_saved_copy.db";
        std::filesystem::remove(clone);
        saveDatabaseCopy(temp,clone);
        verify("snapshot save exists",std::filesystem::exists(clone));
        verify("snapshot file size",std::filesystem::file_size(clone)>0);
        sqlite3* restored=nullptr;
        verify("open SQLite snapshot",sqlite3_open_v2(clone.string().c_str(),
             &restored,SQLITE_OPEN_READONLY,nullptr)==SQLITE_OK);
        sqlite3_stmt* countSaved=nullptr;
        verify("prepare snapshot count",sqlite3_prepare_v2(restored,
            "SELECT COUNT(*) FROM scannedrange",-1,&countSaved,nullptr)==SQLITE_OK);
        verify("snapshot count result",sqlite3_step(countSaved)==SQLITE_ROW);
        verify("snapshot row equivalence",std::stoull(reinterpret_cast<const char*>(
            sqlite3_column_text(countSaved,0)))==result.produced);
        sqlite3_finalize(countSaved);
        sqlite3_close(restored);
        try
        {
            saveDatabaseCopy(temp,clone);
            throw std::runtime_error("expected refusal to overwrite snapshot");
        }
        catch (const std::invalid_argument&) {}
        std::filesystem::remove(clone);
        std::filesystem::remove(temp);
        const std::filesystem::path large=std::filesystem::path(argv[1])/"scanner_stress_output.db";
        std::filesystem::remove(large);

        const auto longRun=writeDatabase(Options{3'334'456'000ULL,3'313'345'000ULL,65,90},large);
        verify("transaction rollover (8192)",longRun.produced==11700 &&
            longRun.candidateBranches==11700 && !longRun.cancelled);
        verify("stress data persisted",std::filesystem::file_size(large)>500000);
        std::filesystem::remove(large);

        // Atomic restart: a deliberate cancel at X-row 3 must preserve a
        // durable checkpoint. Resuming gives byte-identical scientific rows
        // in the same order as one uninterrupted scan, with no duplication.
        const auto partial=std::filesystem::path(argv[1])/"scanner_test_resume.db";
        const auto controlPath=std::filesystem::path(argv[1])/"scanner_test_reference.db";
        std::filesystem::remove(partial);
        std::filesystem::remove(controlPath);
        const Options restartOptions{3'334'456'000ULL,3'313'345'000ULL,8,12};
        std::atomic_bool requestStop=false;
        const auto interrupted=writeDatabase(restartOptions,partial,
            [&](const Stats& progress)
            {
                if(progress.finishedX==3)requestStop.store(true);
            },&requestStop);
        verify("cancel at committed X row",interrupted.cancelled &&
            interrupted.finishedX==3 && interrupted.candidateBranches==72);
        const auto saved=readCheckpoint(partial);
        verify("checkpoint exists",saved.has_value());
        verify("checkpoint state",saved->status=="cancelled" &&
            saved->stats.finishedX==3 && saved->stats.produced==interrupted.produced);
        // Same schema/counters but a different numerical method must never
        // be silently extended with the new Pottus ceiling-root convention.
        sqlite3* methodDb=nullptr;
        const auto methodPath=partial.u8string();
        verify("open checkpoint for method test",sqlite3_open_v2(
            reinterpret_cast<const char*>(methodPath.c_str()),&methodDb,
            SQLITE_OPEN_READWRITE,nullptr)==SQLITE_OK);
        verify("alter saved scan method",sqlite3_exec(methodDb,
            "UPDATE scan_info SET method='GMP exact signed cubes; independent nearest integer Z; symmetric +/- branches; strict x^3<2y^3; Y=startY+j'",
            nullptr,nullptr,nullptr)==SQLITE_OK);
        sqlite3_close(methodDb);
        bool methodRejected=false;
        try { static_cast<void>(readCheckpoint(partial)); }
        catch(const std::runtime_error&) { methodRejected=true; }
        verify("incompatible scanner method rejected",methodRejected);
        verify("reopen method fixture",sqlite3_open_v2(
            reinterpret_cast<const char*>(methodPath.c_str()),&methodDb,
            SQLITE_OPEN_READWRITE,nullptr)==SQLITE_OK);
        const std::string restoreMethod = std::string("UPDATE scan_info SET method='") +
            methodGmpSymmetric + "'";
        verify("restore scan method",sqlite3_exec(methodDb,
            restoreMethod.c_str(), nullptr,nullptr,nullptr)==SQLITE_OK);
        sqlite3_close(methodDb);
        const auto complete=resumeDatabase(partial);
        const auto expected=writeDatabase(restartOptions,controlPath);
        verify("resumed totals",complete.finishedX==8 &&
            complete.produced==expected.produced &&
            complete.candidateBranches==expected.candidateBranches &&
            complete.rejectedByRatio==expected.rejectedByRatio);
        const auto finished=readCheckpoint(partial);
        verify("finished checkpoint",finished && finished->status=="completed");
        const auto fingerprints=[&](const std::filesystem::path& file)
        {
            sqlite3* connection=nullptr;
            const auto utf8=file.u8string();
            verify("open comparison DB",sqlite3_open_v2(
                reinterpret_cast<const char*>(utf8.c_str()),&connection,
                SQLITE_OPEN_READONLY,nullptr)==SQLITE_OK);
            sqlite3_stmt* query=nullptr;
            verify("query comparison DB",sqlite3_prepare_v2(connection,
                "SELECT X,Y,Z,K,KPM,XYRatio FROM scannedrange ORDER BY rowid",
                -1,&query,nullptr)==SQLITE_OK);
            std::vector<std::string> values;
            for(int result;(result=sqlite3_step(query))==SQLITE_ROW;)
            {
                std::string record;
                for(int i=0;i<5;++i)
                {
                    record+=reinterpret_cast<const char*>(sqlite3_column_text(query,i));
                    record+='|';
                }
                // SQLite REAL can be serialized with hexadecimal floating
                // precision at the parser level, but sqlite3_column_double
                // equivalence is the stronger test here.
                record+=std::to_string(sqlite3_column_double(query,5));
                values.push_back(record);
            }
            sqlite3_finalize(query);
            sqlite3_close(connection);
            return values;
        };
        verify("resumed results identical to uninterrupted scan",
               fingerprints(partial)==fingerprints(controlPath));
        try
        {
            resumeDatabase(partial);
            throw std::runtime_error("expected completed-scan refusal");
        }
        catch(const std::runtime_error& e)
        {
            verify("completed refusal",std::string(e.what()).find("already completed")!=
                std::string::npos);
        }
        std::filesystem::remove(partial);
        std::filesystem::remove(controlPath);

        // Force a simulated process exception *after* a committed row.
        // The checkpoint must still allow exact recovery on the next run.
        try
        {
            writeDatabase(restartOptions,partial,[&](const Stats& s)
            {
                if(s.finishedX==2)throw std::runtime_error("simulated crash");
            });
            throw std::runtime_error("simulated crash was not triggered");
        }
        catch(const std::runtime_error& e)
        {
            verify("simulated process failure",std::string(e.what())=="simulated crash");
        }
        verify("running state after crash",readCheckpoint(partial)->status=="running");
        std::atomic_bool cancelVerification=true;
        const auto cancelledPrefix=resumeDatabase(partial,{},&cancelVerification);
        verify("resume preflight can be cancelled without writing",
            cancelledPrefix.cancelled && cancelledPrefix.finishedX==2 &&
            readCheckpoint(partial)->stats.finishedX==2);
        // Preserve the exact interrupted source. These modified COPIES have
        // the same row count and checkpoint counters, but must never resume.
        const auto corrupt=std::filesystem::path(argv[1])/"scanner_test_prefix_tampered.db";
        const auto corruptUtf8=[&](){auto u=corrupt.u8string();
            return std::string(reinterpret_cast<const char*>(u.c_str()));};
        for(const char* mutation : {
                "UPDATE scannedrange SET K='999999999999' WHERE rowid=1",
                "UPDATE scannedrange SET XYRatio=-1.123456789 WHERE rowid=1",
                "UPDATE scannedrange SET rowid=-2 WHERE rowid=2;"
                "UPDATE scannedrange SET rowid=2 WHERE rowid=1;"
                "UPDATE scannedrange SET rowid=1 WHERE rowid=-2"})
        {
            std::filesystem::remove(corrupt);
            saveDatabaseCopy(partial,corrupt);
            sqlite3* modified=nullptr;
            verify("open tampered-prefix copy",sqlite3_open_v2(
                corruptUtf8().c_str(),&modified,SQLITE_OPEN_READWRITE,nullptr)==SQLITE_OK);
            verify("mutate committed record without changing row count",
                sqlite3_exec(modified,mutation,nullptr,nullptr,nullptr)==SQLITE_OK);
            sqlite3_close(modified);
            const auto cp=readCheckpoint(corrupt);
            verify("same-count tampered prefix passes count-only metadata check",
                cp && cp->stats.finishedX==2);
            bool refused=false;
            try { static_cast<void>(resumeDatabase(corrupt)); }
            catch(const std::runtime_error& error)
            {
                refused=std::string(error.what()).find("refusing resume")!=
                    std::string::npos;
            }
            verify("refuse modified exact prefix before appending",refused);
            verify("rejected copy not appended",readCheckpoint(corrupt)->stats.finishedX==2);
            std::filesystem::remove(corrupt);
        }
        const auto resumedAfterCrash=resumeDatabase(partial);
        verify("recovery after exception",resumedAfterCrash.finishedX==8 &&
            resumedAfterCrash.produced==expected.produced);
        std::filesystem::remove(partial);

        // A modified counter invalidates the checkpoint and must NEVER be
        // treated as a valid resume point, even if SQLite itself opens.
        writeDatabase(Options{100,90,2,2},partial);
        sqlite3* writable=nullptr;
        const auto pUtf8=partial.u8string();
        verify("open for corruption test",sqlite3_open_v2(
            reinterpret_cast<const char*>(pUtf8.c_str()),&writable,
            SQLITE_OPEN_READWRITE,nullptr)==SQLITE_OK);
        verify("corrupt saved counter",sqlite3_exec(writable,
            "UPDATE scan_info SET saved_rows=saved_rows+1, status='cancelled'",
            nullptr,nullptr,nullptr)==SQLITE_OK);
        sqlite3_close(writable);
        try
        {
            resumeDatabase(partial);
            throw std::runtime_error("expected tampered checkpoint rejection");
        }
        catch(const std::runtime_error& e)
        {
            verify("tampering rejected",std::string(e.what()).find("checkpoint")!=
                std::string::npos);
        }
        std::filesystem::remove(partial);
    }
    std::cout<<"Exact scanner arithmetic, bounds and SQLite output passed\n";
}
