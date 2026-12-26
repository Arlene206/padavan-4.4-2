#!/usr/bin/env python3
"""Check the shared legacy procps scanner does not hide incomplete /proc reads."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PIDS = (ROOT / "trunk/user/shared/src/pids.c").read_text()
POLICY = (ROOT / "trunk/user/shared/src/pids_scan_policy.h").read_text()
TEST = (ROOT / "trunk/user/shared/src/tests/pids_scan_policy.c").read_text()
WORKFLOW = (ROOT / ".github/workflows/shared-pids-procps-scan.yml").read_text()


def require(condition: bool, message: str) -> None:
    if not condition:
        raise SystemExit(f"shared procps scan contract: FAIL: {message}")


def body(source: str, signature: str) -> str:
    start = source.index(signature)
    opening = source.index("{", start + len(signature))
    depth = 0
    for position in range(opening, len(source)):
        if source[position] == "{":
            depth += 1
        elif source[position] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:position]
    raise SystemExit(f"unterminated function: {signature}")


numeric_char = body(POLICY, "static inline int\npids_scan_numeric_char_is_alnum(")
require("isalnum((unsigned char)character)" in numeric_char,
        "legacy numeric ctype input must be normalized to unsigned char")
handle = body(PIDS, "static unsigned long long handle_errors(")
require("pids_scan_numeric_char_is_alnum(endptr[0])" in handle and
        "isalnum(" not in handle,
        "numeric suffix validation must not pass a signed char to ctype")
for signature in ("unsigned bb_strtou(", "unsigned long long bb_strtoull("):
    parse = body(PIDS, signature)
    require("!arg || !pids_scan_numeric_char_is_alnum(arg[0])" in parse and
            "isalnum(" not in parse,
            f"{signature} must reject NULL/invalid leading bytes without signed-char ctype")
require("test_numeric_ctype_is_safe_for_high_bit_bytes" in TEST and
        "0xff" in TEST,
        "host regression must exercise a high-bit numeric input byte")

read = body(PIDS, "static ssize_t read_to_buf(")
require("process_io_read(fd, buf, PROCPS_BUFSIZE - 1)" in read and
        "process_io_finish_close" in read and "close_error" in read,
        "read_to_buf must preserve read failure across close and report close failure")
close_policy = body(POLICY, "static inline int\npids_scan_close_directory(")
require("errno = 0;" in close_policy and "close_status == 0" in close_policy and
        "close_error > 0 ? close_error : EIO" in close_policy,
        "iterator close policy must normalize errno-less errors and preserve deterministic status")
free_scan = body(PIDS, "void free_procps_scan(")
require("saved_errno = errno;" in free_scan and
        "pids_scan_close_directory(&sp->dir, closedir, 0)" in free_scan and
        "errno = saved_errno;" in free_scan and "errno = close_error;" in free_scan,
        "common iterator cleanup must report close errors without clobbering earlier errors")
fail = body(PIDS, "static procps_status_t *procps_scan_fail(")
require("free_procps_scan(sp)" in fail and "errno = error;" in fail,
        "fatal per-entry errors must release the scanner and preserve errno")
scan = body(PIDS, "procps_status_t* procps_scan(")
eof = scan[scan.index("if (readdir_status <= 0)"):scan.index("\t\tpid = bb_strtou")]
require("errno = scan_errno;" in eof and "free_procps_scan(sp);" in eof and
        "scan_errno = errno;" in eof,
        "successful EOF must observe root procfs closedir failure while preserving readdir errors")
uid = scan[scan.index("if (flags & PSSCAN_UIDGID)"):scan.index("if (flags & PSSCAN_STAT)")]
stat = scan[scan.index("if (flags & PSSCAN_STAT)"):scan.index("if (flags & (PSSCAN_ARGV0|PSSCAN_ARGVN))")]
cmdline = scan[scan.index("if (flags & (PSSCAN_ARGV0|PSSCAN_ARGVN))"):]
require("PIDS_SCAN_READ_VANISHED" in uid and "return procps_scan_fail(sp, stat_error);" in uid,
        "UID/GID stat failures must skip only disappeared PIDs")
require("PIDS_SCAN_READ_VANISHED" in stat and "return procps_scan_fail(sp, read_error);" in stat and
        "return procps_scan_fail(sp, EPROTO);" in stat and "if (n != 11)" in stat,
        "unreadable, empty, or malformed stat entries must fail the inventory")
require("PIDS_SCAN_READ_VANISHED" in cmdline and "return procps_scan_fail(sp, read_error);" in cmdline and
        "PIDS_SCAN_READ_EMPTY" in cmdline and "Empty cmdline is valid for kernel threads" in cmdline and
        "return procps_scan_fail(sp, ENOMEM);" in cmdline,
        "cmdline errors, empty kernel-thread cmdlines and allocation failures must be distinguished")
require("test_procps_iterator_close_errors" in TEST and
        "pids_scan_close_directory" in TEST and "fake_close_error = 0" in TEST and
        "EPROTO" in TEST,
        "host regression must cover failed/errno-less closes and primary-error precedence")
require("test_only_vanished_process_errors_are_skippable" in TEST and
        "test_empty_stat_is_malformed_but_empty_cmdline_is_valid" in TEST and
        "PIDS_SCAN_READ_VANISHED" in TEST and "PIDS_SCAN_READ_ERROR" in TEST,
        "host regression must cover PID exit races, permission/I/O errors and empty-file semantics")

find_pid = body(PIDS, "pid_t* find_pid_by_name(")
require("process_inventory_scan(procName, &snapshot)" in find_pid and
        "process_snapshot_release(&snapshot)" in find_pid,
        "find_pid_by_name must use the shared identity-validated process inventory and release every snapshot")
require("if (!*procName)" in find_pid and
        "pidList = xzalloc(sizeof(*pidList))" in find_pid and
        "pidList[i] = snapshot.items[i].pid" in find_pid and
        "pidList = xzalloc((snapshot.count + 1) * sizeof(*pidList))" in find_pid,
        "find_pid_by_name must preserve the empty-name sentinel list and return a sentinel-terminated PID array")
require("scan_error = snapshot.error;" in find_pid and
        "scan_error > 0 ? scan_error : EIO" in find_pid and
        "errno = EOVERFLOW;" in find_pid and
        "errno = ENOMEM;" in find_pid and
        "errno = EPROTO;" in find_pid,
        "find_pid_by_name must fail closed on UNKNOWN/inconsistent scans and report allocation/size errors")
require("procps_scan(" not in find_pid and "comm_match(" not in find_pid,
        "find_pid_by_name must not return PID-only candidates from the legacy one-pass procps iterator")
for path in (
    "trunk/user/shared/src/pids.c",
    "trunk/user/shared/src/pids_scan_policy.h",
    "trunk/user/shared/src/tests/pids_scan_policy.c",
    "scripts/check_shared_pids_procps_scan.py",
    ".github/workflows/shared-pids-procps-scan.yml",
):
    require(f'"{path}"' in WORKFLOW, f"workflow filters must include {path}")
print("shared procps fail-closed scanner integration: PASS")
