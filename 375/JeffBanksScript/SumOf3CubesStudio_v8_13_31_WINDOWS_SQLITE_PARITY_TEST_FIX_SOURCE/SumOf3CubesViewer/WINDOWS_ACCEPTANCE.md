> v8.12 adds a mandatory static GMP/GMPXX dependency and 16 Linux CTest
> cases. On Windows, install `gmp:x64-windows-static` through vcpkg,
> build/run the full native 16-test suite, and check the signed-K plane,
> ratio gradient at 2.6e15, |K|<1000 emphasis, and transport line menus.
> None of these native Windows steps have been executed in this environment.

# Windows release acceptance — v8.12

The earlier v8.4-v8.9 sections below are retained as historical acceptance
checklists, **not** current pass-count or build-name instructions. For the
current candidate use the 14-test CTest suite, v8.10 package name and the
v8.10 cancellation-plane acceptance section at the end of this document.

Native Windows compilation and GPU rendering cannot be certified by Linux tests. Before calling this production-validated, execute the following on Windows 10/11 with Visual Studio Desktop C++ and an OpenGL 3.3-capable driver. Record the hardware model, Windows build, MSVC version, exact console output, and whether each item passed.

1. In a fresh extraction, run `BUILD_WINDOWS.cmd`. Do not reuse a previous `build-win32` folder. The build must produce `sum3_scanner_ui.exe`, `sumof3cubes.exe`, `sum3_audit.exe`, and the CTest targets, with zero compiler errors.
2. Run `ctest --test-dir build-win32 -C Release --output-on-failure` and verify **10/10** pass, including the corrupted-record and metadata audit test.
3. Launch `RUN_WINDOWS.cmd`; the Scan Laboratory must open first. Load included `data/examine.db` and choose **File / Data > Verify dataset**. Select a fresh `.txt` output. Confirm that both text and JSON are created and the text report opens. Inspect: 205,160 rows, 0 incorrect cube identities, 64 current-gate deviations, 102,548 current-rounding differences. These are historical convention distinctions, not corrupted cube identities.
4. Open the lightweight 3D preview. Confirm **Economy, glow OFF**, responsive camera, a minimal viewport, X-to-dismiss point selection, correct native menus, and valid F1 help/manual access. Test an older/integrated GPU if available; do not infer performance from desktop GPU tests.
5. Create a **new** 4×6 test scan with the example start magnitudes and a new `.db` path. Verify that both branches are written, then audit that database. Expect 48 observations and 0 differences from current arithmetic, ratio and rounding, with *consistent v8 checkpoint provenance*, `Version-8 scan sequence: VERIFIED` and zero order mismatches.
6. Interrupt a larger scan, close the program, reopen and resume it. Verify final `scan_info` counters match table row count and a completed audit reports `scanMetadataConsistent=true`. Leave the original database unmodified.
7. Choose **File / Data > Export lightweight scientific report**, open the HTML offline, and verify that point inspection and the density/minimum-|K| toggle work. Capture a screenshot if any text overlaps or scaling fails at 125–200% DPI.
8. Test a Unicode/spaces-containing path for input database and audit report. Inspect JSON encoding and confirm the files exist where selected.

A release should not be claimed as native-Windows verified until these tests have actually been performed. The headless scientific validator is independently useful even when a GPU is unavailable.

9. Regression check: duplicate a completed v8 test database and swap two saved rowids while retaining the rows' X/Y/Z/K contents. The full `sum3_audit` must return exit code 2, report `scanSequenceMismatches > 0`, and leave the source read-only. A cancelled database whose `scan_info.method` has been edited must refuse resume. Do not experiment on the only copy of scientific data.

10. On a new 20x20 signed scan, open the lightweight preview with an **even stride** such as 14. Both +-- and -++ must be present. For the bundled examine.db, stride 2 should retain **51,290 observations of each signed branch**. These are display samples, not exhaustive statistics.
11. Create a cancelled v8 scan copy, alter one stored K, Z or XYRatio while preserving row count and checkpoint counters, then attempt Resume. It must refuse to append. Repeat with swapped rowids. Ensure the original uninterrupted copy still resumes and compares identically to a fresh full scan. Verify Cancel during prefix regeneration leaves the checkpoint unchanged.

## v8.6 complete-source census acceptance (pending native Windows execution)

From Scan Laboratory, select `data\examine.db`, then File / Data → Export complete slice statistics (CSV, low RAM). Check the saved CSV has 1,990 data rows across 995 numeric |X| slices, two signed branches, and that a second export to the same filename is refused. Verify that the UI remains responsive while the independent utility reads SQLite. Check `build-win32\Release\sum3_slice_stats.exe --help` and `ctest --test-dir build-win32 -C Release --output-on-failure` (14 tests expected). Native MSVC/link/GUI/GPU test results must be recorded; these steps have not been run in the construction environment.

## v8.7 output publication acceptance (native Windows pending)

Run `VERIFY_WINDOWS.cmd` after the full MSVC build. Check that all 12 CTests, exact audit, complete-source census and sampled HTML export succeed. In the scanner UI, save a *copy* of the original database, audit and export census to fresh filenames, then try those same filenames again; attempts to replace them must be rejected with the original bytes unchanged. Repeat with a file created after opening the Save dialog but before confirming; the final no-clobber step must refuse the second owner. Check for no lingering `.sum3-pending-*` files on normal completion. A forced termination may leave one and must not expose a truncated final file. A Windows GPU/interactive smoke test is still separate and not carried out here.

## v8.8 headless preview check

Run `VERIFY_WINDOWS.cmd` after `BUILD_WINDOWS.cmd`. In addition to existing audits/reports, it now opens the bundled SQLite source in Economy-friendly stride-14 mode, checks that branch-stratified base points and exact low-|K| anchor records were retained, and records `preview.json`. A passing headless test does not certify physical GPU rendering, frame rate, or correctness of visual patterns. Inspect the completed `preview.json`: `previewBasePoints` is the stride sample, `previewLowKAnchorsAdded` is the number of distinct exact extrema added, and `referenceRows` is the complete normalization population. For exact counts or minima, use the source census, not the rendering preview.


## v8.9 release-package acceptance (pending native Windows execution)

After `BUILD_WINDOWS.cmd` and `VERIFY_WINDOWS.cmd` succeed, run `PACKAGE_WINDOWS.cmd`.
It must produce `dist/SumOf3CubesStudio-8.9.0-Windows-x64.zip`, containing exactly the runtime
application programs, `RUN_PORTABLE_WINDOWS.cmd`, `data/examine.db`, `USER_MANUAL.pdf`, and
examples. Extract to a clean machine without Visual Studio/CMake; open the standalone launcher,
load the included database and manual, open preview and validate an exact small scan. Test Unicode
paths and high-DPI UI. Preserve MSVC console and runtime observations. **None of this is yet
claimed executed**, and the runtime ZIP must not be labelled production-validated without it.

## v8.10 interactive cancellation-plane acceptance (not yet executed)

1. With a new `startX=1, startY=1, xSteps=1000, ySteps=1000` database,
   verify `scan_info.savedRows=205508`, 102,754 rows per X-sign branch, and
   `sum3_audit` reports zero arithmetic, method and sequence discrepancies.
   The on-screen 2,000,000 branch checks must **not** be treated as rows.
2. Open Full/Preview 3D: `(+,-,-)` points appear only above and `(-,+,+)`
   only below the faint horizontal K=0 plane, even if the signed residual is
   negative in historical data. In a new v8.13 Pottus scan, K is always
   nonnegative; check both branch colours remain distinguishable and that
   K=0 is not fabricated by forcing one branch below the plane.
3. Press **C** to hide/show the K=0 plane. Confirm the plane works with the
   ordinary grid off under the Economy preset.
4. Select Visualizations → Cancellation plane / near K=0 → Within 1%.
   Gold points should be close to the plane; exact condition is
   `|K| <= 0.01 * kLimit99thPercentile`, and the count describes displayed
   points only. Try Custom 0, 0.25, 1.5, and 100%; reject out-of-range inputs.
5. Change between original/global XYRatio scales, all palettes and slice
   isolation; near-plane highlights must follow the same source coordinates.
   Verify the source DB and its audit hash are unchanged after viewing.
