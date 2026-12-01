#include "data.hpp"
#include "scanner_storage.hpp"

#ifdef _WIN32
#include "sqlite_windows.hpp"
#else
#include <sqlite3.h>
#endif

#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

namespace
{
void require(bool condition, const char* message)
{
    if (!condition) throw std::runtime_error(message);
}

void mutate(const std::filesystem::path& path, const char* sql)
{
    sqlite3* database = nullptr;
    const auto utf8 = path.u8string();
    if (sqlite3_open_v2(reinterpret_cast<const char*>(utf8.c_str()),
                        &database, SQLITE_OPEN_READWRITE, nullptr) != SQLITE_OK)
    {
        if (database) sqlite3_close(database);
        throw std::runtime_error("could not open temporary regression fixture");
    }
    const int result = sqlite3_exec(database, sql, nullptr, nullptr, nullptr);
    sqlite3_close(database);
    require(result == SQLITE_OK, "could not mutate temporary fixture");
}

void requireScientificRejection(const std::filesystem::path& path,
                                const sum3::Settings& options,
                                const char* scenario)
{
    try
    {
        (void)sum3::loadDataset(path, options);
    }
    catch (const std::runtime_error& error)
    {
        require(std::string(error.what()).find("scientific integrity failure") !=
                std::string::npos, "scientific rejection has no useful diagnostic");
        return;
    }
    throw std::runtime_error(std::string("scientific viewer silently accepted ") + scenario);
}
}

int main(int argc, char** argv)
{
    if (argc != 2) throw std::invalid_argument("expected CTest build directory");
    const auto path = std::filesystem::path(argv[1]) / "scientific_malformed_rejection.db";
    std::filesystem::remove(path);
    try
    {
        const auto scanned = sum3::scan::writeDatabase({11, 9, 1, 2}, path);
        require(scanned.produced == 4, "unexpected baseline scan population");
        require(sum3::loadDataset(path).vertices.size() == 4,
                "valid scanner data rejected by scientific loader");

        // Z in the fourth observation is not sampled with stride two, so
        // preview must still audit that excluded source row.
        mutate(path, "UPDATE scannedrange SET Z='INVALID' WHERE rowid=4");
        requireScientificRejection(path, {}, "malformed complete data");
        sum3::Settings preview;
        preview.sampleStride = 2;
        preview.previewLowKPerBranch = 0;
        requireScientificRejection(path, preview, "malformed unsampled preview source row");

        // The deliberate parser-fixture compatibility escape hatch remains
        // available to tests, but must never be the scientific default.
        sum3::Settings parserOnly;
        parserOnly.verifyCubicIdentity = false;
        const auto unverified = sum3::loadDataset(path, parserOnly);
        require(unverified.skippedRows == 1 && unverified.vertices.size() == 3,
                "parser-only malformed fixture compatibility changed");

        std::filesystem::remove(path);
        (void)sum3::scan::writeDatabase({11, 9, 1, 2}, path);
        // SQLite REAL columns can store TEXT if it is not convertible.
        // sqlite3_column_double silently returns 0.0 for such a value.
        mutate(path, "UPDATE scannedrange SET XYRatio='not-a-number' WHERE rowid=4");
        requireScientificRejection(path, {}, "non-numeric XYRatio");
        requireScientificRejection(path, preview, "non-numeric XYRatio in unsampled row");

        // An imported SQLite table may lack the scanner's NOT NULL schema.
        // An invalid NULL row must not vanish through a SQL WHERE filter and
        // quietly reduce the apparent scientific source population.
        std::filesystem::remove(path);
        sqlite3* imported = nullptr;
        const auto utf8 = path.u8string();
        require(sqlite3_open_v2(reinterpret_cast<const char*>(utf8.c_str()),
                 &imported, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, nullptr) == SQLITE_OK,
                "cannot create imported database fixture");
        const char* create =
            "CREATE TABLE scannedrange (X TEXT, Y TEXT, Z TEXT, K TEXT, "
            "KPM TEXT, XYRatio REAL);"
            "INSERT INTO scannedrange VALUES ('5','-4','-3','34','1',-1.25);"
            "INSERT INTO scannedrange VALUES ('-5','4','4','3','-1',-1.25);"
            "INSERT INTO scannedrange VALUES ('5','-4','-3','34','1',NULL);";
        const int created = sqlite3_exec(imported, create, nullptr, nullptr, nullptr);
        sqlite3_close(imported);
        require(created == SQLITE_OK, "cannot populate imported database fixture");
        requireScientificRejection(path, {}, "silently filtered NULL source observation");
        requireScientificRejection(path, preview, "silently filtered NULL preview observation");
        require(sum3::loadDataset(path, parserOnly).vertices.size() == 2,
                "parser-only legacy filtered-data behaviour changed");

        std::cout << "Scientific malformed source rejection: PASS\n";
    }
    catch (...)
    {
        std::filesystem::remove(path);
        throw;
    }
    std::filesystem::remove(path);
}
