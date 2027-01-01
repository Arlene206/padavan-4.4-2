#!/usr/bin/env python3
"""Verify AP-client association gates both physical and IPoE WAN activation."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RC = ROOT / "trunk/user/rc/src"
WAN = (RC / "net_wan.c").read_text()
HEADER = (RC / "apcli_wait_policy.h").read_text()
TEST = (RC / "tests/apcli_wait_policy.c").read_text()
WORKFLOW = (ROOT / ".github/workflows/wan-route-status.yml").read_text()
XY_WORKFLOW = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()


def body(source, signature):
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    state = "code"
    quote = ""
    index = opening
    while index < len(source):
        char = source[index]
        following = source[index + 1] if index + 1 < len(source) else ""
        if state == "code":
            if char == "/" and following == "/":
                state = "line"
                index += 2
                continue
            if char == "/" and following == "*":
                state = "block"
                index += 2
                continue
            if char in ("'", '"'):
                quote = char
                state = "quote"
            elif char == "{":
                depth += 1
            elif char == "}":
                depth -= 1
                if depth == 0:
                    return source[opening + 1:index]
        elif state == "quote":
            if char == chr(92):
                index += 2
                continue
            if char == quote:
                state = "code"
        elif state == "line" and char == chr(10):
            state = "code"
        elif state == "block" and char == "*" and following == "/":
            state = "code"
            index += 2
            continue
        index += 1
    raise AssertionError("unterminated function: " + signature)


def require(condition, message):
    if not condition:
        raise SystemExit("AP-client WAN readiness contract: FAIL: " + message)


launch_wanx = body(WAN, "launch_wanx(char *man_ifname, int unit, int wait_dhcpc, int use_zcip,")
require("wait_apcli_connected(" not in launch_wanx,
        "physical WAN setup helper must not own the protocol association gate")

apcli_wait = body(WAN, "wan_apcli_wait_status_if_needed(char *ifname)")
require("if (!is_man_wisp(ifname))" in apcli_wait and "return 0;" in apcli_wait,
        "AP-client polling must remain conditional on WISP interface identity")
require("rc_wan_apcli_wait_status(wait_apcli_connected(ifname, 3))" in apcli_wait,
        "AP-client helper must normalize timeout and wait errors")

wan_start = body(WAN, "start_wan_internal(int *remote_service_status_out)")
wan_start_compact = "".join(wan_start.split())
reconnect_call = "vlan_result=reconnect_apcli(wan_ifname,0);"
reconnect_capture = (
    "wan_start_failure_errno=rc_service_start_first_failure_errno("
    "wan_start_status,wan_start_failure_errno,vlan_result,errno);"
)
reconnect_pos = wan_start_compact.index(reconnect_call)
reconnect_capture_pos = wan_start_compact.index(reconnect_capture, reconnect_pos)
reconnect_failure_pos = wan_start_compact.index("if(vlan_result!=0)", reconnect_capture_pos)
require(reconnect_pos < reconnect_capture_pos < reconnect_failure_pos,
        "AP-client reconnect must snapshot a negative errno before diagnostics or later startup work")

start_status_header = (RC / "service_start_status.h").read_text()
start_status_test = (RC / "tests/service_start_status.c").read_text()
first_errno_helper = body(
    start_status_header, "rc_service_start_first_failure_errno("
)
require("operation_status>=0" in "".join(first_errno_helper.split()) and
        "returnrc_service_start_status_errno(operation_status,operation_errno);" in
        "".join(first_errno_helper.split()),
        "first-failure errno helper must decode both -errno and -1/errno conventions")
negative_helper = body(
    start_status_header, "rc_service_start_first_negative_errno("
)
require("operation_status!=-1" in "".join(negative_helper.split()) and
        "returnoperation_errno>0?operation_errno:EIO;" in "".join(negative_helper.split()),
        "the existing raw -1-only helper contract must remain unchanged")
require("test_first_failure_errno_preserves_normalized_network_error" in start_status_test and
        "rc_service_start_first_negative_errno(0,0,-EINVAL,EACCES)==0" in
        "".join(start_status_test.split()),
        "negative network errno needs a regression without changing existing callers' helper semantics")
ipoe_wait = "vlan_result = wan_apcli_wait_status_if_needed(wan_ifname);"
require(wan_start.count(ipoe_wait) == 3,
        "USB RAS, regular PPP and IPoE startup must all check AP-client association")
failure = wan_start.index("if (vlan_result != 0)", wan_start.rindex(ipoe_wait))
failure_end = wan_start.index("continue;", failure)
failure_body = wan_start[failure:failure_end]
failure_compact = "".join(failure_body.split())
require("rc_first_service_start_status(wan_start_status,vlan_result)" in failure_compact,
        "IPoE timeout must reach the WAN startup result")
error_publish = 'vlan_result=set_wan_unit_error_status(unit,1);'
require(error_publish in failure_compact,
        "IPoE timeout must publish the WAN error marker through the checked writer")
error_publish_pos = failure_compact.index(error_publish)
error_publish_status = "wan_start_status=rc_first_service_start_status(wan_start_status,vlan_result);"
require(error_publish_status in failure_compact[error_publish_pos:],
        "failure to publish the WAN error marker must reach the WAN startup result")
require("aborting IPoE WAN activation" in failure_body,
        "IPoE timeout must be diagnosed")
require(failure_end < wan_start.index("ifconfig(wan_ifname, IFUP, wan_addr, wan_mask)"),
        "IPoE static address publication must remain behind the AP-client gate")

# PPPoE may tolerate a missing physical IPv4 lease, but it must never bypass
# the explicit AP-client association prerequisite on a WISP WAN.
ppp_signature = "if (wan_proto == IPV4_WAN_PROTO_PPPOE ||"
usb_ppp = body(wan_start, ppp_signature)
usb_gate = "vlan_result = wan_apcli_wait_status_if_needed(wan_ifname);"
require(usb_gate in usb_ppp, "USB modem RAS must gate PPP startup on AP-client association")
usb_gate_pos = usb_ppp.index(usb_gate)
usb_failure_pos = usb_ppp.index("if (vlan_result != 0)", usb_gate_pos)
usb_failure_end = usb_ppp.index("continue;", usb_failure_pos)
usb_failure = usb_ppp[usb_failure_pos:usb_failure_end]
require("set_wan_unit_error_status(unit, 1)" in usb_failure,
        "USB RAS AP-client failure must publish WAN error state")
require("restore_wan_after_firewall_failure" in usb_failure,
        "USB RAS AP-client failure must restore WAN runtime identity")
require(usb_failure_end < usb_ppp.index("launch_wanx("),
        "USB RAS physical helper must not run after AP-client association failure")
usb_ppp_start = wan_start.index(ppp_signature)
usb_modem_launch = wan_start.index("launch_wan_modem_ras(", usb_ppp_start)
require(usb_ppp_start + usb_gate_pos < usb_ppp_start + usb_failure_end < usb_modem_launch,
        "USB RAS launch must remain behind the AP-client gate")

require(wan_start.count(ppp_signature) == 2,
        "USB and regular PPP branches must both be explicitly represented")
standard_ppp_start = wan_start.rindex(ppp_signature)
standard_ppp = body(wan_start[standard_ppp_start:], ppp_signature)
standard_gate_pos = standard_ppp.index(usb_gate)
standard_failure_pos = standard_ppp.index("if (vlan_result != 0)", standard_gate_pos)
standard_failure_end = standard_ppp.index("continue;", standard_failure_pos)
standard_failure = standard_ppp[standard_failure_pos:standard_failure_end]
require("set_wan_unit_error_status(unit, 1)" in standard_failure,
        "regular PPP AP-client failure must publish WAN error state")
require("restore_wan_after_firewall_failure" in standard_failure,
        "regular PPP AP-client failure must restore WAN runtime identity")
require(standard_failure_end < standard_ppp.index("launch_wanx("),
        "regular PPP physical helper must not run after AP-client association failure")
require(standard_failure_end < standard_ppp.index("launch_wan_pppd("),
        "PPPoE/PPTP/L2TP must not launch pppd before AP-client association")
require(WAN.count("wait_apcli_connected(") == 2,
        "only the shared helper and wait definition may reference AP-client polling")
require(WAN.count("rc_wan_apcli_wait_status(wait_apcli_connected(ifname, 3))") == 1,
        "AP-client polling must have one normalized status conversion boundary")
require('#include "apcli_wait_policy.h"' in WAN, "production source must include the tested policy")
wait_fn = body(WAN, "wait_apcli_connected(const char *ifname, int wait_sec)")
require("service_wait_microseconds(500000U) != 0" in wait_fn,
        "AP-client polling must preserve the full wait interval across EINTR")
require("return -1;" in wait_fn and "usleep(" not in wait_fn,
        "AP-client wait errors must not be mistaken for association")
require("if (wait_result > 0)" in HEADER and "if (wait_result == 0)" in HEADER,
        "connected and timeout results must remain distinct")
require("return errno > 0 ? errno : EIO;" in HEADER,
        "wait failures must preserve errno with an EIO fallback")
require("rc_wan_apcli_wait_status(1) == 0" in TEST, "regression must cover connected state")
require("rc_wan_apcli_wait_status(0) == ETIMEDOUT" in TEST, "regression must cover timeout")
require("rc_wan_apcli_wait_status(-1) == EACCES" in TEST and
        "rc_wan_apcli_wait_status(-1) == EIO" in TEST,
        "regression must cover wait failure and missing errno")
require('#include "service_wait_policy.h"' in WAN,
        "production AP-client polling must use the shared wait policy")
launch_settle = body(WAN, "launch_wanx(char *man_ifname, int unit, int wait_dhcpc, int use_zcip)")
require("service_wait_seconds(2) != 0" in launch_settle and "sleep(2)" not in launch_settle,
        "successful DHCP startup must retain its full two-second settle interval")
ppp_wait = body(WAN, "wait_ppp_up(char *ppp_ifname, int unit)")
require("service_wait_seconds(1) != 0" in ppp_wait and "sleep(1)" not in ppp_wait,
        "PPP interface polling must retain its full one-second intervals")
require("service_wait_microseconds(300000U) != 0" in WAN and
        "DHCP deconfig grace wait failed" in WAN,
        "WAN teardown must abort safely if the DHCP deconfig grace interval fails")

required_paths = (
    "trunk/user/rc/src/net_wan.c",
    "trunk/user/rc/src/apcli_wait_policy.h",
    "trunk/user/rc/src/service_wait_policy.h",
    "trunk/user/rc/src/tests/apcli_wait_policy.c",
    "scripts/check_apcli_wait_status.py",
)
before_jobs = WORKFLOW.split("jobs:", 1)[0]
push_and_pr = before_jobs.split("  pull_request:", 1)
require(len(push_and_pr) == 2, "WAN route workflow must define push and pull_request filters")
for trigger, name in ((push_and_pr[0], "push"), (push_and_pr[1], "pull_request")):
    for path in required_paths:
        require(f'"{path}"' in trigger, "WAN route " + name + " filter misses " + path)
require("apcli-wait-policy" in WORKFLOW, "WAN workflow must compile the host regression")
require("python3 scripts/check_apcli_wait_status.py" in WORKFLOW,
        "WAN workflow must run the caller contract")

xy_filters = XY_WORKFLOW.split("  workflow_dispatch:", 1)[0]
require('"trunk/user/rc/src/net_wan.c"' in xy_filters,
        "XY-C1 product build must watch net_wan.c")
require('"trunk/user/rc/src/apcli_wait_policy.h"' in xy_filters,
        "XY-C1 product build must watch the included AP-client policy")
require('"trunk/user/rc/src/service_wait_policy.h"' in xy_filters,
        "XY-C1 product build must watch the shared interrupt-safe wait policy")

print("AP-client WISP timeout blocks PPP and IPoE WAN activation: PASS")
