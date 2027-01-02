#!/usr/bin/env python3
"""Static contract checks for WAN VLAN and bridge configuration error handling."""
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]


def require(condition, message):
    if not condition:
        print(f"WAN VLAN/bridge contract: FAIL: {message}", file=sys.stderr)
        raise SystemExit(1)


def body(source, signature):
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 0
    for pos in range(brace, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[brace + 1:pos]
    raise AssertionError(f"unterminated function: {signature}")


rc = ROOT / "trunk/user/rc/src"
shared = ROOT / "trunk/user/shared/src"
net = (rc / "net.c").read_text()
wan = (rc / "net_wan.c").read_text()
lan = (rc / "net_lan.c").read_text()
bridge_policy = (shared / "bridge_membership_policy.h").read_text()
bridge_test = (shared / "tests/bridge_membership_policy.c").read_text()
bridge_ipv6_policy = (rc / "bridge_ipv6_policy.h").read_text()
bridge_ipv6_test = (rc / "tests/bridge_ipv6_policy.c").read_text()
rc_header = (rc / "rc.h").read_text()
netutils = (shared / "netutils.c").read_text()
netutils_header = (shared / "netutils.h").read_text()
vlan_policy = (rc / "vlan_interface_policy.h").read_text()
bridge_init_policy = (rc / "bridge_init_policy.h").read_text()
bridge_init_test = (rc / "tests/bridge_init_policy.c").read_text()
vlan_test = (rc / "tests/vlan_interface_policy.c").read_text()
wan_nvram_policy = (rc / "wan_nvram_status_policy.h").read_text()
wan_ipv4_startup_policy = (rc / "wan_ipv4_startup_snapshot_policy.h").read_text()
service_start_status = (rc / "service_start_status.h").read_text()
service_start_status_test = (rc / "tests/service_start_status.c").read_text()
dhcp_retry_policy = (rc / "dhcp_wan_route_transition_policy.h").read_text()
dhcp_retry_test = (rc / "tests/dhcp_wan_route_transition_policy.c").read_text()
wan_nvram_test = (rc / "tests/wan_nvram_status_policy.c").read_text()
route_status_policy = (rc / "route_status_policy.h").read_text()
route_status_test = (rc / "tests/route_status_policy.c").read_text()
vpn_server_restart_policy = (rc / "vpn_server_restart_policy.h").read_text()
viptv_policy = (rc / "wan_viptv_static_policy.h").read_text()
workflow = (ROOT / ".github/workflows/wan-route-status.yml").read_text()

require('#include "vlan_interface_policy.h"' in net,
        "net.c must use the tested VLAN interface error policy")
inspect_vlan = body(net, "inspect_vlan_iface(")
require("get_interface_flags(vlan_ifname)" in inspect_vlan and
        "vlan_interface_probe_result(flags, probe_errno, exists)" in inspect_vlan and
        "errno = status;" in inspect_vlan,
        "VLAN inspection must distinguish absence from probe errors and preserve errno")
flags_reader = body(netutils, "get_interface_flags(const char *ifname)")
flags_copy = flags_reader.index("if (copy_ifname(")
flags_copy_save = flags_reader.index(
    "saved_errno = errno > 0 ? errno : EIO;", flags_copy)
flags_copy_close = flags_reader.index("close(sockfd);", flags_copy)
flags_copy_restore = flags_reader.index(
    "errno = netutils_errno_after_close(-1, saved_errno);",
    flags_copy_close)
flags_ioctl = flags_reader.index("if (ioctl(sockfd, SIOCGIFFLAGS, &ifr) < 0)")
flags_ioctl_clear = flags_reader.rindex("errno = 0;", 0, flags_ioctl)
flags_ioctl_save = flags_reader.index(
    "saved_errno = interface_probe_ioctl_errno_status(-1, errno);", flags_ioctl)
flags_ioctl_close = flags_reader.index("close(sockfd);", flags_ioctl)
flags_ioctl_restore = flags_reader.index(
    "errno = netutils_errno_after_close(iflags, saved_errno);",
    flags_ioctl_close)
require(flags_copy_save < flags_copy_close < flags_copy_restore and
        flags_ioctl_clear < flags_ioctl < flags_ioctl_save <
        flags_ioctl_close < flags_ioctl_restore,
        "get_interface_flags() must clear stale errno and preserve ioctl/copy errors across socket close")

create_vlan = body(net, "create_vlan_iface_internal(")
for marker in ("vconfig_add_if(", "vconfig_egress_map(", "set_interface_mtu(",
               "set_interface_hwaddr(", "ifconfig(vlan_ifname, IFUP",
               "ifconfig(vlan_ifname, 0", "vconfig_del_if(", "return ret;"):
    require(marker in create_vlan, f"create_vlan_iface_internal() must propagate/rollback {marker}")
require("if (created_out)\n\t\t*created_out = 0;" in create_vlan and
        "if (created_out)\n\t\t*created_out = created;" in create_vlan and
        "*created_out = 1;" in create_vlan and
        "vlan_interface_retain_ownership(created, cleanup_status)" in create_vlan and
        "vlan_interface_cleanup_status(cleanup_down_status, cleanup_delete_status)" in " ".join(create_vlan.split()),
        "tracked VLAN creation must publish surviving ownership when self-rollback is incomplete")
require("inspect_vlan_iface(vlan_ifname, &vlan_exists)" in create_vlan and
        "is_interface_exist(vlan_ifname)" not in create_vlan,
        "VLAN creation must fail closed on unknown interface state")
require("int\ncreate_vlan_iface(" in net and
        "int create_vlan_iface(" in rc_header and
        "int create_vlan_iface_tracked(" in rc_header and
        "create_vlan_iface_internal(" in body(net, "create_vlan_iface_tracked("),
        "public and tracked VLAN creation declarations must return status")
remove_vlan = body(net, "remove_vlan_iface(const char *vlan_ifname")
require("ifconfig(vlan_ifname, 0" in remove_vlan and
        "return vconfig_del_if(vlan_ifname);" in remove_vlan and
        "int remove_vlan_iface(" in rc_header and
        "inspect_vlan_iface(vlan_ifname, &vlan_exists)" in remove_vlan and
        "is_interface_exist(vlan_ifname)" not in remove_vlan,
        "remove_vlan_iface must distinguish absent interfaces from inspection errors and report detach/delete errors")
for test_name in ("check_probe(0, 0, 0, 1)",
                  "check_probe(-1, ENODEV, 0, 0)",
                  "check_probe(-1, ENXIO, 0, 0)",
                  "check_probe(-1, EPERM, EPERM, 0)",
                  "check_probe(-1, 0, EIO, 0)",
                  "vlan_interface_cleanup_status(EIO, EBUSY)",
                  "vlan_interface_retain_ownership(1, EIO)",
                  "vlan_interface_retain_ownership(0, EIO)"):
    require(test_name in vlan_test, f"VLAN interface policy regression missing {test_name}")
require("vlan-interface-policy" in workflow and
        "tests/vlan_interface_policy.c" in workflow and
        "ASAN_OPTIONS=detect_leaks=1 /tmp/vlan-interface-policy" in workflow,
        "WAN workflow must compile and run VLAN interface sanitizer tests")

for name in ("br_set_param_int", "br_set_stp", "br_set_fd",
             "brport_set_param_int", "brport_set_m2u"):
    require(f"int\n{name}(" in netutils and
            f"extern int       {name}(" in netutils_header,
            f"{name} must return the sysfs write status")
require("return fput_int(bridge_path, value);" in body(netutils, "br_set_param_int("),
        "bridge sysfs writes must propagate fput_int failure")
require("return fput_int(brport_path, value);" in body(netutils, "brport_set_param_int("),
        "bridge-port sysfs writes must propagate fput_int failure")
bridge_internal = body(netutils, "br_add_del_if_internal(")
require("*changed_out = 0;" in bridge_internal and
        "bridge_membership_operation_changed(is_add, membership, ret)" in bridge_internal,
        "tracked bridge operation must report only a membership change made by its ioctl")
changed_pos = bridge_internal.index("*changed_out = bridge_membership_operation_changed")
race_pos = bridge_internal.index("if (ret < 0 && bridge_membership_race_is_idempotent(")
require(changed_pos < race_pos,
        "a raced-to-idempotent bridge request must not claim ownership of the change")
tracked_bridge = body(netutils, "br_add_del_if_tracked(")
require("if (!changed_out)" in tracked_bridge and
        "br_add_del_if_internal(" in tracked_bridge and
        "extern int       br_add_del_if_tracked(" in netutils_header,
        "tracked bridge membership API must validate and expose ownership")
require("bridge_membership_operation_changed" in bridge_policy and
        "expect_membership_change(" in bridge_test,
        "bridge membership ownership policy must have regression coverage")
m2u = body(netutils, "brport_set_m2u(")
m2u_reader = body(netutils, "brport_get_param_int(")
m2u_policy = body(bridge_policy, "bridge_port_m2u_apply_with_ops(")
require("bridge_port_m2u_apply_with_ops(" in m2u and
        "brport_get_param_int" in m2u and "syslog(LOG_ERR" in m2u,
        "M2U updates must snapshot before writes and report incomplete rollback")
m2u_reader_compact = " ".join(m2u_reader.split())
require('#include "process_io_retry_policy.h"' in netutils,
        "M2U snapshot reader must use shared bounded I/O policy")
for marker in ("process_io_open_with_retry(path, O_RDONLY, process_io_system_open, NULL)",
               "process_io_read(fd, buffer, sizeof(buffer) - 1)",
               "strtol(buffer, &end, 10)", "*value = (int)parsed"):
    require(marker in m2u_reader_compact,
            "M2U snapshot reader must parse bounded checked sysfs values: " + marker)
m2u_first_get = m2u_policy.index('get_param(ifname, "multicast_fast_leave"')
m2u_second_get = m2u_policy.index('get_param(ifname, "multicast_to_unicast"')
m2u_first_set = m2u_policy.index('set_param(ifname, "multicast_fast_leave"')
m2u_second_set = m2u_policy.index('set_param(ifname, "multicast_to_unicast"')
m2u_restore_second = m2u_policy.index('ifname, "multicast_to_unicast", old_to_unicast')
m2u_restore_first = m2u_policy.index('ifname, "multicast_fast_leave", old_fast_leave')
assert m2u_first_get < m2u_second_get < m2u_first_set < m2u_second_set
assert m2u_restore_second < m2u_restore_first
for test_name in (
    "test_m2u_update_snapshots_both_flags_before_mutation",
    "test_m2u_second_write_failure_restores_first_flag",
    "test_m2u_first_write_failure_restores_attempted_flag",
    "test_m2u_snapshot_rejects_non_boolean_flag_state",
    "test_m2u_rollback_failures_are_reported_without_losing_primary_errno",
    "test_m2u_snapshot_failure_does_not_mutate_either_flag",
    "test_m2u_repeated_target_state_is_idempotent",
):
    require(test_name in bridge_test and test_name + "();" in bridge_test,
            "M2U transactional regression missing " + test_name)
fd = body(netutils, "br_set_fd(")
require("INT_MAX / 100" in fd and "return br_set_param_int(" in fd,
        "bridge forward-delay conversion must reject integer overflow")

wan_start = body(wan, "start_wan_internal(int *remote_service_status_out)")
wan_start_abort = body(wan, "wan_start_abort_with_error_state(int failure_status)")
remote_start_abort = body(wan, "wan_start_abort_with_remote_service_status(int failure_status,")
remote_start_abort_compact = "".join(remote_start_abort.split())
require("if (failure_status == 0)" in wan_start_abort and
        "failure_status = EIO;" in wan_start_abort and
        "failure_errno = rc_service_start_status_errno(failure_status, errno);" in wan_start_abort and
        "set_wan_unit_error_status(0, 1)" in wan_start_abort and
        "status = rc_first_service_start_status(failure_status, publish_status);" in wan_start_abort and
        "rc_service_lifecycle_restore_errno(failure_errno);" in wan_start_abort and
        "return status;" in wan_start_abort,
        "pre-unit WAN abort must publish err=1 and restore the first failure errno after publication")
require("test_wan_abort_marker_publication_preserves_failure_errno" in service_start_status_test and
        "test_wan_abort_marker_publication_preserves_failure_errno();" in service_start_status_test,
        "WAN abort errno restoration regression missing")
require("wan_start_abort_with_error_state(failure_status)" in remote_start_abort and
        "if (remote_service_status_out)" in remote_start_abort and
        "*remote_service_status_out = status;" in remote_start_abort and
        "return status;" in remote_start_abort,
        "WAN startup abort wrapper must preserve the first failure and publish remote-service readiness")

reset_abort = wan_start.index("if (wan_vars_reset_status != 0)")
security_read = wan_start.index(
    'syncookies_read_result = nvram_get_checked("fw_syn_cook", &syncookies_value);'
)
security_parse = wan_start.index(
    "rc_network_sysctl_parse_syncookies_status(",
    security_read
)
security_abort = wan_start.index("if (nvram_status != 0)", security_parse)
security_abort_call = wan_start.index(
    "abort_status = wan_start_abort_with_remote_service_status(",
    security_abort
)
security_abort_errno = wan_start.index(
    "errno = nvram_status;", security_abort_call
)
security_abort_return = wan_start.index(
    "return abort_status;", security_abort_errno
)
tcp_policy_abort = wan_start.index("if (!rc_network_sysctl_tcp_syncookies_allows_wan(")
require(
    reset_abort < security_read < security_parse < security_abort <
    security_abort_call < security_abort_errno < security_abort_return <
    tcp_policy_abort,
    "WAN startup must reject unreadable/malformed SYN-cookie settings and restore their error after publishing the abort marker"
)
require(
    'get_nvram_int_checked_status(\n\t\t"fw_syn_cook"' not in wan_start,
    "WAN startup must not coerce a noncanonical SYN-cookie selector through the generic integer getter"
)
callback_abort = wan_start.index("if (create_cb_links() != 0)")
vinet_setup = wan_start.index("vlan_result = config_vinet_wan();")
wisp_setup = wan_start.index("vlan_result = config_apcli_wisp();")
viptv_setup = wan_start.index("vlan_result = launch_viptv_wan();")
for begin, end, label in (
    (reset_abort, security_read, "WAN protocol staging"),
    (security_abort, tcp_policy_abort, "TCP SYN-cookie setting read"),
    (tcp_policy_abort, callback_abort, "TCP SYN-cookie policy"),
    (callback_abort, vinet_setup, "PPP callback-link preparation"),
    (vinet_setup, wisp_setup, "WAN VLAN setup"),
    (wisp_setup, viptv_setup, "AP-client WISP migration"),
):
    failure_region = " ".join(wan_start[begin:end].split())
    if label in ("WAN VLAN setup", "AP-client WISP migration"):
        require(
            "abort_status = wan_start_abort_with_remote_service_status(" in failure_region and
            "rc_service_lifecycle_restore_errno(config_failure_errno);" in failure_region and
            "return abort_status;" in failure_region,
            label + " failure must preserve errno while publishing the WAN error marker")
    elif label == "TCP SYN-cookie setting read":
        require(
            "abort_status = wan_start_abort_with_remote_service_status(" in failure_region and
            "errno = nvram_status;" in failure_region and
            "return abort_status;" in failure_region,
            label + " failure must preserve the checked-read/parser status after publishing the WAN error marker")
    elif label == "TCP SYN-cookie policy":
        require(
            "abort_status = wan_start_abort_with_remote_service_status(" in failure_region and
            "if (wan_start_status < 0 && wan_start_failure_errno > 0)" in failure_region and
            "rc_service_lifecycle_restore_errno(wan_start_failure_errno);" in failure_region and
            "return abort_status;" in failure_region,
            label + " failure must restore the original sysctl errno after publishing the WAN error marker")
    else:
        require("return wan_start_abort_with_remote_service_status(" in failure_region,
                label + " failure must publish the WAN error marker before returning")
# The coherent unit-0 snapshot adds two pre-unit fail-closed exits:
# one for snapshot read failure and one for stale AP/bridge mode.
snapshot_read = "nvram_status = wan_ipv4_startup_snapshot_read(0, &startup_snapshot);"
snapshot_read_at = wan_start.index(snapshot_read)
snapshot_error_at = wan_start.index("if (nvram_status != 0)", snapshot_read_at)
snapshot_abort_at = wan_start.index(
    "return wan_start_abort_with_remote_service_status(",
    snapshot_error_at
)
ap_mode_gate_at = wan_start.index("if (startup_snapshot.is_ap_mode)", snapshot_abort_at)
ap_mode_abort_at = wan_start.index(
    "return wan_start_abort_with_remote_service_status(",
    ap_mode_gate_at
)
global_setup_at = wan_start.index("sysctl_status = set_tcp_syncookies(")
require(snapshot_read_at < snapshot_error_at < snapshot_abort_at <
        ap_mode_gate_at < ap_mode_abort_at < global_setup_at and
        "nvram_status, remote_service_status_out" in
        wan_start[snapshot_abort_at:ap_mode_gate_at] and
        "EAGAIN, remote_service_status_out" in
        wan_start[ap_mode_abort_at:global_setup_at],
        "WAN snapshot read failures and stale AP mode must abort before global setup")
require(wan_start.count("wan_start_abort_with_remote_service_status(") == 8,
        "all eight pre-unit WAN startup aborts must use the checked error-state publisher")
wan_start_compact = " ".join(wan_start.split())
wan_start_no_whitespace = "".join(wan_start.split())
empty_ifname_skip = wan_start.index("if (!wan_ifname_nvram[0])")
interface_copy = wan_start.index("ifname_status = wan_ifname_copy(", empty_ifname_skip)
interface_failure = wan_start.index("if (ifname_status != 0)", interface_copy)
interface_ready = wan_start.index("wan_interface_configured = 1;", interface_failure)
require("int wan_interface_configured = 0;" in wan_start and
        empty_ifname_skip < interface_copy < interface_failure < interface_ready and
        "route_status_wan_remote_service_status(wan_start_status, wan_interface_configured)" in wan_start_compact and
        "return wan_start_status;" in wan_start,
        "legacy empty WAN startup must remain a no-op while remote readiness opens only after interface validation")
require("route_status_wan_remote_service_status(int wan_start_status," in route_status_policy and
        "return wan_interface_configured ? 0 : ENODEV;" in route_status_policy and
        "test_unconfigured_wan_does_not_authorize_remote_services" in route_status_test and
        "test_unconfigured_wan_does_not_authorize_remote_services();" in route_status_test,
        "unconfigured WAN remote-listener authorization requires a fail-closed policy regression")
static_remote_status = "remote_service_status = route_status_static_wan_remote_service_status("
static_remote_ready = wan_start.index(static_remote_status)
static_remote_ready_publish = wan_start.index("remote_service_status_ready = 1;", static_remote_ready)
require("route_status_static_wan_remote_service_status(static_wan_pre_route_status,wan_err,wan_route_status)" in wan_start_no_whitespace and
        static_remote_ready < static_remote_ready_publish and
        "test_static_wan_remote_service_gate_ignores_optional_startup_failures" in route_status_test,
        "static IPoE remote readiness must use mandatory route prerequisites, not aggregate optional WAN diagnostics")
full_wan_restart = body(wan, "full_restart_wan_with_start_status(int *remote_service_status_out)")
full_wan_start = full_wan_restart.index("wan_start_status = start_wan_with_remote_service_status(")
full_wan_remote_status_initial = full_wan_restart.index("*remote_service_status_out = EIO;")
full_wan_remote_status_publish = full_wan_restart.index("*remote_service_status_out = wan_remote_service_status;")
full_wan_errno_capture = full_wan_restart.index("wan_start_errno = errno;", full_wan_start)
full_wan_l2tp_merge = full_wan_restart.index("return merge_l2tp_server_start_status(", full_wan_start)
require(full_wan_remote_status_initial < full_wan_start < full_wan_errno_capture < full_wan_remote_status_publish < full_wan_l2tp_merge and
        "status, wan_remote_service_status, wan_start_errno);" in full_wan_restart and
        "*remote_service_status_out = wan_start_status;" not in full_wan_restart and
        "full_restart_wan_with_start_status(&wan_remote_service_status)" in lan and
        "vpn_server_restart_wan_allows_start(wan_remote_service_status)" in lan and
        "vpn_server_restart_wan_allows_start(wan_start_status)" not in lan and
        "vpn_server_restart_wan_allows_start(int remote_service_status)" in vpn_server_restart_policy and
        "test_vpn_server_restart_uses_remote_wan_readiness" in route_status_test and
        "test_vpn_server_restart_uses_remote_wan_readiness();" in route_status_test,
        "LAN restart must gate the VPN listener on the current WAN remote-readiness result, not an aggregate diagnostic status")
print("WAN early startup error-state publication contract: PASS")

full_restart = body(wan, "full_restart_wan_with_start_status(int *remote_service_status_out)")
stop_wan_call = full_restart.index("status = stop_wan();")
stop_wan_gate = full_restart.index("if (status != 0)", stop_wan_call)
post_stop_restart = full_restart.index(
    "route_flush_status = rc_wan_route_flush_and_cache_apply(", stop_wan_gate)
wan_activation = full_restart.index("wan_start_status = start_wan_with_remote_service_status(", post_stop_restart)
post_stop_abort_region = full_restart[post_stop_restart:wan_activation]
require(stop_wan_call < stop_wan_gate < post_stop_restart < wan_activation and
        post_stop_abort_region.count("return wan_start_abort_with_error_state(") == 9 and
        "return status;" not in post_stop_abort_region and
        "return switch_vlan_status;" not in post_stop_abort_region,
        "full WAN restart must republish err=1 after every post-teardown abort, before start_wan()")

reconnect = body(wan, "try_wan_reconnect(int try_use_modem, long pause_in_seconds)")
reconnect_stop = reconnect.index("status = stop_wan();")
reconnect_stop_gate = reconnect.index("if (status != 0)", reconnect_stop)
reconnect_reset = reconnect.index("status = reset_wan_vars_status();", reconnect_stop_gate)
reconnect_detection = reconnect.index("detect_link_status = notify_reset_detect_link();", reconnect_reset)
reconnect_prestart_region = reconnect[reconnect_reset:reconnect_detection]
require(reconnect_stop < reconnect_stop_gate < reconnect_reset < reconnect_detection and
        reconnect_prestart_region.count("return wan_start_abort_with_error_state(") == 4 and
        "return status;" not in reconnect_prestart_region and
        "return 0;" in reconnect_prestart_region,
        "failed reconnect preparation after stop_wan() must republish err=1 while preserving the intentional delay return")

static_mtu_start = wan_start.index("if (wan_mtu >= 1300 && wan_mtu < 1500)")
static_mtu_end = wan_start.index('set_wan_unit_error_status(unit, wan_err);',
                                static_mtu_start)
static_mtu = wan_start[static_mtu_start:static_mtu_end]
mtu_failure = static_mtu.index("if (mtu_status != 0)")
mtu_error_flag = static_mtu.index("wan_err = 1;", mtu_failure)
mtu_status_merge = static_mtu.index("wan_start_status = rc_first_service_start_status(",
                                    mtu_failure)
address_gate = static_mtu.index("if (!wan_err) {")
address_setup = static_mtu.index("address_status = ifconfig(wan_ifname, IFUP, wan_addr, wan_mask);")
require(mtu_failure < mtu_error_flag < mtu_status_merge < address_gate < address_setup,
        "failed configured static MTU must set WAN error, preserve first status, and block address/route startup")

range_policy = body(wan_nvram_policy, "rc_wan_nvram_int_range_status(")
require("if (read_status != 0)" in range_policy and "*normalized = value;" in range_policy,
        "WAN checked range policy must preserve read errors and publish only validated output")
for test_name in ("test_checked_integer_range_preserves_valid_values_and_legacy_fallback",
                  "test_checked_integer_range_preserves_read_errors_and_output"):
    require(test_name in wan_nvram_test and test_name + "();" in wan_nvram_test,
            "WAN bridge range-policy test missing " + test_name)

mode_reader = body(wan, "get_wan_bridge_mode_status(")
mode_reader_compact = " ".join(mode_reader.split())
require('get_nvram_int_checked_status("wan_stb_x", &configured_mode)' in mode_reader_compact and
        "rc_wan_nvram_int_range_status(" in mode_reader,
        "WAN bridge mode must use checked reads and retain the disabled fallback")
iso_reader = body(wan, "get_wan_bridge_iso_mode_status(")
iso_reader_compact = " ".join(iso_reader.split())
require('get_nvram_int_checked_status("wan_stb_iso", &configured_isolation)' in iso_reader_compact and
        "rc_wan_nvram_int_range_status(" in iso_reader,
        "WAN bridge isolation must use checked reads and retain the no-isolation fallback")

soft_lan = body(wan, "config_soft_bridge_lan(int switch_bridge_mode)")
soft_lan_code = " ".join(soft_lan.split())
soft_snapshot = soft_lan_code.index("wan_vlan_nvram_snapshot_read(")
soft_snapshot_error = soft_lan_code.index("if (ret != 0)", soft_snapshot)
soft_snapshot_return = soft_lan_code.index("return ret;", soft_snapshot_error)
soft_mode_validation = soft_lan_code.index("rc_wan_nvram_int_range_status(", soft_snapshot_return)
soft_mode_match = soft_lan_code.index(
    "wan_vlan_bridge_mode_match_status(switch_bridge_mode, bridge_mode)",
    soft_mode_validation
)
soft_igmp = soft_lan_code.index("igmp_snoop = snapshot.ether_igmp;", soft_mode_match)
soft_m2u = soft_lan_code.index("wired_m2u = snapshot.ether_m2u;", soft_igmp)
soft_bridge_enabled = soft_lan_code.index("bridge_enabled = bridge_mode != SWAPI_WAN_BRIDGE_DISABLE;", soft_m2u)
soft_hwaddr_use = soft_lan_code.index(
    'lan_hwaddr = bridge_enabled ? snapshot.lan_hwaddr : "";', soft_bridge_enabled
)
first_lan_probe = soft_lan_code.index("vlan_flags = get_interface_flags(lan_ifname);")
require(soft_snapshot < soft_snapshot_error < soft_snapshot_return <
        soft_mode_validation < soft_mode_match < soft_igmp < soft_m2u < soft_bridge_enabled <
        soft_hwaddr_use < first_lan_probe,
        "LAN bridge selector, multicast and MAC settings must share one checked snapshot before VLAN inspection")
require("WAN_VLAN_SNAPSHOT_INCLUDE_SOFT_BRIDGE" in soft_lan and
        "wan_vlan_bridge_mode_match_status(switch_bridge_mode, bridge_mode)" in soft_lan and
        'get_nvram_int_checked_status("ether_igmp"' not in soft_lan and
        'get_nvram_int_checked_status("ether_m2u"' not in soft_lan and
        "get_wan_bridge_mode_status(&bridge_mode)" not in soft_lan and
        'rc_wan_nvram_copy_value( wan_nvram_checked_get_callback, NULL, "lan_hwaddr"' not in soft_lan_code,
        "LAN bridge must not split related configuration reads across NVRAM generations")
require("return -1;" not in soft_lan_code[first_lan_probe:],
        "LAN bridge VLAN inspection must preserve exact errno-style status")

soft_wan = body(wan, "config_soft_bridge_wan_internal(")
iso_read_pos = soft_wan.index("get_wan_bridge_iso_mode_status(&bwan_isolation)")
iso_error_return = soft_wan.index("return ret;", iso_read_pos)
first_wan_probe = soft_wan.index("get_interface_flags(br_ifname)")
require(iso_read_pos < iso_error_return < first_wan_probe and
        'nvram_get_int("wan_stb_iso")' not in soft_wan,
        "WAN bridge isolation read failures must abort before topology mutations")
isolation_value = soft_wan.index(
    "isolate_mode = bridge_port_isolation_mode_value("
)
wan_isolation_set = soft_wan.index(
    'brport_set_param_int(wan_ifname, "isolate_mode", isolate_mode)', isolation_value
)
wan_isolation_error = soft_wan.index("if (ret != 0)", wan_isolation_set)
wan_isolation_abort = soft_wan.index("goto rollback;", wan_isolation_error)
bwan_isolation_set = soft_wan.index(
    'brport_set_param_int(bwan_ifname, "isolate_mode", isolate_mode)', wan_isolation_abort
)
bwan_isolation_error = soft_wan.index("if (ret != 0)", bwan_isolation_set)
bwan_isolation_abort = soft_wan.index("goto rollback;", bwan_isolation_error)
bridge_up = soft_wan.index('ret = ifconfig(br_ifname, IFUP, "0.0.0.0", NULL);',
                          bwan_isolation_abort)
require(isolation_value < wan_isolation_set < wan_isolation_error <
        wan_isolation_abort < bwan_isolation_set < bwan_isolation_error <
        bwan_isolation_abort < bridge_up and
        "if (bwan_isolation == SWAPI_WAN_BWAN_ISOLATION_BETWEEN)" not in soft_wan and
        "bridge_port_isolation_mode_value" in bridge_policy and
        "none mode clears stale WAN isolate_mode" in bridge_test and
        "between mode enables WAN isolate_mode" in bridge_test,
        "WAN and WAN-side VLAN bridge ports must both receive the current isolation mode before bridge activation")

# WAN VLAN selector, bridge mode and dependent VID inputs must share one
# checked NVRAM generation; Hardware NAT takes a CPU-VID-only view.
wan_vid = body(wan, "get_vlan_vid_wan(void)")
wan_vid_code = " ".join(wan_vid.split())
wan_vid_snapshot = wan_vid_code.index("wan_vlan_nvram_snapshot_read(")
wan_vid_error = wan_vid_code.index("if (status != 0)", wan_vid_snapshot)
wan_vid_errno = wan_vid_code.index("wan_vlan_vid_policy_read_failure_result(status)", wan_vid_error)
wan_vid_cpu = wan_vid_code.index(
    "snapshot.vlan_filter_enabled ? snapshot.vlan_vid_cpu : 0", wan_vid_errno
)
wan_vid_pvid = wan_vid_code.index("phy_vlan_pvid_wan_get()", wan_vid_cpu)
require(wan_vid_snapshot < wan_vid_error < wan_vid_errno < wan_vid_cpu < wan_vid_pvid and
        "get_nvram_match_checked_status(" not in wan_vid and
        "get_nvram_int_checked_status(" not in wan_vid,
        "Hardware NAT WAN VID must consume one checked selector/CPU-VID snapshot before PVID fallback")

wan_vid_policy = (rc / "wan_vlan_vid_policy.h").read_text()
wan_vid_test = (rc / "tests/wan_vlan_vid_policy.c").read_text()
require("status = begin_transaction(context);" in wan_vid_policy and
        "end_status = end_transaction(context);" in wan_vid_policy and
        '"vlan_filter"' in wan_vid_policy and '"vlan_vid_cpu"' in wan_vid_policy and
        "current.vlan_filter_enabled" in wan_vid_policy and
        "WAN_VLAN_SNAPSHOT_INCLUDE_BRIDGE" in wan_vid_policy and
        '"wan_stb_iso"' in wan_vid_policy and
        "current.wan_bridge_isolation" in wan_vid_policy,
        "WAN VLAN policy must read bridge mode, isolation and dependent values under one transaction")
require("if (!memchr(text, '\\0', sizeof(text)))" in wan_vid_policy and
        'wan_vlan_nvram_snapshot_read_text(\n\t\t\t\tget_value, context, "vlan_filter"' in wan_vid_policy,
        "WAN VLAN integer and filter readers must bound callback buffers before parsing")
for case in (
    "test_wan_bridge_mode_must_match_switch_snapshot",
    "test_vlan_bridge_isolation_shares_one_generation",
    "test_vlan_bridge_disabled_skips_isolation_read",
    "test_vlan_bridge_isolation_read_failure_discards_snapshot",
):
    require(case in wan_vid_test and case + "();" in wan_vid_test,
            "WAN bridge isolation snapshot regression missing " + case)
require("return read_status > 0 ? -read_status : read_status;" in wan_vid_policy and
        "wan_vlan_bridge_mode_match_status" in wan_vid_policy and
        "wan_vlan_vid_policy_read_failure_result(EIO) == -EIO" in wan_vid_test and
        "wan_vlan_vid_policy_read_failure_result(ENODEV) == -ENODEV" in wan_vid_test,
        "WAN VLAN ID read-error mapping must have negative-errno regression coverage")
require("if (failure_status < 0)" in wan_vid_policy and
        "return -failure_status;" in wan_vid_policy and
        "return failure_status > 0 ? failure_status : EIO;" in wan_vid_policy and
        "wan_vlan_vid_policy_failure_errno(-EIO) == EIO" in wan_vid_test and
        "wan_vlan_vid_policy_failure_errno(-EINVAL) == EINVAL" in wan_vid_test and
        "wan_vlan_vid_policy_failure_errno(0) == EIO" in wan_vid_test,
        "negative WAN VLAN startup statuses must map back to their errno with regression coverage")

for case in (
    "test_vlan_selected_bridge_ports_share_one_generation",
    "test_vlan_disabled_skips_selected_bridge_port_settings",
    "test_vlan_selected_bridge_port_read_failure_closes_transaction",
):
    require(case in wan_vid_test and case + "();" in wan_vid_test,
            "WAN bridge port VLAN snapshot regression missing " + case)
require("WAN_VLAN_SNAPSHOT_INCLUDE_LAN4" in wan_vid_policy and
        "vlan_vid_lan%u" in wan_vid_policy and
        "vlan_pri_lan%u" in wan_vid_policy,
        "WAN VLAN snapshot policy must read selected LAN VID/priority keys under the same transaction")
require("WAN_VLAN_SNAPSHOT_INCLUDE_SOFT_BRIDGE" in wan_vid_policy and
        '"ether_igmp"' in wan_vid_policy and '"ether_m2u"' in wan_vid_policy and
        '"lan_hwaddr"' in wan_vid_policy and
        "wan_vlan_nvram_snapshot_read_text" in wan_vid_policy and
        "if (flags != WAN_VLAN_SNAPSHOT_INCLUDE_SOFT_BRIDGE)" in wan_vid_policy,
        "LAN soft-bridge settings must use one transaction without depending on unrelated VLAN filter/CPU VID values")
for case in (
    "test_soft_bridge_configuration_shares_one_generation",
    "test_soft_bridge_disabled_mode_skips_mac_read",
    "test_soft_bridge_snapshot_failure_discards_all_values",
):
    require(case in wan_vid_test and case + "();" in wan_vid_test,
            "LAN soft-bridge snapshot regression missing " + case)
for case in (
    "test_vlan_enabled_inputs_share_one_generation",
    "test_vlan_disabled_path_skips_unused_options",
    "test_vlan_missing_selector_preserves_disabled_default",
    "test_vlan_cpu_only_snapshot_skips_other_fields",
    "test_vlan_snapshot_get_failure_closes_transaction_and_discards_values",
    "test_vlan_snapshot_end_failure_discards_values",
    "test_vlan_unterminated_filter_closes_transaction_without_partial_values",
    "test_vlan_unterminated_integer_closes_transaction_without_partial_values",
    "test_vlan_malformed_integer_closes_transaction_without_partial_values",
):
    require(case in wan_vid_test and case + "();" in wan_vid_test,
            "WAN VLAN snapshot regression missing " + case)


require("if (status < -1)" in service_start_status and
        "return -status;" in service_start_status and
        "if (status == -1 && operation_errno > 0)" in service_start_status and
        "rc_service_start_status_errno(-EINVAL, 0) == EINVAL" in service_start_status_test and
        "rc_service_start_status_errno(-1, ENOENT) == ENOENT" in service_start_status_test and
        "rc_service_start_status_errno(-1, 0) == EIO" in service_start_status_test,
        "WAN startup must normalize positive/negative errno statuses and raw -1 using captured errno")

start_wan = body(wan, "start_wan_internal(int *remote_service_status_out)")
start_wan_code = " ".join(start_wan.split())
for call, label in (
    ("config_vinet_wan()", "WAN VLAN setup"),
    ("config_apcli_wisp()", "AP-client WISP migration"),
):
    call_pos = start_wan_code.index("vlan_result = " + call)
    errno_clear = start_wan_code.rfind("errno = 0;", 0, call_pos)
    error_gate = start_wan_code.index("if (vlan_result != 0)", call_pos)
    capture = start_wan_code.index(
        "config_failure_errno = rc_service_start_status_errno(vlan_result, errno);",
        error_gate,
    )
    diagnostic = start_wan_code.index("logmessage(LOGNAME,", capture)
    cleanup = start_wan_code.index("cleanup_status = remove_cb_links(1);", diagnostic)
    abort = start_wan_code.index(
        "abort_status = wan_start_abort_with_remote_service_status(",
        cleanup,
    )
    restore_errno = start_wan_code.index(
        "rc_service_lifecycle_restore_errno(config_failure_errno);", abort
    )
    ret = start_wan_code.index("return abort_status;", restore_errno)
    require(errno_clear < call_pos < error_gate < capture < diagnostic <
            cleanup < abort < restore_errno < ret,
            label + " must preserve its original errno through diagnostics/rollback and the outer abort")
require("config_failure_errno, abort_status;" in start_wan_code,
        "WAN config aborts must declare saved errno and final status before operations")

# IPTV startup must not combine its CPU/IPTV VIDs and IPTV priority from
# separate NVRAM generations.
viptv = body(wan, "launch_viptv_wan(void)")
viptv_code = " ".join(viptv.split())
viptv_snapshot = viptv_code.index("ret = wan_vlan_nvram_snapshot_read(")
viptv_error = viptv_code.index("if (ret != 0)", viptv_snapshot)
viptv_return = viptv_code.index("return ret;", viptv_error)
viptv_cpu = viptv_code.index("vlan_vid[0] = snapshot.vlan_vid_cpu;", viptv_return)
viptv_iptv = viptv_code.index("vlan_vid[1] = snapshot.vlan_vid_iptv;", viptv_cpu)
viptv_priority = viptv_code.index("vlan_pri = snapshot.vlan_pri_iptv", viptv_iptv)
viptv_pvid = viptv_code.index("phy_vlan_pvid_wan_get()", viptv_priority)
viptv_identity = viptv_code.index('get_wan_unit_value_copy_status(0, "viflast"', viptv_pvid)
require(viptv_snapshot < viptv_error < viptv_return < viptv_cpu <
        viptv_iptv < viptv_priority < viptv_pvid < viptv_identity and
        "WAN_VLAN_SNAPSHOT_INCLUDE_IPTV" in viptv_code and
        "WAN_VLAN_SNAPSHOT_INCLUDE_IPTV_PRIORITY" in viptv_code and
        'get_nvram_int_checked_status("vlan_vid_cpu"' not in viptv_code and
        'get_nvram_int_checked_status("vlan_vid_iptv"' not in viptv_code and
        'get_nvram_int_checked_status("vlan_pri_iptv"' not in viptv_code and
        'rc_wan_nvram_copy_value(wan_nvram_checked_get_callback, NULL, "vlan_filter"' not in viptv_code,
        "IPTV VLAN startup must snapshot CPU/IPTV VIDs and IPTV priority before identity or interface changes")
require("WAN_VLAN_SNAPSHOT_INCLUDE_IPTV_PRIORITY" in wan_vid_policy and
        '"vlan_pri_iptv"' in wan_vid_policy and
        "test_iptv_vlan_priority_shares_vid_generation" in wan_vid_test and
        "test_iptv_vlan_priority_shares_vid_generation();" in wan_vid_test and
        "test_iptv_priority_read_failure_closes_transaction" in wan_vid_test and
        "test_iptv_priority_read_failure_closes_transaction();" in wan_vid_test,
        "IPTV VLAN priority snapshot must be covered by success and read-failure regressions")
require("test_iptv_bridge_isolation_shares_vid_generation" in wan_vid_test and
        "test_iptv_bridge_isolation_shares_vid_generation();" in wan_vid_test and
        "snapshot.wan_bridge_isolation == 2" in wan_vid_test,
        "IPTV selector/isolation and VID/priority must share one generation in the C regression")

# The complete WAN setup consumes bridge mode, filter, CPU/IPTV VID and
# priority from one transaction before changing interface/switch state.
vinet = body(wan, "config_vinet_wan(void)")
vinet_code = " ".join(vinet.split())
snapshot_call = vinet_code.index("ret = wan_vlan_nvram_snapshot_read(")
snapshot_failure = vinet_code.index("if (ret != 0)", snapshot_call)
snapshot_return = vinet_code.index("return ret;", snapshot_failure)
filter_value = vinet_code.index("is_vlan_filter = snapshot.vlan_filter_enabled;", snapshot_return)
cpu_vid_value = vinet_code.index("vlan_vid[0] = snapshot.vlan_vid_cpu;", filter_value)
iptv_vid_value = vinet_code.index("vlan_vid[1] = snapshot.vlan_vid_iptv;", cpu_vid_value)
priority_value = vinet_code.index("vlan_pri = snapshot.vlan_pri_cpu", iptv_vid_value)
pvid_read = vinet_code.index("pvid_result = phy_vlan_pvid_wan_get();")
pvid_failure_gate = vinet_code.index(
    "if (pvid_result < 0 || !is_vlan_vid_valid(pvid_result))", pvid_read
)
pvid_errno_map = vinet_code.index(
    "pvid_failure_errno = wan_vlan_vid_policy_failure_errno(ret);",
    pvid_failure_gate,
)
pvid_diagnostic = vinet_code.index(
    "cannot configure WAN VLANs: switch PVID read failed", pvid_errno_map
)
pvid_errno_restore = vinet_code.index(
    "rc_service_lifecycle_restore_errno(pvid_failure_errno);", pvid_diagnostic
)
pvid_return = vinet_code.index("return ret;", pvid_errno_restore)
require(pvid_read < pvid_failure_gate < pvid_errno_map < pvid_diagnostic <
        pvid_errno_restore < pvid_return,
        "WAN PVID failure must restore the negative-errno cause after diagnostics and before returning")
first_vlan_change = vinet_code.index("hw_vlan_tx_map(6, vlan_vid[0])")
require(snapshot_call < snapshot_failure < snapshot_return < filter_value <
        cpu_vid_value < iptv_vid_value < priority_value < pvid_read < first_vlan_change and
        "WAN_VLAN_SNAPSHOT_INCLUDE_IPTV" in vinet_code and
        "WAN_VLAN_SNAPSHOT_INCLUDE_PRIORITY" in vinet_code and
        "WAN_VLAN_SNAPSHOT_INCLUDE_BRIDGE" in vinet_code and
        "rc_wan_nvram_int_range_status(0, snapshot.wan_bridge_mode" in vinet_code and
        "get_wan_bridge_mode_status(&bridge_mode)" not in vinet_code,
        "WAN VLAN setup must use one transaction-bound selector/bridge/VID/priority snapshot before mutation")
for key in ("vlan_filter", "vlan_vid_cpu", "vlan_vid_iptv",
            "vlan_pri_cpu", "wan_stb_x"):
    require(f'nvram_get_int("{key}")' not in vinet_code and
            f'nvram_match("{key}"' not in vinet_code,
            f"WAN VLAN setup must not independently read {key} after the coherent snapshot")
snapshot_begin = body(wan, "wan_vlan_nvram_snapshot_begin(void *context)")
snapshot_get = body(wan, "wan_vlan_nvram_snapshot_get(void *context,")
snapshot_end = body(wan, "wan_vlan_nvram_snapshot_end(void *context)")
snapshot_begin_code = " ".join(snapshot_begin.split())
snapshot_get_code = " ".join(snapshot_get.split())
snapshot_end_code = " ".join(snapshot_end.split())
require("wan_nvram_transaction_begin_callback(context)" in snapshot_begin_code and
        "rc_wan_nvram_write_status(api_result, saved_errno)" in snapshot_begin_code and
        "wan_nvram_transaction_get_callback(context, name, &stored_value)" in snapshot_get_code and
        "rc_wan_nvram_copy_text(stored_value, value, value_size)" in snapshot_get_code and
        "rc_wan_nvram_read_status(api_result, saved_errno)" in snapshot_get_code and
        "wan_nvram_transaction_end_callback(context)" in snapshot_end_code and
        "rc_wan_nvram_write_status(api_result, saved_errno)" in snapshot_end_code,
        "WAN VLAN transaction adapters must preserve read/copy/close failures")

config_bridge = body(lan, "config_bridge(int is_ap_mode)")
config_bridge_code = " ".join(config_bridge.split())
bridge_snapshot = body(
    lan, "lan_bridge_multicast_nvram_snapshot(int is_ap_mode,"
)
bridge_snapshot_code = " ".join(bridge_snapshot.split())
bridge_snapshot_compact = "".join(bridge_snapshot.split())
igmp_read = 'lan_nvram_snapshot_int_status(&transaction, "ether_igmp", igmp_snoop)'
m2u_read = 'lan_nvram_snapshot_int_status(&transaction, "ether_m2u", wired_m2u)'
mr_read = 'lan_nvram_snapshot_match_status(&transaction, "mr_enable_x", "1", mr_enable)'
igmp_static_port_read = 'lan_nvram_snapshot_int_status(&transaction, "ether_uport", igmp_static_port)'
igmp_pos = bridge_snapshot_compact.index("lan_nvram_snapshot_int_status(&transaction,\"ether_igmp\",igmp_snoop)")
m2u_pos = bridge_snapshot_compact.index("lan_nvram_snapshot_int_status(&transaction,\"ether_m2u\",wired_m2u)")
mr_pos = bridge_snapshot_compact.index("lan_nvram_snapshot_match_status(&transaction,\"mr_enable_x\",\"1\",mr_enable)")
port_pos = bridge_snapshot_compact.index("lan_nvram_snapshot_int_status(&transaction,\"ether_uport\",igmp_static_port)")
snapshot_begin = bridge_snapshot_compact.index("lan_dhcp_snapshot_begin(&transaction)")
snapshot_end = bridge_snapshot_compact.index("lan_dhcp_snapshot_end(&transaction)")
require(
    snapshot_begin < igmp_pos < m2u_pos < mr_pos < port_pos < snapshot_end and
    "if(status==0&&!is_ap_mode)" in bridge_snapshot_compact and
    "if(status==0&&is_ap_mode)" in bridge_snapshot_compact and
    "if(status==0&&end_status!=0)" in bridge_snapshot_compact and
    "if(status!=0)gotofailed;" in bridge_snapshot_compact,
    "LAN bridge IGMP, multicast-to-unicast, multicast-router and AP static-port values must be read and closed in one checked NVRAM generation")
snapshot_call = config_bridge_code.index("lan_bridge_multicast_nvram_snapshot(")
snapshot_error = config_bridge_code.index("if (status != 0)", snapshot_call)
snapshot_return = config_bridge_code.index("return status;", snapshot_error)
first_apply = config_bridge_code.index("rc_bridge_config_apply(")
require(snapshot_call < snapshot_error < snapshot_return < first_apply,
        "LAN bridge NVRAM snapshot failures must abort before bridge configuration")
require("lan_wan_bridge_mode_snapshot_status(&transaction,bridge_mode)" in bridge_snapshot_compact and
        "get_wan_bridge_mode()" not in bridge_snapshot_code and
        "lan_wan_bridge_mode_status(&bridge_mode)" not in config_bridge_code and
        "bridge_mode_override_valid" in bridge_snapshot_code and
        "if(status==0&&!is_ap_mode){if(bridge_mode_override_valid)" in bridge_snapshot_compact and
        "lan_bridge_config_mode_override_valid" in config_bridge_code,
        "GMAC2 LAN bridge multicast must reuse the startup switch VLAN snapshot selector instead of rereading wan_stb_x")
for old_read in ('nvram_get_int("ether_igmp")','nvram_get_int("ether_m2u")',
                 'nvram_get_int("ether_uport")','nvram_match("mr_enable_x", "1")',
                 'lan_nvram_get_int_status("ether_igmp"', 'lan_nvram_get_int_status("ether_m2u"',
                 'lan_nvram_get_int_status("ether_uport"', 'lan_nvram_get_match_status("mr_enable_x"'):
    require(old_read not in config_bridge_code and old_read not in bridge_snapshot_code,
            f"LAN bridge must not perform independent NVRAM reads for {old_read}")

switch_vlan = body(lan, "switch_config_vlan_internal(int first_call, int *bridge_mode_out)")
switch_vlan_code = " ".join(switch_vlan.split())
require("int status;" in switch_vlan_code,
        "switch VLAN snapshot status must be declared locally")

# All VLAN/bridge selectors must be copied from one transaction generation.
vlan_snapshot = body(lan, "lan_switch_vlan_nvram_snapshot(")
vlan_snapshot_code = " ".join(vlan_snapshot.split())
vlan_snapshot_compact = "".join(vlan_snapshot.split())
snapshot_order = [
    "lan_dhcp_snapshot_begin(&transaction)",
    "lan_wan_bridge_mode_snapshot_status(&transaction,bridge_mode)",
    "lan_wan_bridge_iso_mode_snapshot_status(&transaction,*bridge_mode,bwan_isolation)",
    'rc_wan_nvram_copy_value(lan_dhcp_snapshot_get,&transaction,"vlan_filter",vlan_filter_text,sizeof(vlan_filter_text))',
    "rc_bridge_init_vlan_filter_value_status(status,vlan_filter_text,is_vlan_filter)",
]
snapshot_positions = [vlan_snapshot_compact.index(item) for item in snapshot_order]
require(snapshot_positions == sorted(snapshot_positions),
        "switch VLAN mode, isolation and filter flag must be read in one ordered NVRAM transaction")
for key in (
    "vlan_vid_cpu", "vlan_vid_iptv", "vlan_vid_lan1", "vlan_vid_lan2",
    "vlan_vid_lan3", "vlan_vid_lan4", "vlan_pri_cpu", "vlan_pri_iptv",
    "vlan_pri_lan1", "vlan_pri_lan2", "vlan_pri_lan3", "vlan_pri_lan4",
    "vlan_tag_lan1", "vlan_tag_lan2", "vlan_tag_lan3", "vlan_tag_lan4",
):
    require(f'"{key}"' in vlan_snapshot_code,
            f"switch VLAN snapshot must include {key}")
require("if (*is_vlan_filter)" in vlan_snapshot_code and
        "lan_nvram_snapshot_int_before_vlan_apply(" in vlan_snapshot_code,
        "VLAN detail keys must only be read when VLAN filtering is enabled")
require('char vlan_filter_text[32] = {0};' in vlan_snapshot_code and
        'lan_nvram_snapshot_match_status(&transaction, "vlan_filter", "1"' not in vlan_snapshot_code and
        "rc_bridge_init_vlan_filter_value_status" in vlan_snapshot_code,
        "LAN VLAN filter selector must reject malformed persisted values before switch/PHY setup")
for marker in (
    "test_vlan_filter_selector_rejects_noncanonical_values",
    'rc_bridge_init_vlan_filter_value_status(0, "2", &enabled) == EINVAL',
    'rc_bridge_init_vlan_filter_value_status(0, "01", &enabled) == EINVAL',
):
    require(marker in bridge_init_test, marker)
require("vlan_pri[vlan_pri_indexes[i]] &= 0x07;" not in vlan_snapshot_code,
        "invalid persisted VLAN priorities must not be silently truncated")
priority_loop = vlan_snapshot_code.index("for (i = 0; i < sizeof(vlan_pri_names)")
priority_read = vlan_snapshot_code.index("lan_nvram_snapshot_int_before_vlan_apply(", priority_loop)
priority_validate = vlan_snapshot_code.index("rc_bridge_init_vlan_priority_status(", priority_loop)
require(priority_read < priority_validate,
        "each VLAN priority must be validated after its checked snapshot read")
require("invalid switch VLAN priority %s before hardware programming" in vlan_snapshot_code,
        "invalid VLAN priority must abort before switch/PHY programming")
require("test_vlan_priority_snapshot_rejects_truncating_values" in bridge_init_test,
        "bridge regression must cover invalid VLAN priority values")
snapshot_end = vlan_snapshot_compact.index("lan_dhcp_snapshot_end(&transaction)")
require(snapshot_positions[-1] < snapshot_end and
        "if(end_status!=0&&status==0)" in vlan_snapshot_compact and
        "if(status!=0)" in vlan_snapshot_compact,
        "switch VLAN snapshot close failures must abort before hardware configuration")
require("nvram_get_checked(" not in vlan_snapshot_code and
        "lan_nvram_get_int_status(" not in vlan_snapshot_code and
        "lan_nvram_get_match_status(" not in vlan_snapshot_code,
        "switch VLAN snapshot must not mix independent NVRAM reads")

snapshot_call = switch_vlan_code.index("lan_switch_vlan_nvram_snapshot(")
first_rule_apply = switch_vlan_code.index("rc_bridge_vlan_topology_apply(")
require(snapshot_call < first_rule_apply and
        "if (status != 0)" in switch_vlan_code and
        "return status;" in switch_vlan_code,
        "switch VLAN snapshot failures must abort before hardware VLAN/bridge programming")
for key in ("vlan_vid_cpu", "vlan_vid_iptv", "vlan_vid_lan1", "vlan_vid_lan2",
            "vlan_vid_lan3", "vlan_vid_lan4", "vlan_pri_cpu", "vlan_pri_iptv",
            "vlan_pri_lan1", "vlan_pri_lan2", "vlan_pri_lan3", "vlan_pri_lan4",
            "vlan_tag_lan1", "vlan_tag_lan2", "vlan_tag_lan3", "vlan_tag_lan4"):
    require(f'nvram_get_int("{key}")' not in switch_vlan_code,
            f"switch VLAN setup must not collapse NVRAM errors for {key}")
require("lan_nvram_get_int_before_vlan_apply(" not in switch_vlan_code and
        "lan_wan_bridge_mode_status(" not in switch_vlan_code and
        "lan_wan_bridge_iso_mode_status(" not in switch_vlan_code,
        "switch VLAN setup must consume the atomic snapshot rather than independent getters")

vlan_rule_validator = body(bridge_init_policy, "rc_bridge_init_vlan_rule_status(")
require("vid < 0 || vid > 4094" in vlan_rule_validator and
        "priority < 0 || priority > 7" in vlan_rule_validator and
        "tagged != 0 && tagged != 1" in vlan_rule_validator,
        "VLAN rule preflight must enforce VID, PCP and tag argument ranges")
vlan_transaction = body(bridge_init_policy, "rc_bridge_vlan_topology_apply(")
preflight_loop = vlan_transaction.index("for (rule_id = 0; rule_id < rule_count; ++rule_id)")
preflight_validate = vlan_transaction.index("status = rc_bridge_init_vlan_rule_status(", preflight_loop)
preflight_error = vlan_transaction.index("if (status != 0)", preflight_validate)
preflight_abort = vlan_transaction.index("return status;", preflight_error)
quiesce = vlan_transaction.index("status = ops->power_wan(0);")
rule_loop = vlan_transaction.index(
    "for (rule_id = 0; rule_id < rule_count; ++rule_id)", preflight_abort
)
first_rule = vlan_transaction.index("status = ops->set_vlan_rule(", rule_loop)
first_rule_error = vlan_transaction.index("if (status != 0)", first_rule)
first_rule_abort = vlan_transaction.index("return status;", first_rule_error)
bridge_mode = vlan_transaction.index("status = ops->set_bridge_mode(", rule_loop)
bridge_mode_result = vlan_transaction.index(
    "return rc_bridge_init_operation_status(status, operation_errno);", bridge_mode
)
require(preflight_loop < preflight_validate < preflight_error < preflight_abort < quiesce <
        rule_loop < first_rule < first_rule_error < first_rule_abort < bridge_mode < bridge_mode_result and
        vlan_transaction.count("rc_bridge_init_vlan_rule_status(") == 1 and
        vlan_transaction.count("errno = 0;") == 3 and
        vlan_transaction.count("rc_bridge_init_operation_status(") == 3,
        "all VLAN rules must pass preflight before WAN quiesce; callback failures still abort and bridge mode remains last")
for marker in (
    "test_vlan_topology_rejects_invalid_rules_before_wan_quiesce",
    "{ 10, 0, 1 }, { -1, 0, 1 }",
    "{ 10, 0, 1 }, { 4095, 0, 1 }",
    "{ 10, 0, 1 }, { 20, -1, 1 }",
    "{ 10, 0, 1 }, { 20, 8, 1 }",
    "{ 10, 0, 1 }, { 20, 0, -1 }",
    "{ 10, 0, 1 }, { 20, 0, 2 }",
    "assert(switch_action_count == 0);",
):
    require(marker in bridge_init_test, "VLAN rule preflight regression missing " + marker)
switch_startup = body(lan, "init_bridge(int is_ap_mode, int *switch_wan_status)")
switch_startup_compact = " ".join(switch_startup.split())
require("if (switch_wan_status) *switch_wan_status = EIO;" in switch_startup_compact and
        "int switch_config_status = 0;" in switch_startup_compact and
        "switch_vlan_setup_status" not in switch_startup_compact,
        "switch WAN readiness must default closed and preserve aggregate switch status before bridge preflight")
vlan_config = switch_startup_compact.index("RC_BRIDGE_CAPTURE_STATUS(operation_status, switch_config_vlan(1));")
vlan_aggregate = switch_startup_compact.index("switch_config_status = rc_first_service_start_status( switch_config_status, operation_status);", vlan_config)
vlan_record = switch_startup_compact.index('rc_bridge_init_record(&bridge_status, "switch VLAN setup", operation_status);', vlan_aggregate)
switch_aggregations = []
for switch_call in ("operation_status = switch_config_base();", "operation_status = switch_config_storm();", "operation_status = switch_config_link();"):
    call_pos = switch_startup_compact.index(switch_call)
    aggregate_pos = switch_startup_compact.index("switch_config_status = rc_first_service_start_status( switch_config_status, operation_status);", call_pos)
    switch_aggregations.append((call_pos, aggregate_pos))
    require(call_pos < aggregate_pos, "switch setup result must be aggregated before PHY reconciliation")
phy_reconcile = switch_startup_compact.index("switch_power_status = rc_bridge_init_switch_phy_reconcile(")
wan_publish = switch_startup_compact.index("*switch_wan_status = rc_bridge_init_wan_readiness_status(", phy_reconcile)
require(vlan_config < vlan_aggregate < vlan_record and
        all(vlan_record < call < aggregate < phy_reconcile for call, aggregate in switch_aggregations) and
        phy_reconcile < wan_publish and
        "*switch_wan_status = rc_bridge_init_wan_readiness_status( switch_config_status, switch_power_status);" in switch_startup_compact and
        "rc_bridge_init_wan_readiness_status(ENXIO, 0) == ENXIO" in bridge_init_test,
        "switch WAN readiness must depend on every switch setup result and PHY reconciliation")
single_mac_wan_vlan2 = switch_startup_compact.index(
    "RC_BRIDGE_CAPTURE_STATUS(operation_status, create_vlan_iface(IFNAME_MAC, 2, -1, -1, NULL, 0));"
)
single_mac_wan_vlan2_record = switch_startup_compact.index(
    'rc_bridge_init_record(&bridge_status, "create MAC VLAN2", operation_status);',
    single_mac_wan_vlan2
)
single_mac_wan_vlan2_merge = switch_startup_compact.index(
    "*switch_wan_status = rc_bridge_init_wan_readiness_accumulate(",
    single_mac_wan_vlan2_record
)
require(
    phy_reconcile < wan_publish < single_mac_wan_vlan2 <
    single_mac_wan_vlan2_record < single_mac_wan_vlan2_merge and
    "if (switch_wan_status)" in switch_startup_compact[
        single_mac_wan_vlan2_record:single_mac_wan_vlan2_merge
    ] and
    "rc_bridge_init_wan_readiness_accumulate" in bridge_init_policy and
    "test_single_mac_wan_vlan_provisioning_is_part_of_wan_readiness" in bridge_init_test and
    "test_single_mac_wan_vlan_provisioning_is_part_of_wan_readiness();" in bridge_init_test,
    "single-MAC WAN VLAN2 provisioning failures must feed the PID-1 WAN readiness gate"
)
require("rc_bridge_init_wan_readiness_status" in bridge_init_policy and
        "test_wan_readiness_requires_confirmed_switch_isolation_and_phy" in bridge_init_test,
        "switch WAN readiness must preserve first error and have regression coverage")
switch_restart = body(lan, "restart_switch_config_vlan(void)")
switch_restart_compact = " ".join(switch_restart.split())
restart_vlan_apply = switch_restart_compact.index("RC_BRIDGE_CAPTURE_STATUS(operation_status, switch_config_vlan(0));")
restart_pvid_guard = switch_restart_compact.index("if (operation_status == 0)", restart_vlan_apply)
restart_pvid_sample = switch_restart_compact.index(
    "pvid_wan_after = phy_vlan_pvid_wan_get();", restart_pvid_guard)
restart_full_wan = switch_restart_compact.index(
    "operation_status = full_restart_wan();", restart_pvid_sample)
restart_full_return = switch_restart_compact.index("return start_status;", restart_full_wan)
runtime_wan_restore = switch_restart_compact.index(
    "rc_bridge_vlan_topology_restore_wan(", restart_full_return)
restart_restore_failure = switch_restart_compact.index(
    "if (operation_status != 0)", runtime_wan_restore)
restart_quiesce_retry = switch_restart_compact.index(
    "wan_quiesce_status = rc_bridge_init_switch_power_status( phy_ports_wan_power, 0);"
)
require(restart_quiesce_retry > restart_restore_failure and
        "rc_bridge_init_switch_power_status( phy_ports_wan_power, 0);" in switch_restart_compact and
        restart_vlan_apply < restart_pvid_guard < restart_pvid_sample <
        restart_full_wan < restart_full_return < runtime_wan_restore <
        restart_restore_failure and
        "full_restart_wan() owns the WAN PHY restore on this path" in switch_restart,
        "runtime VLAN apply must keep WAN quiesced through PVID validation, delegate changed/unknown PVID to full restart, and restore locally only on the unchanged-PVID path")
require("rc_bridge_vlan_topology_restore_wan" in bridge_init_policy and
        "if (topology_status != 0)" in bridge_init_policy and
        "return rc_bridge_init_switch_power_status(power_wan, 1);" in bridge_init_policy and
        "test_runtime_vlan_restore_reenables_wan_only_after_success" in bridge_init_test,
        "runtime WAN PHY restoration must be checked and covered by host failure-injection tests")
require("test_vlan_topology_stops_at_first_failed_rule_without_bridge_transition" in bridge_init_test and
        "test_switch_phy_power_stays_quiesced_after_incomplete_setup" in bridge_init_test,
        "bridge VLAN fail-closed sequencing requires host fault-injection coverage")
require("rc_bridge_vlan_topology_requiesce_wan" in bridge_init_policy and
        "test_runtime_vlan_failure_retries_wan_quiesce" in bridge_init_test and
        "test_runtime_vlan_failure_retries_wan_quiesce();" in bridge_init_test,
        "failed runtime VLAN topology setup must retry external WAN PHY quiesce")

# Reset notifications are status-bearing lifecycle operations. Never silently
# discard a failed detect_link start/signal after a WAN or switch transition.
require(wan.count("= notify_reset_detect_link();") == 3 and
        lan.count("= notify_reset_detect_link();") == 1 and
        not re.search(r"(?m)^\s*notify_reset_detect_link\(\);", wan + lan),
        "all WAN/switch detect_link reset notifications must preserve their status")
full_wan_vlan_failure = full_wan_restart.index("if (switch_vlan_status != 0)")
full_wan_requiesce = full_wan_restart.index(
    "switch_vlan_quiesce_status = rc_bridge_vlan_topology_requiesce_wan(",
    full_wan_vlan_failure)
full_wan_requiesce_return = full_wan_restart.index(
    "return wan_start_abort_with_error_state(switch_vlan_status);", full_wan_requiesce)
full_wan_restore = full_wan_restart.index(
    "status = rc_bridge_vlan_topology_restore_wan(", full_wan_requiesce_return)
full_wan_restore_failure = full_wan_restart.index(
    "if (status != 0)", full_wan_restore)
full_wan_restore_requiesce = full_wan_restart.index(
    "wan_restore_quiesce_status = rc_bridge_vlan_topology_requiesce_wan(",
    full_wan_restore_failure)
full_wan_restore_return = full_wan_restart.index(
    "return wan_start_abort_with_error_state(status);", full_wan_restore_requiesce)
require(full_wan_vlan_failure < full_wan_requiesce < full_wan_requiesce_return <
        full_wan_restore < full_wan_restore_failure < full_wan_restore_requiesce <
        full_wan_restore_return < full_wan_start and
        "WAN PHY quiesce retry also failed after VLAN reconfiguration error" in full_wan_restart and
        "external WAN PHY restore failed (status=%d, quiesce retry status=%d)" in full_wan_restart,
        "full WAN restart must re-quiesce after VLAN-apply or partial multi-port PHY-restore failure before returning and never start WAN")
try_wan_restart = body(wan, "try_wan_reconnect(int try_use_modem, long pause_in_seconds)")
require("status = rc_first_service_start_status(detect_link_status, wan_start_status);" in full_wan_restart and
        "status = rc_first_service_start_status(detect_link_status, status);" in try_wan_restart,
        "full and manual/automatic WAN reconnects must report detect_link reset failures after completing safe WAN startup")
switch_restart_compact = " ".join(switch_restart.split())
switch_restart_tokens = "".join(switch_restart.split())
restart_detect_link = switch_restart_tokens.index(
    "operation_status=notify_reset_detect_link();"
)
restart_detect_errno = switch_restart_tokens.index(
    "operation_errno=errno;", restart_detect_link
)
restart_detect_record = switch_restart_tokens.index(
    "rc_service_start_record_first_failure(&start_status,&start_errno,operation_status,operation_errno);",
    restart_detect_errno,
)
restart_vlan_apply_after_notify = switch_restart_tokens.index(
    "RC_BRIDGE_CAPTURE_STATUS(operation_status,switch_config_vlan(0));",
    restart_detect_record,
)
require(
    restart_detect_link < restart_detect_errno < restart_detect_record <
    restart_vlan_apply_after_notify and
    "rc_service_lifecycle_restore_errno(start_errno);" in switch_restart_tokens and
    "returnstart_status;" in switch_restart_tokens,
    "runtime VLAN restart must retain detect_link reset errors and their errno while continuing topology reconciliation"
)

storm = body(lan, "switch_config_storm(void)")
storm_code = " ".join(storm.split())
storm_compact = "".join(storm.split())
storm_snapshot = body(lan, "lan_switch_storm_nvram_snapshot(")
storm_snapshot_compact = "".join(storm_snapshot.split())
storm_keys = (
    "controlrate_unknown_unicast",
    "controlrate_unknown_multicast",
    "controlrate_multicast",
    "controlrate_broadcast",
)
storm_begin = storm_snapshot_compact.index("lan_dhcp_snapshot_begin(&transaction)")
storm_positions = [storm_snapshot_compact.index('"' + key + '"') for key in storm_keys]
storm_end = storm_snapshot_compact.index("lan_dhcp_snapshot_end(&transaction)")
require(storm_begin < storm_positions[0] < storm_positions[1] <
        storm_positions[2] < storm_positions[3] < storm_end,
        "all storm-control rates must come from one NVRAM snapshot")
range_reader = body(lan, "lan_nvram_snapshot_int_range_before_switch_apply(")
require("lan_nvram_snapshot_int_before_switch_apply(" in range_reader and
        "rc_wan_nvram_int_range_status(" in range_reader,
        "storm-control range handling must preserve legacy fallback semantics")
require("lan_nvram_snapshot_int_range_before_switch_apply(" in storm_snapshot and
        "lan_nvram_get_int_range_logged_status(" not in storm_snapshot and
        "nvram_get_checked(" not in storm_snapshot,
        "storm-control rates must use the checked transaction-backed range parser")
storm_call = storm_code.index("lan_switch_storm_nvram_snapshot(")
first_storm_apply = storm_code.index("phy_storm_unicast_unknown(")
require(storm_call < first_storm_apply and
        "if (read_status != 0)" in storm_code and
        "return read_status;" in storm_code,
        "storm-control snapshot failure must abort before hardware operations")
for key in storm_keys:
    require(f'nvram_get_int("{key}")' not in storm_code,
            f"storm-control rate {key} must not collapse NVRAM read errors")

switch_base = body(lan, "switch_config_base(void)")
switch_base_code = "".join(switch_base.split())
base_snapshot = body(lan, "lan_switch_base_nvram_snapshot(")
base_snapshot_compact = "".join(base_snapshot.split())
base_keys = ("ether_jumbo", "ether_green", "ether_eee")
base_begin = base_snapshot_compact.index("lan_dhcp_snapshot_begin(&transaction)")
base_positions = [base_snapshot_compact.index('"' + key + '"') for key in base_keys]
base_end = base_snapshot_compact.index("lan_dhcp_snapshot_end(&transaction)")
require(base_begin < base_positions[0] < base_positions[1] <
        base_positions[2] < base_end,
        "jumbo/green/EEE settings must come from one NVRAM snapshot")
base_snapshot_reader = body(
    lan, "lan_nvram_snapshot_boolean_before_switch_apply("
)
require(base_snapshot.count(
            "lan_nvram_snapshot_boolean_before_switch_apply("
        ) == len(base_keys) and
        "lan_nvram_snapshot_int_before_switch_apply(" in base_snapshot_reader and
        "rc_bridge_init_boolean_selector_status(*selector)" in base_snapshot_reader and
        "lan_nvram_get_int_before_switch_apply(" not in base_snapshot and
        "nvram_get_checked(" not in base_snapshot,
        "switch base settings must use checked integer reads and reject non-boolean selectors inside one transaction")
base_call = switch_base_code.index("lan_switch_base_nvram_snapshot(")
first_base_apply = switch_base_code.index("phy_jumbo_frames(")
require(base_call < first_base_apply and
        "if (read_status != 0)" in switch_base and
        "return read_status;" in switch_base,
        "switch base snapshot failure must abort before PHY configuration")
for key in base_keys:
    require(f'nvram_get_int("{key}")' not in switch_base,
            f"switch base {key} must not collapse NVRAM read errors")

other = body(wan, "config_soft_bridges_other(")
require("read_soft_bridge_port_vlan_config(" not in wan and
        "get_nvram_int_checked_status(param_name, &configured_vid)" not in wan and
        "get_nvram_int_checked_status(param_name, &configured_prio)" not in wan,
        "additional WAN bridge port configuration must not perform late independent NVRAM reads")
first_port_probe = other.index("get_interface_flags(port_ifname)")
for port in range(1, 5):
    require(f"port_vid[{port - 1}] = snapshot->vlan_vid_lan[{port - 1}];" in other and
            f"port_pri[{port - 1}] = snapshot->vlan_pri_lan[{port - 1}] & 0x07;" in other,
            f"additional WAN bridge LAN{port} must consume the preflight snapshot")
    require(other.index(f"port_vid[{port - 1}] = snapshot->vlan_vid_lan[{port - 1}];") <
            first_port_probe,
            f"LAN{port} snapshot value must be selected before interface probes")
vinet = body(wan, "config_vinet_wan(void)")
vinet_compact = " ".join(vinet.split())
vinet_no_ws = "".join(vinet.split())
require("get_wan_bridge_mode_status(&requested_bridge_mode)" in vinet and
        "if (bridge_mode != requested_bridge_mode)" in vinet and
        "errno = EAGAIN;" in vinet and
        "WAN_VLAN_SNAPSHOT_INCLUDE_LAN1" in vinet and
        "WAN_VLAN_SNAPSHOT_INCLUDE_LAN2" in vinet and
        "WAN_VLAN_SNAPSHOT_INCLUDE_LAN3" in vinet and
        "WAN_VLAN_SNAPSHOT_INCLUDE_LAN4" in vinet and
        "wan_hwaddr, bridge_mode, &snapshot, bridge_entries, &bridge_entry_count)" in vinet_compact,
        "WAN bridge mode and selected LAN VID/priority values must be snapshotted together before any switch/interface mutation")
isolation_validate = vinet_no_ws.index(
    "rc_wan_nvram_int_range_status(0,snapshot.wan_bridge_isolation,0,2,SWAPI_WAN_BWAN_ISOLATION_NONE,&bwan_isolation)"
)
first_wan_mutation = vinet_no_ws.index("hw_vlan_tx_map(6,vlan_vid[0])")
bridge_apply = vinet_no_ws.index(
    "config_soft_bridge_wan_internal(0,vlan_vid[0],vlan_pri,vinet_ifname,wan_hwaddr,1,bwan_isolation,&primary_bridge_entry.bridge)"
)
require(isolation_validate < first_wan_mutation < bridge_apply,
        "WAN bridge isolation must be validated from the same NVRAM generation before switch/interface mutations and reused by bridge setup")
soft_wan = body(wan, "config_soft_bridge_wan_internal(")
require("get_wan_bridge_iso_mode_status(&bwan_isolation)" in soft_wan and
        "if (isolation_override_valid)" in soft_wan,
        "standalone bridge callers retain checked isolation reads while the main WAN path reuses its snapshot")

viptv = body(wan, "launch_viptv_wan(void)")
viptv_compact = "".join(viptv.split())
require("intbridge_mode=SWAPI_WAN_BRIDGE_DISABLE;" in viptv_compact and
        "snapshot_flags=WAN_VLAN_SNAPSHOT_INCLUDE_IPTV|WAN_VLAN_SNAPSHOT_INCLUDE_IPTV_PRIORITY;" in viptv_compact and
        "snapshot_flags|=WAN_VLAN_SNAPSHOT_INCLUDE_BRIDGE;" in viptv_compact and
        "snapshot_flags,&snapshot" in viptv_compact,
        "IPTV VLAN startup must capture bridge selectors in its initial transactional VLAN snapshot")
viptv_mode_validate = viptv_compact.index(
    "rc_wan_nvram_int_range_status(0,snapshot.wan_bridge_mode,0,7,SWAPI_WAN_BRIDGE_DISABLE,&bridge_mode)"
)
viptv_iso_validate = viptv_compact.index(
    "rc_wan_nvram_int_range_status(0,snapshot.wan_bridge_isolation,0,2,SWAPI_WAN_BWAN_ISOLATION_NONE,&bwan_isolation)"
)
viptv_pvid_read = viptv_compact.index("phy_vlan_pvid_wan_get()")
viptv_vlan_probe = viptv_compact.index("get_interface_flags(viptv_ifname)")
viptv_bridge_apply = viptv_compact.index(
    "config_soft_bridge_wan_internal(1,vlan_vid[1],vlan_pri,viptv_ifname,config_snapshot.hardware_address,1,bwan_isolation,&rollback_entry.bridge)"
)
require(viptv_mode_validate < viptv_iso_validate < viptv_pvid_read < viptv_vlan_probe < viptv_bridge_apply and
        "get_wan_bridge_iso_mode_status(&bwan_isolation)" not in viptv,
        "IPTV bridge setup must validate selector/isolation from the same VLAN generation before interface changes and reuse the captured isolation value")

soft_lan = body(wan, "config_soft_bridge_lan(int switch_bridge_mode)")
for marker in ("create_vlan_iface_tracked(", "br_add_del_if_tracked(",
               "remove_vlan_iface(", "brport_set_m2u(", "rollback:",
               "bridge_rollback_can_remove_created_vlan(",
               "bridge_rollback_can_restore_interface("):
    require(marker in soft_lan, f"LAN bridge setup omits transactional rollback marker {marker}")
soft_lan_rollback = soft_lan[soft_lan.index("rollback:"):]
require("if (vlan_attached)" in soft_lan_rollback and
        "if (physical_detached && vlan_state_safe)" in soft_lan_rollback and
        "if (physical_attached)" in soft_lan_rollback and
        "if (vlan_detached && physical_state_safe)" in soft_lan_rollback,
        "LAN bridge rollback must reverse only memberships changed by this call")
require("vlan_attach_ambiguous" in soft_lan_rollback and
        "physical_attach_ambiguous" in soft_lan_rollback and
        "errno = saved_errno;" in soft_lan_rollback and
        "return ret;" in soft_lan_rollback,
        "LAN bridge rollback must preserve ambiguous state and the original error")
require("bridge_rollback_can_remove_created_vlan" in bridge_policy and
        "bridge_rollback_can_restore_interface" in bridge_policy and
        "bridge_rollback_can_remove_created_vlan" in bridge_test and
        "bridge_rollback_can_restore_interface" in bridge_test,
        "LAN bridge rollback ownership gates require host regression coverage")
soft_wan = body(wan, "config_soft_bridge_wan_internal(")
require('#include "bridge_membership_policy.h"' in wan and
        "config_soft_bridge_wan_internal(" in wan and
        "config_soft_bridge_wan(" in wan,
        "WAN bridge transaction policy must be available to the RC batch coordinator")
require("config_soft_bridge_wan(int br_id, int vid, int prio," in wan and
        "return config_soft_bridge_wan_internal(br_id, vid, prio, wan_ifname," in wan and
        "wan_hwaddr, 1, bwan_isolation," in wan and
        "NULL);" in wan,
        "WAN bridge wrapper must pass its checked isolation value as an explicit snapshot override")
for marker in ("br_add_del_bridge(", "br_set_stp(", "br_set_fd(",
               "br_set_param_int(", "set_interface_hwaddr(", "set_interface_mtu(",
               "create_vlan_iface_tracked(", "br_add_del_if_tracked(", "brport_set_param_int(",
               "ret = ifconfig(br_ifname, IFUP"):
    require(marker in soft_wan, f"WAN bridge setup omits {marker}")
for marker in ("ret = br_add_del_bridge(", "ret = br_set_stp(", "ret = br_set_fd(",
               "ret = br_set_param_int(", "ret = set_interface_hwaddr(",
               "ret = set_interface_mtu(", "ret = create_vlan_iface_tracked(",
               "ret = br_add_del_if_tracked(", "ret = brport_set_param_int("):
    require(marker in soft_wan, f"WAN bridge setup discards {marker}")
require(soft_wan.count("if (ret != 0)") >= 10,
        "WAN bridge setup does not fail closed on each setup stage")
activation_pos = soft_wan.index('ret = ifconfig(br_ifname, IFUP, "0.0.0.0", NULL);')
activation_gate = soft_wan.index("if (ret != 0)", activation_pos)
require(activation_pos < activation_gate < soft_wan.index("goto rollback;", activation_gate),
        "failed final bridge activation must enter rollback")
rollback = soft_wan[soft_wan.index("rollback:"):]
require("if (bwan_port_added)" in rollback and
        "if (wan_port_added)" in rollback and
        rollback.index("if (bwan_port_added)") < rollback.index("if (wan_port_added)"),
        "owned bridge ports must roll back in reverse attachment order")
require("if (bwan_attach_attempted && !bwan_port_added)" in rollback and
        "vlan_remove_safe = 0;" in rollback and
        "if (vlan_created)" in rollback and
        "if (vlan_remove_safe)" in rollback,
        "uncertain attachment ownership must prevent VLAN deletion")
require("if (bridge_created)" in rollback and
        "if (bridge_remove_safe &&" in rollback and
        "bridge_batch_can_remove_created_bridge(bridge_created, bridge_empty)" in rollback and
        "br_bridge_is_empty(br_ifname)" in rollback and
        "br_add_del_bridge(br_ifname, 0)" in rollback,
        "new bridge removal must be ownership-gated by an empty inventory")
require("bridge_batch_can_restore_existing_bridge(" in rollback and
        "ownership->bridge_existed, bridge_was_up" in rollback and
        "ownership->wan_port_detached_safe" in rollback and
        "ownership->bwan_port_detached_safe" in rollback and
        "ifconfig(br_ifname, IFUP" in rollback and
        "else if (ownership->bridge_existed && bridge_was_up)" in rollback and
        "ifconfig(br_ifname, 0, NULL, NULL)" in rollback and
        "kept down because rollback could not prove all attempted port detaches" in rollback,
        "pre-existing bridge may be restored only after both attempted memberships are confirmed detached")
require("bridge_batch_can_restore_existing_bridge" in bridge_policy and
        "failed WAN-port detach keeps bridge down" in bridge_test and
        "failed VLAN-port detach keeps bridge down" in bridge_test,
        "uncertain pre-existing bridge rollback must have pure-policy regression coverage")
require("saved_errno = errno;" in rollback and
        "errno = saved_errno;\n\treturn ret;" in rollback,
        "rollback must preserve the original setup failure")
require("ownership->wan_port_added = wan_port_added" in soft_wan and
        "ownership->bwan_port_added = bwan_port_added" in soft_wan and
        "ownership->bridge_created = 1" in soft_wan and
        "ownership->bwan_vlan_created = vlan_created" in soft_wan,
        "WAN bridge setup must publish per-call bridge, VLAN and membership ownership")
require("ownership->wan_port_detached_safe = 1" in rollback and
        "ownership->bwan_port_detached_safe = 1" in rollback and
        "bridge_batch_can_remove_created_bridge(bridge_created, bridge_empty)" in rollback,
        "WAN bridge local rollback must report detached memberships and require an empty new bridge")

soft_other = body(wan, "config_soft_bridges_other(")
require("int\nconfig_soft_bridges_other(" in wan and
        "struct soft_bridge_other_entry *entries" in wan and
        "unsigned int *entry_count_out)" in wan and
        "*entry_count_out = (unsigned int)entry_count;" in soft_other and
        "create_vlan_iface_tracked(" in soft_other and
        "config_soft_bridge_wan_internal(" in soft_other and
        "goto failed;" in soft_other and
        "Transfer every attempted entry to config_vinet_wan()" in soft_other and
        "rollback_soft_bridge_other_batch(" in wan and
        "bridge_batch_rollback_reverse(" in wan,
        "additional LAN bridge ownership must survive helper return for later WAN-step rollback")
other_rollback = body(wan, "rollback_soft_bridge_other_entry(")
require("static int\nrollback_soft_bridge_other_entry(" in wan and
        "bridge_batch_membership_detached_safe(" in other_rollback and
        "br_add_del_if(" in other_rollback and
        "bridge_batch_can_remove_created_bridge(" in other_rollback and
        "br_bridge_is_empty(" in other_rollback and
        "if (entry->port_vlan_created)" in other_rollback and
        "if (bridge->bwan_vlan_created)" in other_rollback and
        "bridge->bridge_existed" in other_rollback and
        "int first_failure_errno = 0;" in other_rollback and
        "wan_viptv_start_merge_failure_errno(" in other_rollback and
        "return wan_viptv_start_restore_failure_errno(status, first_failure_errno);" in other_rollback and
        "if (bwan_detached_safe)" in other_rollback and
        "if (wan_detached_safe)" in other_rollback and
        "bridge_empty_errno = bridge_empty < 0" in other_rollback and
        "route_status_accumulate(status, bridge_empty_errno)" in other_rollback and
        "br_del_all_ifs(" not in other_rollback,
        "batch rollback must report cleanup status and never restore reused VLAN/bridge state while membership is uncertain")
detach_bwan_pos = other_rollback.index("if (bridge->bwan_port_added")
detach_wan_pos = other_rollback.index("if (bridge->wan_port_added")
remove_bwan_vlan_pos = other_rollback.index("if (bridge->bwan_vlan_created)")
remove_port_vlan_pos = other_rollback.index("if (entry->port_vlan_created)")
remove_bridge_pos = other_rollback.index("if (bridge->bridge_name[0])")
require(detach_bwan_pos < detach_wan_pos < remove_bwan_vlan_pos <
        remove_port_vlan_pos < remove_bridge_pos,
        "batch rollback must compensate ports and VLANs in reverse construction order")
bridge_empty = body(netutils, "br_bridge_is_empty(")
require("BRCTL_GET_PORT_LIST" in bridge_empty and
        "bridge_port_list_is_empty(" in bridge_empty and
        "return -1;" in bridge_empty and
        "br_bridge_is_empty(const char *brname)" in netutils_header,
        "bridge removal must use a complete fail-closed port inventory")
require("bridge_port_list_is_empty" in bridge_policy and
        "bridge_batch_membership_detached_safe" in bridge_policy and
        "bridge_batch_can_remove_created_bridge" in bridge_policy and
        "expect_port_list_empty(" in bridge_test and
        "expect_batch_membership_safe(" in bridge_test and
        "expect_batch_bridge_removal(" in bridge_test,
        "batch rollback policies need empty/ownership/failure sanitizer regression coverage")
require("bridge_batch_rollback_reverse" in bridge_policy and
        "test_bridge_batch_rollback_reverse_and_first_error" in bridge_test and
        "test_bridge_batch_rollback_reverse_and_first_error();" in bridge_test and
        "trace.ids[0] == 3 && trace.ids[1] == 2 && trace.ids[2] == 1" in bridge_test and
        "assert(status == ENOSPC && errno == ENOSPC);" in bridge_test,
        "bridge batch reverse rollback must be tested for order, continued cleanup, and primary errno retention")
vinet = body(wan, "config_vinet_wan(void)")
require("struct soft_bridge_other_entry bridge_entries[4];" in vinet and
        "unsigned int bridge_entry_count = 0;" in vinet and
        "ret = config_soft_bridges_other(" in vinet and
        "bridge_entries, &bridge_entry_count)" in vinet_code and
        "goto rollback_other_bridges;" in vinet and
        "rollback_other_bridges:" in vinet and
        "rollback_soft_bridge_other_batch(" in vinet and
        "ret = config_soft_bridge_wan_internal(" in vinet and
        "primary_bridge_attempted = 1;" in vinet and
        "&primary_bridge_entry.bridge" in vinet and
        "rollback_soft_bridge_other_batch(\n\t\t\t&primary_bridge_entry, 1);" in vinet and
        vinet.index("rollback_soft_bridge_other_batch(\n\t\t\t&primary_bridge_entry, 1);") <
        vinet.index("rollback_soft_bridge_other_batch(\n\t\tbridge_entries, bridge_entry_count);") and
        "return ret;" in vinet,
        "config_vinet_wan must retain additional bridge ownership and roll back the batch on later startup failure")
viflast_publish = vinet.index('ret = set_wan_unit_value_status(0, "viflast", vlan_iflast);')
viflast_gate = vinet.index("if (ret != 0)", viflast_publish)
create_vlan = vinet.index("ret = create_vlan_iface(", viflast_gate)
require(vinet.index("ret = remove_vlan_iface(vinet_iflast);") < viflast_publish <
        viflast_gate < create_vlan,
        "WAN VLAN cleanup identity must be checked and recorded after old VLAN removal but before creating its replacement")
ifname_publish = vinet.index('ret = set_wan_unit_value_status(0, "ifname", vinet_ifname);')
ifname_gate = vinet.index("if (ret != 0)", ifname_publish)
require(create_vlan < ifname_publish < ifname_gate < vinet.index("return 0;", ifname_gate) and
        'set_wan_unit_value(0, "ifname", vinet_ifname)' not in vinet,
        "WAN activation interface identity must be checked after VLAN/bridge/IPv6 setup and before returning success")
wisp = body(wan, "config_apcli_wisp(void)")
wisp_publish = wisp.index('publication_status = set_wan_unit_value_status(0, "ifname", wisp_ifname);')
wisp_gate = wisp.index("if (publication_status != 0)", wisp_publish)
require(wisp_publish < wisp_gate < wisp.index("return 0;", wisp_gate) and
        'set_wan_unit_value(0, "ifname", wisp_ifname)' not in wisp,
        "AP-client WISP migration must fail closed when its active interface identity cannot be published")
viptv = body(wan, "launch_viptv_wan(void)")
iptv_start = viptv.index("/* VLAN interface for IPTV */")
iptv_setup = viptv[iptv_start:]
config_snapshot_pos = viptv.index("ret = wan_viptv_config_snapshot_read(")
config_snapshot_gate = viptv.index("if (ret != 0)", config_snapshot_pos)
config_snapshot_return = viptv.index("return ret;", config_snapshot_gate)
static_mode_gate = viptv.index("if (config_snapshot.mode == 2)", config_snapshot_return)
static_validation = viptv.index("if (!wan_viptv_static_address_is_valid(", static_mode_gate)
static_address_copy = viptv.index("strcpy(viptv_addr, config_snapshot.address);", static_validation)
static_mask_copy = viptv.index("strcpy(viptv_mask, config_snapshot.netmask);", static_address_copy)
static_gateway_copy = viptv.index("strcpy(viptv_gate, config_snapshot.gateway);", static_mask_copy)
old_vlan_removal_pos = viptv.index("/* Remove a no-longer-used VLAN", static_gateway_copy)
require(config_snapshot_pos < config_snapshot_gate < config_snapshot_return <
        static_mode_gate < static_validation < static_address_copy <
        static_mask_copy < static_gateway_copy < old_vlan_removal_pos and
        "!wan_viptv_static_gateway_is_valid_or_empty(config_snapshot.gateway)" in
        viptv[static_validation:static_address_copy],
        "static IPTV mode/address/mask/gateway must be snapshotted, validated and copied before VLAN teardown")
for key in ("viptv_ipaddr", "viptv_netmask", "viptv_gateway"):
    assert f'nvram_safe_get("{key}")' not in viptv

snapshot_pos = iptv_setup.index("vlan_flags = get_interface_flags(viptv_ifname);")
probe_result_pos = iptv_setup.index(
    "ret = vlan_interface_probe_result(vlan_flags, errno, &vlan_exists);",
    snapshot_pos
)
probe_error_gate = iptv_setup.index("if (ret != 0)", probe_result_pos)
probe_error_return = iptv_setup.index("return ret;", probe_error_gate)
ownership_commit = iptv_setup.index(
    "rollback_entry.port_vlan_existed = vlan_exists;", probe_error_return
)
require(snapshot_pos < probe_result_pos < probe_error_gate < probe_error_return < ownership_commit,
        "IPTV VLAN probe must distinguish absent interfaces from real inspection errors and preserve errno status before publishing ownership")
require("return -1;" not in iptv_setup[probe_result_pos:ownership_commit],
        "IPTV VLAN probe must not collapse interface inspection errors")

create_pos = iptv_setup.index("ret = create_vlan_iface_tracked(")
bridge_pos = iptv_setup.index("ret = config_soft_bridge_wan_internal(")
rp_filter_pos = iptv_setup.index('ret = set_interface_conf_int("ipv4", viptv_ifname, "rp_filter", 0);')
old_vlan_branch = iptv_setup.index("/* Remove a no-longer-used VLAN")
old_vlan_replace = iptv_setup.index("ret = wan_viptv_ifname_remove_old_vlan(", old_vlan_branch)
old_vlan_plain_remove = iptv_setup.index("ret = remove_vlan_iface(viptv_iflast);", old_vlan_branch)
old_vlan_policy = body(viptv_policy, "wan_viptv_ifname_remove_old_vlan(")
publish_pos = iptv_setup.index("ret = wan_viptv_ifname_publish_or_rollback(", rp_filter_pos)
require(snapshot_pos < old_vlan_branch < old_vlan_replace < old_vlan_plain_remove < create_pos < bridge_pos < rp_filter_pos < publish_pos,
        "IPTV startup must snapshot replacement VLAN ownership, clear old VLAN identity before removal, then commit the new identity after setup")
require(old_vlan_policy.index("ops->clear_identity(context)") <
        old_vlan_policy.index("ops->remove_vlan(context)") <
        old_vlan_policy.index("ops->restore_identity(context)"),
        "old IPTV VLAN removal must restore its recovery identity if interface removal fails")
for operation in ("ret = create_vlan_iface_tracked(",
                  "ret = config_soft_bridge_wan_internal(",
                  'ret = set_interface_conf_int("ipv4", viptv_ifname, "rp_filter", 0);'):
    operation_pos = iptv_setup.index(operation)
    error_gate = iptv_setup.index("if (ret != 0)", operation_pos)
    rollback_call = iptv_setup.index("rollback_status = rollback_viptv_vlan_setup(&rollback_entry);",
                                     error_gate)
    error_return = iptv_setup.index("return ret;", rollback_call)
    require(operation_pos < error_gate < rollback_call < error_return < publish_pos,
            f"IPTV setup must transactionally roll back before returning after {operation}")
ownership_struct_pos = wan.index("struct soft_bridge_wan_ownership {")
other_entry_struct_pos = wan.index("struct soft_bridge_other_entry {")
gmac_guard_pos = wan.index("#if defined (USE_GMAC2_TO_GPHY) || defined (USE_GMAC2_TO_GSW)")
require(ownership_struct_pos < other_entry_struct_pos < gmac_guard_pos,
        "IPTV rollback ownership records must be declared for all board configurations")
require("}\n#endif\n\nstatic int\nwan_viptv_ifname_publish_status" in wan and
        wan.index("static int\nwan_viptv_ifname_publish_status") <
        wan.index("static int\nrollback_viptv_vlan_setup"),
        "GMAC-only bridge batch must close its preprocessor guard before checked IPTV identity publication and rollback adapters")
viptv_rollback = body(wan, "rollback_viptv_vlan_setup(struct soft_bridge_other_entry *entry)")
require("#if defined (USE_GMAC2_TO_GPHY) || defined (USE_GMAC2_TO_GSW)" in viptv_rollback and
        "rollback_soft_bridge_other_entry(entry);" in viptv_rollback and
        "entry->port_vlan_created" in viptv_rollback and
        "remove_vlan_iface(entry->port_ifname)" in viptv_rollback and
        "wan_viptv_ifname_publish_status(" in viptv_rollback and
        "failed to publish IPTV VLAN recovery interface identity" in viptv_rollback and
        "entry->bridge.bridge_existed" in viptv_rollback and
        "get_interface_flags(entry->bridge.bridge_name)" in viptv_rollback and
        "Boards without GMAC2 bridge support" in viptv_rollback,
        "IPTV rollback must compile on GMAC2 and VLAN-only boards and retain only surviving recovery interfaces")
require("char viptv_ifname[24], viptv_addr[16], viptv_mask[16], viptv_gate[16];" in viptv and
        "strcpy(viptv_addr, config_snapshot.address);" in viptv and
        "strcpy(viptv_mask, config_snapshot.netmask);" in viptv and
        "strcpy(viptv_gate, config_snapshot.gateway);" in viptv and
        "viptv_addr = nvram_safe_get" not in viptv and
        "viptv_mask = nvram_safe_get" not in viptv and
        "viptv_gate = nvram_safe_get" not in viptv,
        "static IPTV callbacks must use bounded local copies, not borrowed NVRAM pointers")

ifname_publish = body(wan, "wan_viptv_ifname_publish_status(const char *ifname)")
require('nvram_set_temp("viptv_ifname", ifname)' in ifname_publish and
        "rc_wan_nvram_write_status(api_result, saved_errno)" in ifname_publish,
        "IPTV recovery interface identity must use the checked NVRAM write status")
ifname_publish_policy = body(viptv_policy, "wan_viptv_ifname_publish_or_rollback(")
ifname_publish_compact = "".join(ifname_publish_policy.split())
require("status=ops->publish(context);" in ifname_publish_compact and
        "intfirst_failure_errno=0;" in ifname_publish_compact and
        "first_failure_errno=wan_viptv_start_merge_failure_errno(" in ifname_publish_compact and
        "rollback_status=ops->rollback_vlan(context);" in ifname_publish_compact and
        "result=route_status_accumulate(status,rollback_status);" in ifname_publish_compact and
        "returnwan_viptv_start_restore_failure_errno(result,first_failure_errno);" in ifname_publish_compact,
        "IPTV interface identity publication failure must roll back VLAN and restore its primary errno")
require("wan_viptv_ifname_publish_or_rollback(" in iptv_setup and
        "VLAN rollback attempted" in iptv_setup,
        "new IPTV VLAN must be rolled back if its recovery identity cannot be committed")
for case in ("test_ifname_publish_success_keeps_vlan_and_skips_rollback",
             "test_ifname_publish_failure_rolls_back_vlan_and_preserves_primary_error",
             "test_ifname_rollback_failure_does_not_mask_publish_error",
             "test_ifname_publish_policy_rejects_incomplete_callbacks"):
    require(case in (rc / "tests/wan_viptv_static_policy.c").read_text(),
            "IPTV interface identity policy regression missing " + case)

snapshot_absolute = iptv_start + snapshot_pos
old_vlan_branch = iptv_setup.index("/* Remove a no-longer-used VLAN")
old_vlan_replace = iptv_setup.index("ret = wan_viptv_ifname_remove_old_vlan(", old_vlan_branch)
old_vlan_plain_remove = iptv_setup.index("ret = remove_vlan_iface(viptv_iflast);", old_vlan_branch)
old_vlan_policy = body(viptv_policy, "wan_viptv_ifname_remove_old_vlan(")
require(snapshot_pos < old_vlan_branch < old_vlan_replace < old_vlan_plain_remove < create_pos,
        "snapshot replacement VLAN before retiring the old VLAN identity and removing its interface")
require(old_vlan_policy.index("ops->clear_identity(context)") <
        old_vlan_policy.index("ops->remove_vlan(context)") <
        old_vlan_policy.index("ops->restore_identity(context)"),
        "old IPTV VLAN removal must clear identity first and restore it if interface removal fails")
restart = body(wan, "full_restart_wan_with_start_status(int *remote_service_status_out)")
switch_vlan_apply = restart.index(
    "switch_vlan_status = switch_config_vlan_with_result(0, &switch_bridge_mode);"
)
lan_bridge_call = restart.index("status = config_soft_bridge_lan(switch_bridge_mode);")
lan_bridge_gate = restart.index("if (status != 0)", lan_bridge_call)
lan_bridge_log = restart.index("LAN bridge VLAN setup failed (status=%d)", lan_bridge_gate)
lan_bridge_return = restart.index("return wan_start_abort_with_error_state(status);", lan_bridge_log)
wan_restart = restart.index("wan_start_status = start_wan_with_remote_service_status(")
require(switch_vlan_apply < lan_bridge_call < lan_bridge_gate < lan_bridge_log <
        lan_bridge_return < wan_restart,
        "full WAN restart must pass the applied switch selector to LAN bridge setup and preserve its failure before WAN startup")

push, pr = workflow.split("  pull_request:", 1)
pr = pr.split("\njobs:", 1)[0]
for path in ("trunk/user/shared/src/netutils.c",
             "trunk/user/shared/src/netutils.h",
             "trunk/user/rc/src/vlan_interface_policy.h",
             "trunk/user/rc/src/tests/vlan_interface_policy.c",
             "trunk/user/shared/src/bridge_membership_policy.h",
             "trunk/user/shared/src/tests/bridge_membership_policy.c",
             "trunk/user/rc/src/net_wan.c",
             "scripts/check_wan_vlan_setup.py"):
    require(push.count(f'"{path}"') == 1 and pr.count(f'"{path}"') == 1,
            f"WAN workflow push/PR paths must include {path}")
require("python3 scripts/check_wan_vlan_setup.py" in workflow,
        "WAN workflow must execute the VLAN/bridge source contract")

viptv_test = (rc / "tests/wan_viptv_static_policy.c").read_text()
viptv_test_main = body(viptv_test, "main(void)")
for case in ("test_old_vlan_metadata_is_cleared_before_vlan_removal",
             "test_old_vlan_clear_failure_preserves_vlan_and_skips_removal",
             "test_old_vlan_remove_failure_restores_recovery_identity",
             "test_old_vlan_restore_failure_preserves_remove_error",
             "test_old_vlan_transition_rejects_incomplete_callbacks"):
    require(case in viptv_test and case + "();" in viptv_test,
            "old IPTV VLAN replacement regression missing " + case)
for case in ("test_old_vlan_metadata_is_cleared_before_vlan_removal",
             "test_old_vlan_clear_failure_preserves_vlan_and_skips_removal",
             "test_old_vlan_remove_failure_restores_recovery_identity",
             "test_old_vlan_restore_failure_preserves_remove_error",
             "test_old_vlan_transition_rejects_incomplete_callbacks"):
    require(case in viptv_test and case + "();" in viptv_test,
            "old IPTV VLAN replacement regression missing " + case)
static_multicast = body(wan, "wan_viptv_static_start_multicast(void *opaque)")
require(("static int" + chr(10) + "wan_viptv_static_start_multicast") in wan and
        "return start_igmpproxy(context->ifname);" in static_multicast,
        "static IPTV must return its IGMP proxy startup result")
static_start = body(viptv_policy, "wan_viptv_static_start(")
static_publish = body(wan, "wan_viptv_static_publish_snapshot(void *opaque)")
static_clear = body(wan, "wan_viptv_static_clear_address(void *opaque)")
require("int (*publish_snapshot)(void *context);" in viptv_policy and
        "int (*clear_address)(void *context);" in viptv_policy and
        "status = ops->publish_snapshot(context);" in static_start and
        "rollback_status = ops->clear_address(context);" in static_start and
        static_start.index("ops->publish_snapshot(context)") <
        static_start.index("ops->clear_address(context)") <
        static_start.index("ops->add_default_route(context)"),
        "static IPTV must clear its configured address and stop route/multicast startup after publication failure")
for key in ("manv_ipaddr", "manv_netmask", "manv_gateway"):
    require('"' + key + '"' in static_publish,
            "static IPTV snapshot is missing " + key)
require("wan_dhcp_nvram_publish_values(names, values, 3)" in static_publish and
        'ifconfig(context->ifname, IFUP, "0.0.0.0", NULL)' in static_clear,
        "static IPTV address/mask/gateway publication must be compensatable and have address cleanup")
static_start_compact = "".join(static_start.split())
route_start_pos = static_start_compact.index("status=ops->add_default_route(context);")
multicast_start_pos = static_start_compact.index(
    "multicast_status=ops->start_multicast(context);", route_start_pos
)
status_merge_pos = static_start_compact.index(
    "result=route_status_accumulate(status,multicast_status);", multicast_start_pos
)
errno_restore_pos = static_start_compact.index(
    "returnwan_viptv_start_restore_failure_errno(result,first_failure_errno);",
    status_merge_pos
)
require(route_start_pos < multicast_start_pos < status_merge_pos < errno_restore_pos,
        "static IPTV must attempt multicast after route failure, aggregate both statuses, and restore the first errno")
for test_name in ("test_snapshot_failure_clears_address_and_skips_routes_and_multicast",
                  "test_snapshot_failure_preserves_primary_error_when_address_clear_fails",
                  "test_multicast_failure_is_returned_without_gateway",
                  "test_first_route_error_is_preserved_when_multicast_also_fails"):
    require(test_name in viptv_test and test_name + "();" in viptv_test,
            f"static IPTV regression missing {test_name}")
for signature, operation, description in (
    ("man_up_internal_with_route_status(char *man_ifname, int unit,", "start_igmpproxy(man_ifname)", "MAN startup"),
    ("man_down_internal(char *man_ifname, int unit, int clear_dhcp_address)", "stop_igmpproxy(man_ifname)", "MAN teardown"),
    ("wan_up_internal_with_route_status(char *wan_ifname, int unit,", "start_igmpproxy(wan_ifname)", "WAN startup"),
    ("wan_down_internal(char *wan_ifname, int unit, int is_static,", "stop_igmpproxy(wan_ifname)", "WAN teardown"),
):
    function = body(wan, signature)
    require(f"route_status = {operation};" in function and
            "status = route_status_accumulate(status, route_status);" in function,
            f"{description} must preserve IGMP proxy status")
dynamic_policy = body(viptv_policy, "wan_viptv_dynamic_start_with_rollback(")
dynamic_policy_code = " ".join(dynamic_policy.split())
require(dynamic_policy_code.index("ops->start(context)") <
        dynamic_policy_code.index("ops->stop_client(context)") <
        dynamic_policy_code.index("ops->rollback_vlan(context)") and
        "if (result->stop_status == 0)" in dynamic_policy_code and
        "errno = start_errno;" in dynamic_policy_code,
        "dynamic IPTV must stop the child before VLAN rollback and preserve the primary error")
dynamic_start_callback = body(wan, "wan_viptv_dynamic_start_callback(void *opaque)")
dynamic_stop_callback = body(wan, "wan_viptv_dynamic_stop_callback(void *opaque)")
dynamic_rollback_callback = body(wan, "wan_viptv_dynamic_rollback_callback(void *opaque)")
require("start_zcip_viptv(" in dynamic_start_callback and
        "start_udhcpc_viptv(" in dynamic_start_callback and
        "stop_udhcpc_viptv_on_interface(context->ifname)" in dynamic_stop_callback and
        '"zcip-viptv"' in dynamic_stop_callback and
        "kill_services(services, 30, 0)" in dynamic_stop_callback and
        "rollback_viptv_vlan_setup(context->rollback_entry)" in dynamic_rollback_callback,
        "dynamic IPTV cleanup must gracefully drain its client before owned VLAN rollback")
stop_wan = body(wan, "stop_wan_locked(void)")
zcip_stop_inventory_start = stop_wan.index("char* svcs_zcip[] = {")
zcip_stop_inventory_end = stop_wan.index("};", zcip_stop_inventory_start)
zcip_stop_inventory = stop_wan[zcip_stop_inventory_start:zcip_stop_inventory_end]
wan_stop_inventory_start = stop_wan.index("char* svcs_wan[] = {")
wan_stop_inventory_end = stop_wan.index("};", wan_stop_inventory_start)
wan_stop_inventory = stop_wan[wan_stop_inventory_start:wan_stop_inventory_end]
zcip_drain = stop_wan.index("kill_services(svcs_zcip, 30, 0)")
iptv_lock = stop_wan.index("iptv_proxy_lifecycle_lock_acquire()")
wan_daemon_stop = stop_wan.index("kill_services(svcs_wan, 3, 1)")
require('"zcip-viptv"' in zcip_stop_inventory and '"zcip"' in zcip_stop_inventory and
        '"zcip-viptv"' not in wan_stop_inventory and '"zcip"' not in wan_stop_inventory and
        zcip_drain < iptv_lock < wan_daemon_stop,
        "full WAN teardown must drain both ZeroConf monitors before the IPTV lock and later WAN daemon stop")
dynamic_launch = body(wan, "launch_viptv_wan(void)")
require(dynamic_launch.index("wan_viptv_ifname_publish_or_rollback(") <
        dynamic_launch.index("wan_viptv_dynamic_start_with_rollback(") and
        "dynamic_context.rollback_entry = &rollback_entry;" in dynamic_launch and
        "retaining VLAN recovery identity" in dynamic_launch,
        "IPTV must publish recovery identity before starting and retain it on uncertain stop")
for case in (
    "test_dynamic_start_success_does_not_stop_or_rollback",
    "test_dynamic_start_failure_stops_before_vlan_rollback",
    "test_dynamic_stop_failure_preserves_vlan_recovery_handle",
    "test_dynamic_rollback_failure_preserves_start_error",
    "test_dynamic_start_rejects_incomplete_callbacks",
):
    require(case in viptv_test and case + "();" in viptv_test_main,
            "dynamic IPTV regression missing or unregistered: " + case)

iptv_dhcp = body(wan, "udhcpc_viptv_bound(char *man_ifname, int is_renew_mode)")
require("multicast_status = start_igmpproxy(man_ifname);" in iptv_dhcp and
        "callback_status = dhcp_bound_callback_status(route_setup_status, mtu_status);" in iptv_dhcp and
        "callback_status = route_status_accumulate(route_setup_status, multicast_status);" not in iptv_dhcp and
        "dhcp_wan_bound_retry_markers_publish(" in iptv_dhcp and
        'wan_dhcp_retry_marker_write, "manv_"' in iptv_dhcp and
        "callback_status = route_status_accumulate(callback_status, publish_status);" in iptv_dhcp and
        "return callback_status;" in iptv_dhcp and
        "nvram_set_int_temp(" not in iptv_dhcp,
        "IPTV DHCP must preserve fail-safe route/MTU retry markers while keeping multicast proxy lifecycle independent")
marker_writer = body(wan, "wan_dhcp_retry_marker_write(void *opaque, unsigned int marker, int value)")
require("wan_nvram_int_temp_status(param_name, value)" in marker_writer and
        '"err", "route_err", "mtu_err"' in marker_writer,
        "WAN DHCP retry marker writer must use checked NVRAM writes for all markers")
marker_publish = body(dhcp_retry_policy, "dhcp_wan_bound_retry_markers_publish(")
require("if (first_status != 0)" in marker_publish and
        "(void)writer(context, marker, 1);" in marker_publish and
        "test_retry_marker_write_failure_keeps_followup_retry_latched" in dhcp_retry_test,
        "DHCP marker publication failure must latch a durable follow-up retry")
iptv_zcip = body(wan, "zcip_viptv_bound(char *man_ifname)")
require("multicast_status = start_igmpproxy(man_ifname);" in iptv_zcip and
        "multicast startup is incomplete" in iptv_zcip and
        "return start_igmpproxy(man_ifname);" not in iptv_zcip and
        "return 0;" in iptv_zcip,
        "ZeroConf IPTV address remains monitored when optional proxy startup fails")
iptv_zcip_down = body(wan, "zcip_viptv_deconfig(char *man_ifname)")
normalized_iptv_zcip_down = " ".join(iptv_zcip_down.split())
require("multicast_status = stop_igmpproxy(man_ifname);" in iptv_zcip_down and
        "status = route_status_accumulate(status, multicast_status);" in iptv_zcip_down and
        "first_failure_errno = rc_service_start_first_negative_errno(" in iptv_zcip_down and
        "rc_service_lifecycle_restore_errno(first_failure_errno);" in iptv_zcip_down and
        "return status;" in iptv_zcip_down,
        "ZeroConf IPTV deconfig must aggregate proxy stop status and preserve raw errno")
for path in ("trunk/user/rc/src/wan_viptv_static_policy.h",
             "trunk/user/rc/src/tests/wan_viptv_static_policy.c"):
    require(path in workflow, f"WAN workflow path missing {path}")

print("WAN VLAN/bridge and IGMP proxy result-propagation contracts: PASS")


# DHCP route addition and IPTV startup preserve checked selector failures. Main WAN
# startup consumes the same selector as hostname/VCI from one NVRAM generation.
route_add = body(wan, "control_dhcp_routes(char *owner,")
wan_dhcp = body(wan, "start_udhcpc_wan(char *wan_ifname, int unit, int wait_lease)")
iptv_dhcp = body(wan, "start_udhcpc_viptv(char *man_ifname)")
route_add_code = " ".join(route_add.split())
wan_dhcp_code = " ".join(wan_dhcp.split())
wan_dhcp_compact = "".join(wan_dhcp.split())
iptv_dhcp_code = " ".join(iptv_dhcp.split())
checked_dr_read = 'get_nvram_match_checked_status( "dr_enable_x", "1", &dr_enable_value)'
for name, code in (("route-add", route_add_code),
                   ("IPTV DHCP", iptv_dhcp_code)):
    require(checked_dr_read in code and
            "if (dr_enable_status != 0)" in code and
            "return dr_enable_status;" in code and
            'nvram_match("dr_enable_x", "1")' not in code,
            f"{name} must preserve dynamic-route NVRAM read errors")
cleanup_dispatch = route_add_code.index("if (!is_add)")
cleanup_call = route_add_code.index("return dhcp_route_cleanup_owned(owner);")
add_dispatch = route_add_code.index("if (is_add)")
checked_dr_read_at = route_add_code.index(checked_dr_read)
require(cleanup_dispatch < cleanup_call < add_dispatch < checked_dr_read_at <
        route_add_code.index("if (!dr_enable_value)"),
        "DHCP route teardown must use the owner manifest before reading add-only options")
require(iptv_dhcp_code.index(checked_dr_read) <
        iptv_dhcp_code.index("if (dr_enable_value)"),
        "IPTV DHCP must check the dynamic-route selector before adding option requests")

option_snapshot_call_prefix = (
    'rc_wan_udhcpc_option_snapshot_read_with('
    'hostname_key,vendor_class_key,"dr_enable_x",'
)
require(
    "char hostname_key[32], vendor_class_key[32];" in wan_dhcp_code and
    'snprintf(hostname_key, sizeof(hostname_key), "wan%d_hostname", unit)' in wan_dhcp_code and
    'snprintf(vendor_class_key, sizeof(vendor_class_key), "wan%d_vci", unit)' in wan_dhcp_code and
    option_snapshot_call_prefix in wan_dhcp_compact and
    '"ip6_service"' in wan_dhcp_code and
    '#if defined (USE_IPV6)' in wan_dhcp_code and
    '#else' in wan_dhcp_code and
    'NULL' in wan_dhcp_code and
    "if (option_status != 0)" in wan_dhcp_code and
    "return option_status;" in wan_dhcp_code and
    "if (option_snapshot.request_dynamic_routes)" in wan_dhcp_code and
    "if (option_snapshot.request_6rd_options)" in wan_dhcp_code and
    'get_nvram_match_checked_status(' not in wan_dhcp_code and
    'get_ipv6_type_status(' not in wan_dhcp_code and
    'nvram_match("dr_enable_x", "1")' not in wan_dhcp_code,
    "WAN DHCP must read routes and optional 6rd intent in the transactional hostname/VCI snapshot")
option_snapshot_start = wan_dhcp_compact.index(
    "rc_wan_udhcpc_option_snapshot_read_with("
)
option_snapshot_end = wan_dhcp_compact.index(");", option_snapshot_start) + 2
option_snapshot_call_compact = wan_dhcp_compact[option_snapshot_start:option_snapshot_end]
require(
    '"dr_enable_x"' in option_snapshot_call_compact and
    '"ip6_service"' in option_snapshot_call_compact and
    option_snapshot_call_compact.index('"dr_enable_x"') < option_snapshot_call_compact.index('"ip6_service"') <
    option_snapshot_call_compact.index("&option_snapshot") and
    "&option_snapshot" in option_snapshot_call_compact,
    "WAN DHCP must consume dynamic-route/6rd intent only after the complete option snapshot"
)
route_option_start = wan_dhcp_compact.index(
    "if(option_snapshot.request_dynamic_routes)"
)
route_option_positions = [
    wan_dhcp_compact.index('dhcp_argv[index++]="-O33";'),
    wan_dhcp_compact.index('dhcp_argv[index++]="-O121";'),
    wan_dhcp_compact.index('dhcp_argv[index++]="-O249";')
]
require(
    option_snapshot_call_compact in wan_dhcp_compact and
    wan_dhcp_compact.index(option_snapshot_call_compact) < route_option_start <
    route_option_positions[0] < route_option_positions[1] <
    route_option_positions[2],
    "WAN DHCP must consume dynamic-route intent only after the complete option snapshot"
)
option_policy = (rc / "wan_nvram_status_policy.h").read_text()
option_test = (rc / "tests/wan_nvram_status_policy.c").read_text()
require(
    "rc_wan_udhcpc_option_snapshot_read_with(" in option_policy and
    "test_transactional_udhcpc_start_options_snapshot" in option_test and
    "for (missing_at = 0; missing_at < 4; ++missing_at)" in option_test and
    "for (fail_at = 0; fail_at < 4; ++fail_at)" in option_test and
    "test_transactional_udhcpc_ipv4_only_snapshot_skips_ipv6_selector" in option_test and
    "test_transactional_udhcpc_unknown_ipv6_service_skips_6rd_options" in option_test and
    "fake.end_error = EIO;" in option_test,
    "WAN DHCP option snapshot preserves missing defaults and rejects read/close failures"
)

# Protocol identity is a required reset input, not a lossy legacy nvram_safe_get().
wan_proto_reader = body(
    wan,
    "get_wan_unit_proto_checked_status(int unit, int *wan_proto)"
)
wan_proto_reader_code = " ".join(wan_proto_reader.split())
wan_proto_policy = body(
    wan_ipv4_startup_policy,
    "wan_ipv4_startup_protocol_parse("
)
wan_proto_policy_code = " ".join(wan_proto_policy.split())
require('get_wan_unit_value_copy_status( unit, "proto", proto_text, sizeof(proto_text))' in wan_proto_reader_code and
        "return wan_ipv4_startup_protocol_parse(" in wan_proto_reader_code and
        all(f'strcmp(proto_text, "{proto}") == 0' in wan_proto_policy_code
            for proto in ("pppoe", "pptp", "l2tp", "dhcp", "static")) and
        "return EINVAL;" in wan_proto_policy_code,
        "WAN reset protocol parser must use checked text and shared whitelist must reject unknown values")
wan_reset = body(wan, "reset_wan_vars_status(void)")
wan_reset_code = " ".join(wan_reset.split())
checked_proto_read = "get_wan_unit_proto_checked_status(unit, &wan_proto)"
require(checked_proto_read in wan_reset_code and
        'reset_failure_context = "WAN protocol snapshot";' in wan_reset_code and
        wan_reset_code.index(checked_proto_read) <
        wan_reset_code.index("if (wan_proto == IPV4_WAN_PROTO_IPOE_STATIC)") and
        "wan_proto = get_wan_proto(unit);" not in wan_reset_code,
        "WAN reset must abort on protocol-read errors before branching on protocol")

# WAN interface identity must not collapse custom/factory NVRAM read failures.
wan_mac_reader = body(
    wan,
    "wan_hardware_address_copy_status(char *hardware_address,"
)
wan_mac_reader_code = " ".join(wan_mac_reader.split())
custom_mac_read = 'wan_nvram_checked_get_callback( NULL, "wan_hwaddr_x", &custom_mac)'
fallback_mac_read = 'rc_wan_nvram_copy_value( wan_nvram_checked_get_callback, NULL, "il1macaddr", factory_mac, sizeof(factory_mac))'
require(custom_mac_read in wan_mac_reader_code and
        'rc_wan_nvram_format_mac_override( custom_mac, formatted_mac, sizeof(formatted_mac))' in wan_mac_reader_code and
        fallback_mac_read in wan_mac_reader_code and
        wan_mac_reader_code.index(custom_mac_read) <
        wan_mac_reader_code.index(fallback_mac_read) and
        "if (formatted_mac[0] != '\\0')" in wan_mac_reader_code,
        "WAN custom MAC must be checked and retain legacy factory fallback")
require('wan_hardware_address_copy_status( mac_buf, sizeof(mac_buf))' in wan_reset_code and
        'reset_failure_context = "WAN hardware address configuration";' in wan_reset_code and
        wan_reset_code.index("wan_hardware_address_copy_status(") <
        wan_reset_code.index('set_nvram_persistent_value_status("wan_hwaddr", wan_hwaddr)') and
        'mac_conv("wan_hwaddr_x"' not in wan_reset_code and
        'nvram_safe_get("il1macaddr")' not in wan_reset_code,
        "WAN reset must check MAC source reads before persistent/runtime identity publication")

# Manual WAN underlay selectors and endpoint values are required startup inputs.
manual_snapshot = body(
    wan,
    "wan_manual_endpoint_snapshot(char *wan_addr, size_t wan_addr_size"
)
manual_snapshot_code = " ".join(manual_snapshot.split())
manual_keys = ("wan_ipaddr", "wan_netmask", "wan_gateway", "wan_mtu")
manual_key_positions = [
    manual_snapshot_code.index(f'fields[{index}].param_name = "{key}"')
    for index, key in enumerate(manual_keys)
]
require(manual_key_positions == sorted(manual_key_positions) and
        "return rc_wan_nvram_copy_snapshot(" in manual_snapshot_code and
        "fields, 4, wan_nvram_transaction_begin_callback" in manual_snapshot_code and
        "wan_nvram_transaction_get_callback" in manual_snapshot_code and
        "wan_nvram_transaction_end_callback" in manual_snapshot_code,
        "manual WAN underlay address/netmask/gateway/MTU must be one checked transactional snapshot")

wan_reset = body(wan, "reset_wan_vars_status(void)")
wan_reset_code = " ".join(wan_reset.split())
manual_mode_read = 'get_nvram_match_checked_status( "x_DHCPClient", "0", &manual_endpoint_enabled)'
manual_pppoe_read = 'get_nvram_match_checked_status( "wan_pppoe_man", "1", &manual_pppoe_enabled)'
require(manual_mode_read in wan_reset_code and
        manual_pppoe_read in wan_reset_code and
        "if (proto_status != 0)" in wan_reset_code and
        'reset_failure_context = "manual WAN address-mode selector";' in wan_reset_code and
        'reset_failure_context = "manual PPPoE selector";' in wan_reset_code,
        "manual WAN selector backend errors must abort WAN reset instead of selecting empty defaults")
require(wan_reset_code.index(manual_mode_read) <
        wan_reset_code.index("wan_manual_endpoint_snapshot(") <
        wan_reset_code.index('set_wan_unit_value_status(unit, "man_ipaddr", man_addr)'),
        "manual WAN settings must be snapshotted before publishing the unit endpoint")
for lossy_read in (
    'nvram_match("x_DHCPClient", "0")',
    'nvram_match("wan_pppoe_man", "1")',
    'nvram_safe_get("wan_ipaddr")',
    'nvram_safe_get("wan_netmask")',
    'nvram_safe_get("wan_gateway")',
    'nvram_safe_get("wan_mtu")',
):
    require(lossy_read not in wan_reset_code,
            f"manual WAN reset must not collapse NVRAM errors for {lossy_read}")


# Reusing an existing VLAN is a reversible transaction: snapshot every
# modified attribute before taking it down. The target kernel has no GET
# egress-priority ioctl, so apply that setter last (failed allocation is atomic).
mtu_reader = body(netutils, "get_interface_mtu_status(const char *ifname, int *mtu)")
mac_reader = body(netutils, "get_interface_hwaddr_status(const char *ifname, unsigned char mac[6])")
require("ioctl(sockfd, SIOCGIFMTU, &ifr)" in mtu_reader and
        "ioctl(sockfd, SIOCGIFHWADDR, &ifr)" in mac_reader,
        "reused VLAN rollback must use status-bearing MTU/MAC snapshot readers")
restore_policy = body(vlan_policy, "vlan_interface_restore_existing(")
for marker in ("set_admin_up(ifname, 0)", "set_mtu(ifname, original_mtu)",
               "set_hwaddr(ifname, original_hwaddr)",
               "set_admin_up(ifname, was_up ? 1 : 0)",
               "vlan_interface_restore_record"):
    require(marker in restore_policy,
            "reused VLAN rollback must attempt original attributes and final link state")
for case in (
    "test_reused_vlan_restore_attempts_all_original_attributes_in_order",
    "test_reused_vlan_restore_attempts_all_operations_after_failure",
    "test_reused_vlan_restore_skips_attributes_not_changed",
):
    require(case in vlan_test and case + "();" in vlan_test,
            "VLAN reused-interface restoration regression missing " + case)
vlan_create_body = body(net, "create_vlan_iface_internal(")
restore_vlan = vlan_create_body.index("vlan_interface_restore_existing(")
existing_down = vlan_create_body.index("ret = ifconfig(vlan_ifname, 0, NULL, NULL)")
egress_set = vlan_create_body.index("ret = vconfig_egress_map(vlan_ifname, 0, prio)")
final_up = vlan_create_body.index('ret = ifconfig(vlan_ifname, IFUP, "0.0.0.0", NULL)')
assert vlan_create_body.index("get_interface_flags(vlan_ifname)") < existing_down
assert vlan_create_body.index("get_interface_mtu_status(vlan_ifname, &original_mtu)") < existing_down
assert vlan_create_body.index("get_interface_hwaddr_status(vlan_ifname, original_hwaddr)") < existing_down
assert existing_down < restore_vlan
assert final_up < egress_set
assert egress_set < vlan_create_body.index("if (created_out)", egress_set)
kernel_vlan = (ROOT / "trunk/linux-4.4.x/net/8021q/vlan.c").read_text()
kernel_vlan_dev = (ROOT / "trunk/linux-4.4.x/net/8021q/vlan_dev.c").read_text()
kernel_ioctl = body(kernel_vlan, "static int vlan_ioctl_handler(")
egress_setter = body(kernel_vlan_dev, "int vlan_dev_set_egress_priority(")
require("GET_VLAN_EGRESS_PRIORITY_CMD" not in kernel_ioctl,
        "do not depend on unsupported VLAN egress GET ioctl")
alloc = egress_setter.index("np = kmalloc")
alloc_failure = egress_setter.index("if (!np)", alloc)
publish = egress_setter.index("vlan->egress_priority_map[skb_prio & 0xF] = np", alloc_failure)
assert alloc < alloc_failure < publish
for api in ("get_interface_mtu_status", "get_interface_hwaddr_status"):
    require(api in netutils_header and api in netutils,
            "checked VLAN snapshot API is missing: " + api)

wan6 = (rc / "net_wan6.c").read_text()
wan6_identity_policy = (rc / "wan6_identity_policy.h").read_text()
wan6_identity_test = (rc / "tests/wan6_identity_policy.c").read_text()
sit_start = body(wan6, "start_sit_tunnel_with_snapshot(")
sit_start_compact = "".join(sit_start.split())
sit_failed = sit_start[sit_start.index("failed:"):]
sit_endpoint_policy = sit_start.index("wan6_sit_endpoint_route_add_status(")
sit_endpoint_add = sit_start.index("route_add(wan_ifname, 0, sit_ep,", sit_endpoint_policy)
sit_endpoint_owner = sit_start.index("&wan_route_added", sit_endpoint_policy)
require(sit_endpoint_policy < sit_endpoint_add < sit_endpoint_owner,
        "SIT endpoint route result must be classified before ownership is recorded")
sit_rollback = sit_failed.index("cleanup_status = route_del(")
gateway_normalize = sit_start_compact.index(
    "wan6_sit_route4_gateway_normalize(wan_gate4,wan_gate4_normalized,"
)
endpoint_route_add = sit_start_compact.index("route_add(wan_ifname,0,sit_ep,")
require(
    "wan6_sit_route4_gateway_normalize(wan_gate4,wan_gate4_normalized,"
    "sizeof(wan_gate4_normalized),&wan_gate4_has_gateway)"
    in sit_start_compact and
    "route_gateway=wan_gate4_has_gateway?wan_gate4_normalized:NULL;" in sit_start_compact and
    gateway_normalize < endpoint_route_add,
    "SIT route gateway must be strictly normalized before the legacy inet_aton-backed route helper")
require(sit_start_compact.count(
    "wan6_sit_route4_publish(unit,wan_ifname,sit_ep,route_gateway)"
) == 2, "both persisted SIT route identities must use the normalized gateway")
require(
    "test_sit_route4_gateway_normalization_is_strict_and_preserves_optional_default" in wan6_identity_test and
    "test_sit_route4_gateway_normalization_is_strict_and_preserves_optional_default();" in wan6_identity_test,
    "strict SIT gateway normalization must retain malformed-alias and optional-default tests")
require("(char *)wan6_sit_route4_gateway_argument(route_gateway)" in sit_failed[sit_rollback:],
        "SIT startup rollback must normalize an empty direct-route gateway")
require("wan6_sit_route4_gateway_argument" in wan6_identity_policy and
        "wan6_sit_route4_gateway_argument(gateway)" in wan6 and
        "wan6_sit_route4_gateway_argument(route_gateway)" in sit_start,
        "empty route gateways must be passed as NULL to the IPv4 route API")
require("wan6_sit_route4_record_format" in wan6_identity_policy and
        "wan6_sit_route4_cleanup_record" in wan6_identity_policy and
        "status != 0 && status != ESRCH && status != ENODEV" in wan6_identity_policy,
        "SIT endpoint cleanup must target the persisted owned route and retain metadata on failure")
require("wan6_sit_route4_cleanup(unit)" in sit_start and
        "wan6_sit_route4_publish(" in sit_start and
        "wan6_sit_route4_cleanup(unit)" in wan6,
        "SIT endpoint route ownership must be persisted after creation and cleaned during teardown")
for test_name in (
    "test_sit_route4_empty_gateway_maps_to_null_kernel_argument",
    "test_sit_route4_nonempty_gateway_is_preserved",
    "test_sit_route4_record_format_and_parse_round_trip",
    "test_sit_route4_cleanup_preserves_record_when_route_delete_fails",
    "test_sit_route4_cleanup_clears_record_when_route_is_already_absent",
    "test_sit_route4_cleanup_rejects_malformed_record_without_mutation",
):
    require(test_name in wan6_identity_test and test_name + "();" in wan6_identity_test,
            "SIT IPv4 route teardown regression missing " + test_name)
require("if (add_status == EEXIST)" in wan6_identity_policy and
        "*route_added = 0;" in wan6_identity_policy and
        "*route_added = 1;" in wan6_identity_policy,
        "duplicate SIT endpoint routes must be accepted without claiming ownership")
for test_name in (
    "test_sit_endpoint_route_new_add_is_owned",
    "test_sit_endpoint_route_duplicate_is_accepted_without_ownership",
    "test_sit_endpoint_route_failure_is_not_hidden",
    "test_sit_endpoint_route_requires_ownership_output",
):
    require(test_name in wan6_identity_test and test_name + "();" in wan6_identity_test,
            "SIT endpoint route ownership regression missing " + test_name)
lan_snapshot = sit_start.index('wan6_read_nvram_copy_status(\n\t\t\t"lan_addr6"')
lan_touched = sit_start.index("lan_address_touched = 1;", lan_snapshot)
lan_clear = sit_start.index("clear_if_addr6(IFNAME_BR)", lan_touched)
lan_add = sit_start.index('eval("ip", "-6", "addr", "add", lan_addr6s', lan_clear)
lan_publish = sit_start.index("store_lan_addr6(lan_addr6s)", lan_add)
lan_rollback = sit_failed.index("wan6_sit_restore_lan_addr6(")
require(lan_snapshot < lan_touched < lan_clear < lan_add < lan_publish,
        "SIT LAN address replacement must snapshot its old NVRAM value before any flush/add")
require("previous_lan_addr6" in sit_failed[:sit_failed.index("if (wan_route_added)")] and
        "wan6_sit_clear_lan_addr6" in sit_failed and
        "wan6_sit_add_lan_addr6" in sit_failed and
        "lan_rollback_status" in sit_failed,
        "SIT failure path must clear partial LAN state, restore the prior address and report rollback errors")
require("wan6_sit_restore_lan_addr6" in wan6_identity_policy and
        "if (!address_touched)" in wan6_identity_policy and
        "if (previous_address[0])" in wan6_identity_policy,
        "SIT LAN rollback policy must avoid mutation before touch and restore only a non-empty snapshot")
for test_name in (
    "test_sit_lan_addr6_failure_restores_previous_address",
    "test_sit_lan_addr6_empty_snapshot_only_clears_partial_address",
    "test_sit_lan_addr6_restore_attempts_add_after_clear_failure",
    "test_sit_lan_addr6_no_mutation_skips_compensation",
    "test_sit_lan_addr6_restore_rejects_missing_callbacks",
):
    require(test_name in wan6_identity_test and test_name + "();" in wan6_identity_test,
            "SIT derived LAN IPv6 rollback regression missing " + test_name)


# Bridge member IPv6 configuration is a required precondition, not best effort.
ipv6_policy_body = body(bridge_ipv6_policy, "bridge_ipv6_disable_interfaces(")
ipv6_policy_compact = " ".join(ipv6_policy_body.split())
for marker in ("if (count == 0) return 0;", "if (!ifnames || !control) return EINVAL;",
               "if (!ifnames[i] || !ifnames[i][0]) return EINVAL;",
               "status = control(ifnames[i], 0);", "if (status != 0) return status;"):
    require(marker in ipv6_policy_compact, "bridge IPv6 policy missing: " + marker)
for name in (
    "test_disable_success_order",
    "test_disable_stops_at_first_failure",
    "test_disable_validates_all_names_before_writes",
    "test_snapshot_and_restore_preserve_prior_states",
    "test_snapshot_stops_when_state_read_fails",
    "test_snapshot_rejects_non_boolean_kernel_value",
    "test_snapshot_validates_all_names_before_reads",
    "test_restore_stops_at_first_failed_write",
    "test_restore_validates_all_states_before_writes",
    "test_empty_lists_are_noops",
):
    require(name in bridge_ipv6_test and name + "();" in bridge_ipv6_test,
            "bridge IPv6 test missing " + name)

ipv6_snapshot_body = body(bridge_ipv6_policy, "bridge_ipv6_snapshot_disable_state(")
ipv6_restore_body = body(bridge_ipv6_policy, "bridge_ipv6_restore_disable_state(")
ipv6_snapshot_compact = " ".join(ipv6_snapshot_body.split())
ipv6_restore_compact = " ".join(ipv6_restore_body.split())
for marker in (
    "if (count == 0) return 0;",
    "if (!ifnames || !read_state || !disable_ipv6) return EINVAL;",
    "status = read_state(ifnames[i], &value);",
    "if (value != 0 && value != 1) return EINVAL;",
    "disable_ipv6[i] = value;",
):
    require(marker in ipv6_snapshot_compact,
            "bridge IPv6 state snapshot policy missing: " + marker)
for marker in (
    "if (!ifnames || !disable_ipv6 || !control) return EINVAL;",
    "(disable_ipv6[i] != 0 && disable_ipv6[i] != 1)",
    "status = control(ifnames[i], disable_ipv6[i] ? 0 : 1);",
    "if (status != 0) return status;",
):
    require(marker in ipv6_restore_compact,
            "bridge IPv6 state restore policy missing: " + marker)

soft_lan_compact = "".join(soft_lan.split())
lan_snapshot = soft_lan_compact.index(
    "bridge_ipv6_snapshot_disable_state(ipv6_ifnames,1,bridge_ipv6_read_disable_state,ipv6_disable_state)"
)
lan_snapshot_valid = soft_lan_compact.index("ipv6_state_snapshot_valid=1;", lan_snapshot)
lan_disable_attempt = soft_lan_compact.index("ipv6_disable_attempted=1;", lan_snapshot_valid)
lan_call = "bridge_ipv6_disable_interfaces(ipv6_ifnames,1,control_if_ipv6)"
lan_pos = soft_lan_compact.index(lan_call, lan_disable_attempt)
lan_gate = soft_lan_compact.index("if(ret!=0)", lan_pos)
lan_abort = soft_lan_compact.index("gotorollback;", lan_gate)
lan_attach = soft_lan_compact.index("br_add_del_if_tracked(")
require(
    soft_lan_compact.index("create_vlan_iface_tracked(") <
    lan_snapshot < lan_snapshot_valid < lan_disable_attempt < lan_pos <
    lan_gate < lan_abort < lan_attach,
    "LAN bridge must snapshot prior IPv6 state and gate topology changes on checked disable"
)
lan_rollback = soft_lan_compact.index("rollback:", lan_abort)
lan_restore_guard = soft_lan_compact.index(
    "if(ipv6_disable_attempted&&ipv6_state_snapshot_valid&&!ipv6_vlan_removed){",
    lan_rollback,
)
lan_restore_safe = soft_lan_compact.index("if(vlan_state_safe){", lan_restore_guard)
lan_restore = soft_lan_compact.index(
    "bridge_ipv6_restore_disable_state(ipv6_ifnames,1,ipv6_disable_state,control_if_ipv6);",
    lan_restore_safe,
)
require(lan_rollback < lan_restore_guard < lan_restore_safe < lan_restore,
        "LAN rollback must restore prior IPv6 state only after VLAN membership is safe")
require("ipv6_vlan_removed=1;" in soft_lan_compact and
        "keeps IPv6 disabled on" in soft_lan,
        "LAN rollback must skip restoration for removed VLANs and fail closed on ambiguous membership")

ipv6_reader = body(wan, "bridge_ipv6_read_disable_state(")
ipv6_reader_compact = "".join(ipv6_reader.split())
for marker in (
    "open(path,O_RDONLY)",
    "read(fd,buffer,sizeof(buffer)-1)",
    "strtol(buffer,&end,10)",
    "value<0||value>1",
    "strlen(ifname)>=IFNAMSIZ",
    "strchr(ifname,'/')",
):
    require(marker in ipv6_reader_compact,
            "LAN IPv6 sysctl reader missing checked operation: " + marker)
require(
    "read_eintr_retries=0;" in ipv6_reader_compact and
    "bridge_ipv6_read_retry_eintr(errno,&read_eintr_retries)" in ipv6_reader_compact and
    "while(bytes_read<0&&errno==EINTR)" not in ipv6_reader_compact,
    "IPv6 sysctl reader must use a bounded EINTR retry policy"
)
read_retry_policy = body(
    bridge_ipv6_policy, "bridge_ipv6_read_retry_eintr("
)
read_retry_policy_compact = "".join(read_retry_policy.split())
for marker in (
    "if(!retry_count||saved_errno!=EINTR||",
    "*retry_count>=BRIDGE_IPV6_READ_EINTR_RETRY_LIMIT",
    "++*retry_count;",
):
    require(marker in read_retry_policy_compact,
            "IPv6 sysctl read retry policy missing bounded condition: " + marker)
for name in (
    "test_read_eintr_retry_is_bounded",
    "test_read_eintr_retry_ignores_other_errors",
):
    require(name in bridge_ipv6_test and name + "();" in bridge_ipv6_test,
            "IPv6 sysctl read retry regression missing " + name)
require("control_if_ipv6(lan_ifname, 0)" not in soft_lan_compact,
        "LAN bridge still contains an unchecked IPv6 operation")

soft_wan_compact = " ".join(soft_wan.split())
wan_call = "bridge_ipv6_disable_interfaces(ipv6_ifnames, 2, control_if_ipv6)"
wan_pos = soft_wan_compact.index(wan_call)
wan_gate = soft_wan_compact.index("if (ret != 0)", wan_pos)
wan_abort = soft_wan_compact.index("goto rollback;", wan_gate)
wan_attach = soft_wan_compact.index("wan_attach_attempted = 1;")
require(wan_pos < wan_gate < wan_abort < wan_attach,
        "WAN bridge must verify both member sysctls before attaching either member")
bridge_call = "bridge_ipv6_disable_interfaces( bridge_ipv6_ifnames, 1, control_if_ipv6)"
bridge_pos = soft_wan_compact.index(bridge_call)
bridge_gate = soft_wan_compact.index("if (ret != 0)", bridge_pos)
bridge_abort = soft_wan_compact.index("goto rollback;", bridge_gate)
bridge_up = soft_wan_compact.index('ret = ifconfig(br_ifname, IFUP, "0.0.0.0", NULL);')
require(bridge_pos < bridge_gate < bridge_abort < bridge_up,
        "WAN bridge must verify its own IPv6 sysctl before activation")
for call in ("control_if_ipv6(wan_ifname, 0)", "control_if_ipv6(bwan_ifname, 0)",
             "control_if_ipv6(br_ifname, 0)"):
    require(call not in soft_wan_compact, "WAN bridge contains unchecked operation " + call)


# WAN bridge rollback restores previous IPv6 sysctls only for safe, existing
# interface objects, including the later multi-bridge batch rollback.
wan_ipv6_compact = "".join(soft_wan.split())
wan_owner = body(wan, "struct soft_bridge_wan_ownership {")
for field in (
    "ipv6_state_snapshot_valid",
    "ipv6_members_disable_attempted",
    "ipv6_bridge_disable_attempted",
    "ipv6_wan_iface_removed",
    "ipv6_bwan_iface_removed",
    "ipv6_disable_state[3]",
):
    require(field in wan_owner,
            "WAN bridge ownership must retain IPv6 rollback state: " + field)

require("ipv6_count = br_id >= 2 ? 3 : 2;" in soft_wan and
        "ownership->ipv6_state_snapshot_valid = 1;" in soft_wan and
        "ownership->ipv6_members_disable_attempted = 1;" in soft_wan and
        "ownership->ipv6_bridge_disable_attempted = 1;" in soft_wan,
        "WAN IPv6 snapshot/disable attempts must be recorded before topology failure")
wan_snapshot = wan_ipv6_compact.index(
    "bridge_ipv6_snapshot_disable_state(ipv6_ifnames,(size_t)ipv6_count,bridge_ipv6_read_disable_state,ownership->ipv6_disable_state)"
)
wan_snapshot_valid = wan_ipv6_compact.index(
    "ownership->ipv6_state_snapshot_valid=1;", wan_snapshot
)
wan_member_attempt = wan_ipv6_compact.index(
    "ownership->ipv6_members_disable_attempted=1;", wan_snapshot_valid
)
wan_member_disable = wan_ipv6_compact.index(
    "bridge_ipv6_disable_interfaces(ipv6_ifnames,2,control_if_ipv6);",
    wan_member_attempt,
)
wan_member_gate = wan_ipv6_compact.index("if(ret!=0){", wan_member_disable)
wan_member_abort = wan_ipv6_compact.index("gotorollback;", wan_member_gate)
wan_first_attach = wan_ipv6_compact.index("wan_attach_attempted=1;")
require(
    "ipv6_ifnames[2]=br_ifname;" in wan_ipv6_compact and
    "ipv6_count=br_id>=2?3:2;" in wan_ipv6_compact and
    wan_snapshot < wan_snapshot_valid < wan_member_attempt <
    wan_member_disable < wan_member_gate < wan_member_abort < wan_first_attach,
    "WAN bridge must snapshot members and secondary bridge before checked disable/attach"
)
wan_bridge_attempt = wan_ipv6_compact.index(
    "ownership->ipv6_bridge_disable_attempted=1;", wan_first_attach
)
wan_bridge_disable = wan_ipv6_compact.index(
    "bridge_ipv6_disable_interfaces(bridge_ipv6_ifnames,1,control_if_ipv6);",
    wan_bridge_attempt,
)
wan_bridge_gate = wan_ipv6_compact.index("if(ret!=0){", wan_bridge_disable)
wan_bridge_abort = wan_ipv6_compact.index("gotorollback;", wan_bridge_gate)
wan_enable = wan_ipv6_compact.index(
    'ifconfig(br_ifname,IFUP,"0.0.0.0",NULL);', wan_bridge_abort
)
require(
    wan_first_attach < wan_bridge_attempt < wan_bridge_disable <
    wan_bridge_gate < wan_bridge_abort < wan_enable,
    "secondary WAN bridge IPv6 disable must be checked before bridge activation"
)

wan_restore_policy = body(
    bridge_ipv6_policy, "bridge_ipv6_rollback_restore_mask("
)
wan_restore_compact = "".join(wan_restore_policy.split())
for marker in (
    "if(!snapshot_valid)return0;",
    "if(members_disable_attempted){",
    "if(wan_detached_safe&&!wan_iface_removed)",
    "if(bwan_detached_safe&&!bwan_iface_removed)",
    "if(bridge_disable_attempted&&!bridge_created&&bridge_existed&&bridge_membership_safe)",
):
    require(marker in wan_restore_compact,
            "WAN IPv6 rollback mask missing safety gate: " + marker)
for name in (
    "test_rollback_restore_mask_restores_all_safe_existing_objects",
    "test_rollback_restore_mask_keeps_ambiguous_members_disabled",
    "test_rollback_restore_mask_skips_removed_vlan_and_new_bridge",
    "test_rollback_restore_mask_requires_snapshot_and_disable_attempt",
    "test_rollback_restore_mask_rejects_invalid_flags",
):
    require(name in bridge_ipv6_test and name + "();" in bridge_ipv6_test,
            "WAN IPv6 rollback mask regression missing " + name)

wan_local_rollback = wan_ipv6_compact.index("rollback:")
wan_local_mask = wan_ipv6_compact.index(
    "bridge_ipv6_rollback_restore_mask(", wan_local_rollback
)
wan_local_restore = wan_ipv6_compact.index(
    "restore_soft_bridge_wan_ipv6_state(ownership,ipv6_restore_mask);",
    wan_local_mask
)
wan_local_log = wan_ipv6_compact.index(
    'logmessage(LOGNAME,"WANbridge%ssetupfailed', wan_local_restore
)
require(
    wan_local_rollback < wan_local_mask < wan_local_restore < wan_local_log and
    "ownership->ipv6_bwan_iface_removed=1;" in wan_ipv6_compact,
    "local WAN bridge rollback must restore safe snapshots after detach/removal"
)

wan_batch = body(
    wan, "rollback_soft_bridge_other_entry(struct soft_bridge_other_entry *entry)"
)
wan_batch_compact = "".join(wan_batch.split())
for marker in (
    "bridge->ipv6_bwan_iface_removed=1;",
    "bridge->ipv6_wan_iface_removed=1;",
    "restore_soft_bridge_wan_ipv6_state(bridge,ipv6_restore_mask);",
    "wan_detached_safe&&bwan_detached_safe",
):
    require(marker in wan_batch_compact,
            "multi-bridge rollback must retain WAN IPv6 ownership: " + marker)
wan_restore_helper = body(wan, "restore_soft_bridge_wan_ipv6_state(")
wan_restore_helper_compact = "".join(wan_restore_helper.split())
require(
    "bridge_ipv6_restore_disable_state(&ifname,1,&previous_state,control_if_ipv6);" in wan_restore_helper_compact and
    "if(first_status==0)" in wan_restore_helper_compact and
    "returnfirst_status;" in wan_restore_helper_compact,
    "WAN IPv6 restoration must attempt every safe interface and report first failure"
)

workflow_event_paths = {}
for event in ("push", "pull_request"):
    part = workflow.split("  " + event + ":", 1)[1]
    end = "  pull_request:" if event == "push" else "jobs:"
    paths = part.split(end, 1)[0]
    event_paths = [
        line.strip()[3:-1]
        for line in paths.splitlines()
        if line.strip().startswith('- "') and line.strip().endswith('"')
    ]
    require(len(event_paths) == len(set(event_paths)),
            event + " path filter must not contain duplicate entries")
    workflow_event_paths[event] = set(event_paths)
    for path in ("trunk/user/rc/src/bridge_ipv6_policy.h",
                 "trunk/user/rc/src/tests/bridge_ipv6_policy.c",
                 "scripts/check_wan_vlan_setup.py"):
        require(paths.count('"' + path + '"') == 1,
                event + " path filter missing/duplicates " + path)
require(workflow_event_paths["push"] == workflow_event_paths["pull_request"],
        "WAN route push and pull_request path filters must remain aligned")
require("Compile and run bridge IPv6 disable gate regression" in workflow and
        "ASAN_OPTIONS=detect_leaks=1 /tmp/bridge-ipv6-policy" in workflow,
        "workflow must execute bridge IPv6 regression")
print("WAN bridge IPv6 disable status propagation contract: PASS")


# LAN restart must preserve hardware-address reset failures while still
# continuing the recovery path, so PID 1 can record incomplete restart work.
reset_lan_hwaddr = ('lan_restart_record_status(&restart_status, '
                    '"reset LAN hardware address", reset_lan_vars_status());')
lan_restart_for_reset = body(lan, "full_restart_lan(void)")
require(reset_lan_hwaddr in " ".join(lan_restart_for_reset.split()) and
        "reset_lan_vars();" not in lan_restart_for_reset,
        "LAN restart must aggregate the checked runtime hardware-address reset status")
