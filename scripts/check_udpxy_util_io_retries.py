#!/usr/bin/env python3
"""Pin bounded EINTR handling in UDPXY utility read/write helpers."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "trunk/user/udpxy/src/util.c"
HEADER = ROOT / "trunk/user/udpxy/src/udpxy_io_retry_policy.h"
TEST = ROOT / "trunk/user/udpxy/src/test/udpxy_io_retry_policy.c"

source = SOURCE.read_text(encoding="utf-8")
header = HEADER.read_text(encoding="utf-8")
test = TEST.read_text(encoding="utf-8")

assert "#define UDPXY_IO_EINTR_RETRY_LIMIT 8U" in header
assert "error_code != EINTR" in header
assert "if (retry_count)" in header
for token in (
    "UDPXY_IO_EINTR_RETRY_LIMIT",
    "test_consecutive_eintr_limit",
    "test_progress_and_non_eintr_reset",
    "UDPXY utility I/O bounded EINTR retry policy: PASS",
):
    assert token in test

ranges = (
    ("save_buffer(", "/* read text file into a buffer"),
    ("txtf_read (", "/* make current process run as a daemon"),
    ("write_buf(", "/* read data chunk of designated size"),
    ("read_buf(", "/* output hex dump of a memory fragment"),
)
for start_token, end_token in ranges:
    start = source.index(start_token)
    end = source.index(end_token, start)
    body = source[start:end]
    assert "udpxy_io_retry_on_error" in body, start_token
    assert "udpxy_io_retry_progress" in body, start_token

print("UDPXY utility bounded EINTR source contract: PASS")
