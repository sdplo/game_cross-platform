local utils = require("utils")

assert(utils.rnd() == 270369)
assert(utils.rnd() == 67634689)
assert(utils.hex(-255) == "-0xff")
assert(utils.sum({1, 2, 3}, 10) == 16)
print("utils OK")
