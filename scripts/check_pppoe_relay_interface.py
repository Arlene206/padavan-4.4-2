#!/usr/bin/env python3
"""Pin checked NVRAM interface resolution before PPPoE relay launch."""
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
RC = ROOT / "trunk/user/rc/src"

def function_body(source: str, signature: str) -> str:
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 0
    for index in range(brace, len(source)):
        if source[index] == "{": depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0: return source[brace + 1:index]
    raise AssertionError(f"unterminated function: {signature}")

def main() -> None:
    net = (RC / "net.c").read_text()
    policy = (RC / "pppoe_relay_policy.h").read_text()
    test = (RC / "tests/pppoe_relay_policy.c").read_text()
    workflow = (ROOT / ".github/workflows/wan-route-status.yml").read_text()
    xy_workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
    relay = " ".join(function_body(net, "set_passthrough_pppoe(int is_on)").split())
    absent_branch = " ".join(function_body(
        relay, "if (pppoe_relay_should_start(presence))"
    ).split())
    readiness = absent_branch.index("lan_readiness_status = lan_interface_readiness_status()")
    readiness_gate = absent_branch.index("rc_lan_interface_bound_services_start_allowed(lan_readiness_status)", readiness)
    readiness_error = absent_branch.index("lan_start_status = lan_readiness_status > 0 ?", readiness_gate)
    read = absent_branch.index('interface_read_status = get_wan_unit_value_copy_status( 0, "ifname",')
    validate = absent_branch.index("pppoe_relay_interface_snapshot_status(", read)
    launch = absent_branch.index('eval("/usr/sbin/pppoe-relay"', validate)
    running_return = relay.index("if (presence == PROCESS_PRESENCE_RUNNING)", relay.index("if (pppoe_relay_should_start(presence))"))
    assert readiness < readiness_gate < readiness_error < read < validate < launch
    assert "if (presence == PROCESS_PRESENCE_RUNNING) return 0;" in relay[running_return:]
    assert "get_man_ifname(0)" not in relay
    assert '#include "bridge_init_policy.h"' in net
    assert "refusing PPPoE relay startup because br0 readiness is not confirmed" in relay
    snapshot = " ".join(function_body(policy, "pppoe_relay_interface_snapshot_status(").split())
    assert "return wan_ifname_snapshot_status(read_status, value, destination, destination_size);" in snapshot
    wan_policy = (RC / "wan_ifname_policy.h").read_text()
    common_snapshot = function_body(wan_policy, "wan_ifname_snapshot_status(")
    assert "if (read_status != 0)" in common_snapshot
    assert "read_status > 0 ? read_status : EIO" in common_snapshot
    assert "return wan_ifname_copy(destination, destination_size, value);" in common_snapshot
    for required in ("test_interface_snapshot_preserves_backend_errors_and_validates_names",
                     'EACCES, "eth0"', '-1, "eth0"', '"eth0/../x"',
                     '"abcdefghijklmnop"', "0, NULL"):
        assert required in test, f"missing regression: {required}"
    for path in ('"trunk/user/rc/src/pppoe_relay_policy.h"',
                 '"trunk/user/rc/src/tests/pppoe_relay_policy.c"',
                 '"scripts/check_pppoe_relay_interface.py"'):
        assert workflow.count(path) == 2, f"WAN filter missing {path}"
    assert "Compile and run PPPoE relay checked-interface regression" in workflow
    assert "Verify PPPoE relay checked-interface source contract" in workflow
    assert '"trunk/user/rc/src/tests/pppoe_relay_policy.c"' in xy_workflow
    assert '"scripts/check_pppoe_relay_interface.py"' in xy_workflow
    print("PPPoE relay checked MAN-interface snapshot contract: PASS")

if __name__ == "__main__": main()
