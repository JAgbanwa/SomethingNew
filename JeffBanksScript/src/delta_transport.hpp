#pragma once

#include "data.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <map>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace sum3::visual
{
// Exact integer-neighbor matches in the *displayed observations only*.
// This is not a physical flow law or a census of links missing in a preview.
// Deltas are in absolute magnitudes, so +1 for |Y| means -1 in signed Y
// on the (+,-,-) branch. Branch sign is preserved, while signed K may flip.
struct TransportOptions
{
    int maxAbsDeltaY = 3;
    int maxAbsDeltaZ = 4;
    bool exactDelta = false;
    int exactDeltaY = 3;
    int exactDeltaZ = 1;
    std::size_t maxSourcePoints = 200'000;
    std::size_t maxLinks = 150'000;
};

struct TransportLink
{
    std::size_t sourceIndex = 0;
    std::size_t targetIndex = 0;
    int deltaAbsY = 0;
    int deltaAbsZ = 0;
    bool crossedKZero = false;
};

struct TransportResult
{
    std::vector<PointVertex> lines;
    std::vector<TransportLink> links;
    std::size_t examined = 0;
    std::size_t matched = 0;
    std::size_t changedKSign = 0;
    bool limited = false;
    std::map<std::pair<int, int>, std::size_t> deltaHistogram;
};

inline std::string decimalIncrement(std::string digits)
{
    for (std::size_t i = digits.size(); i > 0; --i)
    {
        if (digits[i - 1] != '9')
        {
            ++digits[i - 1];
            return digits;
        }
        digits[i - 1] = '0';
    }
    return "1" + digits;
}

inline std::string decimalDecrement(std::string digits)
{
    if (digits == "0") return {};
    for (std::size_t i = digits.size(); i > 0; --i)
    {
        if (digits[i - 1] != '0')
        {
            --digits[i - 1];
            break;
        }
        digits[i - 1] = '9';
    }
    const auto first = digits.find_first_not_of('0');
    return first == std::string::npos ? "0" : digits.substr(first);
}

inline std::string magnitudePlusSmall(std::string magnitude, int change)
{
    if (magnitude.empty()) return {};
    while (change > 0) { magnitude = decimalIncrement(std::move(magnitude)); --change; }
    while (change < 0)
    {
        magnitude = decimalDecrement(std::move(magnitude));
        if (magnitude.empty()) return {};
        ++change;
    }
    return magnitude;
}

inline bool negativeK(const std::string& k)
{
    return !k.empty() && k.front() == '-';
}

inline std::string transportKey(const PointInfo& info)
{
    // The normalized metadata originate from valid signed scanner branches.
    return (info.branch == "(+,-,-)" ? "P|" : "N|") +
           (info.absY.empty() ?
               (info.y[0] == '-' ? info.y.substr(1) : info.y) : info.absY) +
           "|" + info.absZ;
}

inline std::string transportKey(const PointInfo& info,
                                const std::string& absY, const std::string& absZ)
{
    return (info.branch == "(+,-,-)" ? "P|" : "N|") + absY + "|" + absZ;
}

inline TransportResult makeDeltaTransports(const Dataset& data,
                                           const TransportOptions& options = {},
                                           const std::vector<PointVertex>* positions = nullptr)
{
    if (data.metadata.size() != data.vertices.size() ||
        (positions && positions->size() != data.vertices.size()) ||
        options.maxAbsDeltaY < 0 || options.maxAbsDeltaY > 20 ||
        options.maxAbsDeltaZ < 0 || options.maxAbsDeltaZ > 20 ||
        options.maxSourcePoints == 0 || options.maxLinks == 0 ||
        (options.exactDelta && (std::abs(options.exactDeltaY)>20 ||
                                std::abs(options.exactDeltaZ)>20)))
        throw std::invalid_argument("invalid delta transport inputs");

    TransportResult result;
    const auto& vertices = positions ? *positions : data.vertices;
    // Rows are guaranteed by loadDataset() to be sorted by numeric |X|.
    // Index one destination slice at a time rather than all 30 million rows.
    std::vector<std::pair<std::size_t, std::size_t>> ranges;
    for (std::size_t start = 0; start < data.metadata.size();)
    {
        std::size_t end = start + 1;
        while (end < data.metadata.size() &&
               data.metadata[start].absX == data.metadata[end].absX) ++end;
        ranges.emplace_back(start, end);
        start = end;
    }
    const std::size_t stride = std::max<std::size_t>(
        1, (data.metadata.size() + options.maxSourcePoints - 1) / options.maxSourcePoints);
    for (std::size_t slice = 0; slice + 1 < ranges.size(); ++slice)
    {
        const auto [first, end] = ranges[slice];
        const auto [next, nextEnd] = ranges[slice + 1];
        if (decimalIncrement(data.metadata[first].absX) != data.metadata[next].absX)
            continue; // never link across a missing |X| slice
        std::unordered_map<std::string, std::size_t> target;
        target.reserve(nextEnd - next);
        for (std::size_t j = next; j < nextEnd; ++j)
            target.emplace(transportKey(data.metadata[j]), j);
        for (std::size_t i = first; i < end; ++i)
        {
            if (i % stride != 0) continue;
            ++result.examined;
            const auto& info = data.metadata[i];
            const std::string y = info.absY.empty() ?
                (info.y[0] == '-' ? info.y.substr(1) : info.y) : info.absY;
            const int minY = options.exactDelta ? options.exactDeltaY : -options.maxAbsDeltaY;
            const int maxY = options.exactDelta ? options.exactDeltaY : options.maxAbsDeltaY;
            const int minZ = options.exactDelta ? options.exactDeltaZ : -options.maxAbsDeltaZ;
            const int maxZ = options.exactDelta ? options.exactDeltaZ : options.maxAbsDeltaZ;
            std::size_t best = data.metadata.size();
            int chosenY = 0, chosenZ = 0, bestDistance = 1000000;
            for (int dy = minY; dy <= maxY; ++dy)
            {
                const std::string newY = magnitudePlusSmall(y, dy);
                if (newY.empty()) continue;
                for (int dz = minZ; dz <= maxZ; ++dz)
                {
                    const std::string newZ = magnitudePlusSmall(info.absZ, dz);
                    if (newZ.empty()) continue;
                    auto found = target.find(transportKey(info, newY, newZ));
                    if (found == target.end()) continue;
                    const int distance = std::abs(dy) + std::abs(dz);
                    // One deterministic nearest neighbor per source, avoiding
                    // dense artificial all-to-all webs in crowded slices.
                    if (distance < bestDistance ||
                        (distance == bestDistance && found->second < best))
                    {
                        best = found->second;
                        bestDistance = distance;
                        chosenY = dy;
                        chosenZ = dz;
                    }
                }
            }
            if (best == data.metadata.size()) continue;
            if (result.matched >= options.maxLinks)
            {
                result.limited = true;
                return result;
            }
            ++result.matched;
            ++result.deltaHistogram[{chosenY, chosenZ}];
            const bool flip = negativeK(info.k) != negativeK(data.metadata[best].k) &&
                              info.k != "0" && data.metadata[best].k != "0";
            if (flip) ++result.changedKSign;
            result.links.push_back({i,best,chosenY,chosenZ,flip});
            const auto& a = vertices[i];
            const auto& b = vertices[best];
            // Gold denotes signed-K zero-crossings, steel-blue other links.
            const std::uint8_t r = flip ? 244 : 98;
            const std::uint8_t g = flip ? 205 : 164;
            const std::uint8_t blue = flip ? 104 : 242;
            result.lines.push_back({a.x, a.y, a.z, r, g, blue, 175});
            result.lines.push_back({b.x, b.y, b.z, r, g, blue, 175});
        }
    }
    return result;
}
}
