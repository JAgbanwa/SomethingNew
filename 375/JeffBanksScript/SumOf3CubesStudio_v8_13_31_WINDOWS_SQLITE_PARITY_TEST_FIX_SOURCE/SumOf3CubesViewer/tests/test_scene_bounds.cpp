#include "data.hpp"
#include "research_views.hpp"
#include "scene_bounds.hpp"

#include <cstdio>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

namespace
{
void require(bool condition, const char* reason)
{
    if (!condition) throw std::runtime_error(reason);
}
void assertNear(double actual, double expected, double tolerance=0.001)
{
    require(std::abs(actual-expected)<=tolerance,"scene coordinate mismatch");
}
}

int main()
{
    // One point per |X| slice means local ratio scaling legitimately centers
    // each point at X=0. Global ratio scaling must NOT inherit this X bound.
    sum3::Dataset data;
    data.xyWidth=620.0;
    data.sliceSpacing=3.0;
    data.sliceCount=2;
    data.vertices={
        {0.0f,3.0f,0.0f,255,0,0,255},
        {0.0f,-5.0f,-3.0f,0,0,255,255}
    };
    data.bounds.minimum[0]=0.0f;data.bounds.maximum[0]=0.0f;
    data.bounds.minimum[1]=-5.0f;data.bounds.maximum[1]=3.0f;
    data.bounds.minimum[2]=-3.0f;data.bounds.maximum[2]=0.0f;
    sum3::PointInfo a,b;
    a.x="5";a.y="-4";a.absK="34";a.branch="(+,-,-)";a.sliceIndex=0;
    b.x="6";b.y="-5";b.absK="13";b.branch="(-,+,+)";b.sliceIndex=1;
    data.metadata={a,b};

    const auto atlas=sum3::research::makeAtlas(data);
    const auto global=sum3::research::makeGlobalRatioVertices(data,atlas);
    require(global.size()==2,"global point count changed");
    assertNear(global[0].x,-310.0);
    assertNear(global[1].x,+310.0);
    require(global[0].y==data.vertices[0].y && global[1].z==data.vertices[1].z,"global ratio projection changed K/slice");

    const auto globalBounds=sum3::scene::boundsForHorizontalProjection(data,global);
    assertNear(globalBounds.minimum[0],-310.0);
    assertNear(globalBounds.maximum[0],+310.0);
    // The K=0 cancellation plane and layer interval are unchanged.
    require(globalBounds.minimum[1]==data.bounds.minimum[1],"global view changed lower K bound");
    require(globalBounds.maximum[1]==data.bounds.maximum[1],"global view changed upper K bound");
    require(globalBounds.minimum[2]==data.bounds.minimum[2],"global view changed first slice bound");
    require(globalBounds.maximum[2]==data.bounds.maximum[2],"global view changed last slice bound");
    require(data.bounds.minimum[0]==0 && data.bounds.maximum[0]==0,"source display bounds were mutated");

    sum3::fly::Camera wide,narrow;
    sum3::scene::frameDataset(wide,globalBounds,1600,900);
    sum3::scene::frameDataset(narrow,globalBounds,240,900);
    assertNear(wide.target.x,0.0);
    assertNear(narrow.target.x,0.0);
    require(narrow.distance>wide.distance,"narrow view must frame a wider horizontal FOV");

    // A bounding sphere must fit the smaller of horizontal/vertical FOVs.
    const double dx=globalBounds.maximum[0]-globalBounds.minimum[0];
    const double dy=globalBounds.maximum[1]-globalBounds.minimum[1];
    const double dz=globalBounds.maximum[2]-globalBounds.minimum[2];
    const double radius=std::sqrt(dx*dx+dy*dy+dz*dz)*0.5;
    const double halfHorizontal=std::atan(std::tan(narrow.fovY*0.5)*240.0/900.0);
    require(std::asin(radius/narrow.distance) < halfHorizontal,"global cloud is clipped in narrow viewport");

    auto changed=global;
    changed[0].y+=1.0f;
    bool rejected=false;
    try { (void)sum3::scene::boundsForHorizontalProjection(data,changed); }
    catch (const std::invalid_argument&) { rejected=true; }
    require(rejected,"invalid projection must be rejected");
    changed=global;
    changed[1].x=std::numeric_limits<float>::quiet_NaN();
    rejected=false;
    try { (void)sum3::scene::boundsForHorizontalProjection(data,changed); }
    catch (const std::invalid_argument&) { rejected=true; }
    require(rejected,"invalid projection must be rejected");
    rejected=false;
    try { (void)sum3::scene::boundsForHorizontalProjection(data,{global.front()}); }
    catch (const std::invalid_argument&) { rejected=true; }
    require(rejected,"invalid projection must be rejected");
}
