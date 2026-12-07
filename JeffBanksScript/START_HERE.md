# SumOf3Cubes Studio v8.13.31 — current state

## Current Windows status and root cause

The supplied **v8.13.30 Windows/MSVC log shows that all source targets,
including `sumof3cubes.exe`, compiled and linked.** The earlier missing GMP
header and ambiguous GMP multiplication errors no longer appear. Windows CTest
then passed **27/28** tests; only
`sum3_native_legacy_matches_unchanged_python` failed. Its original Python
function comparison ran, but temporary SQLite `reference.db` could not be
deleted because **our Python test harness kept a connection open**. In Python,
`with sqlite3.connect(...)` finishes a transaction but does not close the DB.

**v8.13.31 fixes only the test harness**: each connection is explicitly closed
before temporary-file cleanup, including the historical database path. A new
regression keeps database handles alive deliberately and checks that `.close()`
was actually called; it **failed before** the fix and **passed afterward**.
The Windows test must still be rerun to confirm 29/29 there, and interactive
OpenGL/F2 acceptance remains outstanding. The untouched original Python code,
both in-app conversions, GMP scanner and database are preserved. Read
`AUDIT_V81331.md` and the direct-to-Pottus root comparison
`PYTHON_VS_SCIENTIFIC_EXPLAINED.md`.

## Build and verification

Windows: run `BUILD_WINDOWS.cmd`, then `RUN_WINDOWS.cmd`. GMP/GMPXX are
mandatory. The build reuses compatible dependencies before attempting a
project-local install under `.deps/` and `third_party/gmp/`; it does not
require vcpkg or a virtual drive. `CLEAN_WINDOWS.cmd` removes generated
local build products without removing scientific data. The native OpenGL
changes have **not** been validated on Windows in this release.

Linux (headless): with GMP, GMPXX, SQLite3 and CMake installed:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Authoritative mathematics

For each positive `tx=startX+i`, `ty=startY+j`, accept only
`ty < tx` and `tx^3 < 2*ty^3`, evaluated **exactly** using GMP. Each
accepted pair generates two independent signed branches `(tx,-ty)` and
`(-tx,ty)`. For each branch choose the smallest integer Z such that
`K=X^3+Y^3+Z^3 >= 0`, equivalently
`Z=ceil(cuberoot(-(X^3+Y^3)))`. This is **not** nearest-root rounding.
`KPM=X+Y`. Both branches have nonnegative actual K.

Scanner modes: **Exact GMP** (default) and **Legacy Original** (Pottus's
truncation/increment loop with an exact GMP integer-root seed). Both modes
retain GMP and have the same mathematical output. Method is recorded in
`scan_info`, and a resumed scan uses the recorded method. The verbatim
legacy Python script is a **historical viewer**, not the scanner; see
`LEGACY_ORIGINAL.md`.

Known independently audited scan counts (steps, not absolute endpoint):

- `(startX,startY)=(1,1)`, `1000×1000` -> **205,508** branch records.
- `(startX,startY)=(1000,1000)`, `1000×1000` -> **564,124** branch records.

The bundled `data/examine.db` is historical (205,160 observations, including
64 outside the present strict ratio domain); it is **not** a current-method
`(1,1)` census. Do not mix or resume it as a current-method scan.

## Two conversion branches in the SAME native viewer (since v8.13.29)

The Win32 viewer has **Conversion → Scientific** and **Conversion → Legacy
Original (Python)**. Press **F2** to switch; the same `sumof3cubes.exe`
closes/reopens its graphics scene and reads the same database read-only. The
Scientific branch remains the default and uses GMP-exact source coordinates.
The Legacy Original branch recreates `3dlatticeplot_3.py`'s SQL selection,
float64 XYRatio, per-slice scaling, float percentile, mirrored K and |Z|-based
colouring (including signed `K<1000` red override). It is deliberately
**unverified** and must not be used for numerical claims; derived science
views are unavailable while it is selected. It uses the native OpenGL UI,
not the original Qt rendering or camera. The original Python file in
`legacy/3dlatticeplot_3.py` has **not been changed** (SHA-256
`201a243dae1459bb8d70222787eed2bec2e1b67f05df08b63ba7dc6e129abfd9`).

CLI: `--view-branch scientific|legacy-original`. If the source viewer was
launched with a science preview stride, Legacy Original selects at most the
first 150,000 rows in the ORIGINAL SQLite order rather than applying the
scientific per-branch sampling strategy. These different subset definitions
are **not directly comparable point-for-point**. Full views with the same
input and a suitable `--max-points` give the meaningful baseline comparison.

There is also an unrelated scanner **Z method → Legacy Original** setting:
that reproduces Pottus's signed truncation/increment loop. It is a scan
algorithm toggle and must not be confused with the viewer conversion toggle.

## Visualization and data integrity

The branch-separated 3D diagram uses display-only `sign(X)*|K|` to place
`+--` above and `-++` below its reference plane. This is **not true K**.
True-K mode shows the literal nonnegative K for both branches. Horizontal
positions use GMP-exact X/Y fractions before bounded display conversion;
point colors denote local XY-ratio spectrum. K=0 reference plane toggles
with **C**. Near-plane thresholds and p99(|K|) calibration use exact GMP
rationals. The `|K|<1000` emphasis is strictly less than 1000. Previews
are intentionally biased by retained low-K anchors; preview densities must
not be used for population claims. Delta-transport links are observed
neighbor correspondences, not a proven algebraic transport law.

Verified scientific loading rejects malformed cubic identities and invalid
sign triples; self-described current-v8 scans are additionally checked for
minimal Z, strict ratio, KPM and stored-ratio consistency. For full
completeness/provenance, use `sum3_audit` on the source database.

**Earlier correction (v8.13.28):** The viewer could still treat a present
but empty `scan_info` table, or a valid-looking table with an invalid/future
schema version, as a historical import. This disabled current-scanner root,
ratio, and KPM checks. The loader now rejects missing, non-integer, out-of-range,
or ambiguous provenance when `scan_info` exists. A single explicitly older
version (1–7), or an entirely absent `scan_info` table, retains historical
loading semantics. See `AUDIT_V81328.md` for before/after reproduction. A
metadata field is not cryptographic evidence of dataset provenance: run
`sum3_audit` for full scan chronology verification.

Float32 slice-layer collision detection from v8.13.26 remains active; see
`AUDIT_V81326.md`. Exact scientific integers, the scanner, and source SQLite
records are unchanged.

## Remaining release gates

Linux Release: **29/29** tests passed in v8.13.31, including an explicit
SQLite-handle lifetime regression. The original Python/native C++ conversion
parity test also passed. Windows v8.13.30 built, but only **27/28** tests passed
because its test harness did not close the SQLite database. That is corrected
in the current source but **has not yet been rerun on Windows**; OpenGL/F2
mode switching also remains unverified. See `AUDIT_V81331.md`.
Before scientific distribution, validate the specific Windows database with
`sum3_audit`, complete the steps in `WINDOWS_ACCEPTANCE.md` and inspect
actual branch placement, K=0 alignment and camera/point selection on Windows.
No finite test suite establishes universal absence of defects.

Relevant code: `src/scanner_core.cpp`, `src/scanner_storage.cpp`,
`src/data.cpp`, `src/viewer_win32_gl.cpp`; mathematical source checks:
`tests/test_scanner_core.cpp`, `tests/test_native_scan_view_integrity.cpp`,
`tests/test_scientific_view_integrity.cpp`. Legacy historical details remain
in `SCIENCE_METHODS.md`, `POTTUS_Z_METHOD.md` and the earlier audit files,
but should not be mistaken for the current source state.
