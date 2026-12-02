"""Managed xPack toolchain. No administrator rights or PATH changes required."""
from __future__ import annotations

import hashlib
import os
import platform
import shutil
import subprocess
import tarfile
import tempfile
import urllib.request
import zipfile
from pathlib import Path

VERSION = "14.2.0-3"
BASE_URL = f"https://github.com/xpack-dev-tools/riscv-none-elf-gcc-xpack/releases/download/v{VERSION}"
# From upstream package.json, tag v14.2.0-3.1.
HASHES = {
    "win32-x64": "9bb15efdeca256532c4a83ce6462c7dc1f9cfebe1f1f43d581b2ad7d077209b6",
    "linux-x64": "f574415b63f12b09bdd3475223ab492a465d23810646c90c13a4c3b676c83503",
    "linux-arm64": "0c0551986e30174af55f245e1c3a86c45233fc793bf36586567f266ada6fdd98",
    "darwin-x64": "8a6e699f12876152d6386e777675d94529ccc21a57224a69d973f676949a1687",
    "darwin-arm64": "e76e86b8c500f8e92b3b4ff7b0444cfbf3b218515f322929e0744ec3b9ed80a8",
}


def host_key() -> str:
    system = {"Windows": "win32", "Linux": "linux", "Darwin": "darwin"}.get(platform.system())
    arch = {"amd64": "x64", "x86_64": "x64", "aarch64": "arm64", "arm64": "arm64"}.get(platform.machine().lower())
    key = f"{system}-{arch}"
    if key not in HASHES:
        raise ValueError(f"Unsupported host: {platform.system()} {platform.machine()}; configure an existing compiler instead.")
    return key


def install_dir() -> Path:
    base = Path(os.environ.get("SOC_TOOLCHAIN_HOME", str(Path.home() / ".soc" / "toolchains")))
    return base / f"xpack-{VERSION}-{host_key()}"


def managed_gcc() -> Path:
    suffix = ".exe" if platform.system() == "Windows" else ""
    return install_dir() / f"xpack-riscv-none-elf-gcc-{VERSION}" / "bin" / f"riscv-none-elf-gcc{suffix}"


def validate(gcc: Path) -> None:
    prefix = str(gcc).removesuffix(".exe").removesuffix("gcc")
    suffix = ".exe" if gcc.suffix == ".exe" else ""
    for name in ("gcc", "objcopy", "objdump", "size"):
        if not Path(prefix + name + suffix).is_file():
            raise ValueError(f"Incomplete toolchain: missing {name}")
    with tempfile.TemporaryDirectory(prefix="soc-probe-") as tmp:
        source = Path(tmp) / "probe.c"
        source.write_text("int _start(void) { return 0; }\n", encoding="utf-8")
        result = subprocess.run([
            str(gcc), "-march=rv32im_zicsr", "-mabi=ilp32", "-nostdlib",
            str(source), "-o", str(Path(tmp) / "probe.elf"), "-lgcc",
        ], capture_output=True, text=True, timeout=60)
        if result.returncode:
            raise ValueError("Toolchain cannot link rv32im_zicsr/ilp32: " + result.stderr)


def verify(archive: Path, expected: str) -> None:
    digest = hashlib.sha256()
    with archive.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    if digest.hexdigest() != expected:
        raise ValueError("Toolchain SHA-256 mismatch; installation cancelled.")


def extract(archive: Path, destination: Path) -> None:
    def safe(name: str) -> None:
        normalized = name.replace("\\", "/")
        if normalized.startswith("/") or ":" in normalized or ".." in normalized.split("/"):
            raise ValueError("Unsafe archive path")
    if zipfile.is_zipfile(archive):
        with zipfile.ZipFile(archive) as package:
            for member in package.infolist():
                safe(member.filename)
                if (member.external_attr >> 16) & 0o170000 == 0o120000:
                    raise ValueError("Archive symlinks are unsupported")
            package.extractall(destination)
    else:
        with tarfile.open(archive) as package:
            if not hasattr(tarfile, "data_filter"):
                raise ValueError("Safe tar installation requires Python 3.12+ (or a Python with tarfile.data_filter).")
            for member in package.getmembers():
                safe(member.name)
            package.extractall(destination, filter="data")


def install(archive: Path | None = None) -> Path:
    target = install_dir()
    gcc = managed_gcc()
    if target.exists():
        validate(gcc)
        return gcc
    target.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix=".soc-install-", dir=target.parent) as tmp:
        stage = Path(tmp)
        if archive is None:
            extension = "zip" if host_key().startswith("win32") else "tar.gz"
            name = f"xpack-riscv-none-elf-gcc-{VERSION}-{host_key()}.{extension}"
            archive = stage / name
            print(f"Downloading {name} (several hundred MB)...", flush=True)
            with urllib.request.urlopen(f"{BASE_URL}/{name}", timeout=60) as response, archive.open("wb") as output:
                shutil.copyfileobj(response, output)
        verify(archive, HASHES[host_key()])
        payload = stage / "payload"
        payload.mkdir()
        extract(archive, payload)
        validate(payload / gcc.relative_to(target))
        payload.rename(target)
    return gcc
