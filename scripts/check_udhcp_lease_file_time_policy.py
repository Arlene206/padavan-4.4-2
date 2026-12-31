#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(".")
BASE = ROOT / "trunk/user/busybox/busybox-1.24.x/networking/udhcp"
files_c = (BASE / "files.c").read_text()
policy = (BASE / "udhcp_lease_file_time_policy.h").read_text()
test = (BASE / "tests/udhcp_lease_file_time_policy.c").read_text()
workflow = (ROOT / ".github/workflows/udhcp-lease-file-clock-policy.yml").read_text()
xy_workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()

write_start = files_c.index("void FAST_FUNC write_leases(void)")
read_start = files_c.index("void FAST_FUNC read_leases(")
write_body = files_c[write_start:read_start]
clock_sample = write_body.index("written_at = (int64_t)time(NULL);")
clock_validation = write_body.index("udhcp_lease_file_clock_is_representable(written_at)")
buffer_alloc = write_body.index("buffer = malloc(total_size)")
assert clock_sample < clock_validation < buffer_alloc
assert "lease.expires = udhcp_lease_file_remaining_duration(lease.expires, curr);" in write_body
assert "lease.expires -= curr;" not in write_body
assert "(signed_leasetime_t)lease.expires < 0" not in write_body

read_body = files_c[read_start:]
time_gate = read_body.index(
    "udhcp_lease_file_time_delta_valid(time(NULL), written_at, &time_passed)"
)
lease_age_gate = read_body.index("goto ret;", time_gate)
record_loop = read_body.index("for (;;) {", time_gate)
record_read = read_body.index(
    "ssize_t read_count = full_read(fd, &lease, sizeof(lease));", record_loop
)
record_status = read_body.index(
    "udhcp_lease_file_read_status(read_count", record_read
)
record_eof = read_body.index("UDHCP_LEASE_FILE_READ_EOF", record_status)
assert time_gate < lease_age_gate < record_loop < record_read < record_status < record_eof
assert "while (full_read(fd, &lease, sizeof(lease))" not in read_body
assert "(uint64_t)time_passed" not in read_body

assert "if (now < 0 || written_at < 0)" in policy
assert "if (written_at - now > UDHCP_LEASE_FILE_MAX_CLOCK_SKEW)" in policy
assert "*time_passed = 0;" in policy
assert "return *time_passed <= UDHCP_LEASE_FILE_MAX_CLOCK_SKEW;" in policy
assert "return now >= 0 && (uint64_t)now <= UINT32_MAX;" in policy
assert "if (expires <= now)" in policy
assert "if (remaining > INT32_MAX)" in policy

for token in (
    "test_elapsed_time_within_existing_age_limit",
    "test_bounded_backward_clock_correction",
    "test_invalid_timestamps_are_rejected",
    "test_writer_rejects_unrepresentable_clock",
    "test_writer_preserves_future_deadline_duration",
    "udhcp_lease_file_remaining_duration(UINT32_MAX, 1000U) == INT32_MAX",
    "assert(elapsed == 0);",
    "UDHCP_LEASE_FILE_MAX_CLOCK_SKEW",
):
    assert token in test

expected = (
    ".github/workflows/udhcp-lease-file-clock-policy.yml",
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/files.c",
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/udhcp_lease_file_time_policy.h",
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/tests/udhcp_lease_file_time_policy.c",
    "scripts/check_udhcp_lease_file_time_policy.py",
)
push = workflow.split("  pull_request:", 1)[0]
pr = workflow.split("  pull_request:", 1)[1].split("permissions:", 1)[0]
for path in expected:
    quoted = '"' + path + '"'
    assert push.count(quoted) == 1, ("missing or duplicate push path", path)
    assert pr.count(quoted) == 1, ("missing or duplicate PR path", path)
for path in expected[1:4]:
    assert xy_workflow.count('"' + path + '"') == 1, ("XY-C1 missing/duplicate source path", path)

print("DHCP lease-file clock integration contract: PASS")
