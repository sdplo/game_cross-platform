#!/bin/sh
set -eu
cd "$(dirname "$0")"

build_native() {
    # LINK_STATIC=1 создаёт автономные ELF для разных дистрибутивов x86_64.
    static=
    if [ "${LINK_STATIC:-0}" = 1 ]; then
        static=-static
    fi
    mkdir -p bin/linux
    "${CC:-gcc}" -std=c11 -Wall -Wextra -Werror -O2 -g $static \
        "src/task$1.c" src/common/*.c -o "bin/linux/task$1"
}

if [ "$#" -gt 0 ]; then
    case "$1" in
        [1-9]) build_native "$1"; exit ;;
        *) echo "Usage: sh build.sh [1-9]" >&2; exit 2 ;;
    esac
fi

for task in 1 2 3 4 5 6 7 8 9; do
    build_native "$task"
done
for task in 10 11; do
    if command -v "${CLANG:-clang}" >/dev/null 2>&1; then
        "${CLANG:-clang}" --target=wasm32 -std=c11 -Wall -Wextra -Werror -O2 -nostdlib \
            -Wl,--no-entry -Wl,--export-all "wasm/task$task.c" -o "wasm/task$task.wasm"
    elif command -v emcc >/dev/null 2>&1; then
        emcc -std=c11 -Wall -Wextra -Werror -O2 -nostdlib \
            -Wl,--no-entry -Wl,--export-all "wasm/task$task.c" -o "wasm/task$task.wasm"
    else
        echo "Install clang and lld, or emcc, to rebuild Wasm." >&2
        exit 1
    fi
done
