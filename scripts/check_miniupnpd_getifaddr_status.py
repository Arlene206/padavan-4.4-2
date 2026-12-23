#!/usr/bin/env python3
"""Check getifaddr() only reports success when an IPv4 address was found."""

from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/miniupnpd/miniupnpd-2.x/getifaddr.c").read_text()
RUNNER = (ROOT / "scripts/test_miniupnpd_getifaddr.py").read_text()


def function_body(source: str, signature: str) -> str:
    start = source.find(signature)
    end_marker = "\n#ifdef ENABLE_PCP\n\nint getifaddr_in6("
    end = source.find(end_marker, start)
    assert start >= 0 and end >= 0
    return source[start:end]


body = function_body(SOURCE, "int\ngetifaddr(")
getifaddrs_branch = body.split("#else /* ifndef USE_GETIFADDRS */", 1)[1]
assert "int found = 0;" in getifaddrs_branch
assert "for(ife = ifap; ife; ife = ife->ifa_next)" in getifaddrs_branch
assert "ife->ifa_netmask == NULL" in getifaddrs_branch
assert "ife->ifa_netmask->sa_family != AF_INET" in getifaddrs_branch
assert "!inet_ntop(AF_INET," in getifaddrs_branch
assert "return (found ? 0 : -1);" in getifaddrs_branch
for required in (
    "test_matching_ipv4_address_populates_all_outputs",
    "test_last_matching_ipv4_address_is_preserved",
    "test_missing_ipv4_or_interface_returns_failure",
    "test_missing_netmask_and_conversion_failure_return_error",
    "test_getifaddrs_failure_propagates",
):
    assert required in RUNNER

print("MiniUPnP getifaddr IPv4 discovery fail-closed contract: PASS")
