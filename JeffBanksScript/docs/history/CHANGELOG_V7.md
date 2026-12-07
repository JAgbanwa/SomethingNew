# v7 — Research Atlas upgrade

## Implemented

- Three new on-GPU, 2D interactive research views: paginated slice atlas, log minimum-|K| map, matched-scale branch distributions.
- Separate scientific aggregate module `research_views.hpp` with exact string-integer minima (no float-based ordering of K); branch/slice/cell accounting tests, including full real database conservation.
- Alternate global XYRatio geometry for genuinely comparable horizontal scales. Alternative density, flow and footprint layers are rebuilt in the matching coordinate frame, rather than combining incompatible coordinates. Original Python-coordinate interpretation remains selectable and unchanged.
- Optional absolute-K log palette, distinguishable from the signed legacy threshold.
- Exact metadata clipboard copy, source-labelled slice CSV export and BMP image export.
- Three session camera bookmarks. Existing mouse flight and menu controls retained.
- Explicit no-redraw-on-idle graphics pacing and no multisample request in Economy. Lazy GPU allocation remains, glow stays OFF at startup.
- Scanner form vertical scrolling for smaller windows, real ratio-domain legend replacing decorative curves, and progress ETA.
- Export/report metadata label sample stride and avoid treating aggregates as new mathematical solutions.
- Retained original v6 scanner/database/processing source, default settings, scan/load/save UI, existing visualization modes, and CMake/test infrastructure.

## Deferred / still incomplete

- One-window dockable professional UI with editable data tables, undoable panel states and persistent presets.
- GPU-level multiresolution streaming for datasets beyond available RAM, unbiased sampling preserving full-data normalization, and a robust resumable scanner.
- True driver-verified WGL multisample format negotiation, automated Windows GUI screenshot regression tests and physical GPU performance characterization.

These are not claimed as implemented. No unverified Windows compilation or FPS result is claimed.
