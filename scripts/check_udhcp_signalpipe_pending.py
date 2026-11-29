#!/usr/bin/env python3
from pathlib import Path

BASE = Path("trunk/user/busybox/busybox-1.24.x/networking/udhcp")
SOURCE = (BASE / "signalpipe.c").read_text()
HEADER = (BASE / "udhcp_signalpipe_pending.h").read_text()
TEST = (BASE / "tests/udhcp_signalpipe_pending.c").read_text()
WORKFLOW = Path(".github/workflows/udhcp-signalpipe-pending.yml").read_text()
XY = Path(".github/workflows/xy-c1-firmware-validation.yml").read_text()

handler_start = SOURCE.index("static void signal_handler(int sig)")
handler_end = SOURCE.index("/* Take overflow flags", handler_start)
handler = SOURCE[handler_start:handler_end]
assert "write(signal_pipe.wr, &ch, 1)" in handler
assert "udhcp_signalpipe_pending_record(&pending_signals, sig)" in handler
assert "bb_perror_msg" not in handler
assert "bb_error_msg" not in handler
assert "syslog(" not in handler

take_start = SOURCE.index("static int take_pending_signal(void)")
take_end = SOURCE.index("/* Call this before doing anything else.", take_start)
take = SOURCE[take_start:take_end]
block = take.index("sigprocmask(SIG_BLOCK")
consume = take.index("udhcp_signalpipe_pending_take(&pending_signals)")
restore = take.index("sigprocmask(SIG_SETMASK")
assert block < consume < restore

read_start = SOURCE.index("int FAST_FUNC udhcp_sp_read(const fd_set *rfds)")
read = SOURCE[read_start:]
assert read.index("take_pending_signal()") < read.index("FD_ISSET(signal_pipe.rd, rfds)")
assert "pending ? pending : sig" in read

for token in (
    "test_overflow_preserves_each_handled_signal",
    "test_repeated_signals_coalesce_and_unknown_signals_are_ignored",
    "SIGTERM", "SIGUSR1", "SIGUSR2",
):
    assert token in TEST
for token in (
    "udhcp_signalpipe_pending_record",
    "udhcp_signalpipe_pending_take",
    "volatile sig_atomic_t",
):
    assert token in HEADER

expected = (
    ".github/workflows/udhcp-signalpipe-pending.yml",
    "scripts/check_udhcp_signalpipe_pending.py",
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/signalpipe.c",
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/udhcp_signalpipe_pending.h",
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/tests/udhcp_signalpipe_pending.c",
)
push = WORKFLOW.split("  pull_request:", 1)[0]
pr = WORKFLOW.split("  pull_request:", 1)[1].split("permissions:", 1)[0]
for path in expected:
    quoted = '"' + path + '"'
    assert push.count(quoted) == 1
    assert pr.count(quoted) == 1
assert XY.count('"' + expected[2] + '"') == 1

print("DHCP self-pipe overflow integration contract: PASS")
