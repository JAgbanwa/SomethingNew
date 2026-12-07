# Cancellation plane and low-K highlight — current scientific definition

For a record `(X,Y,Z,K)` the literal residual is `K=X³+Y³+Z³`. The supplied
Pottus ceiling-cube-root method chooses Z with **K>=0** for both branches.

In the *true K* projection, the translucent K=0 plane at world Y=0 has the
usual residual meaning. In the *branch-separated* projection, the viewer uses
`sign(X)*|K|` to put `+--` and `-++` on opposite sides; negative height in this
mode does **not** indicate a negative cubic residual. The plane marks zero
residual magnitude but is **not** a signed-K axis in this mode.

Press **C** to toggle the plane. The Visualizations menu offers near-plane
highlighting at 0.1%, 0.5%, 1%, 2%, 5%, and custom values in [0,100].
Membership is defined by:

`|K| <= (percentage/100) * p99(|K|)`

As of v8.13.17 the reference p99(|K|) is a **reduced GMP rational**, computed
with exact linear interpolation at rank `99 × (N−1)/100` of the full eligible
population. The percentage supplied in binary64 is converted to its exact
rational value before dividing by 100. For membership, an integer `|K|` is
compared to the floor of that rational threshold using exact decimal magnitude
comparison. **Only the 3D world-space coordinate and its clipping are
floating-point visualizations.** Two different K values above 2^53 can be
rendered at the same height without being incorrectly classified as both
inside the cancellation percentage. Previews calibrate against the entire
eligible source population, not only displayed samples.

The separate optional enlarged-point overlay uses a **strict** `|K|<1000`
condition; a point with |K|=1000 is excluded. The default `highlightedPoints`
counter uses the same strict inequality. Thus the current-method start-(1,1)
1000×1000 database has **1,751** low-K points (not 1,776), while the historical
bundled `examine.db` has **1,754** (not 1,779).

Previews are sampled with additional low-K anchors, so highlighted displayed
points are **not** a full-source census. Use `sum3_audit` and complete slice
statistics for scientific conclusions. The Windows shader, dialog and GPU
rendering still require native verification of v8.13.17.
