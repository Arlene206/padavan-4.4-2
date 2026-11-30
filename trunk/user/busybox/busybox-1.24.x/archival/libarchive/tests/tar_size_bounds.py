#!/usr/bin/env python3
"""Exercise BusyBox tar with checksummed headers carrying invalid negative sizes."""

import pathlib
import subprocess
import sys
import tempfile


def make_archive(path, size_field):
    if len(size_field) != 12:
        raise ValueError("TAR size field must be exactly 12 bytes")

    header = bytearray(512)
    header[0:100] = b"invalid-size".ljust(100, b"\0")
    header[100:108] = b"0000644\0"
    header[108:116] = b"0000000\0"
    header[116:124] = b"0000000\0"
    header[124:136] = size_field
    header[136:148] = b"00000000000\0"
    header[148:156] = b"        "
    header[156:157] = b"0"
    header[257:263] = b"ustar\0"
    header[263:265] = b"00"
    checksum = sum(header)
    header[148:156] = ("%06o\0 " % checksum).encode("ascii")

    # Include one data block and an end-of-archive marker. A parser which
    # wraps -1 to a negative off_t can mistakenly create a one-byte member.
    path.write_bytes(bytes(header) + b"X" + bytes(511) + bytes(1024))


def assert_rejected(busybox, size_field, label):
    with tempfile.TemporaryDirectory(prefix="busybox-tar-size-") as directory:
        root = pathlib.Path(directory)
        archive = root / "invalid.tar"
        output = root / "output"
        output.mkdir()
        make_archive(archive, size_field)

        result = subprocess.run(
            [str(busybox), "tar", "-xf", str(archive)],
            cwd=str(output),
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
            check=False,
        )
        member = output / "invalid-size"
        if result.returncode == 0:
            raise AssertionError("%s: malformed archive was accepted" % label)
        if member.exists():
            raise AssertionError("%s: invalid member was created" % label)


def main():
    if len(sys.argv) != 2:
        print("usage: tar_size_bounds.py BUSYBOX", file=sys.stderr)
        return 2

    busybox = pathlib.Path(sys.argv[1]).resolve()
    if not busybox.is_file():
        print("BusyBox binary not found: %s" % busybox, file=sys.stderr)
        return 2

    assert_rejected(busybox, b"-1".ljust(12, b" "), "negative octal size")
    assert_rejected(busybox, b"\xff" * 12, "negative base-256 size")
    print("BusyBox tar rejects negative member sizes before extraction: PASS")
    return 0


if __name__ == "__main__":
    sys.exit(main())
