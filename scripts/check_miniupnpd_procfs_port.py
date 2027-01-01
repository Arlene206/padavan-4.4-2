#!/usr/bin/env python3
"""Check that port_in_use rejects unsupported protocols before backend probes."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BASE = ROOT / "trunk/user/miniupnpd/miniupnpd-2.x"
SOURCE = (BASE / "portinuse.c").read_text()
POLICY = (BASE / "miniupnpd_procfs_port_policy.h").read_text()


def function_body(source, signature):
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 0
    for offset in range(brace, len(source)):
        if source[offset] == "{":
            depth += 1
        elif source[offset] == "}":
            depth -= 1
            if depth == 0:
                return source[start:offset + 1]
    raise AssertionError("unterminated function: " + signature)


policy = " ".join(POLICY.split())
assert "return protocol == IPPROTO_TCP || protocol == IPPROTO_UDP;" in policy

port_in_use = " ".join(function_body(
    SOURCE, "port_in_use(const char *if_name,"
).split())
guard = "if (!miniupnpd_procfs_protocol_is_supported(proto))"
assert guard in port_in_use
guard_at = port_in_use.index(guard)
assert guard_at < port_in_use.index("getifaddr(")
assert guard_at < port_in_use.index("fopen(")
guard_end = port_in_use.index("}", guard_at)
guard_block = port_in_use[guard_at:guard_end]
assert guard_block.index("syslog(") < guard_block.index("errno = EPROTONOSUPPORT;")
assert guard_block.index("errno = EPROTONOSUPPORT;") < guard_block.index("return -1;")
print("MiniUPnP port_in_use protocol validation source contract: PASS")
