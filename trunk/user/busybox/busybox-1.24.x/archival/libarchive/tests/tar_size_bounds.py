#!/usr/bin/env python3
"""Exercise BusyBox tar with malformed numeric, PAX, and symlink fields."""

import os
import pathlib
import subprocess
import sys
import tempfile


def octal_field(value, width):
    return ("%0*o" % (width - 1, value)).encode("ascii") + b"\0"


def make_pax_record(key, value):
    body = ("%s=%s\n" % (key, value)).encode("ascii")
    length = len(body) + 2
    while True:
        record = str(length).encode("ascii") + b" " + body
        if len(record) == length:
            return record
        length = len(record)


def make_header(name, typeflag, size_field, linkname=b"", mode=0o644,
                mtime_field=b"00000000000\0", uid_field=b"0000000\0",
                gid_field=b"0000000\0", devmajor_field=b"0000000\0",
                devminor_field=b"0000000\0"):
    if len(size_field) != 12:
        raise ValueError("TAR size field must be exactly 12 bytes")
    if len(mtime_field) != 12:
        raise ValueError("TAR mtime field must be exactly 12 bytes")
    if len(uid_field) != 8 or len(gid_field) != 8:
        raise ValueError("TAR uid and gid fields must be exactly 8 bytes")
    if len(devmajor_field) != 8 or len(devminor_field) != 8:
        raise ValueError("TAR device number fields must be exactly 8 bytes")
    if len(linkname) > 100:
        raise ValueError("TAR linkname must fit its 100-byte header field")
    header = bytearray(512)
    header[0:100] = name.encode("ascii").ljust(100, b"\0")
    header[100:108] = octal_field(mode, 8)
    header[108:116] = uid_field
    header[116:124] = gid_field
    header[124:136] = size_field
    header[136:148] = mtime_field
    header[148:156] = b"        "
    header[156:157] = typeflag
    header[157:257] = linkname.ljust(100, b"\0")
    header[257:263] = b"ustar\0"
    header[263:265] = b"00"
    header[329:337] = devmajor_field
    header[337:345] = devminor_field
    checksum = sum(header)
    header[148:156] = ("%06o\0 " % checksum).encode("ascii")
    return bytes(header)


def make_archive(path, size_field):
    header = make_header("invalid-size", b"0", size_field)
    path.write_bytes(header + b"X" + bytes(511) + bytes(1024))


def run_tar(busybox, archive, output, as_root=False, no_same_owner=False):
    # Invoke through the conventional applet symlink. This avoids making the
    # applet name an old-style tar option on BusyBox versions/configurations
    # that retain legacy first-argument option parsing.
    tar = archive.parent / "tar"
    if not tar.exists():
        tar.symlink_to(pathlib.Path(busybox).resolve())
    tar_options = "-xof" if no_same_owner else "-xf"
    command = [str(tar), tar_options, str(archive)]
    if as_root and os.geteuid() != 0:
        command = ["sudo", "-n"] + command
    return subprocess.run(
        command,
        cwd=str(output),
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True,
        check=False,
    )


def run_tar_from_stdin(busybox, archive, output):
    # Reading from stdin forces seek_by_jump() to exercise its ESPIPE/read fallback.
    tar = archive.parent / "tar"
    if not tar.exists():
        tar.symlink_to(pathlib.Path(busybox).resolve())
    return subprocess.run(
        [str(tar), "-xf", "-"],
        cwd=str(output),
        input=archive.read_bytes(),
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        check=False,
    )


def assert_rejected(busybox, size_field, label):
    with tempfile.TemporaryDirectory(prefix="busybox-tar-size-") as directory:
        root = pathlib.Path(directory)
        archive = root / "invalid.tar"
        output = root / "output"
        output.mkdir()
        make_archive(archive, size_field)

        result = run_tar(busybox, archive, output)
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
        stale_name = b"stale-name\0"
        longname_header = make_header(
            "././@LongLink", b"L", octal_field(len(stale_name), 12)
        )
        survivor_payload = b"ok"
        next_header = make_header(
            "survivor.txt", b"0", octal_field(len(survivor_payload), 12)
        )

        target_payload = b"target"
        target_header = make_header(
            "target-file", b"0", octal_field(len(target_payload), 12)
        )
        stale_link = b"stale-target\0"
        longlink_header = make_header(
            "././@LongLink", b"K", octal_field(len(stale_link), 12)
        )
        hardlink_header = make_header(
            "survivor-link", b"1", octal_field(0, 12), linkname=b"target-file"
        )

        archive.write_bytes(
            longname_header + padded_tar_data(stale_name)
            + pax_header + padded_tar_data(pax_record)
            + next_header + padded_tar_data(survivor_payload)
            + target_header + padded_tar_data(target_payload)
            + longlink_header + padded_tar_data(stale_link)
            + pax_header + padded_tar_data(pax_record)
            + hardlink_header + bytes(1024)
        )

        result = run_tar(busybox, archive, output)
        survivor = output / "survivor.txt"
        stale = output / "stale-name"
        target = output / "target-file"
        hardlink = output / "survivor-link"
        if result.returncode != 0:
            raise AssertionError(
                "malformed PAX record prevented later member extraction: %s"
                % result.stderr
            )
        if not survivor.is_file() or survivor.read_bytes() != survivor_payload:
            raise AssertionError("valid member after malformed PAX record was lost")
        if stale.exists() or stale.is_symlink():
            raise AssertionError("malformed PAX left stale GNU L name metadata active")
        if not target.is_file() or not hardlink.is_file():
            raise AssertionError("hard link after malformed PAX was not created")
        if (target.stat().st_dev != hardlink.stat().st_dev
                or target.stat().st_ino != hardlink.stat().st_ino):
            raise AssertionError("malformed PAX left stale GNU K link metadata active")


def assert_pax_record_length_does_not_truncate_before_bounds(busybox):
    with tempfile.TemporaryDirectory(
            prefix="busybox-tar-pax-wide-record-length-") as directory:
        root = pathlib.Path(directory)
        archive = root / "wide-record-length.tar"
        output = root / "output"
        output.mkdir()

        # 2^32 + 18 wraps to 18 when parsed into a 32-bit unsigned int.
        # The body is deliberately an otherwise valid local size override.
        forged_record = b"4294967314 size=1\n"
        if len(forged_record) != 18:
            raise AssertionError("wide PAX length fixture no longer wraps to 18")
        extension = make_header(
            "PaxHeaders/wide-length", b"x",
            octal_field(len(forged_record), 12)
        )
        payload = b"complete-member-payload-must-survive-invalid-PAX-length"
        member = make_header(
            "wide-length-member", b"0", octal_field(len(payload), 12)
        )
        archive.write_bytes(
            extension + padded_tar_data(forged_record)
            + member + padded_tar_data(payload) + bytes(1024)
        )

        result = run_tar(busybox, archive, output)
        extracted = output / "wide-length-member"
        if result.returncode != 0:
            raise AssertionError(
                "invalid oversized PAX record should be skipped safely: %s"
                % result.stderr
            )
        if not extracted.is_file() or extracted.read_bytes() != payload:
            raise AssertionError(
                "wide PAX record length was truncated before remaining-byte validation"
            )


def assert_malformed_pax_record_boundaries_are_rejected(busybox):
    cases = (
        ("underlength-prefix", b"x", b"2 13 path=evil\n"),
        ("signed-length-prefix", b"x", b"+11 size=1\n"),
        ("missing-newline", b"x", b"13 path=evilX"),
        ("missing-key", b"x", b"3 \n"),
        ("global-missing-key", b"g", b"3 \n"),
    )
    for label, typeflag, pax_record in cases:
        with tempfile.TemporaryDirectory(
                prefix="busybox-tar-pax-boundary-%s-" % label) as directory:
            root = pathlib.Path(directory)
            archive = root / "malformed-pax.tar"
            output = root / "output"
            output.mkdir()

            stale_name = b"stale-name\0"
            longname_header = make_header(
                "././@LongLink", b"L", octal_field(len(stale_name), 12)
            )
            pax_header = make_header(
                "PaxHeaders/" + label, typeflag, octal_field(len(pax_record), 12)
            )
            survivor_payload = b"ok"
            survivor_header = make_header(
                "survivor.txt", b"0", octal_field(len(survivor_payload), 12)
            )
            archive.write_bytes(
                longname_header + padded_tar_data(stale_name)
                + pax_header + padded_tar_data(pax_record)
                + survivor_header + padded_tar_data(survivor_payload)
                + bytes(1024)
            )

            result = run_tar(busybox, archive, output)
            survivor = output / "survivor.txt"
            stale = output / "stale-name"
            injected = output / "evil"
            if result.returncode != 0:
                raise AssertionError(
                    "%s PAX record prevented later extraction: %s"
                    % (label, result.stderr)
                )
            if (not survivor.is_file()
                    or survivor.read_bytes() != survivor_payload):
                raise AssertionError(
                    "%s malformed PAX record overrode the survivor path" % label
                )
            if stale.exists() or stale.is_symlink():
                raise AssertionError(
                    "%s malformed PAX record left stale GNU L name active" % label
                )
            if injected.exists() or injected.is_symlink():
                raise AssertionError(
                    "%s malformed PAX record was accepted as a path override" % label
                )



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

        result = run_tar(busybox, archive, output)
        member = output / "empty-target-link"
        if result.returncode == 0 or "empty target" not in result.stderr:
            raise AssertionError(
                "empty tar symlink target was not rejected clearly: %s"
                % result.stderr
            )
        if member.exists() or member.is_symlink():
            raise AssertionError("extractor created a symlink with an empty target")


def extract_archive(busybox, archive, output):
    return run_tar(busybox, archive, output)


def assert_regular_entries_ignore_linkname(busybox):
    with tempfile.TemporaryDirectory(prefix="busybox-tar-linkname-") as directory:
        root = pathlib.Path(directory)
        archive = root / "regular-linkname.tar"
        output = root / "output"
        output.mkdir()
        target = output / "existing-target"
        target.write_bytes(b"not a hard link")
        header = make_header(
            "empty-regular", b"0", octal_field(0, 12),
            linkname=b"existing-target",
        )
        archive.write_bytes(header + bytes(1024))
        result = extract_archive(busybox, archive, output)
        member = output / "empty-regular"
        if result.returncode != 0:
            raise AssertionError(
                "regular file with unused linkname was rejected: %s" % result.stderr
            )
        if not member.is_file() or member.is_symlink() or member.stat().st_size != 0:
            raise AssertionError("regular entry linkname created a non-empty member")
        if member.stat().st_ino == target.stat().st_ino:
            raise AssertionError("regular entry linkname was treated as a hard link")
        if target.read_bytes() != b"not a hard link":
            raise AssertionError("unused regular-file linkname modified its target")


def assert_gnu_longlink_is_not_attached_to_regular_file(busybox):
    with tempfile.TemporaryDirectory(prefix="busybox-tar-longlink-") as directory:
        root = pathlib.Path(directory)
        archive = root / "gnu-longlink.tar"
        output = root / "output"
        output.mkdir()
        target = output / "existing-target"
        target.write_bytes(b"not a hard link")
        longlink = b"existing-target\0"
        longlink_header = make_header(
            "././@LongLink", b"K", octal_field(len(longlink), 12)
        )
        regular_header = make_header(
            "empty-after-longlink", b"0", octal_field(0, 12)
        )
        archive.write_bytes(
            longlink_header
            + longlink.ljust(512, b"\0")
            + regular_header
            + bytes(1024)
        )
        result = extract_archive(busybox, archive, output)
        member = output / "empty-after-longlink"
        if result.returncode != 0:
            raise AssertionError(
                "GNU long-link metadata on a regular file was rejected: %s"
                % result.stderr
            )
        if not member.is_file() or member.is_symlink() or member.stat().st_size != 0:
            raise AssertionError("GNU long-link metadata was applied to a regular file")
        if member.stat().st_ino == target.stat().st_ino:
            raise AssertionError("GNU long-link metadata created an unintended hard link")


def assert_hardlink_type_requires_a_target_and_preserves_valid_links(busybox):
    with tempfile.TemporaryDirectory(prefix="busybox-tar-hardlink-") as directory:
        root = pathlib.Path(directory)
        archive = root / "valid-hardlink.tar"
        output = root / "output"
        output.mkdir()
        payload = b"payload"
        source_header = make_header(
            "source-file", b"0", octal_field(len(payload), 12)
        )
        hardlink_header = make_header(
            "alias-file", b"1", octal_field(0, 12), linkname=b"source-file"
        )
        archive.write_bytes(
            source_header + payload.ljust(512, b"\0")
            + hardlink_header + bytes(1024)
        )
        result = extract_archive(busybox, archive, output)
        source = output / "source-file"
        alias = output / "alias-file"
        if result.returncode != 0:
            raise AssertionError("valid tar hard link failed: %s" % result.stderr)
        if not source.is_file() or not alias.is_file():
            raise AssertionError("valid tar hard link members were not created")
        if source.stat().st_dev != alias.stat().st_dev or source.stat().st_ino != alias.stat().st_ino:
            raise AssertionError("valid tar hard-link entry was not linked to its target")
        if alias.read_bytes() != payload:
            raise AssertionError("valid tar hard-link target content changed")

    with tempfile.TemporaryDirectory(prefix="busybox-tar-gnu-hardlink-") as directory:
        root = pathlib.Path(directory)
        archive = root / "gnu-long-hardlink.tar"
        output = root / "output"
        output.mkdir()
        payload = b"gnu long hard link payload"
        long_name = b"x" * 120
        long_name_data = long_name + b"\0"
        long_link_header = make_header(
            "././@LongLink", b"L", octal_field(len(long_name_data), 12)
        )
        source_header = make_header(
            "source-placeholder", b"0", octal_field(len(payload), 12)
        )
        long_link_target_header = make_header(
            "././@LongLink", b"K", octal_field(len(long_name_data), 12)
        )
        hardlink_header = make_header(
            "alias-file", b"1", octal_field(0, 12)
        )
        archive.write_bytes(
            long_link_header
            + long_name_data.ljust(512, b"\0")
            + source_header
            + payload.ljust(512, b"\0")
            + long_link_target_header
            + long_name_data.ljust(512, b"\0")
            + hardlink_header
            + bytes(1024)
        )
        result = extract_archive(busybox, archive, output)
        source = output / long_name.decode("ascii")
        alias = output / "alias-file"
        if result.returncode != 0:
            raise AssertionError(
                "GNU K metadata for a valid hard link failed: %s" % result.stderr
            )
        if not source.is_file() or not alias.is_file():
            raise AssertionError("GNU long-name hard-link members were not created")
        if source.stat().st_dev != alias.stat().st_dev or source.stat().st_ino != alias.stat().st_ino:
            raise AssertionError("GNU K hard-link target was not preserved")
        if alias.read_bytes() != payload:
            raise AssertionError("GNU K hard-link target content changed")

    with tempfile.TemporaryDirectory(prefix="busybox-tar-empty-hardlink-") as directory:
        root = pathlib.Path(directory)
        archive = root / "empty-hardlink.tar"
        output = root / "output"
        output.mkdir()
        header = make_header(
            "invalid-hardlink", b"1", octal_field(0, 12), linkname=b""
        )
        archive.write_bytes(header + bytes(1024))
        result = extract_archive(busybox, archive, output)
        member = output / "invalid-hardlink"
        if result.returncode == 0 or "empty hard link target" not in result.stderr:
            raise AssertionError(
                "empty hard-link target was not rejected clearly: %s" % result.stderr
            )
        if member.exists() or member.is_symlink():
            raise AssertionError("extractor created a regular file for an empty hard link")


def assert_missing_hardlink_target_returns_failure(busybox):
    with tempfile.TemporaryDirectory(prefix="busybox-tar-missing-hardlink-") as directory:
        root = pathlib.Path(directory)
        archive = root / "missing-hardlink-target.tar"
        output = root / "output"
        output.mkdir()
        hardlink_header = make_header(
            "orphan-alias", b"1", octal_field(0, 12), linkname=b"missing-source"
        )
        archive.write_bytes(hardlink_header + bytes(1024))

        result = extract_archive(busybox, archive, output)
        member = output / "orphan-alias"
        if result.returncode == 0:
            raise AssertionError(
                "failed hard-link creation was reported as a successful extraction"
            )
        if member.exists() or member.is_symlink():
            raise AssertionError("extractor published an orphan hard-link member")



def padded_tar_data(data):
    return data + bytes((-len(data)) % 512)


def assert_oversized_gnu_longname_is_skipped(busybox):
    with tempfile.TemporaryDirectory(prefix="busybox-tar-longname-limit-") as directory:
        root = pathlib.Path(directory)
        archive = root / "oversized-longname.tar"
        output = root / "output"
        output.mkdir()

        size = 0xFFFFF + 1
        stale_name = b"stale-name\0"
        stale_extension = make_header(
            "././@LongLink", b"L", octal_field(len(stale_name), 12)
        )
        extension = make_header(
            "././@LongLink", b"L", octal_field(size, 12)
        )
        member = make_header(
            "after-longname", b"0", octal_field(2, 12)
        )
        archive.write_bytes(
            stale_extension + padded_tar_data(stale_name)
            + extension + padded_tar_data(bytes(size))
            + member + b"ok" + bytes(510) + bytes(1024)
        )

        result = extract_archive(busybox, archive, output)
        extracted = output / "after-longname"
        if result.returncode != 0:
            raise AssertionError(
                "oversized GNU L metadata blocked the following member: %s"
                % result.stderr
            )
        if not extracted.is_file() or extracted.read_bytes() != b"ok":
            raise AssertionError("member after oversized GNU L metadata was lost")
        if (output / "stale-name").exists():
            raise AssertionError("stale GNU L metadata survived an oversized extension")


def assert_oversized_gnu_longlink_is_skipped(busybox):
    with tempfile.TemporaryDirectory(prefix="busybox-tar-longlink-limit-") as directory:
        root = pathlib.Path(directory)
        archive = root / "oversized-longlink.tar"
        output = root / "output"
        output.mkdir()

        size = 0xFFFFF + 1
        target = make_header(
            "target-file", b"0", octal_field(2, 12)
        )
        stale_target = b"stale-target\0"
        stale_extension = make_header(
            "././@LongLink", b"K", octal_field(len(stale_target), 12)
        )
        extension = make_header(
            "././@LongLink", b"K", octal_field(size, 12)
        )
        link = make_header(
            "valid-link", b"2", octal_field(0, 12), linkname=b"target-file"
        )
        archive.write_bytes(
            target + b"ok" + bytes(510)
            + stale_extension + padded_tar_data(stale_target)
            + extension + padded_tar_data(bytes(size))
            + link + bytes(1024)
        )

        result = extract_archive(busybox, archive, output)
        extracted_target = output / "target-file"
        extracted_link = output / "valid-link"
        if result.returncode != 0:
            raise AssertionError(
                "oversized GNU K metadata blocked the valid link: %s"
                % result.stderr
            )
        if not extracted_target.is_file() or extracted_target.read_bytes() != b"ok":
            raise AssertionError("regular target preceding oversized GNU K was lost")
        if not extracted_link.is_symlink() or extracted_link.readlink() != pathlib.Path("target-file"):
            raise AssertionError("raw header link target was not used after oversized GNU K")



def assert_oversized_pax_header_is_skipped(busybox):
    with tempfile.TemporaryDirectory(prefix="busybox-tar-pax-limit-") as directory:
        root = pathlib.Path(directory)
        archive = root / "oversized-pax.tar"
        output = root / "output"
        output.mkdir()

        size = 0xFFFFF + 1
        stale_name = b"stale-name\0"
        stale_name_header = make_header(
            "././@LongLink", b"L", octal_field(len(stale_name), 12)
        )
        pax_header = make_header(
            "PaxHeaders/oversized", b"x", octal_field(size, 12)
        )
        after_pax = make_header(
            "after-pax", b"0", octal_field(2, 12)
        )
        target_payload = b"ok"
        target = make_header(
            "target-file", b"0", octal_field(len(target_payload), 12)
        )
        stale_link = b"stale-target\0"
        stale_link_header = make_header(
            "././@LongLink", b"K", octal_field(len(stale_link), 12)
        )
        hardlink = make_header(
            "alias-after-pax", b"1", octal_field(0, 12), linkname=b"target-file"
        )

        archive.write_bytes(
            stale_name_header + padded_tar_data(stale_name)
            + pax_header + padded_tar_data(bytes(size))
            + after_pax + b"ok".ljust(512, b"\0")
            + target + target_payload.ljust(512, b"\0")
            + stale_link_header + padded_tar_data(stale_link)
            + pax_header + padded_tar_data(bytes(size))
            + hardlink + bytes(1024)
        )

        result = extract_archive(busybox, archive, output)
        extracted = output / "after-pax"
        stale = output / "stale-name"
        target_path = output / "target-file"
        alias = output / "alias-after-pax"
        if result.returncode != 0:
            raise AssertionError(
                "oversized PAX metadata blocked a following member: %s"
                % result.stderr
            )
        if not extracted.is_file() or extracted.read_bytes() != b"ok":
            raise AssertionError("GNU L name metadata survived an oversized PAX header")
        if stale.exists() or stale.is_symlink():
            raise AssertionError("stale GNU L metadata survived oversized PAX")
        if not target_path.is_file() or not alias.is_file():
            raise AssertionError("hard-link member after oversized PAX was not created")
        if (target_path.stat().st_dev != alias.stat().st_dev
                or target_path.stat().st_ino != alias.stat().st_ino):
            raise AssertionError("stale GNU K metadata survived oversized PAX")




def assert_zero_mode_directory_can_be_extracted(busybox):
    with tempfile.TemporaryDirectory(
            prefix="busybox-tar-zero-mode-directory-") as directory:
        root = pathlib.Path(directory)
        archive = root / "zero-mode-directory.tar"
        output = root / "output"
        output.mkdir()
        header = make_header(
            "zero-mode-directory", b"5", octal_field(0, 12), mode=0
        )
        archive.write_bytes(header + bytes(1024))

        result = run_tar(busybox, archive, output, no_same_owner=True)
        if result.returncode != 0:
            raise AssertionError(
                "mode-000 directory could not be opened safely during extraction: %s"
                % result.stderr
            )
        extracted = output / "zero-mode-directory"
        if not extracted.is_dir():
            raise AssertionError("mode-000 directory was not extracted")
        if extracted.stat().st_mode & 0o777 != 0:
            raise AssertionError("mode-000 directory permissions were not restored")


def assert_dot_directory_entries_preserve_extraction_root(busybox):
    for member_name in (".", "./", "./.", "././"):
        with tempfile.TemporaryDirectory(
                prefix="busybox-tar-root-dir-") as directory:
            root = pathlib.Path(directory)
            archive = root / "root-directory.tar"
            output = root / "output"
            output.mkdir()
            output.chmod(0o710)
            before = output.stat()
            before_mode = before.st_mode & 0o777

            root_header = make_header(
                member_name, b"5", octal_field(0, 12), mode=0
            )
            payload = b"ok"
            file_header = make_header(
                "after-root-entry", b"0", octal_field(len(payload), 12)
            )
            archive.write_bytes(
                root_header + file_header + padded_tar_data(payload) + bytes(1024)
            )

            try:
                result = run_tar(
                    busybox, archive, output, as_root=True, no_same_owner=True
                )
                if result.returncode != 0:
                    raise AssertionError(
                        "dot directory entry blocked following extraction: %s"
                        % result.stderr
                    )
                after = output.stat()
                if (after.st_mode & 0o777) != before_mode:
                    raise AssertionError(
                        "dot directory entry changed extraction-root permissions"
                    )
                if after.st_uid != before.st_uid:
                    raise AssertionError(
                        "dot directory entry changed extraction-root ownership"
                    )
                extracted = output / "after-root-entry"
                if not extracted.is_file() or extracted.read_bytes() != payload:
                    raise AssertionError(
                        "member after ignored dot directory entry was not extracted"
                    )
            finally:
                # Restore access even when exercising the vulnerable behavior,
                # so TemporaryDirectory cleanup remains deterministic.
                output.chmod(before_mode)


def assert_hardlink_to_symlink_does_not_change_target_mode(busybox):
    with tempfile.TemporaryDirectory(
            prefix="busybox-tar-hardlink-symlink-mode-") as directory:
        root = pathlib.Path(directory)
        archive = root / "hardlink-symlink.tar"
        output = root / "output"
        outside = root / "outside"
        output.mkdir()
        outside.mkdir()
        sentinel = outside / "keep"
        sentinel.write_bytes(b"preserve-this-file")
        sentinel.chmod(0o600)
        original_owner = sentinel.stat().st_uid

        symlink = make_header(
            "symlink-source", b"2", octal_field(0, 12),
            linkname=b"../outside/keep"
        )
        hardlink = make_header(
            "hardlink-alias", b"1", octal_field(0, 12),
            linkname=b"symlink-source", mode=0o644
        )
        archive.write_bytes(symlink + hardlink + bytes(1024))

        result = run_tar(busybox, archive, output, as_root=True)
        source = output / "symlink-source"
        alias = output / "hardlink-alias"
        if result.returncode != 0:
            raise AssertionError(
                "hardlink to archive symlink failed: %s" % result.stderr
            )
        if not source.is_symlink() or not alias.is_symlink():
            raise AssertionError("hardlink to symlink did not preserve symlink inode")
        if source.lstat().st_ino != alias.lstat().st_ino:
            raise AssertionError("hardlink alias does not share the symlink inode")
        sentinel_stat = sentinel.stat()
        if sentinel_stat.st_uid != original_owner:
            raise AssertionError(
                "hardlink ownership restoration followed the symlink into an outside file"
            )
        if sentinel_stat.st_mode & 0o777 != 0o600:
            raise AssertionError(
                "hardlink permission restoration followed the symlink into an outside file"
            )


def assert_parser_overrides_cannot_escape(busybox):
    cases = ("pax-path", "gnu-longname", "gnu-longlink")
    payload = b"outside-data"

    for label in cases:
        with tempfile.TemporaryDirectory(
                prefix="busybox-tar-effective-path-%s-" % label) as directory:
            root = pathlib.Path(directory)
            archive = root / "override.tar"
            output = root / "output"
            outside = root / "outside"
            output.mkdir()
            outside.write_bytes(b"preserve-this-file")

            member = make_header(
                "safe-member", b"0", octal_field(len(payload), 12)
            )
            if label == "pax-path":
                record = make_pax_record("path", "../outside")
                extension = make_header(
                    "PaxHeaders/path", b"x", octal_field(len(record), 12)
                )
                archive.write_bytes(
                    extension + padded_tar_data(record)
                    + member + padded_tar_data(payload) + bytes(1024)
                )
            elif label == "gnu-longname":
                longname = b"../outside\0"
                extension = make_header(
                    "././@LongLink", b"L", octal_field(len(longname), 12)
                )
                archive.write_bytes(
                    extension + padded_tar_data(longname)
                    + member + padded_tar_data(payload) + bytes(1024)
                )
            else:
                target_payload = b"target"
                target = make_header(
                    "safe-target", b"0", octal_field(len(target_payload), 12)
                )
                linkname = b"../outside\0"
                extension = make_header(
                    "././@LongLink", b"K", octal_field(len(linkname), 12)
                )
                hardlink = make_header(
                    "escaped-hardlink", b"1", octal_field(0, 12),
                    linkname=b"safe-target"
                )
                archive.write_bytes(
                    target + padded_tar_data(target_payload)
                    + extension + padded_tar_data(linkname)
                    + hardlink + bytes(1024)
                )

            result = run_tar(busybox, archive, output)
            if label == "gnu-longlink":
                if result.returncode == 0:
                    raise AssertionError(
                        "GNU K target override escaped extraction root"
                    )
                if (output / "escaped-hardlink").exists():
                    raise AssertionError("unsafe GNU K hardlink was created")
            else:
                if result.returncode != 0:
                    raise AssertionError(
                        "%s PAX/GNU name override failed: %s"
                        % (label, result.stderr)
                    )
                sanitized = output / "outside"
                if (not sanitized.is_file()
                        or sanitized.read_bytes() != payload):
                    raise AssertionError(
                        "%s name override was not sanitized inside extraction root"
                        % label
                    )

            if outside.read_bytes() != b"preserve-this-file":
                raise AssertionError(
                    "%s override modified a file outside the extraction root"
                    % label
                )



def assert_pax_path_override_cannot_follow_symlink_parent(busybox):
    with tempfile.TemporaryDirectory(
            prefix="busybox-tar-pax-symlink-parent-") as directory:
        root = pathlib.Path(directory)
        archive = root / "pax-symlink-parent.tar"
        output = root / "output"
        outside = root / "outside"
        output.mkdir()
        outside.mkdir()
        sentinel = outside / "keep"
        sentinel.write_bytes(b"preserve-this-file")

        symlink = make_header(
            "escape-link", b"2", octal_field(0, 12), linkname=b"../outside"
        )
        record = make_pax_record("path", "escape-link/pwned.txt")
        extension = make_header(
            "PaxHeaders/escape", b"x", octal_field(len(record), 12)
        )
        payload = b"outside-data"
        member = make_header(
            "safe-member", b"0", octal_field(len(payload), 12)
        )
        archive.write_bytes(
            symlink
            + extension + padded_tar_data(record)
            + member + padded_tar_data(payload)
            + bytes(1024)
        )

        result = run_tar(busybox, archive, output)
        if result.returncode == 0:
            raise AssertionError(
                "PAX path override followed a symlink parent during extraction"
            )
        if not (output / "escape-link").is_symlink():
            raise AssertionError("archive symlink setup was not extracted")
        if (outside / "pwned.txt").exists():
            raise AssertionError("PAX path override wrote through a symlink outside the root")
        if sentinel.read_bytes() != b"preserve-this-file":
            raise AssertionError("PAX symlink-parent test modified the outside sentinel")


def assert_symlink_parent_does_not_escape(busybox):
    with tempfile.TemporaryDirectory(prefix="busybox-tar-symlink-parent-") as directory:
        root = pathlib.Path(directory)
        archive = root / "symlink-parent.tar"
        output = root / "output"
        outside = root / "outside"
        output.mkdir()
        outside.mkdir()

        link_header = make_header(
            "escape-link", b"2", octal_field(0, 12), linkname=b"../outside"
        )
        payload = b"outside-data"
        child_header = make_header(
            "escape-link/pwned.txt", b"0", octal_field(len(payload), 12)
        )
        archive.write_bytes(
            link_header + child_header + payload.ljust(512, b"\0") + bytes(1024)
        )

        result = run_tar(busybox, archive, output)
        created_link = output / "escape-link"
        escaped_file = outside / "pwned.txt"
        if not created_link.is_symlink() or created_link.readlink() != pathlib.Path("../outside"):
            raise AssertionError("archive symlink entry was not created as expected")
        if result.returncode == 0:
            raise AssertionError("tar followed a symlink parent during extraction")
        if escaped_file.exists():
            raise AssertionError("tar wrote a member outside the extraction root")



def assert_pax_linkpath_overrides_are_validated(busybox):
    with tempfile.TemporaryDirectory(prefix="busybox-tar-pax-linkpath-") as directory:
        root = pathlib.Path(directory)
        archive = root / "pax-linkpath.tar"
        output = root / "output"
        output.mkdir()

        # PAX linkpath is not limited by the 100-byte ustar linkname field.
        symlink_target = "../outside/" + "component-" * 12
        symlink_record = make_pax_record("linkpath", symlink_target)
        symlink_extension = make_header(
            "PaxHeaders/symlink", b"x", octal_field(len(symlink_record), 12)
        )
        symlink = make_header(
            "long-symlink", b"2", octal_field(0, 12),
            linkname=b"raw-link-target"
        )

        # A PAX path and linkpath pair must resolve a valid hard link whose
        # effective source is longer than the traditional ustar field.
        long_target = "nested/" + "component-" * 12
        directory_header = make_header(
            "nested", b"5", octal_field(0, 12), mode=0o755
        )
        target_record = make_pax_record("path", long_target)
        target_extension = make_header(
            "PaxHeaders/target", b"x", octal_field(len(target_record), 12)
        )
        payload = b"pax-hardlink-target"
        target = make_header(
            "raw-target", b"0", octal_field(len(payload), 12)
        )
        link_record = make_pax_record("linkpath", long_target)
        link_extension = make_header(
            "PaxHeaders/link", b"x", octal_field(len(link_record), 12)
        )
        hardlink = make_header(
            "long-alias", b"1", octal_field(0, 12), linkname=b"raw-target"
        )
        archive.write_bytes(
            symlink_extension + padded_tar_data(symlink_record)
            + symlink + directory_header
            + target_extension + padded_tar_data(target_record)
            + target + padded_tar_data(payload)
            + link_extension + padded_tar_data(link_record)
            + hardlink + bytes(1024)
        )

        result = run_tar(busybox, archive, output)
        symlink_path = output / "long-symlink"
        target_path = output / long_target
        alias_path = output / "long-alias"
        if result.returncode != 0:
            raise AssertionError("valid PAX linkpath overrides failed: %s" % result.stderr)
        if not symlink_path.is_symlink() or os.readlink(str(symlink_path)) != symlink_target:
            raise AssertionError("PAX linkpath did not override the symlink header target")
        if not target_path.is_file() or target_path.read_bytes() != payload:
            raise AssertionError("PAX path did not create the long hardlink source")
        if not alias_path.is_file():
            raise AssertionError("PAX linkpath did not create the hardlink alias")
        if (target_path.stat().st_dev != alias_path.stat().st_dev
                or target_path.stat().st_ino != alias_path.stat().st_ino):
            raise AssertionError("PAX linkpath did not use the effective long hardlink source")

    with tempfile.TemporaryDirectory(prefix="busybox-tar-pax-linkpath-escape-") as directory:
        root = pathlib.Path(directory)
        archive = root / "pax-linkpath-escape.tar"
        output = root / "output"
        outside = root / "outside"
        output.mkdir()
        outside.mkdir()
        sentinel = outside / "keep"
        sentinel.write_bytes(b"preserve-this-file")

        safe_payload = b"safe-target"
        safe_target = make_header(
            "safe-target", b"0", octal_field(len(safe_payload), 12)
        )
        unsafe_record = make_pax_record("linkpath", "../outside/keep")
        extension = make_header(
            "PaxHeaders/unsafe-link", b"x", octal_field(len(unsafe_record), 12)
        )
        unsafe_hardlink = make_header(
            "unsafe-alias", b"1", octal_field(0, 12),
            linkname=b"safe-target"
        )
        archive.write_bytes(
            safe_target + padded_tar_data(safe_payload)
            + extension + padded_tar_data(unsafe_record)
            + unsafe_hardlink + bytes(1024)
        )

        result = run_tar(busybox, archive, output)
        alias = output / "unsafe-alias"
        if result.returncode == 0:
            raise AssertionError("unsafe PAX linkpath hardlink target was accepted")
        if alias.exists() or alias.is_symlink():
            raise AssertionError("unsafe PAX linkpath created a hardlink alias")
        if sentinel.read_bytes() != b"preserve-this-file":
            raise AssertionError("unsafe PAX linkpath modified the outside sentinel")



def assert_global_pax_path_and_linkpath_are_rejected(busybox):
    cases = (
        ("path", "global-name", (
            make_header("member-a", b"0", octal_field(1, 12)),
            padded_tar_data(b"a"),
            make_header("member-b", b"0", octal_field(1, 12)),
            padded_tar_data(b"b"),
        ), ("member-a", "member-b")),
        ("linkpath", "global-target", (
            make_header(
                "link-a", b"2", octal_field(0, 12),
                linkname=b"header-target-a"
            ),
            make_header(
                "link-b", b"2", octal_field(0, 12),
                linkname=b"header-target-b"
            ),
            make_header("regular-after-links", b"0", octal_field(1, 12)),
            padded_tar_data(b"x"),
        ), ("link-a", "link-b", "regular-after-links")),
    )

    for key, value, following, member_names in cases:
        with tempfile.TemporaryDirectory(
                prefix="busybox-tar-global-pax-%s-" % key) as directory:
            root = pathlib.Path(directory)
            archive = root / "global-pax.tar"
            output = root / "output"
            output.mkdir()

            record = make_pax_record(key, value)
            global_header = make_header(
                "pax_global_header", b"g", octal_field(len(record), 12)
            )
            archive.write_bytes(
                global_header + padded_tar_data(record)
                + b"".join(following) + bytes(1024)
            )

            result = run_tar(busybox, archive, output)
            if result.returncode == 0:
                raise AssertionError(
                    "global PAX %s was silently accepted" % key
                )
            for member_name in member_names:
                member = output / member_name
                if member.exists() or member.is_symlink():
                    raise AssertionError(
                        "global PAX %s allowed following member %s to extract"
                        % (key, member_name)
                    )

    # Other global records remain ignorable; only unsupported member-identity
    # overrides are rejected rather than rejecting every typeflag-g header.
    with tempfile.TemporaryDirectory(
            prefix="busybox-tar-global-pax-comment-") as directory:
        root = pathlib.Path(directory)
        archive = root / "global-comment.tar"
        output = root / "output"
        output.mkdir()
        record = make_pax_record("comment", "metadata-only")
        global_header = make_header(
            "pax_global_header", b"g", octal_field(len(record), 12)
        )
        payload = b"accepted"
        member = make_header(
            "after-global-comment", b"0", octal_field(len(payload), 12)
        )
        archive.write_bytes(
            global_header + padded_tar_data(record)
            + member + padded_tar_data(payload) + bytes(1024)
        )

        result = run_tar(busybox, archive, output)
        extracted = output / "after-global-comment"
        if result.returncode != 0:
            raise AssertionError(
                "unrelated global PAX comment was rejected: %s" % result.stderr
            )
        if not extracted.is_file() or extracted.read_bytes() != payload:
            raise AssertionError(
                "member after unrelated global PAX comment was not extracted"
            )



def assert_pax_override_order_and_empty_value_deletion(busybox):
    with tempfile.TemporaryDirectory(
            prefix="busybox-tar-pax-override-order-") as directory:
        root = pathlib.Path(directory)
        archive = root / "pax-override-order.tar"
        output = root / "output"
        output.mkdir()

        stale_name = b"stale-gnu-name\0"
        longname_header = make_header(
            "././@LongLink", b"L", octal_field(len(stale_name), 12)
        )
        first_name = "first-pax-name"
        final_name = "last-pax-name"
        name_records = (
            make_pax_record("path", first_name)
            + make_pax_record("path", final_name)
        )
        name_extension = make_header(
            "PaxHeaders/name", b"x", octal_field(len(name_records), 12)
        )
        payload = b"ordered-name"
        raw_name = make_header(
            "raw-name", b"0", octal_field(len(payload), 12)
        )

        stale_link = b"stale-gnu-link-target\0"
        longlink_header = make_header(
            "././@LongLink", b"K", octal_field(len(stale_link), 12)
        )
        first_target = "first-link-target"
        final_target = "last-link-target"
        link_records = (
            make_pax_record("linkpath", first_target)
            + make_pax_record("linkpath", final_target)
        )
        link_extension = make_header(
            "PaxHeaders/link", b"x", octal_field(len(link_records), 12)
        )
        raw_link = make_header(
            "pax-symlink", b"2", octal_field(0, 12),
            linkname=b"raw-link-target"
        )

        archive.write_bytes(
            longname_header + padded_tar_data(stale_name)
            + name_extension + padded_tar_data(name_records)
            + raw_name + padded_tar_data(payload)
            + longlink_header + padded_tar_data(stale_link)
            + link_extension + padded_tar_data(link_records)
            + raw_link + bytes(1024)
        )

        result = run_tar(busybox, archive, output)
        named = output / final_name
        stale_named = output / "stale-gnu-name"
        linked = output / "pax-symlink"
        if result.returncode != 0:
            raise AssertionError(
                "ordered PAX overrides after GNU L/K failed: %s" % result.stderr
            )
        if not named.is_file() or named.read_bytes() != payload:
            raise AssertionError("last PAX path record did not override prior name metadata")
        if stale_named.exists() or stale_named.is_symlink():
            raise AssertionError("PAX path did not override preceding GNU L metadata")
        if not linked.is_symlink() or os.readlink(str(linked)) != final_target:
            raise AssertionError("last PAX linkpath record did not override prior link metadata")

    with tempfile.TemporaryDirectory(
            prefix="busybox-tar-pax-empty-delete-") as directory:
        root = pathlib.Path(directory)
        archive = root / "pax-empty-delete.tar"
        output = root / "output"
        output.mkdir()

        stale_name = b"stale-name\0"
        longname_header = make_header(
            "././@LongLink", b"L", octal_field(len(stale_name), 12)
        )
        empty_path_record = make_pax_record("path", "")
        empty_path_header = make_header(
            "PaxHeaders/delete-name", b"x",
            octal_field(len(empty_path_record), 12)
        )
        member_payload = b"raw-name-fallback"
        raw_member = make_header(
            "raw-member", b"0", octal_field(len(member_payload), 12)
        )

        source_payload = b"hardlink-source"
        source_header = make_header(
            "source-file", b"0", octal_field(len(source_payload), 12)
        )
        stale_link = b"stale-link-target\0"
        longlink_header = make_header(
            "././@LongLink", b"K", octal_field(len(stale_link), 12)
        )
        empty_link_record = make_pax_record("linkpath", "")
        empty_link_header = make_header(
            "PaxHeaders/delete-link", b"x",
            octal_field(len(empty_link_record), 12)
        )
        raw_hardlink = make_header(
            "raw-alias", b"1", octal_field(0, 12),
            linkname=b"source-file"
        )

        archive.write_bytes(
            longname_header + padded_tar_data(stale_name)
            + empty_path_header + padded_tar_data(empty_path_record)
            + raw_member + padded_tar_data(member_payload)
            + source_header + padded_tar_data(source_payload)
            + longlink_header + padded_tar_data(stale_link)
            + empty_link_header + padded_tar_data(empty_link_record)
            + raw_hardlink + bytes(1024)
        )

        result = run_tar(busybox, archive, output)
        fallback = output / "raw-member"
        stale_named = output / "stale-name"
        source = output / "source-file"
        alias = output / "raw-alias"
        if result.returncode != 0:
            raise AssertionError(
                "empty PAX deletion did not fall back to ustar fields: %s"
                % result.stderr
            )
        if not fallback.is_file() or fallback.read_bytes() != member_payload:
            raise AssertionError("empty PAX path did not restore the ustar member name")
        if stale_named.exists() or stale_named.is_symlink():
            raise AssertionError("stale GNU L name metadata survived empty PAX path")
        if not source.is_file() or not alias.is_file():
            raise AssertionError("empty PAX linkpath did not restore the ustar hardlink target")
        if (source.stat().st_dev != alias.stat().st_dev
                or source.stat().st_ino != alias.stat().st_ino):
            raise AssertionError("empty PAX linkpath did not use the ustar hardlink target")



def assert_pax_path_and_linkpath_reject_embedded_nul(busybox):
    with tempfile.TemporaryDirectory(
            prefix="busybox-tar-pax-path-nul-") as directory:
        root = pathlib.Path(directory)
        archive = root / "pax-path-nul.tar"
        output = root / "output"
        output.mkdir()

        record = make_pax_record("path", "truncated-name\0hidden")
        extension = make_header(
            "PaxHeaders/nul-path", b"x", octal_field(len(record), 12)
        )
        payload = b"must-not-be-extracted"
        raw_member = make_header(
            "raw-member", b"0", octal_field(len(payload), 12)
        )
        archive.write_bytes(
            extension + padded_tar_data(record)
            + raw_member + padded_tar_data(payload) + bytes(1024)
        )

        result = run_tar(busybox, archive, output)
        truncated = output / "truncated-name"
        raw = output / "raw-member"
        if (result.returncode == 0
                or "NUL byte in per-file PAX path attribute" not in result.stderr):
            raise AssertionError(
                "embedded NUL in PAX path was not rejected: %s" % result.stderr
            )
        if truncated.exists() or truncated.is_symlink():
            raise AssertionError("PAX path was truncated at an embedded NUL")
        if raw.exists() or raw.is_symlink():
            raise AssertionError("member after invalid PAX path was extracted")

    with tempfile.TemporaryDirectory(
            prefix="busybox-tar-pax-linkpath-nul-") as directory:
        root = pathlib.Path(directory)
        archive = root / "pax-linkpath-nul.tar"
        output = root / "output"
        output.mkdir()

        source_payload = b"preserve-the-source-inode"
        source = make_header(
            "source-target", b"0", octal_field(len(source_payload), 12)
        )
        link_record = make_pax_record("linkpath", "source-target\0hidden")
        extension = make_header(
            "PaxHeaders/nul-linkpath", b"x",
            octal_field(len(link_record), 12)
        )
        alias = make_header(
            "hard-alias", b"1", octal_field(0, 12),
            linkname=b"missing-target"
        )
        archive.write_bytes(
            source + padded_tar_data(source_payload)
            + extension + padded_tar_data(link_record)
            + alias + bytes(1024)
        )

        result = run_tar(busybox, archive, output)
        source_path = output / "source-target"
        alias_path = output / "hard-alias"
        if (result.returncode == 0
                or "NUL byte in per-file PAX linkpath attribute" not in result.stderr):
            raise AssertionError(
                "embedded NUL in PAX linkpath was not rejected: %s" % result.stderr
            )
        if not source_path.is_file() or source_path.read_bytes() != source_payload:
            raise AssertionError("invalid PAX linkpath damaged the preceding source")
        if alias_path.exists() or alias_path.is_symlink():
            raise AssertionError("PAX linkpath was truncated into a valid hardlink target")



def assert_pax_size_overrides_member_data_and_preserves_following_header(busybox):
    cases = (
        ("larger", 1, ("2",), b"pax-payload-larger"),
        ("smaller", 64, (), b"pax"),
    )
    for label, header_size, earlier_values, payload in cases:
        with tempfile.TemporaryDirectory(
                prefix="busybox-tar-pax-size-%s-" % label) as directory:
            root = pathlib.Path(directory)
            archive = root / "pax-size.tar"
            output = root / "output"
            output.mkdir()

            records = b"".join(
                make_pax_record("size", value) for value in earlier_values
            )
            records += make_pax_record("size", str(len(payload)))
            extension = make_header(
                "PaxHeaders/%s" % label, b"x", octal_field(len(records), 12)
            )
            member = make_header(
                "member-%s" % label, b"0", octal_field(header_size, 12)
            )
            following_payload = b"following-member"
            following = make_header(
                "following-%s" % label, b"0",
                octal_field(len(following_payload), 12)
            )
            archive.write_bytes(
                extension + padded_tar_data(records)
                + member + padded_tar_data(payload)
                + following + padded_tar_data(following_payload)
                + bytes(1024)
            )

            result = run_tar(busybox, archive, output)
            extracted = output / ("member-%s" % label)
            after = output / ("following-%s" % label)
            if result.returncode != 0:
                raise AssertionError(
                    "PAX size override failed for %s: %s" % (label, result.stderr)
                )
            if not extracted.is_file() or extracted.read_bytes() != payload:
                raise AssertionError(
                    "PAX size did not control the %s member payload length" % label
                )
            if not after.is_file() or after.read_bytes() != following_payload:
                raise AssertionError(
                    "PAX size changed following-member archive framing for %s" % label
                )


def assert_empty_pax_size_deletes_pending_override(busybox):
    with tempfile.TemporaryDirectory(
            prefix="busybox-tar-pax-size-delete-") as directory:
        root = pathlib.Path(directory)
        archive = root / "pax-size-delete.tar"
        output = root / "output"
        output.mkdir()

        payload = b"ustar-fallback"
        records = (
            make_pax_record("size", "3")
            + make_pax_record("size", "")
        )
        extension = make_header(
            "PaxHeaders/delete-size", b"x", octal_field(len(records), 12)
        )
        member = make_header(
            "fallback-member", b"0", octal_field(len(payload), 12)
        )
        following_payload = b"after-delete"
        following = make_header(
            "after-delete", b"0", octal_field(len(following_payload), 12)
        )
        archive.write_bytes(
            extension + padded_tar_data(records)
            + member + padded_tar_data(payload)
            + following + padded_tar_data(following_payload)
            + bytes(1024)
        )

        result = run_tar(busybox, archive, output)
        extracted = output / "fallback-member"
        after = output / "after-delete"
        if result.returncode != 0:
            raise AssertionError(
                "empty PAX size did not restore ustar framing: %s" % result.stderr
            )
        if not extracted.is_file() or extracted.read_bytes() != payload:
            raise AssertionError("empty PAX size did not restore the ustar size field")
        if not after.is_file() or after.read_bytes() != following_payload:
            raise AssertionError("empty PAX size deletion misframed the following member")


def assert_invalid_and_unsupported_pax_sizes_are_rejected(busybox):
    for label, value in (
            ("negative", "-1"),
            ("signed", "+1"),
            ("suffix", "12x"),
            ("overflow", "9223372036854775808"),
            ("embedded-nul", "1" + chr(0) + "hidden")):
        with tempfile.TemporaryDirectory(
                prefix="busybox-tar-pax-size-invalid-%s-" % label) as directory:
            root = pathlib.Path(directory)
            archive = root / "invalid-pax-size.tar"
            output = root / "output"
            output.mkdir()

            record = make_pax_record("size", value)
            extension = make_header(
                "PaxHeaders/invalid-size", b"x", octal_field(len(record), 12)
            )
            payload = b"must-not-be-extracted"
            member = make_header(
                "invalid-size-member", b"0", octal_field(len(payload), 12)
            )
            archive.write_bytes(
                extension + padded_tar_data(record)
                + member + padded_tar_data(payload) + bytes(1024)
            )
            result = run_tar(busybox, archive, output)
            extracted = output / "invalid-size-member"
            if result.returncode == 0 or (
                    "invalid per-file PAX size attribute" not in result.stderr):
                raise AssertionError(
                    "invalid PAX size %s was not rejected: %s" % (label, result.stderr)
                )
            if extracted.exists() or extracted.is_symlink():
                raise AssertionError("invalid PAX size created a member")

    with tempfile.TemporaryDirectory(
            prefix="busybox-tar-pax-global-size-") as directory:
        root = pathlib.Path(directory)
        archive = root / "global-size.tar"
        output = root / "output"
        output.mkdir()
        record = make_pax_record("size", "+1")
        extension = make_header(
            "GlobalHead", b"g", octal_field(len(record), 12)
        )
        payload = b"global-size-must-fail"
        member = make_header(
            "after-global-size", b"0", octal_field(len(payload), 12)
        )
        archive.write_bytes(
            extension + padded_tar_data(record)
            + member + padded_tar_data(payload) + bytes(1024)
        )
        result = run_tar(busybox, archive, output)
        extracted = output / "after-global-size"
        if (result.returncode == 0
                or "invalid global PAX size attribute" not in result.stderr):
            raise AssertionError(
                "invalid global PAX size was silently accepted: %s" % result.stderr
            )
        if extracted.exists() or extracted.is_symlink():
            raise AssertionError("member after invalid global PAX size was extracted")

    with tempfile.TemporaryDirectory(
            prefix="busybox-tar-pax-size-symlink-") as directory:
        root = pathlib.Path(directory)
        archive = root / "non-regular-pax-size.tar"
        output = root / "output"
        output.mkdir()
        record = make_pax_record("size", "1")
        extension = make_header(
            "PaxHeaders/non-regular-size", b"x", octal_field(len(record), 12)
        )
        symlink = make_header(
            "size-symlink", b"2", octal_field(0, 12), linkname=b"target"
        )
        archive.write_bytes(
            extension + padded_tar_data(record) + symlink + bytes(1024)
        )
        result = run_tar(busybox, archive, output)
        extracted = output / "size-symlink"
        if (result.returncode == 0
                or "nonzero PAX size for non-regular member" not in result.stderr):
            raise AssertionError(
                "nonzero PAX size on a symlink was accepted: %s" % result.stderr
            )
        if extracted.exists() or extracted.is_symlink():
            raise AssertionError("unsupported PAX size created a symlink")



def assert_zero_pax_size_consumes_no_member_payload(busybox):
    with tempfile.TemporaryDirectory(
            prefix="busybox-tar-pax-size-zero-") as directory:
        root = pathlib.Path(directory)
        archive = root / "pax-size-zero.tar"
        output = root / "output"
        output.mkdir()

        record = make_pax_record("size", "0")
        extension = make_header(
            "PaxHeaders/zero-size", b"x", octal_field(len(record), 12)
        )
        member = make_header(
            "empty-member", b"0", octal_field(16, 12)
        )
        following_payload = b"following-zero-size"
        following = make_header(
            "after-empty-member", b"0",
            octal_field(len(following_payload), 12)
        )
        archive.write_bytes(
            extension + padded_tar_data(record)
            + member
            + following + padded_tar_data(following_payload)
            + bytes(1024)
        )

        result = run_tar(busybox, archive, output)
        empty = output / "empty-member"
        after = output / "after-empty-member"
        if result.returncode != 0:
            raise AssertionError(
                "zero PAX size did not consume an empty payload: %s" % result.stderr
            )
        if not empty.is_file() or empty.read_bytes() != b"":
            raise AssertionError("zero PAX size did not create an empty regular file")
        if not after.is_file() or after.read_bytes() != following_payload:
            raise AssertionError("zero PAX size misframed the following header")


def assert_bad_pax_headers_clear_pending_size(busybox):
    cases = (
        ("malformed", b"3 \\n", 3),
        ("oversized", None, 0x100000),
    )
    for label, malformed_record, bad_size in cases:
        with tempfile.TemporaryDirectory(
                prefix="busybox-tar-pax-size-clear-%s-" % label) as directory:
            root = pathlib.Path(directory)
            archive = root / "pax-size-clear.tar"
            output = root / "output"
            output.mkdir()

            pending_record = make_pax_record("size", "2")
            pending = make_header(
                "PaxHeaders/pending-size", b"x",
                octal_field(len(pending_record), 12)
            )
            if label == "malformed":
                bad_record = malformed_record
                bad_extension = make_header(
                    "PaxHeaders/malformed", b"x",
                    octal_field(len(bad_record), 12)
                )
                bad_payload = padded_tar_data(bad_record)
            else:
                bad_extension = make_header(
                    "PaxHeaders/oversized", b"x",
                    octal_field(bad_size, 12)
                )
                bad_payload = bytes(bad_size)

            member_payload = b"ustar-size-must-survive"
            member = make_header(
                "member-after-bad-pax", b"0",
                octal_field(len(member_payload), 12)
            )
            following_payload = b"following-member"
            following = make_header(
                "after-bad-pax", b"0",
                octal_field(len(following_payload), 12)
            )
            archive.write_bytes(
                pending + padded_tar_data(pending_record)
                + bad_extension + bad_payload
                + member + padded_tar_data(member_payload)
                + following + padded_tar_data(following_payload)
                + bytes(1024)
            )

            result = run_tar(busybox, archive, output)
            extracted = output / "member-after-bad-pax"
            after = output / "after-bad-pax"
            if result.returncode != 0:
                raise AssertionError(
                    "%s PAX header blocked following members: %s"
                    % (label, result.stderr)
                )
            if not extracted.is_file() or extracted.read_bytes() != member_payload:
                raise AssertionError(
                    "%s PAX header left stale per-file size metadata active" % label
                )
            if not after.is_file() or after.read_bytes() != following_payload:
                raise AssertionError(
                    "%s PAX header corrupted following archive framing" % label
                )



def assert_pax_size_streaming_input_preserves_following_member(busybox):
    with tempfile.TemporaryDirectory(
            prefix="busybox-tar-pax-size-stdin-") as directory:
        root = pathlib.Path(directory)
        archive = root / "pax-size-stdin.tar"
        output = root / "output"
        output.mkdir()

        payload = b"pax-size-overrides-streamed-ustar-size"
        record = make_pax_record("size", str(len(payload)))
        extension = make_header(
            "PaxHeaders/stream-size", b"x", octal_field(len(record), 12)
        )
        member = make_header(
            "streamed-member", b"0", octal_field(1, 12)
        )
        following_payload = b"after-streamed-member"
        following = make_header(
            "after-streamed-member", b"0",
            octal_field(len(following_payload), 12)
        )
        archive.write_bytes(
            extension + padded_tar_data(record)
            + member + padded_tar_data(payload)
            + following + padded_tar_data(following_payload)
            + bytes(1024)
        )

        result = run_tar_from_stdin(busybox, archive, output)
        extracted = output / "streamed-member"
        after = output / "after-streamed-member"
        if result.returncode != 0:
            raise AssertionError(
                "PAX size override failed on streamed input: %s"
                % result.stderr.decode("utf-8", "replace")
            )
        if not extracted.is_file() or extracted.read_bytes() != payload:
            raise AssertionError("streamed PAX size did not override the ustar size")
        if not after.is_file() or after.read_bytes() != following_payload:
            raise AssertionError("streamed PAX size corrupted following-member framing")



def assert_pax_size_zero_and_nonzero_hardlink_behavior(busybox):
    with tempfile.TemporaryDirectory(
            prefix="busybox-tar-pax-size-hardlink-zero-") as directory:
        root = pathlib.Path(directory)
        archive = root / "pax-size-hardlink-zero.tar"
        output = root / "output"
        output.mkdir()

        target_payload = b"hardlink-target-data"
        target = make_header(
            "target", b"0", octal_field(len(target_payload), 12)
        )
        record = make_pax_record("size", "0")
        extension = make_header(
            "PaxHeaders/hardlink-zero", b"x", octal_field(len(record), 12)
        )
        hardlink = make_header(
            "hardlink-zero", b"1", octal_field(0, 12), linkname=b"target"
        )
        archive.write_bytes(
            target + padded_tar_data(target_payload)
            + extension + padded_tar_data(record)
            + hardlink + bytes(1024)
        )

        result = run_tar(busybox, archive, output)
        extracted_target = output / "target"
        extracted_link = output / "hardlink-zero"
        if result.returncode != 0:
            raise AssertionError(
                "zero PAX size should preserve a data-less hardlink: %s" % result.stderr
            )
        if (not extracted_target.is_file()
                or extracted_target.read_bytes() != target_payload):
            raise AssertionError("hardlink source was not extracted")
        if not extracted_link.is_file():
            raise AssertionError("zero-size PAX hardlink was not created")
        target_stat = extracted_target.stat()
        link_stat = extracted_link.stat()
        if (target_stat.st_dev, target_stat.st_ino) != (
                link_stat.st_dev, link_stat.st_ino):
            raise AssertionError("zero PAX size converted a hardlink into a copy")

    with tempfile.TemporaryDirectory(
            prefix="busybox-tar-pax-size-hardlink-nonzero-") as directory:
        root = pathlib.Path(directory)
        archive = root / "pax-size-hardlink-nonzero.tar"
        output = root / "output"
        output.mkdir()

        target_payload = b"hardlink-target-data"
        target = make_header(
            "target", b"0", octal_field(len(target_payload), 12)
        )
        record = make_pax_record("size", "1")
        extension = make_header(
            "PaxHeaders/hardlink-nonzero", b"x", octal_field(len(record), 12)
        )
        hardlink = make_header(
            "hardlink-nonzero", b"1", octal_field(0, 12), linkname=b"target"
        )
        archive.write_bytes(
            target + padded_tar_data(target_payload)
            + extension + padded_tar_data(record)
            + hardlink + bytes(1024)
        )

        result = run_tar(busybox, archive, output)
        extracted_link = output / "hardlink-nonzero"
        if (result.returncode == 0
                or "nonzero PAX size for non-regular member" not in result.stderr):
            raise AssertionError(
                "nonzero PAX size on hardlink was not rejected: %s" % result.stderr
            )
        if extracted_link.exists() or extracted_link.is_symlink():
            raise AssertionError("unsupported nonzero-size hardlink was created")



def assert_global_pax_size_persists_and_local_override_precedes_it(busybox):
    with tempfile.TemporaryDirectory(
            prefix="busybox-tar-global-pax-size-") as directory:
        root = pathlib.Path(directory)
        archive = root / "global-pax-size.tar"
        output = root / "output"
        output.mkdir()

        global_three = make_pax_record("size", "3")
        global_header = make_header(
            "GlobalHead/size-three", b"g", octal_field(len(global_three), 12)
        )
        local_five = make_pax_record("size", "5")
        local_header = make_header(
            "PaxHeaders/local-five", b"x", octal_field(len(local_five), 12)
        )
        first_payload = b"local"
        first = make_header("local-override", b"0", octal_field(1, 12))
        second_payload = b"two"
        second = make_header("global-three-a", b"0", octal_field(1, 12))

        global_two = make_pax_record("size", "2")
        global_two_header = make_header(
            "GlobalHead/size-two", b"g", octal_field(len(global_two), 12)
        )
        third_payload = b"xy"
        third = make_header("global-two", b"0", octal_field(1, 12))
        global_empty = make_pax_record("size", "")
        global_empty_header = make_header(
            "GlobalHead/size-delete", b"g", octal_field(len(global_empty), 12)
        )
        fourth_payload = b"ustar"
        fourth = make_header(
            "after-global-delete", b"0", octal_field(len(fourth_payload), 12)
        )
        fifth_payload = b"still-ustar"
        fifth = make_header(
            "still-ustar", b"0", octal_field(len(fifth_payload), 12)
        )

        archive.write_bytes(
            global_header + padded_tar_data(global_three)
            + local_header + padded_tar_data(local_five)
            + first + padded_tar_data(first_payload)
            + second + padded_tar_data(second_payload)
            + global_two_header + padded_tar_data(global_two)
            + third + padded_tar_data(third_payload)
            + global_empty_header + padded_tar_data(global_empty)
            + fourth + padded_tar_data(fourth_payload)
            + fifth + padded_tar_data(fifth_payload)
            + bytes(1024)
        )
        result = run_tar(busybox, archive, output)
        if result.returncode != 0:
            raise AssertionError(
                "global PAX size update/precedence failed: %s" % result.stderr
            )
        for name, payload in (
                ("local-override", first_payload),
                ("global-three-a", second_payload),
                ("global-two", third_payload),
                ("after-global-delete", fourth_payload),
                ("still-ustar", fifth_payload)):
            extracted = output / name
            if not extracted.is_file() or extracted.read_bytes() != payload:
                raise AssertionError(
                    "global PAX size precedence or deletion corrupted %s" % name
                )


def assert_empty_local_pax_size_deletes_global_size(busybox):
    with tempfile.TemporaryDirectory(
            prefix="busybox-tar-empty-local-global-size-") as directory:
        root = pathlib.Path(directory)
        archive = root / "empty-local-global-size.tar"
        output = root / "output"
        output.mkdir()
        global_record = make_pax_record("size", "2")
        global_header = make_header(
            "GlobalHead/size-two", b"g", octal_field(len(global_record), 12)
        )
        empty_local = make_pax_record("size", "")
        local_header = make_header(
            "PaxHeaders/empty-local-size", b"x",
            octal_field(len(empty_local), 12)
        )
        first_payload = b"ustar-fallback"
        first = make_header(
            "local-empty-fallback", b"0", octal_field(len(first_payload), 12)
        )
        second_payload = b"global-deleted"
        second = make_header(
            "after-local-empty-delete", b"0",
            octal_field(len(second_payload), 12)
        )
        archive.write_bytes(
            global_header + padded_tar_data(global_record)
            + local_header + padded_tar_data(empty_local)
            + first + padded_tar_data(first_payload)
            + second + padded_tar_data(second_payload)
            + bytes(1024)
        )
        result = run_tar(busybox, archive, output)
        if result.returncode != 0:
            raise AssertionError(
                "empty local PAX size did not delete the global value: %s"
                % result.stderr
            )
        for name, payload in (
                ("local-empty-fallback", first_payload),
                ("after-local-empty-delete", second_payload)):
            extracted = output / name
            if not extracted.is_file() or extracted.read_bytes() != payload:
                raise AssertionError(
                    "empty local PAX size/global deletion misframed %s" % name
                )


def assert_malformed_global_pax_size_does_not_commit_partial_update(busybox):
    with tempfile.TemporaryDirectory(
            prefix="busybox-tar-malformed-global-size-") as directory:
        root = pathlib.Path(directory)
        archive = root / "malformed-global-size.tar"
        output = root / "output"
        output.mkdir()
        original = make_pax_record("size", "2")
        original_header = make_header(
            "GlobalHead/original-size", b"g", octal_field(len(original), 12)
        )
        staged = make_pax_record("size", "4") + bytes((ord("3"), ord(" "), 10))
        malformed_header = make_header(
            "GlobalHead/malformed-update", b"g",
            octal_field(len(staged), 12)
        )
        payload = b"ok"
        member = make_header("retained-global-size", b"0", octal_field(1, 12))
        following_payload = b"xy"
        following = make_header(
            "following", b"0", octal_field(1, 12)
        )
        archive.write_bytes(
            original_header + padded_tar_data(original)
            + malformed_header + padded_tar_data(staged)
            + member + padded_tar_data(payload)
            + following + padded_tar_data(following_payload)
            + bytes(1024)
        )
        result = run_tar(busybox, archive, output)
        if result.returncode != 0:
            raise AssertionError(
                "malformed global PAX update prevented safe fallback: %s" % result.stderr
            )
        for name, expected in (
                ("retained-global-size", payload),
                ("following", following_payload)):
            extracted = output / name
            if not extracted.is_file() or extracted.read_bytes() != expected:
                raise AssertionError(
                    "malformed global PAX update partially changed %s" % name
                )



def assert_malformed_local_pax_size_deletion_preserves_global_size(busybox):
    with tempfile.TemporaryDirectory(
            prefix="busybox-tar-malformed-local-size-delete-") as directory:
        root = pathlib.Path(directory)
        archive = root / "malformed-local-size-delete.tar"
        output = root / "output"
        output.mkdir()
        global_record = make_pax_record("size", "2")
        global_header = make_header(
            "GlobalHead/size-two", b"g", octal_field(len(global_record), 12)
        )
        local_records = (
            make_pax_record("size", "")
            + bytes((ord("3"), ord(" "), 10))
        )
        local_header = make_header(
            "PaxHeaders/malformed-empty-size", b"x",
            octal_field(len(local_records), 12)
        )
        payload = b"ok"
        member = make_header(
            "retained-global-after-malformed-local", b"0", octal_field(1, 12)
        )
        following_payload = b"xy"
        following = make_header(
            "following-global-member", b"0", octal_field(1, 12)
        )
        archive.write_bytes(
            global_header + padded_tar_data(global_record)
            + local_header + padded_tar_data(local_records)
            + member + padded_tar_data(payload)
            + following + padded_tar_data(following_payload)
            + bytes(1024)
        )
        result = run_tar(busybox, archive, output)
        if result.returncode != 0:
            raise AssertionError(
                "malformed local deletion should preserve previous global size: %s"
                % result.stderr
            )
        for name, expected in (
                ("retained-global-after-malformed-local", payload),
                ("following-global-member", following_payload)):
            extracted = output / name
            if not extracted.is_file() or extracted.read_bytes() != expected:
                raise AssertionError(
                    "malformed local deletion cleared global size for %s" % name
                )



def assert_duplicate_local_pax_size_records_use_last_value(busybox):
    with tempfile.TemporaryDirectory(
            prefix="busybox-tar-pax-size-duplicate-order-") as directory:
        root = pathlib.Path(directory)
        archive = root / "pax-size-duplicate-order.tar"
        output = root / "output"
        output.mkdir()
        global_record = make_pax_record("size", "3")
        global_header = make_header(
            "GlobalHead/size-three", b"g", octal_field(len(global_record), 12)
        )
        empty_then_value = (
            make_pax_record("size", "") + make_pax_record("size", "2")
        )
        first_extension = make_header(
            "PaxHeaders/empty-then-value", b"x",
            octal_field(len(empty_then_value), 12)
        )
        first_payload = b"xy"
        first = make_header("empty-then-value", b"0", octal_field(1, 12))
        second_payload = b"xyz"
        second = make_header(
            "global-retained-after-local-value", b"0", octal_field(1, 12)
        )
        value_then_empty = (
            make_pax_record("size", "2") + make_pax_record("size", "")
        )
        second_extension = make_header(
            "PaxHeaders/value-then-empty", b"x",
            octal_field(len(value_then_empty), 12)
        )
        third_payload = b"ustar"
        third = make_header(
            "empty-deletes-global", b"0", octal_field(len(third_payload), 12)
        )
        fourth_payload = b"after-x"
        fourth = make_header(
            "global-deleted-after-empty", b"0",
            octal_field(len(fourth_payload), 12)
        )
        archive.write_bytes(
            global_header + padded_tar_data(global_record)
            + first_extension + padded_tar_data(empty_then_value)
            + first + padded_tar_data(first_payload)
            + second + padded_tar_data(second_payload)
            + second_extension + padded_tar_data(value_then_empty)
            + third + padded_tar_data(third_payload)
            + fourth + padded_tar_data(fourth_payload)
            + bytes(1024)
        )
        result = run_tar(busybox, archive, output)
        if result.returncode != 0:
            raise AssertionError(
                "duplicate local PAX size records failed: %s" % result.stderr
            )
        for name, expected in (
                ("empty-then-value", first_payload),
                ("global-retained-after-local-value", second_payload),
                ("empty-deletes-global", third_payload),
                ("global-deleted-after-empty", fourth_payload)):
            extracted = output / name
            if not extracted.is_file() or extracted.read_bytes() != expected:
                raise AssertionError(
                    "last local PAX size record did not win for %s" % name
                )



def assert_malformed_checksum_fields_are_rejected(busybox):
    cases = (
        ("leading-plus", "plus"),
        ("embedded-nul-junk", "nul-junk"),
    )
    for label, malformed_kind in cases:
        with tempfile.TemporaryDirectory(
                prefix="busybox-tar-checksum-%s-" % label) as directory:
            root = pathlib.Path(directory)
            archive = root / "invalid-checksum.tar"
            output = root / "output"
            output.mkdir()
            payload = b"checksum field must be canonical"
            header = bytearray(make_header(
                "invalid-checksum", b"0", octal_field(len(payload), 12)
            ))
            checksum = bytes(header[148:156])
            if malformed_kind == "plus":
                header[148:156] = b"+" + checksum[1:]
            else:
                header[148:156] = checksum[:7] + b"X"
            archive.write_bytes(
                bytes(header) + payload + bytes((-len(payload)) % 512) + bytes(1024)
            )

            result = run_tar(busybox, archive, output)
            member = output / "invalid-checksum"
            if result.returncode == 0:
                raise AssertionError(
                    "%s: malformed TAR checksum field was accepted" % label
                )
            if member.exists() or member.is_symlink():
                raise AssertionError(
                    "%s: member with malformed checksum was extracted" % label
                )


def assert_out_of_range_owner_ids_are_rejected(busybox):
    oversized = b"\x80\x00\x00\x01\x00\x00\x00\x00"
    for field_name, overrides in (
            ("uid", {"uid_field": oversized}),
            ("gid", {"gid_field": oversized})):
        with tempfile.TemporaryDirectory(
                prefix="busybox-tar-owner-overflow-%s-" % field_name) as directory:
            root = pathlib.Path(directory)
            archive = root / "owner-overflow.tar"
            output = root / "output"
            output.mkdir()
            payload = b"owner ID must not wrap"
            header = make_header(
                "owner-overflow", b"0", octal_field(len(payload), 12),
                **overrides
            )
            archive.write_bytes(
                header + payload + bytes((-len(payload)) % 512) + bytes(1024)
            )
            result = run_tar(busybox, archive, output)
            extracted = output / "owner-overflow"
            if result.returncode == 0:
                raise AssertionError(
                    "out-of-range tar %s was truncated to a different owner" % field_name
                )
            if extracted.exists() or extracted.is_symlink():
                raise AssertionError("out-of-range tar %s created a member" % field_name)


def assert_out_of_range_device_components_are_rejected(busybox):
    oversized = b"\x80\x00\x00\x01\x00\x00\x00\x00"
    blank_major = b"\0" * 8
    for typeflag, label in ((b"3", "character"), (b"4", "block")):
        with tempfile.TemporaryDirectory(
                prefix="busybox-tar-device-overflow-") as directory:
            root = pathlib.Path(directory)
            archive = root / "device-overflow.tar"
            output = root / "output"
            output.mkdir()
            header = make_header(
                "device-overflow", typeflag, octal_field(0, 12),
                devmajor_field=blank_major, devminor_field=oversized
            )
            archive.write_bytes(header + bytes(1024))
            result = run_tar(busybox, archive, output)
            if result.returncode == 0:
                raise AssertionError(
                    "out-of-range %s device minor was ignored or truncated" % label
                )
            if "tar device number exceeds supported range" not in result.stderr:
                raise AssertionError(
                    "out-of-range %s device minor failed after parsing instead of "
                    "being rejected by the numeric-field guard: %s" %
                    (label, result.stderr)
                )
            extracted = output / "device-overflow"
            if extracted.exists() or extracted.is_symlink():
                raise AssertionError("out-of-range %s device node was created" % label)


def assert_negative_base256_mtime_remains_supported(busybox):
    with tempfile.TemporaryDirectory(
            prefix="busybox-tar-negative-base256-mtime-") as directory:
        root = pathlib.Path(directory)
        archive = root / "negative-base256-mtime.tar"
        output = root / "output"
        output.mkdir()
        payload = b"negative timestamp still extracts"
        header = make_header(
            "negative-mtime", b"0", octal_field(len(payload), 12),
            mtime_field=b"\xff" * 12
        )
        archive.write_bytes(
            header + payload + bytes((-len(payload)) % 512) + bytes(1024)
        )
        result = run_tar(busybox, archive, output)
        extracted = output / "negative-mtime"
        if result.returncode != 0:
            raise AssertionError(
                "valid negative base-256 mtime was rejected: %s" % result.stderr
            )
        if not extracted.is_file() or extracted.read_bytes() != payload:
            raise AssertionError("negative base-256 mtime prevented file extraction")
        actual_mtime = int(extracted.stat().st_mtime)
        if actual_mtime != -1:
            raise AssertionError(
                "negative base-256 mtime was not restored: %s" % actual_mtime
            )


def main():
    if len(sys.argv) != 2:
        print("usage: tar_size_bounds.py BUSYBOX", file=sys.stderr)
        return 2

    busybox = pathlib.Path(sys.argv[1]).resolve()
    if not busybox.is_file():
        print("BusyBox binary not found: %s" % busybox, file=sys.stderr)
        return 2

    assert_rejected(busybox, b"-1".ljust(12, b" "), "negative octal size")
    assert_rejected(busybox, b"+1".ljust(12, b" "), "positive signed octal size")
    assert_rejected(
        busybox,
        b"1 7".ljust(12, b"\0"),
        "octal size contains digits after space padding",
    )
    assert_rejected(
        busybox,
        b"1\0" + b"7".ljust(10, b"\0"),
        "octal size contains digits after NUL padding",
    )
    assert_rejected(busybox, b"\xff" * 12, "negative base-256 size")
    assert_rejected(
        busybox,
        b"\x80\x00\x00\x01" + bytes(7) + b"\x01",
        "positive base-256 size 2^64+1 wrapping to 1",
    )
    assert_rejected(
        busybox,
        b"\xff" * 4 + bytes(8),
        "negative base-256 size -2^64 wrapping to 0",
    )
    assert_malformed_checksum_fields_are_rejected(busybox)
    assert_out_of_range_owner_ids_are_rejected(busybox)
    assert_out_of_range_device_components_are_rejected(busybox)
    assert_negative_base256_mtime_remains_supported(busybox)
    assert_malformed_pax_length_does_not_skip_following_member(busybox)
    assert_pax_record_length_does_not_truncate_before_bounds(busybox)
    assert_malformed_pax_record_boundaries_are_rejected(busybox)
    assert_empty_symlink_target_is_rejected(busybox)
    assert_regular_entries_ignore_linkname(busybox)
    assert_gnu_longlink_is_not_attached_to_regular_file(busybox)
    assert_hardlink_type_requires_a_target_and_preserves_valid_links(busybox)
    assert_missing_hardlink_target_returns_failure(busybox)
    assert_symlink_parent_does_not_escape(busybox)
    assert_zero_mode_directory_can_be_extracted(busybox)
    assert_dot_directory_entries_preserve_extraction_root(busybox)
    assert_hardlink_to_symlink_does_not_change_target_mode(busybox)
    assert_pax_linkpath_overrides_are_validated(busybox)
    assert_global_pax_path_and_linkpath_are_rejected(busybox)
    assert_pax_override_order_and_empty_value_deletion(busybox)
    assert_pax_path_and_linkpath_reject_embedded_nul(busybox)
    assert_pax_size_overrides_member_data_and_preserves_following_header(busybox)
    assert_global_pax_size_persists_and_local_override_precedes_it(busybox)
    assert_empty_local_pax_size_deletes_global_size(busybox)
    assert_malformed_global_pax_size_does_not_commit_partial_update(busybox)
    assert_malformed_local_pax_size_deletion_preserves_global_size(busybox)
    assert_duplicate_local_pax_size_records_use_last_value(busybox)
    assert_empty_pax_size_deletes_pending_override(busybox)
    assert_zero_pax_size_consumes_no_member_payload(busybox)
    assert_invalid_and_unsupported_pax_sizes_are_rejected(busybox)
    assert_bad_pax_headers_clear_pending_size(busybox)
    assert_pax_size_streaming_input_preserves_following_member(busybox)
    assert_pax_size_zero_and_nonzero_hardlink_behavior(busybox)
    assert_parser_overrides_cannot_escape(busybox)
    assert_pax_path_override_cannot_follow_symlink_parent(busybox)
    assert_oversized_gnu_longname_is_skipped(busybox)
    assert_oversized_pax_header_is_skipped(busybox)
    assert_oversized_gnu_longlink_is_skipped(busybox)
    print("BusyBox tar size, PAX/GNU override order, embedded-NUL rejection, restrictive directory modes and descriptor-pinned extraction safety regressions: PASS")
    return 0


if __name__ == "__main__":
    sys.exit(main())
