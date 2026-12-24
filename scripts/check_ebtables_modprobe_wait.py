#!/usr/bin/env python3
"""Verify ebtables waits for and validates the exact modprobe child."""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BASE = ROOT / "trunk/user/ebtables/ebtables-2.0.10-4"
source = (BASE / "libebtc.c").read_text(encoding="utf-8")
policy = (BASE / "ebtables_wait_policy.h").read_text(encoding="utf-8")
test = (BASE / "tests/ebtables_wait_policy.c").read_text(encoding="utf-8")
daemon = (BASE / "ebtablesd.c").read_text(encoding="utf-8")
daemon_policy = (BASE / "ebtablesd_start_policy.h").read_text(encoding="utf-8")
daemon_test = (BASE / "tests/ebtablesd_start_policy.c").read_text(encoding="utf-8")
makefile = (BASE / "Makefile").read_text(encoding="utf-8")
static_failure_test = (BASE / "tests/ebtables_static_failure.sh").read_text(encoding="utf-8")
workflow_text = (ROOT / ".github/workflows/ebtables-modprobe-wait.yml").read_text(encoding="utf-8")
workflow_filters = workflow_text.split("permissions:", 1)[0]
push_filters, pr_filters = workflow_filters.split("  pull_request:", 1)

body = source.split("int ebtables_insmod(const char *modname)", 1)[1].split(
    "\n}\n", 1
)[0]
assert '#include "ebtables_wait_policy.h"' in source
useful_functions = (BASE / "useful_functions.c").read_text(encoding="utf-8")
assert '#include "ebtables_ether_addr_policy.h"' in useful_functions
assert "#include <netinet/ether.h>" not in useful_functions
assert re.search(r"(?<!ebtables_)\bether_aton\s*\(", useful_functions) is None
assert re.search(r"(?<!ebtables_)\bether_ntoa\s*\(", useful_functions) is None
assert "ebtables_ether_aton(" in useful_functions
assert "ebtables_ether_ntoa(" in useful_functions
ether_policy = (BASE / "ebtables_ether_addr_policy.h").read_text(encoding="utf-8")
ether_test = (BASE / "tests/ebtables_ether_addr.c").read_text(encoding="utf-8")
assert "test_parse_unpadded_and_padded_addresses" in ether_test
assert "test_parse_rejects_malformed_addresses_without_partial_write" in ether_test
assert "test_ether_ntoa_compatible_text" in ether_test
assert "strtoul(cursor, &end, 16)" in ether_policy
assert "pid_t child_pid;" in body
assert "int child_status;" in body
assert "child_pid = fork();" in body
assert "ebtables_wait_for_child(child_pid, &child_status, waitpid)" in body
assert "wait(NULL)" not in body
assert "waitpid(" not in body
assert "execv(argv[0], argv);" in body
assert "_exit(127);" in body
assert "exit(0);" not in body
assert "waited = waitpid_fn(child, status, 0);" in policy
assert "while (waited < 0 && errno == EINTR)" in policy
assert "waited != child" in policy
assert "!WIFEXITED(*status) || WEXITSTATUS(*status) != 0" in policy
assert "libebtc.o: libebtc.c include/ebtables_u.h ebtables_wait_policy.h" in makefile
assert "useful_functions.c ebtables_wait_policy.h" in makefile
assert "$(filter %.c,$^)" in makefile
static_recipe = makefile.split("static:", 1)[1].split("tmp1:=", 1)[0]
dollar = "$"
assert "compiler_status=" + dollar * 2 + "?" in static_recipe
assert "exit " + dollar * 2 + "compiler_status" in static_recipe
assert "ebtables_ether_addr_policy.h" in static_recipe
assert "static target hid the compiler failure" in static_failure_test
assert 'cmp "$work_dir/original/$file" "$work_dir/source/$file"' in static_failure_test
assert "Build the packaged static ebtables executable" in (ROOT / ".github/workflows/ebtables-modprobe-wait.yml").read_text(encoding="utf-8")
assert "make -C trunk/user/ebtables/ebtables-2.0.10-4 static" in (ROOT / ".github/workflows/ebtables-modprobe-wait.yml").read_text(encoding="utf-8")

for marker in (
    "test_exact_child_success",
    "test_retries_eintr_until_exact_child_exits",
    "test_nonzero_exit_is_failure",
    "test_signal_terminated_child_is_failure",
    "test_wait_error_is_preserved",
    "test_unexpected_pid_is_rejected",
    "test_invalid_inputs_fail_closed",
):
    assert marker in test


daemon_main = daemon.split("int main(", 1)[1]
assert '#include "ebtablesd_start_policy.h"' in daemon
assert "ebtablesd_prepare_pipe_directory(args, waitpid)" in daemon_main
assert "wait(NULL)" not in daemon_main
assert "exit(0);" not in daemon_main
assert "return ret;" in daemon_main
assert "ret = -1;" in daemon_main
assert "_exit(127);" in daemon_policy
assert "ebtables_wait_for_child(child, &child_status, waitpid_fn)" in daemon_policy
assert "wait(NULL)" not in daemon_policy
for marker in (
    "test_exact_mkdir_child_and_unrelated_child_are_not_confused",
    "test_exec_failure_is_not_reported_as_success_or_normal_child_exit",
    "test_nonzero_and_signal_terminated_children_fail",
    "test_invalid_arguments_fail_closed",
):
    assert marker in daemon_test
assert "Compile ebtablesd pipe-directory lifecycle regression" in workflow_text
assert "ebtablesd-start-policy" in workflow_text
for watched_path in (
    "trunk/user/ebtables/ebtables-2.0.10-4/ebtablesd.c",
    "trunk/user/ebtables/ebtables-2.0.10-4/ebtablesd_start_policy.h",
    "trunk/user/ebtables/ebtables-2.0.10-4/tests/ebtablesd_start_policy.c",
):
    assert push_filters.count(watched_path) == 1
    assert pr_filters.count(watched_path) == 1

print("ebtables exact-child modprobe wait source contract: PASS")
