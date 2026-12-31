#!/usr/bin/env python3
"""Check that ambiguous 15-byte BusyBox process names fail closed."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BB = ROOT / "trunk/user/busybox/busybox-1.24.x"
SOURCE = (BB / "debianutils/start_stop_daemon.c").read_text(encoding="utf-8")
POLICY = (BB / "include/start_stop_daemon_name_policy.h").read_text(encoding="utf-8")
TEST = (BB / "libbb/tests/start_stop_daemon_name_policy.c").read_text(encoding="utf-8")
WORKFLOW = (ROOT / ".github/workflows/start-stop-daemon-name-regression.yml").read_text(encoding="utf-8")


def body(source: str, signature: str) -> str:
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    for position in range(opening, len(source)):
        if source[position] == "{":
            depth += 1
        elif source[position] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:position]
    raise AssertionError(f"unterminated function: {signature}")


read_comm = body(SOURCE, "static int start_stop_daemon_read_comm(")
length_check = read_comm.index("start_stop_daemon_name_comm_length_result(")
unknown_return = read_comm.index("if (name_length_status < 0)", length_check)
publish_comm = read_comm.index("*comm = p", unknown_return)
assert length_check < unknown_return < publish_comm
assert "strlen(p)" in read_comm[length_check:unknown_return]
assert "strlen(cmdname)" in read_comm[length_check:unknown_return]
assert "COMM_LEN - 1U" in read_comm[length_check:unknown_return]
assert "A 15-byte comm may be truncated" not in read_comm

length_policy = body(POLICY, "start_stop_daemon_name_comm_length_result(")
assert "observed_length == max_comm_length" in length_policy
assert "expected_length == max_comm_length" in length_policy
assert "errno = EOVERFLOW" in length_policy
assert "errno = EPROTO" in length_policy

pid_name = body(SOURCE, "static int pid_is_name(")
first_comm_read = pid_name.index("start_stop_daemon_read_comm(")
second_comm_read = pid_name.index(
    "start_stop_daemon_read_comm(", first_comm_read + 1)
name_compare = pid_name.index("start_stop_daemon_name_snapshot_result(")
assert first_comm_read < second_comm_read < name_compare
assert "strcmp(comm, cmdname)" not in pid_name
assert "if (status <= 0)" in pid_name
assert "return status;" in pid_name
procinit = body(SOURCE, "static void do_procinit(")
assert "if (check_status < 0)" in procinit
assert 'bb_perror_msg_and_die("can\'t scan /proc")' in procinit
find_current = body(SOURCE, "static struct pid_list *find_current_proc(")
assert "if (result < 0)" in find_current
assert 'before start' in find_current

for name in (
    "test_short_comm_length_is_unambiguous",
    "test_full_comm_cannot_match_shorter_or_longer_name",
    "test_full_comm_and_full_expected_name_are_unknown",
    "test_invalid_comm_lengths_fail_closed",
    "test_execve_from_nonmatching_to_expected_name_is_unknown",
):
    assert name in TEST, f"missing truncated-comm regression: {name}"

for path in (
    ".github/workflows/start-stop-daemon-name-regression.yml",
    "scripts/check_start_stop_daemon_name.py",
    "trunk/user/busybox/busybox-1.24.x/debianutils/start_stop_daemon.c",
    "trunk/user/busybox/busybox-1.24.x/include/start_stop_daemon_name_policy.h",
    "trunk/user/busybox/busybox-1.24.x/libbb/tests/start_stop_daemon_name_policy.c",
):
    assert f'"{path}"' in WORKFLOW, f"missing workflow path trigger: {path}"

print("BusyBox start-stop-daemon truncated-name source contract: PASS")
