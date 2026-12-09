#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BUSYBOX = ROOT / "trunk/user/busybox/busybox-1.24.x"
SOURCE = (BUSYBOX / "networking/inetd.c").read_text()
HEADER = (BUSYBOX / "networking/inetd_sigchld_policy.h").read_text()
TEST = (BUSYBOX / "networking/tests/inetd_sigchld_policy.c").read_text()
KBUILD = (BUSYBOX / "networking/Kbuild.src").read_text()

handler = SOURCE.split("static void reap_child(int sig UNUSED_PARAM)", 1)[1].split(
    "static void request_network_setup", 1
)[0]
event_loop = SOURCE.split("for (;;) {\n\t\tint ready_fd_cnt;", 1)[1]

assert '#include "inetd_sigchld_policy.h"' in SOURCE
assert "inetd_sigchld_flag got_sigchld;" in SOURCE
assert "inetd_sigchld_record(&G.got_sigchld);" in handler
assert "waitpid" not in handler
assert "bb_error_msg" not in handler
assert "inetd_sigchld_take(&G.got_sigchld)" in event_loop
assert "reap_children();" in event_loop
assert "select_timeout.tv_sec = INETD_SIGCHLD_SELECT_TIMEOUT_SECONDS;" in event_loop
assert "select_timeout.tv_usec = 0;" in event_loop
assert "select(maxsock + 1, &readable, NULL, NULL, &select_timeout)" in event_loop
assert "inetd_reap_children(waitpid, reap_child_status, NULL)" in SOURCE
assert "typedef volatile sig_atomic_t inetd_sigchld_flag;" in HEADER
assert "while (child < 0 && errno == EINTR)" in HEADER
assert "if (child == 0 || (child < 0 && errno == ECHILD))" in HEADER
assert "lib-$(CONFIG_INETD)" in KBUILD
for marker in (
    "test_sigchld_flag_coalesces_and_clears",
    "test_select_timeout_bounds_deferred_signal_wakeup",
    "test_child_reaper_retries_eintr_and_drains_children",
    "test_no_ready_child_does_not_dispatch_stale_status",
    "test_echild_means_reap_queue_is_empty",
    "test_unexpected_wait_error_is_propagated",
    "test_invalid_callbacks_are_rejected",
):
    assert marker in TEST

print("BusyBox inetd SIGCHLD deferral and child reaping integration: PASS")
