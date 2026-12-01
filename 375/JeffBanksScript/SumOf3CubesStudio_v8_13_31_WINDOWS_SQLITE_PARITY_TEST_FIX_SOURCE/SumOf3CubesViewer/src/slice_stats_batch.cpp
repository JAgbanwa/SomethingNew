#include "complete_slice_stats.hpp"

#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{
int run(const std::vector<std::filesystem::path>& arguments)
{
    std::filesystem::path database, output;
    for (std::size_t i = 1; i < arguments.size(); ++i)
    {
        const std::string option = arguments[i].string();
        if (option == "--help" || option == "-h")
        {
            std::cout << "sum3_slice_stats --db SOURCE.db --output SLICE_CENSUS.csv\n"
                         "Read-only COMPLETE source census: exact minimum observed |K|, "
                         "counts and witnesses by |X| and signed branch.\n"
                         "Not sampled; memory scales with distinct |X| slices. "
                         "This is not a correctness audit.\n";
            return 0;
        }
        if (i + 1 >= arguments.size())
            throw std::invalid_argument("Missing value for " + option);
        const auto value = arguments[++i];
        if (option == "--db") database = value;
        else if (option == "--output") output = value;
        else throw std::invalid_argument("Unknown option: " + option);
    }
    if (database.empty() || output.empty())
        throw std::invalid_argument("Both --db and --output are required");
    const auto stats = sum3::census::collect(database);
    sum3::census::exportCsv(stats, output);
    std::cout << "Source rows: " << stats.inputRows
              << "\nEligible: " << stats.eligibleRows
              << "\nExcluded sign branches: " << stats.excludedBranches
              << "\nMalformed rows: " << stats.malformedRows
              << "\nDistinct |X| slices: " << stats.slices.size()
              << "\nComplete source CSV: " << output.string() << '\n';
    return 0;
}
}

#ifdef _WIN32
int wmain(int argc, wchar_t** argv)
#else
int main(int argc, char** argv)
#endif
{
    try
    {
        std::vector<std::filesystem::path> args;
        for (int i = 0; i < argc; ++i) args.emplace_back(argv[i]);
        return run(args);
    }
    catch (const std::exception& error)
    {
        std::cerr << "Slice census error: " << error.what() << '\n';
        return 1;
    }
}
