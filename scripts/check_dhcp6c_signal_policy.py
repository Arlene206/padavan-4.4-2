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
for token in ("sigaddset(&managed, SIGHUP)", "sigaddset(&managed, SIGTERM)",
              "sigaddset(&managed, SIGQUIT)",
              "sigprocmask(SIG_BLOCK, &managed, &oldmask)",
              "dhcp6c_signal_take(&G.pending_signals)",
              "sigprocmask(SIG_SETMASK, &oldmask, NULL)",
              "dhcp6c_signal_requeue(&G.pending_signals, *events)"):
    require(token in take, "atomic mask/snapshot contract missing: " + token)
loop = SOURCE.split("static void client6_mainloop(void)", 1)[1]
require("client6_take_pending_signals(&signal_events)" in loop and
        "signal_events & DHCP6C_SIGNAL_SHUTDOWN" in loop and
        "signal_events & DHCP6C_SIGNAL_RESTART" in loop,
        "event loop must process both captured signal kinds")
require(loop.index("DHCP6C_SIGNAL_SHUTDOWN") < loop.index("DHCP6C_SIGNAL_RESTART"),
        "shutdown must have precedence over simultaneous restart")
exit_start = SOURCE.index("static void check_exit(int force)")
exit_end = SOURCE.index("static int client6_has_pending_ia_cleanup", exit_start)
exit_body = SOURCE[exit_start:exit_end]
require("ifp->shutting_down" in exit_body and
        "dhcp6c_signal_shutdown_pending(&G.pending_signals)" in exit_body,
        "completed Release must exit after the shutdown signal was consumed")
require("volatile sig_atomic_t restart;" in HEADER and
        "volatile sig_atomic_t shutdown;" in HEADER and
        "dhcp6c_signal_requeue" in HEADER, "signal policy must use independent sig_atomic_t bits")
for name in ("test_distinct_signals_are_preserved_and_coalesced",
             "test_signal_after_snapshot_survives_for_next_turn",
             "test_failed_mask_restore_can_requeue_snapshot",
             "test_unknown_and_null_signal_inputs_are_ignored"):
    require(name in TEST and name + "();" in TEST, "missing test: " + name)
print("DHCPv6 client signal snapshot and dispatch contract: PASS")
