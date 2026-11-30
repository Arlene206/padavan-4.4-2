#!/usr/bin/env python3
"""Pin full PID-file writes through UDPXY's bounded write-all helper."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "trunk/user/udpxy/src/util.c"
TEST = ROOT / "trunk/user/udpxy/src/test/udpxy_pidfile_write.c"

source = SOURCE.read_text(encoding="utf-8")
test = TEST.read_text(encoding="utf-8")
start = source.index("make_pidfile( const char* fpath")
end = source.index("/* write path to application's pidfile", start)
body = source[start:end]

assert "write_buf( fd, buf, n, NULL )" in body
assert "nwr = write( fd, buf, n );" not in body
assert "if( (ssize_t)n != nwr )" in body
for token in (
    "udpxy_test_write",
    "pwrite(fd, buffer, chunk, write_offset)",
    "write_calls == 2",
    "make_pidfile(path, (pid_t)123456, NULL)",
    "int\\nwould_block(int err)",
    "int\\nno_fault(int err)",
    "UDPXY pid-file short-write completion regression: PASS",
):
    assert token in test, token

print("UDPXY pid-file write-all source contract: PASS")
