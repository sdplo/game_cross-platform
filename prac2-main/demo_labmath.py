import ctypes
import os
from pathlib import Path
import sys


def load_library():
    if len(sys.argv) != 2:
        raise SystemExit(f"Usage: python {Path(sys.argv[0]).name} BUILD_DIR")

    filename = "labmath.dll" if os.name == "nt" else "liblabmath.so"
    lib = ctypes.CDLL(str(Path(sys.argv[1]).resolve() / filename))

    numbers = ctypes.POINTER(ctypes.c_double)
    lib.rnd.argtypes = []
    lib.rnd.restype = ctypes.c_uint32
    lib.sum.argtypes = [numbers, ctypes.c_int]
    lib.sum.restype = ctypes.c_double
    lib.rsqrt.argtypes = [ctypes.c_float]
    lib.rsqrt.restype = ctypes.c_float
    lib.smooth.argtypes = [numbers, ctypes.c_int, ctypes.c_double]
    lib.smooth.restype = None
    return lib


if __name__ == "__main__":
    lib = load_library()
    data = [10.0, 20.0, 10.0, 30.0]
    buffer = (ctypes.c_double * len(data))(*data)

    print("rnd:", lib.rnd())
    print("sum:", lib.sum(buffer, len(buffer)))
    print("rsqrt(4):", lib.rsqrt(4.0))
    lib.smooth(buffer, len(buffer), 0.5)
    print("smooth:", list(buffer))
