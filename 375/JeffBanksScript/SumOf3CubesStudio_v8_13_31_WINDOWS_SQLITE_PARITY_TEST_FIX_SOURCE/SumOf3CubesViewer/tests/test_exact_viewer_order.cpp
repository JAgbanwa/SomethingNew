#include "data.hpp"

#include <filesystem>
#include <iostream>
#include <stdexcept>

int main(int argc, char** argv)
{
    if (argc != 2) throw std::runtime_error("expected exact ordering fixture");
    const auto exact = sum3::loadDataset(std::filesystem::path(argv[1]));
    if (exact.vertices.size() != 4 || exact.sliceCount != 2 ||
        exact.metadata[0].absX != "9007199254740992" ||
        exact.metadata[1].absX != "9007199254740992" ||
        exact.metadata[2].absX != "9007199254740993" ||
        exact.metadata[3].absX != "9007199254740993")
        throw std::runtime_error("full-mode |X| order lost exact precision above 2^53");
    if (exact.metadata[0].plotY != 0.0 || exact.metadata[2].plotY != 3.0)
        throw std::runtime_error("incorrect exact slice ordering/depth");
    sum3::Settings mode;
    mode.verticalMapping = sum3::VerticalMapping::BranchSignedAbsK;
    const auto separated = sum3::loadDataset(std::filesystem::path(argv[1]), mode);
    if (separated.vertices.size() != exact.vertices.size())
        throw std::runtime_error("projection changed population");
    for (std::size_t i = 0; i < exact.vertices.size(); ++i)
    {
        if (separated.metadata[i].k != exact.metadata[i].k ||
            separated.metadata[i].x != exact.metadata[i].x ||
            separated.metadata[i].y != exact.metadata[i].y ||
            separated.metadata[i].z != exact.metadata[i].z ||
            separated.vertices[i].y !=
                (separated.metadata[i].branch == "(+,-,-)" ?
                    exact.vertices[i].y : -exact.vertices[i].y))
            throw std::runtime_error("branch-separated view changed the exact data or signed branch");
    }
    std::cout << "exact 2^53 ordering and mode separation: passed\n";
}
