# Source provenance — SumOf3Cubes Studio v8

**Immediate base:** the supplied `SumOf3CubesStudio_v7_RESEARCH_ATLAS_WIN32.zip`. The compiled Windows v7 platform and scientific views were retained; v8 extends them without replacing the renderer or introducing external development packages.

**Original scientific origin:** the supplied `3dlatticeplot_3(1).py` performed the per-|X| XYRatio normalization, mirrored-K mapping and Python colour logic. The native Win32/WGL viewer uses compact rendering techniques adapted from the user's supplied RenAndreas project but has no runtime dependency on ColAndreas/RenAndreas.

**Preserved source bytes:** source and DB identity checks against the v7 ZIP include `src/data.cpp`, `src/data.hpp`, `src/research_views.hpp`, `src/visual_analytics.hpp`, `src/fly_navigation.hpp`, `src/sqlite_windows.hpp`, and `data/examine.db`. See `SOURCE_MANIFEST.json` for exact SHA-256 hashes. The original 205,160-record included dataset is not altered.

**Scanner evolution:** `src/scanner_core.cpp` and `.hpp` changed only to permit starting the *same* generation loop at a previously committed X row. Arithmetic operations, nearest-integer cube root, exact signed ratio restriction and sign branches were not revised. `scanner_storage.cpp` uses SQLite transactions to commit completed X rows and checkpoints atomically; database schema v8 adds `scan_info`. Pre-v8 data remain readable but cannot be resumed. The original database and saved scans are never mutated by visualization or report export.

**Numerical caution:** the historic source declared `CalculateZTest` and `CalculateZTest_GMP`, but did not supply their definitions. The application's precise nearest-integer cube-root method is independently specified, not authenticated as historically identical. Visual minima are over observed loaded points, not a mathematical proof of global completeness. v8 defaults to low-memory sampled presentation where specified and labels the stride explicitly.

The release manifest excludes mutable build products and includes a standalone hash checker. The latest `VALIDATION.md` describes checks run and evidence that remains unverified.

## v8.2 read-only scientific audit (new, not a solver edit)

This extension adds `src/dataset_audit.cpp`, `src/dataset_audit.hpp`, `src/sha256.hpp`, `src/audit_batch.cpp` and the scanner UI menu action. The exact scanner core and original scientific dataset remain byte-identical. Separate legacy data interpretations (original rounded 1.26 interval / historic Z convention versus current exact strict ratio / nearest-root convention) are explicitly classified in the audit instead of rewriting the source. `examples/EXAMINE_AUDIT.json` is the complete v8.2 read-only audit of the bundled example. `tools/verify_audit_oracle.py` independently validates the counts and logical digest with Python arbitrary-precision integers. These do not certify exhaustive discovery or physical validity of visual patterns.

## v8.3 scoped changes

Based on the original v8.2 release archive (SHA-256 in `SOURCE_MANIFEST.json`), this maintenance revision changes the scanner's overflow/method guards, read-only v8 provenance auditing and targeted tests. Normal signed-64-bit scan output, the pre-existing database, 3D mapping, camera and renderer are unchanged. Previous release histories were relocated, without content edits, to `docs/history/`. The exact file-level hashes are regenerated for this revision.

## v8.4 scoped changes

Base: immutable `SumOf3CubesStudio_v8_3_SCIENCE_INTEGRITY_WIN32.zip`. Exact scanner arithmetic (`scanner_core.cpp`), the original `data/examine.db`, shader/camera/viewer implementation, and all pre-existing scientific visualization algorithms are preserved. `scanner_storage.cpp` adds full prefix regeneration before restart; `data.cpp` changes **sample selection only**, not the underlying plotted transform. The Windows SQLite system-library dispatch table was extended for type checks and writer timeout. A dedicated two-branch preview test and stronger restart corruption fixtures were added. The root PDF manual's preview description was corrected without changing its mathematical explanations. Source hashes and validation results are recorded in the release manifest.

## v8.5 scoped changes

Base: `SumOf3CubesStudio_v8_4_SCIENCE_INTEGRITY_WIN32.zip`. The scanner core, signed-branch generation, source dataset, camera, shaders and graphical menu implementation are preserved. The visual data loader now uses complete-source streaming statistics for display samples; full views retain the original query/transform. One dataset summary field (`referenceRows`) and explicit non-exhaustiveness descriptions are added. The Python original's formulas are unchanged. The new tail-selection implementation is independently compared with NumPy on the two-million-record scan and tested point-by-point against the full rendering on generated fixtures.

## v8.6 focused full-source statistics

Based on immutable `SumOf3CubesStudio_v8_5_FULL_REFERENCE_PREVIEW_WIN32.zip`, this revision introduces `complete_slice_stats` and its CLI/test, plus a Scan Laboratory menu entry and documentation. The original source scanner, supplied database, numerical plot mappings and Win32 OpenGL renderer are unchanged. The census deliberately reports observed stored-data minima without claiming method equivalence or exhaustive mathematical solution coverage. See `CHANGELOG.md` and `VALIDATION.md` for specifics.

## v8.7 output publication hardening

Base: v8.6 complete-source census. This revision protects published research artifacts and saved snapshots against partial writes and replacement races. It does not change scanned/observed numerical values or the visualization. New `staged_output.hpp` uses same-directory temporary outputs and an OS-level no-replace publication step (Windows `MoveFileW`, POSIX `link`). The last source database, scientific calculation and viewer mapping remain separately hash-auditable in `SOURCE_MANIFEST.json`. The native MSVC/GPU environment is not available in this workspace; a Windows headless acceptance runner is provided but not claimed executed.

## v8.9 packaging and acceptance

Immediate base: the original supplied `SumOf3CubesStudio_v8_8_RARE_K_PREVIEW_WIN32.zip`.
C++ scientific calculation/scanning, dataset loading, Win32 scanner UI, Win32 OpenGL renderer,
original database, original report data and the root PDF manual remain byte-for-byte identical to
that archive. This revision changes only CMake packaging/MSVC CRT settings, Windows shell/CI
release plumbing and current developer/user documentation. The `SOURCE_MANIFEST.json` includes
an original-source SHA-256 provenance binding. Native Windows MSVC/GPU GUI execution has **not**
been performed here; the portable package generated on a developer's Windows machine is a
release candidate pending the separately recorded acceptance gate.
