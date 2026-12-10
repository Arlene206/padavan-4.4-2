#!/usr/bin/env python3
"""Pin fail-closed status page generation and complete-send behavior."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "trunk/user/udpxy/src/udpxy.c"
HEADER = ROOT / "trunk/user/udpxy/src/udpxy_http_send_policy.h"
TEST = ROOT / "trunk/user/udpxy/src/test/udpxy_http_send_policy.c"

source = SOURCE.read_text(encoding="utf-8")
header = HEADER.read_text(encoding="utf-8")
test = TEST.read_text(encoding="utf-8")

assert "udpxy_http_status_page_ready" in header
assert "page_length <= capacity" in header
assert "#define UDPXY_HTTP_SEND_EINTR_RETRY_LIMIT 8U" in header
assert "eintr_retries >= UDPXY_HTTP_SEND_EINTR_RETRY_LIMIT" in header
assert "test_repeated_eintr_is_bounded" in test

for token in (
    "test_status_page_generation_gate",
    "udpxy_http_status_page_ready(0, 17U, 16U)",
    "UDPXY HTTP status page send gate regression: PASS",
):
    assert token in test

start = source.index("report_status( int sockfd")
end = source.index("/* process command within a request", start)
body = source[start:end]
assert "memset(buf, 0, bufsz)" in body
assert "memset( buf, 0, sizeof(bufsz) )" not in body
assert "udpxy_http_status_page_ready(rc, nlen, bufsz)" in body
assert body.index("udpxy_http_status_page_ready") < body.index("udpxy_http_send_all_with")
assert "udpxy_http_send_all_with(sockfd, buf, nlen" in body
assert "send( sockfd, buf" not in body
assert "bufsz > (size_t)-1 - BYTES_PER_CLI - tail_len" in body

print("UDPXY status-page fail-closed/send source contract: PASS")
