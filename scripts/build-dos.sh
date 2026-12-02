#!/usr/bin/env bash
set -euo pipefail

root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
out=${1:-"$root/build-dos"}
cc=${IA16_CC:-ia16-elf-gcc}
if ! command -v "$cc" >/dev/null; then
    echo 'IA-16 GCC not found. Set IA16_CC or run scripts/install-ia16.py.' >&2
    exit 1
fi
mkdir -p -- "$out"
python3 "$root/tools/asm.py" "$root/game/main.vmasm" \
    -o "$out/game.vm" --header "$out/game_bytecode.h"

flags=(-std=c11 -mmsdos -mcmodel=small -march=i8086 -Os -Wall -Wextra -Werror
       -ffunction-sections -fdata-sections -I "$root/src" -I "$out")
# The IA-16 __far keyword is a target extension used only by the DOS HAL.
"$cc" "${flags[@]}" -fasm -c "$root/src/platform/hal_dos.c" -o "$out/hal_dos.o"
"$cc" "${flags[@]}" -Wl,--gc-sections "-Wl,-Map,$out/GAME.map" \
    "$root/src/vm/vm.c" "$root/src/runtime/app.c" "$root/src/platform/screen.c" \
    "$out/hal_dos.o" -o "$out/GAME.EXE"

python3 - "$out/GAME.EXE" <<'PY'
from pathlib import Path
import sys
exe = Path(sys.argv[1])
with exe.open("rb") as stream:
    if stream.read(2) != b"MZ":
        sys.exit(f"{exe}: expected a DOS MZ executable")
print(exe)
PY
