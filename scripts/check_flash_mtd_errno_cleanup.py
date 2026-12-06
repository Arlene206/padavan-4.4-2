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

assert '#include "process_io_retry_policy.h"' in SOURCE
assert "process_io_open_with_retry(mtd_dev, flags" in body
assert "process_io_system_open, NULL" in body
assert "open(mtd_dev, flags)" not in body
TEST = (ROOT / "trunk/user/shared/src/tests/flash_mtd_ioctl_retry_policy.c").read_text(encoding="utf-8")
for marker in (
    "test_errno_less_failure_is_normalized();",
    "test_mtd_device_open_retries_transient_interruptions();",
    "test_mtd_device_open_retry_budget_is_bounded();",
    "test_mtd_device_open_hard_error_is_not_retried();",
):
    assert marker in TEST


PROCESS = (ROOT / "trunk/user/shared/src/process_io_retry_policy.h").read_text(encoding="utf-8")
assert len(re.findall(r"process_io_lseek_set\s*\(\s*fd\s*,", SOURCE)) == 5
assert not re.search(r"\blseek\s*\(", SOURCE)
assert "process_io_lseek_set_with_retry" in PROCESS
assert "process_io_system_lseek_set" in PROCESS
assert "return lseek(fd, offset, SEEK_SET);" in PROCESS
assert "PROCESS_IO_MAX_INTERRUPTS" in PROCESS
for marker in (
    "test_absolute_mtd_seek_retries_transient_interruptions();",
    "test_absolute_mtd_seek_retry_budget_is_bounded();",
    "test_absolute_mtd_seek_hard_error_is_not_retried();",
    "test_absolute_mtd_seek_rejects_missing_callback();",
):
    assert marker in TEST

print("flash MTD ioctl, open and absolute-seek retry source contract: PASS")
