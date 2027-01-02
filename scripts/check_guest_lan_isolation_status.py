#!/usr/bin/env python3
"""Verify guest-LAN isolation command results reach boot, Wi-Fi and PID-1 callers."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RC = ROOT / "trunk/user/rc/src"

wifi = (RC / "net_wifi.c").read_text()
lan = (RC / "net_lan.c").read_text()
rc_source = (RC / "rc.c").read_text()
rc_header = (RC / "rc.h").read_text()
policy = (RC / "wireless_guest_isolation_policy.h").read_text()
radio_policy = (RC / "wireless_radio_policy.h").read_text()
regression = (RC / "tests/wireless_guest_isolation_policy.c").read_text()
bridge_policy = (RC / "bridge_init_policy.h").read_text()
bridge_regression = (RC / "tests/bridge_init_policy.c").read_text()
bridge_root = ROOT / "trunk/linux-4.4.x/net/bridge"
bridge_input = (bridge_root / "br_input.c").read_text()
bridge_private = (bridge_root / "br_private.h").read_text()
bridge_if = (bridge_root / "br_if.c").read_text()
bridge_sysfs_if = (bridge_root / "br_sysfs_if.c").read_text()
firewall_source = (RC / "firewall_ex.c").read_text()


def function_body(source, signature, last=False):
    start = source.rfind(signature) if last else source.find(signature)
    if start < 0:
        raise AssertionError("missing function: " + signature)
    brace = source.find("{", start + len(signature))
    if brace < 0:
        raise AssertionError("missing function body: " + signature)
    depth = 0
    state = "code"
    index = brace
    while index < len(source):
        char = source[index]
        nxt = source[index + 1] if index + 1 < len(source) else ""
        if state == "code":
            if char == "/" and nxt == "*":
                state = "block"
                index += 1
            elif char == "/" and nxt == "/":
                state = "line"
                index += 1
            elif char == '"':
                state = "string"
            elif char == "'":
                state = "char"
            elif char == "{":
                depth += 1
            elif char == "}":
                depth -= 1
                if depth == 0:
                    return source[brace + 1:index]
        elif state in ("string", "char"):
            if char == "\\":
                index += 1
            elif (state == "string" and char == '"') or (state == "char" and char == "'"):
                state = "code"
        elif state == "block" and char == "*" and nxt == "/":
            state = "code"
            index += 1
        elif state == "line" and char == "\n":
            state = "code"
        index += 1
    raise AssertionError("unterminated function: " + signature)


assert '#include "wireless_guest_isolation_policy.h"' in wifi
assert "int restart_guest_lan_isolation(void);" in rc_header
assert "void restart_guest_lan_isolation(void);" not in rc_header

record = function_body(wifi, "static void\nwireless_guest_isolation_record(", last=True)
assert "wireless_guest_isolation_status_record(status, operation, operation_status);" in record
assert record.index("wireless_guest_isolation_status_record(") < record.index("logmessage(")
assert "errno = status->first_errno > 0 ? status->first_errno : EIO;" in record
status_result = function_body(policy, "wireless_guest_isolation_status_result(")
assert "errno = status && status->first_errno > 0 ?" in status_result
assert "status->first_errno = wireless_guest_isolation_status_operation_errno(" in policy
assert "operation_status > 255" in policy
for token in ("first_errno == EACCES", "errno == EACCES",
              "status.first_errno == EIO", "errno == EIO"):
    assert token in regression
filter_body = function_body(wifi, "static void\nebtables_filter_guest_ap(")
filter_compact = "".join(filter_body.split())
filter_commands = filter_compact.count("doSystem(")
assert filter_commands == filter_compact.count("errno=0;operation_status=doSystem(")
assert filter_commands == filter_compact.count("wireless_guest_isolation_record(")
assert "WIRELESS_GUEST_IPV6_ICMP_ROUTER_SOLICITATION" in filter_body
assert "WIRELESS_GUEST_IPV6_ICMP_NEIGHBOR_SOLICITATION" in filter_body
assert "WIRELESS_GUEST_IPV6_ICMP_NEIGHBOR_ADVERTISEMENT" in filter_body
assert "wireless_guest_isolation_ipv6_control_type_allowed(icmp_type)" in filter_body
assert '"ebtables -A %s -i %s -p IPv6 --ip6-proto %d --ip6-icmp-type %d -j %s"' in filter_body
assert '"ebtables -A %s -i %s -p IPv6 -j %s"' in filter_body
assert '"drop other guest IPv6 INPUT traffic"' in filter_body
assert "if (!i_need_dhcp)" in filter_body
assert "wireless_guest_isolation_ipv6_control_type_allowed" in policy
assert "test_guest_ipv6_input_allows_only_neighbor_and_router_discovery" in regression
ipv6_allow_pos = filter_body.index("wireless_guest_isolation_ipv6_control_type_allowed(icmp_type)")
ipv6_drop_pos = filter_body.index('"drop other guest IPv6 INPUT traffic"')
fallback_drop_pos = filter_body.index('"add guest INPUT drop"')
assert ipv6_allow_pos < ipv6_drop_pos < fallback_drop_pos
assert filter_body.index("WIRELESS_GUEST_IPV6_ICMP_ROUTER_SOLICITATION") < ipv6_allow_pos
# Every supported board must ship both the kernel ebtables IPv6 matcher and
# the userspace matcher plugin before the IPv6 guest INPUT rules are enabled.
boards_root = ROOT / "trunk/configs/boards"
templates_root = ROOT / "trunk/configs/templates"
board_dirs = sorted(path for path in boards_root.iterdir() if path.is_dir())
assert board_dirs, "no supported board configurations found"
for board_dir in board_dirs:
    kernel_config = (board_dir / "kernel-4.4.x.config").read_text()
    firmware_config = (templates_root / (board_dir.name + ".config")).read_text()
    assert "CONFIG_IPV6=y" in kernel_config, board_dir.name
    assert "CONFIG_BRIDGE_EBT_IP6=m" in kernel_config, board_dir.name
    assert "CONFIG_FIRMWARE_ENABLE_IPV6=y" in firmware_config, board_dir.name
    assert "CONFIG_NETFILTER_XT_MATCH_MARK=y" in kernel_config, board_dir.name
ebtables_extensions = (
    ROOT / "trunk/user/ebtables/ebtables-2.0.10-4/extensions/Makefile"
).read_text()
assert "EXT_FUNC+=standard ip pkttype ip6" in ebtables_extensions

iptables_root = ROOT / "trunk/user/iptables/iptables-1.8.7"
iptables_mark_match = (iptables_root / "extensions/libxt_mark.c").read_text()
iptables_extension_makefile = (iptables_root / "extensions/GNUmakefile.in").read_text()
iptables_configure = (iptables_root / "configure.ac").read_text()
iptables_package_makefile = (ROOT / "trunk/user/iptables/Makefile").read_text()
assert '.name          = "mark"' in iptables_mark_match
# The IPv4/IPv6 -m mark rules need the libxt_mark matcher in the shipped
# iptables binary. It is built from the libxt_ wildcard list; the mark
# blacklist in configure.ac applies only to libebt_ (ebtables) modules.
assert "pfx_build_mod := $(patsubst ${srcdir}/libxt_%.c,%,$(sort $(wildcard ${srcdir}/libxt_*.c)))" in iptables_extension_makefile
assert "pfx_build_mod := $(filter-out @blacklist_modules@ @blacklist_x_modules@,${pfx_build_mod})" in iptables_extension_makefile
assert "initext_func  := $(addprefix xt_,${pfx_build_mod})" in iptables_extension_makefile
assert 'blacklist_x_modules=""' in iptables_configure
xtables_blacklist_lines = [
    line.strip() for line in iptables_configure.splitlines()
    if line.strip().startswith("blacklist_modules=")
]
assert xtables_blacklist_lines and all(
    "mark" not in line.split("=", 1)[1].lower()
    for line in xtables_blacklist_lines
)
assert "--enable-static" in iptables_package_makefile
assert "--disable-shared" in iptables_package_makefile

# Isolated guest ingress must reach router services/WAN but never leak into
# non-isolated bridge ports or be routed back onto the LAN bridge.
assert "#define BR_GUEST_ISOLATION_MARK 0x80000000U" in bridge_private
bridge_input_body = function_body(bridge_input, "int br_handle_frame_finish(")
isolate_branch = bridge_input_body.index("else if (p->flags & BR_ISOLATE_MODE)")
mark_position = bridge_input_body.index("skb->mark |= BR_GUEST_ISOLATION_MARK;", isolate_branch)
broadcast_position = bridge_input_body.index("else if (is_broadcast_ether_addr(dest))")
multicast_position = bridge_input_body.index("else if (is_multicast_ether_addr(dest))")
assert isolate_branch < mark_position < broadcast_position < multicast_position
assert bridge_input_body.index("skb2 = skb;", isolate_branch) < mark_position
assert bridge_input_body.index("skb = NULL;", mark_position) > mark_position
assert "(p->flags & BR_ISOLATE_MODE) ||" not in bridge_input_body

ipv4_filter_body = function_body(firewall_source, "static int\nipt_filter_rules(")
ipv6_filter_body = function_body(firewall_source, "static int\nip6t_filter_rules(")
ipv4_input_start = ipv4_filter_body.index('dtype = "INPUT";')
ipv4_forward_start = ipv4_filter_body.index('dtype = "FORWARD";')
ipv6_input_start = ipv6_filter_body.index('dtype = "INPUT";')
ipv6_forward_start = ipv6_filter_body.index('dtype = "FORWARD";')
ipv4_input_body = ipv4_filter_body[ipv4_input_start:ipv4_forward_start]
ipv6_input_body = ipv6_filter_body[ipv6_input_start:ipv6_forward_start]
for input_body in (ipv4_input_body, ipv6_input_body):
    guest_input_drop = input_body.index("-m mark --mark 0x80000000/0x80000000 -j %s")
    established_accept = input_body.index('"ESTABLISHED,RELATED"')
    assert guest_input_drop < established_accept
    assert "-A %s -i %s -m mark --mark 0x80000000/0x80000000 -j %s" in input_body
    assert input_body.index("-p udp --dport %d -j %s") < guest_input_drop
    assert input_body.index("-p tcp --dport %d -j %s") < guest_input_drop
assert "-p udp --sport %d --dport %d -j %s" in ipv4_input_body
assert "-p udp --sport %d --dport %d -j %s" in ipv6_input_body
for icmp_type in (133, 135, 136):
    assert f'58, {icmp_type}, "ACCEPT"' in ipv6_input_body

for filter_body in (ipv4_filter_body, ipv6_filter_body):
    forward_start = filter_body.index('dtype = "FORWARD";')
    mark_rule_pos = filter_body.index(
        "-m mark --mark 0x80000000/0x80000000 -o %s -j %s",
        forward_start
    )
    bridge_accept = filter_body.find('dtype, lan_if, lan_if, "ACCEPT");', forward_start)
    established_accept = filter_body.index('"ESTABLISHED,RELATED"', forward_start)
    assert mark_rule_pos > forward_start
    assert mark_rule_pos < established_accept
    if bridge_accept >= 0:
        assert mark_rule_pos < bridge_accept
isolation_body = function_body(wifi, "int\nrestart_guest_lan_isolation(void)")
for token in (
    'operation_status = brport_set_param_int(wl_ifname_guest, "isolate_mode", bp_isolate);',
    'wireless_guest_isolation_record(&status, "set 5GHz guest bridge isolate_mode"',
    'operation_status = brport_set_param_int(rt_ifname_guest, "isolate_mode", bp_isolate);',
    'wireless_guest_isolation_record(&status, "set 2.4GHz/iNIC guest bridge isolate_mode"',
    'wireless_guest_isolation_record(&status, "load ebtables filter module"',
    'wireless_guest_isolation_record(&status, "flush ebtables rules before guest isolation"',
    'wireless_guest_isolation_record(&status, "delete ebtables user chains before guest isolation"',
    'wireless_guest_isolation_record(&status, "flush ebtables rules while disabling guest isolation"',
    'wireless_guest_isolation_record(&status, "delete ebtables user chains while disabling guest isolation"',
    'wireless_guest_isolation_record(&status, "unload ebt_ip6 after clearing guest isolation"',
    'wireless_guest_isolation_record(&status, "unload ebt_ip after clearing guest isolation"',
    'wireless_guest_isolation_record(&status, "unload ebtables filter after clearing guest isolation"',
    'wireless_guest_isolation_record(&status, "unload ebtables after clearing guest isolation"',
):
    assert token in isolation_body, token
assert "if (cleanup_status == 0)" in isolation_body
assert "wireless_guest_isolation_ebtables_rollback_required(" in isolation_body
assert "ebtables_failures_before = status.failure_count;" in isolation_body
ebtables_baseline = isolation_body.index("ebtables_failures_before = status.failure_count;")
ebtables_module_load = isolation_body.index('(void)module_smart_load("ebtable_filter", NULL);')
ebtables_rollback = isolation_body.index("wireless_guest_isolation_ebtables_rollback_required(")
assert ebtables_baseline < ebtables_module_load < ebtables_rollback
assert 'wireless_guest_ap_rollback(IFNAME_5G_GUEST, IFNAME_5G_GUEST, NULL, &status);' in isolation_body
assert 'wireless_guest_ap_rollback(wireless_guest_rt_interface_ifname(),' in isolation_body
assert 'taking configured guest APs offline' in isolation_body
assert 'is_need_ebtables |= 0x10;' in isolation_body
assert 'is_need_ebtables |= 0x01;' in isolation_body
assert 'is_module_loaded("ebtables")' not in isolation_body
assert '(void)module_smart_load("ebtable_filter", NULL);' in isolation_body
isolation_compact = "".join(isolation_body.split())
isolation_commands = isolation_compact.count("doSystem(")
assert isolation_commands == isolation_compact.count("errno=0;operation_status=doSystem(")
assert (
    'errno=0;(void)module_smart_load("ebtable_filter",NULL);'
    'errno=0;ebtables_module_status=is_module_loaded_status("ebtable_filter");'
) in isolation_compact
assert 'errno=0;ebtables_module_status=is_module_loaded_status("ebtables");' in isolation_compact
for module in ("ebt_ip6", "ebt_ip", "ebtable_filter", "ebtables"):
    call = (
        "operation_status=wireless_guest_isolation_module_unload_status("
        f'module_smart_unload("{module}",0));'
    )
    assert call in isolation_compact, module
    call_pos = isolation_compact.index(call)
    errno_pos = isolation_compact.rfind("errno=0;", 0, call_pos)
    assert errno_pos >= 0 and call_pos - errno_pos < 32, module
enable_load_pos = isolation_body.index('(void)module_smart_load("ebtable_filter", NULL);')
enable_probe_pos = isolation_body.index('ebtables_module_status = is_module_loaded_status("ebtable_filter");')
enable_error_pos = isolation_body.index("wireless_guest_isolation_module_presence_error(ebtables_module_status)", enable_probe_pos)
enable_record_pos = isolation_body.index('"load ebtables filter module"', enable_error_pos)
enable_guard_pos = isolation_body.index("if (ebtables_module_error != 0)", enable_record_pos)
enable_else_pos = isolation_body.index("} else {", enable_guard_pos)
enable_flush_pos = isolation_body.index('doSystem("ebtables %s", "-F")', enable_else_pos)
assert enable_load_pos < enable_probe_pos < enable_error_pos < enable_record_pos < enable_guard_pos < enable_else_pos < enable_flush_pos

disable_probe_pos = isolation_body.index('ebtables_module_status = is_module_loaded_status("ebtables");')
disable_action_pos = isolation_body.index("wireless_guest_isolation_ebtables_disable_action(ebtables_module_status)", disable_probe_pos)
disable_guard_pos = isolation_body.index("if (ebtables_disable_action != WIRELESS_GUEST_EBTABLES_DISABLE_NONE)", disable_action_pos)
disable_flush_pos = isolation_body.index('doSystem("ebtables %s", "-F")', disable_guard_pos)
disable_cleanup_pos = isolation_body.index("if (cleanup_status == 0)", disable_flush_pos)
unload_gate_pos = isolation_body.index(
    "if (ebtables_disable_action == WIRELESS_GUEST_EBTABLES_DISABLE_CLEANUP_AND_UNLOAD)",
    disable_cleanup_pos)
assert disable_probe_pos < disable_action_pos < disable_guard_pos < disable_flush_pos < disable_cleanup_pos < unload_gate_pos
assert "WIRELESS_GUEST_EBTABLES_DISABLE_CLEANUP_ONLY" in isolation_body
assert "inspect ebtables module state before cleanup" in isolation_body
assert "retaining ebtables modules because their loaded state is unknown" in isolation_body
assert "test_ebtables_enable_requires_confirmed_module_presence" in regression
assert "test_ebtables_disable_preserves_unknown_module_state" in regression
assert "wireless_guest_isolation_module_presence_error" in policy
assert "wireless_guest_isolation_module_unload_status" in policy
assert "test_module_unload_boolean_result_is_normalized" in regression
assert "wireless_guest_isolation_ebtables_disable_action" in policy
assert "wireless_guest_isolation_nvram_flag_status" in policy
assert "test_guest_isolation_nvram_flags_fail_closed_and_keep_legacy_truthiness" in regression
assert "return wireless_guest_isolation_status_result(&status);" in isolation_body
assert "wireless_guest_isolation_config_snapshot_status(" in isolation_body
assert "int is_ap_mode = get_ap_mode();" not in isolation_body
assert "guest isolation policy is unknown; taking all guest APs offline" in isolation_body
snapshot_call = isolation_body.index("wireless_guest_isolation_config_snapshot_status(")
snapshot_error = isolation_body.index("if (snapshot_status != 0)", snapshot_call)
snapshot_rollback = isolation_body.index(
    "wireless_guest_isolation_fail_closed_rollback(&status)", snapshot_error
)
snapshot_restore_errno = isolation_body.index(
    "rc_service_lifecycle_restore_errno(snapshot_status);", snapshot_rollback
)
snapshot_return = isolation_body.index(
    "return wireless_guest_isolation_status_result(&status);", snapshot_restore_errno
)
first_side_effect = isolation_body.index("wireless_guest_interface_state_checked(")
assert snapshot_call < snapshot_error < snapshot_rollback < snapshot_restore_errno < snapshot_return < first_side_effect

isolation_compact = "".join(isolation_body.split())
assert "wireless_nvram_get_int_status(" not in isolation_body
assert "wireless_guest_isolation_config_snapshot_status(" in policy
for key in ('"wan_route_x"', '"wl_guest_lan_isolate"', '"rt_guest_lan_isolate"'):
    assert key in policy
assert "wireless_guest_isolation_snapshot_read_status(" in policy
assert "wireless_guest_isolation_nvram_flag_status(" in isolation_body
for signature, required in (
    ("wireless_guest_isolation_snapshot_begin(", "nvram_transaction_begin("),
    ("wireless_guest_isolation_snapshot_get(", "nvram_transaction_get("),
    ("wireless_guest_isolation_snapshot_end(", "nvram_transaction_end("),
    ("wireless_guest_isolation_snapshot_parse_mode(", "rc_ap_mode_read_status("),
    ("wireless_guest_isolation_snapshot_parse_flag(", "rc_wan_nvram_read_int_status("),
):
    adapter_body = function_body(wifi, "static int\n" + signature)
    assert required in adapter_body, (signature, required)
for test_name in (
    "test_guest_isolation_snapshot_reads_one_generation",
    "test_guest_isolation_snapshot_releases_lock_on_read_failure",
    "test_guest_isolation_snapshot_rejects_malformed_read_and_close_failure",
    "test_guest_isolation_snapshot_begin_failure_does_not_read_or_close",
):
    assert test_name in regression
dhcp_state_read = "dhcp_read_status = is_dhcpd_enabled_status(1, &configured_dhcp_enabled);"
dhcp_state_normalize = "dhcp_read_status = wireless_guest_isolation_nvram_flag_status("
dhcp_state_record = '"read AP DHCP server state for guest isolation"'
dhcp_state_fail_closed = "guest isolation uses drop-all INPUT policy because AP DHCP server state cannot be read"
assert dhcp_state_read in isolation_body
assert dhcp_state_normalize in isolation_body
assert dhcp_state_record in isolation_body
assert dhcp_state_fail_closed in isolation_body
assert "is_dhcpd_enabled(1)" not in isolation_body
dhcp_read_pos = isolation_body.index(dhcp_state_read)
dhcp_normalize_pos = isolation_body.index(dhcp_state_normalize, dhcp_read_pos)
dhcp_record_pos = isolation_body.index(dhcp_state_record, dhcp_normalize_pos)
dhcp_fallback_pos = isolation_body.index(dhcp_state_fail_closed, dhcp_record_pos)
dhcp_ebtables_first_pos = isolation_body.index("ebtables_filter_guest_ap(", dhcp_fallback_pos)
ebtables_baseline_pos = isolation_body.index("ebtables_failures_before = status.failure_count;")
ebtables_rollback_pos = isolation_body.index("wireless_guest_isolation_ebtables_rollback_required(")
assert ebtables_baseline_pos < dhcp_read_pos < dhcp_normalize_pos < dhcp_record_pos < dhcp_fallback_pos < dhcp_ebtables_first_pos < ebtables_rollback_pos
assert "if (dhcp_read_status != 0)" in isolation_body
assert "i_need_dhcp = 0;" in isolation_body
assert 'nvram_wlan_get_int(1,"guest_lan_isolate")' not in isolation_compact
assert 'nvram_wlan_get_int(0,"guest_lan_isolate")' not in isolation_compact
snapshot_keys = (
    '"wan_route_x"', '"wl_guest_lan_isolate"', '"rt_guest_lan_isolate"'
)
for key in snapshot_keys:
    assert key in policy
assert policy.index(snapshot_keys[0]) < policy.index(snapshot_keys[1]) < policy.index(snapshot_keys[2])
assert isolation_body.count("wireless_guest_interface_state_checked(") == 3
assert "is_interface_up(" not in isolation_body
for diagnostic in (
    "inspect 5GHz guest AP state for LAN isolation",
    "inspect 2.4GHz guest AP state for LAN isolation",
    "inspect 2.4GHz/iNIC guest bridge port state",
):
    assert diagnostic in isolation_body
assert "failed_operations=%u" in isolation_body

for signature, finish_label in (
    ("int\ncontrol_guest_wl(int guest_on, int manual)", "finish_wl"),
    ("int\ncontrol_guest_rt(int guest_on, int manual)", "finish_rt"),
):
    body = function_body(wifi, signature)
    assert "wireless_guest_bridge_membership_record(&control_status," in body
    assert "br_add_del_if(" not in body
    assert "wireless_guest_isolation_status_record(&control_status" in body
    assert "restart_guest_lan_isolation()" in body
    assert "rollback_candidate = 1;" in body
    assert body.count("wireless_guest_activation_unknown_requires_rollback(guest_on, state_status)") == 2
    assert "rollback_on_unknown = 1;" in body
    body_compact = "".join(body.split())
    shared_failure = "wireless_guest_shared_isolation_failure_requires_global_rollback(isolation_status)"
    global_rollback = "(void)wireless_guest_restart_fail_closed(isolation_status);"
    rollback_failure = (
        "wireless_guest_rollback_failure_requires_global_rollback("
        "rollback_failures_before,control_status.failure_count)"
    )
    local_rollback_guard = (
        "elseif(control_status.first_status!=0&&"
        "(!guest_on||rollback_candidate||rollback_on_unknown)){"
    )
    local_escalation_global = "(void)wireless_guest_restart_fail_closed(control_status.first_status);"
    assert body_compact.count(shared_failure) == 2, f"{signature}: both shared-isolation passes must trigger global rollback"
    assert body_compact.count(global_rollback) == 2, f"{signature}: both shared-isolation failures must fail closed globally"
    assert "rollback_on_isolation_failure" not in body
    assert "wireless_guest_activation_isolation_failure_requires_rollback" not in body
    first_shared_failure = body_compact.index("if(" + shared_failure + "){")
    first_global_rollback = body_compact.index(global_rollback, first_shared_failure)
    local_guard_pos = body_compact.index(local_rollback_guard, first_global_rollback)
    rollback_baseline_pos = body_compact.index(
        "rollback_failures_before=control_status.failure_count;", local_guard_pos)
    local_rollback_pos = body_compact.index(
        "wireless_guest_ap_rollback(ifname_ap,bridge_ifname,NULL,&control_status);",
        rollback_baseline_pos)
    second_isolation = body_compact.index(
        "isolation_status=restart_guest_lan_isolation();", local_rollback_pos)
    local_escalation_pos = body_compact.index("if(" + rollback_failure + ")", second_isolation)
    local_escalation_global_pos = body_compact.index(local_escalation_global, local_escalation_pos)
    second_shared_failure = body_compact.index(
        "elseif(" + shared_failure + ")", local_escalation_global_pos)
    second_global_rollback = body_compact.index(global_rollback, second_shared_failure)
    assert first_shared_failure < first_global_rollback < local_guard_pos
    assert local_guard_pos < rollback_baseline_pos < local_rollback_pos
    assert local_rollback_pos < second_isolation < local_escalation_pos
    assert local_escalation_pos < local_escalation_global_pos < second_shared_failure < second_global_rollback
    assert "wireless_guest_ap_rollback(ifname_ap, bridge_ifname, NULL, &control_status);" in body
    assert "wireless_guest_isolation_control_result(is_ap_changed, &control_status)" in body
    down_call = "down_status = wif_control(ifname_ap, 0);"
    down_pos = body.index(down_call)
    down_record = body.index("wireless_guest_isolation_record(&control_status", down_pos)
    detach_pos = body.index("wireless_guest_bridge_membership_record(&control_status,", down_record)
    assert down_pos < down_record < detach_pos
    assert "if (!wif_control_success(ifname_ap, 0))" not in body
    assert "goto " + finish_label + ";" not in body[down_record:detach_pos]

guest_bridge_record = function_body(
    wifi, "static int\nwireless_guest_bridge_membership_record("
)
guest_bridge_record_compact = "".join(guest_bridge_record.split())
guest_bridge_record_order = (
    "errno=0;",
    "operation_status=br_add_del_if(IFNAME_BR,ifname,is_add);",
    "operation_errno=errno;",
    "status_code=wireless_radio_bridge_membership_operation_status(is_add,operation_status,operation_errno);",
    "wireless_guest_isolation_record(status,operation,status_code);",
    "errno=status_code!=0?-status_code:0;",
)
assert all(marker in guest_bridge_record_compact for marker in guest_bridge_record_order)
assert [guest_bridge_record_compact.index(marker) for marker in guest_bridge_record_order] == sorted(
    guest_bridge_record_compact.index(marker) for marker in guest_bridge_record_order
)
assert "test_guest_bridge_membership_preserves_syscall_errno" in regression

bring_down = function_body(wifi, "wireless_guest_rollback_bring_down(void *context)")
bring_down_compact = "".join(bring_down.split())
verify_down = function_body(wifi, "wireless_guest_rollback_verify_down(void *context)")
assert "wireless_guest_rollback_should_request_down(status, is_up)" in bring_down
rollback_down_order = (
    "errno=0;",
    "operation_status=wif_control(rollback->ifname_ap,0);",
    "operation_errno=errno;",
    "rollback_status=wireless_radio_interface_rollback_down_status(status,operation_status,operation_errno);",
    "if(rollback_status!=0)errno=-rollback_status;",
)
assert all(marker in bring_down_compact for marker in rollback_down_order)
assert [bring_down_compact.index(marker) for marker in rollback_down_order] == sorted(
    bring_down_compact.index(marker) for marker in rollback_down_order
)
assert "wif_control_success(rollback->ifname_ap, 0)" not in bring_down
assert "wireless_guest_interface_state_checked(rollback->ifname_ap," in bring_down
assert "wireless_guest_interface_state_checked(rollback->ifname_ap," in verify_down
assert "wireless_radio_interface_rollback_down_status" in radio_policy
assert "test_guest_rollback_down_status_preserves_first_errno" in regression

for signature, band in (
    ("control_guest_wl(int guest_on, int manual)", "5GHz"),
    ("control_guest_rt(int guest_on, int manual)", "2.4GHz"),
):
    control = function_body(wifi, signature)
    control_compact = "".join(control.split())
    down_status_order = (
        "errno=0;",
        "down_status=wif_control(ifname_ap,0);",
        "down_errno=errno;",
        "down_status=wireless_radio_interface_rollback_down_status(state_status,down_status,down_errno);",
        f'wireless_guest_isolation_record(&control_status,"bringdown{band}guestAP",down_status);',
    )
    assert all(marker in control_compact for marker in down_status_order), band
    assert f'"bring down {band} guest AP"' in control
    assert [control_compact.index(marker) for marker in down_status_order] == sorted(
        control_compact.index(marker) for marker in down_status_order
    ), band
    assert "if(down_status==0&&guest_is_up)is_ap_changed=1;" in control_compact, band
    activation_status_order = (
        "errno=0;",
        "operation_status=wif_control(ifname_ap,1);",
        "operation_errno=errno;",
        "operation_status=wireless_radio_shutdown_operation_status(operation_status,operation_errno);",
        f'wireless_guest_isolation_record(&control_status,"bringup{band}guestAP",operation_status);',
    )
    assert all(marker in control_compact for marker in activation_status_order), band
    assert f'"bring up {band} guest AP"' in control
    assert [control_compact.index(marker) for marker in activation_status_order] == sorted(
        control_compact.index(marker) for marker in activation_status_order
    ), band
    assert "test_guest_activation_status_preserves_wif_control_errno" in regression
assert "if (status != 0)" in verify_down
assert "is_interface_up(" not in bring_down
assert "is_interface_up(" not in verify_down

checked_state = function_body(wifi, "wireless_guest_interface_state_checked(const char *ifname, int *is_up)")
assert "errno = 0;" in checked_state
assert "interface_error = errno;" in checked_state
assert "get_interface_flags(ifname)" in checked_state
assert "wireless_guest_isolation_link_state(interface_flags, interface_error," in checked_state
assert "ENODEV, IFF_UP, is_up" in checked_state

activation_snapshot = function_body(
    wifi, "wireless_guest_activation_snapshot_status_internal(")
activation_snapshot_begin = function_body(
    wifi, "wireless_guest_activation_snapshot_begin(void *context")
activation_snapshot_reader = function_body(
    wifi, "wireless_guest_activation_snapshot_read_int(void *context")
activation_snapshot_ap_mode_reader = function_body(
    wifi, "wireless_guest_activation_snapshot_read_ap_mode(void *context")
activation_snapshot_end = function_body(
    wifi, "wireless_guest_activation_snapshot_end(void *context")
assert "wireless_guest_activation_snapshot_read_extended_with(" in activation_snapshot
assert "wireless_guest_activation_snapshot_read_ap_mode" in activation_snapshot
assert "nvram_transaction_begin(" in activation_snapshot_begin
assert "wireless_apcli_snapshot_int(" in activation_snapshot_reader
assert 'nvram_transaction_get(transaction, "wan_route_x"' in activation_snapshot_ap_mode_reader
assert "rc_ap_mode_read_status(" in activation_snapshot_ap_mode_reader
assert "nvram_transaction_end(" in activation_snapshot_end

for signature, main_if in (
    ("control_guest_wl(int guest_on, int manual)", "IFNAME_5G_MAIN"),
    ("control_guest_rt(int guest_on, int manual)", "IFNAME_2G_MAIN"),
):
    control = function_body(wifi, signature)
    assert "wireless_guest_interface_state_checked(" + main_if in control
    assert "wireless_guest_interface_state_checked(ifname_ap, &guest_is_up)" in control
    # Both the main-radio and guest-VIF probes can be UNKNOWN. An enable
    # request must route either uncertainty through the fail-closed rollback.
    assert control.count(
        "wireless_guest_activation_unknown_requires_rollback(guest_on, state_status)"
    ) == 2
    assert "rollback_on_unknown = 1;" in control
    control_compact = "".join(control.split())
    assert "wireless_guest_activation_policy_rollback_required" in policy
    assert "test_guest_activation_policy_blocked_state_rolls_back" in regression
    assert "mode_x < 0 || mode_x > 4" in policy
    band = 1 if "control_guest_wl" in signature else 0
    snapshot_call = f"activation_policy_status=wireless_guest_activation_snapshot_status({band},&radio_on,&i_mode_x)"
    policy_error_gate = control_compact.index(
        "if(wireless_guest_activation_policy_rollback_required(activation_policy_status,radio_on,i_mode_x,0,0))")
    blocked_guest_probe = control_compact.index(
        "wireless_guest_interface_state_checked(ifname_ap,&guest_is_up)", policy_error_gate)
    blocked_state_gate = control_compact.index(
        "if(wireless_guest_activation_policy_rollback_required(0,radio_on,i_mode_x,state_status,guest_is_up))",
        blocked_guest_probe)
    assert snapshot_call in control_compact
    assert "wireless_nvram_get_int_status(" not in control_compact
    assert policy_error_gate < blocked_guest_probe < blocked_state_gate
    assert "test_guest_activation_radio_and_mode_share_one_snapshot" in regression
    assert "test_guest_activation_snapshot_failures_discard_partial_state" in regression
    assert "guest AP active while radio or mode disallows AP" in control
    main_down_guard = "wireless_guest_main_ap_down_requires_rollback(main_is_up,state_status,guest_is_up)"
    guest_probe_pos = control_compact.index("wireless_guest_interface_state_checked(ifname_ap,&guest_is_up)")
    main_down_pos = control_compact.index(main_down_guard)
    guest_unknown_pos = control_compact.index(
        "wireless_guest_activation_unknown_requires_rollback(guest_on,state_status)",
        main_down_pos)
    assert guest_probe_pos < main_down_pos < guest_unknown_pos
    assert "guest AP active while main AP is down" in control
    assert "-ENETDOWN" in control_compact[main_down_pos:guest_unknown_pos]
    assert "if(guest_on&&!main_is_up)" in control_compact[guest_unknown_pos:]
    control_compact = "".join(control.split())
    shared_failure = "wireless_guest_shared_isolation_failure_requires_global_rollback(isolation_status)"
    global_rollback = "(void)wireless_guest_restart_fail_closed(isolation_status);"
    assert control_compact.count(shared_failure) == 2
    assert control_compact.count(global_rollback) == 2
    assert "rollback_on_isolation_failure" not in control
    assert "wireless_guest_activation_isolation_failure_requires_rollback" not in control
    assert "if(" + shared_failure + "){" in control_compact
    assert "elseif(control_status.first_status!=0&&(!guest_on||rollback_candidate||rollback_on_unknown)){" in control_compact
    assert "rollback_failures_before=control_status.failure_count;" in control_compact
    assert "wireless_guest_rollback_failure_requires_global_rollback(rollback_failures_before,control_status.failure_count)" in control_compact
    assert "(void)wireless_guest_restart_fail_closed(control_status.first_status);" in control_compact
    assert "is_interface_up(" not in control
    assert "if (state_status != 0 || guest_is_up)" in control

rollback_helper = function_body(wifi, "static void\nwireless_guest_ap_rollback(")
assert "wireless_guest_isolation_status_rollback(status, &ops, &context)" in rollback_helper
detach = function_body(wifi, "static int\nwireless_guest_rollback_detach_bridge(void *context)")
detach_compact = "".join(detach.split())
assert "wireless_guest_rollback_detach_bridge_port(rollback->bridge_ifname)" in detach_compact
assert "wireless_guest_rollback_detach_bridge_port(rollback->alternate_bridge_ifname)" in detach_compact
detach_port = function_body(
    wifi, "static int\nwireless_guest_rollback_detach_bridge_port(const char *bridge_ifname)"
)
detach_port_compact = "".join(detach_port.split())
detach_markers = (
    "errno=0;",
    "operation_status=br_add_del_if(IFNAME_BR,bridge_ifname,0);",
    "operation_errno=errno;",
    "status=wireless_radio_bridge_membership_operation_status(0,operation_status,operation_errno);",
    "status=wireless_guest_bridge_detach_status(status);",
    "if(status!=0)errno=-status;",
)
assert all(marker in detach_port_compact for marker in detach_markers)
assert [detach_port_compact.index(marker) for marker in detach_markers] == sorted(
    detach_port_compact.index(marker) for marker in detach_markers
)
alternate_detach_pos = detach_compact.index(
    "alternate_status=wireless_guest_rollback_detach_bridge_port(rollback->alternate_bridge_ifname);"
)
primary_errno_pos = detach_compact.index("errno=-status;", alternate_detach_pos)
primary_return_pos = detach_compact.index("returnstatus;", primary_errno_pos)
assert alternate_detach_pos < primary_errno_pos < primary_return_pos
assert "test_absent_guest_bridge_port_cleanup_is_idempotent" in regression
assert "test_guest_bridge_detach_preserves_syscall_errno" in regression
assert "test_failed_local_guest_rollback_escalates_globally" in regression
assert "wireless_guest_rollback_failure_requires_global_rollback" in policy
assert "wireless_guest_bridge_detach_status" in policy
rt_rollback = function_body(wifi, "static void\nwireless_guest_rt_ap_rollback(")
assert "get_ap_mode_status(&is_ap_mode)" in rt_rollback
assert "wireless_guest_rt_bridge_cleanup_mask(" in rt_rollback
assert "IFNAME_2G_GUEST" in rt_rollback and "IFNAME_INIC_GUEST_VLAN" in rt_rollback
assert "wireless_guest_rt_interface_ifname()" in rt_rollback
rt_interface = function_body(wifi, "wireless_guest_rt_interface_ifname(void)")
assert "return IFNAME_INIC_GUEST;" in rt_interface
assert "return IFNAME_2G_GUEST;" in rt_interface
boot_rollback = function_body(wifi, "wireless_guest_init_bridge_fail_closed(int rt_guest_was_up,")
assert boot_rollback.count("wireless_guest_bridge_startup_rollback_candidate(") == 2
assert "guest_isolation_failed" in boot_rollback
assert "if (!startup_failed || (!rollback_rt && !rollback_wl))" in boot_rollback
assert "rt_guest_was_up, rt_guest_start_attempted" in boot_rollback
assert "wl_guest_was_up, wl_guest_start_attempted" in boot_rollback
restart_isolation = function_body(wifi, "int\nrestart_guest_lan_isolation(void)")
assert "const char *rt_ifname_ap = wireless_guest_rt_interface_ifname();" in restart_isolation
assert "wireless_guest_interface_state_checked(rt_ifname_ap," in restart_isolation
assert "wireless_guest_interface_state_checked(rt_ifname_guest," in restart_isolation
assert restart_isolation.index("wireless_guest_interface_state_checked(rt_ifname_ap,") < restart_isolation.index("rt_ifname_guest = IFNAME_INIC_GUEST_VLAN") < restart_isolation.index("wireless_guest_interface_state_checked(rt_ifname_guest,")
assert "wireless_guest_interface_state_checked(rt_ifname_guest," in restart_isolation.replace(
    "wireless_guest_interface_state_checked(rt_ifname_ap,", "wireless_guest_interface_state_checked(rt_ifname_guest,", 1
)
rt_control = function_body(wifi, "int\ncontrol_guest_rt(int guest_on, int manual)")
assert "const char *ifname_ap = wireless_guest_rt_interface_ifname();" in rt_control
assert "bridge_ifname = wireless_guest_rt_bridge_ifname(is_ap_mode);" in rt_control
assert "wireless_guest_activation_snapshot_status_with_ap_mode(" in rt_control
assert "if (!guest_on)" in rt_control
assert rt_control.index("wireless_guest_activation_snapshot_status_with_ap_mode(") < rt_control.index("wireless_guest_interface_state_checked(IFNAME_2G_MAIN")
assert rt_control.index("if (!guest_on)") < rt_control.index("get_ap_mode_status(&is_ap_mode)")
rt_control_compact = "".join(rt_control.split())
assert "wireless_guest_rt_bridge_cleanup_mask(" in rt_control
assert "bridge_cleanup_mask=WIRELESS_GUEST_RT_BRIDGE_CLEANUP_AP|WIRELESS_GUEST_RT_BRIDGE_CLEANUP_ROUTER;" in rt_control_compact
disable_cleanup_ap = (
    'wireless_guest_bridge_membership_record(&control_status,'
    '"detachAP-mode2.4GHzguestbridgeportfromLANbridge",IFNAME_2G_GUEST,0);'
)
disable_cleanup_router = (
    'wireless_guest_bridge_membership_record(&control_status,'
    '"detachrouter-modeiNICguestVLANfromLANbridge",IFNAME_INIC_GUEST_VLAN,0);'
)
assert disable_cleanup_ap in rt_control_compact
assert disable_cleanup_router in rt_control_compact
assert rt_control_compact.index(disable_cleanup_ap) < rt_control_compact.index(disable_cleanup_router)
assert "bridge_ifname,0);" not in rt_control_compact
dual_port_cleanup = "wireless_guest_ap_rollback(ifname_ap,IFNAME_2G_GUEST,IFNAME_INIC_GUEST_VLAN,&control_status);"
# The consolidated finish_rt rollback always covers both possible RT3352 ports.
assert rt_control_compact.count(dual_port_cleanup) == 1
assert "unsignedintrollback_failures_before;" in rt_control_compact
assert "rollback_failures_before=control_status.failure_count;" in rt_control_compact
assert (
    "wireless_guest_rollback_failure_requires_global_rollback("
    "rollback_failures_before,control_status.failure_count)"
) in rt_control_compact
assert "(void)wireless_guest_restart_fail_closed(control_status.first_status);" in rt_control_compact

mode_status_pos = rt_control.index("ap_mode_status = get_ap_mode_status(&is_ap_mode);")
mode_status_error_pos = rt_control.index(
    '"verify AP/router mode for iNIC guest bridge"', mode_status_pos)
mode_cleanup_plan_pos = rt_control.index(
    "wireless_guest_rt_bridge_cleanup_mask(", mode_status_error_pos)
mode_cleanup_fallback_pos = rt_control.index(
    "bridge_cleanup_mask =", mode_cleanup_plan_pos)
assert mode_status_pos < mode_status_error_pos < mode_cleanup_plan_pos < mode_cleanup_fallback_pos
assert "if (!guest_on)" in rt_control[mode_status_pos - 120:mode_status_pos]
assert "wireless_guest_rt_ap_rollback(&status)" in boot_rollback
assert "restart_guest_lan_isolation()" in boot_rollback
rt_bridge = function_body(wifi, "static const char *\nwireless_guest_rt_bridge_ifname(int is_ap_mode)")
assert "if (!is_ap_mode)" in rt_bridge and "IFNAME_INIC_GUEST_VLAN" in rt_bridge

restart_rollback = function_body(
    wifi, "static int\nwireless_guest_restart_fail_closed_with_context("
)
restart_rollback_wrapper = function_body(
    wifi, "static int\nwireless_guest_restart_fail_closed(int isolation_status)"
)
assert "wireless_guest_restart_isolation_rollback_mask(" in restart_rollback
assert "WIRELESS_GUEST_RESTART_ROLLBACK_5G" in restart_rollback
assert "WIRELESS_GUEST_RESTART_ROLLBACK_2G" in restart_rollback
assert "wireless_guest_restart_fail_closed_with_context(" in restart_rollback_wrapper
assert "WIRELESS_GUEST_RESTART_ROLLBACK_5G" in restart_rollback
assert "WIRELESS_GUEST_RESTART_ROLLBACK_2G" in restart_rollback
assert "wireless_guest_ap_rollback(IFNAME_5G_GUEST" in restart_rollback
assert "wireless_guest_rt_ap_rollback(&status)" in restart_rollback
assert "restart_peer" not in restart_rollback
assert "restart_guest_lan_isolation()" in restart_rollback
assert "test_wireless_restart_isolation_failure_rolls_back_all_guest_bands" in regression

for signature in ("int\nrestart_wifi_wl(int radio_on, int need_reload_conf)",
                  "int\nrestart_wifi_rt(int radio_on, int need_reload_conf)"):
    body = function_body(wifi, signature)
    assert "wireless_guest_restart_fail_closed(" in body
m2u_control = function_body(
    wifi, "static inline int\nwif_control_m2u(int is_aband, const char *wifname)")
m2u_compact = "".join(m2u_control.split())
assert "wireless_nvram_get_int_status(nvram_key, &i_m2u)" in m2u_control
assert 'is_aband ? "wl_IgmpSnEnable" : "rt_IgmpSnEnable"' in m2u_control
assert "if (read_status != 0)" in m2u_control
assert "return -read_status;" in m2u_control
assert "return brport_set_m2u(wifname, !!i_m2u);" in m2u_control
assert m2u_compact.index("wireless_nvram_get_int_status(") < m2u_compact.index("if(read_status!=0)") < m2u_compact.index("return-read_status;") < m2u_compact.index("brport_set_m2u(")
assert "nvram_wlan_get_int" not in m2u_control

for signature in ("int\nrestart_wifi_wl(int radio_on, int need_reload_conf)",
                  "int\nrestart_wifi_rt(int radio_on, int need_reload_conf)"):
    body = function_body(wifi, signature)
    compact = "".join(body.split())
    assert "isolation_status=restart_guest_lan_isolation();" in compact
    assert "intrestart_status=0;" in compact
    # The reload marker is written before guest isolation, WAN recovery and IAPP.
    # Preserve that earlier marker result on the normal completion path.
    # The final result retains the earlier reload-marker status and restores
    # its errno after the later isolation diagnostics.
    assert "result_status=wireless_radio_restart_status(restart_status,isolation_status);" in compact
    assert "returnresult_status;" in compact
    assert "if(result_status!=0)rc_service_lifecycle_restore_errno(restart_errno>0?restart_errno:EIO);" in compact
    assert "returnwireless_radio_restart_status(isolation_status,restart_status);" not in compact

init_bridge = function_body(lan, "int\ninit_bridge(int is_ap_mode, int *switch_wan_status)")
init_bridge_compact = " ".join(init_bridge.split())
guest_isolation_call = init_bridge_compact.index(
    "guest_isolation_status = restart_guest_lan_isolation();"
)
guest_isolation_normalize = init_bridge_compact.index(
    "operation_status = rc_bridge_init_guest_isolation_status( guest_isolation_status, errno);",
    guest_isolation_call,
)
guest_isolation_record = init_bridge_compact.index(
    'rc_bridge_init_record(&bridge_status, "guest LAN isolation", operation_status);',
    guest_isolation_normalize,
)
assert guest_isolation_call < guest_isolation_normalize < guest_isolation_record
assert "if (operation_status != 0) errno = operation_status;" in init_bridge_compact
assert "test_guest_isolation_aggregate_errno_is_preserved" in bridge_regression
guest_isolation_status_helper = function_body(
    bridge_policy, "rc_bridge_init_guest_isolation_status("
)
assert "if (operation_status == -EIO)" in guest_isolation_status_helper
assert "return operation_errno > 0 ? operation_errno : EIO;" in guest_isolation_status_helper
assert "if (switch_wan_status) *switch_wan_status = EIO;" in init_bridge_compact
assert "int switch_config_status = 0;" in init_bridge_compact
assert "switch_vlan_setup_status" not in init_bridge_compact
vlan_config = init_bridge_compact.index("RC_BRIDGE_CAPTURE_STATUS(operation_status, switch_config_vlan(1));")
vlan_aggregate = init_bridge_compact.index("switch_config_status = rc_first_service_start_status( switch_config_status, operation_status);", vlan_config)
vlan_record = init_bridge_compact.index('rc_bridge_init_record(&bridge_status, "switch VLAN setup", operation_status);', vlan_aggregate)
switch_aggregations = []
for switch_call in ("operation_status = switch_config_base();", "operation_status = switch_config_storm();", "operation_status = switch_config_link();"):
    call_pos = init_bridge_compact.index(switch_call)
    aggregate_pos = init_bridge_compact.index("switch_config_status = rc_first_service_start_status( switch_config_status, operation_status);", call_pos)
    switch_aggregations.append((call_pos, aggregate_pos))
    assert call_pos < aggregate_pos
phy_reconcile = init_bridge_compact.index("switch_power_status = rc_bridge_init_switch_phy_reconcile(")
wan_ready_publish = init_bridge_compact.index("*switch_wan_status = rc_bridge_init_wan_readiness_status(", phy_reconcile)
assert vlan_config < vlan_aggregate < vlan_record
assert all(vlan_record < call < aggregate < phy_reconcile for call, aggregate in switch_aggregations)
assert phy_reconcile < wan_ready_publish
assert "*switch_wan_status = rc_bridge_init_wan_readiness_status( switch_config_status, switch_power_status);" in init_bridge_compact
assert "rc_bridge_init_wan_readiness_status(ENXIO, 0) == ENXIO" in bridge_regression
assert "rc_bridge_init_wan_readiness_status" in bridge_policy
assert "test_wan_readiness_requires_confirmed_switch_isolation_and_phy" in bridge_regression
assert "rt_guest_state_status = wireless_guest_rt_guest_is_up(&rt_guest_was_up);" in init_bridge
assert "wl_guest_state_status = wireless_guest_wl_guest_is_up(&wl_guest_was_up);" in init_bridge
assert '"inspect 2.4GHz guest AP before startup"' in init_bridge
assert '"inspect 5GHz guest AP before startup"' in init_bridge
assert "if (rt_guest_state_status == 0)" in init_bridge
assert "if (wl_guest_state_status == 0)" in init_bridge
assert "rt_guest_start_attempted = rt_radio_on != 0;" in init_bridge
assert "wl_guest_start_attempted = wl_radio_on != 0;" in init_bridge
assert "rt_ap_start_status = start_wifi_ap_rt_with_mode_snapshot_and_cleanup_status(" in init_bridge
assert "wl_ap_start_status = start_wifi_ap_wl_with_mode_snapshot_and_cleanup_status(" in init_bridge
assert "start_wifi_ap_rt_with_cleanup_status(" not in init_bridge
assert "start_wifi_ap_wl_with_cleanup_status(" not in init_bridge
for cleanup_name, label in (
    ("rt_ap_cleanup_status", "2.4GHz AP startup rollback cleanup"),
    ("wl_ap_cleanup_status", "5GHz AP startup rollback cleanup"),
):
    assert f"int {cleanup_name} = 0;" in init_bridge
    assert f"if ({cleanup_name} != 0)" in init_bridge
    assert f'"{label}"' in init_bridge
    assert f'{cleanup_name});' in init_bridge
    assert "bridge_setup_status = rc_first_service_start_status(" in init_bridge
for public_name, key, internal_name in (
    ("start_wifi_ap_wl", "wl_mode_x", "start_wifi_ap_wl_internal"),
    ("start_wifi_ap_rt", "rt_mode_x", "start_wifi_ap_rt_internal"),
):
    public_body = "".join(function_body(wifi, public_name + "(int radio_on)").split())
    assert "wireless_ap_startup_mode_read_status(" in public_body
    assert f'"{key}"' in public_body
    if public_name == "start_wifi_ap_rt":
        assert "wireless_ap_startup_ap_mode_read_status(&is_ap_mode);" in public_body
        assert "returnstart_wifi_ap_rt_internal(radio_on,mode_x,is_ap_mode,NULL);" in public_body
    else:
        assert "returnstart_wifi_ap_wl_internal(radio_on,mode_x,NULL);" in public_body

    status_body = "".join(
        function_body(wifi, public_name + "_with_cleanup_status(int radio_on,").split()
    )
    assert "if(!cleanup_failure_status_out)return-EINVAL;" in status_body
    assert "*cleanup_failure_status_out=0;" in status_body
    assert "wireless_ap_startup_mode_read_status(" in status_body
    assert f'"{key}"' in status_body
    if public_name == "start_wifi_ap_rt":
        assert "wireless_ap_startup_ap_mode_read_status(&is_ap_mode);" in status_body
        assert (
            "returnstart_wifi_ap_rt_internal(radio_on,mode_x,is_ap_mode,"
            "cleanup_failure_status_out);" in status_body
        )
    else:
        assert (
            "returnstart_wifi_ap_wl_internal(radio_on,mode_x,cleanup_failure_status_out);"
            in status_body
        )

    snapshot_body = "".join(
        function_body(
            wifi, public_name + "_with_mode_snapshot_and_cleanup_status("
        ).split()
    )
    assert "if(!cleanup_failure_status_out)return-EINVAL;" in snapshot_body
    assert "*cleanup_failure_status_out=0;" in snapshot_body
    assert "wireless_ap_startup_mode_snapshot_status(" in snapshot_body
    if public_name == "start_wifi_ap_rt":
        assert "wireless_ap_startup_ap_mode_resolve(0,ap_mode_snapshot,&resolved_ap_mode);" in snapshot_body
        assert (
            "returnstart_wifi_ap_rt_internal(radio_on,mode_x,resolved_ap_mode,"
            "cleanup_failure_status_out);" in snapshot_body
        )
    else:
        assert (
            "returnstart_wifi_ap_wl_internal(radio_on,mode_x,cleanup_failure_status_out);"
            in snapshot_body
        )

wl_public = function_body(wifi, "start_wifi_ap_wl(int radio_on)")
wl_status = function_body(wifi, "start_wifi_ap_wl_with_cleanup_status(int radio_on,")
wl_snapshot = function_body(
    wifi, "start_wifi_ap_wl_with_mode_snapshot_and_cleanup_status("
)
for body in (wl_public, wl_status, wl_snapshot):
    assert "#if BOARD_HAS_5G_RADIO" in body
assert "(void)radio_on;" in wl_public and "return 0;" in wl_public
assert "(void)radio_on;" in wl_status and "return 0;" in wl_status
assert "(void)radio_on;" in wl_snapshot and "(void)mode_x;" in wl_snapshot
assert "return 0;" in wl_snapshot
assert "wireless_guest_init_bridge_fail_closed(" in init_bridge
assert "guest_isolation_status != 0" in init_bridge
assert "int guest_isolation_failed);" in rc_header
bridge_rollback = function_body(
    wifi, "int\nwireless_guest_init_bridge_fail_closed("
)
assert bridge_rollback.count("wireless_guest_bridge_startup_rollback_candidate(") == 2
rt_snapshot_pos = init_bridge.index(
    "rt_guest_state_status = wireless_guest_rt_guest_is_up(&rt_guest_was_up);")
wl_snapshot_pos = init_bridge.index(
    "wl_guest_state_status = wireless_guest_wl_guest_is_up(&wl_guest_was_up);")
rt_start_pos = init_bridge.index(
    "rt_ap_start_status = start_wifi_ap_rt_with_mode_snapshot_and_cleanup_status("
)
assert (
    "start_wifi_ap_rt_with_mode_snapshot_and_cleanup_status("
    "rt_radio_on,rt_mode_x,is_ap_mode,&rt_ap_cleanup_status)"
) in "".join(init_bridge.split())
wl_start_pos = init_bridge.index(
    "wl_ap_start_status = start_wifi_ap_wl_with_mode_snapshot_and_cleanup_status("
)
isolation_pos = init_bridge.index("guest_isolation_status = restart_guest_lan_isolation();")
rollback_pos = init_bridge.index("wireless_guest_init_bridge_fail_closed(")
assert rt_snapshot_pos < rt_start_pos < isolation_pos < rollback_pos
assert wl_snapshot_pos < wl_start_pos < isolation_pos < rollback_pos
assert init_bridge.index("guest_isolation_status != 0") > isolation_pos
init_bridge_tokens = "".join(init_bridge.split())
assert "wireless_guest_init_bridge_fail_closed(rt_guest_was_up,wl_guest_was_up,rt_guest_start_attempted,wl_guest_start_attempted,1,guest_isolation_status!=0);" in init_bridge_tokens

notification_body = function_body(rc_source, "handle_notifications(void)")
for call in (
    "control_guest_wl(guest_on, 1)",
    "control_guest_rt(guest_on, 1)",
    "control_guest_wl(1, 0)",
    "control_guest_wl(0, 0)",
    "control_guest_rt(1, 0)",
    "control_guest_rt(0, 0)",
):
    assert call + " < 0" in notification_body, call

for test_name in (
    "test_empty_and_success_status",
    "test_first_failure_and_independent_later_operations",
    "test_positive_system_wait_status_is_a_failure",
    "test_later_failures_do_not_replace_first_error",
    "test_control_result_preserves_changed_boolean_only_on_success",
    "test_fail_closed_rollback_attempts_every_step",
    "test_fail_closed_rollback_success_and_invalid_ops",
    "test_startup_rollback_tracks_only_interfaces_started_here",
    "test_bridge_startup_rollback_includes_preexisting_aps_on_isolation_failure",
    "test_unknown_guest_link_state_still_requests_down",
    "test_guest_activation_unknown_link_state_requires_rollback",
    "test_guest_vif_must_be_down_when_main_ap_is_down",
    "test_shared_guest_isolation_failure_rolls_back_all_guest_bands",
    "test_rt_guest_cleanup_always_cleans_both_bridge_candidates",
    "test_ebtables_setup_failure_requires_rollback_of_enabled_guest_aps",
    "test_unknown_ap_dhcp_state_is_reported_and_dropped",
    "test_null_status_is_fail_safe",
):
    assert test_name in regression
assert "wireless_guest_isolation_status_record" in policy
assert "wireless_guest_isolation_status_rollback" in policy
assert "wireless_guest_rollback_should_request_down" in policy
assert "wireless_guest_rt_bridge_cleanup_mask" in policy
assert "wireless_guest_isolation_ebtables_rollback_required" in policy
assert "wireless_guest_startup_rollback_candidate" in policy
assert "interface_error != absent_error" in policy


for signature, main_assignment, guest_assignment, main_ifname, guest_ifname in (
    (
        "start_wifi_ap_wl_internal(int radio_on, int mode_x,",
        "m2u_status = wif_control_m2u(1, IFNAME_5G_MAIN);",
        "m2u_status = wif_control_m2u(1, IFNAME_5G_GUEST);",
        "IFNAME_5G_MAIN",
        "IFNAME_5G_GUEST",
    ),
    (
        "start_wifi_ap_rt_internal(int radio_on, int mode_x,",
        "m2u_status = wif_control_m2u(0, IFNAME_2G_MAIN);",
        "m2u_status = wif_control_m2u(0, IFNAME_2G_GUEST);",
        "IFNAME_2G_MAIN",
        "IFNAME_2G_GUEST",
    ),
):
    startup = function_body(wifi, signature)
    compact_startup = "".join(startup.split())
    assert "".join(main_assignment.split()) in compact_startup, main_assignment
    assert "".join(guest_assignment.split()) in compact_startup, guest_assignment
    assert "wireless_radio_startup_status(all_started," in compact_startup
    m2u_normalize = (
        "m2u_status=wireless_radio_shutdown_operation_status("
        "m2u_status,operation_errno);"
    )
    m2u_restore = (
        "rc_service_lifecycle_restore_errno("
        "wireless_radio_startup_failure_errno(0,m2u_status));"
    )
    m2u_result = (
        "returnwireless_radio_startup_result_with_status(all_started,m2u_status);"
    )
    for ifname in (main_ifname, guest_ifname):
        rollback = (
            "wireless_interface_start_failure_rollback("
            f"{ifname},m2u_status,cleanup_failure_status_out);"
        )
        assert rollback in compact_startup, rollback
    assert compact_startup.count(m2u_normalize) == 2
    assert compact_startup.count(m2u_restore) == 2
    assert compact_startup.count(m2u_result) == 2

guest_events = {
    'radio2_guest_enable': 'RCN_MANUAL_WIFI_RT_GUEST_ENABLE',
    'radio2_guest_disable': 'RCN_MANUAL_WIFI_RT_GUEST_DISABLE',
    'radio5_guest_enable': 'RCN_MANUAL_WIFI_WL_GUEST_ENABLE',
    'radio5_guest_disable': 'RCN_MANUAL_WIFI_WL_GUEST_DISABLE',
}
for command, event_name in guest_events.items():
    branch = rc_source.index('!strcmp(base, "' + command + '")')
    next_branch = rc_source.find('\n\telse if ', branch)
    if next_branch < 0:
        next_branch = len(rc_source)
    command_body = rc_source[branch:next_branch]
    assert "notify_rc_status(" + event_name + ")" in command_body, command
    assert "manual_change_guest_" not in command_body, command
assert "return ret;" in function_body(rc_source, "int\nmain(int argc, char **argv)")
# AP-client radio restart must use one coherent mode/MAN/WISP snapshot and
# propagate either the snapshot cause or the dependent WAN recovery failure.
apcli_wan = function_body(wifi, "static int\ncheck_apcli_wan_reconcile(int is_5g, int radio_on, int peer_restarted,")
assert "get_apcli_wan_snapshot_with_mode_status(" in apcli_wan
assert "get_ap_mode_status(" not in apcli_wan
assert "if (ifname_status != 0)" in apcli_wan
assert "if (is_ap_mode)" in apcli_wan and "return 0;" in apcli_wan
assert '#include "wan_ifname_policy.h"' in wifi
apcli_wan_compact = "".join(apcli_wan.split())
apcli_snapshot_at = apcli_wan_compact.index(
    "get_apcli_wan_snapshot_with_mode_status(1,man_ifname_nvram,sizeof(man_ifname_nvram),&wisp_ifname,&is_ap_mode)"
)
apcli_snapshot_error_at = apcli_wan_compact.index(
    "if(ifname_status!=0)", apcli_snapshot_at
)
apcli_mode_gate_at = apcli_wan_compact.index("if(is_ap_mode)", apcli_snapshot_error_at)
apcli_manual_copy_at = apcli_wan_compact.index(
    "wan_ifname_copy(man_ifname,sizeof(man_ifname),man_ifname_nvram)",
    apcli_mode_gate_at
)
apcli_manual_copy_error_at = apcli_wan_compact.index(
    "if(ifname_status!=0)", apcli_manual_copy_at
)
apcli_restart_at = apcli_wan_compact.index("full_restart_wan()")
assert (apcli_snapshot_at < apcli_snapshot_error_at < apcli_mode_gate_at <
        apcli_manual_copy_at < apcli_manual_copy_error_at < apcli_restart_at and
        "man_ifname[0]='\\0';" in apcli_wan_compact and
        "get_man_ifname(0)" not in apcli_wan and
        "get_wan_unit_value_copy_status(" not in apcli_wan and
        "get_apcli_wisp_ifname_status(" not in apcli_wan and
        "operation_errno=wireless_restart_failure_errno(ifname_status,operation_errno);" in apcli_wan_compact and
        "rc_service_lifecycle_restore_errno(operation_errno);" in apcli_wan), (
    "AP-client restart decision must use one coherent mode/MAN/WISP snapshot and checked manual-interface identity"
)
mode_reader = function_body(wifi, "static int\nwireless_apcli_wan_snapshot_read_mode(void *context,")
assert 'nvram_transaction_get(transaction, "wan_route_x", &mode_value)' in mode_reader
assert "rc_ap_mode_read_status(api_result, saved_errno, mode_value, is_ap_mode)" in mode_reader
assert "wireless_restart_apcli_wan_snapshot_read(" in wifi
assert "status = full_restart_wan();" in apcli_wan
assert "status = try_wan_reconnect(1, 0);" in apcli_wan
assert "wireless_restart_apcli_wan_transition_action(" in apcli_wan
assert "startup_succeeded" in apcli_wan
assert "status = stop_wan();" in apcli_wan
assert "if (status != 0)" in apcli_wan and "return status;" in apcli_wan
assert "WAN recovery after %s AP-client radio restart failed" in apcli_wan
for signature, band, peer_band in (
    ("int\nrestart_wifi_wl(int radio_on, int need_reload_conf)", 1, "rt_radio_on"),
    ("int\nrestart_wifi_rt(int radio_on, int need_reload_conf)", 0, "wl_radio_on"),
):
    restart = function_body(wifi, signature)
    compact = "".join(restart.split())
    expected = f"check_apcli_wan({band},radio_on,need_reload_conf,{peer_band})"
    fallback = f"check_apcli_wan({band},radio_on,0,0)"
    assert expected in compact, expected
    assert fallback in compact, fallback
    assert "wireless_radio_restart_status(isolation_status,wan_status)" in compact
assert "test_apcli_wan_recovery_failure_is_reported" in (
    RC / "tests/wireless_radio_policy.c"
).read_text()
print("Guest-LAN bridge, ebtables and PID-1 status propagation contract: PASS")


# AP-client startup must consume all routing selectors from one checked
# NVRAM generation, and it must fail closed before touching the interface.
apcli_cleanup = function_body(wifi, "static int\nwireless_apcli_start_fail(const char *ifname, int bridge_managed,")
assert "wireless_apcli_start_cleanup_run(" in apcli_cleanup
assert apcli_cleanup.index("wireless_apcli_start_cleanup_run(") < apcli_cleanup.index(
    "if (interface_status != 0)"
) < apcli_cleanup.index("if (bridge_status != 0)")

auto_connect_helper = function_body(
    wifi,
    "wireless_apcli_configure_auto_connect(const char *ifname, int auto_connect)",
)
auto_connect_compact = "".join(auto_connect_helper.split())
assert "failed to configure APCLI auto-connect" in auto_connect_helper
assert "wireless_radio_command_error_status(wait_status,command_errno)" in auto_connect_compact
assert "command_errno = errno;" in auto_connect_helper
assert "errno = 0;" in auto_connect_helper

apcli_start_snapshot = function_body(
    wifi, "static int\nwireless_apcli_start_snapshot_status(int is_5g, int radio_on,"
)
apcli_start_snapshot_compact = "".join(apcli_start_snapshot.split())
for token in (
    "nvram_transaction_begin(&transaction)",
    "wireless_apcli_snapshot_int(&transaction,mode_key,&mode_value)",
    "wireless_apcli_snapshot_text(&transaction,ssid_key,ssid,sizeof(ssid))",
    "wireless_apcli_snapshot_binary_flag(&transaction,wisp_key,&wisp_enabled)",
    "wireless_apcli_snapshot_binary_flag(&transaction,sta_auto_key,&sta_auto_value)",
    "wireless_apcli_snapshot_text(&transaction,route_mode_key,route_mode,sizeof(route_mode))",
    "nvram_transaction_end(&transaction)",
    "wireless_apcli_start_snapshot_resolve(",
):
    assert token in apcli_start_snapshot_compact
assert "if(wisp_status==0&&check_ap_mode)" in apcli_start_snapshot_compact
assert "if(sta_auto_status==0&&wisp_enabled)" in apcli_start_snapshot_compact
assert "if(status==0&&end_status!=0)status=end_status;" in apcli_start_snapshot_compact
assert "if(mode_snapshot_valid)" in apcli_start_snapshot_compact
assert "wireless_radio_mode_x_resolve(0,mode_snapshot,&mode_value)" in apcli_start_snapshot_compact
assert "mode_snapshot_valid!=0&&mode_snapshot_valid!=1" in apcli_start_snapshot_compact

for signature, band, bridge_mode in (
    ("start_wifi_apcli_wl_internal(int radio_on, int mode_snapshot_valid,", "1", "1"),
    ("start_wifi_apcli_rt_internal(int radio_on, int mode_snapshot_valid,", "0", "bridge_managed"),
):
    body = function_body(wifi, signature)
    compact = "".join(body.split())
    snapshot_call = (
        "wireless_apcli_start_snapshot_status("
        + band + ",radio_on," + bridge_mode
        + ",mode_snapshot_valid,mode_snapshot,&i_mode_x,&ssid_configured,&is_wisp,&is_ap_mode,&sta_auto)"
    )
    assert snapshot_call in compact
    assert "wireless_nvram_get_int_status(" not in body
    assert "get_ap_mode_status(&is_ap_mode)" not in body
    assert "nvram_wlan_get_int(" not in body
    assert "wireless_apcli_start_fail(ifname_apcli," in body
    assert "if (mode_status != 0)" in body
    assert "wireless_apcli_configure_auto_connect(ifname_apcli," in compact
    assert "if(sta_auto)" in compact
    apcli_ifup_call = "operation_status=wif_control(ifname_apcli,1);"
    assert compact.index(snapshot_call) < compact.index(apcli_ifup_call)
    assert "cleanup_failure_status_out" in body

for signature, bridge_managed in (
    (
        "start_wifi_apcli_wl_internal(int radio_on, int mode_snapshot_valid,",
        "1",
    ),
    (
        "start_wifi_apcli_rt_internal(int radio_on, int mode_snapshot_valid,",
        "bridge_managed",
    ),
):
    apcli_body = function_body(wifi, signature)
    apcli_compact = "".join(apcli_body.split())
    bridge_record = (
        "bridge_attach_status=wireless_bridge_membership_record("
        "&all_started,ifname_apcli,bridge_attach_to_lan);"
    )
    bridge_failure = (
        "if(bridge_attach_status!=0)returnwireless_apcli_start_fail("
        f"ifname_apcli,{bridge_managed},bridge_attach_status,cleanup_failure_status_out);"
    )
    record_at = apcli_compact.index(bridge_record)
    failure_at = apcli_compact.index(bridge_failure, record_at)
    assert record_at < failure_at
    assert "if (!all_started)" not in apcli_body
    ifup_at = apcli_compact.index("operation_status=wif_control(ifname_apcli,1);")
    errno_at = apcli_compact.index("operation_errno=errno;", ifup_at)
    normalize_call = (
        "operation_status=wireless_radio_shutdown_operation_status("
        "operation_status,operation_errno);"
    )
    normalize_at = apcli_compact.index(normalize_call, errno_at)
    failure_gate_at = apcli_compact.index("if(operation_status!=0){", normalize_at)
    failure_call = (
        "wireless_apcli_start_fail("
        f"ifname_apcli,{bridge_managed},operation_status,cleanup_failure_status_out);"
    )
    failure_call_at = apcli_compact.index(failure_call, failure_gate_at)
    assert (
        ifup_at < errno_at < normalize_at < failure_gate_at
        < failure_call_at < record_at < failure_at
    )

# Inactive APCLI teardown must report rollback completeness separately from
# an already-failed startup aggregate, so init_bridge can still block br0.
startup_disable = function_body(
    wifi, "static int\nwireless_startup_disable_interfaces("
)
startup_disable_compact = "".join(startup_disable.split())
for token in (
    "cleanup_succeeded=wireless_radio_disable_interfaces(",
    "&context,1)",
    "context.cleanup_status=0;",
    "*all_started=wireless_radio_shutdown_status(*all_started,cleanup_succeeded);",
    "returnwireless_radio_shutdown_result_with_status(cleanup_succeeded,context.cleanup_status);",
):
    assert token in startup_disable_compact
for signature in (
    "start_wifi_apcli_wl_internal(int radio_on, int mode_snapshot_valid,",
    "start_wifi_apcli_rt_internal(int radio_on, int mode_snapshot_valid,",
):
    inactive_body = function_body(wifi, signature)
    inactive_compact = "".join(inactive_body.split())
    assert "cleanup_status=wireless_startup_disable_interfaces(" in inactive_compact
    assert "if(cleanup_status!=0&&cleanup_failure_status_out)" in inactive_compact
    assert "*cleanup_failure_status_out=cleanup_status;" in inactive_compact
assert "test_startup_cleanup_status_is_independent_of_primary_failure() ||" in (
    RC / "tests/wireless_radio_policy.c"
).read_text()

# Public APIs remain source-compatible; the LAN bridge uses the explicit
# cleanup-result wrappers so an incomplete APCLI rollback blocks bridge start.
for public_signature, delegation in (
    ("start_wifi_apcli_wl(int radio_on)", "start_wifi_apcli_wl_internal(radio_on,0,0,NULL,NULL)"),
    ("start_wifi_apcli_rt(int radio_on)", "start_wifi_apcli_rt_internal(radio_on,0,0,NULL,NULL)"),
):
    wrapper = function_body(wifi, public_signature)
    assert delegation in "".join(wrapper.split())
for public_signature, delegation in (
    ("start_wifi_apcli_wl_with_cleanup_status(int radio_on,", "start_wifi_apcli_wl_internal(radio_on,0,0,NULL,cleanup_failure_status_out)"),
    ("start_wifi_apcli_rt_with_cleanup_status(int radio_on,", "start_wifi_apcli_rt_internal(radio_on,0,0,NULL,cleanup_failure_status_out)"),
):
    wrapper = function_body(wifi, public_signature)
    wrapper_compact = "".join(wrapper.split())
    assert "if(!cleanup_failure_status_out)return-EINVAL;" in wrapper_compact
    assert delegation in wrapper_compact
# Snapshot-aware bridge wrappers forward init_bridge's checked mode selector.
for public_signature, delegation in (
    ("start_wifi_apcli_wl_with_mode_snapshot_and_cleanup_status(", "start_wifi_apcli_wl_internal(radio_on,1,mode_x,NULL,cleanup_failure_status_out)"),
    ("start_wifi_apcli_rt_with_mode_snapshot_and_cleanup_status(", "start_wifi_apcli_rt_internal(radio_on,1,mode_x,NULL,cleanup_failure_status_out)"),
):
    wrapper = function_body(wifi, public_signature)
    wrapper_compact = "".join(wrapper.split())
    assert "if(!cleanup_failure_status_out)return-EINVAL;" in wrapper_compact
    assert "*cleanup_failure_status_out=0;" in wrapper_compact
    assert delegation in wrapper_compact
    assert public_signature in rc_header

assert "test_apcli_rollback_keeps_bridge_when_interface_stop_fails" in (
    RC / "tests/wireless_radio_policy.c"
).read_text()


# WAN recovery must classify configured AP-client WISP identity from one
# checked NVRAM generation. The radio_x target is deliberately excluded:
# manual radio changes persist it before WAN reconciliation, but the selected
# WISP interface must remain identifiable so a disable stops WAN rather than
# sending full_restart_wan() back through start_wan() on that same APCLI.
apcli_snapshot_get = function_body(
    wifi, "static int\nwireless_apcli_snapshot_get("
)
assert "nvram_transaction_get(" in apcli_snapshot_get
assert "return -1;" in apcli_snapshot_get
assert "nvram_get_checked(" not in apcli_snapshot_get
for signature in (
    "static int\nwireless_apcli_snapshot_int(",
    "static int\nwireless_apcli_snapshot_text(",
):
    snapshot_reader = function_body(wifi, signature)
    assert "rc_wan_nvram_copy_value(" in snapshot_reader
apcli_band = function_body(
    wifi, "static int\nwireless_apcli_wisp_band_status("
)
assert "wireless_apcli_wisp_config_resolve(" in apcli_band
for key in (
    "rt_mode_x", "rt_sta_wisp", "rt_sta_ssid",
    "wl_mode_x", "wl_sta_wisp", "wl_sta_ssid",
):
    assert key in apcli_band
for obsolete in ("radio_key", "radio_status", "radio_enabled",
                 "rt_radio_x", "wl_radio_x"):
    assert obsolete not in apcli_band
for earlier_gate, later_read in (
    ("mode_status == 0 && (mode_x == 3 || mode_x == 4)", "wisp_key"),
    ("wisp_status == 0 && wisp_enabled", "ssid_key"),
):
    assert earlier_gate in apcli_band and later_read in apcli_band

apcli_classifier = function_body(
    wifi, "int\nget_apcli_wisp_ifname_status("
)
apcli_classifier_compact = "".join(apcli_classifier.split())
begin_pos = apcli_classifier_compact.index("nvram_transaction_begin(&transaction)")
active_snapshot_pos = apcli_classifier_compact.index("wireless_apcli_wisp_active_snapshot_status(&transaction,p_wisp_ifname)")
end_pos = apcli_classifier_compact.index("nvram_transaction_end(&transaction)")
assert begin_pos < active_snapshot_pos < end_pos
apcli_active_snapshot = function_body(
    wifi, "wireless_apcli_wisp_active_snapshot_status(struct nvram_transaction *transaction,"
)
apcli_active_snapshot_compact = "".join(apcli_active_snapshot.split())
two_ghz_pos = apcli_active_snapshot_compact.find("wireless_apcli_wisp_active_band_status(transaction,0,&is_wisp)")
five_ghz_pos = apcli_active_snapshot_compact.find("wireless_apcli_wisp_active_band_status(transaction,1,&is_wisp)")
assert two_ghz_pos >= 0 or five_ghz_pos >= 0
assert "wireless_apcli_wisp_band_status(" not in apcli_classifier
assert "test_apcli_wisp_active_resolve_preserves_radio_gate" in (
    RC / "tests/wireless_radio_policy.c"
).read_text()
assert end_pos > begin_pos
assert "gotoread_failed;" in apcli_classifier_compact
assert "if(status!=0)gotoread_failed;" in apcli_classifier_compact
assert "if(status==0)status=end_status;" in apcli_classifier_compact
assert apcli_classifier_compact.index("*p_wisp_ifname=NULL;") < begin_pos
assert "wireless_nvram_get_int_status(" not in apcli_classifier
assert "wireless_nvram_get_text_status(" not in apcli_classifier
assert "nvram_get_checked(" not in apcli_classifier
assert "test_apcli_wisp_config_resolve_preserves_staged_read_errors" in (
    RC / "tests/wireless_radio_policy.c"
).read_text()

# Router-mode bridge isolation fails closed on unknown interface state or
# a failed isolate_mode write, but does not take AP-mode or disabled guests down.
assert "wireless_guest_router_isolation_failure_requires_rollback" in policy
assert "test_router_guest_bridge_isolation_failure_rolls_back_requested_ap" in regression
router_isolation_body = function_body(wifi, "int\nrestart_guest_lan_isolation(void)")
assert router_isolation_body.count("wireless_guest_router_isolation_failure_requires_rollback(") == 5
for diagnostic in (
    '"inspect 5GHz guest AP state for LAN isolation"',
    '"inspect 2.4GHz guest AP state for LAN isolation"',
    '"inspect 2.4GHz/iNIC guest bridge port state"',
):
    diagnostic_pos = router_isolation_body.index(diagnostic)
    failure_gate_pos = router_isolation_body.index(
        "wireless_guest_router_isolation_failure_requires_rollback(", diagnostic_pos
    )
    assert diagnostic_pos < failure_gate_pos
assert "is_ap_mode, wl_guest_lan_isolate, operation_status" in router_isolation_body
assert "is_ap_mode, rt_guest_lan_isolate, operation_status" in router_isolation_body
router_rollback_pos = router_isolation_body.index(
    "if (router_wl_isolation_failed || router_rt_isolation_failed)"
)
assert router_rollback_pos < router_isolation_body.index(
    '"router guest bridge isolation failed; taking affected guest APs offline"'
)
assert "wireless_guest_ap_rollback(IFNAME_5G_GUEST, IFNAME_5G_GUEST, NULL, &status);" in router_isolation_body
assert "wireless_guest_rt_ap_rollback(&status);" in router_isolation_body
assert "wireless_guest_restart_fail_closed_with_context" not in router_isolation_body

# The bridge-port sysfs object exists before a DOWN device can enter STP
# forwarding, and store_isolate_mode has no IFF_UP precondition.
bridge_add_body = function_body(bridge_if, "int br_add_if(struct net_bridge *br, struct net_device *dev)")
assert bridge_add_body.index("br_sysfs_addif(p)") < bridge_add_body.index(
    "if (netif_running(dev) && netif_oper_up(dev)"
)
isolate_store_body = function_body(bridge_sysfs_if, "static int store_isolate_mode(")
assert "BR_ISOLATE_MODE" in isolate_store_body
assert "IFF_UP" not in isolate_store_body

assert "wireless_guest_isolation_bridge_port_status" in policy
assert "test_guest_bridge_isolation_stages_while_down" in regression
assert "operation_errno = errno;" in router_isolation_body
assert router_isolation_body.count("wireless_guest_isolation_bridge_port_status(") == 2
assert "rt_guest_ap_state_status = state_status;" in router_isolation_body

# 5GHz and 2.4GHz AP startup must complete isolation before guest UP.

guest_control = function_body(wifi, "wireless_guest_interface_control_status(")
guest_control_compact = "".join(guest_control.split())
guest_control_order = (
    "errno=0;",
    "operation_status=wif_control(ifname,is_up);",
    "operation_errno=errno;",
    "wireless_radio_shutdown_operation_status(operation_status,operation_errno);",
    "wireless_radio_interface_rollback_down_status(0,operation_status,operation_errno);",
    "if(status!=0)errno=-status;",
)
assert all(marker in guest_control_compact for marker in guest_control_order)
start_5g = function_body(wifi, "start_wifi_ap_wl_internal(int radio_on, int mode_x,")
start_5g_compact = "".join(start_5g.split())
start5_down = start_5g_compact.index("guest_control_status=wireless_guest_interface_control_status(IFNAME_5G_GUEST,0)")
start5_attach = start_5g_compact.index("wireless_bridge_membership_record(&all_started,IFNAME_5G_GUEST,1)")
start5_stage = start_5g_compact.index("restart_guest_lan_isolation()", start5_attach)
start5_up = start_5g_compact.index("guest_control_status=wireless_guest_interface_control_status(IFNAME_5G_GUEST,1)")
assert start5_down < start5_attach < start5_stage < start5_up

start_2g = function_body(
    wifi, "start_wifi_ap_rt_internal(int radio_on, int mode_x, int ap_mode_snapshot,"
)
assert "get_ap_mode_status(" not in start_2g
assert "wireless_ap_startup_ap_mode_resolve(" in start_2g
start_2g_compact = "".join(start_2g.split())
start2_down = start_2g_compact.index("guest_control_status=wireless_guest_interface_control_status(IFNAME_2G_GUEST,0)")
start2_attach = start_2g_compact.index("wireless_bridge_membership_record(&all_started,IFNAME_2G_GUEST,1)")
start2_stage = start_2g_compact.index("restart_guest_lan_isolation()", start2_attach)
start2_up = start_2g_compact.index("guest_control_status=wireless_guest_interface_control_status(IFNAME_2G_GUEST,1)")
assert start2_down < start2_attach < start2_stage < start2_up
inic_down = start_2g_compact.index("guest_control_status=wireless_guest_interface_control_status(IFNAME_INIC_GUEST,0)")
inic_vlan_attach = start_2g_compact.index("wireless_bridge_membership_record(&all_started,IFNAME_INIC_GUEST_VLAN,1)")
inic_stage = start_2g_compact.index("restart_guest_lan_isolation()", inic_vlan_attach)
inic_up = start_2g_compact.index("guest_control_status=wireless_guest_interface_control_status(IFNAME_INIC_GUEST,1)")
assert inic_down < inic_vlan_attach < inic_stage < inic_up

# Scheduler/manual activation must preflight UP VIFs and stage DOWN VIFs.
wl_control = function_body(wifi, "control_guest_wl(int guest_on, int manual)")
wl_control_compact = "".join(wl_control.split())
wl_preflight = wl_control_compact.index("if(guest_is_up){isolation_status=restart_guest_lan_isolation();")
wl_attach = wl_control_compact.index("wireless_guest_bridge_membership_record(&control_status,")
wl_stage = wl_control_compact.index("stage5GHzguestisolationbeforeAPactivation")
wl_enable = wl_control_compact.index("operation_status=wif_control(ifname_ap,1)")
assert wl_preflight < wl_attach < wl_stage < wl_enable

rt_control = function_body(wifi, "control_guest_rt(int guest_on, int manual)")
rt_control_compact = "".join(rt_control.split())
rt_preflight = rt_control_compact.index("if(guest_is_up){isolation_status=restart_guest_lan_isolation();")
rt_stage = rt_control_compact.index("stage2.4GHzguestisolationbeforeAPactivation")
rt_enable = rt_control_compact.index("operation_status=wif_control(ifname_ap,1)")
assert rt_preflight < rt_stage < rt_enable
rt_first_attach = rt_control_compact.index("wireless_guest_bridge_membership_record(&control_status,")
rt_second_attach = rt_control_compact.index("wireless_guest_bridge_membership_record(&control_status,", rt_first_attach + 1)
assert rt_first_attach < rt_stage and rt_second_attach < rt_stage


# iNIC watchdog recovery must not bypass the verified guest enable path.
inic_recovery = function_body(wifi, "check_inic_mii_rebooted(void)")
inic_recovery_compact = "".join(inic_recovery.split())
assert "status=control_guest_rt(1,1);" in inic_recovery_compact
assert "wif_control(IFNAME_INIC_GUEST,1)" not in inic_recovery_compact
assert "iNIC guest AP recovery deferred until the next health check" in inic_recovery


# A failed or unclosed coherent guest policy snapshot must roll back all
# guest APs before any interface-state query; preserve the original cause.
config_rollback = function_body(wifi, "wireless_guest_isolation_fail_closed_rollback(")
assert "wireless_guest_ap_rollback(IFNAME_5G_GUEST, IFNAME_5G_GUEST, NULL, status);" in config_rollback
assert "wireless_guest_rt_ap_rollback(status);" in config_rollback
assert "restart_guest_lan_isolation()" not in config_rollback
restart_isolation = function_body(wifi, "restart_guest_lan_isolation(void)")
snapshot_read = restart_isolation.index("wireless_guest_isolation_config_snapshot_status(")
snapshot_fail = restart_isolation.index("if (snapshot_status != 0)", snapshot_read)
snapshot_rollback = restart_isolation.index(
    "wireless_guest_isolation_fail_closed_rollback(&status)", snapshot_fail
)
snapshot_errno = restart_isolation.index(
    "rc_service_lifecycle_restore_errno(snapshot_status);", snapshot_rollback
)
snapshot_return = restart_isolation.index(
    "return wireless_guest_isolation_status_result(&status);", snapshot_errno
)
first_probe = restart_isolation.index("wireless_guest_interface_state_checked(")
assert snapshot_read < snapshot_fail < snapshot_rollback < snapshot_errno < snapshot_return < first_probe
