#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace sum3
{
// Vertical coordinate is a visualization decision, not a change to Z or K.
// Pottus Z selects K >= 0 for both branches. BranchSignedAbsK is explicitly
// an *artificial branch-separation diagram*, never the signed cubic residual.
enum class VerticalMapping
{
    ActualK,
    BranchSignedAbsK,
    LegacyPythonMirroredK
};

enum class ViewBranch { Scientific, LegacyPython };

struct Settings
{
    std::size_t maxPoints = 30'000'000;
    std::size_t sampleStride = 1; // 1 = exact Python dataset, >1 = explicit display subsampling
    std::size_t previewLowKPerBranch = 128; // in previews only: exact |K| minima, at most 128 per branch
    double xyWidth = 300.0;
    double kHeight = 180.0;
    double sliceSpacing = 3.0;
    bool perSliceScaling = true;
    bool verifyCubicIdentity = true; // verify stored cubic identity AND full branch sign triple
    VerticalMapping verticalMapping = VerticalMapping::ActualK;
    double minSliceRatioSpan = 1.0e-18;
    double excludeAboveMaxKPercent = 1.0;
    long long kHighlightThreshold = 1000; // strictly |K| < threshold, not signed K
};

// VBO layout: OpenGL 3.3 vec3 position + normalized unsigned-byte vec4 color.
struct PointVertex
{
    float x, y, z;
    std::uint8_t r, g, b, a;
};
static_assert(sizeof(PointVertex) == 16);

struct PointInfo
{
    std::string x, y, z, k;
    std::string mirroredK, absK, absY, absZ, absX; // mirroredK is legacy exact signed diagnostic
    std::string branch;
    VerticalMapping verticalMapping = VerticalMapping::ActualK;
    double xyRatio = 0.0; // legacy SQLite REAL approximation
    std::string xyRatioExact; // authoritative signed X/Y, as an exact fraction
    double localRatio01 = 0.5; // global dataset calibrated per |X| slice
    std::size_t sliceIndex = 0; // exact sorted-|X| layer index; never inferred from float plotY
    double plotX = 0.0, plotY = 0.0, plotZ = 0.0;
};

struct Bounds
{
    float minimum[3]{};
    float maximum[3]{};
};

struct Dataset
{
    ViewBranch viewBranch = ViewBranch::Scientific;
    VerticalMapping verticalMapping = VerticalMapping::ActualK;
    bool cubicIdentityChecksEnabled = true; // displayed/reference records only, NOT a full-source audit
    std::vector<PointVertex> vertices;
    std::vector<PointInfo> metadata;
    Bounds bounds{};
    std::size_t sampleStride = 1;
    std::size_t loadedRows = 0;
    // Eligible observations used for the full-data reference coordinates.
    // This can exceed loadedRows in a branch-stratified display preview.
    std::size_t referenceRows = 0;
    std::size_t skippedRows = 0;
    // Preview points consist of an even-stride, branch-stratified base sample
    // and optional lowest-|K| anchors. Density statistics of this combined
    // display are intentionally NOT representative of the full population.
    std::size_t previewBasePoints = 0;
    std::size_t previewLowKAnchorsAdded = 0;
    std::size_t sliceCount = 0;
    double xyWidth = 300.0; // active horizontal projection width; also used by global ratio view
    double sliceSpacing = 3.0; // visualization parameter, not a mathematical coordinate
    std::size_t highlightedCount = 0;
    double maximumAbsK = 0.0;
    double kLimit = 1.0; // approximate GPU scale only
    // Exact, reduced p99(|K|) for scientific near-plane membership. Empty
    // fields mean a synthetic/legacy Dataset without this calibration.
    std::string kLimitExactNumerator;
    std::string kLimitExactDenominator;
};

// Inputs and database are read only. Throws std::runtime_error for failure.
Dataset loadDataset(const std::filesystem::path& databasePath,
                    const Settings& settings = Settings{});
std::string inspectionText(const PointInfo& point);
std::string analysisJson(const Dataset& dataset);
// Immutable historical Python point-conversion branch inside the same native
// viewer application. It intentionally retains baseline float/SQL behavior.
Dataset loadLegacyPythonDataset(const std::filesystem::path& databasePath,
                                std::size_t maxPoints = 30'000'000);
}
