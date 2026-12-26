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

assert "telnetd_sigchld_snapshot_with(" in dispatch
assert "telnetd_system_sigprocmask" in dispatch
assert "snapshot_result == -1" in dispatch
assert "snapshot_result == -2" in dispatch
assert 'bb_perror_msg_and_die("restore SIGCHLD mask")' in dispatch
assert "sigemptyset(&chld_set) < 0" in dispatch
assert "sigaddset(&chld_set, SIGCHLD) < 0" in dispatch
assert "telnetd_reap_children();" in dispatch
assert "mask_fn(SIG_SETMASK, &old_set, NULL, context)" in HEADER
assert "if (observed)" in HEADER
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
    "test_snapshot_restores_mask_and_preserves_signal_arriving_on_unblock",
    "test_empty_snapshot_keeps_later_signal_pending",
    "test_block_failure_does_not_clear_pending_flag",
    "test_restore_failure_requeues_pending_and_requires_fatal_handling",
    "test_snapshot_rejects_invalid_arguments",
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
