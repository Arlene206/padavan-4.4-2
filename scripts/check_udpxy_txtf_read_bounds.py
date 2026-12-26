#!/usr/bin/env python3
"""Pin the remaining-capacity bound in UDPXY txtf_read()."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "trunk/user/udpxy/src/util.c"
TEST = ROOT / "trunk/user/udpxy/src/test/udpxy_txtf_read_bounds.c"

source = SOURCE.read_text(encoding="utf-8")
test = TEST.read_text(encoding="utf-8")
start = source.index("txtf_read (const char* fpath, char* dst, size_t maxlen, FILE* log)")
end = source.index("/* make current process run as a daemon", start)
body = source[start:end]

assert "n = read (fd, p, left);" in body
assert "n = read (fd, p, maxlen - 1);" not in body
assert "left -= (size_t)n;" in body
assert "*p = '\\0';" in body
for token in (
    "assert(count == 7)",
    "assert(count == 4)",
    "memcpy(buffer, \"abc\", 3)",
    "memcpy(buffer, \"defg\", 4)",
    "destination[7] == '\\0'",
    "UDPXY text-file short-read destination bounds regression: PASS",
):
    assert token in test, token

print("UDPXY txtf_read remaining-capacity source contract: PASS")
