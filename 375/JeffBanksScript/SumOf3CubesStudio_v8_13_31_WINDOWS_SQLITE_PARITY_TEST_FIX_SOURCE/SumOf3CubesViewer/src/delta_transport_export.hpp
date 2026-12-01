#pragma once

#include "delta_transport.hpp"
#include "staged_output.hpp"

#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace sum3::visual
{
// Exports every displayed link that the selected matching policy retained.
// It is not a complete-source census when previews or edge caps are enabled.
inline void exportDeltaTransportsCsv(const Dataset& dataset,
                                     const TransportResult& result,
                                     const std::filesystem::path& destination)
{
    io::StagedOutput staged(destination);
    {
        std::ofstream out(staged.temporaryPath(), std::ios::binary | std::ios::trunc);
        if (!out) throw std::runtime_error("cannot open transport CSV for writing");
        out << "# Exact scanner records; rendered/displayed subset only; "
               "one nearest matched link per source point.\n";
        out << "# input_sample_stride=" << dataset.sampleStride
            << ",limited=" << (result.limited?1:0)
            << ",examined=" << result.examined
            << ",matched=" << result.matched << "\n";
        out << "X1,Y1,Z1,K1,X2,Y2,Z2,K2,deltaAbsX,deltaAbsY,deltaAbsZ,crossKZero\n";
        for (const auto& link:result.links)
        {
            const auto& a=dataset.metadata.at(link.sourceIndex);
            const auto& b=dataset.metadata.at(link.targetIndex);
            out << a.x << ',' << a.y << ',' << a.z << ',' << a.k << ','
                << b.x << ',' << b.y << ',' << b.z << ',' << b.k << ','
                << "1," << link.deltaAbsY << ',' << link.deltaAbsZ << ','
                << (link.crossedKZero ? "1" : "0") << '\n';
        }
        out.flush();
        if (!out) throw std::runtime_error("transport CSV write failed");
    }
    staged.publish();
}
}
