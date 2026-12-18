import argparse
import csv
from pathlib import Path


def assemble(source, test_mode):
    rows = csv.reader(source, strict=True)
    if next(rows, None) != ["op", "b"]:
        raise ValueError("Первая строка должна быть заголовком op,b")

    program = bytearray()
    for row in rows:
        line = rows.line_num
        if not row:
            continue
        if len(row) != 2:
            raise ValueError(f"Строка {line}: нужна команда и один операнд")
        op = row[0].strip()

        if op == "load":
            opcode, size, width = 143, 5, 31
            minimum, maximum = -(1 << 30), (1 << 30) - 1
        elif op == "read":
            opcode, size, width = 227, 3, 11
            minimum, maximum = 0, (1 << 11) - 1
        elif op == "write":
            opcode, size, width = 251, 5, 31
            minimum, maximum = 0, (1 << 31) - 1
        elif op == "sgn":
            opcode, size, width = 48, 5, 31
            minimum, maximum = 0, (1 << 31) - 1
        else:
            raise ValueError(f"Строка {line}: неизвестная команда {op!r}")

        try:
            value = int(row[1], 10)
        except ValueError:
            raise ValueError(f"Строка {line}: поле B требует целого числа") from None
        if not minimum <= value <= maximum:
            raise ValueError(f"Строка {line}: поле B вне диапазона {minimum}..{maximum}")

        # Маска даёт дополнительный код отрицательной константы.
        field_b = value & ((1 << width) - 1)
        word = opcode | (field_b << 8)
        encoded = word.to_bytes(size, "little")
        program.extend(encoded)
        if test_mode:
            hex_bytes = ", ".join(f"0x{byte:02X}" for byte in encoded)
            print(f"{line}: A={opcode} B={value} -> {hex_bytes}")

    return program


def main():
    parser = argparse.ArgumentParser(description="Ассемблер аккумуляторной УВМ")
    parser.add_argument("source", type=Path, help="исходник CSV")
    parser.add_argument("binary", type=Path, help="выходной бинарник")
    parser.add_argument("--test", action="store_true", help="показать поля и байты")
    args = parser.parse_args()

    try:
        with args.source.open(encoding="utf-8-sig", newline="") as source:
            program = assemble(source, args.test)
        size = args.binary.write_bytes(program)
    except (OSError, ValueError, csv.Error) as error:
        parser.exit(1, f"Ошибка: {error}\n")

    if args.test:
        print(f"Размер файла: {size} байт")


if __name__ == "__main__":
    main()
