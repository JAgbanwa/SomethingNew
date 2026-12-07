#pragma once

#include "data.hpp"
#include "exact_k_scale.hpp"

#include <cmath>
#include <gmpxx.h>
#include <stdexcept>
#include <vector>

namespace sum3::visual
{
// This is a render-only subset of already displayed observations, NOT a
// rescan, projection of new cubes, or a complete-source statistical count.
// The viewer's physical vertical scale is the full-reference p99(|K|):
// 1% from the plane means |K| <= 0.01 * dataset.kLimit.
struct CancellationHighlight
{
    std::vector<PointVertex> vertices;
    std::size_t displayedMatches = 0;
};

inline CancellationHighlight makeCancellationHighlight(
    const Dataset& dataset, double percent,
    const std::vector<PointVertex>* plotPositions = nullptr)
{
    if (!std::isfinite(percent) || percent < 0.0 || percent > 100.0 ||
        !std::isfinite(dataset.kLimit) || dataset.kLimit <= 0.0 ||
        dataset.metadata.size() != dataset.vertices.size() ||
        (plotPositions && plotPositions->size() != dataset.vertices.size()))
        throw std::invalid_argument("invalid cancellation highlighting input");

    CancellationHighlight result;
    // Loaded scientific datasets carry an exact rational p99(|K|).
    // Synthetic/legacy Dataset instances retain the prior documented
    // double-scale fallback. No integer K is rounded for membership.
    mpq_class reference;
    if (!dataset.kLimitExactNumerator.empty() &&
        !dataset.kLimitExactDenominator.empty())
    {
        reference = mpq_class(mpz_class(dataset.kLimitExactNumerator),
                              mpz_class(dataset.kLimitExactDenominator));
        reference.canonicalize();
    }
    else
    {
        reference = exact::nonnegativeDoubleFraction(dataset.kLimit);
    }
    const mpq_class threshold = exact::percentageThreshold(reference, percent);
    const std::string bound = exact::floorNonnegativeThreshold(threshold);
    const auto& positions = plotPositions ? *plotPositions : dataset.vertices;
    for (std::size_t i = 0; i < dataset.metadata.size(); ++i)
    {
        if (!exact::atOrBelowBound(dataset.metadata[i].absK, bound)) continue;
        auto point = positions[i];
        // Distinct overlay colour independent of the active point palette.
        point.r = 255; point.g = 232; point.b = 98; point.a = 255;
        result.vertices.push_back(point);
    }
    result.displayedMatches = result.vertices.size();
    return result;
}
}
