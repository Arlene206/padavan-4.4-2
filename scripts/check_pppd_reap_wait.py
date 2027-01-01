#!/usr/bin/env python3
"""Guard bounded PPPD child-reap waits and deferred SIGCHLD retry."""
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
base = ROOT / "trunk/user/pppd/ppp-2.4.7/pppd"
source = (base / "main.c").read_text()
policy = (base / "pppd_wait_retry_policy.h").read_text()
child_policy = (base / "pppd_child_registry_policy.h").read_text()
child_test = (base / "tests/pppd_child_registry_policy.c").read_text()
pppd_header = (base / "pppd.h").read_text()
test = (base / "tests/pppd_wait_retry_policy.c").read_text()
winbind_source = (base / "plugins/winbind.c").read_text()
pptp_source = (base / "plugins/pptp/pptp.c").read_text()


def body(text: str, marker: str) -> str:
    start = text.find(marker)
    if start < 0:
        raise AssertionError("missing function: " + marker)
    brace = text.find("{", start)
    if brace < 0:
        raise AssertionError("missing body: " + marker)
    depth = 0
    for pos in range(brace, len(text)):
        if text[pos] == "{":
            depth += 1
        elif text[pos] == "}":
            depth -= 1
            if depth == 0:
                return text[brace + 1:pos]
    raise AssertionError("unterminated function: " + marker)


def c_code_without_literals_and_comments(text: str) -> str:
    """Mask C comments and string/character literals before matching calls."""
    token = re.compile(
        r'"(?:\\.|[^"\\])*"|'
        r"'(?:\\.|[^'\\])*'|"
        r"/\*.*?\*/|//[^\r\n]*",
        re.DOTALL,
    )
    return token.sub(
        lambda match: "\n" * match.group(0).count("\n"),
        text,
    )


def require(condition: bool, message: str) -> None:
    if not condition:
        raise AssertionError(message)


try:
    require('#include "pppd_wait_retry_policy.h"' in source,
            "pppd main must include the tested wait retry policy")
    require('#include "pppd_child_registry_policy.h"' in source,
            "pppd main must include the child registry OOM recovery policy")
    require("int record_child __P((" in pppd_header,
            "record_child must report child registry allocation failure to callers")
    record_child = body(source, "record_child(pid, prog, done, arg, killable)")
    require(record_child.index("malloc(sizeof(struct subprocess))") <
            record_child.index("++n_children") and
            "pppd_child_registry_terminate_untracked(pid" in record_child and
            "return -1;" in record_child and
            "children = chp;" in record_child,
            "record_child must count only successful allocations and terminate an untracked child on OOM")
    require("SIGKILL" in child_policy and
            "pppd_waitpid_with_retry(child, &status, 0" in child_policy and
            "errno == ESRCH" in child_policy and
            "errno == ECHILD" in child_policy,
            "child registry OOM recovery must kill and reap the exact child with bounded waits")
    require("static int pppd_kill_kernel_call" in source and
            "return kill(child, signal_number);" in
            body(source, "static int" + chr(10) + "pppd_kill_kernel_call(pid_t child,"),
            "PPPD must route child termination through its production kill adapter")
    device_script = body(source, "device_script(program, in, out, dont_wait)")
    run_program = body(source, "run_program(prog, args, must_exist, done, arg, wait)")
    reaper = body(source, "static int\nreap_kids()")
    adapter = body(source, "static pid_t\npppd_waitpid_kernel_call(pid_t child,")
    retry_timeout = body(source, "reap_kids_retry(arg)")
    winbind = body(winbind_source, "unsigned int run_ntlm_auth(")
    pptp_wait = body(pptp_source,
        "static int open_callmgr(int call_id,struct in_addr inetaddr, char *phonenr,int window)\n{")
    pptp_adapter = body(pptp_source, "static pid_t\npptp_waitpid_call(")

    require("pppd_waitpid_with_retry(pid, &status, 0" in device_script,
            "device scripts must use the bounded exact-child wait wrapper")
    require("waitpid(" not in device_script,
            "device scripts must not retain a raw unbounded waitpid call")
    require("if (record_child(pid, program, NULL, NULL, 1) != 0)" in device_script and
            "--conn_running;" in device_script and
            "forget_child(pid, status)" in device_script,
            "device_script must unwind connection accounting when registry allocation fails")

    require("pppd_waitpid_with_retry(pid, &status, 0" in run_program,
            "synchronous run_program calls must use the bounded exact-child wait wrapper")
    require("waitpid(" not in run_program,
            "run_program must not retain a raw unbounded waitpid call")
    require("if (record_child(pid, prog, done, arg, 0) != 0)" in run_program and
            "return -1;" in run_program and
            "forget_child(pid, status)" in run_program,
            "run_program must fail after an untracked child is terminated")

    require(source.count("waitpid(") == 1,
            "main.c may call waitpid directly only inside its syscall adapter")

    require("pppd_waitpid_with_retry(-1, &status, WNOHANG" in reaper,
            "reaper must use the bounded nonblocking wait wrapper")
    require("waitpid(" not in reaper,
            "reaper must not retain a raw unbounded waitpid call")
    require("if (errno == EINTR)" in reaper and
            "if (!got_sigchld)" in reaper and
            "TIMEOUT(reap_kids_retry, NULL, 1)" in reaper,
            "EINTR exhaustion must schedule a delayed retry if no new SIGCHLD arrived")
    require("got_sigchld = 1" in retry_timeout,
            "delayed retry callback must re-arm mainline child reaping")
    require("return waitpid(child, status, options);" in adapter,
            "production adapter must call the exact system waitpid operation")
    require("if (record_child(forkret, ntlm_auth, NULL, NULL, 0) != 0)" in winbind,
            "WINBIND helper must reject a child that could not enter the central registry")
    parent_path = winbind[winbind.index("/* parent */"):]
    failed_start = parent_path.index("if (record_child(")
    failed_end = parent_path.index("return NOT_AUTHENTICATED;", failed_start)
    failed_registration = parent_path[failed_start:failed_end]
    require(all("close(" + fd + ");" in failed_registration for fd in (
                "child_out[0]", "child_out[1]", "child_in[0]", "child_in[1]")) and
            "return NOT_AUTHENTICATED;" in parent_path[failed_end:],
            "WINBIND must close all pipe ends and fail authentication when child registration fails")
    require("wait(" not in winbind and "waitpid(" not in winbind,
            "WINBIND must not reap arbitrary pppd children with wait()/waitpid()")
    require('#include "../../pppd_wait_retry_policy.h"' in pptp_source,
            "PPTP plugin must use pppd's shared bounded wait policy")
    pptp_wait_code = c_code_without_literals_and_comments(pptp_wait)
    require(re.search(r"\bwaitpid\s*\(", pptp_wait_code) is None,
            "PPTP call manager must not directly call waitpid")
    require("pppd_waitpid_with_retry(" in pptp_wait_code,
            "PPTP call manager must use the bounded exact-child wait wrapper")
    require(re.search(r"\bwaitpid\s*\(", c_code_without_literals_and_comments(
                'error("Call manager waitpid(%d) failed");')) is None,
            "C string literals must not be interpreted as syscall calls")
    require(re.search(r"\bwaitpid\s*\(", c_code_without_literals_and_comments(
                "waitpid(pid, &status, 0);")) is not None,
            "actual C waitpid calls must remain detectable")
    require("if (wait_result != pid)" in pptp_wait and
            pptp_wait.index("if (wait_result != pid)") < pptp_wait.index("WIFEXITED(status)"),
            "PPTP must validate wait success before examining child status")
    require("return waitpid(child, status, options);" in pptp_adapter,
            "PPTP adapter must call the exact system waitpid operation")
    require("test_exact_child_wait_forwards_pid_and_blocking_options" in test,
            "PPPD regression must verify exact target PID and blocking options")

    require("PPPD_WAIT_MAX_EINTR_RETRIES 8U" in policy,
            "wait retry policy must retain its bounded interruption budget")
    require("interruptions >= PPPD_WAIT_MAX_EINTR_RETRIES" in policy,
            "wait retry policy must stop after the configured budget")

    for name in (
        "test_retries_through_the_configured_budget",
        "test_exhaustion_returns_eintr_without_spinning_forever",
        "test_non_interrupt_error_is_not_retried",
        "test_no_ready_child_is_returned_without_retry",
        "test_missing_callback_is_rejected",
    ):
        require(name in test, "missing regression case: " + name)

    require("fake.calls == PPPD_WAIT_MAX_EINTR_RETRIES + 1U" in test,
            "regression must pin the exact maximum number of waitpid calls")

    for name in (
        "test_kill_and_exact_wait_retry_eintr",
        "test_esrch_and_echild_mean_child_is_already_gone",
        "test_kill_failure_does_not_wait_on_a_live_child",
        "test_wait_error_is_preserved",
        "test_wait_eintr_budget_is_bounded",
        "test_kill_eintr_budget_is_bounded",
        "test_unexpected_wait_pid_is_rejected",
        "test_invalid_arguments_are_rejected",
    ):
        require(name in child_test, "missing child-registry regression case: " + name)
    print("PPPD SIGCHLD bounded child-reap source contract: PASS")
except AssertionError as exc:
    print("PPPD child-reap source contract: FAIL: " + str(exc), file=sys.stderr)
    raise SystemExit(1)
