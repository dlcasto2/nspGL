#!/usr/bin/env python3
"""Run the actual browser/QuickJS/WebGL binding and verify its pass marker."""
import os
from pathlib import Path
import subprocess
root = Path(__file__).resolve().parent.parent
env = dict(os.environ, NSPGL_FRAMES="3")
result = subprocess.run([str(root / "build/nspgl-host"), str(root / "test/webgl2.html")], env=env, capture_output=True, text=True)
output = result.stdout + result.stderr
print(output, end="")
if result.returncode or "[ERR]" in output or "WEBGL2 PASS" not in output:
    raise SystemExit("WebGL2 integration failed")
