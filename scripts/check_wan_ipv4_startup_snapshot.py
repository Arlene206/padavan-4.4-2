#!/usr/bin/env python3
"""Check that WAN startup consumes one checked NVRAM configuration tuple."""
import re
from pathlib import Path

source = Path("trunk/user/rc/src/net_wan.c").read_text()
policy = Path("trunk/user/rc/src/wan_ipv4_startup_snapshot_policy.h").read_text()
test = Path("trunk/user/rc/src/tests/wan_ipv4_startup_snapshot_policy.c").read_text()

def body(text, marker):
    start = text.index(marker)
    brace = text.index("{", start)
    depth = 0
    state = "code"
    i = brace
    while i < len(text):
        c = text[i]
        n = text[i + 1] if i + 1 < len(text) else ""
        if state == "code":
            if c == '"': state = "string"
            elif c == "'": state = "char"
            elif c == "/" and n == "*": state = "comment"; i += 1
            elif c == "/" and n == "/": state = "line"; i += 1
            elif c == "{": depth += 1
            elif c == "}":
                depth -= 1
                if depth == 0: return text[brace + 1:i]
        elif state in ("string", "char"):
            if c == "\\": i += 1
            elif (state == "string" and c == '"') or (state == "char" and c == "'"): state = "code"
        elif state == "comment" and c == "*" and n == "/": state = "code"; i += 1
        elif state == "line" and c == "\n": state = "code"
        i += 1
    raise AssertionError(f"unterminated C function: {marker}")

start = body(source, "start_wan_internal(int *remote_service_status_out)")
assert '#include "wan_ipv4_startup_snapshot_policy.h"' in source
assert "wan_ipv4_startup_snapshot_read(unit, &startup_snapshot)" in start
assert "wan_ipv4_startup_protocol_parse(" in start
assert "startup_snapshot.proto" in start and "startup_snapshot.ifname" in start
assert "wan_mtu = startup_snapshot.mtu;" in start
assert start.count("startup_snapshot.pppoe_manual_mode") == 2
assert "get_wan_unit_proto_checked_status(unit, &wan_proto)" not in start
assert not re.search(r'get_wan_unit_value_copy_status\s*\(\s*unit\s*,\s*"ifname"', start)
assert not re.search(r'get_wan_unit_value_int_status\s*\(\s*unit\s*,\s*"(?:mtu|pppoe_man)"', start)
assert start.index("wan_ipv4_startup_snapshot_read(unit, &startup_snapshot)") < start.index("wan_ipv4_startup_protocol_parse(")
assert start.index("startup_snapshot.ifname") < start.index("if (!wan_ifname_nvram[0])")
assert "begin_transaction(context)" in policy and "end_transaction(context)" in policy
assert "rc_wan_nvram_copy_value(" in policy and "rc_wan_nvram_parse_int_value(" in policy
assert "candidate.ifname[0] &&" in policy
for name in ("test_startup_tuple_uses_one_transaction", "test_empty_interface_skips_unused_mode_values",
             "test_ppp_mode_failure_closes_and_discards_tuple", "test_close_failure_invalidates_complete_tuple"):
    assert name in test
print("WAN IPv4 coherent startup snapshot source contract: PASS")
