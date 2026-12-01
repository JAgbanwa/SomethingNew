#!/usr/bin/env python3
"""Read-only, independent Python-integer verification of v8 GMP scanner output.

This verifies the Pottus *ceiling* cube-root rule, NOT the historical
nearest-root rule. The old nearest-root inequality rejected valid v8.13+
scans on the first observation; this is a deliberate regression repair.

Checks the complete declared scan grid and every stored record in SQLite
rowid order. It does not rely on the scanner's GMP cube-root implementation.
"""
import math
import sqlite3
import sys
from pathlib import Path

METHODS = {
    "GMP exact Pottus CalculateZTest ceiling signed cube root; independent +/- branches; strict x^3<2y^3; Y=startY+j",
    "GMP exact Pottus original signed truncation plus increment loop; independent +/- branches; strict x^3<2y^3; Y=startY+j",
}
MAX_COORD = (1 << 63) - 1


def require(condition: bool, message: str) -> None:
    if not condition:
        raise ValueError(message)


def verify(database: Path) -> None:
    # mode=ro ensures the verification cannot write to the scientific source.
    con = sqlite3.connect(f"{database.resolve().as_uri()}?mode=ro", uri=True)
    try:
        info = con.execute(
            "SELECT start_x,start_y,x_steps,y_steps,branch_checks,"
            "rejected_by_ratio,saved_rows,finished_x,status,method,schema_version "
            "FROM scan_info"
        ).fetchall()
        require(len(info) == 1, "expected exactly one scan_info row")
        (start_x_s, start_y_s, steps_x, steps_y, checked, rejected,
         reported_saved, finished_x, status, method, schema) = info[0]
        start_x, start_y = int(start_x_s), int(start_y_s)
        require(schema == 8 and method in METHODS, "unsupported scan method or schema")
        require(1 <= start_x <= MAX_COORD and 1 <= start_y <= MAX_COORD,
                "invalid start magnitudes")
        require(1 <= steps_x <= 10000 and 1 <= steps_y <= 10000
                and steps_x * steps_y <= 10_000_000, "invalid scan dimensions")
        require(start_x + steps_x - 1 <= MAX_COORD
                and start_y + steps_y - 1 <= MAX_COORD, "coordinate overflow")
        require(0 <= finished_x <= steps_x, "invalid finished_x")
        require(status in {"completed", "cancelled", "running"}, "invalid status")
        require(status != "completed" or finished_x == steps_x,
                "completed checkpoint omits X rows")
        require(checked == 2 * finished_x * steps_y,
                "branch check count disagrees with completed X prefix")
        require(rejected >= 0 and reported_saved == checked - rejected,
                "stored/rejected branch counters disagree")

        cursor = iter(con.execute(
            "SELECT X,Y,Z,K,KPM,XYRatio FROM scannedrange ORDER BY rowid"
        ))
        count = 0
        count_positive = 0
        count_negative = 0
        for i in range(finished_x):
            tx = start_x + i
            x_cube = tx**3
            for j in range(steps_y):
                ty = start_y + j
                y_cube = ty**3
                if not (tx > ty and x_cube < 2 * y_cube):
                    continue
                for branch in (1, -1):
                    row = next(cursor, None)
                    require(row is not None,
                            f"missing row for (|X|={tx}, |Y|={ty}, branch={branch})")
                    x_s, y_s, z_s, k_s, kpm_s, ratio = row
                    try:
                        x, y, z, k, kpm = map(int, (x_s, y_s, z_s, k_s, kpm_s))
                    except (ValueError, TypeError) as error:
                        raise ValueError(f"malformed integer in row {count + 1}") from error
                    require((x, y) == (branch * tx, -branch * ty),
                            f"incorrect pair/order at row {count + 1}")
                    require(z < 0 if branch == 1 else z > 0,
                            f"incorrect Z sign at row {count + 1}")
                    sum_cubes = x**3 + y**3
                    require(k == sum_cubes + z**3,
                            f"incorrect cubic identity at row {count + 1}")
                    # This is sufficient to prove z=ceil(cbrt(-sum_cubes))
                    # using only exact Python integer operations.
                    require(k >= 0 and sum_cubes + (z-1)**3 < 0,
                            f"incorrect Pottus Z at row {count + 1}")
                    require(kpm == x+y, f"incorrect KPM at row {count + 1}")
                    ratio_expected = -float(tx) / float(ty)
                    require(isinstance(ratio, float) and math.isfinite(ratio)
                            and ratio == ratio_expected,
                            f"SQLite approximate XYRatio inconsistent at row {count + 1}")
                    count += 1
                    if branch == 1:
                        count_positive += 1
                    else:
                        count_negative += 1
        require(next(cursor, None) is None, "unexpected extra observations")
        require(reported_saved == count, "stored count differs from complete grid census")
        require(count_positive == count_negative, "signed branches are unbalanced")
        integrity = con.execute("PRAGMA quick_check").fetchone()[0]
        require(integrity == "ok", "SQLite structural integrity check failed")
        print(f"PASS: {count:,} rows, {checked:,} checked branches, "
              f"{count_positive:,} +-- and {count_negative:,} -++; "
              f"X={start_x}, Y={start_y}, steps={steps_x}x{steps_y}, "
              f"status={status}, SQLite={integrity}, method={method}")
    finally:
        con.close()


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("usage: python tests/verify_scan_database.py file.db")
    try:
        verify(Path(sys.argv[1]))
    except (ValueError, sqlite3.Error) as error:
        sys.exit(f"FAIL: {error}")
