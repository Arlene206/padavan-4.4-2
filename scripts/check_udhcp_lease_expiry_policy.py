#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(".")
BASE = ROOT / "trunk/user/busybox/busybox-1.24.x/networking/udhcp"
leases = (BASE / "leases.c").read_text()
dhcpd = (BASE / "dhcpd.c").read_text()
policy = (BASE / "udhcp_lease_expiry_policy.h").read_text()
test = (BASE / "tests/udhcp_lease_expiry_policy.c").read_text()
workflow = (ROOT / ".github/workflows/udhcp-lease-expiry-policy.yml").read_text()
xy_workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()

assert '#include "udhcp_lease_expiry_policy.h"' in leases

oldest_start = leases.index("static struct dyn_lease *oldest_expired_lease(leasetime_t now)")
oldest_end = leases.index("\n}", oldest_start) + 2
oldest = leases[oldest_start:oldest_end]
assert "leasetime_t oldest_time = now;" in oldest
assert "udhcp_lease_expiry_reached(g_leases[i].expires, oldest_time)" in oldest
assert "time(NULL)" not in oldest
assert "g_leases[i].expires < oldest_time" not in oldest

add_start = leases.index("struct dyn_lease* FAST_FUNC add_lease(")
add_end = leases.index("\n}", add_start) + 2
add = leases[add_start:add_end]
assert "int64_t now = (int64_t)time(NULL);" in add
assert "udhcp_lease_deadline_from_now(leasetime, now, &expires)" in add
assert add.index("udhcp_lease_deadline_from_now") < add.index("clear_leases(")
assert "oldest_expired_lease((leasetime_t)now)" in add
assert "oldest->expires = expires;" in add
assert "oldest->expires = time(NULL) + leasetime;" not in add

expired_start = leases.index("int FAST_FUNC is_expired_lease(")
expired_end = leases.index("\n}", expired_start) + 2
expired = leases[expired_start:expired_end]
assert "udhcp_lease_expiry_reached(lease->expires, (int64_t)time(NULL))" in expired
assert "lease->expires <" not in expired

for token in (
    "now < 0",
    "(uint64_t)now > UINT32_MAX",
    "return expires <= (uint32_t)now;",
    "udhcp_lease_deadline_from_now(uint32_t duration, int64_t now, uint32_t *deadline)",
    "if (duration > UINT32_MAX - base)",
    "*deadline = base + duration;",
):
    assert token in policy

for token in (
    "test_deadline_before_now_is_expired",
    "test_deadline_equal_to_now_is_expired",
    "test_future_deadline_remains_active",
    "test_empty_lease_slot_is_reclaimable",
    "test_invalid_or_unrepresentable_clock_fails_closed",
    "test_deadline_creation_boundaries",
):
    assert token in test

decline_start = dhcpd.index("case DHCPDECLINE:")
release_start = dhcpd.index("case DHCPRELEASE:", decline_start)
inform_start = dhcpd.index("case DHCPINFORM:", release_start)
decline = dhcpd[decline_start:release_start]
release = dhcpd[release_start:inform_start]
assert "udhcp_lease_deadline_from_now(server_config.decline_time" in decline
assert "lease->expires = UINT32_MAX;" in decline
assert decline.index("udhcp_lease_deadline_from_now") < decline.index("memset(lease->lease_mac")
assert "lease->expires = 0;" in release
assert "lease->expires = time(NULL)" not in release

ack_start = dhcpd.index("static NOINLINE void send_ACK(")
ack_end = dhcpd.index("\n}", ack_start) + 2
ack = dhcpd[ack_start:ack_end]
assert "recorded_lease = add_lease(" in ack
assert "if (!recorded_lease && !is_static_lease)" in ack
assert ack.index("recorded_lease = add_lease(") < ack.index("send_packet(")
assert "send_ACK(&packet, lease->lease_nip, static_lease_nip != 0)" in dhcpd

expected = (
    ".github/workflows/udhcp-lease-expiry-policy.yml",
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/leases.c",
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/dhcpd.c",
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

for path in (
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/leases.c",
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/dhcpd.c",
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/udhcp_lease_expiry_policy.h",
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/tests/udhcp_lease_expiry_policy.c",
):
    assert xy_workflow.count('"' + path + '"') == 1, ("XY-C1 missing/duplicate source path", path)

print("DHCP lease deadline integration contract: PASS")
