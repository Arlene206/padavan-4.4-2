#!/usr/bin/env python3
"""Check fail-closed NAT-PMP public IPv4 address response handling."""

from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
NATPMP = (ROOT / "trunk/user/miniupnpd/miniupnpd-2.x/natpmp.c").read_text()
RUNNER = (ROOT / "scripts/test_miniupnpd_natpmp_public_address.py").read_text()


def function_body(source: str, signature: str) -> str:
    start = source.find(signature)
    end_marker = "\n}\n\n/*\n * Receives NATPMP and PCP packets"
    end = source.find(end_marker, start)
    assert start >= 0 and end >= 0
    return source[start:end + 2]


body = function_body(NATPMP, "static void FillPublicAddressResponse(")
assert "inet_pton(AF_INET, use_ext_ip_addr, &external_addr) != 1" in body
assert "external_addr.s_addr == INADDR_ANY" in body
assert "memset(&external_addr, 0, sizeof(external_addr));" in body
assert "getifaddr(ext_if_name, NULL, 0, &external_addr, NULL)" in body
assert "resp[3] = 3;" in body
assert "resp[3] = 0;" in body

# C90-compatible declarations must precede the response-buffer mutation in
# both the single-external-IP and MULTIPLE_EXTERNAL_IP builds.
assert body.index("struct in_addr external_addr;") < body.index("resp[3] = 0;")
assert body.index("struct lan_addr_s * lan_addr;") < body.index("resp[3] = 0;")
assert body.index("int found = 0;") < body.index("resp[3] = 0;")
assert body.count("memset(resp + 8, 0, sizeof(external_addr));") == 3
assert body.count("memcpy(resp + 8, &external_addr, sizeof(external_addr));") == 2
assert "inet_pton(AF_INET, use_ext_ip_addr, resp+8);" not in body
multi_branch = body.split("#else", 1)[1]
assert "int found = 0;" in multi_branch
assert "found = 1;" in multi_branch
assert "if (!found)" in multi_branch
assert "lan_addr->ext_ip_addr.s_addr == INADDR_ANY" in multi_branch
assert "resp[3] = 3;" in multi_branch
assert "memset(resp + 8, 0, sizeof(struct in_addr));" in multi_branch
assert "MULTI_EXTERNAL_PRELUDE" in RUNNER
assert "test_matching_lan_subnet_returns_its_external_address" in RUNNER
assert "test_matching_lan_subnet_without_external_address_reports_network_failure" in RUNNER
assert "test_successful_response_clears_previous_lan_failure" in RUNNER
assert "test_unmatched_sender_reports_network_failure" in RUNNER
assert "test_empty_lan_table_reports_network_failure" in RUNNER
for required in (
    "test_valid_configured_ipv4_address",
    "test_invalid_or_wrong_family_override_fails_closed",
    "test_missing_override_falls_back_to_interface_ipv4",
    "test_missing_or_failed_interface_reports_network_failure",
    "test_successful_lookup_without_ipv4_output_fails_closed",
    "test_zero_interface_address_reports_network_failure",
):
    assert required in RUNNER

print("MiniUPnP NAT-PMP public-address fail-closed contract: PASS")
