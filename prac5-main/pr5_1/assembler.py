import argparse
from pathlib import Path


def assemble(source, test_mode):
    program = bytearray()

    for line_number, line in enumerate(source.splitlines(), start=1):
        # Убираем комментарий и пропускаем пустые строки.
        line = line.split(";", 1)[0].strip()
        if not line:
            continue

        parts = line.split(maxsplit=1)
        command = parts[0]
        operands = parts[1].split(",") if len(parts) == 2 else []

        if command == "load":
            opcode, widths = 26, (7, 27)
        elif command == "read":
            opcode, widths = 46, (7, 7)
        elif command == "write":
            opcode, widths = 49, (15, 7, 7)
        elif command == "abs":
            opcode, widths = 59, (7, 7)
        else:
            raise ValueError(f"Строка {line_number}: неизвестная команда {command}")

        if len(operands) != len(widths):
            raise ValueError(f"Строка {line_number}: нужно операндов: {len(widths)}")

        # Код команды занимает первые шесть бит.
        word = opcode
        shift = 6
        fields = [f"A={opcode}"]
        for field, operand, width in zip("BCD", operands, widths):
            try:
                # Преобразуем десятичное число со знаком или без него.
                value = int(operand, 10)
            except ValueError:
                raise ValueError(f"Строка {line_number}: поле {field} требует целого числа") from None

            if command == "load" and field == "C":
                minimum = -(1 << 26)
                maximum = (1 << 26) - 1
            else:
                minimum = 0
                maximum = (1 << width) - 1

            if not minimum <= value <= maximum:
                raise ValueError(
                    f"Строка {line_number}: поле {field} вне диапазона {minimum}..{maximum}"
                )

            # Маска даёт младшие биты, в том числе дополнительный код.
            encoded = value & ((1 << width) - 1)
            word |= encoded << shift
            shift += width
            fields.append(f"{field}={value}")

        encoded_command = word.to_bytes(6, "little")
        program.extend(encoded_command)
        if test_mode:
            hex_bytes = ", ".join(f"0x{byte:02X}" for byte in encoded_command)
            print(f"{line_number}: {' '.join(fields)} -> {hex_bytes}")

    return program


def main():
    parser = argparse.ArgumentParser(description="Ассемблер учебной виртуальной машины")
    parser.add_argument("source", type=Path, help="исходный файл ASM")
    parser.add_argument("binary", type=Path, help="выходной бинарный файл")
    parser.add_argument("--test", action="store_true", help="показать поля и байты")
    args = parser.parse_args()

    try:
        source = args.source.read_text(encoding="utf-8-sig")
        program = assemble(source, args.test)
        size = args.binary.write_bytes(program)
    except (OSError, ValueError) as error:
        parser.exit(1, f"Ошибка: {error}\n")

    if args.test:
        print(f"Размер файла: {size} байт")


if __name__ == "__main__":
    main()
