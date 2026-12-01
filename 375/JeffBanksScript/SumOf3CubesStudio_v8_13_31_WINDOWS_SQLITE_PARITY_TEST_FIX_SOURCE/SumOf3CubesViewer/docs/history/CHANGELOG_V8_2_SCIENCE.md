# v8.2 — Research integrity and verification

This is a focused scientific-integrity release built **on top of v8.1**, with the professional minimal viewport unchanged.

- Added an exact 256-bit **read-only dataset auditor** with bounded-memory streaming and an internally consistent SQLite read transaction. Optional KPM column is handled for legacy datasets.
- Checks exact cubic identities, the current strict ratio gate, stored XYRatio and X+Y/KPM, the current nearest-integer-root method and SQLite quick_check. Method differences are classified separately from arithmetic errors.
- Added `File / Data > Verify dataset...` to the native startup interface, with an asynchronous background process and automatic opening of a new `.txt` report plus a machine-readable `.json` companion. Neither operation edits the dataset.
- Added `sum3_audit` headless executable, `AUDIT_WINDOWS.cmd` and `SCIENCE_METHODS.md`.
- Audits resumable v8 `scan_info` provenance: X/Y origins, dimensions, declared numerical method, row/check counters and scan-completion status must agree. Corrupt checkpoint metadata is flagged independently of source-record arithmetic.
- Added a versioned, independently reproducible **logical row SHA-256 fingerprint** to both report formats, with an exact standalone SHA implementation and known-answer tests.
- Added a read-only Python arbitrary-precision oracle for the bundled real database; it validates all observations and the cross-language digest, independent of the C++ arithmetic implementation.
- Included the example full audit and its JSON report. The 205,160-row original dataset has 0 cubic-identity errors, 64 rows outside the *new* strict ratio domain, and 102,548 rows with Z values different from the *new* nearest-root convention. These are accurately scoped method differences, **not** claims of historical corruption.
- Appended an audit / methodological-interpretation supplement to the root PDF manual. All existing visualizations, scanner controls, fly mode and Economy defaults remain unchanged.

**Compatibility:** No changes to source database or data.cpp, scan numerical core, fly camera, scientific analytics or OpenGL renderer. No new runtime dependencies on Windows. No edits to existing user-created scans.

**Verification:** Linux C++ build and 9 CTest tests passed; independent all-record Python oracle passed; Windows/MSVC compilation, native GUI menu launch and GPU rendering not executed in this environment.
