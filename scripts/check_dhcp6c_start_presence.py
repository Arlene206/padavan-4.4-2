#!/usr/bin/env python3
"""Check the serialized DHCPv6 client start preflight contract."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/rc/src/net_wan6.c").read_text(encoding="utf-8")
POLICY = (ROOT / "trunk/user/rc/src/dhcp6c_callback_generation_policy.h").read_text(encoding="utf-8")
TEST = (ROOT / "trunk/user/rc/src/tests/dhcp6c_callback_generation.c").read_text(encoding="utf-8")

start = SOURCE.index("int start_dhcp6c(char *wan_ifname)")
end = SOURCE.index("int stop_dhcp6c(void)", start)
body = SOURCE[start:end]

lock = body.index("dhcp6c_callback_session_lock(")
scan = body.index('process_inventory_scan("dhcp6c", &process_snapshot)')
release = body.index("process_snapshot_release(&process_snapshot)", scan)
decision = body.index("dhcp6c_start_presence_status(", release)
generation = body.index("dhcp6c_callback_session_advance(session_fd, &generation)", decision)
launch = body.index('eval("/sbin/dhcp6c", "-D", "LL", wan_ifname)', generation)
assert lock < scan < release < decision < generation < launch
assert "PROCESS_PRESENCE_RUNNING" in body[decision:generation]
assert "refusing duplicate client start" in body[decision:generation]
assert "is_absent == 1 && is_running == 0" in POLICY
assert "is_absent == 0 && is_running == 1" in POLICY
assert "is_absent == 0 && is_running == 0" in POLICY
assert "scan_error > 0 ? scan_error : EIO" in POLICY
assert "test_start_preflight_requires_a_proven_absent_client" in TEST
assert "dhcp6c_start_presence_status(0, 1, 0) == EBUSY" in TEST
assert "dhcp6c_start_presence_status(0, 0, EACCES) == EACCES" in TEST

print("DHCPv6 start process-presence preflight contract: PASS")
