"""ctypes adapter for Titanium ABI 27. No C++ objects cross this boundary."""
from __future__ import annotations

import ctypes
import os
from pathlib import Path


class _BytesView(ctypes.Structure):
    _fields_ = [("data", ctypes.POINTER(ctypes.c_uint8)), ("size", ctypes.c_uint64)]


class _MutableBytes(ctypes.Structure):
    _fields_ = [("data", ctypes.POINTER(ctypes.c_uint8)), ("capacity", ctypes.c_uint64)]


class _VersionInfo(ctypes.Structure):
    _fields_ = [
        ("struct_size", ctypes.c_uint32),
        ("abi_major", ctypes.c_uint32),
        ("abi_minor", ctypes.c_uint32),
        ("abi_patch", ctypes.c_uint32),
        ("reserved", ctypes.c_uint32 * 4),
        ("compiler_version", ctypes.c_char_p),
    ]


def _load_library() -> ctypes.CDLL:
    configured = os.environ.get("TITANIUM_LIBRARY")
    if configured:
        return ctypes.CDLL(str(Path(configured)))
    candidates = ("libtitanium.so", "libtitanium.dylib", "titanium.dll")
    for candidate in candidates:
        try:
            return ctypes.CDLL(candidate)
        except OSError:
            pass
    raise OSError("Set TITANIUM_LIBRARY to the Titanium ABI shared library.")


_lib = _load_library()
_lib.titanium_abi_get_version.argtypes = [ctypes.POINTER(_VersionInfo)]
_lib.titanium_abi_get_version.restype = ctypes.c_int
_lib.titanium_abi_validate_source.argtypes = [
    _BytesView, _MutableBytes, ctypes.POINTER(ctypes.c_uint64)
]
_lib.titanium_abi_validate_source.restype = ctypes.c_int


def version() -> dict[str, int | str]:
    info = _VersionInfo()
    info.struct_size = ctypes.sizeof(info)
    status = _lib.titanium_abi_get_version(ctypes.byref(info))
    if status != 0:
        raise RuntimeError(f"Titanium ABI version query failed: status {status}")
    return {
        "abi_major": info.abi_major,
        "abi_minor": info.abi_minor,
        "abi_patch": info.abi_patch,
        "compiler": info.compiler_version.decode("utf-8") if info.compiler_version else "",
    }


def validate(source: str) -> None:
    encoded = source.encode("utf-8")
    storage = (ctypes.c_uint8 * max(1, len(encoded)))()
    if encoded:
        ctypes.memmove(storage, encoded, len(encoded))
    diagnostic = (ctypes.c_uint8 * 2048)()
    required = ctypes.c_uint64(0)
    view = _BytesView(ctypes.cast(storage, ctypes.POINTER(ctypes.c_uint8)), len(encoded))
    output = _MutableBytes(ctypes.cast(diagnostic, ctypes.POINTER(ctypes.c_uint8)),
                           ctypes.sizeof(diagnostic))
    status = _lib.titanium_abi_validate_source(view, output, ctypes.byref(required))
    if status != 0:
        message = bytes(diagnostic).split(b"\0", 1)[0].decode("utf-8", errors="replace")
        raise ValueError(message or f"Titanium validation failed: status {status}")
