#!/usr/bin/env python3
"""Verify PPPD fails closed when its main-loop signal-mask operations fail."""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
BASE = ROOT / "trunk/user/pppd/ppp-2.4.7/pppd"
SOURCE = (BASE / "main.c").read_text()
HEADER = (BASE / "pppd_signal_mask_policy.h").read_text()
TEST = (BASE / "tests/pppd_signal_mask_policy.c").read_text()
MAKEFILE = (BASE / "Makefile.linux").read_text()
WORKFLOW = (ROOT / ".github/workflows/pppd-pidfile-io-retry.yml").read_text()


def function_body(source, signature):
    start = source.find(signature)
    if start < 0:
        raise AssertionError("missing function: " + signature)
    opening = source.find("{", start + len(signature))
    if opening < 0:
        raise AssertionError("missing body: " + signature)
    depth = 0
    for index in range(opening, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:index]
    raise AssertionError("unterminated function: " + signature)


handle = function_body(SOURCE, "static void\nhandle_events()")
setup = function_body(SOURCE, "static void\nsetup_signals()")

assert '#include "pppd_signal_mask_policy.h"' in SOURCE
assert "pppd_signal_mask_apply_with" in HEADER
assert "errno = EINVAL;" in HEADER
assert "errno = EIO;" in HEADER
assert "return sigprocmask(how, set, old_set);" in HEADER

# Every event-loop transition that masks or unmasks shared flags is checked.
assert not re.search(r"\bsigprocmask\s*\(", handle)
assert handle.count("pppd_signal_mask_apply(SIG_BLOCK, &signals_handled, NULL)") == 2
assert handle.count("pppd_signal_mask_apply(SIG_UNBLOCK, &signals_handled, NULL)") == 3
assert handle.count("if (pppd_signal_mask_apply(SIG_BLOCK, &signals_handled, NULL) != 0)") == 2
assert handle.count("if (pppd_signal_mask_apply(SIG_UNBLOCK, &signals_handled, NULL) != 0)") == 3
assert handle.count("fatal(\"Couldn't block pppd signal set: %m\");") == 2
assert handle.count("fatal(\"Couldn't unblock pppd signal set: %m\");") == 3

calltimeout = handle.index("calltimeout();")
mask_toggle = handle.index(
    "pppd_signal_mask_apply(SIG_BLOCK, &signals_handled, NULL)", calltimeout
)
read_toggle = handle.index("toggle_debug_pending = got_sigusr1;", mask_toggle)
clear_toggle = handle.index("got_sigusr1 = 0;", read_toggle)
unblock_toggle = handle.index(
    "pppd_signal_mask_apply(SIG_UNBLOCK, &signals_handled, NULL)", clear_toggle
)
debug_toggle = handle.index("debug = !debug;", unblock_toggle)
assert calltimeout < mask_toggle < read_toggle < clear_toggle < unblock_toggle < debug_toggle

# Build the complete handled-signal set before copying it into sa.sa_mask.
assert "if (sigemptyset(&signals_handled) < 0)" in setup
for signal_name in ("SIGHUP", "SIGINT", "SIGTERM", "SIGCHLD", "SIGUSR1", "SIGUSR2"):
    assert f"if (sigaddset(&signals_handled, {signal_name}) < 0)" in setup
assert setup.index("sigaddset(&signals_handled, SIGUSR2)") < setup.index(
    "sa.sa_mask = signals_handled;"
)
assert "pppd_signal_mask_policy.h" in MAKEFILE

for marker in (
    "test_block_forwards_managed_mask_and_captures_previous_mask",
    "test_unblock_and_setmask_forward_requested_operation",
    "test_hard_mask_error_is_preserved",
    "test_missing_errno_is_normalized_to_eio",
    "test_invalid_arguments_are_rejected_without_syscall",
):
    assert marker in TEST
assert "pppd_signal_mask_policy.c" in WORKFLOW
assert "scripts/check_pppd_signal_mask.py" in WORKFLOW
assert "fsanitize=address,undefined" in WORKFLOW

print("PPPD main-loop signal-mask failure integration: PASS")
