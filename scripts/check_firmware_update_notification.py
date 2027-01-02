#!/usr/bin/env python3
"""Verify firmware-update failures remain visible to PID 1 notifications."""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
RC_DIR = ROOT / "trunk/user/rc/src"
rc_source = (RC_DIR / "rc.c").read_text()
net_source = (RC_DIR / "net.c").read_text()
rc_header = (RC_DIR / "rc.h").read_text()
policy = (RC_DIR / "rc_notify_batch_policy.h").read_text()
policy_test = (RC_DIR / "tests/rc_notify_batch_policy.c").read_text()
stop_policy = (RC_DIR / "firmware_update_stop_policy.h").read_text()
stop_policy_test = (RC_DIR / "tests/firmware_update_stop_policy.c").read_text()
service_snapshot_policy = (RC_DIR / "firmware_update_service_snapshot_policy.h").read_text()
service_status_header = (RC_DIR / "service_start_status.h").read_text()
service_snapshot_test = (RC_DIR / "tests/firmware_update_service_snapshot_policy.c").read_text()
service_lifecycle_policy = (RC_DIR / "service_lifecycle_policy.h").read_text()
service_lifecycle_test = (RC_DIR / "tests/service_lifecycle_policy.c").read_text()
watchdog_source = (RC_DIR / "watchdog.c").read_text()
frp_source = (ROOT / "trunk/user/frp/frp.sh").read_text()
ddnsto_source = (ROOT / "trunk/user/ddnsto/ddnsto.sh").read_text()
aldriver_source = (ROOT / "trunk/user/aliyundrive-webdav/aliyundrive-webdav.sh").read_text()
iappd_source = (ROOT / "trunk/user/ralinkiappd/iappd.sh").read_text()
wireguard_source = (ROOT / "trunk/user/wireguard/wireguard.sh").read_text()
wireguard_test_source = (ROOT / "trunk/user/wireguard/tests/wireguard_lifecycle.sh").read_text()
aliddns_source = (ROOT / "trunk/user/aliddns/aliddns.sh").read_text()
sqm_run_source = (ROOT / "trunk/user/sqm-qos/files/usr/lib/sqm/run.sh").read_text()
sqm_start_source = (ROOT / "trunk/user/sqm-qos/files/usr/lib/sqm/start-sqm").read_text()
sqm_start_test_source = (ROOT / "trunk/user/sqm-qos/tests/start_status.sh").read_text()
sqm_stop_source = (ROOT / "trunk/user/sqm-qos/files/usr/lib/sqm/stop-sqm").read_text()
sqm_stop_test_source = (ROOT / "trunk/user/sqm-qos/tests/stop_status.sh").read_text()
services_source = (RC_DIR / "services.c").read_text()
services_ex_source = (RC_DIR / "services_ex.c").read_text()
vpn_client_source = (RC_DIR / "vpn_client.c").read_text()
vpn_server_source = (RC_DIR / "vpn_server.c").read_text()
vpn_openvpn_source = (RC_DIR / "vpn_openvpn.c").read_text()
vpn_service_header = (RC_DIR / "firmware_update_vpn_service.h").read_text()
shadowsocks_source = (ROOT / "trunk/user/shadowsocks/scripts/shadowsocks.sh").read_text()
shadowsocks_test_source = (ROOT / "trunk/user/shadowsocks/tests/start_status.sh").read_text()
cflags = (ROOT / "trunk/user/cflags.mk").read_text()


def block(source, signature):
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    for pos in range(opening, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:pos]
    raise AssertionError("unterminated block: " + signature)


assert re.search(r"static\s+int\s+flash_firmware\s*\(\s*void\s*\)", rc_source)
assert '#include "rc_notify_batch_policy.h"' in rc_source
flash = block(rc_source, "flash_firmware(void)")
assert not re.search(r"\breturn\s*;", flash), "firmware aborts must not return success implicitly"
assert flash.count("return -1;") >= 10, "all preparation abort paths must return failure"

assert '#include "firmware_update_stop_policy.h"' in rc_source
assert '#include "firmware_update_service_snapshot_policy.h"' in rc_source
background_snapshot = block(rc_source, "firmware_update_snapshot_background_services(")
background_restore = block(rc_source, "firmware_update_restore_background_services(")
assert all(name in background_snapshot for name in (
    '"networkmap"', '"lld2d"', '"detect_internet"', '"rstats"', '"infosvr"', '"crond"',
    '"bin_scutclient"', '"bin_mentohust"', '"vlmcsd"', '"iperf3"',
    '"dns-forwarder"', '"AdGuardHome"', '"smartdns"', '"adbyby"', '"ttyd"', '"zerotier-one"',
    "firmware_update_snapshot_frp_service", "firmware_update_snapshot_ddnsto_service",
    "firmware_update_snapshot_aldriver_service", "firmware_update_snapshot_iappd_service",
    "firmware_update_snapshot_wireguard_service", "firmware_update_snapshot_aliddns_service",
    "firmware_update_snapshot_shadowsocks_service"
))

# DNSMasq remains active when firmware preparation stops VLMCSD. Keep its
# generated KMS SRV record synchronized with the daemon's live process state.
restore_compact = "".join(background_restore.split())
restore_refresh = restore_compact.index(
    "firmware_update_service_should_restore(snapshot,FIRMWARE_UPDATE_SERVICE_VLMCSD)"
)
assert restore_compact.index("for(i=0;i<count;i++)") < restore_refresh
assert restore_compact.index("dns_refresh_status=restart_dhcpd();", restore_refresh) > restore_refresh
assert restore_compact.index("errno=saved_errno;", restore_refresh) > restore_refresh

assert all(macro in background_snapshot for macro in (
    "APP_SCUT", "APP_MENTOHUST", "APP_VLMCSD", "APP_IPERF3", "APP_TTYD", "APP_ZEROTIER",
    "firmware_update_snapshot_shadowsocks_service"
))
snapshot_daemon = block(rc_source, "firmware_update_snapshot_background_daemon(")
assert "record_status != 0" in snapshot_daemon
assert "process_snapshot_release(&process);" in snapshot_daemon
assert "presence != PROCESS_PRESENCE_ABSENT" in service_snapshot_policy
assert "presence != PROCESS_PRESENCE_RUNNING" in service_snapshot_policy
assert "snapshot->observed_mask = 0;" in service_snapshot_policy
assert "PROCESS_PRESENCE_UNKNOWN" in service_snapshot_test

assert "FIRMWARE_UPDATE_SERVICE_VPN_SERVER" in service_snapshot_policy
assert "FIRMWARE_UPDATE_SERVICE_VPN_CLIENT" in service_snapshot_policy
assert "firmware_update_vpn_client_presence" in vpn_service_header
assert "firmware_update_vpn_server_presence" in vpn_service_header
vpn_snapshot = block(rc_source, "firmware_update_snapshot_background_services(")
assert "firmware_update_vpn_server_presence" in vpn_snapshot
assert "firmware_update_vpn_client_presence" in vpn_snapshot
vpn_client_presence = block(vpn_client_source, "firmware_update_vpn_client_presence(")
assert "nvram_transaction_begin" in vpn_client_presence
assert "process_pidfile_read_identity" in vpn_client_presence
assert 'process_inventory_scan("xl2tpd"' in vpn_client_presence
assert "firmware_update_openvpn_client_presence" in vpn_client_presence
assert "#else" in vpn_client_presence and "ENOTSUP" in vpn_client_presence
assert 'if (status == 0 && (type == 1 || l2tp_marker))' in vpn_client_presence
assert '"vpnc_state_t"' in vpn_client_presence
assert "firmware_update_vpn_client_l2tp_presence" in vpn_client_presence
assert "firmware_update_vpn_client_l2tp_presence" in vpn_service_header
vpn_server_presence = block(vpn_server_source, "firmware_update_vpn_server_presence(")
assert "nvram_transaction_begin" in vpn_server_presence
assert 'process_inventory_scan("xl2tpd"' in vpn_server_presence
assert "vpn_server_pptpd_presence" in vpn_server_presence
assert "firmware_update_openvpn_server_presence" in vpn_server_presence
assert "#else" in vpn_server_presence and "ENOTSUP" in vpn_server_presence
assert "firmware_update_vpn_server_l2tp_presence" in vpn_server_presence
assert "firmware_update_vpn_server_l2tp_presence" in vpn_service_header
assert "firmware_update_vpn_server_l2tp_presence" in service_snapshot_test
assert "firmware_update_vpn_client_l2tp_presence" in service_snapshot_test
assert "openvpn_read_process_identity(SERVER_PID_FILE" in vpn_openvpn_source
assert "openvpn_read_process_identity(CLIENT_PID_FILE" in vpn_openvpn_source
vpn_restore = block(rc_source, "firmware_update_restore_vpn_service(")
assert "firmware_update_service_restore_action" in vpn_restore
assert "FIRMWARE_UPDATE_RESTORE_UNKNOWN" in vpn_restore
assert "start_service()" in vpn_restore
vpn_server_restore_case = background_restore.split(
    "if (order[i] == FIRMWARE_UPDATE_SERVICE_VPN_SERVER)", 1
)[1].split("if (order[i] == FIRMWARE_UPDATE_SERVICE_VPN_CLIENT)", 1)[0]
assert "restart_vpn_server," in vpn_server_restore_case
assert not re.search(r"(?<!re)\bstart_vpn_server\b", vpn_server_restore_case), (
    "VPN server rollback must reapply firewall/WAN authorization through restart_vpn_server"
)
vpn_restart = block(vpn_server_source, "restart_vpn_server(void)")
assert "restart_firewall_with_upnp_lifecycle_lock_status" in vpn_restart
assert "vpn_server_restart_firewall_allows_start(firewall_rules_status)" in vpn_restart
upnp_restore_case = background_restore.split(
    "case FIRMWARE_UPDATE_SERVICE_UPNP:", 1
)[1].split("default:", 1)[0]
assert "start_service = restart_upnp;" in upnp_restore_case
assert "start_service = start_upnp;" not in upnp_restore_case
upnp_restart = block(services_ex_source, "restart_upnp(void)")
assert "rc_upnp_restart_run_with_preflight" in upnp_restart
assert "stop_upnp_locked" in upnp_restart
assert "restart_firewall_locked" in upnp_restart
upnp_firewall = block(services_ex_source, "restart_firewall_locked(void)")
assert "restart_firewall_rules(&router_mode)" in upnp_firewall
assert "rc_upnp_restart_after_firewall_locked" in upnp_firewall
vpn_restore_order = block(service_snapshot_policy, "firmware_update_service_restore_order(")
assert vpn_restore_order.index("FIRMWARE_UPDATE_SERVICE_VPN_SERVER") < vpn_restore_order.index("FIRMWARE_UPDATE_SERVICE_VPN_CLIENT")
vpn_stop_failure = block(rc_source, "flash_firmware(void)")
assert "firmware_update_restore_background_services(&background_services);" in vpn_stop_failure
assert "firmware update aborted: VPN client/server endpoint stop incomplete" in vpn_stop_failure
assert "kill_services(svcs, 6, 1)" not in vpn_stop_failure
assert '"pppd"' not in vpn_stop_failure

# The VPN process/config snapshot and endpoint stop must be one serialized
# lifecycle operation; otherwise start/stop can race between the two.
vpn_lock_acquire = vpn_stop_failure.index("lock_fd = vpn_server_lifecycle_lock_acquire();")
vpn_snapshot_index = vpn_stop_failure.index(
    "firmware_update_snapshot_background_services(&background_services)")
vpn_client_stop_index = vpn_stop_failure.index("stop_vpn_client_under_lifecycle_lock()")
vpn_server_stop_index = vpn_stop_failure.index("stop_vpn_server_under_lifecycle_lock()")
vpn_lock_release_index = vpn_stop_failure.rindex(
    "release_status = vpn_server_lifecycle_lock_release(lock_fd);")
assert vpn_lock_acquire < vpn_snapshot_index < vpn_client_stop_index
assert vpn_client_stop_index < vpn_server_stop_index < vpn_lock_release_index
vpn_snapshot_failure = vpn_stop_failure[
    vpn_snapshot_index:vpn_client_stop_index]
assert "vpn_server_lifecycle_lock_release(lock_fd)" in vpn_snapshot_failure
assert "snapshot_errno = errno > 0 ? errno : EIO" in vpn_snapshot_failure
assert "errno = snapshot_errno" in vpn_snapshot_failure

shadowsocks_presence = block(rc_source, "firmware_update_shadowsocks_process_presence(")
assert 'system("/usr/bin/shadowsocks.sh status")' in shadowsocks_presence
assert "WIFEXITED(wait_status)" in shadowsocks_presence
assert "WEXITSTATUS(wait_status)" in shadowsocks_presence
assert "case 3:" in shadowsocks_presence
assert shadowsocks_presence.index("case 3:") < shadowsocks_presence.index("return PROCESS_PRESENCE_ABSENT")
assert "return PROCESS_PRESENCE_RUNNING" in shadowsocks_presence
assert "return PROCESS_PRESENCE_UNKNOWN" in shadowsocks_presence
shadowsocks_snapshot = block(rc_source, "firmware_update_snapshot_shadowsocks_service(")
assert "APP_SHADOWSOCKS" in shadowsocks_snapshot
assert "firmware_update_shadowsocks_process_presence" in shadowsocks_snapshot
assert "FIRMWARE_UPDATE_SERVICE_SHADOWSOCKS" in shadowsocks_snapshot
shadowsocks_starter = block(rc_source, "firmware_update_start_shadowsocks(void)")
assert "start_ss_for_firmware_restore()" in shadowsocks_starter
assert "firmware_update_shadowsocks_process_presence" in shadowsocks_starter
checked_restore_start = block(services_source, "start_ss_for_firmware_restore(void)")
checked_restore_start_compact = "".join(checked_restore_start.split())
assert (
    'returnservices_eval_script_action_status("Shadowsocks","/usr/bin/shadowsocks.sh","start-for-firmware-restore");'
    in checked_restore_start_compact
)
assert 'eval("/usr/bin/shadowsocks.sh","start-for-firmware-restore")' not in checked_restore_start_compact
checked_restore_helper = block(
    services_source, "services_eval_script_action_status(const char *service_name,"
)
checked_restore_helper_compact = "".join(checked_restore_helper.split())
restore_clear = checked_restore_helper.index("errno = 0;")
restore_launch = checked_restore_helper.index(
    "launch_status = eval(script_path, action);", restore_clear
)
restore_capture = checked_restore_helper.index(
    "launch_errno = errno;", restore_launch
)
restore_success = checked_restore_helper.index(
    "if (launch_status == 0)", restore_capture
)
restore_normalize = checked_restore_helper.index(
    "failure_errno = rc_service_eval_failure_errno(", restore_success
)
restore_log = checked_restore_helper.index("logmessage(LOGNAME,", restore_normalize)
restore_errno = checked_restore_helper.index(
    "errno = failure_errno;", restore_log
)
restore_failure_return = checked_restore_helper.index(
    "return failure_errno;", restore_errno
)
assert (
    restore_clear < restore_launch < restore_capture < restore_success
    < restore_normalize < restore_log < restore_errno < restore_failure_return
)
assert "returnlaunch_status;" not in checked_restore_helper_compact
assert "service_enabled_mode_status(" not in checked_restore_start_compact
assert "if(ss_enable!=1)" not in checked_restore_start_compact
checked_selector = block(shadowsocks_source, "ss_load_enabled_selector()")
checked_selector_compact = "".join(checked_selector.split())
assert "nvramget_checkedss_enable" in checked_selector_compact
assert "return22" in checked_selector_compact
assert "''|0|1" in checked_selector_compact
assert "start_ss_for_firmware_restore(void)" in rc_header
shadowsocks_restore_wrapper = block(shadowsocks_source, "ssp_start_for_firmware_restore()")
assert 'start_status=$?' in shadowsocks_restore_wrapper
assert '[ "$start_status" -eq 1 ] && [ "$SS_START_STATUS" -eq 0 ]' in shadowsocks_restore_wrapper
assert 'start-for-firmware-restore)' in shadowsocks_source
assert "expect_firmware_restore_start_status 0" in shadowsocks_test_source
assert "expect_firmware_restore_start_status 1" in shadowsocks_test_source
shadowsocks_restore = block(rc_source, "firmware_update_restore_shadowsocks_service(")
assert "firmware_update_service_should_restore" in shadowsocks_restore
assert "firmware_update_service_restore_action" in shadowsocks_restore
assert "firmware_update_start_shadowsocks()" in shadowsocks_restore
assert "APP_SHADOWSOCKS" in cflags
assert "status)" in shadowsocks_source and "exit 3" in shadowsocks_source and "exit 4" in shadowsocks_source
shadowsocks_group = block(shadowsocks_source, "ss_service_presence()")
assert "ss_named_processes_state" in shadowsocks_group
assert "ss_process_pattern_state '/usr/bin/ss-monitor'" in shadowsocks_group
assert all(name in shadowsocks_group for name in (
    "v2ray", "xray", "ss-redir", "ssr-redir", "ss-local",
    "trojan", "ipt2socks", "srelay", "ssr-server",
    "chinadns-ng", "dns2tcp", "dnsproxy", "microsocks"
))
shadowsocks_order = block(service_snapshot_policy, "firmware_update_service_restore_order(")
assert shadowsocks_order.index("FIRMWARE_UPDATE_SERVICE_ADBYBY") < shadowsocks_order.index("FIRMWARE_UPDATE_SERVICE_SHADOWSOCKS")
assert shadowsocks_order.index("FIRMWARE_UPDATE_SERVICE_SHADOWSOCKS") < shadowsocks_order.index("FIRMWARE_UPDATE_SERVICE_ADGUARDHOME")
shadowsocks_stop_order = block(services_source, "stop_services_internal(int stopall, int stop_usb_printer)")
assert shadowsocks_stop_order.index("stop_adguardhome()") < shadowsocks_stop_order.index("stop_ss()")
assert shadowsocks_stop_order.index("stop_ss()") < shadowsocks_stop_order.index("stop_adbyby()")
assert "test_shadowsocks_restore_requires_original_activity_and_confirmed_absence" in service_snapshot_test


frp_presence = block(rc_source, "firmware_update_frp_process_presence(")
assert 'system("/usr/bin/frp.sh status")' in frp_presence
assert "WIFEXITED(wait_status)" in frp_presence
assert "WEXITSTATUS(wait_status)" in frp_presence
assert "case 3:" in frp_presence
ddnsto_presence = block(rc_source, "firmware_update_ddnsto_process_presence(")
assert 'system("/usr/bin/ddnsto.sh status")' in ddnsto_presence
assert "WIFEXITED(wait_status)" in ddnsto_presence
assert "WEXITSTATUS(wait_status)" in ddnsto_presence
assert "case 3:" in ddnsto_presence
assert ddnsto_presence.index("case 3:") < ddnsto_presence.index("return PROCESS_PRESENCE_ABSENT")
assert "return PROCESS_PRESENCE_RUNNING" in ddnsto_presence
assert "return PROCESS_PRESENCE_UNKNOWN" in ddnsto_presence
ddnsto_snapshot = block(rc_source, "firmware_update_snapshot_ddnsto_service(")
assert "APP_DDNSTO" in ddnsto_snapshot
assert "firmware_update_ddnsto_process_presence" in ddnsto_snapshot
assert "FIRMWARE_UPDATE_SERVICE_DDNSTO" in ddnsto_snapshot
assert "CONFIG_FIRMWARE_INCLUDE_DDNSTO" in cflags and "APP_DDNSTO" in cflags
ddnsto_starter = block(rc_source, "firmware_update_start_ddnsto(void)")
assert 'system("/usr/bin/ddnsto.sh start")' in ddnsto_starter
assert "int wait_status, wait_errno, scan_error = 0, start_status;" in ddnsto_starter
assert "wait_errno = errno;" in ddnsto_starter
assert "start_status = rc_service_system_command_status(wait_status, wait_errno);" in ddnsto_starter
ddnsto_launch_result = ddnsto_starter.index("if (start_status != 0)")
ddnsto_process_probe = ddnsto_starter.index("firmware_update_ddnsto_process_presence(&scan_error)")
assert ddnsto_starter.index("wait_status = system(") < ddnsto_starter.index("wait_errno = errno;") < ddnsto_starter.index("rc_service_system_command_status(") < ddnsto_launch_result < ddnsto_process_probe
assert "errno = start_status;" in ddnsto_starter[ddnsto_launch_result:ddnsto_process_probe]
assert "return start_status;" in ddnsto_starter[ddnsto_launch_result:ddnsto_process_probe]
ddnsto_restore = block(rc_source, "firmware_update_restore_ddnsto_service(")
assert "firmware_update_service_should_restore" in ddnsto_restore
assert "firmware_update_service_restore_action" in ddnsto_restore
assert "firmware_update_start_ddnsto()" in ddnsto_restore
assert "status)" in ddnsto_source and "return 3" in ddnsto_source and "return 4" in ddnsto_source
assert "FIRMWARE_UPDATE_SERVICE_DDNSTO" in service_snapshot_policy
ddnsto_order = block(service_snapshot_policy, "firmware_update_service_restore_order(")
assert ddnsto_order.index("FIRMWARE_UPDATE_SERVICE_DDNSTO") < ddnsto_order.index("FIRMWARE_UPDATE_SERVICE_ADBYBY")
assert "test_ddnsto_restore_requires_original_activity_and_confirmed_absence" in service_snapshot_test

aliddns_presence = block(rc_source, "firmware_update_aliddns_process_presence(")
assert 'system("/usr/bin/aliddns.sh status")' in aliddns_presence
assert "WIFEXITED(wait_status)" in aliddns_presence
assert "WEXITSTATUS(wait_status)" in aliddns_presence
assert "case 3:" in aliddns_presence
assert aliddns_presence.index("case 3:") < aliddns_presence.index("return PROCESS_PRESENCE_ABSENT")
assert "return PROCESS_PRESENCE_RUNNING" in aliddns_presence
assert "return PROCESS_PRESENCE_UNKNOWN" in aliddns_presence
aliddns_snapshot = block(rc_source, "firmware_update_snapshot_aliddns_service(")
assert "APP_ALIDDNS" in aliddns_snapshot
assert "firmware_update_aliddns_process_presence" in aliddns_snapshot
assert "FIRMWARE_UPDATE_SERVICE_ALIDDNS" in aliddns_snapshot
assert "APP_ALIDDNS" in cflags
aliddns_starter = block(rc_source, "firmware_update_start_aliddns(void)")
assert "start_aliddns()" in aliddns_starter
assert "firmware_update_aliddns_process_presence" in aliddns_starter
aliddns_restore = block(rc_source, "firmware_update_restore_aliddns_service(")
assert "firmware_update_service_should_restore" in aliddns_restore
assert "firmware_update_service_restore_action" in aliddns_restore
assert "firmware_update_start_aliddns()" in aliddns_restore
assert "status)" in aliddns_source and "return 3" in aliddns_source and "return 4" in aliddns_source
assert "FIRMWARE_UPDATE_SERVICE_ALIDDNS" in service_snapshot_policy
aliddns_order = block(service_snapshot_policy, "firmware_update_service_restore_order(")
assert aliddns_order.index("FIRMWARE_UPDATE_SERVICE_TTYD") < aliddns_order.index("FIRMWARE_UPDATE_SERVICE_ALIDDNS")
assert aliddns_order.index("FIRMWARE_UPDATE_SERVICE_ALIDDNS") < aliddns_order.index("FIRMWARE_UPDATE_SERVICE_SMARTDNS")
assert "test_aliddns_restore_requires_original_activity_and_confirmed_absence" in service_snapshot_test

sqm_presence = block(rc_source, "firmware_update_sqm_process_presence(")
assert 'system("/usr/lib/sqm/run.sh status")' in sqm_presence
assert "WIFEXITED(wait_status)" in sqm_presence
assert "WEXITSTATUS(wait_status)" in sqm_presence
assert "case 3:" in sqm_presence
assert sqm_presence.index("case 3:") < sqm_presence.index("return PROCESS_PRESENCE_ABSENT")
assert "return PROCESS_PRESENCE_RUNNING" in sqm_presence
assert "return PROCESS_PRESENCE_UNKNOWN" in sqm_presence
sqm_snapshot = block(rc_source, "firmware_update_snapshot_sqm_service(")
assert "APP_SQM" in sqm_snapshot and "FIRMWARE_UPDATE_SERVICE_SQM" in sqm_snapshot
sqm_starter = block(rc_source, "firmware_update_start_sqm(void)")
assert "start_sqm()" in sqm_starter and "firmware_update_sqm_process_presence" in sqm_starter
sqm_restore = block(rc_source, "firmware_update_restore_sqm_service(")
assert "firmware_update_service_should_restore" in sqm_restore
assert "firmware_update_service_restore_action" in sqm_restore
assert "firmware_update_start_sqm()" in sqm_restore
assert "FIRMWARE_UPDATE_SERVICE_SQM" in service_snapshot_policy
sqm_order = block(service_snapshot_policy, "firmware_update_service_restore_order(")
assert sqm_order.index("FIRMWARE_UPDATE_SERVICE_ALDRIVER") < sqm_order.index("FIRMWARE_UPDATE_SERVICE_SQM")
assert sqm_order.index("FIRMWARE_UPDATE_SERVICE_SQM") < sqm_order.index("FIRMWARE_UPDATE_SERVICE_DDNSTO")
assert "test_sqm_restore_requires_original_activity_and_confirmed_absence" in service_snapshot_test
sqm_status = block(sqm_run_source, "sqm_status()")
assert '[ ! -L "${SQM_STATE_DIR}" ]' in sqm_status
assert '[ -f "${state_file}" ]' in sqm_status
assert "return 3" in sqm_status and "return 4" in sqm_status
assert 'if [ "$ACTION" = "status" ]; then' in sqm_run_source
assert sqm_run_source.index('if [ "$ACTION" = "status" ]; then') < sqm_run_source.index("update-available-qdiscs")
assert "nvram" not in sqm_status
assert 'return "$stop_status"' in sqm_run_source
assert "if sqm_stop_all; then" in sqm_run_source
assert 'return "$restart_stop_status"' in sqm_run_source
assert 'exit "$action_status"' in sqm_run_source
assert "if sqm_start; then" in sqm_start_source
assert 'if write_state_file "${STATE_FILE}"' in sqm_start_source
assert "start_status=$?" in sqm_start_source
assert "sqm_stop" in sqm_start_source
assert 'CUR_IFB="${DEV:-}"' in sqm_start_source
assert 'CUR_IFB=$(get_ifb_associated_with_if "${IFACE}")' in sqm_start_source
assert 'CUR_IFB=$(ifb_name "${IFACE}")' in sqm_start_source
assert sqm_start_source.index('CUR_IFB="${DEV:-}"') < sqm_start_source.index(chr(10) + "if sqm_stop; then" + chr(10))
assert "fail-no-dev" in sqm_start_test_source and "CLEANUP:ifb-existing" in sqm_start_test_source
assert 'rm -f "${STATE_FILE}"' in sqm_start_source
assert 'exit "${start_status}"' in sqm_start_source
assert "# SQM cleanup is intentionally best-effort" in sqm_stop_source
assert 'if rm -f "${STATE_FILE}"; then' in sqm_stop_source
assert "stop_status=$?" in sqm_stop_source
assert 'exit "${stop_status}"' in sqm_stop_source
assert 'Failed to remove SQM state file on ${IFACE}' in sqm_stop_source
assert "RM_MODE" in sqm_stop_test_source and "exit 29" in sqm_stop_test_source
assert "state marker removal failure was not recorded" in sqm_stop_test_source
aldriver_presence = block(rc_source, "firmware_update_aldriver_process_presence(")
assert 'system("/usr/bin/aliyundrive-webdav.sh status")' in aldriver_presence
assert "WIFEXITED(wait_status)" in aldriver_presence
assert "WEXITSTATUS(wait_status)" in aldriver_presence
assert "case 3:" in aldriver_presence
assert aldriver_presence.index("case 3:") < aldriver_presence.index("return PROCESS_PRESENCE_ABSENT")
assert "return PROCESS_PRESENCE_RUNNING" in aldriver_presence
assert "return PROCESS_PRESENCE_UNKNOWN" in aldriver_presence
aldriver_snapshot = block(rc_source, "firmware_update_snapshot_aldriver_service(")
assert "APP_ALDRIVER" in aldriver_snapshot
assert "firmware_update_aldriver_process_presence" in aldriver_snapshot
assert "FIRMWARE_UPDATE_SERVICE_ALDRIVER" in aldriver_snapshot
assert "CONFIG_FIRMWARE_INCLUDE_ALDRIVER" in cflags and "APP_ALDRIVER" in cflags
aldriver_starter = block(rc_source, "firmware_update_start_aldriver(void)")
assert "#if defined(APP_ALDRIVER)" in aldriver_starter
assert "start_status = start_aldriver();" in aldriver_starter
assert 'system("/usr/bin/aliyundrive-webdav.sh start")' not in aldriver_starter
assert "if (start_status != 0)" in aldriver_starter
assert "if (errno <= 0)" in aldriver_starter
assert "firmware_update_aldriver_process_presence" in aldriver_starter
assert "#else" in aldriver_starter and "#endif" in aldriver_starter
aldriver_restore = block(rc_source, "firmware_update_restore_aldriver_service(")
assert "firmware_update_service_should_restore" in aldriver_restore
assert "firmware_update_service_restore_action" in aldriver_restore
assert "firmware_update_start_aldriver()" in aldriver_restore
assert "status)" in aldriver_source and "return 3" in aldriver_source and "return 4" in aldriver_source
assert "FIRMWARE_UPDATE_SERVICE_ALDRIVER" in service_snapshot_policy
aldriver_order = block(service_snapshot_policy, "firmware_update_service_restore_order(")
assert aldriver_order.index("FIRMWARE_UPDATE_SERVICE_ZEROTIER") < aldriver_order.index("FIRMWARE_UPDATE_SERVICE_ALDRIVER")
assert aldriver_order.index("FIRMWARE_UPDATE_SERVICE_ALDRIVER") < aldriver_order.index("FIRMWARE_UPDATE_SERVICE_DDNSTO")
assert "test_aldriver_restore_requires_original_activity_and_confirmed_absence" in service_snapshot_test
assert frp_presence.index("case 3:") < frp_presence.index("return PROCESS_PRESENCE_ABSENT")
assert "return PROCESS_PRESENCE_RUNNING" in frp_presence
assert "return PROCESS_PRESENCE_ABSENT" in frp_presence
assert "return PROCESS_PRESENCE_UNKNOWN" in frp_presence
frp_snapshot = block(rc_source, "firmware_update_snapshot_frp_service(")
assert "APP_FRP" in frp_snapshot and "firmware_update_frp_process_presence" in frp_snapshot
assert "FIRMWARE_UPDATE_SERVICE_FRP" in frp_snapshot
frp_starter = block(rc_source, "firmware_update_start_frp(void)")
assert "#if defined(APP_FRP)" in frp_starter
assert "start_frp()" in frp_starter
assert 'system("/usr/bin/frp.sh start")' not in frp_starter
assert "if (start_status != 0)" in frp_starter
assert "firmware_update_frp_process_presence" in frp_starter
frp_disabled_branch = frp_starter.split("#else", 1)[1].split("#endif", 1)[0]
frp_disabled_code = re.sub(r"/\*.*?\*/|//[^\n]*", "", frp_disabled_branch, flags=re.S)
assert "return 0;" in frp_disabled_code and not re.search(r"\bstart_frp\s*\(", frp_disabled_code)
frp_restore = block(rc_source, "firmware_update_restore_frp_service(")
assert "firmware_update_service_should_restore" in frp_restore
assert "firmware_update_service_restore_action" in frp_restore
assert "PROCESS_PRESENCE_UNKNOWN" not in frp_restore or "RESTORE_UNKNOWN" in frp_restore
assert "firmware_update_start_frp()" in frp_restore
assert 'case "status"' in frp_source or 'status)' in frp_source
assert "return 3" in frp_source and "return 4" in frp_source
assert "FIRMWARE_UPDATE_SERVICE_FRP" in service_snapshot_policy
iappd_presence = block(rc_source, "firmware_update_iappd_process_presence(")
assert 'system("/usr/bin/iappd.sh test")' in iappd_presence
assert "WIFEXITED(wait_status)" in iappd_presence and "WEXITSTATUS(wait_status)" in iappd_presence
assert "case 1:" in iappd_presence and "return PROCESS_PRESENCE_ABSENT" in iappd_presence
assert "return PROCESS_PRESENCE_UNKNOWN" in iappd_presence
iappd_snapshot = block(rc_source, "firmware_update_snapshot_iappd_service(")
assert "firmware_update_iappd_process_presence" in iappd_snapshot
assert "FIRMWARE_UPDATE_SERVICE_IAPPD" in iappd_snapshot
iappd_starter = block(rc_source, "firmware_update_start_iappd(void)")
assert 'system("/usr/bin/iappd.sh start")' in iappd_starter
assert "firmware_update_iappd_process_presence" in iappd_starter
iappd_restore = block(rc_source, "firmware_update_restore_iappd_service(")
assert "firmware_update_service_restore_action" in iappd_restore
assert "firmware_update_start_iappd()" in iappd_restore
iappd_test_action = block(iappd_source, "test_running()")
assert "process_state" in iappd_test_action
assert 'test) test_running; exit $? ;;' in iappd_source
iappd_stop_group = block(services_source, "stop_services_internal(int stopall, int stop_usb_printer)")
iappd_stop_compact = "".join(iappd_stop_group.split())
iappd_stop_script = block(services_source, "stop_ralink_iappd_script(void)")
iappd_stop_script_compact = "".join(iappd_stop_script.split())
assert "RECORD_SERVICE_STOP(&stop_status,&stop_errno,\"RalinkIAPP\",stop_ralink_iappd_script());" in iappd_stop_compact
assert iappd_stop_group.index("stop_mentohust()") < iappd_stop_group.index("stop_ralink_iappd_script()")
assert iappd_stop_group.index("stop_ralink_iappd_script()") < iappd_stop_group.index("stop_vlmcsd()")
assert "intwait_status,wait_errno,status;" in iappd_stop_script_compact
assert "errno=0;" in iappd_stop_script_compact
assert 'wait_status=system("/usr/bin/iappd.shstop");' in iappd_stop_script_compact
assert "wait_errno=errno;" in iappd_stop_script_compact
assert "status=rc_service_system_command_status(wait_status,wait_errno);" in iappd_stop_script_compact
assert "if(status!=0)errno=status;" in iappd_stop_script_compact
assert "returnstatus;" in iappd_stop_script_compact
assert iappd_stop_script_compact.index("errno=0;") < iappd_stop_script_compact.index("wait_status=system(") < iappd_stop_script_compact.index("wait_errno=errno;") < iappd_stop_script_compact.index("rc_service_system_command_status(") < iappd_stop_script_compact.index("returnstatus;")
iappd_order = block(service_snapshot_policy, "firmware_update_service_restore_order(")
assert iappd_order.index("FIRMWARE_UPDATE_SERVICE_VLMCSD") < iappd_order.index("FIRMWARE_UPDATE_SERVICE_IAPPD")
assert iappd_order.index("FIRMWARE_UPDATE_SERVICE_IAPPD") < iappd_order.index("FIRMWARE_UPDATE_SERVICE_MENTOHUST")
assert "test_iappd_restore_requires_original_activity_and_confirmed_absence" in service_snapshot_test
wireguard_presence = block(rc_source, "firmware_update_wireguard_process_presence(")
assert 'system("/usr/bin/wireguard.sh status")' in wireguard_presence
assert "WIFEXITED(wait_status)" in wireguard_presence and "WEXITSTATUS(wait_status)" in wireguard_presence
assert "case 3:" in wireguard_presence and "return PROCESS_PRESENCE_ABSENT" in wireguard_presence
assert "return PROCESS_PRESENCE_UNKNOWN" in wireguard_presence
wireguard_snapshot = block(rc_source, "firmware_update_snapshot_wireguard_service(")
assert "APP_WIREGUARD" in wireguard_snapshot
assert "firmware_update_wireguard_process_presence" in wireguard_snapshot
assert "FIRMWARE_UPDATE_SERVICE_WIREGUARD" in wireguard_snapshot
wireguard_starter = block(rc_source, "firmware_update_start_wireguard(void)")
assert "start_wireguard()" in wireguard_starter
assert "firmware_update_wireguard_process_presence" in wireguard_starter
wireguard_restore = block(rc_source, "firmware_update_restore_wireguard_service(")
assert "firmware_update_service_restore_action" in wireguard_restore
assert "firmware_update_start_wireguard()" in wireguard_restore
assert "status_wg()" in wireguard_source and "status)" in wireguard_source
assert "return 3" in wireguard_source and "return 4" in wireguard_source
assert "assert_status 3 \"$status\"" in wireguard_test_source
assert "assert_status 4 \"$status\"" in wireguard_test_source
assert "test_wireguard_restore_requires_original_activity_and_confirmed_absence" in service_snapshot_test
wireguard_order = block(service_snapshot_policy, "firmware_update_service_restore_order(")
assert wireguard_order.index("FIRMWARE_UPDATE_SERVICE_ZEROTIER") < wireguard_order.index("FIRMWARE_UPDATE_SERVICE_WIREGUARD")
assert wireguard_order.index("FIRMWARE_UPDATE_SERVICE_WIREGUARD") < wireguard_order.index("FIRMWARE_UPDATE_SERVICE_ALDRIVER")
assert "APP_WIREGUARD" in cflags
frp_order = block(service_snapshot_policy, "firmware_update_service_restore_order(")
assert frp_order.index("FIRMWARE_UPDATE_SERVICE_FRP") < frp_order.index("FIRMWARE_UPDATE_SERVICE_TTYD")
assert "test_frp_restore_requires_original_activity_and_confirmed_absence" in service_snapshot_test
usb_source = (RC_DIR / "services_usb.c").read_text()
usb_presence = block(usb_source, "usb_printer_daemon_presence_status(")
assert "usb_printer_daemon_scan(" in usb_presence
assert "PROCESS_PRESENCE_RUNNING" in usb_presence
assert "PROCESS_PRESENCE_ABSENT" in usb_presence
assert "scan_error" in usb_presence
usb_group_presence = block(usb_source, "usb_printer_daemon_group_presence_status(")
assert "\nint\nusb_printer_daemon_group_presence_status(int *presence_out)" in usb_source
assert "static int\nusb_printer_daemon_group_presence_status(" not in usb_source
assert "int usb_printer_daemon_group_presence_status(int *presence_out);" in rc_header
assert "usb_printer_lifecycle_lock_acquire()" in usb_group_presence
assert "usb_printer_daemon_presence_status(" in usb_group_presence
assert "usb_printer_lifecycle_finish(" in usb_group_presence
assert usb_group_presence.index("usb_printer_lifecycle_lock_acquire()") < usb_group_presence.index("usb_printer_daemon_presence_status(") < usb_group_presence.index("usb_printer_lifecycle_finish(")
assert "usb_printer_daemon_group_presence_status" in rc_header
usb_printer_snapshot = block(rc_source, "firmware_update_snapshot_usb_printer_service(")
usb_printer_restore = block(rc_source, "firmware_update_restore_usb_printer_service(")
for printer_state_check in (usb_printer_snapshot, usb_printer_restore):
    assert "usb_printer_daemon_group_presence_status(" in printer_state_check
    assert "usb_printer_daemon_presence_status(" not in printer_state_check
    assert "process_inventory_scan(" not in printer_state_check
    assert "PROCESS_PRESENCE_UNKNOWN" in printer_state_check

iptv_snapshot = block(rc_source, "firmware_update_snapshot_iptv_service(")
iptv_group_snapshot = block(
    net_source, "iptv_proxy_daemon_group_snapshot_status("
)
assert all('"' + name + '"' in iptv_group_snapshot for name in (
    "igmpproxy", "udpxy", "msd_lite", "xupnpd"
))
assert "iptv_proxy_daemon_group_snapshot_status(" in iptv_snapshot
assert "process_inventory_scan(" not in iptv_snapshot
assert "net_iptv_proxy_lifecycle_lock_acquire(" in iptv_group_snapshot
assert "process_inventory_scan(process_names[i], &process)" in iptv_group_snapshot
assert "net_iptv_proxy_lifecycle_lock_finish(" in iptv_group_snapshot
assert "firmware_update_service_group_snapshot_presence" in iptv_snapshot
dns_forwarder_restore_case = background_restore.split(
    "case FIRMWARE_UPDATE_SERVICE_DNS_FORWARDER:", 1
)[1].split("case FIRMWARE_UPDATE_SERVICE_IPERF3:", 1)[0]
assert re.search(
    r"#if\s+defined\s*\(\s*APP_DNSFORWARDER\s*\)\s*"
    r"start_service\s*=\s*start_dnsforwarder;\s*#endif",
    dns_forwarder_restore_case,
), "DNS Forwarder rollback callback must be guarded when APP_DNSFORWARDER is disabled"
assert all(name in background_restore for name in (
    "start_crond", "start_infosvr", "start_rstats",
    "firmware_update_start_detect_internet", "start_lltd",
    "firmware_update_start_networkmap", "start_scutclient",
    "start_mentohust", "start_vlmcsd", "start_iperf3",
    "start_dnsforwarder", "firmware_update_start_adguardhome", "start_smartdns",
    "firmware_update_start_adbyby", "start_ttyd", "start_zerotier",
    "start_8021x_rt", "start_8021x_wl", "start_auth_kabinet_if_configured",
    "firmware_update_start_pppoe_relay", "start_upnp",
    "firmware_update_restore_eapol_service",
    "firmware_update_restore_usb_printer_service",
    "firmware_update_restore_iptv_service",
    "firmware_update_restore_frp_service",
    "firmware_update_restore_ddnsto_service",
    "firmware_update_restore_aldriver_service",
    "firmware_update_restore_iappd_service",
    "firmware_update_restore_wireguard_service"
))
adguard_starter = block(rc_source, "firmware_update_start_adguardhome(void)")
assert "#if defined(APP_ADGUARDHOME)" in adguard_starter
assert "return start_adguardhome();" in adguard_starter
assert '"/usr/bin/adguardhome.sh", "start"' not in adguard_starter
adguard_service_start = block(services_source, "start_adguardhome(void)")
adguard_service_compact = "".join(adguard_service_start.split())
assert 'service_enabled_mode_status("AdGuardHome","adg_enable",&adg_mode)' in adguard_service_compact
assert 'services_protected_listener_start_status("AdGuardHome")' in adguard_service_compact
assert adguard_service_compact.index("if(config_status!=0)") < adguard_service_compact.index("if(adg_mode!=1)")
assert adguard_service_compact.index("if(adg_mode!=1)") < adguard_service_compact.index(
    'services_protected_listener_start_status("AdGuardHome")'
)
assert 'returnadguardhome_run_action("start");' in adguard_service_compact
assert 'eval("/usr/bin/adguardhome.sh","start")' not in adguard_service_compact
adguard_restore_helper = block(
    services_source, "adguardhome_run_action(const char *action)"
)
adguard_restore_helper_compact = "".join(adguard_restore_helper.split())
adguard_clear = adguard_restore_helper.index("errno = 0;")
adguard_launch = adguard_restore_helper.index(
    'launch_status = eval("/usr/bin/adguardhome.sh", action);',
    adguard_clear,
)
adguard_capture = adguard_restore_helper.index(
    "launch_errno = errno;", adguard_launch
)
adguard_success = adguard_restore_helper.index(
    "if (launch_status == 0)", adguard_capture
)
adguard_normalize = adguard_restore_helper.index(
    "failure_errno = rc_service_eval_failure_errno(", adguard_success
)
adguard_log = adguard_restore_helper.index("logmessage(LOGNAME,", adguard_normalize)
adguard_errno = adguard_restore_helper.index(
    "errno = failure_errno;", adguard_log
)
adguard_failure_return = adguard_restore_helper.index(
    "return failure_errno;", adguard_errno
)
assert (
    adguard_clear < adguard_launch < adguard_capture < adguard_success
    < adguard_normalize < adguard_log < adguard_errno < adguard_failure_return
)
assert "returnlaunch_status;" not in adguard_restore_helper_compact
detect_internet_starter = block(rc_source, "firmware_update_start_detect_internet(void)")
networkmap_starter = block(rc_source, "firmware_update_start_networkmap(void)")
assert "notify_run_detect_internet(0)" in detect_internet_starter
assert "start_networkmap(0)" in networkmap_starter
assert '"zerotier-one"' in background_snapshot
assert "FIRMWARE_UPDATE_SERVICE_ZEROTIER" in service_snapshot_policy
assert "start_zerotier" in background_restore
assert "FIRMWARE_UPDATE_SERVICE_TTYD" in service_snapshot_policy
assert "test_optional_apps_restore_in_reverse_teardown_order" in service_snapshot_test
assert "firmware_update_service_restore_order(" in background_restore
assert flash.count("firmware_update_restore_background_services(&background_services)") >= 9
assert flash.index("firmware_update_snapshot_background_services(&background_services)") < flash.index(
    "stop_vpn_client_under_lifecycle_lock()"
)
assert "return operation_errno > 0 ? operation_errno : EIO;" in stop_policy
stop_calls = (
    "vpn_client_stop_status = stop_vpn_client_under_lifecycle_lock();",
    "vpn_server_stop_status = stop_vpn_server_under_lifecycle_lock();",
    "release_status = vpn_server_lifecycle_lock_release(lock_fd);",
    "upnp_stop_status = stop_upnp();",
    "usb_stop_status = stop_usb_printer_spoolers_with_rollback();",
    "service_stop_status = stop_services_without_usb_printer(0);",
    "vlmcsd_dns_stop_refresh_status = restart_dhcpd();",
    "pppoe_stop_status = set_passthrough_pppoe(0);",
)
search_from = 0
for call in stop_calls:
    call_pos = flash.index(call, search_from)
    reset_pos = flash.rfind("errno = 0;", 0, call_pos)
    capture_pos = flash.index(
        "saved_errno = firmware_update_stop_first_errno(", call_pos
    )
    assert reset_pos >= 0 and reset_pos < call_pos < capture_pos, (
        "each firmware stop must clear errno and capture its result"
    )
    search_from = capture_pos + len(
        "saved_errno = firmware_update_stop_first_errno("
    )
assert flash.count("saved_errno = firmware_update_stop_first_errno(") == len(stop_calls)
vpn_stop_failure = block(flash, "if (stop_status != 0)")
assert "saved_errno ? saved_errno : EIO" in vpn_stop_failure
assert (
    "rc_service_lifecycle_restore_errno(saved_errno > 0 ? saved_errno : EIO);"
    in vpn_stop_failure
)
assert "firmware_update_restore_background_services(&background_services);" in vpn_stop_failure
assert "first errno=%d" in vpn_stop_failure
assert "rc_service_lifecycle_restore_errno(int saved_errno)" in service_status_header
assert "errno = saved_errno > 0 ? saved_errno : EIO;" in service_status_header
release_failure = block(flash, "if (release_status != 0)")
assert "release_errno = errno;" in flash
assert "release_errno = EIO;" in release_failure
assert "stop_auth_eapol();" not in flash
assert "stop_auth_kabinet();" not in flash
assert "stop_8021x_all();" not in flash
pppoe_stop_failure = block(flash, "if (pppoe_stop_status != 0)")
assert "PPPoE relay daemon did not stop" in pppoe_stop_failure
assert "saved_errno ? saved_errno : EIO" in pppoe_stop_failure
assert "rc_service_lifecycle_restore_errno(saved_errno > 0 ? saved_errno : EIO);" in pppoe_stop_failure
assert "firmware_update_restore_background_services(&background_services);" in pppoe_stop_failure
assert "first errno=%d" in pppoe_stop_failure
assert "return -1;" in pppoe_stop_failure
assert "firmware_update_stop_first_errno(0, EACCES, 0) == 0" in stop_policy_test
assert "firmware_update_stop_first_errno(1, 0, 0) == EIO" in stop_policy_test
assert "first_errno == EBUSY" in stop_policy_test
write_call = 'flash_status = eval("/tmp/mtd_write", "-r", "write", FW_IMG_NAME, FW_MTD_NAME);'
assert write_call in flash
assert "int upnp_stop_status, service_stop_status;" in flash
upnp_stop_call = "upnp_stop_status = stop_upnp();"
services_stop_call = "service_stop_status = stop_services_without_usb_printer(0);"
assert flash.count(upnp_stop_call) == 1
assert flash.count(services_stop_call) == 1
assert flash.index(upnp_stop_call) < flash.index(services_stop_call)
upnp_failure = block(flash, "if (upnp_stop_status != 0)")
assert "MiniUPnPd did not stop" in upnp_failure
assert "first errno=%d" in upnp_failure
stop_failure = block(flash, "if (upnp_stop_status != 0 || service_stop_status != 0 ||")
assert "rc_service_lifecycle_restore_errno(saved_errno > 0 ? saved_errno : EIO);" in stop_failure
assert "firmware_update_restore_background_services(&background_services);" in stop_failure
assert "first errno=%d" in stop_failure
assert "return -1;" in stop_failure
assert flash.index("if (upnp_stop_status != 0 || service_stop_status != 0 ||") < flash.index("storage_time_status = storage_save_time(60)")
flash_compact = "".join(flash.split())
assert "vlmcsd_dns_stop_refresh_status != 0" in flash
assert flash_compact.index("service_stop_status=stop_services_without_usb_printer(0);") < flash_compact.index(
    "vlmcsd_dns_stop_refresh_status=restart_dhcpd();"
) < flash_compact.index("vlmcsd_dns_stop_refresh_status!=0")

assert flash.index("if (upnp_stop_status != 0 || service_stop_status != 0 ||") < flash.index(write_call)
assert '#include "service_wait_policy.h"' in rc_source
assert "sleep(1);" not in flash, "pre-flash wait must not be shortened by EINTR"
pre_flash_wait = "service_wait_seconds(1)"
assert pre_flash_wait in flash
assert flash.index("sync();") < flash.index(pre_flash_wait) < flash.index(write_call)
restore_misc = block(rc_source, "firmware_update_restore_misc_services(int restore_detect_wan)")
assert "watchdog_status = start_watchdog();" in restore_misc
assert "if (restore_detect_wan)" in restore_misc
assert "start_detect_wan_if_absent();" in restore_misc
assert 'process_inventory_scan("detect_wan", &snapshot)' in flash
assert "button_status = start_gpio_btn();" in restore_misc
assert "errno = saved_errno;" in restore_misc

wait_failure = block(flash, "if (service_wait_seconds(1) != 0)")
assert "int wait_errno = errno ? errno : EIO;" in wait_failure
assert "firmware_update_restore_misc_services(restore_detect_wan);" in wait_failure
assert "errno = wait_errno;" in wait_failure
assert "return -1;" in wait_failure
write_failure = block(flash, "if (flash_status != 0)")
assert "int flash_errno = errno ? errno : EIO;" in write_failure
assert "firmware write command failed (status=%d, errno=%d)" in write_failure
assert "firmware_update_restore_misc_services(restore_detect_wan);" in write_failure
assert "errno = flash_errno;" in write_failure
assert "return -1;" in write_failure
assert flash.rstrip().endswith("return 0;"), "only successful mtd_write may report success"

handler = block(rc_source, "handle_notifications(void)")
handler_compact = " ".join(handler.split())
firmware_event = block(handler, 'else if (!strcmp(entry->d_name, "flash_firmware"))')
assert "stop_handle = 1;" in firmware_event
assert "action_result = rc_notify_merge_action_result(" in firmware_event
assert "action_result, flash_firmware());" in firmware_event
assert "if (action_result < 0)" in handler
assert "rc_notify_queue_marker_is_safe_at_ex(" in handler
assert "marker_error == ENOENT || marker_unsafe" in handler
assert "rc_notify_queue_unlinkat_retry( incomplete_dir_fd, entry->d_name, 0)" in handler_compact
assert "unlinkat(incomplete_dir_fd, entry->d_name, 0);" not in handler
assert handler_compact.index("if (action_result < 0)") < handler_compact.index(
    "rc_notify_queue_unlinkat_retry( incomplete_dir_fd, entry->d_name, 0)"
)

assert "(current_result < 0 || operation_status != 0) ? -1 : 0;" in policy
assert "rc_notify_merge_action_result(0, EBUSY) == -1" in policy_test
assert "rc_notify_merge_action_result(0, EIO) == -1" in policy_test

for relative in (
    ".github/workflows/process-lifecycle-regression.yml",
    ".github/workflows/xy-c1-firmware-validation.yml",
):
    workflow = (ROOT / relative).read_text()
    assert "scripts/check_firmware_update_notification.py" in workflow
    assert "Compile and run RC notification result policy regression" in workflow
    assert "python3 scripts/check_firmware_update_notification.py" in workflow
    assert "trunk/user/rc/src/firmware_update_stop_policy.h" in workflow
    assert "trunk/user/rc/src/tests/firmware_update_stop_policy.c" in workflow
    assert "Compile and run firmware-update first-stop errno policy regression" in workflow


# watchdog owns the one-shot ntpd client; stop the supervisor before its child.
ntp_refresh = block(watchdog_source, "refresh_ntp(void)")
assert 'eval("/usr/sbin/ntpd", "-qt"' in ntp_refresh
assert "service_lifecycle_dependent_stop_allowed(int prerequisite_stop_status)" in service_lifecycle_policy
assert "return prerequisite_stop_status == SERVICE_LIFECYCLE_STOPPED;" in service_lifecycle_policy
assert "test_dependent_stop_requires_confirmed_supervisor_exit" in service_lifecycle_test
assert "test_dependent_stop_requires_confirmed_supervisor_exit();" in service_lifecycle_test
misc_stop = block(services_source, "stop_misc(void)")
misc_stop_compact = "".join(misc_stop.split())
assert 'char*supervisor_svcs[]={"gpio_btn","watchdog",NULL};' in misc_stop_compact
assert 'char*dependent_svcs[]={"ntpd","detect_wan",NULL};' in misc_stop_compact
supervisor_call = "supervision_stop_status=kill_services(supervisor_svcs,4,1);"
dependent_gate = "if(service_lifecycle_dependent_stop_allowed(supervision_stop_status)){"
assert supervisor_call in misc_stop_compact
assert misc_stop_compact.index(supervisor_call) < misc_stop_compact.index(dependent_gate)
allow_start = misc_stop_compact.index(dependent_gate)
deferred_start = misc_stop_compact.index("}else{", allow_start)
skipdb_start = misc_stop_compact.index("#ifdefined(APP_SKIPDBV2)", deferred_start)
allow_branch = misc_stop_compact[allow_start:deferred_start]
deferred_branch = misc_stop_compact[deferred_start:skipdb_start]
assert "kill_services(dependent_svcs,4,1)" in allow_branch
assert "kill_services(detect_wan_svcs,4,1)" in deferred_branch
assert "kill_services(dependent_svcs,4,1)" not in deferred_branch
assert misc_stop_compact.index("record_service_stop_status(&stop_status,&stop_errno,") < allow_start

print("Firmware-update abort/write status reaches PID 1 notification incomplete-marker handling: PASS")
