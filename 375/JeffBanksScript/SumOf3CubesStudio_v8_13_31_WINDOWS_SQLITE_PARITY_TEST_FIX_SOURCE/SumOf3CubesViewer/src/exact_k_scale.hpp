#pragma once

// Percentile / cancellation measurements are scientific predicates over
// exact integer K, not predicates over a lossy GPU floating-point scale.
// The GPU still receives a double approximation for rendering only.

#include <cmath>
#include <cstddef>
#include <gmpxx.h>
#include <stdexcept>
#include <string>
#include <string_view>

namespace sum3::exact
{
inline bool decimalLess(std::string_view a, std::string_view b)
{
    return a.size() != b.size() ? a.size() < b.size() : a < b;
}

inline mpq_class nonnegativeDoubleFraction(double value)
{
    if (!std::isfinite(value) || value < 0.0)
        throw std::invalid_argument("invalid exact percentage/fraction");
    mpq_class fraction;
    // Exact binary64 rational; no second floating-point multiplication is
    // involved in forming a scientific threshold.
    mpq_set_d(fraction.get_mpq_t(), value);
    fraction.canonicalize();
    return fraction;
}

inline std::string floorNonnegativeThreshold(const mpq_class& threshold)
{
    if (threshold < 0) throw std::invalid_argument("negative K magnitude cutoff");
    mpz_class floor;
    mpz_fdiv_q(floor.get_mpz_t(), mpq_numref(threshold.get_mpq_t()),
               mpq_denref(threshold.get_mpq_t()));
    return floor.get_str();
}

inline bool atOrBelowBound(std::string_view magnitude, std::string_view bound)
{
    return magnitude == bound || decimalLess(magnitude, bound);
}

inline bool atOrBelowFraction(const std::string& magnitude,
                              const mpq_class& threshold)
{
    // Inputs here are canonical nonnegative decimal integers produced by
    // parseInteger. Never convert a scientific K to float for membership.
    return atOrBelowBound(magnitude, floorNonnegativeThreshold(threshold));
}

inline mpq_class percentile99FromRanks(std::string_view low,
                                       std::string_view high,
                                       std::size_t count)
{
    if (!count) return mpq_class(1);
    // NumPy-style linear percentile with EXACT 99/100 rank position.
    // The scan limits bound count well below size_t multiplication overflow.
    const std::size_t remainder = ((count - 1) * 99U) % 100U;
    const mpz_class lowK{std::string(low)}, highK{std::string(high)};
    // The weights are always in [0,100]. On MSVC, size_t is unsigned
    // __int64 but GMPXX has no unique overload for that scalar, so the
    // direct multiplication was ambiguous (C2593). Convert these bounded
    // weights explicitly to unsigned long, a supported GMPXX operand on
    // both 32-bit-long Windows and 64-bit-long Linux. This does not round
    // either K value or change the exact percentile mathematics.
    const auto lowWeight = static_cast<unsigned long>(100U - remainder);
    const auto highWeight = static_cast<unsigned long>(remainder);
    mpq_class value(lowK * lowWeight + highK * highWeight, 100U);
    value.canonicalize();
    return value == 0 ? mpq_class(1) : value;
}

inline mpq_class percentageThreshold(const mpq_class& reference, double percent)
{
    if (!std::isfinite(percent) || percent < 0.0 || percent > 100.0)
        throw std::invalid_argument("invalid cancellation percent");
    return reference * nonnegativeDoubleFraction(percent) / 100;
}
}
