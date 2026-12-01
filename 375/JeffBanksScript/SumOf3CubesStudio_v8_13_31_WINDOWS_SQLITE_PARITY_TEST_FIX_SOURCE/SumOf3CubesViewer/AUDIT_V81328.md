# v8.13.28 — Scanner provenance fail-closed audit

## Reproduced defect, before the fix

The v8.13.27 loader prepared `SELECT schema_version, method FROM scan_info`.
When the table existed but contained no rows, `sqlite3_step` returned
`SQLITE_DONE` and the function returned `false`. That treated a damaged current
scan as an import, disabling checks for Pottus-minimal Z, strict ratio and KPM.
The test generated a real four-observation v8 GMP scan, emptied `scan_info`,
and changed the final observation to a **valid cubic identity but nonminimal Z**
(`X=-11, Y=10, Z=8, K=181`). The new regression **failed on the unchanged
v8.13.27 loader**, proving the bypass.

## Changes

The loader now enforces provenance shape when the table exists:

- Exactly one row with an integer schema version.
- Versions 1–7 are explicitly supported historical sources; version 8 is
  checked against supported exact scanner methods.
- Empty tables, NULL/TEXT schema values, version 0, future version 9, and
  multiple rows are rejected with a scientific-integrity diagnostic.
- An entirely absent `scan_info` table remains an import, with its existing
  cubic-identity and sign checks. This is compatibility, not verified origin.

Only `src/data.cpp` and `tests/test_native_scan_view_integrity.cpp` were
modified as compiled source. The change does **not** affect actual scan output,
GMP computation, sign branches, SQLite schema, dataset, OpenGL or Windows build.
The metadata-based distinction is not an authenticity guarantee: malicious
modification can forge an old schema. Complete audit of scan chronology
requires `sum3_audit` and a trusted source database.

## Verification performed on Linux

- New targeted CTest before fix: **FAILED**, erroneous nonminimal-Z row accepted.
- Same targeted CTest after fix: **PASSED**.
- Full clean Release build and CTest: **27/27 passed**.
- Targeted ASan/UBSan CTest: **1/1 passed**.
- `sum3_audit` on the supplied current-method `(1,1)` reference database:
  **205,508/205,508 observations**, zero cube identity, ratio, root, KPM,
  sequence or metadata mismatches.
- Independent Python exact-integer audit of the same database:
  **205,508 observations**, zero issues; 102,754 per branch; 1,751 with K<1000.
- Analysis JSON compared byte-for-byte to v8.13.27 for true-K, branch-separated
  and global-scaling preview (stride 10, low-K anchors 64): **identical**.

## Release gate not passed

No native Windows/MSVC compilation or Windows OpenGL GUI test of this revision
was performed. A passed finite test suite is not a proof of defect freedom.
The specific disputed Windows database has still not been provided for audit.
