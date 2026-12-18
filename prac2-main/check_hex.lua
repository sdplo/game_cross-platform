local utils = require("utils")

assert(utils.hex(0) == "0x0")
assert(utils.hex(255) == "0xff")
assert(utils.hex(-255) == "-0xff")
assert(utils.hex(math.mininteger) == "-0x8000000000000000")
assert(not pcall(utils.hex, 1.5))
print("hex OK")
