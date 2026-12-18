local lab = require("labmath_lua")
local data = {10, 20, 10, 30}
local result = lab.smooth(data, 0.5)

print("rnd", lab.rnd())
print("sum", lab.sum(data))
print("rsqrt(4)", lab.rsqrt(4))
print("smooth", table.concat(result, ", "))

assert(lab.rnd() == 67634689)
assert(lab.sum(data) == 70)
assert(math.abs(lab.rsqrt(4) - 0.5) < 0.001)
assert(result[1] == 10 and result[2] == 15)
assert(result[3] == 12.5 and result[4] == 21.25)
