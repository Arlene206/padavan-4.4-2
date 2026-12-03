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
network_read = builder.index('"vpnc_rnet"')
mask_read = builder.index('"vpnc_rmsk"')
validation = builder.index("vpn_client_route_lease_remote_config_status(")
local_read = builder.index('"lan_ipaddr"')
assert network_read < mask_read < validation < local_read
validation_tail = builder[validation:local_read]
assert "if (status != 0)" in validation_tail
assert "errno = status;" in validation_tail
assert "return status;" in validation_tail
assert "if (!remote_configured)" in validation_tail
assert "if (!vpn_client_route_lease_ipv4_valid(remote_network)" not in builder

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
