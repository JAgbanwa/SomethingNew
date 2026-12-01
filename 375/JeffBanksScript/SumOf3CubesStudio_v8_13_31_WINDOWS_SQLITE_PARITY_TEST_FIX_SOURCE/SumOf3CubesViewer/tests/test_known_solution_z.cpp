#include "scanner_core.hpp"

#include <gmpxx.h>

#include <cstdint>
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>

namespace
{
mpz_class cube(const mpz_class& value)
{
    mpz_class result;
    mpz_pow_ui(result.get_mpz_t(), value.get_mpz_t(), 3);
    return result;
}

mpz_class absValue(const mpz_class& value)
{
    return value < 0 ? -value : value;
}

// Recover Z from *known* K to validate the published identity independently.
// It is deliberately NOT the supplied CalculateZTest(x,y) algorithm.
mpz_class exactCubeRoot(const mpz_class& value)
{
    const mpz_class magnitude = absValue(value);
    mpz_class root;
    if (!mpz_root(root.get_mpz_t(), magnitude.get_mpz_t(), 3))
        throw std::runtime_error("known K-X^3-Y^3 is not a perfect cube");
    return value < 0 ? -root : root;
}
}

int main(int argc, char** argv)
{
    try
    {
        if (argc != 2)
            throw std::invalid_argument("usage: sum3_known_solution_z_tests <source-solution-list.tsv>");
        std::ifstream input(argv[1]);
        if (!input) throw std::runtime_error("cannot open independent solution fixture");
        std::string line;
        std::uint64_t total = 0, knownRootMatches = 0, eligible = 0;
        std::uint64_t pottusReferenceMatches = 0, pottusReferenceDiffers = 0, outsideScanner = 0;
        const mpz_class signed64Limit(std::to_string(std::numeric_limits<long long>::max()));
        unsigned examples = 0;
        for (std::uint64_t lineNumber = 1; std::getline(input, line); ++lineNumber)
        {
            if (line.empty() || line[0] == '#') continue;
            for (char& c : line) if (c == ',') c = ' ';
            std::istringstream fields(line);
            std::string source, xs, ys, zs, ks;
            if (!(fields >> source >> xs >> ys >> zs >> ks))
                throw std::runtime_error("invalid fixture row " + std::to_string(lineNumber));
            const mpz_class x(xs), y(ys), z(zs), k(ks);
            ++total;
            if (cube(x)+cube(y)+cube(z) != k)
                throw std::runtime_error("incorrect listed cubic identity on row " + std::to_string(lineNumber));
            if (exactCubeRoot(k-cube(x)-cube(y)) != z)
                throw std::runtime_error("exact cube root failed on row " + std::to_string(lineNumber));
            ++knownRootMatches;

            // The enumeration admits only opposite X/Y signs and positive
            // |X|>|Y| with |X|^3<2|Y|^3; do NOT redefine the known list
            // to make it match the solver's smaller search domain.
            const bool signedBranch = (x > 0 && y < 0 && z <= 0) ||
                                      (x < 0 && y > 0 && z >= 0);
            if (!signedBranch || absValue(x) > signed64Limit ||
                absValue(y) > signed64Limit || x == 0 || y == 0)
            {
                ++outsideScanner;
                continue;
            }
            // GMP get_ui() returns unsigned long, only 32 bits on Windows.
            // Decimal conversion preserves the full signed-64-bit scan range.
            const auto absX = std::stoull(absValue(x).get_str());
            const auto absY = std::stoull(absValue(y).get_str());
            if (!sum3::scan::allowedRatio(absX, absY))
            {
                ++outsideScanner;
                continue;
            }
            ++eligible;
            const std::string expectedPottusZ = sum3::scan::calculateZPottus(xs,ys);
            const mpz_class expectedPottusK = cube(x)+cube(y)+cube(mpz_class(expectedPottusZ));
            if (expectedPottusK < 0 ||
                cube(x)+cube(y)+cube(mpz_class(expectedPottusZ)-1) >= 0)
                throw std::runtime_error("CalculateZTest zero-target ceiling invariant failed");
            std::string computedZ;
            std::string computedK;
            const auto stats = sum3::scan::generate({absX, absY, 1, 1},
                [&](const sum3::scan::Sample& sample)
                {
                    if (sample.x == xs && sample.y == ys)
                    {
                        computedZ = sample.z;
                        computedK = sample.k;
                    }
                });
            if (stats.produced != 2 || computedZ.empty())
                throw std::runtime_error("scanner failed to emit eligible known XY on row " + std::to_string(lineNumber));
            if (computedZ != expectedPottusZ || computedK != expectedPottusK.get_str())
                throw std::runtime_error("production scanner disagrees with exact Pottus ceiling rule on reference row " + std::to_string(lineNumber));
            if (computedZ == zs && computedK == ks)
                ++pottusReferenceMatches;
            else
            {
                ++pottusReferenceDiffers;
                if (examples++ < 6)
                    std::cout << "published arbitrary-K point differs from Pottus's K>=0 choice: row=" << lineNumber
                              << " known Z=" << zs << " K=" << ks
                              << " scanner Z=" << computedZ << " K=" << computedK << '\n';
            }
        }
        if (!total || knownRootMatches != total)
            throw std::runtime_error("known-list regression had no rows or failed exact Z recovery");
        std::cout << "reference_rows=" << total
                  << " exact_known_K_Z_recovered=" << knownRootMatches
                  << " scanner_ratio_eligible=" << eligible
                  << " scanner_pottus_Z_matches=" << pottusReferenceMatches
                  << " scanner_pottus_Z_differs=" << pottusReferenceDiffers
                  << " scanner_outside_domain=" << outsideScanner << '\n';
        std::cout << "PASS: all published reference identities, known-K perfect cube roots,"
                     " and Pottus ceiling-root scanner checks on eligible coordinates.\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
