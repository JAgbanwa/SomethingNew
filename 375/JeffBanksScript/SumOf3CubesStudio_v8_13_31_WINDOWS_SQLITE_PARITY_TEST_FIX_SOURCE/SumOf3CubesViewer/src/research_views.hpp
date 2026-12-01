#pragma once
// Scientific exploration summaries. These do not modify scanner data or the
// branch-separated vertical K mapping. Aggregation operates on the *displayed* dataset;
// sampled previews are explicitly not full-data statistics.
#include "data.hpp"
#include <gmpxx.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace sum3::research
{
inline bool integerMagnitudeLess(const std::string& a, const std::string& b)
{
    return a.size() < b.size() || (a.size() == b.size() && a < b);
}

inline double logMagnitude(const std::string& integer)
{
    const auto start = integer.find_first_not_of('0');
    if (start == std::string::npos) return 0.0;
    const std::size_t len = integer.size() - start;
    const std::size_t digits = std::min<std::size_t>(15, len);
    double leading = 0.0;
    for (std::size_t i=0; i<digits; ++i)
        leading = leading*10.0 + (integer[start+i]-'0');
    return std::log10(leading) + double(len-digits);
}

struct Summary
{
    std::size_t count = 0;
    std::array<std::size_t,2> branches{};
    std::string minimumAbsK;
    std::size_t minimumIndex = std::numeric_limits<std::size_t>::max();
    double logMinK = 0.0;
    bool present() const { return count != 0; }
    void add(const PointInfo& p, std::size_t index)
    {
        ++count;
        ++branches[p.branch=="(-,+,+)" ? 1 : 0];
        if (minimumIndex==std::numeric_limits<std::size_t>::max() ||
            integerMagnitudeLess(p.absK, minimumAbsK))
        {
            minimumAbsK=p.absK;
            minimumIndex=index;
            logMinK=logMagnitude(p.absK);
        }
    }
};

// Exact stored integer magnitudes are used for minima, rather than doubles.
// The bin's summary is an observation, not an interpolated cube solution.
inline mpq_class exactPointRatio(const PointInfo& point)
{
    const mpz_class numerator(point.x), denominator(point.y);
    if (denominator == 0) throw std::invalid_argument("XYRatio denominator is zero");
    // GMP++ does not canonicalize mpq_class(num,den) automatically.
    // In particular, a negative denominator must be normalized before
    // copying/comparing the rational or GMP may access invalid limbs.
    mpq_class ratio(numerator, denominator);
    ratio.canonicalize();
    return ratio;
}

inline double exactRatioFraction(const mpq_class& ratio,
                                 const mpq_class& minimum, const mpq_class& maximum)
{
    if (minimum == maximum) return 0.5;
    const mpq_class unit((ratio - minimum) / (maximum - minimum));
    return std::clamp(unit.get_d(), 0.0, 1.0);
}

struct Atlas
{
    static constexpr int columns=96;
    static constexpr int rows=56;
    std::vector<Summary> slices;
    std::vector<Summary> cells;
    std::vector<std::array<Summary,2>> branchSlices;
    std::array<Summary,2> branchTotals{};
    double ratioMinimum=0.0,ratioMaximum=0.0; // approximate labels only
    mpq_class ratioMinimumExact, ratioMaximumExact;
    std::size_t total=0;
    std::size_t sliceCount=0;

    int gridX(double ratio) const
    {
        const double range=ratioMaximum-ratioMinimum;
        if(!(range>0.0)) return 0;
        const double unit=std::clamp((ratio-ratioMinimum)/range,0.0,1.0);
        return std::min(columns-1,int(unit*columns));
    }
    int gridXExact(const mpq_class& ratio) const
    {
        const double unit = exactRatioFraction(ratio, ratioMinimumExact, ratioMaximumExact);
        return std::min(columns-1, int(unit*columns));
    }
    int gridY(std::size_t slice) const
    {
        return std::min(rows-1,int((double(slice)/std::max<std::size_t>(1,sliceCount))*rows));
    }
    const Summary& cell(int x,int y) const
    {
        return cells[std::size_t(y)*columns+std::size_t(x)];
    }
};

inline Atlas makeAtlas(const Dataset& data)
{
    Atlas a;
    a.sliceCount=data.sliceCount;
    a.slices.resize(data.sliceCount);
    a.branchSlices.resize(data.sliceCount);
    a.cells.resize(std::size_t(Atlas::columns)*Atlas::rows);
    if(data.metadata.empty()) return a;
    a.ratioMinimumExact=a.ratioMaximumExact=exactPointRatio(data.metadata.front());
    for(const auto& p:data.metadata)
    {
        const mpq_class ratio=exactPointRatio(p);
        if(ratio<a.ratioMinimumExact)a.ratioMinimumExact=ratio;
        if(ratio>a.ratioMaximumExact)a.ratioMaximumExact=ratio;
    }
    // Keep the legacy double fields solely for user-facing approximate ticks.
    a.ratioMinimum=a.ratioMinimumExact.get_d();
    a.ratioMaximum=a.ratioMaximumExact.get_d();
    for(std::size_t i=0;i<data.metadata.size();++i)
    {
        const auto& p=data.metadata[i];
        // Layer identity is discrete source metadata. plotY is a scaled
        // float-oriented display coordinate and cannot recover it reliably.
        const std::size_t slice=p.sliceIndex;
        if(slice>=data.sliceCount)continue;
        a.slices[slice].add(p,i);
        a.branchSlices[slice][p.branch=="(-,+,+)"?1:0].add(p,i);
        a.cells[std::size_t(a.gridY(slice))*Atlas::columns+
                std::size_t(a.gridXExact(exactPointRatio(p)))].add(p,i);
        a.branchTotals[p.branch=="(-,+,+)"?1:0].add(p,i);
        ++a.total;
    }
    return a;
}

// Display-only global ratio map: unlike Python's per-slice renormalisation,
// the same horizontal position means the same ratio in every slice. The input
// vertices are copied before editing, preserving the original observations.
inline std::vector<PointVertex> makeGlobalRatioVertices(const Dataset& data, const Atlas& atlas)
{
    std::vector<PointVertex> result=data.vertices;
    for(std::size_t i=0;i<result.size() && i<data.metadata.size();++i)
    {
        const double unit=exactRatioFraction(exactPointRatio(data.metadata[i]),
            atlas.ratioMinimumExact, atlas.ratioMaximumExact);
        // Match the active dataset projection, not the historical 300-unit
        // default. Scientific X/Y ratios are unchanged by display width.
        result[i].x=float((unit-0.5)*data.xyWidth);
    }
    return result;
}

// Log-scale visual emphasis, not a new classification of number-theoretic
// solutions. The source cloud uses absolute-|K| red highlighting in data.cpp.
inline std::vector<PointVertex> makeAbsoluteKPalette(const Dataset& data)
{
    std::vector<PointVertex> result=data.vertices;
    for(std::size_t i=0;i<result.size() && i<data.metadata.size();++i)
    {
        const double score=logMagnitude(data.metadata[i].absK);
        const double t=std::clamp(score/13.0,0.0,1.0);
        auto byte=[](double value)->std::uint8_t
        {return static_cast<std::uint8_t>(std::clamp(std::lround(value),0L,255L));};
        // Low |K| is warm gold; large |K| recedes as indigo.
        result[i].r=byte(244.0-174.0*t);
        result[i].g=byte(211.0-153.0*t);
        result[i].b=byte(96.0+150.0*t);
        result[i].a=230;
    }
    return result;
}
}
