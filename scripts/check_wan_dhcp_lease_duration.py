#!/usr/bin/env python3
"""Verify WAN DHCP callback lease metadata matches BusyBox's effective timer."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RC = ROOT / "trunk/user/rc/src"


def compact(value):
    return "".join(value.split())


source = (RC / "net_wan.c").read_text()
policy = (RC / "dhcp_lease_policy.h").read_text()
test = (RC / "tests/dhcp_lease_policy.c").read_text()

start = source.index("static int\nudhcpc_bound(char *wan_ifname, int is_renew_mode)")
end = source.index("\nstatic int\nudhcpc_viptv_bound(", start)
bound = source[start:end]
bound_compact = compact(bound)

assert "dhcp_lease_effective_duration_seconds(" in policy
assert "DHCP_LEASE_DEFAULT_DURATION_SECONDS 3600U" in policy
assert "DHCP_LEASE_MIN_DURATION_SECONDS 16U" in policy
assert "DHCP_LEASE_MAX_DURATION_SECONDS 0x0fffffffU" in policy
assert "test_dhcp_lease_duration_defaults_and_rejects_invalid_callback_values" in test

lease_read = bound_compact.index('value=getenv("lease");')
lease_resolve = bound_compact.index(
    "snapshot_status=dhcp_lease_effective_duration_seconds("
)
retry_latch = bound_compact.index("dhcp_wan_bound_retry_markers_prepare(")
interface_apply = bound_compact.index("dhcp_wan_interface_apply(")
assert lease_read < lease_resolve < retry_latch < interface_apply
assert "lease_dur=(int)parsed_value;" in bound_compact
assert 'snprintf(lease_text,sizeof(lease_text),"%d",lease_dur);' in bound_compact

lease_publish = bound_compact.index(
    "bound_names[WAN_DHCP_BOUND_LEASE],lease_text,"
    "previous_text[WAN_DHCP_BOUND_LEASE]"
)
assert lease_publish > interface_apply
assert "ignoring invalid DHCP lease duration" not in bound
assert "if(value){value=trim_r(value);" not in bound_compact

print("WAN DHCP effective lease-duration publication contract: PASS")
