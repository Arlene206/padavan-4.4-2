#!/usr/bin/env python3
"""Source contract for preserving AP-client ioctl failure as UNKNOWN."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RC = ROOT / "trunk/user/rc/src"


def function_body(source: str, signature: str) -> str:
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    for offset in range(opening, len(source)):
        if source[offset] == "{":
            depth += 1
        elif source[offset] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:offset]
    raise AssertionError(f"unterminated function: {signature}")


def main() -> None:
    policy = (RC / "wireless_ioctl_policy.h").read_text()
    test = (RC / "tests/wireless_ioctl_policy.c").read_text()
    ralink = (RC / "ralink.c").read_text()
    wan = (RC / "net_wan.c").read_text()
    rc_header = (RC / "rc.h").read_text()
    workflow = (ROOT / ".github/workflows/apcli-link-status.yml").read_text()
    xy_workflow = (ROOT / ".github/workflows/xy-c1-firmware-validation.yml").read_text()

    assert "wireless_apcli_connected_status" in policy
    assert "ioctl_result < 0" in policy
    assert "return -ioctl_result;" in policy
    assert "INT_MIN" in policy
    assert "test_apcli_status_preserves_ioctl_failures" in test
    assert "get_apcli_connected_status(const char *ifname, int *connected)" in ralink
    status_body = function_body(ralink, "get_apcli_connected_status(const char *ifname, int *connected)")
    assert "wl_ioctl(ifname, SIOCGIWAP, &wrq)" in status_body
    assert "wireless_apcli_connected_status(" in status_body
    assert "errno = status;" in status_body

    legacy_body = function_body(ralink, "get_apcli_connected(const char *ifname)")
    assert "get_apcli_connected_status(ifname, &connected)" in legacy_body
    assert "if (status != 0)" in legacy_body

    assert "get_apcli_connected_status(const char *ifname, int *connected);" in rc_header
    wisp_body = function_body(wan, "get_wan_wisp_active_status(int *p_is_active, int *p_has_link)")
    assert "get_apcli_connected_status(man_ifname, p_has_link)" in wisp_body
    assert "if (status != 0)" in wisp_body
    assert "return status;" in wisp_body

    wait_body = function_body(wan, "wait_apcli_connected(const char *ifname, int wait_sec)")
    assert "get_apcli_connected_status(ifname, &connected)" in wait_body
    assert "if (status != 0)" in wait_body
    assert "errno = status;" in wait_body
    assert "return -1;" in wait_body
    assert "get_apcli_connected(ifname)" not in wait_body
    assert "rc_wan_apcli_wait_status(wait_apcli_connected(ifname, 3))" in wan

    assert "trunk/user/rc/src/ralink.c" in workflow
    assert "trunk/user/rc/src/net_wan.c" in workflow
    assert "trunk/user/rc/src/tests/wireless_ioctl_policy.c" in workflow
    assert "scripts/check_apcli_link_status.py" in workflow
    assert "trunk/user/rc/src/ralink.c" in xy_workflow
    assert "trunk/user/rc/src/wireless_ioctl_policy.h" in xy_workflow

    print("AP-client association status source contract: PASS")


if __name__ == "__main__":
    main()
