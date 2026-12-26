#!/usr/bin/env python3
"""Regression tests for mkimage -l checksum exit status."""

from __future__ import annotations

import pathlib
import subprocess
import tempfile
import textwrap


ROOT = pathlib.Path(__file__).resolve().parents[2]
MKIMAGE_SOURCE = ROOT / "trunk/tools/mkimage/src/mkimage.c"

CRC32_STUB = r"""
unsigned long crc32(unsigned long crc, const char *buffer, unsigned int length)
{
    const unsigned char *data = (const unsigned char *)buffer;
    unsigned int bit;

    crc = (crc ^ 0xffffffffUL) & 0xffffffffUL;
    while (length--) {
        crc ^= *data++;
        for (bit = 0; bit < 8U; bit++) {
            if (crc & 1UL)
                crc = (crc >> 1) ^ 0xedb88320UL;
            else
                crc >>= 1;
        }
    }
    return (crc ^ 0xffffffffUL) & 0xffffffffUL;
}
"""


def run(command: list[str], *, expect: int, label: str) -> subprocess.CompletedProcess[str]:
    result = subprocess.run(command, capture_output=True, text=True, check=False)
    if result.returncode != expect:
        raise AssertionError(
            f"{label}: expected exit {expect}, got {result.returncode}\n"
            f"stdout:\n{result.stdout}\nstderr:\n{result.stderr}"
        )
    return result


def main() -> None:
    with tempfile.TemporaryDirectory(prefix="mkimage-crc-") as temporary:
        temp = pathlib.Path(temporary)
        crc_source = temp / "crc32.c"
        tool = temp / "mkimage"
        payload = temp / "kernel.bin"
        image = temp / "valid.trx"

        crc_source.write_text(textwrap.dedent(CRC32_STUB), encoding="utf-8")
        payload.write_bytes(bytes((index * 37 + 11) & 0xff for index in range(257)))

        run(
            [
                "cc",
                "-std=gnu89",
                "-O2",
                "-o",
                str(tool),
                str(MKIMAGE_SOURCE),
                str(crc_source),
            ],
            expect=0,
            label="compile mkimage checksum fixture",
        )
        run(
            [
                str(tool),
                "-A", "mips",
                "-O", "linux",
                "-T", "kernel",
                "-C", "lzma",
                "-a", "81001000",
                "-e", "81001040",
                "-n", "XY-C1",
                "-d", str(payload),
                str(image),
            ],
            expect=0,
            label="create valid image",
        )

        valid = run(
            [str(tool), "-l", str(image)],
            expect=0,
            label="list image with intact header and data CRCs",
        )
        if "XY-C1" not in valid.stdout:
            raise AssertionError("valid image listing did not preserve the board product ID")

        corrupted_header = temp / "bad-header.trx"
        header_bytes = bytearray(image.read_bytes())
        header_bytes[36] ^= 0x01
        corrupted_header.write_bytes(header_bytes)
        bad_header = run(
            [str(tool), "-l", str(corrupted_header)],
            expect=1,
            label="reject image with a bad header CRC",
        )
        if "bad header checksum" not in bad_header.stderr:
            raise AssertionError("bad header CRC did not produce a checksum diagnostic")

        corrupted_data = temp / "bad-data.trx"
        data_bytes = bytearray(image.read_bytes())
        data_bytes[-1] ^= 0x80
        corrupted_data.write_bytes(data_bytes)
        bad_data = run(
            [str(tool), "-l", str(corrupted_data)],
            expect=1,
            label="reject image with a bad data CRC",
        )
        if "has corrupted data" not in bad_data.stderr:
            raise AssertionError("bad data CRC did not produce a checksum diagnostic")

    print("mkimage -l rejects invalid header and payload CRCs: PASS")


if __name__ == "__main__":
    main()
