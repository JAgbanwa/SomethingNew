#include "data.hpp"
#include "scanner_storage.hpp"

#include <filesystem>
#include <algorithm>
#include <array>
#include <string>
#include <cmath>
#include <unordered_map>
#include <iostream>
#include <stdexcept>

namespace
{
void expect(bool value,const char* description)
{
    if(!value)throw std::runtime_error(description);
}
}

int main(int argc,char** argv)
{
    if(argc!=3)throw std::runtime_error("Expected scratch directory and legacy dataset");
    const auto filename=std::filesystem::path(argv[1])/"test_stratified_preview.db";
    std::filesystem::remove(filename);
    try
    {
        // The v8 scanner emits +-- and -++ alternately. The old rowid
        // modulo 14 preview selected only one branch, making branch
        // comparisons scientifically misleading on common 2M-row scans.
        const auto stats=sum3::scan::writeDatabase(
            sum3::scan::Options{3'334'456'000ULL,3'313'345'000ULL,20,20},filename);
        expect(stats.produced==800,"Expected 800 exact observations");
        sum3::Settings allSettings;
        const auto complete=sum3::loadDataset(filename,allSettings);
        expect(complete.vertices.size()==800,"Complete dataset parity");
        sum3::Settings previewSettings;
        previewSettings.sampleStride=14;
        previewSettings.previewLowKPerBranch=0; // isolate original even-stride baseline
        const auto preview=sum3::loadDataset(filename,previewSettings);
        expect(preview.vertices.size()==58,"Expected every 14th per branch");
        std::size_t first=0,second=0;
        for(const auto& record:preview.metadata)
        {
            if(record.branch=="(+,-,-)")++first;
            else if(record.branch=="(-,+,+)")++second;
            else throw std::runtime_error("Unexpected sign branch");
        }
        expect(first==29 && second==29,
            "Both signed branches must survive even-stride sampling");
        expect(preview.sampleStride==14 && preview.loadedRows==58 &&
               preview.referenceRows==complete.vertices.size(),
            "Sampling remains explicitly labeled and bounded");
        // Enriched scientific previews retain the lowest observed |K| on
        // each branch even if the stride skips them. These are *selected*
        // minima, not an unbiased density sample. Calibration remains full.
        sum3::Settings anchorSettings=previewSettings;
        anchorSettings.previewLowKPerBranch=8;
        const auto enriched=sum3::loadDataset(filename,anchorSettings);
        expect(enriched.previewBasePoints==58 &&
               enriched.previewLowKAnchorsAdded>0 &&
               enriched.previewLowKAnchorsAdded<=16 &&
               enriched.vertices.size()==58+enriched.previewLowKAnchorsAdded,
            "Rare anchors supplement rather than replace the base sample");
        expect(enriched.referenceRows==complete.referenceRows &&
               enriched.kLimit==complete.kLimit,
            "Enrichment must not affect full-population normalization");
        auto exactMagnitudeLess=[](const std::string& a,const std::string& b)
        {
            return a.size()!=b.size() ? a.size()<b.size() : a<b;
        };
        for(const auto& branch : {"(+,-,-)","(-,+,+)"})
        {
            const sum3::PointInfo* lowest=nullptr;
            for(const auto& row : complete.metadata)
            {
                if(row.branch==branch &&
                   (!lowest || exactMagnitudeLess(row.absK,lowest->absK)))lowest=&row;
            }
            expect(lowest!=nullptr,"Expected both branches in the complete source");
            bool found=false;
            for(const auto& row : enriched.metadata)
                if(row.x==lowest->x && row.y==lowest->y && row.z==lowest->z &&
                   row.k==lowest->k)found=true;
            expect(found,"Enriched preview must include the exact branch minimum |K|");
        }
        for(std::size_t i=0;i<enriched.metadata.size();++i)
        {
            const auto& sample=enriched.metadata[i];
            bool equal=false;
            for(std::size_t j=0;j<complete.metadata.size();++j)
            {
                const auto& original=complete.metadata[j];
                if(sample.x==original.x && sample.y==original.y &&
                   sample.z==original.z && sample.k==original.k)
                {
                    equal=sample.plotX==original.plotX &&
                          sample.plotY==original.plotY &&
                          sample.plotZ==original.plotZ &&
                          enriched.vertices[i].r==complete.vertices[j].r &&
                          enriched.vertices[i].g==complete.vertices[j].g &&
                          enriched.vertices[i].b==complete.vertices[j].b &&
                          enriched.vertices[i].a==complete.vertices[j].a;
                    break;
                }
            }
            expect(equal,"Enriched point must retain full-data coordinates and colors");
        }
        sum3::Settings cappedSettings=anchorSettings;
        cappedSettings.maxPoints=4;
        const auto capped=sum3::loadDataset(filename,cappedSettings);
        expect(capped.vertices.size()<=4,"Explicit maxPoints must remain a hard limit");
        expect(preview.kLimit == complete.kLimit &&
               preview.maximumAbsK == complete.maximumAbsK,
            "Preview uses full-dataset percentile and maximum K for coordinate calibration");
        // A point selected for display must occupy exactly the same plot
        // coordinates and retain the same GPU colours as the full dataset.
        // Comparing individual identities also detects accidental slice
        // reindexing when the population contains undisplayed slices.
        std::unordered_map<std::string,std::size_t> fullIndices;
        for(std::size_t i=0;i<complete.metadata.size();++i)
        {
            const auto& p=complete.metadata[i];
            fullIndices.emplace(p.x+","+p.y+","+p.z+","+p.k,i);
        }
        for(std::size_t i=0;i<preview.metadata.size();++i)
        {
            const auto& sample=preview.metadata[i];
            const auto it=fullIndices.find(sample.x+","+sample.y+","+sample.z+","+sample.k);
            expect(it!=fullIndices.end(),"Sample must exist in the complete dataset");
            const auto& original=complete.metadata[it->second];
            expect(sample.plotX==original.plotX && sample.plotY==original.plotY &&
                   sample.plotZ==original.plotZ,
                "Sample point must not shift between preview and full dataset");
            const auto& c=complete.vertices[it->second];
            const auto& v=preview.vertices[i];
            expect(v.x==c.x && v.y==c.y && v.z==c.z &&
                   v.r==c.r && v.g==c.g && v.b==c.b && v.a==c.a,
                "Sample position and colour must equal complete view");
        }
        expect(complete.sliceCount==20 && preview.sliceCount==20,
            "Both views preserve |X| slice availability for this fixture");
        // With a deliberately sparse slice selection, a preview must not
        // renumber the displayed slices into consecutive positions. That
        // fabricated equal |X| spacing in previous versions.
        const auto sparseFile=std::filesystem::path(argv[1])/"test_sparse_slice_preview.db";
        std::filesystem::remove(sparseFile);
        const auto sparseRun=sum3::scan::writeDatabase(
            sum3::scan::Options{100,90,7,4},sparseFile);
        expect(sparseRun.produced==56,"Sparse slice fixture generated");
        const auto sparseFull=sum3::loadDataset(sparseFile);
        const auto sparsePreview=sum3::loadDataset(sparseFile,previewSettings);
        bool sawPositiveResidual=false;
        for(std::size_t i=0;i<sparseFull.metadata.size();++i)
        {
            const auto& record=sparseFull.metadata[i];
            const long long k=std::stoll(record.k);
            const auto& vertex=sparseFull.vertices[i];
            expect(k==0 ? vertex.y==0.0f : (k>0 ? vertex.y>0.0f : vertex.y<0.0f),
                   "Plotted vertical sign MUST equal stored signed K for either branch");
            // The default palette is a local per-slice ratio gradient;
            // the |K|<1000 points are enlarged only by the opt-in overlay.
            expect((record.branch=="(+,-,-)")== (vertex.r>vertex.b),
                   "local ratio palette must preserve sign-branch hue");
            // The exact CalculateZTest rule increments Z until K>=0,
            // including the -++ branch. Negative residuals in this fixture
            // would indicate scanner mathematics diverged from that rule.
            expect(k>=0,"Pottus scanner never stores negative K");
            sawPositiveResidual |= k>0;
        }
        expect(sawPositiveResidual,
               "Synthetic scan exercises positive nonzero residuals");
        expect(sparseFull.sliceCount==7 && sparsePreview.sliceCount==7 &&
               sparsePreview.vertices.size()==4,
               "Sparse preview retains all seven reference slice locations");
        bool sawUninterruptedSpacing=false;
        for(const auto& sampled:sparsePreview.metadata)
        {
            if(sampled.plotY>0) sawUninterruptedSpacing=true;
            for(const auto& original:sparseFull.metadata)
                if(original.x==sampled.x && original.y==sampled.y &&
                   original.z==sampled.z && original.k==sampled.k)
                {
                    expect(original.plotY==sampled.plotY &&
                           original.plotX==sampled.plotX &&
                           original.plotZ==sampled.plotZ,
                        "Missing slices must not change sampled coordinates");
                    break;
                }
        }
        expect(sawUninterruptedSpacing,"Sparse fixture sampled more than first slice");
        std::filesystem::remove(sparseFile);

        // The same exact-reference parity must hold under K exclusion.
        sum3::Settings filteredAll;
        filteredAll.excludeAboveMaxKPercent=0.95;
        sum3::Settings filteredPreview=previewSettings;
        filteredPreview.excludeAboveMaxKPercent=0.95;
        const auto cutoffFull=sum3::loadDataset(filename,filteredAll);
        const auto cutoffPreview=sum3::loadDataset(filename,filteredPreview);
        expect(cutoffFull.kLimit==cutoffPreview.kLimit &&
               cutoffFull.referenceRows==cutoffPreview.referenceRows,
            "Full-data percentile calibration must follow active K cutoff");

        // Legacy data can have nonstandard starting rowids (the bundled DB
        // starts at rowid=3). The branch-stratified selection must not depend
        // on rowid parity or the v8 scan_info schema.
        sum3::Settings legacyPreview;
        legacyPreview.sampleStride=2;
        legacyPreview.previewLowKPerBranch=0; // test the unchanged historical stride baseline
        const auto historical=sum3::loadDataset(argv[2],legacyPreview);
        std::size_t historicalFirst=0,historicalSecond=0;
        for(const auto& point:historical.metadata)
        {
            if(point.branch=="(+,-,-)")++historicalFirst;
            else if(point.branch=="(-,+,+)")++historicalSecond;
        }
        expect(historicalFirst==51290 && historicalSecond==51290 &&
               historical.vertices.size()==102580,
               "Legacy preview must retain both sign branches independently");
        const auto fullHistorical=sum3::loadDataset(argv[2]);
        sum3::Settings historicalAnchors;
        historicalAnchors.sampleStride=14;
        historicalAnchors.previewLowKPerBranch=16;
        const auto historicalEnriched=sum3::loadDataset(argv[2],historicalAnchors);
        for(const auto& branch : {"(+,-,-)","(-,+,+)"})
        {
            const sum3::PointInfo* minimum=nullptr;
            for(const auto& row:fullHistorical.metadata)
                if(row.branch==branch &&
                   (!minimum || exactMagnitudeLess(row.absK,minimum->absK)))minimum=&row;
            expect(minimum!=nullptr,"Historical branch has a minimum");
            const auto found=std::find_if(historicalEnriched.metadata.begin(),
                historicalEnriched.metadata.end(),[&](const auto& p)
                {
                    return p.x==minimum->x && p.y==minimum->y &&
                           p.z==minimum->z && p.k==minimum->k;
                });
            expect(found!=historicalEnriched.metadata.end(),
                   "Historical full-source branch minimum must survive sampling");
        }
        expect(historicalEnriched.previewLowKAnchorsAdded<=32 &&
               historicalEnriched.referenceRows==fullHistorical.vertices.size(),
            "Historical enrichment must respect per-branch caps and full reference");
        expect(historical.referenceRows==fullHistorical.vertices.size() &&
               historical.sliceCount==fullHistorical.sliceCount &&
               historical.kLimit==fullHistorical.kLimit &&
               historical.maximumAbsK==fullHistorical.maximumAbsK,
               "Legacy preview must use full-population reference statistics");
        std::filesystem::remove(filename);
        std::cout<<"Scientific preview retains both branches and exact low-K extrema\n";
        return 0;
    }
    catch(...)
    {
        std::filesystem::remove(filename);
        throw;
    }
}
