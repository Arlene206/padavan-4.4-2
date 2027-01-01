#!/usr/bin/env python3
"""Source contract for fail-closed WAN IPv4 connectivity reporting."""

from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
RC = ROOT / "trunk/user/rc/src"


def main() -> None:
    policy = (RC / "wan_ipv4_connectivity_policy.h").read_text()
    endpoint_policy = (RC / "wan_ipv4_endpoint_policy.h").read_text()
    policy_test = (RC / "tests/wan_ipv4_connectivity_policy.c").read_text()
    wan = (RC / "net_wan.c").read_text()
    rc_header = (RC / "rc.h").read_text()
    detect_internet = (RC / "detect_internet.c").read_text()
    detect_link = (RC / "detect_link.c").read_text()
    workflow = (ROOT / ".github/workflows/wan-ipv4-connectivity.yml").read_text()
    xy_workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()

    assert "EADDRNOTAVAIL" in policy
    assert "wan_ipv4_address_lookup_status" in policy
    assert "wan_ipv4_gateway_lookup_status" in policy
    assert "wan_ipv4_led_state_status" in policy
    assert "wan_ipv4_gateway_snapshot_status" in endpoint_policy
    assert "test_gateway_snapshot_rejects_ambiguous_and_nonunicast_values" in policy_test
    assert wan.count("wan_ipv4_gateway_snapshot_status(wan_gate)") == 1
    assert wan.count("wan_ipv4_legacy_gateway_snapshot_cleanup_status(wan_gate)") == 1
    assert "wan_ipv4_legacy_gateway_snapshot_cleanup_status" in endpoint_policy
    assert "wan_ipv4_legacy_literal_is_usable_unicast" in endpoint_policy
    assert "test_legacy_gateway_cleanup_preserves_old_aliases" in policy_test
    assert "gateway_valid = wan_gate_status == 0 && is_valid_ipv4(wan_gate);" not in wan
    assert "ENODEV" in policy_test and "ENXIO" in policy_test
    assert "EADDRNOTAVAIL" in policy_test
    assert "retaining previous LED state" in detect_link

    assert '#include "wan_ipv4_connectivity_policy.h"' in wan
    assert "get_wan_unit_value_copy_status(" in wan
    assert "get_wan_ip4_available_status(" in wan
    assert "get_wan_gateway_available_status(" in wan
    assert "if (dhcp_lease_ipv4_gateway_is_valid(ppp_gate))" in wan
    assert (
        "is_gateway = (read_status == 0) ? dhcp_lease_ipv4_gateway_is_valid(gateway) : 0;"
        in wan
    )
    assert (
        "if (wan_addr_status == 0 && is_valid_ipv4(wan_addr)) {"
        in wan
    )
    assert "} else if (is_valid_ipv4(man_addr)) {" in wan
    assert "is_gateway = (read_status == 0) ? is_valid_ipv4(gateway) : 0;" not in wan
    assert "get_wan_ip4_available_status" in rc_header
    assert "get_wan_gateway_available_status" in rc_header

    assert "has_wan_ip4(" not in detect_internet
    assert "get_wan_ip4_available_status(" in detect_internet
    probe = detect_internet.index("get_wan_ip4_available_status(")
    unknown = detect_internet.index("di_wan_ip_lookup_error = wan_ip_status;", probe)
    early_return = detect_internet.index("di_alarmtimer(1);", unknown)
    return_position = detect_internet.index("return;", early_return)
    host_update = detect_internet.index("di_host_ok[i] =", probe)
    assert probe < unknown < early_return < return_position < host_update

    assert "has_wan_ip4(" not in detect_link
    assert "has_wan_gw4(" not in detect_link
    assert "get_wan_wisp_active(" not in detect_link
    assert "get_wan_wisp_active_status(" in detect_link
    assert "wan_ipv4_led_state_status(" in detect_link
    assert "if (status == 0)" in detect_link
    assert "if (wan_led_known)" in detect_link
    assert "dl_refresh_nonwisp_wan_led(int wan_link)" in detect_link
    assert "dl_wan_ipv4_status_error != 0" in detect_link
    assert "dl_note_wan_ipv4_status(wisp_status, dl_status_wan);" in detect_link
    assert "WAN LED inputs recovered" in detect_link
    assert "dl_refresh_nonwisp_wan_led(dl_status_wan);" in detect_link

    assert "trunk/user/rc/src/net_wan.c" in workflow
    assert "trunk/user/rc/src/detect_internet.c" in workflow
    assert "trunk/user/rc/src/detect_link.c" in workflow
    assert "trunk/user/rc/src/tests/wan_ipv4_connectivity_policy.c" in workflow
    assert "scripts/check_wan_ipv4_connectivity.py" in workflow
    assert "wan_ipv4_connectivity_policy.c" in workflow
    assert "trunk/user/rc/src/net_wan.c" in xy_workflow
    assert "trunk/user/rc/src/detect_internet.c" in xy_workflow
    assert "trunk/user/rc/src/detect_link.c" in xy_workflow
    assert "trunk/user/rc/src/wan_ipv4_connectivity_policy.h" in xy_workflow

    print("WAN IPv4 connectivity source contract: PASS")


if __name__ == "__main__":
    main()
