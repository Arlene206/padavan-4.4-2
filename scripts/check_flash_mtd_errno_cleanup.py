#!/usr/bin/env python3
"""Check first-error cleanup and bounded retries for read-only MTD ioctls."""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/shared/src/flash_mtd.c").read_text(encoding="utf-8")
POLICY = (ROOT / "trunk/user/shared/src/flash_mtd_ioctl_retry_policy.h").read_text(encoding="utf-8")

start = SOURCE.index("mtd_dev_open(")
brace = SOURCE.index("{", start)
depth = 0
end = None
for pos in range(brace, len(SOURCE)):
    if SOURCE[pos] == "{":
        depth += 1
    elif SOURCE[pos] == "}":
        depth -= 1
        if depth == 0:
            end = pos
            break
assert end is not None, "mtd_dev_open() body is unbalanced"
body = SOURCE[brace + 1:end]
match = re.search(
    r"if\s*\(\s*flash_mtd_readonly_ioctl\s*\(\s*(\w+)\s*,\s*MEMGETINFO\s*,\s*&\s*(\w+)\s*\)\s*<\s*0\s*\)\s*\{([^}]*)\}",
    body,
)
assert match, "MEMGETINFO must use the bounded read-only ioctl wrapper"
fd, info, failure = match.groups()
saved = failure.index("int saved_errno = errno;")
closed = failure.index(f"(void)close({fd});", saved)
restored = failure.index("errno = flash_mtd_errno_after_cleanup(saved_errno);", closed)
returned = failure.index("return -1;", restored)
assert saved < closed < restored < returned
assert f"&{info}" in body

assert '#include "flash_mtd_errno_policy.h"' in SOURCE
assert '#include "flash_mtd_ioctl_retry_policy.h"' in SOURCE
assert "flash_mtd_readonly_ioctl(fd, MEMGETBADBLOCK, &offset)" in SOURCE
assert not re.search(r"(?m)^\s*if\s*\(\s*ioctl\s*\(\s*fd\s*,\s*MEMGETINFO", SOURCE)
assert not re.search(r"(?m)^\s*int ret = ioctl\s*\(\s*fd\s*,\s*MEMGETBADBLOCK", SOURCE)
assert "ioctl(fd, MEMERASE" in SOURCE
assert "ioctl(fd, MEMUNLOCK" in SOURCE

assert "#define FLASH_MTD_IOCTL_MAX_EINTR_RETRIES 4U" in POLICY
assert "if (errno != EINTR)" in POLICY
assert "if (errno == 0)" in POLICY
assert "errno = EIO;" in POLICY
assert "++interruptions;" in POLICY
assert "if (result >= 0)" in POLICY
print("flash MTD read-only metadata ioctl retry and errno-preservation source contract: PASS")
