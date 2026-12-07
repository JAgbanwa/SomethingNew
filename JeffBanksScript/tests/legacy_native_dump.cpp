#include "data.hpp"
#include <iomanip>
#include <iostream>
#include <string>
int main(int argc,char** argv)
{
    if(argc!=3)return 2;
    try
    {
        auto points=sum3::loadLegacyPythonDataset(argv[1],std::stoull(argv[2]));
        std::cout<<std::setprecision(17);
        for(std::size_t i=0;i<points.metadata.size();++i)
        {
            const auto& m=points.metadata[i];
            const auto& v=points.vertices[i];
            std::cout<<m.x<<'\t'<<m.y<<'\t'<<m.z<<'\t'<<m.k<<'\t'
                     <<m.plotX<<'\t'<<m.plotY<<'\t'<<m.plotZ<<'\t'
                     <<int(v.r)<<'\t'<<int(v.g)<<'\t'<<int(v.b)<<'\t'<<int(v.a)
                     <<'\n';
        }
        return 0;
    }
    catch(const std::exception& e)
    {
        std::cerr<<e.what()<<'\n';return 1;
    }
}
