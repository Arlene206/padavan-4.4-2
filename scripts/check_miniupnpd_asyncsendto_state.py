#!/usr/bin/env python3
"""Bind async-send scheduling and queued packet states to one enum type."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BASE = ROOT / "trunk/user/miniupnpd/miniupnpd-2.x"
SOURCE = (BASE / "asyncsendto.c").read_text()
HEADER = (BASE / "asyncsendto_state_policy.h").read_text()
TEST = (BASE / "tests/asyncsendto_state_policy_test.c").read_text()


def function_body(source: str, signature: str) -> str:
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 0
    for index in range(brace, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[start:index + 1]
    raise AssertionError("unterminated function: " + signature)


struct_start = SOURCE.index("struct scheduled_send {")
struct_end = SOURCE.index("\n};", struct_start)
queued_struct = SOURCE[struct_start:struct_end]
schedule = function_body(
    SOURCE,
    "sendto_schedule2(int sockfd, const void *buf, size_t len, int flags,",
)
get_fds = function_body(
    SOURCE,
    "int get_sendto_fds(fd_set * writefds, int * max_fd, const struct timeval * now)",
)
try_send = function_body(SOURCE, "int try_sendto(fd_set * writefds)")

assert '#include "asyncsendto_state_policy.h"' in SOURCE
assert "enum miniupnpd_asyncsendto_state state;" in queued_struct
assert "enum miniupnpd_asyncsendto_state state;" in schedule
assert "enum {ESCHEDULED=1, EWAITREADY=2, ESENDNOW=3}" not in SOURCE
assert "enum {ESCHEDULED, EWAITREADY, ESENDNOW}" not in SOURCE
assert "elt->state = state;" in schedule

for state in (
    "MINIUPNPD_ASYNCSENDTO_SCHEDULED",
    "MINIUPNPD_ASYNCSENDTO_WAIT_READY",
    "MINIUPNPD_ASYNCSENDTO_SEND_NOW",
):
    assert state in HEADER
    assert state in SOURCE

assert "elt->state == MINIUPNPD_ASYNCSENDTO_WAIT_READY" in get_fds
assert "elt->state = MINIUPNPD_ASYNCSENDTO_SEND_NOW;" in get_fds
assert "elt->state == MINIUPNPD_ASYNCSENDTO_SEND_NOW" in try_send
assert "elt->state == MINIUPNPD_ASYNCSENDTO_WAIT_READY" in try_send
assert "elt->state = MINIUPNPD_ASYNCSENDTO_SEND_NOW;" in try_send
assert "elt->state = MINIUPNPD_ASYNCSENDTO_WAIT_READY;" in try_send

for value in (1, 2, 3):
    assert f"assert((int)queued.state == {value});" in TEST

print("MiniUPnP async-send queued retry-state contract: PASS")
