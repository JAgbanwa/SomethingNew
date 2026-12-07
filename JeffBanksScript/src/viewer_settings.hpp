#pragma once
#include <algorithm>
#include <cstdint>

namespace sum3::ui
{
// Single source of truth for the startup experience. The default is *always*
// Economy, even on a powerful GPU. Higher quality requires an explicit choice.
struct StartupSettings
{
    int performancePreset=0;  // 0 Economy, 1 Balanced, 2 Ultra
    bool glow=false;
    bool grid=false;
    bool footprint=false;
    bool boundingCube=false;
    int palette=0;            // Scientific: avoids luminous default colours
    int maxFramesPerSecond=30;
    float maxPointSize=2.0f;
    int windowWidth=1280;
    int windowHeight=800;
};
inline constexpr StartupSettings startupSettings{};

// Preview limits display RAM on both slow and fast systems. It never deletes
// source observations; the complete SQLite database remains unchanged.
inline constexpr std::uint64_t previewPointBudget=150'000;
inline constexpr std::uint64_t previewStride(std::uint64_t rowCount)
{
    const auto stride=rowCount/previewPointBudget +
        ((rowCount%previewPointBudget)!=0 ? 1ULL : 0ULL);
    return std::clamp<std::uint64_t>(stride,1,10000);
}
}
