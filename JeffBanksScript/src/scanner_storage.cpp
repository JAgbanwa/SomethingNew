#include "scanner_storage.hpp"
#include "staged_output.hpp"
#ifdef _WIN32
#include "sqlite_windows.hpp"
#else
#include <sqlite3.h>
#endif

#include <bit>
#include <filesystem>
#include <limits>
#include <stdexcept>
#include <string>

namespace sum3::scan
{
namespace
{
struct Database
{
    sqlite3* handle=nullptr;
    ~Database() { if(handle) sqlite3_close(handle); }
};
struct Statement
{
    sqlite3_stmt* handle=nullptr;
    ~Statement() { if(handle) sqlite3_finalize(handle); }
};
void execOrThrow(sqlite3* db,const char* sql)
{
    if(sqlite3_exec(db,sql,nullptr,nullptr,nullptr)!=SQLITE_OK)
        throw std::runtime_error(std::string("SQLite command failed: ")+sqlite3_errmsg(db));
}
void bindString(sqlite3_stmt* stmt,int index,const std::string& value)
{
#ifdef _WIN32
    auto lifetime=sqliteTransient();
#else
    auto lifetime=SQLITE_TRANSIENT;
#endif
    if(sqlite3_bind_text(stmt,index,value.c_str(),-1,lifetime)!=SQLITE_OK)
        throw std::runtime_error("SQLite string binding failed");
}
std::string columnString(sqlite3_stmt* stmt,int column)
{
    const auto* text=sqlite3_column_text(stmt,column);
    if(!text) throw std::runtime_error("Invalid NULL scan checkpoint field");
    return reinterpret_cast<const char*>(text);
}
std::uint64_t columnUnsigned(sqlite3_stmt* stmt,int column)
{
    const auto value=columnString(stmt,column);
    if(value.empty() || value.find_first_not_of("0123456789")!=std::string::npos)
        throw std::runtime_error("Invalid scan checkpoint number");
    return std::stoull(value);
}
std::uint32_t smaller32(std::uint64_t value)
{
    if(value>std::numeric_limits<std::uint32_t>::max())
        throw std::runtime_error("Invalid scan checkpoint: exceeds 32 bits");
    return static_cast<std::uint32_t>(value);
}
void open(sqlite3** db,const std::filesystem::path& file,int flags)
{
    const auto utf8=file.u8string();
    if(sqlite3_open_v2(reinterpret_cast<const char*>(utf8.c_str()),db,flags,nullptr)!=SQLITE_OK)
        throw std::runtime_error("Unable to open SQLite scan database");
    // Another scanner can hold the database writer lock. Do not silently
    // continue with stale metadata or append concurrently.
    sqlite3_busy_timeout(*db,3000);
}
std::optional<Checkpoint> checkpoint(sqlite3* db)
{
    Statement read;
    // Absence of the v8 column is intentional: v7 files can be viewed, but
    // they do not have an atomic, unambiguous restart boundary.
    constexpr const char* query=
        "SELECT start_x,start_y,x_steps,y_steps,branch_checks,"
        "rejected_by_ratio,saved_rows,finished_x,status,schema_version,method "
        "FROM scan_info";
    if(sqlite3_prepare_v2(db,query,-1,&read.handle,nullptr)!=SQLITE_OK)
        return std::nullopt;
    if(sqlite3_step(read.handle)!=SQLITE_ROW) return std::nullopt;
    Checkpoint point;
    point.options.startX=columnUnsigned(read.handle,0);
    point.options.startY=columnUnsigned(read.handle,1);
    point.options.xSteps=smaller32(columnUnsigned(read.handle,2));
    point.options.ySteps=smaller32(columnUnsigned(read.handle,3));
    point.stats.candidateBranches=columnUnsigned(read.handle,4);
    point.stats.rejectedByRatio=columnUnsigned(read.handle,5);
    point.stats.produced=columnUnsigned(read.handle,6);
    point.stats.finishedX=smaller32(columnUnsigned(read.handle,7));
    point.status=columnString(read.handle,8);
    if(columnUnsigned(read.handle,9)!=8)
        throw std::runtime_error("Unsupported scan checkpoint version");
    // Never resume with a different formula/rounding rule under the same
    // database schema. Row-count consistency alone cannot detect this.
    const std::string savedMethod = columnString(read.handle,10);
    if(savedMethod == methodGmpSymmetric)
        point.options.rootMethod=RootMethod::ExactGmpCeiling;
    else if(savedMethod == methodPottusLoopSymmetric)
        point.options.rootMethod=RootMethod::PottusOriginalLoop;
    else
        throw std::runtime_error("Unsupported scan mathematical method; refusing unsafe resume");
    validate(point.options);
    if(point.stats.finishedX>point.options.xSteps ||
       point.stats.candidateBranches !=
           2ULL*point.stats.finishedX*point.options.ySteps ||
       point.stats.rejectedByRatio>point.stats.candidateBranches ||
       point.stats.produced!=point.stats.candidateBranches-point.stats.rejectedByRatio ||
       (point.status!="running" && point.status!="cancelled" && point.status!="completed") ||
       (point.status=="completed" && point.stats.finishedX!=point.options.xSteps))
        throw std::runtime_error("Scan checkpoint is inconsistent; refusing unsafe resume");
    if(sqlite3_step(read.handle)!=SQLITE_DONE)
        throw std::runtime_error("Scan metadata has multiple rows; refusing unsafe resume");
    return point;
}
std::uint64_t rowCount(sqlite3* db)
{
    Statement read;
    if(sqlite3_prepare_v2(db,"SELECT COUNT(*) FROM scannedrange",-1,&read.handle,nullptr)!=SQLITE_OK ||
        sqlite3_step(read.handle)!=SQLITE_ROW)
        throw std::runtime_error("Cannot verify saved scan observations");
    return columnUnsigned(read.handle,0);
}
void storeCheckpoint(sqlite3* db,const Stats& stats,const char* status)
{
    // Updates run in the SAME transaction as every X-row's new observations:
    // a power failure leaves either the whole row + checkpoint or neither.
    Statement statement;
    const char* query="UPDATE scan_info SET branch_checks=?,rejected_by_ratio=?,"
        "saved_rows=?,finished_x=?,status=?";
    if(sqlite3_prepare_v2(db,query,-1,&statement.handle,nullptr)!=SQLITE_OK)
        throw std::runtime_error("Could not update scan checkpoint");
    if(sqlite3_bind_int64(statement.handle,1,static_cast<sqlite3_int64>(stats.candidateBranches))!=SQLITE_OK ||
       sqlite3_bind_int64(statement.handle,2,static_cast<sqlite3_int64>(stats.rejectedByRatio))!=SQLITE_OK ||
       sqlite3_bind_int64(statement.handle,3,static_cast<sqlite3_int64>(stats.produced))!=SQLITE_OK ||
       sqlite3_bind_int64(statement.handle,4,static_cast<sqlite3_int64>(stats.finishedX))!=SQLITE_OK)
        throw std::runtime_error("Could not bind scan checkpoint counters");
    bindString(statement.handle,5,status);
    if(sqlite3_step(statement.handle)!=SQLITE_DONE)
        throw std::runtime_error(std::string("Scan checkpoint update failed: ")+sqlite3_errmsg(db));
}
struct PrefixVerificationCancelled {};
void verifyCommittedPrefix(sqlite3* db,const Checkpoint& saved,
                           const std::atomic_bool* cancel)
{
    // Checkpoint counters alone cannot detect a replaced, reordered or
    // recalculated saved observation. Before resuming, reproduce EVERY
    // committed record using the declared exact method, with constant RAM.
    // The caller owns a BEGIN IMMEDIATE transaction throughout verification
    // and the first appended row; concurrent mutation cannot invalidate it.
    Statement rows;
    const char* sql="SELECT X,Y,Z,K,KPM,XYRatio FROM scannedrange ORDER BY rowid";
    if(sqlite3_prepare_v2(db,sql,-1,&rows.handle,nullptr)!=SQLITE_OK)
        throw std::runtime_error("Cannot verify scan prefix columns; refusing resume");
    if(saved.stats.finishedX==0)
    {
        if(sqlite3_step(rows.handle)!=SQLITE_DONE)
            throw std::runtime_error("Scan prefix is not empty at X row zero; refusing resume");
        return;
    }
    Options prefix=saved.options;
    prefix.xSteps=saved.stats.finishedX;
    const auto compare=[&](const Sample& expected)
    {
        if(cancel && cancel->load(std::memory_order_relaxed))
            throw PrefixVerificationCancelled{};
        if(sqlite3_step(rows.handle)!=SQLITE_ROW)
            throw std::runtime_error("Saved observations are missing or unreadable; refusing resume");
        const std::string* columns[]={&expected.x,&expected.y,&expected.z,&expected.k,&expected.kpm};
        for(int index=0;index<5;++index)
        {
            if(sqlite3_column_type(rows.handle,index)!=SQLITE_TEXT ||
               columnString(rows.handle,index)!=*columns[index])
                throw std::runtime_error("Saved scan record differs from its exact generated value; refusing resume");
        }
        if(sqlite3_column_type(rows.handle,5)!=SQLITE_FLOAT ||
           std::bit_cast<std::uint64_t>(sqlite3_column_double(rows.handle,5))!=
           std::bit_cast<std::uint64_t>(expected.xyRatio))
            throw std::runtime_error("Saved scan XYRatio differs from generated value; refusing resume");
    };
    if(cancel && cancel->load(std::memory_order_relaxed))
        throw PrefixVerificationCancelled{};
    const auto reproduced=generate(prefix,compare,
        [cancel](const Stats&)
        {
            if(cancel && cancel->load(std::memory_order_relaxed))
                throw PrefixVerificationCancelled{};
        });
    if(sqlite3_step(rows.handle)!=SQLITE_DONE ||
       reproduced.candidateBranches!=saved.stats.candidateBranches ||
       reproduced.rejectedByRatio!=saved.stats.rejectedByRatio ||
       reproduced.produced!=saved.stats.produced ||
       reproduced.finishedX!=saved.stats.finishedX)
        throw std::runtime_error("Saved scan prefix/checkpoint does not match exact regeneration; refusing resume");
}

Stats runRows(sqlite3* db,const Options& options,Stats initial,
              const Progress& progress,const std::atomic_bool* cancel,
              bool transactionAlreadyOpen=false)
{
    Statement insert;
    const char* sql="INSERT INTO scannedrange (X,Y,Z,K,KPM,XYRatio) VALUES (?,?,?,?,?,?)";
    if(sqlite3_prepare_v2(db,sql,-1,&insert.handle,nullptr)!=SQLITE_OK)
        throw std::runtime_error("Could not prepare SQLite insertion statement");
    const auto emit=[&](const Sample& s)
    {
        if(sqlite3_reset(insert.handle)!=SQLITE_OK ||
           sqlite3_clear_bindings(insert.handle)!=SQLITE_OK)
            throw std::runtime_error("SQLite statement reset failed");
        bindString(insert.handle,1,s.x);
        bindString(insert.handle,2,s.y);
        bindString(insert.handle,3,s.z);
        bindString(insert.handle,4,s.k);
        bindString(insert.handle,5,s.kpm);
        if(sqlite3_bind_double(insert.handle,6,s.xyRatio)!=SQLITE_OK ||
           sqlite3_step(insert.handle)!=SQLITE_DONE)
            throw std::runtime_error(std::string("SQLite insertion failed: ")+sqlite3_errmsg(db));
    };
    try
    {
        if(!transactionAlreadyOpen)execOrThrow(db,"BEGIN IMMEDIATE");
        const Stats result=generate(options,emit,[&](const Stats& stats)
        {
            // The final X row is marked complete in the same transaction
            // as its observations. A power cut cannot leave a fully scanned
            // database incorrectly labelled as unfinished.
            storeCheckpoint(db,stats,
                stats.finishedX==options.xSteps ? "completed" : "running");
            execOrThrow(db,"COMMIT");
            // Report only durable rows. A callback may throw or request cancel;
            // restart still begins at a provably committed row boundary.
            if(progress)progress(stats);
            execOrThrow(db,"BEGIN IMMEDIATE");
        },cancel,initial.finishedX,initial);
        storeCheckpoint(db,result,result.cancelled?"cancelled":"completed");
        execOrThrow(db,"COMMIT");
        return result;
    }
    catch(...)
    {
        // A previously committed row remains resumable, and the uncommitted
        // current row is automatically discarded.
        sqlite3_exec(db,"ROLLBACK",nullptr,nullptr,nullptr);
        throw;
    }
}
} // namespace

std::optional<Checkpoint> readCheckpoint(const std::filesystem::path& file)
{
    if(file.empty() || !std::filesystem::exists(file))
        throw std::invalid_argument("Scan database not found");
    Database database;
    open(&database.handle,file,SQLITE_OPEN_READONLY);
    auto info=checkpoint(database.handle);
    if(info && rowCount(database.handle)!=info->stats.produced)
        throw std::runtime_error("Scan data/checkpoint row-count mismatch");
    return info;
}

Stats writeDatabase(const Options& options,const std::filesystem::path& newFile,
                    const Progress& onProgress,const std::atomic_bool* cancel)
{
    validate(options);
    if(newFile.empty())throw std::invalid_argument("Choose an output SQLite database");
    if(std::filesystem::exists(newFile))
        throw std::runtime_error("Output already exists: select a NEW path");
    if(newFile.has_parent_path())std::filesystem::create_directories(newFile.parent_path());
    Database database;
    open(&database.handle,newFile,SQLITE_OPEN_READWRITE|SQLITE_OPEN_CREATE);
    execOrThrow(database.handle,"CREATE TABLE scannedrange ("
        "X TEXT NOT NULL,Y TEXT NOT NULL,Z TEXT NOT NULL,K TEXT NOT NULL,"
        "KPM TEXT NOT NULL,XYRatio REAL NOT NULL)");
    execOrThrow(database.handle,"CREATE TABLE scan_info ("
        "start_x TEXT NOT NULL,start_y TEXT NOT NULL,"
        "x_steps INTEGER NOT NULL,y_steps INTEGER NOT NULL,"
        "branch_checks INTEGER NOT NULL,rejected_by_ratio INTEGER NOT NULL,"
        "saved_rows INTEGER NOT NULL,finished_x INTEGER NOT NULL,"
        "status TEXT NOT NULL,method TEXT NOT NULL,schema_version INTEGER NOT NULL)");
    const std::string insert="INSERT INTO scan_info VALUES ('"+
        std::to_string(options.startX)+"','"+std::to_string(options.startY)+"',"+
        std::to_string(options.xSteps)+","+std::to_string(options.ySteps)+
        ",0,0,0,0,'running','"+std::string(methodIdentifier(options.rootMethod))+"',8)";
    execOrThrow(database.handle,insert.c_str());
    return runRows(database.handle,options,Stats{},onProgress,cancel);
}

Stats resumeDatabase(const std::filesystem::path& existingFile,
                     const Progress& onProgress,const std::atomic_bool* cancel)
{
    // Refuse to infer restart progress for v7/third-party files: they might
    // contain half-committed rows. Never add to a completed scan.
    if(existingFile.empty() || !std::filesystem::exists(existingFile))
        throw std::invalid_argument("Database to resume does not exist");
    Database database;
    open(&database.handle,existingFile,SQLITE_OPEN_READWRITE);
    // Acquire the writer lock BEFORE reading the checkpoint. This prevents
    // two processes independently accepting the same restart boundary.
    execOrThrow(database.handle,"BEGIN IMMEDIATE");
    const auto saved=checkpoint(database.handle);
    if(!saved)throw std::runtime_error("No v8 atomic checkpoint; this older database can be viewed but not resumed");
    if(saved->status=="completed" || saved->stats.finishedX==saved->options.xSteps)
        throw std::runtime_error("Scan already completed; refusing to append duplicates");
    if(rowCount(database.handle)!=saved->stats.produced)
        throw std::runtime_error("Recorded observation count differs from checkpoint; refusing unsafe resume");
    try
    {
        verifyCommittedPrefix(database.handle,*saved,cancel);
    }
    catch(const PrefixVerificationCancelled&)
    {
        execOrThrow(database.handle,"ROLLBACK");
        Stats cancelled=saved->stats;
        cancelled.cancelled=true;
        return cancelled;
    }
    return runRows(database.handle,saved->options,saved->stats,onProgress,cancel,true);
}

void saveDatabaseCopy(const std::filesystem::path& source,
                      const std::filesystem::path& destination)
{
    if(source.empty() || destination.empty())
        throw std::invalid_argument("Source and destination SQLite paths are required");
    if(!std::filesystem::exists(source) || !std::filesystem::is_regular_file(source))
        throw std::invalid_argument("Source SQLite database not found");
    if(std::filesystem::exists(destination))
        throw std::invalid_argument("Destination exists; choose a NEW filename to preserve previous data");
    if(destination.has_parent_path())
        std::filesystem::create_directories(destination.parent_path());
    io::StagedOutput staged(destination);
    // Back up into a private, same-directory temporary database. Only the
    // complete, closed SQLite snapshot is published under the user's name.
    {
        Database from,to;
        open(&from.handle,source,SQLITE_OPEN_READONLY);
        open(&to.handle,staged.temporaryPath(),SQLITE_OPEN_READWRITE);
        sqlite3_backup* backup=sqlite3_backup_init(to.handle,"main",from.handle,"main");
        if(!backup)
            throw std::runtime_error(std::string("SQLite backup init: ")+sqlite3_errmsg(to.handle));
        const int result=sqlite3_backup_step(backup,-1);
        const int finished=sqlite3_backup_finish(backup);
        if(result!=SQLITE_DONE || finished!=SQLITE_OK)
            throw std::runtime_error(std::string("SQLite backup failed: ")+sqlite3_errmsg(to.handle));
    }
    staged.publish();
}
} // namespace sum3::scan
