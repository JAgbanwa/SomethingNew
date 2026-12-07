#include "data.hpp"
#include "research_views.hpp"
#include "visual_analytics.hpp"

#include <cmath>
#include <filesystem>
#include <iostream>
#include <stdexcept>

namespace
{
void require(bool ok, const char* reason)
{
    if (!ok) throw std::runtime_error(reason);
}
}

int main(int argc, char** argv)
{
    using namespace sum3;
    if (argc != 4)
        throw std::invalid_argument("expected malformed, exact-int and sign-triple fixture paths");

    const std::filesystem::path malformed(argv[1]), exact(argv[2]), wrongSign(argv[3]);

    // Parser compatibility fixtures include intentionally incorrect stored K.
    // Default scientific mode must NOT plot them as verified observations.
    bool refused = false;
    try
    {
        (void)loadDataset(malformed);
    }
    catch (const std::runtime_error& error)
    {
        refused = std::string(error.what()).find("scientific integrity failure") !=
            std::string::npos;
    }
    require(refused, "invalid cubic record passed default scientific verification");
    Settings parserOnly;
    parserOnly.verifyCubicIdentity = false;
    require(loadDataset(malformed, parserOnly).vertices.size() == 6,
            "legacy parser-testing opt-out failed");
    // A valid cubic identity alone does not establish a +-- or -++ branch:
    // the sign of Z must be checked too. The test rows below have exact K,
    // but Z is positive for (+,-) and negative for (-,+).
    bool refusedWrongSign = false;
    try { (void)loadDataset(wrongSign); }
    catch (const std::runtime_error& error)
    {
        refusedWrongSign = std::string(error.what()).find(
            "Z sign does not match") != std::string::npos;
    }
    require(refusedWrongSign,
            "cubic identity with wrong Z sign incorrectly accepted as branch");
    Settings previewSign;
    previewSign.sampleStride = 2;
    previewSign.previewLowKPerBranch = 0;
    bool refusedWrongSignInPreview = false;
    try { (void)loadDataset(wrongSign, previewSign); }
    catch (const std::runtime_error& error)
    {
        refusedWrongSignInPreview = std::string(error.what()).find(
            "Z sign does not match") != std::string::npos;
    }
    require(refusedWrongSignInPreview,
            "scientific preview ignored invalid Z in a non-displayed record");
    // The explicit parser-only opt-out retains the old X/Y grouping for
    // malformed regression fixtures. It is NOT verified scientific output.
    const auto unverified = loadDataset(wrongSign, parserOnly);
    require(!unverified.cubicIdentityChecksEnabled && unverified.metadata.size() == 2,
            "parser-only compatibility for deliberately malformed records changed");

    for (const double spacing : {5.0, 0.75})
    {
        Settings options;
        options.sliceSpacing = spacing;
        const auto data = loadDataset(exact, options);
        require(data.vertices.size() == 4 && data.sliceCount == 2,
                "unexpected exact-int fixture population");
        require(data.sliceSpacing == spacing, "dataset lost configured slice spacing");
        for (std::size_t i = 0; i < data.metadata.size(); ++i)
        {
            const auto& point = data.metadata[i];
            const std::size_t expected = i / 2;
            require(point.sliceIndex == expected, "exact slice index changed");
            require(std::abs(point.plotY - spacing * double(expected)) < 1e-9,
                    "scaled plot coordinate disagrees with slice metadata");
        }
        const auto atlas = research::makeAtlas(data);
        require(atlas.total == 4 && atlas.slices[0].count == 2 &&
                atlas.slices[1].count == 2,
                "scientific atlas lost observations with non-default spacing");
        const auto stars = visual::makeDensityStars(data, 2, 1);
        require(stars.accountedPoints == 2,
                "density isolate used hard-coded 3.0 or float-derived layers");
        const auto thin = visual::makeDensityStars(data, 0, 0, 2);
        require(thin.accountedPoints == 2,
                "density thinning used hard-coded 3.0 or float-derived layers");
        const auto histogram = [&]()
        {
            std::vector<std::size_t> counts(data.sliceCount);
            for (const auto& point : data.metadata) ++counts.at(point.sliceIndex);
            return counts;
        }();
        require(histogram[0] == 2 && histogram[1] == 2,
                "slice histogram disagrees with exact source layer indices");
    }

    Settings invalidSpacing;
    invalidSpacing.sliceSpacing = 0.0;
    bool rejected = false;
    try { (void)loadDataset(exact, invalidSpacing); }
    catch (const std::runtime_error&) { rejected = true; }
    require(rejected, "zero slice spacing must be rejected");
    // Distinct exact |X| slices must not collapse onto one float32 GPU layer.
    // A positive finite spacing as small as 1e-50 passes the old settings
    // validation, but float(-spacing) rounds to zero, superimposing slices.
    Settings unresolvableLayers;
    unresolvableLayers.sliceSpacing = 1.0e-50;
    bool layersRejected = false;
    try { (void)loadDataset(exact, unresolvableLayers); }
    catch (const std::runtime_error& error)
    {
        layersRejected = std::string(error.what()).find("distinct |X| slices") !=
            std::string::npos;
    }
    require(layersRejected, "two distinct |X| slices silently collapsed in float32");

    Settings invalidWidth;
    invalidWidth.xyWidth = 1.0e100; // finite double, cannot represent in GPU float32
    bool widthRejected = false;
    try { (void)loadDataset(exact, invalidWidth); }
    catch (const std::runtime_error&) { widthRejected = true; }
    require(widthRejected, "unrepresentable XY projection width must be rejected");
    Settings invalidHeight;
    invalidHeight.kHeight = 1.0e100;
    bool heightRejected = false;
    try { (void)loadDataset(exact, invalidHeight); }
    catch (const std::runtime_error&) { heightRejected = true; }
    require(heightRejected, "unrepresentable K projection height must be rejected");

    std::cout << "Scientific cubic integrity and exact slice identity: PASS\n";
}
