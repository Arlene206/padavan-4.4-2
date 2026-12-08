#!/usr/bin/env python3
"""Check HTTPD's trusted-interface policy is strict and netmask-safe."""

from fnmatch import fnmatchcase
from pathlib import Path


def workflow_path_covers(filters: str, path: str) -> bool:
    """Accept exact and glob workflow path entries."""
    for line in filters.splitlines():
        entry = line.strip()
        if not entry.startswith("- "):
            continue
        pattern = entry[2:].strip().strip('"').strip("'")
        if fnmatchcase(path, pattern):
            return True
    return False


def function_body(source: str, signature: str) -> str:
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    for index in range(opening, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:index]
    raise AssertionError(f"unterminated function: {signature}")


root = Path(__file__).resolve().parents[1]
source = (root / "trunk/user/httpd/src/httpd.c").read_text()
policy = (root / "trunk/user/httpd/src/httpd_interface_trust_policy.h").read_text()
test = (root / "trunk/user/httpd/src/tests/httpd_interface_trust_policy.c").read_text()

trusted_name = function_body(source, "is_safe_ifname(")
assert "httpd_interface_ifname_is_trusted(" in trusted_name
assert "atoi(" not in trusted_name

safe_address = function_body(source, "is_safe_ipaddr(")
netmask_guard = "if (!ife->ifa_addr || !ife->ifa_netmask)"
assert netmask_guard in safe_address
assert safe_address.index(netmask_guard) < safe_address.index(
    "((struct sockaddr_in6 *)ife->ifa_netmask)->sin6_addr"
) if "((struct sockaddr_in6 *)ife->ifa_netmask)->sin6_addr" in safe_address else True
assert safe_address.index(netmask_guard) < safe_address.index(
    "((struct sockaddr_in *)ife->ifa_netmask)->sin_addr"
)

assert "UINT_MAX" in policy
assert "index >= 10U" in policy
for token in (
    '"ppp10foo"',
    '"ppp+10"',
    '"ppp9"',
    '"ppp42949672960"',
    "HTTPD trusted bridge/VPN interface-name policy: PASS",
):
    assert token in test, token

workflow = (root / ".github/workflows/httpd-security.yml").read_text()
push, pull = workflow.split("  pull_request:", 1)
for path in (
    "trunk/user/httpd/src/httpd_interface_trust_policy.h",
    "trunk/user/httpd/src/tests/httpd_interface_trust_policy.c",
    "scripts/check_httpd_trusted_interface.py",
):
    assert workflow_path_covers(push, path), f"missing push filter: {path}"
    assert workflow_path_covers(
        pull.split("  workflow_dispatch:", 1)[0], path
    ), f"missing PR filter: {path}"

assert workflow_path_covers('      - "trunk/user/httpd/src/**"',
                            "trunk/user/httpd/src/httpd.c")
assert not workflow_path_covers('      - "trunk/user/rc/src/**"',
                                "trunk/user/httpd/src/httpd.c")

print("HTTPD strict trusted-interface and null-netmask source contract: PASS")
