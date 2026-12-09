#!/usr/bin/env python3
"""Verify PoPToP control-child signal descriptors are included in select()."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE_PATH = ROOT / "trunk/user/poptop/pptpd-1.4.0/pptpctrl.c"
POLICY_PATH = ROOT / "trunk/user/poptop/pptpd-1.4.0/pptp_select_fd_policy.h"
TEST_PATH = ROOT / "trunk/user/poptop/pptpd-1.4.0/tests/pptp_select_fd_policy_test.c"
COMPAT_PATH = ROOT / "trunk/user/poptop/pptpd-1.4.0/compat.c"
MANAGER_PATH = ROOT / "trunk/user/poptop/pptpd-1.4.0/pptpmanager.c"
PPTPD_PATH = ROOT / "trunk/user/poptop/pptpd-1.4.0/pptpd.c"
SIGPIPE_POLICY_PATH = ROOT / "trunk/user/poptop/pptpd-1.4.0/pptpd_sigpipe_policy.h"
WAIT_POLICY_PATH = ROOT / "trunk/user/poptop/pptpd-1.4.0/pptpd_wait_policy.h"
SIGPIPE_TEST_PATH = ROOT / "trunk/user/poptop/pptpd-1.4.0/tests/pptpd_sigpipe_policy_test.c"
MANAGER_POLICY_PATH = ROOT / "trunk/user/poptop/pptpd-1.4.0/pptpd_manager_policy.h"
MANAGER_TEST_PATH = ROOT / "trunk/user/poptop/pptpd-1.4.0/tests/pptpd_manager_cleanup_policy_test.c"

TEST_RUNNER_PATH = ROOT / "trunk/user/poptop/pptpd-1.4.0/tests/pptp_select_fd_policy.sh"
WORKFLOW_PATH = ROOT / ".github/workflows/poptop-control-select.yml"
XY_WORKFLOW_PATH = ROOT / ".github/workflows/xy-c1-firmware-validation.yml"

source = SOURCE_PATH.read_text()
policy = POLICY_PATH.read_text()
test = TEST_PATH.read_text()
compat_source = COMPAT_PATH.read_text()
manager_source = MANAGER_PATH.read_text()
pptpd_source = PPTPD_PATH.read_text()
sigpipe_policy = SIGPIPE_POLICY_PATH.read_text()
sigpipe_test = SIGPIPE_TEST_PATH.read_text()
manager_policy = MANAGER_POLICY_PATH.read_text()
wait_policy = WAIT_POLICY_PATH.read_text()
manager_test = MANAGER_TEST_PATH.read_text()

test_runner = TEST_RUNNER_PATH.read_text()
workflow = WORKFLOW_PATH.read_text()
xy_workflow = XY_WORKFLOW_PATH.read_text()


def require(condition: bool, message: str) -> None:
    if not condition:
        raise SystemExit(f"PoPToP control select contract: FAIL: {message}")


main_start = source.index("int main(int argc, char **argv)")
main_end = source.index("Local functions only below", main_start)
main = source[main_start:main_end]
require("if (sigpipe_create() < 0)" in main, "signal-pipe creation must be checked")
signal_error = main.split("if (sigpipe_create() < 0)", 1)[1].split(
    "sigpipe_assign(SIGTERM)", 1
)[0]
require("close(clientSocket);" in signal_error, "close control socket on pipe failure")
require("return 1;" in signal_error, "abort control child if signal pipe setup fails")

ctrl_start = source.index(
    "static void pptp_handle_ctrl_connection(char **pppaddrs, struct in_addr *inetaddrs)\n{"
)
ctrl_end = source.index("\n\n/*\n * This is the custom exit", ctrl_start)
ctrl = source[ctrl_start:ctrl_end]
require("int maxfd = clientSocket;" in ctrl, "control socket baseline descriptor missing")
require("int sig_fd = sigpipe_fd();" in ctrl, "signal pipe descriptor missing")
signal_include = ctrl.index("pptp_select_fd_include(&maxfd, sig_fd)")
loop = ctrl.index("for (;;)")
signal_set = ctrl.index("FD_SET(sig_fd, &fds)")
select_call = ctrl.index("select(maxfd + 1, &fds")
require(signal_include < loop < signal_set < select_call,
        "signal pipe must be counted before the event loop select")
require("FD_SET(clientSocket, &fds)" in ctrl, "control socket must remain monitored")
require("if (pty_fd != -1 &&\n                                    pptp_select_fd_include(&maxfd, pty_fd) != 0)" in ctrl,
        "PTY descriptor must be validated and included in nfds")
require("if (gre_fd != -1 &&\n                                    pptp_select_fd_include(&maxfd, gre_fd) != 0)" in ctrl,
        "GRE descriptor must be validated and included in nfds")
require(ctrl.index("pty_fd = startCall") < ctrl.index(
    "pptp_select_fd_include(&maxfd, pty_fd)"
), "PTY descriptor accounting must follow allocation")
require(ctrl.index("gre_fd = pptp_gre_init") < ctrl.index(
    "pptp_select_fd_include(&maxfd, gre_fd)"
), "GRE descriptor accounting must follow allocation")

for marker in ("candidate_fd < 0", "candidate_fd >= FD_SETSIZE",
               "*max_fd >= FD_SETSIZE", "errno = EINVAL"):
    require(marker in policy, f"descriptor bound policy missing {marker}")
for marker in ("select(max_fd + 1", "FD_ISSET(pipe_fds[0]", "FD_SETSIZE",
               "select(1) ignores it", "signal-pipe select monitoring"):
    require(marker in test, f"runtime regression missing {marker}")
require("ASAN_OPTIONS=detect_leaks=1:abort_on_error=1" in test_runner,
        "ASan regression invocation missing")
require('python3 "$ROOT_DIR/scripts/check_poptop_control_select.py"' in test_runner,
        "source contract is not run by test runner")

for path in (
    ".github/workflows/poptop-control-select.yml",
    "scripts/check_poptop_control_select.py",
    "trunk/user/poptop/pptpd-1.4.0/pptpctrl.c",
    "trunk/user/poptop/pptpd-1.4.0/pptp_select_fd_policy.h",
    "trunk/user/poptop/pptpd-1.4.0/compat.c",
    "trunk/user/poptop/pptpd-1.4.0/pptpd_sigpipe_policy.h",
    "trunk/user/poptop/pptpd-1.4.0/tests/**",
):
    require(workflow.count(f'"{path}"') == 2,
            f"dedicated workflow must filter push and pull_request for {path}")
require('      - "trunk/user/poptop/**"' in xy_workflow,
        "PoPToP production tree is missing from XY-C1 push path filters")
require('      - "scripts/check_poptop_control_select.py"' in xy_workflow,
        "PoPToP source contract is missing from XY-C1 push path filters")
require('      - ".github/workflows/poptop-control-select.yml"' in xy_workflow,
        "PoPToP host workflow is missing from XY-C1 push path filters")

compat_handler_start = compat_source.index("void sigpipe_handler(int signum)")
compat_handler_end = compat_source.index("\n}", compat_handler_start) + 2
compat_handler = compat_source[compat_handler_start:compat_handler_end]
require("sigpipe_termination_pending = 1" in compat_handler,
        "SIGTERM must remain sticky even if the nonblocking pipe is full")
require("sigpipe_child_pending = 1" in compat_handler,
        "SIGCHLD must remain sticky so child reaping survives a full pipe")
require("pptpd_sigpipe_write_event(sigpipe[1], signum, write)" in compat_handler,
        "signal handler must use the tested async-safe write policy")
for unsafe in ("syslog_perror", "syslog(", "signal("):
    require(unsafe not in compat_handler,
            f"async signal handler must not call {unsafe}")
read_start = compat_source.index("int sigpipe_read()")
read_end = compat_source.index("\n}", read_start) + 2
read_fn = compat_source[read_start:read_end]
require("sigpipe_child_pending = 0" in read_fn and
        "pptpd_sigpipe_prefer_events(" in read_fn,
        "a dropped SIGCHLD must be reaped before unrelated queued events")
require("pptpd_sigpipe_prefer_events(" in read_fn and
        "sigpipe_termination_pending" in read_fn,
        "SIGTERM must retain priority over queued child/ordinary events")
for marker in ("pptpd_sigpipe_prefer_events", "termination_pending",
               "child_pending", "return queued_signum"):
    require(marker in sigpipe_policy, f"signal priority policy missing {marker}")
for marker in ("int saved_errno = errno", "while (written < 0 && write_errno == EINTR)",
               "errno = saved_errno", "return EIO"):
    require(marker in sigpipe_policy, f"async write policy missing {marker}")
for marker in ("test_success_preserves_errno", "test_full_pipe_is_reported_without_errno_leak",
               "test_short_write_fails_closed", "test_eintr_retries",
               "test_termination_and_child_events_are_prioritized"):
    require(marker in sigpipe_test, f"SIGPIPE regression missing {marker}")
require('"$SCRIPT_DIR/pptpd_sigpipe_policy_test.c"' in test_runner,
        "SIGPIPE policy test source is not compiled by the host runner")
require('"$TMP_DIR/pptpd-sigpipe-policy"' in test_runner,
        "SIGPIPE policy test is not executed by the host runner")

create_start = compat_source.index("int sigpipe_create()")
create_end = compat_source.index("\n}", create_start) + 2
create_fn = compat_source[create_start:create_end]
require("pptpd_sigpipe_configure_descriptor(sigpipe[0], 0," in create_fn,
        "signal read descriptor must be close-on-exec")
require("pptpd_sigpipe_configure_descriptor(sigpipe[1], FLAG_TO_SET," in create_fn,
        "signal write descriptor must be close-on-exec and nonblocking")
require("goto fail;" in create_fn and "sigpipe_close();" in create_fn and
        "errno = saved_errno;" in create_fn,
        "signal-pipe setup failure must close both descriptors and preserve errno")
close_start = compat_source.index("void sigpipe_close()")
close_end = compat_source.index("\n}", close_start) + 2
close_fn = compat_source[close_start:close_end]
require("sigpipe[0] = -1" in close_fn and "sigpipe[1] = -1" in close_fn,
        "closed signal-pipe descriptors must be invalidated")
assign_start = compat_source.index("int sigpipe_assign(int signum)")
assign_end = compat_source.index("\n}", assign_start) + 2
assign_fn = compat_source[assign_start:assign_end]
require("return pptpd_sigpipe_assign_handler(signum, sigpipe_handler, sigaction);" in assign_fn,
        "sigaction failure must reach the caller")
manager_assign = manager_source.index(
    "if (sigpipe_assign(SIGCHLD) < 0 || sigpipe_assign(SIGTERM) < 0)"
)
manager_end = manager_source.index("sig_fd = sigpipe_fd();", manager_assign)
manager_gate = manager_source[manager_assign:manager_end]
require("syslog_perror(\"sigpipe_assign\")" in manager_gate and
        "sigpipe_close();" in manager_gate and
        "return pptpd_manager_error_status(saved_errno);" in manager_gate,
        "manager must return signal handler installation failure to daemon cleanup")
ctrl_assign = source.index("if (sigpipe_assign(SIGTERM) < 0)")
ctrl_end = source.index("NOTE_VALUE(PAC, call_id_pair", ctrl_assign)
ctrl_gate = source[ctrl_assign:ctrl_end]
require("syslog_perror(\"sigpipe_assign\")" in ctrl_gate and
        "sigpipe_close();" in ctrl_gate and "close(clientSocket);" in ctrl_gate and
        "return 1;" in ctrl_gate,
        "control child must abort if SIGTERM installation fails")
for marker in ("pptpd_sigpipe_assign_handler", "struct sigaction action",
               "sigaction_fn(signum, &action, NULL)", "sigemptyset(&action.sa_mask)"):
    require(marker in sigpipe_policy, f"signal setup policy missing {marker}")
for marker in ("test_signal_handler_assignment_succeeds",
               "test_signal_handler_assignment_propagates_failure",
               "test_signal_handler_assignment_rejects_invalid_input"):
    require(marker in sigpipe_test, f"signal setup regression missing {marker}")

read_start = compat_source.index("int sigpipe_read()")
read_end = compat_source.index("\n}", read_start) + 2
read_fn = compat_source[read_start:read_end]
require("pptpd_sigpipe_read_event(sigpipe[0], &signum, read)" in read_fn,
        "signal pipe reads must validate complete records and retry EINTR")
manager_read = manager_source.index("int signum = sigpipe_read();")
manager_read_end = manager_source.index("if (FD_ISSET(hostSocket", manager_read)
require("else if (signum < 0)" in manager_source[manager_read:manager_read_end] and
        "return pptpd_manager_error_status(saved_errno);" in
        manager_source[manager_read:manager_read_end],
        "manager must return a signal-pipe failure to daemon cleanup")
ctrl_read = source.index("int signum = sigpipe_read();")
ctrl_read_end = source.index("/* detect startup of pppd */", ctrl_read)
require("if (signum < 0)" in source[ctrl_read:ctrl_read_end] and
        "goto leave_clear_call;" in source[ctrl_read:ctrl_read_end],
        "control child must tear down on signal-pipe failure")

require("manager_status = pptp_manager(argc, argv);" in pptpd_source and
        "return manager_status < 0 ? 1 : 0;" in pptpd_source,
        "daemon main must propagate fatal manager errors")
manager_start = manager_source.index("int pptp_manager(")
manager_end = manager_source.index("/*\n * Author: Kevin Thayer", manager_start)
manager_function = manager_source[manager_start:manager_end]
require("exit(-1)" not in manager_function,
        "manager failures must return through daemon-owned child cleanup")
require(manager_function.count("pptpd_manager_error_status(") == 7,
        "all fatal manager and signal-pipe read errors must use the errno-preserving return policy")
require("pptpd_manager_error_status" in manager_policy and
        "saved_errno > 0 ? saved_errno : EIO" in manager_policy,
        "manager error policy must preserve errno and supply a deterministic fallback")
require("test_manager_errors_return_to_daemon_cleanup" in manager_test and
        "pptpd_manager_error_status(EADDRINUSE)" in manager_test and
        "pptpd_manager_error_status(0)" in manager_test,
        "manager error return policy regression must cover primary errno and fallback")
manager_main = pptpd_source.index("manager_status = pptp_manager(argc, argv);")
bcrelay_cleanup = pptpd_source.index("kill(bcrelayfork, SIGTERM);", manager_main)
require(manager_main < bcrelay_cleanup <
        pptpd_source.index("return manager_status < 0 ? 1 : 0;", manager_main),
        "manager failures must reach BCrelay cleanup before daemon exit")

for marker in ("pptpd_sigpipe_read_event", "bytes != (ssize_t)sizeof(*signum)",
               "bytes == 0 ? EPIPE : EIO", "read_errno == EINTR"):
    require(marker in sigpipe_policy, f"signal read policy missing {marker}")
for marker in ("test_pipe_read_returns_exact_signal", "test_pipe_read_retries_eintr",
               "test_pipe_read_propagates_errno",
               "test_pipe_read_rejects_eof_and_short_records",
               "test_pipe_read_rejects_invalid_arguments"):
    require(marker in sigpipe_test, f"signal read regression missing {marker}")

for marker in ("F_GETFD", "F_SETFD", "FD_CLOEXEC", "F_GETFL", "F_SETFL"):
    require(marker in sigpipe_policy, f"descriptor configuration policy missing {marker}")
for marker in ("test_pipe_descriptor_flags_are_preserved",
               "test_pipe_descriptor_configuration_stops_on_fcntl_failure",
               "test_invalid_pipe_descriptor_is_rejected"):
    require(marker in sigpipe_test, f"descriptor setup regression missing {marker}")


childwait_manager_source = open(
    "trunk/user/poptop/pptpd-1.4.0/pptpmanager.c"
).read()
childwait_ctrl_source = open(
    "trunk/user/poptop/pptpd-1.4.0/pptpctrl.c"
).read()
childwait_policy_source = open(
    "trunk/user/poptop/pptpd-1.4.0/pptpd_wait_policy.h"
).read()
childwait_tests = open(
    "trunk/user/poptop/pptpd-1.4.0/tests/pptpd_manager_cleanup_policy_test.c"
).read()
childwait_runner = open(
    "trunk/user/poptop/pptpd-1.4.0/tests/pptp_select_fd_policy.sh"
).read()
childwait_workflow = open(".github/workflows/poptop-control-select.yml").read()

childwait_reaper = childwait_manager_source.split(
    "static void sigchld_responder(int sig)", 1
)[1].split("\n}\n", 1)[0]
assert "pptpd_waitpid_retry(-1, &status, WNOHANG, waitpid)" in childwait_reaper
assert "waitpid(-1, &status, WNOHANG)" not in childwait_reaper
childwait_ctrl_reaper = childwait_ctrl_source.split(
    'syslog(LOG_DEBUG, "CTRL: Reaping child PPP[%i]", pppfork)', 1
)[1]
assert "pptpd_wait_for_child(pppfork, NULL, waitpid)" in childwait_ctrl_reaper
assert "while (waited < 0 && errno == EINTR)" in childwait_policy_source
assert "if (waited != child)" in childwait_policy_source
for childwait_marker in (
    "test_nonblocking_reaper_retries_eintr",
    "test_exact_control_child_wait_retries_eintr",
    "test_exact_control_child_wait_preserves_terminal_error",
    "test_exact_control_child_wait_rejects_wrong_result",
    "test_wait_policy_rejects_missing_function_and_invalid_child",
):
    assert childwait_marker in childwait_tests, childwait_marker
assert '"$SCRIPT_DIR/pptpd_manager_cleanup_policy_test.c"' in childwait_runner
assert '"$TMP_DIR/pptpd-manager-cleanup-policy"' in childwait_runner
assert childwait_workflow.count(
    '"trunk/user/poptop/pptpd-1.4.0/pptpd_wait_policy.h"'
) == 2

print("PoPToP signal-pipe/select/child-wait and XY-C1 integration: PASS")
