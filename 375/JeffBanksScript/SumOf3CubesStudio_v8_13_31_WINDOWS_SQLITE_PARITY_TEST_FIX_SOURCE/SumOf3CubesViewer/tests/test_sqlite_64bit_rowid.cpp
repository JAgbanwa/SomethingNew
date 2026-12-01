// Regression test for the Win32 system-SQLite adapter used by the viewer.
// Rowid-based preview selection must not truncate a 64-bit row identifier.
#ifdef _WIN32
#include "sqlite_windows.hpp"
#else
#include <sqlite3.h>
#endif

#include <iostream>

int main()
{
    sqlite3* database = nullptr;
    const int flags = SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE;
    if (sqlite3_open_v2(":memory:", &database, flags, nullptr) != SQLITE_OK)
    {
        std::cerr << "Unable to open SQLite regression database\n";
        if (database) sqlite3_close(database);
        return 1;
    }

    constexpr sqlite3_int64 expected = 5'000'000'123LL;
    const char* sql = "CREATE TABLE items (value TEXT);"
                      "INSERT INTO items (rowid,value) VALUES (5000000123,'test');";
    if (sqlite3_exec(database, sql, nullptr, nullptr, nullptr) != SQLITE_OK)
    {
        std::cerr << "Unable to prepare 64-bit SQLite rowid fixture\n";
        sqlite3_close(database);
        return 1;
    }

    sqlite3_stmt* statement = nullptr;
    const bool prepared = sqlite3_prepare_v2(database,
        "SELECT rowid FROM items", -1, &statement, nullptr) == SQLITE_OK;
    bool okay = false;
    if (prepared && sqlite3_step(statement) == SQLITE_ROW)
    {
        okay = sqlite3_column_int64(statement, 0) == expected &&
               sqlite3_step(statement) == SQLITE_DONE;
    }
    if (statement) sqlite3_finalize(statement);
    sqlite3_close(database);
    if (!okay)
    {
        std::cerr << "SQLite 64-bit rowid adapter mismatch\n";
        return 1;
    }
    std::cout << "SQLite 64-bit rowid adapter: passed\n";
    return 0;
}
