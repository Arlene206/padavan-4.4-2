#!/usr/bin/env python3
"""Check the wpa_supplicant daemon PID-file safety contract."""
from __future__ import annotations

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
UTILS = ROOT / "trunk/user/wpa_supplicant/src/src/utils"


def require(condition: bool, message: str) -> None:
    if not condition:
        raise SystemExit(f"wpa_supplicant daemon PID-file check: FAIL: {message}")


def body(source: str, marker: str) -> str:
    start = source.find(marker)
    require(start >= 0, f"missing function: {marker}")
    opening = source.find("{", start)
    require(opening >= 0, f"missing function body: {marker}")
    depth = 0
    for index in range(opening, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:index]
    raise SystemExit(f"wpa_supplicant daemon PID-file check: FAIL: unclosed function: {marker}")


def main() -> None:
    header = (UTILS / "os_daemonize_pidfile.h").read_text()
    test = (UTILS / "tests/os_daemonize_pidfile.c").read_text()
    for source_name in ("os_unix.c", "os_internal.c"):
        source = (UTILS / source_name).read_text()
        require('#include "os_daemonize_pidfile.h"' in source,
                f"{source_name} does not include the shared PID-file policy")
        daemon = body(source, "int os_daemonize(const char *pid_file)")
        cleanup = body(source, "void os_daemonize_terminate(const char *pid_file)")
        normalized_daemon = " ".join(daemon.split())
        require("wpa_daemon_pidfile_publish(pid_file, getpid(), &daemon_pidfile_identity)" in normalized_daemon,
                f"{source_name} does not atomically publish a PID-only record")
        require("return -1;" in daemon and "return 0;" in daemon,
                f"{source_name} does not propagate PID-file publication failure")
        require("wpa_daemon_pidfile_remove_if_same(" in cleanup and
                "&daemon_pidfile_identity" in cleanup,
                f"{source_name} does not restrict cleanup to its own published inode")
        require('fopen(pid_file, "w")' not in source and "unlink(pid_file)" not in source,
                f"{source_name} retains unsafe direct PID-file truncation/removal")

    wait_policy = (UTILS / "os_exec_wait_policy.h").read_text()
    for source_name in ("os_unix.c", "os_internal.c"):
        source = (UTILS / source_name).read_text()
        require('#include "os_exec_wait_policy.h"' in source,
                f"{source_name} does not include the shared os_exec wait policy")
        execute = body(source, "int os_exec(")
        normalized_execute = " ".join(execute.split())
        require("if (wait_completion && wpa_os_exec_wait_for_child(pid, &pid_status, waitpid) != 0)" in normalized_execute,
                f"{source_name} does not wait for the exact child or propagate wait errors")
        require("waitpid(pid, &pid_status, 0)" not in execute,
                f"{source_name} still ignores an interruptible waitpid result")
        require("return -1;" in execute,
                f"{source_name} does not propagate child-wait failure")
    wait_body = body(wait_policy, "wpa_os_exec_wait_for_child(")
    require("result < 0 && errno == EINTR" in wait_body and
            "continue;" in wait_body and
            "result == child_pid" in wait_body and
            "result == 0 ? ECHILD : EIO" in wait_body,
            "os_exec wait policy must retry EINTR and validate the exact child PID")
    for required in (
        "test_os_exec_wait_retries_eintr_until_exact_child_is_reaped",
        "test_os_exec_wait_preserves_terminal_wait_errors",
        "test_os_exec_wait_rejects_unexpected_wait_results",
        "test_os_exec_wait_validates_arguments",
        "test_os_exec_wait_reaps_real_child",
    ):
        require(required in test, f"os_exec wait regression is missing: {required}")

    makefile = (ROOT / "trunk/user/wpa_supplicant/src/wpa_supplicant/Makefile").read_text()
    require("CONFIG_OS=unix" in makefile,
            "the package's default Unix OS backend is no longer explicit")
    require("OBJS += ../src/utils/os_$(CONFIG_OS).o" in makefile,
            "wpa_supplicant build no longer selects the checked OS backend")
    config = (ROOT / "trunk/user/wpa_supplicant/src/wpa_supplicant/.config.def").read_text()
    require("CONFIG_OS=" not in config,
            "the package config now overrides the default OS backend; review this checker")

    writer = body(header, "wpa_daemon_pidfile_write_all_with(")
    require("WPA_DAEMON_PIDFILE_MAX_EINTR 8U" in header and
            "++consecutive_eintr <= WPA_DAEMON_PIDFILE_MAX_EINTR" in writer and
            "consecutive_eintr = 0;" in writer and
            "errno = EIO;" in writer and "count == 0" in writer,
            "PID-file writes must bound consecutive EINTR and reject stalled/invalid writes")

    for required in (
        "wpa_daemon_pidfile_validate_parent",
        "wpa_daemon_pidfile_snapshot_target",
        "wpa_daemon_pidfile_write_all",
        "mkstemp(temporary)",
        "fchmod(fd, 0644)",
        "rename(temporary, path)",
        "st_nlink != 1",
        "st_uid != geteuid()",
        "st_dev != identity->device",
        "st_ino != identity->inode",
    ):
        require(required in header, f"shared policy is missing required safety check: {required}")

    for required in (
        "test_atomic_pid_record_and_owner_cleanup",
        "test_legacy_pidfile_permissions_are_migrated",
        "test_symlink_and_hardlink_targets_are_rejected",
        "test_non_daemon_cleanup_does_not_remove_existing_file",
        "test_cleanup_preserves_replacement",
        "test_unsafe_parent_and_invalid_arguments",
        "test_pidfile_writer_retries_and_resets_after_progress",
        "test_pidfile_writer_bounds_consecutive_eintr",
        "test_pidfile_writer_rejects_invalid_progress",
    ):
        require(required in test, f"regression coverage is missing: {required}")
    print("wpa_supplicant daemon PID-file source integration: PASS")


if __name__ == "__main__":
    main()
