#!/usr/bin/env python3
"""Ensure XUPnPD private storage setup fails before daemon launch."""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
RC = ROOT / "trunk/user/rc/src"
source = (RC / "net.c").read_text()
header = (RC / "xupnpd_config_file.h").read_text()
test = (RC / "tests/xupnpd_config_file.c").read_text()
copy_policy = (RC / "xupnpd_config_directory_copy_policy.h").read_text()
copy_test = (RC / "tests/xupnpd_config_directory_copy_policy.c").read_text()
daemon_policy = (RC / "xupnpd_daemon_policy.h").read_text()
detached_policy = (RC / "detached_daemon_start_policy.h").read_text()
daemon_test = (RC / "tests/xupnpd_daemon_policy.c").read_text()
port_policy = (RC / "iptv_proxy_enable_port_policy.h").read_text()
port_test = (RC / "tests/iptv_proxy_enable_port_policy.c").read_text()
settings_policy = (RC / "xupnpd_nvram_settings_policy.h").read_text()
settings_test = (RC / "tests/xupnpd_nvram_settings_policy.c").read_text()


def function_body(text, signature):
    start = text.index(signature)
    brace = text.index("{", start + len(signature))
    depth = 0
    state = "code"
    index = brace
    while index < len(text):
        char = text[index]
        nxt = text[index + 1] if index + 1 < len(text) else ""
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
                    return text[brace + 1:index]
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


startup = function_body(source, "start_xupnpd_locked(char *wan_ifname)")
startup_compact = "".join(startup.split())
initial_snapshot = startup_compact.index(
    "net_xupnpd_nvram_settings_snapshot_read(&nvram_settings,0)"
)
full_snapshot = startup_compact.index(
    "net_xupnpd_nvram_settings_snapshot_read(&nvram_settings,1)"
)
disabled_gate = startup_compact.index("if(!xport_enabled)")
listener_gate = startup_compact.index('services_protected_listener_start_status("XUPnPD")')
process_scan = startup_compact.index("xupnpd_process_presence(NULL,&scan_error)")
assert initial_snapshot < disabled_gate < listener_gate < process_scan
binary_preflight = startup_compact.index(
    "xupnpd_binary_support_status(&binary_supported)"
)
directory_setup = startup_compact.index(
    "xupnpd_config_ensure_directory(dir_dst,0755)"
)
assert process_scan < binary_preflight < full_snapshot < directory_setup
assert "memcpy(lan_addr,nvram_settings.lan_addr,sizeof(lan_addr))" in startup_compact
assert "udpxy_port=nvram_settings.udpxy_port;" in startup_compact
assert "udpxy_enabled=nvram_settings.udpxy_enabled;" in startup_compact
snapshot_reader = function_body(source, "net_xupnpd_nvram_settings_snapshot_read(")
assert "xupnpd_nvram_settings_snapshot_read(" in snapshot_reader
assert "net_nvram_transaction_begin" in snapshot_reader
assert "net_nvram_transaction_get" in snapshot_reader
assert "net_nvram_transaction_end" in snapshot_reader
for marker in (
    '"xupnpd_enable_x"',
    '"lan_ipaddr_t"',
    '"udpxy_enable_x"',
    '"xupnpd_udpxy"',
    "rc_wan_nvram_copy_value",
    "iptv_proxy_enabled_ports_distinct_status",
    "xupnpd_config_valid_ipv4",
    "xupnpd_config_boolean_status",
    "end_transaction(context)",
):
    assert marker in settings_policy, marker
for marker in (
    "test_all_launch_values_use_one_generation",
    "test_disabled_service_skips_unrelated_settings",
    "test_port_only_preflight_skips_launch_configuration",
    "test_second_snapshot_pins_generation_after_preflight",
    "test_missing_udp_settings_preserve_legacy_defaults",
    "test_each_required_read_failure_closes_and_invalidates",
    "test_invalid_address_ports_and_boolean_fail_closed",
    "test_begin_and_end_failures_are_reported",
    "XUPnPD launch NVRAM snapshot regression: PASS",
):
    assert marker in settings_test, marker
tempfile_open = function_body(header, "xupnpd_config_tempfile_open(")
assert "xupnpd_config_ensure_directory(dir_dst, 0755)" in startup
assert "xupnpd_config_directory_trusted_validate(dir_dst, geteuid())" in startup
assert "xupnpd_config_directory_trusted_validate(tmp2, geteuid())" in startup
assert "if (directory_status == 0 && copy_storage)" in startup
assert "xupnpd_config_ensure_directory(tmp2, 0755)" in startup
assert "copy_storage = get_mtd_size(\"Storage\") > 0x10000;" in startup
assert "xupnpd_config_subdirectory_validate(" in startup
assert "S_ISREG(st.st_mode)" in tempfile_open
assert "(st.st_mode & (S_IWGRP | S_IWOTH))" in tempfile_open
assert "errno = EPERM;" in tempfile_open
assert "test_tempfile_rejects_group_or_world_writable_destinations" in test
assert "group-writable.lua" in test and "world-writable.lua" in test

copy_tree = "copy_status = xupnpd_config_copy_directory_atomically(tmp1, tmp2);"
copy_lua = 'copy_wait_status = doSystem("cp -f %s %s", tmp1, tmp2);'
assert startup.count(copy_tree) == 1
assert startup.count(copy_lua) == 1
assert 'doSystem("cp -rf %s %s"' not in startup
assert 'doSystem("cp -rf %s/. %s"' not in startup
assert re.search(r'(?m)^\s*doSystem\("cp -f %s %s"', startup) is None

copy_tree_failure = startup.split(copy_tree, 1)[1].split("} else if", 1)[0]
assert "if (copy_status != 0)" in copy_tree_failure
assert "return copy_status;" in copy_tree_failure
copy_lua_result = startup.split(copy_lua, 1)[1]
copy_lua_compact = "".join(copy_lua_result.split())
assert "copy_errno=errno;" in copy_lua_compact
assert "copy_status=rc_service_system_command_status(copy_wait_status,copy_errno);" in copy_lua_compact
assert "if(copy_status!=0)" in copy_lua_compact
assert "errno=copy_status;" in copy_lua_compact
assert "returncopy_status;" in copy_lua_compact

copy_wrapper = function_body(
    source, "xupnpd_config_copy_directory_atomically(const char *source,")
assert "xupnpd_config_directory_copy_publish_with_ops(" in copy_wrapper
assert "&xupnpd_config_directory_copy_ops" in copy_wrapper
stage_create = function_body(
    source, "xupnpd_config_directory_stage_create(void *context,")
stage_copy = function_body(
    source, "xupnpd_config_directory_stage_copy(void *context,")
stage_publish = function_body(
    source, "xupnpd_config_directory_stage_publish(void *context,")
stage_sync = function_body(
    source, "xupnpd_config_directory_stage_sync(void *context,")
stage_discard = function_body(
    source, "xupnpd_config_directory_stage_discard(void *context,")
assert "mkdtemp(stage_path)" in stage_create
assert 'doSystem("cp -rf %s/. %s", source, stage_path)' in stage_copy
assert "xupnpd_config_directory_sync_tree(stage_path)" in stage_sync
assert "lstat(destination, &st)" in stage_publish
assert "rename(stage_path, destination)" in stage_publish
assert "stage_path[0] = '\\0';" in stage_publish
assert stage_publish.index("rename(stage_path, destination)") < stage_publish.index("stage_path[0] = '\\0';")
assert stage_publish.index("stage_path[0] = '\\0';") < stage_publish.index("config_file_sync_parent(destination)")
assert 'doSystem("rm -rf %s", stage_path)' in stage_discard
copy_policy_compact = "".join(copy_policy.split())
for marker in (
    "ops->copy_into_stage(context,source,stage_path)",
    "ops->prepare_stage(context,source,stage_path)",
    "ops->validate_stage(context,stage_path)",
    "ops->sync_stage(context,stage_path)",
    "ops->publish_stage(context,stage_path,destination)",
    "ops->discard_stage(context,stage_path)",
    "errno=status;",
    "config_file_open_parent_dir(directory_path,directory_name,sizeof(directory_name))",
    "S_ISLNK(path_stat.st_mode)",
    "config_file_sync_fd(entry_fd)",
    "returnconfig_file_sync_fd(directory_fd);",
    "XUPNPD_CONFIG_DIRECTORY_MAX_EINTR_RETRIES8U",
    "staticinlineintxupnpd_config_directory_openat_with_retry",
    "staticinlineintxupnpd_config_directory_fstatat_with_retry",
    "staticinlineintxupnpd_config_directory_fstat_with_retry",
    "staticinlinestructdirent*xupnpd_config_directory_readdir_with_retry",
    "scan_fd=xupnpd_config_directory_openat_with_retry(directory_fd,\".\",O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC)",
    "entry=xupnpd_config_directory_readdir_with_retry(directory);",
    "if(xupnpd_config_directory_fstatat_with_retry(dirfd(directory),entry->d_name,&path_stat,AT_SYMLINK_NOFOLLOW)!=0)",
    "entry_fd=xupnpd_config_directory_openat_with_retry(dirfd(directory),entry->d_name,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC)",
    "if(xupnpd_config_directory_fstat_with_retry(entry_fd,&opened_stat)!=0)",
    "entry_fd=xupnpd_config_directory_openat_with_retry(dirfd(directory),entry->d_name,O_RDONLY|O_NOFOLLOW|O_NONBLOCK|O_CLOEXEC)",
):
    assert marker in copy_policy_compact, marker

for marker in (
    "test_partial_copy_is_never_published_and_is_discarded",
    "test_complete_copy_is_published_with_source_directory_mode",
    "test_existing_destination_is_not_replaced",
    "test_stage_sync_failure_is_never_published_and_is_discarded",
    "test_parent_directory_sync_failure_keeps_visible_directory",
    "test_special_file_is_never_published_and_stage_is_discarded",
    "test_transient_eintr_is_retried_for_tree_walk_calls",
    "test_persistent_fstatat_eintr_is_bounded_and_never_publishes",
    "assert(xupnpd_test_fsync_calls == 4U)",
    "test_cleanup_failure_does_not_mask_copy_failure",
    "XUPnPD staged directory-copy/publish policy regression: PASS",
):
    assert marker in copy_test, marker

for marker in (
    "symlink(tmp1, tmp2) != 0 && errno != EEXIST",
    'unlink("/var/run/xupnpd.pid") != 0 && errno != ENOENT',
    "unlink(tmp2) != 0 && errno != ENOENT",
    "lstat(tmp2, &lua_stat)",
    "S_ISLNK(lua_stat.st_mode)",
    "xupnpd_config_directory_validate(tmp1)",
):
    assert marker in startup, marker

assert "mkdir(tmp2, 0755)" not in startup
assert "symlink(tmp1, tmp2);" not in startup
for marker in (
    "test_ensure_directory_creates_and_rejects_unsafe_paths",
    "test_subdirectory_requires_expected_source_link",
    "xupnpd_config_subdirectory_validate(expected_link, source, 1)",
    "xupnpd_config_subdirectory_validate(wrong_link, source, 1)",
    "XUPnPD storage directory preparation and config-file safety regression: PASS",
):
    assert marker in test, marker

assert startup.index("xupnpd_config_subdirectory_validate(") < startup.index("if (has_daemon)")

presence_scan = function_body(source, "xupnpd_process_presence(void *context, int *scan_error)")
assert 'process_inventory_scan("xupnpd", &snapshot)' in presence_scan
assert "process_snapshot_release(&snapshot)" in presence_scan
binary_helper = function_body(source, "xupnpd_binary_support_status(int *supported)")
support_wrapper = function_body(source, "is_xupnpd_support(void)")
assert 'check_if_file_exist_status("/usr/bin/xupnpd", supported)' in " ".join(binary_helper.split())
assert "errno > 0 ? errno : EIO" in binary_helper
assert "xupnpd_binary_support_status(&supported)" in support_wrapper
assert "check_if_file_exist(" not in support_wrapper

startup = function_body(source, "start_xupnpd_locked(char *wan_ifname)")
assert "if (!is_xupnpd_support())" not in startup
assert "xupnpd_process_presence(NULL, &scan_error)" in startup
process_preflight = startup.index("xupnpd_process_presence(NULL, &scan_error)")
binary_preflight = startup.index("xupnpd_binary_support_status(&binary_supported)", process_preflight)
binary_error = startup.index("if (binary_status != 0)", binary_preflight)
binary_absence = startup.index("if (!binary_supported)", binary_error)
directory_setup = startup.index("xupnpd_config_ensure_directory(dir_dst, 0755)", binary_absence)
assert process_preflight < binary_preflight < binary_error < binary_absence < directory_setup
assert startup.index("process_state != PROCESS_PRESENCE_ABSENT") < binary_preflight
assert startup.index("xupnpd_process_presence(NULL, &scan_error)") < startup.index('unlink("/var/run/xupnpd.pid")')
assert startup.count("xupnpd_process_presence(NULL, &scan_error)") == 2

# The web UI rejects equal active IPTV HTTP ports; enforce this server-side too.
lua_udpxy_start = startup.index('else if (strstr(line, "cfg.udpxy_url="))')
lua_udpxy_end = startup.index(
    'else if (strstr(line, "cfg.daemon")',
    lua_udpxy_start)
lua_udpxy = startup[lua_udpxy_start:lua_udpxy_end]
# C style formatting may wrap a call across lines; compare a whitespace-free
# view so the contract verifies semantics rather than source layout.
lua_udpxy_compact = "".join(lua_udpxy.split())
settings_compact = "".join(settings_policy.split())
port_guard = "iptv_proxy_enabled_ports_distinct_status(settings->http_port,udpxy_port)"
url_publish = 'snprintf(line,sizeof(line),"%scfg.udpxy_url='
assert port_guard in settings_compact
assert 'if(udpxy_port>1023&&udpxy_enabled)lua_rem="";' in lua_udpxy_compact
assert 'if(udpxy_port==0)udpxy_port=4022;' in lua_udpxy_compact
assert "udpxy_enable_x" not in lua_udpxy
assert "xupnpd_udpxy" not in lua_udpxy
assert lua_udpxy_compact.index('if(udpxy_port==0)') < lua_udpxy_compact.index(url_publish)
port_policy_compact = "".join(port_policy.split())
assert "first_enabled&&second_enabled&&first_port==second_port" in port_policy_compact
assert "first_enabled && second_enabled && first_port == second_port" in port_policy
for marker in (
    "test_enabled_listener_ports_must_be_distinct",
    "iptv_proxy_enabled_ports_distinct_status(8080, 8080) == EADDRINUSE",
    "iptv_proxy_enabled_ports_distinct_status(0, 8080) == 0",
    "iptv_proxy_enabled_ports_distinct_status(8080, 65536) == ERANGE",
):
    assert marker in port_test, marker

assert "launch_status = xupnpd_confirm_started(launch_status);" in startup

rollback = function_body(source, "iptv_proxy_rollback_failed_start(")
assert "detached_daemon_start_rollback_with_grace_ops_and_errno(" in rollback
assert "&stop_status, &stop_errno, &final_state, &scan_error" in rollback
assert "stop_errno=%d" in rollback
assert "iptv_proxy_process_wait" in rollback
assert "detached_daemon_start_rollback_with_grace_ops(" in detached_policy
detached_policy_test = (RC / "tests/detached_daemon_start_policy.c").read_text()
for marker in (
    "test_late_child_after_initial_rollback_is_stopped",
    "test_rollback_grace_requires_absence_to_remain_stable",
    "test_late_child_that_resists_retry_remains_reported_running",
    "test_rollback_grace_unknown_or_wait_error_never_confirms_absence",
    "test_rollback_grace_unknown_then_absent_remains_unknown",
    "test_rollback_initial_unknown_then_absent_remains_unknown",
    "test_initial_stop_errno_survives_grace_inventory_scans",
):
    assert marker in detached_policy_test, marker

stop = function_body(source, "stop_xupnpd_locked(void)")
stop_compact = " ".join(stop.split())
assert "xupnpd_process_presence(NULL, &scan_error)" in stop
assert "xupnpd_daemon_stop_preflight(" in stop
assert "xupnpd_daemon_stop_postcondition(" in stop
assert "kill_services(svcs, 3, 1)" in stop
assert "is_xupnpd_support()" not in stop
assert stop.index("xupnpd_daemon_stop_preflight(") < stop.index("kill_services(svcs, 3, 1)")
assert stop.index("kill_services(svcs, 3, 1)") < stop.rindex("xupnpd_process_presence(NULL, &scan_error)")

# Bulk IPTV stop/restart callers must not bypass XUPnPD's identity-aware stop.
group_stop = function_body(
    source,
    "stop_igmpproxy_with_viptv_locked(char *wan_ifname, const char *viptv_iflast)")
assert 'char *svcs[] = { "udpxy", "msd_lite", "igmpproxy", NULL };' in group_stop
assert '#if defined(APP_XUPNPD)' in group_stop
group_xupnpd_guard = group_stop.index("#if defined(APP_XUPNPD)")
group_xupnpd_stop = group_stop.index("stop_xupnpd_locked()", group_xupnpd_guard)
group_generic_stop = group_stop.index("kill_services(svcs, 3, 1)")
assert group_xupnpd_guard < group_xupnpd_stop < group_generic_stop
assert "if (xupnpd_status != 0)" in group_stop
assert "return xupnpd_status;" in group_stop
assert "test_stop_preflight_unknown_refuses_name_wide_kill" in daemon_test
assert "test_stop_postcondition_requires_confirmed_absence" in daemon_test
assert "detached_daemon_start_postcondition_with_ops(" in daemon_policy
assert "detached_daemon_start_postcondition_with_ops(" in detached_policy
assert "process_presence_start_postcondition(0, state)" in detached_policy
for marker in (
    "test_delayed_daemon_appearance_is_accepted",
    "test_absent_child_times_out",
    "test_unknown_inventory_fails_closed",
    "test_wait_interruption_and_invalid_arguments_fail",
    "XUPnPD detached-daemon start/stop process policy regression: PASS",
):
    assert marker in daemon_test, marker

print("XUPnPD storage, config copy, cleanup and detached startup readiness gates: PASS")
