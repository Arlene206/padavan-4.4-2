#!/usr/bin/env python3
"""Enforce complete RFC 4795 unicast LLMNR over TCP handling."""

from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/wsdd2/src/llmnr.c").read_text()
POLICY = (ROOT / "trunk/user/wsdd2/src/llmnr_tcp_policy.h").read_text()
TEST = (ROOT / "trunk/user/wsdd2/src/tests/llmnr_tcp_policy_test.c").read_text()
RUNNER = (ROOT / "scripts/test_wsdd2_llmnr_tcp.sh").read_text()
WORKFLOW = (ROOT / ".github/workflows/wsdd2-llmnr-tcp-regression.yml").read_text()
XY_WORKFLOW = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()


def compact(value):
    return re.sub(r"\s+", " ", value).strip()


def function_body(source, signature):
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 0
    for pos in range(brace, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[brace + 1:pos]
    raise AssertionError("unterminated function: " + signature)


assert '#include "llmnr_tcp_policy.h"' in SOURCE
assert "if (ep->type == SOCK_STREAM)" in function_body(SOURCE, "int llmnr_recv(")
tcp_recv = function_body(SOURCE, "static int llmnr_recv_tcp(")
assert "accept(ep->sock" in tcp_recv
assert "llmnr_tcp_read_frame(client_fd" in compact(tcp_recv)
assert "wsd_http_deadline_after_ms" in tcp_recv
assert "LLMNR_TCP_REQUEST_TIMEOUT_MS" in tcp_recv
assert "SO_SNDTIMEO" in tcp_recv
assert "close(client_fd);" in tcp_recv
assert "llmnr_tcp_set_hop_limit(ep->sock, ep->family)" in function_body(
    SOURCE, "int llmnr_init("
)
assert "IP_TTL" in SOURCE and "IPV6_UNICAST_HOPS" in SOURCE

sender = function_body(SOURCE, "static int llmnr_send_response(")
assert "llmnr_tcp_send_frame(tcp_fd, out, response_len, send)" in compact(sender)
assert "if (tcp_fd >= 0)" in sender
receiver = function_body(SOURCE, "int llmnr_recv(")
assert "MSG_TRUNC" in receiver
assert "if (len > (ssize_t)(sizeof(buf) - 1))" in compact(receiver)
assert "llmnr_send_response(ep, &sa, buf, (size_t)len, name, -1)" in compact(receiver)

policy = compact(POLICY)
for token in (
    "LLMNR_TCP_PREFIX_LENGTH 2U",
    "LLMNR_TCP_MIN_PACKET_LENGTH 17U",
    "LLMNR_TCP_MAX_PACKET_LENGTH 65535U",
    "decoded < LLMNR_TCP_MIN_PACKET_LENGTH",
    "decoded > capacity",
    "wsd_http_read_exact_until",
    "wsd_stream_send_all",
    "free(body)",
):
    assert token in policy, token

for token in (
    "test_prefix_boundaries",
    "test_fragmented_frame_read",
    "test_incomplete_frame_fails_closed",
    "test_invalid_prefix_is_rejected_without_body_read",
    "test_slow_trickle_cannot_extend_absolute_deadline",
    "test_send_frame_uses_dns_length_prefix",
):
    assert token in TEST, token

assert "-std=gnu99 -Wall -Wextra -Werror" in RUNNER
assert "-fsanitize=address,undefined" in RUNNER
assert "check_wsdd2_llmnr_tcp.py" in RUNNER
for path in (
    ".github/workflows/wsdd2-llmnr-tcp-regression.yml",
    "trunk/user/wsdd2/src/llmnr.c",
    "trunk/user/wsdd2/src/llmnr_tcp_policy.h",
    "trunk/user/wsdd2/src/wsd_http_header_policy.h",
    "trunk/user/wsdd2/src/wsd_stream_send_policy.h",
    "trunk/user/wsdd2/src/tests/llmnr_tcp_policy_test.c",
    "scripts/test_wsdd2_llmnr_tcp.sh",
    "scripts/check_wsdd2_llmnr_tcp.py",
):
    assert path in WORKFLOW, path
assert 'trunk/user/wsdd2/**' in XY_WORKFLOW
assert "scripts/test_wsdd2_llmnr_tcp.sh" in XY_WORKFLOW
assert "scripts/check_wsdd2_llmnr_tcp.py" in XY_WORKFLOW
print("wsdd2 RFC 4795 unicast LLMNR/TCP source contract: PASS")
