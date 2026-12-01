#include "data.hpp"
#include "research_views.hpp"
#include "scanner_storage.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

namespace
{
void require(bool value, const char* message)
{
    if (!value) throw std::runtime_error(message);
}
}

int main(int argc, char** argv)
{
    if (argc != 2) throw std::invalid_argument("expected CTest build directory");
    const auto path = std::filesystem::path(argv[1]) / "exact_global_ratio_2p53.db";
    std::filesystem::remove(path);
    try
    {
        // Both X magnitudes round to the same binary64 number, so their
        // legacy SQLite XYRatio REAL fields are identical. Their exact
        // X/Y fractions, global positions and ratio bins must NOT collapse.
        const auto stats = sum3::scan::writeDatabase(
            {9'007'199'254'740'992ULL,9'007'199'254'740'991ULL,2,1},path);
        require(stats.produced == 4, "two X values must produce four signed records");
        sum3::Settings globalSettings;
        globalSettings.perSliceScaling = false;
        const auto data = sum3::loadDataset(path,globalSettings);
        require(data.metadata.size() == 4 && data.sliceCount == 2,
                "incorrect global ratio fixture dimensions");
        for (std::size_t i = 0; i < data.metadata.size(); ++i)
        {
            const auto& p = data.metadata[i];
            require(p.k != "" && p.xyRatioExact.find('/') != std::string::npos,
                    "exact ratio fraction missing from metadata");
            require(sum3::inspectionText(p).find("XYRatio (exact X/Y fraction): ") !=
                        std::string::npos,"inspector did not distinguish exact vs REAL ratio");
        }
        require(data.metadata[0].xyRatio == data.metadata[2].xyRatio,
                "fixture must demonstrably collapse in the old REAL column");
        require(data.metadata[0].xyRatioExact != data.metadata[2].xyRatioExact,
                "distinct X/Y must retain distinct exact fractions");
        require(data.metadata[0].plotX == 150.0 && data.metadata[2].plotX == -150.0,
                "global ratio positions collapsed at 2^53");
        require(data.vertices[0].x == 150.0f && data.vertices[2].x == -150.0f,
                "GPU positions must use exact normalized rational fractions");
        const auto atlas = sum3::research::makeAtlas(data);
        const auto global = sum3::research::makeGlobalRatioVertices(data,atlas);
        require(atlas.total == 4, "atlas lost observations");
        require(atlas.ratioMinimumExact < atlas.ratioMaximumExact,
                "exact atlas bounds must retain physical ratio span");
        require(atlas.gridXExact(sum3::research::exactPointRatio(data.metadata[0])) ==
                    sum3::research::Atlas::columns - 1 &&
                atlas.gridXExact(sum3::research::exactPointRatio(data.metadata[2])) == 0,
                "exact atlas binning lost 2^53 resolution");
        require(global[0].x == 150.0f && global[2].x == -150.0f,
                "research global view silently reverted to legacy REAL");
        // The global projection must honor the same user-configured width as
        // the primary scientific cloud; 300 is only the default, not a law.
        sum3::Settings wideSettings;
        wideSettings.xyWidth = 620.0;
        wideSettings.perSliceScaling = true;
        const auto wideData = sum3::loadDataset(path, wideSettings);
        require(wideData.xyWidth == 620.0, "active XY width was not preserved");
        const auto wideAtlas = sum3::research::makeAtlas(wideData);
        const auto wideGlobal = sum3::research::makeGlobalRatioVertices(wideData, wideAtlas);
        require(wideGlobal[0].x == 310.0f && wideGlobal[2].x == -310.0f,
                "global projection ignored configured XY width");
        std::filesystem::remove(path);
        std::cout << "global XY ratio 2^53 precision: passed\n";
    }
    catch (...)
    {
        std::filesystem::remove(path);
        throw;
    }
}
