#!/usr/bin/env python3
"""Guard DHCPv6 client signal snapshot, dispatch and shutdown semantics."""
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/busybox/busybox-1.24.x/networking/udhcp/dhcp6c.c").read_text()
HEADER = (ROOT / "trunk/user/busybox/busybox-1.24.x/networking/udhcp/dhcp6c_signal_policy.h").read_text()
TEST = (ROOT / "trunk/user/busybox/busybox-1.24.x/networking/udhcp/tests/dhcp6c_signal_policy.c").read_text()
def require(ok, message):
    if not ok:
        raise SystemExit("DHCPv6 signal contract: FAIL: " + message)
require('#include "dhcp6c_signal_policy.h"' in SOURCE, "missing local signal policy include")
require("dhcp6c_pending_signals pending_signals;" in SOURCE, "missing per-applet pending state")
require("bb_got_signal" not in SOURCE and "record_signo" not in SOURCE,
        "legacy shared one-slot signal state must be removed")
handler_start = SOURCE.index("record_dhcp6c_signal(int signo)")
handler_end = SOURCE.index("}", handler_start)
handler = SOURCE[handler_start:handler_end]
require("dhcp6c_signal_record(&G.pending_signals, signo);" in handler and
        "saved_errno = errno;" in handler and "errno = saved_errno;" in handler,
        "signal handler must only set flags and preserve errno")
require("record_dhcp6c_signal);" in SOURCE, "signal setup must use local handler")
start = SOURCE.index("static int client6_take_pending_signals(")
end = SOURCE.index("static void client6_mainloop", start)
take = SOURCE[start:end]
for token in ("sigemptyset(&managed)", "sigaddset(&managed, SIGHUP)",
              "sigaddset(&managed, SIGTERM)", "sigaddset(&managed, SIGQUIT)",
              "dhcp6c_signal_snapshot_with(&G.pending_signals, &managed",
              "dhcp6c_system_sigprocmask"):
    require(token in take, "signal snapshot contract missing: " + token)
snapshot_start = HEADER.index("dhcp6c_signal_snapshot_with(")
snapshot = HEADER[snapshot_start:]
for token in ("mask_fn(SIG_BLOCK, managed, &oldmask, context)",
              "dhcp6c_signal_take(pending)",
              "mask_fn(SIG_SETMASK, &oldmask, NULL, context)",
              "dhcp6c_signal_requeue(pending, captured)",
              "return -2;"):
    require(token in snapshot, "checked mask/snapshot helper incomplete: " + token)
loop = SOURCE.split("static void client6_mainloop(void)", 1)[1]
require("client6_take_pending_signals(&signal_events)" in loop and
        "signal_events & DHCP6C_SIGNAL_SHUTDOWN" in loop and
        "signal_events & DHCP6C_SIGNAL_RESTART" in loop,
        "event loop must process both captured signal kinds")
require('bb_perror_msg_and_die("restore DHCPv6 signal mask")' in loop and
        "signal_snapshot_result == -2" in loop and
        "signal_snapshot_result < 0" in loop,
        "signal restore failure must be fatal while block failure remains retryable")
require(loop.index("signal_snapshot_result == -2") <
        loop.index("signal_snapshot_result < 0"),
        "restore failure must be distinguished before retryable errors")
require(loop.index("DHCP6C_SIGNAL_SHUTDOWN") < loop.index("DHCP6C_SIGNAL_RESTART"),
        "shutdown must have precedence over simultaneous restart")
exit_start = SOURCE.index("static void check_exit(int force)\\n{")
exit_end = SOURCE.index("/* We have no existing event.  Do exit. */", exit_start)
exit_body = SOURCE[exit_start:exit_end]
require("ifp->shutting_down" in exit_body and
        "dhcp6c_signal_shutdown_pending(&G.pending_signals)" in exit_body and
        "dhcp6c_ia_shutdown_ready(client6_has_pending_ia_cleanup()" in exit_body,
        "Release completion must defer exit until all IA cleanup has drained")
require("volatile sig_atomic_t restart;" in HEADER and
        "volatile sig_atomic_t shutdown;" in HEADER and
        "dhcp6c_signal_requeue" in HEADER, "signal policy must use independent sig_atomic_t bits")
for name in ("test_snapshot_preserves_signal_arriving_during_restore",
             "test_snapshot_block_failure_preserves_flags_and_output",
             "test_snapshot_restore_failure_requeues_and_requires_fatal_handling",
             "test_snapshot_restore_failure_without_errno_returns_eio",
             "test_snapshot_rejects_invalid_arguments",
             "test_distinct_signals_are_preserved_and_coalesced",
             "test_signal_after_snapshot_survives_for_next_turn",
             "test_failed_mask_restore_can_requeue_snapshot",
             "test_unknown_and_null_signal_inputs_are_ignored"):
    require(name in TEST and name + "();" in TEST, "missing test: " + name)
print("DHCPv6 client signal snapshot and dispatch contract: PASS")
