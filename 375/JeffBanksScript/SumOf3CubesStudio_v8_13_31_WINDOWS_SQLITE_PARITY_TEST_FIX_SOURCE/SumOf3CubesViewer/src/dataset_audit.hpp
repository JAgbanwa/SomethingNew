#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace sum3::audit
{
struct Finding
{
    std::int64_t rowId = 0;
    std::string kind;
    std::string detail;
};

// All counters describe records actually inspected. A bounded audit is not an
// exhaustive assertion about the database; even an exhaustive row audit does
// not establish completeness of the mathematical search.
struct Summary
{
    std::uint64_t totalRows = 0;
    std::uint64_t inspected = 0;
    std::uint64_t malformed = 0;
    std::uint64_t incorrectK = 0;
    std::uint64_t invalidRatioDomain = 0;
    std::uint64_t incorrectStoredRatio = 0;
    std::uint64_t incorrectKpm = 0;
    std::uint64_t differentNearestRoot = 0; // legacy nearest-root comparison
    std::uint64_t differentPottusRoot = 0;  // current Pottus method comparison
    std::uint64_t missingKpm = 0;
    bool kpmColumnPresent = false;
    bool complete = false;
    bool sqliteIntegrityOk = false;
    std::string logicalRowsSha256;
    std::string sqliteIntegrityResult;
    std::string checkpointStatus = "not available";
    bool scanMetadataPresent = false;
    bool scanMetadataLegacy = false;
    bool scanMethodHistorical = false; // v8.12 GMP nearest root: auditable, never resumable
    bool scanMetadataConsistent = true;
    std::string scanMetadataIssue;
    // For original v8 scanner output only: check each saved row against the
    // deterministic scan grid and sign-branch order, not just row counts.
    bool scanSequenceChecked = false;
    bool scanSequenceComplete = false;
    std::uint64_t scanSequenceMismatches = 0;
    std::string scanStartX,scanStartY,scanMethod;
    std::uint64_t scanXSteps=0,scanYSteps=0,scanFinishedX=0;
    std::uint64_t scanBranchChecks=0,scanRejected=0,scanSaved=0,scanSchemaVersion=0;
    std::vector<Finding> examples;
};

// Read-only streaming verification: never changes the source SQLite file.
// SQLite's built-in quick_check validates database structural consistency.
// All cubic identities and ratio-domain decisions are exact 256-bit integer
// operations; floating-point is used only to compare the stored XYRatio REAL.
Summary inspect(const std::filesystem::path& database,
                std::uint64_t maxRows = 0);
std::string textReport(const Summary& summary, const std::filesystem::path& db);
std::string jsonReport(const Summary& summary, const std::filesystem::path& db);
}
