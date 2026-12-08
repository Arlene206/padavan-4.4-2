#!/usr/bin/env python3
"""Check BusyBox tar extended-header size guards stay ahead of allocations."""

from pathlib import Path
import sys


ROOT = Path(__file__).resolve().parents[1]
BUSYBOX = ROOT / "trunk/user/busybox/busybox-1.24.x"
PARSER = BUSYBOX / "archival/libarchive/get_header_tar.c"
POLICY = BUSYBOX / "archival/libarchive/tar_size_policy.h"
UNIT = BUSYBOX / "archival/libarchive/tests/tar_size_policy.c"
INTEGRATION = BUSYBOX / "archival/libarchive/tests/tar_size_bounds.py"
DATA_EXTRACT = BUSYBOX / "archival/libarchive/data_extract_all.c"
ARCHIVE_HEADER = BUSYBOX / "include/bb_archive.h"
SAFE_EXTRACT = BUSYBOX / "archival/libarchive/safe_extract_path.h"
SAFE_EXTRACT_TEST = BUSYBOX / "archival/libarchive/tests/safe_extract_path.c"
WORKFLOW = ROOT / ".github/workflows/busybox-tar-extended-header.yml"


def require(condition, message):
    if not condition:
        raise SystemExit("BusyBox tar extension bound check failed: " + message)


def between(text, start, end):
    begin = text.find(start)
    require(begin >= 0, "missing source marker: " + start)
    finish = text.find(end, begin + len(start))
    require(finish >= 0, "missing source marker: " + end)
    return text[begin:finish]


def main():
    parser = PARSER.read_text(encoding="utf-8")
    policy = POLICY.read_text(encoding="utf-8")
    unit = UNIT.read_text(encoding="utf-8")
    integration = INTEGRATION.read_text(encoding="utf-8")
    data_extract = DATA_EXTRACT.read_text(encoding="utf-8")
    archive_header = ARCHIVE_HEADER.read_text(encoding="utf-8")
    safe_extract_header = SAFE_EXTRACT.read_text(encoding="utf-8")
    safe_extract = SAFE_EXTRACT_TEST.read_text(encoding="utf-8")
    workflow = WORKFLOW.read_text(encoding="utf-8")

    require("#define BB_TAR_EXTENDED_HEADER_MAX_SIZE 0xfffffU" in policy,
            "metadata limit must match the existing 1 MiB PAX ceiling")
    require("size >= 0" in policy
            and "BB_TAR_EXTENDED_HEADER_MAX_SIZE" in policy
            and "bb_tar_extended_header_size_is_bounded" in policy
            and "bb_tar_archive_offset_advance_tar_block" in policy,
            "shared size predicate must reject negative and oversized values")
    require("bb_tar_mtime_value_to_time_t" in policy
            and "distance = ULLONG_MAX - value" in policy
            and "(long long)converted != signed_value" in policy
            and "(unsigned long long)converted != value" in policy,
            "TAR modification times must preserve negative values and reject time_t narrowing")
    require("bb_tar_mtime_value_to_time_t(mtime_value, &file_header->mtime)" in parser
            and "tar modification time exceeds supported range" in parser,
            "TAR parser must validate mtime before assigning target time_t")
    require("bb_tar_uid_value_to_uid_t" in policy
            and "bb_tar_gid_value_to_gid_t" in policy
            and "if (tar.typeflag == '3' || tar.typeflag == '4')" in parser
            and "bb_tar_device_component_to_uint" in policy
            and "(unsigned long long)converted != value" in policy
            and "value > UINT_MAX" in policy,
            "tar ownership and device identifiers must reject narrowing conversions")
    require("bb_tar_gid_value_to_gid_t(gid_value, &file_header->gid)" in parser
            and "bb_tar_uid_value_to_uid_t(uid_value, &file_header->uid)" in parser
            and "bb_tar_device_component_to_uint(minor_value, &minor)" in parser
            and "bb_tar_device_component_to_uint(major_value, &major)" in parser,
            "tar header parser must validate owner and device fields before narrowing")
    require("bb_tar_octal_field_to_ull(tar.chksum, sizeof(tar.chksum)" in parser
            and "strtoul(tar.chksum" not in parser,
            "tar checksum fields must use complete fixed-width octal validation")
    require("bb_tar_octal_field_to_ull" in policy
            and "(ULLONG_MAX - (unsigned long long)digit) / 8ULL" in policy
            and "padding = 1;" in policy,
            "legacy octal parser must validate fixed-width fields and reject overflow")
    octal_parser = between(parser, "static unsigned long long getOctal(", "#define GET_OCTAL")
    require("bb_tar_octal_field_to_ull(str, (size_t)len, &v)" in octal_parser
            and "str[len]" not in octal_parser
            and "strtoull" not in octal_parser,
            "getOctal must not mutate adjacent fields or accept libc sign/truncation syntax")
    require("bb_tar_base256_first_byte_value" in policy
            and "int value = (int)(marker & 0x7fU);" in policy
            and "return (value & 0x40) ? value - 0x80 : value;" in policy,
            "GNU base-256 sign extension must avoid shifting a negative signed value")
    require("bb_tar_base256_append_unsigned_byte" in policy
            and "bb_tar_base256_append_signed_byte" in policy
            and "(ULLONG_MAX - (unsigned long long)byte) / 256ULL" in policy
            and "LLONG_MIN / 256LL" in policy,
            "GNU base-256 decoding must reject unsigned wrap and signed underflow")
    require("bb_tar_base256_first_byte_value(marker)" in parser
            and "first <<= 1" not in parser
            and "first >>= 1" not in parser
            and "bb_tar_base256_append_unsigned_byte" in parser
            and "bb_tar_base256_append_signed_byte" in parser
            and "base-256 tar value overflows 64 bits" in parser
            and "base-256 tar value underflows 64 bits" in parser,
            "getOctal must use checked base-256 accumulation before converting sizes")
    require("bb_tar_pax_size_to_off_t" in policy
            and "value[i] < '0' || value[i] > '9'" in policy
            and "digit > limit % 10ULL" in policy,
            "PAX decimal size parser must reject non-digits and overflow")
    require("bb_tar_archive_member_size_is_bounded" in policy
            and "((unsigned long long)offset % 512ULL) != 0" in policy
            and "((unsigned long long)size + 511ULL) / 512ULL" in policy,
            "member extent policy must require a block-aligned cursor and account for padded 512-byte archive blocks")

    pax = between(parser, "case 'g':", "process_pax_hdr(")
    require("bb_tar_extended_header_size_is_bounded(file_header->size)" in pax,
            "PAX/global-PAX size must be checked before its allocation")
    pax_skip = pax.split("if (!bb_tar_extended_header_size_is_bounded", 1)[1]
    malformed_pax = between(parser, "static int process_pax_hdr(", "char FAST_FUNC get_header_tar")
    require("malformed = 1;" in malformed_pax
            and "bb_tar_pax_record_length_starts_with_digit((unsigned char)p[0])" in malformed_pax
            and malformed_pax.index("bb_tar_pax_record_length_starts_with_digit") <
                malformed_pax.index("parsed_len = bb_strtou(p, &end, 10);")
            and "unsigned long parsed_len;" in malformed_pax
            and "parsed_len = bb_strtou(p, &end, 10);" in malformed_pax
            and "bb_tar_pax_record_length_is_bounded(parsed_len, sz)" in malformed_pax
            and "len = (unsigned)parsed_len;" in malformed_pax
            and "bb_tar_pax_record_length_covers_prefix(len, prefix_len)" in malformed_pax
            and "p[len - 1] != '\\n'" in malformed_pax
            and "memchr(end + 1, '=', len - prefix_len - 1)" in malformed_pax
            and "return malformed ? -1 : 0;" in malformed_pax,
            "PAX records must cover their prefix/value, terminate with newline, and contain a keyword")
    require('if (global && is_prefixed_with(value, "path="))' in malformed_pax
            and 'if (global && is_prefixed_with(value, "linkpath="))' in malformed_pax
            and 'bb_error_msg_and_die("unsupported global PAX path attribute")' in malformed_pax
            and 'bb_error_msg_and_die("unsupported global PAX linkpath attribute")' in malformed_pax,
            "global PAX member path/link overrides must fail before the next member")
    pax_size_parse = between(
        malformed_pax,
        'if (is_prefixed_with(value, "size="))',
        '/* This tar reader has no persistent global path/linkpath state.',
    )
    require("if (global)" in pax_size_parse
            and "pending_global_size_set = 0;" in pax_size_parse
            and "pending_global_size_set = 1;" in pax_size_parse
            and "global_size_changed = 1;" in pax_size_parse
            and '"invalid global PAX size attribute"' in pax_size_parse
            and "local_size_deletes_global = 1;" in pax_size_parse
            and "local_size_deletes_global = 0;" in pax_size_parse
            and "size_length == 0" in pax_size_parse
            and "bb_tar_pax_size_to_off_t" in pax_size_parse
            and "archive_handle->tar__pax_size_set = 1;" in pax_size_parse,
            "global and per-file PAX sizes must be strictly parsed with local empty-value precedence")
    require("if (!malformed)" in malformed_pax
            and "if (global && global_size_changed)" in malformed_pax
            and "else if (!global && local_size_deletes_global)" in malformed_pax
            and "archive_handle->tar__pax_global_size_set = 0;" in malformed_pax
            and "archive_handle->tar__pax_global_size = pending_global_size;" in malformed_pax
            and "archive_handle->tar__pax_global_size_set = pending_global_size_set;" in malformed_pax,
            "malformed PAX headers must not partially update or delete persistent global size")
    require("off_t tar__pax_size;" in archive_header
            and "smallint tar__pax_size_set;" in archive_header
            and "off_t tar__pax_global_size;" in archive_header
            and "smallint tar__pax_global_size_set;" in archive_header,
            "archive handle must own local and persistent global PAX size state")

    require('archive_handle->tar__longname = value[0] ? xstrdup(value) : NULL;' in malformed_pax
            and 'archive_handle->tar__linkname = value[0] ? xstrdup(value) : NULL;' in malformed_pax,
            "empty per-file PAX path/linkpath values must clear earlier GNU/PAX overrides")
    path_pax = between(
        malformed_pax,
        'if (!global && is_prefixed_with(value, "path="))',
        'if (!global && is_prefixed_with(value, "linkpath="))',
    )
    link_pax = between(
        malformed_pax,
        'if (!global && is_prefixed_with(value, "linkpath="))',
        "#endif",
    )
    require(path_pax.index("memchr(") < path_pax.index("xstrdup(value)")
            and link_pax.index("memchr(") < link_pax.index("xstrdup(value)"),
            "PAX path/linkpath NUL scans must precede xstrdup")
    require("memchr(value, '\\0', (size_t)(p - 1 - value))" in malformed_pax
            and "NUL byte in per-file PAX path attribute" in malformed_pax
            and "NUL byte in per-file PAX linkpath attribute" in malformed_pax,
            "length-delimited PAX path/linkpath values must reject embedded NUL before xstrdup")
    selinux_pax = between(
        malformed_pax,
        "#if ENABLE_FEATURE_TAR_SELINUX",
        "#endif",
    )
    require("memchr(value, '\\0', (size_t)(p - 1 - value))" in selinux_pax
            and "NUL byte in PAX SELinux context attribute" in selinux_pax
            and "archive_handle->tar__sctx[global] = xstrdup(value);" in selinux_pax
            and selinux_pax.index("memchr(") < selinux_pax.index("xstrdup(value)"),
            "SELinux PAX context must reject embedded NUL before string copying")
    require('if (!global && is_prefixed_with(value, "linkpath="))' in malformed_pax
            and 'sizeof("linkpath=") - 1' in malformed_pax
            and "free(archive_handle->tar__linkname);" in malformed_pax
            and "archive_handle->tar__linkname = value[0] ? xstrdup(value) : NULL;" in malformed_pax,
            "per-file PAX linkpath must replace the effective GNU/PAX link target")
    malformed_cleanup = parser.split("A malformed PAX record also terminates", 1)[1]
    require("free(archive_handle->tar__sctx[" in malformed_cleanup
            and "PAX_GLOBAL : PAX_NEXT_FILE" in malformed_cleanup
            and "] = NULL;" in malformed_cleanup,
            "malformed PAX must discard partial SELinux context state")
    for pending in ("p_longname", "p_linkname"):
        require("free(%s);" % pending in malformed_cleanup
                and "%s = NULL;" % pending in malformed_cleanup,
                "malformed PAX must discard pending GNU extension state: " + pending)
    for pending in ("p_longname", "p_linkname"):
        require("free(%s);" % pending in pax_skip
                and "%s = NULL;" % pending in pax_skip,
                "oversized PAX metadata must discard pending GNU extension state: " + pending)

    pax_apply = between(
        parser,
        "if (archive_handle->tar__pax_size_set",
        "#if ENABLE_FEATURE_TAR_GNU_EXTENSIONS\n\tif (p_longname)",
    )
    require("archive_handle->tar__pax_global_size_set" in pax_apply
            and "archive_handle->tar__pax_global_size" in pax_apply
            and "file_header->size = pax_size;" in pax_apply
            and "nonzero PAX size for non-regular member" in pax_apply,
            "local PAX size must override persistent global size, with empty local values suppressing one member")
    member_extent_start = parser.rfind(
        "if (!bb_tar_archive_member_size_is_bounded(archive_handle->offset,"
    )
    member_extent_end = parser.find(
        'bb_error_msg_and_die("tar member data exceeds archive offset range");',
        member_extent_start,
    )
    require(member_extent_start >= 0 and member_extent_end > member_extent_start
            and "file_header->size, OFF_T_MAX))"
                in parser[member_extent_start:member_extent_end]
            and member_extent_start < parser.index(
                "if (archive_handle->filter(archive_handle) == EXIT_SUCCESS)"),
            "member extent must be bounded before extraction or skipping")

    gnu = between(parser, "case 'L':", "/*\n *\tcase 'S':")
    for label, free_name, allocation in (
        ("GNU L long-name", "p_longname", "xzalloc(file_header->size + 1)"),
        ("GNU K long-link", "p_linkname", "xzalloc(file_header->size + 1)"),
    ):
        case_start = gnu.find("case '" + ("L" if label.startswith("GNU L") else "K") + "':")
        require(case_start >= 0, label + " branch missing")
        branch = gnu[case_start:]
        if label.startswith("GNU L"):
            branch = branch.split("case 'K':", 1)[0]
        guard = branch.find("bb_tar_extended_header_size_is_bounded(file_header->size)")
        extent_guard = branch.find("bb_tar_archive_member_size_is_bounded(")
        read_payload = branch.find("xread(")
        advance_offset = branch.find("archive_handle->offset += file_header->size;")
        alloc = branch.find(allocation)
        require(guard >= 0 and alloc > guard,
                label + " must be size-checked before xzalloc")
        require(extent_guard >= 0
                and "file_header->size, OFF_T_MAX))" in branch[extent_guard:read_payload]
                and read_payload > extent_guard
                and advance_offset > extent_guard,
                label + " must bound padded payload extent before read/offset advance")
        require("free(" + free_name + ");" in branch[:alloc]
                and free_name + " = NULL;" in branch[:alloc]
                and "goto skip_ext_hdr;" in branch[:alloc],
                label + " must discard stale extension metadata and skip the payload")

    skip = between(parser, " skip_ext_hdr:", "\n\tdefault:")
    require("unsigned long long blocks" in skip
            and "511ULL" in skip
            and "while (blocks--)" in skip
            and "bb_tar_archive_offset_advance_tar_block(" in skip,
            "unknown/oversized extension payloads must use overflow-safe block rounding")
    require("(file_header->size + 511)" not in skip,
            "signed size rounding must not overflow near OFF_T_MAX")

    require("test_tar_mtime_conversion_preserves_negative_and_rejects_narrowing" in unit,
            "TAR mtime conversion must preserve negative values and cover narrow time_t targets")
    require("test_tar_owner_and_device_values_reject_narrowing" in unit,
            "tar owner and device conversion helpers must have narrowing regressions")
    require("test_octal_field_parser_accepts_padding_and_full_unsigned_range" in unit
            and "test_octal_field_parser_rejects_signs_junk_and_overflow" in unit,
            "fixed-width octal parser must cover valid padding, full range, signs, junk and overflow")
    require("test_base256_first_byte_sign_extension_is_defined" in unit
            and "test_base256_byte_accumulation_rejects_signed_and_unsigned_overflow" in unit
            and "test_extended_header_size_limit" in unit
            and "test_pax_size_decimal_parser_rejects_ambiguous_and_overflow_values" in unit
            and "test_member_extent_check_includes_tar_block_padding" in unit
            and "last_aligned - 512, 513" in unit
            and "bb_tar_archive_member_size_is_bounded(1, 0, maximum)" in unit
            and "test_tar_block_offset_saturates_without_signed_overflow" in unit
            and "test_pax_record_length_covers_length_prefix" in unit
            and "test_pax_record_length_requires_unsigned_decimal_prefix" in unit
            and "test_pax_record_length_wider_than_remaining_is_rejected_before_narrowing" in unit
            and "BB_TAR_EXTENDED_HEADER_MAX_SIZE" in unit,
            "unit regression must cover zero, limit, limit+1 and negative sizes")
    require("assert_out_of_range_device_components_are_rejected" in integration
            and "out-of-range %s device minor was ignored or truncated" in integration
            and "TAR device number fields must be exactly 8 bytes" in integration,
            "archive integration must reject out-of-range device minors even when major is zero")
    require("assert_malformed_checksum_fields_are_rejected" in integration
            and "malformed TAR checksum field was accepted" in integration
            and 'header[148:156] = b"+" + checksum[1:]' in integration
            and 'checksum[:7] + b"X"' in integration,
            "archive integration must reject signed and post-NUL checksum junk")
    require("assert_out_of_range_owner_ids_are_rejected" in integration
            and "out-of-range tar %s was truncated to a different owner" in integration
            and 'b"\\x80\\x00\\x00\\x01\\x00\\x00\\x00\\x00"' in integration,
            "archive integration must reject uid/gid values outside the target owner type")
    require('"positive signed octal size"' in integration
            and '"octal size contains digits after space padding"' in integration
            and '"octal size contains digits after NUL padding"' in integration,
            "archive integration must reject signed and prematurely terminated octal size fields")
    require("positive base-256 size 2^64+1 wrapping to 1" in integration
            and "negative base-256 size -2^64 wrapping to 0" in integration
            and "assert_negative_base256_mtime_remains_supported" in integration
            and r'mtime_field=b"\xff" * 12' in integration
            and "assert_oversized_gnu_longname_is_skipped" in integration
            and "assert_oversized_gnu_longlink_is_skipped" in integration
            and "assert_oversized_pax_header_is_skipped" in integration
            and "GNU L name metadata survived an oversized PAX header" in integration
            and "stale GNU K metadata survived oversized PAX" in integration
            and "malformed PAX left stale GNU L name metadata active" in integration
            and "malformed PAX left stale GNU K link metadata active" in integration
            and "assert_malformed_pax_record_boundaries_are_rejected" in integration
            and "signed-length-prefix" in integration
            and 'b"+11 size=1\\n"' in integration
            and "assert_pax_record_length_does_not_truncate_before_bounds" in integration
            and 'b"4294967314 size=1\\n"' in integration
            and "wide PAX record length was truncated before remaining-byte validation" in integration
            and "malformed PAX record overrode the survivor path" in integration
            and "malformed PAX record left stale GNU L name active" in integration
            and "assert_symlink_parent_does_not_escape" in integration
            and "assert_parser_overrides_cannot_escape" in integration
            and "assert_pax_path_override_cannot_follow_symlink_parent" in integration
            and "PAX path override followed a symlink parent during extraction" in integration
            and "assert_pax_size_overrides_member_data_and_preserves_following_header" in integration
            and "assert_empty_pax_size_deletes_pending_override" in integration
            and "assert_invalid_and_unsupported_pax_sizes_are_rejected" in integration
            and '("embedded-nul", "1" + chr(0) + "hidden")' in integration
            and "test_pax_size_decimal_parser_rejects_embedded_nul" in unit
            and "const char value[] = { '1', 0, '2' };" in unit
            and "assert_zero_pax_size_consumes_no_member_payload" in integration
            and "assert_bad_pax_headers_clear_pending_size" in integration
            and "assert_pax_size_streaming_input_preserves_following_member" in integration
            and "PAX size override failed on streamed input" in integration
            and "assert_pax_size_zero_and_nonzero_hardlink_behavior" in integration
            and "nonzero PAX size on hardlink was not rejected" in integration
            and "assert_global_pax_size_persists_and_local_override_precedes_it" in integration
            and "assert_empty_local_pax_size_deletes_global_size" in integration
            and "assert_malformed_global_pax_size_does_not_commit_partial_update" in integration
            and "assert_malformed_local_pax_size_deletion_preserves_global_size" in integration
            and "assert_duplicate_local_pax_size_records_use_last_value" in integration
            and "invalid global PAX size was silently accepted" in integration
            and "invalid per-file PAX size attribute" in integration
            and "empty PAX size did not restore the ustar size field" in integration
            and "GNU K target override escaped extraction root" in integration
            and "name override was not sanitized inside extraction root" in integration
            and "override modified a file outside the extraction root" in integration,
            "archive integration must cover extended-header limits and symlink-parent containment")

    selinux_setup = between(
        data_extract,
        "#if ENABLE_FEATURE_TAR_SELINUX\n\tchar *sctx",
        "#endif",
    )
    selinux_reset = data_extract.split(" ret:", 1)[1]
    require("int sctx_set = 0;" in selinux_setup
            and "if (setfscreatecon(sctx) != 0)" in selinux_setup
            and 'bb_perror_msg_and_die("cannot set SELinux creation context")' in selinux_setup
            and selinux_setup.index("sctx_set = 1;") < selinux_setup.index("free(archive_handle->tar__sctx[PAX_NEXT_FILE]);")
            and "if (sctx_set && setfscreatecon(NULL) != 0)" in selinux_reset
            and 'bb_perror_msg_and_die("cannot reset SELinux creation context")' in selinux_reset
            and "if (sctx && setfscreatecon(NULL) != 0)" not in selinux_reset,
            "SELinux context lifetime must be tracked separately from a freed PAX string and set/reset failures must abort")

    hardlink_block = between(
        data_extract,
        "/* Handle hard links separately.",
        "/* Create the filesystem entry",
    )
    require("res = linkat(link_parent_fd, link_leaf," in hardlink_block
            and "parent_fd, member_leaf, 0);" in hardlink_block
            and "goto ret;" in hardlink_block
            and "Hardlinks have no separate mode/ownership" in hardlink_block,
            "hardlink extraction must stay anchored to pinned source and destination parents")
    require("assert_hardlink_to_symlink_does_not_change_target_mode" in integration
            and "assert_pax_linkpath_overrides_are_validated" in integration
            and "PAX linkpath did not override the symlink header target" in integration
            and "PAX linkpath did not use the effective long hardlink source" in integration
            and "unsafe PAX linkpath hardlink target was accepted" in integration
            and "assert_global_pax_path_and_linkpath_are_rejected" in integration
            and "global PAX %s was silently accepted" in integration
            and "global PAX %s allowed following member" in integration
            and "unrelated global PAX comment was rejected" in integration
            and "assert_pax_path_and_linkpath_reject_embedded_nul" in integration
            and "embedded NUL in PAX path was not rejected" in integration
            and "embedded NUL in PAX linkpath was not rejected" in integration
            and "assert_pax_override_order_and_empty_value_deletion" in integration
            and "last PAX path record did not override prior name metadata" in integration
            and "last PAX linkpath record did not override prior link metadata" in integration
            and "empty PAX path did not restore the ustar member name" in integration
            and "empty PAX linkpath did not use the ustar hardlink target" in integration
            and "hardlink ownership restoration followed the symlink into an outside file" in integration
            and "hardlink permission restoration followed the symlink into an outside file" in integration,
            "archive integration must prove hardlinks to symlinks do not chmod external targets")

    root_alias_guard = between(
        data_extract,
        "if (S_ISDIR(file_header->mode)\n\t && bb_archive_path_is_current_directory",
        "/* A damaged archive may omit the symlink target",
    )
    require("bb_archive_path_is_current_directory" in safe_extract_header
            and "return saw_dot;" in safe_extract_header,
            "path helper must recognize only aliases of the current directory")
    require("data_skip(archive_handle);" in root_alias_guard
            and "goto ret;" in root_alias_guard
            and data_extract.index("bb_archive_path_is_current_directory")
                < data_extract.index("bb_archive_open_parent_dir"),
            "extractor must ignore root directory metadata before pinning member parents")
    require("bb_archive_open_parent_dir" in safe_extract_header
            and "openat(dir_fd, component" in safe_extract_header
            and "O_NOFOLLOW | O_CLOEXEC" in safe_extract_header
            and "mkdirat(dir_fd, component, 0777)" in safe_extract_header
            and 'strcmp(component, "..") == 0' in safe_extract_header
            and "bb_archive_unlink_old_entry_at" in safe_extract_header,
            "archive path traversal must pin every parent component and create missing parents with no-follow opens")
    require("created_dir_umask = umask(0);" in data_extract
            and "umask(created_dir_umask);" in data_extract
            and "file_header->mode | S_IRUSR | S_IWUSR | S_IXUSR" in data_extract
            and "file_header->mode & 07777 & ~created_dir_umask" in data_extract
            and "created_directory = (res == 0);" in data_extract,
            "new directories must be opened before applying restrictive tar modes and retain the original umask semantics")
    require("assert_zero_mode_directory_can_be_extracted" in integration
            and "mode-000 directory permissions were not restored" in integration,
            "tar integration must cover extracting a directory with no permission bits")
    require("bb_archive_open_parent_dir(file_header->name" in data_extract
            and "fstatat(parent_fd, member_leaf" in data_extract
            and "unlinkat(parent_fd, member_leaf, 0)" in data_extract
            and "openat(parent_fd, dst_leaf, flags" in data_extract
            and "O_EXCL | O_NOFOLLOW | O_CLOEXEC" in data_extract
            and "mkdirat(parent_fd, member_leaf" in data_extract
            and "symlinkat(file_header->link_target, parent_fd, member_leaf)" in data_extract
            and "mknodat(parent_fd, member_leaf" in data_extract
            and "fchown(entry_fd, uid, gid)" in data_extract
            and "fchmod(entry_fd, file_header->mode)" in data_extract
            and "futimes(entry_fd, t)" in data_extract
            and "fchownat(parent_fd, member_leaf, uid, gid," in data_extract
            and "utimensat(parent_fd, member_leaf, t," in data_extract
            and "AT_SYMLINK_NOFOLLOW" in data_extract
            and "bb_archive_path_has_unsafe_component" not in data_extract
            and "bb_make_directory(file_header->name" not in data_extract,
            "archive extraction writes and metadata must remain attached to pinned parent/member descriptors")
    require("test_current_directory_path_aliases" in safe_extract,
            "safe extraction unit regression must cover dot-only path aliases")

    require("assert_dot_directory_entries_preserve_extraction_root" in integration
            and "dot directory entry changed extraction-root permissions" in integration
            and "dot directory entry changed extraction-root ownership" in integration,
            "archive integration must verify dot-directory headers cannot change extraction-root metadata")

    require("test_unlink_symlink_without_following_target" in safe_extract
            and "test_unlink_hardlink_without_changing_shared_inode" in safe_extract
            and "test_parent_fd_pins_directory_after_symlink_swap" in safe_extract
            and "test_parent_open_rejects_symlink_and_non_directory_components" in safe_extract
            and "test_missing_parent_directories_are_created_safely" in safe_extract
            and "bb_archive_unlink_old_entry_at" in safe_extract,
            "safe extraction unit regression must cover pinned-parent race, no-follow rejection and hardlink/symlink overwrite")
    require("tests/safe_extract_path.c" in workflow
            and "Compile and run safe extraction path regression" in workflow,
            "safe extraction regression must run in the host CI workflow")

    print("BusyBox tar PAX/GNU extension and safe extraction source contract: PASS")
    return 0


if __name__ == "__main__":
    sys.exit(main())
