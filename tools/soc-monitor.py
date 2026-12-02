#!/usr/bin/env python3
"""UART monitor. Default 115200 8N1. Does not reset the SoC."""

from __future__ import annotations

import argparse
import ctypes
import sys
import time


def open_windows(port: str, baud: int):
    from ctypes import wintypes

    kernel = ctypes.windll.kernel32
    path = "\\\\.\\" + port if not port.startswith("\\\\.\\") else port
    handle = kernel.CreateFileW(
        path, 0x80000000 | 0x40000000, 0, None, 3, 0, None
    )
    if handle == wintypes.HANDLE(-1).value or handle == 0xFFFFFFFF:
        raise OSError(f"cannot open {port}")

    class DCB(ctypes.Structure):
        _fields_ = [
            ("DCBlength", ctypes.c_uint32),
            ("BaudRate", ctypes.c_uint32),
            ("flags", ctypes.c_uint32),
            ("wReserved", ctypes.c_uint16),
            ("XonLim", ctypes.c_uint16),
            ("XoffLim", ctypes.c_uint16),
            ("ByteSize", ctypes.c_uint8),
            ("Parity", ctypes.c_uint8),
            ("StopBits", ctypes.c_uint8),
            ("XonChar", ctypes.c_char),
            ("XoffChar", ctypes.c_char),
            ("ErrorChar", ctypes.c_char),
            ("EofChar", ctypes.c_char),
            ("EvtChar", ctypes.c_char),
            ("wReserved1", ctypes.c_uint16),
        ]

    dcb = DCB()
    dcb.DCBlength = ctypes.sizeof(DCB)
    if not kernel.GetCommState(handle, ctypes.byref(dcb)):
        kernel.CloseHandle(handle)
        raise OSError(f"cannot read state of {port}")
    dcb.BaudRate = baud
    dcb.ByteSize = 8
    dcb.Parity = 0
    dcb.StopBits = 0
    dcb.flags = 1  # binary
    if not kernel.SetCommState(handle, ctypes.byref(dcb)):
        kernel.CloseHandle(handle)
        raise OSError(f"cannot configure {port}")

    class COMMTIMEOUTS(ctypes.Structure):
        _fields_ = [
            ("ReadIntervalTimeout", ctypes.c_uint32),
            ("ReadTotalTimeoutMultiplier", ctypes.c_uint32),
            ("ReadTotalTimeoutConstant", ctypes.c_uint32),
            ("WriteTotalTimeoutMultiplier", ctypes.c_uint32),
            ("WriteTotalTimeoutConstant", ctypes.c_uint32),
        ]

    timeouts = COMMTIMEOUTS(50, 0, 200, 0, 200)
    kernel.SetCommTimeouts(handle, ctypes.byref(timeouts))
    return kernel, handle


def read_once(kernel, handle, duration: float, log) -> None:
    buf = ctypes_buf()
    n = ctypes_dword()
    end = time.time() + duration
    while time.time() < end:
        ok = kernel.ReadFile(handle, buf, len(buf), ctypes.byref(n), None)
        if not ok:
            raise OSError("UART read failed")
        if n.value:
            data = bytes(buf[: n.value])
            sys.stdout.buffer.write(data)
            sys.stdout.buffer.flush()
            if log is not None:
                log.write(data)


def ctypes_buf():
    return ctypes.create_string_buffer(256)


def ctypes_dword():
    return ctypes.c_uint32()


def main() -> int:
    parser = argparse.ArgumentParser(description="Read a UART console")
    parser.add_argument("--port", required=True)
    parser.add_argument("--baud", type=int, default=115200)
    parser.add_argument("--log")
    parser.add_argument("--once", action="store_true", help="read for --seconds then exit")
    parser.add_argument("--seconds", type=float, default=0.2)
    args = parser.parse_args()
    if sys.platform != "win32":
        print("soc-monitor: this build opens ports with the Windows API", file=sys.stderr)
        return 2
    log = open(args.log, "ab") if args.log else None
    try:
        kernel, handle = open_windows(args.port, args.baud)
    except OSError as exc:
        print(f"soc-monitor: {exc}", file=sys.stderr)
        if log:
            log.close()
        return 1
    try:
        if args.once:
            read_once(kernel, handle, args.seconds, log)
        else:
            print(f"soc-monitor: {args.port} at {args.baud} 8N1. Ctrl+C closes the port.")
            while True:
                read_once(kernel, handle, 1.0, log)
    except KeyboardInterrupt:
        return 0
    except OSError as exc:
        print(f"soc-monitor: {exc}", file=sys.stderr)
        return 1
    finally:
        kernel.CloseHandle(handle)
        if log:
            log.close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
