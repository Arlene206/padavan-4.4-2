#!/usr/bin/env python3
"""Pin cleanup of valid pid-file descriptors including descriptor zero."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "trunk/user/udpxy/src/util.c"
HEADER = ROOT / "trunk/user/udpxy/src/udpxy_pidfile_policy.h"
TEST = ROOT / "trunk/user/udpxy/src/test/udpxy_pidfile_policy.c"

source = SOURCE.read_text(encoding="utf-8")
header = HEADER.read_text(encoding="utf-8")
test = TEST.read_text(encoding="utf-8")

assert "return status != 0 && fd >= 0;" in header
assert "udpxy_pidfile_close_on_error(rc, fd)" in source
assert "0 != rc) && (fd > 0" not in source
path_start = source.index("set_pidfile( const char* appname")
path_end = source.index("/*", path_start)
path_body = source[path_start:path_end]
assert "if (!appname || !buf || !len)" in path_body
assert "udpxy_pidfile_path_fits(n, len)" in path_body
assert "buf[len - 1]" not in path_body
assert "udpxy_pidfile_path_fits(4, 4)" in test
assert "UDPXY pid-file path capacity policy: PASS" in test
for token in (
    "udpxy_pidfile_close_on_error(1, 0)",
    "udpxy_pidfile_close_on_error(-1, 0)",
    "udpxy_pidfile_close_on_error(0, 0)",
    "UDPXY pid-file fd-zero cleanup policy: PASS",
):
    assert token in test, token

print("UDPXY pid-file descriptor cleanup source contract: PASS")
