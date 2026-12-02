"""MCUB version-2 image layout shared by soc-image and the host tests.

The byte layout matches bootloader/include/mcub.h and
docs/analysis/04-sd-boot-design.md.
"""

from __future__ import annotations

import struct
from dataclasses import dataclass

MAGIC = 0x4255434D
VERSION = 2
HEADER_SIZE = 64
FLAG_CRC = 1
SOC_KV260 = 0x4B563236
SOC_ASIC = 0x41534943
APP_BASE = 0x20000000
APP_LIMIT = 0x0001C000
BOOT_LBA = 64
CARD_SIGNATURE = b"MCUB-CARD"

EM_RISCV = 243


def crc32(data: bytes) -> int:
    crc = 0xFFFFFFFF
    for byte in data:
        crc ^= byte
        for _ in range(8):
            if crc & 1:
                crc = (crc >> 1) ^ 0xEDB88320
            else:
                crc >>= 1
    return crc ^ 0xFFFFFFFF


def crc7(data: bytes) -> int:
    crc = 0
    for byte in data:
        for _ in range(8):
            crc = (crc << 1) & 0xFF
            if (byte ^ crc) & 0x80:
                crc ^= 0x09
            byte = (byte << 1) & 0xFF
    return ((crc << 1) | 0x01) & 0xFF


@dataclass
class ImageView:
    entry: int
    load: int
    length: int
    crc32: int
    soc_id: int
    version: int
    flags: int


class ImageError(Exception):
    def __init__(self, code: str, message: str):
        super().__init__(message)
        self.code = code


def _u32(blob: bytes, offset: int) -> int:
    return struct.unpack_from("<I", blob, offset)[0]


def pack_image(payload: bytes, entry: int, load: int, soc_id: int) -> bytes:
    if len(payload) == 0 or (len(payload) & 3) != 0:
        raise ImageError("size", "payload length must be a positive multiple of 4")
    if len(payload) > APP_LIMIT:
        raise ImageError("size", "payload exceeds SRAM")
    if load != APP_BASE:
        raise ImageError("range", "load address must be the SRAM application base")
    if entry < load or entry >= load + len(payload) or (entry & 3) != 0:
        raise ImageError("entry", "entry point is outside the payload")
    digest = crc32(payload)
    header = struct.pack(
        "<IIIIIIII",
        MAGIC,
        entry,
        load,
        len(payload),
        VERSION,
        soc_id,
        FLAG_CRC,
        digest,
    )
    header += b"\x00" * (HEADER_SIZE - len(header))
    return header + payload


def parse_image(blob: bytes, expect_soc: int | None = None) -> ImageView:
    if len(blob) < HEADER_SIZE:
        raise ImageError("truncated", "image is shorter than the header")
    magic = _u32(blob, 0)
    entry = _u32(blob, 4)
    load = _u32(blob, 8)
    length = _u32(blob, 12)
    version = _u32(blob, 16)
    soc_id = _u32(blob, 20)
    flags = _u32(blob, 24)
    expect_crc = _u32(blob, 28)
    if magic != MAGIC:
        raise ImageError("magic", "invalid magic")
    if version != VERSION:
        raise ImageError("version", "unsupported header version")
    if expect_soc is not None and soc_id != expect_soc:
        raise ImageError("soc", "SoC identifier does not match the selected board")
    if (flags & FLAG_CRC) == 0:
        raise ImageError("flags", "CRC flag is required")
    if length == 0 or (length & 3) != 0 or length > APP_LIMIT:
        raise ImageError("size", "payload does not fit in SRAM")
    if len(blob) < HEADER_SIZE + length:
        raise ImageError("truncated", "image is shorter than the declared payload")
    app_end = APP_BASE + APP_LIMIT
    if load < APP_BASE or load >= app_end or length > app_end - load:
        raise ImageError("range", "payload is outside the application SRAM window")
    if (entry & 3) != 0 or entry < load or entry >= load + length:
        raise ImageError("entry", "entry point is outside the payload")
    payload = blob[HEADER_SIZE:HEADER_SIZE + length]
    digest = crc32(payload)
    if digest != expect_crc:
        raise ImageError("crc", "CRC mismatch")
    return ImageView(entry, load, length, digest, soc_id, version, flags)


def parse_elf32(blob: bytes) -> tuple[int, int, int]:
    """Return (entry, load_address, contiguous_file_span)."""
    if len(blob) < 52 or blob[:4] != b"\x7fELF":
        raise ImageError("elf", "not an ELF file")
    if blob[4] != 1 or blob[5] != 1:
        raise ImageError("elf", "ELF must be 32-bit little-endian")
    machine = struct.unpack_from("<H", blob, 18)[0]
    if machine != EM_RISCV:
        raise ImageError("elf", "ELF machine is not RISC-V")
    entry, phoff = struct.unpack_from("<II", blob, 24)
    phentsize, phnum = struct.unpack_from("<HH", blob, 42)
    if phentsize < 32 or phnum == 0:
        raise ImageError("elf", "ELF has no program headers")
    loads = []
    for index in range(phnum):
        off = phoff + index * phentsize
        if off + 32 > len(blob):
            raise ImageError("elf", "program header is truncated")
        p_type, p_offset, p_vaddr, _paddr, p_filesz, p_memsz = struct.unpack_from(
            "<IIIIII", blob, off
        )
        if p_type != 1 or p_filesz == 0:
            continue
        if p_offset + p_filesz > len(blob):
            raise ImageError("elf", "load segment is outside the file")
        loads.append((p_vaddr, p_offset, p_filesz, p_memsz))
    if not loads:
        raise ImageError("elf", "ELF has no loadable segment")
    load = min(item[0] for item in loads)
    end = max(item[0] + item[2] for item in loads)
    for vaddr, _offset, filesz, memsz in loads:
        if vaddr < APP_BASE or vaddr + memsz > APP_BASE + APP_LIMIT:
            raise ImageError("range", "ELF segment is outside the application SRAM window")
        if filesz > memsz:
            raise ImageError("elf", "file size exceeds memory size")
    if entry < load or entry >= end or (entry & 3) != 0:
        raise ImageError("entry", "ELF entry is outside the loadable image")
    return entry, load, end - load
