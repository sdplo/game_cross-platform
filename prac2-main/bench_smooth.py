import ctypes
import math
import time

from demo_labmath import load_library


lib = load_library()
alpha = 0.25
count = 60_000
rounds = 12
data = [float(i % 100) for i in range(count)]
Array = ctypes.c_double * count

# Каждый прогон начинает с одних и тех же чисел.
# Стоимость копирования и подготовки буферов не входит в замер.
c_buffers = [Array(*data) for _ in range(rounds)]
python_buffers = [data.copy() for _ in range(rounds)]

start = time.time()
for buffer in c_buffers:
    lib.smooth(buffer, count, alpha)
c_time = time.time() - start

start = time.time()
for buffer in python_buffers:
    for i in range(1, count):
        buffer[i] = alpha * buffer[i] + (1.0 - alpha) * buffer[i - 1]
python_time = time.time() - start

for c_value, python_value in zip(c_buffers[0], python_buffers[0]):
    assert math.isclose(c_value, python_value, abs_tol=1e-12)
print("First five:", list(c_buffers[0][:5]))
print(f"{rounds} arrays, {count} elements each")
print(f"C via ctypes: {c_time:.6f} s")
print(f"Python loop:  {python_time:.6f} s")
