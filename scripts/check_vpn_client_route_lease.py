#!/usr/bin/env python3
"""Source contract for fail-closed VPN client remote-route selection."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def read(path):
    return (ROOT / path).read_text(encoding="utf-8")


def body(source, signature):
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    for pos in range(opening, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:pos]
    raise AssertionError("unterminated function: " + signature)


policy = read("trunk/user/rc/src/vpn_client_route_lease_policy.h")
test = read("trunk/user/rc/src/tests/vpn_client_route_lease_policy.c")
vpn = read("trunk/user/rc/src/vpn_client.c")
workflow = read(".github/workflows/vpn-server-stability.yml")

selector = body(policy, "vpn_client_route_lease_remote_config_status(")
assert "if (!network[0] && !netmask[0])" in selector
assert "vpn_client_route_lease_ipv4_valid(network)" in selector
assert "vpn_client_route_lease_ipv4_netmask_valid(netmask)" in selector
netmask = body(policy, "vpn_client_route_lease_ipv4_netmask_valid(")
assert "mask = ntohl(address.s_addr);" in netmask
assert "(mask | (mask - 1U)) == 0xffffffffU" in netmask
record_validator = body(policy, "vpn_client_route_lease_record_valid(")
assert "vpn_client_route_lease_ipv4_netmask_valid(record->remote_netmask)" in record_validator
assert "vpn_client_route_lease_ipv4_valid(record->remote_netmask)" not in record_validator
assert "errno = EINVAL;" in selector

builder = body(vpn, "vpn_client_route_lease_build_record(")
default_read = builder.index('"vpnc_dgw"')
network_read = builder.index('"vpnc_rnet"')
mask_read = builder.index('"vpnc_rmsk"')
local_read = builder.index('"lan_ipaddr"')
local_mask_read = builder.index('"lan_netmask"')
snapshot = builder.index("vpn_client_nvram_copy_snapshot(")
validation = builder.index("vpn_client_route_lease_remote_config_status(")
local_validation = builder.index("vpn_client_route_lease_lan_config_status(")
overlap = builder.index("is_same_subnet2(")
assert default_read < network_read < mask_read < local_read < local_mask_read
assert local_mask_read < snapshot < validation < local_validation < overlap
validation_tail = builder[validation:local_validation]
assert "if (status != 0)" in validation_tail
assert "errno = status;" in validation_tail
assert "return status;" in validation_tail
assert "if (!remote_configured)" in validation_tail
assert "vpn_client_read_string_setting_checked" not in vpn
assert "vpn_client_read_match_setting_checked" not in vpn
assert "nvram_get_checked(" not in builder

route_nvram_begin = body(vpn, "vpn_client_route_nvram_begin(")
route_nvram_get = body(vpn, "vpn_client_route_nvram_get(")
route_nvram_end = body(vpn, "vpn_client_route_nvram_end(")
assert "nvram_transaction_begin(" in route_nvram_begin
assert "nvram_transaction_get(" in route_nvram_get
assert "nvram_transaction_end(" in route_nvram_end
assert (
    "vpn_client_route_lease_ipv4_netmask_valid(netmask)" in
    body(policy, "vpn_client_route_lease_lan_config_status(")
)
assert "test_lan_route_snapshot_requires_a_contiguous_local_netmask" in test
assert (
    "vpn_client_nvram_copy_snapshot" in
    read("trunk/user/rc/src/vpn_client_nvram_policy.h")
)
assert (
    "test_snapshot_copies_one_locked_generation_before_cache_reuse" in
    read("trunk/user/rc/src/tests/vpn_client_nvram_policy.c")
)
assert (
    "test_snapshot_read_failure_closes_and_invalidates_complete_tuple" in
    read("trunk/user/rc/src/tests/vpn_client_nvram_policy.c")
)


for marker in (
    "test_remote_route_configuration_requires_a_valid_pair",
    "invalid_remote_netmask",
    '"", "", &configured) == 0',
    '"10.20.0.0", "255.255.255.0", &configured) == 0',
    '"", "255.255.255.0", &configured) == EINVAL',
    '"10.20.0.0", "", &configured) == EINVAL',
    '"10.20.0.999", "255.255.255.0", &configured) == EINVAL',
    '"10.20.0.0", "255.0.255.0", &configured) == EINVAL',
):
    assert marker in test, "missing remote-route regression: " + marker

push, pull = workflow.split("  pull_request:", 1)
path = "scripts/check_vpn_client_route_lease.py"
assert push.count("      - '" + path + "'") == 1
assert pull.count("      - '" + path + "'") == 1
assert "Verify VPN client remote-route selector validation" in workflow

print("VPN client remote-route selector source contract: PASS")
