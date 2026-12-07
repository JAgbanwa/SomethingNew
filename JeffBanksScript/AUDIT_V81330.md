# v8.13.30 — Source fixes for reported Windows compile errors

## Baseline and reported failures

Baseline archive: `SumOf3CubesStudio_v8_13_29_DUAL_INAPP_CONVERSION_SOURCE.zip`
from the user's Library. The **provided actual Windows/MSVC build log** for
`v8.13.29_WITH_PYTHON_COMPARISON_REPORT` ended in `BUILD FAILED`. Its first
material failures are:

1. `src/exact_k_scale.hpp(9,10): C1083: gmpxx.h: No such file or directory`
   when compiling `tests/test_cancellation_view.cpp` in target
   `sum3_cancellation_view_tests`. The test previously linked GMP libraries
   directly but did **not** inherit their header search directory.
2. `src/exact_k_scale.hpp(64,21)` and `(64,49): C2593: operator * ambiguous`
   in `src/data.cpp`. The candidates in the log are GMPXX scalar overloads,
   and the operands are `const mpz_class, size_t`. Under 64-bit MSVC,
   `size_t` is `unsigned __int64`, not guaranteed to match GMPXX's
   `unsigned long` overload. This is an overload-resolution failure, not a
   report of an incorrect mathematical result.

No other compiler errors appeared in the provided log *after* these;
additional errors may appear once this build advances further.

## Targeted changes

- `CMakeLists.txt`: cancellation test inherits `sum3_data` PUBLIC GMP paths
  and link libraries. `project` version updated to 8.13.30; Windows and Linux
  installed packages include the comparison note.
- `src/exact_k_scale.hpp`: define `lowWeight` and `highWeight` by safe
  `static_cast<unsigned long>` from values proved to be at most 100; use those
  typed weights in the GMPXX exact integer interpolation. No K or root value
  is rounded. Source remains header-only and identical on valid values.
- `.github/workflows/build.yml`: remove obsolete hard-coded 8.12.0 CPack ZIP
  filename and use the single archive produced for the current version.
- `PYTHON_VS_SCIENTIFIC_EXPLAINED.md`: rewritten directly for Pottus,
  distinguishing mathematical and visual differences, known errors, our
  mistakes, and limits in simple language.

## What actually passed and what did not

- Linux Release CMake build: PASS; CTest **28/28 PASS**.
- Linux Debug CMake build: PASS; CTest **28/28 PASS**.
- Linux Clang Release CMake build: PASS; CTest **28/28 PASS**.
- Targeted AddressSanitizer/UndefinedBehaviorSanitizer: **4/4 PASS**
  (cancellation highlighting, exact p99, scientific-view integrity,
  unchanged-Python legacy conversion comparison).
- Linux `cmake --install` output contains the root comparison report.
- Native C++/actual unchanged Python conversion differential test: PASS
  in both suites (uses NumPy and a compiled native adapter).
- Original Python SHA-256: **201a243dae1459bb8d70222787eed2bec2e1b67f05df08b63ba7dc6e129abfd9**, unchanged.
- No changes to scanner root selection, GMP scan generation, SQLite scanner
  storage, `data/examine.db`, legacy Python bytes, or Win32 graphics code.
- **Native Windows/MSVC compilation: NOT RUN for this corrected release.**
  The v8.13.29 failure is evidence these changes were needed; Linux success
  is **not** evidence MSVC accepts the corrections. Windows build and GUI
  testing, including F2 switching, still need to be completed.

## Practical next action on Windows

Extract the NEW archive into a fresh folder and run `BUILD_WINDOWS.cmd`.
Do not use an old cached `build-win32` from the failing package. If the
script succeeds, run `ctest --test-dir build-win32 -C Release
--output-on-failure`, and check the `F2` scientific/legacy switch using the
same database. If a build fails, save the **complete first compiler error**.

This is a compile-portability correction and documentation update, **not a
claim of a defect-free scientific or Windows release**.
