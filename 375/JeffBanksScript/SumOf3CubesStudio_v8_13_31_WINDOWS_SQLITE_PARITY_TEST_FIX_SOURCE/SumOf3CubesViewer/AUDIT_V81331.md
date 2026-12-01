# v8.13.31 — Windows legacy parity SQLite cleanup

## Evidence in the supplied Windows run

The log for the **v8.13.30** source package shows compilation/linking of
`sumof3cubes.exe`, `sum3_scanner_ui.exe` and the other CMake targets succeeded.
Both earlier GMP/MSVC compilation errors have disappeared. CTest then executed
**28 tests: 27 passed, one failed**, specifically
`sum3_native_legacy_matches_unchanged_python`.

The failure was a Python `PermissionError: [WinError 32]` while
`tempfile.TemporaryDirectory` attempted to delete `reference.db`.
The Python database comparison ran and printed a conversion summary before
cleanup; its failure was **file-handle ownership**, not a proven mismatch of
the baseline's calculations. In `tests/verify_native_legacy_parity.py`,
`with sqlite3.connect(path) as conn:` controlled the transaction but did
not close the SQLite connection. The same mistake existed in the read-only
historical database comparison. Python local variables can keep those handles
alive until the function exits, which happens *after* TemporaryDirectory's
attempted deletion.

## Minimal repair and independent regression

- Wrap **both** Python SQLite connections in `contextlib.closing`. The
  temporary fixture also retains the inner connection context manager so
  its transaction commits before the handle closes.
- Add `tests/test_legacy_parity_sqlite_lifetime.py` to CTest. It supplies a
  tracked `sqlite3.Connection` class, deliberately keeps strong references
  to both connections (preventing CPython auto-destruction), and asserts that
  `.close()` was explicitly called. It checks both synthetic temporary-file
  and historical-database paths using the real compiled native converter.
- With the new test but **before the repair**, Linux CTest failed on the
  precise invariant: `legacy comparison retained open SQLite handles`.
  With the repair, both the native/Python parity test and lifetime test pass.
- The source Python `legacy/3dlatticeplot_3.py` was **not modified**.
  Neither the GMP scanner, either conversion function, the native renderer,
  nor the Windows build scripts were changed.

## Actual verification

- v8.13.30 initial baseline: Linux Release **28/28 passed**; this did **not**
  reveal the Windows-only file-lock problem.
- New Linux regression before repair: **FAILED** as designed.
- Targeted regression after repair: **PASSED**.
- v8.13.31 Linux GCC Release: **29/29 CTest passed**.
- v8.13.31 Linux GCC Debug: **29/29 CTest passed**.
- Linux Clang focused differential/connection/source test: **3/3 passed**.
- Linux ASan/UBSan focused differential/connection/source test: **3/3 passed**.
- Native Windows v8.13.31 CTest and OpenGL UI: **NOT RUN** in this environment.

## Windows acceptance requirement

Extract the new release to a clean folder and run `BUILD_WINDOWS.cmd`. The
script compiles and executes CTest. The expected CTest population is **29**
when the Python/NumPy parity tests are enabled. Then test both Scientific and
Legacy Original branches using F2, verify coordinates of selected points
against the source SQLite values, and run `VERIFY_WINDOWS.cmd`. Do not
claim Windows release qualification until these checks succeed.
