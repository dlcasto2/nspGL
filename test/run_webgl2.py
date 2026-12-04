#!/usr/bin/env python3
"""Run the actual browser/QuickJS/WebGL binding and verify its pass marker."""
import os
from pathlib import Path
import subprocess
root = Path(__file__).resolve().parent.parent
env = dict(os.environ, NSPGL_FRAMES="3")
for page, marker in [("webgl2.html", "WEBGL2 PASS"),
                     ("webgl2_extended.html", "WEBGL2 EXTENDED PASS"),
                     ("webgl2_ubo.html", "WEBGL2 UBO PASS"),
                     ("webgl2_matrix.html", "WEBGL2 MATRIX PASS"),
                     ("webgl2_feedback.html", "WEBGL2 FEEDBACK PASS"),
                     ("webgl_review_regressions.html", "WEBGL REVIEW REGRESSIONS PASS")]:
    result = subprocess.run([str(root / "build/nspgl-host"), str(root / "test" / page)],
                            env=env, capture_output=True, text=True)
    output = result.stdout + result.stderr
    print(output, end="")
    if result.returncode or "[ERR]" in output or marker not in output:
        raise SystemExit(f"WebGL2 integration failed: {page}")
