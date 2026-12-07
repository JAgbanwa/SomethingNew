# SumOf3Cubes Studio v8.13.15 — continued mathematical verification

Date: 2026-11-22

## Scope and preserved invariants

Base: `SumOf3CubesStudio_v8_13_14_GMP_MATH_AUDITED_SOURCE.zip`.
The scanner core and checkpoint/storage source were preserved **byte-for-byte**.
GMP remains mandatory; the Pottus ceiling-cube-root calculation, strict
`x>y>0 && x^3<2*y^3` acceptance, scan ordering and SQLite schema v8 are
unchanged. The existing `data/examine.db` is also byte-for-byte unchanged.

The scanner's exact integer contract is:

- `Z = min { z in Z : x^3+y^3+z^3 >= 0 }` independently for each sign branch.
- `K = x^3+y^3+z^3 >= 0` and `x^3+y^3+(z-1)^3 < 0`.
- For the accepted magnitudes `x>y>0`, both branches use the **same** `y`.
- A 1000×1000 scan represents **2,000,000 candidate branch checks**, not
  necessarily 2,000,000 stored observations.

## Independent complete-database rechecks

A standalone read-only Python integer auditor, not relying on GMP or Studio's
integer-root implementation, was run against two stored current-method files:

| Start `(x,y)` | Grid | Observations | `+--` | `-++` | Exact math/domain/order issues |
| --- | --- | ---: | ---: | ---: | ---: |
| `(1,1)` | 1000×1000 | 205,508 | 102,754 | 102,754 | 0 |
| `(1000,1000)` | 1000×1000 | 564,124 | 282,062 | 282,062 | 0 |

The auditor also checked `KPM=X+Y`, stored branch signs, scan method/checkpoint
and row order. These are reference databases; they do **not** establish the
origin or correctness of a separate, uninspected Windows database.

## Newly fixed: float64 ratio collapse in global display and heatmaps

Regression input: `x=9007199254740992` and then `x+1`, with
`y=9007199254740991`, generating both signed branches at each X.
For this exact-admissible 2×1 window, the two physically different fractions
collapse to **identical** legacy SQLite `XYRatio REAL` values when computed as
`double(x)/double(y)`. Before the patch, global-ratio display and atlas binning
used those approximate floats, collapsing distinct points to one position/band.

Now:

- Global ratio plotting and atlas heatmap binning reconstruct normalized
  ratios with **GMP `mpq_class` from stored exact X/Y TEXT**; only the bounded
  normalized coordinate is converted to double, then GPU float.
- Local per-slice ratio remains normalized from exact Y extrema.
- The inspector explicitly shows the exact signed fraction `X/Y` in addition
  to the legacy approximate REAL ratio.
- An adversarial regression demonstrates two distinct exact global extremes
  (`+150` and `-150` for a 300-wide view), and distinct atlas edge bins, even
  though their stored `XYRatio REAL` fields are identical.
- GMP fractions are canonicalized before comparing/copying (particularly when
  the original signed Y denominator is negative). No scanner integer arithmetic
  is changed.

The **stored XYRatio column remains approximate** for backward compatibility;
this release does not claim that binary64 can preserve all exact ratios or that
old third-party consumers of the REAL column gain precision. The exact `X` and
`Y` text always provide the lossless rational input.

## Verification actually performed

- Fresh Linux Release configure, compilation and **19/19 CTests passed**.
- Debug AddressSanitizer + UBSan: **4/4 targeted CTests passed** (ratio
  precision, research atlas, high-magnitude local mapping, data pipeline).
- SHA-256 scanner core/header, storage core/header and Windows build setup:
  identical to the v8.13.14 input.
- Source manifest verifier: files rehashed and checked in the final package.

## Still unverified / not claimed

- Native MSVC compilation, OpenGL rendering, font/point depth testing and
  camera-side appearance for v8.13.15.
- The source of a disputed ~560,000-point Windows database without that file.
- Complete known-solution-list equivalence (only the existing subset exists).
- Historical `data/examine.db` is not a current-method scan: it includes
  64 records outside the present exact ratio gate, as previously documented.
- Float-based plotting/cancellation-distance classification still has the
  expected numerical and pixel-resolution limits; exact K remains in metadata.

No scientific DB files were modified and no build dependencies were changed.
