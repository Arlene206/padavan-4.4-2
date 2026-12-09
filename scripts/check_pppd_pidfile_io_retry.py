#!/usr/bin/env python3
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
