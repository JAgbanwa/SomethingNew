#include "data.hpp"
#include "exact_k_scale.hpp"
#include "scanner_core.hpp"

#ifdef _WIN32
#include "sqlite_windows.hpp"
#else
#include <sqlite3.h>
#endif

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <iomanip>
#include <limits>
#include <map>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <gmpxx.h>
#include <utility>

namespace sum3
{
namespace
{
struct Integer
{
    std::string text;
    std::string magnitude;
    bool negative = false;
    double number = 0.0;
};

// Python int() accepts arbitrarily large integers. Store a canonical exact
// decimal representation for inspection and slice ordering, then separately
// convert to float64 for the same numerical plot operations as numpy.
Integer parseInteger(std::string_view value)
{
    const auto first = value.find_first_not_of(" \t\r\n\v\f");
    if (first == std::string_view::npos)
    {
        throw std::runtime_error("empty integer");
    }
    value.remove_prefix(first);
    const auto end = value.find_last_not_of(" \t\r\n\v\f");
    value = value.substr(0, end + 1);

    bool negative = false;
    if (value.front() == '-' || value.front() == '+')
    {
        negative = value.front() == '-';
        value.remove_prefix(1);
    }
    if (value.empty())
    {
        throw std::runtime_error("invalid integer");
    }
    for (char c : value)
    {
        if (c < '0' || c > '9')
        {
            throw std::runtime_error("invalid integer");
        }
    }
    const auto significant = value.find_first_not_of('0');
    const std::string magnitude = significant == std::string_view::npos
        ? "0" : std::string(value.substr(significant));
    negative = negative && magnitude != "0";
    const std::string text = negative ? "-" + magnitude : magnitude;
    const double number = std::strtod(text.c_str(), nullptr);
    if (!std::isfinite(number))
    {
        throw std::runtime_error("integer exceeds float64 plot range");
    }
    return {text, magnitude, negative, number};
}

struct IntegerLess
{
    bool operator()(const std::string& left, const std::string& right) const
    {
        return left.size() < right.size() ||
            (left.size() == right.size() && left < right);
    }
};

// Compare canonical signed integer values without converting them to
// floating point. Sorting TEXT Y lexicographically changes capped/scientific
// point populations, for example positive Y=10 sorts before Y=9.
bool signedIntegerLess(const Integer& left, const Integer& right)
{
    if (left.negative != right.negative) return left.negative;
    const IntegerLess magnitudeLess;
    return left.negative
        ? magnitudeLess(right.magnitude, left.magnitude)
        : magnitudeLess(left.magnitude, right.magnitude);
}

std::uint8_t byteColor(double value)
{
    // Quantization only affects GPU color storage, never scientific metadata.
    return static_cast<std::uint8_t>(std::lround(std::clamp(value, 0.0, 1.0) * 255.0));
}

// Normalize X/Y within an |X| slice without first rounding huge integer
// ratios to IEEE-754. X is constant within the slice, so for |Y| in
// [yMin,yMax] the exact unit coordinate is
// ((Y-yMin)*yMax) / (Y*(yMax-yMin)). All numerator/denominator operations
// remain GMP integers, including for older datasets with huge text values.
double exactLocalRatioFraction(const std::string& yText,
                               const std::string& minText,
                               const std::string& maxText)
{
    if (minText == maxText) return 0.5;
    const mpz_class y(yText), minimum(minText), maximum(maxText);
    if (minimum <= 0 || y < minimum || y > maximum)
        throw std::runtime_error("invalid local ratio Y extrema");
    mpq_class fraction((y - minimum) * maximum,
                       y * (maximum - minimum));
    fraction.canonicalize();
    return std::clamp(fraction.get_d(), 0.0, 1.0);
}

mpq_class exactNegativeMagnitudeRatio(const std::string& x,
                                      const std::string& y)
{
    mpq_class ratio(-mpz_class(x), mpz_class(y));
    ratio.canonicalize();
    return ratio;
}

struct RawRow
{
    Integer x, y, z, k;
    std::string absX;
    double xyRatio = 0.0;
    double mirroredK = 0.0;
    bool firstBranch = false;
    bool validBranch = false;
    sqlite3_int64 rowId = -1; // preview only: rowid is unique within a SQLite source
};

struct SqliteConnection
{
    sqlite3* handle = nullptr;
    ~SqliteConnection() { if (handle) sqlite3_close(handle); }
};
struct SqliteStatement
{
    sqlite3_stmt* handle = nullptr;
    ~SqliteStatement() { if (handle) sqlite3_finalize(handle); }
};

std::string columnString(sqlite3_stmt* statement, int column)
{
    const auto* text = sqlite3_column_text(statement, column);
    if (!text) throw std::runtime_error("NULL numeric field");
    return reinterpret_cast<const char*>(text);
}

// Preview calibration only needs the exact two order-statistic values at
// p99. Retaining the largest ~1% of canonical decimal K magnitudes avoids
// loading the entire reference dataset into memory.
void retainLargest(std::vector<std::string>& top, std::size_t capacity,
                   const std::string& magnitude)
{
    const auto greater = [](const std::string& a, const std::string& b)
    {
        return exact::decimalLess(b, a); // smallest magnitude at heap front
    };
    if (top.size() < capacity)
    {
        top.push_back(magnitude);
        std::push_heap(top.begin(), top.end(), greater);
    }
    else if (exact::decimalLess(top.front(), magnitude))
    {
        std::pop_heap(top.begin(), top.end(), greater);
        top.back() = magnitude;
        std::push_heap(top.begin(), top.end(), greater);
    }
}

mpq_class percentile99FromTail(std::vector<std::string>& top, std::size_t count)
{
    if (!count) return 1;
    const std::size_t position = (count - 1) * 99;
    const std::size_t lower = position / 100;
    const std::size_t upper = lower + (position % 100 != 0);
    std::sort(top.begin(), top.end(), exact::decimalLess);
    const std::size_t offset = count - top.size();
    if (lower < offset || upper >= count)
        throw std::runtime_error("internal exact percentile tail capacity error");
    return exact::percentile99FromRanks(top[lower - offset],
                                        top[upper - offset], count);
}

// Full-mode rows are already owned by the loader. Keep only pointers to their
// original canonical K texts; do not duplicate millions of large integers.
mpq_class percentile99FromRows(std::vector<const std::string*>& values)
{
    if (values.empty()) return 1;
    const std::size_t position = (values.size() - 1) * 99;
    const std::size_t lower = position / 100;
    const std::size_t upper = lower + (position % 100 != 0);
    const auto less = [](const std::string* a, const std::string* b)
    {
        return exact::decimalLess(*a, *b);
    };
    std::nth_element(values.begin(), values.begin() + lower, values.end(), less);
    const std::string low = *values[lower];
    std::string high = low;
    if (upper != lower)
    {
        std::nth_element(values.begin(), values.begin() + upper, values.end(), less);
        high = *values[upper];
    }
    return exact::percentile99FromRanks(low, high, values.size());
}

class ScientificIntegrityError final : public std::runtime_error
{
public:
    using std::runtime_error::runtime_error;
};

// Only files explicitly identifying themselves as current (schema v8) Studio
// scans are bound to Pottus's exact Z-selection and strict ratio gate. Old
// imported/legacy databases may use different scanning methods, so their
// cubic identities remain checked without falsely asserting v8 provenance.
bool hasCurrentScanProvenance(sqlite3* database)
{
    SqliteStatement statement;
    constexpr const char* sql = "SELECT schema_version, method FROM scan_info";
    if (sqlite3_prepare_v2(database, sql, -1, &statement.handle, nullptr) != SQLITE_OK)
    {
        // Do not mistake a DAMAGED current scan for an unprovenanced import.
        // Previously, deleting the `method` column from a schema-v8 scan
        // silently disabled its minimal-Z and strict-ratio verification.
        // A genuinely historical source without scan_info remains supported.
        SqliteStatement exists;
        if (sqlite3_prepare_v2(database,
                "SELECT 1 FROM sqlite_master WHERE name='scan_info'",
                -1, &exists.handle, nullptr) != SQLITE_OK)
            throw ScientificIntegrityError(
                "scientific integrity failure: cannot inspect scanner provenance");
        const int found = sqlite3_step(exists.handle);
        if (found == SQLITE_DONE) return false; // No scanner provenance.
        if (found != SQLITE_ROW)
            throw ScientificIntegrityError(
                "scientific integrity failure: cannot inspect scanner provenance table");

        SqliteStatement versionQuery;
        if (sqlite3_prepare_v2(database, "SELECT schema_version FROM scan_info",
                -1, &versionQuery.handle, nullptr) != SQLITE_OK)
            throw ScientificIntegrityError(
                "scientific integrity failure: malformed scanner provenance schema; run sum3_audit");
        const int versionStatus = sqlite3_step(versionQuery.handle);
        if (versionStatus != SQLITE_ROW ||
            sqlite3_column_type(versionQuery.handle, 0) != SQLITE_INTEGER)
            throw ScientificIntegrityError(
                "scientific integrity failure: unreadable scanner schema version; run sum3_audit");
        const auto previousVersion = sqlite3_column_int64(versionQuery.handle, 0);
        if (sqlite3_step(versionQuery.handle) != SQLITE_DONE)
            throw ScientificIntegrityError(
                "scientific integrity failure: ambiguous scanner provenance; run sum3_audit");
        if (previousVersion >= 1 && previousVersion < 8) return false; // Explicitly older schema.
        throw ScientificIntegrityError(
            "scientific integrity failure: v8 scanner method column missing or unreadable; run sum3_audit");
    }
    const int status = sqlite3_step(statement.handle);
    // A present scan_info table with zero rows is corrupt, NOT a historical
    // source. Returning false here used to disable all current-Z checks.
    if (status != SQLITE_ROW ||
        sqlite3_column_type(statement.handle, 0) != SQLITE_INTEGER)
        throw ScientificIntegrityError(
            "scientific integrity failure: missing or invalid scanner schema version; run sum3_audit");
    const auto version = sqlite3_column_int64(statement.handle, 0);
    if (version < 1 || version > 8)
        throw ScientificIntegrityError(
            "scientific integrity failure: unsupported scanner schema version; run sum3_audit");
    if (version < 8)
    {
        if (sqlite3_step(statement.handle) != SQLITE_DONE)
            throw ScientificIntegrityError(
                "scientific integrity failure: ambiguous historical scanner provenance; run sum3_audit");
        return false; // A single explicit historical version is supported.
    }
    if (sqlite3_column_type(statement.handle, 1) != SQLITE_TEXT)
        throw ScientificIntegrityError("scientific integrity failure: missing v8 scanner method");
    const std::string method = columnString(statement.handle, 1);
    if (method != scan::methodGmpSymmetric &&
        method != scan::methodPottusLoopSymmetric)
    {
        throw ScientificIntegrityError(
            "scientific integrity failure: unsupported v8 scanner method; run sum3_audit");
    }
    if (sqlite3_step(statement.handle) != SQLITE_DONE)
        throw ScientificIntegrityError(
            "scientific integrity failure: ambiguous v8 scanner provenance; run sum3_audit");
    return true;
}

RawRow parseRawRow(sqlite3_stmt* statement, bool verifyCubicIdentity,
                   bool verifyNativeScannerContract)
{
    // SQLite converts a non-numeric TEXT value to 0.0 through
    // sqlite3_column_double(). Reject that conversion in scientific mode;
    // otherwise malformed source metadata appears as a genuine ratio.
    const int ratioType = sqlite3_column_type(statement, 0);
    if (verifyCubicIdentity && ratioType != SQLITE_FLOAT &&
        ratioType != SQLITE_INTEGER)
    {
        throw ScientificIntegrityError(
            "scientific integrity failure: XYRatio is not a numeric SQLite value; "
            "run sum3_audit against the source database");
    }
    const double ratio = sqlite3_column_double(statement, 0);
    if (!std::isfinite(ratio)) throw std::runtime_error("nonfinite XYRatio");
    RawRow row;
    row.xyRatio = ratio;
    row.k = parseInteger(columnString(statement, 1));
    row.x = parseInteger(columnString(statement, 2));
    row.y = parseInteger(columnString(statement, 3));
    row.z = parseInteger(columnString(statement, 4));
    const bool positiveXNegativeY = !row.x.negative && row.x.magnitude != "0" &&
        row.y.negative;
    const bool negativeXPositiveY = row.x.negative && !row.y.negative &&
        row.y.magnitude != "0";
    if (positiveXNegativeY || negativeXPositiveY)
    {
        // A branch is the FULL sign triple, not merely the signs of X/Y.
        // Otherwise a valid imported cubic identity with the wrong Z sign
        // is silently plotted and counted under a false +-- / -++ label.
        const bool matchingZ = row.z.magnitude != "0" &&
            (positiveXNegativeY ? row.z.negative : !row.z.negative);
        if (!matchingZ)
        {
            if (verifyCubicIdentity)
            {
                throw ScientificIntegrityError(
                    "scientific integrity failure: Z sign does not match "
                    "the requested +-- or -++ branch at X=" + row.x.text +
                    ", Y=" + row.y.text + ", Z=" + row.z.text +
                    "; run sum3_audit against the source database");
            }
            // Parser-only regression fixtures intentionally retain the old
            // X/Y-only grouping when scientific verification is disabled.
            // That mode is explicitly marked unverified and is not offered
            // as a normal UI setting; preserve its historical test contract.
        }
        row.firstBranch = positiveXNegativeY;
        row.validBranch = true;
    }
    if (verifyNativeScannerContract && !row.validBranch)
    {
        throw ScientificIntegrityError(
            "scientific integrity failure: v8 scanner record has unsupported "
            "sign branch at X=" + row.x.text + ", Y=" + row.y.text +
            ", Z=" + row.z.text + "; run sum3_audit");
    }
    if (row.validBranch)
    {
        if (verifyCubicIdentity)
        {
            // The stored decimal fields, not floating-point projection data,
            // are the authoritative scientific record. Do not show a fabricated
            // solution as an observation. Historical methods may have distinct
            // root selection, but MUST still satisfy their cubic identities.
            const mpz_class x(row.x.text), y(row.y.text), z(row.z.text);
            const mpz_class computedK=x*x*x+y*y*y+z*z*z;
            if (computedK != mpz_class(row.k.text))
            {
                throw ScientificIntegrityError(
                    "scientific integrity failure: stored K != X^3+Y^3+Z^3 "
                    "at X=" + row.x.text + ", Y=" + row.y.text +
                    ", Z=" + row.z.text + ", stored K=" + row.k.text +
                    ", computed K=" + computedK.get_str() +
                    "; run sum3_audit against the source database");
            }
            if (verifyNativeScannerContract)
            {
                // The scanner's exact mathematical rule, independently
                // checked from stored integers. Cubic identity alone does
                // NOT prove the chosen Z is the least integer with K >= 0.
                const mpz_class priorZ = z - 1;
                const mpz_class priorK = x*x*x + y*y*y + priorZ*priorZ*priorZ;
                const mpz_class absX = abs(x), absY = abs(y);
                if (computedK < 0 || priorK >= 0 || absX <= absY ||
                    absX*absX*absX >= 2*absY*absY*absY)
                {
                    throw ScientificIntegrityError(
                        "scientific integrity failure: v8 scan Z does not satisfy "
                        "Pottus minimal nonnegative K / strict XY ratio at X=" +
                        row.x.text + ", Y=" + row.y.text + ", Z=" + row.z.text +
                        "; run sum3_audit against the source database");
                }
                // KPM is a stored scientific field, not a display-only
                // convenience. Reject self-described scans whose value has
                // been changed independently of X and Y.
                const mpz_class storedKpm(
                    parseInteger(columnString(statement, 6)).text);
                if (storedKpm != x+y)
                {
                    throw ScientificIntegrityError(
                        "scientific integrity failure: v8 scan KPM != X+Y at X=" +
                        row.x.text + ", Y=" + row.y.text +
                        "; run sum3_audit against the source database");
                }
                const double expectedRatio = -std::fabs(row.x.number) /
                    std::fabs(row.y.number);
                if (std::bit_cast<std::uint64_t>(row.xyRatio) !=
                    std::bit_cast<std::uint64_t>(expectedRatio))
                {
                    throw ScientificIntegrityError(
                        "scientific integrity failure: v8 scan XYRatio differs "
                        "from the scanner's stored approximation at X=" +
                        row.x.text + ", Y=" + row.y.text +
                        "; run sum3_audit against the source database");
                }
            }
        }
        row.absX = row.x.magnitude;
        row.mirroredK = row.firstBranch ? row.k.number : -row.k.number;
    }
    return row;
}

std::string negatedText(const Integer& value)
{
    if (value.text == "0") return "0";
    return value.negative ? value.magnitude : "-" + value.magnitude;
}

bool withinAbsKThreshold(const Integer& k, long long threshold)
{
    // A near-zero residual is defined by |K|, not the signed comparison
    // K < threshold (which marked *every* large negative K as a discovery).
    if (threshold < 0) return false;
    const IntegerLess less;
    const std::string limit = std::to_string(threshold);
    return less(k.magnitude, limit);
}

void extendBounds(Bounds& bounds, const PointVertex& v, bool first)
{
    const float coords[3]{v.x, v.y, v.z};
    for (int i = 0; i < 3; ++i)
    {
        if (first)
        {
            bounds.minimum[i] = coords[i];
            bounds.maximum[i] = coords[i];
        }
        else
        {
            bounds.minimum[i] = std::min(bounds.minimum[i], coords[i]);
            bounds.maximum[i] = std::max(bounds.maximum[i], coords[i]);
        }
    }
}
}

Dataset loadDataset(const std::filesystem::path& databasePath, const Settings& settings)
{
    if (settings.maxPoints == 0 || settings.maxPoints > 30'000'000 ||
        settings.sampleStride == 0 || settings.sampleStride > 10000 ||
        settings.previewLowKPerBranch > 1024 ||
        settings.excludeAboveMaxKPercent <= 0.0 ||
        settings.excludeAboveMaxKPercent > 1.0 ||
        !std::isfinite(settings.excludeAboveMaxKPercent) ||
        !std::isfinite(settings.sliceSpacing) || settings.sliceSpacing <= 0.0 ||
        !std::isfinite(settings.xyWidth) || settings.xyWidth <= 0.0 ||
        !std::isfinite(settings.kHeight) || settings.kHeight <= 0.0 ||
        settings.xyWidth > std::numeric_limits<float>::max() ||
        settings.kHeight > std::numeric_limits<float>::max())
    {
        throw std::runtime_error("invalid dataset settings");
    }

    SqliteConnection connection;
    const auto utf8Path = databasePath.u8string();
    // SQLITE_OPEN_READONLY guarantees the viewer never creates or mutates DB.
    if (sqlite3_open_v2(reinterpret_cast<const char*>(utf8Path.c_str()), &connection.handle,
            SQLITE_OPEN_READONLY, nullptr) != SQLITE_OK)
    {
        throw std::runtime_error("unable to open database read only: " + databasePath.string());
    }

    const bool verifyNativeScannerContract = settings.verifyCubicIdentity &&
        hasCurrentScanProvenance(connection.handle);

    // Full mode retains the Python query, ordering and limit. Preview mode
    // samples each signed branch independently in insertion order, but uses
    // complete-dataset statistics for scientific coordinate calibration.
    // Two streaming passes (one for max |K|, one after its optional cutoff)
    // give the exact full-data p99 and |X| slice indices with bounded RAM.
    // In verified scientific mode, malformed NULL observations must reach
    // parseRawRow so they are rejected. Silently filtering them with WHERE
    // would make a corrupted source appear to contain fewer observations.
    // Only the explicitly unverified parser-compatibility mode preserves
    // the historical NULL-filtered selection semantics.
    constexpr const char* legacyNonNullFilter =
        "WHERE XYRatio IS NOT NULL AND K IS NOT NULL AND X IS NOT NULL "
        "AND Y IS NOT NULL AND Z IS NOT NULL ";
    const std::string columnSelection = verifyNativeScannerContract
        ? "SELECT XYRatio, K, X, Y, Z, rowid, KPM FROM scannedrange "
        : "SELECT XYRatio, K, X, Y, Z, rowid FROM scannedrange ";
    const std::string fullQuery =
        columnSelection +
        (settings.verifyCubicIdentity ? "" : legacyNonNullFilter) +
        // X is TEXT and SQLite ABS(X) converts it to float64; adjacent
        // magnitudes above 2^53 then compare equal and can reorder slices.
        // Scanner decimal strings are canonical. Numeric signed Y ordering
        // must be exact as well: SQLite TEXT Y ASC orders '10' before '9',
        // which changes the selected observation set under LIMIT.
        // Negative Y sorts in reversed magnitude order, then positive Y in
        // forward magnitude order. SQLite's string LENGTH/CASE are exact.
        "ORDER BY LENGTH(LTRIM(X, '-')) ASC, LTRIM(X, '-') ASC, "
        "CASE WHEN SUBSTR(Y,1,1)='-' THEN 0 ELSE 1 END ASC, "
        "CASE WHEN SUBSTR(Y,1,1)='-' THEN LENGTH(SUBSTR(Y,2)) END DESC, "
        "CASE WHEN SUBSTR(Y,1,1)='-' THEN SUBSTR(Y,2) END DESC, "
        "CASE WHEN SUBSTR(Y,1,1)!='-' THEN LENGTH(Y) END ASC, "
        "CASE WHEN SUBSTR(Y,1,1)!='-' THEN Y END ASC LIMIT ?";
    const std::string previewQuery =
        columnSelection +
        (settings.verifyCubicIdentity ? "" : legacyNonNullFilter) +
        "ORDER BY rowid";
    const bool preview = settings.sampleStride > 1;
    if (preview && sqlite3_exec(connection.handle, "BEGIN", nullptr, nullptr, nullptr) != SQLITE_OK)
        throw std::runtime_error("Cannot begin consistent preview snapshot");
    SqliteStatement statement;
    if (sqlite3_prepare_v2(connection.handle,
            preview ? previewQuery.c_str() : fullQuery.c_str(),
            -1, &statement.handle, nullptr) != SQLITE_OK)
        throw std::runtime_error(std::string("SQL prepare: ") + sqlite3_errmsg(connection.handle));
    if (!preview)
        sqlite3_bind_int64(statement.handle, 1, static_cast<sqlite3_int64>(settings.maxPoints));

    Dataset output;
    output.verticalMapping = settings.verticalMapping;
    output.cubicIdentityChecksEnabled = settings.verifyCubicIdentity;
    output.sampleStride = settings.sampleStride;
    output.sliceSpacing = settings.sliceSpacing;
    output.xyWidth = settings.xyWidth;
    std::vector<RawRow> rows;
    std::array<std::size_t, 2> branchOrdinals{};
    std::vector<sqlite3_int64> sampledRowIds;
    // For science previews, preserve exact rare observations even if the
    // deterministic 1-in-N sample misses them. Bounded independently per sign
    // branch, so an extreme on one branch cannot evict the other branch.
    std::array<std::vector<RawRow>, 2> lowestKPerBranch;
    const IntegerLess magnitudeLess;
    const auto betterK = [&](const RawRow& a, const RawRow& b)
    {
        if (a.k.magnitude != b.k.magnitude)
            return magnitudeLess(a.k.magnitude, b.k.magnitude);
        return a.rowId < b.rowId; // stable, deterministic tie breaker
    };
    if (preview)
        for (auto& heap : lowestKPerBranch) heap.reserve(settings.previewLowKPerBranch);
    std::size_t selectedCandidates = 0;
    std::size_t populationCount = 0;
    std::string maximumAbsKExact = "0";
    const auto updateMaxK = [&](const RawRow& row)
    {
        if (exact::decimalLess(maximumAbsKExact, row.k.magnitude))
            maximumAbsKExact = row.k.magnitude;
        output.maximumAbsK = std::max(output.maximumAbsK, std::fabs(row.k.number));
    };

    while (true)
    {
        const int status = sqlite3_step(statement.handle);
        if (status == SQLITE_DONE) break;
        if (status != SQLITE_ROW)
            throw std::runtime_error(std::string("SQL query: ") + sqlite3_errmsg(connection.handle));
        bool selected = selectedCandidates < settings.maxPoints;
        if (preview)
        {
            // The branch-stratified selection schedule includes malformed
            // candidates, as in v8.4; source rowid parity never chooses a sign.
            const auto xText = columnString(statement.handle, 2);
            const auto first = xText.find_first_not_of(" \t\r\n\v\f");
            const auto stratum = (first != std::string::npos && xText[first] == '-') ? 1U : 0U;
            selected = selected && (branchOrdinals[stratum]++ % settings.sampleStride == 0);
        }
        if (selected) ++selectedCandidates;
        if (!preview && !selected) break;
        try
        {
            RawRow row = parseRawRow(statement.handle, settings.verifyCubicIdentity,
                                         verifyNativeScannerContract);
            if (preview) row.rowId = sqlite3_column_int64(statement.handle, 5);
            if (selected) ++output.loadedRows;
            if (!row.validBranch) continue;
            if (preview)
            {
                ++populationCount;
                updateMaxK(row);
            }
            if (selected)
            {
                if (preview) sampledRowIds.push_back(row.rowId);
                rows.push_back(std::move(row));
            }
        }
        catch (const ScientificIntegrityError&)
        {
            throw; // Never hide incorrect mathematics as a skipped sample.
        }
        catch (const std::runtime_error& error)
        {
            if (settings.verifyCubicIdentity)
            {
                // A scientific preview cannot conceal malformed source
                // records simply because their point was not sampled.
                throw ScientificIntegrityError(
                    "scientific integrity failure: malformed source observation at rowid=" +
                    std::to_string(sqlite3_column_int64(statement.handle, 5)) +
                    ": " + error.what() + "; run sum3_audit against the source database");
            }
            if (selected) ++output.skippedRows;
        }
    }

    if (rows.empty()) throw std::runtime_error("no sign-aligned points found");
    if (!preview)
    {
        for (const auto& row : rows)
            updateMaxK(row);
    }
    // The old float64 cutoff could misclassify neighboring large integer K
    // values when the user excluded a percentage of the maximum residual.
    // Interpret the supplied binary64 percentage as an exact rational;
    // comparisons against stored K stay GMP-exact.
    const mpq_class exactCutoff = mpq_class(mpz_class(maximumAbsKExact)) *
        exact::nonnegativeDoubleFraction(settings.excludeAboveMaxKPercent);
    const std::string cutoffBound = exact::floorNonnegativeThreshold(exactCutoff);
    const auto excluded = [&](const RawRow& row)
    {
        return !exact::atOrBelowBound(row.k.magnitude, cutoffBound);
    };
    std::erase_if(rows, excluded);
    if (rows.empty()) throw std::runtime_error("no points remain after K exclusion filter");
    output.previewBasePoints = preview ? rows.size() : 0;

    struct SliceStats
    {
        std::size_t index = 0;
        std::string minAbsY;
        std::string maxAbsY;
    };
    std::map<std::string, SliceStats, IntegerLess> slices;
    // SQLite XYRatio is an approximate REAL. Only compare GMP rationals when
    // a global ratio projection is requested; preserve the existing schema.
    mpq_class globalMinimumExact, globalMaximumExact;
    bool haveGlobalRatio = false;
    double zMinimum = std::numeric_limits<double>::infinity();
    double zMaximum = -std::numeric_limits<double>::infinity();
    std::vector<const std::string*> absK;
    std::vector<std::string> topK;
    std::size_t filteredPopulation = 0;
    const std::size_t topCapacity = preview
        ? std::min(populationCount, populationCount / 100 + 3) : 0;
    if (preview) topK.reserve(topCapacity);
    else absK.reserve(rows.size());

    const auto accumulate = [&](const RawRow& row)
    {
        auto& stats = slices[row.absX];
        if (!settings.perSliceScaling)
        {
            const mpq_class ratio=exactNegativeMagnitudeRatio(row.absX, row.y.magnitude);
            if (!haveGlobalRatio)
            {
                globalMinimumExact = globalMaximumExact = ratio;
                haveGlobalRatio = true;
            }
            else
            {
                if (ratio < globalMinimumExact) globalMinimumExact = ratio;
                if (ratio > globalMaximumExact) globalMaximumExact = ratio;
            }
        }
        if (stats.minAbsY.empty() || magnitudeLess(row.y.magnitude, stats.minAbsY))
            stats.minAbsY = row.y.magnitude;
        if (stats.maxAbsY.empty() || magnitudeLess(stats.maxAbsY, row.y.magnitude))
            stats.maxAbsY = row.y.magnitude;
        const double absZ = std::fabs(row.z.number);
        zMinimum = std::min(zMinimum, absZ);
        zMaximum = std::max(zMaximum, absZ);
        if (preview) retainLargest(topK, topCapacity, row.k.magnitude);
        else absK.push_back(&row.k.magnitude);
        ++filteredPopulation;
    };
    if (preview)
    {
        // Both passes share one SQLite read transaction. An ongoing scan
        // cannot append rows between passes and silently corrupt the scale.
        if (sqlite3_reset(statement.handle) != SQLITE_OK)
            throw std::runtime_error("SQL preview snapshot reset failed");
        while (true)
        {
            const int status = sqlite3_step(statement.handle);
            if (status == SQLITE_DONE) break;
            if (status != SQLITE_ROW)
                throw std::runtime_error(std::string("SQL preview reference: ") +
                    sqlite3_errmsg(connection.handle));
            try
            {
                RawRow row = parseRawRow(statement.handle, settings.verifyCubicIdentity,
                                         verifyNativeScannerContract);
                if (!row.validBranch || excluded(row)) continue;
                accumulate(row);
                if (settings.previewLowKPerBranch != 0)
                {
                    row.rowId = sqlite3_column_int64(statement.handle, 5);
                    auto& heap = lowestKPerBranch[row.firstBranch ? 0 : 1];
                    if (heap.size() < settings.previewLowKPerBranch)
                    {
                        heap.push_back(std::move(row));
                        std::push_heap(heap.begin(), heap.end(), betterK);
                    }
                    else if (betterK(row, heap.front()))
                    {
                        std::pop_heap(heap.begin(), heap.end(), betterK);
                        heap.back() = std::move(row);
                        std::push_heap(heap.begin(), heap.end(), betterK);
                    }
                }
            }
            catch (const ScientificIntegrityError&)
            {
                throw;
            }
            catch (const std::runtime_error& error)
            {
                if (settings.verifyCubicIdentity)
                {
                    throw ScientificIntegrityError(
                        "scientific integrity failure: malformed preview source observation at rowid=" +
                        std::to_string(sqlite3_column_int64(statement.handle, 5)) +
                        ": " + error.what() +
                        "; run sum3_audit against the source database");
                }
                // Parser-only regression fixtures preserve the historical
                // skip policy. Scientific mode must never silently skip.
            }
        }
        if (sqlite3_reset(statement.handle) != SQLITE_OK ||
            sqlite3_exec(connection.handle, "COMMIT", nullptr, nullptr, nullptr) != SQLITE_OK)
            throw std::runtime_error("Cannot complete consistent preview snapshot");
        // rowids in sampledRowIds are sorted by the original ORDER BY rowid.
        // Append only anchors missing from the base sample. Their coordinates
        // are still calibrated using the complete eligible reference dataset.
        for (auto& heap : lowestKPerBranch)
        {
            for (auto& anchor : heap)
            {
                if (rows.size() < settings.maxPoints &&
                    !std::binary_search(sampledRowIds.begin(), sampledRowIds.end(), anchor.rowId))
                {
                    rows.push_back(std::move(anchor));
                    ++output.previewLowKAnchorsAdded;
                    ++output.loadedRows;
                }
            }
        }
        // Keep exact |X| slice sorting for the scientific plot. Only points
        // selected for display are materialized and sorted, never all rows.
        std::stable_sort(rows.begin(), rows.end(), [&](const RawRow& a, const RawRow& b)
        {
            if (a.absX != b.absX) return magnitudeLess(a.absX, b.absX);
            return signedIntegerLess(a.y, b.y);
        });
    }
    else
    {
        for (const RawRow& row : rows) accumulate(row);
    }
    if (!filteredPopulation)
        throw std::runtime_error("no points remain after K exclusion filter");
    output.referenceRows = filteredPopulation;
    const mpq_class exactLimit = preview
        ? percentile99FromTail(topK, filteredPopulation)
        : percentile99FromRows(absK);
    output.kLimitExactNumerator = exactLimit.get_num().get_str();
    output.kLimitExactDenominator = exactLimit.get_den().get_str();
    output.kLimit = exactLimit.get_d();
    if (!std::isfinite(output.kLimit) || output.kLimit <= 0.0)
        throw std::runtime_error("exact K percentile cannot be represented for plot scaling");
    output.sliceCount = slices.size();
    std::size_t index = 0;
    float previousGpuSlice = 0.0f;
    for (auto& [key, stats] : slices)
    {
        (void)key;
        // The science layer index is exact, but OpenGL stores its position
        // in float32. A positive finite sliceSpacing alone cannot guarantee
        // distinct GPU coordinates: tiny spacings underflow, while large
        // slice indices eventually exceed float32's integer resolution.
        // Reject an unfaithful scene instead of drawing different |X|
        // slices at the same position and suggesting a false pattern.
        const double logicalLayer = static_cast<double>(index) * settings.sliceSpacing;
        const float gpuSlice = static_cast<float>(-logicalLayer);
        if (!std::isfinite(gpuSlice) ||
            (index != 0 && !(gpuSlice < previousGpuSlice)))
        {
            throw std::runtime_error(
                "distinct |X| slices cannot be represented separately in "
                "float32 GPU coordinates at the selected slice spacing");
        }
        previousGpuSlice = gpuSlice;
        stats.index = index++;
    }

    output.vertices.reserve(rows.size());
    output.metadata.reserve(rows.size());
    for (const auto& row : rows)
    {
        const auto& stats = slices.at(row.absX);
        // Local and global projections use the authoritative decimal X/Y,
        // never the lossy legacy XYRatio REAL column. Converting the bounded
        // normalized fraction to double is safe for visualization only.
        const double t = exactLocalRatioFraction(
            row.y.magnitude, stats.minAbsY, stats.maxAbsY);
        double displayT = t;
        if (!settings.perSliceScaling)
        {
            if (globalMaximumExact != globalMinimumExact)
            {
                const mpq_class ratio=exactNegativeMagnitudeRatio(row.absX, row.y.magnitude);
                const mpq_class unit((ratio - globalMinimumExact) /
                    (globalMaximumExact - globalMinimumExact));
                displayT = std::clamp(unit.get_d(), 0.0, 1.0);
            }
            else displayT = 0.5;
        }
        const double px = (displayT - 0.5) * settings.xyWidth;
        const double py = static_cast<double>(stats.index) * settings.sliceSpacing;
        // ActualK is the literal cubic residual: both Pottus branches have
        // K>=0. BranchSignedAbsK is a DIFFERENT display-only coordinate,
        // sign(X)*|K|, deliberately separating opposite branches for pattern
        // inspection. It must never be labelled the signed K value.
        // Neither mode modifies GMP calculations or the SQLite observation.
        const double verticalValue = settings.verticalMapping == VerticalMapping::ActualK
            ? std::clamp(row.k.number, -output.kLimit, output.kLimit)
            : (row.firstBranch ? 1.0 : -1.0) *
                std::min(std::fabs(row.k.number), output.kLimit);
        const double pz = (verticalValue / output.kLimit) * settings.kHeight;
        if (!std::isfinite(px) || !std::isfinite(py) || !std::isfinite(pz))
        {
            throw std::runtime_error("computed nonfinite plot coordinates");
        }

        // RenAndreas is Y-up. The science plot is Z-up: (X,Y,Z) -> (X,Z,-Y).
        // Preserve original PlotX/Y/Z in inspection metadata below.
        PointVertex vertex{static_cast<float>(px), static_cast<float>(pz),
                           static_cast<float>(-py), 0, 0, 0, 0};
        // Data-space doubles may be finite while their GPU float32 conversion
        // overflows (or layers collide). Reject unrenderable coordinates rather
        // than silently handing infinities to OpenGL and misreporting a plot.
        if (!std::isfinite(vertex.x) || !std::isfinite(vertex.y) ||
            !std::isfinite(vertex.z))
            throw std::runtime_error("plot coordinate exceeds float32 GPU range");
        if (withinAbsKThreshold(row.k, settings.kHighlightThreshold))
            ++output.highlightedCount;
        // Use the FULL active population's ratio range for this |X| slice,
        // not the displayed preview subset and not the unrelated |Z| span.
        // Warm (+,-,-) and cool (-,+,+) ramps encode the same local t.
        if (row.firstBranch)
        {
            vertex.r = byteColor(0.48 + 0.52 * t);
            vertex.g = byteColor(0.16 + 0.35 * t);
            vertex.b = byteColor(0.14 + 0.16 * t);
        }
        else
        {
            vertex.r = byteColor(0.11 + 0.27 * t);
            vertex.g = byteColor(0.22 + 0.51 * t);
            vertex.b = byteColor(0.51 + 0.49 * t);
        }
        vertex.a = 235;
        extendBounds(output.bounds, vertex, output.vertices.empty());
        output.vertices.push_back(vertex);
        PointInfo info;
        info.x = row.x.text;
        info.y = row.y.text;
        info.z = row.z.text;
        info.k = row.k.text;
        info.mirroredK = row.firstBranch ? row.k.text : negatedText(row.k);
        info.absK = row.k.magnitude;
        info.absY = row.y.magnitude;
        info.absZ = row.z.magnitude;
        info.absX = row.absX;
        info.branch = row.firstBranch ? "(+,-,-)" : "(-,+,+)";
        info.verticalMapping = settings.verticalMapping;
        info.xyRatio = row.xyRatio;
        // Exact even when neighboring coordinates collapse to the same
        // binary64 float; the scanner stores the authoritative X/Y as text.
        info.xyRatioExact = "-" + row.absX + "/" + row.y.magnitude;
        info.localRatio01 = t;
        info.sliceIndex = stats.index;
        info.plotX = px;
        info.plotY = py;
        info.plotZ = pz;
        output.metadata.push_back(std::move(info));
    }
    // The K=0 reference plane must remain in frame even for a one-branch DB.
    output.bounds.minimum[1] = std::min(output.bounds.minimum[1], 0.0f);
    output.bounds.maximum[1] = std::max(output.bounds.maximum[1], 0.0f);
    return output;
}

std::string inspectionText(const PointInfo& info)
{
    std::ostringstream out;
    out << std::setprecision(17)
        << "X: " << info.x << '\n'
        << "Y: " << info.y << '\n'
        << "Z: " << info.z << '\n'
        << "K: " << info.k << '\n'
        << "XYRatio (exact X/Y fraction): " << info.xyRatioExact << '\n'
        << "XYRatio (legacy approximate REAL): " << info.xyRatio << '\n'
        << "XYRatio local slice fraction: " << info.localRatio01 << '\n'
        << "Mirrored signed K (legacy): " << info.mirroredK << '\n'
        << (info.verticalMapping == VerticalMapping::ActualK ? "Vertical plot: TRUE signed K (clipped at p99 |K|)" :
            info.verticalMapping == VerticalMapping::LegacyPythonMirroredK ?
            "Vertical plot: ORIGINAL PYTHON mirrored K (unverified baseline)" :
            "Vertical plot: DISPLAY sign(X)*|K|, NOT the true signed K") << '\n'
        << "|K|: " << info.absK << '\n'
        << "|Z|: " << info.absZ << '\n'
        << "|X| Slice: " << info.absX << '\n'
        << "|X| Slice index: " << info.sliceIndex << '\n' 
        << "Branch: " << info.branch << '\n'
        << "PlotX: " << info.plotX << '\n'
        << "PlotY: " << info.plotY << '\n'
        << "PlotZ: " << info.plotZ;
    return out.str();
}

std::string analysisJson(const Dataset& dataset)
{
    std::ostringstream out;
    out << std::setprecision(17)
        << "{\"viewBranch\":\"" << (dataset.viewBranch==ViewBranch::Scientific ?
            "scientific" : "legacy-original-python-conversion") << "\""
        << ",\"loadedRows\":" << dataset.loadedRows
        << ",\"skippedRows\":" << dataset.skippedRows
        << ",\"previewBasePoints\":" << dataset.previewBasePoints
        << ",\"previewLowKAnchorsAdded\":" << dataset.previewLowKAnchorsAdded
        << ",\"referenceRows\":" << dataset.referenceRows
        << ",\"renderedPoints\":" << dataset.vertices.size()
        << ",\"uniqueAbsXSlices\":" << dataset.sliceCount
        << ",\"sliceSpacing\":" << dataset.sliceSpacing
        << ",\"cubicIdentityChecksEnabled\":" << (dataset.cubicIdentityChecksEnabled ? "true" : "false")
        << ",\"highlightedPoints\":" << dataset.highlightedCount
        << ",\"maximumAbsK\":" << dataset.maximumAbsK
        << ",\"kLimit99thPercentile\":" << dataset.kLimit
        << ",\"kLimit99thPercentileExact\":";
    if (dataset.kLimitExactNumerator.empty() || dataset.kLimitExactDenominator.empty())
        out << "null"; // Legacy Python uses a lossy float percentile; never label it exact.
    else
        out << '"' << dataset.kLimitExactNumerator << '/'
            << dataset.kLimitExactDenominator << '"';
    out
        << ",\"verticalMapping\":\"" << (dataset.verticalMapping == VerticalMapping::ActualK ? "true-signed-K-clipped-at-p99-absK" :
            dataset.verticalMapping == VerticalMapping::LegacyPythonMirroredK ?
            "legacy-python-mirrored-K-NOT-true-K" : "display-branch-signed-absolute-K-NOT-true-K") << "\""
        << ",\"cancellationPlaneY\":0"
        << "}";
    return out.str();
}
}
