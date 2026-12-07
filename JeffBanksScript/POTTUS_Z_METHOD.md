# Current scanner mathematics — Pottus CalculateZTest (v8.13)

Source basis: the full `CalculateZTest(const int256_t x, const int256_t y)`
function supplied by the user on 2026-11-22. This supersedes v8.12.1's
unverified nearest-real-cube-root assumption. This document describes the
current method; earlier `MATHEMATICS_V812.md` is retained as release history.

For each iteration `tx=|startX|+i` and `ty=|startY|+j`, the source's strict
ratio gate is `ty < tx` and `tx^3 < 2*ty^3`, tested with exact GMP integers.
Both sign branches use the same `ty`. For each pair:

1. Set signed `X,Y` to `(tx,-ty)` then independently to `(-tx,ty)`.
2. Compute `S=X^3+Y^3` exactly; if `S=0`, set `Z=0`.
3. Otherwise set `r = floor(cuberoot(abs(S)))` using GMP `mpz_root`.
4. For `S>0` set `Z=-r`. For `S<0` set `Z=r` if `abs(S)=r^3`;
   otherwise set `Z=r+1`. This implements the supplied code's initial
   truncated signed cube root followed by its `while (K<0) ++Z` loop.
5. Store exact signed integer `K=X^3+Y^3+Z^3` and `KPM=X+Y`.

## v8.13.21 method toggle and fidelity boundary

The Scan menu and batch `--root-method` option select one of two exact methods:

- `gmp-exact` (default): compute `ceil(cbrt(-S))` directly with `mpz_root`.
- `pottus-loop`: execute the author's signed truncated-root initialization
  followed by `while (S+Z^3<0) ++Z`, with an **exact GMP integer** truncated
  root in place of the unspecified `fast_float` approximation.

The supplied C++ source does **not** specify what `fast_float` denotes. The
second mode therefore reproduces the **algorithmic control flow and exact
mathematical result**, not unknown bit-for-bit floating-point behaviour. A
floating estimate that overshoots the real floor root could make the original
one-sided increment loop select a nonminimal Z; the scientific tool deliberately
prevents that error. Both modes satisfy the same exact minimal-Z invariant and
generate identical data; the mode identifier is stored in SQLite provenance.
Resuming a scan cannot change methods without explicitly creating a new scan.

Equivalent mathematical selection rule:

`Z = ceil(real_cuberoot(-(X^3+Y^3)))`.

The final **K is always nonnegative** and, except where X/Y cubed sum is
an exact signed cube, the preceding integer `Z-1` makes K negative. This
is the smallest integer Z for which K >= 0. Do not substitute nearest-root
rounding, minimize |K|, or mirror a Z or K value between branches.

For `A=tx^3-ty^3>0`, let `r=floor(cuberoot(A))`:

- `(+,-,-)`: `(X,Y,Z)=(tx,-ty,-r)`, `K=A-r^3`.
- `(-,+,+)`: `(X,Y,Z)=(-tx,ty,r+1)` if `A != r^3`, otherwise `Z=r`;
  `K=Z^3-A`.

When A is not a perfect cube, the two K values add to
`(r+1)^3-r^3` rather than being opposite signed. E.g.
`(5,-4,-3) -> K=34` and `(-5,4,4) -> K=3`.

The actual signed-K viewer has both of these observations **above** K=0;
forcing the `-++` branch below the plane would falsify the vertical K axis.
The colour palette identifies branches independently of vertical position.
Previous nearest-root scans have a different checkpoint method ID; they may
be inspected, but must not be resumed using v8.13, or merged as if equivalent.

## Historical v8.13 verification (Linux GCC C++20 / GMP)

- 17/17 automated CTests passed, including known-reference and scan/audit fixtures.
- `1..1000 x 1..1000`: 2,000,000 candidate checks, 205,508 records
  (102,754 per branch); full audit found zero cubic identity, grid-order,
  ratio, stored-ratio, KPM, and Pottus-root discrepancies.
- Run `python tools/verify_pottus_scan.py PATH.db STARTX STARTY XSTEPS YSTEPS`
  to reproduce a read-only streaming oracle independently of the C++ code.
  The included v8.13 database uses `1 1 1000 1000`.
- Independent Python arbitrary-integer check of every stored row: both
  `K>=0` and `X^3+Y^3+(Z-1)^3<0` hold, alongside the cubic identity.
  Also checked 42 records at the supplied quadrillion-scale start.
- Published 60-row reference fixture: every listed K identity and exact
  known-K cube root verified. Of 46 scanner-eligible references, 30
  happen to share Pottus's selected Z/K and 16 do not. Arbitrary
  published `(X,Y,Z,K)` solutions with nonzero K **need not** use the
  smallest-Z with K>=0 rule. This is not a cube-root error.
- Native Windows MSVC compile and OpenGL GUI have **not** been executed.
- Bundled `USER_MANUAL.pdf` predates this newly supplied function body.
  This document and `START_HERE.md` supersede its scanner-root description
  until the manual is updated.
