#!/usr/bin/env python3
"""Check raw errno preservation in IPTV DHCPv4 and ZeroConf teardown callbacks."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/rc/src/net_wan.c").read_text()
TEST = (ROOT / "trunk/user/rc/src/tests/wan_viptv_static_policy.c").read_text()


def function_body(source: str, signature: str) -> str:
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    quote = None
    line_comment = False
    block_comment = False
    index = opening
    while index < len(source):
        char = source[index]
        next_char = source[index + 1] if index + 1 < len(source) else ""
        if line_comment:
            if char == "\n":
                line_comment = False
            index += 1
            continue
        if block_comment:
            if char == "*" and next_char == "/":
                block_comment = False
                index += 2
            else:
                index += 1
            continue
        if quote:
            if char == "\\":
                index += 2
                continue
            if char == quote:
                quote = None
            index += 1
            continue
        if char == "/" and next_char == "/":
            line_comment = True
            index += 2
            continue
        if char == "/" and next_char == "*":
            block_comment = True
            index += 2
            continue
        if char in ("'", '"'):
            quote = char
            index += 1
            continue
        if char == "{":
            depth += 1
        elif char == "}":
            depth -= 1
            if depth == 0:
                return source[start:index + 1]
        index += 1
    raise AssertionError(f"unterminated function body: {signature}")


def compact(value: str) -> str:
    return "".join(value.split())


def check_callback(signature: str, multicast_marker: str) -> None:
    code = compact(function_body(SOURCE, signature))
    stop = code.index("multicast_status=stop_igmpproxy(man_ifname);")
    capture = code.index(
        "first_failure_errno=rc_service_start_first_negative_errno("
        "status,first_failure_errno,multicast_status,errno);",
        stop,
    )
    aggregate = code.index(
        "status=route_status_accumulate(status,multicast_status);", capture
    )
    diagnostic = code.index(multicast_marker, aggregate)
    restore = code.index(
        "if(status<0&&first_failure_errno>0)"
        "rc_service_lifecycle_restore_errno(first_failure_errno);",
        diagnostic,
    )
    returned = code.index("returnstatus;", restore)
    assert code.rfind("errno=0;", 0, stop) >= 0, (
        f"{signature}: clear stale errno before stopping multicast"
    )
    assert stop < capture < aggregate < diagnostic < restore < returned, (
        f"{signature}: capture errno before diagnostics and restore before return"
    )


def check_deconfig_identity_guard(signature: str, required_mode: int,
                                 first_destructive: str) -> None:
    code = compact(function_body(SOURCE, signature))
    guard = code.index(
        f"identity_status=wan_viptv_callback_interface_status(man_ifname,{required_mode});"
    )
    reject = code.index("if(identity_status!=0){", guard)
    early_return = code.index("returnidentity_status;", reject)
    destructive = code.index(first_destructive)
    assert guard < reject < early_return < destructive, (
        f"{signature}: reject a stale mode/interface before destructive cleanup"
    )


def main() -> None:
    # Parse the applet entrypoints too, not only their deconfig helpers.
    function_body(SOURCE, "udhcpc_viptv_main(int argc, char **argv)")
    function_body(SOURCE, "zcip_viptv_main(int argc, char **argv)")

    # The entrypoint check only fences callback dispatch. Deconfig callbacks
    # must repeat the mode/interface check immediately before destructive work.
    check_deconfig_identity_guard(
        "udhcpc_viptv_deconfig(char *man_ifname)", 0,
        "dhcp_lease_viptv_deconfig_apply(&ops,&context);",
    )
    check_deconfig_identity_guard(
        "zcip_viptv_deconfig(char *man_ifname)", 1,
        'ifconfig(man_ifname,IFUP,"0.0.0.0",NULL);',
    )

    udhcpc = compact(function_body(
        SOURCE, "udhcpc_viptv_deconfig(char *man_ifname)"
    ))
    apply = udhcpc.index(
        "status=dhcp_lease_viptv_deconfig_apply(&ops,&context);"
    )
    apply_capture = udhcpc.index(
        "first_failure_errno=rc_service_start_first_negative_errno("
        "0,first_failure_errno,status,errno);",
        apply,
    )
    first_diagnostic = udhcpc.index("IPTVDHCPdeconfigincomplete", apply_capture)
    assert apply < apply_capture < first_diagnostic

    check_callback(
        "udhcpc_viptv_deconfig(char *man_ifname)",
        "IPTVDHCPmulticastteardownincomplete",
    )
    check_callback(
        "zcip_viptv_deconfig(char *man_ifname)",
        "ZeroConfIPTVmulticastteardownincomplete",
    )
    assert "test_deconfig_multicast_lock_errno_survives_diagnostic" in TEST
    print("IPTV DHCPv4/ZeroConf deconfig lock errno propagation: PASS")


if __name__ == "__main__":
    main()
