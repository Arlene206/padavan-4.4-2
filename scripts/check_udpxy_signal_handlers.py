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
print("UDPXY signal-handler async-safety source contract: PASS")
