#!/usr/bin/env python3
"""Require MiniUPnP LAN probe socket close failures to be visible."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/rc/src/services_ex.c").read_text()
POLICY = (ROOT / "trunk/user/rc/src/miniupnpd_lan_interface_policy.h").read_text()
TEST = (ROOT / "trunk/user/rc/src/tests/miniupnpd_daemon_policy_test.c").read_text()


def function_body(source: str, signature: str) -> str:
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 0
    for index in range(brace, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[start:index + 1]
    raise AssertionError("unterminated function: " + signature)


close_socket = function_body(SOURCE, "miniupnpd_lan_interface_close_probe_socket(")
probe = function_body(SOURCE, "miniupnpd_lan_interface_check_live(")
compact = lambda value: "".join(value.split())

assert "close_status = close(socket_fd);" in close_socket
assert "cannot close MiniUPnP LAN probe socket after %s (errno=%d)" in close_socket
assert "miniupnpd_lan_interface_cleanup_errno(primary_errno, close_status, close_errno)" in compact(close_socket)
assert probe.count("miniupnpd_lan_interface_close_probe_socket(") == 4
assert "(void)close(socket_fd)" not in probe
for operation in ("SIOCGIFFLAGS ioctl failure", "SIOCGIFADDR ioctl failure",
                  "non-IPv4 interface address", "LAN interface readiness check"):
    assert operation in probe, operation
assert "miniupnpd_lan_interface_close_readiness_status(" in probe
assert "MINIUPNPD_LAN_INTERFACE_UNAVAILABLE" in POLICY
for marker in ("test_miniupnpd_lan_interface_close_policy",
               "miniupnpd_lan_interface_cleanup_errno(EBUSY, -1, EBADF) == EBUSY",
               "miniupnpd_lan_interface_cleanup_errno(0, -1, EBADF) == EBADF",
               "miniupnpd_lan_interface_cleanup_errno(0, -1, 0) == EIO",
               "MINIUPNPD_LAN_INTERFACE_READY, -1"):
    assert marker in TEST, marker

print("MiniUPnP LAN probe close error propagation contract: PASS")
