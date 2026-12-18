import argparse
import csv
from pathlib import Path


# Для каждого кода храним длину команды и число значащих битов.
FORMATS = {24: (2, 14), 46: (5, 37), 38: (1, 6), 61: (4, 28)}


def run(program):
    # Каждый байт программы занимает одну ячейку общей памяти.
    memory = dict(enumerate(program))
    stack = []
    pc = 0

    while pc < len(program):
        first = memory[pc]
        if not 0 <= first <= 255:
            raise ValueError(f"Адрес {pc}: значение в памяти не помещается в байт команды")
        opcode = first & 0x3F
        if opcode not in FORMATS:
            raise ValueError(f"Адрес {pc}: неизвестный код операции {opcode}")

        size, width = FORMATS[opcode]
        next_pc = pc + size
        if next_pc > len(program):
            raise ValueError(f"Адрес {pc}: неполная команда")

        # Собираем слово из байтов памяти в порядке little-endian.
        word = 0
        for address in range(pc, next_pc):
            byte = memory[address]
            if not 0 <= byte <= 255:
                raise ValueError(f"Адрес {address}: значение в памяти не помещается в байт команды")
            word |= byte << (8 * (address - pc))
        if word >> width:
            raise ValueError(f"Адрес {pc}: старшие биты команды должны быть нулевыми")

        if opcode == 24:
            stack.append(word >> 6)
        elif opcode == 46:
            address = word >> 6
            stack.append(memory.get(address, 0))
        elif opcode == 38:
            if len(stack) < 2:
                raise ValueError(f"Адрес {pc}: write требует два элемента в стеке")
            # Сверху лежит значение, сразу под ним лежит адрес.
            value = stack.pop()
            address = stack.pop()
            memory[address] = value
        elif opcode == 61:
            if not stack:
                raise ValueError(f"Адрес {pc}: pow требует один элемент в стеке")
            value = stack.pop()
            b = (word >> 6) & 0x7FF
            c = (word >> 17) & 0x7FF
            # Снятое значение служит основанием и базой для обоих адресов.
            exponent = memory.get(value + c, 0)
            memory[value + b] = value ** exponent

        pc = next_pc

    return memory


def save_dump(memory, path, start, end):
    # Пустые ячейки показываем как нули. Обе границы входят в дамп.
    with path.open("w", encoding="utf-8", newline="") as file:
        writer = csv.writer(file, lineterminator="\n")
        writer.writerow(["address", "value"])
        for address in range(start, end + 1):
            writer.writerow([address, memory.get(address, 0)])


def main():
    parser = argparse.ArgumentParser(description="Интерпретатор стековой УВМ")
    parser.add_argument("binary", type=Path, help="входной бинарник")
    parser.add_argument("dump", type=Path, help="выходной CSV-дамп")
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
