#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(".")
BASE = ROOT / "trunk/user/busybox/busybox-1.24.x/networking/udhcp"
leases = (BASE / "leases.c").read_text()
policy = (BASE / "udhcp_lease_expiry_policy.h").read_text()
test = (BASE / "tests/udhcp_lease_expiry_policy.c").read_text()
workflow = (ROOT / ".github/workflows/udhcp-lease-expiry-policy.yml").read_text()
xy_workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()

assert '#include "udhcp_lease_expiry_policy.h"' in leases

oldest_start = leases.index("static struct dyn_lease *oldest_expired_lease(void)")
oldest_end = leases.index("\n}", oldest_start) + 2
oldest = leases[oldest_start:oldest_end]
assert "int64_t now = (int64_t)time(NULL);" in oldest
assert "if (now < 0 || (uint64_t)now > UINT32_MAX)" in oldest
assert "udhcp_lease_expiry_reached(g_leases[i].expires, oldest_time)" in oldest
assert "g_leases[i].expires < oldest_time" not in oldest

expired_start = leases.index("int FAST_FUNC is_expired_lease(")
expired_end = leases.index("\n}", expired_start) + 2
expired = leases[expired_start:expired_end]
assert "udhcp_lease_expiry_reached(lease->expires, (int64_t)time(NULL))" in expired
assert "lease->expires <" not in expired

for token in (
    "now < 0",
    "(uint64_t)now > UINT32_MAX",
    "return expires <= (uint32_t)now;",
):
    assert token in policy

for token in (
    "test_deadline_before_now_is_expired",
    "test_deadline_equal_to_now_is_expired",
    "test_future_deadline_remains_active",
    "test_empty_lease_slot_is_reclaimable",
    "test_invalid_or_unrepresentable_clock_fails_closed",
):
    assert token in test

expected = (
    ".github/workflows/udhcp-lease-expiry-policy.yml",
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/leases.c",
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/udhcp_lease_expiry_policy.h",
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/tests/udhcp_lease_expiry_policy.c",
    "scripts/check_udhcp_lease_expiry_policy.py",
)
push = workflow.split("  pull_request:", 1)[0]
pr = workflow.split("  pull_request:", 1)[1].split("permissions:", 1)[0]
for path in expected:
    quoted = '"' + path + '"'
    assert push.count(quoted) == 1, ("missing or duplicate push path", path)
    assert pr.count(quoted) == 1, ("missing or duplicate PR path", path)

for path in expected[1:4]:
    assert xy_workflow.count('"' + path + '"') == 1, ("XY-C1 missing/duplicate source path", path)

print("DHCP lease deadline integration contract: PASS")
