#!/usr/bin/env python3
"""Verify ebtables waits for and validates the exact modprobe child."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BASE = ROOT / "trunk/user/ebtables/ebtables-2.0.10-4"
source = (BASE / "libebtc.c").read_text(encoding="utf-8")
policy = (BASE / "ebtables_wait_policy.h").read_text(encoding="utf-8")
test = (BASE / "tests/ebtables_wait_policy.c").read_text(encoding="utf-8")
makefile = (BASE / "Makefile").read_text(encoding="utf-8")

body = source.split("int ebtables_insmod(const char *modname)", 1)[1].split(
    "\n}\n", 1
)[0]
assert '#include "ebtables_wait_policy.h"' in source
useful_functions = (BASE / "useful_functions.c").read_text(encoding="utf-8")
assert "#include <netinet/ether.h>" in useful_functions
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

print("ebtables exact-child modprobe wait source contract: PASS")
