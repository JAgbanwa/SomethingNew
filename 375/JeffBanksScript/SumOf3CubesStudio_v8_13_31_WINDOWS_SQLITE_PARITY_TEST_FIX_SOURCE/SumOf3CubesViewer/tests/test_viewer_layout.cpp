#include "viewer_layout.hpp"
#include "viewer_presentation.hpp"
#include <array>
#include <iostream>
#include <stdexcept>

static bool intersects(sum3::HudRect a,sum3::HudRect b)
{
    if(a.w<=0||a.h<=0||b.w<=0||b.h<=0)return false;
    return a.x<b.x+b.w && b.x<a.x+a.w &&
           a.y<b.y+b.h && b.y<a.y+a.h;
}
static void check(bool condition,const char* message)
{
    if(!condition)throw std::runtime_error(message);
}
int main()
{
    constexpr int sizes[][2]={{500,800},{640,768},{740,600},
                               {800,600},{1024,768},{1600,1000},{1920,1080}};
    for(const auto& size:sizes)
    {
        for(const bool selected:{false,true})
        {
            const int w=size[0],h=size[1];
            const auto l=sum3::hudLayout(w,h,selected);
            check(!intersects(l.header,l.palette),"header and palette overlap");
            check(!intersects(l.inspector,l.palette),"inspector and palette overlap");
            check(!intersects(l.inspector,l.histogram),"inspector and histogram overlap");
            check(!intersects(l.inspector,l.help),"inspector and help overlap");
            check(!intersects(l.inspector,l.info),"inspector and inspector toggle overlap");
            check(!intersects(l.histogram,l.help),"histogram and help overlap");
            check(!intersects(l.info,l.help),"info and help overlap");
            check(l.header.contains(25,30),"title bounds missing");
            check(l.help.contains(w-105,h-30),"help button missing");
            check(l.info.contains(w-200,h-30),"inspector toggle missing");
            if(w>=740)
            {
                constexpr sum3::HudRect compass{20,110,218,70};
                check(!intersects(compass,l.header),"compass overlaps title");
                check(!intersects(compass,l.histogram),"compass overlaps histogram");
                check(!intersects(compass,l.inspector),"compass overlaps inspector");
            }
            else
                check(l.histogram.w==0,"small view should suppress optional histogram");
            if(selected && l.inspector.h>46)
                check(l.inspector.contains(static_cast<int>(l.close.x+5),
                                           static_cast<int>(l.close.y+5)),
                      "close button outside inspector");
        }
    }
    for(int i=0;i<6;++i)
    {
        check(sum3::presentation::viewName(i)[0]!='\0',"missing view label");
        check(sum3::presentation::paletteName(i)[0]!='\0',"missing palette label");
    }
    check(sum3::presentation::notice("ECONOMY STARTUP").empty(),
          "startup tutorials must not be painted on the viewport");
    check(sum3::presentation::notice("SLICE STATISTICS EXPORTED")=="CSV exported",
          "export notification should be concise");
    check(sum3::presentation::notice("NO OBSERVATIONS IN THE SELECTED TILE")==
              "No observations in this region", "missing meaningful feedback");
    std::cout<<"Compact viewport layout and labels: PASS\n";
}
