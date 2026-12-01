# v8.13.24 — Scientific source integrity: reject malformed observations

## Confirmed defects, reproduced before correction

The verified `loadDataset` implementation caught generic `std::runtime_error`
from source parsing and incremented `skippedRows` instead of refusing the
scientifically invalid database. The preview performed the same silent skip
even for a source record that was not selected for display. A separately
confirmed defect occurred when SQLite column `XYRatio` held nonnumeric TEXT:
`sqlite3_column_double` accepted it as zero. Finally, the `WHERE ... IS NOT NULL`
query excluded NULL values before the integrity checker could inspect them.
Those behaviours reduced or falsified an imported population without warning.

A new scanner-generated fixture with 4 valid observations was modified by
replacing the fourth Z with `INVALID`. **The new regression failed against
v8.13.23** because scientific loading silently accepted the incomplete view.
After correcting that path, a new injected NULL-record test also **failed
before correction**, demonstrating SQLite query filtering of a malformed row.
The regression also covers a nonnumeric XYRatio value, unsampled preview
records, and continued parser-only compatibility.

## Minimal implementation correction

- Default verified loading now propagates a `scientific integrity failure`
  for malformed decimal text and nonnumeric legacy ratio metadata, with an
  actual SQLite `rowid` in the diagnostic for numeric parsing errors.
- Verified SQL queries no longer prefilter NULL scientific numeric fields.
  The historical WHERE/skip policy remains only with the explicit
  `Settings::verifyCubicIdentity=false` test/compatibility path.
- A new CTest `sum3_scientific_rejects_malformed_source` guards all three
  cases in complete data and in a branch-stratified preview.
- All source files for the scanner, GMP root selection, SQLite scan storage,
  OpenGL viewer, dependency installation, and the bundled reference DB remain
  byte-for-byte identical to v8.13.23.

## Executed validation

- Baseline source (v8.13.23) built and its existing CTest suite passed: **25/25**.
- New malformed-Z regression: **failed before correction**, passed afterward.
- New NULL-record regression: **failed before correction**, passed afterward.
- Final clean Linux Release CTest: **26/26 passed**.
- Targeted Debug CTest: **4/4 passed** (complete Debug CTest was stopped by
  the execution-time limit while a slower unrelated preview test was running;
  do not treat that full run as passed).
- Targeted AddressSanitizer/UndefinedBehaviorSanitizer CTest: **4/4 passed**.
- Independent full source-database audit (previous exact (1,1) 1000x1000
  reference): **205,508/205,508 rows inspected**; no malformed rows, no
  incorrect cubic identities, no Z-selection, KPM, ratio or scan-sequence
  mismatches. This verifies that reference only, not all possible inputs.
- Native Windows MSVC/OpenGL execution of this version: **NOT TESTED**.

## Limits and release gate

This release increases viewer input integrity; it cannot certify the entire
application defect-free. A full-view `maxPoints` limit is still a limit, and a
valid cubic identity alone does not certify the original scan provenance or
complete search domain. Native Windows build, GUI/viewport, branch-plane
alignment, and a full audit of the disputed Windows database remain pending.
