# Exact known-Z regression — v8.13

Source fixture: `tests/data/known_z_reference_subset.tsv` includes 50 entries
from [Cubes71's published +-- / -++ solution list](https://github.com/Cubes71/Sum_of_Three_Cubes_Solutions_List/blob/main/Sum_of_Three_Cubes_%2B--_-%2B%2B_Solutions.txt)
and 10 supplementary identities from the [published sum-of-three-cubes table](https://en.wikipedia.org/wiki/Cube_(algebra)#Sums_of_three_cubes)
(with coordinate order changed only where needed). This fixture is an
**independent 60-row sample, not the complete published solution list**.

For every reference tuple, the C++/GMP regression test checks:

1. `X^3 + Y^3 + Z^3 == K` with GMP arbitrary-precision exact integers.
2. `Z == cbrt_exact(K-X^3-Y^3)` for the signed *perfect cube*; this
   verifies exact root recovery from a known K.
3. For records passing the scanner's strict ratio/sign/domain gate, call
   the **actual production scanner** with its fixed (|X|,|Y|), verify
   its selected Z and K match the independent exact Pottus ceiling-root
   invariant, and separately report matches with the published Z/K.
   Published arbitrary-K triples need not use Pottus's Z-selection rule.

**Corrected mathematical distinction:** The provided `CalculateZTest(x,y)`
selects the **smallest integer** Z for which `K=x³+y³+z³ >= 0`:
`Z=ceil(real_cuberoot(-(x³+y³)))`. Unlike v8.12.1, it does NOT round
to nearest. For example, with `(X,Y)=(5,-4)`, it selects `Z=-3,K=34`,
while `(-5,4)` selects `Z=4,K=3`. The Z values are **not** sign mirrors.

For any arbitrary published solution `(X,Y,Z,K)`, the exact known-K
root `cbrt(K-X³-Y³)` recovers Z if the identity holds, but that does
**not** imply the published Z is the minimum-integer Pottus choice.
Example: for `(-12,11,11,K=934)` the algorithm chooses `Z=8,K=115`
instead of the published `Z=11,K=934`.

**Executed Linux result (GMP/GMPXX):** 60/60 listed identities and
exact known-K Z recovered. 46 pass the strict scanner gate, of which
30 matched the Pottus scanner's selected Z/K and 16 differed because
arbitrary nonzero K can select other valid roots. The scanner's produced
Z/K was checked against the exact GMP ceiling-root invariant on **all
46** eligible pairs, with no mismatches. 14 rows are outside the domain.
All 17 automated Linux CTests passed.

Run directly after building:

```sh
./build/sum3_known_solution_z_tests tests/data/known_z_reference_subset.tsv
```

The executable also accepts a replacement reference list with the same
format: one row `provenance X Y Z K`, optional extra columns, `#`
comments; whitespace or commas. This permits a future complete-list run
when its exact file is locally available. Counts are reported explicitly
so a partial fixture cannot be misrepresented as full coverage.

**Limits:** The `CalculateZTest()` body is now provided, implemented
with exact GMP integer arithmetic and independently tested against its
ceiling-root invariant. This fixture is only a 60-row subset, not the
complete source list. No Windows binary build or OpenGL acceptance has
been executed.
