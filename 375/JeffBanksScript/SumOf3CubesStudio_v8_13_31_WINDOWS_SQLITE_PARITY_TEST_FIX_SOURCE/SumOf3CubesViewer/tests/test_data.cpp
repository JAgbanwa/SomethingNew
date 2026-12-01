#include "data.hpp"

#include <cmath>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

namespace
{
void require(bool value, const std::string& why)
{
    if (!value) throw std::runtime_error(why);
}
void near(double actual, double expected, double tolerance, const char* why)
{
    if (std::abs(actual - expected) > tolerance)
        throw std::runtime_error(why);
}
}

int main(int argc, char** argv)
{
    try
    {
        // A checked-in, read-only fixture makes the test independent of
        // platform-specific SQLite development headers and write APIs.
        if (argc != 2) throw std::runtime_error("expected path to fixture.db");
        const std::filesystem::path file(argv[1]);
        if (!std::filesystem::is_regular_file(file))
            throw std::runtime_error("fixture.db not found: " + file.string());

        sum3::Settings options;
        options.verifyCubicIdentity = false; // deliberately malformed display fixture
        auto result = sum3::loadDataset(file, options);
        require(result.loadedRows == 7, "valid parse count");
        require(result.skippedRows == 1, "invalid integer skipped");
        require(result.vertices.size() == 6, "sign branch filter");
        require(result.sliceCount == 3, "numeric slice count");
        require(result.highlightedCount == 4, "absolute K highlight threshold");
        // SQLite ORDER BY ABS(X) then Y; the first two share a |X| slice.
        require(result.metadata[0].x == "5" && result.metadata[1].x == "-5", "row ordering");
        require(result.metadata[0].branch == "(+,-,-)", "first branch");
        require(result.metadata[1].branch == "(-,+,+)", "second branch");
        require(result.metadata[1].mirroredK == "-3", "legacy signed K mirror preserved");
        require(result.vertices[0].y > 0.0f && result.vertices[1].y > 0.0f,
                "positive signed K must plot above zero irrespective of branch");
        require(result.vertices[2].y > 0.0f && result.vertices[4].y > 0.0f,
                "positive signed K across slices must not be branch-mirrored");
        require(result.bounds.minimum[1] <= 0.0f && result.bounds.maximum[1] >= 0.0f,
                "cancellation plane must be inside scene bounds");
        near(result.metadata[0].plotY, 0.0, 1.e-10, "first slice");
        near(result.metadata[2].plotY, 3.0, 1.e-10, "second slice");
        near(result.metadata[4].plotY, 3.0, 1.e-10, "same slice ratio spread");
        near(result.metadata[0].plotX, 0.0, 1.e-10, "single-valued slice");
        // Synthetic fixture has deliberately inconsistent stored XYRatio;
        // local positions must follow exact X/Y, not that unreliable REAL.
        // Numeric signed Y ordering is -5, -2, +5, not SQLite TEXT order.
        require(result.metadata[2].y == "-5" && result.metadata[3].y == "-2",
                "signed Y order within a slice must be numerical");
        near(result.metadata[2].plotX, 150.0, 1.e-9, "exact maximum ratio in slice");
        near(result.metadata[3].plotX, -150.0, 1.e-9, "exact minimum ratio in slice");
        near(result.vertices[3].x, -150.0, 1.e-5, "gpu plot x");
        near(result.vertices[2].z, -3.0, 1.e-5, "Y-up mapping");
        require(result.metadata[5].k == "100000000000000000001", "exact large integer");
        require(result.metadata[5].absX == "10", "numeric slice ordering");
        require(result.metadata[5].plotY == 6.0, "numeric slice sequence");
        const auto description = sum3::inspectionText(result.metadata[1]);
        require(description.find("Mirrored signed K (legacy): -3") != std::string::npos,
                "inspection preserves actual signed mirror");

        // The original scanner always stores exact K>=0. User-requested
        // branch separation is a separately named rendering projection,
        // NOT a sign change of the source K. It must preserve row order and
        // all exact metadata in both modes, even for a legacy negative K.
        sum3::Settings separateSettings;
        separateSettings.verifyCubicIdentity = false;
        separateSettings.verticalMapping = sum3::VerticalMapping::BranchSignedAbsK;
        const auto separated = sum3::loadDataset(file, separateSettings);
        require(separated.vertices.size() == result.vertices.size(),
                "branch display must not create or discard observations");
        require(separated.referenceRows == result.referenceRows &&
                separated.sliceCount == result.sliceCount,
                "branch display cannot change census or slice counts");
        for (std::size_t i = 0; i < result.metadata.size(); ++i)
        {
            const auto& actual = result.metadata[i];
            const auto& mirrored = separated.metadata[i];
            require(actual.x == mirrored.x && actual.y == mirrored.y &&
                    actual.z == mirrored.z && actual.k == mirrored.k,
                    "display projection changed exact X/Y/Z/K");
            require(std::fabs(result.vertices[i].y) ==
                    std::fabs(separated.vertices[i].y),
                    "display projection changed |K| distance");
            require((mirrored.branch == "(+,-,-)" && separated.vertices[i].y >= 0.0f) ||
                    (mirrored.branch == "(-,+,+)" && separated.vertices[i].y <= 0.0f),
                    "displayed branch on incorrect side of plane");
        }
        require(separated.vertices[1].y < 0.0f && result.vertices[1].y > 0.0f,
                "positive true K branch must be mirrored ONLY in display mode");
        require(sum3::inspectionText(separated.metadata[1]).find(
                    "NOT the true signed K") != std::string::npos,
                "inspector must disclose nonphysical branch separation");
        require(sum3::analysisJson(separated).find(
                    "display-branch-signed-absolute-K-NOT-true-K") != std::string::npos,
                "analysis metadata must identify the projection");

        options.perSliceScaling = false;
        const auto global = sum3::loadDataset(file, options);
        // In the exact physical ratio, the minimum of slice |X|=6 is
        // also the global minimum; compare the other point instead.
        require(global.metadata[2].plotX != result.metadata[2].plotX,
                "global and per-slice exact ratio scaling differ");

        options.perSliceScaling = true;
        options.excludeAboveMaxKPercent = 0.00000001;
        const auto filtered = sum3::loadDataset(file, options);
        require(filtered.vertices.size() == 5, "K exclusion cuts outlier");
        std::cout << "data pipeline tests: passed\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << "data pipeline tests: " << error.what() << '\n';
        return 1;
    }
}
