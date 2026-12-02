#!/usr/bin/env python3
"""Extract the upstream IA-16 GCC packages into a private directory on x86-64."""

import argparse
import gzip
import hashlib
from pathlib import Path
import platform
import subprocess
import tempfile
from urllib.request import urlopen


ARCHIVE = "https://ppa.launchpadcontent.net/tkchia/build-ia16/ubuntu"
INDEX = "dists/jammy/main/binary-amd64/Packages.gz"
PACKAGES = (
    "binutils-ia16-elf", "gcc-ia16-elf", "libgcc1-ia16-elf", "libnewlib-ia16-elf",
)


def download(url):
    with urlopen(url, timeout=60) as response:
        return response.read()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("prefix", type=Path, help="directory that will contain bin/ia16-elf-gcc")
    args = parser.parse_args()
    if platform.machine() != "x86_64":
        parser.error("this installer requires an x86-64 Linux host")

    index = gzip.decompress(download(f"{ARCHIVE}/{INDEX}")).decode("utf-8")
    records = {}
    for stanza in index.split("\n\n"):
        fields = dict(line.split(": ", 1) for line in stanza.splitlines()
                      if line and not line[0].isspace() and ": " in line)
        if fields.get("Package") in PACKAGES:
            records[fields["Package"]] = fields

    args.prefix.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="ia16-") as directory:
        temp = Path(directory)
        for package in PACKAGES:
            fields = records.get(package)
            if fields is None:
                parser.error(f"{package} is missing from the upstream package index")
            print(f"{package} {fields['Version']}", flush=True)
            data = download(f"{ARCHIVE}/{fields['Filename']}")
            if hashlib.sha256(data).hexdigest() != fields["SHA256"]:
                parser.error(f"unexpected SHA-256 for {package}")
            deb = temp / "package.deb"
            deb.write_bytes(data)
            members = subprocess.check_output(["ar", "t", deb], text=True).splitlines()
            payload = next(name for name in members if name.startswith("data.tar"))
            with (temp / payload).open("wb") as stream:
                subprocess.run(["ar", "p", deb, payload], stdout=stream, check=True)
            subprocess.run(["tar", "-xf", temp / payload, "-C", args.prefix], check=True)

    wrapper = args.prefix / "bin" / "ia16-elf-gcc"
    wrapper.parent.mkdir(exist_ok=True)
    wrapper.write_text(
        '#!/bin/sh\n'
        'prefix=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)\n'
        'LD_LIBRARY_PATH="$prefix/usr/x86_64-linux-gnu/ia16-elf/lib'
        '${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" \\\n'
        'exec "$prefix/usr/bin/ia16-elf-gcc" "$@"\n',
        encoding="ascii",
    )
    wrapper.chmod(0o755)
    print(wrapper.resolve())


if __name__ == "__main__":
    main()
