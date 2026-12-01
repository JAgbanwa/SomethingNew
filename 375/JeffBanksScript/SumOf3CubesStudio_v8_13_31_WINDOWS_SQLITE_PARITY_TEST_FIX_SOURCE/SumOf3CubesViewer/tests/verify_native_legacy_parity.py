#!/usr/bin/env python3
"""Compare native legacy conversion with the UNMODIFIED source Python function.

The Python program is parsed as an AST; no Qt/OpenGL import or UI is required.
If NumPy is absent, CTest marks this optional differential test as SKIPPED.
"""
import ast
from contextlib import closing
import hashlib
import math
from pathlib import Path
import sqlite3
import subprocess
import sys
import tempfile

try:
    import numpy as np
except ImportError:
    print("SKIP: NumPy unavailable for original-Python differential oracle")
    sys.exit(77)


def python_reference(source, rows):
    tree = ast.parse(Path(source).read_text(encoding="utf-8"), filename=str(source))
    fn = next(node for node in tree.body if isinstance(node, ast.FunctionDef) and
              node.name == "build_3d_points")
    isolated = ast.fix_missing_locations(ast.Module(body=[fn], type_ignores=[]))
    namespace = {"np": np, "PER_SLICE_XY_SCALING": True,
                 "MIN_SLICE_RATIO_SPAN": 1e-18,
                 "EXCLUDE_ABOVE_MAX_K_PERCENT": 1.0,
                 "XY_WIDTH": 300.0, "SLICE_SPACING": 3.0, "K_HEIGHT": 180.0,
                 "K_HIGHLIGHT_THRESHOLD": 1000}
    exec(compile(isolated, str(source), "exec"), namespace)
    return namespace["build_3d_points"](rows)


def test(source, executable, records, max_points):
    with tempfile.TemporaryDirectory(prefix="sum3_legacy_parity_") as work:
        path = Path(work) / "reference.db"
        # sqlite3.Connection.__exit__ commits/rolls back but does NOT close.
        # The extra closing() is required on Windows, which cannot remove a
        # TemporaryDirectory while reference.db is still held by SQLite.
        with closing(sqlite3.connect(path)) as conn, conn:
            conn.execute("CREATE TABLE scannedrange (X TEXT,Y TEXT,Z TEXT,K TEXT,XYRatio REAL)")
            for x, y, z in records:
                k = x**3 + y**3 + z**3
                xy_ratio = -abs(x) / abs(y) if y else 0.0
                conn.execute("INSERT INTO scannedrange VALUES(?,?,?,?,?)",
                             (str(x), str(y), str(z), str(k), xy_ratio))
            original_query = """SELECT XYRatio, K, X, Y, Z FROM scannedrange
                WHERE XYRatio IS NOT NULL AND K IS NOT NULL AND X IS NOT NULL
                  AND Y IS NOT NULL AND Z IS NOT NULL
                ORDER BY ABS(X) ASC, Y ASC LIMIT ?"""
            rows = [(float(r), int(k), int(x), int(y), int(z)) for r,k,x,y,z in
                    conn.execute(original_query, (max_points,)).fetchall()]

        original_positions, original_colors, original_meta = python_reference(source, rows)
        result = subprocess.run([str(executable), str(path), str(max_points)],
                                check=True, capture_output=True, text=True)
        native = [line.split("\t") for line in result.stdout.splitlines()]
        assert len(native) == len(original_positions), (len(native), len(original_positions))
        for i, (parts, expected, color, meta) in enumerate(zip(
                native, original_positions, original_colors, original_meta)):
            assert tuple(map(int,parts[:4])) == (meta["X"],meta["Y"],meta["Z"],meta["K"]),i
            for axis, (actual, target) in enumerate(zip(map(float,parts[4:7]),
                  (meta["PlotX"], meta["PlotY"], meta["PlotZ"]))):
                assert math.isclose(actual,float(target),rel_tol=1e-13,abs_tol=1e-12),(
                    "unquantized PlotXYZ",i,axis,actual,target)
                assert np.float32(actual) == expected[axis],(
                    "float32 GPU coordinate",i,axis,actual,expected[axis])
            for channel, (actual, target) in enumerate(zip(map(int,parts[7:]), color)):
                assert abs(actual / 255.0 - float(target)) <= 0.501 / 255.0 + 1e-6,(
                    "color",i,channel,actual,target)
        return len(native)


def test_historical_database(source, executable, database, max_points):
    sql = """SELECT XYRatio, K, X, Y, Z FROM scannedrange
        WHERE XYRatio IS NOT NULL AND K IS NOT NULL AND X IS NOT NULL
          AND Y IS NOT NULL AND Z IS NOT NULL
        ORDER BY ABS(X) ASC, Y ASC LIMIT ?"""
    # Close read-only reference database handles explicitly on Windows too.
    with closing(sqlite3.connect(database)) as conn:
        rows = [(float(r),int(k),int(x),int(y),int(z)) for r,k,x,y,z in
                conn.execute(sql,(max_points,)).fetchall()]
    expected, colors, metadata = python_reference(source, rows)
    response = subprocess.run([str(executable),str(database),str(max_points)],
                              check=True,capture_output=True,text=True)
    native = [line.split("\t") for line in response.stdout.splitlines()]
    assert len(native) == len(expected)
    for i,(fields,position,colour,info) in enumerate(zip(native,expected,colors,metadata)):
        assert tuple(map(int,fields[:4])) == tuple(info[k] for k in ("X","Y","Z","K")),i
        for j,(actual,value) in enumerate(zip(map(float,fields[4:7]),
              (info["PlotX"],info["PlotY"],info["PlotZ"]))):
            assert math.isclose(actual,float(value),rel_tol=1e-13,abs_tol=1e-12),(i,j,actual,value)
            assert np.float32(actual) == position[j],(i,j,actual,position[j])
        for actual,value in zip(map(int,fields[7:]),colour):
            assert abs(actual/255.0-float(value)) <= 0.501/255.0+1e-6
    return len(native)


def main():
    source = Path(sys.argv[1])
    exe = Path(sys.argv[2])
    digest = hashlib.sha256(source.read_bytes()).hexdigest()
    assert digest == "201a243dae1459bb8d70222787eed2bec2e1b67f05df08b63ba7dc6e129abfd9"
    small = [(5,-4,-3),(-5,4,4),(5,-3,-3),(-5,3,4),
             (11,-10,-7),(-11,10,8),(12,-11,-8),(-12,11,9),
             (5,4,-3)]  # Original Python skips the final unsupported sign pair.
    count1 = test(source,exe,small,30_000_000)
    count2 = test(source,exe,small,4)  # Test the original SQL ordering and LIMIT.
    x = 10**18 + 2
    huge = [(x,-10**18,-1),(x,-(10**18+1),-1),
            (-x,10**18,1),(-x,10**18+1,1)]
    count3 = test(source,exe,huge,30_000_000)
    # SQLite REAL -> column_text truncates to ~15 digits. Python sqlite3
    # returns the original double and safe_float(str(double)) round-trips it.
    # These two ratios must remain distinguishable in the legacy float map.
    x = 12345678901234567
    precision = [(x,-10**16,-1),(x,-(10**16+2),-1),
                 (-x,10**16,1),(-x,10**16+2,1)]
    count4 = test(source,exe,precision,30_000_000)
    count5 = test_historical_database(source,exe,Path(sys.argv[3]),512)
    print(f"PASS: unchanged original Python AST vs native C++: "
          f"{count1}+{count2}+{count3}+{count4}+{count5} records, "
          "synthetic and historical SQLite/LIMIT/projection/colors")


if __name__ == "__main__":
    main()
