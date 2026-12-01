# v8.5 — Complete-data calibration for low-memory previews

## Correctness defect

Before v8.5, lightweight sampling could change the apparent positions of the **same** observation relative to View ALL, because per-slice XYRatio min/max, global ranges, |Z| colour and p99 |K| clipping were recomputed from the subset. Missing slices could also cause artificial depth reindexing. This is a visual scientific fidelity defect, not a scanner arithmetic defect.

## Resolution

- Preserve the v8.4 both-branch display-sampling schedule.
- Use a read-only, consistent SQLite snapshot across two source passes to calculate the full eligible dataset's maximum |K|, post-exclusion ratio and |Z| ranges and all |X| slice indices.
- Obtain the exact original linearly interpolated 99th percentile of |mirrored K| with a min-heap containing just the largest ~1% of magnitudes. This avoids allocating a vector of all source K magnitudes.
- Map and colour selected observations using those full-population reference statistics, while continuing to allocate GPU vertices and metadata only for selected rows.
- Surface `referenceRows` in analysis output; explicitly distinguish sample statistics (minima, densities, counts) from full-population coordinate calibration.
- Keep original Python-compatible full-data sorting/mapping untouched. The scanner engine, source DB, renderer shader code and graphics defaults are preserved.

## Reproducibility

- Preview-to-full exact coordinate/color comparisons on generated data, a sparse-slice fixture, optional K cutoff and original 205,160-observation DB.
- Independent Python NumPy 2M-row percentile oracle verified the result. The economy preview drew 142,858 samples with 2M-record calibration, 133,268 KiB peak RAM, 4.18 sec measured Linux CLI `--analyze` time.
- The additional pass costs time; not appropriate to infer a Windows performance claim. Full-view `--max-points` limits a *different* reference population if lower than the database population.
- No Windows MSVC/GPU test was available here.
