#!/usr/bin/env python3
"""Require IPTV proxy transitions to fail closed on unreadable NVRAM identity/policy."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/rc/src/net.c").read_text()
ZCIP_SOURCE = (ROOT / "trunk/user/busybox/busybox-1.24.x/networking/zcip.c").read_text()
WAN_SOURCE = (ROOT / "trunk/user/rc/src/net_wan.c").read_text()
IGMP_CONFIG_POLICY = (ROOT / "trunk/user/rc/src/igmpproxy_config_file.h").read_text()
IPTV_NVRAM_POLICY = (ROOT / "trunk/user/rc/src/iptv_proxy_nvram_policy.h").read_text()
IPTV_NVRAM_TEST = (ROOT / "trunk/user/rc/src/tests/iptv_proxy_nvram_policy.c").read_text()
IPTV_ALTNET_POLICY = (ROOT / "trunk/user/rc/src/iptv_proxy_altnet_policy.h").read_text()
VLAN_INTERFACE_POLICY = (ROOT / "trunk/user/rc/src/vlan_interface_policy.h").read_text()
VLAN_INTERFACE_TEST = (ROOT / "trunk/user/rc/src/tests/vlan_interface_policy.c").read_text()
IGMP_CONFIG_TEST = (ROOT / "trunk/user/rc/src/tests/igmpproxy_config_file.c").read_text()


def require(condition, message):
    if not condition:
        print(f"IPTV NVRAM status contract: FAIL: {message}", file=sys.stderr)
        raise SystemExit(1)


def body(signature):
    start = SOURCE.index(signature)
    opening = SOURCE.index("{", start)
    depth = 0
    state = "code"
    quote = ""
    index = opening
    while index < len(SOURCE):
        char = SOURCE[index]
        nxt = SOURCE[index + 1] if index + 1 < len(SOURCE) else ""
        if state == "code":
            if char == "/" and nxt == "*":
                state = "block_comment"
                index += 2
                continue
            if char == "/" and nxt == "/":
                state = "line_comment"
                index += 2
                continue
            if char in ("'", '"'):
                quote = char
                state = "quoted"
            elif char == "{":
                depth += 1
            elif char == "}":
                depth -= 1
                if depth == 0:
                    return SOURCE[opening + 1:index]
        elif state == "quoted":
            if char == chr(92):
                index += 2
                continue
            if char == quote:
                state = "code"
        elif state == "line_comment":
            if char == chr(10):
                state = "code"
        elif state == "block_comment":
            if char == "*" and nxt == "/":
                state = "code"
                index += 2
                continue
        index += 1
    raise AssertionError(f"unterminated function: {signature}")


stop = body("stop_igmpproxy_locked(char *wan_ifname)")
start = body("start_igmpproxy_locked(char *wan_ifname)")
restart = body("restart_iptv_locked(int is_ap_mode)")
settings_reader = body("net_iptv_proxy_nvram_settings_read(")
marker_publish = body("iptv_proxy_msd_lite_marker_publish(int is_msd_lite)")
start_udpxy = body("start_udpxy_locked(char *wan_ifname)")
start_proxies = body("start_iptv_proxies(char *wan_ifname)")
start_internal = body("start_igmpproxy_with_settings_locked(char *wan_ifname,")
stop_internal = body("stop_igmpproxy_with_viptv_locked(")

require('#include "iptv_proxy_nvram_policy.h"' in SOURCE,
        "production source must include the tested settings policy")
marker_publish_compact = "".join(marker_publish.split())
start_udpxy_compact = "".join(start_udpxy.split())
require("iptv_proxy_msd_lite_marker_value(int compiled_with_msd_lite)" in IPTV_NVRAM_POLICY and
        'return compiled_with_msd_lite ? "1" : "0";' in IPTV_NVRAM_POLICY and
        "test_msd_lite_marker_tracks_compiled_variant" in IPTV_NVRAM_TEST and
        'strcmp(iptv_proxy_msd_lite_marker_value(1), "1")' in IPTV_NVRAM_TEST and
        'strcmp(iptv_proxy_msd_lite_marker_value(0), "0")' in IPTV_NVRAM_TEST,
        "MSD Lite marker policy must distinguish both compiled daemon variants")
require('nvram_set("msd_lite_enable",iptv_proxy_msd_lite_marker_value(is_msd_lite))' in marker_publish_compact and
        "rc_wan_nvram_write_status(marker_api_result,marker_errno)" in marker_publish_compact and
        "if(marker_status!=0)errno=marker_status;" in marker_publish_compact,
        "MSD Lite mode marker publication must preserve checked NVRAM write errors")
require('#ifdefined(APP_MSD_LITE)marker_status=iptv_proxy_msd_lite_marker_publish(1);#elsemarker_status=iptv_proxy_msd_lite_marker_publish(0);#endif' in start_udpxy_compact and
        start_udpxy_compact.index("msd_lite_config_publish(") <
        start_udpxy_compact.index("iptv_proxy_msd_lite_marker_publish(1)") <
        start_udpxy_compact.index('eval("/usr/bin/msd_lite"') and
        start_udpxy_compact.index("iptv_proxy_msd_lite_marker_publish(0)") <
        start_udpxy_compact.index('eval("/usr/sbin/udpxy"'),
        "each build variant must publish its mode marker after config preparation and before daemon launch")
require('#include "iptv_proxy_altnet_policy.h"' in IPTV_NVRAM_POLICY and
        "iptv_proxy_altnet_normalize(settings->altnet" in IPTV_NVRAM_POLICY,
        "the checked snapshot must normalize empty altnet and reject invalid IPv4/CIDR before proxy transitions")
require('match_value(context, name, "0", missing_value, &matches_zero)' in IPTV_NVRAM_POLICY and
        'match_value(context, name, "1", missing_value, &matches_one)' in IPTV_NVRAM_POLICY and
        '"mr_enable_x", "1", &enabled' in IPTV_NVRAM_POLICY and
        '"mr_qleave_x", "0",' in IPTV_NVRAM_POLICY and
        "settings->quickleave = quickleave;" in IPTV_NVRAM_POLICY and
        'match_value(context, "mr_enable_x", "1"' not in IPTV_NVRAM_POLICY and
        'match_value(context, "mr_qleave_x", "0"' not in IPTV_NVRAM_POLICY,
        "IPTV selectors must accept exact 0/1 with legacy missing-key defaults")
require('#include "iptv_proxy_altnet_policy.h"' in IGMP_CONFIG_POLICY and
        "iptv_proxy_altnet_is_valid(value)" in IGMP_CONFIG_POLICY and
        "IPTV_PROXY_ALTN_DEFAULT" in IPTV_ALTNET_POLICY and
        "if (prefix > 3 || (prefix == 3 && digit > 2))" in IPTV_ALTNET_POLICY and
        "prefix = prefix * 10 + digit;" in IPTV_ALTNET_POLICY,
        "IGMP writer and NVRAM preflight must share strict inet_addr-compatible IPv4/CIDR validation")
require("iptv_proxy_nvram_settings_read(" in settings_reader and
        "net_nvram_transaction_begin(&transaction)" in settings_reader and
        "net_nvram_transaction_end(&transaction)" in settings_reader and
        "end_status != 0 && status == 0" in settings_reader,
        "all proxy settings must be snapshotted and transaction close checked")

require('net_nvram_copy_setting_status(\n\t\t"viptv_ifname"' in stop and
        "if (nvram_status != 0)" in stop and
        "return nvram_status;" in stop,
        "standalone proxy stop must fail closed when VLAN identity cannot be read")
start_compact = "".join(start.split())
require("net_iptv_proxy_nvram_settings_read(&settings)" in start_compact and
        "bridge_readiness_status=iptv_proxy_bridge_preflight_status();" in start_compact and
        "start_igmpproxy_with_settings_locked(wan_ifname,&settings,bridge_readiness_status)" in start_compact,
        "standalone proxy start must use one checked settings snapshot and verified bridge preflight")
start_proxies_compact = "".join(start_proxies.split())
start_proxies_gate = start_proxies_compact.index(
    "iptv_proxy_bridge_preflight_status()"
)
start_proxies_launch = start_proxies_compact.index("start_udpxy_locked(wan_ifname)")
require(start_proxies_gate < start_proxies_launch and
        'returnnet_iptv_proxy_lifecycle_lock_finish(lock_fd,readiness_status,"startIPTVproxyset")' in start_proxies_compact,
        "AP boot proxy startup must verify LAN interface and multicast bridge readiness before launching listeners")
stop_adapter = body("iptv_proxy_stop_request_run(void *context)")
require("settings->enabled" in start_internal and
        "settings->altnet" in start_internal and
        "settings->quickleave" in start_internal and
        "iptv_proxy_restart_stop_after_preflight(" in start_internal and
        "iptv_proxy_stop_request_run" in start_internal and
        "nvram_" not in start_internal and
        "stop_igmpproxy_with_viptv_locked(" in stop_adapter,
        "proxy restart must reuse the captured VLAN identity without additional NVRAM reads")
start_internal_compact = "".join(start_internal.split())
internal_bridge_gate = start_internal_compact.index(
    "iptv_proxy_bridge_start_status(bridge_config_status,lan_interface_readiness_status())"
)
internal_stop = start_internal_compact.index("iptv_proxy_restart_stop_after_preflight(")
internal_listener = start_internal_compact.index("start_udpxy_locked(wan_ifname)")
internal_header_start = SOURCE.index("start_igmpproxy_with_settings_locked(char *wan_ifname,")
internal_header_end = SOURCE.index("{", internal_header_start)
internal_header = "".join(SOURCE[internal_header_start:internal_header_end].split())
require(internal_bridge_gate < internal_stop < internal_listener and
        "intbridge_config_status" in internal_header,
        "IGMP restart must confirm bridge/config readiness before stopping old listeners or starting replacements")
require("proxy restart aborted before stop because LAN bridge readiness is not confirmed" in start_internal,
        "IGMP readiness failures must preserve existing listeners, log and propagate the failure")
start_internal_compact = "".join(start_internal.split())
require('#include "igmpproxy_config_file.h"' in SOURCE and
        "igmpproxy_config_publish(igmpproxy_conf,&config_values,&retained_config_path,&config_cleanup_status)" in start_internal_compact and
        "recovery file retained at %s" in start_internal and
        "free(retained_config_path);" in start_internal,
        "the validated IGMP config helper must report failed staged-file cleanup to the production proxy launch path")
require('#include "iptv_proxy_altnet_policy.h"' in IGMP_CONFIG_POLICY and
        "iptv_proxy_altnet_is_valid(value)" in IGMP_CONFIG_POLICY and
        "if (*cursor == '0' && cursor[1] >= '0' && cursor[1] <= '9')" in IPTV_ALTNET_POLICY and
        "if (octet != 255U)" in IPTV_ALTNET_POLICY and
        "&& !all_ones;" in IPTV_ALTNET_POLICY,
        "IGMP altnet validation must share the strict inet_addr-compatible octal and INADDR_NONE policy")
require('"010.0.0.0/8"' in IGMP_CONFIG_TEST and
        '"192.168.001.1/24"' in IGMP_CONFIG_TEST and
        '"255.255.255.255/32"' in IGMP_CONFIG_TEST and
        'igmpproxy_config_altnet_token("255.255.255.254/32")' in IGMP_CONFIG_TEST,
        "IGMP config regression must cover octal aliases and the inet_addr broadcast sentinel")
vlan_probe = body("inspect_vlan_iface(const char *vlan_ifname, int *exists)")
require("get_interface_flags(vlan_ifname)" in vlan_probe and
        "vlan_interface_probe_result(flags, probe_errno, exists)" in vlan_probe,
        "IPTV transitions must use the checked tri-state VLAN interface probe")
require('#include "vlan_interface_policy.h"' in SOURCE and
        "vlan_interface_probe_result(int ifflags, int probe_errno, int *exists)" in VLAN_INTERFACE_POLICY and
        "check_probe(-1, EACCES, EACCES, 0)" in VLAN_INTERFACE_TEST,
        "the checked VLAN probe errno contract must be covered by the host regression")

stop_internal_compact = "".join(stop_internal.split())
require("inspect_vlan_iface(viptv_iflast,&vlan_exists)" in stop_internal_compact and
        "if(vlan_status!=0)" in stop_internal_compact and
        "returnvlan_status;" in stop_internal_compact and
        "kill_services(svcs,3,1)" in stop_internal_compact,
        "proxy stop must not kill processes when IPTV VLAN presence is indeterminate")
require("is_interface_exist(" not in stop_internal,
        "proxy stop must not collapse an interface probe failure into absence")

start_internal_compact = "".join(start_internal.split())
start_vlan_probe = "inspect_vlan_iface(settings->viptv_ifname,&vlan_exists)"
require(start_vlan_probe in start_internal_compact and
        start_internal_compact.index(start_vlan_probe) <
        start_internal_compact.index("iptv_proxy_restart_stop_after_preflight(") <
        start_internal_compact.index("start_udpxy_locked(wan_ifname)"),
        "proxy start must preflight VLAN presence and bridge readiness before stop/start side effects")
require("if(vlan_status!=0)" in start_internal_compact and
        "returnvlan_status;" in start_internal_compact and
        "is_interface_exist(" not in start_internal,
        "proxy start must fail closed on an unknown IPTV VLAN state")

restart_compact = "".join(restart.split())
bridge = restart_compact.index("config_bridge(is_ap_mode)")
vlan_probe = "inspect_vlan_iface(proxy_settings.viptv_ifname,&vlan_exists)"
vlan_checks = [i for i in range(len(restart_compact))
               if restart_compact.startswith(vlan_probe, i)]
require(len(vlan_checks) == 2 and vlan_checks[0] < bridge < vlan_checks[1],
        "restart must re-check IPTV VLAN presence after bridge setup may create it")
require(restart_compact.index("net_iptv_proxy_nvram_settings_read(&proxy_settings)") <
        vlan_checks[0] < bridge and "returnoperation_status;" in restart_compact[:bridge],
        "restart must preflight settings and interface status before bridge changes")
require("is_interface_exist(" not in restart,
        "restart must not map an unknown VLAN probe to the physical WAN")
read_wan = restart_compact.index('get_wan_unit_value_copy_status(0,"ifname",fallback_wan_ifname_value,sizeof(fallback_wan_ifname_value))')
validate_wan = restart_compact.index('fallback_wan_status=wan_ifname_snapshot_status(operation_status,fallback_wan_ifname_value,fallback_wan_ifname,sizeof(fallback_wan_ifname))')
preflight_guard = restart_compact.index("if(fallback_wan_status!=0&&!vlan_exists)")
post_bridge_guard = restart_compact.index("if(!vlan_exists&&fallback_wan_status!=0)", bridge)
proxy_start = restart_compact.index("start_igmpproxy_with_settings_locked(wan_ifname,&proxy_settings,bridge_config_status)")
require(read_wan < validate_wan < preflight_guard < bridge < vlan_checks[1] < post_bridge_guard < proxy_start,
        "restart must validate the fallback before bridge mutation when needed, then fail closed if post-bridge VLAN fallback is unavailable")
require("get_man_ifname(0)" not in restart and
        "wan_ifname=vlan_exists?proxy_settings.viptv_ifname:fallback_wan_ifname" in restart_compact,
        "restart must keep the checked MAN fallback and post-bridge VLAN selection")
require("start_igmpproxy_with_settings_locked(" in restart and
        "start_igmpproxy(wan_ifname)" not in restart,
        "restart must reuse its original snapshot and avoid a second NVRAM read")
require("bridge_config_status = config_bridge(is_ap_mode)" in restart and
        "start_igmpproxy_with_settings_locked(wan_ifname,&proxy_settings,bridge_config_status)" in restart_compact,
        "router-mode restart must pass config_bridge status to proxy readiness gate")
ap_gate = restart_compact.index(
    "iptv_proxy_bridge_start_status(bridge_config_status,lan_interface_readiness_status())"
)
restart_stop = restart_compact.index("iptv_proxy_restart_stop_after_preflight(", ap_gate)
ap_listener = restart_compact.index("start_udpxy_locked(IFNAME_BR)", restart_stop)
require(ap_gate < restart_stop < ap_listener and
        "returnrc_first_service_start_status(start_status,bridge_readiness_status)" in restart_compact,
        "AP-mode restart must gate bridge readiness before stopping old listeners or starting replacements")

policy_test = (ROOT / "trunk/user/rc/src/tests/iptv_proxy_nvram_policy.c").read_text()
for marker in ("test_bridge_dependent_proxy_start_requires_complete_readiness",
               "test_missing_keys_preserve_legacy_defaults",
               "test_configured_values_are_copied_to_one_snapshot",
               "test_disabled_proxy_skips_dependent_reads",
               "test_any_required_read_failure_invalidates_snapshot",
               "test_invalid_altnet_values_fail_closed",
               "test_invalid_boolean_selectors_fail_closed",
               "test_oversized_values_fail_closed",
               "test_existing_proxy_is_preserved_when_bridge_config_fails",
               "test_existing_proxy_is_preserved_when_live_bridge_is_not_ready",
               "test_existing_proxy_stops_only_after_successful_bridge_preflight",
               "test_proxy_stop_policy_rejects_missing_operation"):
    require(marker in policy_test, "IPTV snapshot regression is missing: " + marker)
require('"239.0.0.0/9"' in policy_test and
        'assert(igmpproxy_config_altnet_token("192.0.2.1/9"));' in IGMP_CONFIG_TEST,
        "single-digit CIDR prefixes within the valid range must remain accepted")


# ZeroConf monitors must gracefully drain their synchronous callbacks before
# full WAN teardown takes the IPTV lifecycle lock. Other WAN daemons remain in
# the later, lock-protected inventory; do not conflate the two stop phases.
wan_services_start = WAN_SOURCE.index("char* svcs_wan[] = {")
wan_services_end = WAN_SOURCE.index("};", wan_services_start)
wan_services = WAN_SOURCE[wan_services_start:wan_services_end]
zcip_services_start = WAN_SOURCE.index("char* svcs_zcip[] = {")
zcip_services_end = WAN_SOURCE.index("};", zcip_services_start)
zcip_services = WAN_SOURCE[zcip_services_start:zcip_services_end]
require('"zcip-viptv"' in zcip_services and '"zcip"' in zcip_services,
        "full WAN stop must gracefully drain both IPTV and broadband ZeroConf monitors")
require('"zcip-viptv"' not in wan_services and '"zcip"' not in wan_services,
        "ZeroConf monitors must not be stopped again after taking the IPTV lock")
wan_stop_start = WAN_SOURCE.index("stop_wan_locked(void)")
zcip_stop_call = WAN_SOURCE.find("kill_services(svcs_zcip, 30, 0)", wan_stop_start)
iptv_lock_call = WAN_SOURCE.find("iptv_proxy_lifecycle_lock_acquire()", wan_stop_start)
wan_stop_call = WAN_SOURCE.find("kill_services(svcs_wan, 3, 1)", wan_stop_start)
require(0 <= zcip_stop_call < iptv_lock_call < wan_stop_call,
        "ZeroConf callbacks must drain before the IPTV lock and remaining WAN daemon stop")

dynamic_stop_start = WAN_SOURCE.index("wan_viptv_dynamic_stop_callback(void *opaque)")
dynamic_stop_body = WAN_SOURCE[dynamic_stop_start:dynamic_stop_start + 500]
require('"zcip-viptv"' in dynamic_stop_body and "kill_services(services, 30, 0)" in dynamic_stop_body,
        "IPTV ZeroConf rollback must drain callbacks without force-killing the monitor")

zcip_start_start = WAN_SOURCE.index("int start_zcip_viptv(char *man_ifname)")
zcip_start_body = WAN_SOURCE[zcip_start_start:zcip_start_start + 400]
require('eval("/sbin/zcip", "-q", "-i", man_ifname, SCRIPT_ZCIP_VIPTV)' in zcip_start_body,
        "IPTV ZeroConf startup must select the separate process identity")
require('#define IPTV_INSTANCE (opts & 32)' in ZCIP_SOURCE and
        'getopt32(argv, "fqr:l:vi"' in ZCIP_SOURCE and
        'prctl(PR_SET_NAME, "zcip-viptv"' in ZCIP_SOURCE and
        'strcpy(original_argv[0], "zcip-viptv")' in ZCIP_SOURCE,
        "BusyBox zcip must publish the process name used by IPTV teardown")

print("IPTV NVRAM status contract: PASS")
print("IPTV ZeroConf stop contract: PASS")
