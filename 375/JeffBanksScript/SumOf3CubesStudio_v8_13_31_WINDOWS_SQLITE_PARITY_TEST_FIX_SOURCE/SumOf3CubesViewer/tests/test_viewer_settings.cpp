#include "viewer_settings.hpp"
#include <cassert>
#include <iostream>
int main()
{
    constexpr auto s=sum3::ui::startupSettings;
    static_assert(s.performancePreset==0);
    static_assert(!s.glow && !s.grid && !s.footprint && !s.boundingCube);
    static_assert(s.maxFramesPerSecond==30 && s.maxPointSize==2.0f);
    static_assert(s.palette==0);
    static_assert(sum3::ui::previewStride(0)==1);
    static_assert(sum3::ui::previewStride(150000)==1);
    static_assert(sum3::ui::previewStride(205160)==2);
    static_assert(sum3::ui::previewStride(2'000'000)==14);
    static_assert(sum3::ui::previewStride(30'000'000)==200);
    std::cout<<"Startup Economy and bounded display-preview defaults passed\n";
}
