#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(".")
BASE = ROOT / "trunk/user/busybox/busybox-1.24.x/networking/udhcp"
relay = (BASE / "dhcprelay.c").read_text()
policy = (BASE / "udhcp_relay_interface_list_policy.h").read_text()
test = (BASE / "tests/dhcprelay_interface_list_policy.c").read_text()
workflow = (ROOT / ".github/workflows/udhcp-relay-interface-list-policy.yml").read_text()
xy_workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()


def body(source, signature):
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 0
    for index in range(brace, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[brace + 1:index]
    raise AssertionError("unterminated function: " + signature)


make_list = body(relay, "make_iface_list(char **client_and_server_ifaces")
guard = make_list.index("udhcp_relay_interface_list_valid(")
count = make_list.index("cn = 2;")
allocate = make_list.index("xzalloc(")
assert guard < count < allocate
assert "IFNAMSIZ" in make_list
assert '"udhcp_relay_interface_list_policy.h"' in relay

for token in (
    "length == 0U",
    "length >= max_name_length",
    "name[0] == ':'",
    "strchr(current, ',')",
    "if (!separator)",
):
    assert token in policy, token

for marker in (
    "test_valid_interface_lists",
    "test_empty_csv_elements_are_rejected",
    "test_names_that_would_remove_device_binding_are_rejected",
    "test_overlong_and_missing_arguments_are_rejected",
    "DHCP relay interface-list fail-closed policy regression: PASS",
):
    assert marker in test, marker

expected = (
    ".github/workflows/udhcp-relay-interface-list-policy.yml",
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/dhcprelay.c",
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/udhcp_relay_interface_list_policy.h",
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/tests/dhcprelay_interface_list_policy.c",
    "scripts/check_udhcp_relay_interface_list_policy.py",
)
push = workflow.split("  pull_request:", 1)[0]
pr = workflow.split("  pull_request:", 1)[1].split("permissions:", 1)[0]
for path in expected:
    quoted = '"' + path + '"'
    assert push.count(quoted) == 1, ("missing/duplicate push path", path)
    assert pr.count(quoted) == 1, ("missing/duplicate PR path", path)

for path in expected[1:4]:
    assert xy_workflow.count('"' + path + '"') == 1, ("XY-C1 missing/duplicate production path", path)

print("DHCP relay interface-list source integration contract: PASS")
