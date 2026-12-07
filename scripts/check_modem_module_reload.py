#!/usr/bin/env python3
"""Verify modem driver alternatives are attempted and readiness is propagated."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RC = ROOT / "trunk/user/rc/src"
NETUTILS = (ROOT / "trunk/user/shared/src/netutils.c").read_text()
USB = (RC / "usb_modem.c").read_text()
HOTPLUG = (RC / "hotplug_usb.c").read_text()
SYNC_HELPER = (RC / "config_file_sync.h").read_text()
SYNC_TEST = (RC / "tests/config_file_sync_parent_path.c").read_text()
RC_SOURCE = (RC / "rc.c").read_text()
HEADER = (RC / "rc.h").read_text()
POLICY = (RC / "modem_module_reload_policy.h").read_text()
TEST = (RC / "tests/modem_module_reload_policy.c").read_text()
WAIT_POLICY = (RC / "modem_wan_start_policy.h").read_text()
WAIT_TEST = (RC / "tests/modem_wan_start_policy.c").read_text()
NODE_POLICY = (RC / "modem_node_identity_policy.h").read_text()
NODE_TEST = (RC / "tests/modem_node_file.c").read_text()
WORKFLOW = (ROOT / ".github/workflows/usb-modem-identity-stability.yml").read_text()


def body(source: str, signature: str) -> str:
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
    raise AssertionError(f"unterminated function: {signature}")


unload_callback = body(USB, "modem_module_unload_callback(")
unload_group = body(USB, "unload_modem_driver_group(")
remove_qmi_marker = body(USB, "remove_qmi_client_id_marker(")
unload_all = body(USB, "unload_modem_modules(void)")
reload = body(USB, "reload_modem_modules(int modem_type, int reload)")
assert "is_module_loaded_status(module_name)" in unload_callback
assert "rc_modem_module_unload_attempt_status" in unload_callback
assert "module_smart_unload(module_name, 1)" in unload_callback
assert "if (loaded_status == 1)" in unload_callback
assert "remaining_status = is_module_loaded_status(module_name);" in unload_callback
assert "require confirmed absence" in unload_callback
assert "remaining_status" in unload_callback
assert "if (loaded_status == 1 && remaining_status == 0 && context)" in unload_callback
assert "++*(size_t *)context;" in unload_callback
assert "errno = status;" in unload_callback
assert "rc_modem_module_unload_group_status" in unload_group
assert "&unloaded_count, &successful_count" in unload_group
assert "if (unloaded_count > 0)" in unload_group and "modem_wait_full_delay(1U, sleep);" in unload_group
assert '#include "config_file_sync.h"' in USB
assert "config_file_unlink_staged(QMI_CLIENT_ID)" in remove_qmi_marker
assert "unlink(QMI_CLIENT_ID)" not in remove_qmi_marker
assert "CONFIG_FILE_SYNC_MAX_UNLINK_EINTR_RETRIES" in SYNC_HELPER
assert "test_staged_unlink_retries_eintr_and_preserves_errors" in SYNC_TEST
assert "unload_modem_driver_group(\"all\"" in unload_all
assert "if (status != 0)" in unload_all
assert unload_all.index("if (status != 0)") < unload_all.index("remove_qmi_client_id_marker()")
wdm_remove = body(HOTPLUG, "mdev_wdm_main(int argc, char **argv)")
assert '#include "config_file_sync.h"' in HOTPLUG
owner_gate = wdm_remove.index("else if (modem_qmi_owner_hotplug_cleanup_allowed(")
client_gate = wdm_remove.index("if (client_id_status == 0)", owner_gate)
cid_cleanup = wdm_remove.index("config_file_unlink_staged(QMI_CLIENT_ID)", client_gate)
status_map = wdm_remove.index("modem_qmi_handle_file_unlink_status(", cid_cleanup)
verify_markers = wdm_remove.index("verify_client_status = modem_qmi_status_file_read(", status_map)
assert owner_gate < client_gate < cid_cleanup < status_map < verify_markers
assert "unlink(QMI_CLIENT_ID)" not in wdm_remove
assert wdm_remove.index("modem_qmi_session_lock_acquire(") < owner_gate
assert wdm_remove.index("modem_qmi_session_lock_release(qmi_lock)") > verify_markers
assert "return status;" in unload_all
assert "static const char *const ndis_modules[]" in reload
assert "static const char *const ndis_params[]" in reload
for driver in ("cdc_ether", "rndis_host", "qmi_wwan", "cdc_ncm",
               "huawei_cdc_ncm", "cdc_mbim", "sierra_net"):
    assert f'"{driver}"' in reload
assert '"prefer_mbim=0"' in reload
for driver in ("cdc_acm", "qcserial", "sierra", "option"):
    assert f'"{driver}"' in reload
assert 'load_modem_module_group("NDIS"' in reload
assert 'load_modem_module_group("RAS"' in reload
assert "return status;" in reload
assert "if (reload)" in reload and "modem_wait_full_delay(1U, sleep);" in reload
assert "sleep(1);" not in USB
assert USB.count("modem_wait_full_delay(1U, sleep);") >= 6
assert "while (seconds != 0)" in WAIT_POLICY
assert "seconds = sleep_fn(seconds);" in WAIT_POLICY
assert "test_modem_wait_resumes_interrupted_delay" in WAIT_TEST
assert "test_modem_wait_resumes_interrupted_delay();" in WAIT_TEST
assert "unload_modem_driver_group(\"serial/control\"" in reload
assert "if (status != 0)" in reload
assert reload.index("unload_modem_driver_group(\"serial/control\"") < reload.index("if (status != 0)") < reload.index("load_modem_module_group(\"NDIS\"")
assert reload.index("unload_modem_driver_group(\"NDIS\"") < reload.index("load_modem_module_group(\"RAS\"")
assert reload.index("remove_qmi_client_id_marker()") < reload.index("status = load_modem_module_group(")

loader = body(USB, "load_modem_module_group(")
assert "module_smart_load" in loader and "is_module_loaded_status" in loader
assert "is_module_loaded(module_name)" not in loader
assert "rc_modem_module_load_group_verified" in loader

assert "int  reload_modem_modules(int modem_type, int reload);" in HEADER
assert "int unload_modem_modules(void);" in HEADER
boot = body(RC_SOURCE, "load_usb_modules(")
assert "rc_first_service_start_status" in boot
boot_reader = body(
    RC_SOURCE,
    "rc_boot_nvram_read_int_status(const char *name, int missing_value, int *value)",
)
assert "nvram_get_checked(name, &text)" in boot_reader
assert "rc_wan_nvram_read_int_status(api_result, saved_errno" in boot_reader
assert "saved_errno = errno;" in boot_reader
assert "errno = status;" in boot_reader

assert 'rc_boot_nvram_read_int_status("modem_rule", 0,' in boot
assert 'rc_boot_nvram_read_int_status("modem_type", 0,' in boot
assert 'reload_modem_modules(modem_type, 0)' in boot
assert 'nvram_get_int("modem_rule")' not in boot
assert 'nvram_get_int("modem_type")' not in boot
restore = body(RC_SOURCE, "nvram_restore_defaults(int *optional_status)")
assert "if (!optional_status)" in restore
assert "*optional_status = 0;" in restore
assert "*optional_status = console_loglevel_status;" in restore
assert "rc_modem_read_nvram_settings_status(" in restore
assert "cannot read USB modem configuration; aborting router startup" in restore
assert 'nvram_get_int("modem_rule")' not in restore
assert 'nvram_get_int("modem_type")' not in restore
assert "rc_modem_read_nvram_settings_status" in POLICY
for marker in (
    "test_modem_settings_snapshot_reads_complete_pair",
    "test_modem_settings_first_read_error_publishes_no_values",
    "test_modem_settings_second_read_error_discards_partial_pair",
    "test_modem_settings_absent_keys_keep_legacy_defaults",
    "test_modem_settings_reject_invalid_arguments",
    "test_module_reload_cache_published_only_after_success",
    "test_absent_modules_are_successful_noop_unloads",
    "test_unload_failures_are_aggregated_and_first_errno_preserved",
    "test_unknown_or_invalid_module_presence_fails_closed",
    "test_invalid_unload_group_fails_before_side_effects",
):
    assert marker in TEST

rule_read = boot.index('rc_boot_nvram_read_int_status("modem_rule", 0,')
rule_error = boot.index("if (nvram_status != 0)", rule_read)
rule_enable = boot.index("else if (modem_rule > 0)", rule_error)
type_read = boot.index('rc_boot_nvram_read_int_status("modem_type", 0,', rule_enable)
type_error = boot.index("if (nvram_status != 0)", type_read)
reload_call = boot.index("reload_modem_modules(modem_type, 0)", type_error)
usb_host = boot.index("/* start usb host */")
assert rule_read < rule_error < rule_enable < type_read < type_error < reload_call < usb_host
assert "rc_first_service_start_status(start_status" in boot[rule_error:type_read]
assert "rc_first_service_start_status(start_status" in boot[type_error:reload_call]
assert "nvram_get_int(" not in boot[rule_read:usb_host]


remove = body(USB, "safe_remove_usb_modem(void)")
transport_reader = body(USB, "usb_modem_read_transport_status(int *is_ndis)")
assert 'nvram_get_checked("modem_type", &value)' in transport_reader
assert "rc_wan_nvram_read_int_status(api_result, saved_errno" in transport_reader
assert "rc_wan_nvram_modem_is_ndis_status(status, modem_type" in transport_reader
assert "if (status != 0)" in transport_reader and "errno = status;" in transport_reader
assert "usb_modem_read_transport_status(&is_ndis)" in remove
transport_failure = remove.index("if (modem_type_status != 0)")
transport_return = remove.index("return -1;", transport_failure)
ndis_branch = remove.index("if (is_ndis)")
assert transport_failure < transport_return < ndis_branch
assert transport_return < remove.index("stop_udhcpc_wan(0)")
assert transport_return < remove.index('kill_services_with_pidfiles(NULL, pidfiles, "pppd"')
assert 'nvram_get_int("modem_type")' not in remove

notify_start = RC_SOURCE.index('else if (!strcmp(entry->d_name, RCN_RESTART_MODEM))')
notify_end = RC_SOURCE.index('else if (strcmp(entry->d_name, RCN_RESTART_SPOOLER)', notify_start)
notify = RC_SOURCE[notify_start:notify_end]
notify_config = notify.index("rc_modem_read_nvram_settings_status(")
notify_config_error = notify.index("if (modem_settings_status != 0)", notify_config)
notify_identity = notify.index("if (!transition_failed)", notify_config_error)
assert notify_config < notify_config_error < notify_identity
assert 'nvram_get_int("modem_rule")' not in notify
assert 'nvram_get_int("modem_type")' not in notify
assert "if (!transition_failed && nvram_modem_rule != modem_rule)" in notify
assert notify.count("if (!modem_wan_restart_allowed(modem_identity_status))") == 1
assert notify.count("modem_identity_status = get_usb_modem_wan_status(") == 1
assert notify.index("if (!transition_failed && nvram_modem_rule != modem_rule)") > notify_config_error
assert "stop_failed" not in notify
assert notify.count("rc_modem_module_reload_cache_publish(") == 3
assert notify.count("reload_modem_modules(modem_type, 1)") == 2

rule_change = notify.index("if (!transition_failed && nvram_modem_rule != modem_rule)")
rule_publish = notify.index("rc_modem_module_reload_cache_publish(", rule_change)
rule_failure = notify.index("if (module_reload_status != 0)", rule_publish)
rule_failed = notify.index("transition_failed = 1;", rule_failure)
rule_ready = notify.index("modules_reloaded = 1;", rule_failed)
rule_unload = notify.index("unload_modem_modules()", rule_change)
rule_unload_publish = notify.rfind("rc_modem_module_reload_cache_publish(", rule_change, rule_unload)
rule_unload_failure = notify.index("if (module_reload_status != 0)", rule_unload)
assert rule_change < rule_publish < rule_failure < rule_failed < rule_ready
assert rule_unload_publish < rule_unload < rule_unload_failure
assert "rc_modem_module_reload_cache_publish(" in notify[rule_unload_publish:rule_unload]
assert "modem rule disable transition failed; retaining previous cache for retry" in notify
assert "action_result = rc_notify_merge_action_result(" in notify[rule_unload_failure:]
assert "nvram_modem_rule = modem_rule;" not in notify
assert "reload_modem_modules(modem_type, 1)" in notify[rule_publish:rule_failure]

type_change = notify.index("if (!transition_failed && nvram_modem_type != modem_type)")
type_publish = notify.index("rc_modem_module_reload_cache_publish(", type_change)
type_failure = notify.index("if (module_reload_status != 0)", type_publish)
type_failed = notify.index("transition_failed = 1;", type_failure)
type_cache = notify.index("nvram_modem_type = modem_type;", type_failed)
wan_restart = notify.index("if (!transition_failed && need_restart_wan)")
assert type_change < type_publish < type_failure < type_failed < type_cache < wan_restart
assert "reload_modem_modules(modem_type, 1)" in notify[type_publish:type_failure]
assert "retaining previous cache for retry" in notify
cache_publish = body(POLICY, "rc_modem_module_reload_cache_publish(")
assert "if (!cached_value)" in cache_publish and "return EINVAL;" in cache_publish
assert "if (reload_status != 0)" in cache_publish
assert "return reload_status > 0 ? reload_status : EIO;" in cache_publish
assert "*cached_value = requested_value;" in cache_publish
assert notify.index("if (!transition_failed && need_restart_wan)") > type_failed

attempt = body(POLICY, "rc_modem_module_unload_attempt_status(")
unload_policy = body(POLICY, "rc_modem_module_unload_group_status(")
assert "if (loaded_status == 0)" in attempt
assert "return -loaded_status;" in attempt
assert "return unload_errno;" in attempt
assert "return EIO;" in attempt
assert "return EBUSY;" in attempt
assert "remaining_status == 0" in attempt
assert "remaining_status == 1" in attempt
assert "Validate the entire module set before causing unload side effects." in POLICY
assert "result = unload(module_names[i], context);" in unload_policy
assert "if (result == 1)" in unload_policy
assert "saved_errno > 0" in unload_policy
assert "return first_error;" in unload_policy
assert "if (probe_status == 1)" in POLICY
assert "probe_status < 0" in POLICY
assert "probe_status > 1" in POLICY
assert "first_probe_error" in POLICY
assert "return first_probe_error;" in POLICY
assert "return ENODEV;" in POLICY
assert "Validate the entire group before invoking any loader." in POLICY
for marker in (
    "test_ndis_interface_index_distinguishes_absent_from_unknown",
    "rc_modem_interface_index_presence_status",
    "test_one_available_alternative_is_sufficient",
    "test_already_loaded_alternative_counts_as_ready",
    "test_all_missing_alternatives_fail_the_group",
    "test_unknown_probe_is_not_counted_as_available",
    "test_invalid_probe_value_fails_closed",
    "test_driver_specific_parameter_is_forwarded",
    "test_invalid_group_fails_before_side_effects",
    "USB modem module alternative readiness policy: PASS",
):
    assert marker in TEST

FILTERS = WORKFLOW.split("permissions:", 1)[0]
for path in (
    "scripts/check_modem_module_reload.py",
    "trunk/user/rc/src/rc.c",
    "trunk/user/rc/src/rc.h",
    "trunk/user/rc/src/modem_module_reload_policy.h",
    "trunk/user/rc/src/tests/modem_module_reload_policy.c",
    "trunk/user/shared/src/netutils.c",
    "trunk/user/shared/src/netutils.h",
):
    assert FILTERS.count(path) == 2, f"push/pull_request path filter missing: {path}"
assert "python3 scripts/check_modem_module_reload.py" in WORKFLOW

print("USB modem module alternatives and readiness propagation contract: PASS")

# Metadata ENOENT is the sole automatic-fallback condition. Corrupt, unsafe or
# unreadable files must be propagated through both RAS and NDIS WAN paths.
node_read_status = body(NODE_POLICY, "modem_node_file_read_status_error(")
assert "status == 0 || status == ENOENT" in node_read_status
assert "return status > 0 ? status : EIO;" in node_read_status
find_node = body(USB, "find_modem_node(")
assert "modem_node_file_read_status_error(status)" in find_node
assert "errno = read_error;" in find_node
assert "errno = ENOENT;" in find_node
get_node = body(USB, "get_modem_node(")
assert "valid_node < 0 && errno == ENOENT" in get_node
ras_node = body(USB, "get_modem_node_ras(")
assert "if (errno != ENOENT)" in ras_node
assert "*selection_status_out = errno > 0 ? errno : EIO;" in ras_node
ndis_name = body(USB, "\nget_modem_ndis_ifname(")
assert "if (errno != ENOENT)" in ndis_name
assert "errno = 0;" in ndis_name
ndis_ready = body(USB, "is_ready_modem_ndis(")
assert "get_interface_index(ndis_ifname)" in ndis_ready
assert "rc_modem_interface_index_presence_status(" in ndis_ready
assert "is_interface_exist(ndis_ifname)" not in ndis_ready
assert "errno = ENOENT;" in ndis_ready
interface_index = body(NETUTILS, "get_interface_index(const char *ifname)")
assert "saved_errno = errno > 0 ? errno : EIO;" in interface_index
copy_failure = interface_index.index("saved_errno = errno > 0 ? errno : EIO;")
assert copy_failure < interface_index.index("close(sockfd);") < interface_index.index("errno = saved_errno;")
assert "SIOCGIFINDEX" in interface_index and "if (ifindex < 0)" in interface_index
wan_config = body(USB, "get_modem_wan_start_config_status(")
assert "if (errno != ENOENT)" in wan_config
assert "return errno > 0 ? errno : EIO;" in wan_config
ndis_start = body(USB, "launch_wan_usbnet(")
assert "NDIS node metadata is unreadable" in ndis_start
assert "modem_wan_ndis_node_identity_clear_allowed(node_selection_status)" in ndis_start
ndis_start_compact = "".join(ndis_start.split())
ndis_unknown_gate = "modem_wan_ndis_node_identity_clear_allowed(node_selection_status)"
ndis_identity_clear = 'set_wan_unit_value_status(unit,"ifname_t","");'
ndis_unknown_start = ndis_start_compact.index(ndis_unknown_gate)
ndis_identity_clear_pos = ndis_start_compact.index(ndis_identity_clear)
ndis_unknown_branch = ndis_start_compact[ndis_unknown_start:ndis_identity_clear_pos]
assert ndis_unknown_start < ndis_identity_clear_pos
assert "set_wan_unit_error_status(unit,1);" in ndis_unknown_branch
assert "returnmodem_wan_start_status(node_selection_status,error_status);" in ndis_unknown_branch
assert ndis_identity_clear not in ndis_unknown_branch
ndis_stop = body(USB, "\nstop_wan_usbnet(")
assert "if (errno == ENOENT)" in ndis_stop
assert "cannot read USB modem NDIS node metadata during stop" in ndis_stop
assert "return errno;" in ndis_stop
ras_start = body(USB, "launch_wan_modem_ras(")
assert "cannot read USB modem RAS node metadata" in ras_start
for marker in (
    "test_modem_node_file_read_status_error",
    "modem_node_file_read_status_error(ENOENT) == 0",
    "modem_node_file_read_status_error(EINVAL) == EINVAL",
    "modem_node_file_read_status_error(EPERM) == EPERM",
    "modem_node_file_read_status_error(ELOOP) == ELOOP",
    "modem_node_file_read_status_error(-1) == EIO",
):
    assert marker in NODE_TEST
for path in (
    "trunk/user/rc/src/modem_node_identity_policy.h",
    "trunk/user/rc/src/usb_modem.c",
    "trunk/user/rc/src/tests/modem_node_file.c",
):
    assert WORKFLOW.split("permissions:", 1)[0].count(path) == 2

