# v8.4 — Scientific preview and resume integrity

This release fixes two verified engineering weaknesses in v8.3. It is not a visual-effects or mathematical-method update.

## Preview branch retention

Previously `sampleStride=14` selected `(rowid - 1) % 14 == 0`. Since the native scanner normally alternates its two sign branches, an even stride can silently discard the other branch. This invalidates branch comparisons made from the preview. The loader now selects every Nth inserted observation **separately in each signed-X branch**, then sorts only the selected observations. The source SQLite database remains read-only. A 2,000,000-row scan preview retains 142,858 rows under stride 14, with both sign branches. Display normalization remains sample-dependent and the result is explicitly non-exhaustive. The standard full-data query, plotted mathematical transforms and source metadata are unchanged.

## Resume verification

V8.3 only checked declared method, counters and row count before appending to an interrupted database. An altered K, XYRatio or reordered row could retain those counts and pass. V8.4 acquires `BEGIN IMMEDIATE`, regenerates **every committed prefix observation** using the same exact scanner core, and compares X, Y, Z, K, KPM, XYRatio (bitwise binary64) and order before appending. Any mismatch refuses resumption. Cancellation during preflight safely rolls back without writing. This increases restart latency in proportion to the saved prefix; it requires no large auxiliary memory. The original v8 checkpoint schema and exact formula are retained.

## Scope and verification

- No changes to the signed ratio gate, cube-root rounding, K formula, core scanner arithmetic, full-data mapping, HUD, shaders, camera or graphics presets.
- GCC C++20 CTest 10/10 pass; Clang ASan/UBSan 10/10 pass (see VALIDATION.md for exact limits).
- 205,160-record historical full-load Python-parity test passed. Two-million-row economy preview exercised separately.
- Native MSVC build and Windows GPU/GUI acceptance **not executed**.

See `SCIENCE_METHODS.md`, `WINDOWS_ACCEPTANCE.md`, and the root `USER_MANUAL.pdf`.
