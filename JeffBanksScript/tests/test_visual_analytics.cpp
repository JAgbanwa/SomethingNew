#include "visual_analytics.hpp"
#include "viewer_commands.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>

void require(bool ok,const char* msg)
{
    if(!ok)throw std::runtime_error(msg);
}
int main(int argc, char** argv)
{
    static_assert(sum3::ui::paletteBranches-sum3::ui::paletteOriginal==4);
    static_assert(sum3::ui::displayDensity-sum3::ui::displayPoints==2);
    static_assert(sum3::ui::thin100-sum3::ui::thin1==6);
    sum3::Dataset d;
    d.sliceCount=4;
    d.bounds.minimum[0]=-150;d.bounds.maximum[0]=150;
    d.bounds.minimum[1]=-180;d.bounds.maximum[1]=180;
    d.bounds.minimum[2]=-9;d.bounds.maximum[2]=0;
    for(int s=0;s<4;++s)
        for(int i=0;i<10;++i)
            d.vertices.push_back({float(i-5),float(i*2+s),-3.0f*float(s),255,0,0,255});
    const auto original=d.vertices;
    const auto density=sum3::visual::makeDensityStars(d);
    require(density.accountedPoints==d.vertices.size(),"density must conserve source counts");
    require(density.stars.size()<=d.vertices.size(),"no more aggregates than sources");
    require(density.densestVoxel>=1,"nonzero density");
    const auto isolated=sum3::visual::makeDensityStars(d,2,2,1);
    require(isolated.accountedPoints==10,"isolate count must match exact original slice");
    const auto thinned=sum3::visual::makeDensityStars(d,0,0,2);
    require(thinned.accountedPoints==20,"density layer thinning must be exact");
    const auto spotlight=sum3::visual::makeDensityStars(d,1,1,1);
    require(spotlight.accountedPoints==40,"spotlight must retain full sample count");
    const auto flow=sum3::visual::makeFlowStrands(d);
    require(flow.connectedPairs>0,"flow connects adjacent populated slices");
    require(flow.segments.size()==flow.connectedPairs*2,"GL_LINES paired vertices");
    for(const auto& v:flow.segments)
        require(v.x>=-150&&v.x<=150 && v.y>=-180&&v.y<=180 && v.z>=-9&&v.z<=0,
                "flow summaries remain inside source bounds");
    const auto profiles=sum3::visual::makeFlowStrands(d,true);
    require(profiles.segments.size()==2*profiles.connectedPairs,
            "within-slice profile lines must have paired endpoints");
    for(std::size_t i=0;i<original.size();++i)
    {
        const auto& a=original[i],&b=d.vertices[i];
        require(a.x==b.x&&a.y==b.y&&a.z==b.z&&a.r==b.r&&a.a==b.a,
                "source observations changed");
    }
    // An alternate global-ratio projection may spread points far outside the
    // original per-slice X interval. Its aggregate bins must be calibrated
    // to the coordinates actually being summarized, not the local cloud.
    sum3::Dataset alternate;
    alternate.sliceCount = 1;
    alternate.sliceSpacing = 3.0;
    alternate.bounds.minimum[0] = -1.0f;
    alternate.bounds.maximum[0] = 1.0f;
    alternate.bounds.minimum[1] = -1.0f;
    alternate.bounds.maximum[1] = 1.0f;
    alternate.bounds.minimum[2] = -1.0f;
    alternate.bounds.maximum[2] = 1.0f;
    std::vector<sum3::PointVertex> globalOverride;
    for (float x : {-150.0f, -130.0f, -110.0f})
    {
        for (int i = 0; i < 2; ++i)
        {
            alternate.vertices.push_back({0, 0, 0, 10, 20, 30, 255});
            sum3::PointInfo info;
            info.sliceIndex = 0;
            alternate.metadata.push_back(info);
            globalOverride.push_back({x, 0, 0, 10, 20, 30, 255});
        }
    }
    const auto globalDensity = sum3::visual::makeDensityStars(alternate,0,0,1,&globalOverride);
    require(globalDensity.accountedPoints == 6 && globalDensity.stars.size() == 3,
            "global density collapsed distinct ratios against local X bounds");
    const auto globalFlow = sum3::visual::makeFlowStrands(alternate,true,&globalOverride);
    require(globalFlow.occupiedBins == 3,
            "global flow bands collapsed distinct ratios against local X bounds");
    require(alternate.vertices[0].x == 0.0f,
            "global visual aggregation changed the source points");
    if(argc==2)
    {
        const auto real=sum3::loadDataset(argv[1]);
        const auto stars=sum3::visual::makeDensityStars(real);
        const auto threads=sum3::visual::makeFlowStrands(real);
        const auto ribbons=sum3::visual::makeFlowStrands(real,true);
        require(stars.accountedPoints==real.vertices.size(),
                "real database density count conservation");
        require(threads.connectedPairs>0&&ribbons.connectedPairs>0,
                "real database must have both trace types");
        require(stars.stars.size()<real.vertices.size(),
                "voxelization did not aggregate any observations");
        std::cout<<"Real DB: "<<stars.stars.size()<<" aggregate cells, "
                 <<threads.connectedPairs<<" inter-slice median strands, "
                 <<ribbons.connectedPairs<<" intra-slice segments\n";
    }
    std::cout<<"Density aggregates and adjacent-slice K flow statistics: PASS\n";
}
