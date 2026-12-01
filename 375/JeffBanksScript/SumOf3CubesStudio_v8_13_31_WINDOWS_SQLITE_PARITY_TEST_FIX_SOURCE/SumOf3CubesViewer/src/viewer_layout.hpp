#pragma once

// Shared geometry for the minimal viewport chrome and its hit targets.
// Keep source-space controls separate from the data visualization: no
// invisible text panels should intercept scientific point selection.
#include <algorithm>

namespace sum3
{
struct HudRect
{
    float x=0, y=0, w=0, h=0;
    bool contains(int px,int py) const
    {
        return w>0 && h>0 && px>=x && px<x+w && py>=y && py<y+h;
    }
};
struct HudLayout
{
    HudRect header{},inspector{},close{},palette{},histogram{},help{},info{};
};
inline HudLayout hudLayout(int width,int height,bool selected)
{
    const float w=float(width),h=float(height);
    const bool compact=w<740.0f;
    const float paletteWidth=std::clamp(w*0.26f,220.0f,270.0f);
    const float inspectorWidth=std::clamp(w*0.31f,320.0f,380.0f);
    HudLayout l{};
    l.header={20,20,compact?w-40:std::min(370.0f,w-paletteWidth-65),70};
    l.palette=compact?HudRect{20,103,std::min(w-40,320.0f),58}:
        HudRect{w-paletteWidth-20,20,paletteWidth,70};
    l.inspector=compact?
        HudRect{20,175,w-40,std::max(0.0f,std::min(540.0f,h-245.0f))}:
        HudRect{w-inspectorWidth-20,110,inspectorWidth,
                std::max(0.0f,std::min(540.0f,h-175.0f))};
    l.close={l.inspector.x+l.inspector.w-46,l.inspector.y+11,30,30};
    // Slice navigation remains available but is opt-in on the Interface menu.
    l.histogram=compact?HudRect{}:
        HudRect{20,h-209,std::min(360.0f,w*0.43f),147};
    l.help={w-128,h-43,108,29};
    l.info={w-240,h-43,104,29};
    if(!selected)l.inspector.h=0;
    return l;
}
}
