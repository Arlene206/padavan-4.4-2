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


read = body(PIDS, "static ssize_t read_to_buf(")
require("process_io_read(fd, buf, PROCPS_BUFSIZE - 1)" in read and
        "process_io_finish_close" in read and "close_error" in read,
        "read_to_buf must preserve read failure across close and report close failure")
fail = body(PIDS, "static procps_status_t *procps_scan_fail(")
require("free_procps_scan(sp)" in fail and "errno = error;" in fail,
        "fatal per-entry errors must release the scanner and preserve errno")
scan = body(PIDS, "procps_status_t* procps_scan(")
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
require("test_only_vanished_process_errors_are_skippable" in TEST and
        "test_empty_stat_is_malformed_but_empty_cmdline_is_valid" in TEST and
        "PIDS_SCAN_READ_VANISHED" in TEST and "PIDS_SCAN_READ_ERROR" in TEST,
        "host regression must cover PID exit races, permission/I/O errors and empty-file semantics")
for path in (
    "trunk/user/shared/src/pids.c",
    "trunk/user/shared/src/pids_scan_policy.h",
    "trunk/user/shared/src/tests/pids_scan_policy.c",
    "scripts/check_shared_pids_procps_scan.py",
    ".github/workflows/shared-pids-procps-scan.yml",
):
    require(f'"{path}"' in WORKFLOW, f"workflow filters must include {path}")
print("shared procps fail-closed scanner integration: PASS")
