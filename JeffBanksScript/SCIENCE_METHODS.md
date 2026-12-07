# Scientific methods, data verification and interpretation

This file documents how to distinguish verified source arithmetic from display transforms and statistical summaries. The bundled `USER_MANUAL.pdf` predates the newly supplied `CalculateZTest` body;
for scanner mathematics, `POTTUS_Z_METHOD.md` is authoritative until the
manual is updated.

## What is verified

Every stored observation represents signed integers `(X,Y,Z,K)` intended to satisfy

`X^3 + Y^3 + Z^3 = K`.

For Studio's **current scanner**, admissible input X/Y pairs satisfy `-cbrt(2) < X/Y < -1` (strict) in **both** sign branches. The exact GMP-integer ratio gate is `tx > ty > 0` and `tx^3 < 2*ty^3`, not the old 1.26 approximation. The two branches use exactly `ty=abs(y)+j` and call the provided `CalculateZTest` independently for `(tx,-ty)` and `(-tx,ty)`. The code takes a truncated magnitude cube root, negates it if the signed X/Y cube sum is positive, then increments Z until `K=X³+Y³+Z³>=0`. The v8.13 scanner implements the same rule with GMP exact integer roots: `Z=ceil(real_cuberoot(-(X³+Y³)))`. This is **not** nearest-integer rounding and the branches are **not** symmetric in Z/K. See `POTTUS_Z_METHOD.md`.

The new read-only **dataset audit** checks, per stored observation:

1. SQLite structural `PRAGMA quick_check` and availability of expected `scannedrange` columns;
2. exact 256-bit `X^3 + Y^3 + Z^3 == K`;
3. exact strict current X/Y ratio gate;
4. agreement between stored floating XYRatio and X/Y within a small binary64 comparison tolerance;
5. stored `KPM == X+Y` when the optional legacy field is present;
6. whether stored Z equals the **current Pottus CalculateZTest ceiling-root** convention, while retaining the older nearest-root counter as a **legacy diagnostic only**;
7. for current resumable GMP-symmetric scan databases (direct exact root or
   original-loop root), the declared origin X/Y, dimensions, exact method identifier, persisted branch counters, completion status and SQLite row count must form a mutually consistent checkpoint. Earlier v5/v6 `scan_info` tables are checked for available counters and method but explicitly marked as non-resumable; a legacy table is not automatically considered corrupt.
8. for valid current-method checkpoints, regenerate the **expected (X,Y) sequence** from the declared scan grid, with identical `ty` in both sign branches, strict ratio decisions and insertion order, and compare every inspected source row. An equal number of mathematically valid rows does **not** prove that the original scan was saved in the correct order or covered the claimed positions. Full verification requires `--max-rows` to be absent. This verifies adherence to the scanner's specified enumeration, **not** global search completeness or authenticity against an independently trusted source.

Checks 2, 3, 5, 6 and 7 use integer arithmetic. The floating comparison in check 4 is expressly a check of an already stored SQLite `REAL`, not a claim of exact rational equality. **A Z-rounding difference or ratio-gate difference in a legacy database is not proof that its original scanner was wrong.** An exact K identity remains an independent fact even if the rounding conventions differ.

The auditor uses a SQLite read transaction so the count, scan method, checkpoint counters and rows come from one stable snapshot while another process might be writing. It reads records sequentially and has bounded memory consumption; it does not open the GPU viewer or calculate point-cloud normalizations.

## How to use verification

In Scan Laboratory choose **File / Data > Verify dataset (exact arithmetic, read-only)...**, then save a new `.txt` report path. The application also creates a matching `.json` machine-readable report and opens the text report after completion. Existing output files are never overwritten. The menu operation does not block the scanner window.

A standalone command is available:

```bat
build-win32\Release\sum3_audit.exe --db data\examine.db --report dataset_audit.txt --json dataset_audit.json
```

Or run `AUDIT_WINDOWS.cmd path\to\dataset.db` to print the report. The default checks **every stored row**. `--max-rows 10000` explicitly limits the check to the **first** 10,000 database rows; that is a bounded prefix and cannot stand in for a full audit. A successful audit exits 0; incorrect stored identities, malformed data, mismatched stored ratio/KPM fields, inconsistent scan metadata or wrong v8 scan order exit 2; tool/open/report errors exit 1. Ratio-gate or Z-rounding method differences are reported separately rather than automatically treated as corrupt arithmetic.

Each audit contains a SHA-256 digest of the *logical observed rows*, deliberately not a hash of the SQLite page layout. The digest covers the literal label `Sum3AuditLogicalRowsV1`, then each row's big-endian 64-bit two's-complement rowid bit pattern, four length-prefixed UTF-8 text fields X/Y/Z/K, the stored XYRatio converted to its IEEE-754 binary64 big-endian bits, a big-endian KPM presence flag, and (where present) length-prefixed KPM. Lengths are big-endian unsigned 64-bit. This makes the digest independently reproducible and comparable after `VACUUM` or SQLite online backup when rowids and values are unchanged. A bounded-prefix digest authenticates only that inspected prefix; it is **not** a whole-dataset hash.

## Audited example: bundled examine.db

An exhaustive Studio v8.2 audit of **205,160 stored rows** and an independent Python arbitrary-precision pass agreed:

| Check | Measured count |
| --- | ---: |
| Incorrect cubic identities | **0** |
| Malformed/unsupported rows | **0** |
| Stored XYRatio mismatches | **0** |
| Stored KPM mismatches | **0** |
| Rows outside the new exact ratio gate | **64** |
| Rows whose Z differs from v8.2's current nearest-root rule | **102,548** |

The 64 ratio outliers are an actual **difference from the current gate**, not a claim of incorrect X/Y/K arithmetic. In particular, the legacy dataset includes ratios at or just beyond the exact `cbrt(2)` threshold but below 1.26, consistent with the earlier approximate 1.26 scan rule. Many old Z values use a different rounding convention; their exact X/Y/Z/K identities remain valid. Do not replace or silently recalculate historical observations.

For independent reproduction on any machine with Python 3:

```sh
python tools/verify_audit_oracle.py data/examine.db examples/EXAMINE_AUDIT.json
```

The oracle uses Python arbitrary-precision integers and a separate integer binary-search cube-root implementation. It also recomputes and compares the logical SHA-256 data digest.

## v8.11 signed cancellation-plane correction

The v8.10 branch-separated `+|K|/-|K|` vertical mapping was a
**non-mathematical sign-branch view**, not signed K. It was inappropriate
for an axis labelled K=0. The v8.11 viewer restores actual signed K:
`plotZ = kHeight * clamp(K/p99(|K|), -1, 1)`; vertical world Y is plot Z.
Both sign branches may appear on either side; their identity is carried
by the red/blue local ratio spectrum. See `MATHEMATICS_V812.md`.

The translucent zero plane is the signed-K equation `K=0`. A proximity
selection is `|K| <= percent/100 * p99(|K|)` for the full eligible
reference population. The selection uses displayed points only and is
not a source census in previews.

## v8.13.14 — two honest vertical representations

The current Scan Laboratory exposes a choice between actual signed K and a
branch-separated diagram. Both are **visual only**: `trueY = K` before p99
clipping/scaling, whereas `branchY = sign(X)*|K|`. The branch diagram keeps
`(+,-,-)` above and `(-,+,+)` below, but **does not indicate negative K**.
The CLI's default remains true K; the GUI's default is the explicitly labelled
branch-separated diagram. All exact records and K=0 filtering are unchanged.

The full-view `ORDER BY ABS(X)` previously sorted TEXT X values through
SQLite REAL and could tie distinct magnitudes above 2^53. Full-view sorting
now uses canonical decimal text length and lexicographic magnitude, with a
verified 2^53 fixture. This changes only display ordering, not source rows.

## Visualization limitations

The original Python-compatible 3D coordinate mapping scales XYRatio **separately inside every |X| slice**. Equal display X coordinates therefore need not mean equal XYRatio values. The slice-depth coordinate uses **uniform index spacing**, not physical differences in |X|. The vertical signed-K height is normalized using the complete eligible dataset's 99th percentile for previews (the loaded observations in full mode) and clipped; 3D vertical positions encode clipped signed K, not unscaled exact integer K. The horizontal scaling choices are retained; the global-ratio view is available for comparison.

Low-memory preview uses **deterministic, branch-stratified insertion-order sampling**: every Nth source observation is selected separately within the positive-X and negative-X streams. The original even-rowid sampling could exclude one branch completely on alternating scan outputs. Only the selected records are sorted for plotting, so the full-data SQL order/limit and mathematical mapping remain unchanged. In v8.5 the selected observations are plotted using the **complete eligible dataset's** calibration: full-population exact integer |Y| extrema for local XYRatio normalization, shared approximate global XYRatio range, exact full-population 99th percentile of |mirrored K| (after the active K exclusion), full local per-slice XYRatio ranges and every source |X| slice index. v8.12 corrects the scanner's signed branch Y offset and implements GMP; v8.11 restored the signed-K axis and colours each branch with a locally calibrated XYRatio spectrum. Displayed-point distributions, slice occupancy, branch counts and minimum observed |K| in a sampled view are still **sample-only** statistics. Sampling is not randomized and may still miss rare or periodic structures; the full dataset is required for exact scientific comparisons. An apparent low-|K| minimum or sparse region may be an artefact of a preview; use the full source database and the audit for record-level claims. A complete arithmetic audit does **not** establish that the scanner searched all possible X/Y pairs, that the computed Z minimizes |K| globally, or that a displayed line, surface or cluster has intrinsic mathematical significance.

## Reproducibility boundaries

Preserve the original SQLite data file, the scan method, dimensions, program version and the full audit JSON. Never conflate the scanner's number of *candidate branch checks* with the number of *stored observations*. A completed 1,000 x 1,000 two-branch run attempts up to **2 million checks**; exact-domain rejections need not be inserted. Interrupted resumable runs are identified by the persisted scan checkpoint, not by inferred row counts. The app's read-only audit never alters source data.

## v8.3 integrity limits

The extra order test is specific to exact version-8 scanner records and their declared numerical method. Legacy/third-party files are audited arithmetically but are **not** assigned an invented scan enumeration. A cancelled v8 scan can have its saved completed-X prefix verified without claiming the remaining X rows were scanned. Manually edited v8 files can pass an arithmetic-identity check while failing the scan order check. The user should preserve original database files and record hashes; neither a reproducible digest nor an observed scan sequence proves provenance against a maliciously fabricated database.

The GMP scanner and local XY-ratio mapping use arbitrary-precision integers/rationals; the independent legacy auditor retains a checked 256-bit backend for signed-64-bit source coordinates. The supplied `CalculateZTest` body is available, but its `fast_float` type
was not specified; the v8.13.21 Pottus-loop mode uses exact GMP cube-root
seeding rather than inventing a floating-point type. SQLite XYRatio REAL and GPU float coordinates are approximations, not exact rational quantities.

## v8.4 resume safety

The scanner now takes a SQLite `BEGIN IMMEDIATE` writer lock **before** checking the checkpoint and holds it through the first new row transaction. It regenerates every committed scan row with the declared v8 integer arithmetic and requires the stored X, Y, Z, K, KPM, binary64 XYRatio and order to match exactly. This catches equal-row-count swaps and forged values that the v8.3 count-only resume guard could not. The original scan method, ratio gate, cube-root rounding and result values have **not** changed. Verification uses constant additional RAM and incurs CPU/disk work proportional to already committed rows; cancelling it leaves the existing checkpoint and source rows unchanged. The separate read-only `sum3_audit` remains the explicit full-dataset verification tool.

## v8.5 preview calibration and limits

A SQLite read transaction holds a single consistent snapshot for both preview passes, even if a scanner is writing to the source. The first pass determines the complete eligible population size and maximum |K|. The second pass applies the same outlier cutoff as a full load, computes full slice and colour ranges and uses a bounded min-heap retaining the largest ~1% of |mirrored K| values. This yields the **same linearly interpolated 99th percentile** as the original NumPy/full C++ formula, without retaining all magnitudes. Only the selected ~150,000 display points and the 1% heap are kept in memory. The preview's `referenceRows` metadata records the count of complete eligible, post-exclusion records used for calibration.

A sampled preview can still miss rare points, K minima and entirely unrepresented |X| slices; maintaining full slice *coordinates* does not synthesize missing samples. If `--max-points` restricts a full view to fewer observations than exist, preview normalization intentionally describes the entire eligible database, while the bounded full view describes only its SQL `LIMIT` population; those two **different reference populations** should not be conflated. Standard GUI previews use a much larger max-point cap than display budget. Two passes increase preview I/O and startup time; the source database is always opened read-only. For authoritative results, use `sum3_audit` on the complete SQLite database, not the preview's visual minima.

## v8.6: exact observed slice census vs. visual preview

The read-only complete-source census (`sum3_slice_stats`) scans `scannedrange` in rowid order under one SQLite snapshot and groups only sign-aligned non-null decimal observations by numerically ordered, *exact* absolute-X magnitude and branch. K-minimum comparisons use arbitrary-length decimal magnitude strings, not double-precision truncation. Equal minima choose the first encountered row deterministically. Counts include all valid signed-branch records regardless of their current scanner gate status. Malformed rows prevent publication of a supposedly complete CSV. A non-aligned row is excluded from the signed-branch census and reported in the CLI counters.

The CSV does **not** certify the stored cubic equation; use `sum3_audit` first to check `X^3+Y^3+Z^3=K` and numerical-method provenance. The emitted `minimum_stored_xyratio` and `maximum_stored_xyratio` are stored binary64 field extrema, not exact rational ratios. The census does not apply rendering colour, 99th-percentile clipping, K exclusion, inverse coordinate stretching, or branch-stratified display subsampling. Its minima are *observed* minima, not proofs of complete solution search. CSV consumers must import large integer columns as text to retain precision.

## v8.8: exact low-|K| preview anchors and statistical limits

Display previews now supplement the original two-branch stride sample with up to 128 lowest observed **absolute**-K source records per branch, excluding duplicate rows. Ranking compares canonical decimal integer magnitudes (arbitrary precision), with SQLite rowid as a deterministic tie-breaker. A SQLite read snapshot covers reference calibration and rare observation selection. Additional anchor count is bounded and included under the explicit maximum display-point limit. Full viewing is unaffected; neither the scan formula nor historical ratio restriction is modified.

Enriched previews are deliberately **not probability samples**. Observed frequency, density, local heatmap values, and sample-only branch statistics must not be claimed to describe the complete population. `previewBasePoints` and `previewLowKAnchorsAdded` identify what was rendered. Use the complete-source slice census and full exact audit for evidentiary counts and minima. The global lowest |K| record in each branch is guaranteed to be shown only when it survives the active K cutoff, at least one anchor slot per branch is configured, and sufficient display-point capacity remains; other cases are explicitly outside the guarantee.

## v8.12 exact GMP scanner and local ratio correction

The `+--` Y offset inherited from v8.10 was **not faithful** to the supplied
Pottus loop: it subtracted 1 from `ty` in the first sign branch. v8.12 now
uses exactly the same `ty=abs(y)+j` for both branches. The historical v8.12 nearest-root scanner
emitted opposite-signed X/Y/Z/K; **this is not true for the current v8.13+
Pottus ceiling-root scanner**. Current pairs use opposite X/Y, independently
selected Z and two nonnegative K residuals. `scan_info` records a distinct
mathematical method string. Checkpoints generated by earlier methods are
**readable but deliberately not resumable** with this scanner.

The v8.12 scanner historically computed a nearest-real-cube-root Z with
GMP. **v8.13 replaces this with the supplied Pottus ceiling-root rule**;
current cubes, K and the strict cbrt(2) ratio boundary use GMP; `XYRatio` remains SQLite REAL for legacy
compatibility. For the default local gradient and position, the viewer
calculates the per-slice fraction using exact GMP rational arithmetic from
integer |Y| values. This prevents IEEE-754 loss of local ratio differences
when magnitudes approach or exceed 10^15. Global XYRatio visualization
is still approximate and should not be treated as a high-precision plot.

The complete `CalculateZTest` body was supplied for v8.13; current scan
mathematics and tests are recorded in `POTTUS_Z_METHOD.md`. See
`MATHEMATICS_V812.md` for the exact scanner contract and transport caveats.

## v8.13.15 — exact-ratio presentation, unchanged scanner

The `XYRatio REAL` column is legacy IEEE-754 binary64: its value is only
**approximate**. It can round adjacent integers above 2^53 to the same
ratio, including a displayed -1.0 for a valid strictly-in-domain pair.
The exact ratio is reconstructed from authoritative `X` and `Y` decimal
TEXT columns, so no database schema or GMP cube-root operation is changed.
For local per-|X| positions, global-ratio positions, atlas bins, and global
heatmaps, the viewer now normalizes exact GMP rationals **before** the final
float conversion of bounded plot coordinates. The point inspector displays
exact signed X/Y as an unreduced fraction alongside the approximate REAL.

This corrects a presentation/calibration defect, not scanner acceptance or
K arithmetic. Historical databases remain read-only and unchanged. A GPU
world coordinate remains a float and has ordinary screen resolution limits.
The full Windows OpenGL effect remains unverified pending visual smoke tests.
See `AUDIT_V81315.md` for regression evidence and remaining limitations.

## v8.13.16 — exact record integrity and display classification

The scientific viewer rejects processed sign-aligned records when stored K does
not satisfy the exact GMP cubic identity. This is **not** a certification of an
entire database; the separate read-only auditor checks domain, method and
checkpoint as documented above. Source-slice identity is now stored as an
explicit integer index, never recovered from a rescaled plotting coordinate.
The default highlight count and the low-K overlay use **strict** `|K|<1000`.
Near-plane percentage membership was previously compared against the rounded
display p99; **v8.13.17 supersedes that limitation** by calculating p99 and the
classification threshold in exact GMP rational arithmetic. See `AUDIT_V81316.md` for measured counts, tests and
Windows graphical-verification limitations.


## v8.13.17 — rational K calibration / no false near-plane classifications

The two order statistics at exact rank `99*(N-1)/100` are selected by numerical
decimal-integer comparison, then linearly interpolated as a reduced GMP
rational. Full-mode selection holds pointers to existing exact K strings rather
than duplicating all values; preview retains only the required upper ~1% in a
bounded exact-magnitude min-heap. Both modes yield identical full-population
reference fractions. The optional `excludeAboveMaxKPercent` filter also uses an
exact maximum integer K multiplied by the exact binary rational value of the
supplied double. This avoids including/excluding distinct large K values merely
because float64 rounds them onto the same number.

`kLimit99thPercentile` in analysis JSON remains a **display-only approximation**.
The additional `kLimit99thPercentileExact` field provides the authoritative
`numerator/denominator`. Percentage membership and K filters compare integers
to the exact floor of a rational threshold. Historical source records are never
modified, and no new candidate X/Y/Z/K observations are generated. The scanner
method, exact cube roots, branch pairing, database schema, Windows build
workflow and native renderer are unchanged. See `AUDIT_V81317.md`.
