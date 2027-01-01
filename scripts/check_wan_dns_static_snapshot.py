#!/usr/bin/env python3
"""Source-level contract for transactional WAN DNS static-mode selection."""

from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


def main() -> None:
    wan_source = (ROOT / "trunk/user/rc/src/net_wan.c").read_text()
    policy = (ROOT / "trunk/user/rc/src/wan_dns_static_snapshot_policy.h").read_text()
    test = (ROOT / "trunk/user/rc/src/tests/wan_dns_static_snapshot_policy.c").read_text()
    compact = "".join(policy.split())

    start = wan_source.index(
        "static int\nget_wan_dns_static_status(int *is_static)\n"
    )
    end = wan_source.index("\n}\n", start)
    helper = wan_source[start:end]

    assert '#include "wan_dns_static_snapshot_policy.h"' in wan_source
    assert helper.count("wan_dns_static_snapshot_read_with(") == 1
    for obsolete in (
        "get_usb_modem_wan_status(",
        "get_wan_unit_proto_checked_status(",
        "get_wan_unit_value_int_status(",
        'nvram_get_checked("modem_dnsa"',
    ):
        assert obsolete not in helper

    assert "begin_transaction(context)" in policy
    assert "wan%d_modem_dev" in policy
    assert "wan%d_proto" in policy
    assert "wan%d_dnsenable_x" in policy
    assert '"modem_dnsa"' in policy
    assert "wan_ipv4_startup_protocol_parse(" in policy
    assert "usb_modem_wan_parse_devnum_status(" in policy
    assert "rc_wan_nvram_copy_value(" in policy
    assert "end_transaction(context)" in policy
    assert "if(status==0)*is_static=candidate_is_static;" in compact

    for marker in (
        "test_wired_dhcp_mode_uses_one_generation",
        "test_static_proto_does_not_require_dns_enable",
        "test_live_update_cannot_mix_modem_proto_and_dns_generation",
        "test_read_failure_closes_and_invalidates_result",
        "test_close_failure_invalidates_result",
        "test_modem_dns_mode_uses_same_transaction",
        "test_modem_device_overflow_fails_closed",
    ):
        assert marker in test

    print("WAN DNS static-mode transactional snapshot contract: PASS")


if __name__ == "__main__":
    main()
