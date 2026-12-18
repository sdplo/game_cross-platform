local seen = {}

for name in files(".") do
    print(name)
    seen[name] = true
end

assert(seen["CMakeLists.txt"])
assert(seen["check_files.lua"])
assert(not seen["lua-5.4.9"])
assert(not pcall(files, "check_files.lua/missing"))
print("files OK")
