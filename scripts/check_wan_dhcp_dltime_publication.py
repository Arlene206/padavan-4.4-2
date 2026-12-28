#!/usr/bin/env python3
"""Ensure WAN DHCP timestamps are committed only after lease acceptance."""

from pathlib import Path

source = (Path("trunk/user/rc/src") / "net_wan.c").read_text()
test_source = (Path("trunk/user/rc/src/tests") / "dhcp_lease_policy.c").read_text()
route_source = (Path("trunk/user/rc/src") / "dhcp_wan_route_transition_policy.h").read_text()
route_test = (Path("trunk/user/rc/src/tests") / "dhcp_wan_route_transition_policy.c").read_text()


def function_body(text, signature):
    search_from = 0
    while True:
        start = text.index(signature, search_from)
        brace = text.index("{", start)
        terminator = text.find(";", start)
        if terminator >= 0 and terminator < brace:
            search_from = start + len(signature)
            continue
        break

    depth = 0
    for pos in range(brace, len(text)):
        if text[pos] == "{":
            depth += 1
        elif text[pos] == "}":
            depth -= 1
            if depth == 0:
                return text[brace + 1:pos]
    raise AssertionError("unterminated function: " + signature)


bound = function_body(
    source, "udhcpc_bound(char *wan_ifname, int is_renew_mode)"
)
iptv_bound = function_body(
    source, "udhcpc_viptv_bound(char *man_ifname, int is_renew_mode)"
)
renew = function_body(source, "udhcpc_renew(char *wan_ifname)")
iptv_renew = function_body(source, "udhcpc_viptv_renew(char *man_ifname)")

assert "WAN_DHCP_BOUND_DLTIME" in source
assert '"gateway", "dltime"' in source
assert 'set_wan_unit_value(unit, "dltime", tmp)' not in bound
assert "if (is_man && i == WAN_DHCP_BOUND_DLTIME)" in bound

previous_snapshot = bound.index("rc_wan_nvram_copy_snapshot(")
interface_apply = bound.index("dhcp_wan_interface_apply(")
assert previous_snapshot < interface_apply
assert "struct rc_wan_nvram_snapshot_field previous_snapshot_fields[WAN_DHCP_BOUND_SNAPSHOT_COUNT];" in bound
assert "wan_nvram_transaction_begin_callback" in bound[previous_snapshot:]
assert "wan_nvram_transaction_get_callback" in bound[previous_snapshot:]
assert "wan_nvram_transaction_end_callback" in bound[previous_snapshot:]
assert "cannot snapshot previous DHCP NVRAM tuple" in bound
assert "nvram_safe_get(bound_names[i])" not in bound

# Classless options 121 and 249 supersede legacy option 33. Preflight them
# first so malformed ignored legacy data cannot reject a valid classless lease.
route_options_rfc_preflight = bound.index('value = getenv("staticroutes")')
route_options_rfc_reject = bound.index(
    "rejected invalid DHCP classless routes option", route_options_rfc_preflight
)
route_options_ms_preflight = bound.index(
    'value = getenv("msstaticroutes")', route_options_rfc_reject
)
route_options_ms_reject = bound.index(
    "rejected invalid DHCP Microsoft routes option", route_options_ms_preflight
)
route_options_preflight = bound.index('value = getenv("routes")', route_options_ms_reject)
route_options_effective = bound.index(
    "lease_routes = dhcp_lease_effective_legacy_route_list(", route_options_preflight
)
route_options_reject = bound.index(
    "rejected invalid DHCP routes option", route_options_effective
)
gateway_select = bound.index("route_result = dhcp_lease_gateway_option_select(")
gateway_reject = bound.index("return route_result;", gateway_select)
previous_snapshot_pos = bound.index("rc_wan_nvram_copy_snapshot(")
interface_apply_pos = bound.index("dhcp_wan_interface_apply(")
route_cleanup_pos = bound.index("dhcp_wan_route_transition_apply(")
assert route_options_rfc_preflight < route_options_rfc_reject
assert route_options_rfc_reject < route_options_ms_preflight < route_options_ms_reject
assert route_options_ms_reject < route_options_preflight < route_options_effective < route_options_reject < gateway_select
assert "has_routes_rfc || has_routes_ms" in bound
assert "if (!has_routes_rfc && !has_routes_ms &&" in bound
assert "dhcp_lease_legacy_route_list_is_valid(lease_routes, 128U, 1)" in bound
assert "lease_routes_ms = dhcp_lease_effective_ms_route_list(has_routes_rfc, value);" in bound
assert "has_routes_ms = !has_routes_rfc && value != NULL;" in bound
assert "dhcp_lease_classless_route_list_is_valid(lease_routes_ms, 128U, 1)" in bound
assert gateway_select < gateway_reject < previous_snapshot_pos
assert previous_snapshot_pos < interface_apply_pos < route_cleanup_pos
assert "route_result = dhcp_lease_router_option_parse(" not in bound
assert "dhcp_lease_gateway_option_select" in (
    Path("trunk/user/rc/src/dhcp_lease_policy.h").read_text()
)
assert "dhcp_lease_classless_default_gateway" in (
    Path("trunk/user/rc/src/dhcp_lease_policy.h").read_text()
)
assert "dhcp_lease_effective_ms_route_list" in (
    Path("trunk/user/rc/src/dhcp_lease_policy.h").read_text()
)
assert "dhcp_lease_effective_legacy_route_list" in (
    Path("trunk/user/rc/src/dhcp_lease_policy.h").read_text()
)
assert "malformed ignored option 33" in test_source
assert "Option 121 overrides option 33, including malformed legacy input." in test_source
assert "malformed option 33 ignored by option 249" in test_source
assert "RFC3442 option 121" in bound
assert "gateway_buf[0] = '\\0';" not in bound[gateway_select:previous_snapshot_pos]
assert "Standard RFC3442 option 121 overrides the legacy Router option 3." in test_source
assert 'dhcp_lease_gateway_option_select(' in test_source
assert '"invalid-router"' in test_source

# DHCP route-list validation mirrors the exact token grammar consumed by
# control_dhcp_routes(); reject partial or malformed inventories before any
# add/delete operation can begin.
lease_policy = Path("trunk/user/rc/src/dhcp_lease_policy.h").read_text()
assert "dhcp_lease_route_separators_are_valid(value)" in lease_policy
assert "dhcp_lease_legacy_route_list_is_valid" in lease_policy
assert "dhcp_lease_classless_route_list_is_valid" in lease_policy
assert '"0.0.0.0/198.51.100.1"' in test_source
assert '"192.0.2.0/198.51.100.1  192.0.3.0/198.51.100.2"' in test_source
assert '"192.0.2.0/24  198.51.100.1"' in test_source
assert '"192.0.2.0/24\\t198.51.100.1"' in test_source
control_body = function_body(source, "control_dhcp_routes(")
legacy_validation = control_body.index(
    "dhcp_lease_legacy_route_list_is_valid("
)
classless_validation = control_body.index(
    "dhcp_lease_classless_route_list_is_valid("
)
route_suppression = control_body.index("if (*rt_rfc)")
route_add = control_body.index("dhcp_route_add_owned(")
route_cleanup = control_body.index("dhcp_route_cleanup_owned(owner)")
control_compact = "".join(control_body.split())
assert "(!*rt_rfc&&!*rt_ms&&!dhcp_lease_legacy_route_list_is_valid(rt,128U,1))" in control_compact
assert "(!*rt_rfc&&!dhcp_lease_classless_route_list_is_valid(rt_ms,128U,1))" in control_compact
assert 'rt = "";' in control_body and 'rt_ms = "";' in control_body
assert "else if (*rt_ms)" in control_body
assert legacy_validation < route_suppression < route_add
assert classless_validation < route_suppression < route_add
assert route_cleanup < route_add
assert "route_del(" not in control_body
assert "dhcp_route_cleanup_owned(owner)" in control_body

# IPTV follows the same classless precedence and completes preflight before
# the previous interface/route inventory can be modified.
iptv_rfc_read = iptv_bound.index('value = getenv("staticroutes");')
iptv_rfc_routes = iptv_bound.index(
    "dhcp_lease_classless_route_list_is_valid(rt_rfc, 128U, 1)", iptv_rfc_read
)
iptv_rfc_reject = iptv_bound.index(
    "rejected invalid IPTV DHCP classless route option", iptv_rfc_routes
)
iptv_ms_read = iptv_bound.index('value = getenv("msstaticroutes");', iptv_rfc_reject)
iptv_ms_routes = iptv_bound.index(
    "dhcp_lease_classless_route_list_is_valid(rt_ms, 128U, 1)", iptv_ms_read
)
iptv_ms_reject = iptv_bound.index(
    "rejected invalid IPTV DHCP Microsoft route option", iptv_ms_routes
)
iptv_routes_read = iptv_bound.index('value = getenv("routes");', iptv_ms_reject)
iptv_legacy_effective = iptv_bound.index(
    "rt = dhcp_lease_effective_legacy_route_list(", iptv_routes_read
)
iptv_legacy_routes = iptv_bound.index(
    "dhcp_lease_legacy_route_list_is_valid(rt, 128U, 1)", iptv_legacy_effective
)
iptv_legacy_reject = iptv_bound.index(
    "rejected invalid IPTV DHCP route option", iptv_legacy_routes
)
iptv_gateway_select = iptv_bound.index(
    "route_result = dhcp_lease_gateway_option_select("
)
iptv_gateway_reject = iptv_bound.index("return route_result;", iptv_gateway_select)
iptv_previous_snapshot = iptv_bound.index("rc_wan_nvram_copy_snapshot(")
iptv_interface_change = min(
    iptv_bound.index("wan_dhcp_interface_clear("),
    iptv_bound.index("dhcp_wan_interface_apply(")
)
iptv_route_teardown = iptv_bound.index("dhcp_wan_route_transition_apply(")
iptv_publish = iptv_bound.index("wan_dhcp_nvram_state_publish(")
iptv_compact = "".join(iptv_bound.split())
assert iptv_rfc_read < iptv_rfc_routes < iptv_rfc_reject
assert iptv_rfc_reject < iptv_ms_read < iptv_ms_routes < iptv_ms_reject
assert iptv_ms_reject < iptv_routes_read < iptv_legacy_effective < iptv_legacy_routes < iptv_legacy_reject < iptv_gateway_select
assert 'rt=dhcp_lease_effective_legacy_route_list(has_routes_rfc||has_routes_ms,value?value:"");' in iptv_compact
assert "rt_ms=dhcp_lease_effective_ms_route_list(" in iptv_compact
assert "has_routes_ms=!has_routes_rfc&&value!=NULL;" in iptv_compact
assert "if(!has_routes_rfc&&!has_routes_ms&&" in iptv_compact
assert iptv_gateway_select < iptv_gateway_reject < iptv_previous_snapshot
assert "route_result = dhcp_lease_router_option_parse(" not in iptv_bound
assert "dhcp_lease_gateway_option_select(" in iptv_bound
assert '"invalid-router"' in test_source
assert iptv_previous_snapshot < iptv_interface_change < iptv_route_teardown < iptv_publish
for ignored in (
    "ignoring invalid DHCP router list",
    "ignoring invalid DHCP IPTV route option",
    "ignoring invalid DHCP IPTV Microsoft route option",
    "ignoring invalid DHCP IPTV classless route option",
):
    assert ignored not in iptv_bound

bound_dltime = bound.index("bound_names[WAN_DHCP_BOUND_DLTIME]")
bound_publish = bound.index("snapshot_status = wan_dhcp_nvram_state_publish(")
assert bound.rfind("if (!is_man)", 0, bound_dltime) >= 0
assert bound_dltime < bound_publish
assert "dltime_text" in bound[bound_dltime:bound_publish]
assert "previous_text[WAN_DHCP_BOUND_DLTIME]" in bound[bound_dltime:bound_publish]

assert 'set_wan_unit_value(unit, "dltime", tmp)' not in renew
renew_dltime = renew.index("wan_dhcp_nvram_publish_values(")
renew_options = renew.index("if (renew_count != 0)")
renew_reconcile = renew.index("if (dhcp_lease_resolver_refresh_required(")
renew_dns = renew.index("if (resolver_changed)")
renew_refresh = renew.index('refresh_resolvconf_nonfatal("WAN DHCP renewal", 0);')
assert renew.rfind("if (!is_man)", 0, renew_dltime) >= 0
assert renew_options < renew_reconcile < renew_dns < renew_refresh < renew_dltime
assert "lease_snapshot_status = wan_dhcp_renew_state_snapshot(" in renew
assert "lease_publish_status = wan_dhcp_nvram_state_publish(" in renew
assert "dhcp_lease_resolver_refresh_required" in Path(
    "trunk/user/rc/src/dhcp_lease_policy.h"
).read_text()
assert "test_dhcp_lease_resolver_refresh_retries_unchanged_lease" in test_source
assert "test_dhcp_lease_resolver_refresh_retries_unchanged_lease();" in test_source
assert "test_viptv_dhcp_renew_preserves_valid_optional_lease_options" in test_source
assert "reconciling unchanged DNS/domain lease" in renew
assert "dltime_names, dltime_values, 1" in renew[renew_dltime:]
assert "if (nvram_status != 0)" in renew[renew_dltime:]
assert "return nvram_status;" in renew[renew_dltime:]
assert renew_dltime < renew.rindex("return 0;")

assert "wan0_dltime" in test_source
assert "test_dhcp_lease_fast_renew_publishes_dltime_as_one_checked_value" in test_source
assert '"ABCDEFGHIJKLlkjihgfedcba"' in test_source


# DHCP renewal decisions must consume one coherent, checked snapshot. Missing
# keys remain empty/zero defaults; read or close failures abort before a bind
# decision or lease/resolver publication.
snapshot = function_body(
    source, "wan_dhcp_renew_state_snapshot(const char *prefix, int include_lease_options"
)
for key in ('"err", lease_error', '"route_err", route_error',
            '"mtu_err", mtu_error', '"netmask", netmask',
            '"gateway", gateway', '"ipaddr", ipaddr',
            '"routes", routes', '"routes_ms", routes_ms',
            '"routes_rfc", routes_rfc', '"mtu", mtu',
            '"dns", dns', '"domain", domain', '"wins", wins', '"lease", lease'):
    assert key in snapshot, "DHCP renewal snapshot omits " + key
assert "rc_wan_nvram_copy_snapshot(" in snapshot
assert "wan_nvram_transaction_begin_callback" in snapshot
assert "wan_nvram_transaction_get_callback" in snapshot
assert "wan_nvram_transaction_end_callback" in snapshot

for signature, bound_call, include_options in (
    ("udhcpc_renew(char *wan_ifname)", "returnudhcpc_bound(", True),
    ("udhcpc_viptv_renew(char *man_ifname)", "returnudhcpc_viptv_bound(", True),
):
    renew_body = function_body(source, signature)
    compact = "".join(renew_body.split())
    snapshot_call = (
        "wan_dhcp_renew_state_snapshot(prefix,1,&previous_state);"
        if include_options else
        "wan_dhcp_renew_state_snapshot(prefix,0,&previous_state);"
    )
    assert snapshot_call in compact
    snapshot_pos = compact.index(snapshot_call)
    decision = (
        "dhcp_wan_bound_retry_decide(lease_error_read_status,"
        "route_error_read_status,mtu_error_read_status,lease_error,"
        "route_error,mtu_error,&retry_required);"
    )
    assert decision in compact
    decision_pos = compact.index(decision)
    assert snapshot_pos < decision_pos
    error_gate = compact.index("if(nvram_status!=0)", decision_pos)
    retry_gate = compact.index("if(retry_required)", error_gate)
    retry_call = compact.index(bound_call, retry_gate)
    assert snapshot_pos < decision_pos < error_gate < retry_gate < retry_call
    for forbidden in ("nvram_invmatch(", "nvram_safe_get(",
                      "get_nvram_int_checked_status("):
        assert forbidden not in renew_body, "unchecked DHCP renewal read remains: " + forbidden
    for field in ("netmask", "gateway", "ipaddr", "routes", "routes_ms",
                  "routes_rfc", "mtu"):
        assert "previous_state." + field in renew_body
    if include_options:
        for field in ("dns", "domain", "wins", "lease"):
            assert "previous_state." + field in renew_body
    assert "rc_wan_nvram_parse_int_value(" in renew_body


# Renewal compares the same effective route tuple used by BOUND. Classless
# option 121 wins, then option 249, and legacy option 33 is considered only
# when both classless options are absent.
for renew_body, bound_call in (
    (renew, "return udhcpc_bound(wan_ifname, 1);"),
    (iptv_renew, "return udhcpc_viptv_bound(man_ifname, 1);"),
):
    rfc_routes = renew_body.index('safe_getenv("staticroutes")')
    rfc_validation = renew_body.index("dhcp_lease_route_text_is_safe(lease_routes_rfc)", rfc_routes)
    rfc_compare = renew_body.index(
        "dhcp_lease_route_text_snapshot_matches(", rfc_validation
    )
    ms_routes = renew_body.index('value = safe_getenv("msstaticroutes");', rfc_compare)
    effective_ms = renew_body.index(
        "lease_routes_ms_effective = dhcp_lease_effective_ms_route_list(",
        ms_routes,
    )
    ms_validation = renew_body.index("dhcp_lease_route_text_is_safe(value)", effective_ms)
    ms_compare = renew_body.index(
        "dhcp_lease_route_text_snapshot_matches(", ms_validation
    )
    legacy_routes = renew_body.index('value = safe_getenv("routes");', ms_compare)
    legacy_effective = renew_body.index(
        "lease_routes_effective = dhcp_lease_effective_legacy_route_list(",
        legacy_routes,
    )
    legacy_validation = renew_body.index("dhcp_lease_route_text_is_safe(value)", legacy_effective)
    legacy_compare = renew_body.index(
        "dhcp_lease_route_text_snapshot_matches(", legacy_validation
    )
    gateway_select = renew_body.index(
        "nvram_status = dhcp_lease_gateway_option_select("
    )
    mtu_parse = renew_body.index("dhcp_lease_mtu_option_value(")
    assert rfc_routes < rfc_validation < rfc_compare < ms_routes
    assert ms_routes < effective_ms < ms_validation < ms_compare < legacy_routes
    assert legacy_routes < legacy_effective < legacy_validation < legacy_compare < gateway_select < mtu_parse
    assert "lease_routes_rfc != NULL || lease_routes_ms != NULL" in renew_body
    assert "lease_routes_effective" in renew_body
    assert "dhcp_lease_effective_legacy_route_list(" in renew_body
    assert "lease_routes_ms" in renew_body and "lease_routes_ms_effective" in renew_body
    assert "lease_routes_rfc" in renew_body
    assert renew_body.count("dhcp_lease_route_text_snapshot_matches(") == 3
    assert "strcmp(previous_state.routes_rfc" not in renew_body
    assert "strcmp(previous_state.routes_ms" not in renew_body
    assert "strcmp(previous_state.routes," not in renew_body
    assert "previous_state.gateway, gateway_buf" in renew_body
    assert bound_call in renew_body[gateway_select:mtu_parse]
    assert "dhcp_lease_router_is_changed(" not in renew_body
    renew_compact = "".join(renew_body.split())
    assert "if(!lease_routes_rfc&&!lease_routes_ms&&value&&!dhcp_lease_route_text_is_safe(value))" in renew_compact
    assert "previous_state.routes_ms, lease_routes_ms_effective" in renew_body
wan_renew = function_body(source, "udhcpc_renew(char *wan_ifname)")
assert "if (resolver_changed)" in wan_renew
assert wan_renew.index("if (resolver_changed)") < wan_renew.index("wan_dhcp_nvram_publish_values(")
for field in ("dns", "domain", "wins", "lease"):
    assert "renew_values[renew_count].previous_value = previous_state." + field in wan_renew

dhcp_snapshot_test = Path(
    "trunk/user/rc/src/tests/wan_nvram_status_policy.c"
).read_text()
assert "DHCP_RENEW_SNAPSHOT_TEST_COUNT 14" in dhcp_snapshot_test
assert "test_transactional_dhcp_renew_snapshot_copies_complete_state" in dhcp_snapshot_test
assert "dhcp_wan_bound_retry_decide" in route_source
assert "test_retry_decision_fails_closed_on_each_status_read_error" in route_test
assert "test_retry_decision_requires_a_complete_checked_tuple" in route_test

# Also preserve a coherent rollback tuple for IPTV DHCP and ZeroConf before
# any live interface changes.
for signature in (
    "udhcpc_viptv_bound(char *man_ifname, int is_renew_mode)",
    "zcip_bound(char *man_ifname)",
    "zcip_viptv_bound(char *man_ifname)",
):
    callback = function_body(source, signature)
    snapshot = callback.index("rc_wan_nvram_copy_snapshot(")
    interface_apply = callback.index("dhcp_wan_interface_apply(")
    assert snapshot < interface_apply
    assert "wan_nvram_transaction_begin_callback" in callback[snapshot:]
    assert "wan_nvram_transaction_get_callback" in callback[snapshot:]
    assert "wan_nvram_transaction_end_callback" in callback[snapshot:]
    assert "previous_value = nvram_safe_get(" not in callback
    assert "cannot snapshot previous" in callback

print("WAN DHCP/IPTV/ZeroConf rollback snapshots are transactionally coherent: PASS")
