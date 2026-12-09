#!/usr/bin/env python3
"""Ensure UDPXY asynchronous signal handlers only set sig_atomic_t flags."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
source = (ROOT / "trunk/user/udpxy/src/udpxy.c").read_text(encoding="utf-8")

def handler_body(name):
    start = source.index(name + "(")
    opening = source.index("{", start)
    closing = source.index("}", opening)
    return source[opening + 1:closing]

for name, flag in (("handle_quitsigs", "g_quit"),
                   ("handle_sigchld", "g_childexit")):
    body = handler_body(name)
    assert flag + " = (sig_atomic_t)1;" in body
    for forbidden in (
        "TRACE(", "tmfprintf(", "tmfputs(", "mperror(",
        "fprintf(", "printf(", "syslog(", "malloc(", "free(",
        "open(", "close(", "write(", "read(",
    ):
        assert forbidden not in body, (name, forbidden)

assert "extern volatile sig_atomic_t g_quit;" in source
assert "static volatile sig_atomic_t g_childexit = 0;" in source

# Signal sets must be initialized successfully before being passed to the kernel.
relay_start = source.index("static int\nrelay_traffic(")
relay_open = source.index("{", relay_start)
relay_depth = 0
for pos in range(relay_open, len(source)):
    if source[pos] == "{":
        relay_depth += 1
    elif source[pos] == "}":
        relay_depth -= 1
        if relay_depth == 0:
            relay_body = source[relay_open + 1:pos]
            break
assert "if (sigemptyset (&ubset) < 0 ||" in relay_body
for signal_name in ("SIGINT", "SIGQUIT", "SIGTERM"):
    assert f"sigaddset (&ubset, {signal_name}) < 0" in relay_body
assert relay_body.index("sigaddset (&ubset, SIGTERM) < 0") < relay_body.index(
    "rc = sigprocmask (SIG_UNBLOCK, &ubset, NULL);"
)
for action_name in ("qact", "iact", "cact"):
    assert f"if (sigemptyset(&{action_name}.sa_mask) < 0)" in source
print("UDPXY signal-handler async-safety source contract: PASS")
