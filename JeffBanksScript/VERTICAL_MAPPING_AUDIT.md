# Exact K versus branch-separated visualization

The scanner and SQLite data always retain true `K = X^3+Y^3+Z^3` and the supplied Pottus ceiling-root `Z`. These are independent of display coordinates.

* **Actual K**: plot `clip(K,-p99(|K|),p99(|K|))/p99(|K|)*height`. For new Pottus scans, both branches have `K >= 0`.
* **Branch-separated diagram**: plot `sign(X)*min(|K|,p99(|K|))/p99(|K|)*height`. `(+,-,-)` above and `(-,+,+)` below. This is NOT actual signed K.

Scan Laboratory > Visualize selects the vertical mode for the next viewer launch. GUI default is branch-separated to restore the historical comparison. CLI defaults to true K unless `--branch-separated` is specified. Title, inspection text, and JSON label the selected mode.

The K=0 reference plane remains world Y=0 in both modes. Near-plane percentage always evaluates the magnitude of actual K. Neither visual mode changes generated points, raw K, GMP, or the database. Native Windows rendering is not verified here.
