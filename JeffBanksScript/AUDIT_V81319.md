# v8.13.19 — global XY-ratio projection integrity

## Baseline and scope

The input is the complete v8.13.18 source archive. This revision changes
scientific **display-coordinate handling only**. The GMP scan acceptance rule,
Pottus Z-selection formula, X/Y candidate enumeration, SQLite storage,
scientific datasets, and Windows dependency installer are unchanged.

## Defect 1 — projected horizontal width silently reset

`research::makeGlobalRatioVertices()` multiplied the exact normalized X/Y
fraction by a fixed 300.0, regardless of `Settings::xyWidth`. The main
per-slice loader uses the configured width. This made toggling to the global
view change physical plot scale unexpectedly.

Reproduction: create a two-slice, four-observation GMP scan at
`X=9007199254740992, Y=9007199254740991`, use 2 X steps and 1 Y step,
request `xyWidth=620`, then project globally. Before the fix the extreme
points were at ±150; the requested bounds are ±310. The regression
`test_ratio_precision_global.cpp` **failed on v8.13.18** with
"global projection ignored configured XY width".

Correction: persist the active XY width in `Dataset` and use it exclusively
for the exact-ratio global projection. The ratios remain exact GMP rationals;
only the final GPU coordinate is rounded to float32.

## Defect 2 — global density and flow calibration used local bounds

The `visual::makeDensityStars` and `makeFlowStrands` functions accepted
`overrideVertices` from the global projection but continued to assign XY
bins using the original per-slice cloud's X bounds. For example, when the
original local width is [-1,+1] and distinct globally projected points are
at -150, -130 and -110, all three are clamped into the same leftmost bin.
This creates false bands/voxels and can conceal a real pattern.

A six-observation, three-ratio synthetic regression reproduces the collapse;
`test_visual_analytics.cpp` **failed on v8.13.18** with
"global density collapsed distinct ratios against local X bounds".

Correction: aggregates constructed from override vertices now normalize by
the actual override X extrema. The occupancy-floor generator in the native
Windows renderer uses the same helper. Neither source vertices nor data
records are modified. These visual summaries are not additional cube
solutions or proofs of delta-transport laws.

## Additional guard

The loader now rejects non-finite/nonpositive horizontal/vertical projection
settings, widths/heights too large for the float32 GPU format, and any
post-conversion nonfinite GPU vertex coordinate. This prevents invalid OpenGL
positions from silently being interpreted as mathematical patterns.

## Verification actually performed

- Reproduced both failures against the original v8.13.18 production code,
  before applying fixes.
- Linux Release compilation: PASS; automated CTest suite: **21/21 PASS**.
- Targeted AddressSanitizer+UBSan checks: **3/3 PASS** (global ratio,
  aggregate visualization and scientific integrity).
- `sumof3cubes --analyze` on both established scanner databases is
  **byte-for-byte identical** to v8.13.18:
  - 205,508 observations, start (1,1), steps 1000×1000.
  - 564,124 observations, start (1000,1000), steps 1000×1000.
- Source SHA-256 shows scanner_core.cpp and scanner_storage.cpp
  byte-for-byte unchanged relative to v8.13.18.
- Native Windows/MSVC compilation and real GPU rendering: **NOT TESTED**.
- The disputed Windows-created SQLite database has not been supplied; no
  claims are made about its scan origin or exact rendered appearance.

## Remaining limits

The original data cube, grid and initial camera framing in the native viewer
are based on the local source bounds. A very narrow per-slice projection may
therefore still warrant a Windows visual acceptance test when switching to
the wider global mode. Do not claim all native display geometry is verified.
The historical `examine.db` is not a strict current-method scan.
