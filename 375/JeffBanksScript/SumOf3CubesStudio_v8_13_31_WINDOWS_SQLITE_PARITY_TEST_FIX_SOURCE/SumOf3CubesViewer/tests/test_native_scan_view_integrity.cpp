#include "data.hpp"
#include "scanner_storage.hpp"

#ifdef _WIN32
#include "sqlite_windows.hpp"
#else
#include <sqlite3.h>
#endif

#include <filesystem>
#include <stdexcept>
#include <string>
#include <iostream>

namespace
{
void require(bool ok, const char* message)
{
    if (!ok) throw std::runtime_error(message);
}

void modify(const std::filesystem::path& file, const char* sql)
{
    sqlite3* db = nullptr;
    const auto filename = file.u8string();
    if (sqlite3_open_v2(reinterpret_cast<const char*>(filename.c_str()),
                        &db, SQLITE_OPEN_READWRITE, nullptr) != SQLITE_OK)
    {
        if (db) sqlite3_close(db);
        throw std::runtime_error("Could not open local scientific test database");
    }
    const int status = sqlite3_exec(db, sql, nullptr, nullptr, nullptr);
    sqlite3_close(db);
    require(status == SQLITE_OK, "Could not mutate local scientific test database");
}

void expectRejection(const std::filesystem::path& file, const sum3::Settings& settings)
{
    try
    {
        (void)sum3::loadDataset(file, settings);
    }
    catch (const std::runtime_error& error)
    {
        require(std::string(error.what()).find("scientific integrity failure") !=
                    std::string::npos, "Rejected input without integrity diagnostic");
        return;
    }
    throw std::runtime_error("Self-described scanner database accepted a mathematically invalid generated observation");
}
}

int main(int argc, char** argv)
{
    if (argc != 2) throw std::invalid_argument("expected CTest temporary build directory");
    const auto file = std::filesystem::path(argv[1]) / "native_scan_view_integrity.db";
    const auto remake = [&]()
    {
        std::filesystem::remove(file);
        const auto result = sum3::scan::writeDatabase({11, 9, 1, 2}, file);
        require(result.produced == 4, "unexpected scanner fixture population");
    };
    try
    {
        remake();
        require(sum3::loadDataset(file).vertices.size() == 4,
                "valid exact scanner database was rejected");

        // A substituted Z with recomputed K passes the cubic identity and
        // still has a valid (-,+,+) sign triple, but violates minimality.
        modify(file, "UPDATE scannedrange SET Z='8', K='181' WHERE rowid=4");
        sum3::Settings preview;
        preview.sampleStride = 2;
        preview.previewLowKPerBranch = 0;
        expectRejection(file, {});
        expectRejection(file, preview); // row 4 is outside the base preview

        // KPM is part of the authoritative generated observation as well.
        remake();
        modify(file, "UPDATE scannedrange SET KPM='999' WHERE rowid=4");
        expectRejection(file, {});
        expectRejection(file, preview);

        // Keep the equation and correct root while moving a branch outside
        // the scanner's exact strict ratio domain.
        remake();
        // (-11,+1,+11) has the correct Pottus ceiling Z=11 and K=1,
        // but 11/1 is outside the strict cube-root-of-two ratio region.
        modify(file, "UPDATE scannedrange SET X='-11', Y='1', Z='11', K='1', KPM='-10', XYRatio=-11.0 WHERE rowid=4");
        expectRejection(file, {});
        expectRejection(file, preview);

        // Current-method metadata must agree with exact source coordinates.
        remake();
        modify(file, "UPDATE scannedrange SET XYRatio=42.0 WHERE rowid=4");
        expectRejection(file, {});
        expectRejection(file, preview);

        // Rows outside the two scanner sign triples must not disappear from
        // self-described v8 scanner populations without a diagnostic.
        remake();
        modify(file, "UPDATE scannedrange SET X='11', Y='10', Z='1', K='2332', KPM='21', XYRatio=1.1 WHERE rowid=4");
        expectRejection(file, {});
        expectRejection(file, preview);

        // Both supported scanner implementations have the same mathematical
        // output contract, including the "Legacy Original" GMP-seeded loop.
        std::filesystem::remove(file);
        sum3::scan::Options original;
        original.startX = 11;
        original.startY = 9;
        original.xSteps = 1;
        original.ySteps = 2;
        original.rootMethod = sum3::scan::RootMethod::PottusOriginalLoop;
        require(sum3::scan::writeDatabase(original, file).produced == 4,
                "legacy-original scanner did not create expected observations");
        require(sum3::loadDataset(file).vertices.size() == 4,
                "valid legacy-original scanner data rejected");
        modify(file, "UPDATE scannedrange SET Z='8', K='181' WHERE rowid=4");
        expectRejection(file, {});

        remake();
        modify(file, "UPDATE scan_info SET method='unsupported-method'");
        expectRejection(file, {});

        // A damaged current scan must not silently become a historical import.
        // In v8.13.26, a missing 'method' column makes the provenance
        // SELECT fail and bypasses minimal-Z verification. Recompute K for a
        // deliberately wrong Z to make the cubic identity still look valid.
        remake();
        modify(file, "CREATE TABLE scan_info_damaged AS "
                     "SELECT schema_version FROM scan_info; "
                     "DROP TABLE scan_info; "
                     "ALTER TABLE scan_info_damaged RENAME TO scan_info; "
                     "UPDATE scannedrange SET Z='8', K='181' WHERE rowid=4");
        expectRejection(file, {});
        expectRejection(file, preview);

        // A documented older schema is not subject to a method introduced in
        // version 8, provided its observations satisfy cubic/sign integrity.
        modify(file, "UPDATE scan_info SET schema_version=7");
        require(sum3::loadDataset(file).vertices.size() == 4,
                "explicit pre-v8 scan_info was rejected as a damaged v8 scan");

        // An existing provenance table with no readable schema version is
        // damaged, not evidence that a current scan uses a legacy method.
        remake();
        modify(file, "CREATE TABLE scan_info_damaged AS SELECT method FROM scan_info; "
                     "DROP TABLE scan_info; "
                     "ALTER TABLE scan_info_damaged RENAME TO scan_info");
        expectRejection(file, {});

        // A present-but-empty v8 provenance table used to return SQLITE_DONE,
        // silently treating damaged current output as an unrestricted import.
        // Keep a cubic-identity-correct but nonminimal Z to reveal the bypass.
        remake();
        modify(file, "DELETE FROM scan_info; "
                     "UPDATE scannedrange SET Z='8', K='181' WHERE rowid=4");
        expectRejection(file, {});
        expectRejection(file, preview);

        // A missing or non-integer version is damaged provenance, not an
        // explicit pre-v8 schema. Both remain integrity failures.
        remake();
        modify(file, "CREATE TABLE scan_info_damaged AS "
                     "SELECT NULL AS schema_version, method FROM scan_info; "
                     "DROP TABLE scan_info; "
                     "ALTER TABLE scan_info_damaged RENAME TO scan_info; "
                     "UPDATE scannedrange SET Z='8', K='181' WHERE rowid=4");
        expectRejection(file, {});

        remake();
        modify(file, "UPDATE scan_info SET schema_version='not-a-version'; "
                     "UPDATE scannedrange SET Z='8', K='181' WHERE rowid=4");
        expectRejection(file, {});

        remake();
        modify(file, "UPDATE scan_info SET schema_version=9; "
                     "UPDATE scannedrange SET Z='8', K='181' WHERE rowid=4");
        expectRejection(file, {});

        remake();
        modify(file, "UPDATE scan_info SET schema_version=0; "
                     "UPDATE scannedrange SET Z='8', K='181' WHERE rowid=4");
        expectRejection(file, {});

        // Two explicit historical metadata rows are ambiguous provenance.
        // The caller must not accept the first and silently ignore the second.
        remake();
        modify(file, "UPDATE scan_info SET schema_version=7; "
                     "INSERT INTO scan_info SELECT * FROM scan_info; "
                     "UPDATE scannedrange SET Z='8', K='181' WHERE rowid=4");
        expectRejection(file, {});

        // A single well-formed older schema remains a supported import.
        remake();
        modify(file, "UPDATE scan_info SET schema_version=7; "
                     "UPDATE scannedrange SET Z='8', K='181' WHERE rowid=4");
        require(sum3::loadDataset(file).vertices.size() == 4,
                "valid single-row pre-v8 provenance was rejected");

        // Legacy/imported DBs without v8 scanner provenance still permit
        // alternate historic Z methods, subject to cubic and sign checks.
        remake();
        modify(file, "DROP TABLE scan_info; UPDATE scannedrange SET Z='8', K='181' WHERE rowid=4");
        require(sum3::loadDataset(file).vertices.size() == 4,
                "unidentified historical database was incorrectly forced into v8 algorithm");
    }
    catch (...)
    {
        std::filesystem::remove(file);
        throw;
    }
    std::filesystem::remove(file);
    std::cout << "Native v8 scan provenance, Z minimality, ratio and KPM checks: PASS\n";
}
