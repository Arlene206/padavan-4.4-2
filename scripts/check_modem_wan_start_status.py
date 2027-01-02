#!/usr/bin/env python3
"""Verify WAN/RC startup and firewall refresh failures reach action results."""

from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
RC = ROOT / "trunk/user/rc/src"
USB_SOURCE = (RC / "usb_modem.c").read_text()
HOTPLUG_SOURCE = (RC / "hotplug_usb.c").read_text()
MODEM_NODE_POLICY_SOURCE = (RC / "modem_node_identity_policy.h").read_text()
MODEM_NODE_FILE_SOURCE = (RC / "modem_node_file.h").read_text()
MODEM_NODE_TEST_SOURCE = (RC / "tests/modem_node_file.c").read_text()
WAN_SOURCE = (RC / "net_wan.c").read_text()
AUTH_SOURCE = (RC / "auth.c").read_text()
KABINET_START_CONFIG_POLICY_SOURCE = (RC / "auth_kabinet_start_config_policy.h").read_text()
NET_WIFI_SOURCE = (RC / "net_wifi.c").read_text()
WIRELESS_TEST = (RC / "tests/wireless_radio_policy.c").read_text()
WIRELESS_POLICY_SOURCE = (RC / "wireless_radio_policy.h").read_text()
DETECT_LINK_SOURCE = (RC / "detect_link.c").read_text()
MODEM_RECONNECT_POLICY_SOURCE = (RC / "detect_link_modem_reconnect_policy.h").read_text()
MODEM_RECONNECT_POLICY_TEST = (RC / "tests/detect_link_modem_reconnect_policy.c").read_text()
PPP_SOURCE = (RC / "net_ppp.c").read_text()
NET_SOURCE = (RC / "net.c").read_text()
NET_LAN_SOURCE = (RC / "net_lan.c").read_text()
NET_LAN6_SOURCE = (RC / "net_lan6.c").read_text()
NET_WAN6_SOURCE = (RC / "net_wan6.c").read_text()
NET_WAN6_IDENTITY_POLICY_SOURCE = (RC / "wan6_identity_policy.h").read_text()
NET_WAN6_NATIVE_ROUTE_POLICY_SOURCE = (RC / "wan6_native_route_policy.h").read_text()
NET_WAN6_IDENTITY_POLICY_TEST = (RC / "tests/wan6_identity_policy.c").read_text()
LAN_ADDR6_RELOAD_POLICY_SOURCE = (RC / "lan_addr6_reload_policy.h").read_text()
LAN_ADDR6_RELOAD_POLICY_TEST = (RC / "tests/lan_addr6_reload_policy.c").read_text()
FIREWALL_SOURCE = (RC / "firewall_ex.c").read_text()
FIREWALL_HOOK_SOURCE = (RC / "firewall_hook_file.h").read_text()
FIREWALL_COMMAND_STATUS_SOURCE = (RC / "firewall_command_status.h").read_text()
FIREWALL_HOOK_TEST = (RC / "tests/firewall_hook_file.c").read_text()
FIREWALL_COMMAND_STATUS_TEST = (RC / "tests/firewall_command_status.c").read_text()
SERVICES_SOURCE = (RC / "services.c").read_text()
HTTPD_POLICY_SOURCE = (RC / "httpd_daemon_policy.h").read_text()
HTTPD_POLICY_TEST_SOURCE = (RC / "tests/httpd_daemon_policy.c").read_text()
STORAGE_SOURCE = (RC / "services_stor.c").read_text()
FTP_POLICY_SOURCE = (RC / "ftp_daemon_policy.h").read_text()
FTP_POLICY_TEST_SOURCE = (RC / "tests/ftp_daemon_policy.c").read_text()
NET6_SOURCE = (RC / "net6.c").read_text()
IPV6_GLOBAL_CONF_POLICY_SOURCE = (RC / "ipv6_global_conf_policy.h").read_text()
IPV6_GLOBAL_CONF_POLICY_TEST = (RC / "tests/ipv6_global_conf_policy.c").read_text()
VPN_SERVER_SOURCE = (RC / "vpn_server.c").read_text()
VPN_CLIENT_SOURCE = (RC / "vpn_client.c").read_text()
SERVICES_EX_SOURCE = (RC / "services_ex.c").read_text()
UPNP_POLICY_SOURCE = (RC / "upnp_restart_policy.h").read_text()
UPNP_TEST_SOURCE = (RC / "tests/upnp_restart_policy.c").read_text()
MINIUPNPD_FIREWALL_POLICY_SOURCE = (RC / "miniupnpd_firewall_restart_policy.h").read_text()
SERVICES_USB_SOURCE = (RC / "services_usb.c").read_text()
RC_SOURCE = (RC / "rc.c").read_text()
HEADER = (RC / "rc.h").read_text()
MODULE_POLICY_SOURCE = (RC / "wireless_module_load_policy.h").read_text()
MODULE_POLICY_TEST = (RC / "tests/wireless_module_load_policy.c").read_text()
COMMON_EX_SOURCE = (RC / "common_ex.c").read_text()
HWNAT_POLICY_SOURCE = (RC / "hwnat_config_policy.h").read_text()
HWNAT_POLICY_TEST = (RC / "tests/hwnat_config_policy.c").read_text()
SFE_POLICY_SOURCE = (RC / "sfe_config_policy.h").read_text()
SFE_POLICY_TEST = (RC / "tests/sfe_config_policy.c").read_text()
NAT_OFFLOAD_POLICY_SOURCE = (RC / "nat_offload_settings_policy.h").read_text()
NAT_OFFLOAD_POLICY_TEST = (RC / "tests/nat_offload_settings_policy.c").read_text()
ROUTE_FLUSH_POLICY_SOURCE = (RC / "wan_route_flush_policy.h").read_text()
ROUTE_FLUSH_POLICY_TEST = (RC / "tests/wan_route_flush_policy.c").read_text()
POLICY_SOURCE = (RC / "modem_wan_start_policy.h").read_text()
WAN_TEST = (RC / "tests/modem_wan_start_policy.c").read_text()
VIPTV_POLICY = (RC / "wan_viptv_static_policy.h").read_text()
VIPTV_TEST = (RC / "tests/wan_viptv_static_policy.c").read_text()
SERVICE_START_STATUS_SOURCE = (RC / "service_start_status.h").read_text()
SERVICE_START_STATUS_TEST = (RC / "tests/service_start_status.c").read_text()
PPP_VALUE_POLICY_SOURCE = (RC / "ppp_option_value_policy.h").read_text()
PPP_VALUE_POLICY_TEST = (RC / "tests/ppp_option_value_policy.c").read_text()
WAN_NVRAM_POLICY_SOURCE = (RC / "wan_nvram_status_policy.h").read_text()
WAN_STARTUP_SNAPSHOT_POLICY_SOURCE = (RC / "wan_ipv4_startup_snapshot_policy.h").read_text()
WAN_STARTUP_SNAPSHOT_POLICY_TEST = (RC / "tests/wan_ipv4_startup_snapshot_policy.c").read_text()
WAN_NVRAM_POLICY_TEST = (RC / "tests/wan_nvram_status_policy.c").read_text()
ROUTE_STATUS_POLICY_SOURCE = (RC / "route_status_policy.h").read_text()
ROUTE_STATUS_TEST = (RC / "tests/route_status_policy.c").read_text()
USB_MODEM_WAN_POLICY_SOURCE = (ROOT / "trunk/user/shared/src/usb_modem_wan_policy.h").read_text()
USB_MODEM_WAN_POLICY_TEST = (RC / "tests/usb_modem_wan_policy.c").read_text()



def code_characters(source: str, start: int):
    """Yield C code characters, excluding comments and string/char literals."""
    position = start
    while position < len(source):
        if source.startswith("//", position):
            newline = source.find(chr(10), position + 2)
            position = len(source) if newline < 0 else newline + 1
            continue
        if source.startswith("/*", position):
            close = source.find("*/", position + 2)
            position = len(source) if close < 0 else close + 2
            continue
        character = source[position]
        if character in ('"', "'"):
            quote = character
            position += 1
            while position < len(source):
                if ord(source[position]) == 92:
                    position += 2
                elif source[position] == quote:
                    position += 1
                    break
                else:
                    position += 1
            continue
        yield position, character
        position += 1


def body(source: str, signature: str) -> str:
    # Ignore earlier call sites/prototypes and braces inside C comments/literals.
    start = source.find(signature)
    opening = -1
    while start >= 0:
        for position, character in code_characters(source, start + len(signature)):
            if character == ";":
                break
            if character == "{":
                opening = position
                break
        if opening >= 0:
            break
        start = source.find(signature, start + 1)
    if opening < 0:
        raise AssertionError(f"missing function body: {signature}")

    depth = 0
    for position, character in code_characters(source, opening):
        if character == "{":
            depth += 1
        elif character == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:position]
    raise AssertionError(f"unterminated function: {signature}")


qmi_stop = body(USB_SOURCE, "qmi_control_network_stop_locked(char *device_path)")
assert "static int qmi_control_network_stop_locked(char *);" in USB_SOURCE
assert "qmi_control_network_start(char *device_path)" in USB_SOURCE
assert "qmi_control_network_rollback_start(char *device_path)" in USB_SOURCE
assert "qmi_control_network_stop_locked(const char *device_path)" not in USB_SOURCE
assert '"/bin/uqmi", "-d", device_path' in qmi_stop
assert "char *stop_argv[]" in qmi_stop and "char *release_argv[]" in qmi_stop

# Keep the scanner honest about braces inside strings, character literals,
# line comments and block comments, with a declaration before the definition.
_parser_probe = r'''
int parser_probe(void);
int parser_probe(void) {
    const char *brace = "}";
    char open = '{';
    /* ignored: } { */
    // ignored: } {
    if (open == '{') { return brace[0] == '}' ? 1 : 0; }
    return 0;
}
'''
if "if (open == '{')" not in body(_parser_probe, "parser_probe(void)"):
    raise AssertionError("C-aware body parser regression")


def compact(source: str) -> str:
    return re.sub(r"\s+", " ", source).strip()


def compact_tokens(source: str) -> str:
    """Remove formatting whitespace when comparing C token sequences."""
    return "".join(source.split())


ras_credential_writer = compact(body(USB_SOURCE, "write_pppd_ras_credential("))
ras_conf_writer = compact(body(USB_SOURCE, "write_pppd_ras_conf("))
mtu_reader = compact(body(USB_SOURCE, "get_modem_mtu_status(int *mtu)"))
mtu_reader_compact = "".join(mtu_reader.split())
assert 'nvram_get_checked("modem_mtu",&stored_value)' in mtu_reader_compact
assert "modem_wan_mtu_read_status(api_result,saved_errno,stored_value,mtu)" in mtu_reader_compact
assert 'nvram_safe_get_int("modem_mtu"' not in USB_SOURCE
assert "test_modem_mtu_read_preserves_defaults_and_backend_errors();" in WAN_TEST
ras_launch = compact(body(USB_SOURCE, "launch_wan_modem_ras(int unit)"))
ras_peer_path = compact(body(POLICY_SOURCE, "modem_wan_ras_peer_paths_format("))

assert '#include "ppp_option_value_policy.h"' in USB_SOURCE
assert "ppp_option_value_escape(value, encoded, encoded_size)" in ras_credential_writer
assert "fprintf(fp, \"%s '%s'\\n\", option, encoded)" in ras_credential_writer
assert 'write_pppd_ras_credential(fp, "user", user, tmp, sizeof(tmp))' in ras_conf_writer
assert 'write_pppd_ras_credential(fp, "password", pass, tmp, sizeof(tmp))' in ras_conf_writer
assert "safe_pppd_line(user" not in ras_conf_writer
assert "safe_pppd_line(pass" not in ras_conf_writer
assert "goto invalid_credential;" in ras_conf_writer
assert '#include "wan_nvram_status_policy.h"' in USB_SOURCE
assert "rc_wan_nvram_read_int_status" in WAN_NVRAM_POLICY_SOURCE
assert "test_checked_integer_read_propagates_backend_errors" in WAN_NVRAM_POLICY_TEST
assert "test_transactional_snapshot_copies_modem_ras_credentials_before_cache_overwrite" in WAN_NVRAM_POLICY_TEST
ras_conf_compact = "".join(ras_conf_writer.split())
assert '#include <nvram_linux.h>' in USB_SOURCE
for key, destination in (
    ("modem_type", "modem_type_value"),
    ("modem_user", "user"),
    ("modem_pass", "pass"),
    ("modem_isp", "isp"),
):
    assert f'fields[' in ras_conf_writer and f'"{key}"' in ras_conf_writer
    assert f'fields[' in ras_conf_writer and f'destination = {destination};' in ras_conf_writer
assert "rc_wan_nvram_copy_snapshot(" in ras_conf_writer
for key, destination in (
    ("modem_mtu", "modem_mtu_value"),
    ("modem_dnsa", "modem_dnsa_value"),
    ("modem_dbg", "modem_dbg_value"),
):
    assert f'"{key}"' in ras_conf_writer
    assert f"destination={destination};" in "".join(ras_conf_writer.split())
assert "fields,7,usb_modem_nvram_transaction_begin" in "".join(ras_conf_writer.split())
assert 'nvram_invmatch("modem_dnsa"' not in ras_conf_writer
assert 'nvram_get_int("modem_dbg"' not in ras_conf_writer
assert 'strcmp(modem_dnsa_value,"0")!=0' in "".join(ras_conf_writer.split())
assert "rc_wan_nvram_parse_int_value(modem_dbg_value,&modem_debug_value)" in ras_conf_compact
assert "usb_modem_wan_debug_option_is_enabled(modem_dbg_status,modem_debug_value)" in ras_conf_compact
assert "if(modem_dbg_status!=0)" in ras_conf_compact
assert "atoi(modem_dbg_value)" not in ras_conf_writer
assert ras_conf_compact.index("rc_wan_nvram_parse_int_value(modem_dbg_value,&modem_debug_value)") < ras_conf_compact.index("ppp_options_file_open(call_path)")
assert "usb_modem_nvram_transaction_begin" in ras_conf_writer
assert "usb_modem_nvram_transaction_get" in ras_conf_writer
assert "usb_modem_nvram_transaction_end" in ras_conf_writer
assert "rc_wan_nvram_parse_int_value(modem_type_value,&modem_type)" in ras_conf_compact
assert ras_conf_compact.index("rc_wan_nvram_copy_snapshot(") < ras_conf_compact.index(
    "rc_wan_nvram_parse_int_value(modem_type_value,&modem_type)"
) < ras_conf_compact.index("ppp_options_file_open(call_path)")
assert ras_conf_compact.index("if(snapshot_status!=0)") < ras_conf_compact.index("ppp_options_file_open(call_path)")
assert ras_conf_compact.index("if(modem_type_status!=0)") < ras_conf_compact.index("ppp_options_file_open(call_path)")
assert ras_conf_compact.index("rc_wan_nvram_copy_snapshot(") < ras_conf_compact.index(
    "rc_wan_nvram_parse_int_value(modem_type_value,&modem_type)"
) < ras_conf_compact.index("ppp_options_file_open(call_path)")
assert ras_conf_compact.index("if(snapshot_status!=0)") < ras_conf_compact.index("ppp_options_file_open(call_path)")
assert ras_conf_compact.index("if(modem_type_status!=0)") < ras_conf_compact.index("ppp_options_file_open(call_path)")
assert "if (snapshot_status != 0)" in ras_conf_writer
assert "if (modem_type_status != 0)" in ras_conf_writer
mtu_snapshot_read = "modem_wan_mtu_read_status(1,0,modem_mtu_value,&modem_mtu)"
assert mtu_snapshot_read in ras_conf_compact
assert "get_modem_mtu_status(&modem_mtu)" not in ras_conf_compact
assert "if (mtu_status != 0)" in ras_conf_writer
assert ras_conf_compact.index(mtu_snapshot_read) < ras_conf_compact.index("if(mtu_status!=0)") < ras_conf_compact.index("ppp_options_file_open(call_path)")
assert ras_conf_compact.index("rc_wan_nvram_copy_snapshot(") < ras_conf_compact.index(
    "ppp_options_file_open(call_path)"
)
for key in ("modem_user", "modem_pass", "modem_isp"):
    assert f'nvram_safe_get("{key}")' not in ras_conf_compact
assert 'nvram_get_checked("modem_type"' not in ras_conf_compact
assert "test_transactional_snapshot_copies_modem_ras_credentials_before_cache_overwrite" in WAN_NVRAM_POLICY_TEST
assert "char call_file[sizeof(\"modem.wan0\")]" in ras_launch
assert "char call_path[sizeof(PPP_PEERS_DIR) + sizeof(\"modem.wan0\")]" in ras_launch
assert "modem_wan_ras_peer_paths_format(" in ras_launch
assert "snprintf(call_file" not in ras_launch
assert "snprintf(call_path" not in ras_launch
assert "path_status != 0" in ras_launch
assert "errno = path_status;" in ras_launch
assert "errno = 0; launch_status = eval(\"/usr/sbin/pppd\", \"call\", call_file);" in ras_launch
assert "unit != 0" in ras_peer_path
assert "peers_dir[0] != '/'" in ras_peer_path
assert "length = snprintf(call_file" in ras_peer_path
assert "length = snprintf(call_path" in ras_peer_path
assert "errno = 0;" in ras_peer_path
assert "length < 0" in ras_peer_path
assert "(size_t)length >= call_file_size" in ras_peer_path
assert "(size_t)length >= call_path_size" in ras_peer_path
assert "return ENAMETOOLONG;" in ras_peer_path
assert "test_modem_ras_peer_path_format_checks_unit_and_truncation" in WAN_TEST

assert "if (!modem_wan_ras_peer_cleanup_required(launch_status)) return launch_status;" in ras_launch
assert "saved_errno = rc_service_eval_failure_errno(launch_status, errno);" in ras_launch
assert ras_launch.count("ppp_options_file_remove(call_path)") == 3
assert "unlink(call_path)" not in ras_launch
assert "errno = saved_errno; return saved_errno;" in ras_launch
assert "return launch_status;" in ras_launch
assert "modem_wan_ras_peer_cleanup_required" in POLICY_SOURCE
assert "return launch_status != 0;" in POLICY_SOURCE
assert "test_ras_peer_file_cleanup_only_after_failed_launch" in WAN_TEST
assert 'ppp_option_value_escape("name\\tvalue"' in PPP_VALUE_POLICY_TEST
assert "ppp_option_escape_internal(value, out, out_size, 0)" in PPP_VALUE_POLICY_SOURCE

ndis_source = body(USB_SOURCE, "launch_wan_usbnet(int unit)")
ndis_stop_source = body(USB_SOURCE, "stop_wan_usbnet_interface(char *ndis_ifname, int modem_devnum)")
ndis = compact(ndis_source)
ndis_stop = compact(ndis_stop_source)
probe_contract = "usb_modem_wan_interface_presence_status(interface_flags,interface_probe_errno,ENODEV,&interface_present)"
ndis_without_whitespace = "".join(ndis_source.split())
ndis_stop_without_whitespace = "".join(ndis_stop_source.split())
assert "usb_modem_wan_interface_presence_status" in USB_MODEM_WAN_POLICY_SOURCE
assert '#include "usb_modem_wan_policy.h"' in USB_SOURCE
assert probe_contract in ndis_without_whitespace
assert "get_interface_flags(ndis_ifname)" in ndis
assert "if (interface_probe_status != 0)" in ndis
assert "cannot determine NDIS interface state" in ndis
assert ndis.index("if (interface_probe_status != 0)") < ndis.index("get_modem_mtu_status(&ndis_mtu)")
assert "is_interface_exist(ndis_ifname)" not in ndis
assert probe_contract in ndis_stop_without_whitespace
identity_stop = body(USB_SOURCE, "stop_wan_usbnet_for_identity(const char *expected_ifname, int expected_devnum)")
assert "get_interface_flags((char *)expected_ifname)" in identity_stop
assert "if (!interface_present)" in identity_stop
assert "errno = ENOENT;" in identity_stop
assert "get_modem_ndis_ifname_for_identity(" in identity_stop
assert "if (errno == ENOENT || errno == ENODEV)" in identity_stop
assert "errno = EXDEV;" in identity_stop
assert "get_interface_flags(ndis_ifname)" in ndis_stop
assert "if (interface_probe_status != 0)" in ndis_stop
assert "return interface_probe_status;" in ndis_stop
assert ndis_stop.index("if (interface_probe_status != 0)") < ndis_stop.index("ndis_control_network(")
assert ndis_stop.index("if (interface_probe_status != 0)") < ndis_stop.index("ifconfig(")
assert "is_interface_exist(ndis_ifname)" not in ndis_stop
assert "test_interface_presence_distinguishes_absent_from_unknown" in USB_MODEM_WAN_POLICY_TEST
assert "test_interface_presence_distinguishes_absent_from_unknown();" in USB_MODEM_WAN_POLICY_TEST
assert "modem_wan_ndis_node_identity_clear_allowed" in POLICY_SOURCE
assert "test_ndis_node_identity_clear_requires_confirmed_absence" in WAN_TEST
assert "test_ndis_node_identity_clear_requires_confirmed_absence();" in WAN_TEST
node_identity_clear_gate = "if (!modem_wan_ndis_node_identity_clear_allowed(node_selection_status))"
node_identity_clear = 'identity_status = set_wan_unit_value_status(unit, "ifname_t", "");'
assert node_identity_clear_gate in ndis
assert "node_selection_status = errno > 0 ? errno : EIO;" in ndis
node_identity_clear_pos = ndis.index(node_identity_clear)
node_identity_gate_pos = ndis.index(node_identity_clear_gate)
assert node_identity_gate_pos < node_identity_clear_pos
node_identity_unknown = ndis[node_identity_gate_pos:node_identity_clear_pos]
assert "set_wan_unit_error_status(unit, 1);" in node_identity_unknown
assert "node metadata is unreadable" in node_identity_unknown
assert "return modem_wan_start_status(node_selection_status, error_status);" in node_identity_unknown
assert 'set_wan_unit_value_status(unit, "ifname_t", "")' not in node_identity_unknown

# A positively absent NDIS device still returns -1, so restore the discovered
# ENOENT after NVRAM identity cleanup and both diagnostics have had a chance
# to overwrite errno.
node_identity_absent = ndis[node_identity_clear_pos:]
absent_cleanup = node_identity_absent.index(
    'identity_status = set_wan_unit_value_status(unit, "ifname_t", "");'
)
absent_diag = node_identity_absent.index(
    "USB modem WAN startup failed: selected NDIS interface is unavailable",
    absent_cleanup,
)
absent_restore = node_identity_absent.index(
    "rc_service_lifecycle_restore_errno(node_selection_status);", absent_diag
)
absent_return = node_identity_absent.index("return -1;", absent_restore)
assert (
    absent_cleanup < absent_diag < absent_restore < absent_return
), "NDIS missing-device path must restore ENOENT after cleanup/diagnostics and before -1"
assert "test_ndis_missing_device_errno_survives_cleanup_diagnostics" in WAN_TEST
assert "test_ndis_missing_device_errno_survives_cleanup_diagnostics();" in WAN_TEST
migration = "migration_status = check_upnp_wanif_changed(ndis_ifname);"
identity_publish = "identity_status = modem_wan_publish_ndis_identity("
identity_gate = "if (identity_status != 0)"
interface_setup = "interface_wait_status = doSystem("
interface_normalize = "interface_status = rc_service_system_command_status("
interface_errno_clear = "errno = 0;"
interface_errno_capture = "interface_command_errno = errno;"
dhcp_launch = "dhcp_status = start_udhcpc_wan(ndis_ifname, unit, 0);"
assert migration in ndis and identity_publish in ndis
assert "mtu_status = get_modem_mtu_status(&ndis_mtu);" in ndis
assert ndis.index("get_modem_mtu_status(&ndis_mtu)") < ndis.index(migration)
assert interface_setup in ndis and "ifconfig %s mtu %d up %s" in ndis
assert interface_errno_clear in ndis and interface_errno_capture in ndis
assert (
    ndis.index(migration) < ndis.index(identity_publish)
    < ndis.index(identity_gate) < ndis.index(interface_errno_clear, ndis.index(identity_gate))
    < ndis.index(interface_setup) < ndis.index(interface_errno_capture)
    < ndis.index(interface_normalize) < ndis.index(dhcp_launch)
)
assert 'USB modem WAN interface %s bring-up failed (status=%d, wait_status=%d, errno=%d)' in ndis
assert "return modem_wan_start_status(migration_status, error_status);" in ndis
assert "return modem_wan_start_status(identity_status, error_status);" in ndis
assert "modem_wan_publish_ndis_identity(" in ndis
assert "usb_modem_wan_identity_set_value, &unit, ndis_ifname," in ndis
assert "&identity_rollback_status);" in ndis
assert "USB modem WAN identity rollback incomplete" in ndis
assert "cannot publish NDIS protocol/interface identity" in ndis
firewall_capture = "firewall_status = start_firewall_ex();"
assert firewall_capture in ndis
assert "startup_status = modem_wan_start_status(migration_status, firewall_status);" in ndis
assert "return modem_wan_start_status(result_status, error_status);" in ndis
assert "USB modem WAN firewall startup incomplete" in ndis
assert '#include "service_start_status.h"' in USB_SOURCE
assert "rc_wan_firewall_start_allows_protocol(firewall_status)" in ndis
assert "modem_wan_ndis_rollback_identity_clear_allowed(ifdown_status)" in ndis
assert 'set_wan_unit_value_int(unit, "err"' not in ndis
assert "set_wan_unit_error_status(unit, dhcp_status != 0);" in ndis

control = compact(body(USB_SOURCE, "ndis_control_network(char *ndis_ifname"))

control = compact(body(USB_SOURCE, "ndis_control_network(char *ndis_ifname"))
assert "*control_required = 0;" in control
for driver, operation in (
    ("qmi_wwan", "qmi_control_network(control_node_wdm, is_start)"),
    ("huawei_cdc_ncm", "ncm_control_network(control_node_wdm, is_start)"),
    ("cdc_ncm", "ncm_control_network(control_node_tty, is_start)"),
    ("sierra_net", "sierra_control_network(control_node_tty, is_start)"),
):
    call_pos = control.index("return " + operation + ";")
    branch_start = control.rfind(
        'if (is_usbnet_has_module(ndis_ifname, "' + driver + '"))',
        0, call_pos
    )
    assert branch_start >= 0 and "*control_required = 1;" in control[branch_start:call_pos]
assert "return mbim_control_network(control_node_wdm, is_start);" in control

assert interface_setup in ndis, "NDIS interface MTU/UP command status must be captured"
interface_failure_pos = ndis.index("if (interface_status != 0)")
firewall_start_pos = ndis.index(firewall_capture)
firewall_gate_pos = ndis.index("if (!rc_wan_firewall_start_allows_protocol(firewall_status))")
control_start_pos = ndis.index("control_status = ndis_control_network(ndis_ifname, modem_devnum, 1")
control_failure_pos = ndis.index("if (modem_ndis_control_failed(control_required, control_status))", control_start_pos)
dhcp_start_pos = ndis.index(dhcp_launch)
assert ndis.index(identity_gate) < interface_failure_pos < firewall_start_pos
assert interface_failure_pos < firewall_start_pos < firewall_gate_pos < control_start_pos < control_failure_pos < dhcp_start_pos
firewall_failure = ndis[firewall_gate_pos:control_start_pos]
assert "set_wan_unit_error_status(unit, 1);" in firewall_failure
assert 'ifdown_status = ifconfig(ndis_ifname, 0, "0.0.0.0", NULL);' in firewall_failure
assert firewall_failure.index("ifdown_status = ifconfig(") < firewall_failure.index("modem_wan_ndis_rollback_identity_clear_allowed(ifdown_status)") < firewall_failure.index("modem_wan_clear_ndis_identity(")
assert "USB modem WAN identity cleanup after firewall failure incomplete" in firewall_failure
assert "USB modem WAN interface %s remains published because rollback failed" in firewall_failure
assert "return result_status;" in firewall_failure
assert ndis.index("startup_status = modem_wan_start_status(migration_status, firewall_status);") < firewall_gate_pos
interface_failure = ndis[interface_failure_pos:firewall_start_pos]
assert "set_wan_unit_error_status(unit, 1);" in interface_failure
assert 'ifdown_status = ifconfig(ndis_ifname, 0, "0.0.0.0", NULL);' in interface_failure
assert interface_failure.index("ifdown_status = ifconfig(") < interface_failure.index(
    "modem_wan_ndis_rollback_identity_clear_allowed(ifdown_status)"
) < interface_failure.index("modem_wan_clear_ndis_identity(")
assert "USB modem WAN interface %s remains published because interface-down rollback failed" in interface_failure
assert "USB modem WAN identity rollback after ifconfig error incomplete" in interface_failure
assert "return modem_wan_start_status(result_status, error_status);" in interface_failure
assert "logmessage(LOGNAME" in interface_failure
assert "modem_wan_clear_ndis_identity" in POLICY_SOURCE
assert "test_ndis_identity_clear_attempts_protocol_after_ifname_failure" in WAN_TEST
assert "test_ndis_identity_clear_reports_second_field_failure" in WAN_TEST
assert "test_ndis_identity_clear_removes_both_fields();" in WAN_TEST

control_failure = ndis[control_failure_pos:dhcp_start_pos]
assert "set_wan_unit_error_status(unit, 1);" in control_failure
assert "USB modem control-session startup failed" in control_failure
assert "control_rollback_status = ndis_control_network(" in control_failure
assert "ndis_ifname, modem_devnum, 0," in control_failure
assert control_failure.index("control_rollback_status = ndis_control_network(") < control_failure.index(
    'ifdown_status = ifconfig(ndis_ifname, 0, "0.0.0.0", NULL);'
)
assert "USB modem control-session rollback incomplete" in control_failure
assert "modem_wan_ndis_failure_cleanup_status(" in control_failure
assert "return modem_wan_start_status(result_status, error_status);" in control_failure
assert "if (control_required)" in control_failure
assert "modem_ndis_control_failed(control_required, control_status)" in ndis
assert "modem_wan_publish_ndis_identity" in POLICY_SOURCE
assert "test_ndis_identity_failure_clears_both_fields_and_preserves_primary_error" in WAN_TEST
assert "test_ndis_identity_failure_clears_both_fields_and_preserves_primary_error();" in WAN_TEST
assert "int set_wan_unit_value_status(int unit" in HEADER
assert "int set_wan_unit_value_int_status(int unit" in HEADER
assert "int set_wan_unit_error_status(int unit" in HEADER
assert "if (unit < 0 || !param_name || !param_name[0] || !value)" in WAN_SOURCE
assert "set_wan_unit_error_status(unit, dhcp_status != 0);" in ndis

dhcp_failure_pos = ndis.index("if (dhcp_status != 0)", dhcp_start_pos)
dhcp_failure = ndis[dhcp_failure_pos:]
assert "control_rollback_status = ndis_control_network(" in dhcp_failure
assert "ndis_ifname, modem_devnum, 0," in dhcp_failure
assert dhcp_failure.index("control_rollback_status = ndis_control_network(") < dhcp_failure.index(
    'ifdown_status = ifconfig(ndis_ifname, 0, "0.0.0.0", NULL);'
)
assert "USB modem control-session cleanup after DHCP failure incomplete" in dhcp_failure
assert "modem_wan_ndis_failure_cleanup_status(" in dhcp_failure
assert "test_ndis_control_failure_cleanup_preserves_primary_error" in WAN_TEST
assert "test_ndis_dhcp_failure_cleanup_stops_required_session" in WAN_TEST

ndis_stop = compact(ndis_stop_source)
assert "ndis_control_network(ndis_ifname, modem_devnum, 0, &control_required)" in ndis_stop
assert "modem_ndis_control_failed(control_required, control_status)" in ndis_stop

for marker in (
    "test_ndis_firewall_failure_blocks_control_and_dhcp",
    "test_ndis_rollback_only_clears_identity_after_ifdown",
    "test_ndis_control_failure_cleanup_preserves_primary_error",
    "test_ndis_dhcp_failure_cleanup_stops_required_session",
    "test_ndis_optional_control_path_does_not_block_dhcp",
    "test_ndis_required_control_failure_blocks_dhcp",
    "test_ndis_required_control_success_allows_dhcp",
):
    assert marker in WAN_TEST
assert "int modem_ndis_control_failed(int control_required" not in POLICY_SOURCE
assert "return control_required && control_status != 0;" in POLICY_SOURCE
assert "test_first_wan_error_survives_usb_modem_and_later_wan_failures();" in WAN_TEST

vinet_setup = compact(body(WAN_SOURCE, "config_vinet_wan(void)"))
vinet_read = vinet_setup.index("get_ipv6_type_status(&ipv6_type)")
vinet_error = vinet_setup.index("if (ipv6_type_status != 0)", vinet_read)
vinet_error_return = vinet_setup.index("return ipv6_type_status;", vinet_error)
vinet_vlan_side_effect = vinet_setup.index("hw_vlan_tx_map(", vinet_error_return)
assert vinet_read < vinet_error < vinet_error_return < vinet_vlan_side_effect

parent_ipv6_call = vinet_setup.index("ret = control_if_ipv6(ifname_wan_cpu, 0);")
parent_ipv6_guard = vinet_setup.rfind("if (ipv6_type != IPV6_DISABLED)", 0, parent_ipv6_call)
parent_ipv6_end = vinet_setup.index("ret = create_vlan_iface(", parent_ipv6_call)
parent_ipv6 = vinet_setup[parent_ipv6_guard:parent_ipv6_end]
assert parent_ipv6_guard >= vinet_error_return
assert re.search(r"ret\s*=\s*control_if_ipv6\(ifname_wan_cpu,\s*0\)\s*;", parent_ipv6)
assert re.search(r"if\s*\(ret\s*!=\s*0\)\s*\{[^}]*return\s+ret\s*;", parent_ipv6), (
    "WAN VLAN creation must stop when required IPv6 disable on the parent fails"
)

vinet_publish = vinet_setup.index('ret = set_wan_unit_value_status(0, "ifname", vinet_ifname);')
vinet_enable_call = vinet_setup.index("ret = control_if_ipv6(vinet_ifname, 1);")
vinet_enable_guard = vinet_setup.rfind("if (ipv6_type != IPV6_DISABLED)", 0, vinet_enable_call)
vinet_enable = vinet_setup[vinet_enable_guard:vinet_publish]
assert vinet_enable_guard >= vinet_error_return
assert re.search(r"if\s*\(ret\s*!=\s*0\)\s*\{[^}]*return\s+ret\s*;", vinet_enable), (
    "WAN interface publication must wait for successful IPv6 enable"
)
vinet_publish_gate = vinet_setup.index("if (ret != 0)", vinet_publish)
vinet_publish_failure = vinet_setup[vinet_publish_gate:vinet_setup.index("return 0;", vinet_publish_gate)]
assert "return ret;" in vinet_publish_failure, (
    "WAN startup must fail closed when active interface identity publication fails"
)

wisp_setup = compact(body(WAN_SOURCE, "config_apcli_wisp(void)"))
wisp_read = wisp_setup.index("get_ipv6_type_status(&ipv6_type)")
wisp_error = wisp_setup.index("if (ipv6_type_status != 0)", wisp_read)
wisp_error_return = wisp_setup.index("return ipv6_type_status;", wisp_error)
wisp_mutation = wisp_setup.index("ifconfig(man_ifname", wisp_error_return)
wisp_publish = wisp_setup.index('publication_status = set_wan_unit_value_status(0, "ifname", wisp_ifname);')
wisp_enable_call = wisp_setup.index("int ipv6_status = control_if_ipv6(wisp_ifname, 1);")
wisp_enable_guard = wisp_setup.rfind("if (ipv6_type != IPV6_DISABLED)", 0, wisp_enable_call)
wisp_enable = wisp_setup[wisp_enable_guard:wisp_publish]
assert wisp_read < wisp_error < wisp_error_return < wisp_mutation < wisp_enable_guard < wisp_enable_call
assert re.search(r"if\s*\(ipv6_status\s*!=\s*0\)\s*\{[^}]*return\s+ipv6_status\s*;", wisp_enable), (
    "AP-client WAN publication must wait for successful IPv6 enable"
)
assert "get_ipv6_type()" not in vinet_setup
assert "get_ipv6_type()" not in wisp_setup

wisp_publish_gate = wisp_setup.index("if (publication_status != 0)", wisp_publish)
wisp_publish_failure = wisp_setup[wisp_publish_gate:wisp_setup.index("return 0;", wisp_publish_gate)]
assert "return publication_status;" in wisp_publish_failure, (
    "AP-client WISP startup must fail closed when active interface identity publication fails"
)

# Clearing a DHCP lease snapshot must clear its complete retry tuple.
clear_wan_state = body(WAN_SOURCE, "clear_wan_state_status(void)")
clear_stats = re.search(r"stats_clear_values\[\]\s*=\s*\{(.*?)\};", clear_wan_state, re.S)
assert clear_stats, "WAN teardown must expose its best-effort statistics tuple"
assert not re.search(r'"(?:err|route_err|mtu_err)"', clear_stats.group(1)), (
    "WAN retry markers must not be hidden in best-effort statistics"
)
retry_clear = re.search(r"retry_clear_values\[\]\s*=\s*\{(.*?)\};", clear_wan_state, re.S)
assert retry_clear, "WAN teardown must expose a required DHCP retry-marker tuple"
for marker in ("err", "route_err", "mtu_err"):
    assert re.search(r'\{\s*"' + marker + r'"\s*,\s*"0"\s*\}', retry_clear.group(1)), (
        "WAN teardown must reset " + marker + " as required control state"
    )
assert "retry_status = rc_wan_nvram_set_all_values(" in clear_wan_state
assert "retry_clear_values," in clear_wan_state
assert "return runtime_status != 0 ? runtime_status : retry_status;" in clear_wan_state, (
    "WAN teardown must propagate retry-marker failures after attempting all marker writes"
)
assert "WAN DHCP retry-marker clear incomplete" in clear_wan_state

wan_reset = body(WAN_SOURCE, "reset_wan_vars_status(void)")
wan_runtime = re.search(r"runtime_clear_values\[\]\s*=\s*\{(.*?)\};", wan_reset, re.S)
assert wan_runtime, "WAN restart must expose its runtime lease reset tuple"
for marker in ("err", "route_err", "mtu_err"):
    assert re.search(r'\{\s*"' + marker + r'"\s*,\s*"0"\s*\}', wan_runtime.group(1)), (
        "WAN restart must reset " + marker + " with the lease snapshot"
    )

man_reset = body(WAN_SOURCE, "reset_man_vars_status(void)")
man_zero = re.search(r"zero_params\[\]\s*=\s*\{(.*?)\};", man_reset, re.S)
assert man_zero, "MAN/IPTV restart must expose its retry marker reset tuple"
for marker in ("wanx_err", "wanx_route_err", "wanx_mtu_err",
               "manv_err", "manv_route_err", "manv_mtu_err"):
    assert '"' + marker + '"' in man_zero.group(1), (
        "MAN/IPTV restart must reset " + marker + " with its lease snapshot"
    )


pppoe_manual_mode_call = compact_tokens(
    "i_pppoe_man = startup_snapshot.pppoe_manual_mode; "
    "nvram_status = 0; "
    "if (i_pppoe) nvram_status = rc_wan_nvram_pppoe_manual_mode_status("
    "nvram_status, i_pppoe_man, &i_pppoe_man);"
)
assert "rc_wan_nvram_pppoe_manual_mode_status" in WAN_NVRAM_POLICY_SOURCE
assert "test_pppoe_manual_mode_accepts_only_supported_values" in WAN_NVRAM_POLICY_TEST
assert "rc_wan_nvram_auth_mode_status" in WAN_NVRAM_POLICY_SOURCE
assert "test_wan_auth_mode_accepts_all_ui_values" in WAN_NVRAM_POLICY_TEST
assert "test_wan_auth_mode_rejects_invalid_and_unreadable_values" in WAN_NVRAM_POLICY_TEST

wan_start = compact(body(WAN_SOURCE, "start_wan_internal(int *remote_service_status_out)"))
assert wan_start.count("wan_ipv4_startup_snapshot_read(0, &startup_snapshot)") == 1
assert wan_start.index("wan_ipv4_startup_snapshot_read(0, &startup_snapshot)") < wan_start.index(
    "i_pppoe_man = startup_snapshot.pppoe_manual_mode;"
)
assert "modem_start_status" not in wan_start
assert "return wan_start_status;" in wan_start

detect_wan_launcher = "".join(
    body(WAN_SOURCE, "start_detect_wan_with_readiness(void)").split()
)
detect_wan_eval = detect_wan_launcher.index('launch_status=eval("detect_wan");')
detect_wan_errno_capture = detect_wan_launcher.index("launch_errno=errno;", detect_wan_eval)
detect_wan_normalize = detect_wan_launcher.index(
    "startup_errno=rc_service_eval_failure_errno(launch_status,launch_errno);",
    detect_wan_errno_capture,
)
assert detect_wan_eval < detect_wan_errno_capture < detect_wan_normalize
assert "startup_status=startup_errno;" in detect_wan_launcher

for signature, command in (
    ("int start_zcip_wan(char *wan_ifname)", 'eval("/sbin/zcip",wan_ifname,SCRIPT_ZCIP_WAN);'),
    ("int start_zcip_viptv(char *man_ifname)", 'eval("/sbin/zcip","-q","-i",man_ifname,SCRIPT_ZCIP_VIPTV);'),
):
    zcip = "".join(body(WAN_SOURCE, signature).split())
    zcip_eval = zcip.index(command)
    zcip_errno_clear = zcip.rfind("errno=0;", 0, zcip_eval)
    zcip_normalize = zcip.index("returnrc_service_eval_failure_errno(command_status,errno);", zcip_eval)
    assert zcip_errno_clear < zcip_eval < zcip_normalize

ipoe_auth_start = wan_start.index(
    "/* Start eapol from the protocol/interface startup snapshot. */"
)
ipoe_auth_end = wan_start.index("/* We are done configuration */", ipoe_auth_start)
ipoe_auth_branch = compact_tokens(wan_start[ipoe_auth_start:ipoe_auth_end])
assert "wan_auth_mode=startup_snapshot.auth_mode;" in ipoe_auth_branch
assert 'get_wan_unit_value_int_status(unit,"auth_mode",&wan_auth_mode)' not in wan_start
assert '"wan%d_auth_mode"' in WAN_STARTUP_SNAPSHOT_POLICY_SOURCE
assert "candidate.auth_mode" in WAN_STARTUP_SNAPSHOT_POLICY_SOURCE
assert "test_ipoe_auth_mode_uses_startup_transaction" in WAN_STARTUP_SNAPSHOT_POLICY_TEST
assert "test_ipoe_auth_mode_failure_invalidates_startup_tuple" in WAN_STARTUP_SNAPSHOT_POLICY_TEST
assert "test_missing_optional_mode_values_preserve_zero_default" in WAN_STARTUP_SNAPSHOT_POLICY_TEST
eapol_mode_guard = compact_tokens(
    "if (nvram_status == 0) "
    "auth_status = rc_wan_nvram_auth_mode_status("
    "nvram_status, wan_auth_mode, &wan_auth_mode);"
)
assert eapol_mode_guard in ipoe_auth_branch
eapol_launch_call = compact_tokens("auth_status = start_auth_eapol(")
assert eapol_launch_call in ipoe_auth_branch
assert ipoe_auth_branch.index(eapol_mode_guard) < ipoe_auth_branch.index(
    eapol_launch_call
), "validate WAN auth selector before launching authentication"
auth_failure_gate = compact_tokens("if (auth_status != 0)")
assert ipoe_auth_branch.index(eapol_launch_call) < ipoe_auth_branch.index(
    auth_failure_gate
), "EAPOL startup result must be handled before IPoE activation"

eapol_rollback = compact_tokens(
    body(WAN_SOURCE, "start_auth_eapol_if_configured(void)")
)
kabinet_rollback = compact_tokens(
    body(WAN_SOURCE, "start_auth_kabinet_if_configured(void)")
)
assert "get_wan_unit_proto_checked_status(" not in eapol_rollback
assert "get_wan_unit_value_int_status(" not in eapol_rollback
assert "get_wan_unit_value_copy_status(" not in eapol_rollback
assert "returnstart_auth_eapol_restore(0);" in eapol_rollback
eapol_restore_entry = compact_tokens(
    body(AUTH_SOURCE, "start_auth_eapol_restore(int unit)")
)
eapol_start_internal = compact_tokens(
    body(AUTH_SOURCE,
         "start_auth_eapol_internal(char *ifname, int unit, int eap_algo, int skip_if_unconfigured)")
)
assert "start_auth_eapol_internal(NULL,unit,0,1)" in eapol_restore_entry
assert "eapol_start_config_snapshot_select_ifname(" in eapol_start_internal
assert "if(use_snapshot_ifname)" in eapol_start_internal
kabinet_auth_validation = compact_tokens(
    body(AUTH_SOURCE, "auth_kabinet_validate_gateway(void *context, const char *gateway)")
)
assert "auth_kabinet_start_config_read_with(" in kabinet_auth_validation
assert "AUTH_KABINET_RESTART_SKIP_STATUS" in kabinet_auth_validation
for selector in ("wan_route_x", "wan0_proto", "wan0_ifname_t", "wan_auth_mode"):
    assert '"' + selector + '"' in KABINET_START_CONFIG_POLICY_SOURCE
assert "get_wan_unit_proto_checked_status(" not in kabinet_rollback
assert 'get_wan_unit_value_int_status(0,"auth_mode"' not in kabinet_rollback
assert "returnstart_auth_kabinet();" in kabinet_rollback, (
    "firmware Kabinet rollback must validate its selector with the credential transaction"
)

callback_failure_start = wan_start.index("if (create_cb_links() != 0)")
callback_failure_end = wan_start.index("vlan_result = config_vinet_wan();", callback_failure_start)
callback_failure = wan_start[callback_failure_start:callback_failure_end]
assert "callback_status = errno ? errno : EIO;" in callback_failure
assert "wan_start_status = rc_first_service_start_status( wan_start_status, callback_status);" in callback_failure
assert "return wan_start_abort_with_remote_service_status(wan_start_status, remote_service_status_out);" in callback_failure
assert "return errno ? errno : EIO;" not in callback_failure

for setup_call, next_call, diagnostic in (
    ("vlan_result = config_vinet_wan();", "vlan_result = config_apcli_wisp();",
     "WAN VLAN configuration failed"),
    ("vlan_result = config_apcli_wisp();", "vlan_result = launch_viptv_wan();",
     "AP-client WISP migration failed"),
):
    setup_start = wan_start.index(setup_call)
    setup_end = wan_start.index(next_call, setup_start + len(setup_call))
    setup_failure = " ".join(wan_start[setup_start:setup_end].split())
    aggregate = "wan_start_status = rc_first_service_start_status( wan_start_status, vlan_result);"
    assert aggregate in setup_failure, diagnostic + " must be merged before abort"
    cleanup_pos = setup_failure.index("cleanup_status = remove_cb_links(1);")
    abort_pos = setup_failure.index(
        "abort_status = wan_start_abort_with_remote_service_status( "
        "wan_start_status, remote_service_status_out);"
    )
    restore_pos = setup_failure.index(
        "rc_service_lifecycle_restore_errno(config_failure_errno);", abort_pos
    )
    return_pos = setup_failure.index("return abort_status;", restore_pos)
    assert setup_failure.index(aggregate) < cleanup_pos < abort_pos < restore_pos < return_pos
    assert "return wan_start_abort_with_remote_service_status(" not in setup_failure
    assert "return vlan_result;" not in setup_failure

assert "test_early_wan_abort_preserves_first_error();" in WAN_TEST
assert "test_early_wan_error_marker_failure_preserves_primary_status();" in WAN_TEST
assert "rc_first_service_start_status(ENOMEM, EIO)" in WAN_TEST
assert "rc_first_service_start_status(0, EIO) == EIO" in WAN_TEST
wan_route_call = "wan_up_status = wan_up_internal_with_route_status("
assert "int static_wan_pre_route_status = 0;" in wan_start
assert "int static_wan_pre_route_status = wan_start_status;" not in wan_start

# Dynamic IPoE may remain lease-pending after its background DHCP client is
# verified. Gate remote listeners on that specific launch/configuration result,
# not the aggregate status that also contains best-effort WAN diagnostics.
dynamic_dhcp_call = "dhcp_status = start_udhcpc_wan(wan_ifname, unit, 0);"
dynamic_remote_call = "remote_service_status = route_status_dynamic_wan_remote_service_status("
dynamic_remote_ready = "remote_service_status_ready = 1;"
dynamic_dhcp_pos = wan_start.index(dynamic_dhcp_call)
dynamic_remote_pos = wan_start.index(dynamic_remote_call, dynamic_dhcp_pos)
dynamic_ready_pos = wan_start.index(dynamic_remote_ready, dynamic_remote_pos)
dynamic_ipv6_pos = wan_start.index("#if defined (USE_IPV6)", dynamic_ready_pos)
assert dynamic_dhcp_pos < dynamic_remote_pos < dynamic_ready_pos < dynamic_ipv6_pos
assert wan_start.index("if (!rc_wan_firewall_start_allows_protocol(vlan_result))") < dynamic_dhcp_pos
assert wan_start.index("if (auth_status != 0)") < dynamic_dhcp_pos
dynamic_gate = compact(body(ROUTE_STATUS_POLICY_SOURCE, "route_status_dynamic_wan_remote_service_status("))
assert "if (!wan_interface_configured) return ENODEV;" in dynamic_gate
assert "if (dhcp_client_status != 0) return dhcp_client_status;" in dynamic_gate
assert "return wan_error ? EIO : 0;" in dynamic_gate
assert "test_dynamic_wan_remote_gate_ignores_best_effort_startup_failures" in ROUTE_STATUS_TEST
assert "test_dynamic_wan_remote_gate_ignores_best_effort_startup_failures();" in ROUTE_STATUS_TEST

wan_route_flag = "if (route_status_static_wan_error(wan_err, wan_route_status))"
wan_route_marker = "vlan_result = set_wan_unit_error_status(unit, wan_err);"
assert "&wan_route_status" in wan_start
assert wan_start.index(wan_route_call) < wan_start.index(wan_route_flag) < wan_start.index(wan_route_marker, wan_start.index(wan_route_flag))
assert re.search(r"wan_start_status\s*=\s*rc_first_service_start_status\s*\(\s*wan_start_status\s*,\s*wan_up_status\s*\)\s*;", wan_start)
interface_failure_start = wan_start.index("if (interface_status != 0)")
interface_failure_end = wan_start.index("/* Perform AP-client reconnect and retain driver command failures. */", interface_failure_start)
interface_failure = wan_start[interface_failure_start:interface_failure_end]
interface_error_record = re.search(
    r"wan_start_status\s*=\s*rc_first_service_start_status\s*\(\s*wan_start_status\s*,\s*interface_status\s*\)\s*;",
    interface_failure,
)
assert interface_error_record, "physical WAN IFUP failure must reach start_wan() status"
assert interface_failure.index(interface_error_record.group(0)) < interface_failure.index(
    "interface_cleanup_status = ifconfig("
), "best-effort interface cleanup must not replace the original IFUP failure"
assert "continue;" in interface_failure
assert "return wan_start_status;" in wan_start
assert re.search(r"wan_start_status\s*=\s*rc_first_service_start_status\s*\(\s*wan_start_status\s*,\s*ipv6_status\s*\)\s*;", wan_start)

# wan6_up() preserves errno when disabled-mode teardown or native activation
# fails with -1; capture both results before diagnostics and later WAN work.
# WAN-up's deferred IPv6 stage continues through resolver, firewall and
# adjunct startup after an error. Capture the first -1/errno before this work.
wan_up = compact_tokens(body(WAN_SOURCE, "wan_up_internal_with_route_status(char *wan_ifname, int unit,"))
wan_up_type_call = "errno=0;ipv6_type_status=is_wan_ipv6_type_sit_status(&ipv6_is_sit);"
wan_up_type_capture = (
    "first_failure_errno=rc_service_start_first_negative_errno("
    "status,first_failure_errno,ipv6_type_status,errno);"
)
wan_up_tunnel_call = "errno=0;ipv6_status=wan6_up(wan_ifname,unit);"
wan_up_tunnel_capture = (
    "first_failure_errno=rc_service_start_first_negative_errno("
    "status,first_failure_errno,ipv6_status,errno);"
)
assert wan_up_type_call in wan_up and wan_up_type_capture in wan_up
assert wan_up_tunnel_call in wan_up and wan_up_tunnel_capture in wan_up
assert wan_up.index(wan_up_type_call) < wan_up.index(wan_up_type_capture)
assert wan_up.index(wan_up_tunnel_call) < wan_up.index(wan_up_tunnel_capture)
assert wan_up.index(wan_up_tunnel_capture) < wan_up.index(
    "status=route_status_accumulate(status,ipv6_status);"
)
assert "if(status<0&&first_failure_errno>0)rc_service_lifecycle_restore_errno(first_failure_errno);" in wan_up

wan_up_wrapper = compact_tokens(body(WAN_SOURCE, "wan_up(char *wan_ifname, int unit, int is_static)"))
assert "saved_errno=(status==-1)?(errno>0?errno:EIO):0;" in wan_up_wrapper
assert wan_up_wrapper.index("logmessage(LOGNAME,") < wan_up_wrapper.index(
    "rc_service_lifecycle_restore_errno(saved_errno);"
) < wan_up_wrapper.index("returnstatus;")

wan_start_tokens = compact_tokens(wan_start)
wan_up_call = "wan_up_status=wan_up_internal_with_route_status("
wan_up_pos = wan_start_tokens.index(wan_up_call)
wan_up_errno_clear = wan_start_tokens.rfind("errno=0;", 0, wan_up_pos)
wan_up_errno_capture = (
    "wan_start_failure_errno=rc_service_start_first_negative_errno("
    "wan_start_status,wan_start_failure_errno,wan_up_status,errno);"
)
wan_up_capture_pos = wan_start_tokens.index(wan_up_errno_capture, wan_up_pos)
wan_up_status_merge = wan_start_tokens.index(
    "wan_start_status=rc_first_service_start_status(wan_start_status,wan_up_status);",
    wan_up_capture_pos,
)
assert wan_up_errno_clear < wan_up_pos < wan_up_capture_pos < wan_up_status_merge
assert "test_wan_up_ipv6_errno_survives_followup_and_public_diagnostic();" in WAN_TEST

# Physical WAN MTU and address syscalls return raw -1 with errno.
# Snapshot each cause before status aggregation and diagnostics/cleanup.
for operation, capture, boundary in (
    (
        "errno=0;mtu_status=set_interface_mtu(wan_ifname,1500);",
        "wan_start_failure_errno=rc_service_start_first_negative_errno(wan_start_status,wan_start_failure_errno,mtu_status,errno);",
        "if(mtu_status!=0)",
    ),
    (
        'errno=0;interface_status=ifconfig(wan_ifname,IFUP,"0.0.0.0",NULL);',
        "wan_start_failure_errno=rc_service_start_first_negative_errno(wan_start_status,wan_start_failure_errno,interface_status,errno);",
        "if(interface_status!=0)",
    ),
    (
        "errno=0;mtu_status=set_interface_mtu(wan_ifname,wan_mtu);",
        "wan_start_failure_errno=rc_service_start_first_negative_errno(wan_start_status,wan_start_failure_errno,mtu_status,errno);",
        "if(mtu_status!=0)",
    ),
    (
        "errno=0;address_status=ifconfig(wan_ifname,IFUP,wan_addr,wan_mask);",
        "wan_start_failure_errno=rc_service_start_first_negative_errno(wan_start_status,wan_start_failure_errno,address_status,errno);",
        "if(address_status!=0)",
    ),
):
    operation_pos = wan_start_tokens.index(operation)
    capture_pos = wan_start_tokens.index(capture, operation_pos)
    boundary_pos = wan_start_tokens.index(boundary, capture_pos)
    assert operation_pos < capture_pos < boundary_pos

assert "test_physical_wan_errno_survives_mtu_and_ifup_diagnostics();" in WAN_TEST

wan6_up_call = "ipv6_status=wan6_up(wan_ifname,unit);"
wan6_up_capture = (
    "wan_start_failure_errno=rc_service_start_first_negative_errno("
    "wan_start_status,wan_start_failure_errno,ipv6_status,errno);"
)
assert wan_start_tokens.count(wan6_up_call) == 2
wan6_up_cursor = 0
for _ in range(2):
    call_pos = wan_start_tokens.index(wan6_up_call, wan6_up_cursor)
    errno_clear = wan_start_tokens.rfind("errno=0;", 0, call_pos)
    capture_pos = wan_start_tokens.index(wan6_up_capture, call_pos)
    status_merge = wan_start_tokens.index(
        "wan_start_status=rc_first_service_start_status(wan_start_status,ipv6_status);",
        capture_pos,
    )
    assert errno_clear < call_pos < capture_pos < status_merge
    wan6_up_cursor = status_merge + 1
ndis_launch_call = "vlan_result = launch_wan_usbnet(unit);"
assert ndis_launch_call in wan_start
ndis_launch_pos = wan_start.index(ndis_launch_call)
ndis_errno_capture = (
    "wan_start_failure_errno = rc_service_start_first_negative_errno("
    " wan_start_status, wan_start_failure_errno, vlan_result, errno);"
)
ndis_errno_clear = wan_start.rfind("errno = 0;", 0, ndis_launch_pos)
ndis_capture_pos = wan_start.index(ndis_errno_capture, ndis_launch_pos)
ndis_status_merge = wan_start.index(
    "wan_start_status = rc_first_service_start_status( wan_start_status, vlan_result);",
    ndis_launch_pos,
)
assert ndis_errno_clear < ndis_launch_pos < ndis_capture_pos < ndis_status_merge
assert "int wan_start_failure_errno = 0;" in wan_start
assert "rc_service_start_first_negative_errno" in SERVICE_START_STATUS_SOURCE
assert "test_first_negative_start_errno_is_captured_only_for_first_failure" in SERVICE_START_STATUS_TEST
assert "test_first_negative_start_errno_is_captured_only_for_first_failure();" in SERVICE_START_STATUS_TEST
ndis_errno_restore = (
    "if (wan_start_status < 0 && wan_start_failure_errno > 0) "
    "rc_service_lifecycle_restore_errno(wan_start_failure_errno);"
)
assert ndis_errno_restore in wan_start
ndis_remote_status = wan_start.index("*remote_service_status_out =")
ndis_errno_restore_pos = wan_start.rindex(ndis_errno_restore)
ndis_return = wan_start.rindex("return wan_start_status;")
assert ndis_remote_status < ndis_errno_restore_pos < ndis_return, (
    "the outer WAN-start boundary must restore the first negative NDIS cause "
    "after later work and diagnostics, immediately before returning"
)
ras_launch_call = "vlan_result = launch_wan_modem_ras(unit);"
assert ras_launch_call in wan_start
ras_launch_pos = wan_start.index(ras_launch_call)
ras_errno_capture = (
    "wan_start_failure_errno = rc_service_start_first_negative_errno("
    " wan_start_status, wan_start_failure_errno, vlan_result, errno);"
)
ras_errno_clear = wan_start.rfind("errno = 0;", 0, ras_launch_pos)
ras_capture_pos = wan_start.index(ras_errno_capture, ras_launch_pos)
ras_status_merge = wan_start.index(
    "wan_start_status = rc_first_service_start_status( wan_start_status, vlan_result);",
    ras_launch_pos,
)
assert ras_errno_clear < ras_launch_pos < ras_capture_pos < ras_status_merge
assert "int wan_start_failure_errno = 0;" in wan_start
assert "if (wan_start_status < 0 && wan_start_failure_errno > 0)" in wan_start
assert "rc_service_lifecycle_restore_errno(wan_start_failure_errno);" in wan_start
assert "test_first_negative_start_errno_is_captured_only_for_first_failure" in SERVICE_START_STATUS_TEST

# Physical underlay, EAPOL and IPoE DHCP wrappers also expose -1/errno.
for signature in (
    "wanx_status = launch_wanx(wan_ifname, unit, 0, 0, &startup_snapshot);",
    "wanx_status = launch_wanx(wan_ifname, unit, 0, 1, &startup_snapshot);",
    "wanx_status = launch_wanx(wan_ifname, unit, !i_pppoe, 0, &startup_snapshot);",
    "dhcp_status = start_udhcpc_wan(wan_ifname, unit, 0);",
    "auth_status = start_auth_eapol(",
):
    call_pos = wan_start.index(signature)
    clear_pos = wan_start.rfind("errno = 0;", 0, call_pos)
    capture_pos = wan_start.index(
        "wan_start_failure_errno = rc_service_start_first_negative_errno(",
        call_pos,
    )
    assert clear_pos < call_pos < capture_pos

assert "rc_service_start_first_negative_errno(0, ENOENT, -1, EACCES) == ENOENT" in SERVICE_START_STATUS_TEST
assert "wan_start_failure_errno, vlan_result, errno);" in wan_start

# Ordinary PPP launchers use the same -1/errno contract as modem launchers.
ppp_launch_call = "vlan_result = launch_wan_pppd(unit, wan_proto, wan_ifname);"
assert ppp_launch_call in wan_start
ppp_launch_pos = wan_start.index(ppp_launch_call)
ppp_errno_clear = wan_start.rfind("errno = 0;", 0, ppp_launch_pos)
ppp_errno_capture = (
    "wan_start_failure_errno = rc_service_start_first_negative_errno("
    " wan_start_status, wan_start_failure_errno, vlan_result, errno);"
)
ppp_capture_pos = wan_start.index(ppp_errno_capture, ppp_launch_pos)
ppp_status_merge = wan_start.index(
    "wan_start_status = rc_first_service_start_status( wan_start_status, vlan_result);",
    ppp_launch_pos,
)
assert ppp_errno_clear < ppp_launch_pos < ppp_capture_pos < ppp_status_merge
assert "int wan_start_failure_errno = 0;" in wan_start
assert "if (wan_start_status < 0 && wan_start_failure_errno > 0)" in wan_start
assert "rc_service_lifecycle_restore_errno(wan_start_failure_errno);" in wan_start
assert wan_start.index(
    "rc_service_lifecycle_restore_errno(wan_start_failure_errno);"
) < wan_start.rindex("return wan_start_status;")

ppp_lock = compact(body(PPP_SOURCE, "launch_wan_pppd(int unit, int wan_proto, const char *expected_ifname)"))
assert "if (!expected_ifname || !expected_ifname[0])" in ppp_lock
assert "launch_wan_pppd_locked(unit, wan_proto, expected_ifname, &launch_mode)" in ppp_lock
ppp_lock_call = ppp_lock.index("lock_fd = vpn_server_lifecycle_lock_acquire();")
ppp_lock_failure = ppp_lock.index("if (lock_fd < 0)", ppp_lock_call)
ppp_lock_errno = ppp_lock.index("saved_errno = errno ? errno : EIO;", ppp_lock_failure)
ppp_lock_log = ppp_lock.index(
    "cannot lock VPN server lifecycle for WAN PPP launch", ppp_lock_errno
)
ppp_lock_restore = ppp_lock.index("errno = saved_errno;", ppp_lock_log)
ppp_lock_return = ppp_lock.index("return -1;", ppp_lock_restore)
assert ppp_lock_call < ppp_lock_failure < ppp_lock_errno < ppp_lock_log < ppp_lock_restore < ppp_lock_return

iptv_wan_start = compact_tokens(wan_start)
iptv_call = "errno=0;vlan_result=launch_viptv_wan();"
assert iptv_call in iptv_wan_start
iptv_call_pos = iptv_wan_start.index(iptv_call)
iptv_capture = (
    "wan_start_failure_errno=rc_service_start_first_negative_errno("
    "wan_start_status,wan_start_failure_errno,vlan_result,errno);"
)
iptv_capture_pos = iptv_wan_start.index(iptv_capture, iptv_call_pos)
iptv_error_pos = iptv_wan_start.index("if(vlan_result!=0)", iptv_capture_pos)
iptv_log_pos = iptv_wan_start.index(
    '"IPTVVLANorservicesetupincomplete(error=%d)"', iptv_error_pos
)
iptv_status_merge = (
    "wan_start_status=rc_first_service_start_status("
    "wan_start_status,vlan_result);"
)
assert iptv_call_pos < iptv_capture_pos < iptv_error_pos < iptv_log_pos
assert iptv_status_merge in iptv_wan_start[iptv_error_pos:iptv_log_pos], (
    "configured IPTV startup failure must reach the WAN result without aborting core startup"
)
assert "test_iptv_start_errno_survives_later_wan_start_work();" in WAN_TEST

# Static IPTV startup retains the first raw -1/errno across follow-up work.
viptv_static = compact(body(VIPTV_POLICY, "wan_viptv_static_start("))
assert "wan_viptv_start_merge_failure_errno(" in viptv_static
assert "wan_viptv_start_restore_failure_errno(" in viptv_static
assert "test_first_route_errno_survives_multicast_failure" in VIPTV_TEST
assert "test_multicast_errno_is_returned_without_gateway" in VIPTV_TEST
assert "test_snapshot_errno_survives_address_clear_failure" in VIPTV_TEST
assert "test_ifname_publish_errno_survives_vlan_rollback" in VIPTV_TEST
assert "test_old_vlan_remove_errno_survives_identity_restore" in VIPTV_TEST
wan_log_macro_start = WAN_SOURCE.index("#define RC_WAN_LOGMESSAGE")
wan_gmac2_guard_start = WAN_SOURCE.index(
    "#if defined (USE_GMAC2_TO_GPHY) || defined (USE_GMAC2_TO_GSW)"
)
assert wan_log_macro_start < wan_gmac2_guard_start, (
    "errno-preserving WAN log macro must be file-scope, before the GMAC2-only guard"
)
wan_log_macro_end = WAN_SOURCE.index(
    "\n\nstatic int", wan_log_macro_start
)
wan_log_macro = WAN_SOURCE[wan_log_macro_start:wan_log_macro_end]
# Remove preprocessor continuations before comparing the C macro token stream.
wan_log_macro_tokens = compact_tokens(
    wan_log_macro.replace(chr(92) + chr(10), "")
)
assert ("do{intrc_wan_log_saved_errno=errno;logmessage(__VA_ARGS__);"
        "errno=rc_wan_log_saved_errno;}while(0)") in wan_log_macro_tokens
for signature in (
    "rollback_soft_bridge_other_entry(struct soft_bridge_other_entry *entry)",
    "rollback_viptv_vlan_setup(struct soft_bridge_other_entry *entry)",
    "wan_viptv_old_vlan_clear_identity(void *opaque)",
    "wan_viptv_old_vlan_remove(void *opaque)",
    "wan_viptv_old_vlan_restore_identity(void *opaque)",
    "launch_viptv_wan(void)",
):
    code = compact(body(WAN_SOURCE, signature))
    assert "RC_WAN_LOGMESSAGE(" in code, signature
    assert "logmessage(" not in code, signature
assert "first_failure_errno=wan_viptv_start_merge_failure_errno(" in compact_tokens(
    body(WAN_SOURCE, "rollback_soft_bridge_other_entry(struct soft_bridge_other_entry *entry)")
)


passthrough_call = "passthrough_status = set_passthrough_pppoe(1);"
passthrough_capture = "wan_start_failure_errno = rc_service_start_first_negative_errno("
passthrough_error = "if (passthrough_status != 0)"
passthrough_status_merge = "wan_start_status = rc_first_service_start_status("
passthrough_log = '"PPPoE passthrough startup incomplete (status=%d)"'
passthrough_call_pos = wan_start.index(passthrough_call)
passthrough_capture_pos = wan_start.index(passthrough_capture, passthrough_call_pos)
passthrough_error_pos = wan_start.index(passthrough_error, passthrough_capture_pos)
passthrough_status_pos = wan_start.index(passthrough_status_merge, passthrough_error_pos)
passthrough_log_pos = wan_start.index(passthrough_log, passthrough_status_pos)
assert (passthrough_call_pos < passthrough_capture_pos < passthrough_error_pos <
        passthrough_status_pos < passthrough_log_pos)
assert "test_passthrough_start_errno_survives_final_wan_return();" in WAN_TEST

sysctl_refresh = compact_tokens(body(COMMON_EX_SOURCE, "restart_all_sysctl(void)"))
assert "intrestart_failure_errno=0;" in sysctl_refresh
for result_name, call in (
    ("ap_mode_status", "errno=0;ap_mode_status=get_ap_mode_status(&is_ap_mode);"),
    ("operation_status", "errno=0;operation_status=set_nf_conntrack();"),
    ("operation_status", "errno=0;operation_status=set_tcp_syncookies(syncookies_enabled,&syncookies_status);"),
    ("operation_status", "errno=0;operation_status=set_igmp_mld_version();"),
    ("stop_wan_status", "errno=0;stop_wan_status=stop_wan();"),
    ("passthrough_status", "errno=0;passthrough_status=set_passthrough_pppoe(1);"),
    ("fastpath_status", "errno=0;fastpath_status=config_smb_fastpath_status(1);"),
):
    call_pos = sysctl_refresh.index(call)
    capture = (
        "restart_failure_errno=rc_service_start_first_negative_errno("
        "restart_status,restart_failure_errno," + result_name + ",errno);"
    )
    capture_pos = sysctl_refresh.index(capture, call_pos)
    assert call_pos < capture_pos, (
        "restart_all_sysctl must capture raw negative errno immediately: " + result_name
    )
assert "if(restart_status<0&&restart_failure_errno>0)" in sysctl_refresh
sysctl_errno_restore_pos = sysctl_refresh.index(
    "rc_service_lifecycle_restore_errno(restart_failure_errno);"
)
assert sysctl_errno_restore_pos < sysctl_refresh.rindex("returnrestart_status;")
assert "test_system_control_passthrough_errno_survives_fastpath_refresh();" in WAN_TEST

wait_ppp = compact(body(WAN_SOURCE, "wait_ppp_up(char *ppp_ifname, int unit)"))
assert "failure_status = (interface_status < 0 && errno != 0) ?" in wait_ppp
assert "return failure_status;" in wait_ppp
assert "socket_status = errno ? errno : EIO;" in wait_ppp
assert "return socket_status;" in wait_ppp
assert "return route_status ? route_status : EIO;" in wait_ppp
ping_command = 'eval("ping", "-c1", ppp_gate);'
assert ping_command in wait_ppp, "PPP peer probe must use argv, not a formatted shell command"
assert 'doSystem("ping -c1 %s", ppp_gate)' not in wait_ppp
assert "return 0;" in wait_ppp[wait_ppp.index(ping_command):]
ppp_branch_start = wan_start.index("char *proto_desc, *ppp_ifname = IFNAME_PPP;")
ipoe_branch_start = wan_start.index("else if (wan_proto == IPV4_WAN_PROTO_IPOE_DHCP", ppp_branch_start)
ppp_branch = wan_start[ppp_branch_start:ipoe_branch_start]
ppp_branch_tokens = compact_tokens(ppp_branch)
apcli_wait_call = compact_tokens(
    "vlan_result = wan_apcli_wait_status_if_needed(wan_ifname);"
)
assert pppoe_manual_mode_call in ppp_branch_tokens
assert ppp_branch_tokens.index(pppoe_manual_mode_call) < ppp_branch_tokens.index(
    apcli_wait_call
), "invalid PPPoE manual mode must be rejected before PPP underlay setup"
for operation in (
    "vlan_result = check_upnp_wanif_changed(ppp_ifname);",
    "vlan_result = launch_wan_pppd(unit, wan_proto, wan_ifname);",
    "vlan_result = wait_ppp_up(ppp_ifname, unit);",
):
    operation_pos = ppp_branch.index(operation)
    next_continue = ppp_branch.index("continue;", operation_pos)
    failure_path = ppp_branch[operation_pos:next_continue]
    assert "wan_start_status = rc_first_service_start_status" in failure_path, (
        operation + " failures must reach the WAN startup result"
    )
usb_ras_start = wan_start.index("char *ppp_ifname = IFNAME_RAS;")
usb_ras_end = wan_start.index(
    "/* Rebuild required firewall policy before exposing the RAS client. */",
    usb_ras_start,
)
usb_ras_branch = wan_start[usb_ras_start:usb_ras_end]
usb_ras_branch_tokens = compact_tokens(usb_ras_branch)
assert pppoe_manual_mode_call in usb_ras_branch_tokens
assert usb_ras_branch_tokens.index(pppoe_manual_mode_call) < usb_ras_branch_tokens.index(
    apcli_wait_call
), "invalid PPPoE manual mode must be rejected before USB RAS underlay setup"
usb_wanx_error = usb_ras_branch.index("if (wanx_status != 0)")
usb_wanx_abort = usb_ras_branch.index(
    "if (modem_wan_start_ppp_physical_failure_is_fatal(i_pppoe, wanx_status))", usb_wanx_error
)
assert usb_wanx_error < usb_wanx_abort
usb_wanx_capture = re.search(
    r"wan_start_status\s*=\s*rc_first_service_start_status\s*\(\s*wan_start_status\s*,\s*wanx_status\s*\)\s*;",
    usb_ras_branch[usb_wanx_error:usb_wanx_abort],
)
assert usb_wanx_capture, "USB RAS physical WAN setup failures must reach start_wan() status"
usb_wanx_abort_end = usb_ras_branch.index("continue;", usb_wanx_abort)
usb_wanx_abort_body = usb_ras_branch[usb_wanx_abort:usb_wanx_abort_end]
assert "restore_wan_after_firewall_failure" in usb_wanx_abort_body
assert "aborting USB modem RAS startup" in usb_wanx_abort_body
assert usb_wanx_abort_end > usb_wanx_abort
assert "launch_wan_modem_ras(unit)" not in usb_wanx_abort_body

assert "modem_wan_start_ppp_physical_failure_is_fatal" in POLICY_SOURCE
assert "test_ppp_physical_failure_policy_truth_table" in WAN_TEST
assert "test_ras_pppoe_physical_setup_error_survives_ras_launch" in WAN_TEST
assert "test_ras_tunnel_physical_setup_error_aborts_before_ras_launch" in WAN_TEST
wanx = compact(body(WAN_SOURCE, "launch_wanx(char *man_ifname, int unit, int wait_dhcpc, int use_zcip,\n\t    const struct wan_ipv4_startup_snapshot *startup_snapshot)"))

static_man_validation = "if (!dhcp_wan_manual_endpoint_tuple_is_valid(man_addr, man_mask))"
assert static_man_validation in wanx, "static MAN must reject malformed IPv4 address/netmask"
man_invalid_pos = wanx.index(static_man_validation)
man_subnet_pos = wanx.index("else if (is_same_subnet2(man_addr, lan_addr, man_mask, lan_mask))")
man_mtu_pos = wanx.index("mtu_status = set_interface_mtu(man_ifname, man_mtu);")
man_address_pos = wanx.index("address_status = ifconfig(man_ifname, IFUP, man_addr, man_mask);")
assert man_invalid_pos < man_subnet_pos < man_mtu_pos < man_address_pos
man_invalid_path = wanx[man_invalid_pos:man_subnet_pos]
assert "man_err = 1;" in man_invalid_path
assert "launch_status = EINVAL;" in man_invalid_path
assert "invalid static WAN IPv4 address or netmask" in man_invalid_path
assert 'logmessage(LOGNAME, "MAN interface %s MTU setup incomplete (status=%d)"' in wanx
assert "if (mtu_status != 0)" in wanx

# Static MAN setup uses raw -1/errno helpers. Capture each cause before its
# diagnostic, NVRAM publication, and the later IPv6 status probes.
man_mtu_call = "errno = 0; mtu_status = set_interface_mtu(man_ifname, man_mtu);"
man_mtu_capture = (
    "launch_failure_errno = rc_service_start_first_negative_errno( "
    "launch_status, launch_failure_errno, mtu_status, errno);"
)
man_mtu_call_pos = wanx.index(man_mtu_call)
man_mtu_capture_pos = wanx.index(man_mtu_capture, man_mtu_call_pos)
man_mtu_diagnostic_pos = wanx.index(
    'logmessage(LOGNAME, "MAN interface %s MTU setup incomplete',
    man_mtu_capture_pos,
)
man_address_call = "errno = 0; address_status = ifconfig(man_ifname, IFUP, man_addr, man_mask);"
man_address_capture = (
    "launch_failure_errno = rc_service_start_first_negative_errno( "
    "launch_status, launch_failure_errno, address_status, errno);"
)
man_address_call_pos = wanx.index(man_address_call, man_mtu_diagnostic_pos)
man_address_capture_pos = wanx.index(man_address_capture, man_address_call_pos)
man_address_diagnostic_pos = wanx.index(
    'logmessage(LOGNAME, "failed to configure static WAN address',
    man_address_capture_pos,
)
man_ipv6_followup_pos = wanx.index(
    "errno = 0; ipv6_type_status = is_wan_ipv6_type_sit_status(&ipv6_is_sit);",
    man_address_capture_pos,
)
man_wanx_restore = wanx.index(
    "if (launch_status < 0 && launch_failure_errno > 0) "
    "rc_service_lifecycle_restore_errno(launch_failure_errno);"
)
man_wanx_return = wanx.index("return launch_status;", man_wanx_restore)
assert (
    man_mtu_call_pos < man_mtu_capture_pos < man_mtu_diagnostic_pos
    < man_address_call_pos < man_address_capture_pos < man_address_diagnostic_pos
    < man_ipv6_followup_pos < man_wanx_restore < man_wanx_return
), "static MAN MTU/address errno must be captured before diagnostics and IPv6 follow-up"
assert "test_wanx_static_man_errno_survives_diagnostics_and_ipv6_followup" in WAN_TEST
assert "test_wanx_static_man_errno_survives_diagnostics_and_ipv6_followup();" in WAN_TEST
wanx_error_pos = ppp_branch.index("if (wanx_status != 0)")
wanx_abort_pos = ppp_branch.index("if (modem_wan_start_ppp_physical_failure_is_fatal(i_pppoe, wanx_status))")
wanx_capture = re.search(
    r"wan_start_status\s*=\s*rc_first_service_start_status\s*\(\s*wan_start_status\s*,\s*wanx_status\s*\)\s*;",
    ppp_branch[wanx_error_pos:wanx_abort_pos],
)
assert wanx_capture, "configured PPPoE MAN failures must reach the WAN startup result"
assert "WAN physical interface setup incomplete" in ppp_branch[wanx_error_pos:wanx_abort_pos]
assert "test_manual_pppoe_physical_setup_failure_is_reported_without_blocking_pppd" in WAN_TEST
assert ppp_branch.index("vlan_result = launch_wan_pppd(unit, wan_proto, wan_ifname);", wanx_abort_pos) > wanx_abort_pos

ipoe_end = wan_start.index("return wan_start_status;", ipoe_branch_start)
ipoe_branch = wan_start[ipoe_branch_start:ipoe_end]
ipoe_compact = "".join(ipoe_branch.split())
upnp_reload_call = "wan_upnp_status=route_status_static_wan_upnp_start_allowed(wan_err,wan_route_status)?update_upnp():update_upnp_no_start();"
assert upnp_reload_call in ipoe_compact
assert "wan_up_status==0?update_upnp():update_upnp_no_start();" not in ipoe_compact
assert "route_status_static_wan_upnp_start_allowed" in ROUTE_STATUS_POLICY_SOURCE
assert "test_static_wan_upnp_start_uses_core_route_status_only" in ROUTE_STATUS_TEST
upnp_reload_pos = ipoe_branch.index("wan_upnp_status = route_status_static_wan_upnp_start_allowed(")
ipoe_route_call = "wan_up_status = wan_up_internal_with_route_status("
ipoe_route_flag = "if (route_status_static_wan_error(wan_err, wan_route_status))"
ipoe_route_marker = "vlan_result = set_wan_unit_error_status(unit, wan_err);"
ipoe_route_call_pos = ipoe_branch.index(ipoe_route_call)
ipoe_route_flag_pos = ipoe_branch.index(ipoe_route_flag, ipoe_route_call_pos)
ipoe_route_marker_pos = ipoe_branch.index(ipoe_route_marker, ipoe_route_flag_pos)
assert "&wan_route_status" in ipoe_branch[ipoe_route_call_pos:ipoe_route_flag_pos]
assert ipoe_route_call_pos < ipoe_route_flag_pos < ipoe_route_marker_pos < upnp_reload_pos
upnp_failure_pos = ipoe_branch.index("if (wan_upnp_status != 0)", upnp_reload_pos)
upnp_log_pos = ipoe_branch.index("UPnP update incomplete after WAN startup", upnp_failure_pos)
upnp_status_match = re.search(
    r"wan_start_status\s*=\s*rc_first_service_start_status\s*\(\s*wan_start_status\s*,\s*wan_upnp_status\s*\)\s*;",
    ipoe_branch[upnp_failure_pos:upnp_log_pos],
)
assert upnp_status_match, "static IPoE UPnP reload failure must reach the WAN start result"
assert upnp_failure_pos < upnp_failure_pos + upnp_status_match.start() < upnp_log_pos
migration_pos = ipoe_branch.index("vlan_result = check_upnp_wanif_changed(wan_ifname);")
migration_end = ipoe_branch.index("continue;", migration_pos)
assert "wan_start_status = rc_first_service_start_status" in ipoe_branch[migration_pos:migration_end]
static_config_start = ipoe_branch.index("if (wan_proto == IPV4_WAN_PROTO_IPOE_STATIC)")
static_config_end = ipoe_branch.index('set_wan_unit_error_status(unit, wan_err);', static_config_start)
static_config = compact(ipoe_branch[static_config_start:static_config_end])
snapshot_call = static_config.index("snapshot_status = wan_static_ipv4_snapshot(")
assert "char wan_addr[16], wan_mask[16], lan_addr[16], lan_mask[16];" in static_config
assert "nvram_safe_get(" not in static_config and "get_wan_unit_value(" not in static_config
assert "if (snapshot_status != 0)" in static_config
assert static_config.index("wan_start_status, snapshot_status);") < static_config.index("if (!dhcp_lease_ipv4_host_is_valid(wan_addr, wan_mask))")
invalid_config = "if (!dhcp_lease_ipv4_host_is_valid(wan_addr, wan_mask))"
assert invalid_config in static_config and snapshot_call < static_config.index(invalid_config), (
    "static WAN IPoE must take a checked coherent NVRAM snapshot before validating or configuring addresses"
)
snapshot_start = WAN_SOURCE.index("wan_static_ipv4_snapshot(")
snapshot_signature = WAN_SOURCE[snapshot_start:WAN_SOURCE.index("{", snapshot_start)]
assert "const char *wan_addr_suffix" in snapshot_signature
assert "const char *wan_mask_suffix" in snapshot_signature
assert "int *man_mtu" in snapshot_signature
snapshot_helper = "".join(body(WAN_SOURCE, "wan_static_ipv4_snapshot(").split())
assert '"wan%d_%s",unit,wan_addr_suffix' in snapshot_helper
assert '"wan%d_%s",unit,wan_mask_suffix' in snapshot_helper
assert '"wan%d_man_mtu",unit' in snapshot_helper
assert "fields[7].destination=man_mtu_text;" in snapshot_helper
assert "rc_wan_nvram_parse_snapshot_int_field(fields,field_count,7,man_mtu)" in snapshot_helper
launch_wanx = "".join(body(WAN_SOURCE, "launch_wanx(").split())

# launch_wanx is itself a multi-stage boundary: DHCP/ZCIP failure errno must
# be saved before IPv6 probes and their diagnostics, then restored before the
# outer WAN-start caller observes the negative result.
wanx_dhcp_call = "errno=0;launch_status=start_udhcpc_wan(man_ifname,unit,wait_dhcpc);"
wanx_dhcp_capture = (
    "launch_failure_errno=rc_service_start_first_negative_errno(0,0,launch_status,errno);"
)
wanx_dhcp_pos = launch_wanx.index(wanx_dhcp_call)
wanx_dhcp_capture_pos = launch_wanx.index(wanx_dhcp_capture, wanx_dhcp_pos)
wanx_zcip_call = "errno=0;launch_status=start_zcip_wan(man_ifname);"
wanx_zcip_pos = launch_wanx.index(wanx_zcip_call, wanx_dhcp_capture_pos)
wanx_zcip_capture_pos = launch_wanx.index(wanx_dhcp_capture, wanx_zcip_pos)
wanx_ipv6_type_call = "errno=0;ipv6_type_status=is_wan_ipv6_type_sit_status(&ipv6_is_sit);"
wanx_ipv6_type_pos = launch_wanx.index(wanx_ipv6_type_call, wanx_zcip_capture_pos)
wanx_ipv6_probe_capture = (
    "launch_failure_errno=rc_service_start_first_negative_errno("
    "launch_status,launch_failure_errno,ipv6_type_status,errno);"
)
wanx_ipv6_type_capture_pos = launch_wanx.index(
    wanx_ipv6_probe_capture, wanx_ipv6_type_pos
)
wanx_ipv6_if_call = "errno=0;ipv6_if_status=is_wan_ipv6_if_ppp_status(&ipv6_is_ppp);"
wanx_ipv6_if_pos = launch_wanx.index(wanx_ipv6_if_call, wanx_ipv6_type_capture_pos)
wanx_ipv6_if_capture = (
    "launch_failure_errno=rc_service_start_first_negative_errno("
    "launch_status,launch_failure_errno,ipv6_if_status,errno);"
)
wanx_ipv6_if_capture_pos = launch_wanx.index(
    wanx_ipv6_if_capture, wanx_ipv6_if_pos
)
wanx_ipv6_up_call = "errno=0;ipv6_status=wan6_up(man_ifname,unit);"
wanx_ipv6_up_capture = (
    "launch_failure_errno=rc_service_start_first_negative_errno("
    "launch_status,launch_failure_errno,ipv6_status,errno);"
)
# The disabled-SIT cleanup is before the PPP-interface selector; the
# native physical-interface activation is after that selector.
wanx_ipv6_cleanup_call_pos = launch_wanx.index(
    wanx_ipv6_up_call, wanx_ipv6_type_capture_pos
)
wanx_ipv6_cleanup_capture_pos = launch_wanx.index(
    wanx_ipv6_up_capture, wanx_ipv6_cleanup_call_pos
)
wanx_ipv6_up_call_pos = launch_wanx.index(
    wanx_ipv6_up_call, wanx_ipv6_if_capture_pos
)
wanx_ipv6_up_capture_pos = launch_wanx.index(
    wanx_ipv6_up_capture, wanx_ipv6_up_call_pos
)
wanx_ipv6_up_positions = [
    (wanx_ipv6_cleanup_call_pos, wanx_ipv6_cleanup_capture_pos),
    (wanx_ipv6_up_call_pos, wanx_ipv6_up_capture_pos),
]
wanx_restore = launch_wanx.index(
    "if(launch_status<0&&launch_failure_errno>0)"
    "rc_service_lifecycle_restore_errno(launch_failure_errno);"
)
wanx_return = launch_wanx.index("returnlaunch_status;", wanx_restore)
assert (
    wanx_dhcp_pos < wanx_dhcp_capture_pos
    < wanx_zcip_pos < wanx_zcip_capture_pos
    < wanx_ipv6_type_pos < wanx_ipv6_type_capture_pos
    < wanx_ipv6_up_positions[0][0] < wanx_ipv6_up_positions[0][1]
    < wanx_ipv6_if_pos < wanx_ipv6_if_capture_pos
    < wanx_ipv6_up_positions[1][0] < wanx_ipv6_up_positions[1][1]
    < wanx_restore < wanx_return
), "WANX must retain the first negative DHCP/ZCIP/IPv6 errno through follow-up diagnostics"
assert "test_wanx_dhcp_errno_survives_ipv6_followup" in WAN_TEST
assert "test_wanx_dhcp_errno_survives_ipv6_followup();" in WAN_TEST

man_up = "".join(body(WAN_SOURCE, "man_up_internal_with_route_status(").split())
man_up_igmp_sequence = (
    "errno=0;route_status=start_igmpproxy(man_ifname);"
    "negative_failure_errno=rc_service_start_first_negative_errno("
    "status,negative_failure_errno,route_status,errno);"
)
assert man_up_igmp_sequence in man_up, (
    "MAN startup must snapshot a negative IGMP-proxy lifecycle errno immediately"
)
assert (
    "if(status<0&&negative_failure_errno>0)"
    "rc_service_lifecycle_restore_errno(negative_failure_errno);" in man_up
), "MAN route diagnostics must restore the first negative errno before returning"

# start_igmpproxy() can return -1 when releasing its lifecycle lock fails;
# its finish helper deliberately leaves that release errno for the caller.
iptv_lock_finish = "".join(
    body(NET_SOURCE, "net_iptv_proxy_lifecycle_lock_finish(").split()
)
assert "if(status==0)" in iptv_lock_finish
assert "errno=release_errno;return-1;" in iptv_lock_finish
igmp_start = "".join(body(NET_SOURCE, "start_igmpproxy(char *wan_ifname)").split())
assert "returnnet_iptv_proxy_lifecycle_lock_finish(" in igmp_start

wanx_man_sequence = (
    "errno=0;route_status=man_up_internal(man_ifname,unit,1,&gateway_route_status);"
    "launch_failure_errno=rc_service_start_first_negative_errno("
    "launch_status,launch_failure_errno,route_status,errno);"
)
assert wanx_man_sequence in launch_wanx, (
    "launch_wanx must capture MAN startup errno before its error log and NVRAM/IPv6 follow-up"
)
assert "test_wanx_static_man_multicast_lock_errno_survives_nested_diagnostics" in WAN_TEST
assert "test_wanx_static_man_multicast_lock_errno_survives_nested_diagnostics();" in WAN_TEST

man_snapshot_call = 'snapshot_status=wan_static_ipv4_snapshot(unit,"man_ipaddr","man_netmask",'
assert man_snapshot_call in launch_wanx
assert "charman_addr_storage[16],man_mask_storage[16],lan_addr[16],lan_mask[16];" in launch_wanx
assert "lan_mask,sizeof(lan_mask),&man_mtu);" in launch_wanx
assert 'get_wan_unit_value_int_status(unit,"man_mtu",&man_mtu)' not in launch_wanx
assert "if(snapshot_status!=0)" in launch_wanx
assert launch_wanx.index(man_snapshot_call) < launch_wanx.index("if(snapshot_status!=0)") < launch_wanx.index("if(!dhcp_wan_manual_endpoint_address_is_valid(man_addr))")
assert "get_wan_unit_value(unit,\"man_ipaddr\")" not in launch_wanx
assert "get_wan_unit_value(unit,\"man_netmask\")" not in launch_wanx
assert "nvram_safe_get(\"lan_ipaddr\")" not in launch_wanx
assert "nvram_safe_get(\"lan_netmask\")" not in launch_wanx
invalid_config_start = static_config.index(invalid_config)
subnet_conflict_start = static_config.index("else if (is_same_subnet2(wan_addr, lan_addr, wan_mask, lan_mask))")
assert invalid_config_start < subnet_conflict_start
invalid_config_path = static_config[invalid_config_start:subnet_conflict_start]
assert "wan_err = 1;" in invalid_config_path
assert re.search(
    r"wan_start_status\s*=\s*rc_first_service_start_status\s*\(\s*wan_start_status\s*,\s*EINVAL\s*\)\s*;",
    invalid_config_path,
), "invalid static WAN config must not be reported as successful startup"
assert "mtu_status = set_interface_mtu(wan_ifname, wan_mtu);" in static_config
assert 'logmessage(LOGNAME, "static WAN interface %s MTU setup failed (status=%d); skipping address and route setup"' in static_config
assert static_config.index("mtu_status = set_interface_mtu(wan_ifname, wan_mtu);") > subnet_conflict_start
assert static_config.index("mtu_status = set_interface_mtu(wan_ifname, wan_mtu);") < static_config.index("address_status = ifconfig(wan_ifname, IFUP, wan_addr, wan_mask);")

wan_dhcp_bound = compact(body(WAN_SOURCE, "udhcpc_bound(char *wan_ifname, int is_renew_mode)"))
assert "mtu_status = set_interface_mtu(wan_ifname, dhcp_mtu);" in wan_dhcp_bound
assert 'logmessage(log_prefix, "%s (%s) MTU setup incomplete (status=%d)"' in wan_dhcp_bound
wan_mtu_failure_end = "/* Log the gateway selected from this callback's validated lease snapshot. */"
wan_mtu_failure_start = wan_dhcp_bound.index("if (mtu_status != 0)")
wan_mtu_failure = wan_dhcp_bound[wan_mtu_failure_start:wan_dhcp_bound.index(wan_mtu_failure_end, wan_mtu_failure_start)]
assert "i_err =" not in wan_mtu_failure and "route_setup_status =" not in wan_mtu_failure and "return " not in wan_mtu_failure

iptv_dhcp_bound = compact(body(WAN_SOURCE, "udhcpc_viptv_bound(char *man_ifname, int is_renew_mode)"))
assert "int interface_status, rollback_status, route_setup_status, mtu_status;" in iptv_dhcp_bound
assert "mtu_status = set_interface_mtu(man_ifname, dhcp_mtu);" in iptv_dhcp_bound
assert 'logmessage(log_prefix, "%s (%s) MTU setup incomplete (status=%d)"' in iptv_dhcp_bound
iptv_mtu_failure = iptv_dhcp_bound[iptv_dhcp_bound.index("if (mtu_status != 0)"):iptv_dhcp_bound.index("logmessage(log_prefix,", iptv_dhcp_bound.index("if (mtu_status != 0)"))]
assert "i_err =" not in iptv_mtu_failure and "route_setup_status =" not in iptv_mtu_failure and "return " not in iptv_mtu_failure

address_pos = ipoe_branch.index("if (address_status != 0)")
address_end = ipoe_branch.index("/* Rebuild required firewall policy before EAPOL, DHCP or route activation. */", address_pos)
assert "wan_start_status = rc_first_service_start_status" in ipoe_branch[address_pos:address_end]
auth_pos = ipoe_branch.index("if (auth_status != 0)")
auth_end = ipoe_branch.index("/* We are done configuration */", auth_pos)
assert "wan_start_status = rc_first_service_start_status" in ipoe_branch[auth_pos:auth_end]
dhcp_pos = ipoe_branch.index("if (dhcp_status != 0)")
dhcp_end = ipoe_branch.index('set_wan_unit_error_status(unit, wan_err);', dhcp_pos)
assert "wan_start_status = rc_first_service_start_status" in ipoe_branch[dhcp_pos:dhcp_end]

aggregate_pattern = r"wan_start_status\s*=\s*rc_first_service_start_status\s*\(\s*wan_start_status\s*,\s*vlan_result\s*\)\s*;"
aggregate_matches = list(re.finditer(aggregate_pattern, wan_start))
# The coherent startup tuple now contributes its NVRAM status directly
# before the existing set_wan_unit_error_status() aggregation. All remaining
# WISP, PPP rollback, interface and route publication failures still aggregate
# their vlan_result independently.
snapshot_read_at = wan_start.index("wan_ipv4_startup_snapshot_read(0, &startup_snapshot)")
snapshot_error_at = wan_start.index("if (nvram_status != 0)", snapshot_read_at)
snapshot_continue_at = wan_start.index("continue;", snapshot_error_at)
snapshot_error_block = wan_start[snapshot_error_at:snapshot_continue_at]
assert "wan_start_status = rc_first_service_start_status( wan_start_status, nvram_status);" in snapshot_error_block
assert "vlan_result = set_wan_unit_error_status(unit, 1);" in snapshot_error_block
assert "wan_start_status = rc_first_service_start_status( wan_start_status, vlan_result);" in snapshot_error_block
assert snapshot_read_at < snapshot_error_at < snapshot_continue_at
# The coherent startup tuple now includes modem ownership and transport
# as well as PPPoE idle time. Moving both modem reads ahead of interface
# side effects removed their two former vlan_result error aggregations.
assert len(aggregate_matches) == 53

# Each checked protocol/interface pair publication failure retains both
# results: the failed NVRAM write and the physical-WAN recovery attempt.
normalized_wan_start = " ".join(wan_start.split())
for identity_marker, diagnostic in (
    ('vlan_result = rc_wan_nvram_publish_runtime_identity( set_wan_unit_value_status_callback, &unit, "RAS Modem", ppp_ifname);',
     "cannot publish active WAN interface"),
    ('vlan_result = rc_wan_nvram_publish_runtime_identity( set_wan_unit_value_status_callback, &unit, proto_desc, ppp_ifname);',
     "cannot publish active WAN interface"),
    ('vlan_result = rc_wan_nvram_publish_runtime_identity( set_wan_unit_value_status_callback, &unit, "IPoE", wan_ifname);',
     "cannot publish active WAN interface"),
):
    identity_at = normalized_wan_start.index(identity_marker)
    failure_at = normalized_wan_start.index(
        "if (vlan_result != 0)", identity_at + len(identity_marker)
    )
    restore_at = normalized_wan_start.index(
        "vlan_result = restore_wan_after_firewall_failure(unit, wan_ifname);",
        failure_at,
    )
    continue_at = normalized_wan_start.index("continue;", restore_at)
    failure_path = normalized_wan_start[failure_at:continue_at]
    assert len(re.findall(aggregate_pattern, failure_path)) == 2
    assert diagnostic in failure_path
    assert identity_at < failure_at < restore_at < continue_at


# The RAS firewall rebuild, failed-rebuild recovery, and PPP launch recovery
# each contribute status.
ras_launch_start = wan_start.index("char *ppp_ifname = IFNAME_RAS;")
ras_launch_end = wan_start.index("vlan_result = launch_wan_modem_ras(unit);", ras_launch_start)
ras_branch = wan_start[ras_launch_start:ras_launch_end]
ras_firewall_start = ras_branch.index("vlan_result = start_firewall_ex();")
assert re.search(aggregate_pattern, ras_branch[ras_firewall_start:]), "RAS firewall failure must reach modem startup status"
ras_migration = "vlan_result = check_upnp_wanif_changed(ppp_ifname);"
assert ras_migration in wan_start
ras_migration_start = wan_start.index(ras_migration)
assert re.search(aggregate_pattern, wan_start[ras_migration_start:]), "RAS migration failure must be retained"
ras_launch_start = wan_start.index("char *ppp_ifname = IFNAME_RAS;")
ras_launch_end = wan_start.index("vlan_result = launch_wan_modem_ras(unit);", ras_launch_start)
ras_branch = wan_start[ras_launch_start:ras_launch_end]
ras_wanx_pattern = r"wan_start_status\s*=\s*rc_first_service_start_status\s*\(\s*wan_start_status\s*,\s*wanx_status\s*\)\s*;"
ras_wanx_match = re.search(ras_wanx_pattern, ras_branch)
assert ras_wanx_match, "RAS physical WAN setup failure must reach modem startup status"
assert ras_branch.index("if (wanx_status != 0)") < ras_wanx_match.start()
ras_launch_call = "vlan_result = launch_wan_modem_ras(unit);"
ras_launch_pos = wan_start.index(ras_launch_call)
ras_launch_failure_pos = wan_start.index("if (vlan_result != 0)", ras_launch_pos)
ras_restore_call = "vlan_result = restore_wan_after_firewall_failure(unit, wan_ifname);"
ras_restore_pos = wan_start.index(ras_restore_call, ras_launch_failure_pos)
assert re.search(aggregate_pattern, wan_start[ras_launch_pos:ras_launch_failure_pos]), (
    "RAS PPP launch failure must be recorded before rollback status replaces vlan_result"
)
assert ras_restore_pos > ras_launch_failure_pos
assert re.search(aggregate_pattern, wan_start[ras_restore_pos:]), (
    "RAS rollback/recovery result must also reach WAN startup status"
)
assert wan_start.index("WAN recovery after USB modem RAS launch failure incomplete", ras_restore_pos) > ras_restore_pos
eapol_start = wan_start.index("if (auth_status != 0)")
eapol_end = wan_start.index("/* We are done configuration */", eapol_start)
assert "modem_start_status" not in wan_start
assert wan_start.index("set_passthrough_pppoe(1)") < wan_start.rindex("return wan_start_status;")

l2tp_start_merge = compact(
    body(WAN_SOURCE, "merge_l2tp_server_start_status(int wan_status")
)
assert re.search(
    r'get_nvram_match_checked_status\s*\(\s*"l2tp_srv_t"\s*,\s*"1"\s*,\s*&l2tp_enabled\s*\)',
    l2tp_start_merge,
), "L2TP server selector must use the checked NVRAM reader"
assert "route_status_l2tp_server_start_allowed(" in l2tp_start_merge
assert "remote_service_status, l2tp_config_status, l2tp_enabled" in l2tp_start_merge
assert "xl2tp_status = safe_start_xl2tpd();" in l2tp_start_merge
assert "route_status_l2tp_server_start_requested(" not in l2tp_start_merge
assert "route_status_l2tp_server_start_result(" in l2tp_start_merge
assert "cannot read L2TP server enable setting after WAN start" in l2tp_start_merge
assert "L2TP server startup skipped because WAN route readiness was not verified" in l2tp_start_merge
assert l2tp_start_merge.index("get_nvram_match_checked_status(") < l2tp_start_merge.index("route_status_l2tp_server_start_allowed(") < l2tp_start_merge.index("safe_start_xl2tpd()")
assert 'nvram_match("l2tp_srv_t", "1")' not in l2tp_start_merge
assert "test_l2tp_server_start_selector_failure_is_fail_closed" in ROUTE_STATUS_TEST

# PPP control commands are fixed argv vectors; avoid an unnecessary shell layer.
assert not re.search(r"\b(?:system|doSystem)\s*\(", PPP_SOURCE), "PPP source must not call shell execution APIs"
rpl2tp_start = compact(body(PPP_SOURCE, "start_rpl2tp(int unit)"))
assert 'status = eval("/usr/sbin/l2tp-control", "start-session 0.0.0.0");' in rpl2tp_start
assert "if (status != 0)" in rpl2tp_start
ppp_launch = compact(body(PPP_SOURCE, "launch_wan_pppd_locked(int unit, int wan_proto,"))
assert 'launch_status = eval("/usr/bin/mwan.sh", "--rc-lifecycle-locked", callback_generation_text, ipv6cp_enabled ? "1" : "0");' in ppp_launch
assert 'fprintf(fp, "ipparam %s\\n", callback_generation_text)' in ppp_launch
assert "if (launch_status != 0)" in ppp_launch

route_flush = compact(body(NET_SOURCE, "clear_if_route4(char *ifname)"))
route_errno_clear = route_flush.index("errno = 0;")
route_eval = route_flush.index('command_status = eval("ip", "route", "flush", "dev", ifname, "scope", "global");')
route_normalize = route_flush.index("return rc_service_eval_failure_errno(command_status, errno);")
assert route_errno_clear < route_eval < route_normalize
assert "return eval(" not in route_flush
assert "doSystem" not in route_flush

route_cache_flush = compact(body(NET_SOURCE, "flush_route_caches(void)"))
cache_errno_clear = route_cache_flush.index("errno = 0;")
cache_eval = route_cache_flush.index('command_status = eval("ip", "route", "flush", "cache");')
cache_normalize = route_cache_flush.index("return rc_service_eval_failure_errno(command_status, errno);")
assert cache_errno_clear < cache_eval < cache_normalize
assert "return eval(" not in route_cache_flush
assert "int flush_route_caches(void);" in HEADER

assert "int clear_if_route4(char *ifname);" in HEADER
route_policy = compact(ROUTE_FLUSH_POLICY_SOURCE)
assert "rc_first_service_start_status(first_status, status)" in route_policy
assert "if (!ifnames[i] || !ifnames[i][0])" in route_policy
assert "test_all_interfaces_are_attempted_and_first_error_is_preserved" in ROUTE_FLUSH_POLICY_TEST
assert "test_invalid_interface_does_not_skip_other_cleanup" in ROUTE_FLUSH_POLICY_TEST
full_restart_routes = compact(body(WAN_SOURCE, "full_restart_wan_with_start_status(int *remote_service_status_out)"))
route_select = compact(body(ROUTE_FLUSH_POLICY_SOURCE, "rc_wan_route_flush_select_interfaces("))
assert "optional_ifname && optional_ifname[0]" in route_select
assert "!required_ifname || !required_ifname[0]" in route_select
assert "capacity < 2" in route_select and "return ENOSPC;" in route_select
assert "test_empty_optional_interface_selects_only_required_bridge" in ROUTE_FLUSH_POLICY_TEST
assert "test_manual_interface_and_bridge_are_both_selected_in_order" in ROUTE_FLUSH_POLICY_TEST
assert "test_route_interface_selection_rejects_missing_bridge_and_small_buffer" in ROUTE_FLUSH_POLICY_TEST
route_apply_pos = full_restart_routes.index("route_flush_status = rc_wan_route_flush_and_cache_apply(")
route_apply_end = full_restart_routes.index("flush_route_caches);", route_apply_pos)
route_gate_pos = full_restart_routes.index("if (route_flush_status != 0)")
route_select_pos = full_restart_routes.index("rc_wan_route_flush_select_interfaces(")
route_stop_pos = full_restart_routes.index("status = stop_wan();")
assert route_select_pos < route_stop_pos < route_apply_pos < route_apply_end < route_gate_pos < full_restart_routes.index("phy_clear_mac_table()")
assert "route_ifnames, route_ifname_count, clear_if_route4, flush_route_caches);" in full_restart_routes
assert "route_ifnames, 2, clear_if_route4, flush_route_caches);" not in full_restart_routes
assert "interface routes or the global route cache could not be flushed" in full_restart_routes
route_restore_pos = full_restart_routes.index(
    "status = rc_wan_restore_lan_routes_after_failed_step(", route_gate_pos)
route_restore_check = full_restart_routes.index(
    "if (static_lan_route_status != 0)", route_restore_pos)
route_restore_return = full_restart_routes.index(
    "return wan_start_abort_with_error_state(status);", route_restore_check)
assert route_gate_pos < route_restore_pos < route_restore_check < route_restore_return < full_restart_routes.index("phy_clear_mac_table()")
assert "static LAN route restoration also failed after interface route flush error" in full_restart_routes[route_restore_check:route_restore_return]
assert "test_failed_route_flush_restores_lan_routes_and_preserves_first_error" in ROUTE_FLUSH_POLICY_TEST
for call, diagnostic in (
    ("stop_wan()", "services did not stop (status=%d)"),
    ("disassembly_bridges_wan()", "WAN bridge teardown failed (status=%d)"),
    ("config_soft_bridge_lan(switch_bridge_mode)", "LAN bridge VLAN setup failed (status=%d)"),
):
    capture = full_restart_routes.index(f"status = {call};")
    gate = full_restart_routes.index("if (status != 0)", capture)
    log = full_restart_routes.index(diagnostic, gate)
    if call == "stop_wan()":
        returned = full_restart_routes.index("return status;", log)
    else:
        returned = full_restart_routes.index(
            "return wan_start_abort_with_error_state(status);", log)
    assert capture < gate < log < returned, call
cache_policy = compact(body(ROUTE_FLUSH_POLICY_SOURCE, "rc_wan_route_flush_and_cache_apply("))
assert "rc_wan_route_flush_apply(ifnames, count, flush)" in cache_policy
assert "flush_cache ? flush_cache() : EINVAL" in cache_policy
assert "rc_first_service_start_status(first_status, cache_status)" in cache_policy
assert "test_global_cache_flush_is_attempted_and_errors_are_preserved" in ROUTE_FLUSH_POLICY_TEST
# LAN IPv6 reload preserves the previous configured address on clear/add failure.
reload_policy = compact(LAN_ADDR6_RELOAD_POLICY_SOURCE)
reload_apply = compact(body(
    LAN_ADDR6_RELOAD_POLICY_SOURCE, "rc_lan_addr6_reload_apply_with_recovery("))
reload_snapshot = compact(body(
    LAN_ADDR6_RELOAD_POLICY_SOURCE, "rc_lan_addr6_reload_from_snapshot_with_recovery("))
assert "if (!clear_address || (has_address && (!add_address || !restore_address))) return EINVAL;" in reload_apply
assert "status = clear_address();" in reload_apply
assert "if (status != 0)" in reload_apply
assert "recovery_status = restore_address(context);" in reload_apply
assert "status = add_address(context);" in reload_apply
assert "if (read_status != 0) return read_status;" in reload_snapshot
assert "rc_lan_addr6_reload_apply_with_recovery(" in reload_snapshot
reload_lan = compact(body(NET_LAN6_SOURCE, "reload_lan_addr6(void)"))
snapshot_read = reload_lan.index("lan6_read_service_option_snapshot(")
snapshot_disabled = reload_lan.index("status == 0 && ipv6_type == IPV6_DISABLED", snapshot_read)
snapshot_apply = reload_lan.index(
    "rc_lan_addr6_reload_from_snapshot_with_recovery(", snapshot_disabled
)
assert '"lan_addr6"' in reload_lan[snapshot_read:snapshot_disabled]
assert snapshot_read < snapshot_disabled < snapshot_apply
assert "lan6_read_config_value_status(" not in reload_lan
assert "clear_lan_addr6_for_reload" in reload_lan[snapshot_apply:]
assert "add_lan_addr6_for_reload" in reload_lan[snapshot_apply:]
assert "restore_lan_addr6_for_reload" in reload_lan[snapshot_apply:]
snapshot_error = reload_lan.index("if (status != 0)", snapshot_apply)
recovery_log = reload_lan.index("if (recovery_status != 0)", snapshot_error)
snapshot_return = reload_lan.index("return status;", recovery_log)
assert snapshot_read < snapshot_apply < snapshot_error < recovery_log < snapshot_return
assert "configured LAN address recovery after reload failure was incomplete" in reload_lan
assert "test_nvram_read_failure_preserves_live_address_without_clear_or_add" in LAN_ADDR6_RELOAD_POLICY_TEST
clear_reload = compact(body(NET_LAN6_SOURCE, "clear_lan_addr6_for_reload(void)"))
assert "return clear_if_addr6(IFNAME_BR);" in clear_reload
add_reload = compact_tokens(body(NET_LAN6_SOURCE, "add_lan_addr6_for_reload(void *context)"))
assert 'errno=0;command_status=eval("ip","-6","addr","add",lan_addr6,"dev",IFNAME_BR);returnrc_service_eval_failure_errno(command_status,errno);' in add_reload
restore_reload = compact_tokens(body(
    NET_LAN6_SOURCE, "restore_lan_addr6_for_reload(void *context)"))
assert 'errno=0;command_status=eval("ip","-6","addr","replace",lan_addr6,"dev",IFNAME_BR);returnrc_service_eval_failure_errno(command_status,errno);' in restore_reload
assert "doSystem(" not in add_reload and "doSystem(" not in restore_reload
# A malformed configured IPv6 address must never become an empty value:
# the next reload interprets empty as an instruction to flush the live br0 address.
reset_lan = compact(body(NET_LAN6_SOURCE, "reset_lan6_vars(void)"))
reset_conversion = compact(body(
    LAN_ADDR6_RELOAD_POLICY_SOURCE, "rc_lan_addr6_reset_conversion_status("))
reset_parse = reset_lan.index("ipv6_from_string(snapshot.address, &addr6)")
reset_guard = reset_lan.index(
    "rc_lan_addr6_reset_conversion_status( parse_status, address_text_ok, errno)")
reset_error = reset_lan.index("if (status != 0)", reset_guard)
reset_format = reset_lan.index("rc_lan_addr6_format_prefix(", reset_guard)
reset_publish = reset_lan.index('nvram_set_temp("lan_addr6", addr6s)')
reset_return = reset_lan.index("return status;", reset_error)
assert "if (parse_status < 0) return EINVAL;" in reset_conversion
assert "return saved_errno > 0 ? saved_errno : EIO;" in reset_conversion
assert reset_parse < reset_guard < reset_error < reset_format < reset_publish
assert reset_return < reset_publish
for test_name in (
    "test_reset_rejects_invalid_ipv6_text_instead_of_publishing_empty",
    "test_reset_parse_error_is_not_overwritten_by_stale_errno",
    "test_reset_ntop_error_preserves_errno",
    "test_reset_ntop_error_without_errno_uses_eio",
    "test_reset_accepts_valid_ipv6_prefix_zero",
):
    assert test_name in LAN_ADDR6_RELOAD_POLICY_TEST
for test_name in (
    "test_reload_recovery_restores_address_after_clear_failure",
    "test_reload_recovery_restores_address_after_add_failure",
    "test_reload_recovery_error_does_not_replace_primary_error",
    "test_reload_empty_snapshot_never_attempts_address_recovery",
    "test_reload_recovery_requires_restore_callback_before_mutation",
    "test_reload_snapshot_read_error_skips_clear_and_recovery",
    "test_reload_recovery_success_keeps_normal_clear_add_order",
):
    assert test_name in LAN_ADDR6_RELOAD_POLICY_TEST
assert "int reload_lan_addr6(void);" in HEADER
assert "void reload_lan_addr6(void);" not in HEADER
lan_start = compact(body(NET_LAN_SOURCE, "start_lan(int is_ap_mode, int do_wait)"))
assert "operation_status = reload_lan_addr6();" in NET_LAN_SOURCE
lan_reload_call = lan_start.index("operation_status = reload_lan_addr6();")
lan_reload_record = lan_start.index(
    "rc_service_start_record_first_failure(",
    lan_reload_call,
)
lan_reload_diagnostic = lan_start.index(
    "LAN IPv6 address reload failed (status=%d)",
    lan_reload_record,
)
assert lan_reload_call < lan_reload_record < lan_reload_diagnostic
assert "start_status = rc_first_service_start_status(start_status, operation_status);" not in lan_start
assert "test_lan_start_first_errno_survives_later_diagnostics" in SERVICE_START_STATUS_TEST
ipv6_restart = compact(body(NET6_SOURCE, "full_restart_ipv6_with_forwarding(int ipv6_type_old, int forwarding_enabled)"))
assert "operation_status = reload_lan_addr6();" in ipv6_restart
assert "operation_status = control_if_ipv6_all_with_forwarding(1, forwarding_enabled);" in ipv6_restart
assert "rc_service_start_record_first_failure(&restart_status, &restart_errno, operation_status, operation_errno);" in ipv6_restart
assert "IPv6 enable could not reload LAN address (status=%d)" in ipv6_restart

# Global IPv6 sysctl writes retain every attempt and the first normalized error.
global_conf_policy = compact_tokens(IPV6_GLOBAL_CONF_POLICY_SOURCE)
assert "if(operation_count==0){errno=0;return0;}" in global_conf_policy
assert "if(!operations||!write_operation){errno=EINVAL;returnEINVAL;}" in global_conf_policy
assert "errno=0;" in global_conf_policy
assert "operation_errno=errno;" in global_conf_policy
assert "rc_ipv6_conf_operation_status(operation_status,operation_errno)" in global_conf_policy
assert "if(first_status==0&&operation_status!=0)first_status=operation_status;" in global_conf_policy
assert "errno=first_status;" in global_conf_policy
assert "test_all_attempted_first_error" in IPV6_GLOBAL_CONF_POLICY_TEST
assert "test_errno_survives_later_writes" in IPV6_GLOBAL_CONF_POLICY_TEST
assert "assert(errno==EACCES);" in compact_tokens(IPV6_GLOBAL_CONF_POLICY_TEST)
global_writer = compact_tokens(body(NET6_SOURCE, "write_ipv6_conf_operation(void *context, const char *ifname"))
assert 'strcmp(ifname,"all")==0||strcmp(ifname,"default")==0' in global_writer
global_scope = global_writer.index('strcmp(ifname,"all")==0||strcmp(ifname,"default")==0')
global_write = global_writer.index(
    'returnset_interface_conf_int("ipv6",ifname,param,value);',
    global_scope
)
presence_probe = global_writer.index("ipv6_interface_presence_read(ifname,&present)", global_write)
presence_error = global_writer.index("if(status!=0)", presence_probe)
presence_absent = global_writer.index("if(!present)", presence_error)
interface_write = global_writer.rindex(
    'returnset_interface_conf_int("ipv6",ifname,param,value);'
)
assert global_scope < global_write < presence_probe < presence_error < presence_absent < interface_write
assert "is_interface_exist(" not in global_writer
presence_reader = compact_tokens(body(NET6_SOURCE, "ipv6_interface_presence_read(const char *ifname,"))
assert "get_interface_index(ifname)" in presence_reader
assert "wan6_interface_presence_status(ifindex,probe_errno,present)" in presence_reader
assert "errno=status;" in presence_reader
global_conf = compact_tokens(body(
    NET6_SOURCE,
    "int control_if_ipv6_all_with_forwarding(int enable, int forwarding_enabled)"
))
assert "rc_ipv6_conf_apply(enable_operations" in global_conf
assert "rc_ipv6_conf_apply(disable_ops" in global_conf
assert "forwarding_enabled?enable_ops:enable_host_ops;" in global_conf
assert 'enable_host_ops[]={{"all","forwarding",0}' in global_conf
assert "write_status=fput_int(path,900);" in global_conf
assert "write_errno=errno;" in global_conf
assert "rc_ipv6_conf_operation_status(write_status,write_errno)" in global_conf
assert "errno=status;" in global_conf
ipv6_init = compact_tokens(body(NET6_SOURCE, "int init_ipv6_with_type_and_forwarding(int ipv6_type, int forwarding_enabled)"))
assert "rc_ipv6_conf_operation_status(conf_status,errno)" in ipv6_init
assert "rc_ipv6_conf_operation_status(gai_status,errno)" in ipv6_init
assert "rc_ipv6_conf_operation_status(operation_status,errno)" in ipv6_init
assert "errno=conf_status;returnconf_status;" in ipv6_init
header_tokens = compact_tokens(HEADER)
assert "intcontrol_if_ipv6_all(intenable);" in header_tokens and "voidcontrol_if_ipv6_all(intenable);" not in header_tokens
assert NET6_SOURCE.count("operation_status = control_if_ipv6_all(") == 1
assert NET6_SOURCE.count("operation_status = control_if_ipv6_all_with_forwarding(1, forwarding_enabled);") == 1
assert "IPv6 disable could not apply global sysctls (status=%d)" in NET6_SOURCE
assert "IPv6 enable could not apply global sysctls (status=%d)" in NET6_SOURCE

# Dynamic WAN IPv6 addresses are passed directly as argv, not through a shell.
assert 'doSystem("ip -6 addr add %s dev %s"' not in NET_WAN6_SOURCE
assert NET_WAN6_SOURCE.count('eval("ip", "-6", "addr", "add",') == 4
assert 'return WAN6_EVAL_STATUS(eval("ip", "-6", "addr", "add", address_arg, "dev", IFNAME_BR));' in NET_WAN6_SOURCE
assert 'inet_ntop(AF_INET6, &addr6, addr6s, INET6_ADDRSTRLEN)' in NET_WAN6_SOURCE
assert 'inet_ntop(AF_INET6, &lan_addr6, lan_addr6s, INET6_ADDRSTRLEN)' in NET_WAN6_SOURCE
assert 'format_ipv6_literal(wan_addr6, addr6_text,' in NET_WAN6_SOURCE

# PPP probe gateways and custom WAN hook arguments must remain argv elements.
ppp_wait = body(WAN_SOURCE, "wait_ppp_up(char *ppp_ifname, int unit)")
assert "if (dhcp_lease_ipv4_gateway_is_valid(ppp_gate))" in ppp_wait
assert 'eval("ping", "-c1", ppp_gate);' in ppp_wait
assert 'doSystem("ping -c1 %s", ppp_gate)' not in ppp_wait

wan_up_internal = body(WAN_SOURCE, "wan_up_internal_with_route_status(char *wan_ifname, int unit,")
assert "char script_postw[] = SCRIPT_POST_WAN;" in wan_up_internal
assert "const char *script_postw" not in wan_up_internal
assert 'eval(script_postw, "up", wan_ifname, wan_addr);' in wan_up_internal
wan_up_compact = "".join(wan_up_internal.split())
post_up_eval = wan_up_compact.index('route_status=eval(script_postw,"up",wan_ifname,wan_addr);')
post_up_errno_clear = wan_up_compact.rfind("errno=0;", 0, post_up_eval)
post_up_normalize = wan_up_compact.index(
    "route_status=rc_service_eval_failure_errno(route_status,errno);", post_up_eval
)
assert post_up_errno_clear < post_up_eval < post_up_normalize
mwan_up_eval = wan_up_compact.index('route_status=eval("/usr/bin/detect.sh");')
mwan_up_errno_clear = wan_up_compact.rfind("errno=0;", 0, mwan_up_eval)
mwan_up_normalize = wan_up_compact.index(
    "route_status=rc_service_eval_failure_errno(route_status,errno);", mwan_up_eval
)
assert mwan_up_errno_clear < mwan_up_eval < mwan_up_normalize
assert 'doSystem("%s %s %s %s", script_postw, "up"' not in wan_up_internal
wan_down_internal = body(WAN_SOURCE, "wan_down_internal(char *wan_ifname, int unit, int is_static,")
assert "char script_postw[] = SCRIPT_POST_WAN;" in wan_down_internal
assert "const char *script_postw" not in wan_down_internal
assert 'eval(script_postw, "down", wan_ifname, wan_addr);' in wan_down_internal
wan_down_compact = "".join(wan_down_internal.split())
post_down_eval = wan_down_compact.index('route_status=eval(script_postw,"down",wan_ifname,wan_addr);')
post_down_errno_clear = wan_down_compact.rfind("errno=0;", 0, post_down_eval)
post_down_normalize = wan_down_compact.index(
    "route_status=rc_service_eval_failure_errno(route_status,errno);", post_down_eval
)
assert post_down_errno_clear < post_down_eval < post_down_normalize
mwan_down_eval = wan_down_compact.index('route_status=eval("/usr/bin/detect.sh");')
mwan_down_errno_clear = wan_down_compact.rfind("errno=0;", 0, mwan_down_eval)
mwan_down_normalize = wan_down_compact.index(
    "route_status=rc_service_eval_failure_errno(route_status,errno);", mwan_down_eval
)
assert mwan_down_errno_clear < mwan_down_eval < mwan_down_normalize
assert "test_eval_child_exit_status_is_normalized_before_teardown_errno_mapping" in (
    (RC / "tests/wan_teardown_policy.c").read_text()
)
assert 'doSystem("%s %s %s %s", script_postw, "down"' not in wan_down_internal

# Every WAN IPv6 tunnel and route command must use exec argv rather than a
# shell-formatted command, and every setup mutation must retain status gating.
# Tunnel setup and rollback now live in the snapshot-aware implementation;
# keep checking that body while preserving the exported compatibility ABI.
sit_start = body(NET_WAN6_SOURCE, "start_sit_tunnel_with_snapshot(")
assert re.search(r"(?m)^int\s+start_sit_tunnel\(int ipv6_type,", NET_WAN6_SOURCE)
sit_compat = body(NET_WAN6_SOURCE, "start_sit_tunnel(int ipv6_type,")
assert "wan6_read_startup_snapshot(unit, &snapshot)" in sit_compat
assert "if (status != 0)" in sit_compat and "errno = status;" in sit_compat
assert "return status;" in sit_compat
assert "if (snapshot.ipv6_type != ipv6_type)" in sit_compat
assert "errno = EAGAIN;" in sit_compat and "return EAGAIN;" in sit_compat
assert "return start_sit_tunnel_with_snapshot(" in sit_compat
assert "unit, &snapshot" in sit_compat
native_start = body(NET_WAN6_SOURCE, "int wan6_up(char *wan_ifname, int unit)")
assert "start_sit_tunnel_with_snapshot(" in native_start
assert "start_sit_tunnel(ipv6_type" not in native_start
wan6_down = body(NET_WAN6_SOURCE, "static int" + chr(10) + "wan6_down_internal(")
stop_sit = body(NET_WAN6_SOURCE, "int stop_sit_tunnel(void)")
assert "doSystem(" not in NET_WAN6_SOURCE
for marker in (
    'WAN6_SIT_EVAL_CHECK(eval("ip", "tunnel", "del", IFNAME_SIT)',
    'WAN6_SIT_EVAL_CHECK(eval("ip", "tunnel", "add", IFNAME_SIT, "mode", "sit"',
    'WAN6_SIT_EVAL_CHECK(eval("ip", "tunnel", "6rd", "dev", IFNAME_SIT',
    'WAN6_SIT_EVAL_CHECK(eval("ip", "link", "set", "mtu", sit_mtu_text',
    'WAN6_SIT_EVAL_CHECK(eval("ip", "-6", "route", "add", "default", "dev", IFNAME_SIT, "metric", "2048")',
    'WAN6_SIT_EVAL_CHECK(eval("ip", "-6", "route", "add", "default", "via", wan_gate6, "dev", IFNAME_SIT, "metric", "1")',
):
    assert marker in sit_start, f"missing status-gated SIT argv command: {marker}"
for marker in (
    "WAN6_NATIVE_CHECK(wan6_native_route_note_add(",
    "WAN6_NATIVE_ROUTE_STATIC_GATEWAY",
    "WAN6_NATIVE_ROUTE_STATIC_DEFAULT",
    "WAN6_NATIVE_ROUTE_DHCP_FALLBACK",
    'eval("ip", "-6", "route", "add"',
):
    assert marker in native_start, f"missing ownership-gated native route operation: {marker}"
assert native_start.count("wan6_native_route_note_add(") == 3
assert native_start.count('eval("ip", "-6", "route", "add"') == 3
assert 'char sit_mtu_text[12], sit_ttl_text[4];' in NET_WAN6_SOURCE
assert 'snprintf(sit_mtu_text, sizeof(sit_mtu_text), "%d", sit_mtu)' in sit_start
assert 'snprintf(sit_ttl_text, sizeof(sit_ttl_text), "%d", sit_ttl)' in sit_start
assert sit_start.index("snprintf(sit_mtu_text") < sit_start.index("WAN6_SIT_EVAL_CHECK(")
assert sit_start.index("snprintf(sit_ttl_text") < sit_start.index("WAN6_SIT_CHECK(")
assert 'cleanup_status = WAN6_EVAL_STATUS(eval("ip", "link", "set", "dev", IFNAME_SIT, "down"));' in sit_start
assert 'operation_status = WAN6_EVAL_STATUS(eval("ip", "link", "set", "dev", IFNAME_SIT, "down"));' in wan6_down
assert 'int clear_if_neigh6(char *ifname);' in HEADER
native_delete = body(NET_WAN6_SOURCE, "wan6_native_route_delete(")
native_delete_compact = "".join(native_delete.split())
assert "(char *)context->" not in native_delete
for marker in (
    'eval("ip","-6","route","del",context->gateway,"dev",context->ifname)',
    'eval("ip","-6","route","del","default","via",context->gateway,"dev",context->ifname,"metric","1")',
    'eval("ip","-6","route","del","default","dev",context->ifname,"metric","2048")',
):
    assert marker in native_delete_compact
for marker in (
    "WAN6_NATIVE_ROUTE_STATIC_GATEWAY",
    "WAN6_NATIVE_ROUTE_STATIC_DEFAULT",
    "WAN6_NATIVE_ROUTE_DHCP_FALLBACK",
    "if (add_status == 0)",
    "else if (first_status == 0)",
):
    assert marker in NET_WAN6_NATIVE_ROUTE_POLICY_SOURCE
native_failed = native_start[native_start.index("native_failed:"):]
assert "wan6_native_route_rollback(" in native_failed
assert "if (address_added)" in native_failed
assert "clear_if_route6(wan_ifname)" not in native_failed
assert "clear_if_neigh6(wan_ifname)" not in native_failed
assert "clear_if_addr6(wan_ifname)" not in native_failed
native_route_rollback = native_failed.index("wan6_native_route_rollback(")
native_address_rollback = native_failed.index("if (address_added)")
native_identity_reconcile_policy = body(
    NET_WAN6_IDENTITY_POLICY_SOURCE,
    "wan6_native_identity_reconcile_startup_failure(",
)
assert "if (rollback_status != 0)" in native_identity_reconcile_policy
assert "return wan6_identity_retain_recovery_handle(" in native_identity_reconcile_policy
assert "if (identity_publish_failed)" in native_identity_reconcile_policy
native_identity_reconcile = native_failed.index(
    "wan6_native_identity_reconcile_startup_failure("
)
rollback_steps = (
    "if (radv_touched)",
    "if (autoconf_touched)",
    "if (privacy_touched)",
    "wan6_native_route_rollback(",
    "if (address_added)",
)
native_rollback_positions = [native_failed.index(step) for step in rollback_steps]
assert native_rollback_positions == sorted(native_rollback_positions)
assert native_route_rollback < native_address_rollback < native_identity_reconcile
assert "identity_publish_failed, rollback_status" in native_failed[
    native_identity_reconcile:native_identity_reconcile + 300
]
assert "test_startup_failure_publishes_identity_when_rollback_is_incomplete" in NET_WAN6_IDENTITY_POLICY_TEST
assert "operation_status = clear_if_neigh6(wan6_ifname);" in wan6_down
wan_route_cleanup = wan6_down.index("operation_status = clear_if_route6(wan6_ifname);")
wan_neigh_cleanup = wan6_down.index("operation_status = clear_if_neigh6(wan6_ifname);")
wan_addr_cleanup = wan6_down.index("operation_status = clear_if_addr6(wan6_ifname);")
assert "operation_status = stop_sit_tunnel();" in wan6_down
assert "operation_status = wan6_sit_route4_cleanup(unit);" in wan6_down
assert wan6_down.index("operation_status = stop_sit_tunnel();") < wan6_down.index("operation_status = wan6_sit_route4_cleanup(unit);")
assert "wan6_sit_route4_cleanup(unit)" in sit_start
assert "wan6_sit_route4_publish(" in sit_start
sit_start_compact = "".join(sit_start.split())
assert (
    "wan6_sit_route4_gateway_normalize(wan_gate4,wan_gate4_normalized,"
    "sizeof(wan_gate4_normalized),&wan_gate4_has_gateway)"
) in sit_start_compact
assert "route_gateway=wan_gate4_has_gateway?wan_gate4_normalized:NULL;" in sit_start_compact
gateway_normalize = sit_start_compact.index(
    "wan6_sit_route4_gateway_normalize(wan_gate4,wan_gate4_normalized,"
)
endpoint_route_add = sit_start_compact.index("route_add(wan_ifname,0,sit_ep,")
assert gateway_normalize < endpoint_route_add, (
    "SIT route gateway must be normalized before the legacy inet_aton-backed route helper"
)
assert sit_start_compact.count(
    "wan6_sit_route4_publish(unit,wan_ifname,sit_ep,route_gateway)"
) == 2, "both persisted SIT route identities must use the normalized gateway"
assert "test_sit_route4_gateway_normalization_is_strict_and_preserves_optional_default" in NET_WAN6_IDENTITY_POLICY_TEST
assert "wan6_sit_route4_gateway_argument" in NET_WAN6_IDENTITY_POLICY_SOURCE
assert "wan6_sit_route4_gateway_argument(gateway)" in NET_WAN6_SOURCE
assert "wan6_sit_route4_gateway_argument(route_gateway)" in NET_WAN6_SOURCE
sit_failed = sit_start[sit_start.index("failed:"):]
sit_rollback = sit_failed.index("cleanup_status = route_del(")
assert "(char *)wan6_sit_route4_gateway_argument(route_gateway)" in sit_failed[sit_rollback:]
assert "wan6_sit_route4_cleanup_record" in NET_WAN6_IDENTITY_POLICY_SOURCE
for test_name in (
    "test_sit_route4_empty_gateway_maps_to_null_kernel_argument",
    "test_sit_route4_nonempty_gateway_is_preserved",
    "test_sit_route4_record_format_and_parse_round_trip",
    "test_sit_route4_cleanup_preserves_record_when_route_delete_fails",
    "test_sit_route4_cleanup_clears_record_when_route_is_already_absent",
    "test_sit_route4_cleanup_rejects_malformed_record_without_mutation",
):
    assert test_name in NET_WAN6_IDENTITY_POLICY_TEST, test_name
assert 'reset_values[6].param_name = "sit_route4";' in NET_WAN6_SOURCE
assert wan_route_cleanup < wan_neigh_cleanup < wan_addr_cleanup
# Keep the teardown aggregation inventory synchronized with native privacy
# resets for both the requested and saved interfaces.
assert wan6_down.count("status = route_status_accumulate(status, operation_status);") == 13
assert 'return WAN6_EVAL_STATUS(eval("ip", "tunnel", "del", IFNAME_SIT));' in stop_sit


l2tp_merge = compact(body(WAN_SOURCE, "merge_l2tp_server_start_status(int wan_status"))
l2tp_selector_capture = (
    'errno=0;l2tp_config_status=get_nvram_match_checked_status("l2tp_srv_t","1",&l2tp_enabled);'
    "l2tp_config_errno=errno;"
)
l2tp_daemon_capture = (
    "errno=0;xl2tp_status=safe_start_xl2tpd();xl2tp_errno=errno;"
)
l2tp_merge_tokens = "".join(l2tp_merge.split())
assert l2tp_selector_capture in l2tp_merge_tokens
assert l2tp_daemon_capture in l2tp_merge_tokens
assert "route_status_l2tp_server_start_failure_errno(" in l2tp_merge
assert "rc_service_lifecycle_restore_errno(failure_errno);" in l2tp_merge

for signature in (
    "full_restart_wan_with_start_status(int *remote_service_status_out)",
    "try_wan_reconnect(int try_use_modem, long pause_in_seconds)",
    "deferred_wan_connect(void)",
):
    function = compact_tokens(body(WAN_SOURCE, signature))
    assert "intwan_start_errno;" in function
    assert "wan_start_errno=errno;" in function
    assert "merge_l2tp_server_start_status(status,wan_remote_service_status,wan_start_errno)" in function
    wan_call = function.index("start_wan_with_remote_service_status(")
    errno_snapshot = function.index("wan_start_errno=errno;", wan_call)
    status_merge = function.index("rc_first_service_start_status(", errno_snapshot)
    assert wan_call < errno_snapshot < status_merge

assert "test_l2tp_server_start_preserves_first_negative_errno" in ROUTE_STATUS_TEST
assert "test_l2tp_server_start_preserves_first_negative_errno();" in ROUTE_STATUS_TEST
assert "route_status_l2tp_server_start_failure_errno" in ROUTE_STATUS_POLICY_SOURCE

full_restart_signature = "full_restart_wan_with_start_status(int *remote_service_status_out)"
for signature in (
    full_restart_signature,
    "try_wan_reconnect(int try_use_modem, long pause_in_seconds)",
    "deferred_wan_connect(void)",
):
    function = body(WAN_SOURCE, signature)
    function_compact = compact(function)
    function_tokens = compact_tokens(function)
    assert "int wan_remote_service_status = 0;" in function_compact
    if signature == full_restart_signature:
        assert "wan_start_status = start_wan_with_remote_service_status(" in function_compact
        assert "&wan_remote_service_status);" in function_compact
        assert "if (remote_service_status_out) *remote_service_status_out = EIO;" in function_compact
        assert "*remote_service_status_out = wan_remote_service_status;" in function_compact
        assert "status = rc_first_service_start_status(detect_link_status, wan_start_status);" in function_compact
    else:
        assert "status = start_wan_with_remote_service_status(" in function_compact
        assert "&wan_remote_service_status);" in function_compact
    assert "returnmerge_l2tp_server_start_status(status,wan_remote_service_status,wan_start_errno);" in function_tokens

wan_stop = compact(body(WAN_SOURCE, "stop_wan_locked(void)"))
assert "stop_status = wan_down_internal(man_ifname, unit, 1, 1);" in wan_stop
assert "static WAN route teardown incomplete" in wan_stop
assert "int modem_stop_status = 0;" in wan_stop
assert "if (usbnet_ifname)" in wan_stop
snapshot_stop = "modem_stop_status = stop_wan_usbnet_for_identity("
assert snapshot_stop in wan_stop
assert "modem_stop_status == ENOENT || modem_stop_status == ENODEV" in wan_stop
assert "usbnet_ifname = NULL;" in wan_stop
assert "wan_teardown_ifdown_interfaces(man_ifname, IFNAME_WAN, NULL," in wan_stop
assert "rc_first_service_start_status(stop_status, modem_stop_status)" in wan_stop
assert wan_stop.index("stop_status = wan_down_internal(man_ifname, unit, 1, 1);") < wan_stop.index(snapshot_stop)

for signature, call in (
    ("manual_wan_reconnect(void)", "try_wan_reconnect(1, 0)"),
    ("auto_wan_reconnect(void)", "try_wan_reconnect(1, 0)"),
    ("auto_wan_reconnect_pause(void)", "try_wan_reconnect(1, pause_seconds)"),
):
    assert f"return {call};" in compact(body(WAN_SOURCE, signature))

pause_reconnect = "".join(compact(body(WAN_SOURCE, "auto_wan_reconnect_pause(void)")).split())
pause_read = 'status=get_nvram_int_checked_status("di_recon_pause",&pause_seconds);'
pause_gate = "if(status!=0){"
pause_error = "".join("aborting automatic WAN reconnect because delay configuration is unavailable".split())
# pause_reconnect has all whitespace removed above, including inside literals.
pause_return = "returnstatus;"
pause_start = "returntry_wan_reconnect(1,pause_seconds);"
pause_positions = (
    pause_reconnect.index(pause_read),
    pause_reconnect.index(pause_gate),
    pause_reconnect.index(pause_error),
    pause_reconnect.index(pause_return, pause_reconnect.index(pause_gate)),
    pause_reconnect.index(pause_start),
)
assert pause_positions == tuple(sorted(pause_positions))
assert 'nvram_get_int("di_recon_pause")' not in pause_reconnect

init = compact(body(RC_SOURCE, "init_router(void)"))
assert "wan_start_status = start_wan_with_remote_service_status(" in init
assert "&wan_remote_service_status);" in init
assert "firewall_startup_policy_vpn_boot_allowed(" in init
assert "firewall_startup_policy_upnp_boot_allowed(" in init
assert "wan_remote_service_status" in init
assert "int wan_start_errno;" in init
assert re.search(
    r"errno\s*=\s*0\s*;\s*wan_start_status\s*=\s*start_wan_with_remote_service_status\s*\(\s*&wan_remote_service_status\s*\)\s*;\s*wan_start_errno\s*=\s*errno\s*;",
    init,
), "init_router must capture WAN startup errno before diagnostics"
assert re.search(
    r"boot_services_status\s*=\s*rc_service_start_status_with_errno\s*\(\s*boot_services_status\s*,\s*wan_start_status\s*,\s*wan_start_errno\s*\)\s*;",
    init,
), "init_router must normalize the first WAN startup errno"
assert not re.search(
    r"boot_services_status\s*=\s*rc_first_service_start_status\s*\(\s*boot_services_status\s*,\s*wan_start_status\s*\)\s*;",
    init,
), "init_router must not discard the negative WAN startup errno"

for call in (
    "full_restart_wan()",
    "deferred_wan_connect()",
    "auto_wan_reconnect()",
    "auto_wan_reconnect_pause()",
    "manual_wan_reconnect()",
):
    notify_pattern = (
        r"rc_notify_merge_action_result\s*\(\s*action_result\s*,\s*"
        + re.escape(call)
        + r"\s*\)"
    )
    assert re.search(notify_pattern, RC_SOURCE), f"RC notification must preserve {call} status"

for declaration in (
    "int start_wan(void);",
    "int start_wan_with_remote_service_status(int *remote_service_status_out);",
    "int full_restart_wan(void);",
    "int full_restart_wan_with_start_status(int *remote_service_status_out);",
    "int try_wan_reconnect(int try_use_modem, long pause_in_seconds);",
    "int deferred_wan_connect(void);",
    "int auto_wan_reconnect(void);",
    "int auto_wan_reconnect_pause(void);",
    "int manual_wan_reconnect(void);",
):
    assert declaration in HEADER


deferred_hotplug = compact(body(STORAGE_SOURCE, "on_deferred_hotplug_dev(void)"))
modem_start = compact(body(SERVICES_USB_SOURCE, "try_start_usb_modem_to_wan(void)"))
assert "return try_wan_reconnect(1, 0);" in modem_start
assert "return;" not in modem_start
modem_start_tokens = "".join(modem_start.split())
assert "ap_mode_status=get_ap_mode_status(&ap_mode)" in modem_start_tokens
assert "modem_wan_ap_mode_start_status(ap_mode_status,ap_mode,&should_start)" in modem_start_tokens
assert "if(ap_mode_status!=0)" in modem_start_tokens
assert "returnap_mode_status;" in modem_start_tokens
assert "cannotdeterminerouter/APmode;preservingeventforretry" in modem_start_tokens
assert "if(get_ap_mode())" not in modem_start_tokens
assert (modem_start_tokens.index("ap_mode_status=get_ap_mode_status(&ap_mode)") <
        modem_start_tokens.index("modem_wan_ap_mode_start_status(") <
        modem_start_tokens.index("if(ap_mode_status!=0)") <
        modem_start_tokens.index("returnap_mode_status;") <
        modem_start_tokens.index("if(!should_start)"))
assert "test_modem_ap_mode_read_failure_preserves_hotplug_retry" in WAN_TEST
assert "test_modem_ap_mode_read_failure_preserves_hotplug_retry();" in WAN_TEST
assert "modem_wan_ap_mode_start_status" in POLICY_SOURCE

assert "modem_config_status=get_modem_wan_start_config_status(&modem_prio,&modem_devnum)" in modem_start_tokens
assert "if(modem_config_status!=0)" in modem_start_tokens
assert "returnmodem_config_status;" in modem_start_tokens
assert modem_start_tokens.index("modem_config_status=get_modem_wan_start_config_status(") < modem_start_tokens.index("if(modem_config_status!=0)") < modem_start_tokens.index("returnmodem_config_status;") < modem_start_tokens.index("if(modem_prio<1)")
assert modem_start_tokens.index("if(modem_prio<1)") < modem_start_tokens.index("get_usb_modem_wan_status(")

# Keep errno aligned with each checked selector status after diagnostics.
config_error_gate = modem_start_tokens.index("if(modem_config_status!=0){")
config_error_log = modem_start_tokens.index(
    'logmessage("USBhotplug","cannotreadmodemWANstartupconfiguration;',
    config_error_gate,
)
config_error_restore = modem_start_tokens.index(
    "errno=modem_config_status;", config_error_log
)
config_error_return = modem_start_tokens.index(
    "returnmodem_config_status;", config_error_restore
)
assert config_error_gate < config_error_log < config_error_restore < config_error_return

identity_error_gate = modem_start_tokens.index(
    "if(modem_identity_status!=0){"
)
identity_error_log = modem_start_tokens.index(
    'logmessage("USBhotplug","refusingmodemauto-startbecauseWANmodemidentity',
    identity_error_gate,
)
identity_error_restore = modem_start_tokens.index(
    "errno=modem_identity_status;", identity_error_log
)
identity_error_return = modem_start_tokens.index(
    "returnmodem_identity_status;", identity_error_restore
)
assert (
    identity_error_gate < identity_error_log
    < identity_error_restore < identity_error_return
)

assert "modem_wan_link_probe_error(has_link,errno)" in modem_start_tokens
link_probe = "errno=0;has_link=get_wan_ether_link_direct(0);link_status=modem_wan_link_probe_error(has_link,errno);"
link_error_gate = "if(link_status!=0){errno=link_status;"
assert link_probe in modem_start_tokens
assert link_error_gate in modem_start_tokens
assert modem_start_tokens.index(link_probe) < modem_start_tokens.index(link_error_gate)
assert modem_start_tokens.index(link_error_gate) < modem_start_tokens.index("if(has_link)return0;")
assert "if(has_link<0)has_link=0" not in modem_start_tokens
assert "test_modem_link_probe_error_fails_closed" in WAN_TEST
assert 'nvram_get_int("modem_prio")' not in modem_start
assert "!get_modem_devnum()" not in modem_start

modem_snapshot = compact(body(USB_SOURCE, "usb_modem_read_start_config_snapshot("))
modem_field_reader = compact(body(USB_SOURCE, "usb_modem_read_start_config_field("))
for key in ("modem_prio", "modem_rule", "modem_type"):
    assert '"' + key + '"' in modem_snapshot
for marker in ("usb_modem_nvram_transaction_begin", "usb_modem_nvram_transaction_end", "usb_modem_read_start_config_field("):
    assert marker in modem_snapshot
assert "usb_modem_nvram_transaction_get" in modem_field_reader
assert "rc_wan_nvram_read_status(" in modem_field_reader
assert "rc_wan_nvram_copy_text(" in modem_field_reader

modem_config = compact(body(USB_SOURCE, "get_modem_wan_start_config_status("))
for key in ("config.modem_prio", "config.modem_rule", "config.modem_type"):
    assert key in modem_config
assert "usb_modem_read_start_config_snapshot(&config)" in modem_config
assert "rc_wan_nvram_parse_int_value(" in modem_config
assert "is_ready_modem_ndis(" in modem_config and "is_ready_modem_ras(" in modem_config

notification_config = compact(body(USB_SOURCE, "get_modem_hotplug_notification_status("))
assert "usb_modem_read_start_config_snapshot(&config)" in notification_config
for key in ("config.modem_prio_present", "config.modem_rule_present", "config.modem_type_present"):
    assert key in notification_config
assert "modem_wan_hotplug_notification_enabled(" in notification_config

modem_wrapper = "".join(compact(body(USB_SOURCE, "get_modem_devnum(void)")).split())
assert "get_modem_wan_start_config_status(&modem_priority,&modem_devnum)" in modem_wrapper
assert "cannotreadUSBmodemWANconfiguration" in modem_wrapper
assert 'nvram_get_int("modem_rule")' not in modem_wrapper
assert 'nvram_get_int("modem_type")' not in modem_wrapper

link_change = "".join(compact(body(
    USB_SOURCE, "notify_modem_on_wan_ether_link_changed(int has_link)"
)).split())
config_probe = link_change.index(
    "get_modem_wan_start_config_status(&modem_priority,&modem_devnum)"
)
config_error = link_change.index("if(status!=0)", config_probe)
priority_gate = link_change.index("if(modem_priority!=2||modem_devnum<=0)")
wisp_probe = link_change.index(
    "get_wan_wisp_active_status(&is_wisp_active,NULL)"
)
wisp_error = link_change.index("if(status!=0)", wisp_probe)
wisp_gate = link_change.index("if(is_wisp_active)", wisp_error)
identity_probe = link_change.index(
    "get_usb_modem_wan_status(0,&is_modem_wan)"
)
identity_error = link_change.index("if(status!=0)", identity_probe)
reconnect_policy = link_change.index(
    "modem_wan_link_change_reconnect_enabled("
)
policy_error = link_change.index("if(status!=0)", reconnect_policy)
reconnect_notify = link_change.index('notify_rc_status("auto_wan_reconnect")')
notify_error = link_change.index("if(status!=0)", reconnect_notify)
notify_errno = link_change.index("saved_errno=errno>0?errno:EIO;", notify_error)
notify_return = link_change.index("returnsaved_errno;", notify_errno)
assert (
    config_probe < config_error < priority_gate < wisp_probe < wisp_error <
    wisp_gate < identity_probe < identity_error < reconnect_policy <
    policy_error < reconnect_notify < notify_error < notify_errno < notify_return
)
assert "notify_rc(" not in link_change
assert "nvram_get_int(" not in link_change
assert "get_modem_devnum()" not in link_change
assert "get_wan_wisp_active(" not in link_change
assert "modem_wan_link_change_reconnect_enabled" in POLICY_SOURCE
assert "test_link_change_reconnect_requires_checked_modem_state" in WAN_TEST

manual_node_reader = "".join(compact(body(USB_SOURCE, "usb_modem_read_manual_node_index_status(")).split())
assert "usb_modem_nvram_transaction_get(&transaction,\"modem_node\",&value)" in manual_node_reader
assert "rc_wan_nvram_read_int_status(" in manual_node_reader
assert "usb_modem_nvram_transaction_end(&transaction)" in manual_node_reader
assert "modem_node_manual_index_status(" in manual_node_reader
manual_node_selector = "".join(compact(body(USB_SOURCE, "get_modem_node_by_usb_identity(")).split())
assert "usb_modem_read_manual_node_index_status(&manual_index)" in manual_node_selector
assert "if(status!=0)" in manual_node_selector and "return-2;" in manual_node_selector
assert 'nvram_get_int("modem_node")' not in USB_SOURCE
assert "modem_node_manual_index_status" in MODEM_NODE_POLICY_SOURCE
for marker in (
    "test_manual_node_index_status_is_fail_closed",
    "test_manual_node_index_status_is_fail_closed();",
):
    assert marker in MODEM_NODE_TEST_SOURCE
ras_node_selector = "".join(compact(body(USB_SOURCE, "get_modem_node_ras(")).split())
assert "usb_modem_read_manual_node_index_status(&manual_index)" in ras_node_selector
assert "*selection_status_out=status;" in ras_node_selector
assert 'get_modem_node("ttyACM",0,manual_index,devnum_out)' in ras_node_selector
ras_readiness = "".join(compact(body(USB_SOURCE, "is_ready_modem_ras(")).split())
assert "selection_status_out" in ras_readiness
assert "get_modem_node_ras(node_name,devnum_out,selection_status_out)" in ras_readiness
ndis_control = "".join(compact(body(USB_SOURCE, "ndis_control_network(")).split())
assert "errno=0;" in ndis_control
assert "port_lookup_result=get_usb_port_by_device(" in ndis_control
assert "port_lookup_errno=errno;" in ndis_control
assert (
    "port_lookup_status=modem_ndis_usb_port_lookup_status("
    "port_lookup_result!=NULL,port_lookup_errno)" in ndis_control
)
assert "wdm_node_status=port_lookup_status;" in ndis_control
assert "manual_node_status=port_lookup_status;" in ndis_control
assert "manual_node_status=errno>0?errno:EIO;" in ndis_control
assert "returnmanual_node_status;" in ndis_control
assert "cannotreadmanualNDIScontrol-nodeselection" in ndis_control
qmi_branch_start = ndis_control.index('if(is_usbnet_has_module(ndis_ifname,"qmi_wwan"))')
qmi_branch_end = ndis_control.index('if(is_usbnet_has_module(ndis_ifname,"cdc_mbim"))', qmi_branch_start)
qmi_branch = ndis_control[qmi_branch_start:qmi_branch_end]
assert (
    "modem_ndis_qmi_control_node_status(control_node_wdm[0]!='\\0',wdm_node_status)"
    in qmi_branch
)
assert "returncontrol_node_status;" in qmi_branch
assert "test_ndis_usb_port_lookup_status_fails_closed" in WAN_TEST
assert "test_ndis_usb_port_lookup_status_fails_closed();" in WAN_TEST

ndis_hotplug = compact(body(HOTPLUG_SOURCE, "int mdev_net_main("))
tty_hotplug = compact(body(HOTPLUG_SOURCE, "int mdev_tty_main("))
for hotplug_body, transport in ((ndis_hotplug, 1), (tty_hotplug, 0)):
    hotplug_tokens = "".join(hotplug_body.split())
    policy_call = f"get_modem_hotplug_notification_status({transport},&notify_modem)"
    assert policy_call in hotplug_tokens
    assert "if(modem_hotplug_policy_status!=0)" in hotplug_tokens
    assert "notify_modem=1;" in hotplug_tokens
    assert "if(notify_modem)" in hotplug_tokens
    assert hotplug_tokens.index(policy_call) < hotplug_tokens.index("if(modem_hotplug_policy_status!=0)") < hotplug_tokens.index("notify_modem=1;") < hotplug_tokens.index("if(notify_modem)")
assert 'nvram_invmatch("modem_prio"' not in HOTPLUG_SOURCE
assert 'nvram_match("modem_rule"' not in HOTPLUG_SOURCE

deferred_code = "".join(deferred_hotplug.split())
printer_unplug_read = 'storage_read_integer_status("usb_unplug_lp",0,&printer_unplug_value)'
printer_hotplug_read = 'storage_read_integer_status("usb_hotplug_lp",0,&printer_hotplug_value)'
modem_unplug_read = 'storage_read_integer_status("usb_unplug_md",0,&modem_unplug_value)'
modem_hotplug_read = 'storage_read_integer_status("usb_hotplug_md",0,&modem_hotplug_value)'
assert printer_unplug_read in deferred_code
assert printer_hotplug_read in deferred_code
assert modem_unplug_read in deferred_code
assert modem_hotplug_read in deferred_code
assert deferred_code.count("usb_hotplug_event_pair_status(") == 2
for marker in ("usb_unplug_lp", "usb_hotplug_lp", "usb_unplug_md", "usb_hotplug_md"):
    assert f'nvram_match("{marker}","1")' not in deferred_code

printer_pair = deferred_code.index("usb_hotplug_event_pair_status(")
modem_pair = deferred_code.index("usb_hotplug_event_pair_status(", printer_pair + 1)
assert deferred_code.index(printer_unplug_read) < deferred_code.index(printer_hotplug_read) < printer_pair
assert deferred_code.index(modem_unplug_read) < deferred_code.index(modem_hotplug_read) < modem_pair
assert "cannot read deferred printer event markers; preserving pending events for retry" in deferred_hotplug
assert "cannot read deferred modem event markers; preserving pending events for retry" in deferred_hotplug

modem_rule_read = 'storage_read_integer_status("modem_rule",0,&modem_rule_value)'
modem_rule_policy = 'modem_wan_unplug_event_status(modem_rule_status,modem_rule_value,&unplug_modem)'
unplug_ack = 'storage_ack_event_marker_status("usb_unplug_md")'
assert modem_rule_read in deferred_code
assert modem_rule_policy in deferred_code
rule_read_pos = deferred_code.index(modem_rule_read, modem_pair)
rule_policy_pos = deferred_code.index(modem_rule_policy, rule_read_pos)
rule_error_pos = deferred_code.index("if(modem_rule_status!=0)", rule_policy_pos)
rule_success_pos = deferred_code.index(
    "if(modem_unplug_pending&&modem_rule_status==0&&unplug_modem)", rule_policy_pos
)
reconnect_pos = deferred_code.index("modem_unplug_status=try_wan_reconnect(1,0)", rule_success_pos)
unplug_ack_pos = deferred_code.index(unplug_ack, reconnect_pos)
noop_pos = deferred_code.index(
    "if(modem_unplug_pending&&modem_rule_status==0&&!unplug_modem)", rule_success_pos
)
noop_ack_pos = deferred_code.index(unplug_ack, noop_pos)
assert modem_pair < rule_read_pos < rule_policy_pos < rule_error_pos < rule_success_pos
assert rule_success_pos < reconnect_pos < unplug_ack_pos < noop_pos < noop_ack_pos
assert 'nvram_get_int("modem_rule")' not in deferred_hotplug
assert "unplug_modem=1;" in deferred_code
assert "modem_unplug_status=modem_rule_status;" in deferred_code
assert "modem_unplug_status=try_wan_reconnect(1,0)" in deferred_code
assert "if(modem_rule_status==0)" not in deferred_code
assert "modem_plug_status=try_start_usb_modem_to_wan();" in deferred_code
assert "if(plug_modem&&!unplug_modem&&!modem_unplug_pending)" in deferred_code
assert 'storage_ack_event_marker_status("usb_hotplug_md")' in deferred_code
assert "MODEM_WAN_HOTPLUG_RETRY_UNPLUG" in POLICY_SOURCE
assert "MODEM_WAN_HOTPLUG_RETRY_PLUG" in POLICY_SOURCE
assert 'nvram_set_int_temp("usb_unplug_md",1)' not in deferred_code
assert 'nvram_set_int_temp("usb_hotplug_md",1)' not in deferred_code
assert "modem_wan_hotplug_retry_mask(" in deferred_code
ejected_retry = compact(body(STORAGE_SOURCE, "storage_schedule_ejected_cleanup_retry(void)"))
ejected_locked = compact(body(STORAGE_SOURCE, "umount_ejected_locked("))
assert "alarm(" not in deferred_hotplug
assert deferred_hotplug.count("init_schedule_alarm_earliest(5U);") == 11
# Both notification delivery and SIGALRM storage dispatch can reach these
# eject helpers inside PID 1; they must preserve the same earliest deadline.
assert "alarm(" not in ejected_retry
assert ejected_retry.count("init_schedule_alarm_earliest(5U);") == 1
assert "alarm(" not in ejected_locked
assert ejected_locked.count("init_schedule_alarm_earliest(5U);") == 1

usb_event_policy = (RC / "usb_hotplug_event_policy.h").read_text()
usb_event_test = (RC / "tests/usb_hotplug_event_policy.c").read_text()
assert "usb_hotplug_event_pair_status" in usb_event_policy
assert "test_each_failed_marker_read_preserves_the_pair" in usb_event_test
assert "usb_hotplug_event_reset_action_ack" in usb_event_policy
assert "test_new_notification_releases_previous_ack_latch" in usb_event_test
assert "test_new_notification_releases_previous_ack_latch();" in usb_event_test
fresh_event_latch = compact(body(STORAGE_SOURCE, "storage_note_deferred_usb_event(const char *event_name)"))
for event_name, latch_name in (
    ("on_unplug_usb_printer", "printer_unplug_action_done"),
    ("on_hotplug_usb_printer", "printer_hotplug_action_done"),
    ("on_unplug_usb_modem", "modem_unplug_action_done"),
    ("on_hotplug_usb_modem", "modem_hotplug_action_done"),
):
    assert event_name in fresh_event_latch
    assert "usb_hotplug_event_reset_action_ack(&" + latch_name + ")" in fresh_event_latch
marker_writer = compact_tokens(body(RC_SOURCE, "rc_notify_set_deferred_hotplug_marker(const char *event_name, const char *marker_name)"))
assert "intmarker_status=nvram_set_int_temp(marker_name,1);" in marker_writer
assert "if(marker_status==0)storage_note_deferred_usb_event(event_name);" in marker_writer
assert marker_writer.index("intmarker_status=nvram_set_int_temp(marker_name,1);") < marker_writer.index("storage_note_deferred_usb_event(event_name);")
assert "usb_hotplug_event_restart_supersedes_unplug" in usb_event_policy
assert "test_successful_current_replug_supersedes_only_failed_coalesced_unplug" in usb_event_test
assert "test_successful_current_replug_supersedes_only_failed_coalesced_unplug();" in usb_event_test
assert "printer_unplug_action_status=printer_unplug_status;" in deferred_code
assert "printer_restart_completed=0;" in deferred_code
printer_start_call = "printer_start_status=try_start_usb_printer_spoolers();"
printer_restart_success = "if(printer_start_status==0)printer_restart_completed=1;"
printer_supersede_gate = ("if(usb_hotplug_event_restart_supersedes_unplug("
                         "printer_unplug_pending,printer_hotplug_pending,"
                         "printer_unplug_action_status!=0,printer_restart_completed))")
unplug_ack = 'storage_ack_event_marker_status("usb_unplug_lp")'
assert printer_start_call in deferred_code
assert printer_restart_success in deferred_code
assert printer_supersede_gate in deferred_code
printer_start_pos = deferred_code.index(printer_start_call)
printer_success_pos = deferred_code.index(printer_restart_success, printer_start_pos)
printer_gate_pos = deferred_code.index(printer_supersede_gate, printer_success_pos)
superseded_unplug_ack_pos = deferred_code.index(unplug_ack, printer_gate_pos)
assert printer_start_pos < printer_success_pos < printer_gate_pos < superseded_unplug_ack_pos
assert "printer_unplug_pending=0;" in deferred_code[printer_gate_pos:]

modem_test = (RC / "tests/modem_wan_start_policy.c").read_text()
assert "test_modem_unplug_rule_read_fails_closed" in modem_test
assert "test_modem_unplug_rule_read_fails_closed();" in modem_test
assert "modem_wan_hotplug_notification_enabled" in POLICY_SOURCE
for marker in (
    "test_hotplug_notification_preserves_ndis_and_ras_legacy_gates",
    "test_hotplug_notification_missing_any_legacy_match_key_stays_disabled",
    "test_hotplug_notification_rejects_invalid_and_unreadable_inputs",
):
    assert marker in modem_test and marker + "();" in modem_test
assert "modem_plug_status = try_start_usb_modem_to_wan();" in deferred_hotplug
assert "storage_ack_event_marker_status(\"usb_hotplug_md\")" in deferred_hotplug
assert "modem_wan_hotplug_retry_mask(" in deferred_hotplug
assert 'nvram_set_int_temp("usb_unplug_md", 1)' not in deferred_hotplug
assert 'nvram_set_int_temp("usb_hotplug_md", 1)' not in deferred_hotplug
assert "if (modem_retry_mask != 0)" in deferred_hotplug

assert "test_modem_hotplug_retry_mask_preserves_failed_and_coalesced_events" in (
    RC / "tests/modem_wan_start_policy.c"
).read_text()

firewall_restart = compact(body(NET_SOURCE, "restart_firewall(void)"))
guarded_firewall_restart = compact(
    body(SERVICES_EX_SOURCE, "restart_firewall_with_upnp_lifecycle_lock_status(int *firewall_rules_status_out)")
)
firewall_rules = compact(body(NET_SOURCE, "restart_firewall_rules(int *router_mode)"))
assert "int restart_firewall(void);" in HEADER
assert "int restart_firewall_with_upnp_lifecycle_lock(void);" in HEADER
assert "int restart_firewall_with_upnp_lifecycle_lock_status(int *firewall_rules_status_out);" in HEADER
assert "int restart_firewall_rules(int *router_mode);" in HEADER
assert "return restart_firewall_with_upnp_lifecycle_lock();" in firewall_restart
assert "miniupnpd_lifecycle_lock_acquire()" in guarded_firewall_restart
assert "miniupnpd_process_presence(&scan_error)" in guarded_firewall_restart
assert "preflight_status = miniupnpd_firewall_restart_preflight_status(" in guarded_firewall_restart
assert "*firewall_rules_status_out = preflight_status;" in guarded_firewall_restart
assert "*firewall_rules_status_out = firewall_status;" in guarded_firewall_restart
assert "firewall_status = restart_firewall_rules(&router_mode);" in guarded_firewall_restart
assert "update_upnp_locked(1)" in guarded_firewall_restart
assert "update_upnp_locked(0)" in guarded_firewall_restart
assert "miniupnpd_lifecycle_lock_finish(" in guarded_firewall_restart
assert "mode_status = get_ap_mode_status(&is_ap_mode);" in guarded_firewall_restart
assert "rc_upnp_firewall_restart_router_mode_status( mode_status, is_ap_mode, &router_mode)" in guarded_firewall_restart
assert "if (mode_status != 0 || !router_mode)" in guarded_firewall_restart
assert "rc_upnp_firewall_restart_stop_if_not_router_mode( router_mode, stop_upnp_locked)" in guarded_firewall_restart
assert "if (!router_mode)" in guarded_firewall_restart
assert (
    guarded_firewall_restart.index("miniupnpd_lifecycle_lock_acquire()")
    < guarded_firewall_restart.index("mode_status = get_ap_mode_status(&is_ap_mode);")
    < guarded_firewall_restart.index("rc_upnp_firewall_restart_stop_if_not_router_mode(")
    < guarded_firewall_restart.index("miniupnpd_process_presence(&scan_error)")
    < guarded_firewall_restart.index(
        "preflight_status = miniupnpd_firewall_restart_preflight_status("
    )
    < guarded_firewall_restart.index("firewall_status = restart_firewall_rules(&router_mode);")
    < guarded_firewall_restart.rindex("rc_upnp_firewall_restart_stop_if_not_router_mode(")
    < guarded_firewall_restart.index("update_upnp_locked(")
    < guarded_firewall_restart.rindex("miniupnpd_lifecycle_lock_finish(")
)
assert "miniupnpd_firewall_restart_preflight_status" in MINIUPNPD_FIREWALL_POLICY_SOURCE
assert "PROCESS_PRESENCE_UNKNOWN" in MINIUPNPD_FIREWALL_POLICY_SOURCE
assert "scan_error > 0 ? scan_error : EIO" in MINIUPNPD_FIREWALL_POLICY_SOURCE
assert "status = get_ap_mode_status(&is_ap_mode);" in firewall_rules
assert "if (is_ap_mode) return 0;" in firewall_rules
assert "status = start_firewall_ex();" in firewall_rules

notify = compact(body(RC_SOURCE, "handle_notifications(void)"))
for marker in (
    "RCN_RESTART_IPTV",
    "RCN_RESTART_NETFILTER",
    "RCN_RESTART_FIREWALL",
    '"restart_firewall_wan"',
):
    marker_pos = notify.index(marker)
    branch_end = notify.find("else if", marker_pos + len(marker))
    branch = notify[marker_pos:branch_end if branch_end >= 0 else len(notify)]
    direct_firewall_status = re.search(
        r"rc_notify_merge_action_result\s*\(\s*action_result\s*,\s*restart_firewall\(\)\s*\)\s*;",
        branch,
    )
    captured_firewall_status = (
        (
            re.search(r"firewall_status\s*=\s*restart_firewall\(\)\s*;", branch)
            or re.search(
                r"firewall_status\s*=\s*restart_firewall_with_upnp_lifecycle_lock_status\s*\(\s*&firewall_rules_status\s*\)\s*;",
                branch,
            )
        )
        and re.search(
            r"rc_notify_merge_action_result\s*\(\s*action_result\s*,\s*firewall_status\s*\)\s*;",
            branch,
        )
    )
    assert direct_firewall_status or captured_firewall_status, (
        marker + " must preserve firewall/UPnP refresh failure in RC notification"
    )

cli_pos = RC_SOURCE.index('else if (!strcmp(base, "restart_firewall"))')
cli_end = RC_SOURCE.index('else if (!strcmp(base, "radio2_toggle"))', cli_pos)
cli_firewall = RC_SOURCE[cli_pos:cli_end]
assert "notify_rc_status(RCN_RESTART_FIREWALL)" in cli_firewall
assert "restart_firewall_with_upnp_lifecycle_lock_status(" not in cli_firewall
assert "services_refresh_protected_listeners_runtime_policy(" not in cli_firewall

sshd_restart = compact(body(SERVICES_SOURCE, "restart_sshd_unlocked(void)"))
assert "firewall_status = restart_firewall();" in sshd_restart
assert "if (start_status != 0)" in sshd_restart
assert "PROCESS_PRESENCE_UNKNOWN" in sshd_restart
assert "return firewall_status;" in sshd_restart
assert sshd_restart.index("if (start_status != 0)") < sshd_restart.index("return firewall_status;")
assert sshd_restart.index("PROCESS_PRESENCE_UNKNOWN") < sshd_restart.index("return firewall_status;")

sshd_restart_entry = compact(body(SERVICES_SOURCE, "restart_sshd(void)"))
assert "sshd_lifecycle_lock_acquire()" in sshd_restart_entry
assert "restart_sshd_unlocked()" in sshd_restart_entry
assert "sshd_lifecycle_lock_finish(" in sshd_restart_entry

httpd_start = compact(body(SERVICES_SOURCE, "start_httpd_locked(int restart_fw)"))
httpd_start_entry = compact(body(SERVICES_SOURCE, "start_httpd(int restart_fw)"))
assert "httpd_lifecycle_lock_acquire_status" in httpd_start_entry
assert "start_httpd_locked(restart_fw)" in httpd_start_entry
assert "httpd_lifecycle_lock_finish" in httpd_start_entry
assert "firewall_status = restart_firewall();" in httpd_start
assert "errno = 0;" in httpd_start
assert "firewall_errno = errno > 0 ?" in httpd_start
assert "httpd_firewall_failure_requires_stop(firewall_status, presence)" in httpd_start
assert "firewall_status = httpd_start_failure_recover(" in httpd_start
assert '"firewall refresh"' in httpd_start
assert "firewall_stop_status" not in httpd_start
assert "firewall_stop_state" not in httpd_start
assert "firewall_stop_scan_error" not in httpd_start
httpd_recovery = compact(body(SERVICES_SOURCE, "httpd_start_failure_recover(int failure_status, const char *phase)"))
assert "detached_daemon_start_rollback_with_grace_ops(" in httpd_recovery
assert "httpd_start_rollback_stop" in httpd_recovery
assert "httpd_start_rollback_scan" in httpd_recovery
assert "httpd_start_rollback_wait" in httpd_recovery
assert "PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS, 3U" in httpd_recovery
assert "httpd_failed_start_preserve_running_state(rollback_presence)" in httpd_recovery
assert "httpd_started_state_publish_status(1)" in httpd_recovery
assert "errno = failure_errno;" in httpd_recovery
assert "return rollback_status;" in httpd_recovery
assert 'httpd_nvram_set_int_status("http_lanport", http_port, 0)' in httpd_start
assert 'httpd_nvram_set_int_status("https_lport", https_port, 0)' in httpd_start
assert "httpd_started_state_publish_status(0)" in httpd_start
assert "httpd_started_state_publish_status(1)" in httpd_start
assert "httpd_started_state_publish_status(1)" in httpd_recovery
assert 'nvram_set_int_temp("httpd_started"' not in httpd_start
assert httpd_start.index("httpd_process_presence(&scan_error)") < httpd_start.index('httpd_nvram_set_int_status("http_lanport", http_port, 0)')
assert httpd_start.index('httpd_started_state_publish_status(0)') < httpd_start.index("launch_status = _eval(httpd_argv, NULL, 0, NULL);")
assert "errno = firewall_errno;" in httpd_start
assert "return firewall_status;" in httpd_start
httpd_firewall_start = httpd_start.index("firewall_status = restart_firewall();")
httpd_firewall = httpd_start[httpd_firewall_start:]
assert "firewall_status = httpd_start_failure_recover(" in httpd_firewall
assert '"firewall refresh"' in httpd_firewall
assert "stop_httpd_locked()" not in httpd_firewall
assert "httpd_process_presence(&firewall_stop_scan_error)" not in httpd_firewall
assert "httpd_started_state_publish_status(1)" not in httpd_firewall
assert 'nvram_set_int_temp("httpd_started"' not in httpd_firewall
firewall_recovery_index = httpd_firewall.index('firewall_status = httpd_start_failure_recover( firewall_status, "firewall refresh");')
firewall_errno_restore = httpd_firewall.index("errno = firewall_errno;", firewall_recovery_index)
httpd_firewall_order = (
    httpd_firewall.index("firewall_status = restart_firewall();"),
    httpd_firewall.index("firewall_errno = errno > 0 ?"),
    httpd_firewall.index("httpd_firewall_failure_requires_stop(firewall_status, presence)"),
    firewall_recovery_index,
    firewall_errno_restore,
    httpd_firewall.index("return firewall_status;", firewall_errno_restore),
)
assert httpd_firewall_order == tuple(sorted(httpd_firewall_order))
assert "firewall_stop_status = stop_httpd_locked();" not in httpd_firewall
assert "httpd_process_presence(&firewall_stop_scan_error)" not in httpd_firewall
httpd_firewall_policy = compact(body(HTTPD_POLICY_SOURCE, "httpd_firewall_failure_requires_stop("))
assert "firewall_status != 0" in httpd_firewall_policy
assert "after_state != PROCESS_PRESENCE_ABSENT" in httpd_firewall_policy
assert "test_firewall_failure_requires_listener_shutdown" in HTTPD_POLICY_TEST_SOURCE
httpd_firewall_test = compact(body(HTTPD_POLICY_TEST_SOURCE, "test_firewall_failure_requires_listener_shutdown(void)"))
for state in ("PROCESS_PRESENCE_ABSENT", "PROCESS_PRESENCE_RUNNING",
              "PROCESS_PRESENCE_UNKNOWN", "(enum process_presence)99"):
    assert state in httpd_firewall_test

notify_policy = (RC / "rc_notify_batch_policy.h").read_text()
notify_test = (RC / "tests/rc_notify_batch_policy.c").read_text()
assert "operation_status != 0" in notify_policy
assert "rc_notify_merge_action_result(0, EBUSY) == -1" in notify_test
assert "rc_notify_merge_action_result(0, EIO) == -1" in notify_test


ftp_fw = compact(body(STORAGE_SOURCE, "control_ftp_fw(void)"))
assert "errno = 0;" in ftp_fw
assert "final_presence = is_ftp_run();" in ftp_fw
assert "probe_errno = errno;" in ftp_fw
assert "ftp_stop_should_reconcile_firewall(final_presence)" in ftp_fw
assert "state_status = ftp_stop_firewall_state_status(final_presence, probe_errno);" in ftp_fw
assert "if (final_presence == PROCESS_PRESENCE_UNKNOWN && probe_errno > 0)" not in ftp_fw
assert "state_status = probe_errno;" not in ftp_fw
assert "errno = state_status;" in ftp_fw
assert "return restart_firewall();" in ftp_fw
assert "return -1;" in ftp_fw
ftp_stop_fw_policy = compact(body(FTP_POLICY_SOURCE, "ftp_stop_firewall_state_status("))
assert "if (final_presence == PROCESS_PRESENCE_ABSENT) return 0;" in ftp_stop_fw_policy
assert "if (final_presence == PROCESS_PRESENCE_RUNNING) return EBUSY;" in ftp_stop_fw_policy
assert "if (final_presence == PROCESS_PRESENCE_UNKNOWN && probe_errno > 0) return probe_errno;" in ftp_stop_fw_policy
assert "return EIO;" in ftp_stop_fw_policy
ftp_stop_fw_test = compact(body(FTP_POLICY_TEST_SOURCE, "main(void)"))
assert "ftp_stop_firewall_state_status(PROCESS_PRESENCE_ABSENT, EACCES) == 0" in ftp_stop_fw_test
assert "ftp_stop_firewall_state_status(PROCESS_PRESENCE_RUNNING, EACCES) == EBUSY" in ftp_stop_fw_test
assert "ftp_stop_firewall_state_status(PROCESS_PRESENCE_UNKNOWN, EACCES) == EACCES" in ftp_stop_fw_test
assert "ftp_stop_firewall_state_status(PROCESS_PRESENCE_UNKNOWN, 0) == EIO" in ftp_stop_fw_test
assert "ftp_stop_firewall_state_status((enum process_presence)9, EACCES) == EIO" in ftp_stop_fw_test
assert "int control_ftp_fw(void);" in HEADER
ftp_restart = compact(body(STORAGE_SOURCE, "restart_ftpd(void)"))
assert "if (!ftp_restart_can_continue(stop_status, final_presence))" in ftp_restart
assert "stop command reported status=" in ftp_restart
assert "start_status = run_ftp_with_enable_state(NULL, ftp_enabled);" in ftp_restart
assert "ftp_restart_firewall_reconcile_needed(stop_status, restart_presence)" in ftp_restart
assert "firewall_status = restart_firewall();" in ftp_restart
assert "control_ftp_fw()" not in ftp_restart
stop_call = ftp_restart.index("stop_status = stop_ftp_locked(&final_presence);")
stop_gate = ftp_restart.index("ftp_restart_can_continue(stop_status, final_presence)", stop_call)
start_call = ftp_restart.index("start_status = run_ftp_with_enable_state(NULL, ftp_enabled);", stop_gate)
final_probe = ftp_restart.index("restart_presence = is_ftp_run();", start_call)
firewall_refresh = ftp_restart.index("firewall_status = restart_firewall();", final_probe)
assert stop_call < stop_gate < start_call < final_probe < firewall_refresh
assert "rc_first_service_start_status(start_status, firewall_status)" in ftp_restart
for signature in ("restart_torrent(void)", "restart_aria(void)", "stop_stor_apps(void)", "start_stor_apps(void)"):
    service_body = compact(body(STORAGE_SOURCE, signature))
    assert "firewall_status = restart_firewall();" in service_body, signature
    assert "rc_first_service_start_status" in service_body
ipv6_restart = compact(body(NET6_SOURCE, "full_restart_ipv6_with_forwarding(int ipv6_type_old, int forwarding_enabled)"))
assert "operation_status = restart_firewall();" in ipv6_restart
assert "operation_status = control_if_ipv6_all_with_forwarding(1, forwarding_enabled);" in ipv6_restart
assert "rc_service_start_record_first_failure(&restart_status, &restart_errno, operation_status, operation_errno);" in ipv6_restart
vpn_restart = compact(body(VPN_SERVER_SOURCE, "restart_vpn_server(void)"))
assert "firewall_status = restart_firewall_with_upnp_lifecycle_lock_status( &firewall_rules_status);" in vpn_restart
assert "vpn_server_restart_firewall_allows_start(firewall_rules_status)" in vpn_restart
assert vpn_restart.index("restart_firewall_with_upnp_lifecycle_lock_status(") < vpn_restart.index("start_vpn_server_locked()")
assert "vpn_server_restart_first_error(restart_status, firewall_status)" in vpn_restart
iptv_stop_policy = compact(body((RC / "iptv_proxy_nvram_policy.h").read_text(), "iptv_proxy_restart_stop_after_preflight("))
assert "if (bridge_readiness_status != 0)" in iptv_stop_policy
assert "if (!stop_operation)" in iptv_stop_policy
assert "return stop_operation(context);" in iptv_stop_policy
iptv_stop_adapter = compact(body(NET_SOURCE, "iptv_proxy_stop_request_run(void *context)"))
assert "stop_igmpproxy_with_viptv_locked( request->wan_ifname, request->viptv_ifname)" in iptv_stop_adapter
iptv_restart = compact(body(NET_SOURCE, "start_igmpproxy_with_settings_locked("))
iptv_restart_preflight = iptv_restart.index("bridge_readiness_status = iptv_proxy_bridge_start_status(")
iptv_restart_stop = iptv_restart.index("iptv_proxy_restart_stop_after_preflight(")
iptv_restart_launch = iptv_restart.index("start_udpxy_locked(wan_ifname)")
assert iptv_restart_preflight < iptv_restart_stop < iptv_restart_launch
iptv_ap_restart = compact(body(NET_SOURCE, "restart_iptv_locked(int is_ap_mode)"))
iptv_ap_preflight = iptv_ap_restart.index("bridge_readiness_status = iptv_proxy_bridge_start_status(")
iptv_ap_stop = iptv_ap_restart.index("iptv_proxy_restart_stop_after_preflight(", iptv_ap_preflight)
iptv_ap_launch = iptv_ap_restart.index("start_udpxy_locked(IFNAME_BR)", iptv_ap_stop)
assert iptv_ap_preflight < iptv_ap_stop < iptv_ap_launch
iptv_test = (RC / "tests/iptv_proxy_nvram_policy.c").read_text()
assert "test_existing_proxy_is_preserved_when_bridge_config_fails" in iptv_test
assert "test_existing_proxy_is_preserved_when_live_bridge_is_not_ready" in iptv_test
assert "test_existing_proxy_stops_only_after_successful_bridge_preflight" in iptv_test
upnp_preflight = compact(body(SERVICES_EX_SOURCE, "miniupnpd_restart_preflight_locked(void)"))
assert "miniupnpd_read_stop_policy(&should_stop)" in upnp_preflight
assert "if (should_stop)" in upnp_preflight
assert "miniupnpd_process_presence(&scan_error)" in upnp_preflight
assert "PROCESS_PRESENCE_ABSENT" in upnp_preflight
assert "PROCESS_PRESENCE_RUNNING" in upnp_preflight
assert 'miniupnpd_lan_live_identity_status("restart")' in upnp_preflight
upnp_live_identity = compact(
    body(SERVICES_EX_SOURCE, "miniupnpd_lan_live_identity_status(const char *operation)")
)
assert "miniupnpd_lan_startup_readiness_status(operation)" in upnp_live_identity
assert "miniupnpd_lan_identity_snapshot(" in upnp_live_identity
assert "ipv4_netmask_is_contiguous(lan_mask)" in upnp_live_identity
assert "miniupnpd_lan_hwaddr_status(lan_hwaddr, lan_mac)" in upnp_live_identity
assert "miniupnpd_lan_interface_check_live(lan_ifname, lan_addr)" in upnp_live_identity
assert "miniupnpd_lan_interface_status_error(lan_status)" in upnp_live_identity
assert upnp_live_identity.rindex("miniupnpd_lan_startup_readiness_status(operation)") > upnp_live_identity.index("miniupnpd_lan_interface_check_live(lan_ifname, lan_addr)")
upnp_start = compact(body(SERVICES_EX_SOURCE, "start_upnp_locked(void)"))
assert 'miniupnpd_lan_live_identity_status("start")' in upnp_start
upnp_update = compact(body(SERVICES_EX_SOURCE, "update_upnp_locked(int allow_start)"))
assert 'miniupnpd_lan_live_identity_status("update")' in upnp_update
upnp_firewall = compact(body(SERVICES_EX_SOURCE, "restart_firewall_with_upnp_lifecycle_lock_status(int *firewall_rules_status_out)"))
assert 'miniupnpd_lan_live_identity_status("firewall restart")' in upnp_firewall
upnp_restart = compact(body(SERVICES_EX_SOURCE, "restart_upnp(void)"))
assert "miniupnpd_lifecycle_lock_acquire()" in upnp_restart
upnp_dispatch = "rc_upnp_restart_run_with_preflight( miniupnpd_restart_preflight_locked, stop_upnp_locked, restart_firewall_locked)"
assert upnp_dispatch in upnp_restart
assert "rc_upnp_restart_run(stop_upnp_locked, restart_firewall_locked)" not in upnp_restart
assert 'miniupnpd_lifecycle_lock_finish(lock_fd, ret, "restart")' in upnp_restart
assert upnp_restart.index("miniupnpd_lifecycle_lock_acquire()") < upnp_restart.index("rc_upnp_restart_run_with_preflight(") < upnp_restart.index('miniupnpd_lifecycle_lock_finish(lock_fd, ret, "restart")')
preflight_runner = compact(body(UPNP_POLICY_SOURCE, "rc_upnp_restart_run_with_preflight("))
assert "status = preflight();" in preflight_runner
assert preflight_runner.index("status = preflight();") < preflight_runner.index("rc_upnp_restart_run(stop, restart_firewall)")
locked_restart = compact(body(SERVICES_EX_SOURCE, "restart_firewall_locked(void)"))
assert "restart_firewall_rules(&router_mode)" in locked_restart
assert "rc_upnp_restart_after_firewall_locked(" in locked_restart
assert "start_upnp_locked" in locked_restart
assert "miniupnpd_lifecycle_lock_acquire(" not in locked_restart
assert "update_upnp(" not in locked_restart
assert "update_upnp_no_start(" not in locked_restart
assert "typedef int (*rc_upnp_firewall_restart_fn)(void);" in UPNP_POLICY_SOURCE
assert "rc_upnp_restart_after_firewall_locked" in UPNP_POLICY_SOURCE
upnp_runner = compact(body(UPNP_POLICY_SOURCE, "rc_upnp_restart_run("))
assert "return restart_firewall();" in upnp_runner
assert "test_firewall_refresh_failure_is_propagated" in UPNP_TEST_SOURCE
assert "test_locked_restart_starts_only_after_firewall_success" in UPNP_TEST_SOURCE
assert "test_locked_restart_skips_start_after_failure_or_in_ap_mode" in UPNP_TEST_SOURCE
for source_name, source in (("services_stor.c", STORAGE_SOURCE), ("net6.c", NET6_SOURCE), ("vpn_server.c", VPN_SERVER_SOURCE)):
    assert not any(line.strip() == "restart_firewall();" for line in source.splitlines()), (
        "unchecked firewall result remains in " + source_name
    )
print("WAN/storage/IPv6/VPN UPnP firewall result propagation: PASS")
print("WAN firewall UPnP refresh status propagation: PASS")
print("USB modem WAN startup status propagation: PASS")


# VPN client is also a direct restart_firewall() consumer. Preserve its first
# operation result and errno instead of silently discarding the firewall error.
vpn_client_restart = compact(body(VPN_CLIENT_SOURCE, "restart_vpn_client_locked(void)"))
assert "firewall_status = restart_firewall();" in vpn_client_restart
assert "if (start_status == 0 && firewall_status != 0)" in vpn_client_restart
assert "if (start_status != 0 && saved_errno != 0) errno = saved_errno;" in vpn_client_restart

vpn_server_restart = compact(body(VPN_SERVER_SOURCE, "restart_vpn_server(void)"))
assert "if (restart_status == 0) saved_errno = errno ? errno : EIO;" in vpn_server_restart

# restart_ftpd() must reconcile a verified post-restart RUNNING state
# as well as ABSENT; control_ftp_fw() is stop-only and would suppress the
# firewall/UPnP refresh after a successful daemon relaunch.
ftp_restart = compact(body(STORAGE_SOURCE, "restart_ftpd(void)"))
assert "restart_presence = is_ftp_run();" in ftp_restart
assert "ftp_restart_firewall_reconcile_needed(stop_status, restart_presence)" in ftp_restart
assert "firewall_status = restart_firewall();" in ftp_restart
assert "cannot verify daemon after FTP restart; skipping firewall/UPnP refresh" in ftp_restart

direct_firewall_references = sum(
    len(re.findall(r"\brestart_firewall\s*\(", source.read_text()))
    for source in RC.glob("*.c")
)
assert direct_firewall_references == 11, (
    "update the direct restart_firewall caller audit after a new call site: "
    + str(direct_firewall_references)
)
print("VPN client/server and complete direct firewall caller status contracts: PASS")

# Optional SFE and HW NAT transitions must use strict tri-state
# postcondition helpers; legacy Boolean probes can hide sysfs failures.
assert '#include "wireless_module_load_policy.h"' in NET_SOURCE
nat_reload = compact(body(NET_SOURCE, "reload_nat_modules(void)"))
assert "if (sfe_enable)" in nat_reload
assert 'module_status = rc_module_load_verified("fast_classifier", NULL, &module_ops);' in nat_reload
assert 'module_status = rc_module_unload_verified("fast_classifier", 1, &module_unload_ops);' in nat_reload
assert "if (sfe_loaded)" in nat_reload
assert "continuing without SFE" in nat_reload
assert 'is_module_loaded("fast_classifier")' not in nat_reload
assert 'rc_module_load_verified("hw_nat", hnat_param, &module_ops)' in nat_reload
assert 'rc_module_unload_verified("hw_nat", 0, &module_unload_ops)' in nat_reload
assert "if (!hwnat_allow)" in nat_reload
assert "if (hwnat_loaded == 0)" in nat_reload
assert "if (hwnat_loaded == 1)" in nat_reload
assert "hwnat_loaded = is_hwnat_loaded_status();" in nat_reload
assert 'is_hwnat_loaded();' not in nat_reload
assert 'if (hwnat_loaded && !hwnat_allow)' not in nat_reload
assert "int hwnat_loaded = 0;" in nat_reload
assert "hwnat_configure(hwnat_wan_vid, hwnat_allow);" in nat_reload
assert 'return is_module_loaded_status("hw_nat");' in NET_SOURCE

assert 'ftp_module_loaded = is_module_loaded_status("nf_conntrack_ftp");' in nat_reload
assert "if (ftp_module_loaded < 0)" in nat_reload
assert "module_status = -ftp_module_loaded;" in nat_reload
assert "if (ftp_reconfigure_allowed && ftp_module_loaded == 1 && loaded_ftp == 0)" in nat_reload
assert 'is_module_loaded("nf_conntrack_ftp")' not in nat_reload
assert 'module_smart_load("hw_nat", hnat_param);' not in nat_reload
assert 'module_smart_load("fast_classifier", NULL);' not in nat_reload
assert 'rc_module_unload_verified("nf_nat_pptp", 1, &module_unload_ops)' in nat_reload
assert 'rc_module_unload_verified("nf_nat_h323", 1, &module_unload_ops)' in nat_reload
assert 'rc_module_unload_verified("nf_nat_sip", 1, &module_unload_ops)' in nat_reload
assert 'rc_module_unload_verified("nf_nat_ftp", 0, &module_unload_ops)' in nat_reload
assert 'rc_module_unload_verified("nf_conntrack_ftp", 0, &module_unload_ops)' in nat_reload
assert "rc_module_unload_verified" in MODULE_POLICY_SOURCE
load_policy = compact(body(MODULE_POLICY_SOURCE, "rc_module_load_verified("))
assert "loaded = ops->is_loaded(module_name);" in load_policy
assert "if (loaded < 0)" in load_policy
assert "return rc_module_probe_error_errno(loaded);" in load_policy
probe_error = compact(body(MODULE_POLICY_SOURCE, "rc_module_probe_error_errno("))
assert "probe_status == INT_MIN ? EIO : -probe_status;" in probe_error
assert "return loaded == 1 ? 0 : EIO;" in load_policy
module_loaders = (
    compact(body(NET_SOURCE, "reload_nat_modules(void)")),
    compact(body(RC_SOURCE, "load_boot_module(const char *module_name, const char *module_param)")),
    compact(body(RC_SOURCE, "load_wireless_module(const char *module_name)")),
    compact(body(NET_LAN_SOURCE, "init_bridge_load_module_verified(const char *module_name, const char *module_param)")),
)
for loader_body in (module_loaders[0], module_loaders[3]):
    assert "module_smart_load, is_module_loaded_status" in loader_body
    assert "module_smart_load, is_module_loaded)" not in loader_body
for loader_body in module_loaders[1:3]:
    assert "module_smart_load_verified(" in loader_body
    assert "module_smart_load, is_module_loaded_status" not in loader_body
shared_loader = compact(body(COMMON_EX_SOURCE, "module_smart_load_verified("))
assert "rc_module_load_verified(module_name, module_param, &ops)" in shared_loader
assert "module_smart_load," in shared_loader
assert "is_module_loaded_status" in shared_loader
assert "test_load_probe_error_is_reported" in MODULE_POLICY_TEST
assert "test_required_module_set_probe_error_attempts_all_and_keeps_first_failure" in MODULE_POLICY_TEST
assert "is_module_loaded_status(const char *module_name)" in COMMON_EX_SOURCE
assert "opendir(\"/sys/module\")" in COMMON_EX_SOURCE
assert "return is_module_loaded_status(module_name) > 0;" in COMMON_EX_SOURCE
assert "if (errno == ENOENT)" in COMMON_EX_SOURCE
assert "int is_module_loaded_status(const char *module_name);" in HEADER
assert "int module_smart_load_verified(const char *module_name, const char *module_param);" in HEADER
assert "test_unload_busy_module_is_not_reported_as_removed" in MODULE_POLICY_TEST
assert "test_unload_requirement_set_attempts_all_and_keeps_first_failure" in MODULE_POLICY_TEST
assert "test_unload_initial_probe_error_fails_closed" in MODULE_POLICY_TEST
assert "test_unload_postcondition_probe_error_is_reported" in MODULE_POLICY_TEST

# HW NAT must not be reported enabled unless the WAN VID sysfs write succeeds.
hwnat_config = compact(body(NET_SOURCE, "hwnat_configure(int wan_vid, int hwnat_allow)"))
assert "if (!hwnat_allow)" in hwnat_config
assert "module_loaded = is_hwnat_loaded_status();" in hwnat_config
assert "if (module_loaded < 0)" in hwnat_config
assert "status = -module_loaded;" in hwnat_config
assert "rc_hwnat_configure_policy(hwnat_allow, module_loaded == 1, wan_vid, hwnat_set_wan_vid)" in hwnat_config
assert "return status;" in hwnat_config
assert "module_param_set_int" not in hwnat_config
assert hwnat_config.index("if (!hwnat_allow)") < hwnat_config.index("module_loaded = is_hwnat_loaded_status()") < hwnat_config.index("rc_hwnat_configure_policy(")
assert "hwnat_set_wan_vid(int wan_vid)" in compact(NET_SOURCE)
assert "test_wan_vid_write_failure_is_reported" in HWNAT_POLICY_TEST
assert "test_missing_wan_vid_is_reported" in HWNAT_POLICY_TEST
assert "rc_sfe_configure_policy(sfe_enable, sfe_set_skip_to_bridge_ingress)" in nat_reload

sfe_policy = body(SFE_POLICY_SOURCE, "rc_sfe_configure_policy(")
assert "sfe_enable == 0" in sfe_policy
assert "sfe_enable == 1" in sfe_policy
assert "sfe_enable == 2" in sfe_policy
assert "return EINVAL;" in sfe_policy
assert "test_unknown_modes_fail_before_side_effects" in SFE_POLICY_TEST
assert "invalid_modes[] = { -1, 3, 99 }" in SFE_POLICY_TEST
assert "fput_int(\"/sys/fast_classifier/skip_to_bridge_ingress\", skip)" in NET_SOURCE
assert "doSystem(\"echo 0 > /sys/fast_classifier/skip_to_bridge_ingress\")" not in nat_reload
assert "doSystem(\"echo 1 > /sys/fast_classifier/skip_to_bridge_ingress\")" not in nat_reload
assert "test_failed_sfe_config_write_is_reported" in SFE_POLICY_TEST
assert "sfe_config_policy.h" in NET_SOURCE
assert "wan_vid, status" in hwnat_config
assert '#include "hwnat_config_policy.h"' in NET_SOURCE

# doSystem() returns system(3)'s encoded wait status. Normalize failures and
# still attempt independent 2.4 GHz, 5 GHz and IPv6 settings.
radio_policy = compact(body(NET_SOURCE, "hwnat_set_radio_registration(const char *ifname, int enabled)"))
ipv6_policy = compact(body(NET_SOURCE, "hwnat_set_ipv6_nat_debug(int enabled)"))
assert 'doSystem("iwpriv %s set hw_nat_register=%d", ifname, enabled)' in radio_policy
assert 'doSystem("echo 7 %d > /sys/kernel/debug/hnat/hnat_setting", enabled)' in ipv6_policy
assert "rc_hwnat_command_status_policy(command_status, saved_errno)" in compact(NET_SOURCE)
assert "WIFEXITED(wait_status)" in HWNAT_POLICY_SOURCE
assert "rc_hwnat_configure_radio_policy(" in nat_reload
assert "if (hwnat_loaded == 1)" in nat_reload
assert "hwnat_allow, 1, hw_nat_mode" in nat_reload
assert "rc_nat_offload_settings_read(" in nat_reload
assert "hw_nat_mode = nat_offload_settings.hw_nat_mode;" in nat_reload
assert 'nvram_get_int("hw_nat_mode")' not in nat_reload
assert "is_hwnat_loaded();" not in nat_reload
assert "if (hwnat_loaded && !hwnat_allow)" not in nat_reload
assert "hwnat_set_radio_registration, hwnat_set_ipv6_nat_debug" in nat_reload
assert "test_system_wait_status_is_normalized" in HWNAT_POLICY_TEST
assert "test_radio_failures_do_not_skip_independent_writes" in HWNAT_POLICY_TEST
assert "test_disabled_or_unloaded_radio_policy_has_no_side_effects" in HWNAT_POLICY_TEST

# SFE is a three-state mode, not a generic truth value: accept only 0/1/2.
assert "read_sfe && (parsed[sfe_enable_index] < 0" in NAT_OFFLOAD_POLICY_SOURCE
assert "parsed[sfe_enable_index] > 2" in NAT_OFFLOAD_POLICY_SOURCE
assert "test_invalid_sfe_modes_preserve_previous_settings" in NAT_OFFLOAD_POLICY_TEST
assert "invalid_values" in NAT_OFFLOAD_POLICY_TEST
assert 'fake.values[0] = "2";' in NAT_OFFLOAD_POLICY_TEST
print("Optional SFE, HW NAT WAN VID and radio/debugfs configuration result contracts: PASS")

# Configured NAT helper requirements must be post-load verified and their first
# failure must be merged into RC notification results.
reload_modules = compact(body(NET_SOURCE, "reload_nat_modules(void)"))
assert "rc_module_load_requirements_apply(pptp_modules, 2, &module_ops)" in reload_modules
assert "rc_module_load_requirements_apply(h323_modules, 2, &module_ops)" in reload_modules
assert "rc_module_load_requirements_apply(sip_modules, 2, &module_ops)" in reload_modules
assert "rc_module_load_requirements_apply(ftp_modules, 2, &module_ops)" in reload_modules
assert "Cannot read active nf_conntrack_ftp ports" in reload_modules
assert "still referenced" in reload_modules
assert "return reload_status;" in reload_modules
assert "int reload_nat_modules(void);" in HEADER
normalized_rc_source = "".join(RC_SOURCE.split())
assert normalized_rc_source.count(
    "rc_notify_merge_action_result(action_result,reload_nat_modules())"
) == 0, "firewall notification must retain the checked NAT module result"
assert normalized_rc_source.count("nat_module_status=reload_nat_modules();") == 2
assert normalized_rc_source.count(
    "rc_notify_merge_action_result(action_result,nat_module_status)"
) == 2
assert RC_SOURCE.count("reload_nat_modules();") == 2
firewall_notify_pos = RC_SOURCE.index(
    "else if (strcmp(entry->d_name, RCN_RESTART_FIREWALL) == 0)"
)
firewall_notify_end = RC_SOURCE.index(
    'else if (strcmp(entry->d_name, "restart_firewall_wan") == 0)',
    firewall_notify_pos,
)
firewall_notify = "".join(
    RC_SOURCE[firewall_notify_pos:firewall_notify_end].split()
)
nat_capture = "nat_module_status=reload_nat_modules();"
firewall_capture = "firewall_status=restart_firewall_with_upnp_lifecycle_lock_status(&firewall_rules_status);"
nat_merge = "action_result=rc_notify_merge_action_result(action_result,nat_module_status);"
firewall_merge = "action_result=rc_notify_merge_action_result(action_result,firewall_status);"
mode_read = "mode_status=get_ap_mode_status(&current_is_ap_mode);"
firewall_refresh = (
    "listener_firewall_status=rc_first_service_start_status("
    "nat_module_status,firewall_rules_status);"
)
listener_refresh = (
    "action_result=rc_notify_merge_action_result(action_result,"
    "services_refresh_protected_listeners_runtime_policy("
    "mode_status,current_is_ap_mode,listener_firewall_status));"
)
for required in (
    nat_capture, firewall_capture, nat_merge, firewall_merge, mode_read,
    firewall_refresh, listener_refresh,
):
    assert required in firewall_notify, (
        "RC firewall notification must retain and refresh protected-listener state: "
        + required
    )
assert firewall_notify.index(nat_capture) < firewall_notify.index(nat_merge)
assert firewall_notify.index(firewall_capture) < firewall_notify.index(firewall_merge)
assert firewall_notify.index(nat_merge) < firewall_notify.index(firewall_merge)
assert firewall_notify.index(firewall_merge) < firewall_notify.index(mode_read)
assert firewall_notify.index(mode_read) < firewall_notify.index(firewall_refresh)
assert firewall_notify.index(firewall_refresh) < firewall_notify.index(listener_refresh)

# WAN startup must retain NAT helper/accelerator errors without aborting the
# independent WAN path: all configured interfaces and services are still tried.
wan_start = compact(body(WAN_SOURCE, "start_wan_internal(int *remote_service_status_out)"))
nat_reload_call = "vlan_result = reload_nat_modules();"
assert nat_reload_call in wan_start
nat_reload_pos = wan_start.index(nat_reload_call)
nat_failure_pos = wan_start.index("if (vlan_result != 0)", nat_reload_pos)
nat_failure_end = wan_start.index("refresh_resolvconf_nonfatal(", nat_failure_pos)
nat_failure = wan_start[nat_failure_pos:nat_failure_end]
assert re.search(
    r"wan_start_status\s*=\s*rc_first_service_start_status\s*\(\s*wan_start_status\s*,\s*vlan_result\s*\)\s*;",
    nat_failure,
)
assert "continuing WAN startup" in nat_failure
assert not re.search(r"\b(return|continue)\b", nat_failure)
assert nat_reload_pos < wan_start.index("refresh_resolvconf_nonfatal(")
print("Configured NAT helper/accelerator errors reach WAN status without blocking WAN startup: PASS")

# Core firewall rebuilding must report validation, transaction and cleanup
# failures; restart must still attempt UPnP refresh and preserve the first error.
firewall_rebuild = compact(body(FIREWALL_SOURCE, "start_firewall_ex_locked(void)"))
assert "firewall_restore_transaction_prepare_reset(" in firewall_rebuild
assert "firewall_restore_transaction_status(&firewall_core_restore_transaction)" in firewall_rebuild
assert "firewall_restore_transaction_finish(" in firewall_rebuild
assert "firewall_restore_transaction_abort(" in firewall_rebuild
assert "return EBUSY;" in firewall_rebuild
assert "return EINVAL;" in firewall_rebuild
assert "return EIO;" in firewall_rebuild
assert "FIREWALL_ADBYBY_RESTORE_RECOVERY_FAILED" in firewall_rebuild
assert "adbyby_restore_result != FIREWALL_ADBYBY_RESTORE_OK" in firewall_rebuild
forwarding_disable = compact(body(FIREWALL_SOURCE, "firewall_disable_forwarding("))
assert "next_status = set_ipv4_forward(0);" in forwarding_disable
assert 'next_status = set_interface_conf_int("ipv6", "all", "forwarding", 0);' in forwarding_disable
assert forwarding_disable.count("rc_first_service_start_status") == 2
# A core table rollback or an unresolved rp_filter restore both disable
# forwarding. The shared call selects a diagnostic reason for the failed gate.
rp_filter_forward_disable = (
    'forward_status = firewall_disable_forwarding('
    'rp_filter_rollback_failed ? "Core firewall rollback" : '
    '"IPv4 rp_filter rollback");'
)
assert "forward_status = firewall_disable_forwarding(" in firewall_rebuild
assert "rp_filter_rollback_failed ?" in firewall_rebuild
assert '"Core firewall rollback"' in firewall_rebuild
assert '"IPv4 rp_filter rollback"' in firewall_rebuild
assert "if (rp_filter_rollback_failed || rp_filter_restore_failed)" in firewall_rebuild
assert 'forward_status = firewall_disable_forwarding("Adbyby firewall rollback");' in firewall_rebuild
assert not re.search(r"\breturn\s*;", firewall_rebuild)
firewall_entry = compact(body(FIREWALL_SOURCE, "start_firewall_ex(void)"))
assert "firewall_lifecycle_lock_acquire()" in firewall_entry
assert "status = start_firewall_ex_locked();" in firewall_entry
assert "firewall_lifecycle_lock_release(lock_fd)" in firewall_entry
assert firewall_entry.index("firewall_lifecycle_lock_acquire()") < firewall_entry.index("status = start_firewall_ex_locked();") < firewall_entry.index("firewall_lifecycle_lock_release(lock_fd)")
assert "if (lock_fd < 0)" in firewall_entry
assert "errno = saved_errno;" in firewall_entry
assert "int start_firewall_ex(void);" in HEADER

firewall_restart = compact(body(NET_SOURCE, "restart_firewall(void)"))
guarded_firewall_restart = compact(
    body(SERVICES_EX_SOURCE, "restart_firewall_with_upnp_lifecycle_lock_status(int *firewall_rules_status_out)")
)
firewall_rules = compact(body(NET_SOURCE, "restart_firewall_rules(int *router_mode)"))
assert "return restart_firewall_with_upnp_lifecycle_lock();" in firewall_restart
assert "miniupnpd_lifecycle_lock_acquire()" in guarded_firewall_restart
assert "miniupnpd_process_presence(&scan_error)" in guarded_firewall_restart
assert "preflight_status = miniupnpd_firewall_restart_preflight_status(" in guarded_firewall_restart
assert "*firewall_rules_status_out = preflight_status;" in guarded_firewall_restart
assert "*firewall_rules_status_out = firewall_status;" in guarded_firewall_restart
assert "firewall_status = restart_firewall_rules(&router_mode);" in guarded_firewall_restart
assert "vpn_revoke_status = services_set_vpn_server_runtime_start_allowed(0);" in guarded_firewall_restart
assert "vpn_grant_status = services_set_vpn_server_runtime_start_allowed(" in guarded_firewall_restart
assert "router_mode == 1 && firewall_status == 0 && vpn_revoke_status == 0" in guarded_firewall_restart
assert "status = rc_first_service_start_status( vpn_revoke_status," in guarded_firewall_restart
assert "else if (firewall_status != 0) errno = firewall_errno;" in guarded_firewall_restart
assert "upnp_status = firewall_status == 0 ? update_upnp_locked(1) : update_upnp_locked(0);" in guarded_firewall_restart
assert guarded_firewall_restart.index("restart_firewall_rules(&router_mode)") < guarded_firewall_restart.index("upnp_status = firewall_status == 0 ?")
assert "status = start_firewall_ex();" in firewall_rules
assert "errno = saved_errno;" in guarded_firewall_restart
assert "miniupnpd_lifecycle_lock_finish(" in guarded_firewall_restart
print("Core firewall restore, rollback, cleanup, VPN gate and UPnP first-error propagation: PASS")

retained_log = compact(body(FIREWALL_SOURCE, "firewall_log_retained_restore_snapshots("))
assert "tx->cleanup_path_count" in retained_log
assert "tx->cleanup_paths[i]" in retained_log
assert "tx->snapshots[i].path" in retained_log
assert "firewall_core_restore_transaction.cleanup_failed" in firewall_rebuild
assert "partial cleanup paths retained" in firewall_rebuild
print("Firewall recovery and partial-cleanup path diagnostics: PASS")

hook_remove = compact(body(FIREWALL_HOOK_SOURCE, "firewall_hook_file_remove_with(char *staged_path,"))
assert "unlink_fn(staged_path)" in hook_remove
assert "rc_io_retry_on_eintr(saved_errno, &interruptions)" in hook_remove
assert "errno == ENOENT" in hook_remove
assert "return -1;" in hook_remove
assert "staged_path[0] = '\\0';" in hook_remove
assert "test_unlink_once" in FIREWALL_HOOK_TEST
assert "firewall_hook_file_remove_with(staged,test_unlink_once)==-1" in FIREWALL_HOOK_TEST
command_errno = compact(body(FIREWALL_COMMAND_STATUS_SOURCE, "firewall_command_status_to_errno("))
assert "return EIO;" in command_errno
assert "return system_errno;" in command_errno
assert "firewall_command_status_to_errno(-1, EACCES) == EACCES" in FIREWALL_COMMAND_STATUS_TEST
assert '#include "service_start_status.h"' in FIREWALL_SOURCE
hook_dispatch = compact(body(FIREWALL_SOURCE, "start_firewall_ex_locked(void)"))
assert len(re.findall(r"status\s*=\s*rc_first_service_start_status\(status,\s*hook_error\);", hook_dispatch)) >= 9
for hook in ("Shadowsocks firewall hook", "Persistent post-firewall hook", "Optware iptables update hook"):
    assert hook_dispatch.count(hook) >= 3
assert len(re.findall(r"hook_stage_status\s*!=\s*ENOENT", hook_dispatch)) == 3
assert "firewall_log_hook_cleanup_failure" in hook_dispatch
print("Optional firewall hook failure and staged-file cleanup propagation: PASS")


# AP-client WISP state is WAN-selection input. Keep configured identity
# independent of radio_x for WAN teardown, but preserve the old radio gate
# for consumers that need an ACTIVE WISP (reassociation/modem selection).
def tight(source: str) -> str:
    return "".join(source.split())


wisp_detector = tight(body(
    NET_WIFI_SOURCE, "int\nget_apcli_wisp_ifname_status("
))
snapshot_get = tight(body(
    NET_WIFI_SOURCE, "static int\nwireless_apcli_snapshot_get("
))
snapshot_int = tight(body(
    NET_WIFI_SOURCE, "static int\nwireless_apcli_snapshot_int("
))
snapshot_text = tight(body(
    NET_WIFI_SOURCE, "static int\nwireless_apcli_snapshot_text("
))
wisp_band = tight(body(
    NET_WIFI_SOURCE, "static int\nwireless_apcli_wisp_band_status("
))
active_snapshot = tight(body(
    NET_WIFI_SOURCE, "static int\nwireless_apcli_wisp_active_snapshot_status("
))
active_band = tight(body(
    NET_WIFI_SOURCE, "static int\nwireless_apcli_wisp_active_band_status("
))
active_resolver = tight(body(
    WIRELESS_POLICY_SOURCE, "wireless_apcli_wisp_active_resolve("
))
assert "nvram_transaction_get(" in snapshot_get
assert "return-1;" in snapshot_get
assert "rc_wan_nvram_copy_value(" in snapshot_int
assert "wireless_radio_nvram_int_status(1,0,text,0,value)" in snapshot_int
assert "rc_wan_nvram_copy_value(" in snapshot_text
for key in (
    "rt_mode_x", "rt_sta_wisp", "rt_sta_ssid",
    "wl_mode_x", "wl_sta_wisp", "wl_sta_ssid",
):
    assert key in wisp_band
for obsolete in ("radio_key", "radio_status", "radio_enabled",
                 "rt_radio_x", "wl_radio_x"):
    assert obsolete not in wisp_band
assert "wireless_apcli_wisp_config_resolve(" in wisp_band
for key in ("rt_mode_x", "rt_radio_x", "rt_sta_wisp", "rt_sta_ssid",
            "wl_mode_x", "wl_radio_x", "wl_sta_wisp", "wl_sta_ssid"):
    assert key in active_band
assert "if(radio_status==0&&radio_enabled)" in active_band
assert "if(wisp_status==0&&wisp_enabled)" in active_band
assert "wireless_apcli_wisp_active_resolve(" in active_band
assert "if(!radio_enabled)return0;" in active_resolver
assert "wireless_apcli_wisp_active_band_status(" in active_snapshot
assert "wireless_apcli_wisp_active_snapshot_status(&transaction,p_wisp_ifname)" in wisp_detector
assert "wireless_apcli_wisp_snapshot_status(&transaction,p_wisp_ifname)" not in wisp_detector
begin = wisp_detector.index("nvram_transaction_begin(&transaction)")
active = wisp_detector.index("wireless_apcli_wisp_active_snapshot_status(&transaction,p_wisp_ifname)")
end_transaction = wisp_detector.index("nvram_transaction_end(&transaction)")
assert begin < active < end_transaction
assert "if(nvram_transaction_end(&transaction)!=0)" in wisp_detector
assert "if(status==0)status=end_status;" in wisp_detector
assert "gotoread_failed;" in wisp_detector
assert "errno=status;" in wisp_detector
assert "wireless_nvram_get_int_status(" not in wisp_detector
assert "wireless_nvram_get_text_status(" not in wisp_detector
assert "test_apcli_wisp_active_resolve_preserves_radio_gate" in WIRELESS_TEST
assert "get_apcli_wisp_ifname_status(&wisp_ifname)" in tight(body(SERVICES_USB_SOURCE, "try_start_usb_modem_to_wan(void)"))
assert "if(wisp_status!=0)" in tight(body(SERVICES_USB_SOURCE, "try_start_usb_modem_to_wan(void)"))
assert "get_apcli_wisp_ifname_status(&wisp_ifname)" in tight(body(WAN_SOURCE, "select_usb_modem_to_wan(void)"))
assert "if(wisp_status!=0)" in tight(body(WAN_SOURCE, "select_usb_modem_to_wan(void)"))
config_wisp = tight(body(WAN_SOURCE, "config_apcli_wisp(void)"))
assert "get_apcli_wan_snapshot_status(0,man_ifname_nvram,sizeof(man_ifname_nvram),&wisp_ifname)" in config_wisp
assert "get_apcli_wisp_ifname_status(" not in config_wisp
assert "get_wan_unit_value_copy_status(" not in config_wisp
assert "get_apcli_wisp_ifname_status(&wisp_ifname)" in tight(body(WAN_SOURCE, "manual_wisp_reassoc(void)"))
# MAN and WISP identity are one decision tuple read from the same transaction.
wisp_snapshot = tight(body(NET_WIFI_SOURCE, "static int\nwireless_apcli_wisp_snapshot_status("))
# The old public API remains available to legacy callers. Restart reconciliation
# uses the same transaction engine but adds AP/router mode to the tuple.
restart_policy_source = (RC / "wireless_restart_policy.h").read_text()
restart_policy_snapshot = tight(body(
    restart_policy_source, "wireless_restart_apcli_wan_snapshot_read("
))
snapshot_order = (
    "operations->begin(context)",
    "operations->read_ap_mode(context,is_ap_mode)",
    "operations->read_wisp(context,p_wisp_ifname)",
    "operations->read_man(context,man_ifname,man_ifname_size)",
    "operations->end(context)",
)
assert all(token in restart_policy_snapshot for token in snapshot_order)
assert [restart_policy_snapshot.index(token) for token in snapshot_order] == sorted(
    restart_policy_snapshot.index(token) for token in snapshot_order
)
assert "if(!is_ap_mode||!*is_ap_mode)" in restart_policy_snapshot
assert "if(status==0)status=end_status;" in restart_policy_snapshot
assert "errno=status;" in restart_policy_snapshot

snapshot_internal = tight(body(
    NET_WIFI_SOURCE,
    "static int\nget_apcli_wan_snapshot_status_internal(int include_man_without_wisp,"
))
assert "wireless_restart_apcli_wan_snapshot_read(&wireless_apcli_wan_snapshot_ops,&transaction,include_man_without_wisp,is_ap_mode,man_ifname,man_ifname_size,p_wisp_ifname)" in snapshot_internal
mode_reader = tight(body(
    NET_WIFI_SOURCE, "static int\nwireless_apcli_wan_snapshot_read_mode(void *context,"
))
assert 'nvram_transaction_get(transaction,"wan_route_x",&mode_value)' in mode_reader
assert "rc_ap_mode_read_status(api_result,saved_errno,mode_value,is_ap_mode)" in mode_reader
assert "wireless_apcli_wisp_band_status(transaction,0,&is_wisp)" in wisp_snapshot or "wireless_apcli_wisp_band_status(transaction,1,&is_wisp)" in wisp_snapshot

apcli_wan_reconcile = tight(body(NET_WIFI_SOURCE, "check_apcli_wan_reconcile(int is_5g, int radio_on, int peer_restarted,"))
assert "get_apcli_wan_snapshot_with_mode_status(1,man_ifname_nvram,sizeof(man_ifname_nvram),&wisp_ifname,&is_ap_mode)" in apcli_wan_reconcile
assert "get_ap_mode_status(" not in apcli_wan_reconcile
assert "if(ifname_status!=0)" in apcli_wan_reconcile
assert "if(is_ap_mode)return0;" in apcli_wan_reconcile
assert "get_wan_unit_value_copy_status(" not in apcli_wan_reconcile
assert "get_apcli_wisp_ifname_status(" not in apcli_wan_reconcile
assert "wireless_restart_apcli_wan_transition_action(" in apcli_wan_reconcile
assert "startup_succeeded" in apcli_wan_reconcile
assert "operation_errno=wireless_restart_failure_errno(ifname_status,operation_errno);" in apcli_wan_reconcile
assert "rc_service_lifecycle_restore_errno(operation_errno);" in apcli_wan_reconcile
restart_test_source = (RC / "tests/wireless_restart_policy.c").read_text()
for test_name in (
    "test_apcli_snapshot_reads_mode_wisp_and_man_in_one_transaction",
    "test_apcli_snapshot_skips_router_only_reads_in_ap_mode",
    "test_apcli_snapshot_preserves_read_error_when_release_also_fails",
    "test_apcli_snapshot_invalidates_values_on_close_failure",
    "test_apcli_snapshot_begin_failure_does_not_read_or_release",
    "test_apcli_snapshot_rejects_invalid_mode_before_wisp_reads",
):
    assert test_name in restart_test_source
assert "test_apcli_wisp_config_resolve_preserves_staged_read_errors" in WIRELESS_TEST
assert "intget_apcli_wisp_ifname_status(constchar**p_wisp_ifname);" in tight(HEADER)

# AP-client startup must use one NVRAM generation for all routing selectors.
apcli_snapshot = tight(body(
    NET_WIFI_SOURCE,
    "wireless_apcli_start_snapshot_status(int is_5g, int radio_on,"
))
ordered = (
    "nvram_transaction_begin(&transaction)",
    "wireless_apcli_snapshot_int(&transaction,mode_key,&mode_value)",
    "wireless_apcli_snapshot_text(&transaction,ssid_key,ssid,sizeof(ssid))",
    "wireless_apcli_snapshot_binary_flag(&transaction,wisp_key,&wisp_enabled)",
    "wireless_apcli_snapshot_binary_flag(&transaction,sta_auto_key,&sta_auto_value)",
    "wireless_apcli_snapshot_text(&transaction,route_mode_key,route_mode,sizeof(route_mode))",
    "nvram_transaction_end(&transaction)",
    "wireless_apcli_start_snapshot_resolve(",
)
for token in ordered + (
    "if(wisp_status==0&&check_ap_mode)",
    "if(sta_auto_status==0&&wisp_enabled)",
    "if(status==0&&end_status!=0)status=end_status;",
):
    assert token in apcli_snapshot
assert [apcli_snapshot.index(token) for token in ordered] == sorted(
    apcli_snapshot.index(token) for token in ordered
)
assert "if(mode_snapshot_valid)" in apcli_snapshot
assert "wireless_radio_mode_x_resolve(0,mode_snapshot,&mode_value)" in apcli_snapshot
assert "mode_snapshot_valid!=0&&mode_snapshot_valid!=1" in apcli_snapshot
assert 'strcmp(route_mode,"IP_Bridged")==0' in tight(body(
    WIRELESS_POLICY_SOURCE,
    "wireless_apcli_start_snapshot_resolve("
))
assert "test_apcli_start_snapshot_resolve_is_coherent_and_fails_closed" in WIRELESS_TEST

for signature, band, need_router_mode in (
    ("start_wifi_apcli_wl_internal(int radio_on, int mode_snapshot_valid,", "1", "1"),
    ("start_wifi_apcli_rt_internal(int radio_on, int mode_snapshot_valid,", "0", "bridge_managed"),
):
    apcli_start = tight(body(NET_WIFI_SOURCE, signature))
    snapshot_call = (
        f"wireless_apcli_start_snapshot_status({band},radio_on,{need_router_mode},"
        "mode_snapshot_valid,mode_snapshot,&i_mode_x,&ssid_configured,"
        "&is_wisp,&is_ap_mode,&sta_auto)"
    )
    assert snapshot_call in apcli_start
    assert "get_ap_mode_status(&is_ap_mode)" not in apcli_start
    assert "wireless_nvram_get_int_status(" not in apcli_start
    assert "wireless_apcli_wisp_settings_status(" not in apcli_start
    assert "if(mode_status!=0){" in apcli_start
    assert "wireless_apcli_start_fail(ifname_apcli," in apcli_start
    assert "cleanup_failure_status_out" in apcli_start
    if band == "1" or need_router_mode == "bridge_managed":
        assert "wireless_apcli_bridge_attach_status(is_wisp,0,is_ap_mode,&bridge_attach_to_lan)" in apcli_start
    mode_resolve = "wireless_apcli_bridge_attach_status(is_wisp,0,is_ap_mode,&bridge_attach_to_lan)"
    mode_error = "cannotverifyAP/routermodeforWISPbridgemembership"
    mode_rollback = (
        "returnwireless_apcli_start_fail(ifname_apcli,1,-bridge_attach_status,cleanup_failure_status_out);"
        if band == "1" else
        "returnwireless_apcli_start_fail(ifname_apcli,bridge_managed,-bridge_attach_status,cleanup_failure_status_out);"
    )
    mode_ifup = "operation_status=wif_control(ifname_apcli,1);"
    mode_ifup_errno_capture = "operation_errno=errno;"
    mode_ifup_normalize = (
        "operation_status=wireless_radio_shutdown_operation_status("
        "operation_status,operation_errno);"
    )
    mode_ifup_failure_gate = "if(operation_status!=0){"
    mode_ifup_failure_return = (
        "returnwireless_apcli_start_fail(ifname_apcli,"
        f"{need_router_mode},operation_status,cleanup_failure_status_out);"
    )
    if band == "1" or need_router_mode == "bridge_managed":
        assert mode_resolve in apcli_start
        assert mode_error in apcli_start and mode_rollback in apcli_start
        assert apcli_start.index(mode_resolve) < apcli_start.index(mode_error)
        rollback_at = apcli_start.index(mode_rollback)
        mode_order = (
            apcli_start.index(mode_error),
            rollback_at,
            apcli_start.index("errno=0;", rollback_at),
            apcli_start.index(mode_ifup, rollback_at),
            apcli_start.index(mode_ifup_errno_capture, apcli_start.index(mode_ifup, rollback_at)),
            apcli_start.index(
                mode_ifup_normalize,
                apcli_start.index(mode_ifup_errno_capture, apcli_start.index(mode_ifup, rollback_at)),
            ),
            apcli_start.index(
                mode_ifup_failure_gate,
                apcli_start.index(mode_ifup_normalize, apcli_start.index(mode_ifup, rollback_at)),
            ),
            apcli_start.index(
                mode_ifup_failure_return,
                apcli_start.index(mode_ifup_failure_gate, apcli_start.index(mode_ifup, rollback_at)),
            ),
        )
        assert mode_order == tuple(sorted(mode_order))
    else:
        assert mode_resolve not in apcli_start

# Public startup entry points remain compatible; the optional LAN bridge
# transaction consumes the separate rollback-completeness return channel.
for public_signature, delegated_call in (
    ("start_wifi_apcli_wl(int radio_on)", "returnstart_wifi_apcli_wl_internal(radio_on,0,0,NULL,NULL);"),
    ("start_wifi_apcli_rt(int radio_on)", "returnstart_wifi_apcli_rt_internal(radio_on,0,0,NULL,NULL);"),
):
    assert delegated_call in compact_tokens(body(NET_WIFI_SOURCE, public_signature))
for public_signature, delegated_call in (
    ("start_wifi_apcli_wl_with_cleanup_status(int radio_on,", "returnstart_wifi_apcli_wl_internal(radio_on,0,0,NULL,cleanup_failure_status_out);"),
    ("start_wifi_apcli_rt_with_cleanup_status(int radio_on,", "returnstart_wifi_apcli_rt_internal(radio_on,0,0,NULL,cleanup_failure_status_out);"),
):
    wrapper = compact_tokens(body(NET_WIFI_SOURCE, public_signature))
    assert "if(!cleanup_failure_status_out)return-EINVAL;" in wrapper
    assert delegated_call in wrapper
for public_signature, delegated_call in (
    ("start_wifi_apcli_wl_with_mode_snapshot_and_cleanup_status(", "returnstart_wifi_apcli_wl_internal(radio_on,1,mode_x,NULL,cleanup_failure_status_out);"),
    ("start_wifi_apcli_rt_with_mode_snapshot_and_cleanup_status(", "returnstart_wifi_apcli_rt_internal(radio_on,1,mode_x,NULL,cleanup_failure_status_out);"),
):
    wrapper = compact_tokens(body(NET_WIFI_SOURCE, public_signature))
    assert "if(!cleanup_failure_status_out)return-EINVAL;" in wrapper
    assert "*cleanup_failure_status_out=0;" in wrapper
    assert delegated_call in wrapper
    assert public_signature in HEADER

apcli_cleanup = tight(body(
    NET_WIFI_SOURCE,
    "wireless_apcli_start_fail(const char *ifname, int bridge_managed,"
))
assert "wireless_apcli_start_cleanup_run(" in apcli_cleanup
assert "wireless_apcli_cleanup_interface_down" in apcli_cleanup
assert "wireless_apcli_cleanup_bridge_detach" in apcli_cleanup
assert apcli_cleanup.index("wireless_apcli_start_cleanup_run(") < apcli_cleanup.index(
    "if(interface_status!=0)"
) < apcli_cleanup.index("if(bridge_status!=0)")
assert "test_apcli_rollback_keeps_bridge_when_interface_stop_fails" in WIRELESS_TEST
assert "test_apcli_wisp_config_fails_closed" in WIRELESS_TEST
assert "test_apcli_wisp_bridge_membership_fails_closed" in WIRELESS_TEST

# detect_link's delayed modem recovery must retry checked-state and queue failures.
modem_notify = tight(body(USB_SOURCE, "notify_modem_on_wan_ether_link_changed(int has_link)"))
assert 'notify_rc_status("auto_wan_reconnect")' in modem_notify
assert "saved_errno=errno>0?errno:EIO;" in modem_notify
assert "returnstatus;" in modem_notify
assert "returnsaved_errno;" in modem_notify
assert "int  notify_modem_on_wan_ether_link_changed(int has_link);" in HEADER
modem_dispatch = tight(body(DETECT_LINK_SOURCE, "dl_handle_link_wan(void)"))
assert "detect_link_modem_reconnect_retry_status(" in modem_dispatch
assert "notify_modem_on_wan_ether_link_changed(dl_status_wan)" in modem_dispatch
assert "dl_modem_reconnect_retries=0;" in tight(DETECT_LINK_SOURCE)
assert "DETECT_LINK_MODEM_RECONNECT_MAX_RETRIES2U" in tight(MODEM_RECONNECT_POLICY_SOURCE)
for marker in ("test_failed_notifications_schedule_bounded_retries",
               "test_success_and_not_needed_state_clear_pending_retry",
               "test_invalid_outputs_fail_closed_without_partial_mutation"):
    assert marker in MODEM_RECONNECT_POLICY_TEST

# Legacy TTY/NDIS selection must validate complete no-follow metadata, not a partial fgets prefix.
legacy_node_finder = tight(body(USB_SOURCE, "find_modem_node("))
assert "modem_node_file_read_node_info(MODEM_NODE_DIR,node_name,&node_devnum,&node_pref)" in legacy_node_finder
for unsafe_reader in ("fopen(", "fgets(", "sprintf("):
    assert unsafe_reader not in legacy_node_finder
assert (
    "if(status!=0){read_error=modem_node_file_read_status_error(status);"
    "if(read_error!=0){errno=read_error;return-1;}continue;}"
    in legacy_node_finder
)
assert "errno=ENOENT;" in legacy_node_finder
assert "if(fetch_pref&&!node_pref)continue;" in legacy_node_finder
assert "if(devnum_out)*devnum_out=node_devnum;" in legacy_node_finder

metadata_parser = tight(body(MODEM_NODE_FILE_SOURCE, "modem_node_file_parse_identity_ex("))
assert "if(!have_pref||!have_devnum||!have_port_id||" in metadata_parser
node_info_reader = tight(body(MODEM_NODE_FILE_SOURCE, "modem_node_file_read_identity_ex("))
assert "openat(directory_fd,leaf,O_RDONLY|O_NOFOLLOW|O_NONBLOCK|O_CLOEXEC)" in node_info_reader
assert "fstat(fd,&file_stat)" in node_info_reader
assert "modem_node_file_parse_identity_ex(buffer,used,devnum,port_id,port_id_size,preferred_out)" in node_info_reader
assert "if(preferred_out)*preferred_out=0;" in node_info_reader
assert "test_modem_node_parser_requires_complete_identity_fields" in MODEM_NODE_TEST_SOURCE
for marker in (
    "modem_node_file_read_node_info(directory, \"ttyUSB0\"",
    "read_devnum == 7 && read_preferred == 1",
    "read_devnum == 0 && read_preferred == 0",
    "read_devnum == 7 && read_preferred == 0",
    "test_modem_node_parser_requires_complete_identity_fields(directory);",
):
    assert marker in MODEM_NODE_TEST_SOURCE

# The public QMI dispatcher owns the global lock and validates the physical modem.
qmi_control = tight(body(USB_SOURCE, "qmi_control_network(const char *control_node, int is_start)"))
assert "modem_qmi_session_lock_acquire(MODEM_QMI_SESSION_LOCK_PATH)" in qmi_control
assert "modem_node_file_read_identity(" in qmi_control
assert "modem_qmi_owner_session_preflight(" in qmi_control
assert "modem_qmi_owner_file_write(MODEM_NODE_DIR,usb_port_id,devnum)" in qmi_control
qmi_lock_at = qmi_control.index("modem_qmi_session_lock_acquire(")
qmi_identity_at = qmi_control.index("modem_node_file_read_identity(")
qmi_owner_at = qmi_control.index("modem_qmi_owner_session_preflight(")
qmi_owner_write_at = qmi_control.index("modem_qmi_owner_file_write(")
qmi_start_at = qmi_control.index("qmi_control_network_start(device_path)")
assert qmi_lock_at < qmi_identity_at < qmi_owner_at < qmi_owner_write_at < qmi_start_at
qmi_rollback = tight(body(USB_SOURCE, "qmi_control_network_rollback_start(char *device_path)"))
assert "qmi_control_network_stop_locked(device_path)" in qmi_rollback

# Stop reconnects to the exact persisted WDS CID via its lock-held helper.
qmi_stop = tight(body(USB_SOURCE, "qmi_control_network_stop_locked(char *device_path)"))
assert "get_qmi_handle(QMI_CLIENT_ID)" in qmi_stop
assert "get_qmi_handle(QMI_HANDLE_PDH)" in qmi_stop
assert "modem_qmi_stop_preflight(qmi_client_id,client_id_read_status,pdh_handle,pdh_read_status,&stop_required)" in qmi_stop
assert qmi_stop.count("get_qmi_handle(QMI_CLIENT_ID)") == 1
assert "snprintf(client_id_arg,sizeof(client_id_arg),\"wds,%d\",qmi_client_id)" in qmi_stop
assert qmi_stop.index("\"--set-client-id\",client_id_arg") < qmi_stop.index("\"--stop-network\"")
assert qmi_stop.index("modem_qmi_stop_preflight(") < qmi_stop.index("\"--stop-network\"")
stop_guard = qmi_stop.index("if(!stop_required){")
assert stop_guard < qmi_stop.index("return0;", stop_guard) < qmi_stop.index("snprintf(client_id_arg,", stop_guard)
assert "modem_qmi_owner_markers_absent(" in qmi_stop
assert "modem_qmi_owner_file_remove(MODEM_NODE_DIR)" in qmi_stop
assert "test_qmi_stop_preflight_uses_only_the_persisted_wds_client_id" in WAN_TEST
assert "modem_qmi_stop_preflight" in POLICY_SOURCE

# SIGTERM may interrupt zerocd at any point; do not run stdio/atexit from a handler.
zerocd_sigterm = tight(body(USB_SOURCE, "catch_sig_zerocd(int sig)"))
assert zerocd_sigterm == "if(sig==SIGTERM){_exit(0);}"

# Invalid zerocd CLI invocation is a usage failure, not a successful no-op.
zerocd_main = tight(body(USB_SOURCE, "zerocd_main(int argc, char **argv)"))
zerocd_arg_guard = zerocd_main[:zerocd_main.index("signal(SIGPIPE")]
assert "if(argc!=3||!argv||!argv[1]||!argv[2]){" in zerocd_arg_guard
assert 'Usage:zerocd[vid][pid]' in zerocd_arg_guard
assert "modem_node_parse_usb_id(argv[1],&i_vid)" in zerocd_arg_guard
assert "modem_node_parse_usb_id(argv[2],&i_pid)" in zerocd_arg_guard
assert "returnEINVAL;" in zerocd_arg_guard
assert "return0;" not in zerocd_arg_guard
assert zerocd_arg_guard.index("modem_node_parse_usb_id(argv[1],&i_vid)") < zerocd_main.index("daemon(0,0)")
assert "strtol(argv[1]" not in zerocd_main and "strtol(argv[2]" not in zerocd_main

print("QMI stop reuses the persisted WDS CID and fails closed without session ownership: PASS")

print("detect_link bounded modem reconnect retry and status propagation: PASS")

# Refusing modem removal must preserve the captured process-inventory errno
# across logmessage(), otherwise callers see the logger's errno instead.
remove_gate = body(USB_SOURCE, "usb_modem_require_no_active_process(const char *process_name)")
remove_gate_compact = compact(remove_gate)
remove_errno_capture = remove_gate_compact.index(
    "saved_errno = scan_error ? scan_error : EIO;"
)
remove_errno_publish = remove_gate_compact.index(
    "errno = saved_errno;", remove_errno_capture
)
remove_diagnostic = remove_gate_compact.index(
    'logmessage(LOGNAME, "refusing USB modem removal while %s is active or unknown (status=%d, errno=%d)", process_name, presence, saved_errno);',
    remove_errno_publish,
)
remove_restore = remove_gate_compact.index(
    "rc_service_lifecycle_restore_errno(saved_errno);", remove_diagnostic
)
remove_return = remove_gate_compact.index("return -1;", remove_restore)
assert (
    remove_errno_capture < remove_errno_publish < remove_diagnostic
    < remove_restore < remove_return
), "USB modem removal gate must restore the original process-inventory errno after diagnostics"
assert "test_usb_modem_process_gate_restores_scan_errno_after_logging" in WAN_TEST
assert "test_usb_modem_process_gate_restores_scan_errno_after_logging();" in WAN_TEST
