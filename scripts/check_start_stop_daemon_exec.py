#!/usr/bin/env python3
"""Verify start-stop-daemon -x matching detects execve transitions in either direction."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BB = ROOT / "trunk/user/busybox/busybox-1.24.x"
SOURCE = (BB / "debianutils/start_stop_daemon.c").read_text(encoding="utf-8")
POLICY = (BB / "include/start_stop_daemon_exec_policy.h").read_text(encoding="utf-8")
TEST = (BB / "libbb/tests/start_stop_daemon_exec_path_policy.c").read_text(encoding="utf-8")
PID_POLICY = (BB / "include/start_stop_daemon_pid_policy.h").read_text(encoding="utf-8")
PID_TEST = (BB / "libbb/tests/start_stop_daemon_pid_policy.c").read_text(encoding="utf-8")
USER_POLICY = (BB / "include/start_stop_daemon_user_policy.h").read_text(encoding="utf-8")
USER_TEST = (BB / "libbb/tests/start_stop_daemon_user_policy.c").read_text(encoding="utf-8")
WORKFLOW = (ROOT / ".github/workflows/start-stop-daemon-exec-regression.yml").read_text(encoding="utf-8")


def function_body(source: str, signature: str, last: bool = False) -> str:
    start = source.rindex(signature) if last else source.index(signature)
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


# The file retains an #ifdef legacy pid_is_exec() definition; inspect the
# active implementation (the last definition), not the dead compatibility code.
pid_exec = function_body(SOURCE, "static int pid_is_exec(pid_t pid)", last=True)
first_read = pid_exec.index("xmalloc_readlink(buf)")
second_read = pid_exec.index("xmalloc_readlink(buf)", first_read + 1)
snapshot = pid_exec.index("start_stop_daemon_exec_path_snapshot_result(")
cmdline_fallback = pid_exec.index('strcpy(procname, "cmdline")')
assert first_read < second_read < snapshot < cmdline_fallback
assert "if (match)" not in pid_exec[:snapshot], (
    "a first nonmatching exe path must not bypass the verification read"
)
assert "if (stable_match == 1)" in pid_exec[snapshot:cmdline_fallback]
assert "if (stable_match < 0)" in pid_exec[snapshot:cmdline_fallback]
assert "error == ENOENT || error == ESRCH" in pid_exec

policy_body = function_body(POLICY, "start_stop_daemon_exec_path_snapshot_result(")
assert "strcmp(first_path, verified_path) != 0" in policy_body
assert "errno = EAGAIN" in policy_body

cmdline_policy = function_body(POLICY, "start_stop_daemon_exec_cmdline_snapshot_result(")
assert "memchr(cmdline, '\\0', bytes)" in cmdline_policy
assert "terminator - cmdline" in cmdline_policy
assert "expected_size - 1U" in cmdline_policy
assert "bytes < expected_size" in cmdline_policy
assert "errno = EAGAIN" in cmdline_policy
assert "errno = EOVERFLOW" in cmdline_policy
assert "memcmp(cmdline, expected_path, expected_size)" in cmdline_policy

cmdline_read = pid_exec.index('start_stop_daemon_read_proc_file(pid, "cmdline"')
cmdline_match = pid_exec.index("start_stop_daemon_exec_cmdline_snapshot_result(", cmdline_read)
assert "G.execname_cmpbuf[bytes] = '\\0';" not in pid_exec
assert "strcmp(execname, G.execname_cmpbuf)" not in pid_exec
assert "if (match < 0)" in pid_exec[cmdline_match:]
assert cmdline_read < cmdline_match

# C does not specify the relative evaluation order of sibling call arguments;
# the old nested call could pass stale errno to the classifier.
for signature, pid_expr in (
    ("static int check(pid_t pid)", "pid"),
    ("static int check_candidate(const struct pid_list *candidate)", "candidate->pid"),
):
    match_body = function_body(SOURCE, signature)
    evaluated = f"match_status = pid_matches_options({pid_expr});"
    classified = "status = start_stop_daemon_match_result(match_status, errno);"
    assert match_body.index(evaluated) < match_body.index(classified)
    assert "start_stop_daemon_match_result(pid_matches_options(" not in match_body
assert "test_match_errno_is_captured_after_predicate" in PID_TEST
assert "start_stop_daemon_match_result(int status, int error)" in PID_POLICY

# -c must replace inherited supplementary groups before changing primary credentials.
group_policy = function_body(USER_POLICY, "start_stop_daemon_prepare_supplementary_groups(")
assert "initgroups_call(user_name, primary_gid)" in group_policy
assert "setgroups_call(0U, NULL)" in group_policy
credential_drop = SOURCE[SOURCE.index("if (opt & OPT_c)"):]
assert "start_stop_daemon_chuid_requires_group_reset(" in credential_drop
assert "ugid.uid, group_id, geteuid(), getegid()" in credential_drop
group_reset = credential_drop[credential_drop.index("if (start_stop_daemon_chuid_requires_group_reset("):
                             credential_drop.index("if (group_id != (gid_t) -1 && setgid(group_id)")]
assert (group_reset.index("start_stop_daemon_prepare_supplementary_groups(") <
        group_reset.index("endgrent()"))
assert (credential_drop.index("if (start_stop_daemon_chuid_requires_group_reset(") <
        credential_drop.index("setgid(group_id)") <
        credential_drop.index("setuid(ugid.uid)"))
assert "test_group_reset_only_when_identity_changes" in USER_TEST
assert "group_user, group_id, initgroups, setgroups" in credential_drop
for token in (
    "test_named_user_rebuilds_supplementary_groups",
    "test_numeric_uid_clears_inherited_supplementary_groups",
    "test_initgroups_failure_is_fatal",
    "test_setgroups_failure_is_fatal",
    "test_missing_group_callback_is_rejected",
):
    assert token in USER_TEST, f"missing supplementary-group regression: {token}"

for token in (
    "test_stable_expected_executable_matches",
    "test_stable_other_executable_does_not_match",
    "test_execve_between_reads_is_unknown",
    "test_execve_from_nonmatching_to_expected_is_unknown",
    "test_invalid_snapshot_arguments_are_rejected",
    "test_exact_cmdline_argv0_matches",
    "test_longer_argv0_with_matching_prefix_does_not_match",
    "test_shorter_argv0_does_not_match",
    "test_unterminated_short_cmdline_is_unknown",
    "test_empty_cmdline_is_a_nonmatch",
    "test_invalid_cmdline_arguments_are_rejected",
):
    assert token in TEST, f"missing -x snapshot regression: {token}"

for path in (
    ".github/workflows/start-stop-daemon-exec-regression.yml",
    "scripts/check_start_stop_daemon_exec.py",
    "trunk/user/busybox/busybox-1.24.x/debianutils/start_stop_daemon.c",
    "trunk/user/busybox/busybox-1.24.x/include/start_stop_daemon_exec_policy.h",
    "trunk/user/busybox/busybox-1.24.x/libbb/tests/start_stop_daemon_exec_path_policy.c",
):
    assert WORKFLOW.count(f'"{path}"') == 2, f"push/PR filters missing: {path}"

print("BusyBox start-stop-daemon execve-stable -x source contract: PASS")
