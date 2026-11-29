#!/usr/bin/env python3
"""Lock down fail-closed DHCP address allocation when ARP probing fails."""
from pathlib import Path

ROOT = Path(".")
BASE = ROOT / "trunk/user/busybox/busybox-1.24.x/networking/udhcp"
leases = (BASE / "leases.c").read_text()
arpping = (BASE / "arpping.c").read_text()
policy = (BASE / "udhcp_arp_probe_policy.h").read_text()
test = (BASE / "tests/udhcp_arp_probe_policy.c").read_text()
workflow = (ROOT / ".github/workflows/udhcp-arp-probe-failure-policy.yml").read_text()
xy_workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()

assert '#include "udhcp_arp_probe_policy.h"' in leases
assert "Returns 1 for no conflict, 0 for conflict, and -1 on probe I/O error." in arpping

probe_start = leases.index("static int nobody_responds_to_arp(")
probe_end = leases.index("\n}", probe_start) + 2
probe = leases[probe_start:probe_end]
assert "r = arpping(" in probe
assert "if (r)" in probe and "return r;" in probe
assert "add_lease(NULL, nip, server_config.conflict_time" in probe

allocator_start = leases.index("uint32_t FAST_FUNC find_free_or_expired_nip(")
allocator_end = leases.index("\n}", allocator_start) + 2
allocator = leases[allocator_start:allocator_end]
assert allocator.count("udhcp_arp_probe_decision_from_result(") == 2
assert allocator.count("if (arp_probe_decision == UDHCP_ARP_PROBE_USE)") == 2
assert allocator.count("if (arp_probe_decision == UDHCP_ARP_PROBE_ABORT)") == 2
assert "if (nobody_responds_to_arp(" not in allocator
assert "ARP address probe failed; aborting DHCP allocation" in allocator
assert "ARP address probe failed; aborting DHCP lease reclaim" in allocator

for token in (
    "UDHCP_ARP_PROBE_ABORT = -1",
    "UDHCP_ARP_PROBE_SKIP = 0",
    "UDHCP_ARP_PROBE_USE = 1",
    "if (result == 1)",
    "if (result == 0)",
    "return UDHCP_ARP_PROBE_ABORT;",
):
    assert token in policy

for token in (
    "test_only_a_completed_no_conflict_probe_may_allocate",
    "test_address_conflicts_are_skipped",
    "test_probe_errors_and_unknown_results_abort",
    "decision_from_result(-1) == UDHCP_ARP_PROBE_ABORT",
    "decision_from_result(-2) == UDHCP_ARP_PROBE_ABORT",
    "decision_from_result(2) == UDHCP_ARP_PROBE_ABORT",
):
    assert token in test

expected = (
    ".github/workflows/udhcp-arp-probe-failure-policy.yml",
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/leases.c",
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/udhcp_arp_probe_policy.h",
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/tests/udhcp_arp_probe_policy.c",
    "scripts/check_udhcp_arp_probe_policy.py",
)
push = workflow.split("  pull_request:", 1)[0]
pr = workflow.split("  pull_request:", 1)[1].split("permissions:", 1)[0]
for path in expected:
    quoted = '"' + path + '"'
    assert push.count(quoted) == 1, ("missing/duplicate push path", path)
    assert pr.count(quoted) == 1, ("missing/duplicate PR path", path)

for path in (expected[2], expected[3]):
    quoted = '"' + path + '"'
    assert xy_workflow.count(quoted) == 1, ("XY-C1 missing/duplicate DHCP path", path)

print("DHCP ARP probe fail-closed allocation integration: PASS")
