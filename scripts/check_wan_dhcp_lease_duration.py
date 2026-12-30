#!/usr/bin/env python3
"""Verify WAN DHCP callbacks publish BusyBox's effective lease timer."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RC = ROOT / "trunk/user/rc/src"


def compact(value):
    return "".join(value.split())


source = (RC / "net_wan.c").read_text()
policy = (RC / "dhcp_lease_policy.h").read_text()
test = (RC / "tests/dhcp_lease_policy.c").read_text()

assert "dhcp_lease_effective_duration_seconds(" in policy
assert "DHCP_LEASE_DEFAULT_DURATION_SECONDS 3600U" in policy
assert "DHCP_LEASE_MIN_DURATION_SECONDS 16U" in policy
assert "DHCP_LEASE_MAX_DURATION_SECONDS 0x0fffffffU" in policy
assert "test_dhcp_lease_duration_defaults_and_rejects_invalid_callback_values" in test
assert "dhcp_lease_effective_duration_seconds(NULL, &seconds)" in test
assert "seconds == DHCP_LEASE_DEFAULT_DURATION_SECONDS" in test

bound_start = source.index("static int\nudhcpc_bound(char *wan_ifname, int is_renew_mode)")
bound_end = source.index("\nstatic int\nudhcpc_viptv_bound(", bound_start)
bound = source[bound_start:bound_end]
bound_compact = compact(bound)

lease_read = bound_compact.index('value=getenv("lease");')
lease_resolve = bound_compact.index(
    "snapshot_status=dhcp_lease_effective_duration_seconds("
)
retry_latch = bound_compact.index("dhcp_wan_bound_retry_markers_prepare(")
interface_apply = bound_compact.index("dhcp_wan_interface_apply(")
assert lease_read < lease_resolve < retry_latch < interface_apply
assert "lease_dur=(int)parsed_value;" in bound_compact

netmask_error_gate = bound_compact.index(
    "if(netmask_read_status!=0){"
)
netmask_error_log = bound_compact.index(
    'logmessage(log_prefix,"cannotreadfallbackDHCPnetmaskon%s(status=%d)",'
    , netmask_error_gate
)
netmask_error_restore = bound_compact.index(
    "errno=netmask_read_status;", netmask_error_log
)
netmask_error_return = bound_compact.index(
    "returnnetmask_read_status;", netmask_error_restore
)
assert (
    netmask_error_gate < netmask_error_log
    < netmask_error_restore < netmask_error_return
)
assert (
    "errno=netmask_read_status;"
    not in bound_compact[netmask_error_gate:netmask_error_log]
)

assert 'snprintf(lease_text,sizeof(lease_text),"%d",lease_dur);' in bound_compact
lease_publish = bound_compact.index(
    "bound_names[WAN_DHCP_BOUND_LEASE],lease_text,"
    "previous_text[WAN_DHCP_BOUND_LEASE]"
)
assert lease_publish > interface_apply
assert "ignoring invalid DHCP lease duration" not in bound
assert "if(value){value=trim_r(value);" not in bound_compact

renew_start = source.index("static int\nudhcpc_renew(char *wan_ifname)")
renew_end = source.index("\nstatic int\nudhcpc_viptv_renew(", renew_start)
renew = source[renew_start:renew_end]
renew_compact = compact(renew)

renew_lease_read = renew_compact.index('value=getenv("lease");')
renew_lease_resolve = renew_compact.index(
    "nvram_status=dhcp_lease_effective_duration_seconds(value,&parsed_value);"
)
renew_lease_format = renew_compact.index(
    'snprintf(lease_text,sizeof(lease_text),"%u",parsed_value);'
)
renew_lease_stage = renew_compact.index("renew_values[renew_count].name=key_lease;")
renew_publish = renew_compact.index("if(renew_count!=0)")
assert renew_lease_read < renew_lease_resolve < renew_lease_format
assert renew_lease_format < renew_lease_stage < renew_publish
assert "if(nvram_status!=0){logmessage(log_prefix," in renew_compact[renew_lease_resolve:]
assert "returnnvram_status;" in renew_compact[renew_lease_resolve:renew_lease_format]
assert 'snprintf(lease_text,sizeof(lease_text),"%s",previous_state.lease);' not in renew_compact
assert "ignoring invalid DHCP lease duration" not in renew

viptv_bound_start = source.index(
    "static int" + chr(10) +
    "udhcpc_viptv_bound(char *man_ifname, int is_renew_mode)"
)
viptv_bound_end = source.index(
    chr(10) + "static int" + chr(10) + "udhcpc_viptv_renew(",
    viptv_bound_start,
)
viptv_bound = source[viptv_bound_start:viptv_bound_end]
viptv_bound_compact = compact(viptv_bound)
viptv_lease_read = viptv_bound_compact.index('value=getenv("lease");')
viptv_lease_resolve = viptv_bound_compact.index(
    "snapshot_status=dhcp_lease_effective_duration_seconds("
)
viptv_lease_return = viptv_bound_compact.index(
    "returnsnapshot_status;", viptv_lease_resolve
)
viptv_lease_assign = viptv_bound_compact.index(
    "lease_dur=(int)parsed_value;", viptv_lease_return
)
viptv_retry_latch = viptv_bound_compact.index(
    "dhcp_wan_bound_retry_markers_prepare("
)
assert viptv_lease_read < viptv_lease_resolve < viptv_lease_return
assert viptv_lease_return < viptv_lease_assign < viptv_retry_latch
assert "errno=snapshot_status;" in viptv_bound_compact[viptv_lease_resolve:viptv_lease_assign]
assert "dhcp_lease_decimal_is_valid(value,0U,2147483647U,&parsed_value)" not in viptv_bound_compact

print("WAN and IPTV DHCP bound/renew effective lease-duration contract: PASS")
