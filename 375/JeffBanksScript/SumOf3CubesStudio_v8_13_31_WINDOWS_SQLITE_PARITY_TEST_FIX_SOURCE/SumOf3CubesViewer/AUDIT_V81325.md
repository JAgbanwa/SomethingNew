# v8.13.25 — Verification of current-method scanner records at view time

## Confirmed scientific integrity defect

v8.13.24 verified each plotted observation's stored cubic identity and
three signs. However, it accepted altered **current v8 scanner** records with
Z changed and K recalculated to remain mathematically self-consistent. For
example, a valid scanner observation `(-11,10,7,K=12)` changed to
`(-11,10,8,K=181)` was accepted as a true scanner output. Both records satisfy
`X^3 + Y^3 + Z^3 = K`, but only Z=7 is the least integer giving K >= 0.
This is a real provenance/method integrity gap, not a failure of the scanner
or of GMP itself.

A new regression initially failed against v8.13.24 with
`Self-described scanner database accepted a mathematically invalid generated
observation`. It now passes.

## Narrow correction

For databases declaring supported `scan_info.schema_version=8` and either
supported exact GMP or `Legacy Original` method identifier, verified loading
now checks **every inspected row** using GMP:

- `K = X^3 + Y^3 + Z^3 >= 0`;
- `X^3 + Y^3 + (Z-1)^3 < 0` (Z is minimal);
- `|X| > |Y|` and `|X|^3 < 2|Y|^3` (strict ratio gate);
- full sign triple is `+--` or `-++`;
- stored `KPM = X + Y`;
- stored `XYRatio` matches the scanner's IEEE-754 approximation (scientific
  plots continue to use exact GMP fractions, not this legacy REAL field).

For v8-provenance datasets, the viewer rejects a malformed record with a
scientific integrity diagnostic. This includes **unsampled records** in
branch-stratified previews. Unsupported v8 method identifiers are rejected.
Legacy databases without recognized v8 scanner provenance keep their earlier
cubic-identity and sign-triple checks; arbitrary historical Z methods are
not falsely labelled as current Pottus scans. Full provenance/completeness
and checkpoint sequence still require the independent `sum3_audit` program.

The Windows SQLite adapter previously omitted the `SQLITE_INTEGER` constant
that v8.13.24's numeric-type checks use, which would break native Windows
compilation. The adapter now exposes the standard constant and the v8
metadata reader uses the already-supported `sqlite3_column_int64` API.
This is a **compile-time source correction**; no Windows compilation is
claimed until tested with MSVC.

## Executed validation

- Baseline regression (v8.13.24 with only new test added): **failed**, reproducing
  acceptance of altered but self-consistent scanner Z/K.
- Corrected Linux Release: **27/27 CTest passed**.
- Debug targeted scientific integrity: **3/3 CTest passed**.
- ASan/UBSan targeted scientific integrity: **2/2 CTest passed**.
- Newly generated (1,1) x 1000x1000 scan: **205,508** records; full scientific
  view accepted 205,508/205,508; 1/11 preview + 20 rare-anchor capacity
  accepted 18,720 sampled/anchor records against 205,508 reference rows;
  near-K <1000 count remained 1,751 in the full view.
- Exact `sum3_audit` on the generated database: **205,508 rows checked**;
  0 identity, Z-selection, ratio, KPM, stored-ratio, and scan-sequence errors.
- High-magnitude (9007199254740993,9007199254740992) 1x1 datasets:
  both Exact GMP and Legacy Original produced two rows accepted by the new
  scientific loading validation.
- No native Windows MSVC build or OpenGL visual test was run in this round.

## Preservation and remaining gates

The scanner mathematical source, SQLite scanner storage, original Windows
build launcher/dependency installer, OpenGL renderer, example SQLite data,
and the verbatim Legacy Original Python reference were **not changed**.
Only `src/data.cpp`, the Win32 SQLite adapter, CMake test/version metadata,
and this current documentation/regression were revised.

This additional viewer-side validation does not establish the **completeness**
of an imported database or its asserted scan origin. A maliciously forged
`scan_info` header can still evade provenance guarantees; the database must
be audited from first principles for publication. Also still open: native
Windows compilation, real OpenGL display validation of branch placement and
cancellation plane, and examination of the disputed Windows database.
