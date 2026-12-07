#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <map>
#include <string>

namespace sum3::census
{
struct MagnitudeLess
{
    bool operator()(const std::string& a, const std::string& b) const
    {
        return a.size() < b.size() || (a.size() == b.size() && a < b);
    }
};

struct BranchStats
{
    std::uint64_t count = 0;
    double minRatio = 0.0, maxRatio = 0.0;
    std::string minAbsK, x, y, z, k;
};

struct Summary
{
    std::uint64_t inputRows = 0;
    std::uint64_t malformedRows = 0;
    std::uint64_t excludedBranches = 0;
    std::uint64_t eligibleRows = 0;
    // Memory is proportional to distinct |X| slices, never the row count.
    std::map<std::string, std::array<BranchStats, 2>, MagnitudeLess> slices;
};

// Read-only full-source statistics. No visualization sample, interpolation,
// float-cast K comparison, or GPU dependency. Historical / non-v8 schemas
// need only scannedrange(X,Y,Z,K,XYRatio).
Summary collect(const std::filesystem::path& database);

// Creates one CSV with a row per observed |X|/sign-branch combination.
// Refuses to overwrite a previous result. Source DB is never modified.
void exportCsv(const Summary& summary, const std::filesystem::path& destination);
}
