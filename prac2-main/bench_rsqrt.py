import math
import time

from demo_labmath import load_library


lib = load_library()
values = [float(i) for i in range(1, 200_001)]

start = time.time()
for value in values:
    fast = lib.rsqrt(value)
c_time = time.time() - start

start = time.time()
for value in values:
    exact = 1.0 / math.sqrt(value)
python_time = time.time() - start

sample = 4.0
approximation = lib.rsqrt(sample)
reference = 1.0 / math.sqrt(sample)
print(f"x = {sample:g}, C = {approximation:.8f}, Python = {reference:.8f}")
print(f"Difference at x = {sample:g}: {abs(approximation - reference):.8f}")
print(f"Calls: {len(values)}, last results: {fast:.8f}, {exact:.8f}")
print(f"C via ctypes: {c_time:.6f} s")
print(f"1 / math.sqrt: {python_time:.6f} s")
