import argparse
import json
from pathlib import Path


# Для каждого кода задаём длину команды и ширину поля B.
FORMATS = {143: (5, 31), 227: (3, 11), 251: (5, 31), 48: (5, 31)}


def run(program):
    # Байты команд и целочисленные данные хранятся в одном словаре.
    memory = dict(enumerate(program))
    acc = 0
    pc = 0

    while pc < len(program):
        opcode = memory[pc]
        if opcode not in FORMATS:
            raise ValueError(f"Адрес {pc}: неизвестный код операции {opcode}")
        size, width = FORMATS[opcode]
        next_pc = pc + size
        if next_pc > len(program):
            raise ValueError(f"Адрес {pc}: неполная команда")

        # Первый байт уже прочитан. Оставшиеся байты образуют поле B.
        b = 0
        for offset in range(1, size):
            byte = memory[pc + offset]
            if not 0 <= byte <= 255:
                raise ValueError(f"Адрес {pc + offset}: значение не помещается в байт команды")
            b |= byte << (8 * (offset - 1))
        if b >= 1 << width:
            raise ValueError(f"Адрес {pc}: старшие биты команды должны быть нулевыми")

        if opcode == 143:
            # Бит 30 поля B является битом знака.
            acc = b
            if b & (1 << 30):
                acc -= 1 << 31
        elif opcode == 227:
            address = acc + b
            if address < 0:
                raise ValueError(f"Адрес {pc}: отрицательный адрес памяти {address}")
            acc = memory.get(address, 0)
        elif opcode == 251:
            memory[b] = acc
        elif opcode == 48:
            value = memory.get(b, 0)
            if value < 0:
                acc = -1
            elif value == 0:
                acc = 0
            else:
                acc = 1

        pc = next_pc

    return memory


def save_dump(memory, path, start, end):
    # Ключи JSON-объекта представляют адреса, значения — содержимое ячеек.
    dump = {}
    for address in range(start, end + 1):
        dump[str(address)] = memory.get(address, 0)
    with path.open("w", encoding="utf-8", newline="\n") as file:
        json.dump(dump, file, indent=2)
        file.write("\n")


def main():
    parser = argparse.ArgumentParser(description="Интерпретатор аккумуляторной УВМ")
    parser.add_argument("binary", type=Path, help="входной бинарник")
    parser.add_argument("dump", type=Path, help="выходной JSON-дамп")
    parser.add_argument("start", type=int, help="первый адрес дампа")
    parser.add_argument("end", type=int, help="последний адрес дампа")
    args = parser.parse_args()

    if not 0 <= args.start <= args.end:
        parser.error("нужно указать диапазон 0 <= start <= end")

    try:
        memory = run(args.binary.read_bytes())
        save_dump(memory, args.dump, args.start, args.end)
    except (OSError, ValueError) as error:
        parser.exit(1, f"Ошибка: {error}\n")


if __name__ == "__main__":
    main()
