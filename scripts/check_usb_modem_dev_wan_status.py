#!/usr/bin/env python3
"""Guard the USB-modem WAN-selection NVRAM failure-propagation contract."""

from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


def function_body(source: str, signature: str) -> str:
    start = source.index(signature)
    brace = source.index("{", start)
    terminator = source.find(";", start, brace)
    if terminator >= 0:
        raise AssertionError(f"matched a call/prototype rather than definition: {signature}")

    depth = 0
    for position in range(brace, len(source)):
        if source[position] == "{":
            depth += 1
        elif source[position] == "}":
            depth -= 1
            if depth == 0:
                return source[brace + 1:position]
    raise AssertionError(f"unterminated function: {signature}")


def require(condition: bool, message: str) -> None:
    if not condition:
        raise AssertionError(message)


def require_status_propagation(source: str, signature: str, description: str) -> None:
    body = function_body(source, signature)
    assignment = body.find("status = select_usb_modem_to_wan();")
    check = body.find("if (status != 0)", assignment)
    returned = body.find("return status;", check)
    abort_returned = body.find("return wan_start_abort_with_error_state(status);", check)
    returned = min(position for position in (returned, abort_returned) if position >= 0)
    require(assignment >= 0 and check > assignment and returned > check,
            f"{description} must stop when USB modem selection publication fails")


def main() -> None:
    shared = ROOT / "trunk/user/shared/src"
    rc = ROOT / "trunk/user/rc/src"
    netutils = (shared / "netutils.c").read_text()
    netutils_header = (shared / "netutils.h").read_text()
    rc_source = (rc / "rc.c").read_text()
    usb_modem = (rc / "usb_modem.c").read_text()
    net_wan = (rc / "net_wan.c").read_text()
    rc_header = (rc / "rc.h").read_text()
    services_usb = (rc / "services_usb.c").read_text()
    workflow = (ROOT / ".github/workflows/wan-dhcp-callback-stability.yml").read_text()

    require('#include "usb_modem_wan_policy.h"' in netutils,
            "shared NVRAM publisher must use the tested status policy")
    write_callback = function_body(
        netutils,
        "usb_modem_wan_set_temp_int(void *context, const char *name, int value)",
    )
    require("nvram_set_int_temp(name, value)" in write_callback,
            "the checked publisher must wrap the actual temporary NVRAM API")
    publisher = function_body(netutils, "set_usb_modem_dev_wan(int unit, int devnum)")
    publisher = " ".join(publisher.split())
    require("usb_modem_wan_publish_nvram( unit, devnum," in publisher and
            "errno = status;" in publisher,
            "set_usb_modem_dev_wan must return the policy result and preserve errno")
    require("extern int       set_usb_modem_dev_wan(int unit, int devnum);" in netutils_header,
            "shared header must expose the checked setter")
    require("int select_usb_modem_to_wan(void);" in rc_header,
            "WAN selection entrypoint must expose its status")

    wan_setup = function_body(rc_source, "nvram_convert_misc_values(void)")
    assignment = wan_setup.find("status = set_usb_modem_dev_wan(0, 0);")
    check = wan_setup.find("if (status != 0)", assignment)
    returned = wan_setup.find("return status;", check)
    reset = wan_setup.find("reset_wan_vars();", assignment)
    require(assignment >= 0 and check > assignment and returned > check and reset > returned,
            "WAN NVRAM setup must stop before WAN reset if modem selection cannot be cleared")

    boot = function_body(rc_source, "init_router(void)")
    setup_call = boot.find("nvram_setup_status = nvram_convert_misc_values();")
    setup_check = boot.find("if (nvram_setup_status != 0)", setup_call)
    setup_return = boot.find("return INIT_ROUTER_RESULT_FATAL;", setup_check)
    require(setup_call >= 0 and setup_check > setup_call and setup_return > setup_check,
            "PID 1 must abort startup when WAN NVRAM setup fails")

    # The NDIS ifconfig helper is also a required system() operation.
    # Do not merge its encoded wait status into the errno-style WAN result.
    launch = function_body(usb_modem, "launch_wan_usbnet(int unit)")
    interface_call = "interface_wait_status = doSystem("
    interface_call_at = launch.index(interface_call)
    interface_errno_clear_at = launch.rfind("errno = 0;", 0, interface_call_at)
    interface_errno_capture_at = launch.index("interface_command_errno = errno;", interface_call_at)
    interface_normalize_at = launch.index(
        "interface_status = rc_service_system_command_status(",
        interface_errno_capture_at,
    )
    interface_failure_gate = launch.index("if (interface_status != 0)", interface_normalize_at)
    require(
        '"ifconfig %s mtu %d up %s"' in launch
        and interface_errno_clear_at < interface_call_at < interface_errno_capture_at
        < interface_normalize_at < interface_failure_gate
        and '"USB modem WAN interface %s bring-up failed (status=%d, wait_status=%d, errno=%d)"' in launch,
        "NDIS ifconfig startup must clear/capture errno, normalize wait status, and retain diagnostics",
    )
    require("interface_status = doSystem(" not in launch,
            "NDIS interface startup must not propagate a raw wait status")

    # Required NCM/Sierra user-space sessions must return errno-style status,
    # not leak system()'s encoded child wait status into WAN lifecycle callers.
    for signature, command_name in (
        ("ncm_control_network(const char* control_node, int is_start)", "NCM_conn.scr"),
        ("sierra_control_network(const char* control_node, int is_start)", "Sierra_conn.scr"),
    ):
        control = function_body(usb_modem, signature)
        command = 'wait_status = doSystem("/bin/comgt -d /dev/%s -s %s/ppp/3g/%s",'
        command_at = control.index(command)
        errno_clear_at = control.rfind("errno = 0;", 0, command_at)
        errno_capture_at = control.index("command_errno = errno;", command_at)
        normalize = "return rc_service_system_command_status(wait_status, command_errno);"
        normalize_at = control.index(normalize, errno_capture_at)
        require(f'"{command_name}"' in control and
                "int wait_status, command_errno;" in control and
                errno_clear_at < command_at < errno_capture_at < normalize_at,
                f"{signature} must clear/capture errno and normalize the comgt wait status")
        require("return doSystem(" not in control,
                f"{signature} must not expose a raw system() wait status")

    remove = function_body(usb_modem, "safe_remove_usb_modem(void)")
    assignment = remove.find("publish_status = set_usb_modem_dev_wan(0, 0);")
    check = remove.find("if (publish_status != 0)", assignment)
    returned = remove.find("return publish_status;", check)
    require(assignment >= 0 and check > assignment and returned > check,
            "USB modem removal must report a failed WAN-selection reset")

    require('#include "modem_wan_start_policy.h"' in net_wan,
            "WAN modem selection must include its static-inline policy implementation")

    identity = function_body(
        net_wan,
        "wan_modem_identity_snapshot_status(const char *wan_ifname, int unit,",
    )
    compact_identity = "".join(identity.split())
    begin_at = compact_identity.index("wan_nvram_transaction_begin_callback(&transaction)")
    modem_at = compact_identity.index(
        "rc_wan_nvram_copy_value(wan_nvram_transaction_get_callback,&transaction,modem_key,"
    )
    ifname_at = compact_identity.index(
        "rc_wan_nvram_copy_value(wan_nvram_transaction_get_callback,&transaction,ifname_key,"
    )
    proto_at = compact_identity.index(
        "rc_wan_nvram_copy_value(wan_nvram_transaction_get_callback,&transaction,proto_key,"
    )
    end_at = compact_identity.index("wan_nvram_transaction_end_callback(&transaction)")
    require(begin_at < modem_at < ifname_at < proto_at < end_at,
            "WAN DHCP callback identity fields must share one NVRAM transaction")
    resolve_guard = "if(status==0)status=usb_modem_wan_callback_identity_resolve("
    mode_guard = "if(status==0)status=usb_modem_wan_protocol_snapshot_required("
    require(
        resolve_guard in compact_identity and mode_guard in compact_identity and
        compact_identity.index(resolve_guard) < compact_identity.index(mode_guard),
        "identity read/resolve errors must be retained before mode validation",
    )
    for token in (
        "usb_modem_wan_format_nvram_key(",
        "usb_modem_wan_parse_devnum_status(",
        "wan_ipv4_startup_protocol_parse(",
        "usb_modem_wan_callback_identity_resolve(",
        "snapshot_mode == USB_MODEM_WAN_IDENTITY_DHCP_CALLBACK",
        "snapshot_mode == USB_MODEM_WAN_IDENTITY_RUNTIME",
        "if (status == 0)",
        "usb_modem_wan_protocol_snapshot_required(",
        "if (status == 0 && *modem_unit_id == 0)",
        "dhcp_wan_callback_mode_matches(",
        "dhcp_wan_callback_interface_matches(",
    ):
        require(token in identity, "WAN DHCP identity snapshot missing " + token)

    runtime_snapshot = function_body(
        net_wan,
        "wan_up_internal_with_route_status(char *wan_ifname, int unit,",
    )
    runtime_snapshot_compact = "".join(runtime_snapshot.split())
    require(
        "wan_modem_identity_snapshot_status(wan_ifname,unit,USB_MODEM_WAN_IDENTITY_RUNTIME,&modem_unit_id,&wan_proto,&is_manual)" in runtime_snapshot_compact
        and "is_ifunit_modem_status(" not in runtime_snapshot
        and "get_wan_unit_proto_checked_status(" not in runtime_snapshot,
        "WAN-up modem identity and non-modem protocol must come from one NVRAM snapshot",
    )

    modem_classifier = function_body(
        net_wan, "is_ifunit_modem_status(char *wan_ifname, int unit, int *modem_unit_id)"
    )
    require("wan_modem_identity_snapshot_status(" in modem_classifier and
            "get_usb_modem_wan_status(" not in modem_classifier and
            "get_wan_unit_value_copy_status(" not in modem_classifier,
            "modem classification must use the coherent NVRAM snapshot")
    bound_callback = function_body(
        net_wan, "udhcpc_bound(char *wan_ifname, int is_renew_mode)"
    )
    renew_callback = function_body(net_wan, "udhcpc_renew(char *wan_ifname)")
    for callback, name in ((bound_callback, "bound"), (renew_callback, "renew")):
        require("wan_modem_identity_snapshot_status(" in callback and
                "is_ifunit_modem_status(" not in callback and
                "get_wan_unit_proto_checked_status(" not in callback,
                f"DHCP {name} callback must use one atomic identity snapshot")

    usb_policy = (shared / "usb_modem_wan_policy.h").read_text()
    usb_test = (rc / "tests/usb_modem_wan_policy.c").read_text()
    require("usb_modem_wan_callback_identity_resolve(" in usb_policy,
            "WAN DHCP callback identity resolver must remain a shared pure policy")
    require(
        "usb_modem_wan_protocol_snapshot_required(" in usb_policy
        and "USB_MODEM_WAN_IDENTITY_RUNTIME" in usb_policy
        and "test_runtime_snapshot_reads_protocol_only_for_non_modem_wan" in usb_test
        and "test_runtime_snapshot_reads_protocol_only_for_non_modem_wan();" in usb_test,
        "runtime WAN identity/protocol snapshot policy regression is missing",
    )
    for case in (
        "test_dhcp_callback_identity_uses_coherent_modem_ppp_snapshot",
        "test_dhcp_callback_identity_matches_ndis_snapshot_interface",
        "test_dhcp_callback_identity_uses_protocol_when_modem_interface_differs",
        "test_dhcp_callback_identity_propagates_ifname_read_error",
        "test_dhcp_callback_identity_propagates_protocol_read_error",
        "test_dhcp_callback_identity_rejects_unknown_protocol",
        "test_dhcp_callback_identity_skips_protocol_for_non_callback_callers",
        "test_dhcp_callback_identity_rejects_invalid_selectors",
    ):
        require(case + "(void)" in usb_test and case + "();" in usb_test,
                "missing or unregistered USB modem DHCP identity regression " + case)
    require("modem_wan_select_device_status(" in net_wan,
            "WAN modem selection must use the checked device-priority policy")
    select = function_body(net_wan, "select_usb_modem_to_wan(void)")
    assignment = select.find("status = set_usb_modem_dev_wan(0, modem_devnum);")
    check = select.find("if (status != 0)", assignment)
    returned = select.find("return status;", check)
    require(assignment >= 0 and check > assignment and returned > check,
            "WAN selection must return the NVRAM publication failure")
    require_status_propagation(net_wan, "full_restart_wan_with_start_status(int *remote_service_status_out)", "full_restart_wan")
    restart = function_body(net_wan, "full_restart_wan_with_start_status(int *remote_service_status_out)")
    require("if (remote_service_status_out)" in restart and
            "*remote_service_status_out = wan_remote_service_status;" in restart,
            "WAN restart must publish remote listener readiness separately from aggregate startup status")
    require_status_propagation(
        net_wan, "try_wan_reconnect(int try_use_modem, long pause_in_seconds)",
        "try_wan_reconnect",
    )
    require_status_propagation(net_wan, "deferred_wan_connect(void)", "deferred_wan_connect")

    require("modem_remove_status = safe_remove_usb_modem();" in services_usb and
            "if (modem_remove_status != 0)" in services_usb,
            "USB hotplug must keep handling safe_remove_usb_modem failures")

    for path in (
        "scripts/check_usb_modem_dev_wan_status.py",
        "trunk/user/shared/src/usb_modem_wan_policy.h",
        "trunk/user/rc/src/tests/usb_modem_wan_policy.c",
        "trunk/user/rc/src/rc.c",
        "trunk/user/rc/src/usb_modem.c",
    ):
        require(f'"{path}"' in workflow,
                f"WAN workflow path filters must include {path}")
    require("python3 scripts/check_usb_modem_dev_wan_status.py" in workflow,
            "WAN workflow must execute the source contract")

    print("USB modem WAN status propagation source contract: PASS")


if __name__ == "__main__":
    main()
