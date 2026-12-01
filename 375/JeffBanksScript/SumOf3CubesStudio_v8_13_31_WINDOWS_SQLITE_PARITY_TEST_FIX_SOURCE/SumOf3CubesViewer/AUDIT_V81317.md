# v8.13.17 — independent K percentile and threshold precision audit

## Scope

Continuation of the maintained v8.13.16 scientific source. We do **not** use
Pottus's historical plotting Python as the scientific authority. For scanner
arithmetic we retain Pottus's provided C++ `CalculateZTest` ceiling-cuberoot
method, implemented with GMP; neither scanner source nor database is changed.

## Reproduced defect in v8.13.16

The viewer formerly converted all K values to binary64 *before* computing the
reference `p99(|K|)` and used that rounded scale to classify percentage-distance
highlight points. At large K values distinct integers can collapse or the
interpolated percentile can round to an integer above the exact reference.

The new checked-in SQLite test fixture contains two **exact identities**:

- `500000^3 + (-400000)^3 + (-1)^3 = 60999999999999999`
- `500000^3 + (-400000)^3 + (-2)^3 = 60999999999999992`

These deliberately test viewer calibration, *not* Pottus's Z-selection rule
(which selects exactly one Z per X,Y). The exact linear rank for two values is
0.99, so p99 is `(1 * 60999999999999992 + 99 * 60999999999999999)/100`, i.e.
`6099999999999999893/100` (`60999999999999998.93`).

The previously compiled v8.13.16 viewer reported a rounded K limit of
`61000000000000000`, falsely admitting the larger observation at 100%
near-plane highlighting. v8.13.17 retains **only the smaller** observation.
The visual 3D scale is still approximate; this is explicitly labelled.

## Changes

1. Exact 99th percentile linear interpolation using GMP rationals and decimal
   magnitude rank order, avoiding float64 K conversion.
2. Preview calibration uses the same entire-source percentile, retaining only
   the largest ~1% of exact K magnitudes in a bounded heap.
3. Maximum-|K| percentage exclusion compares exact integer residuals against
   a rational threshold derived from the precise maximum, rather than a
   floating maximum.
4. Near-K=0 membership compares stored exact integer K to the floor of the
   exact fraction. One bound is computed per call, not per point.
5. Analysis JSON reports `kLimit99thPercentileExact` as `numerator/denominator`
   in addition to approximate `kLimit99thPercentile` for plotting.
6. Regression fixture checks full/preview parity, 100% classification and an
   adversarial binary64 maximum-fraction boundary.

## Verification

- Linux CMake Release compilation: **PASS**.
- CTest: **21/21 PASS**.
- Exact 100% near-plane fixture classification: **1 of 2**, matching independent
  Python `fractions.Fraction`; the older float64 implementation classified 2.
- Headless scientific analysis of scanner-generated 1-to-1000 reference:
  **205508 rows**, **1751 strict K<1000**.
- Headless scientific analysis of scanner-generated 1000-to-1999 reference:
  **564124 rows**, **408 strict K<1000**.
- Windows MSVC/GL compilation and rendering: **NOT RUN for this revision**.
- The disputed Windows database: **NOT AVAILABLE**, hence its provenance is
  not established by this fixture or the existing reference databases.

No changes are claimed to the scanner's mathematical completeness, discovery
capabilities, GPU render accuracy, or the behavior of an unknown Windows DB.
