#!/usr/bin/env python3
"""Read-only SHA-256 verification of the standalone source bundle."""
import hashlib
import json
from pathlib import Path
import sys

project = Path(__file__).resolve().parent.parent
manifest = json.loads((project / "SOURCE_MANIFEST.json").read_text(encoding="utf-8"))
errors = []
for relative, expected in manifest["files_sha256"].items():
    try:
        actual = hashlib.sha256((project / relative).read_bytes()).hexdigest()
    except OSError as error:
        errors.append(f"MISSING {relative}: {error}")
        continue
    if actual != expected:
        errors.append(f"DIFFERENT {relative}: {actual} != {expected}")
for error in errors:
    print(error, file=sys.stderr)
if errors:
    raise SystemExit(1)
print(f"Verified {len(manifest['files_sha256'])} source/documentation/example files (SHA-256).")
