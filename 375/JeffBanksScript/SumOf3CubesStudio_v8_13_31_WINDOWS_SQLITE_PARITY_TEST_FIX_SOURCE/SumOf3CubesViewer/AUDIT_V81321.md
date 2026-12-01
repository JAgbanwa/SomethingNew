# v8.13.21 — independent scanner-method equivalence and validator repair

## Baseline and scope

Baseline: full `SumOf3CubesStudio_v8_13_20_GLOBAL_SCENE_INTEGRITY_SOURCE.zip`.
This revision implements a **user-selected Z method for NEW scans**, and fixes
an outdated test-only independent Python validator. The existing exact GMP
method remains the default. Both variants use GMP/GMPXX, the same exact strict
ratio gate, independent signed branches, and the same output schema. No
replacement viewer, Python plotting library, new arithmetic dependency, or
Windows drive mapping was added.

## Implementation contract

The supplied C++ `CalculateZTest` has this control flow:

1. `S=X^3+Y^3` (signed integer).
2. `r=trunc(cuberoot(abs(S)))`; `Z = (S>0 ? -r : r)`; if `S=0`, `Z=0`.
3. While `S+Z^3<0`, increment `Z` by one.

The two selectable methods are:

- **`gmp-exact` (default):** directly compute `ceil(cuberoot(-S))` from GMP's
  exact integer root and perfect-cube flag; existing checkpoint method ID is
  **unchanged**.
- **`pottus-loop`:** execute the original signed initial-root and increment
  loop, with an exact GMP truncated-root seed. Its database method ID differs.

This second mode reproduces **Pottus's algorithmic steps and exact result**, not
any unknown floating-point error. The supplied snippet mentions `fast_float`
but does not define its type. Deliberately using an approximate seed would make
the original one-direction correction unable to repair an overshoot. The tool
avoids that scientifically incorrect behavior. This distinction must remain
explicit in any comparison with a separate compiled implementation.

Both modes must satisfy these **exact integer** inequalities for every row:

`K = X^3 + Y^3 + Z^3 >= 0` and `X^3 + Y^3 + (Z-1)^3 < 0`.

They imply `Z = ceil(real_cuberoot(-(X^3+Y^3)))` uniquely. Merely verifying
`K=X^3+Y^3+Z^3` does not establish the root-selection rule.

The GUI Scan menu includes an exact-GMP/Pottus-loop toggle, disabled during an
active scan. Batch interface: `sum3_scan_batch --root-method pottus-loop`.
The selected method is persisted in `scan_info.method` (schema remains 8).
Resume always restores the saved method and verifies every previously saved
record before appending. Existing databases with the prior exact-GMP method
identifier remain compatible; older nearest-root checkpoint IDs remain
unresumable. The read-only auditor recognizes both new method IDs.

## Confirmed defect in an existing verification tool

`tests/verify_scan_database.py` still asserted that `abs(Z)` was the **nearest
integer cube root**. Running it on the valid v8.13 reference database failed on
**row 1** with `AssertionError: (0, 'nearest Z')`. That is a test defect: Pottus
selects a ceiling root, not a nearest root. The earlier claim that this
auxiliary script verified current scans was unsound.

The repaired script now uses Python's arbitrary-precision integers to check
both minimal-Z inequalities, the exact ratio restriction, full scan-grid
enumeration/order, signed branches, KPM, checkpoint prefix counts, stored
binary64 approximation, method identifier and SQLite structural integrity. It
opens databases in read-only mode. On copies, it rejected **7/7 deliberate
mutations**, including wrong K, self-consistent wrong Z, missing/reordered
rows, wrong scan origin/method and corrupted XYRatio.

## Tests actually executed

| Check | Result |
|---|---|
| Linux CMake Release build | PASS |
| Linux Release CTest | 23/23 PASS |
| Linux CMake Debug build | PASS |
| Linux Debug CTest | 23/23 PASS |
| New root-method test with ASan/UBSan | PASS |
| 5,000 deterministic random signed 64-bit coordinate pairs | Both Z methods agree; minimal-Z inequalities PASS |
| Start (1,1), 1000x1000, each method | 205,508 rows per mode; identical complete SQL rows |
| Start (1000,1000), 1000x1000, each method | 564,124 rows per mode; identical complete SQL rows |
| Supplied quadrillion-scale start, 3x7, each method | 42 rows per mode; identical complete SQL rows |
| Independent Python audit of six newly generated databases | PASS all 6; 1,539,348 observations checked in total |
| Independent Python auditor deliberate mutations | 7/7 correctly rejected |
| New default vs previous v8.13.20, 1-to-1000 database | All 205,508 SQLite scientific records identical |
| Windows MSVC build of v8.13.21 | NOT RUN |
| Native Windows GUI toggle / OpenGL acceptance | NOT RUN |

`1,539,348` equals 2×(205,508+564,124+42). The independent auditor's dataset
count is over both mode outputs, **not** a single scan.

## What was preserved

Byte-for-byte identical to v8.13.20: `BUILD_WINDOWS.cmd`,
`SETUP_GMP_WINDOWS.ps1`, `src/viewer_win32_gl.cpp`, `src/data.cpp`,
`src/visual_analytics.hpp`, `src/scene_bounds.hpp` and `data/examine.db`.
The previous `generate` default uses the unchanged direct GMP root formula.

## Open verification limits

- No native Windows compile, checkbox interaction, or OpenGL rendering was
  performed for this revision. Linux compile and headless tests cannot certify
  these UI/GPU behaviors.
- The historical `fast_float` definition and exact floating-point environment
  were not provided; bit-for-bit replication of a potentially inaccurate
  original floating estimate is neither claimed nor performed.
- The disputed Windows-created SQLite file was not supplied for independent
  inspection. Counts depend on starting coordinates, not just step counts.
- The bundled historical `examine.db` is not a complete current-method
  1-to-1000 dataset; preserve it as historical input only.
- Complete test coverage cannot prove the software is free of all defects.
