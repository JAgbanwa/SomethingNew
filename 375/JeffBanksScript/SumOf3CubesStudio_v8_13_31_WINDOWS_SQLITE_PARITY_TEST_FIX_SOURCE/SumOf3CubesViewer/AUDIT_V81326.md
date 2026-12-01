# v8.13.26 — Float32 slice-layer integrity

## Confirmed presentation defect

`Settings::sliceSpacing` accepted all positive finite `double` values. The
scientific viewer stored world-space layer positions as `float` for OpenGL:
`-float(sliceIndex * spacing)`. With two legitimate distinct `|X|` slices and
`sliceSpacing=1e-50`, both layers round to `-0.0f`. Distinct scanner
observations therefore occupy the same GPU layer, potentially suggesting
false mathematical overlaps. The old finite-coordinate check did **not**
reject this: zero is finite. This also threatens large slice indices when
the float32 unit in the last place exceeds the chosen slice interval.

The added regression failed on the unmodified v8.13.25 data loader:
`two distinct |X| slices silently collapsed in float32`.

## Narrow correction

After exact `|X|` indices are assigned, the loader checks **every active
slice**, including those not shown in a preview. Their float32 world-Z
positions must be finite and strictly decreasing with increasing index.
If not, the viewer throws an actionable error containing
`distinct |X| slices cannot be represented separately in float32 GPU
coordinates`. This prevents false geometric inference; it does **not**
change any stored observations, exact slice membership, sampling, GMP
root/ratio arithmetic, or scanner output. For rejected configurations,
increase the slice spacing or narrow the view.

Note: float32 rendering remains approximate; exact records, K thresholds
and slice metadata remain CPU-side. The new condition guarantees distinct
**slice layer coordinates**, not unique pixels for every observation.

## Actual verification

- Baseline v8.13.25 regression: **failed**, reproducing the defect.
- Corrected Linux Release build: **passed**.
- Linux Release CTest: **27/27 passed**.
- Targeted ASan/UBSan scientific integrity test: **1/1 passed**.
- GMP scanner/core/storage and Windows scripts: **unchanged** (SHA-256
  comparison against v8.13.25 required in release manifest).
- Windows/MSVC compilation and native OpenGL rendering: **not run**.

## Remaining validation gates

Full scientific publication still requires independent audit of the actual
Windows-generated SQLite database and native Windows visualization tests.
The project must not be represented as universally defect-free.

## Rechecked 1,000 × 1,000 native scanner census

On this release's Release build, `sum3_scan_batch` generated a fresh
`startX=1,startY=1,xSteps=1000,ySteps=1000` database. It completed
2,000,000 branch checks and stored **205,508** observations. The read-only
`sum3_audit` independently checked all **205,508** rows: zero malformed
records, cubic identity failures, wrong current Pottus roots, strict-ratio
violations, KPM errors, stored-ratio mismatches or scan-sequence errors.
The audit also reported 102,754 differences from the *obsolete nearest-root
convention*. Those differences are expected, **not** current-method errors.
Both true-K and branch-separated headless analysis loaded 205,508 records
across 996 occupied |X| slices, with exactly 1,751 observations satisfying
the strict `|K| < 1000` highlight. The display-only vertical mapping was
reported distinctly for each mode; native OpenGL rendering was not tested.

A second compiler (Clang) built and passed the targeted slice-integrity
regression (1/1). Neither these successful headless checks nor the new
float32 layer guard proves arbitrary Windows graphical scenes are defect-free.

## Independent non-GMP oracle

The generated `(1,1)` scan was also read by the existing standalone
`independent_sqlite_audit.py`, which uses Python arbitrary-precision integer
arithmetic rather than calling Studio or GMP. It verified all **205,508**
observations with 102,754 records per branch, 1,751 with `|K| < 1000`,
correct scan origin/order, exact cubic identities and the minimal-Z predicate.
The resulting JSON reported `strict_math_pass: true` and `issues: {}`.
