"""Exercise the Linux backend through a real pseudo-terminal."""

import errno
import fcntl
import os
import pty
import re
import select
import signal
import struct
import subprocess
import sys
import termios
import time


def read_output(master, timeout):
    if not select.select([master], [], [], timeout)[0]:
        return b""
    try:
        return os.read(master, 8192)
    except OSError as error:
        if error.errno == errno.EIO:
            return b""
        raise


def read_until(master, marker):
    pattern = re.compile(re.escape(marker)) if isinstance(marker, bytes) else marker
    output = bytearray()
    deadline = time.monotonic() + 4
    while time.monotonic() < deadline:
        output.extend(read_output(master, 0.1))
        if pattern.search(output):
            return
    raise AssertionError(f"terminal did not contain {pattern.pattern!r}: {bytes(output[-1000:])!r}")


def exercise(command, send_signal):
    master, slave = pty.openpty()
    try:
        size = struct.pack("HHHH", 25, 80, 0, 0)
        fcntl.ioctl(slave, termios.TIOCSWINSZ, size)
        original = termios.tcgetattr(slave)

        with subprocess.Popen(command, stdin=slave, stdout=slave, stderr=slave) as program:
            try:
                read_until(master, b"R E T R O  S N A K E")
                active = termios.tcgetattr(slave)
                assert not active[3] & (termios.ICANON | termios.ECHO)
                assert active[6][termios.VMIN] == 0 and active[6][termios.VTIME] == 0

                os.write(master, b"\r")
                read_until(master, b"oo@\x1b[")

                if send_signal:
                    program.send_signal(signal.SIGTERM)
                else:
                    # An up-arrow delivered in two reads must still move upward at y=13.
                    os.write(master, b"\x1b[")
                    time.sleep(0.025)
                    os.write(master, b"A")
                    # Capture the complete frame and check that row 13 now contains the head.
                    read_until(master, re.compile(rb"\x1b\[13;1H(?:(?!\x1b\[[0-9]+;1H).)*@(?=\x1b\[)"))
                    os.write(master, b"q")

                read_until(master, b"\x1b[?25h\x1b[?1049l")
                assert program.wait(timeout=4) == 0
                assert termios.tcgetattr(slave) == original
            finally:
                if program.poll() is None:
                    program.kill()
    finally:
        os.close(slave)
        os.close(master)


if __name__ == "__main__":
    executable, image = sys.argv[1:]
    exercise([executable, image], False)
    exercise([executable], True)
