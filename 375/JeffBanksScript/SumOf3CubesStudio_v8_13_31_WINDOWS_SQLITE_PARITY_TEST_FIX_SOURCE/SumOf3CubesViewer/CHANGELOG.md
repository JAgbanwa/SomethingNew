## v8.13.31 — Windows legacy parity test SQLite-handle cleanup

- The supplied v8.13.30 Windows log confirms native MSVC compilation/linking
  succeeded and 27/28 CTests passed. The remaining parity test failed during
  deletion of a temporary SQLite database (`WinError 32`), not compilation.
- `tests/verify_native_legacy_parity.py` now closes both SQLite connections
  with `contextlib.closing`; the write connection also commits before closing.
- Added a red/green test that tracks connections and requires explicit close.
  It fails on Linux with the old script even though Unix permits unlinking
  open database files, and passes with the corrected script.
- Scanner, both in-app conversions, original Python, data, and Windows build
  system remain unchanged. Native Windows re-test is still required.

## v8.13.30 — Windows build-portability fixes and report addressed to Pottus

- Corrected a confirmed Windows `C1083` build failure: the standalone
  cancellation-view test now inherits GMP include paths/libraries from
  `sum3_data`, instead of only linking static library filenames.
- Corrected a confirmed Windows `C2593` GMP overload ambiguity in exact
  percentile interpolation by explicitly converting small 0..100 weights
  to `unsigned long`; exact integer K arithmetic remains unchanged.
- Corrected stale `8.12.0` hard-coded Windows CI package discovery; it now
  follows the actual CPack versioned archive name. The runtime package
  includes the new direct comparison report.
- Rewrote the root `PYTHON_VS_SCIENTIFIC_EXPLAINED.md` as an accessible,
  direct note to Pottus. It distinguishes Python limitations from Studio
  mistakes and marks Windows validation as **not yet run**.
- Original Python bytes, both in-app branches, scanner GMP mathematics,
  scientific database, Win32 viewer, and Windows launcher unchanged.

# v8.13.29 — Scientific / Legacy Original in-app comparison

The same native Windows viewer now exposes two separate point-conversion
branches via Conversion menu / F2. The scientific GMP branch remains default;
the original Python-derived projection is preserved as a selectable, clearly
labelled unverified baseline. The uploaded `legacy/3dlatticeplot_3.py` bytes
were not modified. The native adapter reproduces original SQL row selection,
local float ratio scaling, percentile, mirrored K and colours, independently
compared against the original Python function on both synthetic and historical
data. A newly found SQLite REAL -> TEXT precision-loss bug in the native
adapter was reproduced by the differential test and fixed before release.

No scan/cube-root mathematics, database writer, native dependency installer
or source SQLite databases were changed. Windows OpenGL mode switching
has not been executed on MSVC; Linux headless regression and sanitizer
results are in `AUDIT_V81329.md`.

## 8.13.28 — Fail closed on missing and invalid scanner provenance rows

- Reproduced a scientific-integrity bypass in v8.13.27: deleting all
  `scan_info` rows made a current scan appear to be an unrestricted historical
  import. A valid cubic identity with nonminimal Z then passed visualization.
- Reject present-but-empty `scan_info`, NULL/TEXT version, zero/future version,
  and duplicate historical metadata rows. Only a single explicit integer
  version 1–7 or a truly absent provenance table preserves historical rules.
- The new regression failed against v8.13.27 and passed after the narrow fix.
  27/27 Linux Release tests, targeted ASan/UBSan and both independent audits
  passed; three headless scientific view summaries were unchanged.
- No GMP scanner arithmetic, storage, legacy method, Windows build script,
  OpenGL renderer or bundled scientific dataset was changed.

## 8.13.27 — Reject damaged current scanner provenance

- Scientific loader distinguishes absent historical provenance from a schema-v8
  scan whose `method` column has been damaged or lost. A malformed current
  scan now fails with a scientific-integrity error instead of disabling the
  minimal-Z and strict-ratio checks.
- Extended scanner-provenance regressions for damaged v8, explicit older
  schemas, sampled views, and absent provenance.
- No GMP scanner, database schema, graphical renderer, or build-script changes.

## 8.13.26 — Refuse overlapping float32 |X| layers

- Reproduced a viewer defect: positive slice spacing could underflow or lose
  resolution on conversion to GPU float32, making distinct exact |X| layers
  render at identical heights without warning.
- Validate monotonic, finite float32 layer locations for **all active slices**
  before producing GPU vertices; refuse configurations that merge layers.
- Added a failing-before/passing-after regression with 1e-50 spacing.
- GMP scanner, root methods, database storage and Windows build unchanged.

## v8.13.22 — Legacy Original naming and verbatim Python viewer reference

- Win32 scanner method is labelled **Legacy Original** rather than Pottus
  Original Loop. Batch accepts canonical `--root-method legacy-original` and
  retains `pottus-loop` as an exact synonym. The checkpoint identifier and
  core GMP arithmetic are unchanged.
- Included byte-identical uploaded Python `3dlatticeplot_3(1).py` under
  `legacy/3dlatticeplot_3.py` with an optional launcher and SHA-256.
- The Python file is visualization only; it does not compute Z or scan X/Y.
  Any claim that the GMP scanner "follows the Python scanning method" would
  be false. See `LEGACY_ORIGINAL.md`.

## v8.13.21 — root-method toggle and independent oracle repair

- Added selectable `gmp-exact` (default) and `pottus-loop` scanner modes. The
  latter runs the supplied signed truncated-root + increment-while-K<0 flow,
  using exact GMP root seeding to avoid unspecified `fast_float` errors.
- Windows Scan menu toggle and batch `--root-method` flag. Every new SQLite
  database declares its method; Resume uses the saved method. Prior exact GMP
  method IDs and checkpoints are preserved. No viewer/renderer or GMP bootstrap
  changes.
- Fixed a **real defect** in the optional Python database verification script:
  it incorrectly tested the historical nearest-integer Z rule and rejected
  valid Pottus observations. It now checks exact minimal-Z inequalities and
  exhaustive scan-grid order/count, including strict ratio selection.
- New full-dataset regression and randomized signed-root comparisons; see
  `AUDIT_V81321.md` for observed results and native-Windows limitations.

## v8.13.20 — global ratio camera and reference geometry

- On local/global XY-ratio switches, the Windows cube, grid, K=0 plane,
  slice curtain, clip planes and camera now use the displayed coordinate
  bounds. Previously, points could lie outside the local-only reference cube.
- Frame/reset camera uses both horizontal and vertical field of view to
  fit the scene after window resizing; point depth shading follows the
  selected projection's span.
- Added an exact-ratio two-slice regression where local plot X is 0 for
  both points but global X is -310 / +310. The test rejects any change to
  source vertical K/slice coordinates.
- Scanner/storage/data/auditor and GMP/Windows build scripts unchanged.
  Linux Release and Debug: 22/22 tests each; focused ASan/UBSan passed.
  Windows MSVC/OpenGL verification still required. See `AUDIT_V81320.md`.

## v8.13.19 — global-ratio projection consistency

- Preserve configured `xyWidth` in global exact-ratio positions; fixed 300.0
  formerly ignored any other width. The regression demonstrably failed on
  v8.13.18 before correction.
- Compute density/flow aggregate bins and Windows occupancy-floor extents from
  global override positions instead of per-slice-only source X bounds.
- Reject unrepresentable float32 GPU plot positions, keeping scientific
  metadata and GMP arithmetic unchanged.
- Linux CTest 21/21 and ASan/UBSan focused 3/3 passed. Native MSVC/OpenGL
  not executed. See `AUDIT_V81319.md`.

## v8.13.18 — verified sign-triple classification and exact inspection ratio

- Reject imported records with valid X/Y signs but incompatible Z signs before
  labelling them `+--` or `-++` in scientific display; regression checks both
  full and preview loading with two exact cubic counterexamples.
- Native point inspector shows exact signed X/Y fraction, not the lossy stored
  floating XYRatio value. GMP scanner and database format remain unchanged.
- Linux Release and 21/21 CTests passed; targeted ASan/UBSan scientific
  integrity test passed. The two established reference scans give unchanged
  complete-count/analysis JSON output relative to v8.13.17.
- Native Windows visual verification is still outstanding.

## v8.13.17 — exact GMP K-percentile calibration and filter thresholds

- Reproduced a real float64 near-plane classification defect: two valid cubic
  residuals 60,999,999,999,999,999 and 60,999,999,999,999,992 were BOTH
  accepted at 100% of floating p99, although the true linearly interpolated
  99th percentile is 60,999,999,999,999,998.93.
- Reference p99 is now an exact GMP rational in both full and preview modes.
  Cancellation membership and optional percentage-of-max-K filtering use exact
  integer comparisons to the rational threshold floor; GPU floats remain
  approximate and do not determine scientific classification.
- Added a purpose-built SQLite fixture and precision regression, including
  preview/full calibration parity and adversarial fractional maximum cutoff.
- Preserved scanner/root mathematics, data schema, original source DB, Windows
  build/GMP setup, and native OpenGL renderer byte-for-byte.
- Linux Release: 21/21 automated tests; native Windows build/GL unverified.

## v8.13.15 — exact global XY-ratio presentation and extra regression

- Continued independent mathematical validation. Verified unchanged GMP scanner
  against Python exact-integer audits of 205,508 and 564,124 stored records.
- Fixed a reproduced 2^53 precision collapse in global X/Y positions and
  ratio-binned atlas. Both now use exact GMP rationals reconstructed from
  stored X/Y TEXT. The local per-slice mapping remains exact.
- Inspector identifies exact X/Y fraction versus approximate SQLite REAL.
  The old database schema and historical XYRatio column remain unchanged.
- Added a 4-record adversarial 2^53 regression and corrected a synthetic
  fixture assertion that assumed an approximate rather than exact global bound.
- Scanner core, scanner storage, GMP root selection, Windows dependency build,
  source databases, and Win32 OpenGL implementation are byte-for-byte unchanged.
- Clean Linux Release 19/19 CTests; focused ASan/UBSan 4/4 tests. Windows
  compilation and native OpenGL viewing of v8.13.15 not verified.

## v8.13.13 — automatic GMP download-source failover (build only)

- Researched curl low-speed timeout, GitHub's archive/API endpoints, and independent GitHub download mirrors. Replaced the single-download path (and the unbounded Git clone alternative) with ordered source failover on *all* fresh Windows machines, with or without Git installed.
- Retry via official CDN, GitHub archive and GitHub API routes. When official routes are too slow, try public GHProxy.net/GHFast caches **only** if the complete ZIP matches every Git blob SHA-1 in the official GitHub tree API. If upstream verification metadata is unavailable, skip third-party mirrors rather than trusting arbitrary source.
- Abort curl after 12 seconds under 32 KiB/s, an 8-second connection timeout, or a 75-second total timeout per provider. Keep each provider's `.partial` file separate; never concatenate bytes from different archives. .NET fallback uses bounded streaming when curl is unavailable.
- Accept GitHub API zipballs with their commit-specific directory names, while still checking necessary MSVC source files. Cache/reuse and the original Visual Studio/CMake/CTest workflow remain intact. No vcpkg, virtual drives or AppData dependency installation.
- **No** `src/` or `tests/` source changes. GMP is mandatory; scanner, math, rendering, datasets unchanged. Windows PowerShell failover needs native testing. Linux scientific tests verify unchanged C++ behavior only.

## v8.13.12 — dependency fetch/reuse fixes (build only)

- Avoid repeated GitHub downloads by importing complete GMP/GMPXX static artifacts, source trees, or cached archives from adjacent extracted Studio versions. Prior releases are read-only; copied dependencies remain removable in the new project.
- Accept an explicitly supplied `third_party/gmp-win-source.zip` for an offline, Git-free MSVC GMP build.
- On a cold machine only, bound curl.exe download duration and sustained slow speed; keep interrupted bytes for possible resume instead of waiting indefinitely. The ZIP must validate before extraction.
- **No C++ source, tests, CMake, application behavior, scanner, visualization, or mathematical code changed.** Windows behavior of this specific bootstrap is not yet verified.

## v8.13.11 — faster Git-free GMP source download (build only)

- Replace PowerShell 5.1 `Invoke-WebRequest` in the optional no-Git GMP download path with Windows `curl.exe` when present and .NET `WebClient` otherwise. Stream straight to a temporary file to avoid PowerShell's slow per-block console progress updates.
- Validate the downloaded ZIP before caching it; a failed or interrupted transfer never becomes a reusable archive. Revalidate an existing cached ZIP and refresh it if incomplete. Keep downloads and extraction strictly project-local.
- Existing GMP/GMPXX and completed MSVC source checkouts are reused without contacting the network. `BUILD_WINDOWS.cmd`, the Visual Studio CMake/CTest sequence, source and tests are unchanged.
- Native Windows performance/operation of the new fallback not verified here; Linux Release build and 17/17 CTests pass. Network throughput also depends on the connection and GitHub.

## v8.13.10 — Git-optional GMP bootstrap for Windows (build-only)

- Fix a clean-Windows build failure when Visual Studio and PowerShell exist but Git for Windows is not installed. Detect Git, retaining the previously successful shallow-clone path; otherwise download the same upstream GMP 6.3.0 MSVC source as a GitHub ZIP using built-in PowerShell HTTPS and `Expand-Archive`.
- Reuse an already-present `third_party/gmp` installation or complete `.deps/gmp-win-msvc` source tree without Git. Cache ZIP downloads under `.deps/downloads`, validate essential MSVC solution/source files before using them, clean only the project-local temporary extraction folder, and record a SHA-256 for downloaded ZIPs.
- GMP/GMPXX and static CRT remain mandatory. **No application C++ source, mathematics, visualization, tests, data, or existing MSVC build sequence changed.**
- PowerShell no-Git path is not executable on this Linux validation host; native Windows MSVC validation is still required. Linux compilation and 17 CTests are run separately.

## v8.13.9 — Windows build warning cleanup (no mathematical changes)

- Fixed the *configuration* of project-local GMP/GMPXX MSVC static projects: explicitly set the `Release lib|x64` runtime to `/MT` in the cloned third-party `.vcxproj` files, instead of injecting `_CL_=/MT` on top of an existing `/MD` argument. This should eliminate D9025 warnings without changing the effective runtime or any Studio code.
- Mark GMP headers as `SYSTEM` includes in CMake. This preserves project warnings while treating external library headers as external on supported MSVC/CMake toolchains, addressing the reported C4146/C4244 noise from `gmp.h` and `gmpxx.h`.
- Pass `/LTCG` explicitly for MSVC Release links to match the existing `/GL` GMP static archives, avoiding linker restarts. GMP/GMPXX remain mandatory.
- All changes are confined to build setup, CMake, documentation and the release manifest. Neither the scanner nor the visualization nor any tests/datasets changed.
- User-provided v8.13.8 Windows log: 17/17 CTests passed. The v8.13.9 warning changes still need an MSVC rerun; Linux build/CTest checks are recorded separately.

## v8.13.8 — Windows delta-transport CTest regression harness

- Windows user log for v8.13.7 confirms MSVC/GMP/GMPXX built, all application targets linked and 16/17 CTests passed. Test 14 aborted (`0xc0000409`). This is a *test failure*, not a GMP dependency or C++ compilation failure.
- The transport test kept a CSV input stream open while removing that CSV. On Windows, a file open without delete sharing cannot be removed; unhandled C++ exceptions can terminate with this status. Close the stream before removing the test output, use `build-win32` instead of the user temp directory, and expose exception messages in test output.
- Register the CTest build directory as the transport test's output argument. No application/scanner/renderer source, data, GMP algorithm, or Windows bootstrap/build script changed.
- Linux Release CTest 17/17 PASS and modified transport test ASan/UBSan PASS. Native v8.13.8 Windows rerun remains unverified.

## v8.13.4 — temporary short-drive path for Windows GMP dependency builds

- Address deeply nested project-local vcpkg build paths: `BUILD_WINDOWS.cmd` now creates a temporary `subst` drive alias for the project, invokes the previous dependency detection/build logic from that short path, then removes the alias after completion or failure.
- Retain source, downloads, local vcpkg checkout, GMP builds and compilation output in the existing project folder; no AppData, no global environment changes and no permanent drive mappings.
- Existing GMP/GMPXX/vcpkg detection remains unchanged; already-downloaded `.deps` can be reused if kept when updating the same folder.
- Root cause of the reported `vcpkg-make` CMake/Ninja exit code is not established without its nested configure logs; short-path mitigation is unverified on Windows.
- No changes to scientific source, cube-root rule, scanner, datasets, or regression tests. Linux CMake/CTest validation is separate from native Windows validation.

## v8.13.3 — reuse existing system dependencies before downloading

- Check already-installed x64 MSVC GMP/GMPXX and vcpkg before any download: explicit GMP paths, GMP_ROOT, project local cache, VCPKG_ROOT, PATH, common locations and Visual Studio installations.
- If GMP exists, configure directly with the verified header/library locations (no vcpkg or Git required); if only vcpkg exists, install missing GMP to `.deps/installed` without modifying the external vcpkg installation.
- Only clone vcpkg when there is no reusable installation. Make the clone shallow and enable `core.longpaths=true` for that operation only; repair an existing failed checkout without recloning. Do not alter global Git settings or use AppData.
- Retain project-local downloads, buildtrees, packages, binary cache, temporary files, and cleanup. No numerical, rendering, scanner, test-data, or database changes.
- Windows MSVC build and end-to-end install have not been executed in this environment; static checks and Linux CTest are distinct.

## v8.13.2 — project-local Windows build and explicit cleanup

- No scanner, cube-root, ratio, sign-branch, rendering, or database logic changes.
- Restore single-command Windows build behavior: `BUILD_WINDOWS.cmd` now obtains vcpkg and static GMP/GMPXX **inside** `.deps/` next to the source instead of `%LOCALAPPDATA%` or a global vcpkg installation.
- Explicitly redirect vcpkg downloads, binary cache, and build temporary files into `.deps/`; preserve `build-win32/` for CMake output.
- Add `CLEAN_WINDOWS.cmd` to remove only `.deps/` and `build-win32/` while preserving datasets, source and `dist/` archives. Add opt-in `REMOVE_OLD_APPDATA_VCPKG.cmd` for the specific installation location used by the previous bootstrap script; it does not clear shared caches.
- Move Windows acceptance reports into `.deps/acceptance/`; no default `%TEMP%` acceptance reports.
- Static script checks and Linux CMake/CTest are distinct from unverified native Windows toolchain execution.

## v8.13 — implement supplied Pottus CalculateZTest exactly

- Supplied source code resolves the ambiguity in v8.12.1: select the **least integer Z with K>=0**, equivalent to `ceil(real_cuberoot(-(X³+Y³)))`. Replace the incorrect nearest-root scanner with GMP exact integer cube-root/floor/ceiling; do not use float or an arbitrary nearest-root proxy.
- Independently compute both sign branches: `(5,-4)` yields `Z=-3,K=34`; `(-5,4)` yields `Z=4,K=3`. They are **not** opposite Z/K mirrors; new K is nonnegative for both. Keep signed-K graphical height truthful, not branch-forced.
- Update Windows scan UI instructions, exact audit with a new Pottus-root mismatch counter, unit tests and 60-record published-reference regression. Retain legacy nearest-root diagnostics separately. Scanner method identifier changed to prevent unsafe resumption of old data.
- Fresh 1000x1000 scan stored 205,508 records from 2,000,000 branch checks. Full GMP C++ audit and independent Python row oracle passed. At the supplied huge coordinate origin, an additional 3x7=42 records passed independent Python check. Linux headless 17/17 CTests passed; Windows MSVC/GUI remain untested.
- The bundled older PDF manual is **not updated yet**; `POTTUS_Z_METHOD.md` and `START_HERE.md` supersede its description of root rounding.

## v8.12.1 — known-solution cube-root regression only

- Add a 60-row published-reference GMP regression covering both signed families, small and quadrillion-scale integers. For each row, verify the exact integer cubic identity and exact Z recovery with K supplied.
- Separately compare scanner's K=0-target nearest cube root against source Z for all 46 in-domain rows. Found 22 matches and 24 expected differences; nonzero K means universal Z recovery without K is mathematically unjustified.
- Add CTest target, fixture, and `KNOWN_Z_REGRESSION.md`. **Scanner mathematics, display, data and checkpoint method are unchanged.** Linux headless 17/17 CTests pass; native Windows build/GUI remains unverified.

## v8.12 — supplied-loop parity, exact GMP arithmetic, exact local ratio gradient

- Set the provided high-magnitude sample origin (`2642071652785000`, `2641770614653000`) as the scanner's default/preset; dimensions remain 1000x1000.
- **Correct +-- Y-coordinate discrepancy:** both branches now use `ty=abs(y)+j`, not `ty-1` in the positive-X branch. For every accepted pair the generated integer triples and K are signed negatives, matching the supplied nested sign-branch loops.
- Replace scanner arithmetic and ratio gate with GMP/GMPXX integer cubes, independently evaluated integer cube roots, and exact signed K. The strict root(2) bound is tested as `tx^3 < 2*ty^3`; no 1.26 approximation.
- Define the current `CalculateZTest` substitute explicitly as nearest-integer **real cube root**, by exact GMP integer root + midpoint test. The historical function body remains unavailable, so equivalence is **unverified**.
- New incompatible scanner-method tag in SQLite checkpoints prevents unsafe resumption of old Y-offset runs. Earlier source databases are not modified.
- Fix local |X|-slice XYRatio spectrum and horizontal position for huge integers using exact GMP rational fraction from |Y|, avoiding binary64 collapse; global-ratio mode remains approximate.
- Keep v8.11 signed-K zero plane, near-plane filter, |K|<1000 emphasis, and observed adjacent-|X| delta links. Incomplete previews remain insufficient for transport population claims.
- Linux 16/16 headless CTest cases passed, including 42 exact rows at the user-supplied quadrillion-scale origin and a 1..1000 by 1..1000 205,508-row census. Native Windows compilation/graphics **not tested**; GNU GMP/GMPXX static dependency introduced.

## v8.11 — exact signed K and observed delta links

- **Correct mathematical error in v8.10**: remove branch-forced `+|K|/-|K|` height. Display signed `K=X^3+Y^3+Z^3` with K=0 as a true signed-zero plane. No data values or scanner arithmetic are changed.
- Default and branch palette: red (+,-,-), blue (-,+,+), each graded using the complete source's local |X| slice XYRatio extrema. Colours do not encode Z or branch-sign assumptions about K.
- Optional strict `|K|<1000` gold enlargement requests 100x point diameter (GL/hardware caps apply). The percentage highlight remains a separate p99-based filter.
- Exact displayed adjacent-|X| delta matches (nearest bounded integer deltas or exact `delta|Y|=+3,delta|Z|=+1`) and CSV export of both signed endpoint triples/K. Neither line interiors nor unobserved solution points are invented.
- Checked source-side 15 Linux tests; Win32 viewer has not been compiled or visually verified on Windows. See `MATHEMATICS_V811.md` for all definitions and caveats.

## v8.10 — cancellation-plane projection and census regression

- Verified the current scanner on X=1..1000, Y=1..1000: 2,000,000 branch checks, 205,508 stored rows (102,754 of each sign branch). Full SQLite audit found zero identity/root/ratio mistakes; 500,000+ was not reproducible for those precise inputs. A regression test now asserts counts, signs, identities and independently rounded cube roots.
- The scanner already computes the cube root separately per sign branch. Its documented one-unit Y shift is preserved, as are stored science data, exact scanner arithmetic and resume format.
- Corrected the vertical *display* projection from signed mirrored K (which allowed rounded negative K to intermingle sign branches) to +|K| for `(+,-,-)` and -|K| for `(-,+,+)`. Original signed K remains exact and inspectable. This changes visualization interpretation, not the stored cube equation.
- Added a translucent K=0 reference plane, toggled with C, and gold highlight overlays at selected or custom percentages of the full reference p99(|K|). Fixed red point threshold to |K|<=1000 instead of signed K<1000.
- Added a cross-platform cancellation-filter test, enhanced negative-K/branch preview regression coverage, an operator note and a front-of-manual v8.10 correction page. Native Windows GUI/GPU acceptance is still pending.

## v8.9 — Windows census regression-test file-handle hotfix

- Corrected `tests/test_complete_slice_stats.cpp`: the CSV input stream now closes before the test removes that CSV. Windows enforces open-file sharing rules and previously raised an uncaught `std::filesystem::filesystem_error`; Linux allowed the unlink while the reader was open.
- The test now prints the original exception to stderr and exits nonzero, rather than reporting only the MSVC termination code `0xc0000409`. It still fails on any failed scientific assertion; no tests are suppressed or skipped.
- Application implementation, scanner mathematics, bundled SQLite database, rendering behavior and performance defaults are **unchanged**.
- Native Windows build/test remains to be rerun; do not distribute a binary until Windows acceptance passes.

## v8.9 Windows SQLite adapter compilation hotfix

- Corrected the missing `sqlite3_column_int64` declaration and runtime binding in the Win32 `winsqlite3.dll` compatibility layer. Its absence caused MSVC `C3861` errors in `src/data.cpp` when building the branch-balanced preview and rare-|K| anchors.
- Added an explicit 64-bit SQLite rowid regression test (`5,000,000,123`) and CTest target so the adapter is exercised at runtime on native Windows as well as other platforms.
- The scanner calculations, dataset mapping, rendering code, bundled database, and default graphics settings are unchanged.
- The source ZIP is **not a validated Windows binary**. Rebuild and run `VERIFY_WINDOWS.cmd` and `PACKAGE_WINDOWS.cmd` on Windows after compilation succeeds.

# SumOf3Cubes Studio v8.9 — release candidate preparation

- Added a proper install/CPack ZIP pipeline containing native Windows binaries, PDF manual, data, and examples.
- Added a standalone portable launcher for the compiled runtime ZIP.
- Added `PACKAGE_WINDOWS.cmd` gated on the Windows headless verification suite.
- Added `RELEASE_READINESS.md` to distinguish checked scientific behavior from unverified Windows graphics.
- Preserved scientific/scan/viewer code byte-for-byte from v8.8. No new rendering effects or mathematical changes.

## Prior releases

# v8.8 — precise rare-event previews

- Kept the existing Economy-first application, scanner, renderer and scientific arithmetic intact.
- Added bounded exact low-|K| anchors (128 per sign branch) alongside branch-stratified samples to reduce missed rare observations.
- Kept a hard display-point cap, full-source coordinate calibration, and exact integer comparisons; did not alter complete-view behavior.
- Exposed preview base/anchor counters and documented the non-random sampling bias.
- Added generated and historical database regression assertions for branch-minimum preservation.
- Updated the root PDF manual and project integrity manifest.

# SumOf3Cubes Studio v8.7 — safe scientific outputs

**Focus:** Protect previous observations and published research results from accidental overwrite or partial output. No change to mathematical formulas, visualization coordinates, camera behavior, GPU effects, or startup defaults.

- Added `src/staged_output.hpp`: create a unique temporary sibling, fully write and close it, then publish under the requested final name **without replacing an existing file**. An interrupted normal operation removes its temporary file; after a process kill, a distinguishable `.sum3-pending-*` file may remain and is not a published result.
- Applied to complete-source slice CSV, audit text/JSON reports, offline HTML reports, 3D viewport's CSV export, screenshots, and SQLite **Save a copy**. A backed-up SQLite file is closed before the copy becomes visible under the final name. Scanner-generated databases still use live per-X checkpoint commits for resumability; this is deliberately separate from snapshot export.
- Existing output files are protected even when another process creates the destination between the UI's existence check and publication. Cross-process publication is tested: the first completed writer wins; the second refuses to overwrite.
- Added a native Windows headless acceptance workflow for numerical audit, full-source census, HTML report, and duplicate-export protection, plus `VERIFY_WINDOWS.cmd` for local verification. These do **not** replace manual 3D GPU/UI acceptance.
- Added `sum3_atomic_export_no_clobber` regression test. The prior 11 tests remain.

**Scope / limitations:** Publication is atomic for **each** result on a local filesystem that supports the same-directory move/link operation. It is not a distributed transaction covering two separate audit files, and it is not a guarantee against data loss from unflushed storage-controller caches or abrupt power failure. A crash can leave a hidden-by-name temporary sibling. Do not delete one while a scanner/exporter is active. Existing scan databases remain resumable; no source database is changed by analysis.

**Scientific invariants:** `src/scanner_core.cpp`, `src/data.cpp`, the complete census computation, source SQLite dataset, rendering mathematics, GPU shaders and camera implementation were not changed. The reported minimum observed |K| is still an observation-level statistic, not a proof of global completeness.

## v8.13.14 — independent audit follow-up and branch display repair

- Preserved the scanner, GMP Pottus Z computation, exact strict ratio gate, storage and database schema byte-for-byte from v8.13.13.
- Added a clearly labelled **branch-separated** sign(X)*|K| vertical diagram, selectable against literal signed K in Scan Laboratory's Visualize menu. This restores separate red/blue branches visually without writing false negative K or changing any observation.
- Fixed complete-view SQLite sorting: `ABS(X)` converts exact decimal X TEXT above 2^53 to float64 and can misorder adjacent magnitudes. The full viewer now orders by the decimal magnitude's length and text, exactly for canonical scanner rows; added a signed-branch boundary regression at 2^53.
- Display and audit labels now state which vertical mapping is in use; the Scan Laboratory selected-database status displays the actual X/Y start coordinates and scan step counts.
- Extended the viewer tests to prove source X/Y/Z/K, census, threshold and plotting magnitude invariance in both modes.
- The updated package was compiled and tested on Linux (18/18 CTests); full 1000x1000 starts 1/1 and 1000/1000 plus the quadrillion-scale 3x7 window passed the independent pure-Python integer oracle. Native Windows GUI rendering is not yet verified.
