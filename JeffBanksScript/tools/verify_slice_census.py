#!/usr/bin/env python3
"""Independent, read-only Python oracle for a full-source slice census CSV.

Use: python tools/verify_slice_census.py SOURCE.db CENSUS.csv
Requires only Python's standard library; use on files that fit a per-slice map.
"""
import csv
import math
import sqlite3
import sys
from collections import defaultdict
from pathlib import Path


def verify(database: Path, csv_path: Path) -> None:
    groups = defaultdict(lambda: {"count": 0, "smallest": None, "witness": None,
                                  "ratio_min": None, "ratio_max": None})
    excluded = 0
    source = sqlite3.connect(database.as_uri() + "?mode=ro", uri=True)
    try:
        for x, y, z, k, xy_ratio in source.execute(
            "SELECT X,Y,Z,K,XYRatio FROM scannedrange ORDER BY rowid"
        ):
            x, y, z, k = map(int, (x, y, z, k))
            ratio = float(xy_ratio)
            if not math.isfinite(ratio):
                raise ValueError("Nonfinite ratio; a complete export must refuse malformed data")
            if x > 0 > y:
                branch = "(+,-,-)"
            elif x < 0 < y:
                branch = "(-,+,+)"
            else:
                excluded += 1
                continue
            group = groups[(str(abs(x)), branch)]
            group["count"] += 1
            group["ratio_min"] = ratio if group["ratio_min"] is None else min(group["ratio_min"], ratio)
            group["ratio_max"] = ratio if group["ratio_max"] is None else max(group["ratio_max"], ratio)
            if group["smallest"] is None or abs(k) < group["smallest"]:
                group["smallest"] = abs(k)
                group["witness"] = tuple(map(str, (x, y, z, k)))
    finally:
        source.close()

    with csv_path.open("r", encoding="utf-8", newline="") as handle:
        rows = list(csv.DictReader(handle))
    if len(rows) != len(groups):
        raise AssertionError(f"CSV grouping count mismatch: {len(rows)} != {len(groups)}")
    observed = set()
    for row in rows:
        key = (row["abs_x"], row["branch"])
        if key in observed or key not in groups:
            raise AssertionError(f"Unexpected or duplicated group {key}")
        observed.add(key)
        group = groups[key]
        if int(row["observations"]) != group["count"]:
            raise AssertionError(f"Count mismatch {key}")
        if int(row["minimum_abs_k"]) != group["smallest"]:
            raise AssertionError(f"Minimum |K| mismatch {key}")
        fields = ("witness_x", "witness_y", "witness_z", "witness_k")
        if tuple(row[field] for field in fields) != group["witness"]:
            raise AssertionError(f"Exact witness mismatch {key}")
        if float(row["minimum_stored_xyratio"]) != group["ratio_min"] or \
           float(row["maximum_stored_xyratio"]) != group["ratio_max"]:
            raise AssertionError(f"Stored ratio extremum mismatch {key}")

    print(f"PASS: {sum(group['count'] for group in groups.values()):,} eligible observations, "
          f"{len(groups):,} complete branch/slice entries; "
          f"{excluded:,} excluded nonaligned observations")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit("Usage: verify_slice_census.py SOURCE.db CENSUS.csv")
    verify(Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve())
