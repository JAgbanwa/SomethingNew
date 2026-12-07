#pragma once

// The horizontal ratio projection changes only world X. A scene's reference
// geometry and camera must follow the currently displayed point positions,
// not the source cloud's possibly much narrower per-slice X bounds.
#include "data.hpp"
#include "fly_navigation.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

namespace sum3::scene
{
inline Bounds boundsForHorizontalProjection(const Dataset& data,
                                            const std::vector<PointVertex>& projected)
{
    if (projected.empty() || projected.size() != data.vertices.size())
        throw std::invalid_argument("projected cloud must match the source cloud");

    Bounds bounds = data.bounds;
    bounds.minimum[0] = projected.front().x;
    bounds.maximum[0] = projected.front().x;
    for (std::size_t i = 0; i < projected.size(); ++i)
    {
        const auto& source = data.vertices[i];
        const auto& point = projected[i];
        // Changing XY-ratio scale must never move a sample to a different K
        // height or |X| slice. Fail loudly if a projection violates that.
        if (!std::isfinite(point.x) || point.y != source.y || point.z != source.z)
            throw std::invalid_argument("horizontal projection modified scientific Y/Z positions");
        bounds.minimum[0] = std::min(bounds.minimum[0], point.x);
        bounds.maximum[0] = std::max(bounds.maximum[0], point.x);
    }
    return bounds;
}

// Frame the full bounding sphere in BOTH viewport directions. The previous
// frame calculation considered vertical FOV only and could crop a wide global
// ratio view in a narrow window. This is a camera/display operation only.
inline void frameDataset(fly::Camera& camera, const Bounds& bounds,
                         int viewportWidth, int viewportHeight)
{
    if (viewportWidth <= 0 || viewportHeight <= 0 ||
        !(camera.fovY > 0.0f) || !(camera.fovY < 3.14159265358979323846f))
        throw std::invalid_argument("invalid viewport or camera field of view");

    double sizeSquared = 0.0;
    double center[3]{};
    for (int axis = 0; axis < 3; ++axis)
    {
        const double low = bounds.minimum[axis];
        const double high = bounds.maximum[axis];
        if (!std::isfinite(low) || !std::isfinite(high) || high < low)
            throw std::invalid_argument("invalid scene bounds");
        center[axis] = low + (high - low) * 0.5;
        sizeSquared += (high - low) * (high - low);
    }
    const double radius = std::max(1.0, std::sqrt(sizeSquared) * 0.5);
    const double halfY = static_cast<double>(camera.fovY) * 0.5;
    const double aspect = static_cast<double>(viewportWidth) / viewportHeight;
    const double halfX = std::atan(std::tan(halfY) * aspect);
    const double halfFov = std::min(halfX, halfY);
    // A sphere at distance d subtends asin(radius / d). The previous
    // tan-based heuristic was insufficient for some viewport aspect ratios.
    const double distance = std::max(500.0, 1.2 * radius / std::sin(halfFov));
    const double farPlane = std::max(15000.0, distance * 8.0);
    const double maxFloat = static_cast<double>(std::numeric_limits<float>::max());
    if (!(distance < maxFloat) || !(farPlane < maxFloat))
        throw std::invalid_argument("scene cannot be framed with float32 camera coordinates");

    camera.target = {static_cast<float>(center[0]), static_cast<float>(center[1]),
                     static_cast<float>(center[2])};
    camera.distance = static_cast<float>(distance);
    camera.farPlane = static_cast<float>(farPlane);
    camera.yaw = 0.7853981634f;
    camera.pitch = 0.4363323129f;
}
}
