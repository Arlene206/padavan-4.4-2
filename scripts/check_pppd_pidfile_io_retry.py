#!/usr/bin/env python3
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SRC = (ROOT / "trunk/user/pppd/ppp-2.4.7/pppd/main.c").read_text()
HEADER = (ROOT / "trunk/user/pppd/ppp-2.4.7/pppd/pppd_pidfile_io_retry_policy.h").read_text()
TEST = (ROOT / "trunk/user/pppd/ppp-2.4.7/pppd/tests/pppd_pidfile_io_retry_policy.c").read_text()
WORKFLOW = (ROOT / ".github/workflows/pppd-pidfile-io-retry.yml").read_text()

assert '#include "pppd_pidfile_io_retry_policy.h"' in SRC
# The event-loop flags are written by signal handlers and read/cleared in
# mainline code. Use the C async-signal-safe flag type, not ordinary int.
assert "#include <signal.h>" in SRC
for declaration in (
    "volatile sig_atomic_t got_sigusr2;",
    "volatile sig_atomic_t got_sigterm;",
    "volatile sig_atomic_t got_sighup;",
    "static volatile sig_atomic_t waiting;",
    "static volatile sig_atomic_t got_sigchld;",
):
    assert declaration in SRC

# SIGUSR1 only queues an async-signal-safe toggle; state and log-mask changes
# are deferred to handle_events() after the pending parity flag is drained.
assert "volatile sig_atomic_t got_sigusr1;" in SRC
setup_start = SRC.index("if (sigemptyset(&signals_handled) < 0)")
setup_end = SRC.index("#define SIGNAL(s, handler)", setup_start)
signal_setup = SRC[setup_start:setup_end]
for signal_name in ("SIGHUP", "SIGINT", "SIGTERM", "SIGCHLD", "SIGUSR1", "SIGUSR2"):
    assert f"if (sigaddset(&signals_handled, {signal_name}) < 0)" in signal_setup

handler_start = SRC.index("toggle_debug(sig)\n")
handler_end = SRC.index("/*\n * open_ccp", handler_start)
toggle_handler = SRC[handler_start:handler_end]
assert "got_sigusr1 = !got_sigusr1;" in toggle_handler
assert "siglongjmp(sigjmp, 1);" in toggle_handler
assert "setlogmask(" not in toggle_handler
assert "debug =" not in toggle_handler

handle_start = SRC.index("static void\nhandle_events()\n{")
handle_end = SRC.index("/*\n * setup_signals", handle_start)
handle_events = SRC[handle_start:handle_end]
assert "got_sigusr1 ||" in handle_events
assert "pppd_signal_toggle_take(&got_sigusr1, &toggle_debug_pending)" in handle_events
assert "got_sigusr1 = 0;" not in handle_events
calltimeout = handle_events.index("calltimeout();")
drain_start = handle_events.index(
    "pppd_signal_mask_apply(SIG_BLOCK, &signals_handled, NULL)", calltimeout
)
pending_take = handle_events.index(
    "pppd_signal_toggle_take(&got_sigusr1, &toggle_debug_pending)", drain_start
)
debug_update = handle_events.index("debug = !debug;", pending_take)
logmask_debug = handle_events.index("setlogmask(LOG_UPTO(LOG_DEBUG));", debug_update)
logmask_warning = handle_events.index("setlogmask(LOG_UPTO(LOG_WARNING));", debug_update)
drain_end = handle_events.index(
    "pppd_signal_mask_apply(SIG_UNBLOCK, &signals_handled, NULL)", pending_take
)
assert drain_start < pending_take < debug_update < logmask_debug < drain_end
assert debug_update < logmask_warning < drain_end
assert not re.search(r"\bsigprocmask\s*\(", handle_events)
assert "setlogmask(LOG_UPTO(LOG_DEBUG));" in handle_events
assert "setlogmask(LOG_UPTO(LOG_WARNING));" in handle_events

assert "PPPD_PIDFILE_IO_MAX_EINTR_RETRIES 8U" in HEADER
assert "if (errno != EINTR)" in HEADER
assert "errno = EINTR;" in HEADER

read_start = SRC.index("static int\nread_process_start_time")
write_start = SRC.index("static int\nwrite_pidfile_contents", read_start)
read_body = SRC[read_start:write_start]
write_end = SRC.index("\nstatic int\nwrite_pidfile_record", write_start)
write_body = SRC[write_start:write_end]

assert read_body.count("pppd_pidfile_read_with_retry(") == 2
assert "pppd_pidfile_system_read" in read_body
# A failed bounded read must return to the caller, not restart the outer loop.
assert "if (errno == EINTR)" not in read_body
assert "read(fd," not in read_body
assert "pppd_pidfile_write_with_retry(" in write_body
assert "pppd_pidfile_system_write" in write_body
assert "write(fd," not in write_body
zero_write_guard = write_body.split("if (count == 0)", 1)[1].split("}", 1)[0]
assert "errno = EIO;" in zero_write_guard
assert "goto failed;" in zero_write_guard

assert "return read(fd, buffer, count);" in SRC
assert "return write(fd, buffer, count);" in SRC
for test_name in (
    "test_read_retries_through_budget_and_preserves_partial_result",
    "test_read_stops_after_eintr_budget_is_exhausted",
    "test_read_preserves_hard_errors_and_eof",
    "test_write_retries_through_budget_and_preserves_short_write",
    "test_write_stops_after_eintr_budget_is_exhausted",
    "test_write_zero_progress_is_returned_without_retry",
    "test_write_preserves_hard_errors",
    "test_missing_callbacks_are_rejected",
):
    assert test_name in TEST

assert "pppd_pidfile_io_retry_policy.c" in WORKFLOW
assert "check_pppd_pidfile_io_retry.py" in WORKFLOW
assert "fsanitize=address,undefined" in WORKFLOW
assert "-I trunk/user/pppd/ppp-2.4.7/pppd" in WORKFLOW
assert "PPPD bounded PID-file I/O retry policy: PASS" in TEST

print("PPPD bounded PID-file I/O retry production/source contract: PASS")
