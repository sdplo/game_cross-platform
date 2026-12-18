local utils = require("utils")

assert(utils.sum({1, 2, 3}) == 6)
assert(utils.sum({1, 2, 3}, 10) == 16)
assert(utils.sum({1.5, 2.25}, 0.5) == 4.25)
assert(utils.sum({}) == 0)
assert(utils.sum({}, 7) == 7)
assert(not pcall(utils.sum, {1, "2", 3}))
print("sum OK")
