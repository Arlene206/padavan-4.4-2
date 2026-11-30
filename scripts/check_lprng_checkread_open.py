#!/usr/bin/env python3
"""Pin LPRng Checkread to nonblocking open, descriptor validation and blocking restore."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "trunk/user/LPRng/src/src/common/fileopen.c"
POLICY = ROOT / "trunk/user/LPRng/src/src/include/lprng_checkread_open_policy.h"
TEST = ROOT / "trunk/user/LPRng/src/src/tests/lprng_checkread_open_policy.c"

source = SOURCE.read_text(encoding="utf-8")
policy = POLICY.read_text(encoding="utf-8")
test = TEST.read_text(encoding="utf-8")

assert '#include "lprng_checkread_open_policy.h"' in source
checkread_start = source.index("\nint Checkread(")
checkwrite_start = source.index("\nint Checkwrite(", checkread_start)
checkread = source[checkread_start:checkwrite_start]

ordered = (
    "lprng_checkread_open_nonblocking(file)",
    "fstat( fd, statb )",
    "S_ISREG(statb->st_mode)",
    "lprng_checkread_restore_blocking(fd)",
)
positions = [checkread.index(token) for token in ordered]
assert positions == sorted(positions)
assert "if( status < 0 && fd >= 0 )" in checkread
assert "memset( statb, 0, sizeof(*statb) )" in checkread

assert "O_RDONLY | O_NOCTTY | O_NONBLOCK" in policy
assert "open(path," in policy
assert "fcntl(fd, F_GETFL, 0)" in policy
assert "flags & ~O_NONBLOCK" in policy
assert "stat(path" not in policy
assert "lstat(" not in policy

for marker in (
    "test FIFO",
    "mkfifo(fifo",
    "64U",
    "count_open_fds",
    "S_ISREG(statb->st_mode)",
    "lprng_checkread_restore_blocking(fd)",
    "O_NONBLOCK",
    "symlink(regular, symlink_path)",
):
    if marker == "test FIFO":
        assert "mkfifo(fifo" in test
    else:
        assert marker in test, marker

print("LPRng Checkread nonblocking regular-file source contract: PASS")
