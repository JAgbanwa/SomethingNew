# v8.13.22 — Legacy Original mode naming and exact Python source provenance

## Request interpretation / source evidence

The uploaded `3dlatticeplot_3(1).py` is a **visualization program**, not a
scanner. It queries `SELECT XYRatio, K, X, Y, Z FROM scannedrange`, builds
plot positions/colors and starts a Qt 3D viewport. It contains no `CalculateZTest`,
no signed cube-root operation and no generation of X/Y candidate pairs.
Therefore it cannot define the scanner's original Z algorithm.

The independently supplied **C++** `CalculateZTest(x,y)` (earlier in the
conversation) is the relevant reference for Z. The separate `fast_float`
typedef and build options are unknown. The optional legacy scanner root mode
reproduces the C++ sign/truncation/increment algorithm using an exact GMP
integer seed rather than potentially inaccurate `fast_float` input.

The original Python *viewer* is bundled byte-for-byte under
`legacy/3dlatticeplot_3.py` with SHA-256
`201a243dae1459bb8d70222787eed2bec2e1b67f05df08b63ba7dc6e129abfd9`.
No Python execution path was replaced, reformatted or rounded differently.
`RUN_LEGACY_ORIGINAL_PYTHON.cmd` launches it against the bundled historical
`data/examine.db`, if Python/NumPy/PyQt5/pyqtgraph exist already.

## Changes

- Scanner GUI display label is **Legacy Original** (rather than Pottus
  original loop); scan selection remains a toggle against exact GMP.
- CLI canonical spelling `--root-method legacy-original` with old
  `--root-method pottus-loop` accepted as alias.
- Source scanner numeric core, historical SQLite checkpoint method strings,
  storage and resume behavior are unchanged; old datasets keep working.
- Included unchanged Python reference viewer, an optional Windows launcher,
  a read-only source integrity test and documentation. Portable Windows
  packaging includes the launcher and original script.
- Corrected CMake package VERSION metadata to 8.13.22 (was stale 8.13.20).

## Tests performed in this environment (Linux, not Windows)

- CMake Release configuration and build: **passed**.
- CTest: **24/24 passed**, including the new byte-level legacy reference
  integrity and command spelling test.
- `tools/verify_release_manifest.py`: **passed** after archive manifest update.
- A 4x5 scan in each of `legacy-original`, the older `pottus-loop` alias,
  and `gmp-exact`: each emitted **8 observations**, all X/Y/Z/K/KPM/XYRatio
  rows were **identical**. Stored legacy method identifiers match between
  new and previous spellings; GMP default has its separate prior identifier.
- SHA-256 byte comparison: `src/scanner_core.cpp`, `src/scanner_core.hpp`,
  scanner storage, `src/data.cpp`, OpenGL renderer, dataset auditor, Windows
  build launcher, Windows dependency setup and `data/examine.db`: unchanged
  from v8.13.21.
- Python reference: SHA-256 byte-identical to user upload.

## Remaining limits

- Native Windows GUI and OpenGL testing were not available on this machine.
- The uploaded Python viewer was **not executed** because PyQt5 and pyqtgraph
  are not installed here. Its source was inspected, parsed and hashed.
- Any numerical drift caused by the original C++ `fast_float` estimate cannot
  be reconstructed from the supplied Python viewer. The GMP scientific modes
  deliberately maintain exact Z and K values, and existing checkpoint IDs.
- The original Python viewer has known floating-point precision limitations
  around large X/Y values and SQL `ABS(X)` ordering. Those defects are retained
  ONLY in this optional original viewer; scientific results use the modern
  exact GMP implementation.
