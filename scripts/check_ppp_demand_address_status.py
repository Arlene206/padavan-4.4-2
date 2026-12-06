#!/usr/bin/env python3
"""Verify demand-PPP IPv4 probes distinguish IPCP absence from real errors."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RC = ROOT / "trunk/user/rc/src"
SOURCE = (RC / "net_wan.c").read_text()
POLICY = (RC / "ppp_demand_address_policy.h").read_text()
TEST = (RC / "tests/ppp_demand_address_policy.c").read_text()
ROUTE_WORKFLOW = (ROOT / ".github/workflows/wan-route-status.yml").read_text()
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
        raise SystemExit("demand PPP address contract: FAIL: " + message)


wait = body(SOURCE, "wait_ppp_up(char *ppp_ifname, int unit)")
compact = "".join(wait.split())
require('#include "ppp_demand_address_policy.h"' in SOURCE,
        "production WAN source must include the tested demand-PPP policy")
require("address_result = ioctl(sockfd, SIOCGIFADDR, &ifr);" in wait and
        "address_errno = errno;" in wait and
        "ppp_demand_local_address_status(address_result, address_errno, &address_present)" in compact,
        "local-address ioctl must preserve errno and use the checked classifier")
require("if (ioctl(sockfd, SIOCGIFADDR, &ifr) == 0)" not in wait,
        "local-address ioctl must not collapse every failure into pre-IPCP absence")
address_guard = wait.index("if (address_status != 0)")
address_close = wait.index("close(sockfd);", address_guard)
address_restore = wait.index("errno = address_status;", address_close)
address_return = wait.index("return address_status;", address_restore)
publish = wait.index("rc_wan_nvram_set_required_values(")
require(address_guard < address_close < address_restore < address_return < publish,
        "non-EADDRNOTAVAIL local-address failures must abort before NVRAM publication")
require("if (address_present)" in wait and
        'snprintf(ppp_addr, sizeof(ppp_addr), "%s", "0.0.0.0");' in wait,
        "only confirmed EADDRNOTAVAIL may publish the existing pre-IPCP empty tuple")

require("peer_result = ioctl(sockfd, SIOCGIFDSTADDR, &ifr);" in wait and
        "peer_errno = errno;" in wait and
        "ppp_demand_peer_address_status(peer_result, peer_errno)" in compact,
        "peer-address ioctl must use checked status conversion")
peer_guard = wait.index("if (peer_status != 0)")
peer_close = wait.index("close(sockfd);", peer_guard)
peer_restore = wait.index("errno = peer_status;", peer_close)
peer_return = wait.index("return peer_status;", peer_restore)
require(peer_guard < peer_close < peer_restore < peer_return < publish,
        "peer-address lookup errors must abort before publishing a partial PPP tuple")
require("if (peer_result == 0)" not in wait,
        "peer-address lookup must not silently turn errors into an empty gateway")

require("ioctl_errno == EADDRNOTAVAIL" in POLICY,
        "policy must recognize only the kernel's no-local-address errno as pre-IPCP")
require("return ioctl_errno > 0 ? ioctl_errno : EIO;" in POLICY,
        "errno-less ioctl failures must become EIO")
for case in (
    "EADDRNOTAVAIL, &present) == 0",
    "EACCES, &present) == EACCES",
    "EIO, &present) == EIO",
    "0, &present) == EIO",
    "ENODEV, &present) == ENODEV",
    "-1, EADDRNOTAVAIL) == EADDRNOTAVAIL",
    "-1, 0) == EIO",
):
    require(case in TEST, "regression is missing errno case: " + case)

required_paths = (
    "trunk/user/rc/src/net_wan.c",
    "trunk/user/rc/src/ppp_demand_address_policy.h",
    "trunk/user/rc/src/tests/ppp_demand_address_policy.c",
    "scripts/check_ppp_demand_address_status.py",
)
before_jobs = ROUTE_WORKFLOW.split("jobs:", 1)[0]
events = before_jobs.split("  pull_request:", 1)
require(len(events) == 2, "WAN route workflow must keep push and pull_request filters")
for trigger, name in ((events[0], "push"), (events[1], "pull_request")):
    for path in required_paths:
        require(f'"{path}"' in trigger,
                "WAN route " + name + " filter misses " + path)
require("ppp-demand-address-policy" in ROUTE_WORKFLOW and
        "python3 scripts/check_ppp_demand_address_status.py" in ROUTE_WORKFLOW,
        "WAN workflow must compile the regression and run the caller contract")
require('"trunk/user/rc/src/net_wan.c"' in XY_WORKFLOW and
        '"trunk/user/rc/src/ppp_demand_address_policy.h"' in XY_WORKFLOW,
        "XY-C1 workflow must rebuild production code when the included policy changes")

print("demand PPP address errors fail closed before NVRAM/route publication: PASS")
