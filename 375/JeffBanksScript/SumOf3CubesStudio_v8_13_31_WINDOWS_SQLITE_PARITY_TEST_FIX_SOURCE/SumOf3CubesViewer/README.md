# SumOf3Cubes Studio v8.13.31

**Current release:** Scientific GMP method (default) and immutable Legacy Original
Python conversion are two user-selectable branches of the **same native viewer**
(**Conversion** menu or **F2**). The original Python source remains unchanged.
Use the Scientific branch for mathematical interpretation; the Legacy Original
branch intentionally demonstrates the original floating-point/SQL limitations.
See `START_HERE.md` and `LEGACY_ORIGINAL.md` for exact scope and verification.

## GMP scientific scanner and Windows viewer

A C++20 scientific tool for scanning and exploring signed integer observations
of `X³ + Y³ + Z³ = K`. Its scanner uses mandatory GMP/GMPXX; the Windows GUI
uses native Win32/WGL/OpenGL and SQLite. The full source is supplied here.

**Start with `START_HERE.md`.** It covers the current build, scanner formula,
exact ratio gate, the distinction between true K and artificial branch
separation, known scan counts, and database integrity checks.

On Windows, run `BUILD_WINDOWS.cmd` then `RUN_WINDOWS.cmd`. The original CMake →
MSBuild → CTest build flow and project-local GMP bootstrap are preserved. No
vcpkg, virtual-drive mapping or project-managed AppData installation is used.
Existing compatible GMP/GMPXX libraries are reused before any download.

On Linux, use CMake to compile the headless scanner, audit and analysis tools;
`ctest` exercises source mathematics and numerical display transformations.
`AUDIT_V81321.md` records which tests were actually run and which Windows
OpenGL behavior remains unverified.

## Scientific rules

Use Scan → Z method to choose **exact GMP ceiling** (default) or **Legacy Original** (Pottus's
C++ truncation/increment loop with exact GMP root seed); results are
mathematically identical. Batch syntax: `--root-method legacy-original` (`pottus-loop` is a compatibility alias). The
optional independent Python database validator now checks the actual ceiling
rule rather than incorrectly applying the older nearest-root convention.

The supplied `CalculateZTest()` method selects the **least integer Z** with
`X³+Y³+Z³ >= 0`, not a nearest-root approximation. The strict ratio domain is
`|Y| < |X|` and `|X|³ < 2|Y|³`. The two sign branches are calculated
independently. Integer coordinates and K are exact; GPU positions and colours
are visualization approximations. The retained `XYRatio REAL` column is
**not** an exact rational value at high magnitudes.

The viewer defaults to a clearly labelled *branch-separated diagram* using
`sign(X)*|K|`, which is not true signed K. In *true K* mode, both current-method
branches have nonnegative K. Preview is intentionally biased and must not be
used to infer complete source populations or global number-theoretic claims.

## Files

- `PYTHON_VS_SCIENTIFIC_EXPLAINED.md` — direct explanation to Pottus of both in-app conversion modes, limitations, fixes and release status.
- `LEGACY_ORIGINAL.md` — C++ scanner method versus original Python viewer; reference-byte checksum.
- `RUN_LEGACY_ORIGINAL_PYTHON.cmd` — optional launch of the original Python viewer (not a scanner).

- `POTTUS_Z_METHOD.md` — authoritative cube-root-selection method.
- `SCIENCE_METHODS.md` — scientific definitions, independent audit and caveats.
- `AUDIT_V81316.md` — current corrections, verification and remaining limits.
- `data/examine.db` — historical example, not a current-method complete scan.
- `sum3_audit` / `sum3_audit.exe` — read-only, full-record verification tool.
- `BUILD_WINDOWS.cmd`, `CLEAN_WINDOWS.cmd` — project-local Windows build and cleanup.

The existing `USER_MANUAL.pdf` includes earlier math descriptions; defer to
`POTTUS_Z_METHOD.md` and `START_HERE.md` for current numerical definitions.


**Note for Pottus:** Read `PYTHON_VS_SCIENTIFIC_EXPLAINED.md` in the project
root. It directly explains the unmodified Python baseline, the two in-app
conversion modes, the scientific changes, our own mistakes, and the reported
Windows build/test history. The v8.13.30 Windows/MSVC compiler errors are
resolved in the supplied Windows build log, but one Python/SQLite parity test
failed because the **test harness** kept its temporary database open. That
lifetime error is corrected and regression-tested in v8.13.31; its rerun on
Windows is still required.
