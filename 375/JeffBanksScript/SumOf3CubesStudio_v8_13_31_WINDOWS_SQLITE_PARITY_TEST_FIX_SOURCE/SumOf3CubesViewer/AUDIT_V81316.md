# SumOf3Cubes Studio v8.13.16 — mathematical integrity correction and verification

Date: 2026-11-22

## Baseline and invariants preserved

Source baseline: `SumOf3CubesStudio_v8_13_15_EXACT_RATIO_AUDITED_SOURCE.zip`.
**Byte-for-byte unchanged**: `src/scanner_core.cpp/.hpp`,
`src/scanner_storage.cpp/.hpp`, `src/dataset_audit.cpp/.hpp`,
`data/examine.db`, `BUILD_WINDOWS.cmd`, `SETUP_GMP_WINDOWS.ps1`.
GMP/GMPXX remain mandatory, and the exact Pottus ceiling-cube-root method,
strict ratio gate, branch enumeration, checkpoint schema and SQLite output are
not changed in this revision.

## Corrections with reproducible regressions

1. **Strict low-K boundary.** `data.cpp` now counts `|K|<threshold` rather
   than `<=`. The existing overlay in `low_k_emphasis.hpp` already used the
   requested strict inequality, so the two are now consistent. For the
   current-method (1,1), 1000x1000 reference DB the verified count is 1,751;
   the old <= rule counted 1,776 due to 25 records at exactly 1,000.
   For bundled `examine.db`, the strict count is 1,754 (old inclusive 1,779).

2. **Discrete slice identity.** Each displayed `PointInfo` carries an exact
   `sliceIndex` copied from sorted |X| source-slice enumeration. The atlas,
   Windows slice histogram, selection, CPU picker, density voxelization and
   median-strand summaries no longer reconstruct slice identity from
   `plotY/3`. The configured `sliceSpacing` is retained on the Dataset and
   used for curtain placement, trace depth, shader slice isolation and
   sampling filters. Changing display spacing cannot silently change slice
   populations. A regression checks spacing 5.0 and 0.75 including large
   coordinates above 2^53, atlas totals and density isolation.

3. **Cubic identity fail-closed on viewer load.** Every parsed sign-aligned
   row used for the view or full preview calibration is checked with GMP
   against **exact** `X^3+Y^3+Z^3=K`; a mismatch raises a scientific-integrity
   error rather than being displayed as a valid observation. The intentionally
   corrupted parser test fixture can explicitly disable the check for its
   regression alone. Loader checks cover records processed in its active
   selection/reference passes; they do **not** certify the entire database,
   ratio-domain admissibility, Z selection, scan sequence or completeness.
   Use the separate full read-only `sum3_audit` for those checks.

4. **Exact cancellation membership at high magnitudes.** The p99 reference
   remains a double-precision *display* statistic, as before; after computing
   its percentage threshold, membership of integer K is checked against the
   exact floor of that threshold, not by converting K to `double`. Regression
   explicitly separates `2^53` from `2^53+1` at the cutoff.

5. **Input and explanation safeguards.** Nonfinite or nonpositive slice
   spacing is rejected. The scientific analysis output identifies whether
   row-identity checks were enabled. `sumof3cubes --slice-spacing` can
   exercise nondefault spacing in headless runs; scanner records are unchanged.
   Current docs explicitly label branch separation as a diagram, not true K.

## Executed verification

- Linux Release C++20 full compilation: **PASS**.
- Linux CTest: **20/20 PASS**, including the new integrity/slice test.
- Linux targeted ASan/UBSan after the final cancellation improvement:
  **5/5 PASS** (scientific integrity, data pipeline, research atlas,
  high-magnitude global ratio, cancellation-plane cutoff).
- Independent Python exact-integer oracle, full current-method 1,1 grid:
  **205,508/205,508 PASS**; 102,754 per sign branch; K<1000: 1,751.
- Independent Python exact-integer oracle, full current-method 1000,1000 grid:
  **564,124/564,124 PASS**; 282,062 per sign branch; K<1000: 408.
- Headless current `sumof3cubes --analyze` loaded both databases with these
  exact counts, zero skipped rows and matching highlighted totals.
- Scanner source/storage, auditor and Windows dependency setup SHA-256 equal
  to v8.13.15; no scientific databases modified.

## What this does NOT prove

Windows MSVC recompilation, GLSL compilation on the target GPU, OpenGL
occlusion/picking and native UI interactions for v8.13.16 have **not** been
executed here. The actual disputed Windows-produced scan database remains
unavailable for direct auditing. The old example `data/examine.db` contains
64 observations outside the *current* strict ratio gate and is historical.
An independent row-level mathematical identity check cannot establish global
completeness, a unique mathematical continuation law across slices, or claims
about how all sum-of-three-cubes solutions behave.

## Reproduce

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
python tools/verify_pottus_scan.py /path/to/start1.db 1 1 1000 1000
python tools/verify_pottus_scan.py /path/to/start1000.db 1000 1000 1000 1000
```

The two scan databases in this report were previously independently generated
reference outputs; their inspection is read-only. For a new disputed Windows
database, preserve its `scan_info` metadata and run the full `sum3_audit`.
