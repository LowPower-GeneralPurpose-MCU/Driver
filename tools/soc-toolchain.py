#!/usr/bin/env python3
"""Install or inspect the pinned toolchain, including offline archives."""
import argparse
import importlib.util
import sys
import subprocess
import tarfile
import zipfile
from pathlib import Path
from soc_toolchain import install, managed_gcc, validate


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=["install", "check", "resolve"])
    parser.add_argument("--cross", help="Existing compiler path or prefix")
    parser.add_argument("--archive", type=Path, help="Official archive for this host; SHA-256 is still checked")
    args = parser.parse_args()
    try:
        if args.action == "resolve":
            spec = importlib.util.spec_from_file_location("soc_build", Path(__file__).with_name("soc-build.py"))
            module = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(module)
            found = module.find_gcc(args.cross)
            if not found:
                raise ValueError("No RISC-V compiler found. Run SoC: Install Toolchain.")
            import shutil
            gcc = Path(shutil.which(found) or found)
        else:
            gcc = install(args.archive) if args.action == "install" else managed_gcc()
        validate(gcc)
        print(gcc)
        return 0
    except (OSError, ValueError, RuntimeError, subprocess.SubprocessError, tarfile.TarError, zipfile.BadZipFile) as error:
        print(f"soc-toolchain: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
