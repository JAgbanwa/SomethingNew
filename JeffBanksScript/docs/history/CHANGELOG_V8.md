# SumOf3Cubes Studio v8 — Exploration & Resilient Scans

v8 builds **on v7**. It does not replace the existing 3D methods, original colours, camera controls, data mathematics or source SQLite database.

## Improvements

- **Interactive, offline field report**: selectable ratio-by-slice **min observed |K|** and **logarithmic occupancy density** maps, clickable exact metadata inspector, branch-count comparison, slice histogram, and a searchable low-|K| observation table. SVG + CSS + plain JavaScript; works without GPU/WebGL, network, or browser plugins. The HTML distinguishes full loads from subsamples.
- **Accessible export paths**: a File menu command in the 3D viewer exports the field report from the currently loaded observations. The startup Scan Laboratory has both a **lightweight (default)** and a **full (explicit, high-memory)** report option. Report generation runs in a separate process so the startup window remains responsive and opens the finished file in the browser.
- **Safer scanner restarts**: v8-created SQLite databases contain `scan_info` metadata with **atomically committed row-boundary checkpoints**. On cancellation or a crash, the scanner can resume the *remaining* X rows without repeating committed observations. Legacy and complete databases cannot be resumed. The scanner validates the saved counts and configuration before appending anything.
- **Improved scan preview**: the startup window renders a small **sampled ratio eligibility map** over the X/Y input window (two/one/zero signed branches passing the strict gate). The map is not a simulated K image. Exact integer checks are cached so window repaints do not repeat them.
- **Convenience**: batch scanning accepts `--resume FILE.db`, and an `EXPORT_REPORT_WINDOWS.cmd` launcher ships with the project. The report launcher defaults to a low-memory display stride of 8; pass `1` as its third argument for all loaded observations.

## Scientific scope

`src/data.cpp`, `src/data.hpp`, `src/research_views.hpp`, `src/visual_analytics.hpp`, `src/fly_navigation.hpp`, and `data/examine.db` are unchanged from v7. The scanner's **ratio check, signed-branch coordinates, nearest-integer cube root, and exact K** computations are unchanged; `generate` now accepts a previously committed X-row checkpoint. Database format has been *extended* to store resumable scan metadata. Existing databases are never changed by merely opening, previewing, exporting, or running the viewer.

**Caution:** The historical `CalculateZTest` function body is not available. The program's explicit nearest-integer cube-root rounding is verified independently but should not be described as historically bit-identical. K discovery maps and reports show **minimum K among observed records**, not an unobserved mathematical optimum; sampled views are not full data censuses.

## Known limitations

Windows MSVC compilation and graphical behaviour must still be verified on a Windows PC. The scanner and 3D view remain separate native windows. A complete 2-million-row report or 3D load can require substantial RAM; use lightweight preview/export by default. Crash resumption is supported for newly generated v8 scan databases only. The native UI is not a dockable multi-pane framework. The report is a complementary scientific overview and does not replace the SQLite evidence.
