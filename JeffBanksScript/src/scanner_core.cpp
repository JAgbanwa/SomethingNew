#include "scanner_core.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <gmpxx.h>
#include <stdexcept>

namespace sum3::scan
{
UInt256 UInt256::from64(std::uint64_t value)
{
    UInt256 n;
    n.words[0] = static_cast<std::uint32_t>(value);
    n.words[1] = static_cast<std::uint32_t>(value >> 32);
    return n;
}

int UInt256::compare(const UInt256& rhs) const
{
    for (int i = 7; i >= 0; --i)
    {
        if (words[i] != rhs.words[i]) return words[i] < rhs.words[i] ? -1 : 1;
    }
    return 0;
}

UInt256 UInt256::add(const UInt256& a, const UInt256& b)
{
    UInt256 result;
    std::uint64_t carry = 0;
    for (int i = 0; i < 8; ++i)
    {
        const std::uint64_t value = std::uint64_t(a.words[i]) + b.words[i] + carry;
        result.words[i] = static_cast<std::uint32_t>(value);
        carry = value >> 32;
    }
    if (carry) throw std::overflow_error("256-bit addition overflow");
    return result;
}

UInt256 UInt256::subtract(const UInt256& a, const UInt256& b)
{
    if (a.compare(b) < 0) throw std::logic_error("negative unsigned subtraction");
    UInt256 result;
    std::uint64_t borrow = 0;
    for (int i = 0; i < 8; ++i)
    {
        const std::uint64_t subtrahend = std::uint64_t(b.words[i]) + borrow;
        borrow = a.words[i] < subtrahend ? 1 : 0;
        result.words[i] = static_cast<std::uint32_t>(std::uint64_t(a.words[i]) - subtrahend);
    }
    return result;
}

UInt256 UInt256::multiply(const UInt256& a, const UInt256& b)
{
    UInt256 result;
    // The caller must never receive a silently truncated exact product.
    // Even if the low limbs have no carry, nonzero high-limb products that
    // lie entirely beyond bit 255 still indicate overflow.
    for (int i = 0; i < 8; ++i)
    {
        for (int j = 8-i; j < 8; ++j)
        {
            if (a.words[i] && b.words[j])
                throw std::overflow_error("256-bit multiplication overflow");
        }
    }
    for (int i = 0; i < 8; ++i)
    {
        std::uint64_t carry = 0;
        for (int j = 0; j + i < 8; ++j)
        {
            // (2^32-1)^2 + 2(2^32-1) == 2^64-1: no 128-bit type needed.
            const std::uint64_t product =
                std::uint64_t(a.words[i]) * b.words[j] + result.words[i+j] + carry;
            result.words[i+j] = static_cast<std::uint32_t>(product);
            carry = product >> 32;
        }
        if (carry) throw std::overflow_error("256-bit multiplication overflow");
    }
    return result;
}

UInt256 UInt256::cube(std::uint64_t value)
{
    const auto n = from64(value);
    return multiply(multiply(n,n),n);
}

long double UInt256::asLongDouble() const
{
    long double value = 0;
    for (int i = 7; i >= 0; --i)
    {
        value = std::ldexp(value,32) + static_cast<long double>(words[i]);
    }
    return value;
}

std::string UInt256::decimal() const
{
    // Divide unsigned base-2^32 limbs by ten, independently of the CPU's
    // long-double precision or compiler-specific 128-bit extensions.
    UInt256 n = *this;
    std::string digits;
    do
    {
        std::uint64_t remainder = 0;
        for (int i = 7; i >= 0; --i)
        {
            const std::uint64_t current = (remainder << 32) | n.words[i];
            n.words[i] = static_cast<std::uint32_t>(current / 10);
            remainder = current % 10;
        }
        digits.push_back(static_cast<char>('0' + remainder));
    }
    while (n.compare(UInt256{}) != 0);
    std::reverse(digits.begin(),digits.end());
    return digits;
}

namespace
{
// Convert the scanner's 64-bit coordinate without relying on unsigned long
// being 64 bits (it is only 32 bits with the Windows/MSVC ABI).
mpz_class bigUInt(std::uint64_t n)
{
    return mpz_class(std::to_string(n));
}

mpz_class cubeGmp(const mpz_class& value)
{
    mpz_class result;
    mpz_pow_ui(result.get_mpz_t(), value.get_mpz_t(), 3);
    return result;
}

// Exact GMP equivalent of Pottus's CalculateZTest(x,y):
//   z = trunc(cbrt(|x^3+y^3|)) * (sum > 0 ? -1 : +1);
//   while (x^3+y^3+z^3 < 0) ++z;
// For a correctly truncated cube root, the loop takes at most one step.
// Thus z = ceil(real_cbrt(-(x^3+y^3))), with NO nearest-root rounding.
// The GMP integer root avoids fast_float rounding at large magnitudes.
mpz_class pottusRootFromSignedSum(const mpz_class& sum)
{
    if (sum == 0) return 0;
    const mpz_class magnitude = sum < 0 ? -sum : sum;
    mpz_class floorRoot;
    const bool perfectCube = mpz_root(floorRoot.get_mpz_t(), magnitude.get_mpz_t(), 3) != 0;
    if (sum > 0) return -floorRoot;
    return perfectCube ? floorRoot : floorRoot + 1;
}

// The supplied CalculateZTest algorithm's exact control flow:
//   root = trunc(cbrt(abs(sum))); z = (sum > 0 ? -root : root);
//   while (sum + z*z*z < 0) ++z;
// An integer GMP root deliberately replaces the unspecified `fast_float`
// estimate. Keeping the original floating estimate would allow it to start
// above the true integer root, where the one-direction loop cannot recover.
mpz_class pottusOriginalLoopFromSignedSum(const mpz_class& sum)
{
    if (sum == 0) return 0;
    const mpz_class magnitude = sum < 0 ? -sum : sum;
    mpz_class root;
    mpz_root(root.get_mpz_t(), magnitude.get_mpz_t(), 3);
    mpz_class z = sum > 0 ? -root : root;
    while (sum + cubeGmp(z) < 0)
        ++z;
    return z;
}

mpz_class signedRoot(const mpz_class& sum, RootMethod method)
{
    switch (method)
    {
        case RootMethod::ExactGmpCeiling: return pottusRootFromSignedSum(sum);
        case RootMethod::PottusOriginalLoop: return pottusOriginalLoopFromSignedSum(sum);
    }
    throw std::invalid_argument("Unsupported scanner root mode");
}
}

const char* methodIdentifier(RootMethod method)
{
    switch (method)
    {
        case RootMethod::ExactGmpCeiling: return methodGmpSymmetric;
        case RootMethod::PottusOriginalLoop: return methodPottusLoopSymmetric;
    }
    throw std::invalid_argument("Unsupported scanner root mode");
}

std::string calculateZPottusLoop(const std::string& x, const std::string& y)
{
    const mpz_class xValue(x), yValue(y);
    return pottusOriginalLoopFromSignedSum(cubeGmp(xValue)+cubeGmp(yValue)).get_str();
}

std::string calculateZPottus(const std::string& x, const std::string& y)
{
    // Independent reproducible test/audit entry point. No floating point.
    const mpz_class xValue(x), yValue(y);
    return pottusRootFromSignedSum(cubeGmp(xValue)+cubeGmp(yValue)).get_str();
}

bool allowedRatio(std::uint64_t xMagnitude, std::uint64_t yMagnitude)
{
    if (xMagnitude <= yMagnitude || yMagnitude == 0) return false;
    // The strict X/Y < cbrt(2) boundary is exact: X^3 < 2*Y^3.
    return cubeGmp(bigUInt(xMagnitude)) < 2*cubeGmp(bigUInt(yMagnitude));
}

std::uint64_t nearestCubeRoot(const UInt256& magnitude)
{
    if (magnitude.compare(UInt256{}) == 0) return 0;
    // This retained legacy nearest-root audit utility accepts magnitudes
    // made from signed-64-bit coordinates. Reject out-of-domain inputs before
    // a floating approximation can be cast outside the result integer range.
    if (magnitude.compare(UInt256::cube(
        static_cast<std::uint64_t>(std::numeric_limits<long long>::max()))) > 0)
        throw std::out_of_range("Exact cube-root input exceeds signed-64-bit scan domain");
    // Long double supplies only an initial guess. Every final decision is
    // verified against exact 256-bit cubes; the answer cannot inherit rounding
    // errors in cbrtl, even on Windows where long double == double.
    const long double approximation = std::cbrt(magnitude.asLongDouble());
    std::uint64_t estimate = static_cast<std::uint64_t>(std::max(0.0L,approximation));
    int corrections = 0;
    while (estimate && UInt256::cube(estimate).compare(magnitude) > 0 && corrections++ < 64)
        --estimate;
    while (estimate < static_cast<std::uint64_t>(std::numeric_limits<long long>::max()) &&
           UInt256::cube(estimate+1).compare(magnitude) <= 0 && corrections++ < 64)
        ++estimate;
    if (UInt256::cube(estimate).compare(magnitude) > 0 ||
        UInt256::cube(estimate+1).compare(magnitude) <= 0)
    {
        // Hard correctness fallback if a platform has unusually poor cbrt.
        std::uint64_t low = 0, high = static_cast<std::uint64_t>(std::numeric_limits<long long>::max());
        while (low < high)
        {
            const std::uint64_t middle = low + (high-low+1)/2;
            if (UInt256::cube(middle).compare(magnitude) <= 0) low = middle;
            else high = middle-1;
        }
        estimate = low;
    }
    if (estimate == static_cast<std::uint64_t>(std::numeric_limits<long long>::max()))
        return estimate;
    // Round the exact real cube root to the nearest integer, ties-to-even.
    // 8*N ? (2*floor(root)+1)^3 tests the midpoint without floating point.
    auto eight = UInt256::add(magnitude,magnitude);
    eight = UInt256::add(eight,eight);
    eight = UInt256::add(eight,eight);
    const auto midpointCube = UInt256::cube(2*estimate+1);
    const int comparison = eight.compare(midpointCube);
    return comparison > 0 || (comparison == 0 && (estimate & 1)) ? estimate+1 : estimate;
}

std::string signedDifference(const UInt256& a, const UInt256& b)
{
    const int sign = a.compare(b);
    return sign < 0 ? "-" + UInt256::subtract(b,a).decimal()
         : UInt256::subtract(a,b).decimal();
}

void validate(const Options& opts)
{
    // Reject corrupted/unsupported modes before recording any observations.
    static_cast<void>(methodIdentifier(opts.rootMethod));
    const auto maxMagnitude = static_cast<std::uint64_t>(std::numeric_limits<long long>::max());
    if (opts.startX == 0 || opts.startY == 0 || opts.xSteps == 0 || opts.ySteps == 0 ||
        opts.xSteps > 10000 || opts.ySteps > 10000 ||
        std::uint64_t(opts.xSteps)*opts.ySteps > 10'000'000 ||
        opts.startX > maxMagnitude - (opts.xSteps-1) ||
        opts.startY > maxMagnitude - (opts.ySteps-1))
        throw std::invalid_argument("Use positive 64-bit X/Y and 1..10000 steps, at most 10 million XY pairs; no overflow");
}

Stats generate(const Options& opts, const Emit& emit,
               const Progress& progress, const std::atomic_bool* cancel,
               std::uint32_t startRow, Stats initial)
{
    validate(opts);
    if (!emit) throw std::invalid_argument("scan output callback required");
    if (startRow > opts.xSteps || initial.finishedX != startRow ||
        initial.candidateBranches != 2ULL*startRow*opts.ySteps ||
        initial.rejectedByRatio > initial.candidateBranches ||
        initial.produced != initial.candidateBranches-initial.rejectedByRatio)
        throw std::invalid_argument("scan resume checkpoint is inconsistent");
    Stats stats=initial;
    stats.cancelled=false;
    for (std::uint32_t i = startRow; i < opts.xSteps; ++i)
    {
        if (cancel && cancel->load(std::memory_order_relaxed))
        {
            stats.cancelled = true;
            break;
        }
        const std::uint64_t tx = opts.startX + i;
        const mpz_class x = bigUInt(tx);
        const mpz_class xCube = cubeGmp(x);
        const std::string xText = std::to_string(tx);
        for (std::uint32_t j = 0; j < opts.ySteps; ++j)
        {
            // Pottus's supplied nested loops use the *same ty* for BOTH
            // sign branches; the old plus branch's 'ty-1' was incorrect.
            const std::uint64_t ty = opts.startY + j;
            const mpz_class y = bigUInt(ty);
            const mpz_class yCube = cubeGmp(y);
            const bool inRatio = tx > ty && xCube < 2*yCube;
            const std::string yText = std::to_string(ty);
            const double ratio = -static_cast<double>(tx)/static_cast<double>(ty);
            const std::string difference = std::to_string(tx - ty);

            // +-- branch: CalculateZTest(+tx, -ty). The signed sum is positive.
            ++stats.candidateBranches;
            if (inRatio)
            {
                const mpz_class signedSum = xCube-yCube;
                const mpz_class z = signedRoot(signedSum, opts.rootMethod);
                const mpz_class k = signedSum+cubeGmp(z);
                emit({xText,"-"+yText,z.get_str(),k.get_str(),difference,ratio});
                ++stats.produced;
            }
            else ++stats.rejectedByRatio;

            // -++ branch: independent CalculateZTest(-tx, +ty).
            // The ceiling root is one larger than |+-- Z| for non-cubes:
            // never mirror Z or K from the first branch.
            ++stats.candidateBranches;
            if (inRatio)
            {
                const mpz_class signedSum = -xCube+yCube;
                const mpz_class z = signedRoot(signedSum, opts.rootMethod);
                const mpz_class k = signedSum+cubeGmp(z);
                emit({"-"+xText,yText,z.get_str(),k.get_str(),"-"+difference,ratio});
                ++stats.produced;
            }
            else ++stats.rejectedByRatio;
        }
        stats.finishedX=i+1;
        if (progress) progress(stats);
    }
    return stats;
}
} // namespace sum3::scan
