#!/usr/bin/env python3
"""Fail-closed source contract for DHCPv4 6rd changes received during renewal."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RC = ROOT / "trunk/user/rc/src"


def function_body(source: str, signature: str, next_signature: str) -> str:
    start = source.index(signature)
    end = source.index(next_signature, start)
    return source[start:end]


wan = (RC / "net_wan.c").read_text()
wan6 = (RC / "net_wan6.c").read_text()
policy = (RC / "wan6_sixrd_renew_policy.h").read_text()
test_source = (RC / "tests/wan6_sixrd_renew_policy.c").read_text()
header = (RC / "rc.h").read_text()

renew = function_body(
    wan,
    "udhcpc_renew(char *wan_ifname)",
    "static int\nudhcpc_viptv_renew(char *man_ifname)",
)
retry = renew.index("if (retry_required)")
sixrd_check = renew.index("wan6_sixrd_dhcp_option_changed_status(")
subnet_check = renew.index('value = getenv("subnet");')
assert retry < sixrd_check < subnet_check
assert 'value = getenv("ip6rd");' in renew
assert "if (sixrd_changed)" in renew
assert "return udhcpc_bound(wan_ifname, 1);" in renew
assert "cannot compare DHCP 6rd renewal configuration" in renew

bound = function_body(
    wan,
    "udhcpc_bound(char *wan_ifname, int is_renew_mode)",
    "static int\nudhcpc_viptv_bound(",
)
assert "store_ip6rd_from_dhcp_status(value, prefix)" in bound
assert bound.index("store_ip6rd_from_dhcp_status(value, prefix)") < bound.index(
    "wan_up_internal_with_route_status("
)

assert '#include "wan6_sixrd_renew_policy.h"' in wan6
assert "wan6_parse_6rd_dhcp_option(" in wan6
snapshot = function_body(
    wan6,
    "wan6_read_6rd_dhcp_config_snapshot(",
    "static int\nwan6_parse_6rd_dhcp_option(",
)
assert '"addr6", "6rd_size", "6rd_relay"' in snapshot
assert "rc_wan_nvram_copy_snapshot(" in snapshot
assert "wan6_snapshot_transaction_begin" in snapshot
assert "wan6_snapshot_transaction_get" in snapshot
assert "wan6_snapshot_transaction_end" in snapshot
assert "wan6_sixrd_dhcp_option_changed(" in wan6
compare = function_body(
    wan6,
    "wan6_sixrd_dhcp_option_changed_status(",
    "int\nstore_ip6rd_from_dhcp_status(",
)
assert compare.index("wan6_parse_6rd_dhcp_option(") < compare.index(
    "wan6_read_service_flag_snapshot("
)
assert 'wan6_read_service_flag_snapshot(\\n\\t\\tIPV6_6RD, "ip6_6rd_dhcp", &mode_snapshot)' in compare
assert "wan6_sixrd_dhcp_update_allowed(" in compare
assert "get_ipv6_type_status(" not in compare
assert "wan6_read_nvram_match_status(" not in compare
assert "wan6_sixrd_dhcp_option_changed_status" in header

for name in (
    "test_identical_tuple_does_not_rebind",
    "test_each_tuple_component_triggers_rebind",
    "test_empty_previous_tuple_triggers_initial_bind",
    "test_invalid_arguments_fail_without_claiming_change",
):
    assert name in test_source
for field in ("new_addr6", "new_ipv4_mask_len", "new_relay4"):
    assert field in policy

print("WAN DHCPv4 6rd renewal source-integration contract: PASS")
