# v8.13.27 — Scientific provenance fail-closed regression

## Confirmed defect in the previous release

`src/data.cpp::hasCurrentScanProvenance()` attempted
`SELECT schema_version, method FROM scan_info`. If this statement could not be
prepared, it returned `false` and treated the database as historical. A genuine
v8 scan whose `scan_info` table had lost its `method` column therefore skipped
the v8-only checks for Pottus's minimum-nonnegative-K Z selection, strict ratio
and KPM, although cubic-identity and sign checks still ran.

Reproduction used the real scanner to generate four rows at `(11,9)`, then
replaced `scan_info` with a table containing **schema_version=8 only**. On the
last row, `Z` was changed to 8 and `K` to 181. The altered row still satisfied
`X³+Y³+Z³=K` and its sign triple, but NOT the mandated least-Z predicate. The
new regression **failed on unmodified v8.13.26** because the viewer accepted
all four rows as a purported historical import.

## Narrow fix

When the main provenance query fails, the loader checks whether `scan_info`
actually exists. If absent, historical-import behaviour is preserved. If it
exists, it reads `schema_version` independently. An explicit **older schema**
remains a permitted historical source. An incomplete schema-v8 table now
produces a `scientific integrity failure` diagnostic; unreadable provenance
also fails closed rather than silently weakening validation. This is NOT a
claim that arbitrary malicious database metadata are cryptographically
trusted. The full read-only `sum3_audit` remains the authoritative source
check for scan chronology and completeness.

No source observations, scanner formulas, GMP root methods, SQLite data,
OpenGL code, Windows dependency scripts, or test fixtures were changed.
Only the scientific loader and a corresponding regression test changed,
plus version metadata/current documentation.

## Verification actually performed on Linux

- Before fix: new scanner-provenance CTest **FAILED** on v8.13.26 as expected.
- After fix: targeted scanner-provenance CTest **PASSED**.
- New regression also tests a non-displayed invalid preview row, a schema-v7
  historical `scan_info`, and a database without `scan_info`.
- Release build and full CTest: **27/27 PASS**.
- Targeted AddressSanitizer + UBSan CTest: **1/1 PASS**.
- Existing 205,508-observation, `(startX,startY)=(1,1)` database: independent
  full read-only `sum3_audit` ran on all 205,508 rows; zero wrong cubic
  identities, wrong current Z choices, ratio violations, or sequence errors.
- Before/after CLI scientific summaries for full true-K, full branch-separated,
  and global-scale 1-in-10 preview + low-K anchors: byte-for-byte identical.
- Source archive content hashes were refreshed and checked after extraction.

## Outstanding, not claimed as passed

Native Windows/MSVC compilation and OpenGL visual alignment of this release
have not been run here. The historical Windows-built executable passed its
earlier tests, but that is not a v8.13.27 validation. User-provided Windows
database and a clean-machine packaging exercise are still required before
claiming Windows release readiness. No finite suite proves defect freedom.
