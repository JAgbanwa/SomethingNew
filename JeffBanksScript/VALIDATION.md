## v8.13.23 — exact signed-Y scientific order (2026-11-22)

- Reproduced an incorrect view subset with a scanner-produced 4-record
  fixture: X=11, Y magnitudes 9/10. Prior `Y ASC` on a SQLite TEXT column
  selected Y=10 instead of Y=9 when the display budget was three records.
- The fix applies exact signed decimal ordering to both full SQL SELECT and
  preview rows. A new CTest first FAILED on the unpatched loader and then
  PASSED on the corrected implementation.
- The checked-in 205,160-record historical database passes population,
  original exact X/Y/Z/K sample-value and projection regressions after the
  order change; those tests now locate samples by immutable tuples rather than
  obsolete array indices.
- Clean Linux Release compilation: PASS; CTest: 25/25 PASS.
- GMP scanner, scan storage/checkpoint, source database, and Windows
  build/dependency scripts remain unchanged. Native Windows compilation and
  OpenGL presentation of v8.13.23 were not tested.

## v8.13.21 — selectable root implementation (2026-11-22)

The existing GMP ceiling-root implementation remains the default and retains
its original checkpoint method identifier. A selectable Pottus-style loop is
implemented with an exact GMP truncated-root seed, preserving the supplied
original C++ control flow without reproducing an unspecified `fast_float`.

Linux Release CTest: 23/23 passed. The new randomized Pottus root parity test
exercised 5,000 signed coordinate pairs and both 1000×1000 census windows, plus
high-magnitude coordinates. Both modes generated fully equal SQLite scientific
rows (205,508 + 564,124 + 42 per method). The corrected independent Python
integer auditor accepted all six generated files and rejected seven deliberately
corrupted copies. Native Windows C++ build and OpenGL/UI interaction have not
been tested in this revision; do not claim Windows acceptance.

## v8.13.19 — global ratio display-coordinate integrity (2026-11-22)

- On v8.13.18 reproduced two regressions: global ratio ignores nondefault
  XY width, and global-density XY binning clamps distinct points into one bin.
- Revised source passes clean Linux build, 21/21 automated CTests, and 3/3
  focused AddressSanitizer+UBSan tests.
- Reference scan analysis outputs are byte-for-byte identical to v8.13.18 for
  205,508-record and 564,124-record current-method GMP datasets.
- No scanner/GMP/SQLite generation changes; Windows MSVC and actual OpenGL
  behavior of this revision remain unverified. See AUDIT_V81319.md.

## v8.13.18 — scientific branch-sign validation (2026-11-22)

- Linux Release: **21/21 CTests passed**.
- Focused ASan/UBSan: **1/1 passed** for scientific integrity including wrong-Z sign
  and unselected invalid-row preview checks.
- Exact-identity misclassification fixture: `5^3+(-4)^3+3^3=88` and
  `(-5)^3+4^3+(-3)^3=-88` are rejected from `+--`/`-++` scientific display,
  despite their correct K. Historical parser-only opt-out remains compatible.
- Reference analysis JSON unchanged on 205,508-row and 564,124-row scanner datasets;
  Z-sign mismatches in these sources and bundled example: **none found**.
- GMP scanner arithmetic, database schema, Windows dependency scripts unchanged.
- New Windows point inspector text is **not yet compiled/visually tested on MSVC**.

## v8.13.17 — exact rational K scale (2026-11-22)

- Clean Linux Release compilation **PASS**; CTest **21/21 PASS**.
- Targeted ASan/UBSan tests **3/3 PASS** (preview selection, near-plane, new exact-K regression).
- Independently reproduced a v8.13.16 percentage-calibration defect with a
  two-record SQLite fixture: K values 60999999999999999 and 60999999999999992
  have exact 99th percentile 6099999999999999893/100, which must exclude the
  larger observation at a 100% cancellation-distance threshold. The old
  floating p99 incorrectly admitted both; the corrected loader admits one.
- Current scanner-generated reference checks: **205508** and **564124** rows,
  with strict K<1000 counts **1751** and **408** respectively. No scanner code
  or stored scientific data modified.
- Windows MSVC/GL v8.13.17 **NOT VERIFIED**; must be smoke-tested on Windows.

## v8.13.15 follow-up validation (2026-11-22)

- Clean Linux CMake Release: **19/19 tests passed** (v8.13.14 baseline: 18/18).
- AddressSanitizer + UndefinedBehaviorSanitizer: **4/4 focused tests passed**.
- Exact 2^53 regression: two accepted X values with the same stored REAL
  XYRatio produce distinct correct global positions and atlas bins from X/Y.
- Independent read-only Python integer audit: **205,508** rows at start (1,1)
  and **564,124** at start (1000,1000) passed exact Pottus Z, K, ratio gate,
  sign branch, KPM, stored sequence and checkpoint comparison.
- `src/scanner_core.cpp/.hpp` and `src/scanner_storage.cpp/.hpp` SHA-256
  match the v8.13.14 input archive exactly. No mathematical generation changes.
- Windows compilation and OpenGL interactive rendering: **not run** for
  v8.13.15. The source SQLite `XYRatio REAL` remains only approximate.

## v8.13 — supplied CalculateZTest regression (2026-11-22)

- Corrected the v8.12.1 nearest-root assumption to the original signed
  integer ceiling-root selection rule (see `POTTUS_Z_METHOD.md`).
- Rebuilt Linux release C++20 headless tools and executed CTest: **17/17 passed**.
- Fresh 1..1000 two-branch 1000x1000 census: **205,508 rows** (102,754
  per sign branch) and **2,000,000 candidate checks**; full streaming
  audit found zero arithmetic, grid, ratio, ratio-storage, KPM and
  Pottus-Z discrepancies. Logical SHA-256 is in the new audit JSON.
- Independent Python arbitrary-integer audit of all 205,508 source rows
  verified `K=X³+Y³+Z³>=0`, `X³+Y³+(Z-1)³<0`, exact gate and row order;
  also independently checked 42 records in a 3x7 scan at the supplied
  quadrillion-scale origin.
- 60/60 published reference identities and exact known-K roots passed.
  46 eligible pairs passed Pottus scanner conformity; 30 of the listed
  Z/K choices coincided, 16 legitimately differed; 14 were outside gate.
- Neither native Windows MSVC/Win32 build nor OpenGL rendering were tested.
- Older 8.12.1 database and documentation contain nearest-root results;
  they have **not** been silently overwritten or changed.

# v8 validation and limits

*Target*: v7 native Win32 scanner/renderer with v8 resumable scan and HTML report extensions.

- The project is built on Linux using C++20 + system SQLite3; this validates the headless numerical scanner, dataset pipeline, report generator and their link dependencies.
- `ctest` exercises 8 tests: start-up Economy settings, exact scanner arithmetic and crash/cancel-resume invariants (including row-by-row output parity), Win32-independent layout, real SQLite parity, 3D scientific analytics, navigator, and report export.
- The generated report is rendered in Chromium headless in the construction environment and the self-contained JavaScript is exercised: selecting a cell shows original exact metadata; switching to density changes the chart; filtering the table changes visibility. No console/page errors were found in that test.
- Original protected scientific data source, mapping and bundled `examine.db` are hashed against v7 in `SOURCE_MANIFEST.json`. Changes to `scanner_core.cpp` only extend the scanner to start at an exact saved row, not to change K rounding or arithmetic.
- `sum3_report` also supports a labelled subsample to avoid allocating RAM for all records on low-end systems. A sample **does not** certify minima of the original unsampled database.

**NOT VERIFIED**: native Windows MSVC compilation of this v8 version, actual Win32 UI/GPU interaction, graphics-driver compatibility, Windows UI scaling, large-scan throughput on consumer hardware, or automatic recovery from real power loss. Do not treat these as passed tests. Cross-platform scientific tests do not prove that future Windows DLL/library behavior matches Linux. Human scientific review is still required for patterns inferred from visualization.

## Subsequent manual and MSVC maintenance patch

The supplied Windows 18 2026 MSVC build log for original v8 showed `C2672` / `C2737` errors in scanner and viewer window-size calculations. The project now explicitly casts Win32 `RECT` dimensions to `int` where required by `std::min` / `std::max`; the root PDF manual is accessible from native menus. The Linux headless build and all eight CTest cases were rerun and passed. The 16-page PDF was rasterized and checked. **This is not confirmation of a Windows MSVC or GPU build.** See `docs/history/CHANGELOG_V8_MANUAL_AND_MSVC_FIX.md`.

## v8.1 presentation update

- No data-processing, scanner mathematics, database contents, or camera movement algorithms were changed. SHA-256 equivalence against the original v8 maintenance archive is tracked in `SOURCE_MANIFEST.json`.
- Linux C++20 headless build: passed. Eight CTest tests: passed, including responsive HUD geometry and text-label contracts.
- Native Windows MSVC, WGL/OpenGL rendering and UI interaction: **not executed**. The Windows-specific modified translation unit has only been inspected, not compiled with a Windows SDK.
- The slice histogram is hidden initially but remains available by menu or L. Its click region is enabled only while visible.
- The edited viewport drawing block was also extracted into a portable C++ mock and syntax-checked with **both GCC and Clang** (`-std=c++20 -Wall -Wextra -Werror -fsyntax-only`). This checks the new C++ UI logic but does **not** validate Win32 API linkage or GPU output.

## v8.2 scientific integrity update — executed checks

- Fresh Linux C++20 headless build completed. **All nine CTest tests passed**: the original eight plus `sum3_exact_dataset_audit` (valid/corrupt legacy and generated fixtures, bounded/full audit, machine report output and SHA known answers).
- A **complete read-only audit of bundled `data/examine.db` (205,160 rows)** produced: 0 incorrect cubic identities; 0 malformed records; 0 stored XYRatio mismatches; 0 KPM mismatches; 64 rows outside *the current* exact ratio gate; 102,548 stored Z values different from *the current* nearest-integer cube-root method. SQLite quick_check passed. These are **not** claims of incorrect mathematics in historical records.
- The independent Python oracle processed all 205,160 stored rows using arbitrary-precision integer cube equations, an exact integer binary-search cube root and a separately recomputed SHA-256 fingerprint. All six counts and the logical digest **matched the C++ report**. Run `python tools/verify_audit_oracle.py data/examine.db examples/EXAMINE_AUDIT.json` to repeat.
- The separately supplied two-million-record scanner example (with *legacy v5 scan_info metadata*, properly classified as non-resumable) was fully audited: **2,000,000/2,000,000 rows**, 0 identity/ratio/KPM/rounding discrepancies. SQLite quick_check passed. Observed on this Linux environment: approximately **7.3 seconds**, **4,864 KiB peak resident memory**. This is not a Windows performance guarantee or a rerun of the scanner generator.
- The new read-only verifier writes no source-database changes; atomic scanner checkpoints, all existing rendering modes and Economy defaults are unmodified. The original seven protected science/data files still match their v7 hashes.
- The PDF now has 18 pages. New pages 17–18 were rendered and visually inspected for clipping, legibility and consistency.
- **Not verified**: native Windows 18/MSVC build of new CLI and menu action, Windows SQLite read/write availability, native Win32 UI event dispatch, Windows GPU rendering, or per-device frame rates. These still need Windows smoke testing before a production designation.

## v8.3 integrity maintenance — executed checks

- Fresh Linux C++20 build and 9/9 CTest tests passed, including high-limb 256-bit multiplication overflow, out-of-range root rejection, method-mismatched checkpoint refusal, equal-row-count scan-order tampering detection and normal v8 scan order.
- Generated a fresh 60x80 signed-branch scan (9,600 observations). Its full C++ audit reports zero cubic/ratio/rounding/order mismatches and `Version-8 scan sequence: VERIFIED`; the independent Python scan validator checked all 9,600 exact records and SQLite integrity.
- Repeated the complete read-only 205,160-row bundled `examine.db` audit. The independent Python oracle confirmed all six prior statistics and the same logical SHA-256 digest; legacy inputs were correctly not assigned v8 row-order provenance.
- C++ scanner control flow, ratio gating, signed X/Y branch enumeration, point mapping, Win32 UI, shader and source database were not rewritten. This release adds no visual effects or new UI surfaces.
- **Not executed:** native MSVC build or physical Windows GPU/UI tests. `.github/workflows/build.yml` provides an optional Windows native build gate if the project is placed in a GitHub repository, but it has not been run. A production label requires those Windows acceptance steps.

## v8.4 focused engineering pass

- Fresh GCC C++20 headless build: **10/10 CTest PASS**. The additional test checks both branches under even-stride preview on a generated scan and the legacy 205,160-record database.
- Clang ASan/UBSan CTest: **10/10 PASS** in the development environment (executed again after the final source/test edits).
- Exact scanner resume tests now cover same-count modified K, altered ratio, reordered rows, and cancellation of prefix validation. They reject before appending.
- The bundled historical database, scanner formula implementation, full-dataset display mapping and shader source were not changed; the original complete-view parity test still passes.
- The two-million-row database was inspected in economy preview mode with stride 14: 142,858 displayed records, 1,000 available |X| slices; peak resident memory about 134 MiB and elapsed time about 0.9 seconds on this Linux build environment. This is **a display sample**, not a full audit, GPU benchmark, or a Windows performance claim.
- **Not executed:** native Windows MSVC compilation, actual WGL/OpenGL rendering, mouse/keyboard acceptance on Windows, real disk/power-loss testing. Do not claim production qualification until the Windows acceptance checks run.

## v8.5 full-source-calibrated previews — executed checks

- GCC C++20 build and CTest (10/10), including exact preview-to-full per-point coordinate and RGBA parity, an intentionally sparse slice fixture, the original historical SQLite dataset, and K-exclusion calibration parity.
- Two-million-record example: stride 14 selected 142,858 points and correctly used all 2,000,000 eligible rows for plot calibration; observed p99 |mirrored K| 1.1703951811468442e18 and maximum |K| 1.182259304233143e18. Independently calculated Python NumPy 99th percentile and maximum **matched**, using the exact same stored K values. Linux peak RAM 133,268 KiB and elapsed 4.18 seconds for the CLI `--analyze` preview. Hardware- and SQLite-cache-dependent.
- A preview reads the source twice for consistent scale calibration; it does not guarantee fast startup on slow storage. Atlas minima/occupancy still reflect only the displayed sample.
- The protected source scanner, source SQLite data, camera, shader and existing renderer mathematics were not modified.
- Native Windows MSVC and actual OpenGL interaction remain **not executed**, and remain release blockers for a production-qualified build.

## v8.6 complete-source census — executed checks

- GCC C++20 clean build and 11/11 CTests PASSED. Clang AddressSanitizer/UndefinedBehaviorSanitizer build and 11/11 CTests PASSED (the initial serial run timed out at orchestration; rerun with `ctest -j4 --timeout 40` passed all 11).
- Historical 205,160-row `examine.db`: the new census exported 1,990 branch-slice entries (995 |X| slices), 0 malformed, 0 branch-excluded. Independent Python arbitrary-precision recomputation matched every count, observed minimum |K|, source witness and stored binary64 ratio range.
- Optional 2,000,000-row example: the new census exported 2,000 branch-slice entries (1,000 |X| slices), 0 malformed, 0 excluded. Independent Python source pass matched each branch's exact observed minimum, source witness and count. On this Linux machine: elapsed **1.42 s**, peak RSS **5,376 KiB** measured via `/usr/bin/time`; not a Windows guarantee.
- The scanner core, original `examine.db`, 3D data mapping, viewer rendering code, fly navigation, and graphics startup defaults remain byte-for-byte unchanged from v8.5. This revision adds a read-only analysis/export path and a scanner menu command.
- **Not executed:** native Windows MSVC compilation/link of the new utility/menu; actual Windows scanner interaction or WGL/OpenGL rendering.

## v8.7 export safety — verification status

- Native GCC C++20 build and 12 CTests executed: **12/12 passed**; includes exclusive publication winner/loser test, earlier scanner/resume and database parity tests.
- Headless exports were actually exercised against `data/examine.db`: complete-source census, full exact audit text/JSON, and labelled sampled offline HTML. Repeated census and HTML exports to occupied final paths correctly exited nonzero without replacing their original bytes. Temporary siblings were not left after normal completion.
- `saveDatabaseCopy` produces a complete SQLite backup in a private staging path and publishes it after both handles close; the existing scanner copy/row count tests passed. Multi-file audit publication is not a power-failure atomic transaction.
- `VERIFY_WINDOWS.cmd` and `.github/workflows/build.yml` now define native Windows headless acceptance commands, but **neither has been run in this environment**. Native MSVC compilation, GUI event handling, WGL rendering and hardware performance are still unverified.

## v8.8 rare-event preview acceptance

- Fresh GCC C++20 configure/build and **12/12 CTest PASS**, including the new exact low-|K| per-branch anchor checks on a generated 800-observation scan and the original 205,160-record database. An explicit `maxPoints=4` check confirmed the extra anchors cannot break the display cap. Full-dataset position/RGBA parity checks remained valid.
- Fresh Clang AddressSanitizer + UBSan build and **12/12 CTest PASS** with leak checks enabled. These are Linux headless tests, not Windows UI tests.
- Historical `examine.db` stride-14 baseline: **14,656** branch-stratified observations. Enriched preview: **245** additional distinct low-|K| anchors, **14,901** displayed total, **205,160** reference records. Unenriched and enriched output have exactly equal full-reference maximum |K| and p99 normalization.
- The 2,000,000-observation example was independently opened in both modes at stride 14: un-enriched **142,858** points, enriched **143,098** (240 extra rare anchors), with identical **2,000,000**-row reference calibration. Observed Linux headless `--analyze` resource use: un-enriched **4.15 s / 135,416 KiB peak RSS**, enriched **4.42 s / 135,660 KiB peak RSS**. Hardware/cache dependent; no claim about GPU frame rates or Windows.
- Retained exact integer cubic scanner, historical viewer full-mode mapping, full-source census, exact audit, bundled SQLite, camera and graphics startup settings byte-for-byte. Changes to viewer rendering are limited to compact preview status text.
- CI workflow and `VERIFY_WINDOWS.cmd` now request an additional headless preview smoke test. **Not executed here:** native MSVC compilation, WGL rendering, Windows GUI behaviour or Windows resource use. The new preview is selection-biased by design; full-source frequencies/minima require separate complete-population tools.


## v8.9 release packaging verification

The only source changes in this delivery are build/distribution metadata and docs. The entire
scientific, scanner, and renderer source tree remains byte-identical to v8.8. Linux headless build,
CTest and portable install/CPack archive structure can be validated here. The Windows MSVC
binary archive cannot be generated without a Windows toolchain; its native build, scanner UI and
GPU behavior are **not tested here**. See `RELEASE_READINESS.md` before declaring production.

### Locally executed v8.9 release-candidate checks (Linux, 2026-11-21)

- Parsed and rebuilt the scientific CLI, scanner, auditor, full-source census and report binaries with CMake C++20 and system SQLite3; **12/12 CTests passed**.
- Built a CPack Linux **headless** runtime ZIP and extracted it into a clean directory. From the **extracted package**, the full exact audit checked 205,160 source rows with zero incorrect cubic identities; the sampled viewer CLI reported 14,656 stride-14 base observations plus 245 exact low-|K| anchors; the complete census produced 1,990 data rows; and the standalone HTML report generated successfully.
- SHA-256-equivalent original v8.8 project comparison: **all 30 mathematical/renderer/scanner source and dataset/manual files** unchanged. The only new C++ build setting is static `/MT` for an MSVC runtime distribution, which has **not been compiled under MSVC here**.
- CPack Windows install/launcher scripts and GitHub Windows release workflow were reviewed but **not executed**. Neither a successful Linux headless package nor syntax review is Windows GPU/UI acceptance.

## v8.9 Windows SQLite compatibility hotfix (2026-11-21)

- **Observed native MSVC failure (user log):** `src/data.cpp` lines 334 and 422 raised `C3861: sqlite3_column_int64 identifier not found`. The Windows-specific SQLite bridge lacked the corresponding column getter, although all other used accessors were present.
- **Changed:** only the Win32 SQLite adapter and its regression test/build registration; added changelog and manifest updates. The adapter now loads the `sqlite3_column_int64` export from Windows system `winsqlite3.dll` and exposes the same signature as upstream SQLite.
- **Executed locally:** a clean Linux build and **13/13 CTests**; Clang compilation of Windows-conditional `data.cpp` against a minimal Windows API compatibility header; a dynamic-loader compatibility harness using the real system libsqlite3 to exercise the Win32-adapter source path with the original 205,160-row dataset (parity PASS), sampled preview with low-|K| anchors (PASS), and a 5,000,000,123 rowid fixture (PASS). The compatibility harness is *not* MSVC, a genuine Windows DLL, or actual Win32/WGL acceptance.
- **Still pending:** native MSVC recompile on Windows, `VERIFY_WINDOWS.cmd`, `PACKAGE_WINDOWS.cmd`, and packaged-GUI GPU testing.

## v8.12.1 known-Z regression — executed checks (Linux, 2026-11-22)

- Added exact independent tuple fixtures: 50 sampled from a published +-- / -++
  solution list and 10 from a published table, with source links in
  `KNOWN_Z_REGRESSION.md`. Each of 60 exact `(X,Y,Z,K)` identities verified.
- GMP `mpz_root` with the **known K offset** recovered all 60 reference Z
  values. These are all perfect-cube inputs and do not determine the original
  `CalculateZTest` rounding convention for noncubes.
- Actual unchanged production K=0-target nearest-root scanner: 46/60 listed
  rows pass the strict sign/ratio/domain gate; 22 matched reference Z and K,
  24 differed (mathematically expected when K≠0); 14 excluded. Differences
  are reported, never relabelled as failures of a known-K perfect cube root.
- A fresh Linux release build and 17/17 CTests passed. No native Windows
  GMP/MSVC or graphical verification was executed.
