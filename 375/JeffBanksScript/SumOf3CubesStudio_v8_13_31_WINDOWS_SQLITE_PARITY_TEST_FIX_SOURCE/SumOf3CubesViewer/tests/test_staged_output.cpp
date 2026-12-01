#include "staged_output.hpp"

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

namespace
{
void check(bool correct, const char* what)
{
    if (!correct) throw std::runtime_error(what);
}
void put(const std::filesystem::path& file, const std::string& value)
{
    std::ofstream out(file, std::ios::binary);
    out << value;
    out.close();
    check(bool(out), "failed to close test file");
}
std::string get(const std::filesystem::path& file)
{
    std::ifstream in(file, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}
}

int main(int argc, char** argv)
{
    if (argc != 2) throw std::invalid_argument("Scratch directory required");
    const auto root = std::filesystem::path(argv[1]) / "staged_output_tests";
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root);
    try
    {
        const auto destination = root / "result.csv";
        {
            sum3::io::StagedOutput staged(destination);
            put(staged.temporaryPath(), "complete scientific output\n");
            check(!std::filesystem::exists(destination),
                  "Unfinished output must not appear under its final name");
            staged.publish();
        }
        check(get(destination) == "complete scientific output\n", "Published result changed");
        bool blocked = false;
        try { sum3::io::StagedOutput repeated(destination); }
        catch (const std::invalid_argument&) { blocked = true; }
        check(blocked && get(destination) == "complete scientific output\n",
              "Existing result must remain byte-for-byte intact");

        const auto abandoned = root / "abandoned.db";
        std::filesystem::path temp;
        {
            sum3::io::StagedOutput staged(abandoned);
            temp = staged.temporaryPath();
            put(temp, "partial");
        }
        check(!std::filesystem::exists(abandoned) && !std::filesystem::exists(temp),
              "Abandoned partial output must be deleted");

        // Race test: two writers may stage for the same destination, but
        // publish must never silently replace the first writer's final file.
        const auto race = root / "same-target.txt";
        sum3::io::StagedOutput first(race);
        sum3::io::StagedOutput second(race);
        put(first.temporaryPath(), "first");
        put(second.temporaryPath(), "second");
        first.publish();
        bool lostRace = false;
        try { second.publish(); }
        catch (const std::exception&) { lostRace = true; }
        check(lostRace && get(race) == "first",
              "Concurrent publication must not overwrite the winner");

        std::filesystem::remove_all(root);
        return 0;
    }
    catch (...)
    {
        std::filesystem::remove_all(root);
        throw;
    }
}
