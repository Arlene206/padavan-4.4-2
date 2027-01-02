#!/usr/bin/env python3
"""Verify WAN DNS-mode reads fail closed before resolver publication."""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
source = (ROOT / "trunk/user/rc/src/net_wan.c").read_text()
policy = (ROOT / "trunk/user/rc/src/wan_nvram_status_policy.h").read_text()
test = (ROOT / "trunk/user/rc/src/tests/wan_nvram_status_policy.c").read_text()
startup_snapshot_policy = (ROOT / "trunk/user/rc/src/wan_ipv4_startup_snapshot_policy.h").read_text()
startup_snapshot_test = (ROOT / "trunk/user/rc/src/tests/wan_ipv4_startup_snapshot_policy.c").read_text()
resolver_policy_header = (ROOT / "trunk/user/rc/src/wan_resolver_refresh_policy.h").read_text()
resolver_policy_test = (ROOT / "trunk/user/rc/src/tests/wan_resolver_refresh_policy.c").read_text()
route_policy = (ROOT / "trunk/user/rc/src/wan_route_flush_policy.h").read_text()
route_test = (ROOT / "trunk/user/rc/src/tests/wan_route_flush_policy.c").read_text()
viptv_static_policy = (ROOT / "trunk/user/rc/src/wan_viptv_static_policy.h").read_text()
viptv_static_test = (ROOT / "trunk/user/rc/src/tests/wan_viptv_static_policy.c").read_text()


def code_characters(text, start):
    """Yield C source characters while ignoring comments and literals."""
    index = start
    length = len(text)
    while index < length:
        if text.startswith("//", index):
            newline = text.find(chr(10), index + 2)
            index = length if newline < 0 else newline + 1
            continue
        if text.startswith("/*", index):
            close = text.find("*/", index + 2)
            index = length if close < 0 else close + 2
            continue
        character = text[index]
        if character in ('"', "'"):
            quote = character
            index += 1
            while index < length:
                if ord(text[index]) == 92:
                    index += 2
                elif text[index] == quote:
                    index += 1
                    break
                else:
                    index += 1
            continue
        yield index, character
        index += 1


def body(text, signature):
    # Find a real definition, not a forward declaration. Ignore braces and
    # semicolons occurring in comments, string literals or character literals.
    start = text.find(signature)
    opening = -1
    while start >= 0:
        after = start + len(signature)
        for position, character in code_characters(text, after):
            if character == ";":
                break
            if character == "{":
                opening = position
                break
        if opening >= 0:
            break
        start = text.find(signature, start + 1)
    if start < 0 or opening < 0:
        raise AssertionError("missing function body: " + signature)

    depth = 0
    for index, character in code_characters(text, opening):
        if character == "{":
            depth += 1
        elif character == "}":
            depth -= 1
            if depth == 0:
                return text[opening + 1:index]
    raise AssertionError("unterminated function: " + signature)


# Regression-test the brace scanner with braces inside comments/literals and
# with a forward declaration before the implementation.
_parser_probe_source = r'''
int probe(void);
int probe(void) {
    const char *close_brace = "}";
    char open_brace = '{';
    /* ignored: } { */
    if (open_brace == '{') { return close_brace[0] == '}' ? 1 : 0; }
    return 0;
}
'''
_parser_probe = body(_parser_probe_source, "probe(void)")
_parser_escape_probe_source = r'''
int escaped_probe(void) {
    const char *escaped = "quote: \" }";
    // ignored } { on this line
    return escaped[0] == 'q' ? 1 : 0;
}
'''
if "return escaped[0]" not in body(_parser_escape_probe_source, "escaped_probe(void)"):
    raise AssertionError("C string escape/comment parser regression")

if "if (open_brace == '{')" not in _parser_probe or "return 0;" not in _parser_probe:
    raise AssertionError("C-aware function body parser regression")


def function_body_at_column_zero_terminator(text, signature):
    """Extract a function despite mutually exclusive preprocessor brace branches."""
    start = text.find(signature)
    opening = -1
    while start >= 0:
        after = start + len(signature)
        for position, character in code_characters(text, after):
            if character == ";":
                break
            if character == "{":
                opening = position
                break
        if opening >= 0:
            break
        start = text.find(signature, start + 1)
    if start < 0 or opening < 0:
        raise AssertionError("missing function body: " + signature)

    for index, character in code_characters(text, opening):
        if character != "}":
            continue
        line_start = text.rfind(chr(10), 0, index) + 1
        if line_start == index:
            return text[opening + 1:index]
    raise AssertionError("unterminated function: " + signature)


_parser_conditional_source = r'''
int conditional_probe(int value) {
#if defined(LEFT_BRANCH)
    if (value) {
#else
    if (!value) {
#endif
        value++;
    }
    return value;
}
'''
_parser_conditional_body = function_body_at_column_zero_terminator(
    _parser_conditional_source, "conditional_probe(int value)"
)
_require_markers = ("if (value)", "if (!value)", "return value;")
if not all(marker in _parser_conditional_body for marker in _require_markers):
    raise AssertionError("C preprocessor alternate-brace function extraction regression")


def require(condition, message):
    if not condition:
        raise AssertionError(message)


require(source.count("get_wan_unit_value_int(") == 1,
        "internal WAN decisions must not use the error-collapsing integer getter")

checked_int = body(
    source,
    "get_wan_unit_value_int_status(int unit, const char *param_name, int *value)",
)
require("nvram_get_checked(wanN_param, &stored_value)" in checked_int,
        "WAN integer getter must use the checked NVRAM API")
require("rc_wan_nvram_read_int_status(api_result, saved_errno" in checked_int,
        "WAN integer getter must preserve missing/error states")

parse_int = body(policy, "rc_wan_nvram_parse_int_value(const char *text, int *value)")
for token in ("strtol(text, &end, 10)", "errno == ERANGE", "parsed < INT_MIN",
              "parsed > INT_MAX", "if (*end)"):
    require(token in parse_int, "strict integer parser missing " + token)

read_int = body(policy, "rc_wan_nvram_read_int_status(int api_result, int saved_errno")
for token in ("rc_wan_nvram_read_status(api_result, saved_errno)",
              "if (api_result == 0)", "if (!text)",
              "rc_wan_nvram_parse_int_value(text, value)"):
    require(token in read_int, "checked read policy missing " + token)

dns_status = body(source, "get_wan_dns_static_status(int *is_static)")
dns_snapshot_policy = (ROOT / "trunk/user/rc/src/wan_dns_static_snapshot_policy.h").read_text()
dns_status_compact = "".join(dns_status.split())
require("wan_dns_static_snapshot_read_with(" in dns_status and
        "wan_nvram_transaction_begin_callback" in dns_status and
        "wan_nvram_transaction_get_callback" in dns_status and
        "wan_nvram_transaction_end_callback" in dns_status and
        "if (status != 0)" in dns_status and
        "errno = status;" in dns_status and
        "return status;" in dns_status and
        "get_usb_modem_wan_status(" not in dns_status and
        "get_wan_unit_proto_checked_status(" not in dns_status and
        'nvram_get_checked("modem_dnsa"' not in dns_status,
        "WAN DNS mode must delegate modem/protocol/DNS selection to one checked transaction snapshot")
require("wan_dns_static_snapshot_read_with(" in dns_snapshot_policy and
        "begin_transaction(context)" in dns_snapshot_policy and
        "end_transaction(context)" in dns_snapshot_policy and
        "usb_modem_wan_parse_devnum_status(" in dns_snapshot_policy and
        "wan_ipv4_startup_protocol_parse(" in dns_snapshot_policy,
        "WAN DNS mode transaction policy must remain checked and injectable for deterministic tests")
legacy_dns = body(source, "get_wan_dns_static(void)")
require("get_wan_dns_static_status(&is_static)" in legacy_dns and
        "if (status != 0)" in legacy_dns,
        "legacy DNS selector must retain a compatibility fallback on read errors")

stop_wan = "".join(body(source, "stop_wan_locked(void)").split())
stop_snapshot_read = (
    "modem_status=rc_wan_nvram_wan_teardown_snapshot_read_with("
    "unit,&teardown_snapshot,wan_nvram_transaction_begin_callback,"
    "wan_nvram_transaction_get_callback,wan_nvram_transaction_end_callback,"
    "&teardown_transaction)"
)
stop_proto_parse = (
    "proto_status=wan_ipv4_startup_protocol_parse(teardown_snapshot.proto,"
    "IPV4_WAN_PROTO_PPPOE,IPV4_WAN_PROTO_PPTP,IPV4_WAN_PROTO_L2TP,"
    "IPV4_WAN_PROTO_IPOE_DHCP,IPV4_WAN_PROTO_IPOE_STATIC,&wan_proto)"
)
stop_protocol_aggregate = "stop_status=wan_teardown_first_error_status(stop_status,proto_status,ifdown_status,callback_cleanup_status)"
stop_callback_cleanup = (
    "callback_cleanup_status=remove_cb_links("
    "wan_teardown_wpacli_callback_remove_allowed(ifdown_status,eapol_stop_status))"
)
require(stop_snapshot_read in stop_wan and
        stop_proto_parse in stop_wan and
        stop_wan.index(stop_snapshot_read) < stop_wan.index(stop_proto_parse) <
        stop_wan.index("notify_pause_detect_internet()") and
        "get_wan_unit_proto_checked_status(" not in stop_wan and
        "if(proto_status!=0)" in stop_wan and
        stop_protocol_aggregate in stop_wan and
        stop_callback_cleanup in stop_wan and
        stop_wan.index(stop_callback_cleanup) < stop_wan.index(stop_protocol_aggregate) and
        "if((proto_status!=0||wan_proto==IPV4_WAN_PROTO_IPOE_STATIC)&&manual_ifname_is_current_wan)" in stop_wan,
        "WAN stop must retain protocol errors from its transactional snapshot and use conservative WAN-down cleanup")

wan_down = "".join(body(source, "wan_down_internal(char *wan_ifname, int unit, int is_static,").split())
down_identity_call = "identity_status=wan_modem_identity_snapshot_status(wan_ifname,unit,USB_MODEM_WAN_IDENTITY_RUNTIME,&modem_unit_id,&wan_proto,&is_manual);"
require(down_identity_call in wan_down and
        "proto_status=identity_status;" in wan_down and
        "modem_status=identity_status;" in wan_down and
        "status=route_status_accumulate(status,identity_status)" in wan_down and
        "get_wan_unit_proto_checked_status(unit,&wan_proto)" not in wan_down and
        "is_ifunit_modem_status(wan_ifname,unit,&modem_unit_id)" not in wan_down and
        "(!modem_unit_id&&(proto_status!=0||wan_proto==IPV4_WAN_PROTO_IPOE_DHCP))" in wan_down and
        "if(modem_status!=0||(!modem_unit_id&&(proto_status!=0||wan_proto==IPV4_WAN_PROTO_IPOE_STATIC||wan_proto==IPV4_WAN_PROTO_IPOE_DHCP)))" in wan_down and
        "wan_dns_read_status=route_status_accumulate(proto_status,modem_status)" in wan_down and
        "wan_dns_read_status==0&&!force_clear_wan_dns" in wan_down and
        "if(modem_status==0&&!modem_unit_id&&proto_status==0&&wan_proto==IPV4_WAN_PROTO_IPOE_STATIC)" in wan_down,
        "WAN down must clean lease/auth state conservatively but preserve DNS/IP on unknown protocol")
require("del_dhcp_routes_by_prefix(prefix,wan_ifname,0)" in wan_down and
        wan_down.index(down_identity_call) < wan_down.index("del_dhcp_routes_by_prefix(prefix,wan_ifname,0)") <
        wan_down.index("del_static_wan_routes(wan_ifname)") and
        wan_down.index("del_static_wan_routes(wan_ifname)") < wan_down.index("refresh_resolvconf_nonfatal") <
        wan_down.index("flush_conntrack_table(wan_addr)"),
        "WAN down route, resolver and conntrack cleanup must remain after snapshot errors")

# Resolver refresh failures must be returned to WAN/MAN callers without undoing
# already-established links. Match the C source without stripping spaces inside
# string literals such as "WAN startup" or "MAN down".
wan_start = function_body_at_column_zero_terminator(
    source, "start_wan_internal(int *remote_service_status_out)"
)
start_refresh = re.search(
    r'resolver_refresh_status\s*=\s*refresh_resolvconf_nonfatal\(\s*"WAN startup"\s*,\s*1\s*\)\s*;',
    wan_start,
)
start_merge = re.search(
    r'wan_start_status\s*=\s*rc_first_service_start_status\(\s*wan_start_status\s*,\s*resolver_refresh_status\s*\)\s*;',
    wan_start,
)
start_remote_status = re.search(
    r'if\s*\(\s*remote_service_status_out\s*\)\s*'
    r'\*remote_service_status_out\s*=\s*remote_service_status_ready\s*\?\s*'
    r'remote_service_status\s*:\s*route_status_wan_remote_service_status\s*'
    r'\(\s*wan_start_status\s*,\s*wan_interface_configured\s*\)\s*;',
    wan_start,
)
start_return = wan_start.find("return wan_start_status;")
require(start_refresh is not None and start_merge is not None and
        start_remote_status is not None and start_return >= 0 and
        start_refresh.start() < start_merge.start() <
        start_remote_status.start() < start_return,
        "WAN startup must report resolver failures while retaining its checked remote-service readiness gate")

aggregate_pattern = (
    r'status\s*=\s*route_status_accumulate\(\s*status\s*,\s*route_status\s*\)\s*;'
)
for signature, reason in (
    ("wan_up_internal_with_route_status(char *wan_ifname, int unit,", "WAN up"),
    ("man_up_internal_with_route_status(char *man_ifname, int unit, int is_static,", "MAN up"),
):
    event = body(source, signature)
    lease_route_snapshot = re.search(
        r'if\s*\(\s*dhcp_route_status\s*\)\s*'
        r'\*dhcp_route_status\s*=\s*status\s*;', event
    )
    refresh = re.search(
        r'route_status\s*=\s*refresh_resolvconf_nonfatal\(\s*"'
        + re.escape(reason) + r'"\s*,\s*0\s*\)\s*;', event
    )
    aggregate_after_refresh = (
        re.search(aggregate_pattern, event[refresh.end():])
        if refresh is not None else None
    )
    aggregate_position = (
        refresh.end() + aggregate_after_refresh.start()
        if refresh is not None and aggregate_after_refresh is not None else -1
    )
    result_return = event.find("return status;")
    require(lease_route_snapshot is not None and refresh is not None and
            aggregate_after_refresh is not None and result_return >= 0 and
            lease_route_snapshot.start() < refresh.start() <
            aggregate_position < result_return,
            reason + " must report resolver failure after preserving route-only DHCP lease acceptance")

for signature, reason, cleanup_pattern in (
    ("wan_down_internal(char *wan_ifname, int unit, int is_static,", "WAN down",
     r'ifconfig\s*\(\s*wan_ifname\s*,\s*IFUP\s*,\s*"0\.0\.0\.0"\s*,\s*NULL\s*\)'),
    ("man_down_internal(char *man_ifname, int unit, int clear_dhcp_address)", "MAN down",
     r'queue_wan_firewall_restart\s*\(\s*"MAN down"\s*\)'),
):
    event = body(source, signature)
    refresh = re.search(
        r'route_status\s*=\s*refresh_resolvconf_nonfatal\(\s*"'
        + re.escape(reason) + r'"\s*,\s*0\s*\)\s*;', event
    )
    aggregate_after_refresh = (
        re.search(aggregate_pattern, event[refresh.end():])
        if refresh is not None else None
    )
    aggregate_position = (
        refresh.end() + aggregate_after_refresh.start()
        if refresh is not None and aggregate_after_refresh is not None else -1
    )
    later_cleanup = re.search(cleanup_pattern, event)
    result_return = event.find("return status;")
    require(refresh is not None and aggregate_after_refresh is not None and
            later_cleanup is not None and result_return >= 0 and
            refresh.start() < aggregate_position < later_cleanup.start() <
            result_return,
            reason + " must report resolver failure and continue independent teardown work")



resolver = body(source, "update_resolvconf(int is_first_run, int do_not_notify)")
resolver_compact = "".join(resolver.split())
resolver_identity = "modem_identity_status=get_usb_modem_wan_status(0,&is_modem_wan)"
require(resolver_identity in resolver_compact and
        "if(modem_identity_status!=0)" in resolver_compact and
        "resolv_changed=1;" in resolver_compact,
        "resolver publication must force DNSMasq refresh when modem identity is unknown")
for token in ("get_wan_dns_static_status(&dns_static)", "file_unlock(lock)",
              "errno = dns_static_status", "return dns_static_status"):
    require(token in resolver, "resolver error path missing " + token)
require(resolver.index("return dns_static_status") <
        resolver.index("dnsmasq_file_open(resolv_temp)"),
        "resolver staging must not start before DNS mode is confirmed")

for case in ("test_checked_integer_read_preserves_missing_default",
             "test_checked_integer_read_accepts_complete_decimal_values",
             "test_checked_integer_read_rejects_malformed_and_overflow_values",
             "test_checked_integer_read_propagates_backend_errors"):
    require(case in test, "WAN integer regression missing " + case)


# VPN DNS policy and its server list must be read together; backend errors must not fall back to WAN DNS.
resolver_vpn_snapshot = resolver.index("rc_wan_nvram_copy_int_text_snapshot(")
resolver_vpn_abort = resolver.index("if (vpnc_snapshot_status != 0)")
resolver_vpn_stage = resolver.index("dnsmasq_file_open(resolv_temp)")
require(resolver_vpn_snapshot < resolver_vpn_abort < resolver_vpn_stage and
        '"vpnc_pdns", "vpnc_dns_t"' in resolver and
        "wan_nvram_transaction_begin_callback" in resolver and
        "wan_nvram_transaction_get_callback" in resolver and
        "wan_nvram_transaction_end_callback" in resolver and
        "keeping the existing resolver file" in resolver,
        "VPN DNS snapshot errors must preserve the previous resolver file before staging")
require('nvram_get_int("vpnc_pdns"' not in resolver and
        'nvram_safe_get("vpnc_dns_t"' not in resolver and
        "wan_dns = vpnc_dns_snapshot;" in resolver,
        "resolver generation must not use lossy independent VPN DNS reads")
vpn_mode_parse = resolver.index(
    "vpn_dns_mode_status = rc_wan_nvram_vpn_dns_mode_status("
)
vpn_mode_abort = resolver.index(
    "if (vpn_dns_mode_status != 0)", vpn_mode_parse
)
vpn_mode_stage = resolver.index("dnsmasq_file_open(resolv_temp)")
vpn_mode_abort_body = resolver[vpn_mode_abort:vpn_mode_stage]
require(resolver_vpn_abort < vpn_mode_parse < vpn_mode_abort < vpn_mode_stage and
        "file_unlock(lock);" in vpn_mode_abort_body and
        "errno = vpn_dns_mode_status;" in vpn_mode_abort_body and
        "return vpn_dns_mode_status;" in vpn_mode_abort_body,
        "invalid VPN DNS mode must preserve the active resolver before staging")
require("rc_wan_nvram_vpn_dns_mode_status" in policy and
        "configured_mode < 0 || configured_mode > 2" in policy,
        "VPN DNS mode parser must enforce the documented 0/1/2 domain")

# Replace-current means excluding WAN DNS from both address families once
# at least one valid VPN upstream exists. An empty VPN list keeps WAN fallback.
vpn_replace_policy = body(
    resolver_policy_header,
    "wan_resolver_refresh_policy_replaces_wan_dns(int vpn_dns_mode,",
)
resolver_vpn_compact = "".join(resolver.split())
require(
    "vpn_dns_replaces_current=wan_resolver_refresh_policy_replaces_wan_dns(i_pdns,i_total_dns);" in resolver_vpn_compact
    and "if(!vpn_dns_replaces_current)" in resolver_vpn_compact,
    "resolver must share one replace-current decision across WAN DNS families",
)
require(
    "if (i_pdns != 2 || i_total_dns < 1)" not in resolver
    and "return vpn_dns_mode == 2 && valid_vpn_dns_count > 0;" in vpn_replace_policy,
    "replace-current policy must be selected only with at least one usable VPN DNS",
)
ipv4_wan_start = resolver.index("/* DNS servers for WAN/MAN */")
ipv4_wan_end = resolver.index("if (i_total_dns < 1)", ipv4_wan_start)
ipv4_wan_block = resolver[ipv4_wan_start:ipv4_wan_end]
dns6_source = resolver.index("wan_dns = wan_dns6_snapshot;")
dns6_guard = resolver.rfind("if (!vpn_dns_replaces_current)", 0, dns6_source)
dns6_end = resolver.index("#endif", dns6_source)
dns6_block = resolver[dns6_guard:dns6_end] if dns6_guard >= 0 else ""
require(
    "if (!vpn_dns_replaces_current)" in ipv4_wan_block
    and "if (!vpn_dns_replaces_current)" in dns6_block
    and dns6_block.index("if (!vpn_dns_replaces_current)") < dns6_block.index("foreach(word, wan_dns, next)"),
    "replace-current mode must suppress both WAN IPv4 and WAN IPv6 upstreams",
)
for case in (
    "wan_resolver_refresh_policy_replaces_wan_dns(0, 1)",
    "wan_resolver_refresh_policy_replaces_wan_dns(1, 1)",
    "wan_resolver_refresh_policy_replaces_wan_dns(2, 0)",
    "wan_resolver_refresh_policy_replaces_wan_dns(2, -1)",
    "wan_resolver_refresh_policy_replaces_wan_dns(2, 1)",
    "wan_resolver_refresh_policy_replaces_wan_dns(2, 2)",
):
    require(case in resolver_policy_test,
            "VPN replace-current resolver regression missing " + case)

for case in ("test_vpn_dns_policy_accepts_only_documented_modes",
             "test_vpnc_dns_policy_and_servers_share_one_transaction",
             "test_vpnc_dns_snapshot_backend_errors_clear_policy_and_servers",
             "test_vpnc_dns_missing_server_keeps_legacy_empty_fallback_signal"):
    require(case in test, "VPN DNS snapshot regression missing " + case)
# All WAN DNS resolver and MAN DNS host-route consumers must use strict
# canonical unicast literals; the legacy is_valid_ipv4() uses inet_aton().
for signature in (
    "add_man_gateway_routes(char *man_ifname, int unit, int metric, int *gateway_route_status)",
    "man_down_internal(char *man_ifname, int unit, int clear_dhcp_address)",
):
    function = body(source, signature)
    require("resolver_ipv4_nameserver_is_usable(word)" in function,
            "MAN DNS token is not checked as canonical unicast in " + signature)
    require("is_valid_ipv4(word)" not in function,
            "legacy inet_aton-compatible DNS parser remains in " + signature)
require(source.count("resolver_ipv4_nameserver_is_usable(") == 5,
        "all MAN-route and resolver nameserver consumers must use strict DNS validation")
require("resolver_ipv4_nameserver_is_usable(wan_dns)" in resolver and
        resolver.count("resolver_ipv4_nameserver_is_usable(word)") == 2,
        "VPN, static WAN and dynamic WAN resolver sources must all use strict validation")
require("is_valid_ipv4(wan_dns)" not in resolver and
        "is_valid_ipv4(word)" not in resolver,
        "legacy inet_aton-compatible DNS parser remains in resolver publication")
require("return wan_ipv4_literal_is_usable_unicast(value);" in resolver_policy_header,
        "resolver nameserver policy must reuse the strict IPv4 endpoint parser")
for case in (
    'resolver_ipv4_nameserver_is_usable("127.1")',
    'resolver_ipv4_nameserver_is_usable("0x7f000001")',
    'resolver_ipv4_nameserver_is_usable("010.0.0.1")',
    'resolver_ipv4_nameserver_is_usable("224.0.0.1")',
    'resolver_ipv4_nameserver_is_usable("10.0.0.53")',
):
    require(case in resolver_policy_test,
            "strict DNS nameserver regression missing " + case)

print("WAN DNS-mode checked-read and resolver fail-closed contract: PASS")


# PPPoE manual mode and demand are control-plane decisions: backend errors
# must abort and restore WAN state, while missing keys retain their zero default.
wan_start = " ".join(function_body_at_column_zero_terminator(source, "start_wan_internal(int *remote_service_status_out)").split())
manual_pattern = r'i_pppoe_man\s*=\s*startup_snapshot\.pppoe_manual_mode\s*;'
manual_matches = list(re.finditer(manual_pattern, wan_start))
manual_positions = [match.start() for match in manual_matches]
require(len(manual_positions) == 2,
        "both RAS and regular PPP paths must consume the transactional PPPoE manual-mode snapshot")
snapshot_read = wan_start.find(
    "wan_ipv4_startup_snapshot_read(0, &startup_snapshot)"
)
wan_loop = wan_start.find("for (unit = 0; unit < 1; unit++)")
require(snapshot_read >= 0 and wan_loop >= 0 and
        snapshot_read < wan_loop < min(manual_positions),
        "PPP manual-mode values must consume the preflight startup NVRAM transaction")
manual_policy = re.compile(
    r'if\s*\(\s*i_pppoe\s*\)\s*nvram_status\s*=\s*'
    r'rc_wan_nvram_pppoe_manual_mode_status\s*\(\s*'
    r'nvram_status\s*,\s*i_pppoe_man\s*,\s*&i_pppoe_man\s*\)\s*;'
)
manual_policy_matches = list(manual_policy.finditer(wan_start))
require(len(manual_policy_matches) == 2,
        "both PPP startup paths must retain checked PPPoE manual-mode domain validation")
for position, match in zip(manual_positions, manual_policy_matches):
    require(match.start() > position,
            "PPP manual-mode snapshot must be validated before its path continues")
    failure_start = wan_start.find(
        "if (nvram_status != 0)", match.end()
    )
    failure_end = wan_start.find("continue;", failure_start)
    require(failure_start >= 0 and failure_end >= 0,
            "PPPoE manual-mode validation failure must terminate with continue")
    failure = wan_start[failure_start:failure_end + len("continue;")]
    require("restore_wan_after_firewall_failure" in failure,
            "PPPoE manual-mode validation failure must restore WAN")

assert 'get_wan_unit_value_int(unit, "pppoe_man")' not in wan_start
assert not re.search(
    r'get_wan_unit_value_int_status\s*\(\s*unit\s*,\s*"pppoe_man"',
    wan_start,
), "PPP manual-mode must not be read outside the coherent startup snapshot"
# PPPoE manual-mode and demand values belong to the same checked startup
# generation as protocol/interface/MTU. A failed read must reject the complete
# tuple before WAN activation; demand is then published from the captured value.
idle_match = re.search(
    r'i_demand\s*=\s*startup_snapshot\.pppoe_idle_time\s*;',
    wan_start,
)
require(idle_match is not None,
        "PPPoE demand must consume the coherent startup idle-time snapshot")
idle_position = idle_match.start()
demand_match = re.search(
    r'set_wan_unit_value_int_status\s*\(\s*unit\s*,\s*"pppoe_demand",\s*i_demand\s*\)\s*;',
    wan_start[idle_position:],
)
require(demand_match is not None,
        "PPPoE demand publication must follow the startup idle-time snapshot")
require(
    "pppoe_idle_time" in startup_snapshot_policy
    and '"wan%d_pppoe_idletime"' in startup_snapshot_policy
    and "candidate.pppoe_idle_time" in startup_snapshot_policy
    and "test_pppoe_idle_time_failure_invalidates_startup_tuple" in startup_snapshot_test,
    "PPPoE idle-time must be captured and failure-tested in the startup transaction",
)
require(
    not re.search(
        r'get_wan_unit_value_int_status\s*\(\s*unit\s*,\s*"pppoe_idletime"',
        wan_start,
    )
    and 'get_wan_unit_value_int(unit, "pppoe_idletime")' not in wan_start,
    "PPPoE idle-time must not be fetched outside the startup transaction",
)
snapshot_failure_end = wan_start.find("continue;", snapshot_read)
snapshot_failure = wan_start[snapshot_read:snapshot_failure_end + len("continue;")]
require(
    snapshot_failure_end >= 0
    and "if (nvram_status != 0)" in snapshot_failure
    and "set_wan_unit_error_status(unit, 1)" in snapshot_failure,
    "failed PPPoE startup snapshot must publish WAN error and skip activation",
)
print("PPPoE manual-mode and demand NVRAM errors abort WAN activation: PASS")


# MAN MTU and its address/subnet peers must be captured in the same
# checked NVRAM transaction. A read, close or parse failure invalidates the
# complete tuple and republishes the WANX error marker before client setup.
wanx_start = " ".join(body(
    source,
    "launch_wanx(char *man_ifname, int unit, int wait_dhcpc, int use_zcip,\n\t    const struct wan_ipv4_startup_snapshot *startup_snapshot)"
).split())
wanx_start_compact = "".join(wanx_start.split())
snapshot_call = "snapshot_status = wan_static_ipv4_snapshot("
snapshot_at = wanx_start.index(snapshot_call)
snapshot_failure_at = wanx_start.index("if (snapshot_status != 0)", snapshot_at)
snapshot_log_at = wanx_start.index("cannot snapshot MAN MTU/IPv4 configuration", snapshot_failure_at)
snapshot_cause_at = wanx_start.index(
    "launch_status = route_status_accumulate(launch_status, snapshot_status);",
    snapshot_failure_at,
)
snapshot_publish_at = wanx_start.index(
    'publish_status = wan_nvram_int_temp_status("wanx_err", 1);',
    snapshot_failure_at,
)
snapshot_publish_merge_at = wanx_start.index(
    "launch_status = route_status_accumulate(launch_status, publish_status);",
    snapshot_publish_at,
)
snapshot_return_at = wanx_start.index("return launch_status;", snapshot_publish_merge_at)
snapshot_call_compact = "".join(wanx_start[snapshot_at:snapshot_failure_at].split())
require(
    'unit,"man_ipaddr","man_netmask"' in snapshot_call_compact
    and "lan_addr,sizeof(lan_addr),lan_mask,sizeof(lan_mask),&man_mtu);" in snapshot_call_compact
    and 'unit,"man_mtu",&man_mtu' not in wanx_start_compact
    and snapshot_at < snapshot_failure_at < snapshot_log_at < snapshot_cause_at
    < snapshot_publish_at < snapshot_publish_merge_at < snapshot_return_at
    and snapshot_return_at < wanx_start.index("start_udhcpc_wan("),
    "MAN MTU and MAN/LAN IPv4 must share one checked snapshot whose failure preserves the read cause, republishes wanx_err=1, and returns before client setup",
)

snapshot_signature_at = source.index("wan_static_ipv4_snapshot(int unit,")
snapshot_signature_end = source.index("{", snapshot_signature_at)
snapshot_signature = source[snapshot_signature_at:snapshot_signature_end]
snapshot_helper = body(source, "wan_static_ipv4_snapshot(int unit,")
snapshot_helper_compact = "".join(snapshot_helper.split())
require(
    "int *man_mtu" in snapshot_signature
    and "struct rc_wan_nvram_snapshot_field fields[8];" in snapshot_helper
    and '"wan%d_man_mtu",unit' in snapshot_helper_compact
    and "fields[7].param_name=man_mtu_key;" in snapshot_helper_compact
    and "fields[7].destination=man_mtu_text;" in snapshot_helper_compact
    and "unsignedintfield_count=7,i;" in snapshot_helper_compact
    and "field_count=8;" in snapshot_helper_compact
    and "if(man_mtu)" in snapshot_helper_compact
    and "rc_wan_nvram_copy_snapshot(fields,field_count," in snapshot_helper_compact
    and "rc_wan_nvram_parse_snapshot_int_field(fields,field_count,7,man_mtu)" in snapshot_helper_compact
    and "for(i=0;i<field_count;++i)" in snapshot_helper_compact,
    "MAN MTU must extend the seven-field identity snapshot to eight fields, be strictly parsed at slot 7, and be invalidated on failure",
)
wan_start = " ".join(function_body_at_column_zero_terminator(source, "start_wan_internal(int *remote_service_status_out)").split())
wan_start_compact = "".join(wan_start.split())
snapshot_read_call = "wan_ipv4_startup_snapshot_read(0, &startup_snapshot)"
mtu_snapshot_call = "wan_mtu = startup_snapshot.mtu;"
mtu_ifup_call = 'ifconfig(wan_ifname,IFUP,"0.0.0.0",NULL)'
require(snapshot_read_call in wan_start,
        "physical WAN configuration must be read from the checked startup snapshot")
snapshot_read = wan_start_compact.index("wan_ipv4_startup_snapshot_read(0,&startup_snapshot)")
snapshot_error = wan_start_compact.index("if(nvram_status!=0)", snapshot_read)
snapshot_abort = wan_start_compact.index("continue;", snapshot_error)
mtu_snapshot = wan_start_compact.index("wan_mtu=startup_snapshot.mtu;")
mtu_ifup = wan_start_compact.index(mtu_ifup_call)
require(snapshot_read < snapshot_error < snapshot_abort < mtu_snapshot < mtu_ifup,
        "startup snapshot read/close errors must abort before physical MTU publication and interface activation")
require('get_wan_unit_value_int_status(unit,"mtu",&wan_mtu)' not in wan_start_compact,
        "physical WAN MTU must not be fetched outside the startup snapshot")
assert 'get_wan_unit_value_int(unit, "man_mtu")' not in source
assert 'get_wan_unit_value_int(unit, "mtu")' not in wan_start
print("WAN MTU reads fail closed before MAN/physical interface activation: PASS")


# EAPOL consumes the checked WAN startup snapshot; Kabinet startup/teardown use checked reads.
wan_start = " ".join(function_body_at_column_zero_terminator(source, "start_wan_internal(int *remote_service_status_out)").split())
wan_start_compact = "".join(wan_start.split())
require(
    "wan_auth_mode=startup_snapshot.auth_mode;" in wan_start_compact
    and 'get_wan_unit_value_int_status(unit,"auth_mode",&wan_auth_mode)' not in wan_start_compact
    and "auth_mode" in startup_snapshot_policy
    and '"wan%d_auth_mode"' in startup_snapshot_policy
    and "test_ipoe_auth_mode_uses_startup_transaction" in startup_snapshot_test
    and "test_ipoe_auth_mode_failure_invalidates_startup_tuple" in startup_snapshot_test,
    "EAPOL mode must consume the same checked WAN startup transaction as protocol/interface selection",
)
require("auth_status = nvram_status" in wan_start and "if (auth_status != 0)" in wan_start,
        "EAPOL mode validation failures must use the existing startup cleanup path")
wan_up = " ".join(body(source, "wan_up_internal_with_route_status(char *wan_ifname, int unit,").split())
require('get_wan_unit_value_int_status(unit, "auth_mode", &auth_mode)' in wan_up,
        "Kabinet startup must use checked auth-mode reads")
require("if (auth_status != 0)" in wan_up and "start_auth_kabinet()" in wan_up,
        "Kabinet startup must not run when mode read fails")
wan_down = " ".join(body(source, "wan_down_internal(char *wan_ifname, int unit, int is_static,").split())
require('get_wan_unit_value_int_status(unit, "auth_mode", &auth_mode)' in wan_down,
        "Kabinet teardown must use checked auth-mode reads")
wan_down_compact = "".join(wan_down.split())
require("if(wan_teardown_route_authenticator_stop_allowed(defer_authenticator_stop,auth_status!=0||auth_mode==1)){" in wan_down_compact and
        "route_status=stop_auth_kabinet();" in wan_down_compact,
        "Kabinet cleanup must defer the defensive stop during whole-WAN teardown until checked interface shutdown")
assert 'get_wan_unit_value_int(unit, "auth_mode")' not in source
wan_up_protocol = "".join(body(source, "wan_up_internal_with_route_status(char *wan_ifname, int unit,").split())
modem_helper = "".join(body(source, "is_ifunit_modem_status(char *wan_ifname, int unit, int *modem_unit_id)").split())
identity_snapshot = "".join(body(source, "wan_modem_identity_snapshot_status(const char *wan_ifname, int unit,").split())
identity_call = "modem_status=wan_modem_identity_snapshot_status(wan_ifname,unit,USB_MODEM_WAN_IDENTITY_RUNTIME,&modem_unit_id,&wan_proto,&is_manual);"
identity_error = "if(modem_status!=0)"
identity_return = "errno=modem_status;returnmodem_status;"
require(
    identity_call in wan_up_protocol and identity_error in wan_up_protocol and
    identity_return in wan_up_protocol and
    wan_up_protocol.index(identity_call) < wan_up_protocol.index(identity_error) <
    wan_up_protocol.index(identity_return) <
    wan_up_protocol.index("set_wan_unit_value(unit,\"uptime\"") and
    "is_ifunit_modem(" not in wan_up_protocol and
    "get_wan_unit_proto_checked_status(" not in wan_up_protocol,
    "WAN-up must use one checked modem/protocol snapshot and abort before runtime changes",
)
require(
    "wan_modem_identity_snapshot_status(wan_ifname,unit,USB_MODEM_WAN_IDENTITY_ONLY,modem_unit_id,&wan_proto,&is_manual)" in modem_helper and
    "get_usb_modem_wan_status(" not in modem_helper and
    "get_wan_unit_value_copy_status(" not in modem_helper,
    "legacy modem identity entry point must use the atomic transaction helper",
)
require(
    "wan_nvram_transaction_begin_callback(&transaction)" in identity_snapshot and
    "rc_wan_nvram_copy_value(wan_nvram_transaction_get_callback,&transaction,modem_key," in identity_snapshot and
    "rc_wan_nvram_copy_value(wan_nvram_transaction_get_callback,&transaction,ifname_key," in identity_snapshot and
    "rc_wan_nvram_copy_value(wan_nvram_transaction_get_callback,&transaction,proto_key," in identity_snapshot and
    "wan_nvram_transaction_end_callback(&transaction)" in identity_snapshot,
    "modem_dev, ifname_t, and proto must be sampled under one NVRAM transaction",
)
resolve_guard = "if(status==0)status=usb_modem_wan_callback_identity_resolve("
mode_guard = "if(status==0)status=usb_modem_wan_protocol_snapshot_required("
require(
    resolve_guard in identity_snapshot and mode_guard in identity_snapshot and
    identity_snapshot.index(resolve_guard) < identity_snapshot.index(mode_guard),
    "identity snapshot must preserve an earlier read/resolve error before selecting mode",
)
print("EAPOL/Kabinet auth-mode reads are checked and whole-WAN teardown defers auth stop: PASS")


# Per-unit WAN protocol must be copied with one checked NVRAM transaction.
# nvram_safe_get() collapses backend errors to an empty string; on a transient
# failure this used to overwrite wan0_proto and potentially select no/wrong WAN.
reset_wan = function_body_at_column_zero_terminator(source, "reset_wan_vars_status(void)")
require('set_wan_unit_param_status(unit, "proto")' in reset_wan,
        "WAN reset must copy wan_proto with the checked transaction helper")
assert 'nvram_safe_get("wan_proto")' not in reset_wan
param_copy = function_body_at_column_zero_terminator(
    source, "set_wan_unit_param_status(int unit, const char *param_name)"
)
param_copy_compact = " ".join(param_copy.split())
for token in (
    "nvram_transaction_begin(&transaction)",
    "nvram_transaction_get(&transaction, wan_param, &source_value)",
    "status = rc_wan_nvram_read_status(read_result, saved_errno)",
    '(read_result == 1) ? source_value : ""',
    "nvram_transaction_set( &transaction, wanN_param",
    "nvram_transaction_end(&transaction)",
):
    require(token in param_copy_compact,
            "WAN protocol copy must remain checked and transactional: " + token)
read_error = param_copy_compact.index("status = rc_wan_nvram_read_status(read_result, saved_errno)")
write_value = param_copy_compact.index("nvram_transaction_set( &transaction, wanN_param")
require(read_error < write_value and
        "if (status == 0) {" in param_copy_compact[read_error:write_value],
        "a failed shared WAN protocol read must stop before wan0_proto is written")
print("WAN protocol reset uses checked transactional NVRAM copy: PASS")


# MAN route creation must derive its protocol/modem/DNS decision from the
# same transaction as the MAN gateway and address tuple. Teardown retains
# checked reads and best-effort idempotent removal.
add_man_routes = " ".join(body(source, "add_man_gateway_routes(char *man_ifname, int unit, int metric, int *gateway_route_status)").split())
add_man_routes_compact = "".join(add_man_routes.split())
route_snapshot = body(source, "wan_man_gateway_route_snapshot_read(")
route_snapshot_compact = "".join(route_snapshot.split())
for token in (
    "wan_nvram_transaction_begin_callback(&transaction)",
    '"wanx_gateway",snapshot->gateway',
    '"wanx_ipaddr",snapshot->wan_addr',
    '"wanx_netmask",snapshot->wan_mask',
    '"wanx_dns",snapshot->dns_servers',
    "proto_name,snapshot->proto_text",
    "modem_name,snapshot->modem_dev_text",
    "dns_mode_name,snapshot->dns_mode_text",
    "wan_nvram_transaction_end_callback(&transaction)",
    "wan_ipv4_startup_protocol_parse(",
    "usb_modem_wan_parse_devnum_status(",
    "rc_wan_nvram_parse_int_value(snapshot->dns_mode_text,&dns_mode)",
    "wan_teardown_man_dns_route_options_resolve(",
):
    require(token in route_snapshot_compact,
            "MAN route snapshot omits a same-generation input or checked parse: " + token)
snapshot_begin = route_snapshot_compact.index("wan_nvram_transaction_begin_callback(&transaction)")
snapshot_gateway = route_snapshot_compact.index('"wanx_gateway",snapshot->gateway')
snapshot_dns = route_snapshot_compact.index('"wanx_dns",snapshot->dns_servers')
snapshot_proto = route_snapshot_compact.index("proto_name,snapshot->proto_text")
snapshot_dns_mode = route_snapshot_compact.index("dns_mode_name,snapshot->dns_mode_text")
snapshot_end = route_snapshot_compact.index("wan_nvram_transaction_end_callback(&transaction)")
snapshot_parse = route_snapshot_compact.index("wan_ipv4_startup_protocol_parse(")
snapshot_resolve = route_snapshot_compact.index("wan_teardown_man_dns_route_options_resolve(")
require(snapshot_begin < snapshot_gateway < snapshot_dns < snapshot_proto <
        snapshot_dns_mode < snapshot_end < snapshot_parse < snapshot_resolve,
        "MAN gateway, endpoint, DNS, protocol and modem identity must be copied before parsing")
require("wan_man_gateway_route_snapshot_read(unit,&snapshot)" in add_man_routes_compact,
        "MAN route creation must consume the coherent snapshot")
require("if(snapshot_status!=0)" in add_man_routes_compact and
        "returnsnapshot_status;" in add_man_routes_compact,
        "MAN route creation must stop on an incomplete required snapshot")
for stale in (
    "get_wan_unit_value_int_status(unit,\"dnsenable_x\",&dns_enabled)",
    "get_wan_unit_proto_checked_status(",
    "get_usb_modem_wan_status(",
    "get_wan_unit_value_int_status(",
):
    require(stale not in add_man_routes_compact,
            "MAN route creation retained a split-generation NVRAM read: " + stale)
require("wan_man_dns_route_add_allowed(proto_status,wan_proto==IPV4_WAN_PROTO_PPPOE,is_man_dns_auto,is_modem_active)" in add_man_routes_compact,
        "MAN DNS-route creation must fail closed on unknown snapshot inputs")
require("status=route_status_accumulate(status,proto_status)" in add_man_routes_compact and
        "*gateway_route_status=route_status_accumulate(*gateway_route_status,proto_status)" in add_man_routes_compact,
        "MAN protocol snapshot errors must be reflected in route status")
teardown_policy = (ROOT / "trunk/user/rc/src/wan_teardown_policy.h").read_text()
teardown_test = (ROOT / "trunk/user/rc/src/tests/wan_teardown_policy.c").read_text()
require("wan_teardown_man_dns_route_options_resolve" in teardown_policy and
        "test_man_dns_route_options_resolve_from_one_generation" in teardown_test,
        "MAN coherent DNS-route resolution must retain its policy regression")
teardown_man_routes = " ".join(body(source, "man_down_internal(char *man_ifname, int unit, int clear_dhcp_address)").split())
teardown_man_routes_compact = "".join(teardown_man_routes.split())
require("wan_man_gateway_route_snapshot_read(unit,&snapshot)" in teardown_man_routes_compact,
        "MAN route teardown must consume the coherent route/selector snapshot")
require("wan_teardown_man_dns_route_remove_options_resolve(" in teardown_man_routes_compact and
        "snapshot.proto_status" in teardown_man_routes_compact and
        "snapshot.modem_status" in teardown_man_routes_compact and
        "snapshot.dns_mode_status" in teardown_man_routes_compact,
        "MAN route teardown must resolve cleanup selectors from the snapshot")
require('rc_wan_nvram_copy_value(wan_nvram_checked_get_callback,NULL,"wanx_gateway",snapshot.gateway,sizeof(snapshot.gateway))' in teardown_man_routes_compact and
        "if(snapshot_status!=0)" in teardown_man_routes_compact,
        "MAN route teardown must retain checked gateway-only fallback on tuple failure")
for stale in (
    "get_wan_unit_value_int_status(unit,\"dnsenable_x\",&dns_enabled)",
    "get_wan_unit_proto_checked_status(",
    "get_usb_modem_wan_status(",
):
    require(stale not in teardown_man_routes_compact,
            "MAN route teardown retained a split-generation selector read: " + stale)
require("wan_man_dns_route_remove_allowed(proto_status,wan_proto==IPV4_WAN_PROTO_PPPOE,is_man_dns_auto,is_modem_active)" in teardown_man_routes_compact and
        "status=route_status_accumulate(status,proto_status)" in teardown_man_routes_compact and
        "status=route_status_accumulate(status,dns_mode_status)" in teardown_man_routes_compact,
        "MAN route teardown must preserve selector errors while allowing idempotent DNS cleanup")
require("test_man_dns_route_removal_options_allow_cleanup_with_unknown_selectors" in teardown_test,
        "MAN cleanup selector fallback must retain regression coverage")
assert 'get_wan_unit_value_int(unit, "dnsenable_x")' not in add_man_routes
assert 'get_wan_unit_value_int(unit, "dnsenable_x")' not in teardown_man_routes
print("MAN DNS-route setup/teardown preserves NVRAM read errors and best-effort cleanup: PASS")


# The global SYN-cookie security gate must never mistake a backend or
# malformed selector for the configured default. Missing-key zero remains
# compatible with nvram_get_int().
checked_global = body(source, "get_nvram_int_checked_status(const char *param_name, int *value)")
for token in ("nvram_get_checked(param_name, &stored_value)",
              "rc_wan_nvram_read_int_status(api_result, saved_errno"):
    require(token in checked_global, "global checked NVRAM getter missing " + token)
wan_start = " ".join(function_body_at_column_zero_terminator(source, "start_wan_internal(int *remote_service_status_out)").split())
wan_start_compact = "".join(wan_start.split())
syncookie_read = 'syncookies_read_result=nvram_get_checked("fw_syn_cook",&syncookies_value);'
syncookie_parse = 'nvram_status=rc_network_sysctl_parse_syncookies_status(syncookies_read_result,syncookies_read_errno,syncookies_value,&tcp_syncookies_enabled);'
require(syncookie_read in wan_start_compact and syncookie_parse in wan_start_compact,
        "TCP SYN-cookie startup gate must use the strict checked NVRAM parser")
read_pos = wan_start_compact.index(syncookie_read)
parse_pos = wan_start_compact.index(syncookie_parse, read_pos)
error_pos = wan_start_compact.index("if(nvram_status!=0)", parse_pos)
abort_pos = wan_start_compact.index("wan_start_abort_with_remote_service_status(", error_pos)
errno_restore_pos = wan_start_compact.index("errno=nvram_status;", abort_pos)
write_pos = wan_start_compact.index("set_tcp_syncookies(", errno_restore_pos)
require(read_pos < parse_pos < error_pos < abort_pos < errno_restore_pos < write_pos,
        "WAN startup must reject unreadable/malformed SYN-cookie values before sysctl or interface setup")
assert 'nvram_get_int("fw_syn_cook")' not in wan_start_compact
assert 'get_nvram_int_checked_status("fw_syn_cook"' not in wan_start_compact
print("WAN SYN-cookie security policy read fails closed before activation: PASS")


# USB modem ownership and transport are part of the coherent WAN startup
# transaction. They must not be re-read after interface setup has begun.
wan_start = " ".join(function_body_at_column_zero_terminator(source, "start_wan_internal(int *remote_service_status_out)").split())
wan_start_compact = "".join(wan_start.split())
snapshot_read = "wan_ipv4_startup_snapshot_read(0, &startup_snapshot)"
require(snapshot_read in wan_start,
        "WAN startup must snapshot modem identity with the protocol/interface tuple")
snapshot_pos = wan_start_compact.index("wan_ipv4_startup_snapshot_read(0,&startup_snapshot)")
modem_device_pos = wan_start_compact.index("startup_snapshot.modem_devnum")
modem_type_pos = wan_start_compact.index("startup_snapshot.modem_type")
require(snapshot_pos < modem_device_pos < modem_type_pos,
        "modem ownership and transport must be consumed from the initial WAN snapshot")
require("if(startup_snapshot.modem_devnum!=0)" in wan_start_compact and
        "if(startup_snapshot.modem_type==3)" in wan_start_compact,
        "WAN startup must select the USB/NDIS path from snapshotted modem identity")
for stale_read in (
    "get_usb_modem_wan_status(unit,&is_usb_modem)",
    'get_nvram_int_checked_status("modem_type",&modem_type)',
    'nvram_get_int("modem_type")',
):
    require(stale_read not in wan_start_compact,
            "WAN startup retained a post-snapshot modem identity read: " + stale_read)
print("USB modem identity and transport are consumed from the coherent WAN startup snapshot: PASS")

# USB modem stop-path and interface selection must not collapse an NVRAM
# transport-type read error into the legacy RAS default.
modem_policy = body(policy, "rc_wan_nvram_modem_is_ndis_status(int read_status")
for token in ("if (!is_ndis)", "if (read_status != 0)", "(modem_type == 3)"):
    require(token in modem_policy, "checked modem transport policy missing " + token)
require("test_modem_transport_selection_fails_closed_on_read_error" in test,
        "modem transport read-error regression missing")

modem_reader = body(source, "get_wan_modem_is_ndis_status(int *is_ndis)")
require('get_nvram_int_checked_status("modem_type", &modem_type)' in modem_reader and
        "rc_wan_nvram_modem_is_ndis_status(status, modem_type, is_ndis)" in modem_reader,
        "modem transport helper must preserve checked NVRAM errors")

stop_locked = function_body_at_column_zero_terminator(source, "stop_wan_locked(void)")
stop_locked_compact = "".join(stop_locked.split())
snapshot_read = "modem_status=rc_wan_nvram_wan_teardown_snapshot_read_with(unit,&teardown_snapshot,wan_nvram_transaction_begin_callback,wan_nvram_transaction_get_callback,wan_nvram_transaction_end_callback,&teardown_transaction)"
identity_read = "modem_status=usb_modem_wan_parse_devnum_status(1,0,teardown_snapshot.modem_dev,&modem_devnum)"
modem_type_read = "modem_status=rc_wan_nvram_legacy_int_range_status(1,0,teardown_snapshot.modem_type,INT_MIN,INT_MAX,0,&modem_type)"
modem_type_parse = "modem_status=rc_wan_nvram_modem_is_ndis_status(0,modem_type,&is_ndis_modem)"
identity_error = "if(modem_status!=0)"
require(snapshot_read in stop_locked_compact and identity_read in stop_locked_compact and
        modem_type_read in stop_locked_compact and modem_type_parse in stop_locked_compact and
        "teardown_snapshot.manual_ifname" in stop_locked_compact and
        "teardown_snapshot.transport_ifname" in stop_locked_compact and
        "teardown_snapshot.viptv_ifname" in stop_locked_compact and
        "teardown_snapshot.proto" in stop_locked_compact and
        "get_usb_modem_wan_status(" not in stop_locked_compact and
        "get_wan_modem_is_ndis_status(" not in stop_locked_compact and
        "get_wan_unit_value_copy_status(" not in stop_locked_compact and
        'nvram_get_int("modem_type")' not in stop_locked_compact,
        "full WAN teardown must use one checked NVRAM snapshot for modem and interface identity")
snapshot_error = stop_locked_compact.index(identity_error, stop_locked_compact.index(snapshot_read))
snapshot_return = stop_locked_compact.index("returnmodem_status;", snapshot_error)
identity_pos = stop_locked_compact.index(identity_read, snapshot_return)
identity_error_pos = stop_locked_compact.index(identity_error, identity_pos)
identity_return = stop_locked_compact.index("returnmodem_status;", identity_error_pos)
modem_type_gate = stop_locked_compact.index("if(is_usb_modem)", identity_return)
modem_type_pos = stop_locked_compact.index(modem_type_read, modem_type_gate)
modem_type_parse_pos = stop_locked_compact.index(modem_type_parse, modem_type_pos)
modem_type_error_pos = stop_locked_compact.index(identity_error, modem_type_parse_pos)
modem_type_return = stop_locked_compact.index("returnmodem_status;", modem_type_error_pos)
require(stop_locked_compact.index(snapshot_read) < snapshot_error < snapshot_return <
        identity_pos < identity_error_pos < identity_return < modem_type_gate <
        modem_type_pos < modem_type_parse_pos < modem_type_error_pos < modem_type_return <
        stop_locked_compact.index("notify_pause_detect_internet()"),
        "WAN teardown must validate snapshot, modem identity and optional transport before stopping services")

wisp_migration = "".join(body(source, "config_apcli_wisp(void)").split())
wisp_manual_snapshot = "ifname_status=get_apcli_wan_snapshot_status(0,man_ifname_nvram,sizeof(man_ifname_nvram),&wisp_ifname)"
wisp_manual_copy = "ifname_status=wan_ifname_copy(man_ifname,sizeof(man_ifname),man_ifname_nvram)"
wisp_manual_snapshot_at = wisp_migration.index(wisp_manual_snapshot)
wisp_manual_read_error_at = wisp_migration.index("if(ifname_status!=0)", wisp_manual_snapshot_at)
wisp_manual_nonempty_at = wisp_migration.index("if(man_ifname_nvram[0])", wisp_manual_read_error_at)
wisp_manual_copy_at = wisp_migration.index(wisp_manual_copy, wisp_manual_nonempty_at)
wisp_manual_copy_error_at = wisp_migration.index("if(ifname_status!=0)", wisp_manual_copy_at)
wisp_old_ifconfig_at = wisp_migration.index('ifconfig(man_ifname,IFUP,"0.0.0.0",NULL)')
wisp_ipv6_enable_at = wisp_migration.find("control_if_ipv6(wisp_ifname,1)")
wisp_publish_at = wisp_migration.index('set_wan_unit_value_status(0,"ifname",wisp_ifname)')
require(wisp_manual_snapshot_at < wisp_manual_read_error_at < wisp_manual_nonempty_at <
        wisp_manual_copy_at < wisp_manual_copy_error_at < wisp_old_ifconfig_at <
        wisp_publish_at and
        "man_ifname[0]='\\0';" in wisp_migration and
        "errno=ifname_status;" in wisp_migration and
        "get_man_ifname(unit)" not in wisp_migration and
        "get_wan_unit_value_copy_status(" not in wisp_migration and
        "get_apcli_wisp_ifname_status(" not in wisp_migration,
        "AP-client WISP migration must validate the previous WAN identity from the same NVRAM snapshot before cleanup and publication")
require(wisp_ipv6_enable_at < 0 or wisp_manual_copy_error_at < wisp_ipv6_enable_at,
        "AP-client WISP migration must not change IPv6 before validating the prior WAN interface")
manual_ifname_gate = "if(teardown_snapshot.manual_ifname[0])"
manual_ifname_validate = "ifname_status=wan_ifname_copy(man_ifname,sizeof(man_ifname),teardown_snapshot.manual_ifname)"
manual_ifname_gate_at = stop_locked_compact.index(manual_ifname_gate)
manual_ifname_validate_at = stop_locked_compact.index(manual_ifname_validate, manual_ifname_gate_at)
manual_ifname_validate_error_at = stop_locked_compact.index("if(ifname_status!=0)", manual_ifname_validate_at)
manual_ifname_empty_at = stop_locked_compact.index("man_ifname[0]='\\0'", manual_ifname_validate_error_at)
manual_ifname_pause_at = stop_locked_compact.index("notify_pause_detect_internet()", manual_ifname_validate_error_at)
require(manual_ifname_gate_at < manual_ifname_validate_at < manual_ifname_validate_error_at <
        manual_ifname_empty_at < manual_ifname_pause_at and
        "errno=ifname_status;" in stop_locked_compact and
        "returnifname_status;" in stop_locked_compact and
        "get_man_ifname(unit)" not in stop_locked_compact and
        "get_wan_unit_value_copy_status(" not in stop_locked_compact,
        "WAN teardown must validate the snapshot-owned manual interface before destructive side effects and preserve copy errors")

full_restart = "".join(body(source, "full_restart_wan_with_start_status(int *remote_service_status_out)").split())
assert "if(remote_service_status_out)*remote_service_status_out=EIO;" in full_restart
assert "*remote_service_status_out=wan_remote_service_status;" in full_restart
restart_manual_read = "ifname_status=get_wan_unit_value_copy_status(0,\"ifname\",man_ifname_nvram,sizeof(man_ifname_nvram))"
restart_manual_validate = "ifname_status=wan_ifname_copy(man_ifname,sizeof(man_ifname),man_ifname_nvram)"
restart_manual_read_at = full_restart.index(restart_manual_read)
restart_manual_read_error_at = full_restart.index("if(ifname_status!=0)", restart_manual_read_at)
restart_manual_nonempty_at = full_restart.index("if(man_ifname_nvram[0])", restart_manual_read_error_at)
restart_manual_validate_at = full_restart.index(restart_manual_validate, restart_manual_nonempty_at)
restart_manual_validate_error_at = full_restart.index("if(ifname_status!=0)", restart_manual_validate_at)
route_select_call = (
    "rc_wan_route_flush_select_interfaces(man_ifname,IFNAME_BR,route_ifnames,"
    "sizeof(route_ifnames)/sizeof(route_ifnames[0]),&route_ifname_count)"
)
restart_route_select_at = full_restart.index(route_select_call)
restart_mode_update_at = full_restart.index("update_router_mode()")
restart_stop_wan_at = full_restart.index("status=stop_wan()")
restart_route_flush_at = full_restart.index("route_flush_status=rc_wan_route_flush_and_cache_apply(")
require(restart_manual_read_at < restart_manual_read_error_at < restart_manual_nonempty_at <
        restart_manual_validate_at < restart_manual_validate_error_at <
        restart_route_select_at < restart_mode_update_at < restart_stop_wan_at <
        restart_route_flush_at and
        "man_ifname[0]='\\0';" in full_restart and
        "route_ifnames,route_ifname_count,clear_if_route4,flush_route_caches);" in full_restart and
        "route_ifnames[0]=man_ifname" not in full_restart and
        "get_man_ifname(0)" not in full_restart and
        "errno=ifname_status;" in full_restart,
        "full WAN restart must select an optional manual interface and required bridge before destructive changes")
route_select = "".join(body(route_policy, "rc_wan_route_flush_select_interfaces(").split())
require("optional_ifname&&optional_ifname[0]" in route_select and
        "!required_ifname||!required_ifname[0]" in route_select and
        "capacity<2" in route_select and
        "test_empty_optional_interface_selects_only_required_bridge" in route_test and
        "test_manual_interface_and_bridge_are_both_selected_in_order" in route_test and
        "test_route_interface_selection_rejects_missing_bridge_and_small_buffer" in route_test,
        "WAN route selector must omit an unset optional interface and retain the required LAN bridge")

manual_disconnect = "".join(body(source, "manual_wan_disconnect(void)").split())
manual_snapshot_read = "status=wan_manual_disconnect_snapshot_read_with("
manual_failure = "if(status!=0)"
manual_return = "returnstatus;"
manual_ap_gate = "if(snapshot.is_ap_mode)return0;"
manual_modem_gate = "if(snapshot.modem_devnum!=0){"
manual_ndis = "rc_wan_nvram_modem_is_ndis_status(0,snapshot.modem_type,&is_ndis_modem)"
manual_stop_ndis = "if(is_ndis_modem)status=stop_wan()"
manual_stop_ras = "elsestatus=stop_wan_ppp()"
require(
    manual_snapshot_read in manual_disconnect and
    manual_failure in manual_disconnect and
    manual_return in manual_disconnect and
    manual_ap_gate in manual_disconnect and
    manual_modem_gate in manual_disconnect and
    manual_ndis in manual_disconnect and
    "wan_proto=snapshot.wan_proto" in manual_disconnect and
    manual_disconnect.index(manual_snapshot_read) <
    manual_disconnect.index(manual_failure) <
    manual_disconnect.index(manual_return) <
    manual_disconnect.index(manual_ap_gate) <
    manual_disconnect.index(manual_modem_gate) <
    manual_disconnect.index(manual_ndis) <
    manual_disconnect.index(manual_stop_ndis) <
    manual_disconnect.index(manual_stop_ras),
    "manual disconnect must select WAN teardown from one checked selector snapshot",
)
for legacy_reader in (
    "get_ap_mode_status(",
    "get_usb_modem_wan_status(",
    "get_wan_unit_proto_checked_status(",
    "get_wan_modem_is_ndis_status(",
):
    require(legacy_reader not in manual_disconnect,
            "manual disconnect must not combine selector generations")
assert 'nvram_get_int("modem_type")' not in manual_disconnect

wan_ifname = "".join(body(source, "get_wan_ifname(char wan_ifname[16])").split())
require("wan_ifname_source_resolve(" in wan_ifname and
        "wan_nvram_transaction_begin_callback(&transaction)" in wan_ifname and
        "wan_nvram_transaction_end_callback(&transaction)" in wan_ifname and
        'rc_wan_nvram_copy_value(wan_nvram_transaction_get_callback,&transaction,"wan0_ifname_t",ifname_temp,sizeof(ifname_temp))' in wan_ifname and
        "rc_wan_nvram_copy_value(wan_nvram_transaction_get_callback,&transaction,modem_key,modem_dev_text,sizeof(modem_dev_text))" in wan_ifname and
        'rc_wan_nvram_copy_value(wan_nvram_transaction_get_callback,&transaction,"modem_type",modem_type_text,sizeof(modem_type_text))' in wan_ifname and
        "rc_wan_nvram_legacy_int_range_status(1,0,modem_type_text,0,INT_MAX,0,&modem_type)" in wan_ifname and
        "rc_wan_nvram_modem_is_ndis_status(0,modem_type,&is_ndis_modem)" in wan_ifname and
        'rc_wan_nvram_copy_value(wan_nvram_transaction_get_callback,&transaction,"wan0_proto",proto_text,sizeof(proto_text))' in wan_ifname and
        "wan_ipv4_startup_protocol_parse(" in wan_ifname and
        'rc_wan_nvram_copy_value(wan_nvram_transaction_get_callback,&transaction,"wan0_ifname",manual_ifname,sizeof(manual_ifname))' in wan_ifname and
        "wan_ifname_copy(wan_ifname,16,selected_ifname)" in wan_ifname and
        "errno=status;returnstatus;" in wan_ifname and
        "wan_ifname[0]='\\0';" in wan_ifname and
        "get_usb_modem_wan_status(" not in wan_ifname and
        "get_wan_modem_is_ndis_status(" not in wan_ifname and
        "get_wan_unit_value_copy_status(" not in wan_ifname,
        "WAN interface selection must use one checked NVRAM snapshot and propagate modem/protocol errors")
ifname_t_read = 'rc_wan_nvram_copy_value(wan_nvram_transaction_get_callback,&transaction,"wan0_ifname_t",ifname_temp,sizeof(ifname_temp))'
modem_read = "rc_wan_nvram_copy_value(wan_nvram_transaction_get_callback,&transaction,modem_key,modem_dev_text,sizeof(modem_dev_text))"
modem_type_read = 'rc_wan_nvram_copy_value(wan_nvram_transaction_get_callback,&transaction,"modem_type",modem_type_text,sizeof(modem_type_text))'
proto_read = 'rc_wan_nvram_copy_value(wan_nvram_transaction_get_callback,&transaction,"wan0_proto",proto_text,sizeof(proto_text))'
manual_read = 'rc_wan_nvram_copy_value(wan_nvram_transaction_get_callback,&transaction,"wan0_ifname",manual_ifname,sizeof(manual_ifname))'
transaction_end = "wan_nvram_transaction_end_callback(&transaction)"
selected_copy = "wan_ifname_copy(wan_ifname,16,selected_ifname)"
source_select = "wan_ifname_source_resolve("
require(ifname_t_read in wan_ifname and modem_read in wan_ifname and
        modem_type_read in wan_ifname and proto_read in wan_ifname and
        manual_read in wan_ifname and source_select in wan_ifname and
        transaction_end in wan_ifname and selected_copy in wan_ifname and
        wan_ifname.index(ifname_t_read) < wan_ifname.index(modem_read) <
        wan_ifname.index(source_select) < wan_ifname.index(manual_read) <
        wan_ifname.index(transaction_end) < wan_ifname.index(selected_copy) and
        wan_ifname.index(modem_type_read) < wan_ifname.index(source_select) and
        wan_ifname.index(proto_read) < wan_ifname.index(source_select),
        "WAN interface selection must resolve all inputs and the manual fallback within one transaction")
assert 'nvram_get_int("modem_type")' not in wan_ifname

wan_ip4 = "".join(body(source, "get_wan_ip4(int only_broadband_wan)").split())
require("wan_nvram_transaction_begin_callback(&transaction)" in wan_ip4 and
        'wan_nvram_transaction_get_callback(&transaction,"wan_route_x",&route_mode_value)' in wan_ip4 and
        "rc_ap_mode_read_status(api_result,saved_errno,route_mode_value,&is_ap_mode)" in wan_ip4 and
        'rc_wan_nvram_copy_value(wan_nvram_transaction_get_callback,&transaction,"wan0_ifname_t",ifname_temp,sizeof(ifname_temp))' in wan_ip4 and
        "usb_modem_wan_format_nvram_key(0,modem_key,sizeof(modem_key))" in wan_ip4 and
        "usb_modem_wan_parse_devnum_status(1,0,modem_dev_text,&modem_devnum)" in wan_ip4 and
        'rc_wan_nvram_copy_value(wan_nvram_transaction_get_callback,&transaction,"wan0_proto",proto_text,sizeof(proto_text))' in wan_ip4 and
        "wan_ipv4_ip_interface_source_resolve(" in wan_ip4 and
        'rc_wan_nvram_copy_value(wan_nvram_transaction_get_callback,&transaction,"wan0_ifname",manual_ifname_nvram,sizeof(manual_ifname_nvram))' in wan_ip4 and
        "wan_nvram_transaction_end_callback(&transaction)" in wan_ip4 and
        "get_wan_unit_value_copy_status(" not in wan_ip4 and
        "get_usb_modem_wan_status(" not in wan_ip4 and
        "get_wan_unit_proto_checked_status(" not in wan_ip4,
        "WAN IP lookup must resolve AP/modem/protocol/interface from one transaction")
ip4_order = (
    wan_ip4.index("wan_nvram_transaction_begin_callback(&transaction)") <
    wan_ip4.index('wan_nvram_transaction_get_callback(&transaction,"wan_route_x",&route_mode_value)') <
    wan_ip4.index('"wan0_ifname_t"') <
    wan_ip4.index("modem_key,modem_dev_text") <
    wan_ip4.index('"wan0_proto"') <
    wan_ip4.index("wan_ipv4_ip_interface_source_resolve(") <
    wan_ip4.index('"wan0_ifname"') <
    wan_ip4.index("wan_nvram_transaction_end_callback(&transaction)") <
    wan_ip4.index("get_interface_addr4(ifname)")
)
require(ip4_order, "WAN IP lookup must close the identity transaction before querying the selected interface")
require("test_wan_interface_names_survive_shared_cache_overwrite" in test,
        "WAN interface-name cache overwrite regression missing")

dns_proto = "wan_ipv4_startup_protocol_parse("
dns_dns_fallback = "get_value, context, dns_enabled_name"
require(dns_proto in dns_snapshot_policy and
        dns_snapshot_policy.index(dns_proto) < dns_snapshot_policy.index(dns_dns_fallback) and
        "if (status == 0 && wan_proto == static_proto)" in dns_snapshot_policy and
        "get_wan_unit_proto_checked_status(" not in dns_status and
        "get_wan_unit_value_int_status(" not in dns_status and
        "get_wan_proto(unit)" not in dns_status,
        "WAN DNS mode must reject unknown protocol before applying its legacy DNS fallback")

require("get_usb_modem_wan(" not in source,
        "WAN networking code must not consume the lossy legacy modem boolean API")

loss_policy = "".join(body(
    source, "queue_internet_lost_action_from_policy(int *skip_hook)"
).split())
reconnect_read = "get_modem_wan_start_config_status(&modem_priority,&modem_devnum)"
reconnect_queue = 'queue_internet_lost_action("auto_wan_reconnect"'
require(reconnect_read in loss_policy and "modem_config_status!=0" in loss_policy and
        loss_policy.index(reconnect_read) < loss_policy.index(reconnect_queue),
        "automatic reconnect must not publish modem priority after a checked configuration read error")

link_restored = "".join(body(source, "notify_on_wan_ether_link_restored(void)").split())
link_snapshot_call = "status=wan_ether_link_restore_snapshot_read_with("
link_failure_gate = "if(status!=0)"
link_static_gate = "if(snapshot.wan_proto==IPV4_WAN_PROTO_IPOE_STATIC)"
link_manual_gate = "if(snapshot.manual_dhcp_disabled)"
link_transport_gate = "if(is_usbnet_interface(snapshot.transport_ifname))"
link_wisp_check = "get_wan_wisp_active_status("
link_renew_call = "renew_udhcpc_wan(unit)"
require(
    link_snapshot_call in link_restored and
    link_failure_gate in link_restored and
    link_static_gate in link_restored and
    link_manual_gate in link_restored and
    link_transport_gate in link_restored and
    link_wisp_check in link_restored and
    link_renew_call in link_restored and
    link_restored.index(link_snapshot_call) <
    link_restored.index(link_failure_gate) <
    link_restored.index(link_static_gate) <
    link_restored.index(link_manual_gate) <
    link_restored.index(link_transport_gate) <
    link_restored.index(link_wisp_check) <
    link_restored.index(link_renew_call),
    "link-restored callback must use one checked selector generation before deciding to renew DHCP",
)
for legacy_reader in (
    "get_wan_unit_proto_checked_status(",
    "get_nvram_match_checked_status(",
    "get_wan_unit_value_copy_status(",
):
    require(legacy_reader not in link_restored,
            "link-restored callback must not mix independent selector generations")

deconfig = "".join(body(source, "udhcpc_deconfig(char *wan_ifname, int is_zcip)").split())
deconfig_proto_read = "proto_status=get_wan_unit_proto_checked_status(unit,&wan_proto)"
preserve_underlay = "proto_status!=0||wan_proto==IPV4_WAN_PROTO_PPTP||wan_proto==IPV4_WAN_PROTO_L2TP"
cleanup_call = "man_down_internal(wan_ifname,unit,reset_man_address)"
require(deconfig_proto_read in deconfig and
        "if(proto_status!=0)" in deconfig and
        preserve_underlay in deconfig and
        deconfig.index(deconfig_proto_read) < deconfig.index("ifconfig(wan_ifname,IFUP,") and
        cleanup_call in deconfig and
        deconfig.index(cleanup_call) > deconfig.index("leaseislost") and
        "route_status_accumulate(proto_status" in deconfig,
        "DHCP deconfig must preserve MAN underlay on protocol errors while still cleaning routes")


# IPTV VLAN selector, CPU/IPTV VIDs and IPTV priority are copied from
# one checked NVRAM transaction, not separate generations or borrowed cache
# pointers.
viptv = "".join(function_body_at_column_zero_terminator(
    source, "launch_viptv_wan(void)"
).split())
require("wan_vlan_nvram_snapshot_read(" in viptv and
        "WAN_VLAN_SNAPSHOT_INCLUDE_IPTV" in viptv and
        "WAN_VLAN_SNAPSHOT_INCLUDE_IPTV_PRIORITY" in viptv and
        "vlan_vid[0]=snapshot.vlan_vid_cpu;" in viptv and
        "vlan_vid[1]=snapshot.vlan_vid_iptv;" in viptv and
        "vlan_pri=snapshot.vlan_pri_iptv&0x07;" in viptv and
        'rc_wan_nvram_copy_value(wan_nvram_checked_get_callback,NULL,"vlan_filter",vlan_filter,sizeof(vlan_filter))' not in viptv,
        "IPTV VLAN selector/VID/priority must use the checked transactional snapshot")
require("wan_viptv_config_snapshot_read(" in viptv and
        "config_snapshot.mode==2" in viptv and
        "config_snapshot.address" in viptv and
        "config_snapshot.netmask" in viptv and
        "config_snapshot.gateway" in viptv and
        "config_snapshot.hardware_address" in viptv and
        'get_nvram_int_checked_status("viptv_mode"' not in viptv and
        'rc_wan_nvram_copy_value(wan_nvram_checked_get_callback,NULL,"viptv_ipaddr"' not in viptv and
        'rc_wan_nvram_copy_value(wan_nvram_checked_get_callback,NULL,"viptv_netmask"' not in viptv and
        'rc_wan_nvram_copy_value(wan_nvram_checked_get_callback,NULL,"viptv_gateway"' not in viptv and
        'rc_wan_nvram_copy_value(wan_nvram_checked_get_callback,NULL,"wan_hwaddr"' not in viptv,
        "IPTV mode/static endpoints and WAN MAC must use one checked configuration snapshot")
require('get_wan_unit_value_copy_status(0,"viflast",vinet_iflast,sizeof(vinet_iflast))' in viptv and
        'rc_wan_nvram_copy_value(wan_nvram_checked_get_callback,NULL,"viptv_ifname",viptv_iflast,sizeof(viptv_iflast))' in viptv,
        "IPTV VLAN must preserve both previous interface identities")
require("status = begin_transaction(context);" in viptv_static_policy and
        "end_status = end_transaction(context);" in viptv_static_policy and
        '"viptv_mode"' in viptv_static_policy and
        '"viptv_ipaddr"' in viptv_static_policy and
        '"viptv_netmask"' in viptv_static_policy and
        '"viptv_gateway"' in viptv_static_policy and
        '"wan_hwaddr"' in viptv_static_policy and
        "current.mode == 2" in viptv_static_policy,
        "IPTV address mode/static tuple/WAN MAC must be copied from one transaction")
for case in (
    "test_viptv_static_tuple_and_mac_share_one_generation",
    "test_viptv_dynamic_mode_skips_unused_static_address_values",
    "test_viptv_gateway_read_failure_closes_transaction_and_discards_snapshot",
    "test_viptv_snapshot_end_failure_discards_values",
    "test_viptv_transaction_begin_failure_skips_reads_and_end",
):
    require(case in viptv_static_test and case + "();" in viptv_static_test,
            "IPTV configuration snapshot regression missing " + case)
assert 'get_wan_unit_value(0,"viflast")' not in viptv
for key in ("vlan_filter", "viptv_ifname", "viptv_ipaddr",
            "viptv_netmask", "viptv_gateway", "wan_hwaddr"):
    assert f'nvram_safe_get("{key}")' not in viptv
require("test_viptv_settings_survive_shared_cache_overwrite" in test,
        "IPTV shared-cache overwrite regression missing")


# The EAPOL read/start failure guard must close before the WAN protocol's
# success path; otherwise start_wan() becomes syntactically unbalanced.# The EAPOL read/start failure guard must close before the WAN protocol's
# success path; otherwise start_wan() becomes syntactically unbalanced.
wan_start = function_body_at_column_zero_terminator(source, "start_wan_internal(int *remote_service_status_out)")
require("if (auth_status != 0) {" in wan_start and
        "continue;\n\t\t\t\t}\n\n\t\t\t/* We are done configuration */" in wan_start,
        "EAPOL failure branch must close before WAN protocol activation")


# WAN teardown must not treat a failed global MAN DNS read as an empty DNS
# setting, because that would erase the per-WAN demand-PPP DNS snapshot.
wan_down = body(source, "wan_down_internal(char *wan_ifname, int unit, int is_static,")
wan_down_compact = "".join(wan_down.split())
dns_policy = body(
    (ROOT / "trunk/user/rc/src/wan_teardown_policy.h").read_text(),
    "wan_teardown_should_clear_dns_snapshot(int force_clear",
)
require(
    'rc_wan_nvram_copy_value(wan_nvram_checked_get_callback,NULL,"wanx_dns",wanx_dns,sizeof(wanx_dns))'
    in wan_down_compact,
    "WAN teardown must use a checked bounded global MAN DNS read",
)
require(
    "wan_teardown_should_clear_dns_snapshot(" in wan_down_compact
    and "if(route_status!=0)" in wan_down_compact
    and "status=route_status_accumulate(status,route_status);" in wan_down_compact
    and "elseif(clear_wan_dns)" in wan_down_compact,
    "WAN teardown must preserve/report DNS-read failure and gate indexed DNS removal",
)
assert 'strlen(nvram_safe_get("wanx_dns"))' not in wan_down
assert 'nvram_safe_get("wanx_dns")' not in wan_down
for token in (
    "if (!clear_dns)",
    "*clear_dns = 0;",
    "if (force_clear)",
    "if (read_status != 0)",
    "if (!global_dns)",
    "strlen(global_dns) > 6",
):
    require(token in dns_policy, "WAN DNS teardown decision is incomplete: " + token)
teardown_test = (
    ROOT / "trunk/user/rc/src/tests/wan_teardown_policy.c"
).read_text()
for case in (
    "test_ipoe_dns_snapshot_is_always_cleared",
    "test_ppp_dns_snapshot_is_cleared_only_when_man_dns_is_present",
    "test_ppp_dns_snapshot_survives_global_read_failure",
    "test_dns_snapshot_clear_policy_rejects_invalid_arguments",
):
    require(case in teardown_test, "WAN DNS teardown regression missing " + case)
print("WAN teardown preserves demand-PPP DNS when global MAN DNS cannot be read: PASS")


# PPPoE-MWAN enable is a WAN event gate. A failed exact-string read must not
# collapse to the old nvram_match() false result and silently skip detect.sh.
match_policy = body(
    policy,
    "rc_wan_nvram_match_status(int read_status, const char *value",
)
for token in (
    "if (!matches || !expected)",
    "*matches = 0;",
    "if (read_status != 0)",
    "if (!value)",
    "strcmp(value, expected) == 0",
):
    require(token in match_policy, "exact NVRAM match policy missing " + token)
match_reader = body(
    source,
    "get_nvram_match_checked_status(const char *param_name",
)
for token in (
    "nvram_get_checked(param_name, &stored_value)",
    "rc_wan_nvram_read_status(api_result, saved_errno)",
    "rc_wan_nvram_match_status(read_status, NULL",
    'stored_value = "";',
    "rc_wan_nvram_match_status(0, stored_value",
):
    require(token in match_reader, "checked exact-match reader missing " + token)
for signature, phase, enabled_branch in (
    ("wan_up_internal_with_route_status(char *wan_ifname, int unit,", "WAN-up", "elseif(pppoemwan_enabled)"),
    ("wan_down_internal(char *wan_ifname, int unit, int is_static,", "WAN-down", "if(pppoemwan_status==0&&pppoemwan_enabled)"),
):
    event = "".join(body(source, signature).split())
    read = 'get_nvram_match_checked_status("pppoemwan_enable","1",&pppoemwan_enabled);'
    require(read in event, phase + " must read PPPoE-MWAN enable through checked exact match")
    require("if(pppoemwan_status!=0)" in event and
            "status=route_status_accumulate(status,pppoemwan_status);" in event,
            phase + " must propagate PPPoE-MWAN enable read errors")
    require(enabled_branch in event and
            'eval("/usr/bin/detect.sh")' in event,
            phase + " must preserve enabled launch / disabled no-op behavior")
    require(event.index(read) < event.index("if(pppoemwan_status!=0)") <
            event.index(enabled_branch) <
            event.index('eval("/usr/bin/detect.sh")'),
            phase + " PPPoE-MWAN decision ordering changed")
    assert 'nvram_match("pppoemwan_enable", "1")' not in body(source, signature)
for case in (
    "test_checked_string_match_requires_an_exact_value",
    "test_checked_string_match_preserves_backend_errors",
    "test_checked_string_match_rejects_invalid_arguments",
):
    require(case in test, "exact NVRAM match regression missing " + case)
print("WAN PPPoE-MWAN event gates preserve checked exact-string NVRAM status: PASS")


# Route ownership must use one locked tuple; PPP keeps a checked address for conntrack.
wan_down = body(source, "wan_down_internal(char *wan_ifname, int unit, int is_static,")
wan_down_compact = "".join(wan_down.split())
route_snapshot = body(source, "wan_unit_route_snapshot(int unit,")
route_snapshot_compact = "".join(route_snapshot.split())
for token in (
    '"wan%d_gateway"',
    '"wan%d_ipaddr"',
    '"wan%d_netmask"',
    "rc_wan_nvram_copy_snapshot(",
    "wan_nvram_transaction_begin_callback",
    "wan_nvram_transaction_get_callback",
    "wan_nvram_transaction_end_callback",
):
    require(token in route_snapshot_compact,
            "WAN route snapshot must use one NVRAM transaction: " + token)
require(
    "wan_unit_route_snapshot(unit,wan_gate,sizeof(wan_gate),wan_addr,sizeof(wan_addr),wan_mask,sizeof(wan_mask))"
    in wan_down_compact,
    "non-PPP WAN teardown must use the coherent route tuple",
)
require(
    "wan_addr_status=route_snapshot_status;" in wan_down_compact
    and "wan_mask_status=route_snapshot_status;" in wan_down_compact
    and "if(route_snapshot_status!=0)" in wan_down_compact
    and "status=route_status_accumulate(status,route_snapshot_status);" in wan_down_compact,
    "failed tuple snapshot must be reported and must deny gateway /32 cleanup",
)
require(
    'get_wan_unit_value_copy_status(unit,"gateway",wan_gate,sizeof(wan_gate))' in wan_down_compact
    and 'get_wan_unit_value_copy_status(unit,"ipaddr",wan_addr,sizeof(wan_addr))' in wan_down_compact,
    "WAN teardown must retain checked gateway and PPP-address fallbacks",
)
require(
    'get_wan_unit_value_copy_status(unit,"netmask",wan_mask,sizeof(wan_mask))' not in wan_down_compact,
    "netmask must not be independently read outside the route tuple",
)
require(
    "cannot read coherent WAN route snapshot during teardown" in wan_down
    and "cannot read WAN gateway fallback during teardown" in wan_down
    and "cannot read WAN IPv4 address snapshot during teardown" in wan_down,
    "WAN route snapshot and PPP fallback failures must be visible",
)
ppp_pos = wan_down.index("if (ppp_index < 0) {")
ppp_else = wan_down.index("} else {", ppp_pos)
ppp_branch_compact = "".join(wan_down[ppp_else:].split())
require(
    'get_wan_unit_value_copy_status(unit,"ipaddr",wan_addr,sizeof(wan_addr))' in ppp_branch_compact,
    "PPP teardown must retain a checked conntrack address read",
)
require(
    "if(wan_addr_status==0&&is_valid_ipv4(wan_addr))" in wan_down_compact
    and 'snprintf(wan_addr,sizeof(wan_addr),"0.0.0.0")' in wan_down_compact,
    "conntrack flush must require a checked valid previous WAN address",
)
gateway_policy = body(
    (ROOT / "trunk/user/rc/src/wan_teardown_policy.h").read_text(),
    "wan_teardown_gateway_host_route_required(int gateway_read_status",
)
for token in (
    "gateway_read_status == 0",
    "address_read_status == 0",
    "netmask_read_status == 0",
    "gateway_valid",
    "address_valid",
    "netmask_valid",
    "ppp_index < 0",
    "gateway_off_subnet",
):
    require(token in gateway_policy, "WAN host-route read gate missing " + token)
require(
    "wan_teardown_gateway_host_route_required(" in wan_down
    and "route_status = route_status_idempotent_delete(route_status);" in wan_down,
    "host-route cleanup must retain its checked policy and idempotent delete semantics",
)
require(
    "test_gateway_host_route_requires_a_complete_checked_snapshot" in teardown_test,
    "WAN gateway host-route checked-read regression is missing",
)
require(
    "test_transactional_wan_route_snapshot_reads_one_generation" in
    (ROOT / "trunk/user/rc/src/tests/wan_nvram_status_policy.c").read_text(),
    "WAN transactional route snapshot regression is missing",
)
print("WAN route ownership uses a coherent tuple while preserving PPP conntrack cleanup: PASS")


# IPv6 service-mode predicates control reset, DNS publication and WAN route
# selection. Do not let a checked NVRAM failure collapse into "IPv6 disabled".
wan6_source = (ROOT / "trunk/user/rc/src/net_wan6.c").read_text()
wan6_reset_policy = (ROOT / "trunk/user/rc/src/wan6_dns_policy.h").read_text()
vpn_source = (ROOT / "trunk/user/rc/src/vpn_openvpn.c").read_text()
wan6_identity_policy = (ROOT / "trunk/user/rc/src/wan6_identity_policy.h").read_text()
wan6_identity_test = (ROOT / "trunk/user/rc/src/tests/wan6_identity_policy.c").read_text()
ipv6_policy = (ROOT / "trunk/user/rc/src/wan_ipv6_service_policy.h").read_text()
ipv6_test = (ROOT / "trunk/user/rc/src/tests/wan_ipv6_service_policy.c").read_text()
wan6_test = (ROOT / "trunk/user/rc/src/tests/wan6_dns_policy.c").read_text()
rc_header = (ROOT / "trunk/user/rc/src/rc.h").read_text()

checked_match = body(
    wan6_source,
    "wan6_read_nvram_match_status(const char *param_name, const char *expected,",
)
for token in ("nvram_get_checked(param_name, &value)",
              "rc_wan_nvram_read_status(api_result, saved_errno)",
              "rc_wan_nvram_match_status(0, value, expected, matches)"):
    require(token in checked_match,
            "IPv6 mode option read must preserve NVRAM errors: " + token)

addr_mode = body(wan6_source, "is_wan_addr6_static_status(int *is_static)")
dns_mode = body(wan6_source, "is_wan_dns6_static_status(int *is_static)")
sit_mode = body(wan6_source, "is_wan_ipv6_type_sit_status(int *is_sit)")
for name, mode in (("address", addr_mode), ("DNS", dns_mode), ("SIT", sit_mode)):
    require("get_ipv6_type()" not in mode,
            name + " mode selector must not use the legacy error-collapsing getter")
require("wan6_read_service_flag_snapshot(" in addr_mode and
        "get_ipv6_type_status(" not in addr_mode,
        "address selector and 6rd DHCP mode flag must use one checked transaction")
require("wan6_read_service_flag_snapshot(" in dns_mode and
        "get_ipv6_type_status(" not in dns_mode,
        "DNS selector and native DHCPv6 auto/manual flag must use one checked transaction")
require("get_ipv6_type_status(&ipv6_type)" in sit_mode,
        "SIT mode selector must use the checked IPv6 service API")

addr_compact = "".join(addr_mode.split())
dns_compact = "".join(dns_mode.split())
require('IPV6_6RD,"ip6_6rd_dhcp"' in addr_compact,
        "6rd address selector must snapshot the matching DHCP-mode flag")
require('IPV6_NATIVE_DHCP6,"ip6_dns_auto"' in dns_compact,
        "native DHCPv6 DNS selector must snapshot the matching auto/manual flag")

service_flag_reader = body(
    wan6_source,
    "wan6_read_service_flag_snapshot(",
)
require("wan6_service_flag_snapshot_read_with(" in service_flag_reader and
        "wan6_snapshot_transaction_begin" in service_flag_reader and
        "wan6_snapshot_transaction_get" in service_flag_reader and
        "wan6_snapshot_transaction_end" in service_flag_reader,
        "mode selector and dependent flag must share one NVRAM transaction")

reset_ipv6 = body(wan6_source, "reset_wan6_vars_status(void)")
reset_read = reset_ipv6.index("wan6_runtime_reset_snapshot_read_with(")
reset_error = reset_ipv6.index("if (status != 0)", reset_read)
reset_publish = reset_ipv6.index("rc_wan_nvram_set_required_values(")
require("wan6_sit_route4_cleanup(0)" in reset_ipv6 and
        "is_wan_addr6_static_status(" not in reset_ipv6 and
        "rc_wan_nvram_copy_snapshot(" not in reset_ipv6 and
        "build_dns6_value(" not in reset_ipv6 and
        reset_ipv6.index("wan6_sit_route4_cleanup(0)") < reset_read < reset_error < reset_publish,
        "IPv6 reset must fail closed after one coherent snapshot and preserve SIT cleanup ordering")
require('reset_values[5].param_name = "ifname6";' in reset_ipv6 and
        reset_ipv6.index('reset_values[5].param_name = "ifname6";') < reset_publish,
        "IPv6 reset must invalidate the old interface identity only in the final publication batch")
require("nvram_safe_get(" not in reset_ipv6 and "nvram_get_int(" not in reset_ipv6,
        "IPv6 reset must reject legacy error-collapsing NVRAM getters")

reset_snapshot = body(wan6_reset_policy, "wan6_runtime_reset_snapshot_read_with(")
reset_compact = "".join(reset_snapshot.split())
require(reset_compact.count("begin_transaction(context)") == 1 and
        reset_compact.count("end_transaction(context)") == 1,
        "IPv6 reset selector and dependent values must use exactly one transaction")
for setting in ("ip6_service", "ip6_6rd_dhcp", "ip6_dns_auto",
                "ip6_wan_addr", "ip6_wan_size", "ip6_wan_gate",
                "ip6_6rd_relay", "ip6_6rd_size",
                "ip6_dns1", "ip6_dns2", "ip6_dns3"):
    require(f'"{setting}"' in reset_snapshot,
            "IPv6 reset transaction snapshot missing " + setting)
for case in ("test_runtime_reset_snapshot_keeps_address_dns_and_mode_coherent",
             "test_runtime_reset_snapshot_skips_dynamic_address_fields",
             "test_runtime_reset_snapshot_discards_begin_read_and_close_failures"):
    require(case in wan6_test and case + "();" in wan6_test,
            "IPv6 reset generation/failure regression missing " + case)

dns_export = body(
    wan6_source,
    "build_dns6_value(const struct wan6_startup_snapshot *snapshot,",
)
require("snapshot->dns_static != 1" in dns_export and
        "wan6_dns_validate_static_server(snapshot->dns_servers[i])" in dns_export and
        "wan6_dns_config_snapshot_read_with(" not in dns_export and
        dns_export.index("wan6_dns_validate_static_server") <
        dns_export.index("snprintf("),
        "DNS publication must validate and format the static DNS values in the WAN6 activation snapshot")


for name in ("is_wan_addr6_static_status", "is_wan_dns6_static_status",
             "is_wan_ipv6_type_sit_status"):
    require(name + "(int *" in rc_header,
            "checked WAN IPv6 predicate declaration missing: " + name)

for token in ("wan_ipv6_service_is_sit_status",
              "wan_ipv6_service_addr_static_status",
              "wan_ipv6_service_dns_static_status",
              "if (read_status != 0)",
              "sixrd_dhcp_read_status != 0",
              "dns_auto_read_status != 0"):
    require(token in ipv6_policy,
            "WAN IPv6 service policy missing " + token)

for case in ("test_service_read_error_is_not_mapped_to_disabled",
             "test_sit_classification_preserves_all_transport_modes",
             "test_address_static_classification_preserves_legacy_rules",
             "test_dns_static_classification_checks_only_manual_native_dhcp_mode",
             "test_null_outputs_fail_closed"):
    require(case in ipv6_test, "WAN IPv6 service regression missing " + case)

wan_ipv6_callers = (
    ("launch_wanx(char *man_ifname, int unit, int wait_dhcpc, int use_zcip,\n\t    const struct wan_ipv4_startup_snapshot *startup_snapshot)", "route_status_accumulate"),
    ("start_wan_internal(int *remote_service_status_out)", "rc_first_service_start_status"),
    ("stop_wan_locked(void)", "goto abort_resume_detect"),
    ("wan_up_internal_with_route_status(char *wan_ifname, int unit,", "route_status_accumulate"),
    ("wan_down_internal(char *wan_ifname, int unit, int is_static,", "wan6_down"),
)
for signature, required_effect in wan_ipv6_callers:
    caller = "".join(function_body_at_column_zero_terminator(source, signature).split())
    require("is_wan_ipv6_type_sit_status(&ipv6_is_sit)" in caller,
            signature + " must consume the checked service-mode result")
    require("is_wan_ipv6_type_sit()" not in caller,
            signature + " must not use the legacy error-collapsing wrapper")
    require(required_effect.replace(" ", "") in caller,
            signature + " must propagate or handle a mode-read error")
    require("if(ipv6_type_status!=0)" in caller,
            signature + " must branch on a failed mode read")

stop_mode = "".join(
    function_body_at_column_zero_terminator(source, "stop_wan_locked(void)").split()
)
stop_mode_error = stop_mode.index("if(ipv6_type_status!=0)")
stop_mode_fence = stop_mode.index(
    "ipv6_status=wan6_down(man_ifname,unit)", stop_mode_error
)
stop_mode_abort = stop_mode.index("gotoabort_resume_detect;", stop_mode_fence)
require(stop_mode_error < stop_mode_fence < stop_mode_abort,
        "WAN stop must fence DHCPv6 callbacks before aborting on a mode-read error")
down_mode = "".join(
    function_body_at_column_zero_terminator(
        source, "wan_down_internal(char *wan_ifname, int unit, int is_static,"
    ).split()
)
require(down_mode.index("ipv6_status=wan6_down(wan_ifname,unit)") <
        down_mode.index("cannotdetermineWANIPv6transportduringteardown"),
        "WAN-down must attempt best-effort DHCPv6 callback stop on a mode-read error")

require(
    not re.search(r"\bis_wan_(?:addr6_static|dns6_static|ipv6_type_sit)\s*\(",
                  reset_ipv6 + dns_export),
    "state-changing WAN IPv6 paths must use checked mode predicates",
)
require(
    not re.search(r"\bget_ipv6_type\s*\(", wan6_source),
    "net_wan6.c must not consume the legacy IPv6 service getter",
)

wisp_status_api = body(source, "get_wan_wisp_active_status(int *p_is_active, int *p_has_link)")
wisp_status_code = "".join(wisp_status_api.split())
wisp_read = 'read_status=get_wan_unit_value_copy_status(unit,"ifname",man_ifname_nvram,sizeof(man_ifname_nvram));'
wisp_read_at = wisp_status_code.index(wisp_read)
wisp_read_gate_at = wisp_status_code.index("if(read_status==0&&man_ifname_nvram[0])", wisp_read_at)
wisp_validate = "validation_status=wan_ifname_copy(man_ifname,sizeof(man_ifname),man_ifname_nvram);"
wisp_validate_at = wisp_status_code.index(wisp_validate, wisp_read_gate_at)
wisp_classify_at = wisp_status_code.index("is_wisp=is_man_wisp(man_ifname);", wisp_validate_at)
wisp_result = "status=rc_wan_nvram_wisp_active_status(read_status,validation_status,is_wisp,p_is_active);"
wisp_result_at = wisp_status_code.index(wisp_result, wisp_classify_at)
wisp_error_at = wisp_status_code.index("if(status!=0)", wisp_result_at)
wisp_link = "status=get_apcli_connected_status(man_ifname,p_has_link);"
wisp_link_at = wisp_status_code.index(wisp_link, wisp_error_at)
wisp_link_error_at = wisp_status_code.index("if(status!=0)", wisp_link_at)
wisp_link_return_at = wisp_status_code.index("returnstatus;", wisp_link_error_at)
require(wisp_read_at < wisp_read_gate_at < wisp_validate_at < wisp_classify_at <
        wisp_result_at < wisp_error_at < wisp_link_at <
        wisp_link_error_at < wisp_link_return_at and
        "*p_is_active=0;" in wisp_status_code and
        "get_man_ifname" not in wisp_status_api and
        "get_apcli_connected(man_ifname)" not in wisp_status_code,
        "WISP classification must retain checked MAN-read errors and propagate AP-client association ioctl failures")

legacy_wisp = "".join(body(source, "get_wan_wisp_active(int *p_has_link)").split())
require("get_wan_wisp_active_status(&is_active,p_has_link)" in legacy_wisp and
        "if(status!=0)" in legacy_wisp and "return1;" in legacy_wisp,
        "legacy WISP boolean must conservatively classify unknown interface identity as active")

led_wisp = "".join(body(source, "control_wan_led_isp_state(int is_wan_up, int is_modem_unit)").split())
led_read = "wisp_status=get_wan_wisp_active_status(&is_wisp_active,&wisp_has_link);"
led_error = led_wisp.index("if(wisp_status!=0)")
led_active = led_wisp.index("elseif(is_wisp_active)", led_error)
led_fallback = led_wisp.index("elseif(!is_modem_unit)", led_active)
require(led_read in led_wisp and led_error < led_active < led_fallback and
        "get_wan_wisp_active(" not in led_wisp and "has_link=0;" in led_wisp[led_error:led_active],
        "WAN LED must suppress cached Ethernet fallback when MAN identity cannot be read")

renew_wisp = "".join(body(source, "notify_on_wan_ether_link_restored(void)").split())
renew_read = "status=get_wan_wisp_active_status(&is_wisp_active,NULL);"
renew_read_at = renew_wisp.index(renew_read)
renew_error_at = renew_wisp.index("if(status!=0)", renew_read_at)
renew_active_at = renew_wisp.index("if(is_wisp_active)", renew_error_at)
renew_dhcp_at = renew_wisp.index("status=renew_udhcpc_wan(unit)", renew_active_at)
require(renew_read_at < renew_error_at < renew_active_at < renew_dhcp_at and
        "get_wan_wisp_active(" not in renew_wisp,
        "Ethernet link restoration must not renew DHCP when WISP identity is unknown")

renew_selector = "".join(body(source, "notify_on_wan_ether_link_restored(void)").split())
renew_snapshot_call = "status=wan_ether_link_restore_snapshot_read_with("
renew_snapshot_error = "if(status!=0)"
renew_static_gate = "if(snapshot.wan_proto==IPV4_WAN_PROTO_IPOE_STATIC)return0;"
renew_manual_gate = "if(snapshot.manual_dhcp_disabled)return0;"
renew_transport_gate = "if(is_usbnet_interface(snapshot.transport_ifname))return0;"
renew_wisp_read = "status=get_wan_wisp_active_status(&is_wisp_active,NULL);"
renew_wisp_error = "if(status!=0)"
renew_wisp_active = "if(is_wisp_active)return0;"
renew_start = "status=renew_udhcpc_wan(unit)"
require(
    renew_snapshot_call in renew_selector and
    renew_snapshot_error in renew_selector and
    renew_static_gate in renew_selector and
    renew_manual_gate in renew_selector and
    renew_transport_gate in renew_selector and
    renew_wisp_read in renew_selector and
    renew_start in renew_selector and
    renew_selector.index(renew_snapshot_call) <
    renew_selector.index(renew_snapshot_error) <
    renew_selector.index(renew_static_gate) <
    renew_selector.index(renew_manual_gate) <
    renew_selector.index(renew_transport_gate) <
    renew_selector.index(renew_wisp_read) <
    renew_selector.index(renew_wisp_error, renew_selector.index(renew_wisp_read)) <
    renew_selector.index(renew_wisp_active) <
    renew_selector.index(renew_start) and
    "cannotreadcoherentWANselectorsbeforelink-restoredDHCPrenew" in renew_selector,
    "link-restored DHCP renewal must gate on a checked coherent selector snapshot",
)
for legacy_reader in (
    "get_wan_unit_proto_checked_status(",
    "get_nvram_match_checked_status(",
    "get_wan_unit_value_copy_status(",
):
    require(legacy_reader not in renew_selector,
            "link-restored renewal must not sample selectors from separate generations")

require("int get_wan_wisp_active_status(int *p_is_active, int *p_has_link);" in rc_header,
        "checked WISP status API must be declared in rc.h")
require("rc_wan_nvram_wisp_active_status" in policy and
        "test_wisp_active_status_requires_checked_identity" in test and
        "test_wisp_active_status_requires_checked_identity();" in test,
        "checked WISP status mapping must have a registered error-precedence regression")

print("WAN IPv6 and WISP checked interface identity/error propagation: PASS")


# DHCPv6 DUID/IAID hardware identity is supplied by the caller's coherent startup snapshot.
duid_source = open("trunk/user/rc/src/net_wan6.c", encoding="utf-8").read()
duid_policy = open("trunk/user/rc/src/wan6_startup_snapshot_policy.h", encoding="utf-8").read()
duid_start = duid_source.index("static int\nstart_dhcp6c_with_settings(")
duid_end = duid_source.index("\nint start_dhcp6c(", duid_start + 1)
assert duid_end > duid_start
duid_body = duid_source[duid_start:duid_end]
assert "if (!wan_hwaddr_snapshot)" in duid_body
assert "errno = EINVAL;" in duid_body and "return EINVAL;" in duid_body
assert "rc_wan_nvram_copy_snapshot(" not in duid_body
assert "wan6_snapshot_transaction_begin" not in duid_body
assert 'nvram_safe_get("wan_hwaddr")' not in duid_body

# Preserve the no-op before requiring a caller-supplied MAC snapshot.
duid_ifname_guard = duid_body.index("if (!wan_ifname")
duid_flags_validation = duid_body.index("wan6_dhcp_flags_validate(dhcp_flags, 3U)")
duid_noop = duid_body.index("if (!wan6_dhcp && !dns6_auto && !lan6_auto)")
duid_snapshot_guard = duid_body.index("if (!wan_hwaddr_snapshot)")
duid_session_lock = duid_body.index("session_fd = dhcp6c_callback_session_lock_owner(&generation, 1);")
assert duid_ifname_guard < duid_flags_validation < duid_noop < duid_snapshot_guard < duid_session_lock

# The exported entry point obtains flags + DUID MAC through one checked
# NVRAM begin/read/end transaction and forwards that complete snapshot.
duid_wrapper_start = duid_source.index("int start_dhcp6c(")
duid_wrapper_end = duid_source.index("\nint stop_dhcp6c(", duid_wrapper_start)
duid_wrapper = duid_source[duid_wrapper_start:duid_wrapper_end]
assert "wan6_read_dhcp_startup_values_snapshot(" in duid_wrapper
assert "settings_snapshot.wan_hwaddr" in duid_wrapper
assert "wan6_read_dhcp_integer_snapshot(" not in duid_wrapper
assert "start_dhcp6c_with_settings(" in duid_wrapper
duid_values_reader = duid_policy.split(
    "wan6_dhcp_startup_values_read_with(", 1
)[1].split("\n}", 1)[0]
assert "wan6_dhcp_flags_validate(dhcp_flags, 3U)" in duid_values_reader
assert '"wan_hwaddr"' in duid_values_reader
assert duid_values_reader.index('"ip6_wan_dhcp"') < duid_values_reader.index('"ip6_dns_auto"')
assert duid_values_reader.index('"ip6_dns_auto"') < duid_values_reader.index('"ip6_lan_auto"')
assert duid_values_reader.index('"ip6_lan_auto"') < duid_values_reader.index('"wan_hwaddr"')

duid_reader_start = duid_source.index("wan6_read_dhcp_startup_values_snapshot(")
duid_reader_end = duid_source.index("\nstatic int\nwan6_read_dhcp_callback_snapshot", duid_reader_start)
duid_reader = duid_source[duid_reader_start:duid_reader_end]
reader_begin = duid_reader.index("wan6_snapshot_transaction_begin(&transaction)")
reader_values = duid_reader.index("wan6_dhcp_startup_values_read_with(")
reader_end = duid_reader.index("wan6_snapshot_transaction_end(&transaction)")
assert reader_begin < reader_values < reader_end
assert "if (status == 0)" in duid_reader
assert "memset(snapshot, 0, sizeof(*snapshot))" in duid_reader

# DHCPv6 6rd publication rechecks the service selector inside the tuple
# publication transaction, so a callback cannot write stale mode-specific data.
sixrd_start = duid_source.index("int\nstore_ip6rd_from_dhcp_status(")
sixrd_end = duid_source.index("\nvoid\nstore_ip6rd_from_dhcp(", sixrd_start)
sixrd_body = duid_source[sixrd_start:sixrd_end]
assert "nvram_match(" not in sixrd_body
assert "wan6_read_nvram_match_status(" not in sixrd_body
assert "wan6_publish_6rd_snapshot(" in sixrd_body
assert sixrd_body.index("if (!env_value || !prefix || !*prefix)") < sixrd_body.index("wan6_parse_6rd_dhcp_option(")
assert sixrd_body.index("wan6_parse_6rd_dhcp_option(") < sixrd_body.index("wan6_publish_6rd_snapshot(")

sixrd_parse_start = duid_source.index("static int\nwan6_parse_6rd_dhcp_option(")
sixrd_parse_end = duid_source.index(
    "\nint\nwan6_sixrd_dhcp_option_changed_status(", sixrd_parse_start
)
sixrd_parse_body = duid_source[sixrd_parse_start:sixrd_parse_end]
assert sixrd_parse_body.index("wan6_sixrd_relay_list_first_valid(") < sixrd_parse_body.index("if (inet_pton(AF_INET6")

publish_start = duid_source.index("static int\nwan6_publish_6rd_snapshot(")
publish_end = duid_source.index(
    "\nstatic int\nwan6_read_6rd_dhcp_config_snapshot(", publish_start
)
publish_body = duid_source[publish_start:publish_end]
txn_begin = publish_body.index("nvram_transaction_begin(&transaction)")
service_read = publish_body.index('wan6_dhcp_nvram_transaction_get_value(\n\t\t&transaction, "ip6_service", &service_value)')
service_parse = publish_body.index("ipv6_service_type_parse_status(")
selector_read = publish_body.index('wan6_dhcp_nvram_transaction_get_value(\n\t\t\t&transaction, "ip6_6rd_dhcp", &sixrd_dhcp_value)')
selector_match = publish_body.index('rc_wan_nvram_match_status(\n\t\t\t\t0, sixrd_dhcp_value, "0", &sixrd_dhcp_disabled)')
update_gate = publish_body.index("wan6_sixrd_dhcp_update_allowed(")
tuple_write = publish_body.index("dhcp_lease_nvram_publish(")
assert txn_begin < service_read < service_parse < selector_read < selector_match < update_gate < tuple_write

compare_start = duid_source.index("int\nwan6_sixrd_dhcp_option_changed_status(")
compare_end = duid_source.index(
    "\nint\nstore_ip6rd_from_dhcp_status(", compare_start
)
compare_body = duid_source[compare_start:compare_end]
assert compare_body.index("wan6_parse_6rd_dhcp_option(") < compare_body.index(
    "wan6_read_service_flag_snapshot("
)
assert 'wan6_read_service_flag_snapshot(\n\t\tIPV6_6RD, "ip6_6rd_dhcp", &mode_snapshot)' in compare_body
assert "wan6_sixrd_dhcp_update_allowed(" in compare_body
assert "get_ipv6_type_status(" not in compare_body
assert "wan6_read_nvram_match_status(" not in compare_body
nvram_test_source = open("trunk/user/rc/src/tests/wan_nvram_status_policy.c", encoding="utf-8").read()
assert "test_dhcp6_6rd_selector_preserves_missing_value_and_backend_errors" in nvram_test_source
assert "test_dhcp6_6rd_selector_preserves_missing_value_and_backend_errors();" in nvram_test_source

# Native DHCPv6 RA/privacy selectors must come from the same checked startup snapshot.
native_body = body(duid_source, "int wan6_up(char *wan_ifname, int unit)")
native_snapshot_read = native_body.index("status = wan6_read_startup_snapshot(unit, &startup_snapshot);")
native_snapshot_error = native_body.index("if (status != 0)", native_snapshot_read)
native_snapshot_return = native_body.index("return status;", native_snapshot_error)
native_service_type = native_body.index("ipv6_type = startup_snapshot.ipv6_type;", native_snapshot_return)
native_ra_snapshot = native_body.index("allow_ra = startup_snapshot.allow_ra;", native_service_type)
native_privacy_snapshot = native_body.index("privacy_enabled = startup_snapshot.privacy_enabled;", native_ra_snapshot)
native_stop_client = native_body.index("status = stop_dhcp6c();", native_privacy_snapshot)
native_dns_publish = native_body.index("status = publish_dns6_var_status(&startup_snapshot);", native_stop_client)
assert native_snapshot_read < native_snapshot_error < native_snapshot_return < native_service_type < native_ra_snapshot < native_privacy_snapshot < native_stop_client < native_dns_publish
assert "wan6_read_nvram_match_status(" not in native_body
assert "nvram_invmatch(" not in native_body
assert 'nvram_match("ip6_wan_priv"' not in native_body
snapshot_policy_source = open("trunk/user/rc/src/wan6_startup_snapshot_policy.h", encoding="utf-8").read()
assert "wan6_startup_snapshot_read_match(" in snapshot_policy_source
assert "wan_ipv6_service_dns_static_status(" in snapshot_policy_source
assert all(f'"ip6_dns{slot}"' in snapshot_policy_source for slot in (1, 2, 3))
snapshot_policy_test = open("trunk/user/rc/src/tests/wan6_startup_snapshot_policy.c", encoding="utf-8").read()
assert "test_dhcp_flags_share_service_transaction" in snapshot_policy_test
assert "test_dhcp_manual_dns_is_snapshotted_with_the_service_selector" in snapshot_policy_test
assert "test_read_or_close_failure_invalidates_every_field" in snapshot_policy_test
assert "control_if_ipv6_privacy(wan_ifname, privacy_enabled)" in native_body
assert "control_if_ipv6_autoconf(wan_ifname, allow_ra)" in native_body
assert "test_checked_string_match_requires_an_exact_value();" in nvram_test_source
assert "test_checked_string_match_preserves_backend_errors();" in nvram_test_source
 
# WAN IPv6 PPP interface classification must preserve missing defaults and surface read failures.
wan6_ppp_source = wan6_source
ppp_status_body = body(wan6_ppp_source, "is_wan_ipv6_if_ppp_status(int *is_ppp)")
ppp_wrapper_body = body(wan6_ppp_source, "is_wan_ipv6_if_ppp(void)")
ppp_policy_body = body(policy, "rc_wan_nvram_ipv6_if_ppp_status(int api_result, int saved_errno,")
ppp_launch_body = body(source, "launch_wanx(char *man_ifname, int unit, int wait_dhcpc, int use_zcip,\n\t    const struct wan_ipv4_startup_snapshot *startup_snapshot)")
for token in ("nvram_get_checked(\"ip6_wan_if\", &value)", "rc_wan_nvram_ipv6_if_ppp_status(", "saved_errno = errno"):
    require(token in ppp_status_body, "WAN IPv6 PPP selector must use checked NVRAM: " + token)
for token in ("rc_wan_nvram_read_int_status(", "*is_ppp = -1;", "*is_ppp = (mode == 0);"):
    require(token in ppp_policy_body, "WAN IPv6 PPP selector policy must preserve missing/default and error states: " + token)
require("status = is_wan_ipv6_if_ppp_status(&is_ppp);" in ppp_wrapper_body and
        "return 1;" in ppp_wrapper_body,
        "legacy PPP predicate must conservatively retain the PPP default on unknown state")
require("int is_wan_ipv6_if_ppp_status(int *is_ppp);" in rc_header,
        "status-bearing WAN IPv6 PPP predicate must be declared")
require("is_wan_ipv6_if_ppp_status(&ipv6_is_ppp)" in ppp_launch_body and
        "if (ipv6_if_status != 0)" in ppp_launch_body and
        "route_status_accumulate(launch_status, ipv6_if_status)" in ppp_launch_body and
        "else if (!ipv6_is_ppp)" in ppp_launch_body,
        "WAN startup must propagate PPP selector errors instead of treating them as PPP")
require("is_wan_ipv6_if_ppp()" not in ppp_launch_body,
        "WAN startup must not use the error-collapsing compatibility wrapper")
ppp_regression = (ROOT / "trunk/user/rc/src/tests/wan_nvram_status_policy.c").read_text()
require("test_ipv6_if_ppp_status_preserves_missing_default_and_errors" in ppp_regression and
        "test_ipv6_if_ppp_status_preserves_missing_default_and_errors();" in ppp_regression,
        "WAN IPv6 PPP selector missing-default/backend-error regression must be registered")

# SIT mode-dependent values are consumed from the one checked WAN6 startup snapshot.
sit_body = body(wan6_source, "start_sit_tunnel_with_snapshot(")
sit_wrapper = body(wan6_source, "start_sit_tunnel(int ipv6_type,")
for forbidden in ("nvram_safe_get(", "nvram_get_int(", "get_wan_unit_value(", "get_wan_unit_value_int("):
    require(forbidden not in sit_body, "SIT startup must not bypass its checked snapshot: " + forbidden)
for required in ("snapshot->sit_remote", "snapshot->sit_relay", "snapshot->sixrd_size4",
                 "snapshot->sit_mtu", "snapshot->sit_ttl", "snapshot->wan_gate6"):
    require(required in sit_body, "SIT startup snapshot field is not consumed: " + required)
require("get_wan_unit_value_copy_status(" in sit_body,
        "SIT rollback must retain checked previous interface identity read")
require("WAN6_SIT_READ_CHECK(" in sit_body,
        "SIT interface and rollback reads must propagate errors")
snapshot_policy = (ROOT / "trunk/user/rc/src/wan6_startup_snapshot_policy.h").read_text()
for required in ('"ip6_6in4_remote"', '"ip6_6to4_relay"', '"ipaddr"',
                 '"gateway"', '"addr6"', '"6rd_size"', '"6rd_relay"',
                 '"ip6_sit_mtu"', '"ip6_sit_ttl"'):
    require(required in snapshot_policy, "WAN6 startup snapshot omits SIT selector: " + required)
snapshot_test = (ROOT / "trunk/user/rc/src/tests/wan6_startup_snapshot_policy.c").read_text()
for test_name in ("test_6rd_snapshot_is_coherent_across_generation_change",
                  "test_sit_relay_settings_are_snapshotted",
                  "test_read_or_close_failure_invalidates_every_field"):
    require(test_name in snapshot_test and test_name + "();" in snapshot_test,
            "WAN6 SIT startup snapshot regression must be registered: " + test_name)
for required in ("wan6_read_startup_snapshot(unit, &snapshot)",
                 "if (snapshot.ipv6_type != ipv6_type)",
                 "return start_sit_tunnel_with_snapshot(", "unit, &snapshot"):
    require(required in sit_wrapper, "exported SIT compatibility wrapper missing: " + required)
sixrd_start = sit_body.index("} else if (ipv6_type == IPV6_6RD)")
sixrd_end = sit_body.index("\n\t} else {", sixrd_start)
sixrd_body = sit_body[sixrd_start:sixrd_end]
require("size4 = snapshot->sixrd_size4;" in sixrd_body and
        "snapshot->sit_relay" in sixrd_body and
        "wan6_read_sit_6rd_parameters(" not in sixrd_body,
        "SIT 6rd must consume the same startup snapshot, not perform independent reads")
require("#define WAN6_SIT_READ_CHECK" in wan6_source and "errno = status;" in wan6_source,
        "SIT checked-read macro must preserve the original failure code")
sit_compact = "".join(sit_body.split())
presence_probe = sit_compact.index("wan6_interface_presence_read(IFNAME_SIT,&sit_if_exists)")
tunnel_delete = sit_compact.index('if(sit_if_exists){WAN6_SIT_EVAL_CHECK(eval("ip","tunnel","del",IFNAME_SIT)')
route_cleanup = sit_compact.index("wan6_sit_route4_cleanup(unit)", tunnel_delete)
tunnel_create = sit_compact.index('WAN6_SIT_EVAL_CHECK(eval("ip","tunnel","add",IFNAME_SIT')
require(presence_probe < tunnel_delete < route_cleanup < tunnel_create,
        "SIT presence must be checked before replacement; retain the owned route until deletion succeeds")
require("is_interface_exist(" not in sit_body,
        "SIT startup must not collapse an interface probe error into absence")
for selector in ("snapshot->sit_remote", "snapshot->sit_relay", "snapshot->sixrd_size4",
                 "snapshot->sit_mtu", "snapshot->sit_ttl", "snapshot->wan_gate6"):
    require(sit_compact.index(selector) < presence_probe,
            "SIT snapshot consumption must precede tunnel mutation: " + selector)
stop_sit_body = body(wan6_source, "int stop_sit_tunnel(void)")
stop_sit_compact = "".join(stop_sit_body.split())
require("wan6_interface_presence_read(IFNAME_SIT,&interface_present)" in stop_sit_compact and
        "if(!interface_present)" in stop_sit_compact and
        "is_interface_exist(" not in stop_sit_body,
        "SIT teardown must distinguish absence from an indeterminate presence probe")
sit_policy_test = (ROOT / "trunk/user/rc/src/tests/wan_nvram_status_policy.c").read_text()
for test_name in ("test_checked_nvram_copy_treats_missing_key_as_empty",
                  "test_checked_nvram_copy_preserves_backend_failure",
                  "test_checked_nvram_copy_rejects_truncation",
                  "test_checked_integer_read_preserves_missing_default",
                  "test_checked_integer_read_propagates_backend_errors"):
    require(test_name in sit_policy_test and test_name + "();" in sit_policy_test,
            "SIT checked-read regression must be registered: " + test_name)

# Internet-loss action selection must distinguish an NVRAM error from action 0.
loss_action_body = body(source, "queue_internet_lost_action_from_policy(int *skip_hook)")
loss_action_compact = "".join(loss_action_body.split())
require('get_nvram_int_checked_status("di_lost_action",&fail_action_value)' in loss_action_compact,
        "Internet-loss action must use checked NVRAM read")
require('rc_wan_internet_loss_action_status(fail_action_status,fail_action_value,&fail_action)' in loss_action_compact,
        "Internet-loss action must preserve read status before dispatch")
require('nvram_safe_get_int("di_lost_action"' not in loss_action_compact and
        'if(fail_action_status!=0)' in loss_action_compact and
        loss_action_compact.index('if(fail_action_status!=0)') < loss_action_compact.index('switch(fail_action)'),
        "Internet-loss automatic recovery must not silently default on NVRAM read failure")
require("di_lost_action cannot be read" in loss_action_body,
        "Internet-loss policy read failures must be logged")
require("test_internet_loss_action_propagates_nvram_read_errors" in sit_policy_test and
        "test_internet_loss_action_propagates_nvram_read_errors();" in sit_policy_test,
        "Internet-loss action read-error regression must be registered")

# wan6_up must use one checked service-and-address snapshot before changing runtime state.
snapshot_reader = body(wan6_source, "wan6_read_startup_snapshot(int unit, struct wan6_startup_snapshot *snapshot)")
wan6_up_body = body(wan6_source, "int wan6_up(char *wan_ifname, int unit)")
require("wan6_startup_snapshot_read_with(" in snapshot_reader,
        "WAN IPv6 startup snapshot must use the transactional policy reader")
snapshot_read = wan6_up_body.index("status = wan6_read_startup_snapshot(unit, &startup_snapshot);")
snapshot_error = wan6_up_body.index("if (status != 0)", snapshot_read)
snapshot_return = wan6_up_body.index("return status;", snapshot_error)
snapshot_assignments = (
    "ipv6_type = startup_snapshot.ipv6_type;",
    "allow_ra = startup_snapshot.allow_ra;",
    "privacy_enabled = startup_snapshot.privacy_enabled;",
    "wan_addr4 = startup_snapshot.wan_addr4;",
    "wan_gate4 = startup_snapshot.wan_gate4;",
    "wan_addr6 = startup_snapshot.wan_addr6;",
    "wan_gate6 = startup_snapshot.wan_gate6;",
)
snapshot_assignment_positions = [wan6_up_body.index(token, snapshot_return) for token in snapshot_assignments]
snapshot_stop_client = wan6_up_body.index("status = stop_dhcp6c();", snapshot_return)
dns_snapshot_publish = wan6_up_body.index(
    "status = publish_dns6_var_status(&startup_snapshot);", snapshot_stop_client
)
require(snapshot_read < snapshot_error < snapshot_return < min(snapshot_assignment_positions) and
        snapshot_assignment_positions == sorted(snapshot_assignment_positions) and
        max(snapshot_assignment_positions) < snapshot_stop_client < dns_snapshot_publish,
        "WAN IPv6 service, DHCP flags, DNS servers and per-unit addresses must come from the same checked snapshot before stopping DHCPv6")
require("errno = status;" in wan6_up_body,
        "WAN IPv6 startup snapshot failure must preserve the original error")
require(wan6_up_body.index("format_ipv6_literal(wan_addr6, addr6_text") < snapshot_stop_client and
        wan6_up_body.index("format_ipv6_literal(wan_gate6, gate6_text") < snapshot_stop_client,
        "native static IPv6 address and gateway must be validated before startup side effects")
for lossy in ('get_wan_unit_value(unit, "ipaddr")',
              'get_wan_unit_value(unit, "gateway")',
              'get_wan_unit_value(unit, "addr6")',
              'get_wan_unit_value(unit, "gate6")'):
    require(lossy not in wan6_up_body, "WAN IPv6 startup retained a lossy per-unit getter: " + lossy)
snapshot_tests = (ROOT / "trunk/user/rc/src/tests/wan6_startup_snapshot_policy.c").read_text()
for test_name in ("test_native_static_address_pair_is_snapshotted_atomically",
                  "test_6rd_snapshot_is_coherent_across_generation_change",
                  "test_sit_relay_settings_are_snapshotted",
                  "test_read_or_close_failure_invalidates_every_field"):
    require(test_name in snapshot_tests and test_name + "();" in snapshot_tests,
            "WAN IPv6 startup snapshot regression is not registered: " + test_name)
# IPv6 teardown must not substitute a fallback interface when the previous identity read failed.
wan6_down_body = body(wan6_source, "static int" + chr(10) + "wan6_down_internal(")
wan6_down_compact = "".join(wan6_down_body.split())
teardown_snapshot_read = wan6_down_compact.index(
    "wan6_teardown_config_snapshot_read_with(")
teardown_snapshot_error = wan6_down_compact.index(
    "if(status!=0)", teardown_snapshot_read)
teardown_snapshot_return = wan6_down_compact.index(
    "returnstatus;", teardown_snapshot_error)
teardown_service_assignment = wan6_down_compact.index(
    "ipv6_type=teardown_snapshot.ipv6_type", teardown_snapshot_return)
teardown_identity_assignment = wan6_down_compact.index(
    "previous_ifname=teardown_snapshot.previous_ifname", teardown_service_assignment)
first_interface_probe = wan6_down_compact.index(
    "wan6_interface_presence_read(previous_ifname,&previous_if_exists)",
    teardown_identity_assignment)
sit_interface_probe = wan6_down_compact.index(
    "wan6_interface_presence_read(IFNAME_SIT,&sit_if_exists)", first_interface_probe)
require(teardown_snapshot_read < teardown_snapshot_error < teardown_snapshot_return <
        teardown_service_assignment < teardown_identity_assignment <
        first_interface_probe < sit_interface_probe,
        "WAN IPv6 teardown must capture service and previous interface in one checked transaction before interface probes")
require("get_ipv6_type_status(" not in wan6_down_body and
        'get_wan_unit_value_copy_status(unit,"ifname6"' not in wan6_down_compact,
        "WAN IPv6 teardown must not re-read service and interface in separate NVRAM transactions")
require(wan6_down_compact.count("if(presence_status!=0)") == 2 and
        "is_interface_exist(" not in wan6_down_body,
        "WAN IPv6 teardown must not collapse interface lookup errors into disappearance")
require('get_wan_unit_value(unit, "ifname6")' not in wan6_down_body,
        "WAN IPv6 teardown must not use the error-collapsing pointer getter")


# DHCPv6 lease callbacks propagate getifaddrs failure before claiming a clean update.
lan_lookup = body(wan6_source, "wan6_lookup_lan_addr6_status(void *context,")
lan_callback = body(wan6_source, "int dhcp6c_main(int argc, char **argv)")
require("errno = 0;" in lan_lookup and
        "result = get_ifaddr6(IFNAME_BR, 0, address);" in lan_lookup and
        "return errno ? errno : 0;" in lan_lookup,
        "DHCPv6 LAN address enumeration must preserve getifaddrs failures")
require("wan6_identity_publish_lan_addr6(" in lan_callback and
        "if (lan_addr_status != 0)" in lan_callback and
        "callback_status = -1;" in lan_callback,
        "DHCPv6 callback must propagate LAN address enumeration failures")
# OpenVPN endpoint export may fall back to LAN only after a clean WAN lookup miss.
wan6_host_body = body(
    wan6_source,
    "get_wan_addr6_host_status(char *p_addr6s, const char **p_host)",
)
require("get_wan_unit_value_copy_status(" in wan6_host_body and
        '"ifname6"' in wan6_host_body and
        "wan6_identity_resolve_addr6_host(" in wan6_host_body,
        "WAN IPv6 endpoint lookup must use checked interface identity")
wan6_lookup_body = body(
    wan6_source,
    "wan6_lookup_ifaddr6_status(void *context, const char *ifname,",
)
require("errno = 0;" in wan6_lookup_body and
        "result = get_ifaddr6(ifname, 0, address);" in wan6_lookup_body and
        "return errno ? errno : 0;" in wan6_lookup_body,
        "WAN IPv6 lookup must preserve getifaddrs failures")
wan6_legacy_body = body(wan6_source, "char *get_wan_addr6_host(char *p_addr6s)")
require("get_wan_addr6_host_status(p_addr6s, &host)" in wan6_legacy_body and
        "errno = status;" in wan6_legacy_body,
        "legacy WAN IPv6 helper must preserve checked errors")
require("int get_wan_addr6_host_status(char *p_addr6s, const char **p_host);" in rc_header,
        "status-bearing WAN IPv6 endpoint API must be declared")
wan6_host_policy = body(
    wan6_identity_policy,
    "wan6_identity_resolve_addr6_host(int ifname_status,",
)
for token in ("if (ifname_status != 0)", "if (!ifname[0])",
              "if (status != 0)", "if (!found)", "strchr(address, '/')"):
    require(token in wan6_host_policy,
            "WAN IPv6 host policy must distinguish errors from clean misses: " + token)
vpn_export = body(vpn_source, "ovpn_server_expcli_main(int argc, char **argv)")
require("wan_addr6_status = get_wan_addr6_host_status(addr6s, &wan_addr);" in vpn_export and
        "if (wan_addr6_status != 0)" in vpn_export and
        "goto failed;" in vpn_export,
        "OpenVPN client export must abort on WAN IPv6 lookup errors")
require(vpn_export.index("if (wan_addr6_status != 0)") <
        vpn_export.index("get_lan_addr6_host(addr6s)"),
        "OpenVPN LAN fallback must follow a successful no-address result only")
for test_name in (
    "test_wan6_address_host_read_error_fails_closed",
    "test_wan6_address_host_missing_interface_keeps_fallback_eligible",
    "test_wan6_address_host_extracts_prefix_free_public_address",
    "test_wan6_address_host_does_not_hide_address_enumeration_error",
    "test_wan6_address_host_no_address_is_a_non_error",
    "test_wan6_address_host_rejects_invalid_arguments",
):
    require(test_name in wan6_identity_test and test_name + "();" in wan6_identity_test,
            "WAN IPv6 endpoint lookup regression is missing: " + test_name)
