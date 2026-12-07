# v8.13.20 — Global-ratio scene geometry and camera audit

## Scope and confirmed defect

The starting source is the complete v8.13.19 release. In the Windows viewer,
`makeGlobalRatioVertices()` computes a new horizontal position from exact GMP
X/Y ratios, but the bounding cube, grid, K=0 plane, slice curtain, camera
reset, clipping bounds and point-size depth scale were still based on the
*original per-slice* vertex bounds. This can create a visually false frame:
real samples can appear outside the reference cube or outside the camera's
initial field of view. It does not generate incorrect X/Y/Z/K records.

A reproducible two-observation case has **one observation per |X| slice**:

- Local per-slice X values: `0, 0`; local bounds: `[0, 0]`.
- Exact global X/Y ratios: `-5/4, -6/5`, with configured `xyWidth=620`.
- Correct globally projected positions: `-310, +310`.

The v8.13.19 renderer left the cube/plane/grid/camera based on `[0, 0]`
while showing the projected points at `[-310, +310]`. The old camera framing
also ignored the horizontal field of view, particularly problematic in narrow
windows. The new regression tests exercise both cases without relying on a
native Windows GPU.

## Targeted corrections

- `scene_bounds.hpp`: compute an exact-display scene's horizontal extent
  from the actual GPU-bound projected vertices, while explicitly rejecting
  changes to the source samples' vertical K or |X| slice positions.
- Windows viewer: on local/global scale switching, update reference cube,
  floor grid, K=0 plane and slice curtain using the active display bounds.
  Reframe the camera for the active projection; the **R** reset key also
  fits the active projection and the current window aspect ratio.
- The camera-fit calculation uses the smaller horizontal/vertical half-FOV
  with a bounding sphere and safety margin. This is a camera-only change.
- Depth-based particle shading uses the active display bounds rather than
  the obsolete source X extent. Picking/clip calculations use active bounds.
- Added a new executable headless regression test that checks wide and narrow
  aspect ratios, K/slice coordinate immutability, and invalid projections.

**No modifications** to scanner GMP arithmetic, root selection, candidate
enumeration, ratio gate, scanner storage, database schema, scientific datasets,
Windows dependency installation or Windows build launcher. Scientific X/Y/Z/K
records are identical. The historical `examine.db` is still not a strict
current-method scan.

## Verification executed

| Verification | Outcome |
|---|---|
| Linux Release build and CTest | PASS, 22/22 |
| Linux Debug build and CTest | PASS, 22/22 |
| New scene-bounds regression with AddressSanitizer/UBSan | PASS |
| Old vs new `--analyze` on the (1,1) reference database | Byte-identical |
| Old vs new `--analyze` on the (1000,1000) reference database | Byte-identical |
| Pure-Python independent integer audit of both databases | PASS, 769,632 records |
| Source SHA-256 preservation of scanner/storage/data/auditor/build scripts | PASS |
| Windows MSVC compilation and native GPU presentation of v8.13.20 | NOT RUN |
| Direct validation of the disputed Windows-created SQLite database | NOT RUN; database not supplied |

The independent Python checker verifies scan provenance, ordering, exact
X/Y/Z/K values, strict ratio admissibility and branch counts. Counts: 205,508
for (1,1), and 564,124 for (1000,1000), each with 1000×1000 steps.

## Required Windows acceptance

1. On Windows, build with `BUILD_WINDOWS.cmd` and run the complete CTest suite;
   the expected test count for this revision is **22**.
2. In the viewer, select global ratio coordinates on a dataset with one record
   per |X| slice. The cube/grid/plane should enclose the global point cloud;
   press **R** and confirm the whole projected field is framed.
3. Resize the window to a narrow aspect ratio and press **R** again; no source
   points should be clipped due to camera field-of-view assumptions.
4. Toggle local/global twice, isolate a slice, inspect a point, and verify
   source X/Y/Z/K, branch sign and K=0 plane remain unchanged.
5. Audit the disputed actual Windows-generated database separately. Passing
   headless tests is **not** evidence that its scan parameters are known.

These targeted tests do not prove the absence of every possible application
or GPU defect. Do not claim native OpenGL rendering has been verified until
these acceptance steps are actually run.
