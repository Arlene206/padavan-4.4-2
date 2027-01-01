#!/usr/bin/env python3
"""Check first-error cleanup and bounded retries for read-only MTD ioctls."""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/shared/src/flash_mtd.c").read_text(encoding="utf-8")
POLICY = (ROOT / "trunk/user/shared/src/flash_mtd_ioctl_retry_policy.h").read_text(encoding="utf-8")
UNLOCK_POLICY = (ROOT / "trunk/user/shared/src/flash_mtd_unlock_policy.h").read_text(encoding="utf-8")
WORKFLOW = (ROOT / ".github/workflows/flash-mtd-errno-cleanup.yml").read_text(encoding="utf-8")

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

assert '#include "flash_mtd_proc_policy.h"' in SOURCE
proc_start = SOURCE.index("mtd_dev_idx(")
proc_brace = SOURCE.index("{", proc_start)
proc_depth = 0
proc_end = None
for pos in range(proc_brace, len(SOURCE)):
    if SOURCE[pos] == "{":
        proc_depth += 1
    elif SOURCE[pos] == "}":
        proc_depth -= 1
        if proc_depth == 0:
            proc_end = pos
            break
assert proc_end is not None, "mtd_dev_idx() body is unbalanced"
proc_body = SOURCE[proc_brace + 1:proc_end]
assert 'process_io_open_with_retry("/proc/mtd", O_RDONLY' in proc_body
assert "flash_mtd_proc_mtd_index_with_reader(" in proc_body
assert "process_io_system_read, NULL" in proc_body
assert "fopen(" not in proc_body and "fgets(" not in proc_body
PROC_POLICY = (ROOT / "trunk/user/shared/src/flash_mtd_proc_policy.h").read_text(encoding="utf-8")
assert "process_io_read_with_retry(" in PROC_POLICY
assert "errno = ENOENT;" in PROC_POLICY
assert "strtol(index_text, &end, 10)" in PROC_POLICY
assert "index_value > INT_MAX" in PROC_POLICY
assert "errno = ERANGE;" in PROC_POLICY
assert "end == index_text || *end != ':'" in PROC_POLICY
assert "if (errno != 0)" in PROC_POLICY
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
    "test_proc_mtd_index_retries_eintr_and_reassembles_chunks();",
    "test_proc_mtd_index_skips_overlong_line();",
    "test_proc_mtd_index_reports_missing_partition();",
    "test_proc_mtd_index_preserves_hard_read_error();",
    "test_proc_mtd_index_bounds_interrupted_read_retries();",
    "test_proc_mtd_index_rejects_missing_reader();",
    "test_proc_mtd_index_rejects_integer_overflow();",
    "test_proc_mtd_index_accepts_int_max();",
    "test_proc_mtd_index_rejects_malformed_number();",
):
    assert marker in TEST

event_sections = {}
current_event = None
for line in WORKFLOW.splitlines():
    if line == "jobs:":
        break
    if line.startswith("  ") and not line.startswith("    ") and line.rstrip().endswith(":"):
        current_event = line.strip()[:-1]
        event_sections[current_event] = []
    elif current_event is not None:
        event_sections[current_event].append(line)

required_paths = (
    "trunk/user/shared/src/flash_mtd.c",
    "trunk/user/shared/src/flash_mtd_ioctl_retry_policy.h",
    "trunk/user/shared/src/flash_mtd_proc_policy.h",
    "trunk/user/shared/src/flash_mtd_unlock_policy.h",
    "trunk/user/shared/src/tests/flash_mtd_unlock_policy.c",
    "trunk/user/shared/src/process_io_retry_policy.h",
    "trunk/user/shared/src/tests/flash_mtd_ioctl_retry_policy.c",
    "scripts/check_flash_mtd_errno_cleanup.py",
)
for event_name in ("push", "pull_request"):
    assert event_name in event_sections, f"workflow is missing {event_name} trigger"
    event_paths = event_sections[event_name]
    for required_path in required_paths:
        assert any(line.strip() == '- "' + required_path + '"' for line in event_paths), (
            f"{event_name} path filter omits {required_path}"
        )



assert '#include "flash_mtd_unlock_policy.h"' in SOURCE
assert SOURCE.count("unlock_result = ioctl(fd, MEMUNLOCK, &ei);") == 1
assert "flash_mtd_optional_unlock_status(unlock_result," in SOURCE
unlock_call = SOURCE.index("unlock_result = ioctl(fd, MEMUNLOCK, &ei);")
unlock_gate = SOURCE.index("flash_mtd_optional_unlock_status(unlock_result", unlock_call)
erase_call = SOURCE.index("ioctl(fd, MEMERASE, &ei)", unlock_gate)
assert unlock_call < unlock_gate < erase_call
assert "operation_errno == EOPNOTSUPP" in UNLOCK_POLICY
assert "errno = operation_errno > 0 ? operation_errno : EIO;" in UNLOCK_POLICY
UNLOCK_TEST = (ROOT / "trunk/user/shared/src/tests/flash_mtd_unlock_policy.c").read_text(encoding="utf-8")
for marker in (
    "test_supported_unlock_succeeds();",
    "test_unsupported_unlock_is_optional();",
    "test_real_unlock_failure_aborts_with_original_errno();",
    "test_errno_less_unlock_failure_becomes_eio();",
    "test_interrupted_unlock_is_not_silently_ignored();",
):
    assert marker in UNLOCK_TEST

print("flash MTD procfs/ioctl/open/seek/unlock fail-closed and push/PR dependency-trigger contract: PASS")
