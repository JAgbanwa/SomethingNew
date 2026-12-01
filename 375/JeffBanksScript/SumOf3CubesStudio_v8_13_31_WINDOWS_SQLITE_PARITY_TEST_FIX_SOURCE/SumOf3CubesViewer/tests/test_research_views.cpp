#include "research_views.hpp"
#include "research_export.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

void check(bool condition,const char* message)
{
    if(!condition)throw std::runtime_error(message);
}

int main(int argc,char** argv)
{
    using namespace sum3;
    using namespace sum3::research;
    check(integerMagnitudeLess("9","10"),"magnitude ordering across digit length");
    check(!integerMagnitudeLess("100","99"),"magnitude ordering consistency");
    check(logMagnitude("0")==0.0,"zero has stable log magnitude");
    check(logMagnitude("1000000000000000000000000000000")>29.9,
          "large integer magnitude has no float64 precision overflow");
    Dataset data;
    data.sampleStride=7;
    data.sliceCount=2;
    data.bounds.minimum[0]=-150;
    data.bounds.maximum[0]=150;
    data.vertices={{-70,0,0,255,0,0,255},{42,20,0,255,0,0,255},
                   {65,-20,-3,255,0,0,255},{-20,13,-3,255,0,0,255}};
    const auto original=data.vertices;
    auto add=[&](int slice,const char* x,const char* y,const char* k,
                 const char* ratio,const char* branch)
    {
        PointInfo p;
        p.plotY=double(slice*3);
        p.sliceIndex=std::size_t(slice);
        p.x=x;p.y=y;p.z="-12";p.k=k;
        p.absX=slice==0?"100":"101";
        p.absK=(k[0]=='-')?std::string(k+1):std::string(k);
        p.xyRatio=std::stod(ratio);
        p.branch=branch;
        data.metadata.push_back(p);
    };
    add(0,"100","-90","-100000","-1.12","(+,-,-)");
    add(0,"-100","90","-3","-1.15","(-,+,+)");
    add(1,"101","-91","500","-1.10","(+,-,-)");
    add(1,"-101","91","2","-1.16","(-,+,+)");
    const auto atlas=makeAtlas(data);
    check(atlas.total==4,"all observations accounted for");
    check(atlas.branchTotals[0].count==2 && atlas.branchTotals[1].count==2,
          "branch totals conserved");
    check(atlas.slices[0].count==2 && atlas.slices[1].count==2,
          "slice totals conserved");
    check(atlas.slices[0].minimumAbsK=="3" && atlas.slices[0].minimumIndex==1,
          "first slice keeps the exact low K record");
    check(atlas.slices[1].minimumAbsK=="2" && atlas.slices[1].minimumIndex==3,
          "second slice minimum exact negative K magnitude");
    check(atlas.branchSlices[0][1].minimumIndex==1,"branch-level slice minimum");
    std::size_t gridTotal=0;
    for(const auto& cell:atlas.cells)gridTotal+=cell.count;
    check(gridTotal==atlas.total,"map bins conserve every input record");
    const auto comparable=makeGlobalRatioVertices(data,atlas);
    check(comparable.size()==data.vertices.size(),"comparable coordinate cardinality");
    check(comparable[0].x!=data.vertices[0].x,"comparable ratio is new display mapping");
    for(std::size_t i=0;i<data.vertices.size();++i)
    {
        check(comparable[i].y==data.vertices[i].y && comparable[i].z==data.vertices[i].z,
              "global ratio mode must not change plot K or |X| slice");
        check(data.vertices[i].x==original[i].x,"original visualization untouched");
    }
    const auto palette=makeAbsoluteKPalette(data);
    check(palette.size()==data.vertices.size(),"low K palette cardinality");
    check(palette[3].r>palette[0].r,"low |K| stronger gold than high |K|");
    const auto path=std::filesystem::temp_directory_path()/"sum3_research_unit_test.csv";
    exportSliceSummary(data,atlas,path);
    std::ifstream in(path);
    check(bool(in),"CSV created");
    std::string csv((std::istreambuf_iterator<char>(in)),{});
    check(csv.find("preview_stride")!=std::string::npos,"export labels sampling");
    check(csv.find("\"2\"")!=std::string::npos,"exact numeric values exported");
    check(csv.find(",7\n")!=std::string::npos,"stride of preview attached to every record");
    in.close();std::filesystem::remove(path);
    const auto report=std::filesystem::temp_directory_path()/"sum3_research_unit_test.html";
    exportResearchReport(data,atlas,report);
    std::ifstream page(report,std::ios::binary);
    check(bool(page),"illustrated offline report created");
    const std::string html((std::istreambuf_iterator<char>(page)),{});
    check(html.find("DISPLAY SUBSAMPLE")!=std::string::npos,
          "report explicitly warns about scientific preview sampling");
    check(html.find("Scientific field report")!=std::string::npos,
          "report is a complete document");
    check(html.find("Minimum observed |K|")!=std::string::npos,
          "report contains ratio/slice heatmap");
    check(html.find("Signed symmetry")!=std::string::npos,
          "report includes branch comparison");
    check(html.find("id=\"mode-density\"")!=std::string::npos &&
          html.find("id=\"cell-inspector\"")!=std::string::npos,
          "report includes a selectable low-cost density view and inspector");
    check(html.find("id=\"row-search\"")!=std::string::npos,
          "report includes search for source observations");
    check(html.find("-101")!=std::string::npos,
          "report preserves raw signed integer metadata");
    page.close();std::filesystem::remove(report);
    if(argc==2)
    {
        const Dataset real=loadDataset(argv[1]);
        const auto actual=makeAtlas(real);
        std::size_t sum=0;
        for(const auto& slice:actual.slices)sum+=slice.count;
        check(sum==real.metadata.size(),"real DB slice totals conserved");
        std::size_t branchCount=actual.branchTotals[0].count+actual.branchTotals[1].count;
        check(branchCount==real.metadata.size(),"real DB branches conserved");
        check(real.sliceCount==actual.slices.size(),"real DB all slices represented");
        check(actual.gridX(actual.ratioMaximum)==Atlas::columns-1,
              "high boundary is included");
        std::cout << "Real dataset: " << branchCount << " records, "
                  << real.sliceCount << " slices, all accounted for\n";
    }
    std::cout<<"Research map, exact low K, branch comparison and CSV checks passed\n";
}
