#!/usr/bin/env python3
"""Exercise BusyBox tar with malformed numeric, PAX, and symlink fields."""

import pathlib
import subprocess
import sys
import tempfile


def octal_field(value, width):
    return ("%0*o" % (width - 1, value)).encode("ascii") + b"\0"


def make_header(name, typeflag, size_field, linkname=b""):
    if len(size_field) != 12:
        raise ValueError("TAR size field must be exactly 12 bytes")
    if len(linkname) > 100:
        raise ValueError("TAR linkname must fit its 100-byte header field")
    header = bytearray(512)
    header[0:100] = name.encode("ascii").ljust(100, b"\0")
    header[100:108] = b"0000644\0"
    header[108:116] = b"0000000\0"
    header[116:124] = b"0000000\0"
    header[124:136] = size_field
    header[136:148] = b"00000000000\0"
    header[148:156] = b"        "
    header[156:157] = typeflag
    header[157:257] = linkname.ljust(100, b"\0")
    header[257:263] = b"ustar\0"
    header[263:265] = b"00"
    checksum = sum(header)
    header[148:156] = ("%06o\0 " % checksum).encode("ascii")
    return bytes(header)


def make_archive(path, size_field):
    header = make_header("invalid-size", b"0", size_field)
    path.write_bytes(header + b"X" + bytes(511) + bytes(1024))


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


def assert_malformed_pax_length_does_not_skip_following_member(busybox):
    with tempfile.TemporaryDirectory(prefix="busybox-tar-pax-") as directory:
        root = pathlib.Path(directory)
        archive = root / "malformed-pax.tar"
        output = root / "output"
        output.mkdir()

        pax_record = b"4294967295 path=ignored\n"
        pax_header = make_header(
            "PaxHeaders/test", b"x", octal_field(len(pax_record), 12)
        )
        next_header = make_header("survivor.txt", b"0", octal_field(2, 12))
        archive.write_bytes(
            pax_header
            + pax_record.ljust(512, b"\0")
            + next_header
            + b"ok"
            + bytes(510)
            + bytes(1024)
        )

        result = subprocess.run(
            [str(busybox), "tar", "-xf", str(archive)],
            cwd=str(output),
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
            check=False,
        )
        survivor = output / "survivor.txt"
        if result.returncode != 0:
            raise AssertionError(
                "malformed PAX record prevented later member extraction: %s"
                % result.stderr
            )
        if not survivor.is_file() or survivor.read_bytes() != b"ok":
            raise AssertionError("valid member after malformed PAX record was lost")


def assert_empty_symlink_target_is_rejected(busybox):
    with tempfile.TemporaryDirectory(prefix="busybox-tar-symlink-") as directory:
        root = pathlib.Path(directory)
        archive = root / "empty-linkname.tar"
        output = root / "output"
        output.mkdir()

        link_header = make_header(
            "empty-target-link", b"2", octal_field(0, 12), linkname=b""
        )
        archive.write_bytes(link_header + bytes(1024))

        result = subprocess.run(
            [str(busybox), "tar", "-xf", str(archive)],
            cwd=str(output),
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
            check=False,
        )
        member = output / "empty-target-link"
        if result.returncode == 0 or "empty target" not in result.stderr:
            raise AssertionError(
                "empty tar symlink target was not rejected clearly: %s"
                % result.stderr
            )
        if member.exists() or member.is_symlink():
            raise AssertionError("extractor created a symlink with an empty target")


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
    assert_malformed_pax_length_does_not_skip_following_member(busybox)
    assert_empty_symlink_target_is_rejected(busybox)
    print("BusyBox tar size, PAX-span, and symlink-target regressions: PASS")
    return 0


if __name__ == "__main__":
    sys.exit(main())
