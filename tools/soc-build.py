#!/usr/bin/env python3
"""Compile an SDK application or the ROM bootloader.

Requires a RISC-V gcc with the rv32im/ilp32 multilib. When the compiler is
absent the process exits 2 and does not reuse any previously generated image.
"""

from __future__ import annotations

import argparse
import json
import os
import shutil
import subprocess
import sys
from pathlib import Path
from soc_toolchain import managed_gcc

ROOT = Path(__file__).resolve().parents[1]
SDK = ROOT / "sdk"
TOOLS = ROOT / "tools"

MARCH = ["-march=rv32im_zicsr", "-mabi=ilp32"]
CFLAGS = MARCH + [
    "-mcmodel=medany",
    "-ffreestanding",
    "-fno-builtin",
    "-O2",
    "-g",
    "-Wall",
    "-Wextra",
    "-ffunction-sections",
    "-fdata-sections",
    "-nostdlib",
    "-nostartfiles",
]


def find_gcc(explicit: str | None) -> str | None:
    if explicit:
        candidate = explicit + "gcc" if explicit.endswith("-") else explicit
        return candidate if shutil.which(candidate) or Path(candidate).is_file() else None
    env = os.environ.get("SOC_CROSS_COMPILE")
    if env is not None:
        candidate = env + "gcc" if env.endswith("-") else env
        return candidate if shutil.which(candidate) or Path(candidate).is_file() else None
    try:
        managed = managed_gcc()
        if managed.is_file():
            return str(managed)
    except ValueError:
        pass
    for name in ("riscv-none-elf-gcc", "riscv64-unknown-elf-gcc"):
        found = shutil.which(name)
        if found:
            return found
    for candidate in (
        Path(r"E:\Xillinx\2025.1\gnu\riscv\nt\riscv64-unknown-elf\bin\riscv64-unknown-elf-gcc.exe"),
        Path(r"C:\Espressif\tools\riscv32-esp-elf\esp-14.2.0_20260121\riscv32-esp-elf\bin\riscv32-esp-elf-gcc.exe"),
    ):
        if candidate.is_file():
            return str(candidate)
    return None


def run(cmd: list[str]) -> None:
    print("+", " ".join(cmd))
    result = subprocess.run(cmd)
    if result.returncode != 0:
        raise SystemExit(result.returncode)


APP_SUFFIXES = {".c", ".cc", ".cpp", ".cxx", ".S", ".s"}
CXX_SUFFIXES = {".cc", ".cpp", ".cxx"}


def application_sources(project: Path, config: dict) -> list[Path]:
    """Application files only. An explicit sources list is used as written.

    Otherwise every C, C++, and assembly file under src/ is compiled, plus
    main.c at the project root when that older layout is still present.
    """
    listed = config.get("sources")
    if listed:
        return [project / item for item in listed]
    found: list[Path] = []
    root_main = project / "main.c"
    if root_main.is_file():
        found.append(root_main)
    src = project / "src"
    if src.is_dir():
        for path in sorted(src.rglob("*")):
            if not path.is_file() or path.suffix not in APP_SUFFIXES:
                continue
            relative = path.relative_to(src)
            if "build" in relative.parts:
                continue
            found.append(path)
    if not found:
        raise SystemExit(f"soc-build: no application sources in {project}")
    return found


def collect_sources(project: Path, config: dict) -> list[Path]:
    sources = [
        SDK / "src" / "soc.c",
        SDK / "src" / "uart.c",
        SDK / "src" / "gpio.c",
        SDK / "src" / "spi.c",
        SDK / "src" / "timer.c",
        SDK / "src" / "pin.c",
        SDK / "src" / "pin_table.c",
        SDK / "startup" / "crt0.S",
    ]
    sources.extend(application_sources(project, config))
    for path in sources:
        if not path.is_file():
            raise SystemExit(f"soc-build: missing source {path}")
    return sources


def main() -> int:
    parser = argparse.ArgumentParser(description="Build a SoC application")
    parser.add_argument("--project", required=True, help="directory containing soc.json")
    parser.add_argument("--cross", help="toolchain prefix, for example riscv-none-elf-")
    parser.add_argument("--clean", action="store_true")
    args = parser.parse_args()

    project = Path(args.project).resolve()
    config_path = project / "soc.json"
    if not config_path.is_file():
        print(f"soc-build: missing {config_path}", file=sys.stderr)
        return 2
    config = json.loads(config_path.read_text(encoding="utf-8"))
    board = config.get("board", "kv260")
    boot = config.get("boot", "sd")
    if board not in ("kv260", "asic"):
        print(f"soc-build: unknown board {board}", file=sys.stderr)
        return 2
    if boot not in ("sd", "rom"):
        print(f"soc-build: unknown boot mode {boot}", file=sys.stderr)
        return 2

    build_dir = project / "build"
    if args.clean:
        if build_dir.exists():
            shutil.rmtree(build_dir)
        print(f"soc-build: cleaned {build_dir}")
        return 0

    gcc = find_gcc(args.cross)
    if gcc is None:
        print(
            "soc-build: BLOCKED no RISC-V gcc found. "
            "Install riscv-none-elf-gcc with -march=rv32im_zicsr -mabi=ilp32 "
            "or run python tools/soc-toolchain.py install, or set SOC_CROSS_COMPILE.",
            file=sys.stderr,
        )
        return 2
    prefix = gcc[: -len("gcc")] if gcc.endswith("gcc") else gcc[: -len("gcc.exe")]
    objcopy = prefix + "objcopy"
    objdump = prefix + "objdump"
    size = prefix + "size"

    build_dir.mkdir(parents=True, exist_ok=True)
    link = SDK / "linker" / ("link_rom.ld" if boot == "rom" else "link_app.ld")
    includes = [
        "-I", str(SDK / "include"),
        "-I", str(SDK / "bsp" / board),
        "-I", str(ROOT / "bootloader" / "include"),
    ]
    if (project / "inc").is_dir():
        includes.extend(["-I", str(project / "inc")])
    sources = collect_sources(project, config)
    cxx_flags: list[str] = []
    if any(item.suffix in CXX_SUFFIXES for item in sources):
        cxx_flags = [
            "-fno-exceptions",
            "-fno-rtti",
            "-fno-threadsafe-statics",
            "-fno-use-cxa-atexit",
        ]
    elf = build_dir / "firmware.elf"
    link_cmd = [
        gcc, *CFLAGS, *cxx_flags, *includes,
        "-T", str(link),
        "-Wl,--gc-sections",
        "-Wl,-Map," + str(build_dir / "firmware.map"),
        "-o", str(elf),
        *[str(item) for item in sources],
        "-lgcc",
    ]
    run(link_cmd)
    run([objcopy, "-O", "binary", str(elf), str(build_dir / "firmware.bin")])
    dis = build_dir / "firmware.dis"
    with dis.open("w", encoding="utf-8") as handle:
        result = subprocess.run([objdump, "-d", str(elf)], stdout=handle)
        if result.returncode != 0:
            return result.returncode
    if shutil.which(size) or Path(size).is_file():
        run([size, str(elf)])
    text = dis.read_text(encoding="utf-8", errors="replace")
    if "fcsr" in text:
        print("soc-build: disassembly contains fcsr, which this core rejects", file=sys.stderr)
        return 1
    if boot == "sd":
        image_tool = TOOLS / "soc-image.py"
        run([
            sys.executable, str(image_tool), "pack",
            "--elf", str(elf),
            "--bin", str(build_dir / "firmware.bin"),
            "--board", board,
            "--output", str(build_dir / "firmware.img"),
        ])
    print(f"soc-build: {elf}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
