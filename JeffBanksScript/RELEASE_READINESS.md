# Release readiness — SumOf3Cubes Studio v8.13.30

**Status: Windows release NOT YET VERIFIED.** The latest supplied Windows
v8.13.29 build log ended in `BUILD FAILED`, with two compiler errors. Their
**source-level corrections** are in v8.13.30. A successful Linux build is
not enough to establish that MSVC or OpenGL now works.

## Known Windows blockers and source fixes

1. `C1083: gmpxx.h not found` in `sum3_cancellation_view_tests`: this
   standalone CMake target had a GMP library link without the GMP header
   search path. It now depends on `sum3_data` and inherits both.
2. `C2593: operator * ambiguous` in `exact_k_scale.hpp`: MSVC cannot choose
   a GMPXX overload for `mpz_class * size_t`. The known-small percentile
   weights are now converted explicitly to `unsigned long`.
3. Windows CI looked for a CPack archive named `8.12.0` despite building
   `8.13.x`. CI now discovers the package name from the archive produced.

## Validation already performed

- Linux GCC Release: **28/28 CTests passed**.
- Linux GCC Debug: **28/28 CTests passed**.
- Linux Clang Release: **28/28 CTests passed**.
- Targeted ASan/UBSan: **4/4 CTests passed**.
- Native C++ vs unchanged Python legacy conversion: **passed** in all three
  normal suites and in the targeted sanitizer run. The original Python file
  is unchanged; see `PYTHON_VS_SCIENTIFIC_EXPLAINED.md`.
- Scientific scanner mathematical source, scanner SQLite storage, database,
  and Win32 OpenGL renderer: **unchanged from v8.13.29**.

## Windows acceptance steps that are still REQUIRED

1. Extract the new source ZIP into a **new folder** without an old
   `build-win32` cache. Run `BUILD_WINDOWS.cmd`. Retain the complete output.
2. Confirm every project target builds without MSVC errors and `ctest
   --test-dir build-win32 -C Release --output-on-failure` succeeds.
3. Open `RUN_WINDOWS.cmd`. Test both **Conversion → Scientific** and
   **Conversion → Legacy Original** in the same native app (F2).
4. Confirm selecting points displays the correct X/Y/Z/K, both sign branches
   appear in their intended places, the K=0 plane is aligned, and
   sampled/full modes are clearly labelled. Compare the two modes on the
   same database and same point selection; avoid equating unlike previews.
5. Use `sum3_audit.exe` to audit the **actual disputed Windows-generated**
   SQLite file. Its provenance, X/Y start values, and observation counts
   cannot be established from a screenshot alone.
6. Package with `PACKAGE_WINDOWS.cmd` or CPack, extract the runtime ZIP
   on a separate clean Windows system, and test without a build tree.

## Scientific limits

The scanner verifies the Pottus signed ceiling-root rule over its declared
strict ratio domain; it does not prove all solutions to the general sum of
three cubes problem have been found. GPU pictures are approximations to
exact integers. The Legacy Original conversion intentionally retains the
baseline Python's rounding and sorting behaviour and is a comparison tool,
not a trusted mathematical auditor. No finite test suite proves there are
no remaining defects.

The earlier `AUDIT_V813*.md` files preserve historic technical findings.
For current build instructions, start with `START_HERE.md`.
