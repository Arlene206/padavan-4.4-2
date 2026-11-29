#!/usr/bin/env python3
"""Guard the bounded smbpasswd child wait and exact-child cleanup contract."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
src_dir = ROOT / "trunk/user/rc/src"
source = (src_dir / "services_stor.c").read_text()
policy = (src_dir / "samba_child_wait_policy.h").read_text()
test = (src_dir / "tests/samba_child_wait_policy.c").read_text()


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


def require(condition: bool, message: str) -> None:
    if not condition:
        raise AssertionError(message)


try:
    require('#include "samba_child_wait_policy.h"' in source,
            "services_stor.c must include the child-wait policy")
    run = body(source, "samba_run_smbpasswd(const char *passdb_path,")
    wait_adapter = body(source, "samba_wait_smbpasswd_child(pid_t child,")
    waitpid_adapter = body(source, "samba_smbpasswd_waitpid(pid_t child,")
    kill_adapter = body(source, "samba_smbpasswd_kill(pid_t child,")
    mask_adapter = body(source, "samba_smbpasswd_sigprocmask(int how,")

    require("samba_wait_smbpasswd_child(child, &status)" in run,
            "smbpasswd must use the bounded exact-child wait helper")
    require("waitpid(" not in run,
            "smbpasswd caller must not retain a raw waitpid retry loop")
    require("samba_child_wait_for_exit(child, status, &ops, NULL)" in wait_adapter,
            "production wait adapter must use the tested wait policy")
    require("return waitpid(child, status, options);" in waitpid_adapter,
            "waitpid policy callback must call the kernel wait operation")
    require("return kill(child, signal_number);" in kill_adapter,
            "child termination must target only the exact child PID")
    require("return sigprocmask(how, set, old_set);" in mask_adapter,
            "signal-mask adapter must preserve the real process signal mask")

    wait_policy = body(policy, "samba_child_wait_for_exit(")
    require("rc_io_retry_on_eintr(errno, &interruptions)" in wait_policy,
            "initial child wait must use the shared bounded EINTR budget")
    require("SIG_BLOCK" in wait_policy and "SIG_SETMASK" in wait_policy,
            "final kill/reap window must restore the caller signal mask")
    require("waitpid_fn(child, status, WNOHANG, context)" in wait_policy,
            "must fence already-reaped child PIDs before signalling")
    require("ops->kill_fn(child, SIGKILL, context)" in wait_policy,
            "retry exhaustion must terminate the still-live exact child")
    require("Reaping is mandatory" in wait_policy,
            "transaction rollback must be fenced by child reaping")
    require("while (waited < 0 && errno == EINTR)" in wait_policy,
            "the final child reap must tolerate signal interruption")

    require("test_wait_retries_below_limit" in test,
            "regression must exercise ordinary EINTR retries")
    require("test_wait_exhaustion_kills_and_reaps_exact_child" in test,
            "regression must verify over-budget child termination and reaping")
    require("test_non_eintr_wait_error_does_not_kill_an_unowned_process" in test,
            "regression must reject signalling an unrelated PID")
    require("WTERMSIG(status) == SIGKILL" in test and
            "waitpid(child, &status, WNOHANG) == -1" in test,
            "regression must verify SIGKILL status and no leftover zombie")

    print("Samba smbpasswd bounded child wait and exact reap contract: PASS")
except AssertionError as exc:
    print("Samba child-wait source contract: FAIL: " + str(exc), file=sys.stderr)
    raise SystemExit(1)
