#!/usr/bin/env python3
"""Check retry-safe LAN DHCP deconfig and static hostname restoration."""
from pathlib import Path

root = Path(__file__).resolve().parents[1]
lan = (root / "trunk/user/rc/src/net_lan.c").read_text()
net_source = (root / "trunk/user/rc/src/net.c").read_text()
bridge_policy = (root / "trunk/user/rc/src/bridge_init_policy.h").read_text()
bridge_test = (root / "trunk/user/rc/src/tests/bridge_init_policy.c").read_text()
assert '#include "route_status_policy.h"' in lan
wan = (root / "trunk/user/rc/src/net_wan.c").read_text()
policy = (root / "trunk/user/rc/src/dhcp_lease_policy.h").read_text()
test = (root / "trunk/user/rc/src/tests/dhcp_lease_policy.c").read_text()
kernel_policy = (root / "trunk/user/rc/src/lan_kernel_name_policy.h").read_text()
kernel_test = (root / "trunk/user/rc/src/tests/lan_kernel_name_policy.c").read_text()
callback_policy = (root / "trunk/user/rc/src/lan_dhcp_callback_policy.h").read_text()
callback_test = (root / "trunk/user/rc/src/tests/lan_dhcp_callback_policy.c").read_text()
udhcpc_start_header = (root / "trunk/user/rc/src/udhcpc_start_readiness.h").read_text()
rc_header = (root / "trunk/user/rc/src/rc.h").read_text()
rc_source = (root / "trunk/user/rc/src/rc.c").read_text()
notify_header = (root / "trunk/user/shared/src/notify_rc.h").read_text()
notify_queue_header = (root / "trunk/user/shared/src/rc_notify_queue.h").read_text()
nvram_snapshot_policy = (root / "trunk/user/rc/src/wan_nvram_status_policy.h").read_text()
nvram_snapshot_test = (root / "trunk/user/rc/src/tests/wan_nvram_status_policy.c").read_text()
busybox = (root / "trunk/user/busybox/busybox-1.24.x/networking/udhcp/dhcpc.c").read_text()
workflow = (root / ".github/workflows/wan-dhcp-callback-stability.yml").read_text()
xy = (root / ".github/workflows/xy-c1-firmware-validation.yml").read_text()


def c_function_body(source, signature):
    # A static helper may have an earlier forward declaration. Skip that
    # prototype instead of treating the next function's opening brace as its
    # body, then extract the actual definition.
    search_from = 0
    while True:
        start = source.index(signature, search_from)
        opening = source.index("{", start)
        terminator = source.find(";", start)
        if terminator >= 0 and terminator < opening:
            search_from = start + len(signature)
            continue
        break

    depth = 0
    for position in range(opening, len(source)):
        if source[position] == "{":
            depth += 1
        elif source[position] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:position]
    raise AssertionError("unterminated C function: " + signature)


def compact(source):
    return " ".join(source.split())

lan_callback_main = c_function_body(lan, "udhcpc_lan_main(int argc, char **argv)")
lan_callback_compact = compact(lan_callback_main)
lan_callback_guard = lan_callback_compact.index(
    "lan_dhcp_callback_interface_matches(lan_ifname, IFNAME_BR)"
)
lan_callback_state = lan_callback_compact.index(
    "snprintf(udhcpc_lan_state"
)
lan_callback_umask = lan_callback_compact.index("umask(0000)")
lan_callback_dispatch = lan_callback_compact.index('!strcmp(argv[1], "deconfig")')
assert (
    lan_callback_guard < lan_callback_state < lan_callback_umask
    < lan_callback_dispatch
)
assert "refusing LAN DHCP callback for unexpected interface" in lan_callback_main
assert "errno = EINVAL;" in lan_callback_main
assert "test_lan_dhcp_callback_rejects_unexpected_interface" in callback_test
assert "lan_dhcp_callback_interface_matches" in callback_policy
assert "lan_dhcp_bound_callback_mode_status" in callback_policy
assert "test_lan_dhcp_bound_callback_requires_current_ap_dhcp_mode" in callback_test
assert "test_lan_dhcp_bound_callback_requires_current_ap_dhcp_mode();" in callback_test
bound_snapshot = c_function_body(lan, "lan_dhcp_bound_snapshot(")
assert "struct rc_wan_nvram_snapshot_field fields[13];" in bound_snapshot
assert 'fields[11].param_name = "wan_route_x";' in bound_snapshot
assert 'fields[12].param_name = "lan_proto_x";' in bound_snapshot
assert "fields, 13, lan_dhcp_snapshot_begin" in bound_snapshot
bound_callback = c_function_body(
    lan, "udhcpc_lan_bound(char *lan_ifname, int is_renew)"
)
bound_snapshot_read = bound_callback.index("lan_dhcp_bound_snapshot(&nvram_state)")
bound_mode_check = bound_callback.index("lan_dhcp_bound_callback_mode_status(")
lease_input_read = bound_callback.index('value = getenv("ip")')
assert bound_snapshot_read < bound_mode_check < lease_input_read
assert "lan_dhcp_bound_callback_current_mode_status" not in lan_callback_main
assert "refusing stale LAN DHCP bound/renew" in bound_callback


helper_start = policy.index("dhcp_lease_deconfig_address_ready(int route_status, int ifconfig_status)")
helper_end = policy.index("}", helper_start)
helper = policy[helper_start:helper_end]
assert "dhcp_lease_route_delete_is_ok(route_status)" in helper
assert "ifconfig_status == 0" in helper

for marker in (
    "dhcp_lease_deconfig_address_ready(0, 0)",
    "dhcp_lease_deconfig_address_ready(ESRCH, 0)",
    "dhcp_lease_deconfig_address_ready(EIO, 0)",
    "dhcp_lease_deconfig_address_ready(0, EIO)",
):
    assert marker in test, marker

snapshot_helper = c_function_body(lan, "lan_dhcp_deconfig_snapshot(")
assert "rc_wan_nvram_copy_snapshot(" in snapshot_helper
assert "lan_dhcp_snapshot_begin" in snapshot_helper
assert "lan_dhcp_snapshot_get" in snapshot_helper
assert "lan_dhcp_snapshot_end" in snapshot_helper
for key in (
    "lan_gateway_t", "lan_ipaddr", "lan_netmask", "lan_gateway", "lan_domain",
    "lan_ipaddr_t", "lan_netmask_t", "lan_domain_t", "lan_dns_t",
    "lan_wins_t", "lan_lease_t", "lan_dns_x", "lan_dns1", "lan_dns2",
):
    assert '"' + key + '"' in snapshot_helper
assert "struct rc_wan_nvram_snapshot_field fields[17];" in snapshot_helper
assert 'fields[10].param_name = "lan_lease_t";' in snapshot_helper
assert 'fields[11].param_name = "lan_dns_x";' in snapshot_helper
assert 'fields[12].param_name = "lan_dns1";' in snapshot_helper
assert 'fields[13].param_name = "lan_dns2";' in snapshot_helper
assert 'fields[14].param_name = "lanv_routes";' in snapshot_helper
assert 'fields[15].param_name = "lanv_routes_rfc";' in snapshot_helper
assert 'fields[16].param_name = "lanv_routes_ms";' in snapshot_helper
snapshot_policy_body = c_function_body(
    nvram_snapshot_policy, "rc_wan_nvram_copy_snapshot("
)
assert "rc_wan_nvram_copy_value(" in snapshot_policy_body
assert "end_transaction(context)" in snapshot_policy_body
assert "fields[i].destination[0] = '\\0';" in snapshot_policy_body
for marker in (
    "test_transactional_snapshot_copies_coherent_tuple",
    "test_transactional_snapshot_releases_lock_and_discards_partial_tuple",
    "test_transactional_snapshot_end_failure_invalidates_values",
):
    assert marker in nvram_snapshot_test

start = lan.index("lan_down_auto(char *lan_ifname)")
end = lan.index("return 0;", start)
cleanup = lan[start:end]
snapshot_call = cleanup.index("snapshot_status = lan_dhcp_deconfig_snapshot(")
snapshot_failure = cleanup.index("if (snapshot_status != 0)", snapshot_call)
static_tuple_guard = cleanup.index(
    "if (!lan_dhcp_static_interface_tuple_is_valid(",
    snapshot_failure,
)
route_owner_cleanup = cleanup.index('route_status = del_dhcp_routes_by_prefix("lanv_", lan_ifname, 0)', snapshot_failure)
route_delete = cleanup.index("route_status = route_status_idempotent_delete(", route_owner_cleanup)
static_restore = cleanup.index("ifconfig_status = ifconfig(lan_ifname, IFUP,")
status_update = cleanup.index(
    "status = dhcp_lease_deconfig_status(route_status, ifconfig_status, 0, 0);"
)
static_gateway_restore = cleanup.index(
    "static_gateway_status = route_status_idempotent_add(", status_update
)
static_gateway_add = cleanup.index(
    'route_add(lan_ifname, 0, "0.0.0.0",',
    static_gateway_restore,
)
static_gateway_arg = cleanup.index("snapshot.static_gateway", static_gateway_add)
resolver_gate = cleanup.index(
    "if (!dhcp_lease_deconfig_resolver_ready(",
    static_gateway_arg,
)
resolver_gate_status = cleanup.index(
    "status = dhcp_lease_deconfig_status(",
    resolver_gate,
)
resolver_gate_return = cleanup.index("return status;", resolver_gate_status)
resolver_stage = cleanup.index('lock = file_lock("resolv");', resolver_gate_return)
final_status_update = cleanup.index(
    "status = dhcp_lease_deconfig_status(route_status, ifconfig_status,",
    resolver_stage,
)
failure = cleanup.index("if (status != 0)", final_status_update)
assert (
    snapshot_call < snapshot_failure < static_tuple_guard < route_owner_cleanup < route_delete < static_restore <
    status_update < static_gateway_restore < static_gateway_add <
    resolver_gate < resolver_gate_status < resolver_gate_return <
    resolver_stage < final_status_update < failure
)
assert "deferring static resolver publication" in cleanup[resolver_gate:resolver_gate_return]
assert "return status;" in cleanup[resolver_gate_status:resolver_stage]
assert "route_del(lan_ifname, 0, \"0.0.0.0\"," in cleanup[route_delete:static_restore]
assert "route_status_idempotent_delete(" in cleanup[route_delete:static_restore]

# An RFC3442 on-link default has no recursive resolver next hop.
resolver_auto = compact(c_function_body(lan, "lan_publish_resolver_auto("))
assert "if (!dns_count && dhcp_lease_ipv4_gateway_is_valid(lan_gateway))" in resolver_auto
assert "if (!lan_dns) lan_dns = \"\";" in resolver_auto
assert "foreach(word, lan_dns, next)" in resolver_auto
assert "foreach(word, lan_dns ? lan_dns : \"\", next)" not in resolver_auto
assert resolver_auto.index("if (!lan_dns) lan_dns = \"\";") < resolver_auto.index("foreach(word, lan_dns, next)")

# Verify LAN DHCP option-33/121/249 routes are validated and reconciled as one tuple.
bound = c_function_body(lan, "udhcpc_lan_bound(char *lan_ifname, int is_renew)")
bound_compact = compact(bound)
bound_apply = compact(c_function_body(policy, "static inline int\ndhcp_lease_bound_apply("))
assert "operation_errno = status > 0 ? status : (errno > 0 ? errno : EIO);" in bound_apply
assert "errno = operation_errno;" in bound_apply
assert "test_dhcp_lease_bound_apply_preserves_primary_errno" in test
bound_apply_call = bound.index("status = dhcp_lease_bound_apply(")
bound_apply_failure = bound.index("if (status != 0)", bound_apply_call)
bound_apply_errno = bound.index(
    "transaction_errno = dhcp_lease_status_errno(status, errno);",
    bound_apply_failure,
)
bound_apply_log = bound.index(
    "bound/renew transaction failed on %s", bound_apply_failure
)
bound_apply_restore_errno = bound.index("errno = transaction_errno;", bound_apply_log)
bound_apply_return = bound.index("return status;", bound_apply_restore_errno)
assert (
    bound_apply_failure < bound_apply_errno < bound_apply_log
    < bound_apply_restore_errno < bound_apply_return
)
assert "dhcp_lease_status_errno(int status, int operation_errno)" in policy
assert "test_dhcp_lease_status_errno_prefers_positive_status" in test

# Preserve the LAN route-manifest cleanup failure's errno across the diagnostic
# and best-effort network/route rollback operations before returning to udhcpc.
route_cleanup_compact = "".join(bound.split())
route_cleanup_call = route_cleanup_compact.index(
    "route_cleanup_status=del_dhcp_routes_by_prefix_snapshot("
)
route_cleanup_errno_reset = route_cleanup_compact.rfind("errno=0;", 0, route_cleanup_call)
route_cleanup_failure = route_cleanup_compact.index(
    "if(route_cleanup_status!=0)", route_cleanup_call
)
route_cleanup_errno_capture = route_cleanup_compact.index(
    "transaction_errno=dhcp_lease_status_errno(route_cleanup_status,errno);",
    route_cleanup_failure,
)
route_cleanup_log = route_cleanup_compact.index(
    "cannotremovepreviousLANDHCProuteinventory",
    route_cleanup_errno_capture,
)
route_restore = route_cleanup_compact.index(
    "route_restore_status=restore_dhcp_routes_from_ownership_snapshot(",
    route_cleanup_log,
)
route_restore_log = route_cleanup_compact.index(
    "failedtorestoreoldLANDHCProuteinventory",
    route_restore,
)
route_cleanup_errno_restore = route_cleanup_compact.index(
    "errno=transaction_errno;", route_restore_log
)
route_cleanup_return = route_cleanup_compact.index(
    "returnroute_cleanup_status;", route_cleanup_errno_restore
)
assert (
    route_cleanup_errno_reset < route_cleanup_call < route_cleanup_failure
    < route_cleanup_errno_capture < route_cleanup_log < route_restore
    < route_restore_log < route_cleanup_errno_restore < route_cleanup_return
)
assert "test_lan_route_cleanup_errno_survives_followup_failures" in callback_test

# Each forward callback gets a clean errno side channel. This prevents raw -1
# without a callback errno from inheriting stale state from the caller or an
# earlier successful operation.
for callback in (
    "ops->delete_route(context, old_gateway)",
    "ops->clear_address(context)",
    "ops->set_address(context, new_ipaddr, new_netmask)",
    "ops->add_route(context, new_gateway)",
    "ops->publish_resolver(context)",
):
    # compact() collapses runs of whitespace to one space; match that exact
    # representation, including the assignment and argument separators.
    assert "errno = 0; status = " + callback in bound_apply
assert "errno = caller_errno; return 0;" in bound_apply
assert "assert(errno == EIO);" in compact(test)
assert "assert(errno == EACCES);" in compact(test)

deconfig = c_function_body(lan, "lan_down_auto(char *lan_ifname)")

static_tuple_policy = c_function_body(
    callback_policy, "lan_dhcp_static_interface_tuple_is_valid("
)
assert "dhcp_lease_ipv4_host_is_valid(address, netmask)" in static_tuple_policy
assert '"192.0.2.0"' in callback_test
assert '"192.0.2.255"' in callback_test
assert "test_static_lan_interface_tuple_requires_canonical_unicast_host_and_mask" in callback_test
assert "test_static_lan_interface_tuple_requires_canonical_unicast_host_and_mask();" in callback_test

lan_start_body = c_function_body(lan, "start_lan(int is_ap_mode, int do_wait)")
start_tuple_guard = lan_start_body.index(
    "if (!lan_dhcp_static_interface_tuple_is_valid(lan_ipaddr, lan_netmsk))"
)
start_ifconfig = lan_start_body.index(
    "operation_status = ifconfig(lan_ifname, IFUP, lan_ipaddr, lan_netmsk);"
)
assert start_tuple_guard < start_ifconfig
assert "refusing invalid static LAN address/netmask before interface activation" in lan_start_body
lan_start_compact = "".join(lan_start_body.split())
assert "structrc_wan_nvram_snapshot_fieldidentity_fields[8];" in lan_start_compact
assert 'identity_fields[2].param_name="wan_route_x";' in lan_start_compact
assert "identity_fields[2].destination=wan_route_mode;" in lan_start_compact
for index, key, destination in (
    (3, "lan_domain", "lan_dname"),
    (4, "lan_proto_x", "lan_proto_text"),
    (5, "lan_gateway", "lan_gateway"),
    (6, "lan_dns1", "lan_dns1"),
    (7, "lan_dns2", "lan_dns2"),
):
    assert f'identity_fields[{index}].param_name="{key}";' in lan_start_compact
    assert f'identity_fields[{index}].destination={destination};' in lan_start_compact
assert "identity_count=3;" in lan_start_compact
assert "identity_count=8;" in lan_start_compact
assert "rc_wan_nvram_copy_snapshot(identity_fields,identity_count," in lan_start_compact
assert 'identity_fields[7].param_name="lan_dns2";' in lan_start_compact
assert lan_start_compact.index('identity_fields[7].param_name="lan_dns2";') < lan_start_compact.index("rc_wan_nvram_copy_snapshot(identity_fields,identity_count,")
assert "test_transactional_ap_lan_manual_startup_captures_one_generation" in nvram_snapshot_test
assert "test_transactional_ap_lan_manual_startup_captures_one_generation();" in nvram_snapshot_test

reset_lan_temp_body = c_function_body(lan, "reset_lan_temp_status(void)")
reset_tuple_guard = reset_lan_temp_body.index(
    "if (!lan_dhcp_static_interface_tuple_is_valid(lan_ipaddr, lan_netmask))"
)
reset_persistent_write = reset_lan_temp_body.index(
    "rc_wan_nvram_set_required_values("
)
reset_runtime_publish = reset_lan_temp_body.index(
    "rc_wan_nvram_set_required_values(",
    reset_persistent_write + 1,
)
assert reset_tuple_guard < reset_persistent_write < reset_runtime_publish

runtime_gateway_policy = c_function_body(
    callback_policy, "lan_dhcp_runtime_gateway_resolve("
)
runtime_gateway_validator = c_function_body(
    callback_policy, "lan_dhcp_runtime_gateway_value_is_valid("
)
assert 'strcmp(gateway, "0.0.0.0") == 0' in runtime_gateway_validator
assert "dhcp_lease_ipv4_gateway_is_valid(gateway)" in runtime_gateway_validator
assert "if (!lan_dhcp_runtime_gateway_value_is_valid(*gateway))" in runtime_gateway_policy
assert "*gateway = NULL;" in runtime_gateway_policy
assert "test_runtime_gateway_selection_preserves_unknown_dhcp_state" in callback_test
assert "192.0.2" in callback_test and "0300.0000.0002.0001" in callback_test
runtime_update_body = c_function_body(lan, "update_lan_status_with_startup_identity(int is_auto,")
runtime_snapshot = runtime_update_body.index(
    "status = lan_dhcp_runtime_snapshot_copy(&snapshot);"
)
runtime_identity_guard = runtime_update_body.index(
    "status = lan_dhcp_runtime_snapshot_matches_startup_interface("
)
runtime_identity_fail_closed = runtime_update_body.index(
    "lan_interface_start_status = status;", runtime_identity_guard
)
runtime_tuple_guard = runtime_update_body.index(
    "if (!lan_dhcp_static_interface_tuple_is_valid("
)
runtime_gateway_resolve = runtime_update_body.index(
    "status = lan_dhcp_runtime_gateway_resolve("
)
runtime_metadata_publish = runtime_update_body.index(
    "status = lan_dhcp_nvram_state_publish("
)
assert (
    runtime_snapshot < runtime_identity_guard < runtime_identity_fail_closed
    < runtime_tuple_guard < runtime_gateway_resolve < runtime_metadata_publish
)

ifconfig_call = deconfig.index("ifconfig_status = ifconfig(")
ifconfig_errno = deconfig.index("operation_errno = errno;", ifconfig_call)
ifconfig_failure = deconfig.index("if (status != 0)", ifconfig_errno)
ifconfig_normalize = deconfig.index(
    "operation_errno = dhcp_lease_status_errno(status, operation_errno);",
    ifconfig_failure,
)
ifconfig_log = deconfig.index(
    "failed to restore static LAN address", ifconfig_normalize
)
ifconfig_restore = deconfig.index("errno = operation_errno;", ifconfig_log)
ifconfig_return = deconfig.index("return status;", ifconfig_restore)
assert (
    ifconfig_call < ifconfig_errno < ifconfig_failure < ifconfig_normalize
    < ifconfig_log < ifconfig_restore < ifconfig_return
)

deconfig_callback = c_function_body(lan, "udhcpc_lan_deconfig(char *lan_ifname)")
callback_failure = deconfig_callback.index("if (status != 0)")
callback_errno = deconfig_callback.index(
    "status_errno = dhcp_lease_status_errno(status, errno);", callback_failure
)
callback_log = deconfig_callback.index(
    "deconfig incomplete on %s", callback_errno
)
callback_restore = deconfig_callback.index("errno = status_errno;", callback_log)
callback_return = deconfig_callback.index("return status;", callback_restore)
assert (
    callback_failure < callback_errno < callback_log
    < callback_restore < callback_return
)
renew = c_function_body(wan, "udhcpc_renew(char *wan_ifname)")
renew_compact = "".join(renew.split())
renew_identity = renew_compact.index(
    "identity_status=wan_modem_identity_snapshot_status("
    "wan_ifname,unit,USB_MODEM_WAN_IDENTITY_DHCP_CALLBACK,&modem_unit_id,&wan_proto,&is_man);"
)
renew_failure = renew_compact.index("if(identity_status!=0)", renew_identity)
renew_prefix = renew_compact.index('if(is_man){strcpy(prefix,"wanx_");', renew_failure)
renew_snapshot = renew_compact.index(
    "lease_snapshot_status=wan_dhcp_renew_state_snapshot(", renew_prefix
)
assert renew_identity < renew_failure < renew_prefix < renew_snapshot
assert "is_ifunit_modem_status(" not in renew_compact
assert "get_wan_unit_proto_checked_status(" not in renew_compact
assert "is_ifunit_man(wan_ifname,unit)" not in renew_compact

# WAN deconfig must derive its MAN/underlay decision and PPTP/L2TP
# address-preservation rule from one checked protocol sample.
deconfig = c_function_body(wan, "udhcpc_deconfig(char *wan_ifname, int is_zcip)")
deconfig_compact = "".join(deconfig.split())
deconfig_protocol_read = "proto_status=get_wan_unit_proto_checked_status(unit,&wan_proto);"
deconfig_classify = "is_man=rc_wan_nvram_manual_underlay_required("
assert deconfig_compact.count(deconfig_protocol_read) == 1
assert "is_ifunit_man(wan_ifname,unit)" not in deconfig_compact
assert deconfig_classify in deconfig_compact
assert deconfig_compact.index(deconfig_protocol_read) < deconfig_compact.index(deconfig_classify)
assert deconfig_compact.index(deconfig_classify) < deconfig_compact.index(
    "if(is_man&&(proto_status!=0||wan_proto==IPV4_WAN_PROTO_PPTP||wan_proto==IPV4_WAN_PROTO_L2TP))"
)
assert "rc_wan_nvram_manual_underlay_required" in nvram_snapshot_policy
assert "test_manual_underlay_classification_uses_one_protocol_sample" in nvram_snapshot_test
assert "test_manual_underlay_classification_uses_one_protocol_sample();" in nvram_snapshot_test

assert "refusingDHCPrenewcallback" in renew_compact
assert "rc_wan_nvram_dhcp_manual_status" in nvram_snapshot_policy
assert "test_dhcp_renew_manual_namespace_requires_checked_identity" in nvram_snapshot_test
assert "test_dhcp_renew_manual_namespace_requires_checked_identity();" in nvram_snapshot_test
assert 'value = getenv("routes");' in bound
assert 'value = getenv("staticroutes");' in bound
assert 'value = getenv("msstaticroutes");' in bound
assert '"-O33"' in c_function_body(lan, "start_udhcpc_lan(char *lan_ifname)")
assert "dhcp_lease_effective_legacy_route_list( has_routes_rfc || has_routes_ms," in bound_compact
assert "if (!has_routes_rfc && !has_routes_ms &&" in bound_compact
assert "dhcp_lease_legacy_route_list_is_valid(lease_routes, 128U, 1)" in bound_compact
rfc_read = bound.index('value = getenv("staticroutes");')
ms_read = bound.index('value = getenv("msstaticroutes");', rfc_read)
legacy_read = bound.index('value = getenv("routes");', ms_read)
assert rfc_read < ms_read < legacy_read
assert "dhcp_lease_classless_route_list_is_valid( lease_routes_rfc, 128U, 1)" in bound_compact
assert "dhcp_lease_classless_route_list_is_valid( lease_routes_ms, 128U, 1)" in bound_compact
assert 'lease_state[7].name = "lanv_routes";' in bound
assert 'lease_state[8].name = "lanv_routes_rfc";' in bound
assert 'lease_state[9].name = "lanv_routes_ms";' in bound
assert 'route_setup_status = add_dhcp_routes_by_prefix("lanv_", lan_ifname, 0)' in bound
route_retry = bound.index("if (route_setup_status != 0)")
route_retry_end = bound.index("\n\t}", route_retry)
route_retry_block = bound[route_retry:route_retry_end]
assert "LAN DHCP classless route installation incomplete" in route_retry_block
assert "return route_setup_status;" not in route_retry_block
# The committed lease must still trigger host, watchdog/monitor and networkmap
# work even when the idempotent classless-route replay is temporarily incomplete.
route_retry_log = bound.index("LAN DHCP classless route installation incomplete", route_retry)
hosts_after_route = bound.index("if (refresh_hosts)", route_retry_log)
watchdog_after_route = bound.index("watchdog_status = notify_watchdog_time();", route_retry_log)
networkmap_after_route = bound.index(
    "networkmap_retry_pending = lan_dhcp_networkmap_retry_pending();",
    route_retry_log)
assert route_retry < route_retry_log < hosts_after_route < watchdog_after_route < networkmap_after_route
assert "test_successful_lease_commit_ignores_ancillary_refresh_failure" in callback_test
assert "ENETUNREACH, EHOSTUNREACH" in callback_test
assert "lan_dhcp_route_transition_required(" in bound
assert "LAN_DHCP_DECONFIG_METADATA_COUNT 10" in callback_policy
assert 'values[7].name = "lanv_routes";' in callback_policy
assert 'values[8].name = "lanv_routes_rfc";' in callback_policy
assert 'values[9].name = "lanv_routes_ms";' in callback_policy
assert "test_lan_route_transition_rebuilds_only_for_new_or_changed_tuple" in callback_test

# A BOUND/RENEW route transition can retry after a previously absent route.
bound_route_delete = c_function_body(
    lan, "lan_dhcp_bound_delete_route(void *opaque, const char *gateway)"
)
assert "return route_del(" in bound_route_delete
assert "route_status_idempotent_delete(" not in bound_route_delete
assert "route_del(context->lan_ifname, 0, \"0.0.0.0\"," in bound_route_delete
assert "test_dhcp_lease_bound_missing_old_gateway_does_not_resurrect" in test
assert "if (dhcp_lease_ipv4_gateway_is_valid(snapshot.static_gateway))" in cleanup
assert "failed to restore static LAN gateway route" in cleanup
assert "create_hosts_lan(snapshot.static_address" not in cleanup
for key in ("lan_gateway_t", "lan_ipaddr", "lan_netmask", "lan_domain"):
    assert 'nvram_safe_get("' + key + '")' not in cleanup
assert "failed to publish static LAN hostname/hosts after deconfig" in cleanup
assert "dnsmasq_valid_server_domain(snapshot.static_domain)" in cleanup
assert "dhcp_lease_static_resolver_uses_gateway(" in cleanup
dns_mode_parse = cleanup.index("status = rc_wan_nvram_parse_int_value(snapshot.static_dns_mode,")
dns_mode_guard = cleanup.index("if (status != 0)", dns_mode_parse)
dns_mode_return = cleanup.index("return status;", dns_mode_guard)
dns_mode_range_guard = cleanup.index("if (!dhcp_lease_binary_selector_is_valid(static_dns_mode))", dns_mode_return)
dns_mode_range_return = cleanup.index("return EINVAL;", dns_mode_range_guard)
route_delete_for_mode = cleanup.index("route_status = route_status_idempotent_delete(", dns_mode_range_return)
assert dns_mode_parse < dns_mode_guard < dns_mode_return < dns_mode_range_guard < dns_mode_range_return < route_delete_for_mode
assert "cannot parse LAN DNS mode during deconfig" in cleanup
assert "invalid LAN DNS mode during deconfig" in cleanup
assert "use_static_dns = (static_dns_mode == 0);" in cleanup
assert "atoi(snapshot.static_dns_mode)" not in cleanup
assert cleanup.count("use_static_dns &&") == 2
assert "snapshot.static_dns1" in cleanup and "snapshot.static_dns2" in cleanup
assert "use_static_dns, dns_count" in compact(cleanup)
assert "if (resolver_status != 0)" in cleanup and "fclose(fp)" in cleanup
resolver_domain_write = cleanup.index('fprintf(fp, "domain %s\\n", snapshot.static_domain) < 0')
resolver_dns1_write = cleanup.index('fprintf(fp, "nameserver %s\\n", snapshot.static_dns1) < 0')
resolver_dns2_write = cleanup.index('fprintf(fp, "nameserver %s\\n", snapshot.static_dns2) < 0')
resolver_gateway_fallback = cleanup.index(
    'fprintf(fp, "nameserver %s\\n",', resolver_dns2_write + 1
)
resolver_gateway_arg = cleanup.index("snapshot.static_gateway", resolver_gateway_fallback)
resolver_publish = cleanup.index("dnsmasq_file_publish(fp, resolv_temp,", resolver_gateway_arg)
assert resolver_domain_write < resolver_dns1_write < resolver_dns2_write < resolver_gateway_fallback < resolver_gateway_arg < resolver_publish
assert "dhcp_lease_static_resolver_uses_gateway(1, 0, 1)" in test
assert "!dhcp_lease_static_resolver_uses_gateway(1, 1, 1)" in test
assert "dhcp_lease_static_resolver_uses_gateway(0, 0, 1)" in test


wan_nvram_restore = c_function_body(wan, "wan_dhcp_nvram_restore_values(")
assert "expected_current_values" in wan_nvram_restore
wan_nvram_publish = c_function_body(wan, "wan_dhcp_nvram_state_publish(")
assert "dhcp_lease_nvram_snapshot_copy(" in wan_nvram_publish
assert "current_values" in wan_nvram_publish
assert wan_nvram_publish.index("dhcp_lease_nvram_snapshot_copy(") < wan_nvram_publish.index("nvram_transaction_end(&transaction)")
wan_direct_publish = c_function_body(wan, "wan_dhcp_nvram_publish_values(")
assert "dhcp_lease_nvram_snapshot_copy(" in wan_direct_publish
assert "current_values" in wan_direct_publish
assert wan.count("""static int
wan_dhcp_bound_snapshot_add(struct dhcp_lease_nvram_value *values,
			    size_t *count, const char *name,
			    const char *value, const char *previous_value)
{""") == 1

metadata_prepare = cleanup.index("lan_dhcp_deconfig_metadata_prepare(")
metadata_publish = cleanup.index("metadata_status = lan_dhcp_nvram_state_publish(", metadata_prepare)
metadata_failure = cleanup.index("if (metadata_status != 0)", metadata_publish)
metadata_return = cleanup.index("return metadata_status;", metadata_failure)
monitor_pause = cleanup.index("(void)notify_pause_detect_internet();", metadata_failure)
hosts_publish = cleanup.index("hosts_status = update_hosts_ap();")
hosts_error = cleanup.index("if (hosts_status != 0)", hosts_publish)
hosts_return = cleanup.index("return hosts_status;", hosts_error)
assert failure < metadata_prepare < metadata_publish < metadata_failure < metadata_return < hosts_publish < hosts_error < hosts_return < monitor_pause
assert "LAN_DHCP_DECONFIG_METADATA_COUNT" in cleanup
assert "snapshot.lease_gateway" in cleanup
assert "metadata_rollback_status" in cleanup
assert "LAN DHCP deconfig metadata rollback incomplete" in cleanup
assert "update_lan_status(0);" not in cleanup
assert "nvram_set_temp(" not in cleanup
for key in ("lan_dns_t", "lan_wins_t", "lan_lease_t"):
    assert 'nvram_set_temp("' + key + '", "")' not in cleanup
assert "lan_dhcp_deconfig_metadata_prepare" in callback_policy
assert '#include "dhcp_lease_policy.h"' in callback_policy
assert "test_deconfig_metadata_restores_static_values_and_clears_dhcp_options" in callback_test
assert "static_gateway_status != 0" in policy
assert "return static_gateway_status;" in policy
assert "route_status_idempotent_add(EEXIST) == 0" in test
assert "route_status_idempotent_add(EHOSTUNREACH) == EHOSTUNREACH" in test
viptv_deconfig = c_function_body(policy, "dhcp_lease_viptv_deconfig_apply(")
assert "dhcp_lease_deconfig_status(route_status, interface_status, 0, 0)" in compact(viptv_deconfig)
assert "dhcp_lease_deconfig_status(route_status, interface_status, 0);" not in viptv_deconfig

deconfig_start = lan.index("udhcpc_lan_deconfig(char *lan_ifname)")
deconfig_end = lan.index("udhcpc_lan_bound(", deconfig_start)
deconfig = lan[deconfig_start:deconfig_end]
assert "status = lan_down_auto(lan_ifname);" in deconfig
assert "return status;" in deconfig

# Detached udhcpc clients must publish a live PID/start_time identity after
# their own backgrounding fork; the short-lived _eval() parent is insufficient.
lan_dhcp_start = c_function_body(lan, "start_udhcpc_lan(char *lan_ifname)")
wan_dhcp_start = c_function_body(wan, "start_udhcpc_wan(char *wan_ifname, int unit, int wait_lease)")
viptv_dhcp_start = c_function_body(wan, "start_udhcpc_viptv(char *man_ifname)")
assert 'udhcpc_start_and_verify(dhcp_argv, "/var/run/udhcpc_lan.pid"' in compact(lan_dhcp_start)
assert '"-O121"' in lan_dhcp_start
assert '"-O249"' in lan_dhcp_start
assert "udhcpc_start_and_verify(dhcp_argv, pidfile, wan_ifname, log_prefix)" in compact(wan_dhcp_start)
assert 'udhcpc_start_and_verify(dhcp_argv, "/var/run/udhcpc_viptv.pid"' in compact(viptv_dhcp_start)
udhcpc_helper = c_function_body(udhcpc_start_header, "udhcpc_start_and_verify(")
assert 'process_pidfile_read_identity_argv2( pidfile, "udhcpc", ifname, &identity)' in compact(udhcpc_helper)
assert 'process_pidfile_read_identity(pidfile, "udhcpc", &identity)' not in compact(udhcpc_helper)
assert "process_presence_start_postcondition( launch_status, presence)" in compact(udhcpc_helper)
assert "PROCESS_PRESENCE_START_PROBE_ATTEMPTS" in udhcpc_helper
assert "PROCESS_PRESENCE_START_INITIAL_WAIT_SECONDS" in udhcpc_helper
assert "PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS" in udhcpc_helper
assert "presence == PROCESS_PRESENCE_UNKNOWN" in udhcpc_helper
assert "return ETIMEDOUT;" in udhcpc_helper
background = busybox.index("if (!(opt & OPT_f) && (opt & OPT_d) )")
pidfile_publish = busybox.index(
    "if (write_udhcpc_pidfile(client_config.pidfile) != 0)", background
)
assert background < pidfile_publish
assert "bb_daemonize(0);" in busybox[background:pidfile_publish]
client_background = c_function_body(busybox, "client_background(void)")
assert "bb_daemonize(0);" in client_background
assert "write_udhcpc_pidfile(client_config.pidfile)" in client_background
assert 'dhcp_argv[index++] = "-b";' in wan_dhcp_start
assert 'dhcp_argv[index++] = "-d";' in wan_dhcp_start
leasefail = c_function_body(lan, "udhcpc_lan_leasefail(char *lan_ifname)")
assert 'no DHCP lease available on %s; udhcpc will retry acquisition' in leasefail
assert "return 0;" in leasefail
assert "lan_down_auto(" not in leasefail
nak_callback = c_function_body(lan, "udhcpc_lan_noack(char *lan_ifname)")
assert 'Received NAK for %s' in nak_callback
assert "lan_down_auto(" not in nak_callback
assert "udhcpc_lan_deconfig(" not in nak_callback

# Router mode must retry a failed hostname-file publication on an unchanged
# DHCP renewal, not only on AP-mode's periodic renewal fallback.
hosts_retry = c_function_body(
    lan, "lan_dhcp_publish_hosts_and_schedule_retry(void)")
assert "lan_dhcp_hosts_publish_with_retry_markers(" in hosts_retry
assert "lan_dhcp_hosts_publish_operation" in hosts_retry
assert "lan_dhcp_hosts_queue_marker_operation" in hosts_retry
assert "lan_dhcp_hosts_fallback_marker_operation" in hosts_retry
assert "create_hosts_lan(" not in hosts_retry
hosts_publish_op = c_function_body(
    lan, "lan_dhcp_hosts_publish_operation(void *opaque)")
hosts_queue_op = c_function_body(
    lan, "lan_dhcp_hosts_queue_marker_operation(")
hosts_fallback_op = c_function_body(
    lan, "lan_dhcp_hosts_fallback_marker_operation(")
hosts_fallback_update = c_function_body(
    lan, "lan_dhcp_hosts_retry_fallback_update(int retry_pending)")
assert "return update_hosts_ap();" in hosts_publish_op
assert "return lan_dhcp_hosts_retry_marker_update(retry_pending);" in hosts_queue_op
assert "return lan_dhcp_hosts_retry_fallback_update(retry_pending);" in hosts_fallback_op
assert "nvram_set_int_temp(LAN_DHCP_HOSTS_RETRY_NVRAM_KEY" in hosts_fallback_update
assert "lan_dhcp_hosts_retry_fallback_update_status" in hosts_fallback_update
assert "LAN_DHCP_HOSTS_RETRY_NVRAM_KEY" in callback_policy
assert "test_hosts_retry_marker_failure_keeps_fallback" in callback_test
assert "hosts_status = lan_dhcp_publish_hosts_and_schedule_retry();" in lan
bound = c_function_body(lan, "udhcpc_lan_bound(char *lan_ifname, int is_renew)")
publish = c_function_body(lan, "lan_dhcp_publish_hosts_and_schedule_retry(")
assert "LAN_DHCP_HOSTS_RETRY_MARKER" in callback_policy
hosts_pending = c_function_body(lan, "lan_dhcp_hosts_retry_pending(void)")
assert "LAN_DHCP_HOSTS_RETRY_MARKER" in hosts_pending
assert "lan_dhcp_networkmap_retry_marker_probe(" in hosts_pending
assert "close(dir_fd)" in hosts_pending
hosts_marker_update = c_function_body(lan, "lan_dhcp_hosts_retry_marker_update(")
for token in (
    "context.marker_name = LAN_DHCP_HOSTS_RETRY_MARKER",
    "lan_dhcp_networkmap_retry_marker_update_with_ops(",
    "lan_dhcp_networkmap_retry_marker_lock",
    "lan_dhcp_networkmap_retry_marker_create",
    "lan_dhcp_networkmap_retry_marker_clear",
    "lan_dhcp_networkmap_retry_marker_unlock",
):
    assert token in hosts_marker_update, token

bound_compact = compact(bound)
# AP-mode LAN DHCP must use the same RFC3442/249-over-Router next-hop
# selection as WAN/IPTV callbacks; a present classless list without /0
# deliberately withdraws the previous default route.
assert 'value = getenv("staticroutes");' in bound
assert 'value = getenv("msstaticroutes");' in bound
assert "dhcp_lease_effective_ms_route_list(" in bound
assert "dhcp_lease_gateway_option_select(" in bound
assert "dhcp_lease_router_option_parse(" not in bound
assert "dhcp_lease_ipv4_host_is_valid(lease_ip, lease_netmask)" in bound
host_validation = c_function_body(
    policy, "dhcp_lease_ipv4_host_is_valid("
)
assert "wan_ipv4_literal_is_usable_unicast(address)" in host_validation
assert "host_mask <= 1U" in host_validation
assert '"127.0.0.1", "255.255.255.0"' in test
assert '"224.0.0.1", "255.255.255.0"' in test
assert '"240.0.0.1", "255.255.255.0"' in test
assert "dhcp_lease_ipv4_host_validation_rejects_network_and_broadcast" in test
assert "dhcp_lease_ipv4_host_validation_rejects_network_and_broadcast();" in test
assert "has_routes_rfc ? lease_routes_rfc : NULL" in bound
assert "has_routes_ms ? lease_routes_ms : NULL" in bound
assert bound.index("dhcp_lease_gateway_option_select(") < bound.index("dhcp_lease_bound_apply(")
assert "test_dhcp_gateway_options_require_unicast_next_hops" in test
# Malformed optional fields must retain valid prior values, while withdrawals clear them.
assert bound.count("dhcp_lease_optional_value_select(") == 3
for selected in ("lease_dns", "lease_wins", "lease_domain"):
    assert (selected + " = (char *)dhcp_lease_optional_value_select(") in bound
for previous in ("previous_dns", "previous_wins"):
    assert ("dhcp_lease_ipv4_list_is_valid( nvram_state." + previous + ", 255, 16, 1)") in bound_compact
assert "previous_domain_valid = !*nvram_state.previous_domain ||" in bound
assert "dnsmasq_valid_server_domain(nvram_state.previous_domain)" in bound
assert "test_lan_dhcp_optional_values_keep_last_valid_when_malformed" in test
assert "ap_mode_status = get_ap_mode_status(&is_ap_mode);" in bound_compact
assert "refresh_mode_status = lan_dhcp_hosts_refresh_ap_mode_resolve( ap_mode_status, is_ap_mode, &refresh_as_ap);" in bound_compact
assert "if (refresh_mode_status != 0)" in bound_compact
assert "treating as AP (status=%d)" in bound
assert "get_ap_mode()" not in bound
assert "hosts_retry_status = lan_dhcp_hosts_retry_pending()" in bound_compact
assert "hosts_fallback_status = nvram_get_checked( LAN_DHCP_HOSTS_RETRY_NVRAM_KEY, &hosts_retry_fallback_value)" in bound_compact
assert "hosts_retry_pending = lan_dhcp_hosts_retry_required( hosts_retry_status, hosts_fallback_status, hosts_retry_fallback_value)" in bound_compact
assert "refresh_hosts = lan_dhcp_hosts_refresh_required( is_changed, is_renew, refresh_as_ap, hosts_retry_pending)" in bound_compact
assert bound_compact.index("lan_dhcp_hosts_retry_pending()") < bound_compact.index("refresh_hosts = lan_dhcp_hosts_refresh_required(")
assert bound_compact.index("get_ap_mode_status(&is_ap_mode)") < bound_compact.index("lan_dhcp_hosts_refresh_ap_mode_resolve(")
assert bound_compact.index("lan_dhcp_hosts_refresh_ap_mode_resolve(") < bound_compact.index("refresh_hosts = lan_dhcp_hosts_refresh_required(")
assert "test_host_refresh_treats_unknown_mode_as_ap" in callback_test
assert 'nvram_match("lan_hosts_retry"' not in bound
assert "if (refresh_hosts)" in bound
assert "lan_dhcp_publish_hosts_and_schedule_retry(" in bound
assert bound.index("if (refresh_hosts)") < bound.index("lan_dhcp_publish_hosts_and_schedule_retry(")
assert "return lan_dhcp_bound_callback_status(0, hosts_status);" in bound

# Publish all seven volatile DHCP lease tuples under the shared NVRAM lock.
assert '#include <nvram_linux.h>' in lan
nvram_setter = c_function_body(
    lan, "lan_dhcp_nvram_transaction_set("
)
assert "nvram_transaction_set(transaction, name, value, 1)" in nvram_setter
assert "return errno ? errno : EIO;" in nvram_setter
nvram_getter = c_function_body(
    lan, "lan_dhcp_nvram_transaction_get_value("
)
assert "nvram_transaction_get(transaction, name, &stored_value)" in nvram_getter
assert "if (api_result < 0)" in nvram_getter
assert "if (api_result == 0)" in nvram_getter
assert '*value = "";' in nvram_getter
assert "if (api_result != 1 || !stored_value)" in nvram_getter

nvram_restore = c_function_body(lan, "lan_dhcp_nvram_restore_values(")
assert "nvram_transaction_begin(&transaction)" in nvram_restore
assert "dhcp_lease_nvram_restore_if_current(" in nvram_restore
assert "expected_current_values" in nvram_restore
assert "lan_dhcp_nvram_transaction_get_value" in nvram_restore
assert "lan_dhcp_nvram_transaction_set" in nvram_restore
assert "nvram_transaction_end(&transaction)" in nvram_restore
assert "dhcp_lease_nvram_snapshot_copy(" in policy
assert "dhcp_lease_nvram_restore_if_current(" in policy
assert "strcmp(current_value, expected_current_values[i])" in policy
assert "return EAGAIN;" in policy
assert "test_dhcp_lease_nvram_restore_if_current_protects_newer_writer" in test
assert "test_dhcp_lease_nvram_publish_rejects_stale_snapshot" in test

nvram_publish = c_function_body(
    lan, "lan_dhcp_nvram_state_publish("
)
assert "nvram_transaction_begin(&transaction)" in nvram_publish
assert "dhcp_lease_nvram_publish_if_current(" in nvram_publish
assert "lan_dhcp_nvram_transaction_get_value" in nvram_publish
assert "lan_dhcp_nvram_transaction_set" in nvram_publish
assert "&publish_attempted" in nvram_publish
assert "dhcp_lease_nvram_snapshot_copy(" in nvram_publish
assert "current_values" in nvram_publish
assert "nvram_transaction_end(&transaction)" in nvram_publish
assert "if (publish_attempted && publish_rollback_status != 0)" in nvram_publish
assert "lan_dhcp_nvram_restore_values(" in nvram_publish
assert "dhcp_lease_nvram_publish(values, count," not in nvram_publish
assert "struct dhcp_lease_nvram_value" in policy
assert "for (i = 0; i < count; ++i)" in policy
assert "for (j = count; j > 0; --j)" in policy
assert "values[j - 1].previous_value" in policy
assert "values[j - 1].previous_value" in policy
for marker in (
    "test_lan_dhcp_nvram_publish_compensates_partial_updates",
    'assert(strcmp(fake.events, "ABCcba") == 0)',
    "assert(rollback_status == EIO);",
):
    assert marker in test, marker
nvram_state_call = bound.index("status = lan_dhcp_nvram_state_publish(")
assert "network_transaction_applied = 1;" in bound[:nvram_state_call]
assert 'lease_state[6].name = "lan_lease_t";' in bound
assert "lan_dhcp_effective_lease_seconds(" in bound
assert "lease_dur = (int)parsed_lease;" in bound
assert "dhcp_lease_decimal_is_valid(value, 0U, 2147483647U" not in bound
for marker in (
    "#define LAN_DHCP_DEFAULT_LEASE_SECONDS DHCP_LEASE_DEFAULT_DURATION_SECONDS",
    "#define LAN_DHCP_MIN_LEASE_SECONDS DHCP_LEASE_MIN_DURATION_SECONDS",
    "#define LAN_DHCP_MAX_LEASE_SECONDS DHCP_LEASE_MAX_DURATION_SECONDS",
    "test_lan_lease_duration_requires_canonical_client_value",
    'lan_dhcp_effective_lease_seconds("3600 7200", &seconds)',
):
    assert marker in callback_policy + callback_test, marker
for marker in (
    "#define DHCP_LEASE_DEFAULT_DURATION_SECONDS 3600U",
    "#define DHCP_LEASE_MIN_DURATION_SECONDS 16U",
    "#define DHCP_LEASE_MAX_DURATION_SECONDS 0x0fffffffU",
    "dhcp_lease_effective_duration_seconds(const char *option,",
):
    assert marker in policy, marker
assert "dhcp_lease_effective_duration_seconds(option, lease_seconds)" in callback_policy
for key in (
    "lan_ipaddr_t", "lan_netmask_t", "lan_gateway_t", "lan_dns_t",
    "lan_domain_t", "lan_wins_t", "lan_lease_t",
):
    assert key in bound
nvram_failure = bound[nvram_state_call:]
assert "if (status != 0)" in nvram_failure
assert "dhcp_lease_bound_apply(" in nvram_failure
assert "old_ipaddr, old_netmask, old_gateway" in nvram_failure
assert "context.lan_gateway = old_gateway;" in nvram_failure
assert "context.lan_domain = old_domain;" in nvram_failure
assert "context.lan_dns = old_dns;" in nvram_failure
assert "LAN DHCP NVRAM restoration incomplete" in nvram_failure
assert "LAN DHCP kernel/resolver rollback failed" in nvram_failure
assert nvram_failure.index("if (status != 0)") < nvram_failure.index("dhcp_lease_bound_apply(") < nvram_failure.index("return status;")
assert 'nvram_set_temp("lan_ipaddr_t", lease_ip)' not in bound
iapp_retry_probe = bound.index(
    "iapp_retry_pending = lan_dhcp_iapp_restart_retry_pending();"
)
iapp_restart_gate = bound.index(
    "if (lan_dhcp_iapp_restart_required(", iapp_retry_probe
)
iappd_declaration = bound.index(
    "int iappd_wait_status, iappd_errno, iappd_status;",
    iapp_restart_gate
)
iappd_errno_reset = bound.index("errno = 0;", iappd_declaration)
iappd_start = bound.index(
    'iappd_wait_status = system("/usr/bin/iappd.sh restart");',
    iappd_errno_reset,
)
iappd_errno_capture = bound.index("iappd_errno = errno;", iappd_start)
iappd_status_normalize = bound.index(
    "iappd_status = rc_service_system_command_status(",
    iappd_errno_capture,
)
iappd_failure = bound.index("if (iappd_status != 0)", iappd_status_normalize)
iappd_log = bound.index("IAPP daemon restart after lease update failed", iappd_failure)
iappd_errno_restore = bound.index(
    "rc_service_lifecycle_restore_errno(iappd_status);", iappd_log
)
iappd_compact = "".join(bound.split())
assert (
    "iappd_status=rc_service_system_command_status(iappd_wait_status,iappd_errno);"
    in iappd_compact
)
assert (
    iapp_retry_probe < iapp_restart_gate
    < iappd_declaration < iappd_errno_reset
    < iappd_start < iappd_errno_capture < iappd_status_normalize
    < iappd_failure < iappd_log < iappd_errno_restore
)
networkmap_probe = bound.index(
    "networkmap_retry_pending = lan_dhcp_networkmap_retry_pending();", iappd_log
)
networkmap_gate = bound.index(
    "if (lan_dhcp_networkmap_request_required(", networkmap_probe
)
assert networkmap_probe < networkmap_gate
networkmap_queue = bound.index(
    "networkmap_retry_status = notify_rc_status(RCN_RESTART_NETWORKMAP);",
    networkmap_gate,
)
networkmap_queue_failure = bound.index(
    "if (networkmap_retry_status != 0)", networkmap_queue
)
networkmap_queue_log = bound.index(
    "networkmap refresh notification failed on %s",
    networkmap_queue_failure
)
callback_return = bound.index(
    "return lan_dhcp_bound_callback_status(0, hosts_status);",
    networkmap_queue_log,
)
assert iappd_start < iappd_failure < iappd_log < networkmap_probe < networkmap_gate < networkmap_queue
assert networkmap_queue < networkmap_queue_failure < networkmap_queue_log < callback_return
assert bound.count('system("/usr/bin/iappd.sh restart")') == 1
# udhcpc runs in a short-lived rc process: PID 1 alone owns the confirmed
# lan_interface_start_status snapshot required by networkmap's start guard.
assert "Always queue the refresh." in bound
assert "only PID 1" in bound
assert bound.count("notify_rc_status(RCN_RESTART_NETWORKMAP)") == 1
assert "restart_networkmap()" not in bound
assert "networkmap_status" not in bound

retry_marker_policy = c_function_body(
    callback_policy, "lan_dhcp_networkmap_retry_marker_update_with_ops("
)
for token in (
    "queue_status == 0",
    "marker_clear_operation(context)",
    "marker_create_operation(context)",
    "lock_operation(context)",
    "unlock_operation(context)",
    "marker_errno > 0 ? marker_errno : EIO",
):
    assert token in retry_marker_policy, token
assert '"lan_dhcp_networkmap_retry"' in callback_policy
assert '"lan_networkmap_retry"' in callback_policy
assert '"lan_dhcp_iapp_restart_retry"' in callback_policy
assert "lan_dhcp_retry_records_pending(int probe_status, int fallback_read_status," in callback_policy
assert "lan_dhcp_networkmap_retry_required(int probe_status," in callback_policy
assert "lan_dhcp_retry_markers_update_with_ops(" in callback_policy
assert "queue_marker_operation(context, retry_pending)" in callback_policy
assert "fallback_marker_operation(context, retry_pending)" in callback_policy
assert "lan_dhcp_iapp_restart_required(int lease_changed, int routes_changed," in callback_policy
assert "LAN_DHCP_IAPP_RESTART_RETRY_NVRAM_KEY" in callback_policy
assert "lan_dhcp_iapp_restart_retry_required(int probe_status," in callback_policy
assert "fallback_read_status < 0" in callback_policy
assert 'fallback_value, "0"' in callback_policy
assert "lan_dhcp_retry_markers_update_with_ops(" in callback_policy
assert "queue_marker_operation(context, retry_pending)" in callback_policy
assert "fallback_marker_operation(context, retry_pending)" in callback_policy
assert "test_retry_markers_update_independently" in callback_test
retry_marker = c_function_body(
    lan, "lan_dhcp_networkmap_retry_marker_update(int notification_status)"
)
assert "lan_dhcp_retry_markers_update_with_ops(" in retry_marker
networkmap_file_marker_body = c_function_body(
    lan, "lan_dhcp_networkmap_retry_file_marker_update(void *opaque,"
)
for token in (
    "context.marker_name = LAN_DHCP_NETWORKMAP_RETRY_MARKER;",
    "lan_dhcp_networkmap_retry_marker_update_with_ops(",
    "lan_dhcp_networkmap_retry_marker_lock",
    "lan_dhcp_networkmap_retry_marker_create",
    "lan_dhcp_networkmap_retry_marker_clear",
    "lan_dhcp_networkmap_retry_marker_unlock",
):
    assert token in networkmap_file_marker_body, token
networkmap_fallback_body = c_function_body(
    lan, "lan_dhcp_networkmap_retry_fallback_update(int retry_pending)"
)
assert "nvram_set_int_temp(" in networkmap_fallback_body
assert "LAN_DHCP_NETWORKMAP_RETRY_NVRAM_KEY" in networkmap_fallback_body
assert "lan_dhcp_retry_fallback_update_status(" in networkmap_fallback_body
retry_pending = c_function_body(
    lan, "lan_dhcp_networkmap_retry_pending("
)
assert "LAN_DHCP_NETWORKMAP_RETRY_MARKER" in retry_pending
assert "RCN_RESTART_NETWORKMAP" in retry_pending
retry_lock = c_function_body(
    lan, "lan_dhcp_networkmap_retry_marker_lock("
)
assert "rc_notify_queue_lock_acquire(context->dir_fd, 0)" in retry_lock
retry_create = c_function_body(
    lan, "lan_dhcp_networkmap_retry_marker_create("
)
assert "context->marker_name" in retry_create
assert "rc_notify_queue_touch_at(" in retry_create
retry_clear = c_function_body(
    lan, "lan_dhcp_networkmap_retry_marker_clear("
)
assert "context->marker_name" in retry_clear
assert "rc_notify_queue_unlinkat_retry(" in retry_clear
retry_unlock = c_function_body(
    lan, "lan_dhcp_networkmap_retry_marker_unlock("
)
assert "rc_notify_queue_lock_release(context->lock_fd)" in retry_unlock
assert "close(context->lock_fd)" in retry_unlock
retry_update_call = bound.index(
    "lan_dhcp_networkmap_retry_marker_update(", networkmap_queue
)
assert networkmap_queue < retry_update_call < callback_return
assert "test_failed_networkmap_queue_persists_retry_marker" in callback_test
assert "fixture.clear_calls == 2 && fixture.unlock_calls == 4" in callback_test

assert "lan_dhcp_networkmap_request_required(" in bound
assert "lan_dhcp_networkmap_request_required(int address_changed, int is_renew," in callback_policy
assert "lan_dhcp_networkmap_retry_required(" in networkmap_retry_pending
assert "lan_dhcp_networkmap_retry_required(int probe_status," in callback_policy
assert "test_networkmap_probe_failure_conservatively_requeues" in callback_test
assert "test_networkmap_refreshes_changed_address_renewals" in callback_test
assert "test_networkmap_pending_refresh_retries_unchanged_renew" in callback_test
assert "lan_dhcp_networkmap_request_required(0, 1, 0) == 0" in callback_test
assert "lan_dhcp_networkmap_request_required(0, 1, 1) == 1" in callback_test

networkmap_retry_probe = c_function_body(
    lan, "lan_dhcp_networkmap_retry_marker_probe("
)
assert "rc_notify_queue_marker_is_safe_at(" in networkmap_retry_probe
assert "saved_errno == ENOENT" in networkmap_retry_probe
networkmap_retry_pending = c_function_body(
    lan, "lan_dhcp_networkmap_retry_pending(void)"
)
assert "rc_notify_queue_open_dir(DIR_RC_INCOMPLETE, 0)" in networkmap_retry_pending
assert "LAN_DHCP_NETWORKMAP_RETRY_MARKER" in networkmap_retry_pending
assert "RCN_RESTART_NETWORKMAP" in networkmap_retry_pending
assert "LAN_DHCP_NETWORKMAP_RETRY_NVRAM_KEY" in networkmap_retry_pending
assert "nvram_get_checked(" in networkmap_retry_pending
assert "lan_dhcp_networkmap_retry_required(" in networkmap_retry_pending
assert "cannot inspect all networkmap refresh retry records" in networkmap_retry_pending
assert "close(dir_fd)" in networkmap_retry_pending
iapp_retry_pending_body = c_function_body(
    lan, "lan_dhcp_iapp_restart_retry_pending(void)"
)
assert "rc_notify_queue_open_dir(DIR_RC_INCOMPLETE, 0)" in iapp_retry_pending_body
assert "LAN_DHCP_IAPP_RESTART_RETRY_MARKER" in iapp_retry_pending_body
assert "LAN_DHCP_IAPP_RESTART_RETRY_NVRAM_KEY" in iapp_retry_pending_body
assert "nvram_get_checked(" in iapp_retry_pending_body
assert "lan_dhcp_iapp_restart_retry_required(" in iapp_retry_pending_body
assert "cannot inspect all IAPP restart retry records" in iapp_retry_pending_body
assert "close(dir_fd)" in iapp_retry_pending_body
iapp_retry_update_body = c_function_body(
    lan, "lan_dhcp_iapp_restart_retry_marker_update(int restart_status)"
)
assert "lan_dhcp_retry_markers_update_with_ops(" in iapp_retry_update_body
iapp_file_marker_body = c_function_body(
    lan, "lan_dhcp_iapp_restart_retry_file_marker_update(void *opaque,"
)
assert "context.marker_name = LAN_DHCP_IAPP_RESTART_RETRY_MARKER;" in iapp_file_marker_body
assert "lan_dhcp_networkmap_retry_marker_update_with_ops(" in iapp_file_marker_body
assert "lan_dhcp_networkmap_retry_marker_lock" in iapp_file_marker_body
assert "lan_dhcp_networkmap_retry_marker_create" in iapp_file_marker_body
assert "lan_dhcp_networkmap_retry_marker_clear" in iapp_file_marker_body
assert "lan_dhcp_networkmap_retry_marker_unlock" in iapp_file_marker_body
iapp_fallback_body = c_function_body(
    lan, "lan_dhcp_iapp_restart_retry_fallback_update(int retry_pending)"
)
assert "nvram_set_int_temp(" in iapp_fallback_body
assert "LAN_DHCP_IAPP_RESTART_RETRY_NVRAM_KEY" in iapp_fallback_body
assert "lan_dhcp_retry_fallback_update_status(" in iapp_fallback_body
assert "lan_dhcp_iapp_restart_retry_marker_update(iappd_status)" in bound
assert "lan_dhcp_iapp_restart_retry_required(" in iapp_retry_pending_body
assert "test_iapp_restart_retries_failed_unchanged_renew" in callback_test
assert "test_iapp_restart_probe_failure_conservatively_retries" in callback_test
assert "lan_dhcp_iapp_restart_required(0, 0, 1, 1) == 1" in callback_test
assert "lan_dhcp_iapp_restart_retry_required(0, -EIO, NULL) == 1" in callback_test
assert 'lan_dhcp_iapp_restart_retry_required(0, 1, "0") == 0' in callback_test
assert "lan_dhcp_retry_fallback_update_status(-1, ENOSPC) == ENOSPC" in callback_test
assert '#include <rc_notify_queue.h>' in lan
assert '#defineRCN_RESTART_NETWORKMAP"restart_networkmap"' in "".join(notify_header.split())
assert "rc_notify_event_name_is_safe" in notify_queue_header
notifications = c_function_body(rc_source, "handle_notifications(void)")
networkmap_event = notifications.index(
    "strcmp(entry->d_name, RCN_RESTART_NETWORKMAP) == 0"
)
networkmap_action = notifications.index("restart_networkmap()", networkmap_event)
assert networkmap_event < networkmap_action
assert "rc_notify_merge_action_result" in notifications[networkmap_event:networkmap_action]
assert "action_result < 0" in notifications[networkmap_action:]
assert "test_successful_lease_commit_ignores_ancillary_refresh_failure" in callback_test
assert publish.count("notify_rc_status(RCN_RESTART_DHCPD)") == 2
assert "notification_status = notify_rc_status(RCN_RESTART_DHCPD);" in publish
assert "next AP DHCP renewal will retry hostname-file publication" in publish
assert "lan_dhcp_hosts_refresh_required(int lease_changed, int is_renew," in callback_policy
assert "int is_ap_mode, int retry_pending)" in callback_policy
assert "lan_dhcp_hosts_retry_required(int probe_status, int fallback_read_status," in callback_policy
assert "LAN_DHCP_HOSTS_RETRY_NVRAM_KEY" in callback_policy
assert "lan_dhcp_hosts_publish_with_retry_markers(" in callback_policy
assert "queue_marker_operation(context, 1)" in callback_policy
assert "fallback_marker_operation(context, 1)" in callback_policy
assert "publish_status = publish_operation(context);" in callback_policy
assert "test_hosts_retry_marker_failure_keeps_fallback" in callback_test
assert "LAN_DHCP_HOSTS_RETRY_MARKER" in callback_policy
assert "test_ap_same_value_renew_always_refreshes_hosts" in callback_test
assert "test_router_same_value_renew_retries_failed_hosts_publication" in callback_test
assert "lan_dhcp_hosts_refresh_required(0, 1, 0, 0) == 0" in callback_test
assert "lan_dhcp_hosts_refresh_required(0, 1, 1, 0) == 1" in callback_test
assert "lan_dhcp_hosts_retry_required(0, -EIO, NULL) == 1" in callback_test

# The DHCPACK callback's exit status controls BusyBox's lease commit:
# initial BOUND failures are deconfigured, while RENEW failures retain the
# previous lease and retry against its original T2/expiry deadlines.
script_runner = c_function_body(busybox, "udhcp_run_script(")
assert "status = spawn_and_wait(argv);" in script_runner
assert "return status;" in script_runner
ack_script_call = "script_status = udhcp_run_script(&packet, script_name);"
ack_script_start = busybox.index(ack_script_call)
ack_lease_commit = busybox.index(
    "lease_t1_deadline = start + renewal_seconds;", ack_script_start
)
ack_transition = busybox[ack_script_start:ack_lease_commit]
failure_start = ack_transition.index("if (script_status != 0)")
failure_end = ack_transition.index(
    "lease_plan_status = udhcpc_lease_script_plan(", failure_start
)
failure_body = ack_transition[failure_start:failure_end]
assert "if (state == REQUESTING)" in failure_body
assert "udhcpc_script_failure_prepare_retry(1," in failure_body
assert "udhcpc_active_lease_expired(" in failure_body
assert "udhcpc_active_lease_retry_plan(" in failure_body
failure_compact = "".join(failure_body.split())
assert "udhcpc_bound_script_failure_requires_deconfig(state==REQUESTING)" in failure_compact
assert 'deconfig_status = udhcp_run_script(NULL, "deconfig");' in failure_body
assert "udhcpc_deconfig_retry_required(deconfig_status)" in failure_body
assert "udhcpc_schedule_deconfig_retry(INIT_SELECTING, 0," in failure_body
assert failure_compact.index("if(script_status!=0)") < failure_compact.index(
    "udhcpc_bound_script_failure_requires_deconfig(state==REQUESTING)"
)

assert "#define DECONFIG_PENDING 7" in busybox
pending = busybox.rindex("case DECONFIG_PENDING:")
pending_end = busybox.index("case RELEASED:", pending)
pending_body = busybox[pending:pending_end]
assert 'udhcp_run_script(NULL, "deconfig")' in pending_body
assert "udhcpc_deconfig_retry_required(deconfig_status)" in pending_body
assert "state = deconfig_resume_state;" in pending_body

# A pending DHCP deconfig belongs to udhcpc: request RELEASE with an
# interface-scoped identity, wait for callback cleanup, then stop only that
# same client generation. Ordinary WAN daemons keep their separate policy.
wan_stop = compact(c_function_body(wan, "stop_wan_locked(void)"))
wan_dhcp_signal = 'operation_status = signal_services_with_pidfiles_argv2( wan_udhcpc_pidfiles, "udhcpc", man_ifname, SIGUSR2);'
viptv_dhcp_signal = 'operation_status = signal_services_with_pidfiles_argv2( viptv_udhcpc_pidfiles, "udhcpc", viptv_ifname, SIGUSR2);'
wan_dhcp_stop = 'operation_status = kill_services_with_pidfiles_argv2( NULL, wan_udhcpc_pidfiles, "udhcpc", man_ifname, 0, 30, 0);'
viptv_dhcp_stop = 'operation_status = kill_services_with_pidfiles_argv2( NULL, viptv_udhcpc_pidfiles, "udhcpc", viptv_ifname, 0, 30, 0);'
wan_dhcp_grace_wait = "service_wait_microseconds(300000U) != 0"
wan_daemon_stop = "kill_services(svcs_wan, 3, 1)"
assert wan_dhcp_signal in wan_stop
assert viptv_dhcp_signal in wan_stop
assert wan_dhcp_stop in wan_stop
assert viptv_dhcp_stop in wan_stop
assert wan_dhcp_grace_wait in wan_stop
assert 'signal_services_with_pidfiles(' not in wan_stop
assert 'kill_services_with_pidfiles(' not in wan_stop
assert 'process_pidfile_signal(wan_udhcpc_pidfiles' not in wan_stop
assert wan_stop.index(wan_dhcp_signal) < wan_stop.index(viptv_dhcp_signal)
assert wan_stop.index(viptv_dhcp_signal) < wan_stop.index(wan_dhcp_grace_wait)
assert wan_stop.index(wan_dhcp_grace_wait) < wan_stop.index(wan_dhcp_stop)
assert wan_stop.index(wan_dhcp_stop) < wan_stop.index(viptv_dhcp_stop)
assert wan_stop.index(viptv_dhcp_stop) < wan_stop.index(wan_daemon_stop)

wan_pidfile_stop = compact(c_function_body(
    wan, "stop_udhcpc_pidfile(const char *path, const char *expected_ifname)"
))
assert 'signal_services_with_pidfiles_argv2( pidfiles, "udhcpc", expected_ifname, SIGUSR2)' in wan_pidfile_stop
assert 'kill_services_with_pidfiles_argv2( NULL, pidfiles, "udhcpc", expected_ifname, 0, 30, 0)' in wan_pidfile_stop
assert 'signal_services_with_pidfiles(' not in wan_pidfile_stop
assert 'kill_services_with_pidfiles(' not in wan_pidfile_stop

lan_stop = compact(c_function_body(lan, "stop_lan_with_teardown_state(int is_ap_mode, int *interface_teardown_started)"))
lan_stop_abi = compact(c_function_body(lan, "stop_lan(int is_ap_mode)"))
assert "stop_lan_with_teardown_state(is_ap_mode, NULL)" in lan_stop_abi
lan_dhcp_stop = "ap_dhcp_stop_status = stop_udhcpc_lan();"
assert lan_dhcp_stop in lan_stop
assert "kill_services(svcs, 3, 1)" in lan_stop
stop_call = lan_stop.index(lan_dhcp_stop)
ap_preflight = lan_stop.index("if (is_ap_mode) {")
ap_teardown = lan_stop.index("if (is_ap_mode) {", stop_call)
assert ap_preflight < stop_call < ap_teardown
assert lan_stop.index('rc_wan_nvram_copy_value( lan_nvram_get_checked, NULL, "lan_ipaddr_t", lan_ip, sizeof(lan_ip))') < stop_call
assert stop_call < lan_stop.index("kill_services(svcs, 3, 1)")
router_branch = lan_stop[lan_stop.index("} else {", ap_teardown):]
assert "if (ap_dhcp_stop_status != 0)" in router_branch
assert "conntrack_status = lan_ip_status;" in lan_stop
assert "return rc_first_service_start_status(conntrack_status, ap_dhcp_stop_status);" in router_branch
assert "return ap_dhcp_stop_status;" not in router_branch
assert router_branch.index("if (ap_dhcp_stop_status != 0)") < router_branch.index("flush_conntrack_table(lan_ip)")

lan_pidfile_stop = compact(c_function_body(lan, "stop_udhcpc_lan(void)"))
lan_release_signal = 'signal_services_with_pidfiles_argv2( pidfiles, "udhcpc", IFNAME_BR, SIGUSR2)'
lan_release_stop = 'kill_services_with_pidfiles_argv2( NULL, pidfiles, "udhcpc", IFNAME_BR, 0, 30, 0)'
assert lan_release_signal in lan_pidfile_stop
assert lan_release_stop in lan_pidfile_stop
assert "process_pidfile_signal(" not in lan_pidfile_stop
assert "signal_services_with_pidfiles(" not in lan_pidfile_stop
assert "kill_services_with_pidfiles(" not in lan_pidfile_stop
assert '#include "service_wait_policy.h"' in lan
assert '#include "udhcpc_stop_policy.h"' in lan
assert "IFNAME_BR" in lan_pidfile_stop
assert "udhcpc_stop_release_wait_required(signal_status)" in lan_pidfile_stop
assert "udhcpc_stop_release_status( signal_status, signal_errno, 0)" in lan_pidfile_stop
assert "service_wait_microseconds(UDHCPC_STOP_DECONFIG_GRACE_US)" in lan_pidfile_stop
assert "udhcpc_stop_release_status( signal_status, signal_errno, wait_status)" in lan_pidfile_stop
assert "if (release_status != 0)" in lan_pidfile_stop
assert "rc_service_lifecycle_restore_errno(signal_errno);" in lan_pidfile_stop
assert "errno = release_status;" in lan_pidfile_stop
assert "return release_status;" in lan_pidfile_stop
assert "refusing LAN DHCP stop: interface-scoped PID identity is unknown" in lan_pidfile_stop
assert "refusing LAN DHCP stop: deconfig grace wait failed" in lan_pidfile_stop
assert "service_wait_microseconds(300000U)" not in lan_pidfile_stop
assert "usleep(300000)" not in lan_pidfile_stop
assert (
    lan_pidfile_stop.index("signal_services_with_pidfiles_argv2(")
    < lan_pidfile_stop.index("udhcpc_stop_release_wait_required(signal_status)")
    < lan_pidfile_stop.index("udhcpc_stop_release_status( signal_status, signal_errno, 0)")
    < lan_pidfile_stop.index("service_wait_microseconds(UDHCPC_STOP_DECONFIG_GRACE_US)")
    < lan_pidfile_stop.index("udhcpc_stop_release_status( signal_status, signal_errno, wait_status)")
    < lan_pidfile_stop.index("refusing LAN DHCP stop: deconfig grace wait failed")
    < lan_pidfile_stop.index("kill_services_with_pidfiles_argv2(")
)

# WAN stop covers both WAN/VIPTV clients in one PID-file batch; LAN selects
# only br0 by argv[2], and USB WAN/AP LAN retain their dedicated helpers.
assert wan.count('"udhcpc", man_ifname, 0, 30, 0') == 1
assert wan.count('"udhcpc", viptv_ifname, 0, 30, 0') == 1
assert lan.count('"udhcpc", IFNAME_BR, 0, 30, 0') == 1
assert '"udhcpc", 0, 30, 0' not in (wan + lan)
assert '"udhcpc", 0, 3, 1' not in (wan + lan)

# SIGTERM jumps to ret0. If a deconfig is pending, ret0 retries it rather
# than letting the client exit immediately; default -A is 20 seconds.
assert 'int tryagain_timeout = 20;' in busybox
sigterm_start = busybox.index("case SIGTERM:")
sigterm_end = busybox.index("/* Is it a packet? */", sigterm_start)
assert "goto ret0;" in busybox[sigterm_start:sigterm_end]
ret0 = busybox[busybox.index(" ret0:"):]
assert "state == DECONFIG_PENDING" in ret0
assert 'udhcp_run_script(NULL, "deconfig")' in ret0
assert "while (udhcpc_deconfig_retry_required(release_status))" in ret0
assert "sleep(retry_delay);" in ret0

filters = workflow.split("jobs:", 1)[0]
push, pr = filters.split("  pull_request:", 1)
required = (
    ".github/workflows/wan-dhcp-callback-stability.yml",
    "trunk/user/rc/src/net_lan.c",
    "trunk/user/rc/src/dhcp_lease_policy.h",
    "trunk/user/rc/src/tests/dhcp_lease_policy.c",
    "scripts/check_lan_dhcp_deconfig.py",
)
callback_required = (
    "trunk/user/rc/src/lan_dhcp_callback_policy.h",
    "trunk/user/rc/src/tests/lan_dhcp_callback_policy.c",
)
for path in required + callback_required:
    assert path in push, "missing push path: " + path
    assert path in pr, "missing pull_request path: " + path
xy_trigger = xy.split("\njobs:", 1)[0]
for path in required[1:]:
    assert xy_trigger.count('"' + path + '"') >= 1, "missing/duplicate XY-C1 trigger path: " + path

# Manual LAN resolver policy and its regression sources are explicit XY-C1
# inputs so production changes trigger a firmware build, not just host tests.
manual_resolver_xy_required = (
    "trunk/user/rc/src/manual_lan_resolver_policy.h",
    "trunk/user/rc/src/tests/manual_lan_resolver_policy.c",
    "scripts/check_manual_lan_resolver_route.py",
    ".github/workflows/manual-lan-resolver-route.yml",
)
for path in manual_resolver_xy_required:
    assert xy.count('"' + path + '"') == 1, "missing/duplicate XY-C1 path: " + path

# Kernel hostname/domain syscalls are part of the LAN host publication
# contract: both must be attempted and their first errno must reach deconfig.
assert '#include "lan_kernel_name_policy.h"' in lan
assert "typedef int (*lan_kernel_name_setter_t)(const char *name, size_t length);" in kernel_policy
assert "status = ops->set_hostname(hostname, strlen(hostname));" in kernel_policy
assert "status = ops->set_domainname(domainname, strlen(domainname));" in kernel_policy
assert "if (status != 0 && first_status == 0)" in kernel_policy
assert "return EINVAL;" in kernel_policy
for marker in (
    "test_success_updates_both_kernel_names",
    "test_hostname_failure_does_not_skip_domain_update",
    "test_domain_failure_is_reported_after_hostname_update",
    "test_invalid_inputs_fail_before_system_calls",
    "test_missing_setter_fails_closed",
    "LAN kernel hostname/domain status regression: PASS",
):
    assert marker in kernel_test, marker

hostname_getter = c_function_body(net_source, "get_our_hostname(void)")
hostname_getter_compact = compact(hostname_getter)
productid_read = hostname_getter_compact.index('"productid"')
productid_read_error = hostname_getter_compact.index(
    "if (status != 0)", productid_read
)
productid_error_errno = hostname_getter_compact.index(
    "errno = status;", productid_read_error
)
productid_error_return = hostname_getter_compact.index(
    "return NULL;", productid_error_errno
)
productid_validate = hostname_getter_compact.index(
    "if (!host_name[0] || !is_valid_hostname(host_name))",
    productid_error_return,
)
productid_reject_errno = hostname_getter_compact.index(
    "errno = EINVAL;", productid_validate
)
productid_reject_return = hostname_getter_compact.index(
    "return NULL;", productid_reject_errno
)
hostname_publish = hostname_getter_compact.index(
    "return sanity_hostname(host_name);"
)
assert (
    productid_read
    < productid_read_error
    < productid_error_errno
    < productid_error_return
    < productid_validate
    < productid_reject_errno
    < productid_reject_return
    < hostname_publish
)

host_body = c_function_body(
    lan, "create_hosts_lan_internal(const char *lan_ipaddr, const char *lan_dname,")
assert "char *lan_hname;" in host_body
assert "lan_hname = get_our_hostname();" in host_body
assert "if (!lan_hname)" in host_body
assert "saved_errno = errno ? errno : EIO;" in host_body
assert "return saved_errno;" in host_body
assert "!lan_hname || !is_valid_hostname(lan_hname)" not in host_body
host_body_compact = compact(host_body)
hostname_read = host_body_compact.index("lan_hname = get_our_hostname();")
hostname_missing = host_body_compact.index("if (!lan_hname)", hostname_read)
hostname_saved = host_body_compact.index("saved_errno = errno ? errno : EIO;", hostname_missing)
hostname_return = host_body_compact.index("return saved_errno;", hostname_saved)
assert hostname_read < hostname_missing < hostname_saved < hostname_return
assert hostname_return < host_body_compact.index("get_lan_addr6_host_snapshot_status(")
assert hostname_return < host_body_compact.index("dnsmasq_file_open(hostname_temp)")
assert "lan_kernel_names_apply(lan_hname, lan_dname," in host_body
assert "int hosts_lock = prelocked_hosts_lock;" in host_body
assert "int owns_hosts_lock = (prelocked_hosts_lock < 0);" in host_body
assert "if (owns_hosts_lock)" in host_body
assert "if (owns_hosts_lock && hosts_lock >= 0)" in host_body
host_wrapper = c_function_body(
    lan, "create_hosts_lan(const char *lan_ipaddr, const char *lan_dname)")
assert "return create_hosts_lan_internal(lan_ipaddr, lan_dname, -1);" in host_wrapper

# AP updates must lock before the lease snapshot and keep the lock until all
# hostname/hosts and kernel-name publications complete.
update_hosts = c_function_body(lan, "update_hosts_ap(void)")
hosts_lock_pos = update_hosts.index("dnsmasq_lifecycle_lock_acquire_path(")
hosts_snapshot_pos = update_hosts.index("rc_wan_nvram_copy_snapshot(")
hosts_publish_pos = update_hosts.index(
    "create_hosts_lan_internal(lan_ipaddr, lan_dname, hosts_lock)")
hosts_unlock_pos = update_hosts.index("dnsmasq_lifecycle_lock_release(hosts_lock)")
assert "DNSMASQ_HOSTNAME_LOCK_FILE" in update_hosts
assert hosts_lock_pos < hosts_snapshot_pos < hosts_publish_pos < hosts_unlock_pos
assert "errno = status;" in update_hosts

assert "lan_sethostname_status" in lan
assert "sethostname(name, length)" in lan
assert "lan_setdomainname_status" in lan
assert "setdomainname(name, length)" in lan
assert host_body.index("lan_kernel_names_apply") < host_body.index("dnsmasq_lifecycle_lock_release(hosts_lock)")
apply_status = host_body.index("lan_kernel_names_apply")
lock_release = host_body.index("dnsmasq_lifecycle_lock_release(hosts_lock)")
first_error_log = host_body.index("if (saved_errno != 0)", apply_status)
final_error = host_body.index("if (saved_errno != 0) {", lock_release)
assert apply_status < first_error_log < lock_release < final_error
assert "errno = saved_errno;" in host_body
assert "return saved_errno;" in host_body
assert "sethostname(lan_hname" not in host_body
assert "setdomainname(lan_dname" not in host_body
assert 'fprintf(hosts_fp, "%s %s\\n", lan_ipaddr, "my.router");' in host_body
safe_static_hosts = host_body.index('dnsmasq_file_is_safe_regular("/tmp/hosts.static") == 0')
static_hosts_load = host_body.index('load_user_config(hosts_fp, "/tmp", "hosts.static", NULL)', safe_static_hosts)
hosts_lock_acquire = host_body.index("dnsmasq_lifecycle_lock_acquire_path(", static_hosts_load)
assert safe_static_hosts < static_hosts_load < hosts_lock_acquire
assert 'else if (errno != ENOENT)' in host_body[static_hosts_load:hosts_lock_acquire]
assert "#if defined (USE_IPV6)" in host_body
assert 'fprintf(hosts_fp, "%s %s %s\\n", "::1", "localhost.localdomain", "localhost");' in host_body
lan_ipv6_snapshot = host_body.index(
    "ipv6_type_status = get_lan_addr6_host_snapshot_status("
)
lan_ipv6_error = host_body.index(
    "if (ipv6_type_status != 0)", lan_ipv6_snapshot
)
lan_ipv6_return = host_body.index("return ipv6_type_status;", lan_ipv6_error)
lan_hostname_stage = host_body.index("dnsmasq_file_open(hostname_temp)")
lan_ipv6_publish = host_body.index("if (ipv6_type != IPV6_DISABLED)")
assert (
    lan_ipv6_snapshot < lan_ipv6_error < lan_ipv6_return
    < lan_hostname_stage < lan_ipv6_publish
)
assert "get_lan_addr6_host(" not in host_body
assert "lan_addr6_host[0]" in host_body
assert 'fprintf(hosts_fp, "%s %s\\n", lan_addr6_host, "my.router");' in host_body


# IPTV route teardown snapshots the gateway and all route inventories as
# one checked tuple; lease metadata publication is a separate five-key commit.
manv_route = c_function_body(wan, "manv_route_deconfig(char *man_ifname)")
assert "rc_wan_nvram_copy_snapshot(" in manv_route
assert 'fields[0].param_name = "manv_gateway";' in manv_route
assert 'fields[1].param_name = "manv_routes";' in manv_route
assert 'fields[2].param_name = "manv_routes_rfc";' in manv_route
assert 'fields[3].param_name = "manv_routes_ms";' in manv_route
assert "route_storage[3][WAN_MAN_DHCP_ROUTE_SNAPSHOT_SIZE]" in manv_route
snapshot_call = manv_route.index("route_status = rc_wan_nvram_copy_snapshot(")
snapshot_failure = manv_route.index("if (route_status != 0)", snapshot_call)
route_delete = manv_route.index("route_result = control_dhcp_routes(", snapshot_failure)
assert snapshot_call < snapshot_failure < route_delete
assert "return route_status;" in manv_route[snapshot_failure:route_delete]
assert "route_result = route_del(" in manv_route
assert "return route_status;" in manv_route
assert "preserving lease metadata for retry" in manv_route
assert "wan_dhcp_nvram_publish_values(" not in manv_route
assert "nvram_set_temp(" not in manv_route

publish_helper = c_function_body(wan, "wan_dhcp_nvram_publish_values(")
assert "nvram_transaction_begin(&transaction)" in publish_helper
assert "nvram_transaction_get(" in publish_helper
assert "wan_dhcp_nvram_transaction_set, &transaction" in publish_helper
assert "nvram_transaction_set(&transaction" not in publish_helper
assert "dhcp_lease_nvram_publish(" in publish_helper
assert "nvram_transaction_end(&transaction)" in publish_helper
assert "wan_dhcp_nvram_restore_values(" in publish_helper
assert "dhcp_lease_text_fits_buffer(" in publish_helper
assert "wan_dhcp_bound_snapshot_add(" in publish_helper
assert "nvram_safe_get((char *)names[i])" not in publish_helper
snapshot_begin = publish_helper.index("nvram_transaction_begin(&transaction)")
snapshot_get = publish_helper.index("nvram_transaction_get(")
snapshot_publish = publish_helper.index("dhcp_lease_nvram_publish(")
snapshot_end = publish_helper.index("nvram_transaction_end(&transaction)")
assert snapshot_begin < snapshot_get < snapshot_publish < snapshot_end
publish_empty = c_function_body(
    wan, "manv_viptv_deconfig_publish_empty_metadata(void *opaque)"
)
assert "return wan_dhcp_nvram_publish_values(names, values, 5);" in publish_empty
for key in ("manv_ipaddr", "manv_gateway", "manv_routes", "manv_routes_ms", "manv_routes_rfc"):
    assert '"' + key + '"' in publish_empty
viptv_policy = policy[policy.index("typedef int (*dhcp_lease_viptv_deconfig_operation)"):
                      policy.index("#endif /* PADAVAN_DHCP_LEASE_POLICY_H */")]
assert "typedef int (*dhcp_lease_viptv_deconfig_publish_operation)" in viptv_policy
assert "return ops->publish_empty_address(context);" in viptv_policy
zcip_deconfig = c_function_body(wan, "zcip_viptv_deconfig(char *man_ifname)")
assert "manv_route_deconfig(man_ifname)" in zcip_deconfig
assert "manv_viptv_deconfig_publish_empty_metadata(NULL)" in zcip_deconfig
assert "interface_status == 0 && route_status == 0" in zcip_deconfig
assert "metadata_status" in zcip_deconfig
assert "nvram_set_temp(" not in zcip_deconfig
for marker in (
    "test_dhcp_viptv_deconfig_metadata_clear_rolls_back_as_one_tuple",
    'assert(strcmp(fake.events, "ABCDE") == 0);',
    'assert(strcmp(fake.events, "ABCDEedcba") == 0);',
    "viptv_fake.publish_status = ENOSPC",
    "assert(transaction_status == ENOSPC);",
    'assert(strcmp(viptv_fake.events, "CRPCRP") == 0);',
):
    assert marker in test, marker


service_policy = (root / "trunk/user/rc/src/service_start_status.h").read_text()
service_test = (root / "trunk/user/rc/src/tests/service_start_status.c").read_text()
lan_restart = c_function_body(lan, "full_restart_lan(void)")
lan_vpn_stop = lan_restart.index("vpn_status = stop_vpn_server()")
abort_start = lan_restart.index("if (lan_status != 0)")
abort_end = lan_restart.index("reset_lan_vars_status()", abort_start)
abort_path = lan_restart[abort_start:abort_end]
stop_lan = lan_restart.index("lan_status = stop_lan_with_teardown_state(")
lan_vpn_stop = lan_restart.index("vpn_status = stop_vpn_server()")
dns_restore = lan_restart.index("start_dns_dhcpd_locked(is_ap_mode)", abort_start)
lock_release = lan_restart.index("dnsmasq_lifecycle_lock_release(dnsmasq_lock)", abort_start)
vpn_restore = lan_restart.index("restore VPN after aborted LAN restart", abort_start)
abort_return = lan_restart.index("return restart_status;", abort_start)
for status_name in (
    "logger_stop_status",
    "lltd_stop_status",
    "infosvr_stop_status",
    "networkmap_stop_status",
):
    stop_call = lan_restart.index(status_name + " = stop_")
    assert lan_vpn_stop < stop_call < stop_lan < abort_start

# The logger keeps its own confirmed-stop guard; bridge-bound daemons now
# restore only through the shared br0 readiness helper.
logger_restore_gate = lan_restart.index(
    "rc_service_restart_after_stop(logger_stop_status)", vpn_restore
)
logger_restore_call = lan_restart.index("start_logger(0)", logger_restore_gate)
bridge_restore_gate = lan_restart.index(
    "lan_restart_start_ready_bridge_services(", vpn_restore
)
assert (
    lan_vpn_stop < stop_lan < abort_start < vpn_restore
    < logger_restore_gate < logger_restore_call
    < bridge_restore_gate < abort_return
)
for status_name in ("lltd_stop_status", "infosvr_stop_status", "networkmap_stop_status"):
    assert (
        "rc_service_restart_after_stop(" + status_name + ")"
        in lan_restart[bridge_restore_gate:abort_return]
    )
assert dns_restore < lock_release < vpn_restore
assert "rc_service_restart_after_stop(int stop_status)" in service_policy
assert "return stop_status == 0;" in service_policy
assert "test_lan_restart_rollback_only_restarts_confirmed_stops" in service_test

router_restart = c_function_body(lan, "full_restart_lan(void)")
logger_policy = (root / "trunk/user/rc/src/logger_start_policy.h").read_text()
logger_test = (root / "trunk/user/rc/src/tests/logger_start_policy.c").read_text()
logger_restart = c_function_body(lan, "full_restart_lan(void)")
logger_compact = compact(logger_restart)
logger_read = logger_compact.index('log_remote_api_result = nvram_get_checked("log_ipaddr", &log_remote_nvram_value);')
logger_classify = logger_compact.index("rc_logger_nvram_address_status(", logger_read)
logger_defer = logger_compact.index("rc_logger_remote_start_deferred(", logger_classify)
logger_restart_gate = logger_compact.index("if (log_remote)", logger_defer)
assert logger_read < logger_classify < logger_defer < logger_restart_gate
assert "log_remote = nvram_invmatch(" not in logger_restart
assert "restart_status = rc_first_service_start_status(" in logger_compact
assert "remote syslog setting is unknown during LAN restart" in logger_restart
assert "rc_logger_remote_start_deferred" in logger_policy
assert "rc_logger_nvram_address_status(-1, EACCES" in compact(logger_test)
assert "rc_logger_remote_start_deferred(EIO, NULL, &defer_until_lan)" in compact(logger_test)

router_abort = router_restart[router_restart.index("if (lan_status != 0)"):]
router_restore = router_abort.index("start_lan(0, 1)")
router_dns_start = router_abort.index("start_dns_dhcpd_locked(is_ap_mode)")
assert "lan_restart_router_interface_restore_required(" in router_abort[:router_restore]
assert router_restore < router_dns_start
assert "restore LAN interface after aborted router-mode teardown" in router_abort


ap_teardown = c_function_body(lan, "stop_lan_with_teardown_state(int is_ap_mode, int *interface_teardown_started)")
ap_restore = c_function_body(lan, "lan_ap_teardown_abort_restore(")
ap_teardown_compact = "".join(ap_teardown.split())
assert "rc_lan_ap_teardown_recovery_required(ap_dhcp_stop_status,status)" in ap_teardown_compact
assert "status = lan_ap_teardown_abort_restore(status," in ap_teardown
assert "start_lan(1, 1)" in ap_restore
assert "notify_run_detect_internet(2)" in ap_restore
assert "rc_lan_ap_teardown_recovery_required(ap_dhcp_stop_status," in ap_teardown_compact
assert "test_ap_lan_teardown_rollback_requires_confirmed_dhcp_stop" in service_test
assert "dhcp_stop_status == 0 && cleanup_status != 0" in service_policy

runtime_snapshot = c_function_body(lan, "lan_dhcp_runtime_snapshot_copy(")
runtime_update = c_function_body(lan, "update_lan_status_with_startup_identity(int is_auto,")
assert "rc_wan_nvram_copy_snapshot(" in runtime_snapshot
assert 'fields[8].param_name = "lan_gateway_t";' in runtime_snapshot
assert "rc_wan_nvram_copy_snapshot(" in runtime_snapshot
assert "lan_dhcp_nvram_state_publish(" in runtime_update
assert "LAN_DHCP_STATUS_METADATA_COUNT" in runtime_update
assert "nvram_set_temp(" not in runtime_update
assert "int update_lan_status(int is_auto);" in rc_header
assert "test_runtime_metadata_refresh_prepares_atomic_four_key_tuple" in callback_test
assert "test_runtime_gateway_selection_preserves_unknown_dhcp_state" in callback_test
route_mode_read = 'fields[9].param_name = "wan_route_x";'
dhcp_enable_read = 'fields[10].param_name = "dhcp_enable_x";'
assert route_mode_read in runtime_snapshot
assert dhcp_enable_read in runtime_snapshot
assert "fields[11]" in runtime_snapshot
assert "get_ap_mode_status(" not in runtime_update
assert "is_dhcpd_enabled_status(" not in runtime_update
assert "LAN status update cannot resolve mode/DHCP state from coherent NVRAM snapshot" in runtime_update
mode_read = "mode_status = rc_ap_mode_read_status("
mode_resolve = "status = lan_dhcp_runtime_mode_resolve("
gateway_resolve = "status = lan_dhcp_runtime_gateway_resolve("
snapshot_at = runtime_update.index("status = lan_dhcp_runtime_snapshot_copy(&snapshot);")
identity_guard = runtime_update.index(
    "status = lan_dhcp_runtime_snapshot_matches_startup_interface("
)
identity_fail_closed = runtime_update.index(
    "lan_interface_start_status = status;", identity_guard
)
mode_read_at = runtime_update.index(mode_read)
mode_resolve_at = runtime_update.index(mode_resolve)
gateway_at = runtime_update.index(gateway_resolve)
metadata_prepare_at = runtime_update.index("lan_dhcp_status_metadata_prepare(")
metadata_publish_at = runtime_update.index("status = lan_dhcp_nvram_state_publish(")
assert snapshot_at < identity_guard < identity_fail_closed < mode_read_at < mode_resolve_at < gateway_at < metadata_prepare_at < metadata_publish_at
gateway_failure = runtime_update.index("if (status != 0)", gateway_at)
gateway_return = runtime_update.index("return status;", gateway_failure)
assert gateway_failure < gateway_return < metadata_prepare_at

lan_start = c_function_body(lan, "start_lan(int is_ap_mode, int do_wait)")
metadata_update = lan_start.index(
    "metadata_status = update_lan_status_with_startup_identity("
)
dhcp_launch = lan_start.index("start_udhcpc_lan(lan_ifname)")
assert metadata_update < dhcp_launch
assert "metadata_status == 0" in lan_start
assert lan_start.count("metadata_status = update_lan_status_with_startup_identity(") == 2
assert "0, lan_ipaddr, lan_netmsk, wan_route_mode" in lan_start

lan_start_tight = "".join(lan_start.split())
assert "intstart_errno=0;" in lan_start_tight
assert "rc_first_service_start_status" not in lan_start
assert "rc_service_lifecycle_restore_errno(start_errno);" in lan_start_tight
assert "returnstart_status;" in lan_start_tight
assert "test_lan_start_first_errno_survives_later_diagnostics" in open(
    "trunk/user/rc/src/tests/service_start_status.c", encoding="utf-8"
).read()
for operation, diagnostic in (
    ("operation_status=start_udhcpc_lan(lan_ifname);",
     'logmessage(LOGNAME,"LANDHCPclientlaunchfailed'),
    ("operation_status=notify_run_detect_internet(60);",
     'logmessage(LOGNAME,"LANInternetmonitorstartupincomplete'),
    ("operation_status=lan_up_manual_with_snapshot(lan_ifname,lan_dname,lan_gateway,lan_dns1,lan_dns2,lan_ipaddr,lan_netmsk,wan_route_mode);",
     'logmessage(LOGNAME,"manualLANgateway/resolversetupfailed'),
    ("operation_status=add_static_lan_routes(lan_ifname);",
     'logmessage(LOGNAME,"LANstaticrouteinstallationfailed'),
):
    call_at = lan_start_tight.index(operation)
    record_at = lan_start_tight.index(
        "rc_service_start_record_first_failure(&start_status,&start_errno,operation_status,errno);",
        call_at,
    )
    log_at = lan_start_tight.index(diagnostic, call_at)
    assert call_at < record_at < log_at

lan_start_compact = "".join(lan_start.split())
protocol_field = 'identity_fields[4].param_name="lan_proto_x";'
identity_snapshot = 'operation_status=rc_wan_nvram_copy_snapshot(identity_fields,identity_count,lan_dhcp_snapshot_begin,lan_dhcp_snapshot_get,lan_dhcp_snapshot_end,&identity_transaction);'
protocol_match = 'lan_proto_status=rc_wan_nvram_match_status(0,lan_proto_text,"1",&lan_proto_dhcp);'
protocol_resolve = 'lan_proto_status=lan_dhcp_ap_mode_resolve(lan_proto_status,lan_proto_dhcp,&lan_proto_dhcp);'
protocol_error = "if(lan_proto_status!=0)"
protocol_dhcp = "elseif(lan_proto_dhcp)"
manual_setup = "operation_status=lan_up_manual_with_snapshot(lan_ifname,lan_dname,lan_gateway,lan_dns1,lan_dns2,lan_ipaddr,lan_netmsk,wan_route_mode);"
assert protocol_field in lan_start_compact
assert identity_snapshot in lan_start_compact
assert protocol_match in lan_start_compact
assert protocol_resolve in lan_start_compact
assert 'lan_nvram_get_match_status("lan_proto_x"' not in lan_start_compact
assert 'nvram_match("lan_proto_x","1")' not in lan_start_compact
assert protocol_error in lan_start_compact
assert protocol_dhcp in lan_start_compact
assert manual_setup in lan_start_compact
assert lan_start_compact.index(protocol_field) < lan_start_compact.index(identity_snapshot)
assert lan_start_compact.index(identity_snapshot) < lan_start_compact.index(protocol_match)
assert lan_start_compact.index(protocol_match) < lan_start_compact.index(protocol_resolve)
assert lan_start_compact.index(protocol_resolve) < lan_start_compact.index(protocol_error)
assert lan_start_compact.index(protocol_error) < lan_start_compact.index(protocol_dhcp)
assert lan_start_compact.index(protocol_dhcp) < lan_start_compact.index(manual_setup)
protocol_failure = lan_start_compact[
    lan_start_compact.index(protocol_error):lan_start_compact.index(protocol_dhcp)
]
protocol_resolve_at = lan_start_compact.index(protocol_resolve)
protocol_record_at = lan_start_compact.index(
    "rc_service_start_record_first_failure(&start_status,&start_errno,lan_proto_status,errno);",
    protocol_resolve_at,
)
protocol_error_at = lan_start_compact.index(protocol_error)
assert protocol_resolve_at < protocol_record_at < protocol_error_at
assert "cannotverifyAPLANprotocolmode" in protocol_failure
assert "test_ap_lan_protocol_mode_read_failure_fails_closed" in callback_test
assert "lan_dhcp_ap_mode_resolve" in callback_policy
auto_resolver = c_function_body(lan, "lan_publish_resolver_auto(char *lan_gateway, char *lan_dname, char *lan_dns)")
auto_compact = " ".join(auto_resolver.split())
auto_snapshot = auto_compact.index("status = rc_wan_nvram_copy_snapshot(")
auto_snapshot_failure = auto_compact.index("if (status != 0)", auto_snapshot)
auto_parse = auto_compact.index("status = rc_wan_nvram_parse_int_value(dns_mode_text, &dns_mode);")
auto_parse_failure = auto_compact.index("if (status != 0)", auto_parse)
auto_range_guard = auto_compact.index("if (!dhcp_lease_binary_selector_is_valid(dns_mode))", auto_parse_failure)
auto_range_return = auto_compact.index("return EINVAL;", auto_range_guard)
auto_lock = auto_compact.index('lock = file_lock("resolv")')
auto_static_dns = auto_compact.index("if (dns_mode == 0)")
auto_publish = auto_compact.index("dnsmasq_file_publish_with_rollback(")
assert auto_snapshot < auto_snapshot_failure < auto_parse < auto_parse_failure < auto_range_guard < auto_range_return < auto_lock
assert auto_lock < auto_static_dns < auto_publish
assert 'char resolv_backup[] = "/etc/resolv.conf.rollback.XXXXXX";' in auto_resolver
assert "recovery_status" in auto_resolver
assert "invalid LAN DHCP resolver mode" in auto_resolver
for index, key, destination in (
    (0, "lan_dns_x", "dns_mode_text"),
    (1, "lan_dns1", "dns1_ip"),
    (2, "lan_dns2", "dns2_ip"),
):
    assert f'resolver_fields[{index}].param_name = "{key}";' in auto_resolver
    assert f'resolver_fields[{index}].destination = {destination};' in auto_resolver
assert "lan_dhcp_snapshot_begin" in auto_resolver
assert "lan_dhcp_snapshot_get" in auto_resolver
assert "lan_dhcp_snapshot_end" in auto_resolver
assert 'nvram_get_int("lan_dns_x")' not in auto_resolver
assert 'nvram_safe_get("lan_dns1")' not in auto_resolver
assert 'nvram_safe_get("lan_dns2")' not in auto_resolver
assert "test_checked_integer_parser_rejects_malformed_and_overflow" in nvram_snapshot_test
manual_wrapper = c_function_body(lan, "lan_up_manual(char *lan_ifname, char *lan_dname)")
manual_start = c_function_body(
    lan, "lan_up_manual_with_snapshot(char *lan_ifname, char *lan_dname,"
)
manual_wrapper_compact = "".join(manual_wrapper.split())
manual_start_compact = "".join(manual_start.split())
manual_snapshot = manual_wrapper.index("snapshot_status = rc_wan_nvram_copy_snapshot(")
manual_snapshot_failure = manual_wrapper.index("if (snapshot_status != 0)", manual_snapshot)
manual_delegation = manual_wrapper.index("return lan_up_manual_with_snapshot(")
manual_lock = manual_start.index('lock = file_lock("resolv");')
manual_route = manual_start.index("route_add(lan_ifname, 0,")
assert manual_snapshot < manual_snapshot_failure < manual_delegation
assert manual_lock < manual_route
for index, key, destination in (
    (0, "lan_gateway", "gateway_ip"),
    (1, "lan_dns1", "dns1_ip"),
    (2, "lan_dns2", "dns2_ip"),
):
    assert f'resolver_fields[{index}].param_name = "{key}";' in manual_wrapper
    assert f'resolver_fields[{index}].destination = {destination};' in manual_wrapper
assert "lan_dhcp_snapshot_begin" in manual_wrapper
assert "lan_dhcp_snapshot_get" in manual_wrapper
assert "lan_dhcp_snapshot_end" in manual_wrapper
assert "rc_wan_nvram_copy_snapshot" not in manual_start
assert "resolver_ipv4_nameserver_is_usable(dns1_ip)" in manual_start
assert 'nvram_safe_get("lan_dns1")' not in manual_start
assert 'nvram_safe_get("lan_dns2")' not in manual_start
assert "dhcp_lease_static_resolver_uses_gateway(" in manual_start
assert "metadata_status = update_lan_status_with_startup_identity(" in manual_start
assert "startup_address, startup_netmask, startup_route_mode" in manual_start
assert "rc_first_service_start_status(status, metadata_status)" in manual_start
assert manual_setup in lan_start_compact

led_snapshot = c_function_body(lan, "lan_ether_led_nvram_snapshot(")
# Remove whitespace entirely: compact() intentionally keeps token-separating
# spaces, while these C call-site checks compare punctuation-sensitive forms.
led_snapshot_compact = "".join(led_snapshot.split())
led_update = c_function_body(lan, "update_ether_leds(void)")
led_update_compact = "".join(led_update.split())
led_snapshot_begin = led_snapshot_compact.index("lan_dhcp_snapshot_begin(&transaction)")
led0_read = led_snapshot_compact.index('lan_nvram_snapshot_int_status(&transaction,"ether_led0",led0)')
led1_read = led_snapshot_compact.index('lan_nvram_snapshot_int_status(&transaction,"ether_led1",led1)')
led_enable_read = led_snapshot_compact.index('lan_nvram_snapshot_int_status(&transaction,"led_ether_t",led_enabled)')
led_snapshot_end = led_snapshot_compact.index("lan_dhcp_snapshot_end(&transaction)")
assert led_snapshot_begin < led0_read < led1_read < led_enable_read < led_snapshot_end
assert led_snapshot_compact.index("if(status==0)", led0_read) < led1_read
assert led_snapshot_compact.index("if(status==0)", led1_read) < led_enable_read
assert "if(!led0||!led_enabled)" in led_snapshot_compact
assert "if(!led1)" in led_snapshot_compact
assert "gotofailed;" in led_snapshot_compact
assert "returnstatus;" in led_snapshot_compact
assert "lan_ether_led_nvram_snapshot(&led0,&led1,&led_enabled)" in led_update_compact
assert "lan_ether_led_nvram_snapshot(&led0,NULL,&led_enabled)" in led_update_compact
assert "lan_nvram_get_int_status(" not in led_update_compact
assert 'nvram_get_int("ether_led0")' not in led_update
assert 'nvram_get_int("ether_led1")' not in led_update
assert 'nvram_get_int("led_ether_t")' not in led_update
assert "cannot read Ethernet LED configuration; preserving hardware state" in led_update
led_snapshot_call = led_update_compact.index("lan_ether_led_nvram_snapshot(")
led_snapshot_failure = led_update_compact.index("if(status!=0)", led_snapshot_call)
first_led_apply = led_update_compact.index("phy_led_mode_")
assert led_snapshot_call < led_snapshot_failure < first_led_apply
bridge_init = c_function_body(lan, "init_bridge(int is_ap_mode, int *switch_wan_status)")
bridge_init_compact = compact(bridge_init)
wireless_marker = 'RC_BRIDGE_CAPTURE_STATUS(operation_status, nvram_set_int_temp("reload_svc_wl", 0));'
router_marker = 'RC_BRIDGE_CAPTURE_STATUS(operation_status, nvram_set_int_temp("reload_svc_rt", 0));'
wireless_record = 'rc_bridge_init_record(&bridge_status, "clear wireless service reload marker", operation_status);'
router_record = 'rc_bridge_init_record(&bridge_status, "clear router service reload marker", operation_status);'
assert wireless_marker in bridge_init_compact and router_marker in bridge_init_compact
assert "operation_status = nvram_set_int_temp(" not in bridge_init
assert wireless_record in bridge_init_compact and router_record in bridge_init_compact
assert bridge_init_compact.index(wireless_marker) < bridge_init_compact.index(wireless_record)
assert bridge_init_compact.index(router_marker) < bridge_init_compact.index(router_record)
assert "return rc_bridge_init_result(&bridge_status);" in bridge_init
assert "test_reload_marker_write_failures_are_reported_and_aggregated" in bridge_test
assert "test_reload_marker_write_failures_are_reported_and_aggregated" in bridge_policy + bridge_test

router_changed = c_function_body(
    policy, "dhcp_lease_router_is_changed("
)
assert "if (!next_gateway || next_gateway_size == 0)" in router_changed
assert router_changed.index("if (!next_gateway || next_gateway_size == 0)") < router_changed.index(
    "dhcp_lease_ipv4_list_first("
)
parse_failure = router_changed.split("dhcp_lease_ipv4_list_first(", 1)[1].split(
    "return strcmp(", 1
)[0]
assert "return 1;" in parse_failure
assert "next_gateway[0] = '\\0';" in parse_failure
assert parse_failure.index("next_gateway[0] = '\\0';") < parse_failure.index("return 1;")
assert 'dhcp_lease_router_is_changed("", "invalid",' in test
assert "Invalid output storage must not be dereferenced or written." in test
assert "no_capacity, 0" in test
assert "NULL, sizeof(first)" in test

# LAN resolver, gateway and conntrack inputs must not inherit the legacy
# inet_aton() shorthand/octal/hex acceptance from shared is_valid_ipv4().
manual_resolver = c_function_body(
    lan, "lan_up_manual_with_snapshot(char *lan_ifname, char *lan_dname,"
)
auto_resolver = c_function_body(
    lan, "lan_publish_resolver_auto(char *lan_gateway, char *lan_dname, char *lan_dns)"
)
has_lan_gateway = c_function_body(lan, "has_lan_gw4(void)")
for function, tokens in (
    (manual_resolver, (
        "resolver_ipv4_nameserver_is_usable(dns1_ip)",
        "resolver_ipv4_nameserver_is_usable(dns2_ip)",
    )),
    (auto_resolver, (
        "resolver_ipv4_nameserver_is_usable(dns1_ip)",
        "resolver_ipv4_nameserver_is_usable(dns2_ip)",
        "resolver_ipv4_nameserver_is_usable(word)",
    )),
    (cleanup, (
        "dhcp_lease_ipv4_gateway_is_valid(snapshot.static_gateway)",
        "resolver_ipv4_nameserver_is_usable(snapshot.static_dns1)",
        "resolver_ipv4_nameserver_is_usable(snapshot.static_dns2)",
    )),
):
    for token in tokens:
        assert token in function, "strict LAN IPv4 validation missing: " + token
assert 'dhcp_lease_ipv4_gateway_is_valid(nvram_safe_get("lan_gateway_t"))' in has_lan_gateway
assert "wan_ipv4_literal_is_usable_unicast(lan_ip)" in lan
# Retain the permissive legacy parse only on delete/cleanup paths, so routes
# created by an earlier firmware version can still be removed during upgrade.
# Renew cleanup must use the route backend's inet_aton semantics for a prior
# gateway, while the candidate gateway remains subject to canonical validation.
assert "is_valid_ipv4(ap_gateway)" in lan
legacy_bound_gateway_cleanup = compact(c_function_body(
    policy, "static inline int\ndhcp_lease_legacy_gateway_is_valid_for_cleanup("
))
assert "inet_aton(gateway, &address) != 0" in legacy_bound_gateway_cleanup
assert "address.s_addr != INADDR_ANY" in legacy_bound_gateway_cleanup
assert "dhcp_lease_legacy_gateway_is_valid_for_cleanup(old_gateway)" in bound_apply
assert "dhcp_lease_ipv4_gateway_is_valid(new_gateway)" in bound_apply
assert "test_dhcp_legacy_gateway_cleanup_preserves_compatibility" in test
assert "test_dhcp_legacy_gateway_cleanup_preserves_compatibility();" in test
assert "test_dhcp_bound_apply_cleans_legacy_gateway_alias" in test
assert "test_dhcp_bound_apply_cleans_legacy_gateway_alias();" in test
legacy_gateway_delete = c_function_body(
    callback_policy, "lan_dhcp_deconfig_legacy_gateway_delete_required("
)
assert 'strcmp(gateway, "0.0.0.0") != 0' in legacy_gateway_delete
assert "if (!legacy_ipv4_valid || !gateway || !gateway[0])" in legacy_gateway_delete
assert (
    "lan_dhcp_deconfig_legacy_gateway_delete_required( snapshot.lease_gateway, "
    "is_valid_ipv4(snapshot.lease_gateway))"
) in compact(cleanup)
deconfig_retry_state = c_function_body(
    callback_policy, "lan_dhcp_deconfig_metadata_is_static("
)
assert "lease_duration && !lease_duration[0]" in deconfig_retry_state
assert "lease_dns && !lease_dns[0]" in deconfig_retry_state
assert "lease_wins && !lease_wins[0]" in deconfig_retry_state
assert "legacy_routes && !legacy_routes[0]" in deconfig_retry_state
assert "rfc_routes && !rfc_routes[0]" in deconfig_retry_state
assert "ms_routes && !ms_routes[0]" in deconfig_retry_state
assert "test_deconfig_retry_recognizes_committed_static_metadata" in callback_test
assert "test_deconfig_retry_recognizes_committed_static_metadata();" in callback_test
deconfig_retry = c_function_body(lan, "lan_down_auto(char *lan_ifname)")
retry_guard = deconfig_retry.index("lease_metadata_already_static = lan_dhcp_deconfig_metadata_is_static(")
gateway_delete = deconfig_retry.index("if (!lease_metadata_already_static &&")
assert retry_guard < gateway_delete
assert "test_deconfig_legacy_gateway_cleanup_skips_manifest_direct_default" in callback_test

print("LAN DHCP and IPTV deconfig transactional retry contract: PASS")
