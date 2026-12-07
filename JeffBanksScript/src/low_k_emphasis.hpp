#pragma once

#include "data.hpp"
#include <stdexcept>
#include <string>
#include <vector>

namespace sum3::visual
{
inline bool magnitudeBelow(const std::string& magnitude, const std::string& bound)
{
    return magnitude.size() < bound.size() ||
        (magnitude.size() == bound.size() && magnitude < bound);
}

// Strict |K| < 1000 (NOT signed K < 1000), using exact integer decimal text.
// GPU rendering alone determines the apparent size; no new source rows.
inline std::vector<PointVertex> makeLowKEmphasis(
    const Dataset& dataset, const std::vector<PointVertex>* positions = nullptr)
{
    if (dataset.metadata.size() != dataset.vertices.size() ||
        (positions && positions->size() != dataset.vertices.size()))
        throw std::invalid_argument("invalid low-K emphasis input");
    const auto& source = positions ? *positions : dataset.vertices;
    std::vector<PointVertex> out;
    for (std::size_t i = 0; i < dataset.metadata.size(); ++i)
    {
        if (!magnitudeBelow(dataset.metadata[i].absK, "1000")) continue;
        auto point = source[i];
        point.r = 255; point.g = 231; point.b = 62; point.a = 255;
        out.push_back(point);
    }
    return out;
}
}
