#!/usr/bin/env python3
"""Pack or check a version-2 MCUB firmware image."""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import mcub  # noqa: E402


BOARDS = {
    "kv260": mcub.SOC_KV260,
    "asic": mcub.SOC_ASIC,
}


def build(args: argparse.Namespace) -> int:
    elf_path = Path(args.elf)
    bin_path = Path(args.bin)
    elf = elf_path.read_bytes()
    payload = bin_path.read_bytes()
    try:
        entry, load, span = mcub.parse_elf32(elf)
    except mcub.ImageError as exc:
        print(f"soc-image: {exc}", file=sys.stderr)
        return 1
    if load != mcub.APP_BASE:
        print("soc-image: ELF load address is not 0x20000000", file=sys.stderr)
        return 1
    if len(payload) != span:
        print(
            f"soc-image: binary length {len(payload)} does not match ELF span {span}",
            file=sys.stderr,
        )
        return 1
    if len(payload) == 0 or (len(payload) & 3) != 0:
        print("soc-image: binary length must be a positive multiple of 4", file=sys.stderr)
        return 1
    try:
        image = mcub.pack_image(payload, entry, load, BOARDS[args.board])
    except mcub.ImageError as exc:
        print(f"soc-image: {exc}", file=sys.stderr)
        return 1
    out = Path(args.output)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_bytes(image)
    print(f"soc-image: wrote {out} entry=0x{entry:08x} bytes={len(payload)}")
    return 0


def verify(args: argparse.Namespace) -> int:
    blob = Path(args.image).read_bytes()
    expect = BOARDS[args.board] if args.board else None
    try:
        view = mcub.parse_image(blob, expect)
    except mcub.ImageError as exc:
        print(f"soc-image: {exc}", file=sys.stderr)
        return 1
    print(
        "soc-image: ok "
        f"entry=0x{view.entry:08x} load=0x{view.load:08x} "
        f"length={view.length} crc=0x{view.crc32:08x} soc=0x{view.soc_id:08x}"
    )
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description="Build or verify a MCUB firmware image")
    sub = parser.add_subparsers(dest="command", required=True)

    pack = sub.add_parser("pack")
    pack.add_argument("--elf", required=True)
    pack.add_argument("--bin", required=True)
    pack.add_argument("--board", required=True, choices=sorted(BOARDS))
    pack.add_argument("--output", required=True)
    pack.set_defaults(func=build)

    check = sub.add_parser("verify")
    check.add_argument("--image", required=True)
    check.add_argument("--board", choices=sorted(BOARDS))
    check.set_defaults(func=verify)

    args = parser.parse_args()
    return args.func(args)


if __name__ == "__main__":
    raise SystemExit(main())
