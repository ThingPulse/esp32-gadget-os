#!/usr/bin/env python3
"""Verify startup progress is reported before each service, including failures."""
from pathlib import Path
import os
import subprocess
import tempfile

root = Path(__file__).resolve().parent.parent
with tempfile.TemporaryDirectory(prefix="startup-test-") as temporary:
    binary = Path(temporary) / "regression"
    subprocess.run([
        os.environ.get("CXX", "c++"), "-std=c++14", "-Wall", "-Wextra", "-Werror",
        "-I", str(root / "include"), str(root / "test/startup/regression.cpp"), str(root / "src/ServiceRegistry.cpp"),
        "-o", str(binary),
    ], check=True)
    subprocess.run([str(binary)], check=True, timeout=10)
