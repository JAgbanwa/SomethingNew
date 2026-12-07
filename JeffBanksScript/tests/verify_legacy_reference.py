#!/usr/bin/env python3
"""Protect byte-level source fidelity and ensure Python reference is VIEWER ONLY."""
import ast
import hashlib
from pathlib import Path
import sys

root = Path(__file__).resolve().parent.parent
source = (root / "legacy" / "3dlatticeplot_3.py").read_bytes()
manifest_text = (root / "legacy" / "REFERENCE_SHA256.txt").read_text(encoding="utf-8")
sha = hashlib.sha256(source).hexdigest()
assert sha == "201a243dae1459bb8d70222787eed2bec2e1b67f05df08b63ba7dc6e129abfd9", "uploaded Python reference bytes changed"
assert sha in manifest_text, "legacy reference hash manifest inconsistent"
functions = {item.name for item in ast.parse(source).body if isinstance(item, (ast.FunctionDef, ast.AsyncFunctionDef))}
assert {"load_rows", "build_3d_points", "show_viewer", "main"} <= functions, "reference viewer functions absent"
assert "CalculateZTest" not in functions, "the reference now unexpectedly contains a scan-root function"
scanner = (root / "src" / "scanner_batch.cpp").read_text(encoding="utf-8")
assert 'value=="legacy-original" || value=="pottus-loop"' in scanner, "CLI aliases missing"
print("Legacy original Python bytes and scanner CLI aliases verified; Python contains no CalculateZTest.")
