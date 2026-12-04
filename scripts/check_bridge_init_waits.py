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

assert '#include "service_wait_policy.h"' in lan
assert "sleep(" not in bridge and "usleep(" not in bridge and "nanosleep(" not in bridge
assert bridge.count("service_wait_seconds(1)") == 1
assert bridge.count("service_wait_microseconds(500000U)") == 2
assert bridge.count("rc_bridge_init_wait_status(operation_status, errno)") == 3

initial_wait = bridge.index("operation_status = service_wait_seconds(1);")
initial_status = bridge.index("operation_status = rc_bridge_init_wait_status(operation_status, errno);", initial_wait)
initial_record = bridge.index('rc_bridge_init_record(&bridge_status, "wait for wireless AP startup", operation_status);', initial_status)
initial_gate = bridge.index("if (operation_status == 0) {", initial_record)
bridge_up = bridge.index("ifconfig(IFNAME_BR, IFUP, NULL, NULL)", initial_gate)
assert initial_wait < initial_status < initial_record < initial_gate < bridge_up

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
