#!/usr/bin/env python3
"""Check battery voltage conversion, gauge/charger decoding, and invalid readings."""
from pathlib import Path
import os
import subprocess
import tempfile

root = Path(__file__).resolve().parent.parent
with tempfile.TemporaryDirectory(prefix="battery-test-") as temporary:
    binary = Path(temporary) / "regression"
    subprocess.run([
        os.environ.get("CXX", "c++"), "-std=c++14", "-Wall", "-Wextra", "-Werror",
        "-I", str(root / "include"), str(root / "test/battery/regression.cpp"),
        "-o", str(binary),
    ], check=True)
    subprocess.run([str(binary)], check=True, timeout=10)

    charger = Path(temporary) / "charger"
    subprocess.run([
        os.environ.get("CXX", "c++"), "-std=c++14", "-Wall", "-Wextra", "-Werror",
        "-I", str(root / "include"), str(root / "test/power/charger_regression.cpp"),
        str(root / "src/services/ChargerStatus.cpp"), "-o", str(charger),
    ], check=True)
    subprocess.run([str(charger)], check=True, timeout=10)
