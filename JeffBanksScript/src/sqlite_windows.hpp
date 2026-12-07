#pragma once
// The supported Windows 10/11 OS includes winsqlite3.dll.  Load the small
// SQLite C API subset at runtime so the viewer does not require vcpkg, a
// third-party import library, or even a Windows SDK SQLite header.
#if !defined(_WIN32)
#error sqlite_windows.hpp is for Windows builds only
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
// Prevent the Windows SDK from defining function-like min/max macros.
// Those macros corrupt std::min/std::max/std::numeric_limits::max uses in
// the scientific data pipeline and cause MSVC C2589 on compilation.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <cstdint>
#include <stdexcept>
#include <string>

struct sqlite3;
struct sqlite3_stmt;
struct sqlite3_backup;
using sqlite3_int64 = long long;
constexpr int SQLITE_OK = 0;
constexpr int SQLITE_ROW = 100;
constexpr int SQLITE_DONE = 101;
constexpr int SQLITE_INTEGER = 1;
constexpr int SQLITE_FLOAT = 2;
constexpr int SQLITE_TEXT = 3;
constexpr int SQLITE_OPEN_READONLY = 0x00000001;
constexpr int SQLITE_OPEN_READWRITE = 0x00000002;
constexpr int SQLITE_OPEN_CREATE = 0x00000004;
inline void (*sqliteTransient())(void*) { return reinterpret_cast<void (*)(void*)>(-1); }

namespace sum3_win_sqlite
{
struct Api
{
    using Open = int (__cdecl *)(const char*, sqlite3**, int, const char*);
    using Close = int (__cdecl *)(sqlite3*);
    using Prepare = int (__cdecl *)(sqlite3*, const char*, int, sqlite3_stmt**, const char**);
    using BindInt64 = int (__cdecl *)(sqlite3_stmt*, int, sqlite3_int64);
    using Step = int (__cdecl *)(sqlite3_stmt*);
    using Finalize = int (__cdecl *)(sqlite3_stmt*);
    using ColumnText = const unsigned char* (__cdecl *)(sqlite3_stmt*, int);
    using ColumnDouble = double (__cdecl *)(sqlite3_stmt*, int);
    using ColumnInt64 = sqlite3_int64 (__cdecl *)(sqlite3_stmt*, int);
    using ColumnType = int (__cdecl *)(sqlite3_stmt*, int);
    using BusyTimeout = int (__cdecl *)(sqlite3*, int);
    using Errmsg = const char* (__cdecl *)(sqlite3*);
    using Exec = int (__cdecl *)(sqlite3*,const char*,int (__cdecl *)(void*,int,char**,char**),void*,char**);
    using BindText = int (__cdecl *)(sqlite3_stmt*,int,const char*,int,void (__cdecl *)(void*));
    using BindDouble = int (__cdecl *)(sqlite3_stmt*,int,double);
    using Reset = int (__cdecl *)(sqlite3_stmt*);
    using ClearBindings = int (__cdecl *)(sqlite3_stmt*);
    using BackupInit = sqlite3_backup* (__cdecl *)(sqlite3*, const char*, sqlite3*, const char*);
    using BackupStep = int (__cdecl *)(sqlite3_backup*, int);
    using BackupFinish = int (__cdecl *)(sqlite3_backup*);

    HMODULE library = nullptr;
    Open open = nullptr;
    Close close = nullptr;
    Prepare prepare = nullptr;
    BindInt64 bindInt64 = nullptr;
    Step step = nullptr;
    Finalize finalize = nullptr;
    ColumnText columnText = nullptr;
    ColumnDouble columnDouble = nullptr;
    ColumnInt64 columnInt64 = nullptr;
    ColumnType columnType = nullptr;
    BusyTimeout busyTimeout = nullptr;
    Errmsg errmsg = nullptr;
    Exec exec = nullptr;
    BindText bindText = nullptr;
    BindDouble bindDouble = nullptr;
    Reset reset = nullptr;
    ClearBindings clearBindings = nullptr;
    BackupInit backupInit = nullptr;
    BackupStep backupStep = nullptr;
    BackupFinish backupFinish = nullptr;

    Api()
    {
        // Search only the Windows system directory, never beside untrusted
        // database files or anywhere in the current working directory.
        library = LoadLibraryExW(L"winsqlite3.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!library)
        {
            throw std::runtime_error(
                "Windows system SQLite (winsqlite3.dll) is unavailable. "
                "Windows 10/11 is required for the dependency-free build.");
        }
        try
        {
            open = require<Open>("sqlite3_open_v2");
            close = require<Close>("sqlite3_close");
            prepare = require<Prepare>("sqlite3_prepare_v2");
            bindInt64 = require<BindInt64>("sqlite3_bind_int64");
            step = require<Step>("sqlite3_step");
            finalize = require<Finalize>("sqlite3_finalize");
            columnText = require<ColumnText>("sqlite3_column_text");
            columnDouble = require<ColumnDouble>("sqlite3_column_double");
            columnInt64 = require<ColumnInt64>("sqlite3_column_int64");
            columnType = require<ColumnType>("sqlite3_column_type");
            busyTimeout = require<BusyTimeout>("sqlite3_busy_timeout");
            errmsg = require<Errmsg>("sqlite3_errmsg");
            exec = require<Exec>("sqlite3_exec");
            bindText = require<BindText>("sqlite3_bind_text");
            bindDouble = require<BindDouble>("sqlite3_bind_double");
            reset = require<Reset>("sqlite3_reset");
            clearBindings = require<ClearBindings>("sqlite3_clear_bindings");
            // Backup is optional so an OS SQLite missing those exports still
            // opens datasets and scans normally. Save Copy reports the missing
            // capability rather than breaking the entire application.
            backupInit = reinterpret_cast<BackupInit>(GetProcAddress(library,"sqlite3_backup_init"));
            backupStep = reinterpret_cast<BackupStep>(GetProcAddress(library,"sqlite3_backup_step"));
            backupFinish = reinterpret_cast<BackupFinish>(GetProcAddress(library,"sqlite3_backup_finish"));
        }
        catch (...)
        {
            FreeLibrary(library);
            library = nullptr;
            throw;
        }
    }
    ~Api()
    {
        if (library) FreeLibrary(library);
    }
    Api(const Api&) = delete;
    Api& operator=(const Api&) = delete;

    template<class T> T require(const char* symbol)
    {
        const auto address = GetProcAddress(library, symbol);
        if (!address)
        {
            throw std::runtime_error(std::string("Windows SQLite symbol missing: ") + symbol);
        }
        return reinterpret_cast<T>(address);
    }
};

inline Api& api()
{
    static Api instance;
    return instance;
}
} // namespace sum3_win_sqlite

// Match the names used by the cross-platform scientific data pipeline.
inline int sqlite3_open_v2(const char* filename, sqlite3** db, int flags, const char* vfs)
{
    return sum3_win_sqlite::api().open(filename, db, flags, vfs);
}
inline int sqlite3_close(sqlite3* db)
{
    return sum3_win_sqlite::api().close(db);
}
inline int sqlite3_prepare_v2(sqlite3* db, const char* sql, int n, sqlite3_stmt** stmt, const char** tail)
{
    return sum3_win_sqlite::api().prepare(db, sql, n, stmt, tail);
}
inline int sqlite3_bind_int64(sqlite3_stmt* stmt, int index, sqlite3_int64 value)
{
    return sum3_win_sqlite::api().bindInt64(stmt, index, value);
}
inline int sqlite3_step(sqlite3_stmt* stmt)
{
    return sum3_win_sqlite::api().step(stmt);
}
inline int sqlite3_finalize(sqlite3_stmt* stmt)
{
    return sum3_win_sqlite::api().finalize(stmt);
}
inline const unsigned char* sqlite3_column_text(sqlite3_stmt* stmt, int column)
{
    return sum3_win_sqlite::api().columnText(stmt, column);
}
inline double sqlite3_column_double(sqlite3_stmt* stmt, int column)
{
    return sum3_win_sqlite::api().columnDouble(stmt, column);
}
// Preview sampling uses SQLite rowid as a signed 64-bit value for stable
// identity and duplicate suppression. Match the Windows SQLite C ABI.
inline sqlite3_int64 sqlite3_column_int64(sqlite3_stmt* stmt, int column)
{
    return sum3_win_sqlite::api().columnInt64(stmt, column);
}
inline int sqlite3_column_type(sqlite3_stmt* stmt, int column)
{
    return sum3_win_sqlite::api().columnType(stmt, column);
}
inline int sqlite3_busy_timeout(sqlite3* db, int milliseconds)
{
    return sum3_win_sqlite::api().busyTimeout(db,milliseconds);
}
inline const char* sqlite3_errmsg(sqlite3* db)
{
    return sum3_win_sqlite::api().errmsg(db);
}

inline int sqlite3_exec(sqlite3* db, const char* sql,
    int (__cdecl *callback)(void*,int,char**,char**),void* ctx,char** error)
{
    return sum3_win_sqlite::api().exec(db,sql,callback,ctx,error);
}
inline int sqlite3_bind_text(sqlite3_stmt* statement,int index,const char* value,
    int length,void (__cdecl *destroy)(void*))
{
    return sum3_win_sqlite::api().bindText(statement,index,value,length,destroy);
}
inline int sqlite3_bind_double(sqlite3_stmt* statement,int index,double value)
{
    return sum3_win_sqlite::api().bindDouble(statement,index,value);
}

inline int sqlite3_reset(sqlite3_stmt* statement)
{
    return sum3_win_sqlite::api().reset(statement);
}
inline int sqlite3_clear_bindings(sqlite3_stmt* statement)
{
    return sum3_win_sqlite::api().clearBindings(statement);
}

inline sqlite3_backup* sqlite3_backup_init(sqlite3* destination,const char* destName,
    sqlite3* source,const char* srcName)
{
    auto* api=&sum3_win_sqlite::api();
    if(!api->backupInit || !api->backupStep || !api->backupFinish)
        throw std::runtime_error("Windows SQLite does not expose online backup API");
    return api->backupInit(destination,destName,source,srcName);
}
inline int sqlite3_backup_step(sqlite3_backup* backup,int pages)
{
    return sum3_win_sqlite::api().backupStep(backup,pages);
}
inline int sqlite3_backup_finish(sqlite3_backup* backup)
{
    return sum3_win_sqlite::api().backupFinish(backup);
}
