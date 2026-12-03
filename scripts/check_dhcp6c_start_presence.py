#!/usr/bin/env python3
"""Check the serialized DHCPv6 client start preflight contract."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/rc/src/net_wan6.c").read_text(encoding="utf-8")
HEADER = (ROOT / "trunk/user/rc/src/rc.h").read_text(encoding="utf-8")
POLICY = (ROOT / "trunk/user/rc/src/dhcp6c_callback_generation_policy.h").read_text(encoding="utf-8")
TEST = (ROOT / "trunk/user/rc/src/tests/dhcp6c_callback_generation.c").read_text(encoding="utf-8")

start = SOURCE.index("int start_dhcp6c(char *wan_ifname, int *client_started)")
end = SOURCE.index("int stop_dhcp6c(void)", start)
body = SOURCE[start:end]

assert body.index("if (!client_started)") < body.index("*client_started = 0;")
assert body.index("*client_started = 0;") < body.index('process_inventory_scan("dhcp6c", &process_snapshot)')
lock = body.index("dhcp6c_callback_session_lock(")
scan = body.index('process_inventory_scan("dhcp6c", &process_snapshot)')
release = body.index("process_snapshot_release(&process_snapshot)", scan)
decision = body.index("dhcp6c_start_presence_status(", release)
generation = body.index("dhcp6c_callback_session_advance(session_fd, &generation)", decision)
launch = body.index('launch_status = eval("/sbin/dhcp6c", "-D", "LL", wan_ifname)', generation)
owned_after_cleanup = body.index("*client_started = dhcp6c_callback_start_owns_client(", launch)
assert body.index("client_stop_status = kill_services(svcs, 16, 0);", launch) < owned_after_cleanup
assert lock < scan < release < decision < generation < launch
assert "*client_started = 0;" in body
compact_body = " ".join(body.split())
assert "*client_started = dhcp6c_callback_start_owns_client( launch_status, 0, 0);" in compact_body
assert "launch_status, client_stop_required, client_stop_status" in body
assert "PROCESS_PRESENCE_RUNNING" in body[decision:generation]
assert "refusing duplicate client start" in body[decision:generation]
assert "is_absent == 1 && is_running == 0" in POLICY
assert "is_absent == 0 && is_running == 1" in POLICY
assert "is_absent == 0 && is_running == 0" in POLICY
assert "scan_error > 0 ? scan_error : EIO" in POLICY
assert "test_start_preflight_requires_a_proven_absent_client" in TEST
assert "dhcp6c_start_presence_status(0, 1, 0) == EBUSY" in TEST
assert "dhcp6c_start_presence_status(0, 0, EACCES) == EACCES" in TEST
assert "dhcp6c_callback_start_owns_client(0, 1, EIO) == 1" in TEST
assert "dhcp6c_callback_start_owns_client(0, 1, 0) == 0" in TEST
assert "dhcp6c_callback_start_owns_client(-1, 0, 0) == 0" in TEST

wan_start = SOURCE.index("int wan6_up(")
wan_end = SOURCE.index("int wan6_down(", wan_start)
wan_body = SOURCE[wan_start:wan_end]
assert "start_dhcp6c(wan_ifname, &dhcp6_client_started)" in wan_body
assert "if (dhcp6_client_started)" in wan_body
assert "dhcp6_client_started = 1" not in wan_body
assert "int start_dhcp6c(char *wan_ifname, int *client_started);" in HEADER
assert "int start_dhcp6c(char *wan_ifname);" not in HEADER

print("DHCPv6 start process-presence preflight contract: PASS")
