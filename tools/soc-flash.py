#!/usr/bin/env python3
"""Write a MCUB image to a dedicated firmware card.

Physical disks are refused unless --allow-physical is passed together with
--confirm. Host tests use a file-backed device and never pass that flag.
The Kria/Zynq system card is refused when its boot strings are visible.
"""

from __future__ import annotations

import argparse
import ctypes
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import mcub  # noqa: E402

SECTOR = 512
MAX_BYTES = 32 * 1024 * 1024 * 1024
KRIA_MARKERS = (b"BOOT.BIN", b"Kria", b"ubuntu")


class FlashError(Exception):
    pass


def is_physical(device: str) -> bool:
    text = device.replace("/", "\\").lower()
    if text.startswith("\\\\.\\"):
        return True
    lower = device.lower()
    return lower.startswith("/dev/sd") or lower.startswith("/dev/nvme") or lower.startswith("/dev/mmc")


def looks_like_kria(blob: bytes) -> bool:
    window = blob[: 2 * 1024 * 1024]
    return any(marker in window for marker in KRIA_MARKERS)


def read_device(path: Path) -> bytearray:
    if not path.is_file():
        raise FlashError(f"device file does not exist: {path}")
    data = bytearray(path.read_bytes())
    if len(data) > MAX_BYTES:
        raise FlashError("device is larger than 32 GiB and is refused")
    return data


def signature_sector(soc_id: int) -> bytes:
    sector = bytearray(SECTOR)
    sector[: len(mcub.CARD_SIGNATURE)] = mcub.CARD_SIGNATURE
    sector[16:20] = soc_id.to_bytes(4, "little")
    sector[20:24] = mcub.BOOT_LBA.to_bytes(4, "little")
    return bytes(sector)


def list_removable() -> list[str]:
    if sys.platform != "win32":
        return []
    kernel = ctypes.windll.kernel32
    buf = ctypes.create_unicode_buffer(256)
    length = kernel.GetLogicalDriveStringsW(len(buf), buf)
    if length == 0:
        return []
    blob = ctypes.string_at(ctypes.addressof(buf), length * 2)
    text = blob.decode("utf-16-le", errors="ignore")
    for item in text.split("\x00"):
        if not item:
            continue
        kind = kernel.GetDriveTypeW(item)
        if kind == 2:  # DRIVE_REMOVABLE
            drives.append(item)
    return drives


def flash(args: argparse.Namespace) -> int:
    device = args.device
    if args.confirm != device:
        print("soc-flash: --confirm must exactly match --device", file=sys.stderr)
        return 1
    if is_physical(device) and not args.allow_physical:
        print("soc-flash: physical disks are refused without --allow-physical", file=sys.stderr)
        return 1
    path = Path(device)
    try:
        disk = read_device(path)
    except FlashError as exc:
        print(f"soc-flash: {exc}", file=sys.stderr)
        return 1
    if looks_like_kria(disk):
        print("soc-flash: device looks like a Kria/Ubuntu system card; write refused", file=sys.stderr)
        return 1
    image = Path(args.image).read_bytes()
    try:
        mcub.parse_image(image, None if args.board is None else {"kv260": mcub.SOC_KV260, "asic": mcub.SOC_ASIC}[args.board])
    except mcub.ImageError as exc:
        print(f"soc-flash: image rejected: {exc}", file=sys.stderr)
        return 1
    sig = disk[:SECTOR]
    has_sig = sig.startswith(mcub.CARD_SIGNATURE)
    if not has_sig and not args.initialize:
        print("soc-flash: LBA 0 is not an MCUB-CARD signature; pass --initialize to format a blank file", file=sys.stderr)
        return 1
    offset = mcub.BOOT_LBA * SECTOR
    end = offset + len(image)
    if end > len(disk):
        print("soc-flash: image does not fit in the device file", file=sys.stderr)
        return 1
    if args.initialize:
        disk[:SECTOR] = signature_sector(mcub.SOC_KV260 if args.board in (None, "kv260") else mcub.SOC_ASIC)
    disk[offset:end] = image
    path.write_bytes(disk)
    written = path.read_bytes()
    if written[offset:end] != image:
        print("soc-flash: read-back mismatch", file=sys.stderr)
        return 1
    try:
        mcub.parse_image(written[offset:end])
    except mcub.ImageError as exc:
        print(f"soc-flash: read-back image is invalid: {exc}", file=sys.stderr)
        return 1
    print(f"soc-flash: verified {len(image)} bytes at LBA {mcub.BOOT_LBA} on {path}")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description="Flash a firmware image to a file-backed or explicit disk")
    parser.add_argument("--list", action="store_true", help="list removable Windows drives and exit")
    parser.add_argument("--device", help="file path, or a physical device when --allow-physical is set")
    parser.add_argument("--confirm", help="must exactly equal --device")
    parser.add_argument("--image")
    parser.add_argument("--board", choices=("kv260", "asic"))
    parser.add_argument("--initialize", action="store_true")
    parser.add_argument("--allow-physical", action="store_true")
    args = parser.parse_args()
    if args.list:
        found = list_removable()
        if not found:
            print("soc-flash: no removable drives reported")
        for item in found:
            print(item)
        return 0
    if not args.device or not args.confirm or not args.image:
        print("soc-flash: --device, --confirm, and --image are required", file=sys.stderr)
        return 2
    return flash(args)


if __name__ == "__main__":
    raise SystemExit(main())
