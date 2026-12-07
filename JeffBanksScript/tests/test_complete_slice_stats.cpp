#include "complete_slice_stats.hpp"
#include "scanner_storage.hpp"

#ifdef _WIN32
#include "sqlite_windows.hpp"
#else
#include <sqlite3.h>
#endif

#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace
{
void expect(bool success, const char* description)
{
    if (!success) throw std::runtime_error(description);
}
}

int main(int argc, char** argv)
{
    if (argc != 3) throw std::runtime_error("Expected test scratch directory and original database");
    const auto file = std::filesystem::path(argv[1]) / "test_complete_slice_stats.db";
    const auto csv = std::filesystem::path(argv[1]) / "test_complete_slice_stats.csv";
    std::filesystem::remove(file);
    std::filesystem::remove(csv);
    try
    {
        const auto generated = sum3::scan::writeDatabase(
            sum3::scan::Options{3'334'456'000ULL, 3'313'345'000ULL, 20, 20}, file);
        expect(generated.produced == 800, "20x20 grid must produce 800 observations");
        const auto result = sum3::census::collect(file);
        expect(result.inputRows == 800 && result.eligibleRows == 800 &&
               result.malformedRows == 0 && result.excludedBranches == 0 &&
               result.slices.size() == 20, "Complete 20x20 scan slice census");
        std::uint64_t counted = 0;
        for (const auto& [absX, pair] : result.slices)
        {
            (void)absX;
            expect(pair[0].count == 20 && pair[1].count == 20,
                   "Each slice has both branches and 20 positions per branch");
            for (const auto& branch : pair)
            {
                counted += branch.count;
                expect(!branch.minAbsK.empty() && !branch.x.empty() &&
                       branch.minRatio <= branch.maxRatio,
                       "Each observed branch has a witness and ordered stored ratio bounds");
            }
        }
        expect(counted == 800, "Census counts all saved observations");
        sum3::census::exportCsv(result, csv);
        // Scope the file handle: Windows does not allow deleting a file while
        // std::ifstream still has it open. POSIX tolerated the old test bug.
        {
            std::ifstream stream(csv);
            expect(bool(stream), "CSV output readable");
            std::string line;
            int lines = 0;
            while (std::getline(stream, line)) ++lines;
            expect(lines == 41, "CSV emits one header and 40 observed branch rows");
        }
        bool blockedOverwrite = false;
        try {sum3::census::exportCsv(result, csv);}
        catch (const std::invalid_argument&) {blockedOverwrite = true;}
        expect(blockedOverwrite, "Existing scientific exports must not be overwritten");

        // Exercise the branch and malformed accounting independently of the
        // generator. No source observations are rewritten.
        sqlite3* db = nullptr;
        const auto filename = file.string();
        expect(sqlite3_open_v2(filename.c_str(), &db, SQLITE_OPEN_READWRITE, nullptr) == SQLITE_OK,
               "Open scratch fixture for test injection");
        const char* extra =
            "INSERT INTO scannedrange (X,Y,Z,K,KPM,XYRatio) VALUES "
            "('5','5','1','251','10',1.0),"
            "('?', '-2','3','4','0',-1.1),"
            "('3334456000','-3313345000','7','-9999999999999999999999999999999999999999999','0',-1.01);";
        expect(sqlite3_exec(db, extra, nullptr, nullptr, nullptr) == SQLITE_OK,
               "Inject excluded / invalid / large integer rows");
        sqlite3_close(db);
        const auto modified = sum3::census::collect(file);
        expect(modified.inputRows == 803 && modified.eligibleRows == 801 &&
               modified.malformedRows == 1 && modified.excludedBranches == 1,
               "Malformed and excluded rows are separately accounted for");
        bool rejectsMalformedExport = false;
        try { sum3::census::exportCsv(modified, csv.string() + ".bad"); }
        catch (const std::runtime_error&) { rejectsMalformedExport = true; }
        expect(rejectsMalformedExport, "Do not silently export incomplete results from a malformed source");
        const auto& branch = modified.slices.at("3334456000")[0];
        expect(branch.count == 21 && !branch.minAbsK.empty(),
               "Huge signed K stays exact without truncation to float64");

        const auto legacy = sum3::census::collect(std::filesystem::path(argv[2]));
        expect(legacy.inputRows == 205160 && legacy.eligibleRows == 205160 &&
               legacy.slices.size() == 995 && legacy.malformedRows == 0,
               "Legacy source census covers all original observations");
        std::filesystem::remove(file);
        std::filesystem::remove(csv);
        return 0;
    }
    catch (const std::exception& error)
    {
        // Report the actual failing assertion on MSVC rather than allowing
        // std::terminate/abort to surface as an opaque 0xc0000409 fast-fail.
        std::cerr << "Complete slice census test failed: " << error.what() << '\n';
        std::error_code ignored;
        std::filesystem::remove(file, ignored);
        std::filesystem::remove(csv, ignored);
        return 1;
    }
    catch (...)
    {
        std::cerr << "Complete slice census test failed: unknown exception\n";
        std::error_code ignored;
        std::filesystem::remove(file, ignored);
        std::filesystem::remove(csv, ignored);
        return 1;
    }
}
