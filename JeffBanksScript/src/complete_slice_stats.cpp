#include "complete_slice_stats.hpp"
#include "staged_output.hpp"

#ifdef _WIN32
#include "sqlite_windows.hpp"
#else
#include <sqlite3.h>
#endif

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <limits>
#include <stdexcept>
#include <string_view>

namespace sum3::census
{
namespace
{
struct Connection
{
    sqlite3* db = nullptr;
    ~Connection() { if (db) sqlite3_close(db); }
};
struct Statement
{
    sqlite3_stmt* stmt = nullptr;
    ~Statement() { if (stmt) sqlite3_finalize(stmt); }
};

// Normalize a SQLite INTEGER/TEXT decimal without reducing its precision.
// The viewer accepts arbitrary-length decimal integers; so does this census.
struct Decimal
{
    std::string signedText;
    std::string magnitude;
    bool negative = false;
};
Decimal parseDecimal(std::string_view text)
{
    const auto left = text.find_first_not_of(" \t\r\n\v\f");
    if (left == std::string_view::npos) throw std::runtime_error("empty integer");
    text.remove_prefix(left);
    text = text.substr(0, text.find_last_not_of(" \t\r\n\v\f") + 1);
    bool negative = false;
    if (text.front() == '-' || text.front() == '+')
    {
        negative = text.front() == '-';
        text.remove_prefix(1);
    }
    if (text.empty() || text.find_first_not_of("0123456789") != std::string_view::npos)
        throw std::runtime_error("non-decimal integer");
    const auto first = text.find_first_not_of('0');
    const std::string magnitude = first == std::string_view::npos
        ? "0" : std::string(text.substr(first));
    negative = negative && magnitude != "0";
    return {negative ? "-" + magnitude : magnitude, magnitude, negative};
}
std::string cell(sqlite3_stmt* stmt, int index)
{
    const auto* value = sqlite3_column_text(stmt, index);
    if (!value) throw std::runtime_error("NULL field");
    return reinterpret_cast<const char*>(value);
}

double parseRatio(sqlite3_stmt* stmt, int index)
{
    if (sqlite3_column_type(stmt, index) == SQLITE_FLOAT)
    {
        const double value = sqlite3_column_double(stmt, index);
        if (!std::isfinite(value)) throw std::runtime_error("non-finite ratio");
        return value;
    }
    // Unlike SQLite's permissive text -> double coercion, invalid text is
    // malformed, not an unexplained ratio of zero.
    const auto source = cell(stmt, index);
    const char* begin = source.c_str();
    char* end = nullptr;
    const double value = std::strtod(begin, &end);
    if (begin == end || !std::isfinite(value) ||
        std::string_view(end).find_first_not_of(" \t\r\n\v\f") != std::string_view::npos)
        throw std::runtime_error("invalid ratio");
    return value;
}

std::string utf8Path(const std::filesystem::path& path)
{
    const auto name = path.u8string();
    return {reinterpret_cast<const char*>(name.data()), name.size()};
}

std::string quoted(const std::string& text)
{
    std::string result = "\"";
    for (const char character : text)
    {
        if (character == '"') result += '"';
        result += character;
    }
    result += '"';
    return result;
}
}

Summary collect(const std::filesystem::path& database)
{
    Connection conn;
    const std::string filename = utf8Path(database);
    if (sqlite3_open_v2(filename.c_str(), &conn.db, SQLITE_OPEN_READONLY, nullptr) != SQLITE_OK)
        throw std::runtime_error("Cannot open source database read-only: " + filename);
    if (sqlite3_exec(conn.db, "BEGIN", nullptr, nullptr, nullptr) != SQLITE_OK)
        throw std::runtime_error("Cannot start consistent read snapshot");
    Statement query;
    if (sqlite3_prepare_v2(conn.db,
        "SELECT X,Y,Z,K,XYRatio FROM scannedrange ORDER BY rowid",
        -1, &query.stmt, nullptr) != SQLITE_OK)
        throw std::runtime_error(std::string("Cannot read scannedrange: ") + sqlite3_errmsg(conn.db));

    Summary result;
    while (true)
    {
        const int status = sqlite3_step(query.stmt);
        if (status == SQLITE_DONE) break;
        if (status != SQLITE_ROW)
            throw std::runtime_error(std::string("Source database read failed: ") + sqlite3_errmsg(conn.db));
        ++result.inputRows;
        try
        {
            const auto x = parseDecimal(cell(query.stmt, 0));
            const auto y = parseDecimal(cell(query.stmt, 1));
            const auto z = parseDecimal(cell(query.stmt, 2));
            const auto k = parseDecimal(cell(query.stmt, 3));
            const double ratio = parseRatio(query.stmt, 4);
            const bool first = !x.negative && x.magnitude != "0" && y.negative;
            const bool second = x.negative && !y.negative && y.magnitude != "0";
            if (!first && !second)
            {
                ++result.excludedBranches;
                continue;
            }
            auto& branch = result.slices[x.magnitude][second ? 1U : 0U];
            if (branch.count == 0)
            {
                branch.minRatio = ratio;
                branch.maxRatio = ratio;
                branch.minAbsK = k.magnitude;
                branch.x = x.signedText;
                branch.y = y.signedText;
                branch.z = z.signedText;
                branch.k = k.signedText;
            }
            else
            {
                branch.minRatio = std::min(branch.minRatio, ratio);
                branch.maxRatio = std::max(branch.maxRatio, ratio);
                if (MagnitudeLess{}(k.magnitude, branch.minAbsK))
                {
                    branch.minAbsK = k.magnitude;
                    branch.x = x.signedText;
                    branch.y = y.signedText;
                    branch.z = z.signedText;
                    branch.k = k.signedText;
                }
            }
            ++branch.count;
            ++result.eligibleRows;
        }
        catch (const std::runtime_error&)
        {
            // Match the viewer's explicit skip policy for malformed rows;
            // report the count so missing data is never mistaken for zero.
            ++result.malformedRows;
        }
    }
    if (sqlite3_exec(conn.db, "COMMIT", nullptr, nullptr, nullptr) != SQLITE_OK)
        throw std::runtime_error("Cannot finish consistent read snapshot");
    return result;
}

void exportCsv(const Summary& summary, const std::filesystem::path& destination)
{
    // Fail closed rather than silently publishing partial totals with an
    // apparently complete source label. Investigate the source with sum3_audit.
    if (summary.malformedRows != 0)
        throw std::runtime_error("Malformed database rows detected; verify the source with sum3_audit before export");
    if (summary.eligibleRows == 0)
        throw std::runtime_error("No eligible opposite-sign observations to export");
    if (destination.empty() || std::filesystem::exists(destination))
        throw std::invalid_argument("CSV output already exists; refusing to overwrite it");
    io::StagedOutput staged(destination);
    std::ofstream output(staged.temporaryPath(), std::ios::binary | std::ios::out);
    if (!output) throw std::runtime_error("Cannot create CSV output");
    try
    {
        output << "abs_x,branch,observations,minimum_abs_k,witness_x,witness_y,"
                  "witness_z,witness_k,minimum_stored_xyratio,maximum_stored_xyratio\n"
               << std::setprecision(17);
        for (const auto& [absX, pair] : summary.slices)
        {
            for (std::size_t index = 0; index < 2; ++index)
            {
                const auto& branch = pair[index];
                if (!branch.count) continue;
                output << quoted(absX) << ',' << (index == 0 ? "\"(+,-,-)\"" : "\"(-,+,+)\"")
                       << ',' << branch.count << ',' << quoted(branch.minAbsK)
                       << ',' << quoted(branch.x) << ',' << quoted(branch.y)
                       << ',' << quoted(branch.z) << ',' << quoted(branch.k)
                       << ',' << branch.minRatio << ',' << branch.maxRatio << '\n';
            }
        }
        output.flush();
        if (!output) throw std::runtime_error("Unable to finish complete slice census CSV");
        output.close();
        if (!output) throw std::runtime_error("Unable to close complete slice census CSV");
        staged.publish();
    }
    catch (...)
    {
        output.close();
        // StagedOutput cleans only its own temporary file, never another
        // process's published result.
        throw;
    }
}
}
