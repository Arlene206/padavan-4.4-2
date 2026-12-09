#!/usr/bin/env python3
"""Verify runsvdir preserves waitable SIGCHLD semantics for its signal script."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BB = ROOT / "trunk/user/busybox/busybox-1.24.x"
SOURCE = (BB / "runit/runsvdir.c").read_text()
HEADER = (BB / "include/runsvdir_sigchld_policy.h").read_text()
TEST = (BB / "libbb/tests/runsvdir_sigchld_policy.c").read_text()


def require(condition: bool, message: str) -> None:
    if not condition:
        raise SystemExit(f"BusyBox runsvdir SIGCHLD contract: FAIL: {message}")


require('#include "../../include/runsvdir_sigchld_policy.h"' in TEST,
        "the host regression must include the production runsvdir policy header")
require('#include "runsvdir_sigchld_policy.h"' in SOURCE,
        "runsvdir must use the shared SIGCHLD/wait policy")
begin = SOURCE.index("runsvdir_sigchld_guard_begin(&guard)")
spawn = SOURCE.index("pid = spawn(opt_s_argv)", begin)
wait = SOURCE.index("runsvdir_wait_for_child(pid)", spawn)
end = SOURCE.index("runsvdir_sigchld_guard_end(&guard)", wait)
require(begin < spawn < wait < end,
        "SIGCHLD must be made waitable before spawn and restored after reaping")
require("while (wait(NULL) != pid)" not in SOURCE,
        "wait failures must not be ignored in an unbounded loop")
require("sigaction(SIGCHLD, NULL, &guard->previous)" in HEADER and
        "default_action.sa_handler = SIG_DFL" in HEADER and
        "sigaction(SIGCHLD, &guard->previous, NULL)" in HEADER,
        "the original SIGCHLD disposition must be restored after the script")
require("if (errno == EINTR)" in HEADER and
        "errno = ECHILD;" in HEADER,
        "wait retries must distinguish interruptions from terminal errors")
for token in (
    "test_wait_retries_interruptions_and_reaps_other_children",
    "test_wait_returns_non_eintr_errors",
    "test_ignored_sigchld_is_temporarily_waitable",
    "test_guard_rejects_invalid_state",
):
    require(token in TEST, f"GNU89 regression must retain {token}")

print("BusyBox runsvdir SIGCHLD/wait integration: PASS")
