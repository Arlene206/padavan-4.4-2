#!/usr/bin/env python3
"""Verify PoPToP control-child signal descriptors are included in select()."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE_PATH = ROOT / "trunk/user/poptop/pptpd-1.4.0/pptpctrl.c"
POLICY_PATH = ROOT / "trunk/user/poptop/pptpd-1.4.0/pptp_select_fd_policy.h"
TEST_PATH = ROOT / "trunk/user/poptop/pptpd-1.4.0/tests/pptp_select_fd_policy_test.c"
TEST_RUNNER_PATH = ROOT / "trunk/user/poptop/pptpd-1.4.0/tests/pptp_select_fd_policy.sh"
WORKFLOW_PATH = ROOT / ".github/workflows/poptop-control-select.yml"
XY_WORKFLOW_PATH = ROOT / ".github/workflows/xy-c1-firmware-validation.yml"

source = SOURCE_PATH.read_text()
policy = POLICY_PATH.read_text()
test = TEST_PATH.read_text()
test_runner = TEST_RUNNER_PATH.read_text()
workflow = WORKFLOW_PATH.read_text()
xy_workflow = XY_WORKFLOW_PATH.read_text()


def require(condition: bool, message: str) -> None:
    if not condition:
        raise SystemExit(f"PoPToP control select contract: FAIL: {message}")


main_start = source.index("int main(int argc, char **argv)")
main_end = source.index("/*\\n * Local functions only below\\n */", main_start)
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

print("PoPToP signal-pipe/select and XY-C1 integration: PASS")
