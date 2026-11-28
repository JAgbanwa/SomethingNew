// Dedicated k=375 Booker gap search with Booker--Sutherland style refinements.
// Adapted from ../Algorithm II/bs_worker.cpp at repository commit
// 2020d3092f81f819dd8d70c11382743cf64d6992, itself derived from CE375/CE114.
// See README.md for provenance, exact coverage, and the mathematical proofs.
// Added here: cubic reciprocity modulo 81, exact primitive 5-adic filtering,
// adaptive auxiliary-prime CRT lifting, and an independent absolute z cap.
//
// CE375 gap search: the Booker-Sutherland method for k with cube factors (production k = 375 = 3*5^3),
// restricted to primitive solutions with --primitive. Derived from the CE114 gap worker 1.1.0.
// See README.md.
//
// Changes for k with a cube factor:
//  * roots of k modulo p^e for p | k are built from the structure of z^3 == k (no brute force,
//    any e): with k = p^v u, p !| u,
//      e <= v:  z^3 == 0 (mod p^e)  <=>  p^ceil(e/3) | z;
//      e >  v:  needs 3 | v; then z = p^(v/3) z', z'^3 == u (mod p^(e-v)), z' free mod p^(e-v/3);
//  * --primitive: for every prime p != 3 with p^3 | k (p == 2 mod 3 required), a primitive
//    solution has v_p(d) = 0 or v_p(d) >= 3 (proof in README.md), so d with v_p(d) in {1, 2}
//    are skipped; every hit carries "primitive" = [gcd(x, y, z) == 1].
//
// Every solution of x^3 + y^3 + Z^3 = k with |x| > |y| > |Z| > sqrt(k) has
//   d = |x + y|,  0 < d < alpha |Z|,  alpha = 2^(1/3) - 1,
//   z = |Z|,  z^3 == K (mod d),  K = k * sign(Z),
//   Delta = (4 (z^3 - K)/d - d^2)/3 = (x - y)^2,
// and for k == 3 eps (mod 9), eps = +-1: x == y == Z == eps (mod 3), which fixes
//   z == d (mod 3), and K = k if d == eps (mod 3), K = -k if d == -eps (mod 3).
// Conversely every (d, z) in such a progression with Delta = t^2, t == d (mod 2)
// gives the solution  s = -sign(Z) d,  x = (s + t)/2,  y = (s - t)/2.
//
// For each d in [d_start, d_stop) this worker
//   1. factors d with a segmented (small primes direct, large primes bucketed) sieve,
//   2. computes every cube root of K modulo d (prime roots, Hensel lifting, CRT),
//   3. walks z == root (mod d), z == d (mod 3) through [z_lo(d), z_hi(d)],
//      z_lo = floor(3847 d / 1000) <= d/alpha,  z_hi = ratio_max * d,
//   4. rejects candidates with an exact 2-adic test and 16 exact odd-prime
//      quadratic-residue tests on Delta, and
//   5. decides survivors exactly with GMP and verifies x^3 + y^3 + Z^3 = k.
// The filters are necessary conditions, so no solution in the region is lost.
#include <gmp.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <map>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {
using u64 = uint64_t;
using u32 = uint32_t;
__extension__ typedef unsigned __int128 u128;
__extension__ typedef __int128 i128;
constexpr const char* VERSION = "1.0.1-booker375";
constexpr const char* METHOD = "booker375-native-gap-v1";
constexpr u64 D_STOP_MAX = (1ull << 63) / 243;
constexpr u32 BLOCK = 1u << 16;            // d values per sieve block (per-d arrays stay cache-resident)
constexpr int MAXF = 16;                   // distinct prime factors of d < 2^63 is at most 15
static_assert(sizeof(unsigned long) == 8, "this GMP worker requires a 64-bit unsigned long");
volatile std::sig_atomic_t stop_signal = 0;
void request_stop(int signal_number) { stop_signal = signal_number; }

std::string u128str(u128 v) {
    if (!v) return "0";
    std::string s;
    while (v) { s.push_back(static_cast<char>('0' + static_cast<int>(v % 10))); v /= 10; }
    std::reverse(s.begin(), s.end());
    return s;
}

// ------------------------------------------------------------ arithmetic
// a, b < m: the 128-bit product has high word < m, so one hardware divide gives the remainder.
inline u64 mulmod(u64 a, u64 b, u64 m) {
#if defined(__x86_64__) && defined(__GNUC__)
    u64 hi, lo, q, r;
    __asm__("mulq %3" : "=a"(lo), "=d"(hi) : "a"(a % m), "rm"(b % m) : "cc");
    __asm__("divq %4" : "=a"(q), "=d"(r) : "a"(lo), "d"(hi), "rm"(m) : "cc");
    (void)q;
    return r;
#else
    return static_cast<u64>(static_cast<u128>(a) * b % m);
#endif
}
u64 powmod(u64 a, u64 e, u64 m) {
    u64 r = 1 % m; a %= m;
    while (e) { if (e & 1) r = mulmod(r, a, m); a = mulmod(a, a, m); e >>= 1; }
    return r;
}
// Montgomery arithmetic for odd moduli < 2^63 (used for exponentiations mod large primes).
struct Mont {
    u64 n, ninv, r2;  // ninv = -n^{-1} mod 2^64, r2 = 2^128 mod n
    explicit Mont(u64 n_) : n(n_) {
        u64 inv = n;                                 // Newton: inverse of n mod 2^64
        for (int i = 0; i < 6; ++i) inv *= 2 - n * inv;
        ninv = ~inv + 1;
        u128 r = (static_cast<u128>(1) << 64) % n;
        r2 = static_cast<u64>(r * r % n);
    }
    u64 reduce(u128 t) const {
        u64 m = static_cast<u64>(t) * ninv;
        u128 s = t + static_cast<u128>(m) * n;
        u64 r = static_cast<u64>(s >> 64);
        // t < n^2 < 2^126 and m*n < 2^127, so s cannot overflow 128 bits.
        return r >= n ? r - n : r;
    }
    u64 to(u64 a) const { return reduce(static_cast<u128>(a % n) * r2); }
    u64 from(u64 a) const { return reduce(a); }
    u64 mul(u64 a, u64 b) const { return reduce(static_cast<u128>(a) * b); }
    u64 pow(u64 a, u64 e) const {  // a, result in normal form
        u64 x = to(a), r = to(1);
        while (e) { if (e & 1) r = mul(r, x); x = mul(x, x); e >>= 1; }
        return from(r);
    }
};
u64 pw(u64 a, u64 e, u64 m) {  // a^e mod m for any m >= 1
    if (m == 1) return 0;
    if ((m & 1) && m < (1ull << 63)) return Mont(m).pow(a % m, e);
    return powmod(a, e, m);
}
u64 invmod(u64 a, u64 m) {  // a^{-1} mod m, gcd(a, m) = 1, m < 2^63 (Bezout coefficients stay below m)
    if (m == 1) return 0;
    long long t = 0, nt = 1; u64 r = m, nr = a % m;
    while (nr) { u64 q = r / nr; long long tmp = t - static_cast<long long>(q) * nt; t = nt; nt = tmp; u64 tr = r - q * nr; r = nr; nr = tr; }
    if (r != 1) throw std::runtime_error("internal: non-invertible residue");
    if (t < 0) t += static_cast<long long>(m);
    return static_cast<u64>(t);
}
// u with 3u == 1 (mod t), 3 !| t, t >= 1
inline u64 inv3mod(u64 t) { if (t == 1) return 0; return (t % 3 == 1) ? (2 * (t / 3) + 1) : ((t / 3) + 1); }
u64 mod_signed(long long k, u64 m) { long long r = k % static_cast<long long>(m); return static_cast<u64>(r < 0 ? r + static_cast<long long>(m) : r); }

// ------------------------------------------------------------ cube roots
// Every z mod p with z^3 == a (mod p), for a prime p, p != 3, p !| a.
// One Montgomery context per call (p is odd and < 2^63 here except p = 2).
void cube_roots_prime(u64 a, u64 p, std::vector<u64>& out, bool known_residue = false) {
    out.clear();
    a %= p;
    if (p == 2) { out.push_back(a & 1); return; }
    const bool mont = (p & 1) && p < (1ull << 63);
    std::unique_ptr<Mont> mo; if (mont) mo.reset(new Mont(p));
    auto P = [&](u64 x, u64 e) -> u64 { return mont ? mo->pow(x % p, e) : powmod(x, e, p); };
    if (p % 3 == 2) { out.push_back(P(a, (2 * p - 1) / 3)); return; }
    u64 t = p - 1; int s = 0;
    while (t % 3 == 0) { t /= 3; ++s; }
    if (s == 1) {
        // p == 4, 7 (mod 9): t = (p-1)/3 is prime to 3. If a is a cube, a^t = 1 and r = a^u with
        // 3u == 1 (mod t) is a root; conversely r^3 == a shows a is a cube. So the residue test is
        // r^3 == a itself and costs no extra exponentiation. Any b with zeta = b^t != 1 gives the
        // primitive cube root of unity zeta.
        u64 u = inv3mod(t);
        u64 r = P(a, u);
        if (mulmod(mulmod(r, r, p), r, p) != a) {
            if (known_residue) throw std::runtime_error("internal: cube root check failed");
            return;                                   // not a cubic residue
        }
        u64 zeta = 1;
        for (u64 b = 2; zeta == 1; ++b) zeta = P(b, t);
        out.push_back(r); out.push_back(mulmod(r, zeta, p)); out.push_back(mulmod(r, mulmod(zeta, zeta, p), p));
        return;
    }
    if (!known_residue && P(a, (p - 1) / 3) != 1) return;  // not a cubic residue
    u64 b = 2;
    while (P(b, (p - 1) / 3) == 1) ++b;
    u64 g = P(b, t);                          // generator of the 3-Sylow subgroup (order 3^s)
    u64 zeta = g; for (int i = 1; i < s; ++i) zeta = P(zeta, 3);   // primitive cube root of 1
    u64 u = inv3mod(t);                       // 3u == 1 (mod t)
    u64 r0 = P(a, u);
    u64 w = mulmod(P(r0, 3), invmod(a, p), p);   // in the 3-Sylow subgroup
    u64 y = invmod(w, p), x = 0, p3 = 1, ginv = invmod(g, p);
    for (int i = 0; i < s; ++i) {             // Pohlig-Hellman: g^x = w^{-1}
        u64 c = mulmod(y, P(ginv, x), p);
        u64 e = 1; for (int j = 0; j < s - 1 - i; ++j) e *= 3;
        c = P(c, e);
        u64 digit = (c == 1) ? 0 : (c == zeta ? 1 : 2);
        if (digit == 2 && c != mulmod(zeta, zeta, p)) throw std::runtime_error("internal: cube-root discrete log");
        x += digit * p3; p3 *= 3;
    }
    if (x % 3 != 0) throw std::runtime_error("internal: cube-root residue class");
    u64 r = mulmod(r0, P(g, x / 3), p);
    if (P(r, 3) != a) throw std::runtime_error("internal: cube root check failed");
    out.push_back(r); out.push_back(mulmod(r, zeta, p)); out.push_back(mulmod(r, mulmod(zeta, zeta, p), p));
}

// Lift each root mod p to mod q = p^e (p !| 3a): Newton z <- z - (z^3-a)/(3z^2).
void hensel(u64 a, u64 q, std::vector<u64>& roots) {
    a %= q;
    for (u64& z : roots) {
        for (int it = 0; it < 80; ++it) {
            u64 f = (mulmod(mulmod(z, z, q), z, q) + q - a) % q;
            if (f == 0) break;
            u64 fp = mulmod(3, mulmod(z, z, q), q);
            z = (z + q - mulmod(f, invmod(fp, q), q)) % q;
        }
        if (mulmod(mulmod(z, z, q), z, q) != a) throw std::runtime_error("internal: Hensel lift failed");
    }
}

// ------------------------------------------------------------ the search
struct Counters {
    u128 d_total = 0, d_skipped_mod3 = 0, d_skipped_prim = 0, d_no_roots = 0, d_live = 0, roots = 0, candidates = 0,
        pass_2adic = 0, pass_residue = 0, exact_checks = 0, hits = 0, hits_primitive = 0,
        five_adic_rejected = 0, crt_lifted_classes = 0, crt_survivors = 0;
    std::string json() const {
        std::ostringstream o;
        const std::array<std::pair<const char*, u128>, 15> values = {{
            {"d_total", d_total}, {"d_skipped_mod3", d_skipped_mod3},
            {"d_skipped_prim", d_skipped_prim}, {"d_no_roots", d_no_roots},
            {"d_live", d_live}, {"roots", roots}, {"candidates", candidates},
            {"pass_2adic", pass_2adic}, {"pass_residue", pass_residue},
            {"exact_checks", exact_checks}, {"hits", hits},
            {"hits_primitive", hits_primitive}, {"five_adic_rejected", five_adic_rejected},
            {"crt_lifted_classes", crt_lifted_classes}, {"crt_survivors", crt_survivors}
        }};
        o << '{';
        for (std::size_t i = 0; i < values.size(); ++i) {
            if (i) o << ',';
            o << '\"' << values[i].first << "\":\"" << u128str(values[i].second) << '\"';
        }
        o << '}';
        return o.str();
    }
    void add(const Counters& c) {
        d_total += c.d_total; d_skipped_mod3 += c.d_skipped_mod3; d_skipped_prim += c.d_skipped_prim;
        d_no_roots += c.d_no_roots; d_live += c.d_live; hits_primitive += c.hits_primitive;
        roots += c.roots; candidates += c.candidates; pass_2adic += c.pass_2adic; pass_residue += c.pass_residue;
        exact_checks += c.exact_checks; hits += c.hits;
        five_adic_rejected += c.five_adic_rejected;
        crt_lifted_classes += c.crt_lifted_classes; crt_survivors += c.crt_survivors;
    }
};

constexpr std::array<u32, 16> FP = {5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41, 43, 47, 53, 59, 61};

// Delta == A_p z^3 + B_p (mod p) must be a square mod p (0 included). Constant moduli: no divisions.
// Filter primes J in [J, E). z only needs to be correct modulo the product of those primes.
constexpr std::size_t NBIT = 8;                       // primes 5..29: bit-parallel stage
constexpr u64 P1 = 5ull * 7 * 11 * 13 * 17 * 19 * 23 * 29;            // 2156564410
constexpr std::array<u32, 8> ADV = {64 % 5, 64 % 7, 64 % 11, 64 % 13, 64 % 17, 64 % 19, 64 % 23, 64 % 29};
constexpr u64 P2 = 31ull * 37 * 41 * 43 * 47 * 53 * 59 * 61;          // 18128893780549
template <std::size_t J, std::size_t E>
inline bool residue_ok(u64 z, const u32* Ap, const u32* Bp, const bool* use, const u64* qrmask) {
    if constexpr (J == E) { return true; }
    else {
        constexpr u32 p = FP[J];
        if (use[J]) {
            u32 zr = static_cast<u32>(z % p);
            u32 v = (Ap[J] * (zr * zr % p * zr % p) + Bp[J]) % p;
            if (!((qrmask[J] >> v) & 1)) return false;
        }
        return residue_ok<J + 1, E>(z, Ap, Bp, use, qrmask);
    }
}
// All 16 primes for a 128-bit z.
inline bool residue_all(u128 z, const u32* Ap, const u32* Bp, const bool* use, const u64* qrmask) {
    return residue_ok<0, NBIT>(static_cast<u64>(z % P1), Ap, Bp, use, qrmask)
        && residue_ok<NBIT, FP.size()>(static_cast<u64>(z % P2), Ap, Bp, use, qrmask);
}
struct Config {
    long long k = 375;
    u64 d_start = 0, d_stop = 0, ratio_max = 1024;   // |z| <= ratio_max * d, z held in 128 bits
    u64 chunk = 1ull << 24;      // d values per progress/checkpoint record
    u64 deadline = 0;
    u128 z_max = 0;              // optional inclusive absolute cap; zero means no independent cap
    bool no_filter = false, dump_factors = false, dump_roots = false;
    bool no_reciprocity = false, no_adaptive_sieve = false;
    bool primitive = false;      // skip d that cannot carry a primitive solution
    u64 dump_candidates = 0;     // test mode: print filter verdicts for the first N candidates
};

struct Search {
    Config c;
    int eps3;                                    // eps mod 3 (1 or 2)
    std::vector<u32> small_p;                    // primes 2 <= p < BLOCK, p != 3
    std::vector<u64> small_next;                 // next multiple offset (relative to d_start)
    struct SmallInfo { bool kdiv, killer; std::vector<u64> roots; };
    std::vector<SmallInfo> sinfo;
    struct Entry { u32 p, off; };                // off: bits 0..30 offset in block, bit 31 = killer
    static constexpr u32 KILL = 1u << 31;
    // Buckets are singly linked lists of fixed-size pages drawn from one free pool, so memory
    // stays ~ (pending entries + one partial page per bucket) instead of every bucket keeping
    // the capacity of its fullest moment.
    static constexpr u32 PAGE = 1024;
    struct Page { Entry e[PAGE]; u32 n; Page* next; };
    std::vector<Page*> head;           // head[b]: page being filled (newest first)
    std::vector<Page*> pool;           // free pages
    std::vector<std::unique_ptr<Page>> owned;
    Page* new_page() {
        if (pool.empty()) { owned.emplace_back(new Page); return owned.back().get(); }
        Page* p = pool.back(); pool.pop_back(); return p;
    }
    inline void push(u64 bucket, Entry e) {
        Page*& h = head[bucket];
        if (!h || h->n == PAGE) { Page* np = new_page(); np->n = 0; np->next = h; h = np; }
        h->e[h->n++] = e;
    }
    u64 nblocks = 0, nb = 0, P = 0;
    std::map<std::pair<u64, int>, std::vector<u64>> kdiv_cache;  // roots of k mod p^e, p | k
    // per-block arrays
    std::vector<u64> cof; std::vector<uint8_t> nf, dead; std::vector<std::array<u32, MAXF>> fp; std::vector<std::array<uint8_t, MAXF>> fe;
    std::array<u64, FP.size()> qrmask{};
    std::array<std::array<u32, 64>, FP.size()> invtab{};
    std::array<u32, FP.size()> kmod_pos{}, kmod_neg{};   // k and -k modulo each filter prime
    // zmask[J][A*p+B]: bit z (0 <= z < p) set iff A z^3 + B is a square mod p.
    std::array<std::vector<u64>, FP.size()> zmask;
    // pat0[J][(A*p+B)*p+st] (J < NBIT): bit t set iff residue t*st (mod p) is allowed by zmask[J][A*p+B].
    std::array<std::vector<u64>, NBIT> pat0;

    // A_p = 4/(3d), B_p = -4K/(3d) - d^2/3 (mod p); p | d disables the filter at p.
    template <std::size_t J>
    inline void filter_consts(u64 d, const u32* kp, u32* Ap, u32* Bp, bool* use) const {
        if constexpr (J < FP.size()) {
            constexpr u32 p = FP[J];
            u32 dp = static_cast<u32>(d % p);
            use[J] = dp != 0;
            if (dp) {
                u32 inv3d = invtab[J][(3 * dp) % p], inv3 = invtab[J][3 % p];
                Ap[J] = (4 * inv3d) % p;
                Bp[J] = (2 * p * p - (4 * kp[J] % p) * inv3d % p - (dp * dp % p) * inv3 % p) % p;
            }
            filter_consts<J + 1>(d, kp, Ap, Bp, use);
        }
    }

    explicit Search(const Config& cfg) : c(cfg) {
        long long r9 = ((c.k % 9) + 9) % 9;
        if (r9 != 3 && r9 != 6) throw std::runtime_error("k must be +-3 (mod 9)");
        eps3 = (r9 == 3) ? 1 : 2;
        for (std::size_t i = 0; i < FP.size(); ++i) {
            u32 p = FP[i]; u64 m = 0;
            for (u32 x = 0; x < p; ++x) m |= 1ull << (x * x % p);
            qrmask[i] = m;
            for (u32 x = 1; x < p; ++x) invtab[i][x] = static_cast<u32>(invmod(x, p));
            kmod_pos[i] = static_cast<u32>(mod_signed(c.k, p)); kmod_neg[i] = static_cast<u32>(mod_signed(-c.k, p));
            zmask[i].assign(static_cast<std::size_t>(p) * p, 0);
            for (u32 A = 0; A < p; ++A) for (u32 B = 0; B < p; ++B) {
                u64 zm = 0;
                for (u32 z = 0; z < p; ++z) if ((m >> ((A * (z * z % p * z % p) + B) % p)) & 1) zm |= 1ull << z;
                zmask[i][static_cast<std::size_t>(A) * p + B] = zm;
            }
            if (i < NBIT) {
                pat0[i].assign(static_cast<std::size_t>(p) * p * p, 0);
                for (u32 AB = 0; AB < p * p; ++AB) for (u32 st = 0; st < p; ++st) {
                    u64 pat = 0;
                    for (u32 t = 0; t < p; ++t) if ((zmask[i][AB] >> (t * st % p)) & 1) pat |= 1ull << t;
                    pat0[i][static_cast<std::size_t>(AB) * p + st] = pat;
                }
            }
        }
    }

    bool k_divisible(u64 p) const { return static_cast<u64>(std::llabs(c.k)) % p == 0; }

    // v_p(k) for p | k (p != 3).
    int vk(u64 p) const { int v = 0; for (long long a = std::llabs(c.k); a % static_cast<long long>(p) == 0; a /= static_cast<long long>(p)) ++v; return v; }

    // All z mod p^e with z^3 == k (mod p^e), p | k, p != 3, from the structure (see header).
    const std::vector<u64>& kdiv_roots(u64 p, int e) {
        auto key = std::make_pair(p, e);
        auto it = kdiv_cache.find(key);
        if (it != kdiv_cache.end()) return it->second;
        const int v = vk(p);
        u64 q = 1; for (int i = 0; i < e; ++i) q *= p;                 // p^e <= d < 2^63
        std::vector<u64> r;
        if (e <= v) {
            int m = (e + 2) / 3; u64 step = 1; for (int i = 0; i < m; ++i) step *= p;
            if (q / step > (1ull << 26)) throw std::runtime_error("too many roots mod p^e for p | k");
            for (u64 z = 0; z < q; z += step) r.push_back(z);
        } else if (v % 3 == 0) {
            const int t = v / 3, f = e - v;                               // z = p^t z', z' mod p^(e-t)
            u64 pf = 1; for (int i = 0; i < f; ++i) pf *= p;
            u64 pt = 1; for (int i = 0; i < t; ++i) pt *= p;
            long long u = c.k; for (int i = 0; i < v; ++i) u /= static_cast<long long>(p);
            std::vector<u64> base;
            cube_roots_prime(mod_signed(u, p), p, base, false);
            if (!base.empty() && f > 1) hensel(mod_signed(u, pf), pf, base);
            const u64 lift = q / pt / pf;                                 // p^(e-t-f) = p^(2t) choices
            if (base.size() * lift > (1ull << 26)) throw std::runtime_error("too many roots mod p^e for p | k");
            for (u64 z0 : base) for (u64 j = 0; j < lift; ++j) r.push_back(pt * (z0 + j * pf));
            std::sort(r.begin(), r.end());
        }
        // else: v_p(z^3) would have to equal v, impossible: no roots.
        for (u64 z : r) if (mulmod(mulmod(z, z, q), z, q) != mod_signed(c.k, q)) throw std::runtime_error("internal: kdiv root check");
        return kdiv_cache.emplace(key, std::move(r)).first->second;
    }

    // --primitive: primes p != 3 with p^3 | k. A primitive solution has v_p(d) = 0 or >= 3.
    std::vector<u64> cube_primes;
    void setup_primitive() {
        if (!c.primitive) return;
        long long a = std::llabs(c.k);
        for (long long p = 2; p * p * p <= a; ++p) {     // a shrinks: only primes divide it here
            if (a % p) continue;
            int v = 0; while (a % p == 0) { a /= p; ++v; }
            if (v >= 3) {
                if (p % 3 != 2) throw std::runtime_error("--primitive needs every p with p^3 | k to be == 2 (mod 3)");
                cube_primes.push_back(static_cast<u64>(p));
            }
        }
    }
    // Decided from d itself (not from the sieve's factor lists, which depend on the sieve limit and
    // so on d_stop): the skip/no-root accounting must be identical however a range is split.
    bool prim_skip(u64 d) const {   // v_p(d) in {1, 2} for a cube prime p
        for (u64 p : cube_primes) {
            if (d % p) continue;
            u64 p3 = p * p * p;
            if (d % p3) return true;
        }
        return false;
    }

    void sieve_primes() {
        {   // P = isqrt(d_stop - 1): every composite d < d_stop has a prime factor <= P
            u64 x = static_cast<u64>(__builtin_sqrtl(static_cast<long double>(c.d_stop - 1)));
            while (x * x > c.d_stop - 1) --x;
            while ((x + 1) * (x + 1) <= c.d_stop - 1) ++x;
            P = x;
        }
        u64 L = c.d_stop - c.d_start;
        nblocks = (L + BLOCK - 1) / BLOCK;
        nb = P / BLOCK + 2;
        head.assign(nb, nullptr);
        std::vector<u64> comp(((P >> 1) >> 6) + 2, 0);  // bit i <-> odd number 2i+1 is composite
        auto is_comp = [&](u64 i) { return (comp[i >> 6] >> (i & 63)) & 1; };
        for (u64 i = 1; (2 * i + 1) * (2 * i + 1) <= P; ++i)
            if (!is_comp(i)) for (u64 j = (2 * i + 1) * (2 * i + 1) / 2; j <= P / 2; j += 2 * i + 1) comp[j >> 6] |= 1ull << (j & 63);
        auto add_prime = [&](u64 p) {
            if (p == 3 && !c.dump_factors) return;
            u64 off = (p - c.d_start % p) % p;
            if (p < BLOCK) { small_p.push_back(static_cast<u32>(p)); small_next.push_back(off); return; }
            if (off >= L) return;
            u64 blk = off / BLOCK;
            // Precompute once: k is not a cube mod p (p == 1 mod 3), so every multiple of p is dead.
            bool killer = !c.dump_factors && p % 3 == 1 && !k_divisible(p) && pw(mod_signed(c.k, p), (p - 1) / 3, p) != 1;
            push(blk % nb, {static_cast<u32>(p), static_cast<u32>(off % BLOCK) | (killer ? KILL : 0u)});
        };
        if (P >= 2) add_prime(2);
        for (u64 i = 1; 2 * i + 1 <= P; ++i) if (!is_comp(i)) add_prime(2 * i + 1);
        std::vector<u64>().swap(comp);
        sinfo.resize(small_p.size());
        small_index.assign(BLOCK, -1);
        for (std::size_t t = 0; t < small_p.size(); ++t) small_index[small_p[t]] = static_cast<int32_t>(t);
        std::vector<u64> tmp;
        for (std::size_t i = 0; i < small_p.size(); ++i) {
            u64 p = small_p[i]; SmallInfo& s = sinfo[i];
            s.kdiv = (p == 3) || k_divisible(p);
            s.killer = false;
            if (!s.kdiv) { cube_roots_prime(mod_signed(c.k, p), p, tmp); s.roots = tmp; s.killer = tmp.empty(); }
        }
    }

    // Record prime p dividing d = base + i: divide out its full power.
    inline void hit(u32 i, u64 p, bool killer) {
        if (dead[i]) return;
        if (killer && !c.dump_factors) { dead[i] = 1; return; }
        int e = 0; u64 v = cof[i];
        while (v % p == 0) { v /= p; ++e; }
        cof[i] = v;
        if (nf[i] >= MAXF) throw std::runtime_error("internal: too many prime factors");
        fp[i][nf[i]] = static_cast<u32>(p); fe[i][nf[i]] = static_cast<uint8_t>(e); ++nf[i];
    }

    // Roots of k modulo d from its factorization. Returns false if none.
    std::array<std::vector<u64>, MAXF + 1> rsbuf;   // reused per-factor root lists
    std::vector<u64> crt_tmp;
    std::vector<int32_t> small_index;                  // small_index[p] = index in small_p, or -1

    bool roots_of_k(u32 i, std::vector<u64>& R, u64& M) {
        R.assign(1, 0); M = 1;
        int n = nf[i] + (cof[i] > 1 ? 1 : 0);
        auto& rs = rsbuf;
        auto prime_of = [&](int j) -> u64 { return j < nf[i] ? fp[i][j] : cof[i]; };
        auto exp_of = [&](int j) -> int { return j < nf[i] ? fe[i][j] : 1; };
        // Existence first (cheap), CRT afterwards.
        for (int j = 0; j < n; ++j) {
            u64 p = prime_of(j); int e = exp_of(j);
            if (k_divisible(p)) { rs[j] = kdiv_roots(p, e); }
            else {
                int32_t si = (p < small_index.size()) ? small_index[p] : -1;
                if (si >= 0) rs[j] = sinfo[static_cast<std::size_t>(si)].roots;
                else cube_roots_prime(mod_signed(c.k, p), p, rs[j], false);
                if (!rs[j].empty() && e > 1) { u64 q = 1; for (int t = 0; t < e; ++t) q *= p; hensel(mod_signed(c.k, q), q, rs[j]); }
            }
            if (rs[j].empty()) return false;
        }
        for (int j = 0; j < n; ++j) {
            u64 p = prime_of(j); int e = exp_of(j); u64 q = 1; for (int t = 0; t < e; ++t) q *= p;
            if (M == 1) { R.assign(rs[j].begin(), rs[j].end()); M = q; continue; }
            u64 inv = invmod(M % q, q);
            crt_tmp.clear();
            for (u64 r : R) { u64 rq = r % q; for (u64 s2 : rs[j]) crt_tmp.push_back(r + M * mulmod((s2 + q - rq) % q, inv, q)); }
            R.swap(crt_tmp); M *= q;
        }
        return true;
    }

    void exact(u64 d, u128 z, long long K, Counters& ct) {
        ++ct.exact_checks;
        mpz_t zz, dd, N, t, D3, x, y, s, a, b, cc, sum;
        mpz_inits(zz, dd, N, t, D3, x, y, s, a, b, cc, sum, nullptr);
        mpz_set_ui(zz, static_cast<unsigned long>(z >> 64)); mpz_mul_2exp(zz, zz, 64);
        mpz_add_ui(zz, zz, static_cast<unsigned long>(static_cast<u64>(z))); mpz_set_ui(dd, d);
        mpz_pow_ui(N, zz, 3); if (K >= 0) mpz_sub_ui(N, N, static_cast<unsigned long>(K)); else mpz_add_ui(N, N, static_cast<unsigned long>(-K));
        mpz_mul_ui(N, N, 4);
        mpz_pow_ui(t, dd, 3); mpz_sub(N, N, t);               // N = 4(z^3 - K) - d^3 = 3 d Delta
        mpz_mul_ui(D3, dd, 3);
        bool ok = false, prim = false;
        if (mpz_sgn(N) >= 0 && mpz_divisible_p(N, D3)) {
            mpz_divexact(N, N, D3);
            if (mpz_perfect_square_p(N)) {
                mpz_sqrt(t, N);
                if (mpz_even_p(t) == mpz_even_p(dd)) {
                    // s = -sign(Z) d with Z = z if K = k, Z = -z if K = -k.
                    bool zpos = (K == c.k);
                    mpz_set(s, dd); if (zpos) mpz_neg(s, s);
                    mpz_add(x, s, t); mpz_divexact_ui(x, x, 2);
                    mpz_sub(y, s, t); mpz_divexact_ui(y, y, 2);
                    mpz_set(cc, zz); if (!zpos) mpz_neg(cc, cc);
                    mpz_pow_ui(a, x, 3); mpz_pow_ui(b, y, 3); mpz_add(sum, a, b); mpz_pow_ui(a, cc, 3); mpz_add(sum, sum, a);
                    if (mpz_cmp_si(sum, c.k) != 0) throw std::runtime_error("internal: hit fails x^3+y^3+z^3 = k");
                    mpz_gcd(a, x, y); mpz_gcd(a, a, cc);
                    prim = mpz_cmp_ui(a, 1) == 0;
                    ok = !c.primitive || prim;
                    if (ok) {
                        char *sx = mpz_get_str(nullptr, 10, x), *sy = mpz_get_str(nullptr, 10, y), *sz = mpz_get_str(nullptr, 10, cc);
                        std::cout << "{\"type\":\"hit\",\"k\":\"" << c.k << "\",\"x\":\"" << sx << "\",\"y\":\"" << sy
                                  << "\",\"z\":\"" << sz << "\",\"d\":\"" << d << "\",\"primitive\":" << (prim ? "true" : "false")
                                  << ",\"method\":\"" << METHOD << "\"}\n" << std::flush;
                        free(sx); free(sy); free(sz);
                    }
                }
            }
        }
        if (ok) { ++ct.hits; if (prim) ++ct.hits_primitive; }
        mpz_clears(zz, dd, N, t, D3, x, y, s, a, b, cc, sum, nullptr);
    }

    // zm[J]: allowed residues of z mod p; mp[J] = M mod p.
    template <std::size_t J>
    inline void fill_steps(u128 M, u64* zm, u32* mp, const u32* Ap, const u32* Bp, const bool* use) const {
        if constexpr (J < FP.size()) {
            constexpr u32 p = FP[J];
            zm[J] = use[J] ? zmask[J][static_cast<std::size_t>(Ap[J]) * p + Bp[J]] : ((1ull << p) - 1);
            mp[J] = static_cast<u32>(M % p);
            fill_steps<J + 1>(M, zm, mp, Ap, Bp, use);
        }
    }
    template <std::size_t J>
    static inline void fill_res(u128 z, u32* zr) {
        if constexpr (J < FP.size()) { zr[J] = static_cast<u32>(z % FP[J]); fill_res<J + 1>(z, zr); }
    }
    template <std::size_t J>
    static inline bool step_ok(u32 t, const u32* zr, const u32* mp, const u64* zm) {
        if constexpr (J == FP.size()) { return true; }
        else {
            constexpr u32 p = FP[J];
            if (!((zm[J] >> ((zr[J] + t * mp[J]) % p)) & 1)) return false;
            return step_ok<J + 1>(t, zr, mp, zm);
        }
    }

    bool reciprocity_active() const { return !c.no_reciprocity && std::llabs(c.k) == 375; }

    void scan_d(u64 d, const std::vector<u64>& rootsK, long long K, Counters& ct) {
        // These roots were already computed even when an absolute z cap
        // leaves no candidates. Keep gap/root accounting valid in that case.
        ct.roots += rootsK.size();
        u128 zlo = static_cast<u128>(d) * 3847 / 1000;
        if (zlo < 1) zlo = 1;
        u128 zhi = static_cast<u128>(c.ratio_max) * d;
        if (c.z_max && c.z_max < zhi) zhi = c.z_max;
        if (zhi < zlo) return;
        const u64 dm3 = d % 3;
        std::array<u32, FP.size()> Ap{}, Bp{}; std::array<bool, FP.size()> use{};
        filter_consts<0>(d, K == c.k ? kmod_pos.data() : kmod_neg.data(), Ap.data(), Bp.data(), use.data());
        const bool odd = d & 1;
        u64 dinv = 0; const u64 Kw = static_cast<u64>(K), d2 = d * d;
        if (odd) { dinv = d; for (int it = 0; it < 6; ++it) dinv *= 2 - d * dinv; }
        constexpr u64 INV3 = 0xAAAAAAAAAAAAAAABull;
        // Modulo 27 enforces integral Delta with 9 | Delta. For |k|=375,
        // cubic reciprocity also gives x == y == Z (mod 9), hence
        // Z == (4k/3) d^{-2} (mod 81). In this function z=|Z| and K=sign(Z)k.
        // The stronger condition is valid for nonprimitive 375 hits too:
        // their gcd is 5 and division by 5 gives an integer solution for 3.
        const bool reciprocity = reciprocity_active();
        const u32 base_factor = reciprocity ? 81 : 9;
        const u64 M = static_cast<u64>((odd ? 2 : 1) * base_factor) * d;
        const u64 Q = 27 * d, KQ = mod_signed(K, Q);
        const u32 d27 = static_cast<u32>(d % 27), dd27 = d27 * d27 % 27;
        const u32 nj = static_cast<u32>(M / d);
        const u64 inv81 = reciprocity ? invmod(d % 81, 81) : 0;
        const u64 r81 = reciprocity ? mod_signed(4 * K / 3, 81) * inv81 * inv81 % 81 : 0;
        const u64 zlo64 = static_cast<u64>(zlo), zloM = zlo64 % M;

        // Primitive solutions with 5|d have x,y units modulo 5, so
        // v_5(z^3-K)=v_5(d). This is constant on each root modulo d:
        // z is divisible by 5 and changing it by d changes its cube by a
        // multiple of 5^(v_5(d)+2). Thus reject entire root classes cheaply.
        u64 five_modulus = 0;
        if (c.primitive && std::llabs(c.k) == 375 && d % 5 == 0) {
            five_modulus = 5;
            for (u64 t = d; t % 5 == 0; t /= 5) five_modulus *= 5;
        }
        const u64 five_target = five_modulus ? mod_signed(K, five_modulus) : 0;

        // Choose one auxiliary CRT prime by actual selectivity for this d.
        // Require at least eight expected visits per residue, avoiding wheel
        // setup on short progressions. The score log(allowed)/log(p) is the
        // Booker--Sutherland density-per-modulus criterion. A one-prime wheel
        // bounds memory; remaining primes are still applied by bit masks.
        int wheel_index = -1;
        const u128 expected_length = (zhi - zlo) / M + 1;
        if (!c.no_adaptive_sieve && !c.no_filter && !c.dump_candidates && expected_length >= 256) {
            double best = 1.0;
            for (std::size_t j = 0; j < FP.size(); ++j) {
                const u32 p = FP[j];
                if (!use[j] || expected_length < 8 * p) continue;
                const u64 mask = zmask[j][static_cast<std::size_t>(Ap[j]) * p + Bp[j]];
                const u32 allowed = static_cast<u32>(__builtin_popcountll(mask));
                const double score = allowed ? std::log(static_cast<double>(allowed)) / std::log(static_cast<double>(p)) : -1.0;
                if (score < best) { best = score; wheel_index = static_cast<int>(j); }
            }
        }
        const u32 wheel_prime = wheel_index < 0 ? 1 : FP[static_cast<std::size_t>(wheel_index)];
        const u64 wheel_mask = wheel_index < 0 ? 0 : zmask[wheel_index][static_cast<std::size_t>(Ap[wheel_index]) * wheel_prime + Bp[wheel_index]];
        const u32 wheel_inverse = wheel_index < 0 ? 0 : static_cast<u32>(invmod(M % wheel_prime, wheel_prime));

        struct Plan {
            bool ready = false;
            std::array<bool, FP.size()> use{};
            std::array<u64, FP.size()> zm{};
            std::array<u32, FP.size()> mp{};
            std::array<u128, NBIT> rp{};
            std::array<u32, NBIT> stinv{};
        };
        std::array<Plan, 2> plans;
        auto scan_progression = [&](u128 first, u128 step, u128 length, bool lifted) {
            if (!length) return;
            if (c.no_filter) {
                // With the odd-prime gate disabled, every candidate passes
                // that gate by configuration; preserve stream accounting.
                ct.pass_residue += length;
                for (u128 t = 0; t < length; ++t) exact(d, first + t * step, K, ct);
                return;
            }
            Plan& plan = plans[lifted ? 1 : 0];
            if (!plan.ready) {
                plan.use = use;
                if (lifted) plan.use[static_cast<std::size_t>(wheel_index)] = false;
                fill_steps<0>(step, plan.zm.data(), plan.mp.data(), Ap.data(), Bp.data(), plan.use.data());
                for (std::size_t j = 0; j < NBIT; ++j) {
                    const u32 p = FP[j], st = plan.mp[j];
                    u64 pattern = plan.use[j] ? pat0[j][(static_cast<std::size_t>(Ap[j]) * p + Bp[j]) * p + st] : ((1ull << p) - 1);
                    u128 repeated = pattern;
                    for (u32 len = p; len < 128; len *= 2) repeated |= repeated << len;
                    plan.rp[j] = repeated;
                    plan.stinv[j] = st ? invtab[j][st] : 0;
                }
                plan.ready = true;
            }
            std::array<u32, FP.size()> zr{};
            fill_res<0>(first, zr.data());
            if (length <= 32) {
                for (u32 t = 0; t < static_cast<u32>(length); ++t) {
                    if (!step_ok<0>(t, zr.data(), plan.mp.data(), plan.zm.data())) continue;
                    ++ct.pass_residue;
                    exact(d, first + static_cast<u128>(t) * step, K, ct);
                }
                return;
            }
            std::array<u32, NBIT> offsets{};
            for (std::size_t j = 0; j < NBIT; ++j) offsets[j] = zr[j] * plan.stinv[j] % FP[j];
            for (u128 b0 = 0; b0 < length; b0 += 64) {
                u64 word = length - b0 >= 64 ? ~0ull : ((1ull << static_cast<u32>(length - b0)) - 1);
                for (std::size_t j = 0; j < NBIT; ++j) {
                    word &= static_cast<u64>(plan.rp[j] >> offsets[j]);
                    offsets[j] += ADV[j]; if (offsets[j] >= FP[j]) offsets[j] -= FP[j];
                }
                while (word) {
                    const u32 i = static_cast<u32>(__builtin_ctzll(word)); word &= word - 1;
                    const u128 z = first + (b0 + i) * step;
                    if (!residue_ok<NBIT, FP.size()>(static_cast<u64>(z % P2), Ap.data(), Bp.data(), plan.use.data(), qrmask.data())) continue;
                    ++ct.pass_residue;
                    exact(d, z, K, ct);
                }
            }
        };

        for (u64 r : rootsK) {
            if (five_modulus && mulmod(mulmod(r % five_modulus, r % five_modulus, five_modulus), r % five_modulus, five_modulus) == five_target) {
                ++ct.five_adic_rejected;
                continue;
            }
            const u64 W = (mulmod(mulmod(r, r, Q), r, Q) + Q - KQ) % Q;
            if (W % d != 0) throw std::runtime_error("internal: root does not cube to K mod d");
            const u32 w0 = static_cast<u32>(W / d), r27 = static_cast<u32>(r % 27);
            const u32 a1 = 3 * r27 * r27 % 27, a2 = 3 * r27 * d27 % 27;
            const u32 j0 = reciprocity ? static_cast<u32>((r81 + 81 - r % 81) * inv81 % 81)
                                      : static_cast<u32>(((dm3 + 3 - r % 3) * dm3) % 3);
            const u32 jstep = reciprocity ? 81 : 3;
            for (u32 j = j0; j < nj; j += jstep) {
                const u64 zc = r + static_cast<u64>(j) * d;
                const u32 w = (w0 + a1 * j + a2 * (j * j % 27) + (j * j * j % 27) * dd27) % 27;
                if ((4 * w + 27 - dd27) % 27 != 0) continue;
                if (odd && ((((4 * (zc * zc * zc - Kw) * dinv - d2) * INV3) & 7) != 1)) continue;
                const u64 z0 = zlo64 + ((zc + M - zloM) % M);
                if (z0 > zhi) continue;
                const u128 length = (zhi - z0) / M + 1;
                ct.candidates += length;
                if (c.dump_candidates) {
                    // Diagnostic mode deliberately exposes pre-QR candidates;
                    // adaptive lifting is disabled, and five columns stay stable.
                    for (u128 z = z0; z <= zhi; z += M) {
                        const u64 zw = static_cast<u64>(z);
                        const bool two = !odd || ((((4 * (zw * zw * zw - Kw) * dinv - d2) * INV3) & 7) == 1);
                        const bool res = residue_all(z, Ap.data(), Bp.data(), use.data(), qrmask.data());
                        std::cout << d << ' ' << u128str(z) << ' ' << K << ' ' << two << ' ' << res << '\n';
                        if (--c.dump_candidates == 0) { std::cout.flush(); std::exit(0); }
                    }
                    continue;
                }
                // The two-adic condition was applied when the class was
                // constructed, whether or not odd-prime sieving is enabled.
                ct.pass_2adic += length;
                if (wheel_index < 0) {
                    scan_progression(z0, M, length, false);
                    continue;
                }
                ++ct.crt_lifted_classes;
                u64 residues = wheel_mask;
                const u32 start_mod = static_cast<u32>(z0 % wheel_prime);
                while (residues) {
                    const u32 residue = static_cast<u32>(__builtin_ctzll(residues)); residues &= residues - 1;
                    const u32 t0 = (residue + wheel_prime - start_mod) * wheel_inverse % wheel_prime;
                    if (t0 >= length) continue;
                    const u128 lifted_length = (length - 1 - t0) / wheel_prime + 1;
                    ct.crt_survivors += lifted_length;
                    scan_progression(static_cast<u128>(z0) + static_cast<u128>(t0) * M,
                                     static_cast<u128>(M) * wheel_prime, lifted_length, true);
                }
            }
        }
    }

    void run() {
        if (c.d_start < 1 || c.d_stop <= c.d_start) throw std::runtime_error("need 1 <= d_start < d_stop");
        if (c.ratio_max < 4) throw std::runtime_error("ratio_max must be >= 4");
        if (c.d_stop > D_STOP_MAX) throw std::runtime_error("d_stop must be <= floor(2^63/243)");
        // Base steps are <=162d and first starts <166d, fitting signed 64
        // bits under this limit. Auxiliary CRT steps <=61*162d and their
        // starts use 128 bits. All prime moduli remain below 2^63.
        const u128 zmax = static_cast<u128>(c.ratio_max) * (c.d_stop - 1) +
                          (162 * 61 + 4) * static_cast<u128>(c.d_stop);
        if (c.ratio_max > (1ull << 40) || zmax >= (static_cast<u128>(1) << 126) ||
                c.z_max >= (static_cast<u128>(1) << 126))
            throw std::runtime_error("ratio_max * d too large (z must stay below 2^126)");
        // A candidate is a unique positive integer z for its gap. Thus every
        // counter is bounded by (R+1) * d_stop * (d_stop-d_start). Check without
        // forming a product that could overflow unsigned __int128.
        const u128 counter_max = ~static_cast<u128>(0);
        if (static_cast<u128>(c.d_stop - c.d_start) >
                counter_max / (c.ratio_max + 1) / c.d_stop)
            throw std::runtime_error("assigned region exceeds the 128-bit counter bound; split it into tasks");
        auto t0 = std::chrono::steady_clock::now();
        setup_primitive();
        sieve_primes();
        double setup = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        if (!c.dump_factors && !c.dump_roots)
            std::cout << "{\"type\":\"start\",\"engine\":\"booker-sutherland\",\"version\":\"" << VERSION << "\",\"method\":\"" << METHOD << "\",\"k\":\"" << c.k
                      << "\",\"d_start\":\"" << c.d_start << "\",\"d_stop\":\"" << c.d_stop << "\",\"ratio_max\":\"" << c.ratio_max
                      << "\",\"chunk\":\"" << c.chunk << "\",\"deadline_seconds\":\"" << c.deadline
                      << "\",\"primitive\":" << (c.primitive ? "true" : "false")
                      << ",\"square_sieve\":" << (c.no_filter ? "false" : "true")
                      << ",\"reciprocity\":" << (reciprocity_active() ? "true" : "false")
                      << ",\"adaptive_sieve\":" << (c.no_adaptive_sieve ? "false" : "true")
                      << ",\"z_max\":\"" << u128str(c.z_max) << "\""
                      << ",\"z_lo\":\"floor(3847*d/1000)\",\"pair_sum_sign\":\"opposite_z\",\"sieve_limit\":\"" << P
                      << "\",\"setup_seconds\":" << setup << "}\n" << std::flush;
        cof.resize(BLOCK); nf.resize(BLOCK); dead.resize(BLOCK); fp.resize(BLOCK); fe.resize(BLOCK);
        Counters chunk_ct; u64 chunk_start = c.d_start;
        auto tchunk = std::chrono::steady_clock::now();
        const bool normal_stream = !c.dump_factors && !c.dump_roots && !c.dump_candidates;
        auto deadline_reached = [&]() {
            if (!c.deadline) return false;
            auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
                std::chrono::steady_clock::now() - t0).count();
            return elapsed >= 0 && static_cast<u64>(elapsed) >= c.deadline;
        };
        auto emit_chunk = [&](u64 done_to) {
            if (done_to == chunk_start) return;
            double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - tchunk).count();
            std::cout << "{\"type\":\"chunk\",\"d_start\":\"" << chunk_start << "\",\"d_stop\":\"" << done_to
                      << "\",\"seconds\":" << secs << ",\"counters\":" << chunk_ct.json() << "}\n" << std::flush;
            chunk_ct = Counters(); chunk_start = done_to; tchunk = std::chrono::steady_clock::now();
        };
        auto emit_end = [&](u64 next, bool complete, const char* reason) {
            std::cout << "{\"type\":\"end\",\"state\":\"" << (complete ? "complete" : "partial")
                      << "\",\"d_next\":\"" << next << "\",\"reason\":\"" << reason << "\"}\n" << std::flush;
        };
        std::vector<u64> R, RK;
        for (u64 b = 0; b < nblocks; ++b) {
            u64 base = c.d_start + b * BLOCK;
            u32 len = static_cast<u32>(std::min<u64>(BLOCK, c.d_stop - base));
            for (u32 i = 0; i < len; ++i) {
                cof[i] = base + i; nf[i] = 0;
                dead[i] = (!c.dump_factors && (base + i) % 3 == 0) ? 2 : 0;
            }
            // Pass 1: primes p == 1 (mod 3) modulo which k is not a cube kill every multiple (no division).
            for (std::size_t j = 0; j < small_p.size() && !c.dump_factors; ++j) {
                if (!sinfo[j].killer) continue;
                u64 p = small_p[j];
                for (u64 rel = small_next[j] - b * BLOCK; rel < len; rel += p) dead[rel] |= 1;
            }
            Page* cur = head[b % nb];      // detached: p >= BLOCK always lands in a later bucket
            head[b % nb] = nullptr;
            for (Page* pg = cur; pg; pg = pg->next)
                for (u32 t = 0; t < pg->n; ++t) {
                    u32 off = pg->e[t].off & ~KILL;
                    if ((pg->e[t].off & KILL) && off < len) dead[off] |= 1;
                }
            // Pass 2: factor the survivors; advance every prime.
            for (std::size_t j = 0; j < small_p.size(); ++j) {
                u64 p = small_p[j];
                u64 rel = small_next[j] - b * BLOCK;  // small_next[j] >= b*BLOCK invariant
                if (!sinfo[j].killer || c.dump_factors) for (; rel < len; rel += p) hit(static_cast<u32>(rel), p, false);
                else while (rel < len) rel += p;
                small_next[j] = b * BLOCK + rel;
            }
            for (Page* pg = cur; pg;) {
                for (u32 t = 0; t < pg->n; ++t) {
                    const Entry& e = pg->e[t];
                    u64 p = e.p; u32 off = e.off & ~KILL, kill = e.off & KILL;
                    if (!kill && off < len) hit(off, p, false);
                    u64 next = b * BLOCK + off + p;
                    if (next < c.d_stop - c.d_start)
                        push((next / BLOCK) % nb, {static_cast<u32>(p), static_cast<u32>(next % BLOCK) | kill});
                }
                Page* nx = pg->next; pool.push_back(pg); pg = nx;
            }
            // per d
            for (u32 i = 0; i < len; ++i) {
                u64 d = base + i;
                // Finish the current gap before observing a signal. Deadline
                // checks every 1024 gaps are a soft budget, never a reason to
                // claim that a partially processed gap has completed.
                if (normal_stream && (stop_signal || ((i & 1023u) == 0 && deadline_reached()))) {
                    emit_chunk(d);
                    emit_end(d, false, stop_signal ? "signal" : "deadline");
                    return;
                }
                ++chunk_ct.d_total;
                if (dead[i] & 2) { ++chunk_ct.d_skipped_mod3; continue; }   // bit 2: d == 0 (mod 3); bit 1: killed
                if (c.primitive && !c.dump_factors && prim_skip(d)) { ++chunk_ct.d_skipped_prim; continue; }
                // A large prime cofactor q (> P) modulo which k is not a cube is detected inside
                // roots_of_k (cube_roots_prime tests residuosity as part of the root computation).
                if (c.dump_factors) {
                    std::cout << d;
                    for (int j = 0; j < nf[i]; ++j) std::cout << ' ' << fp[i][j] << '^' << int(fe[i][j]);
                    if (cof[i] > 1) std::cout << ' ' << cof[i] << "^1";
                    std::cout << '\n';
                    continue;
                }
                long long K = (static_cast<int>(d % 3) == eps3) ? c.k : -c.k;
                u64 M = 1;
                bool have = !dead[i] && roots_of_k(i, R, M);
                if (have && M != d) throw std::runtime_error("internal: factorization product != d");
                if (c.dump_roots) {
                    std::vector<u64> out;
                    if (have) for (u64 r : R) out.push_back(K == c.k ? r : (r == 0 ? 0 : d - r));
                    std::sort(out.begin(), out.end());
                    std::cout << d << ' ' << K;
                    for (u64 r : out) std::cout << ' ' << r;
                    std::cout << '\n';
                    continue;
                }
                if (!have) { ++chunk_ct.d_no_roots; continue; }
                ++chunk_ct.d_live;
                RK.clear();
                for (u64 r : R) RK.push_back(K == c.k ? r : (r == 0 ? 0 : d - r));   // roots of -k = -(roots of k)
                scan_d(d, RK, K, chunk_ct);
            }
            u64 done_to = base + len;
            if (!c.dump_factors && !c.dump_roots &&
                    (done_to - chunk_start >= c.chunk || done_to == c.d_stop ||
                     stop_signal || deadline_reached())) {
                emit_chunk(done_to);
                if ((stop_signal || deadline_reached()) && done_to < c.d_stop) {
                    emit_end(done_to, false, stop_signal ? "signal" : "deadline");
                    return;
                }
            }
        }
        if (!c.dump_factors && !c.dump_roots)
            emit_end(c.d_stop, true, "complete");
    }
};

u64 parse_u64(const std::string& s) {
    if (s.empty() || s.size() > 20) throw std::runtime_error("invalid unsigned integer: " + s);
    for (char ch : s) if (ch < '0' || ch > '9') throw std::runtime_error("invalid unsigned integer: " + s);
    u128 v = 0; for (char ch : s) v = v * 10 + static_cast<u64>(ch - '0');
    if (v >> 64) throw std::runtime_error("integer too large: " + s);
    return static_cast<u64>(v);
}

u128 parse_u128(const std::string& s) {
    if (s.empty()) throw std::runtime_error("invalid unsigned integer: " + s);
    const u128 limit = ~static_cast<u128>(0);
    u128 value = 0;
    for (char ch : s) {
        if (ch < '0' || ch > '9') throw std::runtime_error("invalid unsigned integer: " + s);
        const u32 digit = static_cast<u32>(ch - '0');
        if (value > (limit - digit) / 10) throw std::runtime_error("integer too large: " + s);
        value = value * 10 + digit;
    }
    return value;
}

void usage() {
    std::cout <<
        "Usage: bs_worker --d-start A --d-stop B [--k 375] [--primitive] [--ratio-max 1024] [--deadline-seconds S]\n"
        "                  [--z-max Z] [--no-reciprocity] [--no-adaptive-sieve]\n"
        "                  [--chunk N] [--no-filter] [--dump-factors] [--dump-roots]\n"
        "  Finds solutions of x^3+y^3+z^3 = k with x>=y, d = |x+y| in [A, B),\n"
        "  (x+y)*z<0 and floor(3847*d/1000) <= |z| <= ratio_max*d.\n"
        "  A positive --z-max adds the independent inclusive bound |z|<=Z; 0 means no cap.\n"
        "  Signals/deadlines stop only at fully completed gap boundaries.\n";
}
}  // namespace

int main(int argc, char** argv) {
    try {
        std::signal(SIGINT, request_stop);
        std::signal(SIGTERM, request_stop);
        Config c; bool hs = false, he = false;
        for (int i = 1; i < argc; ++i) {
            std::string a = argv[i];
            if (a == "--version") { std::cout << "booker375-worker " << VERSION << "\n"; return 0; }
            if (a == "--help") { usage(); return 0; }
            if (a == "--no-filter") { c.no_filter = true; continue; }
            if (a == "--no-reciprocity") { c.no_reciprocity = true; continue; }
            if (a == "--no-adaptive-sieve") { c.no_adaptive_sieve = true; continue; }
            if (a == "--dump-factors") { c.dump_factors = true; continue; }
            if (a == "--dump-roots") { c.dump_roots = true; continue; }
            if (a == "--primitive") { c.primitive = true; continue; }
            if (a == "--dump-candidates") { if (i + 1 == argc) throw std::runtime_error("missing value"); c.dump_candidates = parse_u64(argv[++i]); continue; }
            if (i + 1 == argc) throw std::runtime_error("missing value for " + a);
            std::string v = argv[++i];
            if (a == "--k") {
                std::size_t consumed = 0; c.k = std::stoll(v, &consumed);
                if (consumed != v.size() || c.k == 0 || c.k < -1000000 || c.k > 1000000)
                    throw std::runtime_error("k out of range or not an integer");
            }
            else if (a == "--d-start") { c.d_start = parse_u64(v); hs = true; }
            else if (a == "--d-stop") { c.d_stop = parse_u64(v); he = true; }
            else if (a == "--ratio-max") c.ratio_max = parse_u64(v);
            else if (a == "--z-max") c.z_max = parse_u128(v);
            else if (a == "--chunk") { c.chunk = parse_u64(v); if (!c.chunk) throw std::runtime_error("chunk must be positive"); }
            else if (a == "--deadline-seconds") c.deadline = parse_u64(v);
            else throw std::runtime_error("unknown option: " + a);
        }
        if (!hs || !he) throw std::runtime_error("need --d-start and --d-stop");
        Search s(c);
        s.run();
        return std::cout ? 0 : 3;
    } catch (const std::exception& e) {
        std::cout << std::flush;
        std::cerr << "booker375-worker: " << e.what() << '\n';
        return 2;
    }
}


