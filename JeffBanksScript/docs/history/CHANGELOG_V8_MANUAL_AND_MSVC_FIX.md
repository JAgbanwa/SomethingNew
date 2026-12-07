# v8 maintenance: illustrated manual and Windows build fix

This patch is based on the original `SumOf3CubesStudio_v8_EXPLORATION_RESILIENT_SCANS_WIN32.zip` release. It is intentionally limited in scope. All numerical scanning, data processing, analysis logic, tests and SQLite datasets are preserved byte-for-byte from that release.

## Added

- `USER_MANUAL.pdf` in the project root: 16 illustrated A4 pages (cover plus 15 sections) documenting startup, scanning, strict ratio gates, two-branch sign handling, exact Z/K rules, databases, checkpoint resume, low-memory preview, six visualizations, palettes, camera controls, HTML reporting, export, scientific caveats, keyboard shortcuts and troubleshooting.
- Startup Scan Laboratory: **Help > Open illustrated user manual (PDF)**. The window will open the manual through the system default PDF viewer. If missing, the user is told where it belongs.
- 3D viewer: **Interface > Open user manual (PDF)**, with the same root-relative/manual-beside-executable fallback.
- Root documentation links to the manual. Viewer title now identifies v8.

## Windows compiler issue in the user-supplied v8 log

MSVC `C2672` and the resulting `C2737` cascades arose because expressions such as `std::max(870, available.right - available.left - 40)` mixed the Win32 `LONG` return type for `RECT` fields with `int` literals. The template requires both arguments to have a deducible common type. Six affected expressions were updated with explicit `static_cast<int>` for the small window/viewport pixel sizes. This is **not** a Windows `min`/`max` macro collision; the original code already uses `NOMINMAX`.

The Win32 viewer now additionally links to `shell32.lib`, which is a built-in Windows system library needed for the manual-open command.

## Verification

- The modified source's `std::min` / `std::max` calls referencing Win32 `RECT` dimensions were inspected for mixed argument types.
- CMake Linux headless build: PASS.
- CTest: all eight tests PASS (including original SQLite database parity and scan/resume coverage).
- The user manual's 16 pages were rasterized and reviewed as a contact sheet; PDF text extraction and page-bound checks succeeded.
- Scientific files and bundled SQLite data hashes match the original v8 release.
- The final source manifest and ZIP archive have been verified.

**Still unverified:** a native Windows MSVC compile of this patched release and an actual Win32 OpenGL/PDF-menu smoke test. The supplied MSVC diagnostics were traced to the corrected expressions, but this environment cannot run Visual Studio.
