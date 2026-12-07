#!/usr/bin/env python3
"""Independent Python arbitrary-precision oracle for a complete C++ audit.

Run:
    python tools/verify_audit_oracle.py data/examine.db examples/EXAMINE_AUDIT.json

Read-only, no Python package dependencies beyond the standard library.
"""
import hashlib
import json
import math
import sqlite3
import struct
import sys
from pathlib import Path


def nearest_cube_root(value):
    # Independent exact integer binary search. No float root estimates.
    magnitude = abs(value)
    lower, upper = 0, 1 << 64
    while lower < upper:
        midpoint = (lower + upper + 1) // 2
        if midpoint ** 3 <= magnitude:
            lower = midpoint
        else:
            upper = midpoint - 1
    threshold = (2 * lower + 1) ** 3
    eight = 8 * magnitude
    rounded = lower + (eight > threshold or (eight == threshold and lower % 2 == 1))
    return rounded if value >= 0 else -rounded


def main(database, reference):
    check = json.loads(Path(reference).read_text(encoding="utf-8"))
    if not check.get("complete"):
        raise RuntimeError("Reference audit is bounded; a full-corpus oracle requires complete=true")
    conn = sqlite3.connect(f"file:{Path(database).resolve()}?mode=ro", uri=True)
    digest = hashlib.sha256()
    digest.update(b"Sum3AuditLogicalRowsV1")
    counts = dict(rows=0, badK=0, domain=0, ratio=0, kpm=0, rounded=0)
    for rid, xx, yy, zz, kk, stored_ratio, kpm in conn.execute(
        "SELECT rowid,X,Y,Z,K,XYRatio,KPM FROM scannedrange ORDER BY rowid"
    ):
        digest.update(struct.pack(">Q", rid))
        for item in (xx, yy, zz, kk):
            encoded = item.encode("utf-8")
            digest.update(struct.pack(">Q", len(encoded)))
            digest.update(encoded)
        digest.update(struct.pack(">d", stored_ratio))
        digest.update(struct.pack(">Q", 1))
        encoded = kpm.encode("utf-8")
        digest.update(struct.pack(">Q", len(encoded)))
        digest.update(encoded)
        x, y, z, k = map(int, (xx, yy, zz, kk))
        valid = x * y < 0 and abs(x) > abs(y) and abs(x)**3 < 2 * abs(y)**3
        counts["rows"] += 1
        counts["badK"] += x**3 + y**3 + z**3 != k
        counts["domain"] += not valid
        counts["kpm"] += int(kpm) != x + y
        counts["ratio"] += y == 0 or not math.isclose(
            stored_ratio, x / y, rel_tol=16 * 2.220446049250313e-16, abs_tol=16 * 2.220446049250313e-16
        )
        if valid:
            counts["rounded"] += z != nearest_cube_root(-(x**3 + y**3))
    conn.close()
    expected = {
        "rows": check["inspectedRows"],
        "badK": check["incorrectCubicIdentities"],
        "domain": check["outsideRatioDomain"],
        "kpm": check["kpmMismatches"],
        "ratio": check["storedRatioMismatches"],
        "rounded": check["differentNearestRoot"],
    }
    actual_digest = digest.hexdigest()
    if counts != expected or actual_digest != check["logicalRowsSha256"]:
        raise AssertionError(f"Oracle disagreement: Python {counts} / C++ {expected}; "
                             f"Python digest {actual_digest}, C++ {check['logicalRowsSha256']}")
    print(f"INDEPENDENT ORACLE PASSED: {counts} / logical SHA-256 {actual_digest}")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit("Usage: verify_audit_oracle.py database.db full_audit.json")
    main(sys.argv[1], sys.argv[2])
