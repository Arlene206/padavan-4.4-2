#!/usr/bin/env python3
"""Source contract for EINTR-safe LAN bridge and wireless-radio settle waits."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def read(path):
    return (ROOT / path).read_text(encoding="utf-8")


def function_body(source, signature):
    start = source.index(signature)
    opening = source.index("{", start + len(signature))
    depth = 0
    for pos in range(opening, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:pos]
    raise AssertionError("unterminated function: " + signature)


lan = read("trunk/user/rc/src/net_lan.c")
policy = read("trunk/user/rc/src/bridge_init_policy.h")
test = read("trunk/user/rc/src/tests/bridge_init_policy.c")
wait_policy = read("trunk/user/rc/src/service_wait_policy.h")
wait_test = read("trunk/user/rc/src/tests/service_wait_policy.c")
workflow = read(".github/workflows/lan-bridge-init-waits.yml")
inic_reset = function_body(lan, "switch_config_vlan(int first_call)")
assert "get_mlme_radio_rt()" not in inic_reset
assert 'lan_nvram_get_int_status("mlme_radio_rt", &mlme_radio_rt)' in inic_reset
assert "rc_bridge_init_inic_isolation_reset_required" in inic_reset
assert inic_reset.index("is_interface_up(IFNAME_INIC_MAIN)") < inic_reset.index(
    'lan_nvram_get_int_status("mlme_radio_rt", &mlme_radio_rt)'
) < inic_reset.index("rc_bridge_init_inic_isolation_reset_required")
assert inic_reset.index("if (inic_isolation_reset_required)") < inic_reset.index(
    "phy_isolate_inic(0)"
)
assert "return operation_status;" in inic_reset
assert "radio_read_status != 0" in policy
for marker in (
    "test_inic_isolation_reset_requires_checked_mlme_state",
    "rc_bridge_init_inic_isolation_reset_required(\n\t\t1, EIO, 0, &required) == EIO",
    "rc_bridge_init_inic_isolation_reset_required(\n\t\t0, EIO, 0, &required) == 0",
):
    assert marker in test, marker
bridge = function_body(lan, "init_bridge(int is_ap_mode, int *switch_wan_status)")
bridge_compact = " ".join(bridge.split())

assert '#include "service_wait_policy.h"' in lan
assert "sleep(" not in bridge and "usleep(" not in bridge and "nanosleep(" not in bridge
assert bridge.count("service_wait_seconds(1)") == 1
assert bridge.count("service_wait_microseconds(500000U)") == 2
assert bridge.count("rc_bridge_init_wait_status(operation_status, errno)") == 3

lan_start = function_body(lan, "start_lan(int is_ap_mode, int do_wait)")
lan_start_compact = " ".join(lan_start.split())
bridge_up_policy = function_body(policy, "rc_bridge_init_bridge_up_allowed(")
bridge_up_block_policy = function_body(policy, "rc_bridge_init_bridge_up_block_status(")
assert "return rc_bridge_init_bridge_up_block_status( required_setup_status, wait_status) == 0;" in " ".join(bridge_up_policy.split())
assert "return required_setup_status > 0 ? required_setup_status : EIO;" in " ".join(bridge_up_block_policy.split())
assert "return wait_status > 0 ? wait_status : EIO;" in " ".join(bridge_up_block_policy.split())
assert "static int lan_bridge_start_allowed;" in lan
assert "static int lan_bridge_start_block_status = EIO;" in lan
assert "lan_bridge_start_block_status = rc_bridge_init_bridge_up_block_status(bridge_setup_status, operation_status);" in bridge_compact
assert "lan_bridge_start_allowed = 1;" in bridge_compact
assert "if (!lan_bridge_start_allowed)" in lan_start_compact
assert "return operation_status;" in lan_start_compact
assert lan_start_compact.index("if (!lan_bridge_start_allowed)") < lan_start_compact.index("ifconfig(lan_ifname, IFUP, lan_ipaddr, lan_netmsk)")
bridge_up_policy = function_body(policy, "rc_bridge_init_bridge_up_allowed(")
assert "return rc_bridge_init_bridge_up_block_status(" in " ".join(bridge_up_policy.split())
assert "int bridge_setup_status = 0;" in bridge
for call, operation in (
    ("set_interface_hwaddr(IFNAME_MAC, lan_hwaddr)", "set MAC interface address"),
    ("ifconfig(IFNAME_MAC, IFUP, NULL, NULL)", "bring up MAC interface"),
    ("create_vlan_iface(IFNAME_MAC, 1, -1, -1, lan_hwaddr, 1)", "create MAC VLAN1"),
    ("create_vlan_iface(IFNAME_MAC, 1, -1, -1, lan_hwaddr, 1)", "create AP MAC VLAN1"),
    ("init_bridge_add_bridge(IFNAME_BR)", "create LAN bridge"),
    ("br_set_stp(IFNAME_BR, 0)", "set LAN bridge STP"),
    ("br_set_fd(IFNAME_BR, 2)", "set LAN bridge forward delay"),
    ("set_interface_hwaddr(IFNAME_BR, lan_hwaddr)", "set LAN bridge address"),
    ("create_vlan_iface(IFNAME_MAC, 1, -1, -1, lan_hwaddr, 1)", "create GMAC2 VLAN1"),
    ("br_add_del_if(IFNAME_BR, \"eth2.1\", 1)", "attach GMAC2 VLAN1"),
    ("br_add_del_if(IFNAME_BR, IFNAME_LAN, 1)", "attach router LAN port"),
    ("br_add_del_if(IFNAME_BR, IFNAME_LAN, 1)", "attach AP LAN port"),
    ("br_add_del_if(IFNAME_BR, IFNAME_MAC, 1)", "attach AP MAC port"),
    ("ifconfig(IFNAME_MAC2, IFUP, NULL, NULL)", "bring up GMAC2 secondary interface"),
    ("br_add_del_if(IFNAME_BR, IFNAME_MAC2, 1)", "attach GMAC2 secondary interface"),
):
    capture = "operation_status = " + call + '; rc_bridge_init_record(&bridge_status, "' + operation + '", operation_status); bridge_setup_status = rc_first_service_start_status(bridge_setup_status, operation_status);'
    assert capture in bridge_compact, operation
for optional_operation in (
    'rc_bridge_init_record(&bridge_status, "create MAC VLAN2", operation_status);',
    'rc_bridge_init_record(&bridge_status, "create iNIC guest VLAN", operation_status);',
    'rc_bridge_init_record(&bridge_status, "prepare 2.4GHz wireless configuration", operation_status);',
    'rc_bridge_init_record(&bridge_status, "2.4GHz AP radio startup", rt_ap_start_status);',
    'rc_bridge_init_record(&bridge_status, "guest LAN isolation", guest_isolation_status);',
):
    assert optional_operation in bridge_compact
    assert optional_operation + " bridge_setup_status =" not in bridge_compact
assert "lan_bridge_start_block_status = rc_bridge_init_bridge_up_block_status(bridge_setup_status, operation_status);" in bridge_compact
assert "not bringing up LAN bridge because required Ethernet setup or wireless readiness failed" in bridge_compact

initial_wait = bridge.index("operation_status = service_wait_seconds(1);")
initial_status = bridge.index("operation_status = rc_bridge_init_wait_status(operation_status, errno);", initial_wait)
initial_record = bridge.index('rc_bridge_init_record(&bridge_status, "wait for wireless AP startup", operation_status);', initial_status)
bridge_status_gate = bridge.index("if (lan_bridge_start_block_status == 0)", initial_record)
bridge_up = bridge.index("ifconfig(IFNAME_BR, IFUP, NULL, NULL)", bridge_status_gate)
assert initial_wait < initial_status < initial_record < bridge_status_gate < bridge_up

five_wait = bridge.index("operation_status = service_wait_microseconds(500000U);")
five_status = bridge.index("operation_status = rc_bridge_init_wait_status(operation_status, errno);", five_wait)
five_record = bridge.index('rc_bridge_init_record(&bridge_status, "wait for 5GHz radio settle", operation_status);', five_status)
five_gate = bridge.index("if (operation_status == 0) {", five_record)
five_down = bridge.index("ifconfig(IFNAME_5G_MAIN, 0, NULL, NULL)", five_gate)
five_config = bridge.index("gen_ralink_config_5g(0)", five_down)
assert five_wait < five_status < five_record < five_gate < five_down < five_config

two_wait = bridge.index("operation_status = service_wait_microseconds(500000U);", five_wait + 1)
two_status = bridge.index("operation_status = rc_bridge_init_wait_status(operation_status, errno);", two_wait)
two_record = bridge.index('rc_bridge_init_record(&bridge_status, "wait for 2.4GHz radio settle", operation_status);', two_status)
two_gate = bridge.index("if (operation_status == 0) {", two_record)
two_down = bridge.index("ifconfig(IFNAME_2G_MAIN, 0, NULL, NULL)", two_gate)
two_config = bridge.index("gen_ralink_config_2g(0)", two_down)
assert two_wait < two_status < two_record < two_gate < two_down < two_config

assert "wait_status == 0" in policy and "return wait_errno > 0 ? wait_errno : EIO;" in policy
for marker in (
    "test_bridge_settle_wait_status_is_fail_closed",
    "rc_bridge_init_wait_status(-1, EINTR)",
    "rc_bridge_init_wait_status(-1, 0) == EIO",
    "RC bridge/VLAN fail-closed topology policy: PASS",
):
    assert marker in test, marker
assert "SERVICE_WAIT_MAX_INTERRUPTS" in wait_policy and "seconds = remaining;" in wait_policy
assert "test_sleep_eintr_retries_use_unslept_remainder" in wait_test
assert "test_repeated_sleep_eintr_is_bounded" in wait_test
for path in (
    "trunk/user/rc/src/net_lan.c",
    "trunk/user/rc/src/bridge_init_policy.h",
    "trunk/user/rc/src/tests/bridge_init_policy.c",
    "trunk/user/rc/src/service_wait_policy.h",
    "trunk/user/rc/src/tests/service_wait_policy.c",
    "scripts/check_bridge_init_waits.py",
):
    assert workflow.count(path) >= 2, path
assert "Compile and run GNU89 bridge initialization policy regression" in workflow
assert "Compile and run EINTR-safe shared service wait regression" in workflow
assert "python3 scripts/check_bridge_init_waits.py" in workflow
print("LAN bridge settle waits preserve full intervals and fail closed on errors: PASS")
