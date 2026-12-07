# v8.13.18 — scientific branch-sign validation

## Confirmed defect and scope

The v8.13.17 data loader assigned branch `(+,-,-)` whenever `X>0` and
`Y<0`, and `(-,+,+)` whenever `X<0` and `Y>0`, without checking **Z's sign**.
This accepted a mathematically valid cubic identity under a falsely labelled
three-sign branch, potentially placing imported observations on the wrong side
of the *branch-separated display* plane. The scanner itself already produces
correct Z signs; this is a viewer/import trust-boundary defect, not a new
finding against `CalculateZTest`.

Reproducible counterexamples (stored K is **correct**):

| X | Y | Z | Exact K | Why invalid for branch label |
|---:|---:|---:|---:|---|
| 5 | -4 | +3 | +88 | Not `+--`: Z is positive |
| -5 | +4 | -3 | -88 | Not `-++`: Z is negative |

Both rows have valid integer cubic identities and lie within the strict
`5^3 < 2*4^3` ratio gate, so merely checking K and X/Y was insufficient.

## Targeted corrections

1. Default scientific loader now checks all **three** coordinate signs for
   either branch before allocating a display observation, and fails with an
   explicit scientific-integrity error if a candidate has an incompatible Z.
   Zero Z is not a `+--` or `-++` signed branch.
2. Preview checks all reference rows, including rows not selected for display.
   Invalid signed triples cannot be hidden by subsampling.
3. The native Windows viewer's selected-point panel now displays the **exact
   signed X/Y fraction**, not the approximate legacy `XYRatio REAL` field.
   The approximate decimal is still available in inspection metadata, explicitly
   labelled as such. We did **not** change the SQLite schema.
4. The intentional parser-regression setting `verifyCubicIdentity=false`
   retains legacy X/Y grouping for malformed fixture compatibility; the
   setting is not exposed by the normal viewer. Data obtained with this
   opt-out is explicitly unverified.

## Verification performed

- Clean Linux Release CMake build: **PASS**.
- Linux CTest suite: **21/21 PASS**.
- Targeted AddressSanitizer + UBSan scientific-integrity test: **1/1 PASS**.
- Added read-only SQLite regression fixture with the two identities above.
  Both full load and subsampled preview reject it in scientific mode.
- Checked the v8.13.17 vs v8.13.18 headless analysis JSON on two scanner-generated
  reference databases: **byte-for-byte identical output**.
  - Start `(1,1)`, 1,000×1,000: **205,508** observations; **1,751** with strict `|K| < 1000`.
  - Start `(1000,1000)`, 1,000×1,000: **564,124** observations; **408** with strict `|K| < 1000`.
- No mismatched branch/Z signs found in the bundled example or the two
  scanner-generated reference databases tested.
- Scanner core, Pottus root selection, exact ratio gate, scanner storage,
  SQLite schema, GMP build scripts, and existing datasets remain unchanged.

## Remaining limits

- Native Windows/MSVC and GPU/GL rendering of this revision were **not executed**.
  The on-screen selected-point label was changed in source but remains a
  Windows visual acceptance item.
- `verifyCubicIdentity` checks cubic identity and branch signs only. This does
  not certify that imported rows satisfy Pottus's **root-selection rule**,
  ratio domain, complete scan sequence, or authentic provenance. Use a full
  `sum3_audit` and independent reproduction for scientific claims.
- The disputed Windows-generated database is not available; this validation
  does **not** establish which coordinates yielded its count or whether its
  specific rendering issue is resolved.
