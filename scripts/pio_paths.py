"""Resolve standalone test tools from the same project-local cache as PlatformIO."""
import os
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def toolchain_directory():
    core = Path(os.environ.get('PLATFORMIO_CORE_DIR', ROOT / '.pio-core')).expanduser()
    packages = Path(os.environ.get('PLATFORMIO_PACKAGES_DIR', core / 'packages')).expanduser()
    if not packages.is_absolute():
        packages = ROOT / packages
    return packages / 'toolchain-xtensa-esp-elf' / 'bin'
