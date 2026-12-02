import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


ASSEMBLER = Path(__file__).resolve().parents[1] / "tools" / "asm.py"
PREAMBLE = ".init start\n.tick start\n.ram 1\n"
SOURCE = PREAMBLE + """\
.code
start:
    JMP finish
    PUSH data
    PUSH -2
finish:
    END_TICK
.rodata
    .byte 0xab
data:
    .word 0x1234 -1
"""


class AssemblerTest(unittest.TestCase):
    def assemble(self, source, *, header=False, default_output=False):
        with tempfile.TemporaryDirectory() as directory:
            folder = Path(directory)
            input_file = folder / "test.vmasm"
            input_file.write_text(source, encoding="utf-8")
            output = folder / ("game.vm" if default_output else "explicit.vm")
            header_file = folder / "game_bytecode.h"
            args = [sys.executable, str(ASSEMBLER), str(input_file)]
            if not default_output:
                args.extend(["-o", str(output)])
            if header:
                args.extend(["--header", str(header_file)])
            result = subprocess.run(args, cwd=folder, capture_output=True, text=True)
            data = output.read_bytes() if output.exists() else None
            c_text = header_file.read_text() if header_file.exists() else None
            return result, data, c_text

    def test_exact_image_and_header(self):
        result, image, header = self.assemble(SOURCE, header=True)
        self.assertEqual(result.returncode, 0, result.stderr)
        expected = bytes.fromhex(
            "52 56 4d 31 01 00 0a 00 05 00 01 00 00 00 00 00 "
            "30 09 00 01 01 00 01 fe ff 00 ab 34 12 ff ff"
        )
        self.assertEqual(image, expected)
        array_body = header.split("{", 1)[1].split("}", 1)[0]
        self.assertEqual(bytes(int(part, 16) for part in array_body.split(",") if part.strip()), expected)
        result, image, header = self.assemble(SOURCE, default_output=True)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(image, expected)
        self.assertIsNone(header)

    def test_constants_text_and_memory_pseudoinstructions(self):
        source = PREAMBLE + """.equ address 0
start: GET8 address
    SET8 address
    GET16 address
    SET16 address
    SYS TIME_MS
    DROP
    END_TICK
.rodata
label: .ascii "a:b;c" ; ignored
.byte 0
"""
        result, image, _ = self.assemble(source)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(image[16:], bytes.fromhex(
            "01 00 00 20 01 00 00 04 22 01 00 00 21 01 00 00 04 23 40 03 03 00"
        ) + b"a:b;c\0")

    def test_invalid_source(self):
        examples = (
            (PREAMBLE + "start: JMP missing\n", "must name an instruction"),
            (PREAMBLE + "start: JMP end\nend:\n", "must name an instruction"),
            (PREAMBLE + "start: JMP data\n.rodata\ndata: .byte 1", "must name an instruction"),
            (PREAMBLE + "start: SYS MISSING\n", "unknown syscall"),
            (PREAMBLE + "start: PUSH 65536\n", "outside"),
            (PREAMBLE + "start: BYTE\n", "unexpected command"),
            (PREAMBLE + "start: PUSH\n", "wrong operand count"),
            (PREAMBLE + "start: END_TICK\nstart:", "duplicate label"),
            (PREAMBLE + "start: END_TICK\n.ram 0", "duplicate .ram"),
            (PREAMBLE.replace(".ram 1", ".ram 8193") + "start: END_TICK", "outside"),
            (PREAMBLE + "start:\n" + "END_TICK\n" * 12289, "size limit"),
            (".init start\n.tick start\nstart: END_TICK", "missing .ram"),
        )
        for source, expected in examples:
            with self.subTest(expected=expected, source=source[:90]):
                result, image, header = self.assemble(source, header=True)
                self.assertEqual(result.returncode, 1)
                self.assertIn(expected, result.stderr)
                self.assertIsNone(image)
                self.assertIsNone(header)


if __name__ == "__main__":
    unittest.main()
