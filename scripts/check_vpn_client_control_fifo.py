#!/usr/bin/env python3
"""Source and CI contract for bounded xl2tpd control FIFO operations."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

def read(path):
    return (ROOT / path).read_text(encoding="utf-8")

def body(source, signature):
    start = source.find(signature)
    assert start >= 0, "missing function: " + signature
    brace = source.find("{", start + len(signature))
    assert brace >= 0, "missing body: " + signature
    depth = 0
    for pos in range(brace, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[brace + 1:pos]
    raise AssertionError("unterminated function: " + signature)

client = read("trunk/user/rc/src/vpn_client.c")
daemon = read("trunk/user/xl2tpd/src/xl2tpd.c")
daemon_fifo_policy = read("trunk/user/xl2tpd/src/xl2tpd_control_fifo_policy.h")
daemon_fifo_policy_test = read("trunk/user/xl2tpd/src/tests/xl2tpd_control_fifo_policy.c")
daemon_makefile = read("trunk/user/xl2tpd/src/Makefile")
header = read("trunk/user/rc/src/vpn_client_control_fifo.h")
test = read("trunk/user/rc/src/tests/vpn_client_control_fifo.c")
workflow = read(".github/workflows/vpn-server-stability.yml")
xy_workflow = read(".github/workflows/xy-c1-firmware-validation.yml")
xy_test = read("scripts/tests/test_xy_c1_firmware_inputs.py")

control = body(client, "control_xl2tpd(const char *cmd, const char *lac)")
control_policy = read("trunk/user/rc/src/xl2tpd_control_policy.h")
control_policy_test = read("trunk/user/rc/src/tests/xl2tpd_control_policy.c")
assert '#include "vpn_client_control_fifo.h"' in client
assert '#include "xl2tpd_control_policy.h"' in client
assert "xl2tpd_control_prepare_response_directory()" in control
assert "vpn_client_control_fifo_request_file_response(" in control
assert "VPN_CLIENT_CONTROL_FIFO_OPEN_ATTEMPTS" in control
assert "VPN_CLIENT_CONTROL_FIFO_RETRY_DELAY_US" in control
assert "request_sent" in control
assert "xl2tpd_control_parse_response(" in control
assert "xl2tpd_control_policy_command_result(" in control
assert "XL2TPD_START_STATUS_UNKNOWN" in control
assert "control_fd" not in control and "vpn_client_control_fifo_write_fd(" not in control

open_writer = body(header, "vpn_client_control_fifo_open_writer(const char *path)")
fifo_stat = body(header, "vpn_client_control_fifo_stat_status(")
daemon_open = body(daemon, "static void open_controlfd()")
daemon_init = body(daemon, "void init (int argc,char *argv[])")
open_wait = body(header, "vpn_client_control_fifo_open_writer_wait(const char *path")
write_fd = body(header, "vpn_client_control_fifo_write_fd(int fd")
assert "O_NONBLOCK | O_NOFOLLOW" in open_writer
assert "fstat(fd, &st)" in open_writer
assert "vpn_client_control_fifo_stat_status(&st, geteuid())" in open_writer
assert "S_ISFIFO(st->st_mode)" in fifo_stat
assert "st->st_uid != expected_owner" in fifo_stat
assert "(st->st_mode & 07777) != 0600" in fifo_stat
assert "st->st_nlink != 1" in fifo_stat
assert "O_NOFOLLOW" in daemon_open
assert "fstat(control_fd, &control_stat)" in daemon_open
assert "xl2tpd_control_fifo_stat_status(&control_stat, geteuid())" in daemon_open
daemon_fifo_status = body(daemon_fifo_policy, "xl2tpd_control_fifo_stat_status(")
assert "S_ISFIFO(status->st_mode)" in daemon_fifo_status
assert "status->st_uid != owner" in daemon_fifo_status
assert "(status->st_mode & 07777) != 0600" in daemon_fifo_status
assert "status->st_nlink != 1" in daemon_fifo_status
assert "xl2tpd_control_fifo_policy.h" in daemon_makefile
assert "xl2tpd.o: xl2tpd_pidfile_policy.h xl2tpd_waitpid_retry_policy.h xl2tpd_control_fifo_policy.h" in daemon_makefile
for marker in ("test_valid_fifo_is_accepted",
               "test_null_and_non_fifo_are_rejected",
               "test_foreign_owner_is_rejected",
               "test_permissive_or_special_mode_is_rejected",
               "test_unexpected_link_count_is_rejected"):
    assert marker in daemon_fifo_policy_test
assert "close(control_fd)" in daemon_open and "control_fd = -1" in daemon_open
assert "unlink(gconfig.controlfile) != 0" in daemon_init
assert "mkfifo(gconfig.controlfile, 0600) != 0" in daemon_init
assert daemon_init.index("unlink(gconfig.controlfile)") < daemon_init.index("mkfifo(gconfig.controlfile, 0600)") < daemon_init.index("open_controlfd()")
assert "test_fifo_metadata_policy" in test
assert "ENOENT" in header and "ENXIO" in header and "EINTR" in header
assert "nanosleep(&delay, &delay)" in open_wait
assert '#include "rc_io_retry_policy.h"' in header
assert "rc_io_retry_on_eintr(errno, &interruptions)" in open_wait
assert "rc_io_retry_on_eintr(errno, &interruptions)" in write_fd
assert "unsigned int attempt, interruptions = 0;" in open_wait
assert "unsigned int interruptions = 0;" in write_fd
assert "int keep_sigpipe_blocked = 0, skip_mask_restore = 0;" in write_fd
assert "test_bounded_sleep_eintr_retries" in test
assert "write_call_count == RC_IO_MAX_EINTR_RETRIES + 1U" in test
assert "sigprocmask(SIG_BLOCK" in write_fd
assert "sigpending(&pending)" in write_fd
assert "vpn_client_control_fifo_drain_sigpipe(" in write_fd
drain = body(header, "vpn_client_control_fifo_drain_sigpipe(")
assert "sigtimedwait(set, NULL, no_wait)" in drain
assert "sigfillset(&all_signals)" in drain
assert "rc_io_retry_on_eintr(errno, &interruptions)" in drain
assert "sigismember(&pending, SIGPIPE) != 0" in drain
assert "test_sigpipe_drain_exhaustion_keeps_pending_signal_blocked" in test
assert "sigtimedwait_call_count == RC_IO_MAX_EINTR_RETRIES + 1U" in test
assert "sigprocmask(SIG_SETMASK" in write_fd and "PIPE_BUF" in write_fd

response_parent = body(header, "vpn_client_control_fifo_response_parent_is_private(")
response_request = body(header, "vpn_client_control_fifo_request_file_response(")
assert "lstat(directory, &st)" in response_parent
assert "st.st_uid != geteuid()" in response_parent
assert "(st.st_mode & 07777) != 0700" in response_parent
assert "vpn_client_control_fifo_response_parent_is_private(" in response_request
assert "mkstemp(response_path_template)" in response_request
assert "fchmod(temporary_fd, S_IRUSR | S_IWUSR)" in response_request
assert "O_NOFOLLOW" in response_request
assert "response_stat.st_ino != temporary_stat.st_ino" in response_request
assert "current_stat.st_ino != temporary_stat.st_ino" in response_request
assert "ETIMEDOUT" in response_request and "unlink(response_path_template)" in response_request
assert "!request_sent_out" in response_request
assert "*request_sent_out = 0;" in response_request
assert "*request_sent_out = 1;" in response_request
assert response_request.index("vpn_client_control_fifo_write_fd(") < response_request.index("*request_sent_out = 1;")
assert "request_sent == 1" in test and "request_sent == 0" in test
assert "test_request_not_sent_before_fifo_open" in test
assert "test_command_result_preserves_indeterminate_status" in control_policy_test
assert '#include "xl2tpd_start_policy.h"' not in control_policy_test
assert "int unknown = -2;" in control_policy_test
assert "xl2tpd_control_policy_command_result(" in control_policy
assert "request_sent ? unknown_status : -1" in control_policy
assert "delete_is_idempotent && response_status == 1" in control_policy

for marker in ("test_orphaned_fifo_open_is_nonblocking",
               "test_delayed_reader_startup",
               "test_fifo_type_and_symlink",
               "test_epipe_does_not_kill_process",
               "test_preexisting_sigpipe_is_preserved",
               "test_acknowledged_response",
               "test_request_not_sent_before_fifo_open",
               "test_untrusted_response_parent_is_rejected",
               "test_atomic_fifo_write_and_bounds"):
    assert marker in test, "missing FIFO regression: " + marker

for path in ("trunk/user/rc/src/vpn_client_control_fifo.h",
             "trunk/user/rc/src/tests/vpn_client_control_fifo.c",
             "scripts/check_vpn_client_control_fifo.py",
             "trunk/user/xl2tpd/src/xl2tpd.c",
             "trunk/user/xl2tpd/src/xl2tpd_control_fifo_policy.h",
             "trunk/user/xl2tpd/src/tests/xl2tpd_control_fifo_policy.c",
             "trunk/user/xl2tpd/src/Makefile"):
    push, pull = workflow.split("  pull_request:", 1)
    assert push.count("      - '" + path + "'") == 1, "missing push filter: " + path
    assert pull.count("      - '" + path + "'") == 1, "missing PR filter: " + path
assert "ASAN_OPTIONS=detect_leaks=1 /tmp/vpn-client-control-fifo" in workflow
assert "trunk/user/xl2tpd/src/tests/xl2tpd_control_fifo_policy.c" in workflow
assert "/tmp/xl2tpd-control-fifo-policy" in workflow
assert "scripts/check_vpn_client_control_fifo.py" in workflow

xy_path = "trunk/user/rc/src/vpn_client_control_fifo.h"
assert xy_workflow.count('      - "' + xy_path + '"') == 1
assert "test_vpn_client_control_fifo_header_triggers_xy_c1_build" in xy_test
print("VPN client control FIFO source and CI contract: PASS")

# A failed VPN-client lifecycle lock acquisition returns -1; preserve the
# acquisition errno after the diagnostic so callers can report the real cause.
client_stop_errno_body = "".join(body(client, "stop_vpn_client(void)").split())
client_lock_log = client_stop_errno_body.index(
    "cannotlockVPNserverlifecycleforclientstop(errno=%d)"
)
client_lock_restore = client_stop_errno_body.index(
    "rc_service_lifecycle_restore_errno(saved_errno);", client_lock_log
)
client_lock_return = client_stop_errno_body.index("return-1;", client_lock_restore)
require(client_lock_log < client_lock_restore < client_lock_return,
        "VPN client lock failure must restore errno after logging")
