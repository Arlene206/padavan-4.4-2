#!/usr/bin/env python3
"""Require DHCP retry intent to be latched before WAN/IPTV network mutations."""

from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "trunk/user/rc/src/net_wan.c"
source = SOURCE.read_text()
TRANSITION_POLICY = (ROOT / "trunk/user/rc/src/dhcp_wan_route_transition_policy.h").read_text()
TRANSITION_TEST = (ROOT / "trunk/user/rc/src/tests/dhcp_wan_route_transition_policy.c").read_text()
ZCIP_SOURCE = ROOT / "trunk/user/busybox/busybox-1.24.x/networking/zcip.c"
zcip_source = ZCIP_SOURCE.read_text()
PROCESS_INVENTORY_SOURCE = ROOT / "trunk/user/shared/src/process_inventory.c"
process_inventory_source = PROCESS_INVENTORY_SOURCE.read_text()
PROCESS_INVENTORY_TEST = ROOT / "trunk/user/shared/src/tests/process_inventory.c"
process_inventory_test = PROCESS_INVENTORY_TEST.read_text()


def require(condition: bool, message: str) -> None:
    if not condition:
        raise SystemExit(f"WAN DHCP retry-intent contract: FAIL: {message}")


def function_region(name: str) -> str:
    match = re.search(
        r"static\s+int\s+" + re.escape(name) + r"\s*\(",
        source,
    )
    require(match is not None, f"missing function definition {name}")
    end = source.find("\nstatic int\n", match.end())
    require(end >= 0, f"cannot delimit function {name}")
    return source[match.start():end]


def verify_callback(name: str, interface_name: str, marker_prefix: str) -> None:
    body = function_region(name)
    preflight = re.search(
        r"publish_status\s*=\s*dhcp_wan_bound_retry_markers_prepare\s*"
        r"\((?P<args>[^;]*)\)\s*;\s*"
        r"if\s*\(\s*publish_status\s*!=\s*0\s*\)\s*"
        r"\{(?P<failure>.*?)\n\s*\}",
        body,
        re.S,
    )
    require(preflight is not None, f"{name} must abort on retry-marker preflight failure")
    args = preflight.group("args")
    require("wan_dhcp_retry_marker_write" in args and marker_prefix in args,
            f"{name} uses the correct retry-marker writer/prefix")
    require("return publish_status;" in preflight.group("failure"),
            f"{name} returns the original preflight error")
    preflight_end = preflight.end()
    for operation in (
        "wan_dhcp_interface_clear",
        "dhcp_wan_interface_apply",
        "dhcp_wan_route_transition_apply",
    ):
        operation_at = body.find(operation)
        require(operation_at >= 0, f"{name} retains {operation}")
        require(preflight_end < operation_at,
                f"{name} latches retry intent before {operation}")
    require(
        body.find("dhcp_wan_bound_retry_markers_publish(") > preflight_end,
        f"{name} publishes the final lease/route/MTU result after applying the lease",
    )
    overlap = re.search(
        r"if\s*\(\s*dhcp_wan_bound_overlap_is_rejected_renewal\s*"
        r"\(\s*overlaps_lan\s*,\s*is_renew_mode\s*,\s*"
        r"previous_overlaps_lan\s*\)\s*\)\s*"
        r"\{(?P<preserve>.*?)\n\s*\}",
        body,
        re.S,
    )
    require(overlap is not None and preflight_end < overlap.start(),
            f"{name} checks LAN overlap after retry-marker preflight")
    require("return 0;" in overlap.group("preserve") and
            "retry remains pending" in overlap.group("preserve"),
            f"{name} rejects overlapping RENEW only while the previous address is proven safe")
    overlap_compact = "".join(body.split())
    overlap_assignment = overlap_compact.find("overlaps_lan=is_same_subnet2(")
    unknown_assignment = overlap_compact.find("previous_overlaps_lan=-1;", overlap_assignment)
    previous_guard = overlap_compact.find(
        "if(dhcp_lease_ipv4_host_is_valid(old_ip,old_mask)&&dhcp_lease_ipv4_host_is_valid(lan_ip,lan_nm))",
        unknown_assignment,
    )
    previous_compare = overlap_compact.find(
        "previous_overlaps_lan=is_same_subnet2(old_ip,lan_ip,old_mask,lan_nm);",
        previous_guard,
    )
    policy_gate = overlap_compact.find(
        "if(dhcp_wan_bound_overlap_is_rejected_renewal(overlaps_lan,is_renew_mode,previous_overlaps_lan)){",
        previous_compare,
    )
    require(
        overlap_assignment >= 0 and
        overlap_assignment < unknown_assignment < previous_guard < previous_compare < policy_gate and
        "previous_overlaps_lan==0" in TRANSITION_POLICY.replace(" ", ""),
        f"{name} treats missing or malformed previous lease metadata as unknown, not safe",
    )
    for operation in (
        "wan_dhcp_interface_clear",
        "dhcp_wan_interface_apply",
        "dhcp_wan_route_transition_apply",
        "wan_dhcp_bound_snapshot_add",
    ):
        operation_at = body.find(operation)
        require(operation_at >= 0, f"{name} retains {operation}")
        require(overlap.end() < operation_at,
                f"{name} rejects overlapping RENEW before {operation}")
    require(interface_name in body,
            f"{name} keeps its expected callback interface")


verify_callback("udhcpc_bound", "wan_ifname", "prefix")
verify_callback("udhcpc_viptv_bound", "man_ifname", '"manv_"')

# The main applet entrypoint check is not enough for teardown: a config
# change can happen while the callback is queued for execution. Revalidate
# the current WAN protocol/manual mode and interface before any deconfig
# operation that can remove the current owner's address or routes.
deconfig_body = function_region("udhcpc_deconfig")
deconfig_compact = "".join(deconfig_body.split())
deconfig_guard = deconfig_compact.index(
    "identity_status=wan_interface_callback_status(wan_ifname,is_zcip);"
)
deconfig_reject = deconfig_compact.index(
    "if(identity_status!=0){", deconfig_guard
)
deconfig_return = deconfig_compact.index(
    "returnidentity_status;", deconfig_reject
)
deconfig_first_mutation = deconfig_compact.index(
    'interface_status=ifconfig(wan_ifname,IFUP,"0.0.0.0",NULL);'
)
deconfig_route_cleanup = min(
    deconfig_compact.index("man_down_internal(wan_ifname,unit,reset_man_address);"),
    deconfig_compact.index("wan_down_internal(wan_ifname,unit,0,0);"),
)
require(
    deconfig_guard < deconfig_reject < deconfig_return <
    deconfig_first_mutation < deconfig_route_cleanup and
    "wan_interface_callback_status(wan_ifname,is_zcip)" in deconfig_compact,
    "WAN DHCP/ZeroConf deconfig revalidates the required current mode and interface before address/route cleanup",
)


# The udhcpc entry-point check is not sufficient on its own: a callback can
# pass it, then observe a same-ifname static/PPPoE-MAN reconfiguration when
# its lease handler takes the later modem/protocol snapshot. Revalidate the
# dynamic mode before the second transaction closes and before side effects.
identity_snapshot = function_region("wan_modem_identity_snapshot_status")
identity_compact = "".join(identity_snapshot.split())
mode_snapshot_required = identity_compact.index(
    "if(status==0)status=usb_modem_wan_protocol_snapshot_required("
)
mode_snapshot_branch = identity_compact.index(
    "if(status==0&&snapshot_mode==USB_MODEM_WAN_IDENTITY_DHCP_CALLBACK){"
)
mode_snapshot_ifname = identity_compact.index(
    "status=rc_wan_nvram_copy_value("
    "wan_nvram_transaction_get_callback,&transaction,configured_ifname_key,"
    "configured_ifname,sizeof(configured_ifname));"
)
mode_snapshot_transport = identity_compact.index(
    "status=rc_wan_nvram_copy_value("
    "wan_nvram_transaction_get_callback,&transaction,ifname_key,"
    "configured_transport_ifname,sizeof(configured_transport_ifname));"
)
mode_snapshot_proto = identity_compact.index(
    "status=rc_wan_nvram_copy_value("
    "wan_nvram_transaction_get_callback,&transaction,proto_key,"
    "proto_text,sizeof(proto_text));"
)
mode_snapshot_parse = identity_compact.index(
    "status=wan_ipv4_startup_protocol_parse(proto_text,"
)
mode_snapshot_resolve = identity_compact.index(
    "if(status==0&&*modem_unit_id==0)"
    "status=usb_modem_wan_callback_identity_resolve("
)
mode_snapshot_address = identity_compact.index(
    "status=rc_wan_nvram_copy_value("
    "wan_nvram_transaction_get_callback,&transaction,manual_address_key,"
    "manual_address,sizeof(manual_address));"
)
mode_snapshot_selector = identity_compact.index(
    "if(status==0&&dhcp_wan_callback_manual_selector_required(proto_text)){"
)
mode_snapshot_selector_read = identity_compact.index(
    "manual_mode_key,manual_mode_text,sizeof(manual_mode_text)"
)
mode_snapshot_selector_parse = identity_compact.index(
    "rc_wan_nvram_parse_int_value(manual_mode_text,&pppoe_manual_mode)"
)
mode_snapshot_mode_check = identity_compact.index(
    "if(!dhcp_wan_callback_mode_matches("
    "proto_text,pppoe_manual_mode,manual_address_valid,0))status=ENODEV;"
)
mode_snapshot_interface_check = identity_compact.index(
    "if(status==0&&!dhcp_wan_callback_interface_matches("
    "wan_ifname,configured_ifname,configured_transport_ifname))status=ENODEV;"
)
mode_snapshot_close = identity_compact.index(
    "api_result=wan_nvram_transaction_end_callback(&transaction);"
)
require(
    'snprintf(manual_mode_key,sizeof(manual_mode_key),"wan%d_pppoe_man",unit)' in identity_compact and
    'snprintf(manual_address_key,sizeof(manual_address_key),"wan%d_man_ipaddr",unit)' in identity_compact and
    'snprintf(configured_ifname_key,sizeof(configured_ifname_key),"wan%d_ifname",unit)' in identity_compact and
    'snprintf(ifname_key,sizeof(ifname_key),"wan%d_ifname_t",unit)' in identity_compact and
    mode_snapshot_required < mode_snapshot_branch < mode_snapshot_ifname <
    mode_snapshot_transport < mode_snapshot_proto < mode_snapshot_parse <
    mode_snapshot_resolve < mode_snapshot_address < mode_snapshot_selector <
    mode_snapshot_selector_read < mode_snapshot_selector_parse <
    mode_snapshot_mode_check < mode_snapshot_interface_check < mode_snapshot_close and
    "dhcp_wan_manual_endpoint_address_is_valid(manual_address)" in identity_compact and
    "dhcp_wan_callback_manual_selector_required(proto_text)" in identity_compact and
    "status=rc_wan_nvram_copy_value(wan_nvram_transaction_get_callback,&transaction,configured_ifname_key,configured_ifname,sizeof(configured_ifname));" in identity_compact and
    "status=rc_wan_nvram_copy_value(wan_nvram_transaction_get_callback,&transaction,ifname_key,configured_transport_ifname,sizeof(configured_transport_ifname));" in identity_compact and
    "if(status==0&&!dhcp_wan_callback_interface_matches(wan_ifname,configured_ifname,configured_transport_ifname))status=ENODEV;" in identity_compact,
    "WAN DHCP callback mode, logical/transport identity, protocol and manual selectors must be revalidated in one checked transaction",
)

# An unchanged DHCP lease must still be checked against the *current* LAN
# subnet. Otherwise a LAN reconfiguration can leave an old WAN/IPTV address
# overlapping the LAN forever because the renew fast path skips BOUND.
renew_overlap_helper = function_region("wan_dhcp_renew_lan_overlap_status")
renew_overlap_helper_compact = "".join(renew_overlap_helper.split())
require(
    'fields[0].param_name = "lan_ipaddr"' in renew_overlap_helper and
    'fields[1].param_name = "lan_netmask"' in renew_overlap_helper and
    "rc_wan_nvram_copy_snapshot(" in renew_overlap_helper and
    "dhcp_lease_ipv4_host_is_valid(lease_ip, lease_netmask)" in renew_overlap_helper and
    "dhcp_lease_ipv4_host_is_valid(lan_ipaddr, lan_netmask)" in renew_overlap_helper and
    "is_same_subnet2(lease_ip,lan_ipaddr,lease_netmask,lan_netmask)" in renew_overlap_helper_compact,
    "WAN/IPTV renew overlap helper uses one validated transactional LAN subnet snapshot",
)
for renew_name, callback_name, expected_call in (
    ("udhcpc_renew", "WAN", "returnudhcpc_bound(wan_ifname,1);"),
    ("udhcpc_viptv_renew", "IPTV", "returnudhcpc_viptv_bound(man_ifname,1);"),
):
    renew_body = function_region(renew_name)
    renew_compact = "".join(renew_body.split())
    overlap_call = renew_compact.index("wan_dhcp_renew_lan_overlap_status(")
    overlap_error = renew_compact.index("if(lan_overlap_status!=0)", overlap_call)
    overlap_gate = renew_compact.index("if(overlaps_lan)", overlap_error)
    rebind = renew_compact.index(expected_call, overlap_gate)
    first_route_option = renew_compact.index('safe_getenv("staticroutes")', overlap_call)
    require(
        overlap_call < overlap_error < overlap_gate < rebind < first_route_option,
        f"{callback_name} renew rechecks current LAN overlap before its unchanged-lease fast path",
    )


# DHCP startup options must be selected from a single coherent NVRAM state.
WAN_NVRAM_POLICY = (
    ROOT / "trunk/user/rc/src/wan_nvram_status_policy.h"
).read_text()
WAN_NVRAM_TEST = (
    ROOT / "trunk/user/rc/src/tests/wan_nvram_status_policy.c"
).read_text()
wan_start_begin = source.index("int start_udhcpc_wan(")
wan_start_end = source.index("\nint start_udhcpc_viptv(", wan_start_begin)
wan_start = source[wan_start_begin:wan_start_end]
require(
    '"wan%d_hostname"' in wan_start and '"wan%d_vci"' in wan_start and
    '"dr_enable_x"' in wan_start and '"ip6_service"' in wan_start and
    "rc_wan_udhcpc_option_snapshot_read_with(" in wan_start and
    "option_snapshot.hostname" in wan_start and
    "option_snapshot.vendor_class" in wan_start and
    "option_snapshot.request_dynamic_routes" in wan_start and
    "option_snapshot.request_6rd_options" in wan_start and
    "get_ipv6_type_status(" not in wan_start and
    "get_wan_unit_value_copy_status(" not in wan_start and
    "get_nvram_match_checked_status(" not in wan_start,
    "WAN udhcpc startup uses one transactional hostname/VCI/routes/6rd service snapshot",
)
require(
    "rc_wan_udhcpc_option_snapshot_read_with(" in WAN_NVRAM_POLICY and
    "request_6rd_options" in WAN_NVRAM_POLICY and
    "test_transactional_udhcpc_start_options_snapshot()" in WAN_NVRAM_TEST and
    "test_transactional_udhcpc_ipv4_only_snapshot_skips_ipv6_selector();" in WAN_NVRAM_TEST and
    "test_transactional_udhcpc_unknown_ipv6_service_skips_6rd_options();" in WAN_NVRAM_TEST and
    "fake.read_error = EACCES;" in WAN_NVRAM_TEST and
    "fake.end_error = EIO;" in WAN_NVRAM_TEST and
    "for (missing_at = 0; missing_at < 4; ++missing_at)" in WAN_NVRAM_TEST,
    "WAN DHCP option snapshot has IPv6-selector, missing-key, per-key read-failure and transaction-close regressions",
)

# BOUND snapshots trim route text before storing it, while DHCP RENEW permits a
# single harmless trailing separator. Both renew paths must compare the
# canonical route content rather than spuriously rerunning the destructive
# BOUND route transition for formatting-only differences.
for renew_name in ("udhcpc_renew", "udhcpc_viptv_renew"):
    renew_body = function_region(renew_name)
    require(
        renew_body.count("dhcp_lease_route_text_snapshot_matches(") == 3,
        f"{renew_name} compares RFC, Microsoft and legacy route snapshots canonically",
    )
    require(
        "strcmp(previous_state.routes_rfc" not in renew_body and
        "strcmp(previous_state.routes_ms" not in renew_body and
        "strcmp(previous_state.routes," not in renew_body,
        f"{renew_name} does not treat harmless route-option trailing spaces as lease changes",
    )

# The previous WAN lease is untrusted persisted state. Apply the same strict
# usable-unicast validation on both delete and rollback paths.
route_restore = function_region("wan_dhcp_restore_old_routes")
require(
    "context->allow_direct_gateway ?" in route_restore and
    "dhcp_wan_route_transition_old_gateway_is_valid_or_direct(context->old_gateway)" in route_restore and
    "dhcp_wan_route_transition_old_gateway_is_valid(context->old_gateway)" in route_restore,
    "route rollback allows the exact on-link sentinel only for IPTV",
)
delete_host = function_region("wan_dhcp_delete_old_host_route")
require(
    "dhcp_wan_route_transition_delete_removed(status)" in delete_host and
    "context->old_host_route_removed = 1;" in delete_host and
    "return status;" in delete_host,
    "WAN host-route rollback records only a confirmed successful delete",
)
delete_default = function_region("wan_dhcp_delete_old_default_route")
require(
    "context->remove_dhcp_routes" in delete_default and
    "dhcp_wan_route_transition_old_default_is_manifest_direct(" in delete_default and
    "return 0;" in delete_default and
    "dhcp_wan_route_transition_delete_removed(status)" in delete_default and
    "context->old_default_route_removed = 1;" in delete_default and
    "return status;" in delete_default,
    "manifest-owned direct defaults skip legacy deletion and only confirmed deletes are tracked",
)
require(
    "dhcp_wan_route_transition_old_default_is_manifest_direct(" in route_restore and
    "context->old_routes_rfc" in route_restore and
    "context->old_routes_ms" in route_restore and
    "context->old_host_route_removed" in route_restore and
    "context->old_default_route_removed" in route_restore and
    "context->old_default_route_removed &&" in route_restore and
    "!old_default_is_manifest_direct" in route_restore,
    "only direct classless defaults suppress the separate legacy gateway restore",
)
direct_default_helper_start = TRANSITION_POLICY.index("dhcp_wan_route_transition_old_default_is_manifest_direct(")
direct_default_helper_end = TRANSITION_POLICY.index(chr(10) + "}", direct_default_helper_start)
direct_default_helper = TRANSITION_POLICY[direct_default_helper_start:direct_default_helper_end]
require(
    'strcmp(old_gateway, "0.0.0.0")' in direct_default_helper and
    'strcmp(classless_gateway, "0.0.0.0")' in direct_default_helper,
    "only exact direct classless /0 suppresses the separate interface-metric default",
)
viptv_deconfig = function_region("manv_route_deconfig")
require(
    "dhcp_wan_route_transition_old_gateway_is_valid_or_direct(old_gateway) &&" in viptv_deconfig and
    "dhcp_wan_route_transition_old_default_is_manifest_direct(old_gateway, route_storage[1], route_storage[2])" in viptv_deconfig,
    "IPTV deconfig leaves direct manifest defaults to owner cleanup but deletes separate unicast defaults",
)
delete_dhcp_routes = function_region("wan_dhcp_delete_old_dhcp_routes")
wan_bound = function_region("udhcpc_bound")
viptv_bound = function_region("udhcpc_viptv_bound")
require(
    "dhcp_route_cleanup_owned_snapshot(" in delete_dhcp_routes and
    "&context->owned_route_snapshot" in delete_dhcp_routes and
    "&context->owned_route_snapshot_count" in delete_dhcp_routes,
    "WAN/IPTV teardown captures actual owner-manifest entries before deletion",
)
require(
    "context->owned_route_snapshot_count" in route_restore and
    "dhcp_route_ownership_add_ex(" in route_restore and
    "&context->owned_route_snapshot[i]" in route_restore and
    "control_dhcp_routes(" not in route_restore and
    "dhcp_wan_route_transition_restore_dhcp_snapshot(" not in route_restore,
    "rollback restores actual owner-manifest entries without raw DHCP option replay",
)
require(
    "memset(&route_context, 0, sizeof(route_context));" in wan_bound and
    wan_bound.count("wan_dhcp_route_transition_snapshot_release(&route_context);") >= 5 and
    "memset(&route_context, 0, sizeof(route_context));" in viptv_bound and
    viptv_bound.count("wan_dhcp_route_transition_snapshot_release(&route_context);") >= 3,
    "WAN/IPTV snapshot memory is initialized and released on every callback exit",
)
require(
    "route_context.old_routes = previous_text[WAN_DHCP_BOUND_ROUTES];" in wan_bound and
    "route_context.old_routes_rfc = previous_text[WAN_DHCP_BOUND_ROUTES_RFC];" in wan_bound and
    "route_context.old_routes_ms = previous_text[WAN_DHCP_BOUND_ROUTES_MS];" in wan_bound,
    "normal WAN passes its previous route tuple into transition rollback",
)
require(
    "route_context.old_routes = previous_text[3];" in viptv_bound and
    "route_context.old_routes_rfc = previous_text[5];" in viptv_bound and
    "route_context.old_routes_ms = previous_text[4];" in viptv_bound,
    "IPTV passes its previous route tuple into transition rollback",
)
require(
    "dhcp_wan_route_transition_delete_removed(int operation_status)" in TRANSITION_POLICY and
    "return operation_status == 0;" in TRANSITION_POLICY,
    "only a raw successful route delete is considered rollback-owned",
)
require(
    "route_context.remove_dhcp_routes = 0;" not in source,
    "rollback never discards the old DHCP route restore after an NVRAM rollback error",
)
wan_bound = function_region("udhcpc_bound")
require(
    "route_context.allow_direct_gateway = 0;" in wan_bound,
    "normal WAN route cleanup does not allow the direct-route sentinel",
)
viptv_bound = function_region("udhcpc_viptv_bound")
require(
    "route_context.allow_direct_gateway = 1;" in viptv_bound and
    "dhcp_wan_route_transition_old_gateway_is_valid_or_direct(old_gateway), 1," in viptv_bound,
    "IPTV route transition deletes and can restore an on-link default route",
)
wan_bound = function_region("udhcpc_bound")
require(
    wan_bound.count("dhcp_wan_route_transition_old_gateway_is_valid(old_gateway)") == 2,
    "old DHCP host/default routes are deleted only for a usable unicast gateway",
)
viptv_bound = function_region("udhcpc_viptv_bound")
require(
    "dhcp_wan_route_transition_old_gateway_is_valid_or_direct(old_gateway), 1," in viptv_bound,
    "old IPTV DHCP default route is deleted for usable unicast and the exact on-link sentinel",
)

def callback_compact(callback_body: str) -> str:
    return "".join(callback_body.split())

def require_diagnostic_errno_order(
    callback_body: str, status_name: str, diagnostic: str
) -> None:
    compact_body = callback_compact(callback_body)
    log = compact_body.index(diagnostic)
    gate = compact_body.rfind(f"if({status_name}!=0){{", 0, log)
    assert gate >= 0, f"missing {status_name} failure gate before diagnostic"
    restore = compact_body.index(f"errno={status_name};", log)
    ret = compact_body.index(f"return{status_name};", restore)
    require(
        gate < log < restore < ret,
        f"{status_name} restores primary errno after diagnostics and before returning",
    )

for (
    callback_body,
    callback_label,
    previous_tuple_token,
    malformed_gateway_token,
    lan_snapshot_token,
    retry_marker_token,
) in (
    (
        wan_bound,
        "WAN",
        "previousDHCPNVRAMtuple",
        "rejectedmalformedstoredDHCPgateway",
        "cannotsnapshotLANsubnetbeforeWANDHCPoverlapcheck",
        "cannotlatchDHCPretrystatebeforeapplyinglease",
    ),
    (
        viptv_bound,
        "IPTV",
        "previousIPTVDHCPNVRAMtuple",
        "rejectedmalformedstoredIPTVDHCPgateway",
        "cannotsnapshotLANsubnetbeforeIPTVDHCPoverlapcheck",
        "cannotlatchIPTVDHCPretrystatebeforeapplyinglease",
    ),
):
    require_diagnostic_errno_order(
        callback_body,
        "snapshot_status",
        f'logmessage(log_prefix,"%s(%s)cannotsnapshot{previous_tuple_token}',
    )
    require_diagnostic_errno_order(
        callback_body,
        "snapshot_status",
        f'logmessage(log_prefix,"%s(%s){malformed_gateway_token}',
    )
    require_diagnostic_errno_order(
        callback_body,
        "lan_config_status",
        f'logmessage(log_prefix,"{lan_snapshot_token}',
    )
    require_diagnostic_errno_order(
        callback_body,
        "publish_status",
        f'logmessage(log_prefix,"{retry_marker_token}',
    )

    compact_body = callback_compact(callback_body)
    route_gate = compact_body.index("if(route_cleanup_status!=0){")
    route_log = compact_body.index(
        'logmessage(log_prefix,"failedtoremovepreviousDHCProuteinventory'
        if callback_label == "WAN"
        else 'logmessage(log_prefix,"previousIPTVrouteteardownincomplete',
        route_gate,
    )
    route_release = compact_body.index(
        "wan_dhcp_route_transition_snapshot_release(&route_context);",
        route_log,
    )
    route_errno = compact_body.index("errno=route_cleanup_status;", route_release)
    route_return = compact_body.index("returnroute_cleanup_status;", route_errno)
    require(
        route_gate < route_log < route_release < route_errno < route_return,
        f"{callback_label} route teardown preserves primary errno through rollback cleanup",
    )

    snapshot_abort = compact_body.index(
        "snapshot_abort_status=dhcp_wan_route_transition_abort_snapshot("
    )
    snapshot_release = compact_body.index(
        "wan_dhcp_route_transition_snapshot_release(&route_context);",
        snapshot_abort,
    )
    snapshot_errno = compact_body.index("errno=snapshot_abort_status;", snapshot_release)
    snapshot_return = compact_body.index("returnsnapshot_abort_status;", snapshot_errno)
    require(
        snapshot_abort < snapshot_release < snapshot_errno < snapshot_return,
        f"{callback_label} snapshot abort preserves primary publication errno",
    )

def require_interface_failure_errno(callback_body: str, callback_label: str) -> None:
    compact_body = callback_compact(callback_body)
    capture = (
        "interface_failure_errno=rc_service_start_first_negative_errno("
        "0,0,interface_status,errno);"
    )
    for operation in (
        "wan_dhcp_interface_clear(&interface_context)",
        "dhcp_wan_interface_apply(",
    ):
        call = compact_body.index(f"interface_status={operation}")
        reset = compact_body.rfind("errno=0;", 0, call)
        require(
            reset >= 0 and compact_body[reset + len("errno=0;"):call] == "",
            f"{callback_label} clears stale errno immediately before {operation}",
        )
        statement_end = compact_body.index(";", call)
        require(
            compact_body[statement_end + 1:].startswith(capture),
            f"{callback_label} captures errno immediately after {operation}",
        )
        failure_gate = compact_body.index("if(interface_status!=0){", statement_end)
        failure_return = compact_body.index("returninterface_status;", failure_gate)
        restore = compact_body.rfind(
            "errno=interface_failure_errno;", failure_gate, failure_return
        )
        last_log = compact_body.rfind("logmessage(", failure_gate, failure_return)
        require(
            last_log >= 0 and last_log < restore < failure_return,
            f"{callback_label} restores primary interface errno after failure diagnostics",
        )

require_interface_failure_errno(wan_bound, "WAN")
require_interface_failure_errno(viptv_bound, "IPTV")

wan_compact = callback_compact(wan_bound)
for message in (
    "cannot prepare reverse DHCP lease snapshot",
    "cannot restore committed DHCP lease snapshot after 6rd failure",
):
    diagnostic = wan_compact.index(
        f'logmessage(log_prefix,"{"".join(message.split())}'
    )
    release = wan_compact.index(
        "wan_dhcp_route_transition_snapshot_release(&route_context);",
        diagnostic,
    )
    restore = wan_compact.index("errno=snapshot_status;", release)
    ret = wan_compact.index("returnsnapshot_status;", restore)
    require(
        diagnostic < release < restore < ret,
        f"{message} preserves original WAN snapshot errno after rollback cleanup",
    )

viptv_deconfig = function_region("manv_route_deconfig")
require(
    "dhcp_wan_route_transition_old_gateway_is_valid_or_direct(old_gateway) &&" in viptv_deconfig and
    "dhcp_wan_route_transition_old_default_is_manifest_direct(old_gateway, route_storage[1], route_storage[2])" in viptv_deconfig,
    "IPTV deconfig removes the separate unicast default but leaves a direct classless default to its manifest",
)
man_down = function_region("man_down_internal")
require(
    "if (dhcp_wan_route_transition_old_gateway_is_valid(man_gate))" in man_down and
    "wan_ipv4_legacy_literal_is_usable_unicast(man_addr)" in man_down and
    '"192.0.2"' in TRANSITION_TEST and
    '"0300.0000.0002.0001"' in TRANSITION_TEST,
    "MAN teardown accepts legacy IPv4 snapshots only for safe old-route cleanup",
)
require(
    "dhcp_wan_route_transition_man_gateway_snapshot_status(man_gate,1,wan_ipv4_legacy_literal_is_usable_unicast(man_addr),dhcp_lease_netmask_is_valid(man_mask))"
    in "".join(man_down.split()) and
    "preserving route metadata for retry" in man_down,
    "MAN teardown retains route metadata when its gateway/address/netmask snapshot is incomplete",
)
require(
    "dhcp_wan_route_transition_old_gateway_snapshot_status(old_gateway,1)" in
    "".join(viptv_deconfig.split()) and
    "retaining lease metadata for retry" in viptv_deconfig,
    "IPTV DECONFIG fails closed on malformed persisted gateway metadata",
)
require(
    "dhcp_wan_route_transition_old_gateway_snapshot_status(old_gateway,1)" in
    "".join(wan_bound.split()) and
    "preserving previous lease and routes" in wan_bound and
    "dhcp_wan_route_transition_old_gateway_snapshot_status(old_gateway,1)" in
    "".join(viptv_bound.split()),
    "WAN/IPTV BOUND rejects malformed old gateways before mutating the active lease",
)
viptv_dhcp_compact = "".join(viptv_bound.split())
zero_conf_wan = function_region("zcip_bound")
zero_conf_iptv = function_region("zcip_viptv_bound")
zero_conf_iptv_compact = "".join(zero_conf_iptv.split())
zero_conf_wan_compact = "".join(zero_conf_wan.split())

def require_viptv_snapshot_identity(callback_compact: str, required_mode: int, label: str) -> None:
    snapshot = callback_compact.index("rc_wan_nvram_copy_snapshot(")
    mode_check = callback_compact.index(
        f"dhcp_viptv_callback_mode_matches(configured_viptv_mode,{required_mode})"
    )
    interface_check = callback_compact.index(
        "dhcp_viptv_callback_interface_matches(man_ifname,published_viptv_ifname)"
    )
    mutation_candidates = [
        position for marker in (
            "dhcp_wan_interface_apply(",
            "dhcp_wan_interface_clear(",
            "dhcp_wan_route_transition_zero_conf_previous_state_status("
        )
        for position in [callback_compact.find(marker)]
        if position >= 0
    ]
    mutation = min(mutation_candidates)
    require(
        'param_name="viptv_mode"' in callback_compact and
        'param_name="viptv_ifname"' in callback_compact and
        "previous_snapshot_fields[previous_snapshot_count].destination=viptv_mode_text;" in callback_compact and
        "previous_snapshot_fields[previous_snapshot_count].destination=viptv_ifname_text;" in callback_compact and
        "wan_nvram_transaction_begin_callback" in callback_compact and
        "wan_nvram_transaction_get_callback" in callback_compact and
        "wan_nvram_transaction_end_callback" in callback_compact and
        snapshot < mode_check < mutation and
        snapshot < interface_check < mutation,
        f"{label} revalidates the same published mode/interface snapshot before side effects",
    )

require_viptv_snapshot_identity(viptv_dhcp_compact, 0, "IPTV DHCP BOUND")
require_viptv_snapshot_identity(zero_conf_iptv_compact, 1, "IPTV ZeroConf BOUND")
zero_conf_identity_fields = (
    "wan_callback_nvram_key(ifname_key,sizeof(ifname_key),unit,\"ifname\")",
    "wan_callback_nvram_key(ifname_t_key,sizeof(ifname_t_key),unit,\"ifname_t\")",
    "wan_callback_nvram_key(proto_key,sizeof(proto_key),unit,\"proto\")",
    "wan_callback_nvram_key(manual_mode_key,sizeof(manual_mode_key),unit,\"pppoe_man\")",
    "wan_callback_nvram_key(manual_address_key,sizeof(manual_address_key),unit,\"man_ipaddr\")",
)
require(
    all(field in zero_conf_wan_compact for field in zero_conf_identity_fields) and
    "previous_snapshot_fields[previous_snapshot_count].param_name=ifname_key;" in zero_conf_wan_compact and
    "previous_snapshot_fields[previous_snapshot_count].param_name=ifname_t_key;" in zero_conf_wan_compact and
    "previous_snapshot_fields[previous_snapshot_count].param_name=proto_key;" in zero_conf_wan_compact and
    "previous_snapshot_fields[previous_snapshot_count].param_name=manual_mode_key;" in zero_conf_wan_compact and
    "previous_snapshot_fields[previous_snapshot_count].param_name=manual_address_key;" in zero_conf_wan_compact and
    "previous_snapshot_fields,(unsignedint)previous_snapshot_count,wan_nvram_transaction_begin_callback" in zero_conf_wan_compact and
    "dhcp_wan_callback_mode_matches(proto_text,pppoe_manual_mode,manual_address_valid,1)" in zero_conf_wan_compact and
    "dhcp_wan_callback_interface_matches(man_ifname,configured_ifname,configured_transport_ifname)" in zero_conf_wan_compact,
    "ZeroConf WAN validates protocol/manual mode and logical/transport identity in the same lease snapshot",
)
identity_snapshot_at = zero_conf_wan_compact.index("rc_wan_nvram_copy_snapshot(")
identity_mode_at = zero_conf_wan_compact.index(
    "dhcp_wan_callback_mode_matches(proto_text,pppoe_manual_mode,manual_address_valid,1)"
)
identity_interface_at = zero_conf_wan_compact.index(
    "dhcp_wan_callback_interface_matches(man_ifname,configured_ifname,configured_transport_ifname)"
)
identity_apply_at = zero_conf_wan_compact.index("dhcp_wan_interface_apply(")
require(
    identity_snapshot_at < identity_mode_at < identity_apply_at and
    identity_snapshot_at < identity_interface_at < identity_apply_at,
    "ZeroConf WAN rejects a stale mode/interface before changing the address",
)

def require_interface_apply_failure_errno(callback_body: str, callback_label: str) -> None:
    compact_body = callback_compact(callback_body)
    call = compact_body.index("interface_status=dhcp_wan_interface_apply(")
    reset = compact_body.rfind("errno=0;", 0, call)
    require(
        reset >= 0 and compact_body[reset + len("errno=0;"):call] == "",
        f"{callback_label} clears stale errno immediately before interface apply",
    )
    statement_end = compact_body.index(";", call)
    capture = (
        "interface_failure_errno=rc_service_start_first_negative_errno("
        "0,0,interface_status,errno);"
    )
    require(
        compact_body[statement_end + 1:].startswith(capture),
        f"{callback_label} captures errno immediately after interface apply",
    )
    failure_gate = compact_body.index("if(interface_status!=0){", statement_end)
    failure_return = compact_body.index("returninterface_status;", failure_gate)
    restore = compact_body.rfind(
        "errno=interface_failure_errno;", failure_gate, failure_return
    )
    last_log = compact_body.rfind("logmessage(", failure_gate, failure_return)
    require(
        last_log >= 0 and last_log < restore < failure_return,
        f"{callback_label} restores primary interface errno after failure diagnostics",
    )

require_interface_apply_failure_errno(zero_conf_wan, "ZeroConf WAN")
require_interface_apply_failure_errno(zero_conf_iptv, "ZeroConf IPTV")
require(
    "dhcp_wan_route_transition_zero_conf_previous_state_status(" in zero_conf_wan and
    "WAN_ZCIP_SNAPSHOT_ROUTES" in zero_conf_wan and
    zero_conf_wan.index("dhcp_wan_route_transition_zero_conf_previous_state_status(") <
    zero_conf_wan.index("dhcp_wan_interface_apply("),
    "ZeroConf WAN refuses takeover before interface mutation when previous DHCP route metadata remains",
)
require(
    "dhcp_wan_route_transition_zero_conf_previous_state_status(" in zero_conf_iptv and
    "WAN_ZCIP_VIPTV_SNAPSHOT_ROUTES" in zero_conf_iptv and
    zero_conf_iptv.index("dhcp_wan_route_transition_zero_conf_previous_state_status(") <
    zero_conf_iptv.index("dhcp_wan_interface_apply("),
    "ZeroConf IPTV refuses takeover before interface mutation when previous DHCP route metadata remains",
)
for callback_name, callback_body in (
    ("zcip_bound", zero_conf_wan),
    ("zcip_viptv_bound", zero_conf_iptv),
):
    preflight_at = callback_body.index(
        "dhcp_wan_route_transition_zero_conf_previous_state_status("
    )
    reject_at = callback_body.index("if (snapshot_status != 0) {", preflight_at)
    reject_end = callback_body.index("\n\t}", reject_at)
    reject_body = callback_body[reject_at:reject_end]
    require(
        "return snapshot_status;" in reject_body and
        "dhcp_wan_interface_apply(" not in reject_body,
        f"{callback_name} rejects a previous-route preflight without mutating the interface",
    )
require(
    "return route_setup_status;" not in zero_conf_wan and
    "route setup is incomplete" in zero_conf_wan and
    "return 0;" in zero_conf_wan and
    "return start_igmpproxy(man_ifname);" not in zero_conf_iptv and
    "multicast startup is incomplete" in zero_conf_iptv and
    "return 0;" in zero_conf_iptv,
    "ZeroConf callback reports success once the address snapshot is committed despite optional route/multicast errors",
)
zcip_compact = "".join(zcip_source.split())
require(
    'config_status=run(script_argv,"config",chosen_nip);' in zcip_compact and
    'if(config_status!=0){' in zcip_compact and
    'bb_error_msg("configcallbackfailed' in zcip_compact and
    'returnEXIT_FAILURE;' in zcip_compact,
    "BusyBox zcip exits when config callback rejects the candidate",
)
require(
    'opts=getopt32(argv,"fqr:l:vi",&r_opt,&l_opt,&verbose);' in zcip_compact and
    '#defineIPTV_INSTANCE(opts&32)' in zcip_compact and
    'if(IPTV_INSTANCE){' in zcip_compact and
    'prctl(PR_SET_NAME,"zcip-viptv",0,0,0)!=0' in zcip_compact and
    'strlen(original_argv[0])<sizeof("zcip-viptv")-1' in zcip_compact and
    'strcpy(original_argv[0],"zcip-viptv");' in zcip_compact,
    "BusyBox zcip establishes a distinct IPTV identity in both comm and argv0 before interface setup",
)
plain_argv_compact = zcip_compact.replace("script_argv", "")
require(
    'script_argv[0]=argv[1];' in zcip_compact and
    'script_argv[1]=argv[2];' in zcip_compact and
    'script_argv[2]=NULL;' in zcip_compact and
    'argv[0]=argv[1];' not in plain_argv_compact and
    'argv[1]=argv[2];' not in plain_argv_compact and
    zcip_compact.count('run(script_argv,') == 4 and
    'run(argv,' not in zcip_compact,
    "BusyBox zcip keeps the kernel-visible command line intact while passing callbacks a private argv",
)
viptv_stop = function_region("wan_viptv_dynamic_stop_callback")
viptv_stop_compact = "".join(viptv_stop.split())
require(
    'char*services[]={"zcip-viptv",NULL};' in viptv_stop_compact and
    'kill_services(services,30,0);' in viptv_stop_compact and
    '"zcip",' not in viptv_stop_compact,
    "IPTV rollback drains only the IPTV-specific ZeroConf process without force-kill",
)
viptv_start_at = source.index("int start_zcip_viptv(")
viptv_start_end = source.index("\n}", viptv_start_at)
viptv_start = source[viptv_start_at:viptv_start_end]
wan_zcip_start_at = source.index("int start_zcip_wan(")
wan_zcip_start_end = source.index("\n}", wan_zcip_start_at)
wan_zcip_start = source[wan_zcip_start_at:wan_zcip_start_end]
require(
    'eval("/sbin/zcip","-q","-i",man_ifname,SCRIPT_ZCIP_VIPTV);' in "".join(viptv_start.split()),
    "IPTV ZeroConf launcher requests its private process identity",
)
require(
    'eval("/sbin/zcip",wan_ifname,SCRIPT_ZCIP_WAN);' in "".join(wan_zcip_start.split()) and
    '"-i"' not in wan_zcip_start,
    "normal WAN ZeroConf keeps the generic zcip identity",
)
inventory_compact = "".join(process_inventory_source.split())
require(
    '!strcmp(proc_basename(argv0),process_name)' in inventory_compact and
    '!strcmp(identity->comm,process_name)' in inventory_compact,
    "process inventory requires matching argv0 basename or comm for service selection",
)
require(
    'fake_add(&context,123,"zcip","/sbin/zcip");' in
    "".join(process_inventory_test.split()) and
    'fake_add(&context,456,"zcip-viptv","/sbin/zcip-viptv");' in
    "".join(process_inventory_test.split()) and
    'test_zcip_process_names_keep_wan_and_iptv_instances_separate' in
    process_inventory_test,
    "process inventory regression proves WAN and IPTV zcip service names select only their own PID",
)

config_failure_start = zcip_compact.index('if(config_status!=0){')
config_failure_end = zcip_compact.index('}', config_failure_start)
config_failure = zcip_compact[config_failure_start:config_failure_end]
require(
    'cleanup_status=run(script_argv,"deconfig",chosen_nip);' not in config_failure,
    "BusyBox zcip must not blindly deconfigure prior state after a rejected config callback",
)
require(
    'cleanup_status=run(script_argv,"deconfig",chosen_nip);' in zcip_compact and
    'failedtoremoveconflictedaddress' in zcip_compact and
    'returnEXIT_FAILURE;' in zcip_compact,
    "BusyBox zcip still aborts conflict recovery when address deconfiguration fails",
)

# A DHCP ACK callback can complete the lease transaction while retaining a
# nonzero route/MTU or retry-marker status. Keep a distinct errno side channel
# for each class so the final errno follows route > MTU > marker precedence.
for callback_body, callback_label, retry_log_token in (
    (
        wan_bound,
        "WAN",
        'logmessage(log_prefix,"cannotpublishcompleteDHCPretry-markertupleon%s(status=%d)",',
    ),
    (
        viptv_bound,
        "IPTV",
        'logmessage(log_prefix,"cannotpublishcompleteIPTVDHCPretry-markertuple(status=%d)",',
    ),
):
    compact_body = callback_compact(callback_body)
    mtu_capture = (
        "mtu_failure_errno=rc_service_start_first_negative_errno("
        "0,mtu_failure_errno,mtu_status,errno);"
    )
    route_capture = (
        "route_failure_errno=rc_service_start_first_negative_errno("
        "0,route_failure_errno,"
    )
    publish_capture = (
        "publish_failure_errno=rc_service_start_first_negative_errno("
        "0,publish_failure_errno,publish_status,errno);"
    )

    mtu_call = compact_body.index("errno=0;mtu_status=set_interface_mtu(")
    mtu_record = compact_body.index(mtu_capture, mtu_call)
    require(
        mtu_call < mtu_record < compact_body.index("logmessage(", mtu_record),
        f"{callback_label} captures MTU errno independently before diagnostics",
    )

    if callback_label == "WAN":
        route_call = compact_body.index(
            "errno=0;if(is_man)(void)man_up_internal_with_route_status("
        )
        route_record = compact_body.index(
            route_capture + "route_setup_status,errno);", route_call
        )
        route_log = compact_body.index("if(route_setup_status!=0)", route_record)
        require(
            route_call < route_record < route_log,
            "WAN captures route setup errno independently before diagnostics",
        )
    else:
        route_call = compact_body.index("errno=0;route_result=add_dhcp_routes(")
        route_record = compact_body.index(
            route_capture + "route_result,errno);", route_call
        )
        route_accumulate = compact_body.index(
            "route_setup_status=route_status_accumulate(route_setup_status,route_result);",
            route_record,
        )
        require(
            route_call < route_record < route_accumulate,
            "IPTV captures DHCP route errno before status accumulation",
        )
        default_route = compact_body.index(
            "errno=0;route_result=route_add(man_ifname,10,", route_accumulate
        )
        default_record = compact_body.index(
            route_capture + "route_result,errno);", default_route
        )
        normalize = compact_body.index(
            "route_result=route_status_idempotent_add(route_result);",
            default_route,
        )
        require(
            default_route < default_record < normalize,
            "IPTV captures default-route errno before idempotent normalization",
        )

    status_call = compact_body.index(
        "callback_status=dhcp_bound_callback_status(route_setup_status,mtu_status);"
    )
    retry_call = compact_body.index(
        "errno=0;publish_status=dhcp_wan_bound_retry_markers_publish(",
        status_call,
    )
    retry_record = compact_body.index(publish_capture, retry_call)
    retry_accumulate = compact_body.index(
        "callback_status=route_status_accumulate(callback_status,publish_status);",
        retry_record,
    )
    retry_log = compact_body.index(retry_log_token, retry_accumulate)
    snapshot_release = compact_body.index(
        "wan_dhcp_route_transition_snapshot_release(&route_context);",
        retry_log,
    )
    errno_restore = compact_body.index(
        "rc_service_lifecycle_restore_errno(dhcp_bound_callback_errno("
        "route_setup_status,route_failure_errno,mtu_status,mtu_failure_errno,"
        "publish_status,publish_failure_errno));",
        snapshot_release,
    )
    callback_return = compact_body.index("returncallback_status;", errno_restore)
    require(
        status_call < retry_call < retry_record < retry_accumulate < retry_log
        < snapshot_release < errno_restore < callback_return,
        f"{callback_label} restores errno matching route > MTU > marker precedence",
    )

# Keep each callback's local errno snapshot declared in that callback's scope;
# source-only checkers must catch mistakes that a full cross-build exposes.
for callback_body, callback_label, expected_variables in (
    (wan_bound, "WAN DHCP", ("interface_failure_errno", "route_failure_errno", "mtu_failure_errno", "publish_failure_errno")),
    (viptv_bound, "IPTV DHCP", ("interface_failure_errno", "route_failure_errno", "mtu_failure_errno", "publish_failure_errno")),
    (zero_conf_wan, "ZeroConf WAN", ("interface_failure_errno",)),
    (zero_conf_iptv, "ZeroConf IPTV", ("interface_failure_errno",)),
):
    compact_body = callback_compact(callback_body)
    for variable in expected_variables:
        require(
            f"int{variable}=0;" in compact_body,
            f"{callback_label} callback declares its {variable} snapshot in local scope",
        )

# The marker callback converts NVRAM failures to positive errno-style
# statuses. Its diagnostic must not replace that status in errno.
retry_marker_writer = function_region("wan_dhcp_retry_marker_write")
retry_marker_compact = "".join(retry_marker_writer.split())
marker_error_gate = retry_marker_compact.index("if(status!=0){")
marker_error_log = retry_marker_compact.index(
    'logmessage(LOGNAME,"cannotpublishDHCPretrymarker%s(status=%d)",',
    marker_error_gate,
)
marker_error_errno = retry_marker_compact.index(
    "errno=status;", marker_error_log
)
marker_error_return = retry_marker_compact.index(
    "returnstatus;", marker_error_errno
)
require(
    marker_error_gate < marker_error_log < marker_error_errno < marker_error_return,
    "DHCP retry-marker writer restores the NVRAM error errno after its diagnostic",
)

require("dhcp_bound_callback_errno" in TRANSITION_POLICY,
        "callback errno selection follows route > MTU > retry-marker precedence")
require("test_bound_callback_errno_survives_later_diagnostics" in TRANSITION_TEST,
        "callback errno precedence has a compiled regression test")

print("WAN/IPTV DHCP retry intent is latched before interface and route mutations: PASS")
