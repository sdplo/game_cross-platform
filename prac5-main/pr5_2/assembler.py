import argparse
import json
from pathlib import Path


def assemble(source, test_mode):
    if not isinstance(source, list):
        raise ValueError("Исходник должен быть списком команд JSON")

    program = bytearray()
    for number, instruction in enumerate(source, start=1):
        if not isinstance(instruction, dict):
            raise ValueError(f"Команда {number}: нужен объект JSON")

        op = instruction.get("op")
        if op == "load":
            opcode, size, fields = 24, 2, (("b", 8),)
        elif op == "read":
            opcode, size, fields = 46, 5, (("b", 31),)
        elif op == "write":
            opcode, size, fields = 38, 1, ()
        elif op == "pow":
            opcode, size, fields = 61, 4, (("b", 11), ("c", 11))
        else:
            raise ValueError(f"Команда {number}: неизвестная операция {op!r}")

        expected_keys = {"op"}
        for name, width in fields:
            expected_keys.add(name)
        if instruction.keys() != expected_keys:
            raise ValueError(f"Команда {number}: нужны поля {', '.join(sorted(expected_keys))}")

        # Код операции лежит в младших шести битах.
        word = opcode
        shift = 6
        field_text = [f"A={opcode}"]
        for name, width in fields:
            value = instruction[name]
            maximum = (1 << width) - 1
            # В JSON true и false имеют отдельный тип.
            if type(value) is not int or not 0 <= value <= maximum:
                raise ValueError(f"Команда {number}: поле {name} требует целого числа 0..{maximum}")
            word |= value << shift
            shift += width
            field_text.append(f"{name.upper()}={value}")

        encoded = word.to_bytes(size, "little")
        program.extend(encoded)
        if test_mode:
            hex_bytes = ", ".join(f"0x{byte:02X}" for byte in encoded)
            print(f"{number}: {' '.join(field_text)} -> {hex_bytes}")

    return program


def main():
    parser = argparse.ArgumentParser(description="Ассемблер стековой УВМ")
    parser.add_argument("source", type=Path, help="исходник JSON")
    parser.add_argument("binary", type=Path, help="выходной бинарник")
    parser.add_argument("--test", action="store_true", help="показать поля и байты")
    args = parser.parse_args()

    try:
        source = json.loads(args.source.read_text(encoding="utf-8-sig"))
        program = assemble(source, args.test)
        size = args.binary.write_bytes(program)
    except (OSError, ValueError) as error:
        parser.exit(1, f"Ошибка: {error}\n")

    if args.test:
        print(f"Размер файла: {size} байт")


if __name__ == "__main__":
    main()
