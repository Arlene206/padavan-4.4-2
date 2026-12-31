#!/usr/bin/env python3
"""Keep OpenVPN TAP bridge membership failures on the startup/stop result path."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def function_body(source: str, signature: str) -> str:
    """Return a C definition body, skipping a possible forward declaration."""
    cursor = 0
    while True:
        start = source.find(signature, cursor)
        if start < 0:
            raise AssertionError(f"function definition not found: {signature}")
        after = start + len(signature)
        brace = source.find("{", after)
        semicolon = source.find(";", after)
        if brace < 0:
            raise AssertionError(f"function body not found: {signature}")
        if semicolon >= 0 and semicolon < brace:
            cursor = after
            continue
        depth = 0
        for position in range(brace, len(source)):
            if source[position] == "{":
                depth += 1
            elif source[position] == "}":
                depth -= 1
                if depth == 0:
                    return source[brace + 1:position]
        raise AssertionError(f"unterminated function: {signature}")


def main() -> None:
    openvpn = (ROOT / "trunk/user/rc/src/vpn_openvpn.c").read_text()
    netutils = (ROOT / "trunk/user/shared/src/netutils.c").read_text()
    netutils_header = (ROOT / "trunk/user/shared/src/netutils.h").read_text()
    rollback_policy = (ROOT / "trunk/user/rc/src/openvpn_start_rollback_policy.h").read_text()
    rollback_test = (ROOT / "trunk/user/rc/src/tests/openvpn_start_rollback_policy.c").read_text()

    assert "extern int       br_add_del_if(" in netutils_header
    assert "extern int       br_add_del_if_tracked(" in netutils_header

    capture = function_body(
        openvpn,
        "openvpn_tapif_capture_state(const char *ifname",
    )
    assert "get_interface_flags(ifname)" in capture
    assert "get_interface_addr4(ifname)" in capture
    assert "address_errno != EADDRNOTAVAIL" in capture
    assert "snapshot->was_up = !!(flags & IFF_UP)" in capture
    assert "snapshot->was_promisc = !!(flags & IFF_PROMISC)" in capture

    tap_start = function_body(openvpn, "openvpn_tapif_start(const char *ifname")
    capture_state = tap_start.index(
        "openvpn_tapif_capture_state(ifname, existing_state)"
    )
    attach = tap_start.index("status = br_add_del_if_tracked(IFNAME_BR, ifname, 1,")
    attach_guard = tap_start.rindex("if (insert_to_bridge)", 0, attach)
    attach_check = tap_start.index("if (status != 0)", attach)
    attach_return = tap_start.index("return status;", attach_check)
    configure = tap_start.index('status = doSystem("ifconfig', attach)
    tap_signature_start = openvpn.index("openvpn_tapif_start(const char *ifname")
    tap_signature_end = openvpn.index("{", tap_signature_start)
    tap_signature = openvpn[tap_signature_start:tap_signature_end]
    assert "int *bridge_membership_created" in tap_signature
    assert "struct openvpn_tapif_state_snapshot *existing_state" in tap_signature
    assert tap_start.count("br_add_del_if_tracked(") == 1
    assert "*bridge_membership_created = 0;" in tap_start
    assert capture_state < attach_guard < attach < attach_check < attach_return < configure

    restore_existing = function_body(
        openvpn, "openvpn_tapif_restore_existing_state(",
    )
    assert "snapshot->ipv4_address" in restore_existing
    assert 'snapshot->was_promisc ? "promisc" : "-promisc"' in restore_existing
    assert 'snapshot->was_up ? "up" : "down"' in restore_existing
    assert "openvpn_command_wait_status(status, command_errno)" in restore_existing

    detach_only = function_body(
        openvpn, "openvpn_tapif_detach_from_bridge(const char *ifname")
    assert "openvpn_interface_presence_read(ifname, &present)" in detach_only
    assert "if (!present)" in detach_only
    assert "br_add_del_if(IFNAME_BR, ifname, 0)" in detach_only

    rollback = function_body(openvpn, "static int\nopenvpn_start_rollback_failed(")
    assert "bridge_membership_created" in rollback
    assert "openvpn_start_rollback_cleanup_bridge_membership(" in rollback
    assert "openvpn_tapif_detach_from_bridge(ifname)" in rollback
    owned_cleanup = rollback.index(
        "if (openvpn_start_rollback_cleanup_owned(process_state,"
    )
    detach_call = rollback.index(
        "cleanup_status = openvpn_tapif_detach_from_bridge(ifname);"
    )
    restore_gate = rollback.index(
        "if (openvpn_start_rollback_restore_existing_tap_state("
    )
    restore_call = rollback.index(
        "openvpn_tapif_restore_existing_state("
    )
    assert owned_cleanup < detach_call < restore_gate < restore_call
    assert "bridge_detach_status = cleanup_status;" in rollback
    assert "bridge_detach_status != 0" in rollback
    assert "openvpn_start_rollback_restore_existing_tap_state" in rollback_policy
    assert "test_existing_tap_state_restore_requires_absence_and_detached_bridge" in rollback_test
    assert "openvpn_start_rollback_cleanup_bridge_membership" in rollback_policy
    assert "bridge_membership_created == 1 && interface_created == 0" in rollback_policy
    assert "test_bridge_membership_cleanup_requires_ownership_and_absence" in rollback_test

    for signature, interface_name in (
        ("start_openvpn_server(void)", "IFNAME_SERVER_TAP"),
        ("start_openvpn_client(void)", "IFNAME_CLIENT_TAP"),
    ):
        start_body = function_body(openvpn, signature)
        assert f"openvpn_tapif_start({interface_name}" in start_body
        assert "&bridge_membership_created" in start_body
        assert "&existing_tap_state" in start_body

    tap_stop = function_body(openvpn, "openvpn_tapif_stop(const char *ifname")
    interface_down = tap_stop.index("status = ifconfig(ifname, 0, NULL, NULL);")
    down_check = tap_stop.index("if (status != 0)", interface_down)
    detach = tap_stop.index("status = br_add_del_if(IFNAME_BR, ifname, 0);")
    detach_check = tap_stop.index("if (status != 0)", detach)
    detach_return = tap_stop.index("return status;", detach_check)
    remove_command = tap_stop.index('status = doSystem("%s %s --dev %s"', detach)
    remove_errno_clear = tap_stop.rindex("errno = 0;", 0, remove_command)
    remove_errno_capture = tap_stop.index("command_errno = errno;", remove_command)
    remove_normalize = tap_stop.index(
        "return openvpn_command_wait_status(status, command_errno);",
        remove_errno_capture,
    )
    assert "int status, present, probe_status, command_errno;" in tap_stop
    assert tap_stop.count("br_add_del_if(") == 1
    assert (
        interface_down < down_check < detach < detach_check < detach_return
        < remove_errno_clear < remove_command < remove_errno_capture < remove_normalize
    )

    helper = function_body(netutils, "br_add_del_if_internal(const char *brname")
    satisfied = helper.index("if (bridge_membership_request_satisfied(is_add, membership))")
    idempotent_return = helper.index("return 0;", satisfied)
    bridge_ioctl = helper.index("ret = ioctl(sockfd, (is_add) ? SIOCBRADDIF : SIOCBRDELIF", satisfied)
    assert satisfied < idempotent_return < bridge_ioctl

    print("OpenVPN TAP bridge errors and detached existing-device rollback state: PASS")


if __name__ == "__main__":
    main()
