#!/usr/bin/env python3
"""Compare deterministic gameplay snapshots against the verified baseline."""
import difflib
from pathlib import Path
import subprocess
import sys

actual = subprocess.check_output([sys.argv[1]], text=True)
expected = Path(sys.argv[2]).read_text(encoding="utf-8")
if actual != expected:
    sys.stderr.writelines(difflib.unified_diff(
        expected.splitlines(keepends=True), actual.splitlines(keepends=True),
        fromfile="original gameplay", tofile="current gameplay",
    ))
    sys.exit(1)
print(f"PASS: {len(actual.splitlines())} deterministic gameplay snapshots match.")
