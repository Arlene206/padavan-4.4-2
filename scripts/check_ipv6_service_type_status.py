#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def function_body(source: str, signature: str) -> str:
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    i = opening
    while i < len(source):
        if source.startswith("//", i):
            end = source.find("\n", i + 2)
            i = len(source) if end < 0 else end + 1
            continue
        if source.startswith("/*", i):
            end = source.find("*/", i + 2)
            i = len(source) if end < 0 else end + 2
            continue
        char = source[i]
        if char in ("'", '"'):
            quote = char
            i += 1
            while i < len(source):
                if source[i] == "\\":
                    i += 2
                    continue
                if source[i] == quote:
                    i += 1
                    break
                i += 1
            continue
        if char == "{":
            depth += 1
        elif char == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:i]
        i += 1
    raise AssertionError("unterminated function: " + signature)


netutils = (ROOT / "trunk/user/shared/src/netutils.c").read_text()
netutils_h = (ROOT / "trunk/user/shared/src/netutils.h").read_text()
net6 = (ROOT / "trunk/user/rc/src/net6.c").read_text()
net_core = (ROOT / "trunk/user/rc/src/net.c").read_text()
ipv6_boot_policy = (ROOT / "trunk/user/rc/src/ipv6_boot_policy.h").read_text()
ipv6_boot_test = (ROOT / "trunk/user/rc/src/tests/ipv6_boot_policy.c").read_text()
ipv6_global_conf_policy = (ROOT / "trunk/user/rc/src/ipv6_global_conf_policy.h").read_text()
ipv6_global_conf_test = (ROOT / "trunk/user/rc/src/tests/ipv6_global_conf_policy.c").read_text()
wan6 = (ROOT / "trunk/user/rc/src/net_wan6.c").read_text()
wan6_snapshot_policy = (ROOT / "trunk/user/rc/src/wan6_startup_snapshot_policy.h").read_text()
wan6_snapshot_test = (ROOT / "trunk/user/rc/src/tests/wan6_startup_snapshot_policy.c").read_text()
wan6_service_flag_reader = function_body(
    wan6, "static int" + chr(10) + "wan6_read_service_flag_snapshot("
)
wan6_addr_static = function_body(wan6, "int" + chr(10) + "is_wan_addr6_static_status(")
wan6_dns_static = function_body(wan6, "int" + chr(10) + "is_wan_dns6_static_status(")
wan6_callback_policy = (ROOT / "trunk/user/rc/src/wan6_dhcp_callback_snapshot_policy.h").read_text()
wan6_callback_test = (ROOT / "trunk/user/rc/src/tests/wan6_dhcp_callback_snapshot_policy.c").read_text()
wan6_teardown_policy = (ROOT / "trunk/user/rc/src/wan6_teardown_policy.h").read_text()
wan6_teardown_test = (ROOT / "trunk/user/rc/src/tests/wan6_teardown_policy.c").read_text()
rc_header = (ROOT / "trunk/user/rc/src/rc.h").read_text()
rc = (ROOT / "trunk/user/rc/src/rc.c").read_text()
net_lan6 = (ROOT / "trunk/user/rc/src/net_lan6.c").read_text()
lan6_policy = (ROOT / "trunk/user/rc/src/lan_addr6_reload_policy.h").read_text()
lan6_snapshot_policy = (ROOT / "trunk/user/rc/src/lan6_reset_snapshot_policy.h").read_text()
lan6_host_address_policy = (ROOT / "trunk/user/rc/src/lan6_host_address_text_policy.h").read_text()
lan6_snapshot_test = (ROOT / "trunk/user/rc/src/tests/lan6_reset_snapshot_policy.c").read_text()
net_lan = (ROOT / "trunk/user/rc/src/net_lan.c").read_text()
storage = (ROOT / "trunk/user/rc/src/services_stor.c").read_text()
nfs_export_policy = (ROOT / "trunk/user/rc/src/storage_nfs_export_policy.h").read_text()
net_wan = (ROOT / "trunk/user/rc/src/net_wan.c").read_text()
net_ppp = (ROOT / "trunk/user/rc/src/net_ppp.c").read_text()
ppp_policy = (ROOT / "trunk/user/rc/src/ppp_wan_option_policy.h").read_text()
ppp_policy_test = (ROOT / "trunk/user/rc/src/tests/ppp_wan_option_policy.c").read_text()
mwan = (ROOT / "trunk/user/pppoe/mwan.sh").read_text()
mwan_test = (ROOT / "trunk/user/pppoe/tests/mwan_lifecycle.sh").read_text()

openvpn = (ROOT / "trunk/user/rc/src/vpn_openvpn.c").read_text()


assert "wan6_service_flag_snapshot_read_with(" in wan6_service_flag_reader
assert "wan6_snapshot_transaction_begin" in wan6_service_flag_reader
assert "wan6_snapshot_transaction_get" in wan6_service_flag_reader
assert "wan6_snapshot_transaction_end" in wan6_service_flag_reader
assert "wan6_read_service_flag_snapshot(" in wan6_addr_static
assert 'IPV6_6RD, "ip6_6rd_dhcp"' in wan6_addr_static
assert "wan6_read_service_flag_snapshot(" in wan6_dns_static
assert 'IPV6_NATIVE_DHCP6, "ip6_dns_auto"' in wan6_dns_static
assert "get_ipv6_type_status(" not in wan6_addr_static
assert "get_ipv6_type_status(" not in wan6_dns_static
assert "wan6_read_nvram_match_status(" not in wan6_addr_static
assert "wan6_read_nvram_match_status(" not in wan6_dns_static
assert "test_service_flag_snapshot_keeps_mode_and_flag_from_one_generation" in wan6_snapshot_test

reader = function_body(netutils, "int get_ipv6_type_status(")
assert 'nvram_get_checked("ip6_service", &service_value)' in reader
assert "ipv6_service_type_parse_status(" in reader
assert "nvram_safe_get(" not in reader
legacy = function_body(netutils, "int get_ipv6_type(void)")
assert "get_ipv6_type_status(&ipv6_type)" in legacy
assert "errno = status;" in legacy
assert "get_ipv6_type_status(int *ipv6_type)" in netutils_h

assert "ipv6_boot_policy_enabled_status(" in ipv6_boot_policy
assert "ipv6_boot_policy_forwarding_initialization_failure_status" in ipv6_boot_policy
assert "test_ipv6_boot_snapshot_drives_both_sysctl_and_wan_policy" in ipv6_boot_test
assert "test_unverified_disabled_forwarding_blocks_wan_startup" in ipv6_boot_test
init_with_type = function_body(
    net6, "int init_ipv6_with_type_and_forwarding(int ipv6_type, int forwarding_enabled)"
)
init_with_type_compact = "".join(init_with_type.split())
init_decision = init_with_type_compact.index("ipv6_boot_policy_enabled_status(")
init_sysctl = init_with_type_compact.index(
    "control_if_ipv6_all_with_forwarding(ipv6_enabled,forwarding_enabled)"
)
init_gai = init_with_type_compact.index("set_libc_gai(!ipv6_enabled)")
assert init_decision < init_sysctl < init_gai
assert "get_ipv6_type_status(" not in init_with_type
assert "forwarding_enabled != 0 && forwarding_enabled != 1" in init_with_type
legacy_init = function_body(net6, "int" + chr(10) + "init_ipv6_with_type(int ipv6_type)")
assert "init_ipv6_with_type_and_forwarding(ipv6_type, 1)" in legacy_init
control_with_forwarding = function_body(
    net6, "int control_if_ipv6_all_with_forwarding(int enable, int forwarding_enabled)"
)
control_compact = "".join(control_with_forwarding.split())
assert "enable_operations=forwarding_enabled?enable_ops:enable_host_ops;" in control_compact
assert "enable_host_ops[]={{\"all\",\"forwarding\",0}" in control_compact
assert "control_if_ipv6_all_with_forwarding(!!enable, !!enable)" in net6
dad_writer = function_body(
    net6, "static int" + chr(10) + "write_ipv6_dad_conf_operation("
)
dad = function_body(net6, "int control_if_ipv6_dad(const char *ifname, int enable)")
dad_compact = "".join(dad.split())
assert 'returnset_interface_conf_int("ipv6",ifname,param,value);' in "".join(dad_writer.split())
assert "if(!ifname||!ifname[0])" in dad_compact
assert 'operations[0].param="accept_dad";' in dad_compact
assert 'operations[1].param="dad_transmits";' in dad_compact
assert "rc_ipv6_conf_apply(operations,operation_count,write_ipv6_dad_conf_operation,NULL)" in dad_compact
assert "set_interface_conf_int(" not in dad_compact
assert "test_dad_configuration_keeps_first_sysctl_errno" in ipv6_global_conf_test
assert "test_dad_configuration_keeps_first_sysctl_errno();" in ipv6_global_conf_test
assert "rc_ipv6_conf_operation_status" in ipv6_global_conf_policy
init = function_body(net6, "int init_ipv6(void)")
ir = init.index("get_ipv6_type_status(&ipv6_type)")
ie = init.index("if (ipv6_type_status != 0)", ir)
icall = init.index("return init_ipv6_with_type(ipv6_type);", ie)
assert ir < ie < icall
assert "return ipv6_type_status;" in init[ie:icall]

router_init = function_body(rc, "init_router(void)")
router_init_compact = "".join(router_init.split())
boot_decision = router_init_compact.index(
    "ipv6_boot_policy_enabled_status(0,nvram_ipv6_type,IPV6_DISABLED,&ipv6_enabled)"
)
boot_gate = router_init_compact.index(
    "ipv6_disable_required=(ipv6_boot_type_status!=0||!ipv6_enabled);",
    boot_decision,
)
forwarding_policy = router_init_compact.index(
    "ipv6_boot_policy_forwarding_enabled_status(ipv6_enabled,is_ap_mode,&ipv6_forwarding_enabled);",
    boot_gate,
)
boot_apply = router_init_compact.index(
    "init_ipv6_with_type_and_forwarding(nvram_ipv6_type,ipv6_forwarding_enabled);",
    forwarding_policy,
)
assert boot_decision < boot_gate < forwarding_policy < boot_apply
assert "is_ap_mode" in router_init_compact[forwarding_policy:boot_apply]
ap_mode_read = router_init_compact.index(
    "ap_mode_status=get_ap_mode_status(&is_ap_mode);"
)
assert ap_mode_read < boot_decision
containment_gate = router_init_compact.index(
    "if(ipv6_boot_policy_forwarding_containment_required(ipv6_forwarding_enabled)){",
    forwarding_policy,
)
containment_write = router_init_compact.index(
    'early_forwarding_disable_status=set_interface_conf_int("ipv6","all","forwarding",0);',
    containment_gate,
)
containment_capture = router_init_compact.index(
    "early_forwarding_disable_errno=errno;", containment_write
)
containment_normalize = router_init_compact.index(
    "early_forwarding_disable_status=rc_service_start_status_with_errno(",
    containment_capture,
)
containment_failure = router_init_compact.index(
    "if(early_forwarding_disable_status!=0){", containment_normalize
)
containment_restore = router_init_compact.index(
    "rc_service_lifecycle_restore_errno(early_forwarding_disable_failure_errno);",
    containment_failure,
)
containment_fatal = router_init_compact.index(
    "returnINIT_ROUTER_RESULT_FATAL;", containment_restore
)
loopback_start = router_init_compact.index(
    "intloopback_start_status=init_loopback();", containment_fatal
)
bridge_start = router_init_compact.index(
    "intbridge_start_status=init_bridge(is_ap_mode,&switch_wan_status);",
    loopback_start,
)
assert (
    ap_mode_read < boot_decision < boot_gate < forwarding_policy
    < containment_gate < containment_write < containment_capture
    < containment_normalize < containment_failure < containment_restore
    < containment_fatal < loopback_start < bridge_start < boot_apply
)
assert "test_unauthorized_forwarding_requires_early_containment" in ipv6_boot_test
assert "test_unauthorized_forwarding_requires_early_containment();" in ipv6_boot_test
assert "ipv6_boot_policy_forwarding_containment_required" in ipv6_boot_policy
firewall_policy_call = router_init_compact.index(
    "firewall_startup_policy_wan_failure_status(", boot_apply
)
forwarding_failure_call = router_init_compact.index(
    "ipv6_forwarding_init_failure_status=ipv6_boot_policy_forwarding_initialization_failure_status(ipv6_forwarding_enabled,ipv6_init_status);",
    firewall_policy_call,
)
forwarding_failure_merge = router_init_compact.index(
    "firewall_startup_status=rc_first_service_start_status(firewall_startup_status,ipv6_forwarding_init_failure_status);",
    forwarding_failure_call,
)
wan_failure_gate = router_init_compact.index(
    "if(firewall_startup_status!=0)", forwarding_failure_merge
)
assert boot_apply < firewall_policy_call < forwarding_failure_call < forwarding_failure_merge < wan_failure_gate
assert "Blocking WAN startup: IPv6 forwarding must remain disabled but initialization could not verify containment" in rc
assert "control_if_ipv6_all_with_forwarding" in net6
assert "test_ap_mode_never_enables_ipv6_forwarding" in ipv6_boot_test
assert "ipv6_disable_required=(nvram_ipv6_type==IPV6_DISABLED);" not in router_init_compact

for function_signature, command in (
    ("int clear_all_route6(void)", 'ip -6 route flush scope all'),
    ("int clear_all_addr6(void)", 'ip -6 addr flush scope global'),
):
    cleanup = function_body(net6, function_signature)
    cleanup_call = 'wait_status = doSystem("' + command + '");'
    assert cleanup_call in cleanup
    cleanup_compact = "".join(cleanup.split())
    assert "command_errno=errno;" in cleanup_compact
    assert "status=rc_service_system_command_status(wait_status,command_errno);" in cleanup_compact
    assert "errno=status;" in cleanup_compact
    assert "returnstatus;" in cleanup_compact

restart = function_body(
    net6,
    "full_restart_ipv6_with_forwarding(int ipv6_type_old, int forwarding_enabled)"
)
restart_compact = "".join(restart.split())
forwarding_containment = function_body(
    net6, "ipv6_restart_disable_global_forwarding(void *context)"
)
forwarding_containment_compact = "".join(forwarding_containment.split())
assert 'forwarding_disable_ops[]={{"all","forwarding",0}' in forwarding_containment_compact
assert "rc_ipv6_conf_apply(" in forwarding_containment_compact
assert "write_ipv6_conf_operation" in forwarding_containment_compact
containment_call = restart_compact.index(
    "ipv6_restart_ensure_forwarding_containment(forwarding_enabled,ipv6_restart_disable_global_forwarding,NULL)"
)
containment_failure = restart_compact.index(
    "if(operation_status!=0){", containment_call
)
containment_return = restart_compact.index("returnoperation_status;", containment_failure)
type_read_after_containment = restart_compact.index(
    "get_ipv6_type_status(&ipv6_type)", containment_return
)
lock_after_containment = restart_compact.index(
    "dnsmasq_lifecycle_lock_acquire()", containment_return
)
dhcp_stop_after_containment = restart_compact.index(
    "stop_dhcp6c()", containment_return
)
assert containment_call < containment_failure < containment_return
assert containment_return < type_read_after_containment < lock_after_containment < dhcp_stop_after_containment
restart_policy = (ROOT / "trunk/user/rc/src/ipv6_restart_policy.h").read_text()
restart_test = (ROOT / "trunk/user/rc/src/tests/ipv6_restart_policy.c").read_text()
containment_policy = function_body(
    restart_policy, "ipv6_restart_ensure_forwarding_containment("
)
containment_policy_compact = "".join(containment_policy.split())
assert "if(forwarding_enabled)return0;" in containment_policy_compact
assert "if(!disable_forwarding)returnEINVAL;" in containment_policy_compact
assert "returndisable_forwarding(context);" in containment_policy_compact
assert "test_ap_restart_disables_forwarding_before_other_work" in restart_test
assert "test_ap_restart_disables_forwarding_before_other_work();" in function_body(
    restart_test, "int" + chr(10) + "main(void)"
)
assert "forwarding_enabled != 0 && forwarding_enabled != 1" in containment_policy
assert "control_if_ipv6_all_with_forwarding(1,forwarding_enabled)" in restart_compact
assert "control_if_ipv6_all(1)" not in restart
legacy_restart = function_body(
    net6, "int" + chr(10) + "full_restart_ipv6(int ipv6_type_old)"
)
assert "full_restart_ipv6_with_forwarding(ipv6_type_old, 1)" in legacy_restart

rr = restart.index("get_ipv6_type_status(")
re = restart.index("if (ipv6_type_status != 0)", rr)
rl = restart.index("dnsmasq_lifecycle_lock_acquire(", re)
assert rr < re < rl

ipv6_notify_start = rc.index(
    "else if (!strcmp(entry->d_name, RCN_RESTART_IPV6))"
)
ipv6_notify_end = rc.index(
    "else if (strcmp(entry->d_name, RCN_RESTART_RADV)", ipv6_notify_start
)
ipv6_notify = rc[ipv6_notify_start:ipv6_notify_end]
ipv6_notify_compact = "".join(ipv6_notify.split())
assert "ipv6_boot_policy_forwarding_enabled_status(1,is_ap_mode,&ipv6_forwarding_enabled)" in ipv6_notify_compact
assert "full_restart_ipv6_with_forwarding(nvram_ipv6_type,ipv6_forwarding_enabled)" in ipv6_notify_compact
mode_error_start = ipv6_notify_compact.index("if(ap_mode_status!=0){")
mode_fallback = ipv6_notify_compact.index(
    "full_restart_ipv6_with_forwarding(nvram_ipv6_type,0)", mode_error_start
)
mode_router_start = ipv6_notify_compact.index("}else{", mode_error_start)
assert mode_error_start < mode_fallback < mode_router_start
assert "full_restart_ipv6(nvram_ipv6_type)" not in ipv6_notify_compact
assert "else if(!is_ap_mode)" not in ipv6_notify_compact

lltd_reader = function_body(net6, "ipv6_lltd_restart_enabled_status(int *enabled)")
assert 'nvram_get_checked("lltd_enable", &value)' in lltd_reader
assert "rc_wan_nvram_read_status(api_result, saved_errno)" in lltd_reader
assert 'rc_wan_nvram_match_status(read_status, NULL, "1", enabled)' in lltd_reader
assert 'if (api_result == 0)' in lltd_reader
lltd_preflight = restart.index("ipv6_lltd_restart_enabled_status(")
lltd_config_policy = restart.index("wan6_lltd_restart_config_status(", lltd_preflight)
lltd_config_error = restart.index("if (lltd_config_status != 0)", lltd_config_policy)
lltd_lock = restart.index("dnsmasq_lifecycle_lock_acquire(", lltd_config_error)
lltd_stop = restart.index("stop_lltd()", lltd_lock)
assert lltd_preflight < lltd_config_policy < lltd_config_error < lltd_lock < lltd_stop
assert "return lltd_config_status;" in restart[lltd_config_error:lltd_lock]
assert 'nvram_match("lltd_enable", "1")' not in restart
assert "wan6_lltd_restart_after_stop(lltd_restart_enabled," in restart

restart_compact = "".join(restart.split())
restart_errno_recorder = (
    "rc_service_start_record_first_failure(&restart_status,&restart_errno,"
)
assert restart_compact.count(restart_errno_recorder) >= 30
assert "restart_status=rc_first_service_start_status(" not in restart_compact
assert restart_compact.count("operation_errno=errno;") == 36
assert "restart_errno=rc_service_start_status_with_errno(" not in restart_compact
assert "rc_service_lifecycle_restore_errno(restart_errno);" in restart_compact

# Each aggregate operation saves errno immediately, before diagnostics or a
# subsequent lifecycle call can overwrite the original failure side channel.
for operation in (
    "ipv6_type_status=get_ipv6_type_status(&ipv6_type);",
    "lltd_config_status=ipv6_lltd_restart_enabled_status(&lltd_configured_enabled);",
    "lltd_config_status=wan6_lltd_restart_config_status(lltd_config_status,lltd_configured_enabled,&lltd_restart_enabled);",
    "dnsmasq_lock=dnsmasq_lifecycle_lock_acquire();",
    "operation_status=stop_dhcp6c();",
    "lltd_stop_status=stop_lltd();",
    "httpd_stop_status=stop_httpd();",
    "nfs_stop_status=stop_nfsd();",
    "operation_status=stop_upnp();",
    "dnsmasq_stop_status=stop_dns_dhcpd_locked();",
    "operation_status=rc_ipv6_disable_cleanup_apply(clear_all_route6,clear_all_addr6,clear_if_neigh6,IFNAME_BR);",
    "operation_status=stop_sit_tunnel();",
    "operation_status=reset_lan6_vars();",
    "operation_status=reset_wan6_vars();",
    "operation_status=control_if_ipv6_all(0);",
    "operation_status=set_libc_gai(1);",
    "operation_status=reload_nat_modules();",
    "operation_status=restart_firewall();",
    "dnsmasq_start_status=start_dns_dhcpd_locked(0);",
    "operation_status=set_libc_gai(0);",
    "operation_status=control_if_ipv6_all_with_forwarding(1,forwarding_enabled);",
    "operation_status=ipv6_restart_prepare_lan_address_flush(reset_lan6_vars,clear_all_addr6,&address_clear_status);",
    "operation_status=reload_lan_addr6();",
    "lock_release_status=dnsmasq_lifecycle_lock_release(dnsmasq_lock);",
    "operation_status=full_restart_wan();",
    "dnsmasq_status=dnsmasq_process_status(&scan_error);",
    "operation_status=run_nfsd();",
    "operation_status=start_httpd(0);",
    "operation_status=start_lltd();",
):
    assert operation + "operation_errno=errno;" in restart_compact, operation

assert "dnsmasq_lock_errno=rc_service_start_status_errno(dnsmasq_lock,operation_errno);" in restart_compact
assert "dnsmasq_lock_errno=rc_service_start_status_errno(lock_release_status,operation_errno);" in restart_compact
restart_test_for_errno = (
    ROOT / "trunk/user/rc/src/tests/ipv6_restart_policy.c"
).read_text()
assert "test_ipv6_restart_first_failure_errno_survives_later_operations" in restart_test_for_errno
assert "test_ipv6_restart_first_failure_errno_survives_later_operations();" in function_body(
    restart_test_for_errno, "int" + chr(10) + "main(void)"
)


restart_policy = (ROOT / "trunk/user/rc/src/ipv6_restart_policy.h").read_text()
restart_test = (ROOT / "trunk/user/rc/src/tests/ipv6_restart_policy.c").read_text()

lan_flush_helper = function_body(
    restart_policy, "ipv6_restart_prepare_lan_address_flush("
)
lan_flush_compact = "".join(lan_flush_helper.split())
assert "if(!prepare_lan_snapshot||!clear_global_addresses||!clear_status_out)returnEINVAL;" in lan_flush_compact
assert "status=prepare_lan_snapshot();" in lan_flush_compact
assert "if(status!=0)returnstatus;" in lan_flush_compact
assert "*clear_status_out=clear_global_addresses();" in lan_flush_compact
assert lan_flush_compact.index("status=prepare_lan_snapshot();") < lan_flush_compact.index("*clear_status_out=clear_global_addresses();")
for marker in (
    "test_lan_snapshot_failure_prevents_global_address_flush",
    "test_lan_snapshot_precedes_flush_and_flush_error_is_separate",
    "test_lan_snapshot_flush_gate_rejects_missing_callbacks",
):
    assert marker in restart_test
restart_test_main = function_body(restart_test, "int" + chr(10) + "main(void)")
for marker in (
    "test_lan_snapshot_failure_prevents_global_address_flush()",
    "test_lan_snapshot_precedes_flush_and_flush_error_is_separate()",
    "test_lan_snapshot_flush_gate_rejects_missing_callbacks()",
):
    assert marker in restart_test_main

enable_branch_marker = restart.index("if (ipv6_type == IPV6_DISABLED)")
enable_branch = restart[restart.index("\n\t} else {", enable_branch_marker):]
enable_compact = "".join(enable_branch.split())
lan_flush_call = (
    "ipv6_restart_prepare_lan_address_flush("
    "reset_lan6_vars,clear_all_addr6,&address_clear_status)"
)
assert lan_flush_call in enable_compact
lan_flush_gate = enable_compact.index("if(operation_status!=0){", enable_compact.index(lan_flush_call))
lan_reload = enable_compact.index("operation_status=reload_lan_addr6();", lan_flush_gate)
assert lan_flush_gate < lan_reload
assert "if(address_clear_status==0)" not in enable_compact
assert enable_compact.index("if(address_clear_status!=0)") < lan_reload
dhcp_stop = restart.index("operation_status = stop_dhcp6c();")
dhcp_stop_gate = restart.index(
    "if (!ipv6_restart_may_continue_after_dhcp6c_stop(operation_status))",
    dhcp_stop,
)
dhcp_stop_lock_release = restart.index(
    "dnsmasq_lifecycle_lock_release(dnsmasq_lock)", dhcp_stop_gate
)
dhcp_stop_return = restart.index("return restart_status;", dhcp_stop_lock_release)
lltd_stop_after_dhcp = restart.index("stop_lltd()", dhcp_stop_return)
httpd_stop_after_dhcp = restart.index("stop_httpd()", dhcp_stop_return)
upnp_stop_after_dhcp = restart.index("stop_upnp()", dhcp_stop_return)
dnsmasq_stop_after_dhcp = restart.index("stop_dns_dhcpd_locked()", dhcp_stop_return)
ipv6_cleanup_after_dhcp = restart.index("rc_ipv6_disable_cleanup_apply(", dhcp_stop_return)
dhcp_stop_policy = function_body(
    restart_policy, "ipv6_restart_may_continue_after_dhcp6c_stop("
)
assert "return stop_status == 0;" in dhcp_stop_policy
assert (
    dhcp_stop < dhcp_stop_gate < dhcp_stop_lock_release < dhcp_stop_return
    < lltd_stop_after_dhcp < httpd_stop_after_dhcp < upnp_stop_after_dhcp
    < dnsmasq_stop_after_dhcp < ipv6_cleanup_after_dhcp
)
assert "check_dhcp6c_stop_gate(EBUSY, 0);" in restart_test
assert "check_dhcp6c_stop_gate(EIO, 0);" in restart_test

# The IPv6-disabled branch must not spawn DNSMasq if its previous stop failed.
assert "ipv6_restart_may_start_dnsmasq_after_stop(" in restart_policy
assert "return stop_status == 0;" in function_body(
    restart_policy, "ipv6_restart_may_start_dnsmasq_after_stop("
)
assert "check_dnsmasq_start_gate(0, 1);" in restart_test
assert "check_dnsmasq_start_gate(EBUSY, 0);" in restart_test
assert "check_dnsmasq_start_gate(EIO, 0);" in restart_test
assert "check_dnsmasq_start_gate(-1, 0);" in restart_test
disabled_branch_start = restart.index("if (ipv6_type == IPV6_DISABLED)")
disabled_branch_end = restart.index("\n\t} else {", disabled_branch_start)
disabled_branch = restart[disabled_branch_start:disabled_branch_end]
dnsmasq_start_gate = disabled_branch.index(
    "if (ipv6_restart_may_start_dnsmasq_after_stop(dnsmasq_stop_status))"
)
dnsmasq_start_call = disabled_branch.index(
    "dnsmasq_start_status = start_dns_dhcpd_locked(0);"
)
assert dnsmasq_start_gate < dnsmasq_start_call
assert "IPv6 disable is not restarting DNSMasq because the previous stop was not confirmed" in disabled_branch

up = function_body(wan6, "int wan6_up(char *wan_ifname, int unit)")
snapshot_read = up.index("wan6_read_startup_snapshot(unit, &startup_snapshot)")
snapshot_error = up.index("if (status != 0)", snapshot_read)
type_copy = up.index("ipv6_type = startup_snapshot.ipv6_type;", snapshot_error)
disabled = up.index("if (ipv6_type == IPV6_DISABLED)", type_copy)
disabled_cleanup = up.index("return wan6_down(wan_ifname, unit);", disabled)
stop = up.index("stop_dhcp6c(", disabled_cleanup)
sit_start = up.index("start_sit_tunnel_with_snapshot(", stop)
native_branch = up.index("} else if (ipv6_type == IPV6_NATIVE_DHCP6)", sit_start)
dhcp_start = up.index("start_dhcp6c_with_settings(", native_branch)
assert snapshot_read < snapshot_error < type_copy < disabled < disabled_cleanup < stop < sit_start < native_branch < dhcp_start
assert "startup_snapshot.wan_dhcp_enabled" in up
assert "startup_snapshot.dns6_auto" in up
assert "startup_snapshot.lan6_auto" in up
assert "startup_snapshot.wan_hwaddr" in up
assert "start_dhcp6c(" not in up
assert "get_ipv6_type_status(" not in up
assert "wan6_read_nvram_match_status(" not in up
assert "wan6_read_unit_address_snapshot(" not in up
assert "start_sit_tunnel(" not in up
assert "allow_ra = startup_snapshot.allow_ra;" in up
assert "privacy_enabled = startup_snapshot.privacy_enabled;" in up

# Native startup failures may be positive errno-style statuses or negative
# errno-style returns. Capture the operation's actual error before rollback.
up_compact = "".join(up.split())
native_macro = wan6[wan6.index("#define WAN6_NATIVE_CHECK"):wan6.index("/* Keep the exported API")]
line_splice = chr(92) + chr(10)
crlf_line_splice = chr(92) + chr(13) + chr(10)
native_macro_compact = "".join(
    native_macro.replace(crlf_line_splice, "").replace(line_splice, "").split()
)
assert "errno=0;status=(operation);" in native_macro_compact
assert "failure_errno=status>0?status:(errno>0?errno:EIO);" in native_macro_compact

native_address_eval = up_compact.index(
    'errno=0;status=WAN6_EVAL_STATUS(eval("ip","-6","addr","add",addr6_text,"dev",wan_ifname));'
)
native_address_failure = up_compact.index("if(status!=0){", native_address_eval)
native_address_capture = up_compact.index(
    "failure_errno=status>0?status:(errno>0?errno:EIO);",
    native_address_failure,
)
native_address_goto = up_compact.index("gotonative_failed;", native_address_capture)
assert native_address_eval < native_address_failure < native_address_capture < native_address_goto

native_failed = up_compact.index("native_failed:")
native_failure_capture = up_compact.index(
    "if(failure_errno==0)failure_errno=status>0?status:(errno>0?errno:EIO);",
    native_failed,
)
native_rollback = up_compact.index("if(dhcp6_client_started)", native_failure_capture)
native_failure_log = up_compact.index(
    'logmessage("WANIPv6","nativestartupfailedat%son%s(status=%d)",',
    native_rollback,
)
native_failure_restore = up_compact.index(
    "errno=failure_errno>0?failure_errno:EIO;", native_failure_log
)
native_failure_return = up_compact.index(
    "returnstatus?status:-1;", native_failure_restore
)
assert (
    native_failed < native_failure_capture < native_rollback
    < native_failure_log < native_failure_restore < native_failure_return
)

native_partial_stop = up_compact.index("operation_status=stop_dhcp6c();", native_rollback)
native_stop_capture = up_compact.index(
    "stop_errno=operation_status>0?operation_status:(errno>0?errno:EIO);",
    native_partial_stop,
)
native_stop_log = up_compact.index(
    'logmessage("WANIPv6","failedtostoppartiallystartedDHCPv6client;retainingnativestate(status=%d)",operation_status);',
    native_stop_capture,
)
native_stop_restore = up_compact.index("errno=stop_errno;", native_stop_log)
native_stop_return = up_compact.index("returnoperation_status;", native_stop_restore)
assert native_partial_stop < native_stop_capture < native_stop_log < native_stop_restore < native_stop_return


dhcp_start_helper = function_body(
    wan6, "static int\nstart_dhcp6c_with_settings("
)
assert "wan6_dhcp_startup_values_read_with(" not in dhcp_start_helper
assert "wan6_read_dhcp_integer_snapshot(" not in dhcp_start_helper
assert "if (!wan_hwaddr_snapshot)" in dhcp_start_helper
assert "errno = EINVAL;" in dhcp_start_helper
assert "return EINVAL;" in dhcp_start_helper
assert "rc_wan_nvram_copy_snapshot(" not in dhcp_start_helper
assert "ether_atoe(wan_hwaddr_snapshot, ea)" in dhcp_start_helper
assert "ip6_wan_dhcp" not in dhcp_start_helper
assert "ip6_dns_auto" not in dhcp_start_helper
assert "ip6_lan_auto" not in dhcp_start_helper
dhcp_start_wrapper = function_body(
    wan6, "int start_dhcp6c(char *wan_ifname, int *client_started)"
)
assert "wan6_read_dhcp_startup_values_snapshot(" in dhcp_start_wrapper
assert "settings_snapshot.wan_hwaddr" in dhcp_start_wrapper
assert "start_dhcp6c_with_settings(" in dhcp_start_wrapper

dhcp_startup_reader = function_body(wan6, "wan6_read_dhcp_startup_values_snapshot(")
reader_begin = dhcp_startup_reader.index("wan6_snapshot_transaction_begin(&transaction)")
reader_values = dhcp_startup_reader.index("wan6_dhcp_startup_values_read_with(")
reader_end = dhcp_startup_reader.index("wan6_snapshot_transaction_end(&transaction)")
reader_close_status = dhcp_startup_reader.index("if (status == 0)", reader_end)
reader_invalidate = dhcp_startup_reader.index("memset(snapshot, 0, sizeof(*snapshot))", reader_close_status)
assert reader_begin < reader_values < reader_end < reader_close_status < reader_invalidate
startup_reader = function_body(wan6, "wan6_read_startup_snapshot(int unit, struct wan6_startup_snapshot *snapshot)")
assert "wan6_startup_snapshot_read_with(" in startup_reader
sit_impl = function_body(wan6, "start_sit_tunnel_with_snapshot(")
assert "snapshot->sit_remote" in sit_impl
assert "snapshot->sit_relay" in sit_impl
assert "snapshot->sixrd_size4" in sit_impl
assert "snapshot->sit_mtu" in sit_impl and "snapshot->sit_ttl" in sit_impl
assert "wan6_read_sit_6rd_parameters(" not in sit_impl
assert "wan6_read_nvram_int_status(" not in sit_impl
# A separate LAN-address rollback snapshot remains a deliberate late read.
# The activation-specific relay/timer keys must never be fetched in this body.
for activation_key in (
    "ip6_6in4_remote",
    "ip6_6to4_relay",
    "wan0_6rd_size",
    "wan0_6rd_relay",
    "ip6_sit_mtu",
    "ip6_sit_ttl",
):
    assert activation_key not in sit_impl

snapshot_reader = function_body(wan6_snapshot_policy, "wan6_startup_snapshot_read_with(")
service_read = snapshot_reader.index('get_value(context, "ip6_service", &service_value)')
dhcp_values_read = snapshot_reader.index("wan6_dhcp_startup_values_read_with(")
address_branch = snapshot_reader.index("candidate.ipv6_type == sixin4_type")
transaction_close = snapshot_reader.index("end_transaction(context)")
dns_static_decision = snapshot_reader.index("wan_ipv6_service_dns_static_status(")
dns_first_value = snapshot_reader.index("dns_names[dns_index]")
assert service_read < dhcp_values_read < address_branch
assert address_branch < dns_static_decision < dns_first_value < transaction_close
assert "candidate.wan_hwaddr" in snapshot_reader
assert "candidate.dns6_auto = dhcp_values.dns6_auto" in snapshot_reader
assert "candidate.lan6_auto = dhcp_values.lan6_auto" in snapshot_reader
assert "dns_auto_is_manual = dhcp_values.dns_auto_is_manual" in snapshot_reader

dhcp_values_reader = function_body(
    wan6_snapshot_policy, "wan6_dhcp_startup_values_read_with("
)
dhcp_wan = dhcp_values_reader.index('"ip6_wan_dhcp"')
dhcp_dns = dhcp_values_reader.index('"ip6_dns_auto"')
dhcp_lan = dhcp_values_reader.index('"ip6_lan_auto"')
dhcp_mac = dhcp_values_reader.index('"wan_hwaddr"')
assert dhcp_wan < dhcp_dns < dhcp_lan < dhcp_mac
assert "wan6_dhcp_flags_validate(dhcp_flags, 3U)" in dhcp_values_reader
assert 'rc_wan_nvram_match_status(0,dns_auto_value,"0",&candidate.dns_auto_is_manual)' in "".join(dhcp_values_reader.split())
assert "candidate.wan_hwaddr" in dhcp_values_reader
assert "test_exported_startup_reader_keeps_flags_and_mac_in_one_generation" in wan6_snapshot_test
assert "test_exported_startup_reader_invalidates_failed_mac_read" in wan6_snapshot_test
assert "test_exported_startup_reader_preserves_exact_dns_mode_and_skips_unused_mac" in wan6_snapshot_test
assert "test_dhcp_identity_uses_the_same_startup_generation" in wan6_snapshot_test
assert "test_dhcp_identity_read_failure_invalidates_startup" in wan6_snapshot_test
assert "test_dhcp_flags_share_service_transaction" in wan6_snapshot_test
assert "test_dhcp_manual_dns_is_snapshotted_with_the_service_selector" in wan6_snapshot_test
assert 'context, 0, "gate6"' in snapshot_reader
assert '"ip6_6in4_remote"' in snapshot_reader and '"ip6_6to4_relay"' in snapshot_reader
assert '"ip6_sit_mtu"' in snapshot_reader and '"ip6_sit_ttl"' in snapshot_reader
assert '"6rd_size"' in snapshot_reader and '"6rd_relay"' in snapshot_reader
assert "memset(snapshot, 0" in snapshot_reader
assert "test_6rd_snapshot_is_coherent_across_generation_change" in wan6_snapshot_test
assert "test_dhcp_flags_share_service_transaction" in wan6_snapshot_test
assert "test_read_or_close_failure_invalidates_every_field" in wan6_snapshot_test


callback_snapshot_reader = function_body(
    wan6_callback_policy, "wan6_dhcp_callback_snapshot_read_with("
)
callback_service = callback_snapshot_reader.index(
    'get_value(context, "ip6_service", &service_value)'
)
callback_lan_flag = callback_snapshot_reader.index('"ip6_lan_auto"')
callback_dns_guard = callback_snapshot_reader.index(
    "if (status == 0 && include_dns_settings)"
)
callback_dns_flag = callback_snapshot_reader.index('"ip6_dns_auto"')
callback_flag_validation = callback_snapshot_reader.index(
    "wan6_dhcp_flags_validate("
)
callback_close = callback_snapshot_reader.index("end_transaction(context)")
assert (
    callback_service < callback_lan_flag < callback_dns_guard
    < callback_dns_flag < callback_flag_validation < callback_close
)
assert "include_dns_settings ? 2U : 1U" in callback_snapshot_reader
assert "(include_dns_settings != 0 && include_dns_settings != 1)" in callback_snapshot_reader
assert "test_callback_selector_and_flags_share_one_generation" in wan6_callback_test
assert "test_read_error_invalidates_the_whole_callback_snapshot" in wan6_callback_test
assert "test_close_error_invalidates_the_whole_callback_snapshot" in wan6_callback_test

callback_reader = function_body(wan6, "wan6_read_dhcp_callback_snapshot(")
assert "wan6_dhcp_callback_snapshot_read_with(" in callback_reader
assert "include_dns_settings" in callback_reader
callback_main = function_body(wan6, "int dhcp6c_main(int argc, char **argv)")
callback_reason_read = callback_main.index('callback_reason = getenv("REASON");')
callback_snapshot_call = callback_main.index(
    "settings_status = wan6_read_dhcp_callback_snapshot("
)
callback_snapshot_arguments = callback_main[
    callback_snapshot_call:callback_main.index(";", callback_snapshot_call)
]
assert callback_reason_read < callback_snapshot_call
assert "&callback_snapshot" in callback_snapshot_arguments
assert "!(callback_reason != NULL" in callback_snapshot_arguments
assert 'strcmp(callback_reason, "LAN_PD_EXPIRE") == 0' in callback_snapshot_arguments
assert "callback_snapshot.ipv6_type" in callback_main
callback_dns_pending = callback_main.index(
    "dns_refresh_pending = wan6_dns_refresh_required(dns_status);"
)
callback_session_unlock = callback_main.index(
    "dhcp6c_callback_session_unlock(callback_fd)", callback_dns_pending
)
callback_dns_defer = callback_main.index(
    "wan6_dhcp_callback_refresh_dns_after_unlock(", callback_session_unlock
)
callback_dns_refresh = callback_main.index(
    'refresh_resolvconf_nonfatal("DHCPv6 DNS reconciliation", 0)',
    callback_dns_defer,
)
callback_error_return = callback_main.index(
    "if (callback_status < 0)", callback_dns_refresh
)
assert (
    callback_dns_pending < callback_session_unlock < callback_dns_defer
    < callback_dns_refresh < callback_error_return
)
assert "refresh_resolvconf_nonfatal(" not in callback_main[:callback_session_unlock]
callback_refresh_policy = function_body(
    wan6_callback_policy, "wan6_dhcp_callback_refresh_dns_after_unlock("
)
assert "refresh_required != 0 && unlock_status == 0" in callback_refresh_policy
assert "test_dns_refresh_waits_until_callback_lock_is_released" in wan6_callback_test
assert "callback_snapshot.lan6_auto" in callback_main
assert "callback_snapshot.dns6_auto" in callback_main
assert "get_ipv6_type_status(" not in callback_main
assert "wan6_read_dhcp_integer_snapshot(" not in callback_main
assert "ip6_service" not in callback_main

wan6_teardown_policy = (ROOT / "trunk/user/rc/src/wan6_teardown_policy.h").read_text()
wan6_teardown_test = (ROOT / "trunk/user/rc/src/tests/wan6_teardown_policy.c").read_text()

assert "wan6_lltd_restart_config_status(" in wan6_teardown_policy
assert "wan6_lltd_restart_after_stop(" in wan6_teardown_policy
assert "test_lltd_restart_configuration_is_fail_closed" in wan6_teardown_test
assert "test_lltd_restart_requires_successful_prior_stop" in wan6_teardown_test
assert "wan6_teardown_config_snapshot_read_with(" in wan6_teardown_policy
assert "test_teardown_selector_and_runtime_ifname_share_one_generation();" in wan6_teardown_test
down = function_body(wan6, "static int" + chr(10) + "wan6_down_internal(")
down_compact = "".join(down.split())
ds = down_compact.index("stop_dhcp6c(")
teardown_read = down_compact.index("wan6_teardown_config_snapshot_read_with(", ds)
teardown_error = down_compact.index("if(status!=0)", teardown_read)
teardown_return = down_compact.index("returnstatus;", teardown_error)
service_snapshot = down_compact.index("ipv6_type=teardown_snapshot.ipv6_type", teardown_return)
identity_snapshot = down_compact.index("previous_ifname=teardown_snapshot.previous_ifname", service_snapshot)
dip = down_compact.index(
    "wan6_interface_presence_read(previous_ifname,&previous_if_exists)", identity_snapshot)
sit_probe = down_compact.index("wan6_interface_presence_read(IFNAME_SIT,&sit_if_exists)", dip)
assert ds < teardown_read < teardown_error < teardown_return < service_snapshot < identity_snapshot < dip < sit_probe
assert down_compact.count("if(presence_status!=0)") == 2
assert "is_interface_exist(" not in down
assert "if(strcmp(wan6_ifname,IFNAME_SIT)==0&&sit_if_exists)" in down_compact
assert 'get_wan_unit_value(unit, "ifname6")' not in down
assert "get_ipv6_type_status(" not in down
assert 'get_wan_unit_value_copy_status(unit,"ifname6"' not in down_compact
presence_reader = function_body(wan6, "wan6_interface_presence_read(const char *ifname, int *present)")
assert "get_interface_index(ifname)" in presence_reader
assert "probe_errno = errno;" in presence_reader
assert "wan6_interface_presence_status(ifindex, probe_errno, present)" in presence_reader
assert "probe_errno == ENODEV || probe_errno == ENXIO" in wan6_teardown_policy
assert "test_interface_presence_probe_distinguishes_absence_from_errors" in wan6_teardown_test
assert "wan6_teardown_needs_previous_interface_cleanup(" in down


callback = function_body(wan6, "int dhcp6c_main(int argc, char **argv)")
cr = callback.index(
    "settings_status = wan6_read_dhcp_callback_snapshot("
)
cr_end = callback.index(";", cr)
callback_snapshot_call = callback[cr:cr_end]
assert 'callback_reason = getenv("REASON");' in callback[:cr]
assert "&callback_snapshot" in callback_snapshot_call
assert 'strcmp(callback_reason, "LAN_PD_EXPIRE") == 0' in callback_snapshot_call
ce = callback.index("if (settings_status != 0)", cr)
csaved = callback.index("saved_errno = settings_status;", ce)
cu = callback.index("dhcp6c_callback_session_unlock(callback_fd)", csaved)
cunlock_errno = callback.index(
    "unlock_errno = unlock_status != 0 ? (errno > 0 ? errno : EIO) : 0;",
    cu,
)
cle = callback.index("if (unlock_status != 0)", cunlock_errno)
clog = callback.index(
    "cannot release callback session lock after settings snapshot failure",
    cle,
)
cprimary = callback.index(
    "errno = dhcp6c_callback_primary_errno(saved_errno, unlock_errno);",
    clog,
)
cret = callback.index("return -1;", cprimary)
ct = callback.index("callback_snapshot.ipv6_type", ce)
cf = callback.index("if (ipv6_type != IPV6_NATIVE_DHCP6)", ct)
assert cr < ce < csaved < cu < cunlock_errno < cle < clog < cprimary < cret < ct < cf
assert "errno = saved_errno;" not in callback
assert "get_ipv6_type_status(" not in callback
assert "wan6_read_dhcp_integer_snapshot(" not in callback

restore = function_body(rc, "nvram_restore_defaults(int *optional_status)")
ri = restore.index("get_ipv6_type_status(&nvram_ipv6_type)")
assert "return -1;" in restore[ri:]
assert "ipv6_disable_required=(ipv6_boot_type_status!=0||!ipv6_enabled);" in router_init_compact
assert "type_read_status = get_ipv6_type_status(&updated_ipv6_type);" in rc
assert 'nvram_safe_get("ip6_service")' not in netutils


assert "get_lan6_service_type(" not in net_lan6
assert "get_ipv6_type()" not in net_lan6
service_option_reader = function_body(
    net_lan6, "lan6_read_service_option_snapshot("
)
assert "lan6_service_option_snapshot_read_with(" in service_option_reader
assert '"ip6_service"' in service_option_reader
assert "option_key" in service_option_reader
service_option_policy = function_body(
    lan6_snapshot_policy, "lan6_service_option_snapshot_read_with("
)
service_read = service_option_policy.index("get_value, context, service_key")
option_read = service_option_policy.index("get_value, context, option_key")
transaction_close = service_option_policy.index("end_transaction(context)")
assert service_read < option_read < transaction_close
assert "selected_type != disabled_type" in service_option_policy

reset_lan6 = function_body(net_lan6, "int reset_lan6_vars(void)")
lan_config_read = reset_lan6.index("lan6_read_reset_snapshot(&snapshot)")
lan_config_error = reset_lan6.index("if (status != 0)", lan_config_read)
lan_config_return = reset_lan6.index("return status;", lan_config_error)
lan_publish = reset_lan6.index('nvram_set_temp("lan_addr6", addr6s)')
assert "get_lan6_service_type(" not in reset_lan6
assert lan_config_read < lan_config_error < lan_config_return < lan_publish
snapshot = function_body(net_lan6, "lan6_read_reset_snapshot(struct lan6_reset_snapshot *snapshot)")
assert "lan6_reset_snapshot_read_with(" in snapshot
assert "snapshot->ipv6_type" in snapshot
assert "rc_lan_addr6_static_mode_status(" in snapshot
assert "rc_lan_addr6_legacy_prefix_size(" in snapshot
snapshot_reader = function_body(lan6_snapshot_policy, "lan6_reset_snapshot_read_with(")
for setting in ("service_key", "auto_key", "address_key", "size_key"):
    assert setting in snapshot_reader
assert snapshot_reader.index("begin_transaction(context)") < snapshot_reader.index("get_value, context, service_key")
assert snapshot_reader.index("get_value, context, service_key") < snapshot_reader.index("get_value, context, address_key")
assert snapshot_reader.index("end_transaction(context)") > snapshot_reader.index("get_value, context, service_key")
assert "ipv6_service_type_parse_status(" in snapshot_reader
assert "native_static_type" in snapshot_reader and "sixin4_type" in snapshot_reader
for marker in (
    "test_service_and_dynamic_config_share_generation",
    "test_service_selector_and_dependent_options_share_one_generation",
    "test_disabled_service_skips_dependent_option_read",
    "test_option_snapshot_failures_clear_outputs_and_close_transaction",
    "test_static_tunnel_and_excluded_modes_keep_dependency_rules",
    "test_missing_and_unknown_service_fall_back_to_disabled",
    "test_transaction_failure_never_publishes_partial_values",
    "test_host_address_and_service_type_publish_atomically",
):
    assert marker in lan6_snapshot_test
radv_status_getter = function_body(
    net_lan6, "int get_lan_radv_enabled_status(int *enabled)"
)
assert 'lan6_read_service_option_snapshot(\n\t\t"ip6_lan_radv"' in radv_status_getter
assert "get_lan6_service_type(" not in radv_status_getter
assert "lan6_read_config_value_status(" not in radv_status_getter
assert radv_status_getter.index("lan6_read_service_option_snapshot(") < radv_status_getter.index("ipv6_type == IPV6_DISABLED")
radv_getter = function_body(net_lan6, "int is_lan_radv_on(void)")
radv_read = radv_getter.index("lan6_read_service_option_snapshot(")
radv_disabled = radv_getter.index("ipv6_type == IPV6_DISABLED", radv_read)
radv_parse = radv_getter.index("rc_lan_addr6_radv_enabled_status(", radv_disabled)
assert radv_read < radv_disabled < radv_parse
assert "get_lan6_service_type(" not in radv_getter
assert "lan6_read_config_value_status(" not in radv_getter

static_getter = function_body(net_lan6, "int is_lan_addr6_static(void)")
assert "lan6_read_reset_snapshot(&snapshot)" in static_getter
assert "get_lan6_service_type(" not in static_getter
assert "return snapshot.is_static;" in static_getter

dhcp_mode_wrapper = function_body(net_lan6, "int get_lan_dhcp6s_mode(void)")
assert "status = get_lan_dhcp6s_mode_status(&mode);" in dhcp_mode_wrapper
assert "if (status != 0)" in dhcp_mode_wrapper and "return -1;" in dhcp_mode_wrapper

dhcp_mode_getter = function_body(
    net_lan6, "int get_lan_dhcp6s_mode_status(int *mode)"
)
mode_snapshot_read = dhcp_mode_getter.index(
    'lan6_read_service_option_snapshot(\n\t\t"ip6_lan_dhcp"'
)
mode_disabled = dhcp_mode_getter.index("ipv6_type == IPV6_DISABLED", mode_snapshot_read)
mode_parse = dhcp_mode_getter.index("rc_lan_addr6_legacy_integer_status(", mode_disabled)
mode_error = dhcp_mode_getter.index("if (status != 0)", mode_parse)
mode_bounds = dhcp_mode_getter.index("parsed_mode < 0 || parsed_mode > 3", mode_error)
mode_publish = dhcp_mode_getter.index("*mode = parsed_mode;", mode_bounds)
assert mode_snapshot_read < mode_disabled < mode_parse < mode_error < mode_bounds < mode_publish
assert "get_lan6_service_type(" not in dhcp_mode_getter
assert "lan6_read_config_value_status(" not in dhcp_mode_getter
assert 'nvram_get_int("ip6_lan_dhcp")' not in dhcp_mode_getter

dhcp_irt = function_body(
    net_lan6, "int get_lan_dhcp6s_irt_status(int *irt)"
)
irt_snapshot_read = dhcp_irt.index("lan6_read_reset_snapshot(&snapshot)")
irt_snapshot_error = dhcp_irt.index("if (status != 0)", irt_snapshot_read)
irt_disabled = dhcp_irt.index("snapshot.ipv6_type == IPV6_DISABLED", irt_snapshot_error)
irt_policy_apply = dhcp_irt.index(
    "return rc_lan_addr6_lifetime_status(0, snapshot.is_static, irt);",
    irt_disabled)
assert irt_snapshot_read < irt_snapshot_error < irt_disabled < irt_policy_apply
assert "get_lan6_service_type(" not in dhcp_irt
assert "rc_lan_addr6_lifetime_status(" in lan6_policy
irt_wrapper = function_body(net_lan6, "int get_lan_dhcp6s_irt(void)")
assert "get_lan_dhcp6s_irt_status(&irt)" in irt_wrapper
assert "if (status != 0)" in irt_wrapper and "return -1;" in irt_wrapper

radv_status = function_body(
    net_lan6, "int get_lan_radv_enabled_status(int *enabled)"
)
radv_snapshot_read = radv_status.index(
    'lan6_read_service_option_snapshot(\n\t\t"ip6_lan_radv"'
)
radv_disabled = radv_status.index("ipv6_type == IPV6_DISABLED", radv_snapshot_read)
radv_parse = radv_status.index("rc_lan_addr6_radv_enabled_status(", radv_disabled)
assert radv_snapshot_read < radv_disabled < radv_parse
assert "return 0;" in radv_status[radv_disabled:radv_parse]
assert "get_lan6_service_type(" not in radv_status
assert "lan6_read_config_value_status(" not in radv_status
assert "return status;" in radv_status
integer_policy = function_body(
    lan6_policy, "rc_lan_addr6_legacy_integer_status("
)
assert "if (read_status != 0)" in integer_policy

scalar_reader = function_body(
    net_lan6, "lan6_read_config_value_status(const char *param_name,"
)
assert "rc_wan_nvram_copy_snapshot(" in scalar_reader
assert "lan6_snapshot_transaction_begin" in scalar_reader
assert "lan6_snapshot_transaction_get" in scalar_reader
assert "lan6_snapshot_transaction_end" in scalar_reader
reload_lan_addr6 = function_body(net_lan6, "int reload_lan_addr6(void)")
reload_snapshot_read = reload_lan_addr6.index(
    'lan6_read_service_option_snapshot(\n\t\t"lan_addr6"'
)
reload_disabled = reload_lan_addr6.index(
    "ipv6_type == IPV6_DISABLED", reload_snapshot_read
)
reload_validate = reload_lan_addr6.index(
    "lan6_host_address_text_status(lan_addr6)", reload_disabled
)
reload_apply = reload_lan_addr6.index(
    "rc_lan_addr6_reload_from_snapshot_with_recovery(", reload_validate
)
assert reload_snapshot_read < reload_disabled < reload_validate < reload_apply
assert "preserving current bridge state" in reload_lan_addr6
assert "lan6_read_config_value_status(" not in reload_lan_addr6

lan6_add_callback = function_body(net_lan6, "add_lan_addr6_for_reload(void *context)")
lan6_restore_callback = function_body(net_lan6, "restore_lan_addr6_for_reload(void *context)")
for callback, operation in (
    (lan6_add_callback, 'eval("ip", "-6", "addr", "add", lan_addr6, "dev", IFNAME_BR)'),
    (lan6_restore_callback, 'eval("ip", "-6", "addr", "replace", lan_addr6, "dev", IFNAME_BR)'),
):
    clear_errno = callback.index("errno = 0;")
    launch = callback.index(operation, clear_errno)
    normalize = callback.index(
        "rc_service_eval_failure_errno(command_status, errno)", launch
    )
    assert clear_errno < launch < normalize

lan_addr6_host_snapshot = function_body(
    net_lan6, "int get_lan_addr6_host_snapshot_status("
)
host_snapshot_read = lan_addr6_host_snapshot.index(
    'lan6_read_service_option_snapshot(\n\t\t"lan_addr6"'
)
host_publish = lan_addr6_host_snapshot.index(
    "return lan6_host_address_snapshot_publish_status("
)
assert host_snapshot_read < host_publish
assert "lan6_read_config_value_status(" not in lan_addr6_host_snapshot
host_publish_policy = function_body(
    lan6_snapshot_policy, "lan6_host_address_snapshot_publish_status("
)
host_default = host_publish_policy.index("*ipv6_type = disabled_type;")
host_read_error = host_publish_policy.index("if (read_status != 0)")
host_length_check = host_publish_policy.index("if (length >= host_address_size)")
host_copy = host_publish_policy.index("memcpy(host_address, address, length)")
host_type_commit = host_publish_policy.index("*ipv6_type = selected_type;", host_copy)
assert host_default < host_read_error < host_length_check < host_copy < host_type_commit

radv_getter = function_body(net_lan6, "int is_lan_radv_on(void)")
assert "rc_lan_addr6_radv_enabled_status(" in radv_getter
assert "if (status != 0)" in radv_getter and "return -1;" in radv_getter
assert 'nvram_invmatch("ip6_lan_radv", "0")' not in radv_getter
radv_policy = function_body(lan6_policy, "rc_lan_addr6_radv_enabled_status(")
assert "if (read_status != 0)" in radv_policy
assert 'strcmp(value, "0") != 0' in radv_policy


firewall = (ROOT / "trunk/user/rc/src/firewall_ex.c").read_text()
ipv4_filter = function_body(firewall, "ipt_filter_rules(char *man_if")
ipv4_read = ipv4_filter.index("get_ipv6_type_status(&ipv6_type)")
ipv4_error = ipv4_filter.index("if (ipv6_type_status != 0)", ipv4_read)
ipv4_file = ipv4_filter.index('firewall_open_rule_file(ipt_file, "IPv4 filter")')
assert ipv4_read < ipv4_error < ipv4_file
assert "return firewall_restore_transaction_encode_builder_error(ipv6_type_status);" in ipv4_filter[ipv4_error:ipv4_file]
assert "get_ipv6_type()" not in ipv4_filter

ipv6_filter = function_body(firewall, "ip6t_filter_rules(char *man_if")
ipv6_read = ipv6_filter.index("get_ipv6_type_status(&ipv6_type)")
ipv6_error = ipv6_filter.index("if (ret != 0)", ipv6_read)
ipv6_file = ipv6_filter.index('firewall_open_rule_file(ipt_file, "IPv6 filter")')
assert ipv6_read < ipv6_error < ipv6_file
assert "return firewall_restore_transaction_encode_builder_error(ret);" in ipv6_filter[ipv6_error:ipv6_file]
assert "get_ipv6_type()" not in ipv6_filter

nat_rules = function_body(firewall, "ipt_nat_rules(char *man_if")
nat_read = nat_rules.index("get_ipv6_type_status(&ipv6_type)")
nat_guard = nat_rules.rfind("if (is_use_dmz) {", 0, nat_read)
nat_error = nat_rules.index("if (firewall_status != 0)", nat_read)
nat_file = nat_rules.index('firewall_open_rule_file(ipt_file, "IPv4 NAT")')
assert 0 <= nat_guard < nat_read < nat_error < nat_file
assert "return firewall_restore_transaction_encode_builder_error(firewall_status);" in nat_rules[nat_error:nat_file]
assert "get_ipv6_type()" not in nat_rules


lan_hosts = function_body(net_lan, "create_hosts_lan_internal(")
hosts_snapshot = lan_hosts.index("get_lan_addr6_host_snapshot_status(")
hosts_error = lan_hosts.index("if (ipv6_type_status != 0)", hosts_snapshot)
hosts_return = lan_hosts.index("return ipv6_type_status;", hosts_error)
hosts_open = lan_hosts.index("dnsmasq_file_open(hostname_temp)")
hosts_ipv6 = lan_hosts.index("if (ipv6_type != IPV6_DISABLED)", hosts_open)
assert hosts_snapshot < hosts_error < hosts_return < hosts_open < hosts_ipv6
assert "get_ipv6_type_status(" not in lan_hosts
assert "get_lan_addr6_host_status(" not in lan_hosts
assert "get_lan_addr6_host(" not in lan_hosts
assert "get_ipv6_type()" not in lan_hosts

lan_start = function_body(net_lan, "start_lan(int is_ap_mode")
start_read = lan_start.index("get_ipv6_type_status(&ipv6_type)")
start_error = lan_start.index("if (ipv6_type_status != 0)", start_read)
type_record = lan_start.index(
    "rc_service_start_record_first_failure(",
    lan_start.index("operation_status = ipv6_type_status;", start_error),
)
start_reload = lan_start.index("operation_status = reload_lan_addr6();", start_error)
reload_record = lan_start.index(
    "rc_service_start_record_first_failure(",
    start_reload,
)
reload_diagnostic = lan_start.index(
    "LAN IPv6 address reload failed (status=%d)",
    reload_record,
)
start_bridge = lan_start.index("operation_status = config_bridge(is_ap_mode);")
bridge_record = lan_start.index(
    "rc_service_start_record_first_failure(",
    start_bridge,
)
errno_restore = lan_start.index(
    "rc_service_lifecycle_restore_errno(start_errno);",
    bridge_record,
)
assert start_read < start_error < type_record < start_reload
assert start_reload < reload_record < reload_diagnostic
assert reload_diagnostic < start_bridge < bridge_record < errno_restore
assert "start_status = rc_first_service_start_status(" not in lan_start
assert "get_ipv6_type()" not in lan_start


ftp_config = function_body(storage, "write_vsftpd_conf(void)")
ftp_config_compact = "".join(ftp_config.split())
ftp_ipv6_read = ftp_config_compact.index(
    'storage_read_transaction_string_status(&transaction,"ip6_service",'
)
ftp_transaction_end = ftp_config_compact.index(
    "transaction_end_status=nvram_transaction_end(&transaction);"
)
ftp_ipv6_parse = ftp_config_compact.index("ipv6_service_type_parse_value_status(")
ftp_error = ftp_config_compact.index("if(ipv6_type_status!=0)", ftp_ipv6_parse)
ftp_stage = ftp_config_compact.index(
    'ftp_config_file_open("/etc/vsftpd.conf",&staged,&fp)'
)
ftp_listener = ftp_config_compact.index("if(ipv6_type!=IPV6_DISABLED)")
assert (
    ftp_config_compact.index("nvram_transaction_begin(&transaction)") <
    ftp_ipv6_read < ftp_transaction_end < ftp_ipv6_parse <
    ftp_error < ftp_stage < ftp_listener
)
assert "get_ipv6_type_status(" not in ftp_config
assert "get_ipv6_type()" not in ftp_config
assert "ipv6_service_status" in ftp_config
assert "test_standard_value_parser_preserves_service_type_compatibility" in (
    ROOT / "trunk/user/shared/src/tests/ipv6_service_type_policy.c"
).read_text()

nfs_exports = function_body(storage, "write_nfsd_exports(void)")
nfs_override = nfs_exports.index("if (exports_override_state == 1)")
nfs_snapshot_read = nfs_exports.index("storage_nfs_export_read_acl_snapshot(")
nfs_type_read = nfs_exports.index(
    "storage_nfs_export_ipv6_service_type_status(", nfs_snapshot_read
)
nfs_type_error = nfs_exports.index(
    "if (acl_nvram_status != 0)", nfs_type_read
)
nfs_acl = nfs_exports.index("if (ipv6_type != IPV6_DISABLED)")
nfs_mounts = nfs_exports.index("procpt = fopen(PROC_MOUNTS_FILE")
nfs_stage = nfs_exports.index("fd = mkstemp(staged_path)", nfs_mounts)
nfs_snapshot = function_body(
    nfs_export_policy, "storage_nfs_export_read_acl_snapshot("
)
for key in (
    "lan_ipaddr_t", "lan_netmask_t", "lan_ipaddr", "lan_netmask",
    "ip6_lan_addr", "ip6_lan_size", "ip6_service", "sw_mode",
    "vpns_enable", "vpns_vuse", "vpns_vnet", "vpns_type", "vpns_ov_mode",
):
    assert '"' + key + '"' in nfs_snapshot, key
assert "ipv6_service_type_parse_value_status" in nfs_export_policy
assert "storage_nfs_export_ipv6_service_type_status(" in nfs_exports
assert "get_ipv6_type_status(" not in nfs_exports
assert "goto acl_nvram_error;" in nfs_exports
assert nfs_override < nfs_snapshot_read < nfs_type_read < nfs_type_error < nfs_acl < nfs_mounts < nfs_stage
assert "storage_nfs_export_nvram_copy(" not in nfs_exports
assert "nvram_get_int(" not in nfs_exports
assert "get_ap_mode()" not in nfs_exports
assert "get_ipv6_type()" not in nfs_exports

wan_vlan = function_body(net_wan, "config_vinet_wan(void)")
wan_ipv6_read = wan_vlan.index("get_ipv6_type_status(&ipv6_type)")
wan_ipv6_error = wan_vlan.index("if (ipv6_type_status != 0)", wan_ipv6_read)
wan_vlan_side_effect = wan_vlan.index("hw_vlan_tx_map(", wan_ipv6_error)
wan_vlan_parent = wan_vlan.index("if (ipv6_type != IPV6_DISABLED)", wan_vlan_side_effect)
wan_vlan_final = wan_vlan.index("if (ipv6_type != IPV6_DISABLED)", wan_vlan_parent + 1)
assert wan_ipv6_read < wan_ipv6_error < wan_vlan_side_effect < wan_vlan_parent < wan_vlan_final
assert "get_ipv6_type()" not in wan_vlan

wan_wisp = function_body(net_wan, "config_apcli_wisp(void)")
wisp_read = wan_wisp.index("get_ipv6_type_status(&ipv6_type)")
wisp_error = wan_wisp.index("if (ipv6_type_status != 0)", wisp_read)
wisp_mutation = wan_wisp.index("ifconfig(man_ifname", wisp_error)
wisp_ipv6 = wan_wisp.index("if (ipv6_type != IPV6_DISABLED)", wisp_mutation)
wisp_publish = wan_wisp.index('set_wan_unit_value_status(0, "ifname"', wisp_ipv6)
assert wisp_read < wisp_error < wisp_mutation < wisp_ipv6 < wisp_publish
assert "get_ipv6_type()" not in wan_wisp


wan_router_hosts = function_body(net_wan, "update_hosts_router(const char *lan_ipaddr)")
router_hosts_snapshot = wan_router_hosts.index("get_lan_addr6_host_snapshot_status(")
router_hosts_error = wan_router_hosts.index(
    "if (ipv6_type_status != 0)", router_hosts_snapshot
)
router_hosts_return = wan_router_hosts.index("return ipv6_type_status;", router_hosts_error)
router_hosts_stage = wan_router_hosts.index("dnsmasq_file_open(hostname_temp)")
router_hosts_ipv6 = wan_router_hosts.index(
    "if (ipv6_type != IPV6_DISABLED)", router_hosts_stage
)
assert router_hosts_snapshot < router_hosts_error < router_hosts_return < router_hosts_stage < router_hosts_ipv6
assert "get_ipv6_type_status(" not in wan_router_hosts
assert "get_lan_addr6_host_status(" not in wan_router_hosts
assert "get_lan_addr6_host(" not in wan_router_hosts
assert "get_ipv6_type()" not in wan_router_hosts


wan_udhcpc = function_body(net_wan, "start_udhcpc_wan(char *wan_ifname, int unit, int wait_lease)")
dhcp_snapshot_read = wan_udhcpc.index("rc_wan_udhcpc_option_snapshot_read_with(")
dhcp_snapshot_call = wan_udhcpc.split(
    "rc_wan_udhcpc_option_snapshot_read_with(", 1
)[1].split(");", 1)[0]
dhcp_6rd_gate = wan_udhcpc.index("if (option_snapshot.request_6rd_options)")
dhcp_start = wan_udhcpc.index("udhcpc_start_and_verify(", dhcp_6rd_gate)
assert '"dr_enable_x"' in dhcp_snapshot_call
assert '"ip6_service"' in dhcp_snapshot_call
assert dhcp_snapshot_call.index('"dr_enable_x"') < dhcp_snapshot_call.index('"ip6_service"')
assert dhcp_snapshot_call.index('"ip6_service"') < dhcp_snapshot_call.index("&option_snapshot")
assert "#if defined (USE_IPV6)" in dhcp_snapshot_call
assert "#else" in dhcp_snapshot_call and "NULL" in dhcp_snapshot_call
assert dhcp_snapshot_read < dhcp_6rd_gate < dhcp_start
assert 'dhcp_argv[index++] = "-O212";' in wan_udhcpc[dhcp_6rd_gate:dhcp_start]
assert 'dhcp_argv[index++] = "-O150";' in wan_udhcpc[dhcp_6rd_gate:dhcp_start]
assert "get_ipv6_type_status(" not in wan_udhcpc
assert "get_ipv6_type()" not in wan_udhcpc


openvpn_server_conf = function_body(openvpn, "openvpn_create_server_conf(")
server_protocol_gate = openvpn_server_conf.index("openvpn_resolve_protocol_family(")
server_protocol_error = openvpn_server_conf.index("if (protocol_status != 0)", server_protocol_gate)
server_protocol_return = openvpn_server_conf.index("return 1;", server_protocol_error)
server_config_stage = openvpn_server_conf.index("openvpn_config_file_open(", server_protocol_return)
assert server_protocol_gate < server_protocol_error < server_protocol_return < server_config_stage
assert "get_ipv6_type()" not in openvpn_server_conf

openvpn_client_conf = function_body(openvpn, "openvpn_create_client_conf(")
client_protocol_gate = openvpn_client_conf.index("openvpn_resolve_protocol_family(")
client_protocol_error = openvpn_client_conf.index("if (protocol_status != 0)", client_protocol_gate)
client_protocol_return = openvpn_client_conf.index("return 1;", client_protocol_error)
client_secret_publish = openvpn_client_conf.index("openvpn_create_client_secret(", client_protocol_return)
client_config_stage = openvpn_client_conf.index("openvpn_config_file_open(", client_secret_publish)
assert client_protocol_gate < client_protocol_error < client_protocol_return < client_secret_publish < client_config_stage
assert "get_ipv6_type()" not in openvpn_client_conf

openvpn_export = function_body(openvpn, "ovpn_server_expcli_main(")
export_protocol_gate = openvpn_export.index("openvpn_resolve_protocol_family(")
export_protocol_error = openvpn_export.index("if (protocol_status != 0)", export_protocol_gate)
export_protocol_return = openvpn_export.index("return 1;", export_protocol_error)
export_previous_remove = openvpn_export.index("config_file_unlink_staged(tmp_ovpn_conf)", export_protocol_return)
assert "unlink(tmp_ovpn_conf)" not in openvpn_export
assert '#include "config_file_sync.h"' in openvpn
export_temp_dir = openvpn_export.index("mkdtemp(tmp_ovpn_path)", export_previous_remove)
export_certgen = openvpn_export.index("_eval(cert_argv", export_temp_dir)
export_config_stage = openvpn_export.index("openvpn_config_file_open(tmp_ovpn_conf", export_certgen)
assert export_protocol_gate < export_protocol_error < export_protocol_return < export_previous_remove < export_temp_dir < export_certgen < export_config_stage
assert "get_ipv6_type()" not in openvpn_export
assert "get_ipv6_type()" not in openvpn

# PPP option generation must not use compatibility wrappers that coerce an
# unreadable service type to "no IPv6CP" or an unreadable interface to PPP.
ppp_launch = function_body(net_ppp, "static int\nlaunch_wan_pppd_locked(")
ppp_service_read = ppp_launch.index("is_wan_ipv6_type_sit_status(&ipv6_is_sit)")
ppp_interface_gate = ppp_launch.index(
    "if (ipv6_service_status == 0 && ipv6_is_sit == 0)", ppp_service_read
)
ppp_interface_read = ppp_launch.index(
    "is_wan_ipv6_if_ppp_status(&ipv6_is_ppp)", ppp_interface_gate
)
ppp_resolve = ppp_launch.index("ppp_wan_ipv6cp_option_resolve(", ppp_interface_read)
ppp_error_gate = ppp_launch.index("if (ipv6_option_status != 0)", ppp_resolve)
ppp_stop = ppp_launch.index('svcs[0] = "xl2tpd";', ppp_error_gate)
ppp_generation = ppp_launch.index("ppp_wan_session_generation_change(", ppp_error_gate)
ppp_file_open = ppp_launch.index("ppp_options_file_open(options)", ppp_error_gate)
assert ppp_service_read < ppp_interface_gate < ppp_interface_read < ppp_resolve < ppp_error_gate
assert ppp_error_gate < ppp_stop < ppp_generation < ppp_file_open
assert "is_wan_ipv6_type_sit()" not in ppp_launch
assert "is_wan_ipv6_if_ppp()" not in ppp_launch
assert "ppp_wan_ipv6cp_option_resolve" in ppp_policy
assert "ppp_wan_ipv6cp_option_name" in ppp_policy
assert 'return "+ipv6";' in ppp_policy
assert 'return "noipv6";' in ppp_policy
assert "test_ipv6cp_option_requires_checked_configuration" in ppp_policy_test
assert "test_ipv6cp_option_name_enforces_checked_policy" in ppp_policy_test
# The root-owned custom options are serialized before a final explicit
# +ipv6/noipv6. pppd accepts later same-priority boolean options, so this
# ordering is part of the checked WAN policy's security/correctness boundary.
ppp_custom_options = ppp_launch.index(
    "ppp_options_write_text(fp, text_values.user_options", ppp_file_open
)
ppp_ipv6cp_policy = ppp_launch.index(
    "ppp_wan_ipv6cp_option_name(ipv6cp_enabled)", ppp_custom_options
)
ppp_ipv6cp_write = ppp_launch.index(
    'fprintf(fp, "%s\\n", ipv6cp_option)', ppp_ipv6cp_policy
)
ppp_ipparam = ppp_launch.index('fprintf(fp, "ipparam %s\\n"', ppp_ipv6cp_write)
assert ppp_custom_options < ppp_ipv6cp_policy < ppp_ipv6cp_write < ppp_ipparam
mwan_launch = ppp_launch.index('eval("/usr/bin/mwan.sh", "--rc-lifecycle-locked",')
mwan_ipv6cp_argument = ppp_launch.index('ipv6cp_enabled ? "1" : "0"', mwan_launch)
assert ppp_launch.index("int ipv6cp_enabled = 0;") < ppp_launch.index("#if defined (USE_IPV6)")
assert ppp_ipv6cp_write < mwan_launch < mwan_ipv6cp_argument
assert 'MWAN_IPV6CP_ENABLED="$3"' in mwan
assert 'case "$MWAN_IPV6CP_ENABLED" in' in mwan
assert 'if [ "$MWAN_IPV6CP_ENABLED" = 1 ]; then' in mwan
assert "PPPoE-MWAN omits IPv6CP when the checked WAN policy disables it: PASS" in mwan_test
assert "PPPoE-MWAN validates IPv6CP selector before side effects: PASS" in mwan_test


# The later IPv6CP-up callback starts network state and must reject an
# unreadable WAN interface selector. The down callback is different: its
# authenticated PPP session identifies the old link, while ip6_wan_if may
# already describe a replacement configuration. Always let wan6_down()
# clean only this callback's persisted runtime owner; the callback-aware wrapper rejects stale peer links before global DHCP6 stop.
ppp_ipv6up = function_body(net_ppp, "int\nipv6up_main(")
up_selector = ppp_ipv6up.index("is_wan_ipv6_if_ppp_status(&is_ppp)")
up_error = ppp_ipv6up.index("if (interface_status != 0)", up_selector)
up_unlock = ppp_ipv6up.index("ppp_wan_session_state_unlock(callback_fd)", up_error)
up_call = ppp_ipv6up.index("wan6_up(ppp_ifname, unit)", up_unlock)
assert up_selector < up_error < up_unlock < up_call
assert "is_wan_ipv6_if_ppp()" not in ppp_ipv6up
ppp_ipv6down = function_body(net_ppp, "int\nipv6down_main(")
down_session = ppp_ipv6down.index("ppp_wan_callback_session_enter(")
down_cleanup = ppp_ipv6down.index("wan6_down_for_ppp_callback(ppp_ifname, unit)")
down_resolver = ppp_ipv6down.index("refresh_resolvconf_nonfatal(")
assert down_session < down_cleanup < down_resolver
assert "is_wan_ipv6_if_ppp" not in ppp_ipv6down

# Interface probes in IPv6 setup/cleanup are tri-state: only a confirmed
# ENODEV/ENXIO absence is a successful skip. EACCES/EIO/unknown probes must
# remain failures rather than suppressing sysctl or address/route/neighbor work.
presence_reader = function_body(net6, "ipv6_interface_presence_read(const char *ifname,")
presence_index = presence_reader.index("get_interface_index(ifname)")
presence_errno = presence_reader.index("probe_errno = errno;", presence_index)
presence_policy = presence_reader.index(
    "wan6_interface_presence_status(ifindex, probe_errno, present)", presence_errno
)
assert presence_index < presence_errno < presence_policy
assert "if (status != 0)" in presence_reader
assert "errno = status;" in presence_reader

writer = function_body(net6, "write_ipv6_conf_operation(void *context,")
writer_special = writer.index('strcmp(ifname, "all") == 0 || strcmp(ifname, "default") == 0')
writer_probe = writer.index("ipv6_interface_presence_read(ifname, &present)", writer_special)
writer_error = writer.index("if (status != 0)", writer_probe)
writer_skip = writer.index("if (!present)", writer_error)
writer_set = writer.index('set_interface_conf_int("ipv6", ifname, param, value)', writer_skip)
assert writer_special < writer_probe < writer_error < writer_skip < writer_set
assert "is_interface_exist(" not in writer

global_ipv6 = function_body(
    net6,
    "int control_if_ipv6_all_with_forwarding(int enable, int forwarding_enabled)"
)
assert "forwarding_enabled ? enable_ops : enable_host_ops" in global_ipv6
assert '{ "all", "forwarding", 0 }' in global_ipv6
assert "rc_ipv6_conf_apply(enable_operations," in global_ipv6
assert "rc_ipv6_conf_apply(disable_ops," in global_ipv6
bridge_probe = global_ipv6.index("ipv6_interface_presence_read(IFNAME_BR,")
bridge_error = global_ipv6.index("if (probe_status != 0)", bridge_probe)
bridge_aggregate = global_ipv6.index(
    "rc_first_service_start_status(status, probe_status)", bridge_error
)
bridge_neighbor = global_ipv6.index('"/proc/sys/net/ipv6/neigh/%s/gc_stale_time"', bridge_aggregate)
assert bridge_probe < bridge_error < bridge_aggregate < bridge_neighbor
assert "is_interface_exist(" not in global_ipv6

for name in ("clear_if_addr6", "clear_if_route6", "clear_if_neigh6"):
    assert ("int" + chr(10) + name + "(char *ifname)") in net6
    assert ("int" + chr(10) + "int " + name + "(char *ifname)") not in net6

for name, command in (
    ("clear_if_addr6", '"addr", "flush"'),
    ("clear_if_route6", '"route", "flush"'),
    ("clear_if_neigh6", '"neigh", "flush"'),
):
    cleanup = function_body(net6, "int" + chr(10) + name + "(char *ifname)")
    probe = cleanup.index("ipv6_interface_presence_read(ifname, &present)")
    error = cleanup.index("if (probe_status != 0)", probe)
    absent = cleanup.index("if (!present)", error)
    clear_errno = cleanup.index("errno = 0;", absent)
    operation = cleanup.index("command_status = eval(", clear_errno)
    normalize = cleanup.index(
        "return rc_service_eval_failure_errno(command_status, errno);", operation
    )
    assert probe < error < absent < clear_errno < operation < normalize
    assert "errno = probe_status;" in cleanup
    assert "is_interface_exist(" not in cleanup
    assert command in cleanup

assert "is_interface_exist(" not in net6

# LAN restart treats clear_if_route4()'s result as an errno-domain status.
# eval() returns a child wait status, so normalize it before the caller's
# lan_restart_stop_errno() helper can mistake a positive wait status for errno.
route4_cleanup = function_body(net_core, "int" + chr(10) + "clear_if_route4(char *ifname)")
route4_clear_errno = route4_cleanup.index("errno = 0;")
route4_launch = route4_cleanup.index('command_status = eval("ip", "route", "flush"', route4_clear_errno)
route4_normalize = route4_cleanup.index(
    "return rc_service_eval_failure_errno(command_status, errno);", route4_launch
)
assert route4_clear_errno < route4_launch < route4_normalize
assert "return eval(" not in route4_cleanup

# A checked disabled result is represented by ipv6_is_sit == -1. Every
# WAN lifecycle entry point that can run without a preceding stop must route
# that state through wan6_up(), whose disabled branch delegates to wan6_down().
wan_up_callback = function_body(
    net_wan, "wan_up_internal_with_route_status(char *wan_ifname"
)
wan_up_type = wan_up_callback.index("is_wan_ipv6_type_sit_status(&ipv6_is_sit)")
wan_up_error = wan_up_callback.index("if (ipv6_type_status != 0)", wan_up_type)
wan_up_cleanup_gate = wan_up_callback.index(
    "else if (ipv6_is_sit == 1 || ipv6_is_sit < 0)", wan_up_error
)
wan_up_cleanup = wan_up_callback.index("ipv6_status = wan6_up(wan_ifname, unit)", wan_up_cleanup_gate)
assert wan_up_type < wan_up_error < wan_up_cleanup_gate < wan_up_cleanup

wan_down_callback = function_body(
    net_wan, "wan_down_internal(char *wan_ifname"
)
wan_down_type = wan_down_callback.index("is_wan_ipv6_type_sit_status(&ipv6_is_sit)")
wan_down_error = wan_down_callback.index("if (ipv6_type_status != 0)", wan_down_type)
wan_down_cleanup_gate = wan_down_callback.index(
    "else if (ipv6_is_sit == 1 || ipv6_is_sit < 0)", wan_down_error
)
wan_down_cleanup = wan_down_callback.index("ipv6_status = wan6_down(wan_ifname, unit)", wan_down_cleanup_gate)
assert wan_down_type < wan_down_error < wan_down_cleanup_gate < wan_down_cleanup

man_launch = function_body(
    net_wan, "launch_wanx(char *man_ifname, int unit, int wait_dhcpc, int use_zcip,\n\t    const struct wan_ipv4_startup_snapshot *startup_snapshot)"
)
man_type = man_launch.index("is_wan_ipv6_type_sit_status(&ipv6_is_sit)")
man_error = man_launch.index("if (ipv6_type_status != 0)", man_type)
man_disabled = man_launch.index("else if (ipv6_is_sit < 0)", man_error)
man_cleanup = man_launch.index("ipv6_status = wan6_up(man_ifname, unit)", man_disabled)
man_native = man_launch.index("else if (ipv6_is_sit == 0)", man_cleanup)
man_ppp_selector = man_launch.index("is_wan_ipv6_if_ppp_status(&ipv6_is_ppp)", man_native)
assert man_type < man_error < man_disabled < man_cleanup < man_native < man_ppp_selector

ipoe_start = function_body(net_wan, "start_wan_internal(int *remote_service_status_out)")
ipoe_start_compact = "".join(ipoe_start.split())
ipoe_type = ipoe_start_compact.index("is_wan_ipv6_type_sit_status(&ipv6_is_sit)")
ipoe_error = ipoe_start_compact.index("if(ipv6_type_status!=0)", ipoe_type)
ipoe_disabled_gate = ipoe_start_compact.index("elseif(ipv6_is_sit<0)", ipoe_error)
ipoe_disabled_cleanup = ipoe_start_compact.index(
    "wan6_up(wan_ifname,unit)", ipoe_disabled_gate
)
ipoe_native_gate = ipoe_start_compact.index(
    "elseif(ipv6_is_sit==0)", ipoe_disabled_cleanup
)
ipoe_ppp_selector = ipoe_start_compact.index(
    "is_wan_ipv6_if_ppp_status(&ipv6_is_ppp)", ipoe_native_gate
)
ipoe_mtu_gate = ipoe_start_compact.index(
    "wan_static_ipv6_setup_allowed(static_ipoe_mtu_status,ipv6_is_ppp)",
    ipoe_ppp_selector,
)
ipoe_native_up = ipoe_start_compact.index(
    "wan6_up(wan_ifname,unit)", ipoe_mtu_gate
)
assert (
    ipoe_type < ipoe_error < ipoe_disabled_gate < ipoe_disabled_cleanup
    < ipoe_native_gate < ipoe_ppp_selector < ipoe_mtu_gate < ipoe_native_up
)

disabled_start = function_body(wan6, "int wan6_up(char *wan_ifname, int unit)")
assert "if (ipv6_type == IPV6_DISABLED)" in disabled_start
assert "return wan6_down(wan_ifname, unit);" in disabled_start

# Preserve the active SIT path if replacing its tunnel fails. The owned IPv4
# endpoint route may be removed only after successful deletion of the old
# tunnel; when no tunnel exists, orphaned route cleanup remains permitted.
sit_start = function_body(wan6, "start_sit_tunnel_with_snapshot(")
assert "start_sit_tunnel(int ipv6_type" in wan6  # exported compatibility ABI remains present
sit_delete = sit_start.index('WAN6_SIT_EVAL_CHECK(eval("ip", "tunnel", "del", IFNAME_SIT)')
sit_route_cleanup = sit_start.index("wan6_sit_route4_cleanup(unit)")
sit_create = sit_start.index('WAN6_SIT_EVAL_CHECK(eval("ip", "tunnel", "add", IFNAME_SIT')
assert sit_start.count("wan6_sit_route4_cleanup(unit);") == 1
assert sit_delete < sit_route_cleanup < sit_create

# Error-returning legacy getters use errno as their failure channel.
# Diagnostics must not replace the checked read/publish cause.
lan_static_getter = function_body(
    net_lan6, "int is_lan_addr6_static(void)"
)
lan_static_compact = "".join(lan_static_getter.split())
log_at = lan_static_compact.index(
    "cannotreadLANaddressmodesnapshot(status=%d)"
)
restore_at = lan_static_compact.index(
    "rc_service_lifecycle_restore_errno(status);", log_at
)
return_at = lan_static_compact.index("return-1;", restore_at)
assert log_at < restore_at < return_at

radv_getter_error = function_body(net_lan6, "int is_lan_radv_on(void)")
radv_compact = "".join(radv_getter_error.split())
radv_log = radv_compact.index("cannotreadrouteradvertisementconfiguration(status=%d)")
radv_restore = radv_compact.index(
    "rc_service_lifecycle_restore_errno(status);", radv_log
)
radv_errno = radv_compact.index("errno=status;")
assert radv_errno < radv_log < radv_restore
assert radv_compact.index("return-1;", radv_restore) > radv_restore

radv_mode_error = radv_compact.index(
    'status=lan6_read_service_option_snapshot("ip6_lan_radv"'
)
assert "if(status!=0){" in radv_compact[radv_mode_error:]
assert "if(ipv6_type==IPV6_DISABLED){errno=EHOSTDOWN;return-1;}" in radv_compact[radv_mode_error:]

static_wrapper = "".join(
    function_body(net_lan6, "int is_lan_addr6_static(void)").split()
)
assert "lan6_read_reset_snapshot(&snapshot)" in static_wrapper
assert "rc_service_lifecycle_restore_errno(status);" in static_wrapper

for signature, diagnostic in (
    ("int get_lan_dhcp6s_mode(void)", "cannotreadDHCPv6servermode(status=%d)"),
    ("int get_lan_dhcp6s_irt(void)", "cannotdetermineDHCPv6informationrefreshtime(status=%d)"),
    ("int store_lan_addr6(char *lan_addr6_new)", "cannotcomparecurrentLANaddressbeforeupdate(status=%d)"),
):
    body = "".join(function_body(net_lan6, signature).split())
    log_at = body.index(diagnostic)
    restore_at = body.index("rc_service_lifecycle_restore_errno(status);", log_at)
    return_at = body.index("return-1;", restore_at)
    assert log_at < restore_at < return_at

lan_publish = "".join(function_body(net_lan6, "int store_lan_addr6(char *lan_addr6_new)").split())
assert "lan6_host_address_text_status(lan_addr6_new)" in lan_publish
lan_host_validator = function_body(
    lan6_host_address_policy, "static inline int" + chr(10) + "lan6_host_address_text_status("
)
assert "inet_pton(AF_INET6, address_text, &parsed_address)" in lan_host_validator
assert "prefix_length > (128U - digit) / 10U" in lan_host_validator
assert "prefix_length = prefix_length * 10U + digit;" in lan_host_validator
assert "test_host_address_text_validation_rejects_malformed_or_injectable_values" in lan6_snapshot_test
assert "2001:db8::1/4294967296" in lan6_snapshot_test
assert "test_host_address_text_validation_rejects_malformed_or_injectable_values" in lan6_snapshot_test
# Reject malformed input before reading current state or publishing to NVRAM.
lan_publish_validate = lan_publish.index(
    "status=lan6_host_address_text_status(lan_addr6_new);"
)
lan_publish_read = lan_publish.index(
    'status=lan6_read_config_value_status("lan_addr6",lan_addr6_old,sizeof(lan_addr6_old));'
)
lan_publish_write = lan_publish.index(
    'api_result=nvram_set_temp("lan_addr6",lan_addr6_new);'
)
assert lan_publish_validate < lan_publish_read < lan_publish_write

host_getter = "".join(
    function_body(net_lan6, "int get_lan_addr6_host_status(").split()
)
host_getter_read = host_getter.index(
    'status=lan6_read_config_value_status("lan_addr6",lan_addr6,sizeof(lan_addr6));'
)
host_getter_validate = host_getter.index(
    "status=lan6_host_address_text_status(lan_addr6);"
)
host_getter_split = host_getter.index("slash=strchr(lan_addr6,'/');")
assert host_getter_read < host_getter_validate < host_getter_split

prefix_getter = "".join(
    function_body(net_lan6, "char *get_lan_addr6_prefix(char *p_addr6s)").split()
)
prefix_getter_read = prefix_getter.index(
    'status=lan6_read_config_value_status("lan_addr6",lan_addr6,sizeof(lan_addr6));'
)
prefix_getter_validate = prefix_getter.index(
    "status=lan6_host_address_text_status(lan_addr6);"
)
prefix_getter_parse = prefix_getter.index("ipv6_from_string(lan_addr6,&addr6)>=0")
assert prefix_getter_read < prefix_getter_validate < prefix_getter_parse

lan_snapshot_publish = "".join(
    function_body(
        lan6_snapshot_policy,
        "static inline int" + chr(10) + "lan6_host_address_snapshot_publish_status("
    ).split()
)
lan_snapshot_validate = lan_snapshot_publish.index(
    "lan6_host_address_text_status(address)"
)
lan_snapshot_copy = lan_snapshot_publish.index(
    "memcpy(host_address,address,length)"
)
lan_snapshot_selector = lan_snapshot_publish.rindex("*ipv6_type=selected_type;")
assert lan_snapshot_validate < lan_snapshot_copy < lan_snapshot_selector
publish_log = lan_publish.index("cannotpublishupdatedLANaddresstoNVRAM(status=%d)")
publish_restore = lan_publish.index("rc_service_lifecycle_restore_errno(status);", publish_log)
assert publish_log < publish_restore < lan_publish.index("return-1;", publish_restore)




# A PPP IPv6-down callback names one PPPoE-MWAN link, but DHCPv6 is a
# single WAN-owned client. Ignore stale callbacks from peer links before
# stopping that shared client or cleaning the currently saved owner.
wan6_down_internal = function_body(
    wan6, "static int" + chr(10) + "wan6_down_internal("
)
wan6_down_internal_compact = "".join(wan6_down_internal.split())
callback_owner_read = wan6_down_internal_compact.index(
    "wan6_teardown_config_snapshot_read_with("
)
callback_owner_match = wan6_down_internal_compact.index(
    "wan6_teardown_callback_owner_matches("
)
callback_stale_return = wan6_down_internal_compact.index(
    "return0;", callback_owner_match
)
callback_stop_client = wan6_down_internal_compact.index(
    "stop_status=stop_dhcp6c();"
)
assert callback_owner_read < callback_owner_match < callback_stale_return < callback_stop_client
assert "snapshot_ready=1;" in wan6_down_internal_compact[callback_owner_match:callback_stop_client]
assert "ignoringstalePPPIPv6-downcallback" in wan6_down_internal_compact
wan6_ppp_down = function_body(
    wan6, "int" + chr(10) + "wan6_down_for_ppp_callback("
)
assert "wan6_down_internal(ppp_ifname,unit,ppp_ifname)" in "".join(wan6_ppp_down.split())
wan6_generic_down = function_body(
    wan6, "int" + chr(10) + "wan6_down(char *wan_ifname, int unit)"
)
assert "wan6_down_internal(wan_ifname,unit,NULL)" in "".join(wan6_generic_down.split())
ppp_ipv6_down = function_body(net_ppp, "int" + chr(10) + "ipv6down_main(")
assert "wan6_down_for_ppp_callback(ppp_ifname,unit)" in "".join(ppp_ipv6_down.split())
assert "wan6_down(ppp_ifname,unit)" not in "".join(ppp_ipv6_down.split())
assert "wan6_down_for_ppp_callback(char *ppp_ifname, int unit);" in rc_header
assert "wan6_teardown_callback_owner_matches(" in wan6_teardown_policy
assert "test_ppp_callback_teardown_requires_saved_owner_match();" in wan6_teardown_test


print("IPv6 service-type checked-read source contract: PASS")


# Reset publishes address, 6rd and DNS settings from a single NVRAM snapshot.
from pathlib import Path

def extract_braced_function(source, signature):
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    for position in range(opening, len(source)):
        if source[position] == "{":
            depth += 1
        elif source[position] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:position]
    raise AssertionError("unterminated function: " + signature)

repo_root = Path(__file__).resolve().parents[1]
wan6_source = (repo_root / "trunk/user/rc/src/net_wan6.c").read_text()
wan6_reset_policy = (repo_root / "trunk/user/rc/src/wan6_dns_policy.h").read_text()
reset_runtime = extract_braced_function(
    wan6_source, "int reset_wan6_vars_status(void)"
)
runtime_reset = extract_braced_function(
    wan6_reset_policy, "wan6_runtime_reset_snapshot_read_with("
)
assert "wan6_runtime_reset_snapshot_read_with(" in reset_runtime
assert "is_wan_addr6_static_status(" not in reset_runtime
assert "rc_wan_nvram_copy_snapshot(" not in reset_runtime
assert "build_dns6_value(" not in reset_runtime
for setting in (
    "ip6_service", "ip6_6rd_dhcp", "ip6_dns_auto",
    "ip6_wan_addr", "ip6_wan_size", "ip6_wan_gate",
    "ip6_6rd_relay", "ip6_6rd_size",
    "ip6_dns1", "ip6_dns2", "ip6_dns3",
):
    assert '"' + setting + '"' in runtime_reset, setting
assert runtime_reset.index("begin_transaction(context)") < runtime_reset.index("end_transaction(context)")



# The common WAN IPv6 startup preflight paths must preserve their own error
# across logmessage() before returning to the protocol caller.
wan6_up = function_body(wan6, "int wan6_up(char *wan_ifname, int unit)")
wan6_up_compact = "".join(wan6_up.split())

def assert_wan6_up_error_order(*tokens):
    offsets = []
    cursor = 0
    for token in tokens:
        position = wan6_up_compact.index(token, cursor)
        offsets.append(position)
        cursor = position + len(token)
    assert offsets == sorted(offsets)

assert_wan6_up_error_order(
    "errno=0;status=wan6_read_startup_snapshot(unit,&startup_snapshot);",
    "if(status!=0){",
    "failure_errno=status>0?status:(errno>0?errno:EIO);",
    'logmessage("WANIPv6","refusingstartupbecausecompleteWANconfigurationcannotberead(status=%d)",status);',
    "errno=failure_errno;",
    "returnstatus;",
)
assert_wan6_up_error_order(
    "if(format_ipv4_literal(wan_addr4,wan_addr4_text,sizeof(wan_addr4_text))<0){",
    "failure_errno=EINVAL;",
    'logmessage("WANIPv6","invalidWANIPv4addressforunit%d",unit);',
    "errno=failure_errno;",
    "returnEINVAL;",
)
assert_wan6_up_error_order(
    "errno=0;status=wan6_sit_route4_gateway_normalize(wan_gate4,wan_gate4_text,sizeof(wan_gate4_text),&wan_gate4_has_value);",
    "if(status!=0){",
    "failure_errno=status>0?status:(errno>0?errno:EIO);",
    'logmessage("WANIPv6","invalidorambiguousSITIPv4gatewayforunit%d(status=%d)",unit,status);',
    "errno=failure_errno;",
    "returnstatus;",
)
for diagnostic in (
    'logmessage("WANIPv6","invalidWANIPv6unicastprefixaddressforunit%d",unit);',
    'logmessage("WANIPv6","invalidnativestaticIPv6addressforunit%d",unit);',
    'logmessage("WANIPv6","invalidnativestaticIPv6gatewayforunit%d",unit);',
):
    log_at = wan6_up_compact.index(diagnostic)
    capture_at = wan6_up_compact.rindex("failure_errno=EINVAL;", 0, log_at)
    restore_at = wan6_up_compact.index("errno=failure_errno;", log_at)
    return_at = wan6_up_compact.index("returnEINVAL;", restore_at)
    assert capture_at < log_at < restore_at < return_at

dns_builder = function_body(wan6, "static int" + chr(10) + "build_dns6_value(")
dns_publisher = function_body(wan6, "static int" + chr(10) + "publish_dns6_var_status(")
assert "snapshot->dns_static" in dns_builder
assert "snapshot->dns_servers[i]" in dns_builder
assert "wan6_dns_config_snapshot_read_with(" not in dns_builder
assert "build_dns6_value(snapshot" in dns_publisher
assert "wan6_dns_config_snapshot_read_with(" not in dns_publisher
assert "publish_dns6_var_status(&startup_snapshot)" in wan6_up_compact
assert "publish_dns6_var_status()" not in wan6_up_compact

assert_wan6_up_error_order(
    "errno=0;status=publish_dns6_var_status(&startup_snapshot);",
    "if(status!=0){",
    "failure_errno=status>0?status:(errno>0?errno:EIO);",
    'logmessage("WANIPv6","failedtopublishconfiguredDNSstatebeforestartup(status=%d)",status);',
    "errno=failure_errno;",
    "returnstatus;",
)
assert_wan6_up_error_order(
    "errno=0;status=control_if_ipv6_dad(IFNAME_BR,1);",
    "if(status!=0){",
    "failure_errno=status>0?status:(errno>0?errno:EIO);",
    'logmessage("WANIPv6","failedtoconfigurebridgeDADon%s(status=%d)",IFNAME_BR,status);',
    "errno=failure_errno;",
    "returnstatus;",
)
assert_wan6_up_error_order(
    "errno=0;status=control_if_ipv6_dad(wan_ifname,1);",
    "if(status!=0){",
    "failure_errno=status>0?status:(errno>0?errno:EIO);",
    'logmessage("WANIPv6","failedtoconfigureDADon%s(status=%d)",wan_ifname,status);',
    "errno=failure_errno;",
    "returnstatus;",
)


# wan6_down() performs best-effort teardown after the first cleanup failure.
# Preserve the errno paired with route_status_accumulate()'s first status.
down_compact = "".join(down.split())

def assert_down_order(*tokens):
    offsets = []
    cursor = 0
    for token in tokens:
        position = down_compact.index(token, cursor)
        offsets.append(position)
        cursor = position + len(token)
    assert offsets == sorted(offsets)

assert_down_order(
    "errno=0;stop_status=stop_dhcp6c();",
    "if(stop_status!=0){",
    "stop_errno=stop_status>0?stop_status:(errno>0?errno:EIO);",
    'logmessage("WANIPv6","refusingIPv6teardownwhileDHCPv6client/callbackremainsactiveon%s(status=%d)",wan_ifname?wan_ifname:"(unknown)",stop_status);',
    "errno=stop_errno;",
    "returnstop_status;",
)
for call, diagnostic in (
    ("wan6_teardown_config_snapshot_read_with(unit,IPV6_DISABLED,IPV6_NATIVE_STATIC,&teardown_snapshot,wan6_snapshot_transaction_begin,wan6_snapshot_transaction_get,wan6_snapshot_transaction_end,&transaction)",
     'logmessage("WANIPv6","refusingIPv6teardownbecausecoherentservice/interfaceidentitycannotbereadforunit%d(status=%d)",unit,status);'),
):
    call_at = down_compact.index("errno=0;status=" + call, down_compact.index("stop_status=stop_dhcp6c();"))
    fail_at = down_compact.index("if(status!=0){", call_at)
    capture_at = down_compact.index(
        "failure_errno=status>0?status:(errno>0?errno:EIO);", fail_at
    )
    log_at = down_compact.index(diagnostic, capture_at)
    restore_at = down_compact.index("errno=failure_errno;", log_at)
    ret_at = down_compact.index("returnstatus;", restore_at)
    assert call_at < fail_at < capture_at < log_at < restore_at < ret_at

for call, diagnostic in (
    ("presence_status=wan6_interface_presence_read(previous_ifname,&previous_if_exists)", 'logmessage("WANIPv6","cannotdeterminewhetherpreviousIPv6interface%sstillexists(status=%d);retainingruntimeidentity",previous_ifname,presence_status);'),
    ("presence_status=wan6_interface_presence_read(IFNAME_SIT,&sit_if_exists)", 'logmessage("WANIPv6","cannotdetermineSITinterfacepresenceduringteardown(status=%d);retainingruntimeidentity",presence_status);'),
):
    call_at = down_compact.index("errno=0;" + call)
    fail_at = down_compact.index("if(presence_status!=0){", call_at)
    capture_at = down_compact.index(
        "failure_errno=presence_status>0?presence_status:(errno>0?errno:EIO);",
        fail_at,
    )
    log_at = down_compact.index(diagnostic, capture_at)
    restore_at = down_compact.index("errno=failure_errno;", log_at)
    ret_at = down_compact.index("returnpresence_status;", restore_at)
    assert call_at < fail_at < capture_at < log_at < restore_at < ret_at

# The no-interface branch runs both route and metadata cleanup but reports the
# first failed status; retain the errno from that same first failed operation.
vanished = down_compact.index("if(!wan6_ifname){")
vanished_route = down_compact.index("errno=0;status=wan6_sit_route4_cleanup(unit);", vanished)
vanished_first_capture = down_compact.index(
    "if(status!=0)failure_errno=status>0?status:(errno>0?errno:EIO);",
    vanished_route,
)
vanished_metadata = down_compact.index("errno=0;clear_status=wan6_clear_runtime_metadata(", vanished_first_capture)
vanished_second_capture = down_compact.index(
    "if(status==0&&clear_status!=0)failure_errno=clear_status>0?clear_status:(errno>0?errno:EIO);",
    vanished_metadata,
)
vanished_aggregate = down_compact.index("status=route_status_accumulate(status,clear_status);", vanished_second_capture)
vanished_log = down_compact.index(
    'logmessage("WANIPv6","failedtoclearmetadataafterIPv6interfacedisappearance(status=%d)",status);',
    vanished_aggregate,
)
vanished_restore = down_compact.index("errno=failure_errno>0?failure_errno:EIO;", vanished_log)
vanished_return = down_compact.index("returnstatus;", vanished_restore)
assert vanished_route < vanished_first_capture < vanished_metadata < vanished_second_capture < vanished_aggregate < vanished_log < vanished_restore < vanished_return

# The per-interface privacy sysctl is part of native WAN state; reset it
# for both the requested and saved live interfaces, but never for SIT.
assert down_compact.count(
    "wan6_teardown_needs_native_privacy_cleanup(wan_ifname,IFNAME_SIT)"
) == 1
assert down_compact.count(
    "wan6_teardown_needs_native_privacy_cleanup(wan6_ifname,IFNAME_SIT)"
) == 1

# All regular teardown operations capture the first failure before logging and
# restore it after subsequent best-effort cleanup.
for call in (
    "control_if_ipv6_radv(wan_ifname,0)",
    "control_if_ipv6_autoconf(wan_ifname,0)",
    "control_if_ipv6_privacy(wan_ifname,0)",
    "control_if_ipv6_radv(wan6_ifname,0)",
    "control_if_ipv6_autoconf(wan6_ifname,0)",
    "control_if_ipv6_privacy(wan6_ifname,0)",
    'WAN6_EVAL_STATUS(eval("ip","link","set","dev",IFNAME_SIT,"down"))',
    "clear_if_route6(wan6_ifname)",
    "clear_if_neigh6(wan6_ifname)",
    "clear_if_addr6(wan6_ifname)",
    "stop_sit_tunnel()",
    "wan6_sit_route4_cleanup(unit)",
    "wan6_clear_runtime_metadata(wan6_identity_set_value,NULL,unit,1)",
):
    operation_at = down_compact.index("errno=0;operation_status=" + call)
    capture_at = down_compact.index(
        "if(status==0&&operation_status!=0)failure_errno=operation_status>0?operation_status:(errno>0?errno:EIO);",
        operation_at,
    )
    aggregate_at = down_compact.index(
        "status=route_status_accumulate(status,operation_status);", capture_at
    )
    assert operation_at < capture_at < aggregate_at
final_log = down_compact.index(
    'logmessage("WANIPv6","retainingIPv6metadataafterincompleteteardown(status=%d)",status);'
)
final_restore = down_compact.index("errno=failure_errno>0?failure_errno:EIO;", final_log)
final_return = down_compact.index("returnstatus;", final_restore)
assert final_log < final_restore < final_return

# Keep both GitHub event filters complete for every source, policy, test and
# checker consumed by this regression. A push-only path can silently skip the
# tests for a pull request that changes that file.
ipv6_workflow = (
    ROOT / ".github/workflows/ipv6-service-type-stability.yml"
).read_text()


def ipv6_workflow_trigger_paths(source, event):
    lines = source.splitlines()
    event_header = "  " + event + ":"
    try:
        event_index = lines.index(event_header)
    except ValueError as error:
        raise AssertionError("missing " + event + " event in IPv6 workflow") from error
    if event_index + 1 >= len(lines) or lines[event_index + 1] != "    paths:":
        raise AssertionError("missing " + event + " paths in IPv6 workflow")

    paths = []
    for line in lines[event_index + 2:]:
        if not line.startswith("      - "):
            break
        paths.append(line[8:].strip().strip('"'))
    assert paths, event + " IPv6 path filter is empty"
    assert len(paths) == len(set(paths)), event + " IPv6 path filter contains duplicates"
    return paths


ipv6_push_paths = ipv6_workflow_trigger_paths(ipv6_workflow, "push")
ipv6_pr_paths = ipv6_workflow_trigger_paths(ipv6_workflow, "pull_request")
required_ipv6_workflow_paths = {
    ".github/workflows/ipv6-service-type-stability.yml",
    "trunk/user/rc/src/ipv6_global_conf_policy.h",
    "trunk/user/rc/src/tests/ipv6_global_conf_policy.c",
    "scripts/check_ipv6_service_type_status.py",
    "trunk/user/shared/src/netutils.c",
    "trunk/user/shared/src/netutils.h",
    "trunk/user/shared/src/ipv6_service_type_policy.h",
    "trunk/user/shared/src/tests/ipv6_service_type_policy.c",
    "trunk/user/rc/src/net6.c",
    "trunk/user/rc/src/ipv6_restart_policy.h",
    "trunk/user/rc/src/tests/ipv6_restart_policy.c",
    "trunk/user/rc/src/service_start_status.h",
    "trunk/user/rc/src/tests/ipv6_cleanup_policy.c",
    "trunk/user/rc/src/ipv6_cleanup_policy.h",
    "trunk/user/rc/src/rc.h",
    "trunk/user/rc/src/ipv6_boot_policy.h",
    "trunk/user/rc/src/tests/ipv6_boot_policy.c",
    "trunk/user/rc/src/net_wan6.c",
    "trunk/user/rc/src/wan6_startup_snapshot_policy.h",
    "trunk/user/rc/src/tests/wan6_startup_snapshot_policy.c",
    "trunk/user/rc/src/wan6_dhcp_callback_snapshot_policy.h",
    "trunk/user/rc/src/tests/wan6_dhcp_callback_snapshot_policy.c",
    "trunk/user/rc/src/wan6_teardown_policy.h",
    "trunk/user/rc/src/tests/wan6_teardown_policy.c",
    "trunk/user/rc/src/net_lan6.c",
    "trunk/user/rc/src/lan6_reset_snapshot_policy.h",
    "trunk/user/rc/src/lan6_host_address_text_policy.h",
    "trunk/user/rc/src/tests/lan6_reset_snapshot_policy.c",
    "trunk/user/rc/src/net_lan.c",
    "trunk/user/rc/src/services_stor.c",
    "trunk/user/rc/src/net_wan.c",
    "trunk/user/rc/src/vpn_openvpn.c",
    "trunk/user/rc/src/openvpn_ipv6_protocol_policy.h",
    "trunk/user/rc/src/tests/openvpn_ipv6_protocol_policy.c",
    "trunk/user/rc/src/rc.c",
    "trunk/user/rc/src/firewall_ex.c",
    "trunk/user/rc/src/net_ppp.c",
    "trunk/user/rc/src/ppp_wan_option_policy.h",
    "trunk/user/rc/src/tests/ppp_wan_option_policy.c",
    "trunk/user/pppoe/mwan.sh",
    "trunk/user/pppoe/tests/mwan_lifecycle.sh",
}
assert set(ipv6_push_paths) == required_ipv6_workflow_paths, (
    "IPv6 push filter omits or adds a tested dependency"
)
assert ipv6_push_paths == ipv6_pr_paths, (
    "IPv6 push/pull_request path filters diverge"
)
