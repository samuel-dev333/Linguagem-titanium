"""Python ctypes binding for the Titanium shared C ABI."""
import ctypes
import os
from pathlib import Path

_candidates = [
    os.environ.get("TITANIUM_LIBRARY"),
    "libtitanium.so",
    "libtitanium.dylib",
    "titanium.dll",
]
_library = next((p for p in _candidates if p and ("/" not in p or Path(p).exists())), None)
if _library is None:
    raise OSError("Set TITANIUM_LIBRARY to the installed Titanium shared library.")

_lib = ctypes.CDLL(_library)
_lib.titanium_compiler_version.restype = ctypes.c_char_p
_lib.titanium_validate_source.argtypes = [ctypes.c_char_p, ctypes.c_char_p, ctypes.c_size_t]
_lib.titanium_validate_source.restype = ctypes.c_int

def version() -> str:
    return _lib.titanium_compiler_version().decode("utf-8")

def validate(source: str) -> None:
    error = ctypes.create_string_buffer(2048)
    status = _lib.titanium_validate_source(source.encode("utf-8"), error, len(error))
    if status:
        raise ValueError(error.value.decode("utf-8", errors="replace"))
