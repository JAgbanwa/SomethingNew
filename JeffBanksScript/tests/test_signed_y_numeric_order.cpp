#include "data.hpp"
#include "scanner_storage.hpp"

#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{
void expectOrder(const sum3::Dataset& data,
                 const std::vector<std::string>& expected)
{
    if (data.metadata.size() != expected.size())
        throw std::runtime_error("unexpected scientific point population");
    for (std::size_t i = 0; i < expected.size(); ++i)
    {
        if (data.metadata[i].y != expected[i])
        {
            throw std::runtime_error("signed Y was sorted lexicographically rather than "
                "numerically at record " + std::to_string(i) +
                ": got " + data.metadata[i].y + ", expected " + expected[i]);
        }
    }
}
}

int main(int argc, char** argv)
{
    if (argc != 2) throw std::invalid_argument("expected CTest build directory");
    const auto path = std::filesystem::path(argv[1]) / "numeric_signed_y_order.db";
    std::filesystem::remove(path);
    try
    {
        // Both Y=9 and Y=10 satisfy the exact ratio gate at X=11.
        // SQLite's TEXT Y ASC sorts '10' before '9', which changes which
        // observations enter a scientifically limited display.
        const auto stats = sum3::scan::writeDatabase({11,9,1,2},path);
        if (stats.produced != 4)
            throw std::runtime_error("scanner fixture has an unexpected population");
        sum3::Settings full;
        full.maxPoints = 4;
        expectOrder(sum3::loadDataset(path,full),{"-10","-9","9","10"});
        full.maxPoints = 3;
        expectOrder(sum3::loadDataset(path,full),{"-10","-9","9"});
        sum3::Settings preview;
        preview.sampleStride = 2;
        preview.previewLowKPerBranch = 4;
        expectOrder(sum3::loadDataset(path,preview),{"-10","-9","9","10"});
        std::cout << "exact signed Y ordering and point budget: PASS\n";
    }
    catch (...)
    {
        std::filesystem::remove(path);
        throw;
    }
    std::filesystem::remove(path);
}
