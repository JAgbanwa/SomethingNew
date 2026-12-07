#!/usr/bin/env python3
"""Independent, streaming arbitrary-integer oracle for the supplied Pottus scan.

This verifies emitted coordinates, the strict ratio gate, both sign branches,
exact cubic identities and the *minimal Z giving nonnegative K* property.
It never uses the application's GMP cube-root implementation.
"""
import argparse
import collections
import json
import sqlite3
from pathlib import Path


def run(database: Path, startX: int, startY: int, xSteps: int, ySteps: int):
    if startX < 1 or startY < 1 or xSteps < 1 or ySteps < 1:
        raise ValueError("Start magnitudes and dimensions must be positive")
    connection = sqlite3.connect(f"file:{database.resolve()}?mode=ro", uri=True)
    counts = collections.Counter()
    checked = 0
    under1000 = 0
    try:
        rows = iter(connection.execute("SELECT X,Y,Z,K,KPM FROM scannedrange ORDER BY rowid"))
        for i in range(xSteps):
            tx = startX + i
            for j in range(ySteps):
                ty = startY + j
                if tx <= ty or tx**3 >= 2 * ty**3:
                    continue
                for expectedX, expectedY in ((tx, -ty), (-tx, ty)):
                    raw = next(rows, None)
                    if raw is None:
                        raise AssertionError(f"Missing observation at index {checked}")
                    x, y, z, k, kpm = map(int, raw)
                    if (x, y) != (expectedX, expectedY):
                        raise AssertionError(f"Wrong signed XY at index {checked}")
                    signedSum = x**3 + y**3
                    if signedSum + z**3 != k:
                        raise AssertionError(f"Wrong cubic identity at index {checked}")
                    # The exact supplied CalculateZTest increments until K>=0.
                    # Z-1 must yield K<0, otherwise this was not its selected Z.
                    if k < 0 or signedSum + (z-1)**3 >= 0:
                        raise AssertionError(f"Wrong Pottus Z selection at index {checked}")
                    if kpm != x+y:
                        raise AssertionError(f"Wrong KPM at index {checked}")
                    counts["+--" if x>0 else "-++"] += 1
                    under1000 += k < 1000
                    checked += 1
        if next(rows, None) is not None:
            raise AssertionError("Unexpected extra records after completed scan grid")
    finally:
        connection.close()
    return {
        "database": database.name,
        "observations": checked,
        "branches": dict(counts),
        "points_k_lt_1000": under1000,
        "x_start": startX,
        "y_start": startY,
        "x_steps": xSteps,
        "y_steps": ySteps,
        "check": "PASS: independently verified every record with Python exact integers",
    }


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("database", type=Path)
    parser.add_argument("startX", type=int)
    parser.add_argument("startY", type=int)
    parser.add_argument("xSteps", type=int)
    parser.add_argument("ySteps", type=int)
    args = parser.parse_args()
    print(json.dumps(run(args.database, args.startX, args.startY, args.xSteps, args.ySteps), indent=2))
