# SumOf3Cubes Studio v8.13.14 — mathematical and data-path validation

Date: 2026-11-22.  Baseline: **v8.13.13** (unchanged scanner and GMP mathematics).

## Scope and evidence

This release was checked against three independent inputs: the actual v8.13.13 source archive, the supplied Pottus `CalculateZTest` body, and the uploaded `ElkiesThreeCubes_v0106_CPU_Benchmark.zip`. The four-part `SO3C_Deps.7z` archive was recognized as a dependency bundle (its readable beginning contains a Boost 1.91 tree); its complete content was **not** certified because the local archive reader stopped on a pathname-encoding error. It was not substituted for the current project or silently mixed into the GMP build.

The Elkies v0106 source is **a separate algorithm** targeting mathematical sum-of-three-cubes solutions at selected/eligible K values. It is not a replacement scanner or a proof that the Pottus XY grid visits every integer solution. Its `scripts/ProjectStatus.py --json` returned success, 16/16 cached benchmark result cells and no solver execution. Its own `CORRECTNESS_STATUS_20261116.md` explicitly identifies unresolved completeness and restart/output-integrity risks. The reference file contains the exact known witness `(8866128975287528,-8778405442862239,-2736111468807040,K=33)`; it satisfies the Pottus scanner's ratio domain and exact ceiling root, independently verified with Python integers.

## 1. Mathematics audited

For each `tx=startX+i` and `ty=startY+j` (positive magnitudes), accept **only**

`tx > ty > 0` and `tx^3 < 2*ty^3`.

GMP evaluates this strictly with integers; no floating approximation to cube root of 2 is used. Let `A=tx^3-ty^3` and `m=floor(cuberoot(A))`. For the nonperfect-cube cases in this positive, nonzero domain, the two signed records are:

- `(+tx,-ty,-m)` with `K_plus=A-m^3 > 0`;
- `(-tx,+ty,m+1)` with `K_minus=(m+1)^3-A > 0`.

Both use the **same** `ty`; the second signed Z is **not** simply the first's negation. `K_plus+K_minus=(m+1)^3-m^3`; both K values are nonnegative. In general, they are not additive inverses. These are *candidate observations with an exactly computed residual*, not proof of fixed-target global solution completeness. Selecting the least integer Z for which `K >= 0` does not minimize `|K|` over all integers Z.

The supplied approximate-`fast_float` implementation of `CalculateZTest` starts with a floating cube-root estimate, then only increments Z. The production GMP implementation computes the **mathematical ceiling cube root** exactly: this removes floating-estimate uncertainty, but is not a claim of bit-for-bit agreement with every possible inaccurate floating initial estimate.

## 2. Exact counts and row-by-row checks

Three fresh SQLite databases were regenerated using **the unmodified v8.13.13 GMP scanner code** in the v8.13.14 build. A completely separate pure-Python oracle used integer binary-search cube roots and an analytic accepted-XY-pair count independent of the C++ algorithm and GMP.

| Starting X,Y | Grid | Candidate branch checks | Accepted XY pairs | Stored records | +-- / -++ |
| --- | --- | ---: | ---: | ---: | ---: |
| 1,1 | 1000×1000 | 2,000,000 | 102,754 | **205,508** | 102,754 / 102,754 |
| 1000,1000 | 1000×1000 | 2,000,000 | 282,062 | **564,124** | 282,062 / 282,062 |
| 2642071652785000,2641770614653000 | 3×7 | 42 | 21 | **42** | 21 / 21 |

**Total: 769,674/769,674 exact scanner records matched** the independent expected X, Y, Z, K, X+Y, stored XYRatio bytes, row order and scan checkpoint. The oracle's independent analytic counts, both branches, SQLite `quick_check`, and all K>=0 checks passed. The project's complete read-only auditor additionally accepted the two full 1000×1000 scans. No generated scientific database was overwritten.

Consequently 564,124 rows can be *correct* when the scan **starts at 1000,1000**. A scan beginning at **1,1** with 1000 steps each must store **205,508** records. This cannot resolve the reported Windows database without its actual `scan_info`; never infer an origin from the phrase “1000,1000”. The GUI now shows stored start coordinates and step counts alongside its selected scan.

The 60-reference known solution test independently checked all 60 exact identities and their Z values for known K. Of 46 eligible coordinates, 30 matched the listed Z/K under the scanner's special K>=0 convention, and 16 differed because those known solutions specify another K. This is **not** 16 cube-root failures. The independent Elkies K=33 reference above is among the matches.

## 3. Defects identified and corrected

**Branch sides / mathematical label:** The previous viewer plotted literal signed K. Since the current Pottus function produces K>=0 for both branches, both appeared above zero; this is mathematically correct but contradicts the requested branch-separated diagram. v8.13.14 adds two **explicitly named display modes** in Scan Laboratory → Visualize. Branch-separated `sign(X)*|K|` is the GUI default, puts +-- above and -++ below, and is openly labelled **NOT true K**. Actual signed K can be selected without changing the database. The CLI continues to default to true K unless `--branch-separated` is passed. The title, HUD, point inspector and analysis JSON identify the selected mode.

**Loss of magnitude ordering above 2^53:** The previous full viewer used SQLite `ORDER BY ABS(X)` on TEXT decimal coordinates. SQLite converts that operation to binary64, so `9007199254740992` and `9007199254740993` compare equal. This was independently reproduced. The viewer now orders canonical decimal magnitudes by string length then lexicographic text, without floating-point conversion. A new real SQLite fixture and C++ test protect this boundary.

**No changed scanner mathematical code:** `src/scanner_core.cpp`, `src/scanner_core.hpp`, `src/scanner_storage.cpp`, `src/scanner_storage.hpp`, `SETUP_GMP_WINDOWS.ps1` and `BUILD_WINDOWS.cmd` remain byte-identical to v8.13.13. GMP/GMPXX remains mandatory. The only C++ implementation edits concern viewer data projection/order, Windows viewing-mode selection, labels and tests.

## 4. Validation of actual display data

A separate headless C++ comparison loaded all **769,674** generated records in both modes and checked row count, every exact X/Y/Z/K, XY ratio, colour, horizontal/world-depth coordinates, and expected vertical side. **769,674/769,674 passed**, with no changed source values and no wrong-side points in branch mode. Both the built-in `sum3_data_tests` and the new `sum3_exact_X_magnitude_order` test passed.

The enlarged strict `|K|<1000` overlay does not create rows. Its population is distinct from the viewer's inclusive `|K|<=1000` metadata counter. The “within 1%” overlay measures `|K| <= 0.01*p99(|K|)` in the reference population, not 1% of the entire theoretical range. Delta transports link observed points only and do not prove an algebraic transport law or real K sign crossings.

## 5. What passed and what did not

- **PASSED:** clean Linux CMake Release compile and **18/18 CTests** (one new 2^53 sorting test and expanded branch-mode assertions).
- **PASSED:** independent Python oracle for all three newly generated SQLite scans, **769,674 records**.
- **PASSED:** complete read-only C++ audit of both full grids, and headless display comparison of all generated vertices/metadata in both modes.
- **PASSED:** uploaded Elkies v0106 cached reference **status integrity check**, with the limitations noted above.
- **NOT RUN:** native Windows MSVC build of this new version, live OpenGL rendering, colour/glow/screenshot visual inspection, or the affected Windows database. Prior v8.13.8 Windows build logs passed 17/17 tests; they do **not** certify this release's Windows GUI changes.
- **NOT PROVEN:** any global completeness claim for all `|K|<1000` solutions, all origin windows, or all long-running/interrupt/restart states. The uploaded Elkies solver has separately documented limitations as well.

## Windows acceptance (next factual gate)

Extract the source and run `BUILD_WINDOWS.cmd` with the same native Visual Studio/CMake/GMP route. Do **not** replace GMP or modify scientific code. In Scan Laboratory, choose Visualize → branch-separated or actual K; observe the mode in the viewer title/HUD. For an actual questionable scan, run the built `sum3_audit.exe --db FILE.db --json AUDIT.json` and retain `scan_info` including `start_x`, `start_y`, `x_steps`, `y_steps`, `saved_rows`, `method` and `status`. The original database is read-only for this inspection. Check both modes on the same audited data, capturing an actual GPU screenshot before claiming visual correctness on Windows.

The exact generated reference databases, independent oracle and full comparison logs are available in the accompanying evidence ZIP. This report is a **finite-source, bounded-scan and headless-display audit**, not a blanket mathematical certification.
