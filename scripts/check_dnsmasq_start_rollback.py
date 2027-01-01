#!/usr/bin/env python3
"""Verify DNSMasq failed-start cleanup remains serialized and fail-closed."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RC = ROOT / "trunk/user/rc/src"
SERVICES = (RC / "services_ex.c").read_text()
COMMON_EX = (RC / "common_ex.c").read_text()
POLICY = (RC / "dnsmasq_restart_policy.h").read_text()
TEST = (RC / "tests/dnsmasq_restart_policy.c").read_text()
DETACHED_POLICY = (RC / "detached_daemon_start_policy.h").read_text()
DETACHED_TEST = (RC / "tests/detached_daemon_start_policy.c").read_text()
RC_H = (RC / "rc.h").read_text()
DNSMASQ_FILE_HEADER = (RC / "dnsmasq_file.h").read_text()
DNSMASQ_FILE_TEST = (RC / "tests/dnsmasq_file.c").read_text()
LAN6 = (RC / "net_lan6.c").read_text()
DNSMASQ_OPTION_POLICY = (RC / "dnsmasq_nvram_option_policy.h").read_text()
DNSMASQ_OPTION_TEST = (RC / "tests/dnsmasq_nvram_option_policy.c").read_text()
DNSMASQ_STATIC_HOST_POLICY = (RC / "dnsmasq_static_host_policy.h").read_text()
DNSMASQ_STATIC_HOST_TEST = (RC / "tests/dnsmasq_static_host_policy.c").read_text()
DNSMASQ_WORKFLOW = (ROOT / ".github/workflows/dnsmasq-lifecycle.yml").read_text()
SAMBA_WINS_POLICY = (RC / "samba_wins_config_snapshot_policy.h").read_text()
SAMBA_WINS_TEST = (RC / "tests/samba_wins_config_snapshot_policy.c").read_text()


def body(source: str, signature: str) -> str:
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    state = "code"
    position = opening
    while position < len(source):
        ch = source[position]
        nxt = source[position + 1] if position + 1 < len(source) else ""
        if state == "code":
            if ch == '"':
                state = "string"
            elif ch == "'":
                state = "char"
            elif ch == "/" and nxt == "*":
                state = "block"
                position += 1
            elif ch == "/" and nxt == "/":
                state = "line"
                position += 1
            elif ch == "{":
                depth += 1
            elif ch == "}":
                depth -= 1
                if depth == 0:
                    return source[opening + 1:position]
        elif state in ("string", "char"):
            if ch == "\\":
                position += 1
            elif state == "string" and ch == '"':
                state = "code"
            elif state == "char" and ch == "'":
                state = "code"
        elif state == "block" and ch == "*" and nxt == "/":
            state = "code"
            position += 1
        elif state == "line" and ch == "\n":
            state = "code"
        position += 1
    raise AssertionError("unterminated function: " + signature)


def compact(source: str) -> str:
    return " ".join(source.split())


rollback = compact(body(
    SERVICES,
    "static int\ndnsmasq_rollback_failed_start(",
))
# A public stop must compensate a partial ARP cleanup from its captured
# ownership snapshot; restart and failed-start callers instead use the wider
# generated-state rollback and must not duplicate that compensation.
stop_cleanup = compact(body(SERVICES, "static int\nstop_dns_dhcpd_locked_with_snapshot("))
assert "int snapshot_status, int restore_arp_on_cleanup_failure" in compact(SERVICES)
restore_gate = stop_cleanup.index("if (restore_arp_on_cleanup_failure &&")
assert stop_cleanup.index("arpbind_clear(previous_ethers)") < restore_gate
assert "dnsmasq_stop_policy_should_restore_arp( stop_status, snapshot_status, arp_status)" in stop_cleanup
assert "arpbind_restore_ethers_snapshot(previous_ethers)" in stop_cleanup
assert stop_cleanup.index("arpbind_restore_ethers_snapshot(previous_ethers)") < stop_cleanup.index(
    "dnsmasq_stop_policy_cleanup_status(status, arp_status)"
)
stop_internal = compact(body(SERVICES, "static int\nstop_dns_dhcpd_locked_internal("))
assert "stop_dns_dhcpd_locked_with_snapshot( snapshot_status == 0 ? &previous_ethers : NULL, snapshot_status, restore_arp_on_cleanup_failure)" in stop_internal
direct_stop = compact(body(SERVICES, "int\nstop_dns_dhcpd_locked(void)"))
assert "return stop_dns_dhcpd_locked_internal(1);" in direct_stop
rollback_stop_call = compact(body(SERVICES, "dnsmasq_rollback_stop(void *context)"))
assert "return stop_dns_dhcpd_locked_internal(0);" in rollback_stop_call

confirm_started = body(SERVICES, "static int\ndnsmasq_confirm_started(int launch_status)")
assert "process_presence_start_retryable_unknown(presence, scan_error)" in confirm_started
assert "if (presence == PROCESS_PRESENCE_UNKNOWN)" in confirm_started
assert "return scan_error > 0 ? scan_error : EIO;" in confirm_started
assert "DNSMASQ_START_WAIT_ATTEMPTS" in confirm_started
assert "int start_status, int start_errno, int was_running" in SERVICES
assert "start_errno = start_status > 0 ? start_status" not in rollback
assert "start_status, start_errno, dnsmasq_rollback_stop" in rollback
assert "errno = start_errno;" in rollback
rollback_stop = compact(body(SERVICES, "dnsmasq_rollback_stop(void *context)"))
rollback_scan = compact(body(SERVICES, "dnsmasq_rollback_scan(void *context, int *scan_error)"))
rollback_wait = compact(body(SERVICES, "dnsmasq_rollback_wait(void *context, unsigned int seconds)"))
assert "return stop_dns_dhcpd_locked_internal(0);" in rollback_stop
assert "return dnsmasq_process_presence(scan_error);" in rollback_scan
assert "service_wait_seconds(seconds)" in rollback_wait
assert "wait_errno = errno > 0 ? errno : EIO;" in rollback_wait
assert "errno = wait_errno;" in rollback_wait
assert "detached_daemon_start_rollback_with_grace_ops(" in rollback
assert "dnsmasq_rollback_stop" in rollback
assert "dnsmasq_rollback_scan" in rollback
assert "dnsmasq_rollback_wait" in rollback
assert "NULL, 1U, 3U" in rollback
assert "detached_daemon_start_rollback_with_grace_ops(" in DETACHED_POLICY
for marker in (
    "test_late_child_after_initial_rollback_is_stopped",
    "test_rollback_grace_requires_absence_to_remain_stable",
    "test_late_child_that_resists_retry_remains_reported_running",
    "test_rollback_grace_unknown_or_wait_error_never_confirms_absence",
    "test_rollback_grace_unknown_then_absent_remains_unknown",
    "test_rollback_initial_unknown_then_absent_remains_unknown",
):
    assert marker in DETACHED_TEST, marker
assert "dnsmasq_failed_start_may_leave_daemon(presence)" in rollback
assert "errno = start_errno;" in rollback
assert rollback.index("detached_daemon_start_rollback_with_grace_ops(") < rollback.index(
    "dnsmasq_failed_start_may_leave_daemon(presence)"
) < rollback.index("dnsmasq_generated_state_restore_previous( files, previous, current)")
assert rollback.index("dnsmasq_failed_start_may_leave_daemon") < rollback.index(
    "dnsmasq_generated_state_restore_previous( files, previous, current)"
) < rollback.index("errno = start_errno;")
assert "if (files && files->active)" in rollback
assert "preserving current generated files and ARP state" in rollback
assert "failed-start rollback links retained" in rollback
assert "int start_status, int start_errno, int was_running, const char *operation" in SERVICES
assert "dnsmasq_failed_start_should_restore_previous_daemon(" in rollback
assert "dnsmasq_restore_previous_daemon_if_stopped( was_running, presence)" in rollback
restore_daemon = compact(body(
    SERVICES,
    "static int\ndnsmasq_restore_previous_daemon_if_stopped(",
))
assert "int launch_status, start_status, launch_errno;" in restore_daemon
assert "errno = 0;" in restore_daemon
assert 'launch_status = eval("/usr/sbin/dnsmasq");' in restore_daemon
assert "launch_errno = errno;" in restore_daemon
assert "rc_service_eval_failure_errno(launch_status, launch_errno)" in restore_daemon
assert restore_daemon.index("errno = 0;") < restore_daemon.index(
    'launch_status = eval("/usr/sbin/dnsmasq");') < restore_daemon.index(
    "launch_errno = errno;") < restore_daemon.index(
    "rc_service_eval_failure_errno(launch_status, launch_errno)")
assert "errno = start_status;" in restore_daemon
assert "test_restore_launcher_wait_status_is_normalized" in TEST
restore_policy = compact(body(
    POLICY,
    "dnsmasq_failed_start_should_restore_previous_daemon(",
))
assert "dnsmasq_failed_start_should_restore_previous_daemon( int was_running, enum process_presence final_presence, int generated_state_restore_status)" in compact(POLICY)
assert "return was_running && final_presence == PROCESS_PRESENCE_ABSENT && generated_state_restore_status == 0;" in restore_policy
assert "stop_status" not in restore_policy
assert rollback.index("dnsmasq_generated_state_restore_previous(") < rollback.index(
    "if (stop_status != 0)"
) < rollback.index("dnsmasq_failed_start_should_restore_previous_daemon(") < rollback.index(
    "dnsmasq_restore_previous_daemon_if_stopped( was_running, presence)"
) < rollback.index("errno = start_errno;")
assert "else if (stop_status != 0)" not in rollback
assert "stop reported status=%d" in rollback
assert 'dnsmasq_rollback_failed_start( status, start_errno, 0, "start", &static_hosts_snapshot' in compact(SERVICES)
assert 'dnsmasq_rollback_failed_start( start_status, start_errno, was_running, "restart", &static_hosts_snapshot' in compact(SERVICES)
assert "dnsmasq_failed_start_should_restore_previous_daemon(" in POLICY
assert "final_presence == PROCESS_PRESENCE_ABSENT" in POLICY
assert "generated_state_restore_status == 0" in POLICY
assert "dnsmasq_failed_start_should_restore_previous_daemon(" in TEST

# The rollback snapshot must include every generated file whose contents are
# consumed by the daemon: static-host inputs, the active main config and the
# split-DNS server file published during prepare_dns_dhcpd().
snapshot_begin = compact(body(
    SERVICES,
    "static int\ndnsmasq_generated_files_snapshot_begin(",
))
snapshot_restore = compact(body(
    SERVICES,
    "static int\ndnsmasq_generated_files_snapshot_restore(",
))
generated_restore = compact(body(
    SERVICES,
    "static int\ndnsmasq_generated_files_snapshot_restore(",
))
restore_primary = compact(body(
    SERVICES,
    "static int\ndnsmasq_generated_files_snapshot_restore_preserving_primary(",
))
assert "restore_errno = errno ? errno : EIO;" in generated_restore
assert generated_restore.index("restore_errno = errno ? errno : EIO;") < generated_restore.index("logmessage(LOGNAME,")
assert "errno = restore_errno;" in generated_restore
assert generated_restore.index("errno = restore_errno;") < generated_restore.index("return status == 0 ? 0 : restore_errno;")
snapshot_commit = compact(body(
    SERVICES,
    "static void\ndnsmasq_generated_files_snapshot_commit(",
))
assert "#define DNSMASQ_GENERATED_OUTPUT_COUNT 5" in SERVICES
assert "#define DNSMASQ_FILE_SNAPSHOT_SET_MAX 5" in DNSMASQ_FILE_HEADER
for destination in (
    'strcpy(snapshot->destinations[1], "/etc/ethers")',
    'strcpy(snapshot->destinations[2], "/tmp/hosts.static")',
    'strcpy(snapshot->destinations[3], "/etc/dnsmasq.conf")',
    'strcpy(snapshot->destinations[4], DNS_SERVERS_FILE)',
):
    assert destination in snapshot_begin, "DNSMasq rollback snapshot omits " + destination
for body_text, stage in (
    (snapshot_begin, "snapshot creation"),
    (snapshot_restore, "snapshot restore"),
    (snapshot_commit, "snapshot commit"),
):
    for index in range(5):
        assert f"destinations[{index}] = snapshot->destinations[{index}]" in body_text, (
            f"DNSMasq {stage} omits generated output index {index}"
        )
        assert f"backups[{index}] = snapshot->backups[{index}]" in body_text, (
            f"DNSMasq {stage} omits rollback link index {index}"
        )
assert "test_snapshot_set_supports_five_generated_outputs" in (
    (RC / "tests/dnsmasq_file.c").read_text()
)
assert "test_snapshot_set_supports_five_generated_outputs(directory);" in (
    (RC / "tests/dnsmasq_file.c").read_text()
)
primary_errno_policy = compact(body(
    POLICY,
    "static int\ndnsmasq_primary_error_errno(",
))
assert "dnsmasq_primary_error_errno(int primary_status, int primary_errno)" in POLICY
assert "if (primary_status > 0) return primary_status;" in primary_errno_policy
assert "if (primary_errno > 0) return primary_errno;" in primary_errno_policy
assert primary_errno_policy.index("if (primary_status > 0)") < primary_errno_policy.index("if (primary_errno > 0)") < primary_errno_policy.index("return EIO;")
assert "assert(dnsmasq_primary_error_errno(ENOENT, 0) == ENOENT);" in TEST
assert "assert(dnsmasq_primary_error_errno(ENOSPC, EIO) == ENOSPC);" in TEST
assert "assert(dnsmasq_primary_error_errno(0, EIO) == EIO);" in TEST
assert "dnsmasq_primary_error_errno(primary_status, errno)" in restore_primary
assert "dnsmasq_generated_files_snapshot_restore(snapshot)" in restore_primary
assert "if (rollback_status != 0)" in restore_primary
assert "primary=%d rollback=%d" in restore_primary
assert restore_primary.index("dnsmasq_generated_files_snapshot_restore(snapshot)") < restore_primary.index("errno = primary_errno;") < restore_primary.index("return primary_status;")

start = compact(body(SERVICES, "int\nstart_dns_dhcpd_locked(int is_ap_mode)"))
assert start.count("dnsmasq_generated_files_snapshot_restore_preserving_primary(") == 4
assert 'dnsmasq_generated_files_snapshot_restore_preserving_primary( &static_hosts_snapshot, lan_status, "LAN interface readiness preflight")' in start
assert "dnsmasq_generated_files_snapshot_restore(&static_hosts_snapshot)" not in start
assert start.index("errno = 0;") < start.index('eval("/usr/sbin/dnsmasq")')
assert "status = dnsmasq_confirm_started(launch_status)" in start
assert "status = dnsmasq_rollback_failed_start(" in start
assert start.index("dnsmasq_confirm_started(launch_status)") < start.index(
    "dnsmasq_rollback_failed_start("
)
start_success_commit = start.index(
    "dnsmasq_generated_files_snapshot_commit(&static_hosts_snapshot)",
    start.index("arpbind_apply_ethers_snapshot(&current_ethers)")
)
assert start.index("dnsmasq_rollback_failed_start(") < start_success_commit
assert start.index("dnsmasq_confirm_started(launch_status)") < start_success_commit

restart = compact(body(SERVICES, "static int\nrestart_dhcpd_locked(void)"))
assert restart.count("dnsmasq_generated_files_snapshot_restore_preserving_primary(") == 3
assert "dnsmasq_generated_files_snapshot_restore(&static_hosts_snapshot)" not in restart
assert restart.index("arpbind_ethers_snapshot_read(&previous_ethers)") < restart.index(
    "prepare_dns_dhcpd(is_ap_mode, &service_enabled)"
)
assert restart.index(
    "stop_dns_dhcpd_locked_with_snapshot(&previous_ethers, 0, 0)"
) < restart.index('eval("/usr/sbin/dnsmasq")')
assert restart.index("errno = 0;") < restart.index('eval("/usr/sbin/dnsmasq")')
assert "start_status = dnsmasq_confirm_started(launch_status)" in restart
assert "start_status = dnsmasq_rollback_failed_start(" in restart
assert restart.index("dnsmasq_confirm_started(launch_status)") < restart.index(
    "dnsmasq_rollback_failed_start("
)

# The stop-incomplete branch runs before the new static ARP snapshot is applied.
# It may re-publish the previous ownership set, but must never clear entries
# identified only by the not-yet-applied current /etc/ethers snapshot.
stop_postcondition = restart.index("stop_postcondition = dnsmasq_restart_policy_stop_status(")
stop_rollback = restart.index(
    "rollback_status = dnsmasq_generated_state_restore_previous(",
    stop_postcondition,
)
stop_rollback_end = restart.index(";", stop_rollback)
stop_rollback_call = restart[stop_rollback:stop_rollback_end]
assert "dnsmasq_generated_state_restore_previous( &static_hosts_snapshot, &previous_ethers, NULL)" in stop_rollback_call
assert "&current_ethers" not in stop_rollback_call
assert stop_rollback < restart.index("arpbind_apply_ethers_snapshot(&current_ethers)")
restart_success_commit = restart.index(
    "dnsmasq_generated_files_snapshot_commit(&static_hosts_snapshot)",
    restart.index("arpbind_apply_ethers_snapshot(&current_ethers)")
)
assert restart.index("dnsmasq_rollback_failed_start(") < restart_success_commit
assert restart.index("dnsmasq_confirm_started(launch_status)") < restart_success_commit

# A missing user overlay is optional, but a read/copy/flush/close failure must
# not publish a partial DNS server file over the last-known-good snapshot.
user_config_loader = compact(body(COMMON_EX, "int\nload_user_config("))
assert "rc_user_config_copy_stream(fp, fp_user, forbid_list, is_param_forbidden)" in user_config_loader
assert "if (fclose(fp_user) != 0 && status == 0)" in user_config_loader
assert "return status;" in user_config_loader

servers_writer = compact(body(SERVICES, "int\nfill_dnsmasq_servers_status(int *changed)"))
servers_legacy_wrapper = compact(body(SERVICES, "int\nfill_dnsmasq_servers(void)"))
assert "return fill_dnsmasq_servers_status(NULL);" in servers_legacy_wrapper
overlay_load = servers_writer.index(
    'snapshot_status = load_user_config(fp, storage_dir, "dnsmasq.servers", NULL);'
)
overlay_failure = servers_writer.index("if (snapshot_status != 0)", overlay_load)
overlay_publish = servers_writer.index(
    "dnsmasq_file_publish(fp, servers_path, DNS_SERVERS_FILE, 0644)", overlay_load
)
overlay_guard = servers_writer[overlay_failure:overlay_publish]
assert overlay_load < overlay_failure < overlay_publish
assert overlay_guard.index("fclose(fp)") < overlay_guard.index(
    "dnsmasq_file_discard(servers_path)"
) < overlay_guard.index("file_unlock(lock)") < overlay_guard.index("return -1;")
assert "errno = saved_errno;" in overlay_guard
assert "preserving existing server file" in overlay_guard
assert "cannot append user DNSMasq server overlay" in overlay_guard

for public, internal, operation in (
    ("start_dns_dhcpd(int is_ap_mode)", "start_dns_dhcpd_locked(is_ap_mode)", "start"),
    ("restart_dhcpd(void)", "restart_dhcpd_locked()", "restart"),
):
    entry = body(SERVICES, "int\n" + public)
    assert entry.index("dnsmasq_lifecycle_lock_acquire()") < entry.index(internal)
    assert entry.index(internal) < entry.index("dnsmasq_lifecycle_lock_finish(")
    assert f'"{operation}"' in entry

lock_finish = compact(body(
    SERVICES,
    "static int\ndnsmasq_lifecycle_lock_finish(",
))
assert "operation_errno = operation_status != 0 ? dnsmasq_primary_error_errno(operation_status, errno) : 0;" in lock_finish
assert lock_finish.index("operation_errno =") < lock_finish.index("dnsmasq_lifecycle_lock_release(lock_fd)")
assert lock_finish.count("errno = operation_errno;") == 2
assert lock_finish.count("return operation_status;") == 2
assert "errno = lock_errno;" in lock_finish
assert lock_finish.index("if (operation_status != 0)") < lock_finish.index("errno = lock_errno;")

assert "dnsmasq_failed_start_may_leave_daemon(enum process_presence state)" in POLICY
assert "return state != PROCESS_PRESENCE_ABSENT;" in POLICY
assert "dnsmasq_failed_start_may_leave_daemon(PROCESS_PRESENCE_UNKNOWN)" in TEST
assert "dnsmasq_failed_start_may_leave_daemon((enum process_presence)7)" in TEST
assert "int start_dns_dhcpd_locked(int is_ap_mode);" in RC_H
assert "int stop_dns_dhcpd_locked(void);" in RC_H

# Security-sensitive resolver options must be checked before any replacement
# config or generated host input is staged.
prepare = compact(body(
    SERVICES,
    "static int\nprepare_dns_dhcpd(int is_ap_mode, int *service_enabled)",
))
option_reader = compact(body(
    SERVICES,
    "dnsmasq_read_boolean_option(const char *param_name, int *enabled)",
))
assert "nvram_get_checked(param_name, &value)" in option_reader
assert "dnsmasq_nvram_option_status(api_result, saved_errno, value, 0, enabled)" in option_reader
assert "preserving last-known-good configuration" in option_reader
option_names = (
    ("dhcp_filter_aaaa_enabled", "dhcp_filter_aaaa"),
    ("dhcp_all_servers_enabled", "dhcp_all_servers"),
    ("dhcp_strict_order_enabled", "dhcp_strict_order"),
    ("dhcp_stop_dns_rebind_enabled", "dhcp_stop_dns_rebind"),
    ("dhcp_proxy_dnssec_enabled", "dhcp_proxy_dnssec"),
)
snapshot_assignments = []
for local_name, option_name in option_names:
    assignment = local_name + " = dhcp_nvram_snapshot." + local_name
    assert assignment in prepare, "missing unified snapshot field: " + option_name
    snapshot_assignments.append(prepare.index(assignment))
    for helper in (
        "dnsmasq_read_boolean_option",
        "dnsmasq_read_integer_boolean_option",
        "dnsmasq_read_integer_range_option",
        "dnsmasq_read_string_option",
    ):
        assert helper + '("' + option_name + '"' not in prepare
assert snapshot_assignments == sorted(snapshot_assignments)
for local_name, option_name, helper in (
    ("wins_enabled", "wins_enable", "dnsmasq_read_integer_boolean_option"),
    ("vlmcsd_mode", "vlmcsd_enable", "dnsmasq_read_integer_range_option"),
):
    assert local_name + " = dhcp_nvram_snapshot." + local_name in prepare
    assert helper + '("' + option_name + '"' not in prepare
startup_snapshot_calls = [
    prepare.find("dnsmasq_startup_nvram_snapshot_read("),
    prepare.find("dnsmasq_dhcp_config_nvram_snapshot_read("),
]
startup_snapshot_calls = [index for index in startup_snapshot_calls if index >= 0]
assert startup_snapshot_calls, "missing checked DNSMasq startup snapshot"
first_option = min(startup_snapshot_calls)
assert first_option < min(snapshot_assignments)
for side_effect in (
    "dnsmasq_dhcp_range_store_nvram_pair(",
    "fill_static_ethers(ipaddr, netmask, &static_host_nvram_snapshot)",
    "update_hosts_ap()",
    "update_hosts_router(ipaddr)",
    "create_file(DNS_RESOLV_CONF)",
    "dnsmasq_file_open(config_path)",
):
    assert first_option < prepare.index(side_effect), side_effect
for local_name, option_name in option_names:
    assert 'nvram_match("' + option_name + '", "1")' not in prepare
    assert "if (!is_ap_mode && " + local_name + ")" in prepare
assert "api_result < 0" in DNSMASQ_OPTION_POLICY
assert "api_result != 1 || !value" in DNSMASQ_OPTION_POLICY
assert "test_backend_errors_preserve_errno_and_output" in DNSMASQ_OPTION_TEST
assert "test_missing_keys_use_explicit_legacy_defaults" in DNSMASQ_OPTION_TEST
for event in ("push", "pull_request"):
    event_section = DNSMASQ_WORKFLOW.split("  " + event + ":", 1)[1]
    end_marker = "  pull_request:" if event == "push" else "  workflow_dispatch:"
    event_paths = event_section.split(end_marker, 1)[0]
    assert event_paths.count('"trunk/user/rc/src/dnsmasq_nvram_option_policy.h"') == 1
    assert event_paths.count('"trunk/user/rc/src/tests/dnsmasq_nvram_option_policy.c"') == 1
    assert event_paths.count('"trunk/user/rc/src/detached_daemon_start_policy.h"') == 1
    assert event_paths.count('"trunk/user/rc/src/tests/detached_daemon_start_policy.c"') == 1
assert "Compile and run DNSMasq checked option NVRAM regression" in DNSMASQ_WORKFLOW
assert "Compile and run DNSMasq late-daemon rollback grace regression" in DNSMASQ_WORKFLOW
print("DNSMasq resolver option NVRAM fail-closed contract: PASS")

# DHCP enablement is a checked decision, not a raw nvram_match/invmatch boolean.
invmatch_policy = compact(body(
    DNSMASQ_OPTION_POLICY,
    "dnsmasq_nvram_invmatch_status(",
))
assert "if (!matches || !match_value || (missing_matches != 0 && missing_matches != 1)) return EINVAL;" in invmatch_policy
assert "if (api_result < 0) return saved_errno > 0 ? saved_errno : EIO;" in invmatch_policy
assert "if (api_result == 0)" in invmatch_policy
assert "*matches = strcmp(value, match_value) != 0;" in invmatch_policy
invmatch_reader = compact(body(
    SERVICES,
    "dnsmasq_read_invmatch_option(const char *param_name, const char *match_value,",
))
assert "nvram_get_checked(param_name, &value)" in invmatch_reader
assert "dnsmasq_nvram_invmatch_status(api_result, saved_errno, value, match_value, missing_matches, matches)" in invmatch_reader
assert "preserving last-known-good configuration" in invmatch_reader

dhcp_enable = compact(body(
    SERVICES,
    "int\nis_dhcpd_enabled_status(int is_ap_mode, int *enabled)",
))
assert 'dnsmasq_read_boolean_option("dhcp_enable_x", enabled)' in dhcp_enable
assert 'dnsmasq_read_boolean_option("lan_dhcpd_x", &lan_dhcp_enabled)' in dhcp_enable
assert 'dnsmasq_read_invmatch_option("lan_proto_x", "1", 0, &lan_proto_not_dhcp)' in dhcp_enable
assert "if (!lan_dhcp_enabled) return 0;" in dhcp_enable
assert "*enabled = lan_proto_not_dhcp;" in dhcp_enable
legacy_dhcp_enable = compact(body(SERVICES, "int\nis_dhcpd_enabled(int is_ap_mode)"))
assert "is_dhcpd_enabled_status(is_ap_mode, &enabled)" in legacy_dhcp_enable
assert "nvram_match(" not in legacy_dhcp_enable and "nvram_invmatch(" not in legacy_dhcp_enable

assert "int is_dhcpd_enabled_status(int is_ap_mode, int *enabled);" in RC_H
assert "i_dhcp_enable = dhcp_nvram_snapshot.dhcp_enabled;" in prepare
assert "is_dhcpd_enabled_status(" not in prepare
assert "is_dhcpd_enabled(is_ap_mode)" not in prepare
dhcp_snapshot_calls = [
    prepare.find("dnsmasq_startup_nvram_snapshot_read("),
    prepare.find("dnsmasq_dhcp_config_nvram_snapshot_read("),
]
dhcp_snapshot_calls = [index for index in dhcp_snapshot_calls if index >= 0]
assert min(dhcp_snapshot_calls) < prepare.index("fill_static_ethers(ipaddr, netmask, &static_host_nvram_snapshot)")
assert 'dnsmasq_read_string_option("dhcp_wins_x"' not in prepare
assert "dhcp_nvram_snapshot.dhcp_wins" in prepare

# IPv4 DHCP/LAN and IPv6 RA/DHCPv6 values share one pre-stage NVRAM
# transaction on IPv6 builds; IPv4-only builds use the standalone reader.
startup_snapshot = prepare.index("dnsmasq_startup_nvram_snapshot_read(")
startup_error = prepare.index("if (option_status != 0)", startup_snapshot)
v6_open = prepare.index("dnsmasq_file_open(config_path)")
assert startup_snapshot < startup_error < v6_open
assert "dhcp6_status = dnsmasq_dhcp6_startup_nvram_snapshot_read(" not in prepare
for getter in (
    "get_lan_radv_enabled_status(&radv_enabled)",
    "get_lan_dhcp6s_mode_status(&dhcp6_mode)",
    "get_lan_dhcp6s_irt_status(&dhcp6_irt)",
):
    assert getter not in prepare
assert "dhcp6_snapshot.radv_enabled" in prepare
assert "dhcp6_snapshot.dhcp6_mode" in prepare
assert "dhcp6_snapshot.irt" in prepare
assert 'nvram_safe_get("dhcp_dnsv6_x")' not in prepare
for key in ("ip6_lan_sflt", "ip6_lan_sfps", "ip6_lan_sfpe"):
    assert 'nvram_safe_get_int("' + key + '"' not in prepare
assert "get_lan_radv_enabled_status(int *enabled)" in LAN6
assert "get_lan_dhcp6s_mode_status(int *mode)" in LAN6
assert "get_lan_dhcp6s_irt_status(int *irt)" in LAN6
assert "parsed_mode < 0 || parsed_mode > 3" in LAN6

smb_header = compact(body(SERVICES, "int\nwrite_smb_conf_header(FILE *fp)"))
assert "write_smb_conf_header_with_wins_enabled(fp, -1)" in smb_header

smb_header_writer = compact(body(
    SERVICES,
    "static int\nwrite_smb_conf_header_with_wins_enabled(FILE *fp, int wins_enabled)",
))
assert "samba_wins_config_snapshot_read(" in smb_header_writer
assert "samba_ex_nvram_transaction_begin" in smb_header_writer
assert "samba_ex_nvram_transaction_get" in smb_header_writer
assert "samba_ex_nvram_transaction_end" in smb_header_writer
assert "snapshot.local_master" in smb_header_writer
assert "snapshot.workgroup" in smb_header_writer
assert "snapshot.hostname" in smb_header_writer
assert "snapshot.dhcp_wins" in smb_header_writer
assert "sanity_hostname(snapshot.hostname)" in smb_header_writer
assert "get_ap_mode_status(&is_ap_mode)" not in smb_header_writer
assert "is_dhcpd_enabled_status(is_ap_mode, &dhcp_enabled)" not in smb_header_writer
assert "samba_ex_read_local_master_status" not in SERVICES
assert "samba_ex_copy_nvram_value" not in SERVICES
assert "samba_ex_nvram_get(void *context" not in SERVICES

assert "rc_ap_mode_read_status(" in SAMBA_WINS_POLICY
assert "samba_wins_config_snapshot_read(" in SAMBA_WINS_POLICY
assert '"wins_enable"' in SAMBA_WINS_POLICY
assert '"wan_route_x"' in SAMBA_WINS_POLICY
assert '"dhcp_enable_x"' in SAMBA_WINS_POLICY
assert '"lan_dhcpd_x"' in SAMBA_WINS_POLICY
assert '"lan_proto_x"' in SAMBA_WINS_POLICY
assert '"st_samba_lmb"' in SAMBA_WINS_POLICY
assert '"st_samba_workgroup"' in SAMBA_WINS_POLICY
assert '"computer_name"' in SAMBA_WINS_POLICY
assert '"productid"' in SAMBA_WINS_POLICY
assert '"dhcp_wins_x"' in SAMBA_WINS_POLICY
for test_case in (
    "test_wins_enabled_uses_one_snapshot_and_skips_dhcp_inputs",
    "test_router_dhcp_wins_server_is_copied",
    "test_ap_dhcp_semantics_match_dnsmasq",
    "test_hostname_fallback_is_copied_under_same_transaction",
    "test_expected_wins_decision_must_match_snapshot",
    "test_checked_reads_and_transaction_end_fail_closed",
    "test_invalid_values_do_not_publish_partial_snapshot",
    "test_begin_failure_does_not_call_end",
):
    assert test_case + "();" in SAMBA_WINS_TEST

assert "test_invmatch_preserves_nvram_invmatch_semantics" in DNSMASQ_OPTION_TEST
assert "test_invmatch_backend_errors_preserve_output" in DNSMASQ_OPTION_TEST
assert "test_invmatch_invalid_arguments_are_rejected" in DNSMASQ_OPTION_TEST
for event in ("push", "pull_request"):
    event_section = DNSMASQ_WORKFLOW.split("  " + event + ":", 1)[1]
    end_marker = "  pull_request:" if event == "push" else "  workflow_dispatch:"
    event_paths = event_section.split(end_marker, 1)[0]
    assert event_paths.count('"trunk/user/rc/src/services_ex.c"') == 1
    assert event_paths.count('"trunk/user/rc/src/rc.h"') == 1
    assert event_paths.count('"scripts/check_dnsmasq_start_rollback.py"') == 1

static_hosts = body(SERVICES, "fill_static_ethers(const char *")
static_hosts_compact = compact(static_hosts)
assert "dnsmasq_static_host_nvram_snapshot_read(" not in static_hosts_compact
assert "dnsmasq_static_host_nvram_snapshot_read_in_transaction(" not in static_hosts_compact
static_hosts_failed = static_hosts[static_hosts.index("\nfailed:"):]
assert "(void)fclose(fp[i])" not in static_hosts_failed
assert "close_status = fclose(fp[i]);" in static_hosts_failed
assert "fp[i] = NULL;" in static_hosts_failed
assert "close_errno = errno > 0 ? errno : EIO;" in static_hosts_failed
assert "dnsmasq_static_host_cleanup_errno( result, close_status, close_errno)" in compact(static_hosts_failed)
assert "cannot close staged static DHCP file '%s' after preparation failure" in static_hosts_failed
assert static_hosts_failed.index("result = dnsmasq_static_host_cleanup_errno(") < static_hosts_failed.index(
    "cannot close staged static DHCP file"
)

assert "dnsmasq_file_publish_set_with_cleanup_status(" in static_hosts
assert "publish_cleanup_status" in static_hosts
assert "cannot close unprocessed staged static DHCP streams after publication failure" in static_hosts
assert "close_status = DNSMASQ_FILE_ABORT_CLOSE(staged_files[i]);" in DNSMASQ_FILE_HEADER
assert "if (close_errno && cleanup_errno == 0)" in DNSMASQ_FILE_HEADER
assert "*cleanup_status = cleanup_errno;" in DNSMASQ_FILE_HEADER
for marker in (
    "test_publish_set_reports_unprocessed_stream_close_failure",
    "dnsmasq_file_publish_set_with_cleanup_status_ops(",
    "assert(cleanup_status == EACCES)",
    "assert(errno == EIO)",
):
    assert marker in DNSMASQ_FILE_TEST, marker

static_host_cleanup_policy = body(
    DNSMASQ_STATIC_HOST_POLICY,
    "dnsmasq_static_host_cleanup_errno(",
)
assert "if (primary_errno > 0) return primary_errno;" in compact(static_host_cleanup_policy)
assert "return cleanup_errno > 0 ? cleanup_errno : EIO;" in compact(static_host_cleanup_policy)
for marker in (
    "test_static_host_cleanup_errno_preserves_primary_failure",
    "dnsmasq_static_host_cleanup_errno(EINVAL, -1, EBADF) == EINVAL",
    "dnsmasq_static_host_cleanup_errno(0, -1, EBADF) == EBADF",
    "dnsmasq_static_host_cleanup_errno(0, -1, 0) == EIO",
):
    assert marker in DNSMASQ_STATIC_HOST_TEST, marker

print("DNSMasq failed-start rollback and lifecycle-lock contract: PASS")
