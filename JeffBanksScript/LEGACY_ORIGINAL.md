# Legacy Original — source-faithful reference

There are **two distinct historical references**, not a single Python scanning algorithm.

1. **Scanner → Z method → Legacy Original:** the supplied C++
   `CalculateZTest` *signed truncated root + increment until K>=0* logic. The
   signed seed is calculated with exact GMP integer `mpz_root`; the original
   C++ `fast_float` type and configuration were never supplied, so a bitwise
   clone of its floating-point estimate cannot be asserted. With a valid
   truncated-root seed, this produces exactly the same integer Z as the
   default GMP ceiling-root algorithm. This mode is labelled `Legacy Original`
   in the Win32 scanner and accepts `--root-method legacy-original` in batch.
   The older `pottus-loop` batch spelling is retained as a compatibility alias.
   Existing SQLite method identifiers and resumable checkpoints are unchanged.

2. **Python Legacy Original viewer:** `legacy/3dlatticeplot_3.py` is a
   **byte-for-byte copy** of the user's uploaded `3dlatticeplot_3(1).py`.
   Launch `RUN_LEGACY_ORIGINAL_PYTHON.cmd` to run the exact script against the
   bundled `data/examine.db`. Python 3, NumPy, PyQt5 and pyqtgraph must already
   be installed; the launcher never installs them. This code does NOT implement
   Z selection, scanning or the ratio-admission gate. It only loads a database
   and displays a 3D point cloud. Consequently there is no Python scanning
   algorithm to copy or validate.

**Scientific distinction.** The Python viewer uses SQLite `XYRatio` (float64),
`ORDER BY ABS(X)`, a float-based within-slice ratio scale, blue–red |Z|-based
colour, mirrored K for opposite branches, and a strict threshold override in
red. Those choices are preserved *exactly in the optional Python reference*
including their known large-integer precision limitations. They are not
silently introduced into the accurate GMP scanner or modern native viewer.
The script does not edit the database. The historical example database is not
an exhaustive current-scanner census.

To compare behaviour against a separately generated database, make a working
copy of that database named `examine.db` in a separate working directory and
run the reference script from there. The provided launcher intentionally runs
against `data/examine.db` and does not overwrite anything.

## In-app legacy conversion (v8.13.29)

The scientific viewer now contains BOTH conversion branches. In the native
viewer use **Conversion → Legacy Original (Python)** or **F2**; use the same
menu to return to **Scientific**. The underlying Python file is not modified
and the GMP scanner is not modified. The in-app legacy path is a C++
transcription of the historical **point conversion** only, not a byte-for-byte
Qt/OpenGL renderer or a scanning algorithm. Its historical precision and
sorting limitations are intentional, visible and unverified. Experimental
mathematics must rely on the Scientific branch and independent audits.

The optional `RUN_LEGACY_ORIGINAL_PYTHON.cmd` remains solely for reproducing
the actual Qt program outside the modern viewer; it is not required to use
the in-app legacy comparison.

The native parity test runs the **unchanged Python `build_3d_points` function**
in isolation via AST and compares SQL ordering, clipping, plot coordinates
and point colours with our C++ conversion on ordinary, signed-K and large-
integer precision fixtures. That test needs NumPy only during development
and is marked SKIPPED (not passed) when NumPy is unavailable.
