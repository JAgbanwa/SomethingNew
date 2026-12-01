#pragma once

// Display-only summaries of the immutable scientific point positions.
// Density stars are aggregates, NOT new cube solutions. Flow segments connect
// per-bin median K statistics across adjacent |X| slices, NOT solution paths.
#include "data.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

namespace sum3::visual
{
struct DensityResult
{
    std::vector<PointVertex> stars;
    std::size_t accountedPoints=0;
    std::size_t densestVoxel=0;
};
inline int sourceSlice(const Dataset& data, std::size_t row, const PointVertex& point)
{
    if (data.metadata.size() == data.vertices.size())
        return static_cast<int>(data.metadata[row].sliceIndex);
    // Synthetic aggregate-only datasets may omit metadata; never hard-code a
    // physical scale into the fallback layer calculation.
    return static_cast<int>(std::lround(-static_cast<double>(point.z) / data.sliceSpacing));
}
// A global-ratio override is an alternate physical coordinate system.
// Never quantize its X values against the per-slice cloud's local X bounds:
// values outside those bounds would collapse into edge bins, inventing a
// density/flow pattern that is absent in the source observations.
inline std::pair<float, float> horizontalBounds(
    const Dataset& data, const std::vector<PointVertex>* overrideVertices = nullptr)
{
    if (!overrideVertices)
        return {data.bounds.minimum[0], data.bounds.maximum[0]};
    if (overrideVertices->size() != data.vertices.size())
        throw std::invalid_argument("projection override size mismatch");
    if (overrideVertices->empty())
        return {data.bounds.minimum[0], data.bounds.maximum[0]};
    auto [smallest, largest] = std::minmax_element(overrideVertices->begin(),
        overrideVertices->end(), [](const PointVertex& a, const PointVertex& b)
        { return a.x < b.x; });
    return {smallest->x, largest->x};
}
inline float unit(float value, float low, float high)
{
    return std::clamp((value-low)/std::max(0.000001f,high-low),0.0f,0.999999f);
}
inline DensityResult makeDensityStars(const Dataset& data, int sliceMode=0,
                                     int currentSlice=0, int interval=1,
                                     const std::vector<PointVertex>* overrideVertices=nullptr)
{
    // Grid only changes how observations are summarized, never data.cpp.
    constexpr int nx=32,ny=32,nz=56;
    struct Bin {double x=0,y=0,z=0;std::size_t n=0,focus=0;};
    std::vector<Bin> bins(std::size_t(nx)*ny*nz);
    const auto& vertices=overrideVertices?*overrideVertices:data.vertices;
    const auto [xLow,xHigh] = horizontalBounds(data,overrideVertices);
    for(std::size_t index=0; index<vertices.size(); ++index)
    {
        const auto& p=vertices[index];
        const int slice=sourceSlice(data,index,p);
        if(slice<0 || std::size_t(slice)>=data.sliceCount)continue;
        if(sliceMode==2 && slice!=currentSlice)continue;
        if(interval>1 && slice%interval!=0)continue;
        const int x=int(unit(p.x,xLow,xHigh)*nx);
        const int y=int(unit(p.y,data.bounds.minimum[1],data.bounds.maximum[1])*ny);
        const int z=int(unit(p.z,data.bounds.minimum[2],data.bounds.maximum[2])*nz);
        auto& b=bins[(std::size_t(z)*ny+std::size_t(y))*nx+std::size_t(x)];
        b.x+=p.x;b.y+=p.y;b.z+=p.z;++b.n;
        if(sliceMode==1 && slice==currentSlice)++b.focus;
    }
    DensityResult result;
    for(const auto& b:bins) result.densestVoxel=std::max(result.densestVoxel,b.n);
    result.stars.reserve(std::min(vertices.size(),bins.size()));
    for(const auto& b:bins)
    {
        if(!b.n)continue;
        result.accountedPoints+=b.n;
        const float intensity=std::log1p(float(b.n))/
            std::max(1.0f,std::log1p(float(result.densestVoxel)));
        const auto byte=[](float v)->std::uint8_t
        {return static_cast<std::uint8_t>(std::clamp(v,0.0f,255.0f));};
        // Spotlight stays meaningful even though a voxel can span many
        // slices: classify by the underlying original samples in that voxel.
        const float spotlight=(sliceMode==1&&b.focus==0)?0.23f:1.0f;
        result.stars.push_back({float(b.x/b.n),float(b.y/b.n),float(b.z/b.n),
            byte(72+179*intensity),byte(214-72*intensity),
            byte(255-63*intensity),byte((75+180*intensity)*spotlight)});
    }
    return result;
}

struct FlowResult
{
    std::vector<PointVertex> segments; // GL_LINES, paired vertices
    std::size_t occupiedBins=0;
    std::size_t connectedPairs=0;
};
inline FlowResult makeFlowStrands(const Dataset& data, bool withinSlice=false,
                                  const std::vector<PointVertex>* overrideVertices=nullptr)
{
    constexpr int bands=24;
    const std::size_t slices=data.sliceCount;
    struct Sample {float x,y;};
    struct Bin {std::vector<Sample> samples;};
    std::vector<Bin> bins(slices*bands);
    const auto& vertices=overrideVertices?*overrideVertices:data.vertices;
    const auto [xLow,xHigh] = horizontalBounds(data,overrideVertices);
    for(std::size_t index=0; index<vertices.size(); ++index)
    {
        const auto& p=vertices[index];
        const int s=sourceSlice(data,index,p);
        if(s<0 || std::size_t(s)>=slices)continue;
        const int band=int(unit(p.x,xLow,xHigh)*bands);
        bins[std::size_t(s)*bands+std::size_t(band)].samples.push_back({p.x,p.y});
    }
    struct Summary {float x=0,y=0;bool valid=false;};
    std::vector<Summary> summaries(bins.size());
    FlowResult result;
    for(std::size_t i=0;i<bins.size();++i)
    {
        auto& values=bins[i].samples;
        if(values.size()<2)continue; // tiny bins are too noisy for a median trace
        ++result.occupiedBins;
        double avgX=0;
        for(const auto& v:values)avgX+=v.x;
        const std::size_t middle=values.size()/2;
        std::nth_element(values.begin(),values.begin()+middle,values.end(),
            [](const Sample& a,const Sample& b){return a.y<b.y;});
        summaries[i]={float(avgX/double(values.size())),values[middle].y,true};
    }
    const float low=data.bounds.minimum[1],high=data.bounds.maximum[1];
    const auto byte=[](float v)->std::uint8_t
    {return static_cast<std::uint8_t>(std::clamp(v,0.0f,255.0f));};
    if(withinSlice)
    {
        // In isolate mode there are no neighboring slices to connect.
        // Join only adjacent populated ratio bands *within* each layer.
        for(std::size_t s=0;s<slices;++s)
        {
            for(int band=1;band<bands;++band)
            {
                const auto& a=summaries[s*bands+std::size_t(band-1)];
                const auto& b=summaries[s*bands+std::size_t(band)];
                if(!a.valid||!b.valid)continue;
                const float t=unit((a.y+b.y)*0.5f,low,high);
                const std::array<std::uint8_t,4> c{
                    byte(70+180*t),byte(225-115*t),byte(255-65*t),205};
                result.segments.push_back({a.x,a.y,-float(data.sliceSpacing)*float(s),c[0],c[1],c[2],c[3]});
                result.segments.push_back({b.x,b.y,-float(data.sliceSpacing)*float(s),c[0],c[1],c[2],c[3]});
                ++result.connectedPairs;
            }
        }
    }
    else
    {
        for(std::size_t s=1;s<slices;++s)
        {
            for(int band=0;band<bands;++band)
            {
                const auto& a=summaries[(s-1)*bands+std::size_t(band)];
                const auto& b=summaries[s*bands+std::size_t(band)];
                if(!a.valid||!b.valid)continue;
                const float t=unit((a.y+b.y)*0.5f,low,high);
                const std::array<std::uint8_t,4> c{
                    byte(70+180*t),byte(225-115*t),byte(255-65*t),205};
                result.segments.push_back({a.x,a.y,-float(data.sliceSpacing)*float(s-1),c[0],c[1],c[2],c[3]});
                result.segments.push_back({b.x,b.y,-float(data.sliceSpacing)*float(s),c[0],c[1],c[2],c[3]});
                ++result.connectedPairs;
            }
        }
    }
    return result;
}
}
