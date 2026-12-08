#!/usr/bin/env python3
"""Prove Ralink IAPP termination signals only request main-loop cleanup."""

from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/ralinkiappd/src/rtmpiapp.c").read_text(encoding="utf-8")
HEADER = (ROOT / "trunk/user/ralinkiappd/src/rtmpiapp.h").read_text(encoding="utf-8")
POLICY = (ROOT / "trunk/user/ralinkiappd/src/iapp_signal_policy.h").read_text(encoding="utf-8")
TEST = (ROOT / "trunk/user/ralinkiappd/tests/iapp_signal_policy_test.c").read_text(encoding="utf-8")
RUNNER = (ROOT / "scripts/test_ralinkiappd_signal_safety.sh").read_text(encoding="utf-8")
WORKFLOW = (ROOT / ".github/workflows/ralinkiappd-signal-safety.yml").read_text(encoding="utf-8")


def function_body(text: str, signature: str) -> str:
    start = text.rfind(signature)
    if start < 0:
        raise AssertionError("missing function: " + signature)
    opening = text.find("{", start)
    if opening < 0:
        raise AssertionError("missing function body: " + signature)
    depth = 0
    for position in range(opening, len(text)):
        if text[position] == "{":
            depth += 1
        elif text[position] == "}":
            depth -= 1
            if depth == 0:
                return text[opening + 1:position]
    raise AssertionError("unterminated function: " + signature)


handler = function_body(SOURCE, "static VOID IAPP_TerminateHandle(")
compact_handler = re.sub(r"\s+", " ", handler).strip()
assert compact_handler == (
    "(void)Sig; /* Only write the signal-safe flag; the main loop performs "
    "cleanup. */ IAPP_Ctrl_Block.FlgIsTerminated = 1;"
), compact_handler
assert "IAPP_SocketClose" not in handler
assert "DBGPRINT" not in handler
assert "iapp_signal_flag_t\tFlgIsTerminated" in HEADER
assert "typedef volatile sig_atomic_t iapp_signal_flag_t;" in POLICY

task = function_body(SOURCE, "VOID IAPP_Task(")
start = task.index("IAPP_Start(pCtrlBK);")
cleanup = task.find("IAPP_SocketClose(pCtrlBK);", start)
assert cleanup > start, "socket cleanup must run after the event loop in main context"

mac_lookup = task.index("if (mt_iapp_get_wifi_iface_mac(pCtrlBK) == FALSE)")
mac_lookup_end = task.index("/* init signal functions", mac_lookup)
mac_lookup_failure = task[mac_lookup:mac_lookup_end]
socket_open = task.index("if (IAPP_SocketOpen(pCtrlBK) == FALSE)")
assert socket_open < mac_lookup, "MAC discovery must follow successful socket initialization"
assert "IAPP_SocketClose(pCtrlBK);" in mac_lookup_failure, (
    "failed post-open MAC discovery must release acquired sockets and pipes"
)
assert mac_lookup_failure.index("IAPP_SocketClose(pCtrlBK);") < mac_lookup_failure.index(
    "goto label_err;"
), "startup cleanup must precede the early return"
init = task.find("pCtrlBK->FlgIsTerminated = 0;")
sigint = task.find("signal(SIGINT,")
sigterm = task.find("signal(SIGTERM,")
assert init >= 0 and sigint > init and sigterm > init, (
    "termination flag must be initialized before installing handlers"
)
event_loop = function_body(SOURCE, "static VOID IAPP_Start(")
assert "FlgIsTerminated = 0" not in event_loop, (
    "event-loop startup must not erase a termination signal received during setup"
)

for token in (
    "#include <stddef.h>",
    "struct sigaction action",
    "action.sa_handler = request_termination",
    "sigaction(SIGUSR1, &action, NULL)",
    "raise(SIGUSR1)",
    "termination_requested == 1",
):
    assert token in TEST, token
assert "-std=gnu89 -Wall -Wextra -Werror" in RUNNER
assert "-fsanitize=address,undefined" in RUNNER
assert "iapp_signal_policy_test.c" in RUNNER
for path in (
    "trunk/user/ralinkiappd/src/rtmpiapp.c",
    "trunk/user/ralinkiappd/src/rtmpiapp.h",
    "trunk/user/ralinkiappd/src/iapp_signal_policy.h",
    "trunk/user/ralinkiappd/tests/iapp_signal_policy_test.c",
    "scripts/test_ralinkiappd_signal_safety.sh",
    "scripts/check_ralinkiappd_signal_safety.py",
):
    assert path in WORKFLOW, path
print("Ralink IAPP signal-safe termination and deferred cleanup: PASS")
