#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>

namespace sum3::scan
{
inline constexpr const char* methodGmpSymmetric =
    "GMP exact Pottus CalculateZTest ceiling signed cube root; independent +/- branches; strict x^3<2y^3; Y=startY+j";
// Two precisely identified implementations of the supplied Pottus Z rule.
// The original-style loop uses GMP for its truncated cube-root seed (not an
// unspecified fast_float). This preserves the author's loop/control flow
// while preventing a rounded floating estimate from corrupting Z.
enum class RootMethod
{
    ExactGmpCeiling,
    PottusOriginalLoop
};
inline constexpr const char* methodPottusLoopSymmetric =
    "GMP exact Pottus original signed truncation plus increment loop; independent +/- branches; strict x^3<2y^3; Y=startY+j";
const char* methodIdentifier(RootMethod method);

// The current scanner and ratio gate use GMP mpz_class. UInt256 remains
// solely for compatibility with the established independent dataset auditor;
// input magnitudes are bounded by signed-64-bit and exact 256-bit values
// suffice for that audit domain.
struct UInt256
{
    std::array<std::uint32_t, 8> words{}; // little-endian 32-bit limbs
    static UInt256 from64(std::uint64_t value);
    static UInt256 cube(std::uint64_t value);
    static UInt256 multiply(const UInt256& a, const UInt256& b);
    static UInt256 add(const UInt256& a, const UInt256& b);
    static UInt256 subtract(const UInt256& a, const UInt256& b); // a >= b
    int compare(const UInt256& rhs) const;
    long double asLongDouble() const;
    std::string decimal() const;
};

// Strict signed ratio condition -cbrt(2) < X/Y < -1, with opposite signs.
// Equivalent exact integer gate: |X| > |Y| && |X|^3 < 2 |Y|^3.
bool allowedRatio(std::uint64_t xMagnitude, std::uint64_t yMagnitude);
// Exact GMP implementation of the provided CalculateZTest body. The final Z
// is the least integer for which x^3+y^3+z^3 >= 0, even for negative sums.
std::string calculateZPottus(const std::string& x, const std::string& y);
std::string calculateZPottusLoop(const std::string& x, const std::string& y);
// Historical nearest-root utility, retained for legacy audit compatibility;
// NOT used by the current CalculateZTest scanner.
std::uint64_t nearestCubeRoot(const UInt256& magnitude);
std::string signedDifference(const UInt256& a, const UInt256& b);

struct Options
{
    std::uint64_t startX = 2'642'071'652'785'000ULL;
    std::uint64_t startY = 2'641'770'614'653'000ULL;
    std::uint32_t xSteps = 1000;
    std::uint32_t ySteps = 1000;
    RootMethod rootMethod = RootMethod::ExactGmpCeiling;
};

struct Sample
{
    std::string x,y,z,k,kpm;
    double xyRatio = 0;
};

struct Stats
{
    std::uint64_t candidateBranches = 0; // exactly 2 * xSteps * ySteps if completed
    std::uint64_t rejectedByRatio = 0;
    std::uint64_t produced = 0;
    std::uint32_t finishedX = 0;
    bool cancelled = false;
};

using Emit = std::function<void(const Sample&)>;
using Progress = std::function<void(const Stats&)>;

void validate(const Options& options);
Stats generate(const Options& options, const Emit& emit,
               const Progress& progress = {}, const std::atomic_bool* cancel = nullptr,
               std::uint32_t startRow = 0, Stats initial = {});
}
