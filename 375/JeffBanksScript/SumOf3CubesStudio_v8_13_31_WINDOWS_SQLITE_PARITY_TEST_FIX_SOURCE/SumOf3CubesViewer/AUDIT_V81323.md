# v8.13.23 — scientific signed-Y ordering correction

## Verified defect

`loadDataset()` ordered stored SQLite `Y` as `TEXT` (`Y ASC`) after ordering
`|X|`. SQLite lexical ordering treats `'10' < '9'`, although numerically
`10 > 9`. This affected the point population when `maxPoints` was smaller
than the full dataset, and could distort source order and downstream
index-based inspection. It did **not** alter generated (X,Y,Z,K) records.

**Reproducer:** Production scanner with `startX=11, startY=9, xSteps=1,
ySteps=2` produces four mathematically admissible branch observations.
The old full-view order was `-10,-9,10,9`. With a 3-point limit, it
incorrectly selected positive Y=10 instead of Y=9. The new exact signed order
is `-10,-9,9,10`, and a 3-point limit selects `-10,-9,9`.

The new `sum3_exact_signed_y_numeric_order` test **failed before** the
correction and **passed afterward**. The implementation uses supported basic
SQLite `SUBSTR`, `LENGTH` and `CASE` sorting for canonical scanner decimal
strings, plus an exact decimal signed comparator for preview ordering. No
floating-point conversion or new database schema is involved.

## Scientific scope and preservation

- Scanner iteration, GMP Z selection, K identity, ratio test, scan storage,
  and resume checkpoints: **unchanged**.
- Legacy Original Python visualization and its historical text ordering:
  **unchanged**.
- SQLite `scannedrange` contents: **unchanged**.
- `sum3_data_tests` and `sum3_supplied_database_parity` were adjusted to
  verify mathematical tuples and numeric ordering rather than obsolete
  in-slice TEXT-sort indices. Reference values and projection coordinates
  still match.
- Windows build scripts and GMP dependency management: **unchanged**.

## Verification

- Linux Release build and CTest: **25 of 25 passed** after correction.
- Historical `data/examine.db` (205,160 rows): count, exact sample tuples,
  K scale, strict near-K count, and GPU-coordinate regression: **passed**.
- New generated 4-record dataset: all numeric Y and 3-of-4 budget assertions
  **passed**; preview signed-Y ordering **passed**.
- Scanner/SQLite full censuses for arbitrary new starting coordinates:
  **not rerun in this release**; scanner files are byte-identical to v8.13.22.
- Native Windows MSVC/OpenGL: **not tested**.

## Remaining limitations

This is a targeted view selection/order correction, not certification that
all imported databases follow the current Pottus root method. The read-only
mathematical auditor remains necessary to establish scanner provenance and
completeness. GPU arithmetic is approximate even when coordinates derive
from exact GMP ratios.
