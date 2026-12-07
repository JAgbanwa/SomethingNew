#include "data.hpp"
#include "scanner_storage.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>
#include <string>

int main(int argc, char** argv)
{
    if (argc != 2) throw std::runtime_error("expected temporary build directory");
    const auto path = std::filesystem::path(argv[1]) / "test_gmp_ratio_exact.db";
    std::filesystem::remove(path);
    try
    {
        const auto scan = sum3::scan::writeDatabase(
            {2'642'071'652'785'000ULL, 2'641'770'614'653'000ULL, 3, 7}, path);
        if (scan.produced != 42 || scan.candidateBranches != 42)
            throw std::runtime_error("unexpected high-magnitude branch count");
        const auto data = sum3::loadDataset(path);
        if (data.vertices.size() != 42 || data.sliceCount != 3)
            throw std::runtime_error("unexpected high-magnitude viewer data count");
        std::map<std::string, std::set<int>> displayedPositions;
        for (const auto& info : data.metadata)
        {
            if (!(info.localRatio01 >= 0.0 && info.localRatio01 <= 1.0))
                throw std::runtime_error("out of bounds local fraction");
            // Same physical (X/Y) ratio has the same position on both branches.
            const int quantized = static_cast<int>(std::round(info.localRatio01 * 1000000));
            displayedPositions[info.absX].insert(quantized);
        }
        for (const auto& [slice, values] : displayedPositions)
        {
            (void)slice;
            if (values.size() != 7 || *values.begin() != 0 || *values.rbegin() != 1000000)
                throw std::runtime_error("exact integer Y changes collapsed into rounded XYRatio bands");
        }
        std::filesystem::remove(path);
        std::cout << "GMP high-magnitude local XY ratio gradient verified\n";
    }
    catch (...)
    {
        std::filesystem::remove(path);
        throw;
    }
}
