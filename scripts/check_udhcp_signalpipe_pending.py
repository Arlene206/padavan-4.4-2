#!/usr/bin/env python3
from pathlib import Path

BASE = Path("trunk/user/busybox/busybox-1.24.x/networking/udhcp")
SOURCE = (BASE / "signalpipe.c").read_text()
HEADER = (BASE / "udhcp_signalpipe_pending.h").read_text()
TEST = (BASE / "tests/udhcp_signalpipe_pending.c").read_text()
DHCP = (BASE / "dhcpc.c").read_text()
WAN = Path("trunk/user/rc/src/net_wan.c").read_text()
WORKFLOW = Path(".github/workflows/udhcp-signalpipe-pending.yml").read_text()
XY = Path(".github/workflows/xy-c1-firmware-validation.yml").read_text()

handler_start = SOURCE.index("static void signal_handler(int sig)")
handler_end = SOURCE.index("/* Take overflow flags", handler_start)
handler = SOURCE[handler_start:handler_end]
assert "write(signal_pipe.wr, &ch, 1)" in handler
assert "udhcp_signalpipe_pending_record(&pending_signals, sig)" in handler
release_marker = handler.index("if (sig == SIGUSR2)")
release_record = handler.index("udhcp_signalpipe_pending_record(&pending_signals, sig)", release_marker)
release_wakeup = handler.index("ch = 0;", release_record)
wake_write = handler.index("write(signal_pipe.wr, &ch, 1)", release_wakeup)
assert release_marker < release_record < release_wakeup < wake_write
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

take_start = HEADER.index("udhcp_signalpipe_pending_take")
take_end = HEADER.index("#endif", take_start)
priority = HEADER[take_start:take_end]
release_pair = priority.index("pending->sigterm && pending->sigusr2")
release_clear = priority.index("pending->sigusr2 = 0;", release_pair)
release_return = priority.index("return SIGUSR2;", release_clear)
termination = priority.index("if (pending->sigterm)", release_return)
assert release_pair < release_clear < release_return < termination

for token in (
    "test_release_precedes_termination_when_overflow_flags_coexist",
    "test_existing_priorities_remain_without_release_and_stop_pair",
    "test_repeated_signals_coalesce_and_unknown_signals_are_ignored",
    "SIGTERM", "SIGUSR1", "SIGUSR2",
):
    assert token in TEST

release_case_start = DHCP.index("case SIGUSR2:")
term_case_start = DHCP.index("case SIGTERM:", release_case_start)
release_case = DHCP[release_case_start:term_case_start]
term_case_end = DHCP.index("/* Is it a packet? */", term_case_start)
term_case = DHCP[term_case_start:term_case_end]
assert "perform_release(server_addr, requested_ip)" in release_case
assert "goto ret0;" in term_case
exit_cleanup = DHCP[DHCP.index("ret0:"):]
assert "if ((opt & OPT_R) || state == DECONFIG_PENDING ||" in exit_cleanup

stop_start = WAN.index("stop_udhcpc_pidfile(const char *path")
stop_end = WAN.index("signal_udhcpc_wan(int unit", stop_start)
stop_body = WAN[stop_start:stop_end]
release_signal = stop_body.index("signal_services_with_pidfiles_argv2(")
grace_wait = stop_body.index("service_wait_microseconds", release_signal)
terminate_client = stop_body.index("kill_services_with_pidfiles_argv2(", grace_wait)
assert "SIGUSR2" in stop_body[release_signal:grace_wait]
assert release_signal < grace_wait < terminate_client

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
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/dhcpc.c",
    "trunk/user/rc/src/net_wan.c",
)
push = WORKFLOW.split("  pull_request:", 1)[0]
pr = WORKFLOW.split("  pull_request:", 1)[1].split("permissions:", 1)[0]
for path in expected:
    quoted = '"' + path + '"'
    assert push.count(quoted) == 1
    assert pr.count(quoted) == 1
assert XY.count('"' + expected[2] + '"') == 1
assert XY.count('"' + expected[3] + '"') == 1

print("DHCP self-pipe overflow and stop-order integration contract: PASS")
