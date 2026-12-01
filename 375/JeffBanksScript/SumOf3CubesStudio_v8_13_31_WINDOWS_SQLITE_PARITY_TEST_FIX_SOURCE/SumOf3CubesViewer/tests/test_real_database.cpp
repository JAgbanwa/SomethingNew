#include "data.hpp"
#include <gmpxx.h>

#include <algorithm>
#include <cmath>
#include <exception>
#include <filesystem>
#include <iostream>
#include <stdexcept>

namespace
{
void require(bool okay, const char* message)
{
    if (!okay) throw std::runtime_error(message);
}
void near(double actual, double expected, double tolerance, const char* message)
{
    if (std::fabs(actual-expected)>tolerance) throw std::runtime_error(message);
}
}

int main(int argc, char** argv)
{
    try
    {
        if (argc!=2) throw std::runtime_error("expected database path");
        const auto data = sum3::loadDataset(argv[1]);
        require(data.loadedRows==205160,"row count mismatch");
        require(data.skippedRows==0,"unexpected parse failures");
        require(data.vertices.size()==205160,"rendered count mismatch");
        require(data.sliceCount==995,"unique |X| slice count mismatch");
        require(data.highlightedCount==1754,"strict |K|<1000 count mismatch");
        near(data.maximumAbsK,1855342.0,1e-7,"max |K| mismatch");
        near(data.kLimit,1326499.82,1e-6,"numpy p99 mismatch");

        struct Expected
        {
            const char* x;
            const char* y;
            const char* z;
            const char* k;
            double px, py, pz;
        };
        // Observed signed-K projection: K/kLimit*180, no sign-branch mirroring.
        constexpr Expected samples[]{
            {"5","-4","-3","34",0,0,0.004613645556318281},
            {"-5","4","4","3",0,0,0.00040708637261631896},
            {"80","-70","-55","2625",-14.571428571428733,225,0.356200576039279},
            {"-495","442","327","29296",12.667443214909747,1470,3.975334124055893},
            {"-707","693","275","216189",128.03631553631547,2106,29.335865269849787},
            {"-999","998","145","57618",150.0,2982,7.818500872469021}
        };
        for (const auto& sample : samples)
        {
            // This reference tuple must survive scientific numeric sorting.
            // Old hard-coded indices came from SQLite's TEXT Y order.
            const auto match = std::find_if(data.metadata.begin(), data.metadata.end(),
                [&](const sum3::PointInfo& point)
                {
                    return point.x==sample.x && point.y==sample.y &&
                           point.z==sample.z && point.k==sample.k;
                });
            require(match != data.metadata.end(), "exact scientific metadata mismatch");
            const auto index = static_cast<std::size_t>(match - data.metadata.begin());
            const auto& point = *match;
            near(point.plotX,sample.px,1e-8,"PlotX mismatch");
            near(point.plotY,sample.py,1e-8,"PlotY mismatch");
            near(point.plotZ,sample.pz,1e-8,"PlotZ mismatch");
            // GPU world coordinates map the original Z-up chart to Y-up.
            const auto& gpu = data.vertices[index];
            near(gpu.x,static_cast<float>(sample.px),0.0001,"GPU X mapping mismatch");
            near(gpu.y,static_cast<float>(sample.pz),0.0001,"GPU Y mapping mismatch");
            near(gpu.z,static_cast<float>(-sample.py),0.0001,"GPU Z mapping mismatch");
        }
        // Numeric Y monotonicity is the scientific ordering invariant, even
        // for historical databases with varying digit lengths.
        for (std::size_t i = 1; i < data.metadata.size(); ++i)
        {
            const auto& previous = data.metadata[i-1];
            const auto& current = data.metadata[i];
            if (previous.absX == current.absX)
                require(mpz_class(previous.y) <= mpz_class(current.y),
                        "signed Y not numerically monotonic within |X| slice");
        }
        std::cout << "supplied examine.db parity: passed\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << "supplied examine.db parity: " << error.what() << '\n';
        return 1;
    }
}
