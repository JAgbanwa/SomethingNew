> **Historical note:** Current scanner mathematics were replaced in v8.13 after the original `CalculateZTest` body was supplied. Its rule is **ceiling cube root of the negative signed X/Y sum**, producing `K>=0`, *not* nearest-root rounding or symmetric Z/K pairs. See [`POTTUS_Z_METHOD.md`](POTTUS_Z_METHOD.md). Earlier numerical descriptions below are retained only for version history.

# v8.12: exact mathematical definitions and renderer limits

## Quantities that must never be conflated

- Every stored observation has signed integers **X**, **Y**, **Z**, **K** with
  `K = X^3 + Y^3 + Z^3`. The independent full-database auditor checks this
  identity using exact arithmetic. `K=0` is an equation, **not a branch label**.
- The scanner uses GMP `mpz_root` plus an exact integer midpoint test to
  choose `Z = round(cbrt(-(X^3 + Y^3)))` separately for each sign branch.
  This is nearest-integer *cube root* rounding, not minimization of `|K|`.
  The provided excerpt **calls but does not define** `CalculateZTest`; this
  GMP root rule is a stated assumption, not claimed historical equivalence.
- The supplied loop uses `tx=abs(x)+i`, `ty=abs(y)+j` for **both** branches.
  The prior code incorrectly used `ty-1` for `(+,-,-)`. v8.12 removes the
  offset and assigns a distinct method ID so older database checkpoints
  cannot accidentally be resumed using different enumeration. For each
  accepted pair, the two emitted integer triples are exact negatives:
  `(tx,-ty,-r)` and `(-tx,ty,r)`; the two signed K values are opposites.
- Mathematical cancellation uses **signed K**. The physical viewer vertical
  position is `height = kHeight * clamp(K/p99(|K|), -1, 1)` (Y-up camera).
  Red `(+,-,-)` and blue `(-,+,+)` encode branch; neither branch fixes K's
  sign. The v8.10 `+|K|`/`-|K|` vertical mapping was **not a signed-K
  visualization** and has been withdrawn in v8.11.
- `p99(|K|)` and per-`|X|` ratio extrema are calibrated against the full
  eligible reference population in preview mode, but conversion to GPU
  coordinates uses float32 and signed K is clipped at p99. The exact stored
  integer values are unchanged and available in inspection/CSV.

## Ratio colours and subsets

The default hue is red for (+,-,-) and blue for (-,+,+). Within each exact
`|X|` slice the full eligible population's **integer** |Y| extrema
`yMin`, `yMax` determine the exact rational local ratio coordinate:

`t = (|Y|-yMin)*yMax / (|Y|*(yMax-yMin))`.

This is algebraically equivalent to normalizing `X/Y` in that fixed slice;
GMP evaluates the rational before the final display conversion to float.
A constant slice uses t=0.5. No false bands can arise from subtracting
nearly equal IEEE-754 ratios at quadrillion-scale coordinates. `XYRatio`
**stored in SQLite REAL** and the optional global-ratio mode remain
approximate floating-point representations, not exact rational records.

The opt-in enlarged gold points satisfy the **strict** condition `|K| < 1000`
using exact integer decimal comparisons; the specified factor of 100 is a
requested on-screen point diameter subject to graphics hardware limits.
The separate near-plane % filter is `|K| <= (percent/100)*p99(|K|)`, which
is a percentile-normalized distance, **not 1% of X, Y or Z**. The K=0 plane
is at vertical Y=0 in the OpenGL world.

## Adjacent |X| observed delta links

The new overlays draw **only pairs of displayed source observations** with
`|X_2| = |X_1| + 1`, the same signed-branch tag, and matching integer
`(|Y|,|Z|)` coordinates within selected integer delta ranges. In ordinary
mode at most one nearest bounded match is retained per source. Another mode
restricts to **observed** `delta|Y|=+3` and `delta|Z|=+1`; this is a query,
not a postulated universal transport identity. Missing preview observations
cannot be linked, and a drawn segment does not claim that every interior
real point corresponds to an integer solution.

If `dx=X_2-X_1`, `dy=Y_2-Y_1`, `dz=Z_2-Z_1`, the exact identity is

`K_2-K_1 = 3*X_1^2*dx + 3*X_1*dx^2 + dx^3 + 3*Y_1^2*dy + 3*Y_1*dy^2 + dy^3 + 3*Z_1^2*dz + 3*Z_1*dz^2 + dz^3`.

For small deltas and near-zero residuals, the leading-order cancellation
constraint is `X^2*dx + Y^2*dy + Z^2*dz ≈ 0`; it is an approximation, not an
integer recurrence or a proof of K=0. Transport CSV exports both original
signed endpoint triples and their exact stored K values. A sign-change
marker means `K_1*K_2 < 0` at the two endpoints, NOT that either is K=0.

## Why a three-column "dither" can appear

The preview is a deterministic every-Nth-source stride per sign branch and
also includes separately sampled low-|K| anchors. Consequently a `Y+3`
pattern in a screenshot may be a **sampling schedule**, not a universal
arithmetic law. Separately, nearest-integer-cube-root rounding causes genuine
jump discontinuities in Z as Y changes by one, producing signed-K zigzags.
The two phenomena must be distinguished on unsampled, exact source records.

For example, *using exact integer cubes* with `X=529908517`:

| Y | Z | exact K |
| ---: | ---: | ---: |
| -448042044 | -388989739 | 750331618812810 |
| -448042047 | -388989735 | 9831446692346215 |

The observed delta is `delta Y=-3, delta Z=+4`, **not** a universal
`delta Z=+1`. The near-zero residual statement must also be checked against
a chosen explicit numeric threshold. For independent signed negation of
this first exact triple, `(-X,-Y,-Z)` has `K=-750331618812810`.

The symmetric 1..1000 by 1..1000 GMP scanner test produces **205,508
stored rows** from **2,000,000 branch checks** (102,754 per branch);
those results establish neither 500k rows in another database nor a
proof that all possible triples were enumerated. Archive file-specific
scan settings and the exact audit output for any conflicting count.

## Verification limitations

Linux C++20 headless tests exercise the GMP scanner, high-magnitude
rational gradient, source counts, and exact delta-index matching. These are not
proofs of Windows OpenGL behavior. Native Windows MSVC compilation and
visual testing are required before a Windows runtime can be called verified.

## Known solution Z regression (v8.12.1)

For an independently known solution `(X,Y,Z,K)`, recovering `Z` from
`cbrt_exact(K-X^3-Y^3)` is an exact perfect-cube calculation; the GMP
regression checks 60 such published tuples. The scanner, however, calls
`round(cbrt(-(X^3+Y^3)))` **without K**. It aims at K=0 and records its
resulting residual K. These calculations must not be conflated: in the
46 admissible known-list cases, 22 happened to recover the reference Z,
24 did not. This is expected for nonzero K; see `KNOWN_Z_REGRESSION.md`.
