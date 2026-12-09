#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BUSYBOX = ROOT / "trunk/user/busybox/busybox-1.24.x/networking"
SOURCE = (BUSYBOX / "telnetd.c").read_text()
HEADER = (BUSYBOX / "telnetd_sigchld_policy.h").read_text()
TEST = (BUSYBOX / "tests/telnetd_sigchld_policy.c").read_text()
KBUILD = (BUSYBOX / "Kbuild.src").read_text()

handler = SOURCE.split("static void handle_sigchld(", 1)[1].split("\n}", 1)[0]
dispatch = SOURCE.split("telnetd_dispatch_sigchld(void)", 1)[1].split("\n}", 1)[0]
main_loop = SOURCE.split("\n again:\n", 1)[1].split("\n\tFD_ZERO", 1)[0]
select_block = SOURCE.split("struct timeval *tv_ptr = NULL;", 1)[1].split(
    "count = select", 1
)[0]
timeout_result = SOURCE.split("if (count == 0)", 1)[1].split(
    "if (count < 0)", 1
)[0]

assert '#include "telnetd_sigchld_policy.h"' in SOURCE
assert "typedef volatile sig_atomic_t telnetd_sigchld_flag;" in HEADER
assert "telnetd_sigchld_record(&got_sigchld);" in handler
for forbidden in ("waitpid", "wait_any_nohang", "update_utmp", "G.sessions", "bb_perror_msg"):
    assert forbidden not in handler, forbidden

assert "sigprocmask(SIG_BLOCK, &chld_set, &old_set)" in dispatch
assert "telnetd_sigchld_take(&got_sigchld)" in dispatch
assert "sigprocmask(SIG_SETMASK, &old_set, NULL)" in dispatch
assert "telnetd_reap_children();" in dispatch
assert "telnetd_dispatch_sigchld();" in main_loop
assert "telnetd_sigchld_record(&got_sigchld);" in SOURCE.split(
    "if (opt & OPT_WATCHCHILD)", 1
)[1].split("signal(SIGCHLD, handle_sigchld)", 1)[0]

assert "if ((opt & OPT_WATCHCHILD) && G.sessions)" in select_block
assert "child_wait_tv.tv_sec = 1;" in select_block
assert "tv_ptr = &child_wait_tv;" in select_block
assert "if ((opt & OPT_WATCHCHILD) && G.sessions)" in timeout_result
assert "goto again;" in timeout_result
assert "lib-$(CONFIG_TELNETD)      += telnetd.o" in KBUILD

for marker in (
    "test_signal_flag_coalesces_and_clears",
    "test_reaper_retries_eintr_and_drains_children",
    "test_no_ready_child_does_not_call_callback",
    "test_echild_means_reap_queue_is_empty",
    "test_unexpected_error_is_propagated",
    "test_reaper_bounds_repeated_eintr_for_next_event_loop_turn",
    "test_invalid_callbacks_are_rejected",
):
    assert marker in TEST, marker

print("BusyBox telnetd deferred SIGCHLD and bounded wakeup integration: PASS")
