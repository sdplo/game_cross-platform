#!/usr/bin/env python3
"""Assemble an RVM1 source file into a portable bytecode image."""

import argparse
from dataclasses import dataclass
from pathlib import Path
import re
import shlex
import struct
import sys


VM_DIR = Path(__file__).resolve().parents[1] / "src" / "vm"
HEADER = struct.Struct("<4sBB5H")
IMAGE_MAX = 16 * 1024
CODE_MAX = 12 * 1024
RAM_MAX = 8 * 1024
OPERAND_BYTES = {"NONE": 0, "WORD": 2, "TARGET": 2, "SERVICE": 1}
IDENTIFIER = re.compile(r"[A-Za-z_][A-Za-z0-9_]*")
LABEL = re.compile(r"^([A-Za-z_][A-Za-z0-9_]*)\s*:")
RAM_OPS = {
    "GET8": ("LD8",), "GET16": ("LD16",),
    "SET8": ("SWAP", "ST8"), "SET16": ("SWAP", "ST16"),
}


class AssemblyError(ValueError):
    """Invalid bytecode assembly source."""


@dataclass(frozen=True)
class Symbol:
    section: str
    offset: int


@dataclass(frozen=True)
class Fixup:
    offset: int
    operand: str
    kind: str
    line: int


def definitions():
    opcodes = {}
    for line in (VM_DIR / "opcodes.def").read_text(encoding="ascii").splitlines():
        name, number, kind = re.fullmatch(
            r"VM_OP\((\w+),\s*(0x[0-9A-Fa-f]+),\s*(\w+)\)", line
        ).groups()
        opcodes[name] = (int(number, 16), kind)
    services = {}
    for line in (VM_DIR / "syscalls.def").read_text(encoding="ascii").splitlines():
        name, number = re.fullmatch(
            r"VM_SYSCALL\((\w+),\s*(0x[0-9A-Fa-f]+)\)", line
        ).groups()
        services[name] = int(number, 16)
    return opcodes, services


def integer(token, low, high, line):
    try:
        # Decimal numbers may have leading zeroes; hex and binary use prefixes.
        base = 10 if re.fullmatch(r"[+-]?[0-9]+", token) else 0
        value = int(token, base)
    except ValueError:
        raise AssemblyError(f"line {line}: expected a number, got {token!r}") from None
    if not low <= value <= high:
        raise AssemblyError(f"line {line}: {token} is outside {low}..{high}")
    return value


def resolve_code_label(token, line, symbols, instruction_starts):
    symbol = symbols.get(token)
    if symbol is None or symbol.section != ".code" or symbol.offset not in instruction_starts:
        raise AssemblyError(f"line {line}: {token!r} must name an instruction in .code")
    return symbol.offset


def assemble(source):
    opcodes, services = definitions()
    code = bytearray()
    rodata = bytearray()
    symbols = {}
    entrypoints = {}
    fixups = []
    instruction_starts = set()
    ram = None
    section = ".code"

    for line, raw in enumerate(source.splitlines(), start=1):
        content = raw.strip()
        label = LABEL.match(content)
        if label:
            name = label.group(1)
            if name in symbols:
                raise AssemblyError(f"line {line}: duplicate label {name!r}")
            offset = len(code) if section == ".code" else len(rodata)
            symbols[name] = Symbol(section, offset)
            content = content[label.end():].lstrip()

        try:
            if content.split(maxsplit=1)[:1] == [".ascii"]:
                lexer = shlex.shlex(content, posix=True)
                lexer.whitespace_split = True
                lexer.commenters = ";"
                tokens = list(lexer)
            else:
                tokens = content.split(";", 1)[0].split()
        except ValueError as error:
            raise AssemblyError(f"line {line}: {error}") from None
        if not tokens:
            continue
        command, *args = tokens
        if label and command in {".code", ".rodata", ".init", ".tick", ".ram", ".equ"}:
            raise AssemblyError(f"line {line}: place this directive on its own line")

        if command in {".code", ".rodata"}:
            if args:
                raise AssemblyError(f"line {line}: {command} takes no arguments")
            section = command
        elif command in {".init", ".tick", ".ram"}:
            if len(args) != 1:
                raise AssemblyError(f"line {line}: {command} takes one argument")
            if command == ".ram":
                if ram is not None:
                    raise AssemblyError(f"line {line}: duplicate .ram")
                ram = integer(args[0], 0, RAM_MAX, line)
            else:
                if command in entrypoints:
                    raise AssemblyError(f"line {line}: duplicate {command}")
                entrypoints[command] = (args[0], line)
        elif command == ".equ":
            if len(args) != 2 or not IDENTIFIER.fullmatch(args[0]):
                raise AssemblyError(f"line {line}: .equ needs a name and a number")
            if args[0] in symbols:
                raise AssemblyError(f"line {line}: duplicate symbol {args[0]!r}")
            symbols[args[0]] = Symbol(".equ", integer(args[1], -32768, 65535, line))
        elif command == ".ascii":
            if section != ".rodata" or len(args) != 1:
                raise AssemblyError(f"line {line}: .ascii needs one string in .rodata")
            try:
                rodata.extend(args[0].encode("ascii"))
            except UnicodeEncodeError:
                raise AssemblyError(f"line {line}: .ascii permits only ASCII") from None
        elif command in {".byte", ".word"}:
            if section != ".rodata" or not args:
                raise AssemblyError(f"line {line}: {command} needs values in .rodata")
            if command == ".byte":
                rodata.extend(integer(arg, 0, 255, line) for arg in args)
            else:
                for arg in args:
                    value = integer(arg, -32768, 65535, line)
                    rodata.extend(struct.pack("<H", value & 0xFFFF))
        else:
            if (command not in opcodes and command not in RAM_OPS) or section != ".code":
                raise AssemblyError(f"line {line}: unexpected command {command!r} in {section}")
            opcode, kind = opcodes["PUSH" if command in RAM_OPS else command]
            width = OPERAND_BYTES[kind]
            if len(args) != (1 if width else 0):
                raise AssemblyError(f"line {line}: wrong operand count for {command}")
            instruction_starts.add(len(code))
            code.append(opcode)
            if width:
                fixups.append(Fixup(len(code), args[0], kind, line))
                code.extend(bytes(width))
            for instruction in RAM_OPS.get(command, ()):
                instruction_starts.add(len(code))
                code.append(opcodes[instruction][0])

        if len(code) > CODE_MAX or HEADER.size + len(code) + len(rodata) > IMAGE_MAX:
            raise AssemblyError(f"line {line}: code or image exceeds the RVM1 size limit")

    if ram is None:
        raise AssemblyError("missing .ram directive")
    for required in (".init", ".tick"):
        if required not in entrypoints:
            raise AssemblyError(f"missing {required} directive")

    for fixup in fixups:
        token, line, offset = fixup.operand, fixup.line, fixup.offset
        if fixup.kind == "SERVICE":
            if token not in services:
                raise AssemblyError(f"line {line}: unknown syscall {token!r}")
            code[offset] = services[token]
            continue
        if fixup.kind == "TARGET":
            value = resolve_code_label(token, line, symbols, instruction_starts)
        elif token in symbols:
            value = symbols[token].offset
        else:
            value = integer(token, -32768, 65535, line)
        struct.pack_into("<H", code, offset, value & 0xFFFF)

    init_pc = resolve_code_label(*entrypoints[".init"], symbols, instruction_starts)
    tick_pc = resolve_code_label(*entrypoints[".tick"], symbols, instruction_starts)
    return HEADER.pack(b"RVM1", 1, 0, len(code), len(rodata), ram, init_pc, tick_pc) + code + rodata


def c_header(image):
    rows = []
    for start in range(0, len(image), 12):
        rows.append("    " + ", ".join(f"0x{byte:02x}" for byte in image[start:start + 12]) + ",")
    return "\n".join([
        "/* Generated by tools/asm.py. */",
        "#ifndef RETRO_GAME_BYTECODE_H",
        "#define RETRO_GAME_BYTECODE_H",
        "",
        "#include <stdint.h>",
        "",
        "static const uint8_t game_bytecode[] = {",
        *rows,
        "};",
        "#define GAME_BYTECODE_SIZE (sizeof game_bytecode)",
        "",
        "#endif",
        "",
    ])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("-o", "--output", type=Path, default=Path("game.vm"))
    parser.add_argument("--header", type=Path, help="also emit a C header with the same bytes")
    args = parser.parse_args()
    paths = [path.resolve() for path in (args.source, args.output, args.header) if path is not None]
    if len(set(paths)) != len(paths):
        parser.error("source, output and header must be different files")

    try:
        image = assemble(args.source.read_text(encoding="utf-8"))
        args.output.write_bytes(image)
        if args.header:
            args.header.write_bytes(c_header(image).encode("ascii"))
    except (AssemblyError, OSError, UnicodeError) as error:
        print(f"{args.source}: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
