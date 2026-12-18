import argparse
from pathlib import Path
import xml.etree.ElementTree as ET


def run(program):
    if len(program) % 6 != 0:
        raise ValueError("Размер бинарника должен быть кратен 6 байтам")

    # Адрес обозначает ячейку. Каждая команда занимает одну ячейку.
    memory = {}
    for offset in range(0, len(program), 6):
        memory[offset // 6] = int.from_bytes(program[offset:offset + 6], "little")

    registers = [0] * 128
    command_count = len(program) // 6

    # Команды берём из той же памяти, куда записываются данные.
    for pc in range(command_count):
        word = memory[pc]
        opcode = word & 0x3F
        b = (word >> 6) & 0x7F
        c = (word >> 13) & 0x7F

        if opcode == 26 and 0 <= word < (1 << 40):
            constant = (word >> 13) & ((1 << 27) - 1)
            # Старший бит поля C показывает, что число отрицательное.
            if constant & (1 << 26):
                constant -= 1 << 27
            registers[b] = constant
        elif opcode == 46 and 0 <= word < (1 << 20):
            address = registers[c]
            check_address(address, pc)
            registers[b] = memory.get(address, 0)
        elif opcode == 49 and 0 <= word < (1 << 35):
            offset = (word >> 6) & 0x7FFF
            base_register = (word >> 21) & 0x7F
            source_register = (word >> 28) & 0x7F
            address = registers[base_register] + offset
            check_address(address, pc)
            memory[address] = registers[source_register]
        elif opcode == 59 and 0 <= word < (1 << 20):
            address = registers[b]
            check_address(address, pc)
            memory[address] = abs(registers[c])
        else:
            raise ValueError(f"Ячейка {pc}: недопустимое слово команды {word}, код {opcode}")

    return memory


def check_address(address, pc):
    if address < 0:
        raise ValueError(f"Ячейка {pc}: отрицательный адрес памяти {address}")


def save_dump(memory, path, start, end):
    # Обе границы входят в диапазон дампа.
    root = ET.Element("memory", start=str(start), end=str(end))
    for address in range(start, end + 1):
        cell = ET.SubElement(root, "cell", address=str(address))
        cell.text = str(memory.get(address, 0))

    tree = ET.ElementTree(root)
    ET.indent(tree, space="  ")
    tree.write(path, encoding="utf-8", xml_declaration=True)


def main():
    parser = argparse.ArgumentParser(description="Интерпретатор учебной виртуальной машины")
    parser.add_argument("binary", type=Path, help="входной бинарный файл")
    parser.add_argument("dump", type=Path, help="выходной XML-дамп")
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
