# v8.13.29 — Two in-app conversion branches, immutable baseline

## Baseline and preservation

Based on v8.13.28. The supplied original `3dlatticeplot_3(1).py` and its
archived `legacy/3dlatticeplot_3.py` are byte-for-byte identical (SHA-256
`201a243dae1459bb8d70222787eed2bec2e1b67f05df08b63ba7dc6e129abfd9`).
Scanner algorithm, GMP exact Z selection, SQLite write path, checkpointing,
Windows build scripts and scientific databases are unchanged. No Python
runtime is needed in the native viewer.

## Defect found in attempted baseline integration

SQLite `sqlite3_column_text()` rounds REAL values to fewer significant
digits than the Python sqlite3 driver delivers. The first native legacy
transcription therefore merged two different high-precision stored XYRatio
values, producing PlotX=0 for both when the original Python drew them apart.
The Python differential regression **failed before the fix** (`PlotX 0 vs
-300`). The loader now uses `sqlite3_column_double()` for numeric columns,
matching Python sqlite3, and keeps the legacy float-rounding behaviour.
The differential regression then passed. This change is only in the new
legacy adapter, not in the scientific loader.

## How comparison works

The Win32 viewer menu has **Conversion → Scientific** and **Conversion →
Legacy Original**; **F2** switches branches in the same native executable.
The current graphics scene is closed and a new scene is loaded from the same
read-only database; this is not two separate programs. Legacy conversion
uses the original SQLite selection/limit, floating-point local ratio scale,
float percentile and mirrored K, and |Z|-based colour with signed-K red
highlighting. Scientific rendering retains GMP exact coordinates and
integrity checks. Derived science overlays are disabled in legacy mode.

The native OpenGL renderer and camera are shared, not the original Python
Qt renderer; pixel-for-pixel parity is neither implemented nor claimed.
When using preview stride, the legacy branch caps the historical first-row
selection at 150,000 to avoid unexpectedly loading millions of rows, and
that population is *not* the same as the science-stratified preview.

## Validation

The optional differential test uses the actual original Python function
parsed from the unchanged source and checks selected SQL rows, coordinates
before and after float32 conversion, and quantized point colours across
small, capped, high-magnitude and high-precision ratio datasets. The differential test failed at high precision before the REAL-column fix
and passed after it. It also passed on the first 512 ordered observations of
the bundled historical `examine.db`. The full Linux Release CTest suite passed **28/28**, and three targeted
ASan/UBSan tests passed. Scientific `analysisJson` values were identical to
v8.13.28 in the three compared configurations after removing the new
`viewBranch` metadata key. Source integrity is recorded in the release manifest. No native Windows OpenGL test has been
performed; the in-app mode switch must be checked on an MSVC-built viewer.

## Remaining release gate

Do not certify defect freedom from headless tests alone. On native Windows,
verify F2 switching, scientific/legacy frame labels, point picking, branch
placement, cancellation-plane alignment and consistent SQLite read-only
behaviour. Independently audit any disputed production database using
`sum3_audit`; do not infer its scan origin from approximate counts.
