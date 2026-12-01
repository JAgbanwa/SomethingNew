# v8.1 — Professional viewport interface

This is a deliberately narrow **presentation-only** update to the v8 manual/MSVC-maintenance release. The scan engine, source/database readback, mathematical mapping, research exports, GPU science representations and camera movement algorithms are not changed.

## Updated

- Removed the always-visible instruction footer, promotional title, per-frame narrative/status billboard, oversized legend, visualization-explanation card and permanent FPS placard from the 3D canvas.
- Replaced them with a minimal two-card header (application, view, displayed record count, active palette) and a compact navigation heading/elevation instrument. A preview is visibly identified as a preview.
- Selected-point details now use a restrained right-side inspector with concise data labels, a visible close button and a **Ctrl+C** shortcut for complete exact metadata. Labels fit their allocated widths; no redundant on-canvas plot-coordinate prose.
- The slice distribution chart remains available through **Interface → Show slice distribution** or **L**, but is off at startup; clicking its bars still selects a slice spotlight. It also stays disabled in small viewports where it would obstruct the data.
- Preserved the native File, Camera, Visualizations, Slices, Performance, Interface and manual menus. **F1** opens compact contextual keyboard help rather than displaying instructions at all times.
- Feedback is now a short, temporary notice for actual exports, failed operations, or bookmark activity.
- The interactive palette control now cycles all six palettes including log |K| and ensures required buffers are initialized. The `V` key also cycles all six rather than silently omitting the sixth.
- Renamed the Windows window to **SumOf3Cubes Studio**. Replaced verbose headings on the Slice Atlas, K Map and Branch Comparison pages with scientific titles and concise descriptions. A sampled analysis is still explicitly identified.
- Geometry for all clickable HUD elements is in `src/viewer_layout.hpp`; layout and presentation tests exercise multiple sizes.

## Startup

Economy / 30 FPS / no glow, grid, footprint or cube remains the default. The scanner UI continues to open first from `RUN_WINDOWS.cmd`. The original manual remains in the project root at `USER_MANUAL.pdf`.

## Build status

The headless Linux build and eight CTest tests have been run; the Win32/WGL viewport has not been compiled or launched by native MSVC in this environment. The previous v8 Windows diagnostic fixes are retained. No Windows compilation or GPU smoke test is claimed for v8.1.
