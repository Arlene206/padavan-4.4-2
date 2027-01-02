#!/usr/bin/env python3
"""Source contract for EINTR-safe LAN bridge and wireless-radio settle waits."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def read(path):
    return (ROOT / path).read_text(encoding="utf-8")


def function_body(source, signature):
    start = source.index(signature)
    opening = source.index("{", start + len(signature))
    depth = 0
    for pos in range(opening, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:pos]
    raise AssertionError("unterminated function: " + signature)


lan = read("trunk/user/rc/src/net_lan.c")
rc_source = read("trunk/user/rc/src/rc.c")
net = read("trunk/user/rc/src/net.c")
ralink = read("trunk/user/rc/src/ralink.c")
switch_rtl = read("trunk/user/rc/src/switch_rtl8367.c")
switch_mtk = read("trunk/user/rc/src/switch_mtk_esw.c")
services = read("trunk/user/rc/src/services_ex.c")
boot_services = read("trunk/user/rc/src/services.c")
rc_header = read("trunk/user/rc/src/rc.h")
policy = read("trunk/user/rc/src/bridge_init_policy.h")
test = read("trunk/user/rc/src/tests/bridge_init_policy.c")
bridge_config_policy = read("trunk/user/rc/src/bridge_config_policy.h")
bridge_config_test = read("trunk/user/rc/src/tests/bridge_config_policy.c")
iptv_config_ui = read("trunk/user/www/n56u_ribbon_fixed/Advanced_IPTV_Content.asp")
wait_policy = read("trunk/user/rc/src/service_wait_policy.h")
wait_test = read("trunk/user/rc/src/tests/service_wait_policy.c")
workflow = read(".github/workflows/lan-bridge-init-waits.yml")
inic_reset = function_body(lan, "switch_config_vlan_internal(int first_call, int *bridge_mode_out)")
assert "get_mlme_radio_rt()" not in inic_reset
assert 'lan_nvram_get_int_status("mlme_radio_rt", &mlme_radio_rt)' in inic_reset
assert "rc_bridge_init_inic_interface_probe_status" in inic_reset
assert "is_interface_up(IFNAME_INIC_MAIN)" not in inic_reset
probe_reset = inic_reset.index("errno = 0;")
probe = inic_reset.index("inic_interface_flags = get_interface_flags(IFNAME_INIC_MAIN);")
probe_errno = inic_reset.index("inic_interface_error = errno;", probe)
probe_gate = inic_reset.index("rc_bridge_init_inic_interface_probe_status(", probe)
probe_failure = inic_reset.index("if (status != 0)", probe_gate)
probe_return = inic_reset.index("return status;", probe_failure)
interface_up = inic_reset.index("inic_interface_flags & IFF_UP", probe_return)
radio_read = inic_reset.index(
    'lan_nvram_get_int_status("mlme_radio_rt", &mlme_radio_rt)', interface_up
)
reset_policy = inic_reset.index("rc_bridge_init_inic_isolation_reset_required", radio_read)
assert probe_reset < probe < probe_errno < probe_gate < probe_failure < probe_return < interface_up < radio_read < reset_policy
assert inic_reset.index("if (inic_isolation_reset_required)") < inic_reset.index(
    "phy_isolate_inic(0)"
)
reset_call = inic_reset.index("RC_BRIDGE_CAPTURE_STATUS(operation_status, phy_isolate_inic(0));")
reset_status = inic_reset.index("rc_bridge_init_inic_isolation_reset_status(", reset_call)
reset_failure = inic_reset.index("if (status != 0)", reset_status)
reset_errno = inic_reset.index("errno = status;", reset_failure)
reset_return = inic_reset.index("return status;", reset_errno)
assert reset_call < reset_status < reset_failure < reset_errno < reset_return
assert "required iNIC isolation reset failed" in inic_reset
assert "optional iNIC isolation reset failed" not in inic_reset
assert "return operation_status;" in inic_reset
assert "probe_errno == ENODEV || probe_errno == ENXIO" in policy
assert "return probe_errno > 0 ? probe_errno : EIO;" in policy
assert "radio_read_status != 0" in policy
inic_selector_policy = "".join(function_body(
    policy, "rc_bridge_init_inic_isolation_reset_required("
).split())
assert (
    inic_selector_policy.index("if(radio_read_status!=0)returnradio_read_status;") <
    inic_selector_policy.index(
        "if(rc_bridge_init_boolean_selector_status(radio_enabled)!=0)returnEINVAL;"
    ) <
    inic_selector_policy.index("*required=radio_enabled;")
)
assert "return reset_status > 0 ? reset_status : EIO;" in policy
for marker in (
    "test_required_inic_module_failure_blocks_bridge_up",
    "bridge_setup_status, 0, 0) == ENODEV",
    "test_inic_isolation_reset_requires_checked_mlme_state",
    "rc_bridge_init_inic_interface_probe_status(-1, EACCES) == EACCES",
    "rc_bridge_init_inic_interface_probe_status(-1, 0) == EIO",
    "rc_bridge_init_inic_isolation_reset_required(\n\t\t1, EIO, 0, &required) == EIO",
    "rc_bridge_init_inic_isolation_reset_required(\n\t\t0, EIO, 0, &required) == 0",
    "static const int invalid_radio_states[] = { -1, 2, 256, INT_MIN, INT_MAX };",
    "invalid_radio_states[i], &required) == EINVAL",
    "rc_bridge_init_inic_isolation_reset_status(1, EOPNOTSUPP) == EOPNOTSUPP",
    "rc_bridge_init_inic_isolation_reset_status(1, -1) == EIO",
    "rc_bridge_init_inic_isolation_reset_status(0, EOPNOTSUPP) == 0",
):
    assert marker in test, marker
bridge = function_body(lan, "init_bridge(int is_ap_mode, int *switch_wan_status)")
capture_macro_start = lan.index("#define RC_BRIDGE_CAPTURE_STATUS(")
assert "#undef RC_BRIDGE_CAPTURE_STATUS" not in lan
assert capture_macro_start < lan.index("int" + chr(10) + "init_bridge(", capture_macro_start)
assert capture_macro_start < lan.index("switch_config_link(void)", capture_macro_start)
capture_macro_end = lan.index("int" + chr(10) + "init_bridge(", capture_macro_start)
capture_macro = lan[capture_macro_start:capture_macro_end].replace(chr(92) + chr(10), " ")
capture_macro_compact = " ".join(capture_macro.split())
for marker in (
    "errno = 0;",
    "(status_lvalue) = (operation);",
    "rc_bridge_operation_errno = errno;",
    "(status_lvalue) = rc_bridge_init_operation_status( (status_lvalue), rc_bridge_operation_errno);",
    "if ((status_lvalue) != 0) errno = (status_lvalue);",
):
    assert marker in capture_macro_compact, marker
bridge_compact = " ".join(bridge.split())
# The WAN bridge member, switch programming and later multicast port must all
# use the selector captured before topology mutation.
startup_snapshot_read = bridge.index("lan_switch_vlan_nvram_snapshot(")
wan_member_select = bridge.index("rc_bridge_init_wan_port_uses_vlan(", startup_snapshot_read)
switch_snapshot_publish = bridge.index(
    "lan_switch_vlan_snapshot_override = vlan_config_snapshot;", wan_member_select
)
switch_vlan_call = bridge.index("switch_config_vlan(1)", switch_snapshot_publish)
assert startup_snapshot_read < wan_member_select < switch_snapshot_publish < switch_vlan_call
assert "lan_wan_bridge_mode_status(" not in bridge
switch_snapshot_apply = function_body(lan, "switch_config_vlan_internal(int first_call, int *bridge_mode_out)")
assert "if (lan_switch_vlan_snapshot_override_valid)" in switch_snapshot_apply
assert "memcpy(vlan_vid, lan_switch_vlan_snapshot_override.vlan_vid" in switch_snapshot_apply
assert "lan_switch_vlan_snapshot_override_valid = 0;" in switch_snapshot_apply
mode_publish = bridge.index("rc_bridge_init_mode_snapshot_publish(")
assert switch_vlan_call < mode_publish
startup_mode_take = function_body(lan, "start_lan(int is_ap_mode, int do_wait)")
startup_mode_take_compact = "".join(startup_mode_take.split())
mode_take = startup_mode_take_compact.index(
    "rc_bridge_init_mode_snapshot_take(&lan_startup_bridge_mode_snapshot"
)
config_call = startup_mode_take_compact.index("operation_status=config_bridge(is_ap_mode);")
assert mode_take < startup_mode_take_compact.index("if(!lan_bridge_start_allowed)") < config_call
assert "lan_bridge_config_mode_override=bridge_mode_override;" in startup_mode_take_compact
config_bridge_body = function_body(lan, "config_bridge(int is_ap_mode)")
assert "lan_bridge_config_mode_override_valid" in config_bridge_body
assert "lan_bridge_config_mode_override" in config_bridge_body
switch_reconcile = function_body(policy, "rc_bridge_init_switch_phy_reconcile(")
switch_reconcile_compact = " ".join(switch_reconcile.split())
assert "status = rc_bridge_init_switch_power_status(power_all, 1);" in switch_reconcile_compact
assert "if (status != 0)" in switch_reconcile_compact
assert "quiesce_status = rc_bridge_init_switch_power_status(power_wan, 0);" in switch_reconcile_compact
assert "*wan_quiesce_status = quiesce_status;" in switch_reconcile_compact
assert "return status;" in switch_reconcile_compact
assert "int switch_wan_quiesce_status = 0;" in bridge_compact
assert "switch_config_status, phy_ports_wan_power, phy_ports_power, &switch_wan_quiesce_status" in bridge_compact
assert 're-quiesce WAN PHY after failed switch power-up' in bridge_compact
assert "switch PHY power-up failed (status=%d) and WAN PHY re-quiesce failed (status=%d)" in bridge_compact
assert "switch PHY power-up failed (status=%d); WAN PHY was re-quiesced" in bridge_compact
assert '#include "service_wait_policy.h"' in lan
assert "sleep(" not in bridge and "usleep(" not in bridge and "nanosleep(" not in bridge
assert bridge.count("service_wait_seconds(1)") == 1
assert bridge.count("service_wait_microseconds(500000U)") == 2
assert bridge.count("rc_bridge_init_wait_status(operation_status, errno)") == 1
assert bridge_compact.count("rc_bridge_init_wait_status(radio_settle_status, errno)") == 2

lan_start = function_body(lan, "start_lan(int is_ap_mode, int do_wait)")
lan_start_compact = " ".join(lan_start.split())
bridge_up_policy = function_body(policy, "rc_bridge_init_bridge_up_allowed(")
bridge_up_block_policy = function_body(policy, "rc_bridge_init_bridge_up_block_status(")
assert "return rc_bridge_init_bridge_up_block_status( required_setup_status, wait_status) == 0;" in " ".join(bridge_up_policy.split())
assert "return required_setup_status > 0 ? required_setup_status : EIO;" in " ".join(bridge_up_block_policy.split())
assert "return wait_status > 0 ? wait_status : EIO;" in " ".join(bridge_up_block_policy.split())
assert "static int lan_bridge_start_allowed;" in lan
assert "static int lan_bridge_start_block_status = EIO;" in lan
assert "lan_bridge_start_block_status = rc_bridge_init_bridge_up_block_status_after_guest_rollback( bridge_required_status, bridge_wait_status, guest_rollback_status);" in bridge_compact
assert "bridge_wait_status = operation_status;" in bridge_compact
assert "if (bridge_wait_status == 0)" in bridge_compact
assert "guest_rollback_status = wireless_guest_init_bridge_fail_closed(" in bridge_compact
assert "lan_bridge_start_allowed = 1;" in bridge_compact
assert "if (!lan_bridge_start_allowed)" in lan_start_compact
assert "return lan_interface_start_status;" in lan_start_compact
assert lan_start_compact.index("if (!lan_bridge_start_allowed)") < lan_start_compact.index("ifconfig(lan_ifname, IFUP, lan_ipaddr, lan_netmsk)")
lan_readiness_policy = function_body(policy, "rc_lan_interface_failure_status(")
assert "if (operation_status == 0) return 0;" in " ".join(lan_readiness_policy.split())
assert "if (operation_status > 0) return operation_status;" in " ".join(lan_readiness_policy.split())
assert "return operation_errno > 0 ? operation_errno : EIO;" in " ".join(lan_readiness_policy.split())
assert "static int lan_interface_start_status = EIO;" in lan
assert "int lan_interface_readiness_status(void);" in rc_header
lan_readiness_getter = function_body(lan, "lan_interface_readiness_status(void)")
assert "rc_lan_interface_failure_status(lan_interface_start_status, 0)" in lan_readiness_getter

# Boot must gate every daemon that binds/scans br0 on the confirmed-readiness
# contract already used by LAN restart rollback paths.
boot_start = function_body(
    boot_services,
    "start_services_once(int is_ap_mode, int *fatal_rollback_status,",
)
boot_start_compact = "".join(boot_start.split())
assert '#include "bridge_init_policy.h"' in boot_services
assert "lan_readiness_status=lan_interface_readiness_status();" in boot_start_compact
assert "lan_readiness_error=lan_readiness_status>0?lan_readiness_status:EIO;" in boot_start_compact
assert "lan_bound_services_start_allowed=rc_lan_interface_bound_services_start_allowed(lan_readiness_status);" in boot_start_compact
assert "if(!lan_bound_services_start_allowed)" in boot_start_compact
assert "start_status=rc_first_service_start_status(start_status,lan_readiness_error);" in boot_start_compact
iptv_call = boot_start_compact.index("iptv_start_status=start_iptv_proxies(IFNAME_BR);")
iptv_guard = boot_start_compact.rfind("if(lan_bound_services_start_allowed){", 0, iptv_call)
iptv_skip = boot_start_compact.index(
    "logmessage(LOGNAME,\"skippingAPIPTVproxystartupbecauseLANinterfacereadinessisnotconfirmed",
    iptv_call,
)
iptv_status = boot_start_compact.index(
    "start_status=rc_service_start_status_with_errno(start_status,iptv_start_status,iptv_start_errno);",
    iptv_call,
)
assert 0 <= iptv_guard < iptv_call < iptv_status < iptv_skip
infosvr_guarded_call = (
    "if(lan_bound_services_start_allowed){"
    "intinfosvr_start_status,infosvr_start_errno;"
    "errno=0;infosvr_start_status=start_infosvr();infosvr_start_errno=errno;"
    "start_status=rc_service_start_status_with_errno("
    "start_status,infosvr_start_status,infosvr_start_errno);}"
)
lltd_guarded_call = (
    "if(lan_bound_services_start_allowed){"
    "intlltd_start_status,lltd_start_errno;"
    "errno=0;lltd_start_status=start_lltd();lltd_start_errno=errno;"
    "start_status=rc_service_start_status_with_errno("
    "start_status,lltd_start_status,lltd_start_errno);}"
)
assert infosvr_guarded_call in boot_start_compact
assert lltd_guarded_call in boot_start_compact
assert "rc_first_service_start_status(start_status,start_infosvr())" not in boot_start_compact
assert "rc_first_service_start_status(start_status,start_lltd())" not in boot_start_compact
assert ("if(lan_bound_services_start_allowed){errno=0;"
        "networkmap_start_status=start_networkmap(1);networkmap_start_errno=errno;"
        "if(networkmap_start_status!=0)" in boot_start_compact)
assert ("start_status=rc_service_start_status_with_errno("
        "start_status,networkmap_start_status,networkmap_start_errno);" in boot_start_compact)
assert "rc_first_service_start_status(start_status,networkmap_start_status)" not in boot_start_compact

# Public lifecycle entrypoints are also used by firmware-update restoration
# and notification recovery, so each daemon launcher enforces this gate.
lan_service_guard = function_body(
    boot_services,
    "services_lan_bound_service_start_status(const char *service_name)",
)
lan_service_guard_compact = "".join(lan_service_guard.split())
assert "lan_interface_readiness_status()" in lan_service_guard_compact
assert "status=rc_lan_interface_bound_service_start_error(readiness_status);" in lan_service_guard_compact
assert "if(status==0)return0;" in lan_service_guard_compact

service_start_error = function_body(
    policy,
    "rc_lan_interface_bound_service_start_error(int readiness_status)",
)
service_start_error_compact = "".join(service_start_error.split())
assert "rc_lan_interface_bound_services_start_allowed(readiness_status)" in service_start_error_compact
assert "returnreadiness_status>0?readiness_status:EIO;" in service_start_error_compact
for signature, check, launch in (
    ("start_infosvr_enabled_unlocked(void)", 'services_lan_bound_service_start_status("infosvr")', 'eval("/usr/sbin/infosvr",IFNAME_BR)'),
    ("start_lltd_enabled_unlocked(void)", 'services_lan_bound_service_start_status("LLTD")', 'eval("/bin/lld2d",IFNAME_BR)'),
    ("start_networkmap_unlocked(int first_call)", 'services_lan_bound_service_start_status("networkmap")', 'eval("/usr/sbin/networkmap",(first_call)?"-w":"")'),
):
    launcher = function_body(boot_services, signature)
    launcher_compact = "".join(launcher.split())
    assert check in launcher_compact, signature
    assert launcher_compact.index(check) < launcher_compact.index(launch), signature
readiness_read = boot_start_compact.index("lan_readiness_status=lan_interface_readiness_status();")
for service_call in ("start_infosvr()", "start_lltd()", "start_networkmap(1)"):
    assert readiness_read < boot_start_compact.index(service_call), service_call

# Restart actions must preflight bridge readiness before stopping or signalling
# a healthy LAN-bound daemon. A disabled service may still be stopped.
for signature, service_name, stop_call in (
    ("restart_infosvr_unlocked(void)", "infosvr", "stop_status = stop_infosvr_unlocked();"),
    ("restart_lltd_unlocked(void)", "LLTD", "stop_status = stop_lltd_unlocked();"),
):
    restart_body = function_body(boot_services, signature)
    restart_compact = "".join(restart_body.split())
    readiness_branch = (
        "if(enabled){readiness_status=services_lan_bound_service_start_status(\"" +
        service_name + "\");if(readiness_status!=0)returnreadiness_status;}"
    )
    assert "readiness_status" in restart_body
    assert readiness_branch in restart_compact, signature
    assert restart_compact.index(readiness_branch) < restart_compact.index("stop_status=")

networkmap_restart = function_body(
    boot_services, "restart_networkmap_unlocked(void)"
)
networkmap_restart_compact = "".join(networkmap_restart.split())
networkmap_readiness_gate = (
    'readiness_status=services_lan_bound_service_start_status("networkmap");'
    "if(readiness_status!=0)returnreadiness_status;"
)
assert networkmap_readiness_gate in networkmap_restart_compact
assert networkmap_restart_compact.index(networkmap_readiness_gate) < networkmap_restart_compact.index(
    'process_inventory_scan("networkmap",&snapshot)'
)
assert networkmap_restart_compact.index(networkmap_readiness_gate) < networkmap_restart_compact.index(
    "networkmap_signal_snapshot(&snapshot,SIGUSR1"
)
init_bridge = function_body(lan, "init_bridge(int is_ap_mode, int *switch_wan_status)")
assert "lan_interface_start_status = EIO;" in init_bridge
assert "lan_interface_start_status = EIO;" in lan_start_compact
assert "lan_interface_start_status = rc_lan_interface_failure_status( lan_bridge_start_block_status, 0);" in lan_start_compact
identity_copy = lan_start.index("rc_wan_nvram_copy_snapshot(")
identity_failure = lan_start.index("lan_interface_start_status = rc_lan_interface_failure_status(operation_status, errno);", identity_copy)
ifup = lan_start.index("ifconfig(lan_ifname, IFUP, lan_ipaddr, lan_netmsk)")
ifup_failure = lan_start.index("if (operation_status != 0) {", ifup)
ifup_return = lan_start.index("return lan_interface_start_status;", ifup_failure)
ifup_ready = lan_start.index("lan_interface_start_status = 0;", ifup)
assert identity_copy < identity_failure < ifup < ifup_failure < ifup_return < ifup_ready
assert ifup_return < lan_start.index("start_udhcpc_lan(lan_ifname)")
assert ifup_return < lan_start.index("add_static_lan_routes(lan_ifname)")
assert ifup_return < lan_start.index("config_bridge(is_ap_mode)")

# Every full_restart_lan() restore/start path must pass through one readiness
# gate. This includes rollback branches entered before or after stop_lan().
lan_restart = function_body(lan, "full_restart_lan(void)")
lan_restart_compact = " ".join(lan_restart.split())
lan_bound_start = function_body(
    lan,
    "lan_restart_start_ready_bridge_services(int *first_status",
)
assert "lan_interface_readiness_status()" in lan_bound_start
assert "rc_lan_interface_bound_services_start_allowed(lan_readiness_status)" in lan_bound_start
lan_bound_signature = lan_bound_start.split("{", 1)[0]
for selector in ("should_start_lltd", "should_start_infosvr", "should_start_networkmap"):
    assert selector in lan_bound_signature, selector
for shadow in ("int start_lltd", "int start_infosvr", "int start_networkmap"):
    assert shadow not in lan_bound_signature, shadow
for launch in ("start_lltd()", "start_infosvr()", "start_networkmap(1)"):
    assert lan_bound_start.count(launch) == 1, launch
    assert launch not in lan_restart, launch
assert lan_restart.count("lan_restart_start_ready_bridge_services(") == 5
assert lan_restart.count("rc_service_restart_after_stop(lltd_stop_status)") == 4
assert lan_restart.count("rc_service_restart_after_stop(infosvr_stop_status)") == 4
assert lan_restart.count("rc_service_restart_after_stop(networkmap_stop_status)") == 4
assert 'lan_restart_start_ready_bridge_services( &restart_status, "normal LAN restart", 1, 1, 1);' in lan_restart_compact
assert "test_lan_interface_bound_services_require_confirmed_readiness();" in test
assert "rc_lan_interface_bound_services_start_allowed(EBUSY) == 0" in test
lan_stop = function_body(lan, "stop_lan_with_teardown_state(int is_ap_mode, int *interface_teardown_started)")
lan_stop_abi = function_body(lan, "stop_lan(int is_ap_mode)")
assert "stop_lan_with_teardown_state(is_ap_mode, NULL)" in lan_stop_abi
lan_stop_compact = " ".join(lan_stop.split())
stop_client = lan_stop_compact.index("ap_dhcp_stop_status = stop_udhcpc_lan();")
stop_readiness = lan_stop_compact.index("lan_interface_start_status = rc_lan_interface_status_after_client_stop( lan_interface_start_status, ap_dhcp_stop_status);")
assert stop_client < stop_readiness
dns_start = function_body(services, "start_dns_dhcpd_locked(int is_ap_mode)")
dns_compact = " ".join(dns_start.split())
disabled_branch = dns_start.index("if (!service_enabled)")
readiness_gate = dns_start.index("lan_interface_readiness_status()")
disabled_cleanup_end = dns_start.index('status = dnsmasq_require_absent("after configuration preparation")')
assert disabled_branch < readiness_gate < disabled_cleanup_end
assert "DNSMasq start refused because LAN bridge interface readiness is not confirmed" in dns_start
assert "dnsmasq_generated_files_snapshot_restore_preserving_primary( &static_hosts_snapshot, lan_status, \"LAN interface readiness preflight\")" in dns_compact
# The disabled-service branch may clear stale ARP state without launching DNSMasq.
# Assert the readiness gate precedes the active-start ARP mutation instead.
active_arp_clear = dns_start.index("arp_status = arpbind_clear(&previous_ethers);", readiness_gate)
assert readiness_gate < active_arp_clear < dns_start.index("arpbind_apply_ethers_snapshot(&current_ethers)")
assert readiness_gate < dns_start.index('eval("/usr/sbin/dnsmasq")')
assert '#include "bridge_init_policy.h"' in services
for marker in (
    "rc_lan_interface_failure_status(0, EIO) == 0",
    "rc_lan_interface_failure_status(EBUSY, 0) == EBUSY",
    "rc_lan_interface_failure_status(-1, EINTR) == EINTR",
    "rc_lan_interface_failure_status(-1, 0) == EIO",
    "rc_lan_interface_status_after_client_stop(0, 0) == EIO",
    "rc_lan_interface_status_after_client_stop(0, EBUSY) == 0",
    "rc_lan_interface_status_after_client_stop(EACCES, EBUSY) == EACCES",
):
    assert marker in test, marker
bridge_up_policy = function_body(policy, "rc_bridge_init_bridge_up_allowed(")
assert "return rc_bridge_init_bridge_up_block_status(" in " ".join(bridge_up_policy.split())
assert "int bridge_setup_status = 0;" in bridge
for call, operation, captured_errno in (
    ("set_interface_hwaddr(IFNAME_MAC, lan_hwaddr)", "set MAC interface address", True),
    ("ifconfig(IFNAME_MAC, IFUP, NULL, NULL)", "bring up MAC interface", True),
    ("create_vlan_iface(IFNAME_MAC, 1, -1, -1, lan_hwaddr, 1)", "create MAC VLAN1", True),
    ("create_vlan_iface(IFNAME_MAC, 1, -1, -1, lan_hwaddr, 1)", "create AP MAC VLAN1", True),
    ("init_bridge_add_bridge(IFNAME_BR)", "create LAN bridge", False),
    ("br_set_stp(IFNAME_BR, 0)", "set LAN bridge STP", True),
    ("br_set_fd(IFNAME_BR, 2)", "set LAN bridge forward delay", True),
    ("set_interface_hwaddr(IFNAME_BR, lan_hwaddr)", "set LAN bridge address", True),
    ("create_vlan_iface(IFNAME_MAC, 1, -1, -1, lan_hwaddr, 1)", "create GMAC2 VLAN1", True),
    ("br_add_del_if(IFNAME_BR, \"eth2.1\", 1)", "attach GMAC2 VLAN1", True),
    ("br_add_del_if(IFNAME_BR, IFNAME_LAN, 1)", "attach router LAN port", True),
    ("br_add_del_if(IFNAME_BR, IFNAME_LAN, 1)", "attach AP LAN port", True),
    ("br_add_del_if(IFNAME_BR, IFNAME_MAC, 1)", "attach AP MAC port", True),
    ("ifconfig(IFNAME_MAC2, IFUP, NULL, NULL)", "bring up GMAC2 secondary interface", True),
    ("br_add_del_if(IFNAME_BR, IFNAME_MAC2, 1)", "attach GMAC2 secondary interface", True),
):
    if captured_errno:
        capture = (
            "RC_BRIDGE_CAPTURE_STATUS(operation_status, " + call
            + '); rc_bridge_init_record(&bridge_status, "' + operation
            + '", operation_status); bridge_setup_status = rc_first_service_start_status(bridge_setup_status, operation_status);'
        )
    else:
        capture = (
            "operation_status = " + call
            + '; rc_bridge_init_record(&bridge_status, "' + operation
            + '", operation_status); bridge_setup_status = rc_first_service_start_status(bridge_setup_status, operation_status);'
        )
    assert capture in bridge_compact, operation

bridge_operation_status = function_body(policy, "rc_bridge_init_operation_status(")
assert "if (operation_status >= 0)" in bridge_operation_status
assert "return operation_errno > 0 ? operation_errno : EIO;" in bridge_operation_status
assert "rc_bridge_init_operation_status(-1, EACCES) == EACCES" in test
assert "rc_bridge_init_operation_status(-1, 0) == EIO" in test
assert "rc_bridge_init_operation_status(-EINVAL, EACCES) == EINVAL" in test
assert "test_switch_callback_return_abis_are_normalized();" in test

# The required iNIC MII prerequisite is intentionally wrapped in a block;
# assert its status merge independently so multiline formatting is harmless.
inic_load = bridge_compact.index(
    'operation_status = init_bridge_load_module_verified("iNIC_mii", inic_param);'
)
inic_record = bridge_compact.index(
    'rc_bridge_init_record(&bridge_status, "required iNIC MII module", operation_status);',
    inic_load,
)
inic_merge = bridge_compact.index(
    "bridge_setup_status = rc_first_service_start_status( bridge_setup_status, operation_status);",
    inic_record,
)
assert inic_load < inic_record < inic_merge

optional_capture_sites = (
    ("create_vlan_iface(IFNAME_MAC, 2, -1, -1, NULL, 0)", "create MAC VLAN2", 1),
    ("create_vlan_iface(IFNAME_MAC, INIC_GUEST_VLAN_VID, -1, -1, lan_hwaddr, 1)", "create iNIC guest VLAN", 1),
    ("gen_ralink_config_2g(1)", "prepare 2.4GHz wireless configuration", 2),
    ("gen_ralink_config_5g(1)", "prepare 5GHz wireless configuration", 2),
    ("gen_ralink_config_5g(0)", "restore 5GHz wireless configuration", 1),
    ("gen_ralink_config_2g(0)", "restore 2.4GHz wireless configuration", 1),
)
for call, operation, expected_count in optional_capture_sites:
    capture = (
        "RC_BRIDGE_CAPTURE_STATUS(operation_status, " + call
        + '); rc_bridge_init_record(&bridge_status, "' + operation
        + '", operation_status);'
    )
    assert bridge_compact.count(capture) == expected_count, operation
    assert capture + " bridge_setup_status =" not in bridge_compact

for optional_operation in (
    'rc_bridge_init_record(&bridge_status, "create MAC VLAN2", operation_status);',
    'rc_bridge_init_record(&bridge_status, "create iNIC guest VLAN", operation_status);',
    'rc_bridge_init_record(&bridge_status, "prepare 2.4GHz wireless configuration", operation_status);',
    'rc_bridge_init_record(&bridge_status, "prepare 5GHz wireless configuration", operation_status);',
    'rc_bridge_init_record(&bridge_status, "restore 5GHz wireless configuration", operation_status);',
    'rc_bridge_init_record(&bridge_status, "restore 2.4GHz wireless configuration", operation_status);',
    'rc_bridge_init_record(&bridge_status, "2.4GHz AP radio startup", rt_ap_start_status);',
):
    assert optional_operation in bridge_compact
    assert optional_operation + " bridge_setup_status =" not in bridge_compact

# These APIs intentionally retain legacy -1/errno failure behavior.
vlan_internal = function_body(net, "create_vlan_iface_internal(")
vlan_fail = vlan_internal.index("fail:")
vlan_errno_restore = vlan_internal.index("errno = saved_errno;", vlan_fail)
vlan_return = vlan_internal.index("return ret;", vlan_errno_restore)
assert vlan_errno_restore < vlan_return
vlan_public = function_body(net, "create_vlan_iface(")
assert "return create_vlan_iface_internal(" in vlan_public

ralink_generator = function_body(
    ralink, "gen_ralink_config(int is_soc_ap, int is_aband, int disable_autoscan)"
)
assert "errno = ap_mode_status;" in ralink_generator
assert "errno = auth_snapshot_status;" in ralink_generator
assert "errno = primary_status;" in ralink_generator
assert "return ralink_config_sensitive_clear_return(" in ralink_generator

bridge_operation_status = function_body(policy, "rc_bridge_init_operation_status(")
assert "if (operation_status >= 0)" in bridge_operation_status
assert "return operation_errno > 0 ? operation_errno : EIO;" in bridge_operation_status
assert "rc_bridge_init_operation_status(-1, EACCES) == EACCES" in test
assert "rc_bridge_init_operation_status(-1, 0) == EIO" in test

vlan_apply_policy = function_body(policy, "rc_bridge_vlan_topology_apply(")
assert vlan_apply_policy.count("errno = 0;") == 3
assert vlan_apply_policy.count("rc_bridge_init_operation_status(") == 3
switch_power_policy = function_body(policy, "rc_bridge_init_switch_power_status(")
assert "errno = 0;" in switch_power_policy
assert "rc_bridge_init_operation_status(status, operation_errno)" in switch_power_policy
switch_power_reconcile = function_body(policy, "rc_bridge_init_switch_phy_reconcile(")
assert switch_power_reconcile.count("rc_bridge_init_switch_power_status(") == 3

rtl_jumbo = function_body(switch_rtl, "phy_jumbo_frames(")
rtl_link = function_body(switch_rtl, "phy_set_link_port(")
mtk_link = function_body(switch_mtk, "phy_set_link_port(")
assert "return -EINVAL;" in rtl_jumbo
assert "return -EINVAL;" in rtl_link
assert "return -EINVAL;" in mtk_link

for name, signature, expected in (
    ("base", "switch_config_base(void)", (
        "phy_jumbo_frames(ether_jumbo)",
        "phy_green_ethernet(ether_green)",
        "phy_eee_lpi(ether_eee)",
    )),
    ("storm", "switch_config_storm(void)", (
        "phy_storm_unicast_unknown(controlrate_unknown_unicast)",
        "phy_storm_multicast_unknown(controlrate_unknown_multicast)",
        "phy_storm_multicast(controlrate_multicast)",
        "phy_storm_broadcast(controlrate_broadcast)",
    )),
    ("link", "switch_config_link(void)", (
        "phy_set_link_port(SWAPI_PORT_WAN, link_modes[0], flow_modes[0])",
        "phy_set_link_port(SWAPI_PORT_LAN1+i, link_modes[i+1], flow_modes[i+1])",
    )),
):
    source_body = " ".join(function_body(lan, signature).split())
    for call in expected:
        capture = "RC_BRIDGE_CAPTURE_STATUS(operation_status, " + call + ");"
        assert capture in source_body, name + ": " + call

# CPU-side VLAN2 is optional for LAN bridge bring-up, but mandatory for WAN.
# Pin the production caller wiring, not only the readiness helper's unit test.
single_mac_router_start = bridge_compact.index(
    "#if defined (USE_SINGLE_MAC) if (!is_ap_mode)"
)
single_mac_vlan2_create = bridge_compact.index(
    "RC_BRIDGE_CAPTURE_STATUS(operation_status, create_vlan_iface(IFNAME_MAC, 2, -1, -1, NULL, 0));",
    single_mac_router_start,
)
single_mac_vlan2_record = bridge_compact.index(
    'rc_bridge_init_record(&bridge_status, "create MAC VLAN2", operation_status);',
    single_mac_vlan2_create,
)
single_mac_wan_status_guard = bridge_compact.index(
    "if (switch_wan_status)", single_mac_vlan2_record
)
single_mac_wan_accumulate = bridge_compact.index(
    "*switch_wan_status = rc_bridge_init_wan_readiness_accumulate( *switch_wan_status, operation_status);",
    single_mac_wan_status_guard
)
single_mac_router_branch_end = bridge_compact.index(
    "#if defined (AP_MODE_LAN_TAGGED)", single_mac_vlan2_create
)
single_mac_vlan2_result = bridge_compact[
    single_mac_vlan2_create:single_mac_router_branch_end
]
assert (
    single_mac_vlan2_create
    < single_mac_vlan2_record
    < single_mac_wan_status_guard
    < single_mac_wan_accumulate
    < single_mac_router_branch_end
)
assert single_mac_vlan2_result.count(
    "rc_bridge_init_wan_readiness_accumulate"
) == 1
assert "bridge_setup_status" not in single_mac_vlan2_result
for marker in (
    "test_single_mac_wan_vlan_provisioning_is_part_of_wan_readiness();",
    "rc_bridge_init_wan_readiness_accumulate(0, EIO) == EIO",
    "rc_bridge_init_wan_readiness_accumulate(EACCES, EIO) == EACCES",
):
    assert marker in test, marker
assert "lan_bridge_start_block_status = rc_bridge_init_bridge_up_block_status_after_guest_rollback( bridge_required_status, bridge_wait_status, guest_rollback_status);" in bridge_compact
assert "bridge_wait_status = operation_status;" in bridge_compact
assert "if (bridge_wait_status == 0)" in bridge_compact
assert "guest_rollback_status = wireless_guest_init_bridge_fail_closed(" in bridge_compact
assert "not bringing up LAN bridge because required setup, wireless readiness or guest isolation rollback was not verified" in bridge_compact

initial_wait = bridge_compact.index("operation_status = service_wait_seconds(1);")
initial_status = bridge_compact.index("operation_status = rc_bridge_init_wait_status(operation_status, errno);", initial_wait)
initial_wait_capture = bridge_compact.index("bridge_wait_status = operation_status;", initial_status)
initial_record = bridge_compact.index('rc_bridge_init_record(&bridge_status, "wait for wireless AP startup", operation_status);', initial_wait_capture)
assert initial_wait < initial_status < initial_wait_capture < initial_record
assert "if (bridge_wait_status == 0)" in bridge_compact

five_wait = bridge_compact.index("radio_settle_status = service_wait_microseconds(500000U);")
five_status = bridge_compact.index("radio_settle_status = rc_bridge_init_wait_status(radio_settle_status, errno);", five_wait)
five_record = bridge_compact.index('rc_bridge_init_record(&bridge_status, "wait for 5GHz radio settle", radio_settle_status);', five_status)
five_down = bridge_compact.index("RC_BRIDGE_CAPTURE_STATUS(operation_status, ifconfig(IFNAME_5G_MAIN, 0, NULL, NULL));", five_record)
five_down_errno = bridge_compact.index("radio_down_errno = errno;", five_down)
five_down_record = bridge_compact.index('rc_bridge_init_record(&bridge_status, "restore 5GHz main interface down", operation_status);', five_down)
five_down_quiesce = bridge_compact.index("radio_quiesce_status = rc_bridge_init_radio_quiesce_status( radio_quiesce_status, operation_status, radio_down_errno);", five_down_record)
five_restore_gate = bridge_compact.index("if (rc_bridge_init_radio_config_restore_allowed( radio_settle_status, operation_status))", five_down_quiesce)
five_config = bridge_compact.index("gen_ralink_config_5g(0)", five_restore_gate)

two_wait = bridge_compact.index("radio_settle_status = service_wait_microseconds(500000U);", five_wait + 1)
two_status = bridge_compact.index("radio_settle_status = rc_bridge_init_wait_status(radio_settle_status, errno);", two_wait)
two_record = bridge_compact.index('rc_bridge_init_record(&bridge_status, "wait for 2.4GHz radio settle", radio_settle_status);', two_status)
two_down = bridge_compact.index("RC_BRIDGE_CAPTURE_STATUS(operation_status, ifconfig(IFNAME_2G_MAIN, 0, NULL, NULL));", two_record)
two_down_errno = bridge_compact.index("radio_down_errno = errno;", two_down)
two_down_record = bridge_compact.index('rc_bridge_init_record(&bridge_status, "restore 2.4GHz main interface down", operation_status);', two_down)
two_down_quiesce = bridge_compact.index("radio_quiesce_status = rc_bridge_init_radio_quiesce_status( radio_quiesce_status, operation_status, radio_down_errno);", two_down_record)
two_restore_gate = bridge_compact.index("if (rc_bridge_init_radio_config_restore_allowed( radio_settle_status, operation_status))", two_down_quiesce)
two_config = bridge_compact.index("gen_ralink_config_2g(0)", two_restore_gate)

guest_isolation = bridge_compact.index("guest_isolation_status = restart_guest_lan_isolation();")
guest_isolation_normalize = bridge_compact.index(
    "operation_status = rc_bridge_init_guest_isolation_status( guest_isolation_status, errno);",
    guest_isolation,
)
guest_isolation_record = bridge_compact.index(
    'rc_bridge_init_record(&bridge_status, "guest LAN isolation", operation_status);',
    guest_isolation_normalize,
)
guest_rollback = bridge_compact.index("guest_rollback_status = wireless_guest_init_bridge_fail_closed(")
bridge_required_capture = bridge_compact.index("bridge_required_status = rc_first_service_start_status( bridge_setup_status, radio_quiesce_status);")
bridge_gate_calculation = bridge_compact.index("lan_bridge_start_block_status = rc_bridge_init_bridge_up_block_status_after_guest_rollback( bridge_required_status, bridge_wait_status, guest_rollback_status);")
bridge_status_gate = bridge_compact.index("if (lan_bridge_start_block_status == 0)", bridge_gate_calculation)
bridge_up = bridge_compact.index("ifconfig(IFNAME_BR, IFUP, NULL, NULL)", bridge_status_gate)

assert initial_record < five_wait < five_status < five_record < five_down < five_down_errno < five_down_record < five_down_quiesce < five_restore_gate < five_config
assert five_config < two_wait < two_status < two_record < two_down < two_down_errno < two_down_record < two_down_quiesce < two_restore_gate < two_config
assert "test_guest_isolation_aggregate_errno_is_preserved" in test
guest_status_helper = function_body(policy, "rc_bridge_init_guest_isolation_status(")
assert "if (operation_status == -EIO)" in guest_status_helper
assert "return operation_errno > 0 ? operation_errno : EIO;" in guest_status_helper
assert two_config < guest_isolation < guest_isolation_normalize < guest_isolation_record < guest_rollback < bridge_required_capture < bridge_gate_calculation < bridge_status_gate < bridge_up
assert bridge_compact.count("radio_quiesce_status = rc_bridge_init_radio_quiesce_status(") == 2
assert "int radio_quiesce_status = 0;" in bridge_compact
assert "int radio_down_errno;" in bridge_compact
assert bridge_compact.index("lan_bridge_start_allowed = 1;", bridge_status_gate) < bridge_up
assert "lan_bridge_start_allowed = 0;" in bridge_compact[bridge_status_gate:]
assert "wait_status == 0" in policy and "return wait_errno > 0 ? wait_errno : EIO;" in policy
for marker in (
    "test_temporary_radio_shutdown_failure_blocks_bridge_up();",
    "rc_bridge_init_radio_quiesce_status(0, -1, EINTR) == EINTR",
    "rc_bridge_init_radio_quiesce_status(0, -1, 0) == EIO",
    "test_radio_config_restore_requires_settle_and_interface_shutdown",
    "rc_bridge_init_radio_config_restore_allowed(EINTR, 0) == 0",
    "rc_bridge_init_radio_config_restore_allowed(0, EIO) == 0",
    "test_bridge_settle_wait_status_is_fail_closed",
    "rc_bridge_init_wait_status(-1, EINTR)",
    "rc_bridge_init_wait_status(-1, 0) == EIO",
    "RC bridge/VLAN fail-closed topology policy: PASS",
):
    assert marker in test, marker
assert "SERVICE_WAIT_MAX_INTERRUPTS" in wait_policy and "seconds = remaining;" in wait_policy
assert "test_sleep_eintr_retries_use_unslept_remainder" in wait_test
assert "test_repeated_sleep_eintr_is_bounded" in wait_test
for path in (
    "trunk/user/rc/src/net_lan.c",
    "trunk/user/rc/src/bridge_init_policy.h",
    "trunk/user/rc/src/tests/bridge_init_policy.c",
    "trunk/user/rc/src/service_wait_policy.h",
    "trunk/user/rc/src/tests/service_wait_policy.c",
    "scripts/check_bridge_init_waits.py",
):
    assert workflow.count(path) >= 2, path
assert "Compile and run GNU89 bridge initialization policy regression" in workflow
assert "Compile and run EINTR-safe shared service wait regression" in workflow
assert "python3 scripts/check_bridge_init_waits.py" in workflow

# Bridge multicast callbacks have mixed return conventions (-1/errno,
# negative errno, or positive errno). Normalize every callback independently
# and preserve the first failure across the remaining best-effort operations.
bridge_config_apply = function_body(
    bridge_config_policy, "rc_bridge_config_apply("
)
bridge_config_apply_compact = "".join(bridge_config_apply.split())
bridge_config_normalizer = function_body(
    bridge_config_policy, "rc_bridge_config_operation_status("
)
bridge_config_normalizer_compact = "".join(bridge_config_normalizer.split())
assert "if(operation_status>=0)returnoperation_status;" in bridge_config_normalizer_compact
assert "if(operation_status==INT_MIN)returnEIO;" in bridge_config_normalizer_compact
assert bridge_config_normalizer_compact.index("if(operation_status==INT_MIN)returnEIO;") < bridge_config_normalizer_compact.index("if(operation_status<-1)return-operation_status;")
assert "#include <limits.h>" in bridge_config_policy
assert "if(operation_status<-1)return-operation_status;" in bridge_config_normalizer_compact
assert "returnoperation_errno>0?operation_errno:EIO;" in bridge_config_normalizer_compact
assert bridge_config_apply_compact.count("errno=0;") == 7
assert bridge_config_apply_compact.count("operation_errno=errno;") == 7
assert bridge_config_apply_compact.count(
    "status=rc_bridge_config_operation_status(status,operation_errno);"
) == 7
assert bridge_config_apply_compact.count("rc_bridge_config_record_failure(status,") == 7
assert "if(first_status!=0)errno=first_status;" in bridge_config_apply_compact
assert "errno=EINVAL;returnEINVAL;" in bridge_config_apply_compact
for callback in (
    "ops->set_bridge_param(bridge_ifname,\"multicast_router\",multicast_router)",
    "ops->set_bridge_param(bridge_ifname,\"multicast_querier\",multicast_querier)",
    "ops->set_bridge_param(bridge_ifname,\"multicast_query_use_ifaddr\",multicast_query_use_ifaddr)",
    "ops->set_bridge_param(bridge_ifname,\"multicast_snooping\",multicast_snooping)",
    "ops->set_bridge_port_m2u(wired_ifname,multicast_to_unicast)",
    "ops->set_phy_igmp_static_port(static_port)",
    "ops->set_phy_igmp_snooping(phy_snooping)",
):
    assert callback in bridge_config_apply_compact, callback

bridge_config_tests_compact = "".join(bridge_config_test.split())
for marker in (
    "test_callback_status_normalization",
    "test_int_min_callback_status_fails_closed_and_attempts_all_operations",
    "results[0]=INT_MIN;",
    "test_first_callback_errno_survives_later_operations",
    "results[0]=-1;",
    "errors[0]=EACCES;",
    "results[6]=-1;",
    "errors[6]=EBUSY;",
    "assert(errno==EACCES);",
):
    assert marker in bridge_config_tests_compact, marker

config_bridge = function_body(lan, "config_bridge(int is_ap_mode)")
config_bridge_compact = "".join(config_bridge.split())
start_lan = function_body(lan, "start_lan(int is_ap_mode, int do_wait)")
start_lan_compact = "".join(start_lan.split())
assert "status=rc_bridge_config_apply(" in config_bridge_compact
assert "returnstatus;" in config_bridge_compact
assert "operation_status=config_bridge(is_ap_mode);" in start_lan_compact
config_call = start_lan_compact.index("operation_status=config_bridge(is_ap_mode);")
config_record = start_lan_compact.index(
    "rc_service_start_record_first_failure(&start_status,&start_errno,operation_status,errno);",
    config_call,
)
errno_restore = start_lan_compact.index(
    "rc_service_lifecycle_restore_errno(start_errno);", config_record
)
assert config_call < config_record < errno_restore
assert "returnstart_status;" in start_lan_compact
assert "test_lan_start_first_errno_survives_later_diagnostics" in open(
    "trunk/user/rc/src/tests/service_start_status.c", encoding="utf-8"
).read()

for path in (
    "trunk/user/rc/src/bridge_config_policy.h",
    "trunk/user/rc/src/tests/bridge_config_policy.c",
):
    assert workflow.count(path) >= 2, path
assert "Compile and run GNU89 bridge configuration error provenance regression" in workflow
assert "python3 scripts/check_bridge_init_waits.py" in workflow


# The NVRAM selector domain must match the WebUI and be validated before
# any bridge/sysfs/switch callback can be invoked.
m2u_selector_policy = function_body(
    bridge_config_policy, "rc_bridge_config_m2u_selectors_status("
)
m2u_selector_policy_compact = "".join(m2u_selector_policy.split())
assert "(igmp_snoop!=0&&igmp_snoop!=1)" in m2u_selector_policy_compact
assert "wired_m2u<0||wired_m2u>2" in m2u_selector_policy_compact
assert "*multicast_to_unicast=bridge_m2u;" in m2u_selector_policy_compact
assert "*hardware_igmp_snooping=hardware_snooping;" in m2u_selector_policy_compact
assert "test_multicast_selector_values" in "".join(bridge_config_test.split())

m2u_select_start = iptv_config_ui.index('<select name="ether_m2u"')
m2u_select_end = iptv_config_ui.index("</select>", m2u_select_start)
m2u_select_html = iptv_config_ui[m2u_select_start:m2u_select_end]
for option_value in ('<option value="0"', '<option value="1"', '<option value="2"'):
    assert option_value in m2u_select_html, option_value
assert 'value="1" name="ether_igmp"' in iptv_config_ui
assert 'value="0" name="ether_igmp"' in iptv_config_ui

config_bridge = function_body(lan, "config_bridge(int is_ap_mode)")
config_bridge_compact = "".join(config_bridge.split())
snapshot_call = config_bridge_compact.index("status=lan_bridge_multicast_nvram_snapshot(")
selector_call = config_bridge_compact.index(
    "status=rc_bridge_config_m2u_selectors_status(", snapshot_call
)
selector_error = config_bridge_compact.index("if(status!=0)", selector_call)
selector_return = config_bridge_compact.index("returnstatus;", selector_error)
bridge_apply = config_bridge_compact.index("status=rc_bridge_config_apply(", selector_error)
assert snapshot_call < selector_call < selector_error < selector_return < bridge_apply
assert "errno=status;" in config_bridge_compact[selector_error:selector_return]
assert "multicast_to_unicast" in config_bridge_compact
assert "hardware_igmp_snooping" in config_bridge_compact

# The caller-selected AP/router mode must match wan_route_x in the same
# NVRAM transaction as bridge selectors before mode-specific fields are read.
bridge_snapshot = function_body(
    lan, "lan_bridge_multicast_nvram_snapshot(int is_ap_mode")
bridge_snapshot_compact = "".join(bridge_snapshot.split())
mode_snapshot = bridge_snapshot_compact.index(
    'status=lan_nvram_snapshot_match_status(&transaction,"wan_route_x","IP_Bridged",&snapshot_ap_mode);'
)
mode_match = bridge_snapshot_compact.index(
    "status=rc_ap_mode_snapshot_matches(is_ap_mode,snapshot_ap_mode);"
)
igmp_snapshot = bridge_snapshot_compact.index(
    'status=lan_nvram_snapshot_int_status(&transaction,"ether_igmp",igmp_snoop);'
)
assert mode_snapshot < mode_match < igmp_snapshot
assert "test_bridge_multicast_snapshot_rejects_stale_ap_router_mode" in test
assert "test_bridge_multicast_snapshot_rejects_stale_ap_router_mode();" in test

# Router-only switch VLAN writes must use the same AP/router selector generation
# as the WAN bridge/VLAN configuration; reject an AP-mode caller before reads.
vlan_snapshot = function_body(
    lan, "lan_switch_vlan_nvram_snapshot(int *bridge_mode")
vlan_snapshot_compact = "".join(vlan_snapshot.split())
vlan_mode_snapshot = vlan_snapshot_compact.index(
    'status=lan_nvram_snapshot_match_status(&transaction,"wan_route_x","IP_Bridged",&snapshot_ap_mode);'
)
vlan_mode_match = vlan_snapshot_compact.index(
    "status=rc_ap_mode_snapshot_matches(0,snapshot_ap_mode);"
)
wan_bridge_snapshot = vlan_snapshot_compact.index(
    "status=lan_wan_bridge_mode_snapshot_status(&transaction,bridge_mode);"
)
assert vlan_mode_snapshot < vlan_mode_match < wan_bridge_snapshot
assert "test_switch_vlan_snapshot_requires_router_mode" in test
assert "test_switch_vlan_snapshot_requires_router_mode();" in test


# PID 1 records init_loopback() as a boot-service status. Preserve the
# original interface/route error through the diagnostic sent on that path.
loopback = function_body(lan, "init_loopback(void)")
ifconfig_call = loopback.index("status = ifconfig(")
ifconfig_capture = loopback.index("operation_errno = errno;", ifconfig_call)
ifconfig_gate = loopback.index("if (status != 0)", ifconfig_capture)
ifconfig_log = loopback.index("loopback interface setup failed", ifconfig_gate)
ifconfig_errno_before = loopback.rfind("errno = status;", 0, ifconfig_log)
ifconfig_errno_after = loopback.index("errno = status;", ifconfig_log)
ifconfig_return = loopback.index("return status;", ifconfig_errno_after)
assert ifconfig_call < ifconfig_capture < ifconfig_gate < ifconfig_log
assert ifconfig_errno_before >= 0
assert ifconfig_log < ifconfig_errno_after < ifconfig_return

route_reset = loopback.index("errno = 0;", ifconfig_return)
route_call = loopback.index("status = route_add(", route_reset)
route_gate = loopback.index("if (status != 0)", route_call)
route_log = loopback.index("loopback route installation failed", route_gate)
route_errno_before = loopback.rfind("errno = status;", 0, route_log)
route_errno_after = loopback.index("errno = status;", route_log)
return_at = loopback.index("return status;", route_errno_after)
assert route_reset < route_call < route_gate < route_log
assert route_errno_before >= 0
assert route_log < route_errno_after < return_at


# start_lan() is a PID 1 service-start hook. Its hard readiness gates must
# leave the checked failure errno intact after the log emitted before return.
start_lan = function_body(lan, "start_lan(int is_ap_mode, int do_wait)")
for diagnostic in (
    "refusing LAN service activation because init_bridge did not verify required Ethernet topology",
    "cannot snapshot LAN identity before interface activation",
    "LAN bridge address setup failed; dependent LAN services are blocked",
):
    diagnostic_at = start_lan.index(diagnostic)
    log_at = start_lan.rfind("logmessage(", 0, diagnostic_at)
    errno_before = start_lan.rfind("errno = lan_interface_start_status;", 0, log_at)
    errno_after = start_lan.index("errno = lan_interface_start_status;", diagnostic_at)
    return_at = start_lan.index("return lan_interface_start_status;", errno_after)
    if diagnostic.startswith("refusing LAN service activation"):
        errno_before = start_lan.rfind("errno = operation_status;", 0, log_at)
        errno_after = start_lan.index("errno = operation_status;", diagnostic_at)
    assert (
        errno_before >= 0
        and log_at < diagnostic_at < errno_after < return_at
    ), "start_lan must restore hard-gate errno after " + diagnostic

# PID 1 must preserve the LAN start failure across its own diagnostic and
# feed the normalized status into the same first-error boot aggregation.
init_router = function_body(rc_source, "init_router(void)")
init_router_compact = " ".join(init_router.split())
lan_call = init_router_compact.index("lan_start_status = start_lan(is_ap_mode, 0);")
lan_capture = init_router_compact.index("lan_start_errno = errno;", lan_call)
lan_error_gate = init_router_compact.index("if (lan_start_status != 0) {", lan_capture)
lan_normalize = init_router_compact.index(
    "lan_start_errno = rc_service_start_status_with_errno( 0, lan_start_status, lan_start_errno);",
    lan_error_gate,
)
lan_log = init_router_compact.index(
    '"LAN boot startup incomplete (status=%d errno=%d)"', lan_normalize
)
lan_restore = init_router_compact.index(
    "rc_service_lifecycle_restore_errno(lan_start_errno);", lan_log
)
lan_aggregate = init_router_compact.index(
    "boot_services_status = rc_service_start_status_with_errno( boot_services_status, lan_start_status, lan_start_errno);",
    lan_restore,
)
lan_errno_reset = init_router_compact.rfind("errno = 0;", 0, lan_call)
assert (
    lan_errno_reset >= 0
    and lan_errno_reset < lan_call
    and init_router_compact[lan_errno_reset + len("errno = 0;"):lan_call].strip() == ""
), "PID 1 must clear errno immediately before start_lan"
assert (
    lan_call < lan_capture < lan_error_gate < lan_normalize
    < lan_log < lan_restore < lan_aggregate
), "PID 1 must capture, normalize, log, restore and aggregate start_lan failure errno"
assert (
    "rc_first_service_start_status( boot_services_status, lan_start_status)"
    not in init_router_compact
), "PID 1 must not discard the captured start_lan errno"


# Lifecycle diagnostics must restore errno after logmessage()/syslog, which
# may overwrite it before PID 1 or the notification caller receives status.
for diagnostic in (
    "cannot select LAN bridge WAN member from the checked switch VLAN snapshot",
    "cannot read wireless radio selectors before bridge setup",
    "cannot read LAN hardware address before bridge setup",
):
    log_at = bridge.index(diagnostic)
    restore_at = bridge.index("rc_service_lifecycle_restore_errno(operation_status);", log_at)
    return_at = bridge.index("return operation_status;", restore_at)
    assert log_at < restore_at < return_at

switch_vlan = function_body(lan, "switch_config_vlan_internal(int first_call, int *bridge_mode_out)")
vlan_diag = switch_vlan.index("switch VLAN/bridge topology update failed")
vlan_capture = switch_vlan.rfind("operation_errno = errno;", 0, vlan_diag)
vlan_restore = switch_vlan.index(
    "rc_service_lifecycle_restore_errno(operation_errno);", vlan_diag
)
vlan_return = switch_vlan.index("return operation_status;", vlan_restore)
assert 0 <= vlan_capture < vlan_diag < vlan_restore < vlan_return
inic_diag = switch_vlan.index("required iNIC isolation reset failed")
inic_restore = switch_vlan.index("rc_service_lifecycle_restore_errno(status);", inic_diag)
inic_return = switch_vlan.index("return status;", inic_restore)
assert inic_diag < inic_restore < inic_return

hosts_publish = function_body(
    lan, "create_hosts_lan_internal(const char *lan_ipaddr, const char *lan_dname,"
)
for diagnostic, restore, ret in (
    ("cannot read local hostname before LAN hostname publication",
     "rc_service_lifecycle_restore_errno(saved_errno);", "return saved_errno;"),
    ("refusing unsafe LAN hostname input",
     "rc_service_lifecycle_restore_errno(EINVAL);", "return EINVAL;"),
    ("refusing to publish LAN hostname files without a consistent IPv6 service/address snapshot",
     "rc_service_lifecycle_restore_errno(ipv6_type_status);", "return ipv6_type_status;"),
):
    log_at = hosts_publish.index(diagnostic)
    restore_at = hosts_publish.index(restore, log_at)
    return_at = hosts_publish.index(ret, restore_at)
    assert log_at < restore_at < return_at


manual_wrapper = function_body(
    lan, "lan_up_manual(char *lan_ifname, char *lan_dname)"
)
for diagnostic, restore, returned in (
    ("refusing unsafe manual LAN resolver domain",
     "rc_service_lifecycle_restore_errno(EINVAL);", "return EINVAL;"),
    ("cannot snapshot manual LAN resolver inputs before configuration",
     "rc_service_lifecycle_restore_errno(snapshot_status);", "return snapshot_status;"),
):
    log_at = manual_wrapper.index(diagnostic)
    restore_at = manual_wrapper.index(restore, log_at)
    return_at = manual_wrapper.index(returned, restore_at)
    assert log_at < restore_at < return_at

manual_resolver_definition = lan.rindex(
    "static int\nlan_up_manual_with_snapshot("
)
manual_resolver = function_body(
    lan[manual_resolver_definition:],
    "lan_up_manual_with_snapshot(char *lan_ifname, char *lan_dname,"
)
for diagnostic, restore, returned in (
    ("refusing unsafe manual LAN resolver domain",
     "rc_service_lifecycle_restore_errno(EINVAL);", "return EINVAL;"),
    ("manual LAN resolver snapshot is incomplete",
     "rc_service_lifecycle_restore_errno(EINVAL);", "return EINVAL;"),
    ("refusing non-unicast or malformed manual LAN gateway",
     "rc_service_lifecycle_restore_errno(gateway_status);", "return gateway_status;"),
):
    log_at = manual_resolver.index(diagnostic)
    restore_at = manual_resolver.index(restore, log_at)
    return_at = manual_resolver.index(returned, restore_at)
    assert log_at < restore_at < return_at
manual_final = manual_resolver.rfind("rc_service_lifecycle_restore_errno(status);")
manual_return = manual_resolver.rfind("return status;")
assert 0 <= manual_final < manual_return

runtime_status = function_body(lan, "update_lan_status_with_startup_identity(int is_auto,")
for diagnostic, restore, returned in (
    ("cannot snapshot LAN runtime metadata",
     "rc_service_lifecycle_restore_errno(status);", "return status;"),
    ("LAN configuration changed after br0 setup; refusing to publish a different runtime identity",
     "rc_service_lifecycle_restore_errno(status);", "return status;"),
    ("cannot resolve mode/DHCP state from coherent NVRAM snapshot",
     "rc_service_lifecycle_restore_errno(status);", "return status;"),
    ("cannot select the runtime gateway",
     "rc_service_lifecycle_restore_errno(status);", "return status;"),
    ("cannot atomically publish LAN runtime metadata",
     "rc_service_lifecycle_restore_errno(status);", "return status;"),
):
    log_at = runtime_status.index(diagnostic)
    restore_at = runtime_status.index(restore, log_at)
    return_at = runtime_status.index(returned, restore_at)
    assert log_at < restore_at < return_at

runtime_snapshot = function_body(lan, "lan_dhcp_runtime_snapshot_copy(")
for selector in (
    'fields[9].param_name = "wan_route_x";',
    'fields[10].param_name = "dhcp_enable_x";',
):
    assert selector in runtime_snapshot
snapshot_at = runtime_status.index("status = lan_dhcp_runtime_snapshot_copy(&snapshot);")
identity_match_at = runtime_status.index(
    "status = lan_dhcp_runtime_snapshot_matches_startup_interface("
)
identity_fail_closed_at = runtime_status.index(
    "lan_interface_start_status = status;", identity_match_at
)
mode_read_at = runtime_status.index("mode_status = rc_ap_mode_read_status(")
mode_resolve_at = runtime_status.index("status = lan_dhcp_runtime_mode_resolve(")
gateway_resolve_at = runtime_status.index("status = lan_dhcp_runtime_gateway_resolve(")
metadata_publish_at = runtime_status.index("status = lan_dhcp_nvram_state_publish(")
assert snapshot_at < identity_match_at < identity_fail_closed_at < mode_read_at < mode_resolve_at < gateway_resolve_at < metadata_publish_at
assert "get_ap_mode_status(" not in runtime_status
assert "is_dhcpd_enabled_status(" not in runtime_status

deconfig = function_body(lan, "lan_down_auto(char *lan_ifname)")
for diagnostic, restore, returned in (
    ("cannot snapshot LAN deconfig settings", "rc_service_lifecycle_restore_errno(snapshot_status);", "return snapshot_status;"),
    ("cannot parse LAN DNS mode during deconfig", "rc_service_lifecycle_restore_errno(status);", "return status;"),
    ("invalid LAN DNS mode during deconfig", "rc_service_lifecycle_restore_errno(EINVAL);", "return EINVAL;"),
    ("failed to remove previous LAN DHCP classless routes", "rc_service_lifecycle_restore_errno(route_status);", "return route_status;"),
    ("failed to remove previous gateway route", "rc_service_lifecycle_restore_errno(status);", "return status;"),
    ("deferring static resolver publication", "rc_service_lifecycle_restore_errno(status);", "return status;"),
    ("LAN DHCP deconfig incomplete", "rc_service_lifecycle_restore_errno(status);", "return status;"),
    ("failed to publish static LAN DHCP metadata", "rc_service_lifecycle_restore_errno(metadata_status);", "return metadata_status;"),
    ("failed to publish static LAN hostname/hosts", "rc_service_lifecycle_restore_errno(hosts_status);", "return hosts_status;"),
):
    log_at = deconfig.index(diagnostic)
    restore_at = deconfig.index(restore, log_at)
    return_at = deconfig.index(returned, restore_at)
    assert log_at < restore_at < return_at


ap_hostname_update = function_body(lan, "update_hosts_ap(void)")
lock_diag = ap_hostname_update.index("cannot acquire AP hostname publication lock")
lock_restore = ap_hostname_update.index(
    "rc_service_lifecycle_restore_errno(status);", lock_diag
)
lock_return = ap_hostname_update.index("return status;", lock_restore)
assert lock_diag < lock_restore < lock_return

automatic_resolver = function_body(
    lan, "lan_publish_resolver_auto(char *lan_gateway, char *lan_dname, char *lan_dns)"
)
for diagnostic, restore, returned in (
    ("cannot snapshot LAN DHCP resolver settings",
     "rc_service_lifecycle_restore_errno(status);", "return status;"),
    ("cannot parse LAN DHCP resolver mode",
     "rc_service_lifecycle_restore_errno(status);", "return status;"),
    ("invalid LAN DHCP resolver mode",
     "rc_service_lifecycle_restore_errno(EINVAL);", "return EINVAL;"),
):
    log_at = automatic_resolver.index(diagnostic)
    restore_at = automatic_resolver.index(restore, log_at)
    return_at = automatic_resolver.index(returned, restore_at)
    assert log_at < restore_at < return_at



vlan_restart = function_body(lan, "restart_switch_config_vlan(void)")
ap_mode_diag = vlan_restart.index("switch VLAN restart aborted because AP/router mode cannot be verified")
ap_mode_restore = vlan_restart.index(
    "rc_service_lifecycle_restore_errno(ap_mode_errno);", ap_mode_diag
)
ap_mode_return = vlan_restart.index("return ap_mode_status;", ap_mode_restore)
assert ap_mode_diag < ap_mode_restore < ap_mode_return

pvid_before_diag = vlan_restart.index(
    "switch VLAN restart aborted because WAN PVID cannot be read"
)
pvid_before_restore = vlan_restart.index(
    "rc_service_lifecycle_restore_errno(pvid_wan_before_errno);",
    pvid_before_diag,
)
pvid_before_return = vlan_restart.index(
    "return pvid_wan_before;", pvid_before_restore
)
assert pvid_before_diag < pvid_before_restore < pvid_before_return

notify_call = vlan_restart.index("operation_status = notify_reset_detect_link();")
notify_capture = vlan_restart.index("operation_errno = errno;", notify_call)
notify_record = vlan_restart.index(
    "rc_service_start_record_first_failure(", notify_capture
)
notify_log = vlan_restart.index(
    "switch VLAN restart continues after detect_link reset notification failed",
    notify_record,
)
assert notify_call < notify_capture < notify_record < notify_log

pvid_after_call = vlan_restart.index(
    "pvid_wan_after = phy_vlan_pvid_wan_get();"
)
pvid_after_capture = vlan_restart.index("operation_errno = errno;", pvid_after_call)
pvid_after_record = vlan_restart.index(
    "rc_service_start_record_first_failure(", pvid_after_capture
)
pvid_after_log = vlan_restart.index(
    "WAN PVID sample failed after VLAN reconfiguration", pvid_after_record
)
assert pvid_after_call < pvid_after_capture < pvid_after_record < pvid_after_log

full_restart = vlan_restart.index("operation_status = full_restart_wan();")
full_restart_capture = vlan_restart.index("operation_errno = errno;", full_restart)
full_restart_record = vlan_restart.index(
    "rc_service_start_record_first_failure(", full_restart_capture
)
full_restart_log = vlan_restart.index(
    "WAN restart after VLAN/PVID reconciliation failed", full_restart_record
)
assert (
    full_restart < full_restart_capture
    < full_restart_record < full_restart_log
)

first_return_restore = vlan_restart.index(
    "rc_service_lifecycle_restore_errno(start_errno);", full_restart_log
)
first_return = vlan_restart.index("return start_status;", first_return_restore)
final_restore = vlan_restart.rindex(
    "rc_service_lifecycle_restore_errno(start_errno);"
)
final_return = vlan_restart.rindex("return start_status;")
assert first_return_restore < first_return
assert final_restore < final_return


# Switch base controls are binary selectors. Reject malformed persisted
# values in the NVRAM preflight before LED or PHY operations.
base_snapshot = function_body(
    lan, "lan_switch_base_nvram_snapshot(int *ether_jumbo,"
)
base_config = function_body(lan, "switch_config_base(void)")
assert "rc_bridge_init_boolean_selector_status" in policy
assert base_snapshot.count(
    "lan_nvram_snapshot_boolean_before_switch_apply("
) == 3
assert base_snapshot.index('"ether_jumbo"') < base_snapshot.index('"ether_green"')
assert base_snapshot.index('"ether_green"') < base_snapshot.index('"ether_eee"')
assert base_snapshot.index('"ether_eee"') < base_snapshot.index(
    "lan_dhcp_snapshot_end(&transaction)"
)
assert "lan_nvram_snapshot_int_before_switch_apply(" not in base_snapshot
assert base_config.index("lan_switch_base_nvram_snapshot(") < base_config.index(
    "update_ether_leds()"
)
assert base_config.index("lan_switch_base_nvram_snapshot(") < base_config.index(
    "phy_jumbo_frames("
)
for marker in (
    "test_switch_base_boolean_selectors_reject_nonbinary_values",
    "rc_bridge_init_boolean_selector_status(0) == 0",
    "rc_bridge_init_boolean_selector_status(1) == 0",
    "rc_bridge_init_boolean_selector_status(-1) == EINVAL",
    "rc_bridge_init_boolean_selector_status(2) == EINVAL",
    "rc_bridge_init_boolean_selector_status(256) == EINVAL",
    "rc_bridge_init_boolean_selector_status(INT_MIN) == EINVAL",
    "rc_bridge_init_boolean_selector_status(INT_MAX) == EINVAL",
):
    assert marker in test, marker

# Validate the persisted three-bit VLAN PCP before any switch/PHY side effect.
vlan_snapshot = function_body(
    lan, "lan_switch_vlan_nvram_snapshot(int *bridge_mode,"
)
assert "return priority >= 0 && priority <= 7 ? 0 : EINVAL;" in policy
assert "vlan_pri[vlan_pri_indexes[i]] &= 0x07;" not in vlan_snapshot
assert (
    "status = rc_bridge_init_vlan_priority_status(" in vlan_snapshot
    and "invalid switch VLAN priority %s before hardware programming" in vlan_snapshot
)
for marker in (
    "test_vlan_priority_snapshot_rejects_truncating_values",
    "rc_bridge_init_vlan_priority_status(0) == 0",
    "rc_bridge_init_vlan_priority_status(7) == 0",
    "rc_bridge_init_vlan_priority_status(-1) == EINVAL",
    "rc_bridge_init_vlan_priority_status(8) == EINVAL",
    "rc_bridge_init_vlan_priority_status(256) == EINVAL",
    "rc_bridge_init_vlan_priority_status(INT_MIN) == EINVAL",
    "rc_bridge_init_vlan_priority_status(INT_MAX) == EINVAL",
):
    assert marker in test, marker

# VLAN filter is a boolean radio selector: accept only empty, "0", or "1".
assert "rc_bridge_init_vlan_filter_value_status" in policy
assert "rc_wan_nvram_copy_value(" in vlan_snapshot
assert "rc_bridge_init_vlan_filter_value_status(" in vlan_snapshot
assert 'lan_nvram_snapshot_match_status(&transaction, "vlan_filter", "1"' not in vlan_snapshot
for marker in (
    "test_vlan_filter_selector_rejects_noncanonical_values",
    'rc_bridge_init_vlan_filter_value_status(0, "", &enabled) == 0',
    'rc_bridge_init_vlan_filter_value_status(0, "0", &enabled) == 0',
    'rc_bridge_init_vlan_filter_value_status(0, "1", &enabled) == 0',
    'rc_bridge_init_vlan_filter_value_status(0, "2", &enabled) == EINVAL',
    'rc_bridge_init_vlan_filter_value_status(0, "-1", &enabled) == EINVAL',
    'rc_bridge_init_vlan_filter_value_status(0, "01", &enabled) == EINVAL',
    'rc_bridge_init_vlan_filter_value_status(EACCES, NULL, &enabled) == EACCES',
):
    assert marker in test, marker

# Persisted wireless radio-enable selectors are strict binary NVRAM values.
wireless_snapshot = "".join(function_body(
    policy, "rc_bridge_wireless_state_read("
).split())
rt_radio_read = 'status=ops->read_int(context,"rt_radio_x",&state->rt_radio_on);'
rt_radio_validate = 'status=rc_bridge_init_boolean_selector_status(state->rt_radio_on);'
rt_mode_read = 'status=ops->read_int(context,"rt_mode_x",&state->rt_mode_x);'
wl_radio_read = 'status=ops->read_int(context,"wl_radio_x",&state->wl_radio_on);'
wl_radio_validate = 'status=rc_bridge_init_boolean_selector_status(state->wl_radio_on);'
wl_mode_read = 'status=ops->read_int(context,"wl_mode_x",&state->wl_mode_x);'
assert rt_radio_read in wireless_snapshot and rt_radio_validate in wireless_snapshot
assert wl_radio_read in wireless_snapshot and wl_radio_validate in wireless_snapshot
assert wireless_snapshot.index(rt_radio_read) < wireless_snapshot.index(rt_radio_validate) < wireless_snapshot.index(rt_mode_read)
assert wireless_snapshot.index(wl_radio_read) < wireless_snapshot.index(wl_radio_validate) < wireless_snapshot.index(wl_mode_read)
for marker in (
    "test_bridge_wireless_radio_selectors_reject_nonbinary_values",
    "static const int invalid_radios[] = { -1, 2, 256, INT_MIN, INT_MAX };",
    "fixture.calls == 1 && fixture.begin_calls == 1",
    "fixture.calls == 3 && fixture.begin_calls == 1",
    "fixture.end_status = EIO;",
):
    assert marker in test, marker

# Invalid Ralink mode_x selectors cannot fall through AP-client/WDS cleanup gates.
assert '#include "wireless_radio_policy.h"' in policy
assert 'status, state->rt_mode_x, &state->rt_mode_x' in policy
assert 'status, state->wl_mode_x, &state->wl_mode_x' in policy
assert "wireless_radio_mode_x_resolve(" in policy
for marker in (
    "test_bridge_wireless_mode_selectors_reject_unknown_values",
    "static const int invalid_modes[] = { -1, 5, INT_MIN, INT_MAX };",
    "fixture.calls == 2", "fixture.calls == 4",
    "state.rt_radio_on == 0 && state.rt_mode_x == 0",
    "state.wl_radio_on == 0 && state.wl_mode_x == 0",
):
    assert marker in test, marker

print("LAN bridge settle waits preserve full intervals and fail closed on errors: PASS")
