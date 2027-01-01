#!/usr/bin/env python3
"""Verify initial physical WAN MTU failures reach start_wan() status."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RC = ROOT / "trunk/user/rc/src"
WAN = (RC / "net_wan.c").read_text()
POLICY = (RC / "wan_mtu_setup_policy.h").read_text()
DHCP_POLICY = (RC / "dhcp_lease_policy.h").read_text()
RETRY_POLICY = (RC / "dhcp_wan_route_transition_policy.h").read_text()
RETRY_TEST = (RC / "tests/dhcp_wan_route_transition_policy.c").read_text()
TEST = (RC / "tests/service_start_status.c").read_text()
ROUTE_POLICY = (RC / "route_status_policy.h").read_text()
ROUTE_TEST = (RC / "tests/route_status_policy.c").read_text()
DHCP_TEST = (RC / "tests/dhcp_wan_interface_policy.c").read_text()
WAN_WORKFLOW = (ROOT / ".github/workflows/wan-route-status.yml").read_text()
PROCESS_WORKFLOW = (ROOT / ".github/workflows/process-lifecycle-regression.yml").read_text()


def body(source, signature):
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    state = "code"
    quote = ""
    index = opening
    while index < len(source):
        char = source[index]
        nxt = source[index + 1] if index + 1 < len(source) else ""
        if state == "code":
            if char == "/" and nxt == "*":
                state = "block"
                index += 2
                continue
            if char == "/" and nxt == "/":
                state = "line"
                index += 2
                continue
            if char in ("'", '"'):
                quote = char
                state = "quote"
            elif char == "{":
                depth += 1
            elif char == "}":
                depth -= 1
                if depth == 0:
                    return source[opening + 1:index]
        elif state == "quote":
            if char == chr(92):
                index += 2
                continue
            if char == quote:
                state = "code"
        elif state == "line" and char == chr(10):
            state = "code"
        elif state == "block" and char == "*" and nxt == "/":
            state = "code"
            index += 2
            continue
        index += 1
    raise AssertionError("unterminated function: " + signature)


def require(condition, message):
    if not condition:
        raise SystemExit("WAN initial MTU status contract: FAIL: " + message)


def code_characters(text, start):
    """Yield C code characters while ignoring comments and literals."""
    position = start
    while position < len(text):
        if text.startswith("//", position):
            newline = text.find(chr(10), position + 2)
            position = len(text) if newline < 0 else newline + 1
            continue
        if text.startswith("/*", position):
            close = text.find("*/", position + 2)
            position = len(text) if close < 0 else close + 2
            continue
        character = text[position]
        if character in ('"', "'"):
            quote = character
            position += 1
            while position < len(text):
                if text[position] == chr(92):
                    position += 2
                elif text[position] == quote:
                    position += 1
                    break
                else:
                    position += 1
            continue
        yield position, character
        position += 1


def body_at_column_zero_terminator(text, signature):
    """Extract C bodies despite mutually exclusive preprocessor brace branches."""
    search_from = 0
    opening = -1
    while True:
        start = text.find(signature, search_from)
        if start < 0:
            break
        for position, character in code_characters(text, start + len(signature)):
            if character == ";":
                break
            if character == "{":
                opening = position
                break
        if opening >= 0:
            break
        search_from = start + len(signature)
    if opening < 0:
        raise AssertionError("missing function body: " + signature)

    for position, character in code_characters(text, opening):
        if character != "}":
            continue
        line_start = text.rfind(chr(10), 0, position) + 1
        if line_start == position:
            return text[opening + 1:position]
    raise AssertionError("unterminated function: " + signature)


_conditional_probe = r'''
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
_conditional_body = body_at_column_zero_terminator(
    _conditional_probe, "conditional_probe(int value)"
)
for marker in ("if (value)", "if (!value)", "return value;"):
    require(marker in _conditional_body,
            "preprocessor-aware function extraction regression: " + marker)


start_wan = body_at_column_zero_terminator(WAN, "start_wan_internal(int *remote_service_status_out)")
require("int unit, wan_proto, wan_mtu;" in start_wan,
        "configured WAN MTU must be available to both initial and static setup")
# The coherent NVRAM generation is captured before global startup
# side effects; protocol parsing then consumes that snapshot at unit-loop entry.
snapshot_read = start_wan.index(
    "nvram_status = wan_ipv4_startup_snapshot_read(0, &startup_snapshot);"
)
snapshot_read_failure = start_wan.index(
    "if (nvram_status != 0)", snapshot_read
)
snapshot_read_abort = start_wan.index(
    "return wan_start_abort_with_remote_service_status(",
    snapshot_read_failure
)
snapshot_ap_gate = start_wan.index(
    "if (startup_snapshot.is_ap_mode)", snapshot_read_abort
)
snapshot_ap_abort = start_wan.index(
    "return wan_start_abort_with_remote_service_status(",
    snapshot_ap_gate
)
global_setup = start_wan.index("sysctl_status = set_tcp_syncookies(")
unit_loop = start_wan.index("for (unit = 0; unit < 1; unit++)")
require(snapshot_read < snapshot_read_failure < snapshot_read_abort <
        snapshot_ap_gate < snapshot_ap_abort < global_setup < unit_loop,
        "WAN snapshot read errors and stale AP mode must be rejected before global side effects")
proto_parse = start_wan.index(
    "nvram_status = wan_ipv4_startup_protocol_parse(", unit_loop
)
read_failure = start_wan.index("if (nvram_status != 0)", proto_parse)
read_failure_merge = start_wan.index(
    "wan_start_status = rc_first_service_start_status(", read_failure
)
read_failure_log = start_wan.index(
    "cannot read coherent startup configuration", read_failure_merge
)
read_abort = start_wan.index("continue;", read_failure_log)
ifname_snapshot = start_wan.index(
    "ifname_status = rc_wan_nvram_copy_text(", read_abort
)
mtu_capture = start_wan.index("wan_mtu = startup_snapshot.mtu;", ifname_snapshot)
prepare = start_wan.index("if (wan_default_mtu_should_be_set(", mtu_capture)
default_set = start_wan.index("mtu_status = set_interface_mtu(wan_ifname, 1500);", prepare)
failure = start_wan.index("if (mtu_status != 0)", default_set)
aggregate = start_wan.index(
    "wan_start_status = rc_first_service_start_status(", failure
)
diagnostic = start_wan.index("WAN interface %s default MTU setup incomplete", aggregate)
ifup = start_wan.index(
    'interface_status = ifconfig(wan_ifname, IFUP, "0.0.0.0", NULL);',
    diagnostic,
)
ifup_failure = start_wan.index("if (interface_status != 0)", ifup)
ifup_failure_continue = start_wan.index("continue;", ifup_failure)
ifup_failure_branch = start_wan[ifup_failure:ifup_failure_continue + len("continue;")]
ifup_failure_compact = "".join(ifup_failure_branch.split())
require(
    "wan_start_status=rc_first_service_start_status(wan_start_status,interface_status);" in ifup_failure_compact
    and "vlan_result=set_wan_unit_error_status(unit,1);" in ifup_failure_compact
    and "wan_start_status=rc_first_service_start_status(wan_start_status,vlan_result);" in ifup_failure_compact
    and "interface_cleanup_status=ifconfig(wan_ifname,0,NULL,NULL);" in ifup_failure_compact
    and "wan_start_status=rc_first_service_start_status(wan_start_status,interface_cleanup_status);" in ifup_failure_compact
    and ifup_failure_compact.index("vlan_result=set_wan_unit_error_status(unit,1);")
    < ifup_failure_compact.index("interface_cleanup_status=ifconfig(wan_ifname,0,NULL,NULL);")
    < ifup_failure_compact.index("continue;"),
    "physical WAN IFUP failure must publish wanN_err=1, retain publication/cleanup status, and only then skip the unit",
)

# Every fatal WAN configuration read must publish a per-unit error marker.
for message, primary in (
    ("cannot read coherent startup configuration", "nvram_status"),
    ("cannot read configured interface name", "ifname_status"),
    ("invalid configured interface name", "ifname_status"),
    ("cannot read USB modem identity", "nvram_status"),
):
    message_at = start_wan.index(message)
    branch_at = start_wan.rfind("if (", 0, message_at)
    continue_at = start_wan.index("continue;", message_at)
    branch = "".join(start_wan[branch_at:continue_at + len("continue;")].split())
    primary_merge = (
        "wan_start_status=rc_first_service_start_status(wan_start_status,"
        + primary + ");"
    )
    publication = "vlan_result=set_wan_unit_error_status(unit,1);"
    publication_merge = "wan_start_status=rc_first_service_start_status(wan_start_status,vlan_result);"
    require(
        primary_merge in branch and publication in branch and publication_merge in branch
        and branch.index(primary_merge) < branch.index(publication) < branch.index(publication_merge) < branch.index("continue;"),
        "fatal WAN preflight failure must publish wanN_err=1 after retaining its original cause: " + message,
    )

upnp_calls = []
search_from = 0
while True:
    call_at = start_wan.find("vlan_result = check_upnp_wanif_changed(", search_from)
    if call_at < 0:
        break
    fail_at = start_wan.index("if (vlan_result != 0)", call_at)
    continue_at = start_wan.index("continue;", fail_at)
    branch = "".join(start_wan[fail_at:continue_at + len("continue;")].split())
    publication = "vlan_result=set_wan_unit_error_status(unit,1);"
    publication_merge = "wan_start_status=rc_first_service_start_status(wan_start_status,vlan_result);"
    first_merge_at = branch.find(publication_merge)
    publication_at = branch.find(publication)
    second_merge_at = branch.find(publication_merge, publication_at + len(publication))
    require(
        first_merge_at >= 0 and publication_at >= 0 and second_merge_at >= 0
        and branch.count(publication_merge) == 2
        and first_merge_at < publication_at < second_merge_at < branch.index("continue;"),
        "fatal WAN interface-migration failure must retain its cause, publish wanN_err=1, and merge publication status before continue",
    )
    upnp_calls.append(call_at)
    search_from = call_at + 1
require(len(upnp_calls) == 3, "all three WAN interface-migration gates must retain error-state publication")

restore_failure = body(WAN, "restore_wan_after_firewall_failure(int unit, char *wan_ifname)")
require(
    restore_failure.index("wan_error_status = set_wan_unit_error_status(unit, 1);")
    < restore_failure.index("restore_status = restore_wan_after_ppp_start_failure(unit, wan_ifname);")
    < restore_failure.index("result_status = rc_first_service_start_status(wan_error_status, restore_status);")
    < restore_failure.index("if (restore_status == 0)")
    and "return result_status;" in restore_failure
    and "rc_first_service_start_status(result_status, down_status)" in restore_failure,
    "shared WAN recovery must publish wanN_err=1 and retain publication/restore/ifdown status",
)
require(
    "test_wan_early_abort_recovery_publishes_error_and_preserves_cause" in TEST
    and "test_wan_early_abort_recovery_publishes_error_and_preserves_cause();" in TEST,
    "WAN early-abort recovery regression must be compiled and executed",
)

require(
    snapshot_read < proto_parse < read_failure < read_failure_merge
    < read_failure_log < read_abort < ifname_snapshot < mtu_capture
    < prepare < default_set < failure < aggregate < diagnostic < ifup,
    "coherent protocol/interface/MTU read must abort the affected unit on error before default setup; "
    "default write errors are aggregated/logged before interface bring-up",
)
assert 'get_wan_unit_value_int(unit, "mtu")' not in start_wan
assert 'get_wan_unit_value_int_status(unit, "mtu", &wan_mtu)' not in start_wan
assert "wan_mtu = startup_snapshot.mtu;" in start_wan
default_block = start_wan[prepare:ifup]
require(
    "wan_proto == IPV4_WAN_PROTO_IPOE_STATIC, wan_mtu" in default_block,
    "default MTU suppression must apply only to static IPoE configured MTU",
)
require("continue;" not in default_block,
        "default MTU failure must not skip required physical interface bring-up")

static_branch = start_wan.index(
    "if (wan_proto == IPV4_WAN_PROTO_IPOE_STATIC)", ifup
)
static_end = start_wan.index(
    "/* Rebuild required firewall policy before EAPOL, DHCP or route activation. */", static_branch
)
static = start_wan[static_branch:static_end]
custom_set = static.index("mtu_status = set_interface_mtu(wan_ifname, wan_mtu);")
custom_failure = static.index("wan_start_status = rc_first_service_start_status(", custom_set)
address_gate = static.index("if (!wan_err)", custom_failure)
address_set = static.index(
    "address_status = ifconfig(wan_ifname, IFUP, wan_addr, wan_mask);",
    address_gate,
)
require(
    "if (wan_mtu >= 1300 && wan_mtu < 1500)" in static
    and custom_set < custom_failure < address_gate < address_set,
    "static custom MTU must still be applied and its failure must block address publication",
)
require("int wan_mtu =" not in static,
        "static path must use the same configured MTU value as the initial decision")
require(
    "return wan_start_status;" in start_wan,
    "start_wan must return the accumulated physical MTU failure",
)

policy_body = body(POLICY, "wan_default_mtu_should_be_set(")
require(
    "is_static_ipoe && configured_mtu >= 1300 && configured_mtu < 1500" in policy_body,
    "only configured static-IPoE MTUs from 1300 through 1499 suppress default MTU",
)
for token in (
    "wan_default_mtu_should_be_set(1, 1299)",
    "wan_default_mtu_should_be_set(1, 1300)",
    "wan_default_mtu_should_be_set(1, 1499)",
    "wan_default_mtu_should_be_set(1, 1500)",
    "wan_default_mtu_should_be_set(0, 1400)",
    "physical_ifup_attempts == 1",
    "protocol_start_attempts == 1",
    "assert(status == -1)",
):
    require(token in TEST, "service startup regression missing " + token)
require(
    "test_wan_default_mtu_respects_static_custom_override();" in TEST
    and "test_wan_default_mtu_failure_is_reported_while_startup_continues();" in TEST,
    "both WAN MTU policy regressions must run from main()",
)

for path in (
    "scripts/check_wan_initial_mtu_status.py",
    "trunk/user/rc/src/wan_mtu_setup_policy.h",
    "trunk/user/rc/src/tests/service_start_status.c",
):
    require(
        WAN_WORKFLOW.count('"' + path + '"') >= 2,
        "WAN push and pull_request triggers must include " + path,
    )
require(
    "python3 scripts/check_wan_initial_mtu_status.py" in WAN_WORKFLOW,
    "WAN regression job must run the initial MTU contract checker",
)
for path in (
    "trunk/user/rc/src/wan_mtu_setup_policy.h",
    "trunk/user/rc/src/tests/service_start_status.c",
):
    require(
        PROCESS_WORKFLOW.count('"' + path + '"') >= 2,
        "Process push and pull_request triggers must include " + path,
    )
require(
    "Compile and run RC boot service status aggregation regression" in PROCESS_WORKFLOW
    and 'trunk/user/rc/src/tests/service_start_status.c' in PROCESS_WORKFLOW,
    "Process CI must compile and run the regression with the new policy header",
)


# Static MAN custom MTU is a prerequisite for publishing its address and routes.
launch_wanx = body(WAN, "launch_wanx(char *man_ifname, int unit, int wait_dhcpc, int use_zcip,\n\t    const struct wan_ipv4_startup_snapshot *startup_snapshot)")
require("mtu_status = 0;" in launch_wanx,
        "MAN MTU status must default to success when no custom MTU ioctl is needed")
require("int static_man_mtu_status = 0;" in launch_wanx,
        "MAN MTU outcome must remain available to the later native IPv6 setup")
man_snapshot_helper = body(WAN, "wan_static_ipv4_snapshot(int unit,")
require(
    "struct rc_wan_nvram_snapshot_field fields[8];" in man_snapshot_helper
    and "unsigned int field_count = 7, i;" in man_snapshot_helper
    and "fields[7].param_name = man_mtu_key;" in man_snapshot_helper
    and "fields[7].destination = man_mtu_text;" in man_snapshot_helper
    and "field_count = 8;" in man_snapshot_helper
    and "if (man_mtu)" in man_snapshot_helper
    and "rc_wan_nvram_parse_snapshot_int_field(\n\t\t\tfields, field_count, 7, man_mtu)" in man_snapshot_helper
    and "for (i = 0; i < field_count; ++i)" in man_snapshot_helper,
    "MAN MTU must extend the seven-field interface snapshot as optional field 7 and be cleared on any read/parse failure",
)
man_static = launch_wanx.index("if (man_mtu >= 1300 && man_mtu < 1500)")
man_set = launch_wanx.index("mtu_status = set_interface_mtu(man_ifname, man_mtu);", man_static)
man_guard = launch_wanx.index("if (mtu_status != 0)", man_set)
man_error = launch_wanx.index("man_err = 1;", man_guard)
man_mtu_capture = launch_wanx.index("static_man_mtu_status = mtu_status;", man_set)
man_merge = launch_wanx.index(
    "launch_status = route_status_accumulate(", man_guard
)
man_merge_arg = launch_wanx.index("launch_status, mtu_status", man_merge)
man_log = launch_wanx.index(
    "MAN interface %s MTU setup incomplete (status=%d)", man_merge_arg
)
man_setup_gate = launch_wanx.index(
    "if (wan_static_man_address_setup_allowed(mtu_status))", man_log
)
man_address = launch_wanx.index(
    "address_status = ifconfig(man_ifname, IFUP, man_addr, man_mask);",
    man_setup_gate,
)
man_route = launch_wanx.index(
    "route_status = man_up_internal(man_ifname, unit, 1, &gateway_route_status);",
    man_address,
)
require(
    man_static < man_set < man_guard < man_error < man_merge < man_merge_arg
    < man_log < man_mtu_capture < man_setup_gate < man_address < man_route,
    "MAN custom MTU failure must be recorded before a fail-closed address/route gate",
)
man_policy = body(POLICY, "wan_static_man_address_setup_allowed(")
require("return mtu_status == 0;" in man_policy,
        "static MAN activation must require a successful/unused MTU operation")
# A failed MAN MTU must also suppress native IPv6 activation, but leave
# the disabled-mode IPv6 teardown path available.
native_ipv6_branch = launch_wanx.index("else if (ipv6_is_sit == 0)")
native_ipv6_gate = launch_wanx.index(
    "else if (!ipv6_is_ppp &&", native_ipv6_branch
)
native_ipv6_gate_helper = launch_wanx.index(
    "wan_static_man_address_setup_allowed(static_man_mtu_status)",
    native_ipv6_gate,
)
native_ipv6_declaration = launch_wanx.index(
    "int ipv6_status;", native_ipv6_gate
)
native_ipv6_up = launch_wanx.index(
    "ipv6_status = wan6_up(man_ifname, unit);", native_ipv6_declaration
)
native_ipv6_fallback = launch_wanx.index(
    "else if (!ipv6_is_ppp)", native_ipv6_up
)
disabled_ipv6_cleanup = launch_wanx.index(
    "ipv6_status = wan6_up(man_ifname, unit);"
)
disabled_ipv6_declaration = launch_wanx.rfind(
    "int ipv6_status;", 0, disabled_ipv6_cleanup
)
require(
    disabled_ipv6_declaration < disabled_ipv6_cleanup < native_ipv6_branch
    < native_ipv6_gate < native_ipv6_gate_helper
    < native_ipv6_declaration < native_ipv6_up < native_ipv6_fallback,
    "native IPv6 address/routes must be gated by static MAN MTU while disabled-mode cleanup remains reachable",
)
require(
    "test_man_custom_mtu_failure_blocks_address_route_and_ipv6_setup();" in TEST,
    "MAN MTU IPv4/IPv6 fail-closed regression must run from main()",
)
require("test_static_ipoe_mtu_failure_blocks_native_ipv6();" in TEST,
        "static IPoE MTU failure must have a native IPv6 regression")
for token in (
    "assert(ipv6_attempts == 0);",
    "assert(ipv6_attempts == 1);",
):
    require(token in TEST, "MAN MTU native IPv6 regression missing " + token)
ipoe_start = body(WAN, "start_wan_internal(int *remote_service_status_out)")
ipoe_mtu_set = ipoe_start.index("mtu_status = set_interface_mtu(wan_ifname, wan_mtu);")
ipoe_mtu_capture = ipoe_start.index("static_ipoe_mtu_status = mtu_status;", ipoe_mtu_set)
ipoe_ipv6_disabled = ipoe_start.index("else if (ipv6_is_sit < 0)")
ipoe_ipv6_native = ipoe_start.index("else if (ipv6_is_sit == 0)", ipoe_ipv6_disabled)
ipoe_ipv6_selector = ipoe_start.index(
    "ipv6_if_status = is_wan_ipv6_if_ppp_status(&ipv6_is_ppp);", ipoe_ipv6_native
)
ipoe_ipv6_gate = ipoe_start.index(
    "wan_static_ipv6_setup_allowed(", ipoe_ipv6_selector
)
ipoe_ipv6_declaration = ipoe_start.index(
    "int ipv6_status;", ipoe_ipv6_gate
)
ipoe_ipv6_up = ipoe_start.index(
    "ipv6_status = wan6_up(wan_ifname, unit);", ipoe_ipv6_declaration
)
require(
    ipoe_mtu_set < ipoe_mtu_capture < ipoe_ipv6_disabled < ipoe_ipv6_native
    < ipoe_ipv6_selector < ipoe_ipv6_gate
    < ipoe_ipv6_declaration < ipoe_ipv6_up,
    "static IPoE custom-MTU failure must block physical native IPv6 but preserve PPP/disabled-mode handling",
)
static_ipv6_policy = body(POLICY, "wan_static_ipv6_setup_allowed(")
require(
    "return ipv6_is_ppp || physical_mtu_status == 0;" in static_ipv6_policy,
    "only physical native IPv6 depends on physical MTU readiness; PPP IPv6 remains independent",
)

require(
    "return launch_status;" in launch_wanx,
    "launch_wanx must return the accumulated MAN MTU setup result",
)
for token in (
    "assert(man_error == 1);",
    "assert(man_error == 0);",
    "address_attempts == 0",
    "route_attempts == 0",
    "address_attempts == 1",
    "route_attempts == 1",
    "wan_static_man_address_setup_allowed(EIO)",
):
    require(token in TEST, "MAN MTU fail-closed coverage missing " + token)

# MAN preflight aborts follow reset_man_vars_status(), which clears wanx_err.
# A failed checked read/snapshot must republish the marker before returning.
man_snapshot = launch_wanx.index("snapshot_status = wan_static_ipv4_snapshot(")
man_snapshot_failure = launch_wanx.index(
    "if (snapshot_status != 0)", man_snapshot
)
man_snapshot_log = launch_wanx.index(
    "cannot snapshot MAN MTU/IPv4 configuration", man_snapshot_failure
)
man_snapshot_publish = launch_wanx.index(
    'publish_status = wan_nvram_int_temp_status("wanx_err", 1);',
    man_snapshot_log,
)
man_snapshot_publish_merge = launch_wanx.index(
    "launch_status = route_status_accumulate(launch_status, publish_status);",
    man_snapshot_publish,
)
man_snapshot_return = launch_wanx.index(
    "return launch_status;", man_snapshot_publish_merge
)
man_snapshot_call = launch_wanx[man_snapshot:man_snapshot_failure]
man_snapshot_call_compact = "".join(man_snapshot_call.split())
require(
    'unit,"man_ipaddr","man_netmask"' in man_snapshot_call_compact
    and "lan_addr,sizeof(lan_addr),lan_mask,sizeof(lan_mask),&man_mtu);" in man_snapshot_call_compact
    and 'unit, "man_mtu", &man_mtu' not in launch_wanx
    and man_snapshot < man_snapshot_failure < man_snapshot_log
    < man_snapshot_publish < man_snapshot_publish_merge < man_snapshot_return,
    "MAN MTU and MAN/LAN IPv4 must share one checked snapshot whose failure republishes wanx_err=1 and preserves marker-write status",
)
require(
    '"wanx_err"' in body(WAN, "reset_man_vars_status(void)"),
    "MAN startup reset must remain linked to its stale-marker clearing contract",
)

# DHCP-advertised MTU is optional when absent. A failed application is
# retained as a retry marker so an unchanged renewal cannot silently accept
# an address/route tuple with an unapplied MTU.
wan_bound = body(WAN, "udhcpc_bound(char *wan_ifname, int is_renew_mode)")
require("mtu_status = 0;" in wan_bound,
        "WAN DHCP MTU status must be initialized when the option is absent")
wan_mtu_condition = wan_bound.index("if (wan_dhcp_mtu_is_supported(dhcp_mtu))")
wan_mtu_set = wan_bound.index(
    "mtu_status = set_interface_mtu(wan_ifname, dhcp_mtu);", wan_mtu_condition
)
wan_mtu_log = wan_bound.index("MTU setup incomplete (status=%d)", wan_mtu_set)
wan_route_call = wan_bound.index(
    "(void)wan_up_internal_with_route_status(", wan_mtu_log
)
wan_retry_publish = wan_bound.index(
    "publish_status = dhcp_wan_bound_retry_markers_publish(", wan_route_call
)
wan_return = wan_bound.index("return callback_status;", wan_retry_publish)
require(
    "i_err, route_setup_status, mtu_status," in wan_bound
    and "wan_dhcp_retry_marker_write, prefix" in wan_bound,
    "WAN DHCP must publish lease, route and MTU retry markers through the fail-safe writer",
)
require(
    "callback_status = dhcp_bound_callback_status(route_setup_status, mtu_status);" in wan_bound
    and "callback_status = route_status_accumulate(callback_status, publish_status);" in wan_bound,
    "WAN DHCP callback must retain route/MTU failure and retry-marker publication errors",
)
require(
    wan_mtu_condition < wan_mtu_set < wan_mtu_log < wan_route_call
    < wan_retry_publish < wan_return,
    "WAN DHCP must attempt MTU and route setup before publishing the complete retry-marker tuple",
)
retry_marker_publish = body(RETRY_POLICY, "dhcp_wan_bound_retry_markers_publish(")
require(
    "if (first_status != 0)" in retry_marker_publish
    and "(void)writer(context, marker, 1);" in retry_marker_publish
    and "test_retry_marker_write_failure_keeps_followup_retry_latched" in RETRY_TEST
    and "test_retry_marker_write_failure_keeps_followup_retry_latched();" in RETRY_TEST,
    "failed DHCP retry-marker writes must latch a subsequent full reapply",
)
require(
    "!is_renew_mode" not in wan_bound[wan_mtu_condition - 80:wan_mtu_set],
    "changed DHCP MTU must also be applied during renew callbacks",
)

wan_renew = body(WAN, "udhcpc_renew(char *wan_ifname)")
wan_renew_compact = "".join(wan_renew.split())
require("wan_dhcp_renew_state_snapshot(prefix,1,&previous_state);" in wan_renew_compact,
        "WAN renewal must read its previous lease tuple transactionally")
for field,target in (("lease_error","lease_error"),("route_error","route_error"),("mtu_error","mtu_error")):
    require("rc_wan_nvram_parse_int_value(previous_state."+field+",&"+target+");" in wan_renew_compact,
            "WAN renewal must parse checked retry state: " + field)
wan_renew_retry = wan_renew_compact.index("dhcp_wan_bound_retry_decide(")
wan_retry_error = wan_renew_compact.index("if(nvram_status!=0)",wan_renew_retry)
wan_retry_gate = wan_renew_compact.index("if(retry_required)",wan_retry_error)
wan_retry_bound = wan_renew_compact.index("returnudhcpc_bound(wan_ifname,1);",wan_retry_gate)
wan_renew_mtu = wan_renew_compact.index('value=getenv("mtu");',wan_retry_bound)
wan_mtu_change_bound = wan_renew_compact.index("returnudhcpc_bound(wan_ifname,1);",wan_renew_mtu)
require(wan_renew_retry < wan_retry_error < wan_retry_gate < wan_retry_bound < wan_renew_mtu < wan_mtu_change_bound,
        "WAN renewal must fail closed on snapshot/parse errors and rebind after MTU changes")
require("cannot snapshot previous DHCP lease state" in wan_renew
        and "cannot verify previous DHCP retry state" in wan_renew
        and "rc_wan_nvram_parse_int_value(previous_state.mtu,&stored_mtu);" in wan_renew_compact,
        "WAN renewal must check its snapshot and stored MTU")
for forbidden in ("nvram_safe_get(","nvram_invmatch(","get_nvram_int_checked_status("):
    require(forbidden not in wan_renew,"unchecked WAN renewal read remains: "+forbidden)
assert "nvram_get_int(" not in wan_renew
assert "dhcp_wan_bound_retry_required(" not in wan_renew

viptv_bound = body(WAN, "udhcpc_viptv_bound(char *man_ifname, int is_renew_mode)")
require("mtu_status = 0;" in viptv_bound,
        "IPTV DHCP MTU status must be initialized when the option is absent")
tv_mtu_condition = viptv_bound.index("if (wan_dhcp_mtu_is_supported(dhcp_mtu))")
tv_mtu_set = viptv_bound.index(
    "mtu_status = set_interface_mtu(man_ifname, dhcp_mtu);", tv_mtu_condition
)
tv_mtu_log = viptv_bound.index("MTU setup incomplete (status=%d)", tv_mtu_set)
tv_routes = viptv_bound.index("route_result = add_dhcp_routes(", tv_mtu_log)
tv_retry_publish = viptv_bound.index(
    "publish_status = dhcp_wan_bound_retry_markers_publish(", tv_routes
)
tv_return = viptv_bound.index("return callback_status;", tv_retry_publish)
require(
    "i_err, route_setup_status, mtu_status," in viptv_bound
    and 'wan_dhcp_retry_marker_write, "manv_"' in viptv_bound,
    "IPTV DHCP must publish lease, route and MTU retry markers through the fail-safe writer",
)
require(
    "callback_status = dhcp_bound_callback_status(route_setup_status, mtu_status);" in viptv_bound
    and "callback_status = route_status_accumulate(route_setup_status, multicast_status);" not in viptv_bound
    and "callback_status = route_status_accumulate(callback_status, publish_status);" in viptv_bound,
    "IPTV callback must retain route/MTU and marker errors while excluding multicast startup",
)
require(
    tv_mtu_condition < tv_mtu_set < tv_mtu_log < tv_routes < tv_retry_publish < tv_return,
    "IPTV DHCP must attempt MTU and route setup before retry-marker publication",
)
require(
    "!is_renew_mode" not in viptv_bound[tv_mtu_condition - 80:tv_mtu_set],
    "changed IPTV DHCP MTU must also be applied during renew callbacks",
)

viptv_renew = body(WAN, "udhcpc_viptv_renew(char *man_ifname)")
tv_renew_compact = "".join(viptv_renew.split())
require("wan_dhcp_renew_state_snapshot(prefix,0,&previous_state);" in tv_renew_compact,
        "IPTV renewal must read its previous lease tuple transactionally")
for field,target in (("lease_error","lease_error"),("route_error","route_error"),("mtu_error","mtu_error")):
    require("rc_wan_nvram_parse_int_value(previous_state."+field+",&"+target+");" in tv_renew_compact,
            "IPTV renewal must parse checked retry state: " + field)
tv_retry = tv_renew_compact.index("dhcp_wan_bound_retry_decide(")
tv_retry_error = tv_renew_compact.index("if(nvram_status!=0)",tv_retry)
tv_retry_gate = tv_renew_compact.index("if(retry_required)",tv_retry_error)
tv_retry_bound = tv_renew_compact.index("returnudhcpc_viptv_bound(man_ifname,1);",tv_retry_gate)
tv_renew_mtu = tv_renew_compact.index('value=getenv("mtu");',tv_retry_bound)
tv_mtu_change_bound = tv_renew_compact.index("returnudhcpc_viptv_bound(man_ifname,1);",tv_renew_mtu)
require(tv_retry < tv_retry_error < tv_retry_gate < tv_retry_bound < tv_renew_mtu < tv_mtu_change_bound,
        "IPTV renewal must fail closed and rebind after MTU changes")
require("cannot snapshot previous IPTV DHCP lease state" in viptv_renew
        and "cannot verify previous DHCP retry state" in viptv_renew
        and "rc_wan_nvram_parse_int_value(previous_state.mtu,&stored_mtu);" in tv_renew_compact,
        "IPTV renewal must check snapshot and stored MTU")
for forbidden in ("nvram_safe_get(","nvram_invmatch(","get_nvram_int_checked_status("):
    require(forbidden not in viptv_renew,"unchecked IPTV renewal read remains: "+forbidden)
assert "nvram_get_int(" not in viptv_renew
assert "dhcp_wan_bound_retry_required(" not in viptv_renew

dhcp_mtu_policy = body(POLICY, "wan_dhcp_mtu_is_supported(")
dhcp_mtu_option_policy = body(DHCP_POLICY, "dhcp_lease_mtu_option_value(")
require(
    "dhcp_lease_decimal_is_valid(option, 576U, 1500U" in dhcp_mtu_option_policy,
    "DHCP option parser must enforce the same 576..1500 range as the interface setter",
)
require(
    "dhcp_mtu >= 576 && dhcp_mtu <= 1500" in dhcp_mtu_policy,
    "DHCP MTU helper must match parser-supported values 576..1500",
)
require(
    "wan_dhcp_mtu_is_supported(dhcp_mtu)" in wan_bound
    and "wan_dhcp_mtu_is_supported(dhcp_mtu)" in viptv_bound,
    "WAN and IPTV must apply every supported DHCP MTU",
)
for callback in (wan_bound, viptv_bound):
    require(
        "dhcp_lease_mtu_option_value(" in callback,
        "WAN and IPTV callbacks must consume the shared DHCP option parser",
    )
require(
    all(token in DHCP_TEST for token in (
        "wan_dhcp_mtu_is_supported(575)",
        "wan_dhcp_mtu_is_supported(576)",
        "wan_dhcp_mtu_is_supported(1299)",
        "wan_dhcp_mtu_is_supported(1300)",
        "wan_dhcp_mtu_is_supported(1499)",
        "wan_dhcp_mtu_is_supported(1500)",
        "wan_dhcp_mtu_is_supported(1501)",
    )),
    "DHCP MTU regression must cover all boundary cases",
)
require(
    "test_dhcp_optional_mtu_failure_does_not_request_route_retry();" in DHCP_TEST
    and "assert(!dhcp_wan_route_setup_retry_required(route_setup_status));" in DHCP_TEST,
    "DHCP interface regression must preserve diagnostic-only optional MTU semantics",
)
for path in ("trunk/user/rc/src/tests/dhcp_wan_interface_policy.c",):
    require(
        WAN_WORKFLOW.count('"' + path + '"') >= 2,
        "WAN push and pull_request filters must include " + path,
    )


# Static IPoE publishes wanN_err before bringing routes up. Reconcile that
# marker with the route-phase result, not the broader best-effort WAN-up result.
static_finish_start = start_wan.index("/* We are done configuration */")
static_dhcp_call = start_wan.index(
    "dhcp_status = start_udhcpc_wan(wan_ifname, unit, 0);",
    static_finish_start,
)
static_finish = start_wan[static_finish_start:static_dhcp_call]
static_finish_compact = "".join(static_finish.split())
static_route_call = static_finish_compact.index(
    "wan_up_status=wan_up_internal_with_route_status("
)
static_route_status_merge = static_finish_compact.index(
    "wan_start_status=rc_first_service_start_status(",
    static_route_call,
)
static_route_flag = static_finish_compact.index(
    "if(route_status_static_wan_error(wan_err,wan_route_status))",
    static_route_status_merge,
)
static_error_set = static_finish_compact.index(
    "vlan_result=set_wan_unit_error_status(unit,wan_err);",
    static_route_flag,
)
static_error_merge = static_finish_compact.index(
    "wan_start_status=rc_first_service_start_status(",
    static_error_set,
)
static_upnp_call = (
    "wan_upnp_status=route_status_static_wan_upnp_start_allowed("
    "wan_err,wan_route_status)?update_upnp():update_upnp_no_start();"
)
static_upnp = static_finish_compact.index(static_upnp_call)
require(
    "wan_route_status = 0" in WAN
    and "wan_up_internal_with_route_status(char *, int, int, int *);" in WAN
    and "&wan_route_status" in static_finish,
    "static IPoE must request the dedicated core route-phase result",
)
require(
    static_route_call < static_route_status_merge < static_route_flag
    < static_error_set < static_error_merge < static_upnp
    and "route_status_static_wan_upnp_start_allowed" in ROUTE_POLICY
    and "test_static_wan_upnp_start_uses_core_route_status_only" in ROUTE_TEST
    and static_upnp_call in static_finish_compact
    and "wan_upnp_status=wan_up_status==0?update_upnp():update_upnp_no_start();" not in static_finish_compact,
    "static WAN route errors must publish wanN_err and gate UPnP on core route status only",
)
require(
    "route_status_static_wan_error(wan_err, wan_route_status)" in static_finish
    and "route_status_static_wan_error(wan_err, wan_up_status)" not in static_finish,
    "static WAN error marker must exclude unrelated best-effort WAN-up failures",
)
static_error_policy = body(
    ROUTE_POLICY, "route_status_static_wan_error("
)
require(
    "configuration_error != 0 || route_status != 0" in static_error_policy,
    "static WAN route error policy must preserve config errors and include route errors",
)
require(
    "test_static_wan_error_flag_tracks_core_route_phase_only" in ROUTE_TEST
    and "test_static_wan_error_flag_tracks_core_route_phase_only();" in ROUTE_TEST,
    "static WAN route/error-flag regression must compile and run",
)
for path in (
    "trunk/user/rc/src/route_status_policy.h",
    "trunk/user/rc/src/tests/route_status_policy.c",
    "scripts/check_wan_initial_mtu_status.py",
):
    require(
        WAN_WORKFLOW.count('"' + path + '"') >= 2,
        "WAN push and pull_request filters must include " + path,
    )

print("WAN required and optional MTU policy: PASS")
