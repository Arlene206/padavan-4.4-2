#!/usr/bin/env python3
"""Supplemental integration checks for process-inventory production wiring."""
import re
from pathlib import Path

def c_function_body(source, signature):
    start = source.find(signature)
    while start >= 0:
        signature_end = start + len(signature)
        brace = source.find("{", signature_end)
        semicolon = source.find(";", signature_end)
        if brace >= 0 and (semicolon < 0 or brace < semicolon):
            break
        start = source.find(signature, semicolon + 1) if semicolon >= 0 else -1
    if start < 0:
        raise AssertionError("missing function definition: " + signature)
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


def has_script_action_status(source, service_label, script_path, action_pattern):
    """Match the C call without deleting whitespace inside string literals."""
    pattern = (
        r"\breturn\s+services_eval_script_action_status\s*\(\s*"
        + re.escape('"' + service_label + '"')
        + r"\s*,\s*"
        + re.escape('"' + script_path + '"')
        + r"\s*,\s*"
        + action_pattern
        + r"\s*\)\s*;"
    )
    return re.search(pattern, source) is not None



root = Path(__file__).resolve().parents[1]

# The service lifecycle job reads the production caller files below in its
# inline source-contract step. Keep its push and pull_request dependency sets
# identical so caller-only changes cannot bypass the lifecycle regression.
service_lifecycle_workflow = (
    root / ".github/workflows/service-lifecycle-esrch-race.yml"
).read_text()


def workflow_trigger_paths(source, event):
    lines = source.splitlines()
    event_header = "  " + event + ":"
    try:
        event_index = lines.index(event_header)
    except ValueError as error:
        raise AssertionError("missing " + event + " event in service lifecycle workflow") from error
    if event_index + 1 >= len(lines) or lines[event_index + 1] != "    paths:":
        raise AssertionError("missing " + event + " paths in service lifecycle workflow")

    paths = []
    for line in lines[event_index + 2:]:
        if not line.startswith("      - "):
            break
        paths.append(line[8:].strip().strip('"'))
    assert paths, event + " path filter is empty"
    assert len(paths) == len(set(paths)), event + " path filter contains duplicates"
    return paths

service_lifecycle_push_paths = workflow_trigger_paths(
    service_lifecycle_workflow, "push"
)
service_lifecycle_pr_paths = workflow_trigger_paths(
    service_lifecycle_workflow, "pull_request"
)
required_service_lifecycle_paths = {
    ".github/workflows/service-lifecycle-esrch-race.yml",
    "trunk/user/rc/src/service_lifecycle_policy.h",
    "trunk/user/rc/src/tests/service_lifecycle_policy.c",
    "trunk/user/shared/src/process_inventory.c",
    "trunk/user/rc/src/common_ex.c",
    "trunk/user/rc/src/services_ex.c",
    "trunk/user/rc/src/services_usb.c",
    "scripts/check_process_lifecycle_integration.py",
}
assert set(service_lifecycle_push_paths) == required_service_lifecycle_paths, (
    "service lifecycle push filter omits or adds a tested dependency"
)
assert service_lifecycle_push_paths == service_lifecycle_pr_paths, (
    "service lifecycle push/pull_request path filters diverge"
)
service_status_test = (root / "trunk/user/rc/src/tests/service_start_status.c").read_text()
init_source = (root / "trunk/user/rc/src/init.c").read_text()
# PID 1 system() helpers must capture errno before diagnostics and expose
# launch failures as a concrete errno without changing the fail-closed boot gate.
fatal_handler = c_function_body(init_source, "handle_sig_fatal(int sig)")
mtd_unlock_call = 'mtd_unlock_wait_status = system("/bin/mtd_write -r unlock mtd1");'
mtd_unlock_at = fatal_handler.index(mtd_unlock_call)
mtd_errno_clear_at = fatal_handler.rfind("errno = 0;", 0, mtd_unlock_at)
mtd_errno_capture_at = fatal_handler.index("mtd_unlock_errno = errno;", mtd_unlock_at)
mtd_normalize_at = fatal_handler.index(
    "mtd_unlock_status = rc_service_system_command_status(",
    mtd_errno_capture_at,
)
mtd_log_at = fatal_handler.index(
    "MTD unlock/reboot helper failed (status=%d, wait_status=%d, errno=%d)",
    mtd_normalize_at,
)
assert (
    mtd_errno_clear_at < mtd_unlock_at < mtd_errno_capture_at
    < mtd_normalize_at < mtd_log_at
)
assert "mtd_unlock_status, mtd_unlock_wait_status, mtd_unlock_errno);" in fatal_handler[mtd_log_at:]

pid1_main_loop = c_function_body(init_source, "init_main_loop(void)")
dev_init_call = 'dev_init_wait_status = system("/sbin/dev_init.sh");'
dev_init_alt_call = 'dev_init_wait_status = system("/sbin/dev_init.sh -l");'
dev_init_call_at = pid1_main_loop.index(dev_init_call)
dev_init_alt_at = pid1_main_loop.index(dev_init_alt_call)
dev_init_clear_at = pid1_main_loop.rfind("errno = 0;", 0, dev_init_call_at)
dev_init_capture_at = pid1_main_loop.index("dev_init_errno = errno;", dev_init_alt_at)
dev_init_normalize_at = pid1_main_loop.index(
    "dev_init_status = rc_service_system_command_status(",
    dev_init_capture_at,
)
dev_init_log_at = pid1_main_loop.index(
    "required device/filesystem initialization failed (status=%d, errno=%d)",
    dev_init_normalize_at,
)
assert (
    dev_init_clear_at < dev_init_call_at < dev_init_alt_at
    < dev_init_capture_at < dev_init_normalize_at < dev_init_log_at
)
assert "dev_init_status, dev_init_errno);" in pid1_main_loop[dev_init_log_at:]
assert "dev_init_status == 0" in pid1_main_loop

storage_app_start_status_test = (root / "trunk/user/scripts/tests/storage_app_start_status.sh").read_text()
syslogd_source = (root / "trunk/user/busybox/busybox-1.24.x/sysklogd/syslogd.c").read_text()
klogd_source = (root / "trunk/user/busybox/busybox-1.24.x/sysklogd/klogd.c").read_text()
rstats_source = (root / "trunk/user/rc/src/rstats.c").read_text()
rstats_services_source = (root / "trunk/user/rc/src/services.c").read_text()
rstats_notification_policy = (root / "trunk/user/rc/src/rstats_notification_policy.h").read_text()
rstats_notification_test = (root / "trunk/user/rc/src/tests/rstats_policy_test.c").read_text()
lldt_main_source = (root / "trunk/user/lldt/src/main.c").read_text()
lldt_osl_source = (root / "trunk/user/lldt/src/osl-linux.c").read_text()
lldt_pidfile_policy = (root / "trunk/user/lldt/src/lldt_pidfile_policy.h").read_text()
lldt_pidfile_test = (root / "trunk/user/lldt/src/tests/lldt_pidfile_policy.c").read_text()
lldt_config_path_policy = (root / "trunk/user/lldt/src/lldt_config_path_policy.h").read_text()
lldt_config_parse_policy = (root / "trunk/user/lldt/src/lldt_config_parse_policy.h").read_text()
lldt_config_path_test = (root / "trunk/user/lldt/src/tests/lldt_config_path_policy.c").read_text()
shared_makefile = (root / "trunk/user/shared/src/Makefile").read_text()
netutils_source = (root / "trunk/user/shared/src/netutils.c").read_text()
net_ifstats_policy = (root / "trunk/user/shared/src/net_ifstats_policy.h").read_text()
net_ifstats_test = (root / "trunk/user/shared/src/tests/net_ifstats_policy.c").read_text()
shared_header = (root / "trunk/user/shared/src/shutils.h").read_text()
shared_source = (root / "trunk/user/shared/src/shutils.c").read_text()
shared_log_errno_test = (root / "trunk/user/shared/src/tests/shutils_log_errno.c").read_text()
shared_pidfile_policy = (root / "trunk/user/shared/src/shutils_pidfile_policy.h").read_text()
shared_pidfile_test = (root / "trunk/user/shared/src/tests/shutils_pidfile_policy.c").read_text()
shared_pidfile_open_test = (root / "trunk/user/shared/tests/shutils_pidfile_open.c").read_text()
pids_source = (root / "trunk/user/shared/src/pids.c").read_text()
process_readdir_policy = (root / "trunk/user/shared/src/process_readdir_policy.h").read_text()
process_readdir_test = (root / "trunk/user/shared/src/tests/process_readdir_policy.c").read_text()
process_inventory = (root / "trunk/user/shared/src/process_inventory.c").read_text()
process_inventory_header = (root / "trunk/user/shared/src/process_inventory.h").read_text()
process_inventory_test = (root / "trunk/user/shared/src/tests/process_inventory.c").read_text()
process_pidfile_source = (root / "trunk/user/shared/src/process_pidfile.c").read_text()
process_pidfile_header = (root / "trunk/user/shared/src/process_pidfile.h").read_text()
process_pidfile_test = (root / "trunk/user/shared/src/tests/process_pidfile.c").read_text()
pids_presence_policy = (root / "trunk/user/shared/src/pids_presence_policy.h").read_text()
pids_presence_test = (root / "trunk/user/shared/src/tests/pids_presence_policy.c").read_text()
common_ex = (root / "trunk/user/rc/src/common_ex.c").read_text()
module_refcount_policy = (root / "trunk/user/rc/src/module_refcount_policy.h").read_text()
module_refcount_test = (root / "trunk/user/rc/src/tests/module_refcount_policy.c").read_text()
char_to_ascii_policy = (root / "trunk/user/rc/src/char_to_ascii_policy.h").read_text()
char_to_ascii_test = (root / "trunk/user/rc/src/tests/char_to_ascii_policy.c").read_text()
policy = (root / "trunk/user/rc/src/service_lifecycle_policy.h").read_text()
lifecycle_services_ex = (root / "trunk/user/rc/src/services_ex.c").read_text()
assert '#include "service_start_status.h"' in lifecycle_services_ex
miniupnpd_firewall_policy = (root / "trunk/user/rc/src/miniupnpd_firewall_restart_policy.h").read_text()
usb_services = (root / "trunk/user/rc/src/services_usb.c").read_text()
usb_modem = (root / "trunk/user/rc/src/usb_modem.c").read_text()
rc_header = (root / "trunk/user/rc/src/rc.h").read_text()
lifecycle_test = (root / "trunk/user/rc/src/tests/service_lifecycle_policy.c").read_text()
net_lan_notification = (root / "trunk/user/rc/src/net_lan.c").read_text()
bridge_init_source = net_lan_notification
bridge_init_function = c_function_body(
    bridge_init_source, "init_bridge(int is_ap_mode, int *switch_wan_status)"
)
bridge_init_policy = (root / "trunk/user/rc/src/bridge_init_policy.h").read_text()
bridge_init_regression = (root / "trunk/user/rc/src/tests/bridge_init_policy.c").read_text()
assert "service_lifecycle_notification_allowed" in policy
assert "service_lifecycle_notify(" in policy
assert "service_lifecycle_preflight(targets, count, ops, context, 1)" in policy
assert "service_lifecycle_signal_targets(targets, count, ops" in policy

# Preserve kill(2)'s ESRCH so the lifecycle engine can verify that the exact
# captured process generation exited before accepting a stop as complete.
for source, signature in (
    (common_ex, "service_lifecycle_send_signal("),
    (lifecycle_services_ex, "inadyn_lifecycle_send_signal("),
    (usb_services, "usb_printer_service_send_signal("),
):
    callback = c_function_body(source, signature)
    callback_compact = "".join(callback.split())
    assert "returnkill(identity->pid,signal_number);" in callback_compact
    assert "errno==ESRCH" not in callback_compact

for case in (
    "test_esrch_after_signal_race_is_confirmed_absent",
    "test_esrch_without_confirmed_exit_remains_failure",
    "test_esrch_after_signal_race_accepts_replacement_generation",
    "test_esrch_recheck_unknown_preserves_identity_error",
):
    assert case in lifecycle_test, "missing ESRCH revalidation regression: " + case

notify_body = policy.split("service_lifecycle_notify(char *service_names[]", 1)[1].split("service_lifecycle_probe_targets", 1)[0]
pidfile_stop_body = common_ex.split("kill_services_with_pidfiles(char *svc_name[]", 1)[1].split("\nint\ncreate_file(", 1)[0]
assert "service_lifecycle_release_targets(targets, count);" in notify_body
assert "free(targets)" not in notify_body
assert "service_lifecycle_release_targets(targets, count);" in pidfile_stop_body
assert "free(targets)" not in pidfile_stop_body
legacy_pidfile_body = c_function_body(
    shared_source, "kill_pidfile_s(char *pidfile, int sig)"
)
assert "#include \"shutils_pidfile_policy.h\"" in shared_source
assert "shutils_pidfile_open(pidfile)" in legacy_pidfile_body
assert "O_NOFOLLOW" in shared_pidfile_policy
assert "O_NONBLOCK" in shared_pidfile_policy
assert "fstat(fd, &st)" in legacy_pidfile_body
assert "shutils_pidfile_metadata_is_safe(&st, geteuid())" in legacy_pidfile_body
assert "S_ISREG(st.st_mode)" not in legacy_pidfile_body
for token in ("(status->st_mode & S_IFMT) == S_IFREG", "status->st_uid == owner", "status->st_nlink == 1", "(status->st_mode & 022) == 0"):
    assert token in shared_pidfile_policy, token
assert "metadata_policy_rejects_unsafe_files" in shared_pidfile_open_test
legacy_pidfile_compact = " ".join(legacy_pidfile_body.split())
assert "process_io_read(fd, buf + length, sizeof(buf) - length)" in legacy_pidfile_compact
assert "shutils_pidfile_parse_record(buf, length, &pid)" in legacy_pidfile_compact
assert "fdopen(" not in legacy_pidfile_body
assert "fread(" not in legacy_pidfile_body
assert "fgets(" not in legacy_pidfile_body
assert "strtoul(" not in legacy_pidfile_body
assert "value > (unsigned long)INT_MAX" in shared_pidfile_policy
assert 'expect_valid("052", 3' in shared_pidfile_test
assert 'expect_invalid("2junk", 5, EINVAL)' in shared_pidfile_test
assert "kill_process_pidfile" not in common_ex
assert "kill_pidfile_s(" not in common_ex
assert "kill_pidfile(" not in common_ex
assert "kill_process_pidfile" not in rc_header
rc_source_dir = root / "trunk/user/rc/src"
legacy_pidfile_kill_callers = [
    source for source in rc_source_dir.glob("*.c")
    if "kill_process_pidfile(" in source.read_text()
]
assert legacy_pidfile_kill_callers == []
assert "test_pidfile_identity_change_blocks_escalation" in lifecycle_test
assert "test_pidfile_unknown_blocks_entire_preflight" in lifecycle_test
assert "test_force_only_pidfile_target_skips_term_and_joins_kill" in lifecycle_test
assert "signal_services_by_identity" in rc_header
assert "signal_services_with_pidfiles" in rc_header
assert "signal_services_with_pidfiles_argv2" in rc_header
assert "kill_services_with_pidfiles_argv2" in rc_header
assert "process_pidfile_read_identity_argv2" in process_pidfile_header
assert "process_pidfile_read_identity_argv2_with_ops" in process_pidfile_header
assert "process_identity_argv2_matches" in process_pidfile_source
assert "test_process_pidfile_argv2_scopes_interface_identity" in process_pidfile_test
assert '"eth3"' in process_pidfile_test and '"br0"' in process_pidfile_test
selector_read = c_function_body(common_ex, "service_lifecycle_read_pidfile(")
assert "if (expected_argv2)" in selector_read
assert "process_pidfile_read_identity_argv2(" in selector_read
selector_notification = c_function_body(
    common_ex, "signal_services_with_pidfiles_argv2("
)
selector_notification_compact = " ".join(selector_notification.split())
assert "service_lifecycle_notify_targets(" in selector_notification_compact
assert "(void *)expected_argv2" in selector_notification_compact
selector_stopper = c_function_body(
    common_ex, "kill_services_with_pidfiles_argv2("
)
selector_stopper_compact = " ".join(selector_stopper.split())
assert "service_lifecycle_stop_targets(" in selector_stopper_compact
assert "(void *)expected_argv2" in selector_stopper_compact
assert "service_lifecycle_notify(svc_name, signal_number, &ops, NULL)" in common_ex
identity_notification = c_function_body(common_ex, "signal_services_by_identity(")
identity_notification_compact = " ".join(identity_notification.split())
assert "service_lifecycle_result_errno(result, errno)" in identity_notification_compact
assert "service_lifecycle_result_errno" in policy
assert "test_result_errno_mapping" in lifecycle_test
scan_target = c_function_body(policy, "service_lifecycle_scan_target(")
scan_target_compact = " ".join(scan_target.split())
assert "errno = 0; state = ops->scan(context, target->name, snapshot);" in scan_target_compact
assert "snapshot->error = errno > 0 ? errno : EIO;" in scan_target_compact
assert "errno = snapshot->error;" in scan_target_compact
assert "test_unknown_notification_preserves_inventory_errno" in lifecycle_test
assert "test_unknown_notification_preserves_validation_errno" in lifecycle_test
validate_helper = c_function_body(policy, "service_lifecycle_validate_identity(")
validate_helper_compact = " ".join(validate_helper.split())
assert "if (target->pidfile)" in validate_helper_compact
assert "state = ops->read_pidfile(context, target->pidfile, target->name, &current);" in validate_helper_compact
assert "service_lifecycle_identity_equal(&current, identity)" in validate_helper_compact
assert validate_helper_compact.index("ops->read_pidfile") < validate_helper_compact.index("ops->validate")
assert "errno = EAGAIN;" in validate_helper_compact
assert "return PROCESS_PRESENCE_UNKNOWN;" in validate_helper_compact
assert "validation_state = ops->validate(context, target->name, identity);" in validate_helper_compact
probe_helper = c_function_body(policy, "service_lifecycle_probe_targets(")
probe_helper_compact = " ".join(probe_helper.split())
assert "if (state == PROCESS_PRESENCE_ABSENT)" in probe_helper_compact
assert "targets[i].initial.count" in probe_helper_compact
assert "service_lifecycle_validate_identity(" in probe_helper_compact
assert "targets[i].initial.items[j]" in probe_helper_compact
assert "test_removed_pidfile_while_process_runs_blocks_stop_success" in lifecycle_test
assert "test_pidfile_replacement_after_old_exit_blocks_stop_success" in lifecycle_test
assert validate_helper_compact.count("state = ops->read_pidfile(context, target->pidfile, target->name, &current);") == 2
assert "state = ops->read_pidfile(context, target->pidfile, target->name, &confirmed);" in validate_helper_compact
assert "state = ops->read_pidfile(context, target->pidfile, target->name, &confirmed);" in validate_helper_compact
assert validate_helper_compact.index("validation_state = ops->validate(context, target->name, identity);") < validate_helper_compact.rindex("state = ops->read_pidfile(context, target->pidfile, target->name, &confirmed);")
second_authority_read = validate_helper_compact[validate_helper_compact.rindex("state = ops->read_pidfile(context, target->pidfile, target->name, &confirmed);"): ]
assert "if (state == PROCESS_PRESENCE_ABSENT) { if (validation_state == PROCESS_PRESENCE_ABSENT) { errno = 0; return validation_state; } errno = EAGAIN; return PROCESS_PRESENCE_UNKNOWN; }" in second_authority_read
assert "if (!service_lifecycle_identity_equal(&confirmed, identity)) { errno = EAGAIN; return PROCESS_PRESENCE_UNKNOWN; }" in second_authority_read
assert "test_pidfile_replacement_after_identity_absence_recheck_blocks_stop_success" in lifecycle_test
assert "test_pidfile_replacement_before_signal_blocks_original_target" in lifecycle_test
assert "test_pidfile_replacement_during_validation_blocks_original_signal" in lifecycle_test
assert "test_pidfile_replacement_during_validation_blocks_notification" in lifecycle_test
assert "test_pidfile_post_validation_read_error_blocks_signal" in lifecycle_test
replacement_branch = validate_helper_compact.split(
    "if (!service_lifecycle_identity_equal(&current, identity))", 1
)[1].split("}", 1)[0]
assert "errno = EAGAIN;" in replacement_branch
assert "return PROCESS_PRESENCE_UNKNOWN;" in replacement_branch
assert "if (validation_state == PROCESS_PRESENCE_UNKNOWN) { if (errno <= 0) errno = EIO; return validation_state; }" in validate_helper_compact
assert "service_lifecycle_validate_identity(" in policy

assert "service_lifecycle_notification_allowed(signal_number)" in common_ex
pidfile_notification = c_function_body(common_ex, "signal_services_with_pidfiles(")
pidfile_notification_compact = " ".join(pidfile_notification.split())
assert "service_lifecycle_notify_targets(targets, count, &ops, NULL, signal_number)" in pidfile_notification_compact
assert "service_lifecycle_result_errno(result, errno)" in pidfile_notification_compact
assert "targets[i].pidfile = pidfile_paths[i]" in pidfile_notification
assert "service_lifecycle_notify_targets" in policy
assert "errno = 0;\n\tstate = ops->read_pidfile" in policy
service_stopper = c_function_body(common_ex, "kill_services(")
service_stopper_compact = " ".join(service_stopper.split())
assert "service_lifecycle_result_errno(result, errno)" in service_stopper_compact
pidfile_stopper = c_function_body(common_ex, "kill_services_with_pidfiles(")
pidfile_stopper_compact = " ".join(pidfile_stopper.split())
assert "errno = EINVAL;" in pidfile_stopper_compact
assert "errno = EOVERFLOW;" in pidfile_stopper_compact
assert "errno = ENOMEM;" in pidfile_stopper_compact
assert "service_lifecycle_result_errno(result, errno)" in pidfile_stopper_compact
assert "signal_services_by_identity(httpd_services, SIGUSR1)" in net_lan_notification
assert 'doSystem("killall %s %s", "-SIGUSR1", "httpd")' not in net_lan_notification
assert "test_identity_bound_notification_preflights_all_targets" in lifecycle_test
assert "test_pidfile_notification_preflights_all_targets" in lifecycle_test
assert "test_unknown_notification_inventory_sends_zero_signals" in lifecycle_test
net_source = (root / "trunk/user/rc/src/net.c").read_text()
storage_services = (root / "trunk/user/rc/src/services_stor.c").read_text()
nfs_export_policy = (root / "trunk/user/rc/src/storage_nfs_export_policy.h").read_text()
nfs_export_test = (root / "trunk/user/rc/src/tests/storage_nfs_export_policy.c").read_text()
rc_header = (root / "trunk/user/rc/src/rc.h").read_text()
config_file_sync_header = (root / "trunk/user/rc/src/config_file_sync.h").read_text()
firefly_config_header = (root / "trunk/user/rc/src/firefly_config_file.h").read_text()
firefly_config_test = (root / "trunk/user/rc/src/tests/firefly_config_file.c").read_text()
minidlna_config_header = (root / "trunk/user/rc/src/minidlna_config_file.h").read_text()
minidlna_config_test = (root / "trunk/user/rc/src/tests/minidlna_config_file.c").read_text()
igmpproxy_config_header = (root / "trunk/user/rc/src/igmpproxy_config_file.h").read_text()
igmpproxy_config_test = (root / "trunk/user/rc/src/tests/igmpproxy_config_file.c").read_text()
net_lan_notification = (root / "trunk/user/rc/src/net_lan.c").read_text()
pppoe_policy = (root / "trunk/user/rc/src/pppoe_relay_policy.h").read_text()

file_write_status_test = (root / "trunk/user/rc/src/tests/file_write_status.c").read_text()
file_write_status_header = (root / "trunk/user/shared/src/file_write_status.h").read_text()
process_workflow = (root / ".github/workflows/process-lifecycle-regression.yml").read_text()
xy_workflow = (root / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
fput_string_body = common_ex.split("fput_string(const char *name, const char *value)", 1)[1].split(
    "\nint\nfput_int", 1
)[0]
assert "#include <file_write_status.h>" in common_ex
assert "return fput_string_stream(fp, value);" in fput_string_body
assert "fputs(value, fp)" not in fput_string_body
assert "fclose(fp)" not in fput_string_body
assert "fclose(stream) != 0" in file_write_status_header
assert "fputs(value, stream) == EOF" in file_write_status_header
assert "test_dev_full_reports_buffered_close_failure" in file_write_status_test
assert '"trunk/user/shared/src/file_write_status.h"' in process_workflow
assert '"trunk/user/rc/src/tests/file_write_status.c"' in process_workflow
assert "Compile and run RC file write/close status regression" in process_workflow
print("RC fput_string buffered-write and close-status integration: PASS")

storage_launch_contracts = (
    (
        "run_dms_with_enable_state(int force_rescan, int service_enabled)",
        '_eval(minidlna_argv, NULL, 0, NULL)',
        "Media Server",
        "is_dms_run()",
    ),
    (
        "run_itunes_with_enable_state(int service_enabled)",
        'eval("/usr/bin/mt-daapd", "-c", conf_new)',
        "iTunes Server",
        "is_itunes_run()",
    ),
    (
        "run_torrent_with_enable_state(int *started, int service_enabled)",
        'eval("/usr/bin/transmission.sh", "start")',
        "Transmission",
        "is_torrent_run()",
    ),
    (
        "run_aria_with_enable_state(int *started, int service_enabled)",
        'eval("/usr/bin/aria.sh", "start")',
        "Aria",
        "is_aria_run()",
    ),
)
for signature, launcher, service_name, presence_call in storage_launch_contracts:
    start_body = c_function_body(storage_services, signature)
    normalized_start = " ".join(start_body.split())
    enabled_gate = normalized_start.index("if (!service_enabled)")
    process_scan = normalized_start.index("process_state = " + presence_call + ";", enabled_gate)
    running_gate = normalized_start.index("if (process_state == PROCESS_PRESENCE_RUNNING)", process_scan)
    unknown_gate = normalized_start.index("if (process_state != PROCESS_PRESENCE_ABSENT)", running_gate)
    support_check = normalized_start.index("storage_daemon_binary_support_status(", enabled_gate)
    launcher_at = normalized_start.index(launcher, support_check)
    if presence_call in ("is_aria_run()", "is_torrent_run()"):
        # Aria2 and Transmission are optional packages whose identity probes
        # are meaningful only after their daemon executable is confirmed to
        # exist. Generic media services can scan /proc before launch preflight.
        assert enabled_gate < support_check < process_scan < running_gate < unknown_gate < launcher_at
        if service_name == "Transmission":
            authorization_gate = normalized_start.index(
                'services_protected_listener_start_status("Transmission")', support_check
            )
            assert support_check < authorization_gate < process_scan
    else:
        assert enabled_gate < process_scan < running_gate < unknown_gate < support_check < launcher_at
    assert "storage_service_enabled_status(" not in start_body
    assert "nvram_match(" not in start_body
    assert "int launch_status;" in start_body
    start_result_call = "storage_log_daemon_start_result( apps_name, launch_status,"
    assert start_result_call in normalized_start
    assert launcher_at < normalized_start.index(start_result_call)
    post_launch = start_body.split(launcher, 1)[1]
    assert "process_state = " + presence_call + ";" in post_launch
    assert service_name in start_body

for public_signature, key, delegation in (
    ("run_dms(int force_rescan)", '"apps_dms"', "run_dms_with_enable_state(force_rescan, service_enabled)"),
    ("run_itunes_with_start_state(void)", '"apps_itunes"', "run_itunes_with_enable_state(service_enabled)"),
    ("run_torrent_with_start_state(int *started)", '"trmd_enable"', "run_torrent_with_enable_state(started, service_enabled)"),
    ("run_aria_with_start_state(int *started)", '"aria_enable"', "run_aria_with_enable_state(started, service_enabled)"),
):
    wrapper = c_function_body(storage_services, public_signature)
    wrapper_compact = "".join(wrapper.split())
    assert "storage_service_enabled_status(" + key in wrapper_compact
    assert "if(enable_status!=0)" in wrapper_compact
    assert "return enable_status;" in wrapper
    assert delegation.replace(" ", "") in wrapper_compact

aria_public_wrapper = c_function_body(storage_services, "run_aria(void)")
aria_public_compact = "".join(aria_public_wrapper.split())
assert "storage_operation_lock_acquire(file_lock)" in aria_public_compact
assert aria_public_compact.index("storage_operation_lock_acquire(file_lock)") < aria_public_compact.index(
    "run_aria_with_start_state(NULL)") < aria_public_compact.index("file_unlock(storage_lock)")
assert "rc_service_lifecycle_restore_errno(status_errno);" in aria_public_wrapper

firefly_public_wrapper = c_function_body(storage_services, "run_itunes(void)")
firefly_public_compact = "".join(firefly_public_wrapper.split())
assert "storage_operation_lock_acquire(file_lock)" in firefly_public_compact
assert firefly_public_compact.index("storage_operation_lock_acquire(file_lock)") < firefly_public_compact.index(
    "run_itunes_with_start_state()") < firefly_public_compact.index("file_unlock(storage_lock)")
assert "rc_service_lifecycle_restore_errno(status_errno);" in firefly_public_wrapper

transmission_public_wrapper = c_function_body(storage_services, "run_torrent(void)")
transmission_public_compact = "".join(transmission_public_wrapper.split())
assert "storage_operation_lock_acquire(file_lock)" in transmission_public_compact
assert transmission_public_compact.index("storage_operation_lock_acquire(file_lock)") < transmission_public_compact.index(
    "run_torrent_with_start_state(NULL)") < transmission_public_compact.index("file_unlock(storage_lock)")
assert "rc_service_lifecycle_restore_errno(status_errno);" in transmission_public_wrapper

transmission_stop_wrapper = c_function_body(storage_services, "stop_torrent(void)")
transmission_stop_compact = "".join(transmission_stop_wrapper.split())
assert transmission_stop_compact.index("storage_operation_lock_acquire(file_lock)") < transmission_stop_compact.index(
    "stop_torrent_locked()") < transmission_stop_compact.index("file_unlock(storage_lock)")

start_result = storage_services.split("storage_log_daemon_start_result(", 1)[1].split(
    chr(10) + "#if defined (APP_FTPD)", 1
)[0]
assert "if (launch_status != 0)" in start_result
assert "#if defined (APP_MINIDLNA) || defined (APP_FIREFLY) || defined (APP_TRMD) || defined (APP_ARIA)" in storage_services
assert "PROCESS_PRESENCE_RUNNING" in start_result
assert "PROCESS_PRESENCE_ABSENT" in start_result
assert "cannot verify daemon startup (scan error=%d)" in start_result
assert "process_error > 0 ? process_error : EIO" in start_result
assert '"trunk/user/rc/src/services_stor.c"' in process_workflow
assert '"trunk/user/rc/src/services_stor.c"' in xy_workflow
assert '#include "firefly_config_file.h"' in storage_services
firefly_update = storage_services.split("static int\nupdate_firefly_conf(", 1)[1].split("\nstatic int\nrun_itunes_with_enable_state(", 1)[0]
assert "return firefly_config_publish_with_legacy(" in firefly_update
assert "firefly_config_select_source_path(" in firefly_config_header
source_selector = c_function_body(
    firefly_config_header, "firefly_config_select_source_path("
)
assert "stat(path, &target_info)" in source_selector
assert "else if (errno == ENOENT)" in source_selector
assert "selected_path = legacy_path" in source_selector
assert "selected_path = path" in source_selector
assert "ENAMETOOLONG" in source_selector
assert "ENAMETOOLONG" in firefly_update
itunes_config = c_function_body(storage_services, "run_itunes_with_enable_state(int service_enabled)")
itunes_config_compact = "".join(itunes_config.split())
preflight_checks = (
    'firefly_config_directory_status("/etc",geteuid())',
    'firefly_config_directory_status("/etc/storage",geteuid())',
    'firefly_config_directory_prepare("/etc/storage",conf_path,geteuid())',
)
preflight_positions = [itunes_config_compact.index(item) for item in preflight_checks]
assert preflight_positions == sorted(preflight_positions)
assert "mkdir(conf_path" not in itunes_config
# Whitespace is removed from itunes_config_compact, including after the return keyword.
assert "errno=config_status;returnconfig_status;" in itunes_config_compact
assert itunes_config_compact.index("if(config_status!=0)") < itunes_config_compact.index("config_status=update_firefly_conf(")
assert itunes_config_compact.index("config_status=update_firefly_conf(") < itunes_config_compact.index('launch_status=eval("/usr/bin/mt-daapd","-c",conf_new);')
assert "rename(conf_old, conf_new)" not in itunes_config
assert "config_status = update_firefly_conf(" in itunes_config
assert "conf_file, conf_old);" in itunes_config
assert "firefly_config_publish_with_legacy(" in firefly_config_header
assert "custom_setting = from-legacy" in firefly_config_test
assert "custom_setting = legacy-survives" in firefly_config_test
assert "access(legacy_path, F_OK) != 0" in firefly_config_test
legacy_cleanup = c_function_body(
    firefly_config_header, "firefly_config_remove_legacy_source("
)
legacy_import = c_function_body(
    firefly_config_header, "firefly_config_publish_with_legacy("
)
assert "config_file_open_parent_dir(" in legacy_cleanup
assert "config_file_unlink_staged_at(directory_fd, legacy_name)" in legacy_cleanup
assert "config_file_sync_fd(directory_fd)" in legacy_cleanup
assert legacy_import.index("firefly_config_publish(") < legacy_import.index("firefly_config_remove_legacy_source(")

assert "configuration publication failed (status=%d)" in itunes_config
assert itunes_config.index("if (config_status != 0)") < itunes_config.index('launch_status = eval("/usr/bin/mt-daapd", "-c", conf_new);')
assert "config_file_open_parent_dir(" in firefly_config_header
assert "config_file_create_staged_at(" in firefly_config_header
assert "O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC" in config_file_sync_header
assert "fflush(output)" in firefly_config_header
assert "config_file_sync_fd(fileno(output))" in firefly_config_header
assert "config_file_sync_fd(directory_fd)" in firefly_config_header
assert "fsync(fileno(output))" not in firefly_config_header
assert "renameat(directory_fd, stage_name," in firefly_config_header
assert "config_file_unlink_staged_at(directory_fd, stage_name)" in firefly_config_header
assert "mkstemp(" not in firefly_config_header
assert "rename(temporary_path, path)" not in firefly_config_header
assert "config_file_unlink_staged(" not in firefly_config_header
assert "unlink(temporary_path);" not in firefly_config_header
assert "ferror(source)" in firefly_config_header
assert "last-good-configuration" in firefly_config_test
assert "custom_setting = preserve-me" in firefly_config_test
assert "firefly_config_publish(path, directory" in firefly_config_test
assert "S_ISDIR(st.st_mode)" in firefly_config_test
assert "0600" in firefly_config_test
assert "trunk/user/rc/src/firefly_config_file.h" in process_workflow
assert "trunk/user/rc/src/tests/firefly_config_file.c" in process_workflow
assert "trunk/user/rc/src/firefly_config_file.h" in xy_workflow
print("Firefly configuration publication failure and last-good preservation contracts: PASS")

assert '#include "minidlna_config_file.h"' in storage_services
assert "int update_minidlna_conf(const char *link_path, const char *conf_path);" in rc_header
assert "void update_minidlna_conf(const char *link_path, const char *conf_path);" not in rc_header
assert "int update_minidlna_conf(const char *link_path, const char *conf_path)" in storage_services
minidlna_update = storage_services.split("int update_minidlna_conf(", 1)[1].split("\nstatic int\nrun_dms_with_enable_state(int force_rescan, int service_enabled)", 1)[0]
assert "minidlna_config_publish(conf_path, &values)" in minidlna_update
assert "configuration publication failed (status=%d)" in minidlna_update
dms_start = c_function_body(storage_services, "run_dms_with_enable_state(int force_rescan, int service_enabled)")
assert "config_status = update_minidlna_conf(link_path, conf_path);" in dms_start
assert "if (config_status != 0)" in dms_start
minidlna_launcher = "launch_status = _eval(minidlna_argv, NULL, 0, NULL);"
assert "int launch_status;" in dms_start
assert minidlna_launcher in dms_start
minidlna_post_launch = dms_start.split(minidlna_launcher, 1)[1]
assert "process_state = is_dms_run();" in minidlna_post_launch
normalized_minidlna_post_launch = " ".join(minidlna_post_launch.split())
minidlna_logger = "storage_log_daemon_start_result( apps_name, launch_status,"
assert minidlna_logger in normalized_minidlna_post_launch
assert "(enum process_presence)process_state, process_error);" in normalized_minidlna_post_launch
dms_presence = c_function_body(storage_services, "int is_dms_run(void)")
assert 'storage_daemon_presence("minidlnad", NULL)' in dms_presence
assert 'storage_daemon_presence("minidlna", NULL)' not in dms_presence
assert 'storage_wait_for_daemon("minidlnad")' in normalized_minidlna_post_launch
assert 'apps_name, "minidlnad", start_status, start_errno,' in dms_start
assert '"minidlnad"' in dms_start
assert "process_error == ETIMEDOUT" in normalized_minidlna_post_launch
assert normalized_minidlna_post_launch.index("process_state = is_dms_run();") < normalized_minidlna_post_launch.index(minidlna_logger)
assert dms_start.index("if (config_status != 0)") < dms_start.index("_eval(minidlna_argv, NULL, 0, NULL);")
assert '#include "config_file_sync.h"' in firefly_config_header
assert '#include "config_file_sync.h"' in minidlna_config_header
assert "config_file_open_parent_dir(" in minidlna_config_header
assert "config_file_create_staged_at(" in minidlna_config_header
assert "O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC" in config_file_sync_header
assert "fflush(output)" in minidlna_config_header
assert "config_file_sync_fd(fileno(output))" in minidlna_config_header
assert "config_file_sync_fd(directory_fd)" in minidlna_config_header
assert "renameat(directory_fd, stage_name," in minidlna_config_header
assert "config_file_unlink_staged_at(directory_fd, stage_name)" in minidlna_config_header
assert "mkstemp(" not in minidlna_config_header
assert "config_file_sync_parent(path)" not in minidlna_config_header
assert "rename(temporary_path, path)" not in minidlna_config_header
assert "config_file_unlink_staged(" not in minidlna_config_header
assert "minidlna_config_publish(directory_target, &values)" in minidlna_config_test
assert "old-incomplete-config" in minidlna_config_test
assert "0600" in minidlna_config_test
assert "trunk/user/rc/src/minidlna_config_file.h" in process_workflow
assert "trunk/user/rc/src/tests/minidlna_config_file.c" in process_workflow
assert "trunk/user/rc/src/minidlna_config_file.h" in xy_workflow
firefly_start = c_function_body(storage_services, "run_itunes_with_enable_state(int service_enabled)")
normalized_firefly_start = " ".join(firefly_start.split())
assert 'storage_wait_for_daemon("mt-daapd")' in normalized_firefly_start
assert "process_error == ETIMEDOUT" in normalized_firefly_start
assert "storage_log_daemon_start_result( apps_name, launch_status," in normalized_firefly_start
assert "(enum process_presence)process_state, process_error);" in normalized_firefly_start
print("MiniDLNA configuration publication and fail-closed startup contracts: PASS")

mount_link = c_function_body(storage_services, "static int\ncreate_mp_link_impl(")
assert "storage_nfs_export_parse_mount_line(" in mount_link
assert "storage_nfs_export_decode_mountpoint(" in mount_link
assert '"%s/%s",\n\t\t\t\t\t    decoded_mpname, search_dir' in mount_link
decode_body= c_function_body(
    nfs_export_policy, "storage_nfs_export_decode_mountpoint("
)
assert "value != 040U && value != 011U" in decode_body
assert "value != 012U && value != 0134U" in decode_body
assert "ENAMETOOLONG" in decode_body
assert "test_proc_mountpoint_escapes_are_decoded_for_filesystem_paths" in nfs_export_test
assert "read_error = ferror(procpt) ? 1 : 0;" in mount_link
assert "close_status = fclose(procpt);" in mount_link
assert "close_error = close_status != 0;" in mount_link
assert "storage_nfs_export_inventory_complete(read_error, close_error" in mount_link
assert "if (link_created)" in mount_link
mount_link_rollback_compact = "".join(mount_link.split())
assert "config_file_unlink_staged_at(link_directory_fd,link_name)" in mount_link_rollback_compact
assert "config_file_unlink_staged(link_path)" in mount_link_rollback_compact
assert "unlinkat(link_directory_fd,link_name,0)" not in mount_link_rollback_compact
assert "unlink(link_path)" not in mount_link_rollback_compact
assert "incomplete /proc/mounts inventory; refusing storage link" in mount_link
assert "errno = EINVAL;" in mount_link
assert "errno = storage_nfs_export_errno_or_eio(first_error ? first_error : ENOENT);" in mount_link
assert "return link_created;" not in mount_link
assert "return 1;" in mount_link and "return 0;" in mount_link
mount_status = c_function_body(storage_services, "create_mp_link_status(")
assert "create_mp_link(search_dir, link_path, force_first_valid)" in mount_status
assert "status = storage_nfs_export_errno_or_eio(errno);" in mount_status
assert "errno = status;" in mount_status
assert "return status;" in mount_status
assert storage_services.index("static int create_mp_link_status(") < storage_services.index("run_dms(int force_rescan)")
for signature in (
    "run_dms_with_enable_state(int force_rescan, int service_enabled)",
    "run_itunes_with_enable_state(int service_enabled)",
    "run_torrent_with_enable_state(int *started, int service_enabled)",
    "run_aria_with_enable_state(int *started, int service_enabled)",
):
    caller = c_function_body(storage_services, signature)
    expected_publisher = (
        "storage_media_link_publish_with_target_fd("
        if signature.startswith("run_dms_") else "storage_media_link_publish("
    )
    assert expected_publisher in caller
    assert "return link_status;" in caller
    assert "create_mp_link(" not in caller

for signature in (
    "run_dms_with_enable_state(int force_rescan, int service_enabled)",
    "run_itunes_with_enable_state(int service_enabled)",
):
    caller = c_function_body(storage_services, signature)
    caller_compact = "".join(caller.split())
    if signature.startswith("run_dms_"):
        first_publish = "storage_media_link_publish_with_target_fd(dest_dir,link_path,0,&database_directory_fd)"
        fallback_publish = "storage_media_link_publish_with_target_fd(dest_dir,link_path,1,&database_directory_fd)"
    else:
        first_publish = "storage_media_link_publish(dest_dir,link_path,0)"
        fallback_publish = "storage_media_link_publish(dest_dir,link_path,1)"
    assert caller_compact.index(first_publish) < caller_compact.index(fallback_publish)
    assert "unlink(link_path)" not in caller_compact
    assert "create_mp_link_status(dest_dir,link_path,0)" not in caller_compact

for signature in (
    "run_torrent_with_enable_state(int *started, int service_enabled)",
    "run_aria_with_enable_state(int *started, int service_enabled)",
):
    caller = c_function_body(storage_services, signature)
    assert "storage_media_link_publish(dest_dir, link_path, 0)" in caller
    assert "storage_media_link_publish(dest_dir, link_path, 1)" not in caller
    assert "unlink(link_path)" not in caller
media_publish = c_function_body(storage_services, "storage_media_link_publish_internal(")
media_publish_compact = "".join(media_publish.split())
assert "storage_media_link_pair_status(dest_dir,link_path)" in media_publish_compact
assert "force_first_valid!=0&&force_first_valid!=1" in media_publish_compact
assert "config_file_open_parent_dir(link_path,target_name,sizeof(target_name))" in media_publish_compact
assert "fstat(directory_fd,&parent_info)" in media_publish_compact
assert "storage_media_link_parent_status(" in media_publish
assert "create_mp_link_at_with_target_fd(dest_dir,directory_fd,staged_name,force_first_valid," in media_publish_compact
assert "storage_media_link_publish_staged_at(directory_fd,staged_name,target_name,&staged_info)" in media_publish_compact
assert "config_file_sync_fd(directory_fd)" in media_publish_compact
assert media_publish_compact.index("storage_media_link_publish_staged_at(") < media_publish_compact.index("config_file_sync_fd(directory_fd)")
assert "storage_media_link_remove_staged_at(directory_fd,staged_name,&staged_info)" in media_publish_compact
assert "rename(staged_path,link_path)" not in media_publish_compact
media_create = c_function_body(storage_services, "create_mp_link_impl(")
media_create_compact = "".join(media_create.split())
assert "symlinkat(target_path,link_directory_fd,link_name)" in media_create_compact
assert "config_file_unlink_staged_at(link_directory_fd,link_name)" in media_create_compact
assert "config_file_unlink_staged(link_path)" in media_create_compact
assert "unlinkat(link_directory_fd,link_name,0)" not in media_create_compact
assert "unlink(link_path)" not in media_create_compact
print("Storage mount-link deterministic errno and media caller propagation contract: PASS")

pppoe_test = (root / "trunk/user/rc/src/tests/pppoe_relay_policy.c").read_text()

assert "process_inventory.o" in shared_makefile
assert '#include "process_inventory.h"' in shared_header
assert "process_inventory_scan(appname, &snapshot)" in pids_source
legacy_procps_scan = c_function_body(pids_source, "procps_status_t* procps_scan(")
assert "process_readdir_next(readdir, sp->dir, &entry)" in legacy_procps_scan
assert "scan_errno = readdir_status < 0 ? (errno ? errno : EIO) : 0" in legacy_procps_scan
legacy_find_pid = c_function_body(pids_source, "pid_t* find_pid_by_name(")
find_inventory_call = legacy_find_pid.index(
    "presence = process_inventory_scan(procName, &snapshot);"
)
find_scan_error = legacy_find_pid.index("scan_error = snapshot.error;", find_inventory_call)
find_fail_closed = legacy_find_pid.index(
    "if (presence != PROCESS_PRESENCE_RUNNING &&", find_scan_error
)
find_snapshot_alloc = legacy_find_pid.index(
    "pidList = xzalloc((snapshot.count + 1) * sizeof(*pidList));",
    find_fail_closed,
)
find_copy = legacy_find_pid.index("pidList[i] = snapshot.items[i].pid;", find_snapshot_alloc)
find_snapshot_release = legacy_find_pid.index(
    "process_snapshot_release(&snapshot);", find_copy
)
find_return = legacy_find_pid.index("return pidList;", find_snapshot_release)
assert (find_inventory_call < find_scan_error < find_fail_closed <
        find_snapshot_alloc < find_copy < find_snapshot_release < find_return)
assert "errno = scan_error > 0 ? scan_error : EIO;" in legacy_find_pid
assert "presence == PROCESS_PRESENCE_ABSENT && snapshot.count != 0" in legacy_find_pid
assert "presence == PROCESS_PRESENCE_RUNNING && snapshot.count == 0" in legacy_find_pid
assert "errno = EOVERFLOW;" in legacy_find_pid
assert "errno = ENOMEM;" in legacy_find_pid
assert "process_readdir_next" in process_readdir_policy
assert "process_io_retry_interrupted(&interruptions)" in process_readdir_policy
assert "persistent readdir EINTR was not bounded" in process_readdir_test
assert "hard readdir error was treated as end-of-directory" in process_readdir_test
legacy_read_to_buf = c_function_body(pids_source, "read_to_buf(")
assert "process_io_open_with_retry(filename, O_RDONLY" in legacy_read_to_buf
assert "process_io_system_open, NULL" in legacy_read_to_buf
assert "fd = open(filename, O_RDONLY)" not in legacy_read_to_buf
assert 'strchr("RSDZTtXxKWPI", cursor[0])' in process_inventory
assert "state == 'Z' || state == 'X' || state == 'x'" in process_inventory
assert "test_proc_state_codes_are_validated" in process_inventory_test
identity_validate_body = c_function_body(
    process_inventory, "process_identity_validate_with_ops("
)
identity_validate_compact = " ".join(identity_validate_body.split())
assert "errno = EINVAL;" in identity_validate_body
assert "if (state == PROCESS_PRESENCE_UNKNOWN) { errno = error > 0 ? error : EIO; return state; }" in identity_validate_compact
assert "errno = 0; return state;" in identity_validate_compact
assert "test_identity_validation_preserves_procfs_errno" in process_inventory_test
inventory_scan_body = c_function_body(process_inventory, "process_inventory_scan_with_ops(")
assert "process_io_retry_interrupted(&open_interruptions)" in inventory_scan_body
assert "process_io_retry_interrupted(&readdir_interruptions)" in inventory_scan_body
for test_case in (
    "test_proc_directory_open_retries_eintr",
    "test_proc_directory_read_retries_eintr",
    "test_proc_directory_eintr_retry_budget_is_bounded",
):
    assert test_case in process_inventory_test

assert "PROCESS_PRESENCE_UNKNOWN" in pids_source
assert "return EXIT_FAILURE;" in pids_source
assert "return EXIT_SUCCESS;" in pids_source
assert "return count;" not in pids_source

assert "pids_presence(const char *appname)" in pids_source
assert "process_inventory_scan(appname, &snapshot)" in pids_source
assert "pids_presence_legacy_boolean(pids_presence(appname))" in pids_source
assert "presence != PROCESS_PRESENCE_ABSENT" in pids_presence_policy
for marker in (
    "test_running_remains_true",
    "test_confirmed_absence_remains_false",
    "test_unknown_is_never_downgraded_to_absent",
    "test_unrecognized_state_fails_closed",
):
    assert marker in pids_presence_test, marker
assert '#include <process_inventory.h>' in policy
assert "process_inventory_scan(service_name, snapshot)" in common_ex
assert "process_identity_validate(service_name, identity)" in common_ex
assert "kill(identity->pid, signal_number)" in common_ex
pidfile_scan_body = c_function_body(policy, "service_lifecycle_scan_target(")
pidfile_scan_compact = " ".join(pidfile_scan_body.split())
assert "snapshot->error = errno > 0 ? errno : EIO; errno = snapshot->error;" in pidfile_scan_compact
assert "snapshot->error = EINVAL; errno = EINVAL;" in pidfile_scan_compact
assert "snapshot->error = ENOMEM; errno = ENOMEM;" in pidfile_scan_compact
assert "test_pidfile_scan_errno_is_consistent" in lifecycle_test
assert 'doSystem("killall %s %s", signal_option, service_name)' not in common_ex
assert "service_lifecycle_preflight" in policy
pppoe_confirm = c_function_body(
    net_source,
    "pppoe_relay_confirm_started(int launch_status, int launch_errno)"
)
pppoe_rollback = c_function_body(
    net_source,
    "pppoe_relay_rollback_failed_start(int failure_status, int failure_errno)"
)
pppoe_rollback_stop = c_function_body(
    net_source, "pppoe_relay_rollback_stop(void *context)"
)
assert "PPPOE_RELAY_START_WAIT_ATTEMPTS 4" in net_source
assert "pppoe_relay_process_presence(&scan_error)" in pppoe_confirm
assert "PROCESS_PRESENCE_RUNNING" in pppoe_confirm
assert "PROCESS_PRESENCE_UNKNOWN" in pppoe_confirm
assert "service_wait_seconds(1)" in pppoe_confirm
assert "failure_status = errno > 0 ? errno : EIO;" in pppoe_confirm
assert "goto rollback;" in pppoe_confirm
assert "return pppoe_relay_rollback_failed_start(failure_status, failure_errno);" in pppoe_confirm
assert "sleep(1);" not in pppoe_confirm
assert "pppoe_relay_start_status(launch_status, presence)" in pppoe_confirm
assert "detached_daemon_start_rollback_with_grace_ops_and_errno(" in pppoe_rollback
pppoe_rollback_compact = "".join(pppoe_rollback.split())
assert "&rollback_status,&stop_errno,&final_presence,&scan_error" in pppoe_rollback_compact
assert "stop_errno=%d" in pppoe_rollback
assert "pppoe_relay_rollback_wait" in pppoe_rollback
assert "PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS" in pppoe_rollback
assert "3U" in pppoe_rollback
assert "service_wait_seconds(seconds)" in net_source
assert "kill_services(service_names, 3, 1)" in pppoe_rollback_stop
udpxy_start = c_function_body(net_source, "start_udpxy_locked(char *wan_ifname)")
udpxy_snapshot_policy = (
    root / "trunk/user/rc/src/iptv_proxy_udpxy_nvram_snapshot_policy.h"
).read_text()
udpxy_snapshot_test = (
    root / "trunk/user/rc/src/tests/iptv_proxy_udpxy_nvram_snapshot_policy.c"
).read_text()
udpxy_snapshot_reader = c_function_body(
    net_source, "net_iptv_proxy_udpxy_nvram_snapshot_read("
)
udpxy_start_compact = "".join(udpxy_start.split())
assert "iptv_proxy_udpxy_nvram_snapshot_read(" in udpxy_snapshot_reader
assert "net_nvram_transaction_begin" in udpxy_snapshot_reader
assert "net_nvram_transaction_get" in udpxy_snapshot_reader
assert "net_nvram_transaction_end" in udpxy_snapshot_reader
initial_snapshot = udpxy_start_compact.index(
    "net_iptv_proxy_udpxy_nvram_snapshot_read(&launch_snapshot,0)"
)
disabled_gate = udpxy_start.index("if (!port_enabled)")
listener_gate = udpxy_start.index('services_protected_listener_start_status("UDPXY")')
interface_snapshot = udpxy_start.index("wan_ifname_copy(validated_wan_ifname,")
interface_fail_closed = udpxy_start.index("if (interface_status != 0)")
process_preflight = udpxy_start.index(
    "iptv_proxy_process_presence((void *)process_name, &scan_error)"
)
full_snapshot = udpxy_start_compact.index(
    "net_iptv_proxy_udpxy_nvram_snapshot_read(&launch_snapshot,1)"
)
clients_normalize = udpxy_start_compact.index(
    'snprintf(udpxy_clients,sizeof(udpxy_clients),"%u"'
)
refresh_normalize = udpxy_start_compact.index(
    'snprintf(udpxy_renew_period,sizeof(udpxy_renew_period),"%u"'
)
assert (
    initial_snapshot < disabled_gate < listener_gate
    < interface_snapshot < interface_fail_closed < process_preflight
    < full_snapshot < clients_normalize < refresh_normalize
)
for marker in ('"udpxy_enable_x"', '"udpxy_clients"', '"udpxy_renew_period"'):
    assert marker in udpxy_snapshot_policy, marker
for marker in (
    "test_full_snapshot_remains_one_generation",
    "test_disabled_snapshot_skips_optional_options",
    "test_msd_lite_snapshot_skips_udp_options",
    "UDPXY transactional launch NVRAM snapshot regression: PASS",
):
    assert marker in udpxy_snapshot_test, marker
assert '"udpxy_clients"' not in udpxy_start
assert '"udpxy_renew_period"' not in udpxy_start
assert "rc_wan_nvram_copy_value(net_nvram_get_checked, NULL," not in udpxy_start
assert "char validated_wan_ifname[16];" in udpxy_start
assert "int port = 0, port_status, port_enabled, interface_status, listener_status;" in udpxy_start
assert "return interface_status;" in udpxy_start
assert "msd_lite_config_publish(" in udpxy_start
assert "src_conf, msd_lite_conf, validated_wan_ifname, port" in udpxy_start
assert '"-m", validated_wan_ifname' in udpxy_start
udpxy_launch = udpxy_start.index('launch_status = eval("/usr/sbin/udpxy"')
assert interface_fail_closed < udpxy_launch
assert '#include "iptv_proxy_enable_port_policy.h"' in net_source
assert 'process_name = "msd_lite";' in udpxy_start
assert 'process_name = "udpxy";' in udpxy_start
assert "process_state == PROCESS_PRESENCE_UNKNOWN" in udpxy_start
assert "process_state != PROCESS_PRESENCE_ABSENT" in udpxy_start
assert 'launch_status = eval("/usr/bin/msd_lite"' in udpxy_start
assert 'launch_status = eval("/usr/sbin/udpxy"' in udpxy_start
# Both firmware variants publish the persisted endpoint selector through
# the checked helper after configuration and a final runtime authorization check.
marker_publish = c_function_body(
    net_source, "iptv_proxy_msd_lite_marker_publish(int is_msd_lite)"
)
marker_publish_compact = "".join(marker_publish.split())
udpxy_start_compact = "".join(udpxy_start.split())
assert ('nvram_set("msd_lite_enable",'
        'iptv_proxy_msd_lite_marker_value(is_msd_lite))') in marker_publish_compact
assert "rc_wan_nvram_write_status(marker_api_result,marker_errno)" in marker_publish_compact
assert "if(marker_status!=0)errno=marker_status;" in marker_publish_compact
assert "returnmarker_status;" in marker_publish_compact
assert "iptv_proxy_msd_lite_marker_publish(1)" in udpxy_start_compact
assert "iptv_proxy_msd_lite_marker_publish(0)" in udpxy_start_compact
assert ("#ifdefined(APP_MSD_LITE)"
        "marker_status=iptv_proxy_msd_lite_marker_publish(1);"
        "#else"
        "marker_status=iptv_proxy_msd_lite_marker_publish(0);"
        "#endif") in udpxy_start_compact
assert "if (marker_status != 0)" in udpxy_start
assert "cannot publish IPTV proxy daemon type marker; refusing startup" in udpxy_start
config_publish_call = udpxy_start.index("msd_lite_config_publish(")
final_listener_gate = udpxy_start.rindex(
    'services_protected_listener_start_status("UDPXY")'
)
marker_publish_call = udpxy_start.index("iptv_proxy_msd_lite_marker_publish(1)")
assert config_publish_call < final_listener_gate < marker_publish_call
assert marker_publish_call < udpxy_start.index('eval("/usr/bin/msd_lite"')
assert marker_publish_call < udpxy_start.index('eval("/usr/sbin/udpxy"')
assert final_listener_gate < udpxy_start.index("launch_status = eval(")
udpxy_eval_call = udpxy_start.index("launch_status = eval(")
udpxy_eval_normalize = udpxy_start.index(
    "launch_status = rc_service_eval_failure_errno(launch_status, errno);"
)
udpxy_confirm_call = udpxy_start.index(
    "launch_status = iptv_proxy_confirm_started(process_name, launch_status);"
)
assert udpxy_eval_call < udpxy_eval_normalize < udpxy_confirm_call
assert "launch_status = iptv_proxy_confirm_started(process_name, launch_status);" in udpxy_start
assert '"%s launch/readiness failed (status=%d errno=%d)"' in udpxy_start
assert udpxy_start.count("if (launch_status != 0)") == 1
preflight = udpxy_start.index("iptv_proxy_process_presence((void *)process_name, &scan_error)")
assert preflight < config_publish_call < final_listener_gate
assert preflight < udpxy_start.index('eval("/usr/bin/msd_lite"')
assert preflight < udpxy_start.index('eval("/usr/sbin/udpxy"')
assert "return launch_status;" in udpxy_start
assert "int start_udpxy(char *wan_ifname);" in rc_header
udpxy_start = c_function_body(net_source, "start_udpxy_locked(char *wan_ifname)")
assert "errno = 0;" in udpxy_start
assert udpxy_start.index("errno = 0;") < udpxy_start.index("eval(")

rollback_helper = c_function_body(net_source, "iptv_proxy_rollback_failed_start(")
rollback_stop = c_function_body(net_source, "iptv_proxy_process_stop(")
assert "detached_daemon_start_rollback_with_grace_ops_and_errno(" in rollback_helper
assert "&stop_status, &stop_errno, &final_state, &scan_error" in rollback_helper
assert "stop_errno=%d" in rollback_helper
assert "iptv_proxy_process_presence" in rollback_helper
assert "iptv_proxy_process_wait" in rollback_helper
assert "PROCESS_PRESENCE_ABSENT" in rollback_helper
assert "kill_services(service_names, 3, 1)" in rollback_stop
assert "service_names[0] = (char *)context;" in rollback_stop
for signature, confirm_name, process_name in (
    ("start_udpxy_locked(char *wan_ifname)", "iptv_proxy_confirm_started(", "process_name"),
    ("start_xupnpd_locked(char *wan_ifname)", "xupnpd_confirm_started(", '"xupnpd"'),
):
    body = c_function_body(net_source, signature)
    assert confirm_name in body
    assert "iptv_proxy_rollback_failed_start(" in body
    assert process_name in body

# IGMPproxy's lifecycle now lives in the snapshot-aware helper; the public
# wrapper only validates arguments, takes one NVRAM snapshot, and delegates.
igmpproxy_start = c_function_body(
    net_source, "start_igmpproxy_with_settings_locked(char *wan_ifname,")
igmpproxy_wrapper = c_function_body(net_source, "start_igmpproxy_locked(char *wan_ifname)")
igmpproxy_start_compact = "".join(igmpproxy_start.split())
igmpproxy_wrapper_compact = "".join(igmpproxy_wrapper.split())
assert "iptv_proxy_bridge_start_status(bridge_config_status,lan_interface_readiness_status())" in igmpproxy_start_compact
assert "if(bridge_readiness_status!=0)" in igmpproxy_start_compact
igmpproxy_eval = igmpproxy_start.index('launch_status = eval("/bin/igmpproxy"')
igmpproxy_normalize = igmpproxy_start.index(
    "launch_status = rc_service_eval_failure_errno(launch_status, errno);",
    igmpproxy_eval,
)
igmpproxy_confirm = igmpproxy_start.index(
    'iptv_proxy_confirm_started("igmpproxy", launch_status)', igmpproxy_normalize
)
assert igmpproxy_eval < igmpproxy_normalize < igmpproxy_confirm
assert 'iptv_proxy_confirm_started("igmpproxy", launch_status)' in igmpproxy_start
assert "iptv_proxy_rollback_failed_start(" in igmpproxy_start
assert '"igmpproxy"' in igmpproxy_start
assert "net_iptv_proxy_nvram_settings_read(&settings)" in igmpproxy_wrapper
assert "net_iptv_proxy_nvram_settings_read(&settings)" in igmpproxy_wrapper
assert "bridge_readiness_status=iptv_proxy_bridge_preflight_status();" in igmpproxy_wrapper_compact
assert "start_igmpproxy_with_settings_locked(wan_ifname,&settings,bridge_readiness_status)" in igmpproxy_wrapper_compact
assert igmpproxy_wrapper_compact.index("net_iptv_proxy_nvram_settings_read(&settings)") < \
    igmpproxy_wrapper_compact.index("bridge_readiness_status=iptv_proxy_bridge_preflight_status();") < \
    igmpproxy_wrapper_compact.index("start_igmpproxy_with_settings_locked(wan_ifname,&settings,bridge_readiness_status)")

xupnpd_start = c_function_body(net_source, "start_xupnpd_locked(char *wan_ifname)")
xupnpd_snapshot_policy = (
    root / "trunk/user/rc/src/xupnpd_nvram_settings_policy.h"
).read_text()
xupnpd_snapshot_test = (
    root / "trunk/user/rc/src/tests/xupnpd_nvram_settings_policy.c"
).read_text()
assert "is_xupnpd_support()" not in xupnpd_start
assert "binary_status = xupnpd_binary_support_status(&binary_supported);" in xupnpd_start
assert "if (binary_status != 0)" in xupnpd_start
assert "cannot inspect xupnpd executable; refusing startup" in xupnpd_start
xupnpd_snapshot_reader = c_function_body(
    net_source, "net_xupnpd_nvram_settings_snapshot_read("
)
assert "xupnpd_nvram_settings_snapshot_read(" in xupnpd_snapshot_reader
assert "net_nvram_transaction_begin" in xupnpd_snapshot_reader
assert "net_nvram_transaction_get" in xupnpd_snapshot_reader
assert "net_nvram_transaction_end" in xupnpd_snapshot_reader
xupnpd_start_compact = "".join(xupnpd_start.split())
xupnpd_initial_snapshot = xupnpd_start_compact.index(
    "net_xupnpd_nvram_settings_snapshot_read(&nvram_settings,0)"
)
xupnpd_full_snapshot = xupnpd_start_compact.index(
    "net_xupnpd_nvram_settings_snapshot_read(&nvram_settings,1)"
)
xupnpd_disabled_gate = xupnpd_start_compact.index("if(!xport_enabled)")
xupnpd_listener_gate = xupnpd_start_compact.index(
    'services_protected_listener_start_status("XUPnPD")'
)
xupnpd_interface_gate = xupnpd_start_compact.index(
    "if(!xupnpd_config_valid_interface(wan_ifname))"
)
xupnpd_process_preflight = xupnpd_start_compact.index(
    "xupnpd_process_presence(NULL,&scan_error)"
)
xupnpd_binary_check = xupnpd_start_compact.index(
    "binary_status=xupnpd_binary_support_status(&binary_supported);"
)
xupnpd_binary_absent = xupnpd_start_compact.index(
    "if(!binary_supported)", xupnpd_binary_check
)
assert (
    xupnpd_initial_snapshot < xupnpd_disabled_gate < xupnpd_listener_gate
    < xupnpd_interface_gate < xupnpd_process_preflight
    < xupnpd_binary_check < xupnpd_binary_absent < xupnpd_full_snapshot
)
assert xupnpd_start_compact.index(
    "memcpy(lan_addr,nvram_settings.lan_addr,sizeof(lan_addr))"
) > xupnpd_full_snapshot
assert xupnpd_start_compact.index("udpxy_port=nvram_settings.udpxy_port;") > xupnpd_full_snapshot
assert xupnpd_start_compact.index("udpxy_enabled=nvram_settings.udpxy_enabled;") > xupnpd_full_snapshot
assert "xupnpd_config_valid_interface(wan_ifname)" in xupnpd_start
assert "memcpy(lan_addr, nvram_settings.lan_addr, sizeof(lan_addr))" in xupnpd_start
assert "udpxy_port = nvram_settings.udpxy_port;" in xupnpd_start
assert "udpxy_enabled = nvram_settings.udpxy_enabled;" in xupnpd_start
assert 'char tmp1[128], tmp2[128], line[256], lan_addr[16];' in xupnpd_start
assert "struct xupnpd_nvram_settings nvram_settings;" in xupnpd_start
assert "rc_wan_nvram_copy_value(net_nvram_get_checked, NULL," not in xupnpd_start
for key in ('"xupnpd_enable_x"', '"lan_ipaddr_t"', '"udpxy_enable_x"', '"xupnpd_udpxy"'):
    assert key in xupnpd_snapshot_policy, key
for marker in (
    "iptv_proxy_enabled_ports_distinct_status",
    "xupnpd_config_valid_ipv4",
    "xupnpd_config_boolean_status",
    "end_transaction(context)",
):
    assert marker in xupnpd_snapshot_policy, marker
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
    assert marker in xupnpd_snapshot_test, marker
lua_udpxy = xupnpd_start.split(
    'else if (strstr(line, "cfg.udpxy_url="))', 1
)[1].split('else if (strstr(line, "cfg.daemon")', 1)[0]
lua_udpxy_compact = " ".join(lua_udpxy.split())
assert '"udpxy_enable_x"' not in lua_udpxy
assert '"xupnpd_udpxy"' not in lua_udpxy
assert "rc_wan_nvram_copy_value" not in lua_udpxy
assert "if (udpxy_port > 1023 && udpxy_enabled)" in lua_udpxy
assert "if (udpxy_port == 0)" in lua_udpxy
assert 'nvram_safe_get("lan_ipaddr_t")' not in xupnpd_start
xupnpd_start_compact = " ".join(xupnpd_start.split())
xupnpd_eval = xupnpd_start.index('launch_status = eval("/usr/bin/xupnpd");')
xupnpd_eval_normalize = xupnpd_start.index(
    "launch_status = rc_service_eval_failure_errno(launch_status, errno);",
    xupnpd_eval,
)
xupnpd_system = xupnpd_start.index('launch_status = system("/usr/bin/xupnpd &");')
xupnpd_system_normalize = xupnpd_start.index(
    "launch_status = rc_service_system_command_status(launch_status, errno);",
    xupnpd_system,
)
xupnpd_confirm = xupnpd_start.index("launch_status = xupnpd_confirm_started(launch_status);")
assert xupnpd_eval < xupnpd_eval_normalize < xupnpd_system < xupnpd_system_normalize < xupnpd_confirm
assert "launch_status = xupnpd_confirm_started(launch_status);" in xupnpd_start
assert '"xupnpd launch/readiness failed (status=%d errno=%d)"' in xupnpd_start
assert xupnpd_start.index('launch_status = eval("/usr/bin/xupnpd");') < xupnpd_start.index("xupnpd_confirm_started(launch_status);")
assert xupnpd_start.index('launch_status = system("/usr/bin/xupnpd &");') < xupnpd_start.index("xupnpd_confirm_started(launch_status);")
assert "return launch_status;" in xupnpd_start
assert "int start_xupnpd(char *wan_ifname);" in rc_header
assert "if (fp1 == NULL)" in xupnpd_start and "if (fp2 == NULL)" in xupnpd_start
assert '#include "xupnpd_config_file.h"' in net_source
assert "xupnpd_config_valid_interface(wan_ifname)" in xupnpd_start
assert "rc_wan_nvram_copy_value(net_nvram_get_checked, NULL," not in xupnpd_start
for key in ('"xupnpd_enable_x"', '"lan_ipaddr_t"', '"udpxy_enable_x"', '"xupnpd_udpxy"'):
    assert key not in xupnpd_start
assert "xupnpd_config_valid_ipv4(lan_addr)" not in xupnpd_start
lua_udpxy = xupnpd_start.split(
    'else if (strstr(line, "cfg.udpxy_url="))', 1
)[1].split('else if (strstr(line, "cfg.daemon")', 1)[0]
assert '"udpxy_enable_x"' not in lua_udpxy
assert '"xupnpd_udpxy"' not in lua_udpxy
assert "rc_wan_nvram_copy_value" not in lua_udpxy
assert "if (udpxy_port > 1023 && udpxy_enabled)" in lua_udpxy
assert "if (udpxy_port == 0)" in lua_udpxy
assert 'nvram_safe_get("lan_ipaddr_t")' not in xupnpd_start
xupnpd_start_compact = " ".join(xupnpd_start.split())
assert "xupnpd_config_tempfile_open(common_path, common_stage, sizeof(common_stage))" in xupnpd_start_compact
assert "xupnpd_config_tempfile_open(runtime_path, runtime_stage, sizeof(runtime_stage))" in xupnpd_start_compact
assert "xupnpd_config_tempfile_open(tmp2, tmp1, sizeof(tmp1))" not in xupnpd_start
assert 'fopen(tmp1, "w")' not in xupnpd_start
xupnpd_config_header = (root / "trunk/user/rc/src/xupnpd_config_file.h").read_text()
xupnpd_config_test = (root / "trunk/user/rc/src/tests/xupnpd_config_file.c").read_text()
assert "xupnpd_config_boolean_status" in xupnpd_config_header
assert "test_boolean_selector_accepts_only_ui_values" in xupnpd_config_test
assert "#define XUPNPD_CONFIG_MKSTEMP(path) mkstemp(path)" in xupnpd_config_header
assert "fd = XUPNPD_CONFIG_MKSTEMP(temporary);" in xupnpd_config_header
assert "temporary[0] = '" + chr(92) + "0';" in xupnpd_config_header
assert "test_tempfile_failure_does_not_claim_collision_path" in xupnpd_config_test
assert "keep-mkstemp-collision-target" in xupnpd_config_test
assert "lstat(destination, &st)" in xupnpd_config_header
assert "fchmod(fd, mode)" in xupnpd_config_header
assert "xupnpd_config_source_open(common_path)" in xupnpd_start
assert "xupnpd_config_source_open(runtime_path)" in xupnpd_start
assert "xupnpd_config_source_open(tmp2)" not in xupnpd_start
assert 'fopen(tmp2, "r")' not in xupnpd_start
assert "lstat(source_path, &path_stat)" in xupnpd_config_header
assert "O_NONBLOCK" in xupnpd_config_header and "O_NOFOLLOW" in xupnpd_config_header
assert "source_stat.st_dev != path_stat.st_dev" in xupnpd_config_header
assert "test_unique_exclusive_temp_and_symlink" not in xupnpd_config_test
assert "must-not-change" in xupnpd_config_test
assert "os.execute" in xupnpd_config_test
assert "test_source_rejects_symlinks_and_special_files" in xupnpd_config_test
trusted_parent_validator = c_function_body(
    xupnpd_config_header, "xupnpd_config_directory_trusted_validate("
)
assert "lstat(directory_path, &st)" in trusted_parent_validator
assert "st.st_uid != expected_owner" in trusted_parent_validator
assert "(st.st_mode & (S_IWGRP | S_IWOTH))" in trusted_parent_validator
assert "xupnpd_config_directory_trusted_validate(real_dir, other_owner)" in xupnpd_config_test
assert "chmod(real_dir, 0775)" in xupnpd_config_test
assert "chmod(real_dir, 0757)" in xupnpd_config_test
assert "test_tempfile_rejects_group_or_world_writable_destinations" in xupnpd_config_test
assert "group-writable.lua" in xupnpd_config_test
assert "world-writable.lua" in xupnpd_config_test
trusted_etc = 'xupnpd_config_directory_trusted_validate("/etc", geteuid())'
trusted_storage = 'xupnpd_config_directory_trusted_validate( "/etc/storage", geteuid())'
trusted_app_root = "xupnpd_config_directory_trusted_validate(dir_dst, geteuid())"
trusted_app_config = "xupnpd_config_directory_trusted_validate(tmp2, geteuid())"
ensure_storage = "xupnpd_config_ensure_directory(dir_dst, 0755)"
assert trusted_etc in xupnpd_start_compact
assert trusted_storage in xupnpd_start_compact
assert trusted_app_root in xupnpd_start_compact
assert trusted_app_config in xupnpd_start_compact
assert (
    xupnpd_start_compact.index(trusted_etc)
    < xupnpd_start_compact.index(trusted_storage)
    < xupnpd_start_compact.index(ensure_storage)
    < xupnpd_start_compact.index(trusted_app_root)
)
assert 'xupnpd_config_directory_validate("/etc/storage")' not in xupnpd_start
assert "xupnpd_config_ensure_directory(dir_dst, 0755)" in xupnpd_start
assert xupnpd_start.index("xupnpd_config_ensure_directory(dir_dst, 0755)") < xupnpd_start.index("for (i=0; xdir1[i]; i++)")
assert "xupnpd_config_subdirectory_validate(" in xupnpd_start
assert 'int status = xupnpd_config_directory_trusted_validate(tmp2, geteuid())' in xupnpd_start
assert 'if (directory_status == 0 && copy_storage)' in xupnpd_start
assert "directory_status = xupnpd_config_directory_trusted_validate(tmp2, geteuid())" in xupnpd_start
assert 'xupnpd_config_directory_validate(tmp2)' not in xupnpd_start
xupnpd_tempfile_helper = c_function_body(xupnpd_config_header, "xupnpd_config_tempfile_open(")
assert "S_ISREG(st.st_mode)" in xupnpd_tempfile_helper
assert "(st.st_mode & (S_IWGRP | S_IWOTH))" in xupnpd_tempfile_helper
assert "errno = EPERM;" in xupnpd_tempfile_helper
assert "fd = XUPNPD_CONFIG_MKSTEMP(temporary);" in xupnpd_tempfile_helper
assert "temporary[0] = '" + chr(92) + "0';" in xupnpd_tempfile_helper
assert "test_tempfile_failure_does_not_claim_collision_path" in xupnpd_config_test
assert "keep-mkstemp-collision-target" in xupnpd_config_test
assert "if (common_stage[0] && dnsmasq_file_discard(common_stage) != 0)" in xupnpd_start
assert "if (runtime_stage[0] && dnsmasq_file_discard(runtime_stage) != 0)" in xupnpd_start
assert "lstat(directory_path, &st)" in xupnpd_config_header
assert "S_ISLNK(st.st_mode)" in xupnpd_config_header
assert "S_ISDIR(st.st_mode)" in xupnpd_config_header
assert "test_storage_directory_rejects_symlinks_and_non_directories" in xupnpd_config_test
assert "mkfifo(fifo_path" in xupnpd_config_test

assert "ferror(fp2)" in xupnpd_start and "fflush(fp1)" in xupnpd_start
assert "fsync(fileno(fp1))" in xupnpd_start and "fsync(fileno(fp3))" in xupnpd_start
assert "dnsmasq_file_publish_pair_with_cleanup_status(" in xupnpd_start
assert "rename(tmp1, tmp2)" not in xupnpd_start
assert "dnsmasq_file_discard(common_stage)" in xupnpd_start
assert "dnsmasq_file_discard(runtime_stage)" in xupnpd_start
assert '#include "dnsmasq_file.h"' in net_source
assert xupnpd_start.index("if (has_daemon)") < xupnpd_start.index('launch_status = eval("/usr/bin/xupnpd");')
assert xupnpd_start.index('launch_status = system("/usr/bin/xupnpd &");') < xupnpd_start.index("if (launch_status != 0)")
assert '#include "service_start_status.h"' in net_source
assert "rc_first_service_start_status(start_status, start_udpxy_locked(wan_ifname))" in igmpproxy_start
assert "rc_first_service_start_status(start_status, start_xupnpd_locked(wan_ifname))" in igmpproxy_start
assert "rc_first_service_start_status(start_status, config_status)" in igmpproxy_start
assert 'eval("/bin/igmpproxy", igmpproxy_conf)' in igmpproxy_start
assert 'iptv_proxy_process_presence((void *)"igmpproxy", &scan_error)' in igmpproxy_start
assert "PROCESS_PRESENCE_UNKNOWN" in igmpproxy_start
assert "process_state != PROCESS_PRESENCE_ABSENT" in igmpproxy_start
assert igmpproxy_start.index("iptv_proxy_process_presence(") < igmpproxy_start.index("igmpproxy_config_publish(")
assert "iptv_proxy_confirm_started(\"igmpproxy\", launch_status)" in igmpproxy_start
assert "return rc_first_service_start_status(start_status, launch_status);" in igmpproxy_start
assert "net_iptv_proxy_nvram_settings_read(&settings)" in igmpproxy_wrapper
assert "net_iptv_proxy_nvram_settings_read(&settings)" in igmpproxy_wrapper
assert "bridge_readiness_status=iptv_proxy_bridge_preflight_status();" in igmpproxy_wrapper_compact
assert "start_igmpproxy_with_settings_locked(wan_ifname,&settings,bridge_readiness_status)" in igmpproxy_wrapper_compact
assert igmpproxy_wrapper_compact.index("net_iptv_proxy_nvram_settings_read(&settings)") < \
    igmpproxy_wrapper_compact.index("bridge_readiness_status=iptv_proxy_bridge_preflight_status();") < \
    igmpproxy_wrapper_compact.index("start_igmpproxy_with_settings_locked(wan_ifname,&settings,bridge_readiness_status)")
assert '#include "igmpproxy_config_file.h"' in net_source
assert "igmpproxy_config_publish(" in igmpproxy_start
assert "&retained_config_path" in igmpproxy_start
assert "&config_cleanup_status" in igmpproxy_start
assert "recovery file retained at %s" in igmpproxy_start
assert "free(retained_config_path);" in igmpproxy_start
assert 'igmpproxy config publication failed (status=%d)' in igmpproxy_start
assert igmpproxy_start.index("igmpproxy_config_publish(") < igmpproxy_start.index('eval("/bin/igmpproxy", igmpproxy_conf)')
assert "return rc_first_service_start_status(start_status," in igmpproxy_start
assert "if (config_status != 0)" in igmpproxy_start
assert "fopen(igmpproxy_conf" not in igmpproxy_start
assert "igmpproxy_config_printf(" in igmpproxy_config_header
assert "igmpproxy_config_token(" in igmpproxy_config_header
assert "igmpproxy_config_altnet_token(" in igmpproxy_config_header
assert "192.0.2.0/24 quickleave" in igmpproxy_config_test
assert "eth0.2 #comment" in igmpproxy_config_test
assert "br0\\tphyint" in igmpproxy_config_test
assert "mkstemp(" in igmpproxy_config_header
assert "fdopen(" in igmpproxy_config_header
assert "fflush(" in igmpproxy_config_header
assert '#include "config_file_sync.h"' in igmpproxy_config_header
assert "config_file_sync_fd(fileno(output))" in igmpproxy_config_header
assert "config_file_sync_parent(path)" in igmpproxy_config_header
assert "fclose(output)" in igmpproxy_config_header
assert "rename(temporary_path, path)" in igmpproxy_config_header
assert "config_file_unlink_staged(path)" in igmpproxy_config_header
assert "if (config_file_unlink_staged(path) != 0)" in igmpproxy_config_header
assert "path[0] = '\\0';" in igmpproxy_config_header
assert "CONFIG_FILE_SYNC_UNLINK(path)" in igmpproxy_config_test
assert "config_test_unlink_calls == 3U" in igmpproxy_config_test
assert "config_test_unlink_error = EACCES;" in igmpproxy_config_test
assert "retained_stage_path != NULL" in igmpproxy_config_test
assert "access(retained_stage_path, F_OK) == 0" in igmpproxy_config_test
assert "last-good-after-write-failure" in igmpproxy_config_test
assert "target.conf.tmp." in igmpproxy_config_test
assert "quickleave" in igmpproxy_config_test
assert "igmpproxy_config_publish" in igmpproxy_config_test
assert '"trunk/user/rc/src/igmpproxy_config_file.h"' in process_workflow
assert '"trunk/user/rc/src/tests/igmpproxy_config_file.c"' in process_workflow
assert "Compile and run IGMP proxy atomic configuration publication regression" in process_workflow
assert '"trunk/user/rc/src/igmpproxy_config_file.h"' in xy_workflow
pppoe_start = net_source.split("int\nset_passthrough_pppoe(int is_on)", 1)[1].split("set_igmp_mld_version", 1)[0]
assert '#include "process_inventory.h"' in net_source
assert '#include "pppoe_relay_policy.h"' in net_source
pppoe_scan = net_source.split("static enum process_presence\npppoe_relay_process_presence(int *scan_error)", 1)[1].split(
    "\nstatic int\npppoe_relay_confirm_started", 1
)[0]
assert 'process_inventory_scan("pppoe-relay", &snapshot)' in pppoe_scan
assert "*scan_error = snapshot.error;" in pppoe_scan
assert pppoe_scan.index("*scan_error = snapshot.error;") < pppoe_scan.index("process_snapshot_release(&snapshot);")
assert "pppoe_relay_process_presence(&scan_error)" in pppoe_start
assert pppoe_start.index("pppoe_relay_process_presence(&scan_error)") < pppoe_start.index("pppoe_relay_should_start(presence)")
assert "if (pppoe_relay_should_start(presence))" in pppoe_start
assert "return start_status;" in pppoe_start
pppoe_eval = pppoe_start.index('start_status = eval("/usr/sbin/pppoe-relay"')
pppoe_errno_capture = pppoe_start.index("launch_errno = errno;", pppoe_eval)
pppoe_normalize = pppoe_start.index(
    "start_status = rc_service_eval_failure_errno(start_status, launch_errno);",
    pppoe_errno_capture,
)
pppoe_confirm = pppoe_start.index(
    "start_status = pppoe_relay_confirm_started(start_status,", pppoe_normalize
)
assert pppoe_eval < pppoe_errno_capture < pppoe_normalize < pppoe_confirm
assert re.search(
    r"start_status\s*=\s*pppoe_relay_confirm_started\s*\(\s*start_status\s*,\s*launch_errno\s*\)\s*;",
    pppoe_start,
), "PPPoE readiness call must pass both launch status and saved errno"
assert "launch/readiness failed" in pppoe_start
assert "return scan_error;" in pppoe_start
assert "return kill_services(svcs, 3, 1);" in pppoe_start
assert "int set_passthrough_pppoe(int is_on);" in rc_header
assert "void set_passthrough_pppoe(int is_on);" not in rc_header
assert "if (presence == PROCESS_PRESENCE_RUNNING)" in pppoe_start
assert "if (scan_error <= 0)" in pppoe_start
assert "errno = scan_error;" in pppoe_start
assert "strerror(scan_error)" in pppoe_start
assert "if (!pids(" not in pppoe_start and 'pids("pppoe-relay")' not in pppoe_start
assert pppoe_start.index("if (pppoe_relay_should_start(presence))") < pppoe_start.index('eval("/usr/sbin/pppoe-relay"')
assert "presence == PROCESS_PRESENCE_ABSENT" in pppoe_policy
assert "PROCESS_PRESENCE_UNKNOWN" in pppoe_test and "PROCESS_PRESENCE_RUNNING" in pppoe_test
assert "process inventory failed" in pppoe_start
assert "service_lifecycle_signal_targets" in policy
assert "SERVICE_LIFECYCLE_UNKNOWN" in policy

stop_lpd = usb_services.split("stop_lpd(void)", 1)[1].split("#endif", 1)[0]
assert "kill_services(svcs, 3, 1)" in stop_lpd
assert 'unlink("/var/run/lpdparent.pid")' not in stop_lpd
print("process inventory and lifecycle integration contract: PASS")

lpd_source = (root / "trunk/user/LPRng/src/src/common/lpd.c").read_text()
lpd_select_policy = (root / "trunk/user/LPRng/src/src/include/lpd_select_error_policy.h").read_text()
lpd_policy_test = (root / "trunk/user/LPRng/src/src/tests/lpd_pidfile_policy.c").read_text()
pid_writer = lpd_source.split("static int update_pidfile(void)", 1)[1].split("static int read_lpd_pidfile_legacy", 1)[0]
assert 'process_pidfile_write("/var/run/lpdparent.pid", "lpd")' in pid_writer
assert "O_CREAT | O_EXCL" not in pid_writer
assert "if (update_pidfile() < 0)" in lpd_source

assert '#include <process_inventory.h>' in lpd_source
assert '#include <process_pidfile.h>' in lpd_source
pid_reader = lpd_source.split("static int read_lpd_pidfile(pid_t *pid)", 1)[1].split("static int lpd_pid_is_running", 1)[0]
assert 'process_pidfile_read_identity("/var/run/lpdparent.pid", "lpd",' in pid_reader
assert "if (errno != EINVAL)" in pid_reader
legacy_reader = lpd_source.split("static int read_lpd_pidfile_legacy(pid_t *pid)", 1)[1].split("static int read_lpd_pidfile(pid_t *pid)", 1)[0]
for token in ("O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC", "fstat(fd, &st)",
              "S_ISREG(st.st_mode)", "st.st_uid != (uid_t)0",
              "st.st_nlink != 1", "(st.st_mode & 022) != 0",
              "lpd_pidfile_parse(buffer, used, pid)"):
    assert token in legacy_reader
pid_policy = (root / "trunk/user/LPRng/src/src/include/lpd_pidfile_policy.h").read_text()
assert "text[i] < '0' || text[i] > '9'" in pid_policy
assert "value <= 1 || value > (unsigned long)INT_MAX" in pid_policy
assert "static int lpd_pid_is_running(pid_t pid)" in lpd_source
assert 'process_inventory_scan("lpd", &snapshot)' in lpd_source
assert 'process_identity_validate("lpd", &snapshot.items[i])' in lpd_source
assert "fscanf(fp, \"%d\", &pid)" not in lpd_source
assert "if (pid == getpid())" in lpd_source
assert lpd_source.index("bind(sockfd") < lpd_source.index("update_pidfile() < 0")
assert lpd_source.index("update_pidfile() < 0") < lpd_source.index("listen(sockfd")
assert "return select_result < 0 && error_number == EINTR;" in lpd_select_policy
assert "test_lpd_listener_select_retries_only_after_eintr" in lpd_policy_test
select_call = lpd_source.index("err_select = select(")
select_error = lpd_source.index("if (err_select < 0)", select_call)
select_errno = lpd_source.index("int select_errno = errno;", select_error)
retry_policy = lpd_source.index("lpd_select_error_should_retry(err_select, select_errno)", select_errno)
retry_continue = lpd_source.index("continue;", retry_policy)
fatal_log = lpd_source.index('syslog(LOG_ERR, "LPD listener select failed; terminating daemon: %m");', retry_continue)
fatal_exit = lpd_source.index("exit(1);", fatal_log)
accept_path = lpd_source.index("if(FD_ISSET(sockfd_ASUS, &rfds))", fatal_exit)
assert select_call < select_error < select_errno < retry_policy < retry_continue < fatal_log < fatal_exit < accept_path
assert "errno = select_errno;" in lpd_source[fatal_log - 80:fatal_log]


pidfile_source = (root / "trunk/user/shared/src/process_pidfile.c").read_text()
pidfile_header = (root / "trunk/user/shared/src/process_pidfile.h").read_text()
process_pidfile_test = (root / "trunk/user/shared/src/tests/process_pidfile.c").read_text()
assert "process_pidfile.o" in shared_makefile
assert "process_pidfile_parse_record" in pidfile_source
assert "process_identity_validate(process_name, &snapshot.items[i])" in pidfile_source
assert "process_inventory_scan(process_name, &snapshot)" in pidfile_source
pidfile_write_body = c_function_body(pidfile_source, "process_pidfile_write(")
pidfile_write_compact = " ".join(pidfile_write_body.split())
assert "process_inventory_read_pid(process_name, getpid(), &identity, &identity_error)" in pidfile_write_compact
assert "process_inventory_scan(process_name, &snapshot)" not in pidfile_write_body
process_identity_reader = c_function_body(
    process_inventory, "process_inventory_read_pid("
)
assert "proc_read_identity(process_name, pid, identity" in process_identity_reader
assert "process_inventory_scan" not in process_identity_reader
assert "test_process_inventory_reads_one_pid" in process_pidfile_test
assert "fstat(fd, &published_status)" in pidfile_write_compact
assert "rename(temp_path, path)" in pidfile_write_compact
assert "lstat(path, &path_status)" in pidfile_write_compact
assert "process_pidfile_fd_path_matches(&published_status, &path_status)" in pidfile_write_compact
write_fstat_pos = pidfile_write_compact.index("fstat(fd, &published_status)")
write_close_pos = pidfile_write_compact.index("if (close(fd) < 0)", write_fstat_pos)
write_rename_pos = pidfile_write_compact.index("rename(temp_path, path)", write_close_pos)
write_lstat_pos = pidfile_write_compact.index("lstat(path, &path_status)", write_rename_pos)
assert write_fstat_pos < write_close_pos < write_rename_pos < write_lstat_pos < pidfile_write_compact.rindex("return 0;")
pidfile_read_body = c_function_body(pidfile_source, "process_pidfile_read(")
pidfile_read_compact = " ".join(pidfile_read_body.split())
assert "if (used == sizeof(buffer))" in pidfile_read_compact
assert "process_io_read(fd, &extra, 1)" in pidfile_read_compact
assert "process_pidfile_reject_trailing_data(count)" in pidfile_read_compact
assert "process_pidfile_reject_trailing_data" in pidfile_header
assert "errno = EOVERFLOW;" in pidfile_header
assert "test_process_pidfile_reject_trailing_data_policy" in (root / "trunk/user/shared/src/tests/process_pidfile.c").read_text()
assert "lstat(path, &path_status)" in pidfile_read_compact
assert "process_pidfile_fd_path_matches(&st, &path_status)" in pidfile_read_compact
read_lstat_pos = pidfile_read_compact.index("lstat(path, &path_status)")
read_close_pos = pidfile_read_compact.index("if (close(fd) < 0)", read_lstat_pos)
read_parse_pos = pidfile_read_compact.index("process_pidfile_parse_record", read_close_pos)
assert read_lstat_pos < read_close_pos < read_parse_pos
assert "process_pidfile_fd_path_matches" in pidfile_header
assert "opened->st_dev != path_status->st_dev" in pidfile_header
assert "opened->st_ino != path_status->st_ino" in pidfile_header
assert "ESTALE" in pidfile_header and "EPERM" in pidfile_header
pidfile_read_identity_body = c_function_body(
    pidfile_source, "process_pidfile_read_identity("
)
pidfile_read_identity_compact = "".join(pidfile_read_identity_body.split())
pidfile_identity_helper = c_function_body(
    pidfile_source, "process_pidfile_read_identity_from_snapshot("
)
pidfile_identity_helper_compact = "".join(pidfile_identity_helper.split())
assert "process_pidfile_read(path,&current_pid,&current_start_time)" in pidfile_identity_helper_compact
assert "process_pidfile_confirm_absent" not in pidfile_identity_helper_compact
pid_reuse_start = pidfile_identity_helper_compact.index(
    "if(snapshot->items[i].start_time!=start_time){"
)
pid_reuse_end = pidfile_identity_helper_compact.index(
    "state=ops?", pid_reuse_start
)
pid_reuse_branch = pidfile_identity_helper_compact[
    pid_reuse_start:pid_reuse_end
]
assert "errno=EAGAIN;" in pid_reuse_branch
assert "returnPROCESS_PRESENCE_UNKNOWN;" in pid_reuse_branch
assert "process_pidfile_confirm_absent" not in pid_reuse_branch

pidfile_identity_set_body = c_function_body(
    pidfile_source, "process_pidfile_read_identity_set_internal("
)
pidfile_identity_set_compact = "".join(pidfile_identity_set_body.split())
pidfile_batch_first_read = pidfile_identity_set_compact.index(
    "entries[i].read_result=process_pidfile_read("
)
pidfile_batch_first_scan = pidfile_identity_set_compact.index("state=ops?")
pidfile_batch_absent_guard = pidfile_identity_set_compact.index(
    "if(state==PROCESS_PRESENCE_ABSENT){"
)
pidfile_batch_missing_authority = pidfile_identity_set_compact.index(
    "entries[i].valid&&entries[i].read_result!=0&&entries[i].read_error==ENOENT",
    pidfile_batch_absent_guard,
)
pidfile_batch_retry_flag = pidfile_identity_set_compact.index(
    "retry_missing_snapshot=1;", pidfile_batch_missing_authority
)
pidfile_batch_retry_guard = pidfile_identity_set_compact.index(
    "if(retry_missing_snapshot){", pidfile_batch_retry_flag
)
pidfile_batch_refresh_release = pidfile_identity_set_compact.index(
    "process_snapshot_release(&snapshot);", pidfile_batch_retry_guard
)
pidfile_batch_refresh_scan = pidfile_identity_set_compact.index(
    "state=ops?", pidfile_batch_retry_guard
)
pidfile_batch_identity_check = pidfile_identity_set_compact.index(
    "process_pidfile_read_identity_from_snapshot(",
    pidfile_batch_refresh_scan,
)
pidfile_batch_state_scans = [
    line for line in pidfile_identity_set_body.splitlines()
    if line.lstrip().startswith("state = ops ?")
]
assert (
    pidfile_identity_set_compact.count(
        "process_inventory_scan(process_name,&snapshot);"
    ) == 2
    and len(pidfile_batch_state_scans) == 2
    and pidfile_identity_set_compact.count("validation_state=ops?") == 1
    and pidfile_identity_set_compact.count("process_inventory_scan_with_ops(") == 3
    and pidfile_identity_set_compact.count("if(retry_missing_snapshot){") == 1
    and pidfile_batch_first_read < pidfile_batch_first_scan
    < pidfile_batch_absent_guard < pidfile_batch_missing_authority
    < pidfile_batch_retry_flag < pidfile_batch_retry_guard
    < pidfile_batch_refresh_release < pidfile_batch_refresh_scan
    < pidfile_batch_identity_check
    and "process_pidfile_read_identity_from_snapshot(" in pidfile_identity_set_compact
)
batch_recheck = pidfile_identity_set_compact.index("if(recheck_needed){")
batch_recheck_scan = pidfile_identity_set_compact.index(
    "(void)(ops?process_inventory_scan_with_ops(process_name,&recheck_snapshot,ops,context):process_inventory_scan(process_name,&recheck_snapshot));",
    batch_recheck,
)
batch_recheck_confirm = pidfile_identity_set_compact.index(
    "process_pidfile_confirm_identity_absent(pidfile_paths[i],entries[i].pid,entries[i].start_time,&recheck_snapshot,entries,path_count)",
    batch_recheck_scan,
)
batch_release_recheck = pidfile_identity_set_compact.index(
    "process_snapshot_release(&recheck_snapshot);", batch_recheck_confirm
)
batch_release_initial = pidfile_identity_set_compact.index(
    "process_snapshot_release(&snapshot);", batch_release_recheck
)
batch_aggregate = pidfile_identity_set_compact.index(
    "process_pidfile_set_state_init(&aggregate);", batch_release_initial
)
assert (
    batch_recheck < batch_recheck_scan < batch_recheck_confirm
    < batch_release_recheck < batch_release_initial < batch_aggregate
)
assert pidfile_identity_set_compact.count(
    "process_pidfile_confirm_identity_absent("
) == 1
assert "process_pidfile_confirm_missing_identity_absent(pidfile_paths[i],&recheck_snapshot)" in pidfile_identity_set_compact
assert "process_pidfile_set_state_record(" in pidfile_identity_set_compact
assert "process_pidfile_set_state_result(" in pidfile_identity_set_compact
assert "process_identity_validate_with_ops(" in pidfile_identity_helper_compact
assert "process_pidfile_set_state_record(" in pidfile_identity_set_compact
assert "process_pidfile_set_state_result(" in pidfile_identity_set_compact
assert "process_pidfile_read_identity_set(" in (root / "trunk/user/shared/src/process_pidfile.h").read_text()
assert "test_process_pidfile_set_state_policy" in (root / "trunk/user/shared/src/tests/process_pidfile.c").read_text()
absence_helper = c_function_body(pidfile_source, "process_pidfile_confirm_absent(")
absence_helper_compact = "".join(absence_helper.split())
assert "process_pidfile_read(path,&current_pid,&current_start_time)" in absence_helper_compact
assert "process_pidfile_stale_snapshot_result(" in absence_helper_compact
assert "test_process_pidfile_stale_snapshot_result" in (root / "trunk/user/shared/src/tests/process_pidfile.c").read_text()

identity_recheck = c_function_body(
    pidfile_source, "process_pidfile_confirm_identity_absent("
)
identity_recheck_compact = "".join(identity_recheck.split())
assert "snapshot->state==PROCESS_PRESENCE_UNKNOWN" in identity_recheck_compact
assert "snapshot->items[i].pid==pid" in identity_recheck_compact
assert "process_pidfile_batch_pid_is_authorized(entries,entry_count,snapshot->items[i].pid,snapshot->items[i].start_time)" in identity_recheck_compact
assert "snapshot->state==PROCESS_PRESENCE_RUNNING&&(snapshot->count==0||!snapshot->items)" in identity_recheck_compact
assert "(!entries&&entry_count!=0)" in identity_recheck_compact
assert "errno=EAGAIN;" in identity_recheck_compact
assert "process_pidfile_confirm_absent(path,pid,start_time)" in identity_recheck_compact
missing_identity_recheck = c_function_body(
    pidfile_source, "process_pidfile_confirm_missing_identity_absent("
)
missing_identity_recheck_compact = "".join(missing_identity_recheck.split())
assert "process_pidfile_read(path,&current_pid,&current_start_time)" in missing_identity_recheck_compact
assert "process_pidfile_missing_snapshot_result(snapshot->state,snapshot->error,read_result,read_error)" in missing_identity_recheck_compact
pidfile_read_identity_body = c_function_body(
    pidfile_source, "process_pidfile_read_identity("
)
pidfile_read_identity_compact = "".join(pidfile_read_identity_body.split())
assert "process_pidfile_confirm_missing_identity_absent(path,&recheck_snapshot)" in pidfile_read_identity_compact
assert "test_process_pidfile_batch_missing_authority_uses_shared_recheck" in (root / "trunk/user/shared/src/tests/process_pidfile.c").read_text()
assert "test_process_pidfile_batch_recheck_allows_authorized_sibling" in (root / "trunk/user/shared/src/tests/process_pidfile.c").read_text()
assert "test_process_pidfile_batch_recheck_rejects_untracked_generation" in (root / "trunk/user/shared/src/tests/process_pidfile.c").read_text()
assert "assert(fake.inventory_scans == 3)" in (root / "trunk/user/shared/src/tests/process_pidfile.c").read_text()
assert "process_pidfile_confirm_identity_absent" not in pidfile_identity_helper_compact
assert "process_pidfile_confirm_identity_absent(path,pid,start_time,&recheck_snapshot,NULL,0)" in pidfile_read_identity_compact
assert "*needs_absence_recheck=1" in pidfile_identity_helper_compact
assert "test_process_pidfile_pid_reuse_after_snapshot_is_unknown" in (root / "trunk/user/shared/src/tests/process_pidfile.c").read_text()
assert "expose_process_after_scan = 1" in (root / "trunk/user/shared/src/tests/process_pidfile.c").read_text()
assert "test_process_pidfile_pid_reuse_during_identity_validation_is_unknown" in (root / "trunk/user/shared/src/tests/process_pidfile.c").read_text()
assert "replace_process_after_scan" in (root / "trunk/user/shared/src/tests/process_pidfile.c").read_text()
assert "process_pidfile_target_matches(pid,start_time,current_pid,current_start_time)" in pidfile_identity_helper_compact
assert pidfile_identity_helper_compact.index("process_identity_validate") < pidfile_identity_helper_compact.index("process_pidfile_read(path,&current_pid") < pidfile_identity_helper_compact.index("*identity=snapshot->items[i]")
assert "process_pidfile_fd_path_identity_policy" in (root / "trunk/user/shared/src/tests/process_pidfile.c").read_text()
assert "test_process_pidfile_fd_path_rejects_real_replacement" in (root / "trunk/user/shared/src/tests/process_pidfile.c").read_text()
pidfile_signal_body = c_function_body(pidfile_source, "process_pidfile_signal_identity_target(")
pidfile_signal_body_compact = "".join(pidfile_signal_body.split())
signal_reuse_start = pidfile_signal_body_compact.index(
    "if(snapshot.items[i].start_time!=start_time){"
)
signal_reuse_end = pidfile_signal_body_compact.index(
    "state=process_identity_validate", signal_reuse_start
)
signal_reuse_branch = pidfile_signal_body_compact[
    signal_reuse_start:signal_reuse_end
]
assert "process_pidfile_target_matches(pid,start_time,snapshot.items[i].pid,snapshot.items[i].start_time)" in signal_reuse_branch
assert "errno=ESRCH;" not in signal_reuse_branch
assert "test_process_pidfile_signal_reused_generation_returns_eagain" in (root / "trunk/user/shared/src/tests/process_pidfile.c").read_text()
signal_recheck = c_function_body(
    pidfile_source, "process_pidfile_signal_identity_recheck("
)
signal_recheck_compact = "".join(signal_recheck.split())
assert "process_inventory_scan(process_name,&snapshot)" in signal_recheck_compact
assert "snapshot.items[i].pid==target_pid" in signal_recheck_compact
assert "process_pidfile_signal_recheck_errno(state,snapshot.error,pid_present)" in signal_recheck_compact
assert pidfile_signal_body_compact.count(
    "process_pidfile_signal_identity_recheck(process_name,snapshot.items[i].pid)"
) == 2

signal_path_recheck = c_function_body(
    pidfile_source, "process_pidfile_signal_path_absence_errno("
)
signal_path_recheck_compact = "".join(signal_path_recheck.split())
assert "process_pidfile_read_identity(pidfile_path,process_name,&current_identity)" in signal_path_recheck_compact
assert "process_pidfile_signal_missing_target_errno(state,state_errno)" in signal_path_recheck_compact
signal_absence_rechecks = []
search_from = 0
for unused in range(2):
    current_recheck = pidfile_signal_body_compact.index(
        "process_pidfile_signal_identity_recheck(process_name,snapshot.items[i].pid)",
        search_from,
    )
    current_path_recheck = pidfile_signal_body_compact.index(
        "process_pidfile_signal_path_absence_errno(pidfile_path,process_name)",
        current_recheck,
    )
    current_release = pidfile_signal_body_compact.index(
        "process_snapshot_release(&snapshot);", current_path_recheck
    )
    assert current_recheck < current_path_recheck < current_release
    signal_absence_rechecks.append(current_path_recheck)
    search_from = current_release
assert len(signal_absence_rechecks) == 2
assert pidfile_signal_body_compact.count(
    "process_pidfile_signal_path_absence_errno(pidfile_path,process_name)"
) == 3
assert "test_process_pidfile_signal_recheck_errno_policy" in (root / "trunk/user/shared/src/tests/process_pidfile.c").read_text()
assert "PROCESS_PRESENCE_UNKNOWN, ENOENT, 0) == EIO" in (root / "trunk/user/shared/src/tests/process_pidfile.c").read_text()
assert "PROCESS_PRESENCE_UNKNOWN, ESRCH, 0) == EIO" in (root / "trunk/user/shared/src/tests/process_pidfile.c").read_text()
assert "process_pidfile_read(pidfile_path,&current_pid,&current_start_time)" in pidfile_signal_body_compact
assert "process_pidfile_target_matches(pid,start_time,current_pid,current_start_time)" in pidfile_signal_body_compact
first_identity_check = pidfile_signal_body_compact.index("process_identity_validate")
second_identity_check = pidfile_signal_body_compact.index("process_identity_validate", first_identity_check + 1)
authority_read = pidfile_signal_body_compact.index("process_pidfile_read(pidfile_path,&current_pid")
authority_match = pidfile_signal_body_compact.index("process_pidfile_target_matches(pid,start_time,current_pid,current_start_time)")
signal_dispatch = pidfile_signal_body_compact.index("process_pidfile_signal_dispatch")
assert first_identity_check < authority_read < authority_match < second_identity_check < signal_dispatch

dispatch_recheck = pidfile_signal_body_compact.index(
    "if(pidfile_path&&result!=0&&saved_errno==ESRCH)"
)
dispatch_authority_read = pidfile_signal_body_compact.index(
    "process_pidfile_signal_path_absence_errno(pidfile_path,process_name)",
    dispatch_recheck,
)
dispatch_snapshot_release = pidfile_signal_body_compact.index(
    "process_snapshot_release(&snapshot);", dispatch_authority_read
)
assert signal_dispatch < dispatch_recheck < dispatch_authority_read < dispatch_snapshot_release
assert "process_pidfile_signal_dispatch_result_errno" in pidfile_header
assert "test_process_pidfile_signal_dispatch_result_errno" in (root / "trunk/user/shared/src/tests/process_pidfile.c").read_text()
assert "process_pidfile_signal_identity_target(pid, start_time, process_name, sig, process_group, path)" in " ".join(pidfile_source.split())
assert "process_pidfile_signal_identity_target(pid, start_time, process_name, sig, process_group, NULL)" in " ".join(pidfile_source.split())
assert "process_pidfile_path_revalidation" in (root / "trunk/user/shared/src/tests/process_pidfile.c").read_text()
compact_identity_helper_failure_body = " ".join(pidfile_identity_helper.split())
compact_read_identity_wrapper_body = " ".join(pidfile_read_identity_body.split())
compact_signal_identity_failure_body = " ".join(pidfile_signal_body.split())
# The errno-preserving failure branch moved into the snapshot helper so the
# production and injected inventory paths share the same fail-closed policy.
assert "int saved_errno = errno;" in compact_identity_helper_failure_body
assert "errno = saved_errno > 0 ? saved_errno : EIO;" in compact_identity_helper_failure_body
# The public wrapper must retain errno across snapshot release.
wrapper_save = compact_read_identity_wrapper_body.index("saved_errno = errno;")
wrapper_release = compact_read_identity_wrapper_body.index(
    "process_snapshot_release(&snapshot);", wrapper_save
)
wrapper_restore = compact_read_identity_wrapper_body.index(
    "errno = saved_errno;", wrapper_release
)
assert wrapper_save < wrapper_release < wrapper_restore
assert "saved_errno = errno;" in compact_signal_identity_failure_body
assert "saved_errno = errno > 0 ? errno : EIO;" in compact_signal_identity_failure_body
assert "errno = saved_errno;" in compact_signal_identity_failure_body
assert "saved_errno = state == PROCESS_PRESENCE_UNKNOWN ? EIO : ESRCH;" not in pidfile_source
assert "process_pidfile_write" in pidfile_header
assert "process_pidfile_signal" in pidfile_header

detect_internet_source = (root / "trunk/user/rc/src/detect_internet.c").read_text()
assert '#include "service_start_status.h"' in detect_internet_source
detect_internet_start_recovery = c_function_body(
    detect_internet_source,
    "detect_internet_start_failure_recover(int start_status, int start_errno, const char *phase)"
)
assert "result = detached_daemon_start_rollback_with_grace_ops(" in detect_internet_start_recovery
assert "saved_errno = errno;" in detect_internet_start_recovery
assert "return rc_service_eval_failure_errno(result, saved_errno);" in detect_internet_start_recovery

httpd_source = (root / "trunk/user/httpd/src/web_ex.c").read_text()
assert "process_pidfile_write(DI_PID_FILE, \"detect_internet\")" in detect_internet_source
detect_internet_signal_callback = c_function_body(
    detect_internet_source,
    "detect_internet_pidfile_signal(void *context, int signal_number)"
)
compact_detect_internet_signal_callback = "".join(
    detect_internet_signal_callback.split()
)
assert 'process_pidfile_signal(DI_PID_FILE,"detect_internet",signal_number)' in compact_detect_internet_signal_callback
detect_internet_wait_callback = c_function_body(
    detect_internet_source,
    "detect_internet_pidfile_ready_wait(void *context)"
)
assert "return detect_internet_wait_for_ready();" in detect_internet_wait_callback
detect_internet_signal_ready = c_function_body(
    detect_internet_source, "detect_internet_signal_ready(int signal_number)"
)
assert "detect_internet_signal_with_readiness_retry(" in detect_internet_signal_ready
notification_policy = (root / "trunk/user/rc/src/detect_internet_notification_policy.h").read_text()
signal_retry_policy = c_function_body(
    notification_policy, "detect_internet_signal_with_readiness_retry("
)
compact_signal_retry_policy = "".join(signal_retry_policy.split())
assert "status=signal(context,signal_number);" in compact_signal_retry_policy
assert "status=wait(context);" in compact_signal_retry_policy
assert "detect_internet_pidfile_signal_retry_required(status,saved_errno)" in compact_signal_retry_policy
assert compact_signal_retry_policy.index("status=signal(context,signal_number);") < compact_signal_retry_policy.index("status=wait(context);") < compact_signal_retry_policy.rindex("status=signal(context,signal_number);")
assert "test_signal_retries_only_after_pidfile_publication_wait" in (root / "trunk/user/rc/src/tests/detect_internet_signal_policy.c").read_text()
assert "kill_pidfile_s(DI_PID_FILE" not in detect_internet_source
assert 'process_pidfile_signal("/var/run/detect_internet.pid", "detect_internet", SIGHUP)' in httpd_source
assert 'kill_pidfile_s("/var/run/detect_internet.pid"' not in httpd_source

detect_link_source = (root / "trunk/user/rc/src/detect_link.c").read_text()
assert '#include "service_start_status.h"' in detect_link_source
detect_link_start_recovery = c_function_body(
    detect_link_source,
    "detect_link_start_failure_recover(int start_status, int start_errno, const char *phase)"
)
assert "result = detached_daemon_start_rollback_with_grace_ops(" in detect_link_start_recovery
assert "saved_errno = errno;" in detect_link_start_recovery
assert "return rc_service_eval_failure_errno(result, saved_errno);" in detect_link_start_recovery

assert "process_pidfile_write(DL_PID_FILE, \"detect_link\")" in detect_link_source
detect_link_pidfile_signal = c_function_body(
    detect_link_source, "dl_pidfile_signal(void *context, int signal_number)"
)
assert 'process_pidfile_signal(DL_PID_FILE, "detect_link", signal_number)' in detect_link_pidfile_signal
detect_link_pidfile_ready = c_function_body(
    detect_link_source, "dl_wait_for_pidfile_ready(void *context)"
)
assert "return detect_link_wait_for_ready();" in detect_link_pidfile_ready
detect_link_signal_retry = c_function_body(
    detect_link_source, "dl_signal_with_readiness_retry(int signal_number)"
)
assert "detect_link_signal_with_readiness_retry(" in detect_link_signal_retry
assert "dl_pidfile_signal" in detect_link_signal_retry and "dl_wait_for_pidfile_ready" in detect_link_signal_retry
detect_link_reset_notify = c_function_body(
    detect_link_source, "notify_reset_detect_link(void)"
)
detect_link_led_notify = c_function_body(
    detect_link_source, "notify_leds_detect_link(void)"
)
assert "dl_signal_with_readiness_retry(SIGUSR1)" in detect_link_reset_notify
assert "dl_signal_with_readiness_retry(SIGHUP)" in detect_link_led_notify
detect_link_notification_policy = (root / "trunk/user/rc/src/detect_link_notification_policy.h").read_text()
assert "status != 0 && saved_errno == ENOENT" in detect_link_notification_policy
assert "status = wait(context);" in detect_link_notification_policy
assert "test_pidfile_signal_retries_only_enoent_after_readiness_wait" in (root / "trunk/user/rc/src/tests/detect_link_notification_policy.c").read_text()
assert "kill_pidfile_s(DL_PID_FILE" not in detect_link_source
assert "kill_pidfile_s(DL_PID_FILE" not in detect_link_source

rstats_source = (root / "trunk/user/rc/src/rstats.c").read_text()
assert "process_pidfile_write(RSTATS_PID_FILE, \"rstats\")" in rstats_source
assert "notify_rstats_time(void)" not in rstats_source
assert "kill_pidfile_s(RSTATS_PID_FILE" not in rstats_source

# The time notifier belongs to services.c, where it can serialize with the
# optional daemon lifecycle and honor the checked rstats_enable setting.
rstats_time_notifier = c_function_body(
    rstats_services_source, "notify_rstats_time(void)"
)
compact_rstats_time_notifier = "".join(rstats_time_notifier.split())
assert "rstats_lifecycle_lock_acquire()" in compact_rstats_time_notifier
assert "rstats_lifecycle_lock_finish(" in compact_rstats_time_notifier
assert 'service_nvram_match_status("rstats_enable","1",0,&enabled)' in compact_rstats_time_notifier
assert "if(config_status==0&&enabled)" in compact_rstats_time_notifier
config_gate = compact_rstats_time_notifier.index("if(config_status==0&&enabled)")
ready_start = compact_rstats_time_notifier.index(
    "start_rstats_enabled_unlocked()", config_gate
)
pid_signal = compact_rstats_time_notifier.index(
    'process_pidfile_signal(RSTATS_PID_FILE,"rstats",SIGHUP)', ready_start
)
assert config_gate < ready_start < pid_signal
assert "rstats_time_notification_status(" in compact_rstats_time_notifier
assert "returnrstats_lifecycle_lock_finish(" in compact_rstats_time_notifier
assert "rstats_time_notification_status(" in rstats_notification_policy
assert "if (!enabled)" in rstats_notification_policy
for notification_test in (
    "test_rstats_time_notification_skips_disabled_optional_service",
    "test_rstats_time_notification_preserves_checked_config_and_start_errors",
    "test_rstats_time_notification_preserves_pidfile_signal_errors",
):
    assert notification_test in rstats_notification_test
assert 'process_pidfile_signal(RSTATS_PID_FILE,"rstats",SIGHUP)' in compact_rstats_time_notifier
assert "kill_pidfile_s(RSTATS_PID_FILE" not in rstats_services_source
assert 'process_pidfile_signal(RSTATS_PID_FILE, "rstats", sig)' in httpd_source
assert "kill_pidfile_s(RSTATS_PID_FILE" not in httpd_source
assert 'process_pidfile_signal("/var/run/lpdparent.pid", "lpd", SIGUSR2)' in httpd_source
assert 'kill_pidfile_s("/var/run/lpdparent.pid", SIGUSR2)' not in httpd_source
assert 'refusing LPD remove signal because PID identity is unverified' in httpd_source

pppd_policy = (root / "trunk/user/pppd/ppp-2.4.7/pppd/pppd_pidfile_policy.h").read_text()
pppd_main = (root / "trunk/user/pppd/ppp-2.4.7/pppd/main.c").read_text()
pppd_writer = pppd_main.split("static void\ncreate_pidfile(pid)", 1)[1].split("void\ncreate_linkpidfile(pid)", 1)[0]
process_pidfile = (root / "trunk/user/shared/src/process_pidfile.c").read_text()
vpn_server = (root / "trunk/user/rc/src/vpn_server.c").read_text()
assert "pppd_pidfile_parse_start_time" in pppd_policy
assert "pppd_pidfile_format_record" in pppd_policy
assert "read_process_start_time(pid" in pppd_main
assert "write_pidfile_record(pidfilename, (pid_t)pid)" in pppd_writer
assert 'fprintf(pidfile, "%d\\n", pid)' not in pppd_writer
assert "process_pidfile_read_identity" in process_pidfile
assert "O_NOFOLLOW | O_CLOEXEC | O_NONBLOCK" in process_pidfile
assert "process_identity_validate(process_name, &snapshot.items[i])" in process_pidfile
assert 'process_pidfile_read_identity(pidfile, "pppd", &identity)' in vpn_server
assert "pid_text_file" not in vpn_server
print("PPPD PID-file start-time identity integration: PASS")

lifecycle_policy = (root / "trunk/user/rc/src/service_lifecycle_policy.h").read_text()
lifecycle_test = (root / "trunk/user/rc/src/tests/service_lifecycle_policy.c").read_text()
common_ex = (root / "trunk/user/rc/src/common_ex.c").read_text()
vpn_server = (root / "trunk/user/rc/src/vpn_server.c").read_text()
vpn_start = c_function_body(vpn_server, "start_vpn_server(void)")
assert "lock_errno = errno > 0 ? errno : EIO;" in vpn_start
assert vpn_start.index("lock_errno = errno > 0 ? errno : EIO;") < vpn_start.index("logmessage(")
assert vpn_start.index("logmessage(") < vpn_start.index("errno = lock_errno;") < vpn_start.index("return -1;")
vpn_stop = vpn_server.split("static int\nstop_vpn_server_locked(void)", 1)[1].split("\n}\n", 1)[0]
assert "service_lifecycle_scan_target" in lifecycle_policy
assert "read_pidfile" in lifecycle_policy and "force_only" in lifecycle_policy
assert "service_lifecycle_stop_targets" in lifecycle_policy
assert "int (*sleep_seconds)(void *context, unsigned int seconds);" in lifecycle_policy
assert "if (ops->sleep_seconds(context, 1) != 0)" in lifecycle_policy
assert "return SERVICE_LIFECYCLE_FAILED;" in lifecycle_policy
service_wait_policy = (root / "trunk/user/rc/src/service_wait_policy.h").read_text()
service_wait_test = (root / "trunk/user/rc/src/tests/service_wait_policy.c").read_text()
assert "SERVICE_WAIT_MAX_INTERRUPTS 8U" in service_wait_policy
assert "service_wait_seconds_with" in service_wait_policy
assert "test_sleep_eintr_retries_use_unslept_remainder" in service_wait_test
assert "test_repeated_sleep_eintr_is_bounded" in service_wait_test
lifecycle_sleep_body = c_function_body(
    common_ex, "service_lifecycle_sleep(void *context, unsigned int seconds)"
)
assert '#include "service_wait_policy.h"' in common_ex
assert "return service_wait_seconds(seconds);" in lifecycle_sleep_body
assert "sleep(seconds);" not in lifecycle_sleep_body
assert "test_sleep_failure_blocks_force_kill" in lifecycle_test
inadyn_sleep_body = c_function_body(
    lifecycle_services_ex, "inadyn_lifecycle_sleep(void *context, unsigned int seconds)"
)
usb_sleep_body = c_function_body(
    usb_services, "usb_printer_service_sleep(void *context, unsigned int seconds)"
)
usb_daemon_rollback = c_function_body(
    usb_services, "usb_printer_daemon_start_failure_recover("
)
usb_daemon_wait = c_function_body(
    usb_services, "usb_printer_daemon_wait(void *context, unsigned int seconds)"
)
assert "detached_daemon_start_rollback_with_grace_ops(" in usb_daemon_rollback
assert "usb_printer_daemon_wait" in usb_daemon_rollback
assert "PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS" in usb_daemon_rollback
assert "3U" in usb_daemon_rollback
assert "detached_daemon_start_rollback_with_ops(" not in usb_daemon_rollback
assert "return service_wait_seconds(seconds);" in usb_daemon_wait
assert "return service_wait_seconds(seconds);" in inadyn_sleep_body
assert "return service_wait_seconds(seconds);" in usb_sleep_body
assert "sleep(seconds);" not in inadyn_sleep_body
assert "sleep(seconds);" not in usb_sleep_body
assert "process_pidfile_read_identity" in common_ex
assert "kill_services_with_pidfiles" in common_ex
assert "test_pidfile_unknown_blocks_entire_preflight" in lifecycle_test
assert "test_pidfile_identity_change_blocks_escalation" in lifecycle_test
assert "test_force_only_pidfile_target_skips_term_and_joins_kill" in lifecycle_test
assert "kill_services_with_pidfiles(svcs, pidfile_paths, \"pppd\", 1, 5, 1)" in vpn_stop
assert "kill_pidfile_s" not in vpn_stop
assert "stop_status != 0" in vpn_server
print("PPP PID-file all-target stop transaction integration: PASS")

vpn_client = (root / "trunk/user/rc/src/vpn_client.c").read_text()
vpn_client_stop = c_function_body(vpn_client, "stop_vpn_client_locked(void)")
vpn_client_stop_public = c_function_body(vpn_client, "stop_vpn_client(void)")
vpn_client_force = c_function_body(vpn_client, "stop_vpn_client_force(void)")
assert "stop_vpn_client_ppp(0)" in vpn_client_stop
assert "if (stop_status != 0)" in vpn_client_stop
assert "vpn_server_lifecycle_lock_acquire()" in vpn_client_stop_public
assert "stop_vpn_client_locked()" in vpn_client_stop_public
assert "vpn_server_lifecycle_lock_release(lock_fd)" in vpn_client_stop_public
vpn_server_locked_wrapper = c_function_body(
    vpn_server, "stop_vpn_server_under_lifecycle_lock(void)"
)
assert "vpn_server_stop_with_shared_restore_locked(" in vpn_server_locked_wrapper
assert '"after firmware VPN teardown"' in vpn_server_locked_wrapper
vpn_server_stop_restore = c_function_body(
    vpn_server, "vpn_server_stop_with_shared_restore_locked(const char *phase)"
)
vpn_server_stop_callback = c_function_body(
    vpn_server, "vpn_server_stop_restore_stop(void *context)"
)
vpn_server_restore_callback = c_function_body(
    vpn_server, "vpn_server_stop_restore_shared(void *context)"
)
assert "vpn_server_stop_restore_run(" in vpn_server_stop_restore
assert "vpn_server_stop_restore_stop" in vpn_server_stop_restore
assert "vpn_server_stop_restore_shared" in vpn_server_stop_restore
assert "xl2tpd_stop_attempted_vpns = 0;" in vpn_server_stop_callback
assert vpn_server_stop_callback.index("xl2tpd_stop_attempted_vpns = 0;") < vpn_server_stop_callback.index(
    "state->stop_status = stop_vpn_server_locked();"
)
assert "state->stop_errno = errno > 0 ? errno : EIO;" in vpn_server_stop_callback
assert "restore_shared_xl2tpd_locked(state->phase, 0)" in vpn_server_restore_callback
assert "state->restore_errno = errno > 0 ? errno : EIO;" in vpn_server_restore_callback
assert "if (state.stop_status != 0)" in vpn_server_stop_restore
assert "errno = state.stop_errno > 0 ? state.stop_errno : EIO;" in vpn_server_stop_restore
assert "errno = state.restore_errno > 0 ? state.restore_errno : EIO;" in vpn_server_stop_restore
rc_header_vpn = (root / "trunk/user/rc/src/rc.h").read_text()
assert "int stop_vpn_server_under_lifecycle_lock(void);" in rc_header_vpn
assert 'process_inventory_scan("xl2tpd", &snapshot)' in vpn_client_stop
assert "PROCESS_PRESENCE_START_ABORT" in vpn_client_stop
assert 'control_xl2tpd("d", "VPNC")' in vpn_client_stop
assert "stop_vpn_client_ppp(1)" in vpn_client_force
assert "process_pidfile_parse_link_record" in process_pidfile
assert "write_link_pidfile_record" in pppd_main
assert "pppd_pidfile_format_link_record" in pppd_policy
net_wan = (root / "trunk/user/rc/src/net_wan.c").read_text()
wan_ppp_stop = net_wan.split("static int\nstop_wan_ppp_locked(void)", 1)[1].split("\n}", 1)[0]
wan_full_stop = net_wan.split("static int\nstop_wan_locked(void)", 1)[1].split("\n}", 1)[0]
wan_lock_runner = net_wan.split("run_wan_stop_under_vpn_lifecycle_lock(int (*operation)(void), const char *name)", 1)[1].split("\n}", 1)[0]
for stop_body in (wan_ppp_stop, wan_full_stop):
    assert "pause_status = notify_pause_detect_internet();" in stop_body
    pause_call = stop_body.index("pause_status = notify_pause_detect_internet();")
    pause_gate = stop_body.index("if (pause_status != 0)", pause_call)
    pause_return = stop_body.index("return pause_status;", pause_gate)
    callback_fence = stop_body.index("invalidate_wan_ppp_callback_session()")
    assert pause_call < pause_gate < pause_return < callback_fence
    assert "stop_vpn_client() != 0" not in stop_body
    assert "kill_services(svcs_ppp, 6, 1)" in stop_body
fence_call = "stop_status = invalidate_wan_ppp_callback_session();"
vpn_stop_call = "stop_status = stop_vpn_client_under_lifecycle_lock();"
ppp_kill_call = "stop_status = kill_services(svcs_ppp, 6, 1);"
assert vpn_stop_call in wan_ppp_stop and ppp_kill_call in wan_ppp_stop and fence_call in wan_ppp_stop
ppp_kill = wan_ppp_stop.index(ppp_kill_call)
ppp_gate = wan_ppp_stop.index("if (stop_status != 0)", ppp_kill)
ppp_abort = wan_ppp_stop.index("goto abort_resume_detect;", ppp_gate)
ppp_fence = wan_ppp_stop.index(fence_call)
assert wan_ppp_stop.index(vpn_stop_call) < ppp_kill < ppp_gate < ppp_abort < ppp_fence
assert "stop_status = clear_wan_state_status();" in wan_ppp_stop
assert ppp_fence < wan_ppp_stop.index("stop_status = clear_wan_state_status();")
assert fence_call in wan_full_stop and vpn_stop_call in wan_full_stop and ppp_kill_call in wan_full_stop
full_kill = wan_full_stop.index(ppp_kill_call)
full_gate = wan_full_stop.index("if (stop_status != 0)", full_kill)
full_abort = wan_full_stop.index("goto abort_resume_detect;", full_gate)
full_fence = wan_full_stop.index(fence_call)
assert wan_full_stop.index(vpn_stop_call) < full_kill < full_gate < full_abort < full_fence
assert wan_lock_runner.index("vpn_server_lifecycle_lock_acquire()") < wan_lock_runner.index("result = operation()")
assert wan_lock_runner.index("result = operation()") < wan_lock_runner.index("vpn_server_lifecycle_lock_release(lock_fd)")
assert "run_wan_stop_under_vpn_lifecycle_lock(stop_wan_ppp_locked" in net_wan
assert "run_wan_stop_under_vpn_lifecycle_lock(stop_wan_locked" in net_wan
print("VPN client PPP link PID-file stop and non-reentrant WAN lifecycle integration: PASS")

udhcpc_source = (root / "trunk/user/busybox/busybox-1.24.x/networking/udhcp/dhcpc.c").read_text()
udhcpc_writer = udhcpc_source.split("static int\nwrite_udhcpc_pidfile", 1)[1].split("\n#if BB_MMU", 1)[0]
assert '#include "process_pidfile_record.h"' in udhcpc_source
assert "process_pidfile_record_read_start_time(getpid(), &start_time)" in udhcpc_writer
assert "process_pidfile_record_format(getpid(), start_time" in udhcpc_writer
assert "mkstemp(temp_path)" in udhcpc_writer and "fsync(fd)" in udhcpc_writer
assert "rename(temp_path, path)" in udhcpc_writer
assert "write_pidfile(client_config.pidfile)" not in udhcpc_source
assert "remove_pidfile(client_config.pidfile)" not in udhcpc_source
assert "unlink-by-path can race a new publisher" in udhcpc_source
print("BusyBox udhcpc identity-bound PID-file producer integration: PASS")

services_source = (root / "trunk/user/rc/src/services.c").read_text()
logger_stop = services_source.split("static int\nstop_logger_unlocked(void)", 1)[1].split("\n}", 1)[0]
rc_source = (root / "trunk/user/rc/src/rc.c").read_text()
wan_source = (root / "trunk/user/rc/src/net_wan.c").read_text()
rc_header = (root / "trunk/user/rc/src/rc.h").read_text()
shutdown = rc_source.split("shutdown_router(int level)", 1)[1].split("\n}\n", 1)[0]
flash = c_function_body(rc_source, "flash_firmware(void)")
compact_flash = "".join(flash.split())
vpn_lock_acquire = compact_flash.index(
    "lock_fd= vpn_server_lifecycle_lock_acquire();".replace(" ", "")
)
vpn_lock_failure = compact_flash.index("if(lock_fd<0)", vpn_lock_acquire)
vpn_lock_capture = compact_flash.index(
    "lock_errno=errno>0?errno:EIO;", vpn_lock_failure
)
vpn_lock_log = compact_flash.index(
    "cannotlockVPNserverlifecycle(errno=%d)", vpn_lock_capture
)
vpn_lock_restore = compact_flash.index(
    "rc_service_lifecycle_restore_errno(lock_errno);", vpn_lock_log
)
vpn_lock_return = compact_flash.index("return-1;", vpn_lock_restore)
assert (
    vpn_lock_acquire < vpn_lock_failure < vpn_lock_capture
    < vpn_lock_log < vpn_lock_restore < vpn_lock_return
)
firmware_snapshot = c_function_body(
    rc_source, "firmware_update_snapshot_background_services("
)
firmware_restore = c_function_body(
    rc_source, "firmware_update_restore_background_services("
)
iptv_net_source = (root / "trunk/user/rc/src/net.c").read_text()

# Keep the production failed-start rollback wired to the errno-aware helper:
# stop() may return a generic negative status while errno carries the cause.
# The helper must retain that cleanup errno for diagnostics without replacing
# the original launcher/readiness failure, and UNKNOWN grace scans stay UNKNOWN.
iptv_rollback = c_function_body(
    iptv_net_source, "iptv_proxy_rollback_failed_start("
)
iptv_rollback_compact = "".join(iptv_rollback.split())
rollback_call = iptv_rollback_compact.index(
    "detached_daemon_start_rollback_with_grace_ops_and_errno("
)
assert "intstop_status=0;" in iptv_rollback_compact
assert "intstop_errno=0;" in iptv_rollback_compact
assert (
    "start_status,start_errno,iptv_proxy_process_stop,"
    "iptv_proxy_process_presence,iptv_proxy_process_wait,"
) in iptv_rollback_compact[rollback_call:]
assert "&stop_status,&stop_errno,&final_state,&scan_error);" in iptv_rollback_compact[rollback_call:]
primary_errno_capture = iptv_rollback_compact.index("saved_errno=errno;", rollback_call)
confirmed_log = iptv_rollback_compact.index(
    '"%sstartuprollbackconfirmedprocessabsent(stop_status=%d,stop_errno=%d)"',
    primary_errno_capture,
)
incomplete_log = iptv_rollback_compact.index(
    '"%sstartuprollbackincomplete(primary_status=%d,stop_status=%d,stop_errno=%d,process_state=%d,scan_error=%d)"',
    primary_errno_capture,
)
errno_restore = iptv_rollback_compact.index("errno=saved_errno;", incomplete_log)
rollback_return = iptv_rollback_compact.index("returnresult;", errno_restore)
assert rollback_call < primary_errno_capture < confirmed_log < incomplete_log < errno_restore < rollback_return
assert "process_name,stop_status,stop_errno);" in iptv_rollback_compact[confirmed_log:]
assert "process_name,start_status,stop_status,stop_errno,final_state,scan_error);" in iptv_rollback_compact[incomplete_log:]
print("IPTV proxy failed-start rollback preserves cleanup errno in diagnostics and primary startup errno: PASS")

# IPTV proxy group state must be sampled under the same lifecycle lock used by
# BOUND/DECONFIG callbacks and proxy start/stop paths; unlocked per-daemon
# scans can observe a mixture of generations during a group transition.
iptv_group_scan = c_function_body(
    iptv_net_source, "iptv_proxy_daemon_group_snapshot_status("
)
iptv_group_scan_compact = "".join(iptv_group_scan.split())
assert (
    iptv_group_scan_compact.index(
        'net_iptv_proxy_lifecycle_lock_acquire("snapshotIPTVproxygroup")'
    )
    < iptv_group_scan_compact.index("process_inventory_scan(process_names[i],&process)")
    < iptv_group_scan_compact.index("process_inventory_presence_errno(")
    < iptv_group_scan_compact.index(
        'net_iptv_proxy_lifecycle_lock_finish(lock_fd,status,"groupsnapshot")'
    )
)
assert "PROCESS_PRESENCE_UNKNOWN" in iptv_group_scan_compact
assert "process_snapshot_release(&process)" in iptv_group_scan_compact
assert '#include <process_inventory.h>' in rc_header
assert "iptv_proxy_daemon_group_snapshot_status(" in rc_header
iptv_snapshot = c_function_body(
    rc_source, "firmware_update_snapshot_iptv_service("
)
iptv_restore = c_function_body(
    rc_source, "firmware_update_restore_iptv_service("
)
assert "iptv_proxy_daemon_group_snapshot_status(" in iptv_snapshot
assert "process_inventory_scan(" not in iptv_snapshot
assert iptv_restore.count("iptv_proxy_daemon_group_snapshot_status(") == 2
assert "process_inventory_scan(" not in iptv_restore

# Teardown failures abort the firmware update and run best-effort background
# service restoration. That rollback can change errno, so restore the first
# stop failure only after rollback has completely finished.
for failure_marker in (
    "firmware update aborted: VPN client/server endpoint stop incomplete",
    "firmware update aborted: UPnP, checked services, or KMS DNS convergence failed",
    "firmware update aborted: PPPoE relay daemon did not stop",
):
    compact_failure_marker = "".join(failure_marker.split())
    failure_at = compact_flash.index(compact_failure_marker)
    rollback_at = compact_flash.index(
        "firmware_update_restore_background_services(&background_services);",
        failure_at,
    )
    errno_restore_at = compact_flash.index(
        "rc_service_lifecycle_restore_errno(saved_errno>0?saved_errno:EIO);",
        rollback_at,
    )
    return_at = compact_flash.index("return-1;", errno_restore_at)
    assert failure_at < rollback_at < errno_restore_at < return_at

# VLMCSD teardown changes the live KMS DNS advertisement. The checked DNS
# refresh is part of the firmware-stop transaction, not best-effort logging:
# preserve its errno and include its status in the abort gate before rollback.
service_stop_call = "service_stop_status=stop_services_without_usb_printer(0);"
kms_refresh_call = "vlmcsd_dns_stop_refresh_status=restart_dhcpd();"
kms_errno_capture = "vlmcsd_dns_stop_refresh_errno=errno;"
kms_first_errno = (
    "firmware_update_stop_first_errno("
    "vlmcsd_dns_stop_refresh_status,vlmcsd_dns_stop_refresh_errno,saved_errno)"
)
kms_refresh_diagnostic = '"firmwareupdateKMSDNSrefreshafterVLMCSDstopfailed'
kms_failure_gate = (
    "if(upnp_stop_status!=0||service_stop_status!=0||"
    "vlmcsd_dns_stop_refresh_status!=0)"
)
kms_failure_diagnostic = (
    '"firmwareupdateaborted:UPnP,checkedservices,orKMSDNSconvergencefailed'
)
kms_rollback = "firmware_update_restore_background_services(&background_services);"
kms_errno_restore = "rc_service_lifecycle_restore_errno(saved_errno>0?saved_errno:EIO);"
kms_return = "return-1;"
kms_positions = (
    compact_flash.index(service_stop_call),
    compact_flash.index(kms_refresh_call),
    compact_flash.index(kms_errno_capture),
    compact_flash.index(kms_first_errno),
    compact_flash.index(kms_refresh_diagnostic),
    compact_flash.index(kms_failure_gate),
    compact_flash.index(kms_failure_diagnostic),
    compact_flash.index(kms_rollback, compact_flash.index(kms_failure_diagnostic)),
    compact_flash.index(kms_errno_restore, compact_flash.index(kms_failure_diagnostic)),
    compact_flash.index(kms_return, compact_flash.index(kms_failure_diagnostic)),
)
assert all(left < right for left, right in zip(kms_positions, kms_positions[1:]))
# Fatal router-configuration and firmware time-persistence helpers return
# -1 and expose the concrete failure through errno. Keep that errno intact
# after their diagnostic calls.
nvram_defaults = c_function_body(
    rc_source, "nvram_restore_defaults(int *optional_status)"
)
compact_nvram_defaults = "".join(nvram_defaults.split())
for failure_text in (
    "NVRAM restore-state read failed",
    "NVRAM clear/default write failed",
):
    compact_failure_text = "".join(failure_text.split())
    log_at = compact_nvram_defaults.index(compact_failure_text)
    restore_at = compact_nvram_defaults.index(
        "rc_service_lifecycle_restore_errno(failure_errno);", log_at
    )
    return_at = compact_nvram_defaults.index("return-1;", restore_at)
    assert log_at < restore_at < return_at
for errno_var in ("modem_settings_status", "ipv6_type_status"):
    log_at = compact_nvram_defaults.index(errno_var + ");")
    restore_at = compact_nvram_defaults.index(
        f"rc_service_lifecycle_restore_errno({errno_var});", log_at
    )
    return_at = compact_nvram_defaults.index("return-1;", restore_at)
    assert log_at < restore_at < return_at

storage_save = c_function_body(rc_source, "storage_save_time(time_t delta)")
compact_storage_save = "".join(storage_save.split())
time_error_log = compact_storage_save.index(
    "cannotreadsystem-timepersistencesetting(status=%d)"
)
assert compact_storage_save.count("errno=read_status;") == 1
time_error_restore = compact_storage_save.index(
    "rc_service_lifecycle_restore_errno(read_status);", time_error_log
)
time_error_return = compact_storage_save.index("return-1;", time_error_restore)
assert time_error_log < time_error_restore < time_error_return

# Background-service snapshots propagate their error through errno because
# they return -1. Restore the captured scan error after logmessage(), which
# is permitted to overwrite errno, so flash_firmware sees the true preflight
# cause before it performs any cleanup.
for signature, errno_vars in (
    ("firmware_update_snapshot_background_daemon(", ("scan_error",)),
    ("firmware_update_snapshot_vpn_service(", ("scan_error",)),
    ("firmware_update_snapshot_frp_service(", ("scan_error",)),
    ("firmware_update_snapshot_ddnsto_service(", ("scan_error",)),
    ("firmware_update_snapshot_sqm_service(", ("scan_error",)),
    ("firmware_update_snapshot_aliddns_service(", ("scan_error",)),
    ("firmware_update_snapshot_iappd_service(", ("scan_error",)),
    ("firmware_update_snapshot_wireguard_service(", ("scan_error",)),
    ("firmware_update_snapshot_aldriver_service(", ("scan_error",)),
    ("firmware_update_snapshot_shadowsocks_service(", ("scan_error",)),
    ("firmware_update_snapshot_usb_printer_service(", ("presence_status", "EIO")),
    ("firmware_update_snapshot_iptv_service(", ("scan_error", "EIO")),
    ("firmware_update_snapshot_eapol_service(", ("scan_error",)),
):
    body = c_function_body(rc_source, signature)
    compact_body = "".join(body.split())
    for errno_var in errno_vars:
        assignment = f"errno={errno_var};"
        assert assignment in compact_body, f"{signature}: missing errno assignment for {errno_var}"
        restore = f"rc_service_lifecycle_restore_errno({errno_var});"
        restore_at = compact_body.find(restore)
        assert restore_at >= 0, f"{signature}: missing errno restoration for {errno_var}"
        log_at = compact_body.find("logmessage(", compact_body.find(assignment))
        assert log_at >= 0 and restore_at > log_at
        return_at = compact_body.find("return-1;", restore_at)
        assert return_at > restore_at
print("Firmware-update background snapshot errno-preservation contract: PASS")
iappd_stop_group = c_function_body(services_source, "stop_services_internal(int stopall, int stop_usb_printer)")
assert "stop_ralink_iappd_script()" in iappd_stop_group
iappd_stop_helper = c_function_body(services_source, "stop_ralink_iappd_script(void)")
iappd_stop_compact = "".join(iappd_stop_helper.split())
assert 'wait_status = system("/usr/bin/iappd.sh stop");' in iappd_stop_helper
assert "wait_errno=errno;" in iappd_stop_compact
assert "status=rc_service_system_command_status(wait_status,wait_errno);" in iappd_stop_compact
assert iappd_stop_compact.index("errno=0;") < iappd_stop_compact.index("wait_status=system(") < iappd_stop_compact.index("wait_errno=errno;") < iappd_stop_compact.index("rc_service_system_command_status(")
assert "firmware_update_snapshot_iappd_service(snapshot)" in firmware_snapshot
assert "firmware_update_restore_iappd_service(snapshot)" in firmware_restore
assert 'system("/usr/bin/iappd.sh test")' in rc_source
assert 'system("/usr/bin/iappd.sh start")' in rc_source
assert "firmware_update_snapshot_wireguard_service(snapshot)" in firmware_snapshot
assert "firmware_update_restore_wireguard_service(snapshot)" in firmware_restore
assert 'system("/usr/bin/wireguard.sh status")' in rc_source
assert "int stop_wireguard(void)" in services_source
wireguard_action = c_function_body(
    services_source, "wireguard_run_action(const char *action)"
)
wireguard_action_order = (
    "errno = 0;",
    'launch_status = eval("/usr/bin/wireguard.sh", action);',
    "launch_errno = errno;",
    "if (launch_status == 0)",
    "failure_errno = rc_service_eval_failure_errno(",
    "logmessage(LOGNAME,",
    "errno = failure_errno;",
    "return failure_errno;",
)
wireguard_action_positions = [
    wireguard_action.index(marker) for marker in wireguard_action_order
]
assert all(position >= 0 for position in wireguard_action_positions)
assert wireguard_action_positions == sorted(wireguard_action_positions)
assert "return launch_status;" not in wireguard_action
wireguard_stop = c_function_body(services_source, "stop_wireguard(void)")
wireguard_stop_compact = "".join(wireguard_stop.split())
assert 'returnwireguard_run_action("stop");' in wireguard_stop_compact
assert 'eval("/usr/bin/wireguard.sh","stop")' not in wireguard_stop_compact
wireguard_start = c_function_body(services_source, "start_wireguard(void)")
wireguard_start_compact = "".join(wireguard_start.split())
assert "wireguard_start_authorization_status()" in wireguard_start_compact
assert 'returnwireguard_run_action("start");' in wireguard_start_compact
wireguard_restart = c_function_body(services_source, "restart_wireguard(void)")
wireguard_restart_compact = "".join(wireguard_restart.split())
assert "wireguard_start_authorization_status()" in wireguard_restart_compact
assert 'returnwireguard_run_action("restart");' in wireguard_restart_compact
assert "start_wireguard()" in rc_source

aliddns_stop_group = c_function_body(services_source, "stop_services_internal(int stopall, int stop_usb_printer)")
assert "stop_aliddns()" in aliddns_stop_group
assert aliddns_stop_group.index("stop_smartdns()") < aliddns_stop_group.index("stop_aliddns()")
assert aliddns_stop_group.index("stop_aliddns()") < aliddns_stop_group.index("stop_ttyd()")
assert "firmware_update_snapshot_aliddns_service(snapshot)" in firmware_snapshot
assert "firmware_update_restore_aliddns_service(snapshot)" in firmware_restore
assert 'system("/usr/bin/aliddns.sh status")' in rc_source
assert "start_aliddns()" in rc_source
aliddns_start = c_function_body(services_source, "start_aliddns(void)")
assert "int start_aliddns(void);" in rc_header
assert "service_enabled_mode_status(" in aliddns_start
assert '"aliddns_enable"' in aliddns_start
assert "return config_status;" in aliddns_start
assert "if (aliddns_mode != 1)" in aliddns_start
aliddns_start_compact = "".join(aliddns_start.split())
assert 'returnaliddns_run_action("start");' in aliddns_start_compact
assert 'eval("/usr/bin/aliddns.sh","start")' not in aliddns_start
aliddns_action = c_function_body(
    services_source, "aliddns_run_action(const char *action)"
)
aliddns_action_compact = "".join(aliddns_action.split())
aliddns_launch = 'launch_status=eval("/usr/bin/aliddns.sh",action);'
aliddns_normalize = "failure_errno=rc_service_eval_failure_errno(launch_status,launch_errno);"
aliddns_restore_errno = "errno=failure_errno;returnfailure_errno;"
assert aliddns_launch in aliddns_action_compact
assert "errno=0;" in aliddns_action_compact
assert "launch_errno=errno;" in aliddns_action_compact
assert aliddns_normalize in aliddns_action_compact
assert aliddns_restore_errno in aliddns_action_compact
assert aliddns_action_compact.index("errno=0;") < aliddns_action_compact.index(aliddns_launch)
assert aliddns_action_compact.index(aliddns_launch) < aliddns_action_compact.index("launch_errno=errno;")
assert aliddns_action_compact.index("launch_errno=errno;") < aliddns_action_compact.index(aliddns_normalize)
assert aliddns_action_compact.index(aliddns_normalize) < aliddns_action_compact.index(aliddns_restore_errno)
assert 'returnaliddns_run_action("stop");' in "".join(
    c_function_body(services_source, "stop_aliddns(void)").split()
)
assert 'returnaliddns_run_action("restart");' in "".join(
    c_function_body(services_source, "restart_aliddns(void)").split()
)
aliddns_restore_start = c_function_body(
    rc_source, "firmware_update_start_aliddns(void)"
)
aliddns_restore_compact = "".join(aliddns_restore_start.split())
assert "start_status=start_aliddns();" in aliddns_restore_compact
assert "start_errno=errno;" in aliddns_restore_compact
assert "firmware_update_service_restore_postcondition_status(" in aliddns_restore_compact
assert aliddns_restore_compact.index("start_status=start_aliddns();") < aliddns_restore_compact.index("presence=firmware_update_aliddns_process_presence(&scan_error);")
assert aliddns_restore_compact.index("presence=firmware_update_aliddns_process_presence(&scan_error);") < aliddns_restore_compact.index("firmware_update_service_restore_postcondition_status(")
assert "errno=start_errno>0?start_errno:EIO;" in aliddns_restore_compact

aldriver_start = c_function_body(services_source, "start_aldriver(void)")
assert "service_enabled_mode_status(" in aldriver_start
assert '"aliyundrive_enable"' in aldriver_start
assert 'services_protected_listener_start_status("AliyunDrive WebDAV")' in aldriver_start
aldriver_compact = "".join(aldriver_start.split())
aldriver_selector = aldriver_compact.index(
    'config_status=service_enabled_mode_status("AliyunDriveWebDAV","aliyundrive_enable",&aldriver_enable);'
)
aldriver_config_check = aldriver_compact.index("if(config_status!=0)returnconfig_status;", aldriver_selector)
aldriver_disabled = aldriver_compact.index("if(aldriver_enable!=1)return0;", aldriver_config_check)
aldriver_listener = aldriver_compact.index(
    'config_status=services_protected_listener_start_status("AliyunDriveWebDAV");',
    aldriver_disabled,
)
aldriver_listener_check = aldriver_compact.index("if(config_status!=0)returnconfig_status;", aldriver_listener)
aldriver_action = aldriver_compact.index(
    'returnservices_eval_script_action_status("AliyunDriveWebDAV","/usr/bin/aliyundrive-webdav.sh","start");',
    aldriver_listener_check,
)
assert aldriver_selector < aldriver_config_check < aldriver_disabled < aldriver_listener < aldriver_listener_check < aldriver_action
assert "eval(" not in aldriver_start

sqm_stop_group = c_function_body(services_source, "stop_services_internal(int stopall, int stop_usb_printer)")
assert sqm_stop_group.index("stop_ddnsto()") < sqm_stop_group.index("stop_sqm()")
assert sqm_stop_group.index("stop_sqm()") < sqm_stop_group.index("stop_aldriver()")
assert "firmware_update_snapshot_sqm_service(snapshot)" in firmware_snapshot
assert "firmware_update_restore_sqm_service(snapshot)" in firmware_restore
sqm_action = c_function_body(services_source, "sqm_run_action(const char *action)")
sqm_action_compact = "".join(sqm_action.split())
sqm_launch = 'launch_status=eval("/usr/lib/sqm/run.sh",action);'
sqm_normalize = "failure_errno=rc_service_eval_failure_errno(launch_status,launch_errno);"
sqm_restore = "errno=failure_errno;returnfailure_errno;"
assert "errno=0;" in sqm_action_compact
assert sqm_launch in sqm_action_compact
assert "launch_errno=errno;" in sqm_action_compact
assert "if(launch_status==0)return0;" in sqm_action_compact
assert sqm_normalize in sqm_action_compact
assert sqm_restore in sqm_action_compact
assert sqm_action_compact.index("errno=0;") < sqm_action_compact.index(sqm_launch)
assert sqm_action_compact.index(sqm_launch) < sqm_action_compact.index("launch_errno=errno;")
assert sqm_action_compact.index("launch_errno=errno;") < sqm_action_compact.index(sqm_normalize)
assert sqm_action_compact.index(sqm_normalize) < sqm_action_compact.index(sqm_restore)
sqm_start = c_function_body(services_source, "start_sqm(void)")
sqm_start_compact = "".join(sqm_start.split())
assert "service_enabled_mode_status(" in sqm_start
assert '"sqm_enable"' in sqm_start
assert "if(config_status!=0)returnconfig_status;" in sqm_start_compact
assert "if(sqm_mode!=1)return0;" in sqm_start_compact
assert 'returnsqm_run_action("start");' in sqm_start_compact
assert 'eval("/usr/lib/sqm/run.sh"' not in sqm_start
sqm_stop = c_function_body(services_source, "stop_sqm(void)")
assert 'returnsqm_run_action("stop");' in "".join(sqm_stop.split())
sqm_restart = c_function_body(services_source, "restart_sqm(void)")
sqm_restart_compact = "".join(sqm_restart.split())
assert "if(config_status!=0)returnconfig_status;" in sqm_restart_compact
assert 'if(sqm_mode!=1)returnstop_sqm();' in sqm_restart_compact
assert 'returnsqm_run_action("restart");' in sqm_restart_compact
assert 'eval("/usr/lib/sqm/run.sh"' not in sqm_stop
assert 'eval("/usr/lib/sqm/run.sh"' not in sqm_restart
assert "stop_auth_eapol();" not in flash
assert "stop_auth_kabinet();" not in flash
assert "stop_8021x_all();" not in flash
assert "int vpn_client_stop_status, vpn_server_stop_status;" in flash
assert "stop_vpn_client_under_lifecycle_lock()" in flash
assert "stop_vpn_server_under_lifecycle_lock()" in flash
assert "stop_vpn_client()" not in flash and "stop_vpn_server()" not in flash
assert "if (vpn_client_stop_status != 0 && stop_status == 0)" in flash
assert "if (vpn_server_stop_status != 0 && stop_status == 0)" in flash
assert "VPN client/server endpoint stop incomplete" in flash
assert "kill_services(svcs, 6, 1)" not in flash
assert '"pppd"' not in flash
assert "upnp_stop_status = stop_upnp();" in flash
assert "if (upnp_stop_status != 0)" in flash
assert "service_stop_status = stop_services_without_usb_printer(0);" in flash
assert "if (upnp_stop_status != 0 || service_stop_status != 0 ||" in flash
assert "vlmcsd_dns_stop_refresh_status != 0)" in flash
assert "MiniUPnPd did not stop" in flash
upnp_stop = flash.index("upnp_stop_status = stop_upnp();")
upnp_errno = flash.index("upnp_stop_status, errno, saved_errno);", upnp_stop)
services_stop = flash.index("service_stop_status = stop_services_without_usb_printer(0);", upnp_stop)
stop_gate = flash.index("if (upnp_stop_status != 0 || service_stop_status != 0 ||", services_stop)
assert upnp_stop < upnp_errno < services_stop < stop_gate
pppoe_stop = flash.index("pppoe_stop_status = set_passthrough_pppoe(0);")
pppoe_gate = flash.index("if (pppoe_stop_status != 0)", pppoe_stop)
assert stop_gate < pppoe_stop < pppoe_gate
assert stop_gate < flash.index("storage_save_time(60)")
assert stop_gate < flash.index('eval("/tmp/mtd_write", "-r", "write", FW_IMG_NAME, FW_MTD_NAME)')
assert flash.index("vpn_server_lifecycle_lock_acquire()") < flash.index("stop_vpn_client_under_lifecycle_lock()")
assert flash.index("stop_vpn_client_under_lifecycle_lock()") < flash.index("stop_vpn_server_under_lifecycle_lock()")
assert flash.index("stop_vpn_server_under_lifecycle_lock()") < flash.rindex("vpn_server_lifecycle_lock_release(lock_fd)")
assert "int script_wait_status, script_errno, script_status;" in flash
script_call = 'script_wait_status = doSystem("%s %d", script_name, 0);'
script_call_at = flash.index(script_call)
script_errno_clear_at = flash.rfind("errno = 0;", 0, script_call_at)
script_errno_capture_at = flash.index("script_errno = errno;", script_call_at)
script_normalize_at = flash.index(
    "script_status = rc_service_system_command_status(",
    script_errno_capture_at,
)
script_failure_gate = flash.index("if (script_status != 0)", script_normalize_at)
assert (
    script_errno_clear_at < script_call_at < script_errno_capture_at
    < script_normalize_at < script_failure_gate
)
assert "custom shutdown script failed (status=%d, wait_status=%d, errno=%d)" in flash
assert script_failure_gate < flash.index("stop_igmpproxy(NULL)")
assert "int script_status = doSystem(" not in flash
assert "int pppoe_stop_status;" in flash
assert "pppoe_stop_status = set_passthrough_pppoe(0);" in flash
assert "if (pppoe_stop_status != 0)" in flash
assert "firmware update aborted: PPPoE relay daemon did not stop" in flash
assert "stop_auth_eapol();" not in flash
assert "stop_auth_kabinet();" not in flash
assert "stop_8021x_all();" not in flash
assert "wpa_cli" not in flash and "wpa_supplicant" not in flash
pppoe_stop_at = flash.index("pppoe_stop_status = set_passthrough_pppoe(0);")
pppoe_gate_at = flash.index("if (pppoe_stop_status != 0)", pppoe_stop_at)
assert stop_gate < pppoe_stop_at < pppoe_gate_at < flash.index(script_call)
assert flash.index(script_call) < flash.index("storage_save_time(60)") < flash.index('eval("/tmp/mtd_write", "-r", "write", FW_IMG_NAME, FW_MTD_NAME)')
assert flash.index("stop_igmpproxy(NULL)") < flash.index("misc_stop_status = stop_misc();")
assert flash.index("misc_stop_status = stop_misc();") < flash.index("storage_save_time(60)") < flash.index("write_storage_to_mtd()")
misc_restore = c_function_body(rc_source, "firmware_update_restore_misc_services(int restore_detect_wan)")
assert '#include <process_inventory.h>' in rc_source
assert 'process_inventory_scan("detect_wan", &snapshot)' in flash
assert "if (presence == PROCESS_PRESENCE_UNKNOWN)" in flash
assert "restore_detect_wan = (presence == PROCESS_PRESENCE_RUNNING);" in flash
assert flash.index('process_inventory_scan("detect_wan", &snapshot)') < flash.index("vpn_server_lifecycle_lock_acquire()")
assert "if (restore_detect_wan)" in misc_restore
assert "start_detect_wan_if_absent();" in misc_restore
assert "firmware update abort could not restore WAN gateway ARP checker" in misc_restore
wan_restore = c_function_body(wan_source, "start_detect_wan_if_absent(void)")
assert 'process_inventory_scan("detect_wan", &snapshot)' in wan_restore
assert "process_presence_start_action_for_state(presence)" in wan_restore
assert "PROCESS_PRESENCE_START_NEW" in wan_restore
assert "start_detect_wan_with_readiness();" in wan_restore
assert "process_presence_start_status_for_action(" in wan_restore
assert "int start_detect_wan_if_absent(void);" in rc_header
assert "watchdog_status = start_watchdog();" in misc_restore
assert "button_status = start_gpio_btn();" in misc_restore
assert "errno = saved_errno;" in misc_restore
assert "firmware update abort could not restore watchdog" in misc_restore
assert "firmware update abort could not restore GPIO button daemon" in misc_restore
assert "firmware update abort could not restore SkipDBv2" in misc_restore
assert misc_restore.index("watchdog_status = start_watchdog();") < misc_restore.index("button_status = start_gpio_btn();")
assert flash.count("firmware_update_restore_misc_services(restore_detect_wan);") == 4
misc_stop_failure = c_function_body(flash, "if (misc_stop_status != 0)")
assert "firmware_update_restore_misc_services(restore_detect_wan);" in misc_stop_failure
assert "errno = misc_stop_errno;" in misc_stop_failure
assert 'flash_status = eval("/tmp/mtd_write", "-r", "write", FW_IMG_NAME, FW_MTD_NAME);' in flash
flash_write_failure = c_function_body(flash, "if (flash_status != 0)")
assert "int flash_errno = errno ? errno : EIO;" in flash_write_failure
assert "firmware_update_restore_misc_services(restore_detect_wan);" in flash_write_failure
assert "errno = flash_errno;" in flash_write_failure
assert "return -1;" in flash_write_failure
assert "return 0;" in flash
syslog_restart = rc_source.split("RCN_RESTART_SYSLOG) == 0)", 1)[1].split("RCN_RESTART_WDG)", 1)[0]
time_restart = rc_source.split("RCN_RESTART_TIME) == 0)", 1)[1].split("RCN_RESTART_SYSCTL)", 1)[0]
assert "return kill_services(svcs, 3, 1);" in logger_stop
assert "int stop_logger(void);" in rc_header
assert "void stop_logger(void);" not in rc_header
assert "logger_stop_status = stop_logger();" in shutdown
assert "logger_stop_status == 0" in shutdown
assert shutdown.count("stop_logger();") == 1
assert "int shutdown_script_status = 0;" in shutdown
assert "int shutdown_script_errno = 0, shutdown_script_wait_status = 0;" in shutdown
shutdown_call = 'shutdown_script_wait_status = doSystem("%s %d", script_name, level);'
shutdown_call_at = shutdown.index(shutdown_call)
shutdown_errno_clear_at = shutdown.rfind("errno = 0;", 0, shutdown_call_at)
shutdown_errno_capture_at = shutdown.index("shutdown_script_errno = errno;", shutdown_call_at)
shutdown_normalize_at = shutdown.index(
    "shutdown_script_status = rc_service_system_command_status(",
    shutdown_errno_capture_at,
)
shutdown_log_at = shutdown.index(
    "custom shutdown script failed (status=%d, wait_status=%d, errno=%d)",
    shutdown_normalize_at,
)
assert (
    shutdown_errno_clear_at < shutdown_call_at < shutdown_errno_capture_at
    < shutdown_normalize_at < shutdown_log_at
)
assert "shutdown_script_wait_status, shutdown_script_errno);" in shutdown[shutdown_normalize_at:]
assert "if (shutdown_script_status != 0)" in shutdown
assert "shutdown_script_status == 0" in shutdown
assert 'shutdown_script_status = doSystem("%s %d", script_name, level);' not in shutdown
assert shutdown.count('doSystem("%s %d", script_name, level);') == 1
assert shutdown_call_at < shutdown.index("safe_remove_all_stor_devices(")
assert shutdown_call_at < shutdown.index("storage_remove_status == 0")
assert shutdown.index("logger_stop_status = stop_logger();") < shutdown.index("storage_remove_status == 0")
assert shutdown.index("storage_remove_status == 0") < shutdown.index("write_storage_to_mtd()")
assert "logger_stop_status != 0" in syslog_restart
assert syslog_restart.index("logger_stop_status != 0") < syslog_restart.index("start_logger(0)")
assert "action_result = -1;" in syslog_restart
assert "logger_stop_status == 0 && start_logger(0) != 0" in time_restart
assert "logger_stop_status != 0" in time_restart


klogd_start = c_function_body(services_source, "start_klogd_unlocked(void)")
assert 'optional_daemon_start_status("klogd", "klogd")' in klogd_start
assert "already_running = (start_status > 0);" in klogd_start
assert "if (start_status > 0)" not in klogd_start
assert "if (!already_running)" in klogd_start
assert 'eval("/sbin/klogd")' in klogd_start
assert klogd_start.index("if (!already_running)") < klogd_start.index('eval("/sbin/klogd")')
assert klogd_start.index('eval("/sbin/klogd")') < klogd_start.index("service_start_probe_wait(")
assert klogd_start.index("service_start_probe_wait(") < klogd_start.index("optional_daemon_presence(")
assert "existing klogd did not remain running during readiness probe" in klogd_start
assert "if (already_running)" in klogd_start
assert "process_presence_start_postcondition(start_status, process_state)" in klogd_start
assert "process_presence_start_retryable_unknown(process_state, start_errno)" in klogd_start
assert "return 0;" not in klogd_start[:klogd_start.index("service_start_probe_wait(")]

logger_policy = (root / "trunk/user/rc/src/logger_start_policy.h").read_text()
logger_test = (root / "trunk/user/rc/src/tests/logger_start_policy.c").read_text()
logger_start = services_source.split("int\nstart_logger(int showinfo)", 1)[1].split("\n}\n", 1)[0]
syslogd_start = services_source.split("static int\nstart_syslogd_unlocked(void)", 1)[1].split("\nstatic int\nstart_klogd_unlocked(void)", 1)[0]
assert '#include "logger_start_policy.h"' in services_source
assert "syslog_status = start_syslogd_unlocked();" in logger_start
assert "klog_status = start_klogd_unlocked();" in logger_start
assert logger_start.index("syslog_status = start_syslogd_unlocked();") < logger_start.index("klog_status = start_klogd_unlocked();")
assert "nvram_transaction_begin(&log_transaction)" in syslogd_start
assert 'nvram_transaction_get(&log_transaction, "log_ipaddr", &nvram_value)' in syslogd_start
assert 'nvram_transaction_get(&log_transaction, "log_port", &nvram_value)' in syslogd_start
assert "rc_logger_nvram_address_status(" in syslogd_start
assert "rc_logger_nvram_port_status(" in syslogd_start
assert "test_syslog_timezone_status_is_propagated" in logger_test
assert "timezone_status = setenv_tz();" in syslogd_start
assert "syslog_config_status = rc_logger_syslog_config_status(" in syslogd_start
assert "remote_config_status, timezone_status" in syslogd_start
assert "return syslog_config_status;" in syslogd_start
assert "return remote_config_status;" not in syslogd_start
assert syslogd_start.index("timezone_status = setenv_tz();") < syslogd_start.index("_eval(syslogd_argv")
assert syslogd_start.index("process_presence_start_postcondition") < syslogd_start.index("return syslog_config_status;")
assert "nvram_transaction_end(&log_transaction);" in syslogd_start
assert syslogd_start.index('"log_ipaddr"') < syslogd_start.index('"log_port"')
assert syslogd_start.index("nvram_transaction_end(&log_transaction);") < syslogd_start.index("_eval(syslogd_argv")
assert "if (remote_config_status != 0)" in syslogd_start
assert "log_ipaddr[0] = '\\0';" in syslogd_start
assert "return remote_config_status;" not in syslogd_start
assert "process_presence_start_retryable_unknown(process_state, start_errno)" in syslogd_start
assert 'logmessage(LOGNAME, "cannot verify syslogd startup (errno=%d)",' in syslogd_start
assert "start_errno);" in syslogd_start[syslogd_start.index("cannot verify syslogd startup"): ]
assert 'logmessage(LOGNAME, "cannot verify klogd startup (errno=%d)",' in klogd_start
assert "start_errno);" in klogd_start[klogd_start.index("cannot verify klogd startup"): ]
klogd_unknown_log = klogd_start.index(
    'logmessage(LOGNAME, "cannot verify klogd startup (errno=%d)"'
)
klogd_unknown_restore = klogd_start.index(
    "rc_service_lifecycle_restore_errno(start_errno);", klogd_unknown_log
)
klogd_unknown_return = klogd_start.index(
    "if (already_running)", klogd_unknown_restore
)
assert klogd_unknown_log < klogd_unknown_restore < klogd_unknown_return

klogd_timeout_log = klogd_start.index(
    '"existing klogd did not remain running during readiness probe"'
)
klogd_timeout_restore = klogd_start.index(
    "rc_service_lifecycle_restore_errno(ETIMEDOUT);", klogd_timeout_log
)
klogd_timeout_return = klogd_start.index(
    "return ETIMEDOUT;", klogd_timeout_restore
)
assert klogd_timeout_log < klogd_timeout_restore < klogd_timeout_return
klogd_launch_timeout_log = klogd_start.index(
    '"klogd did not remain running after launch"'
)
klogd_launch_timeout_restore = klogd_start.index(
    "rc_service_lifecycle_restore_errno(ETIMEDOUT);",
    klogd_launch_timeout_log,
)
klogd_launch_timeout_rollback = klogd_start.index(
    'optional_daemon_rollback_failed_start("klogd", -1, ETIMEDOUT)',
    klogd_launch_timeout_restore,
)
assert klogd_launch_timeout_log < klogd_launch_timeout_restore < klogd_launch_timeout_rollback
syslogd_launch_call = "start_status = _eval(syslogd_argv, NULL, 0, NULL);"
syslogd_launch_at = syslogd_start.index(syslogd_launch_call)
syslogd_errno_at = syslogd_start.index(
    "start_errno = rc_service_eval_failure_errno(start_status, errno);",
    syslogd_launch_at,
)
syslogd_restore_at = syslogd_start.index("errno = start_errno;", syslogd_errno_at)
syslogd_log_at = syslogd_start.index(
    '"syslogd launcher failed (status=%d, errno=%d)"',
    syslogd_restore_at,
)
syslogd_rollback_at = syslogd_start.index(
    'optional_daemon_rollback_failed_start("syslogd", start_status, start_errno)',
    syslogd_log_at,
)
assert (
    syslogd_launch_at < syslogd_errno_at < syslogd_restore_at
    < syslogd_log_at < syslogd_rollback_at
)
assert "start_status, start_errno);" in syslogd_start[syslogd_log_at:syslogd_rollback_at]
klogd_start = c_function_body(services_source, "start_klogd_unlocked(void)")
klogd_call = 'start_status = eval("/sbin/klogd");'
klogd_call_at = klogd_start.index(klogd_call)
klogd_errno_at = klogd_start.index("start_errno = rc_service_eval_failure_errno(start_status, errno);", klogd_call_at)
klogd_log_at = klogd_start.index(
    '"klogd launcher failed (status=%d, errno=%d)"',
    klogd_errno_at,
)
assert klogd_call_at < klogd_errno_at < klogd_log_at
assert "start_status, start_errno);" in klogd_start[klogd_log_at:]
assert syslogd_start.index("process_presence_start_postcondition") < syslogd_start.index("return syslog_config_status;")
assert 'nvram_safe_get("log_ipaddr")' not in syslogd_start
assert 'nvram_safe_get_int("log_port"' not in syslogd_start
assert 'logmessage(LOGNAME, "syslogd startup/configuration incomplete (status=%d)", syslog_status);' in logger_start
assert 'logmessage(LOGNAME, "klogd startup failed (status=%d)", klog_status);' in logger_start
logger_start_compact = "".join(logger_start.split())
assert "errno=0;syslog_status=start_syslogd_unlocked();syslog_errno=errno;" in logger_start_compact
assert "errno=0;settle_status=service_wait_microseconds(300000U);settle_errno=errno;" in logger_start_compact
assert "errno=0;klog_status=start_klogd_unlocked();klog_errno=errno;" in logger_start_compact
assert ("status=rc_logger_start_status_with_errno(syslog_status,syslog_errno,"
        "settle_status,settle_errno,klog_status,klog_errno,&status_errno);") in logger_start_compact
assert "if(status!=0)errno=status_errno;" in logger_start_compact
assert 'logger_lifecycle_lock_finish(lock_fd, status, "start logger")' in logger_start
assert "service_wait_microseconds(300000U)" in logger_start
assert "usleep(300000)" not in logger_start
assert "settle_status = settle_errno > 0 ? settle_errno : EIO;" in logger_start
assert "rc_logger_start_status_with_wait" in logger_policy
assert "rc_logger_start_status_with_errno" in logger_policy
assert "rc_logger_start_status_with_errno" in logger_test
assert "rc_logger_nvram_address_status" in logger_policy
assert "rc_logger_nvram_port_status" in logger_policy
assert "return 0;" not in logger_start
assert "return syslog_status != 0 ? syslog_status : klog_status;" in logger_policy
for contract in (
    "rc_logger_start_status(0, 0) == 0",
    "rc_logger_start_status(17, 0) == 17",
    "rc_logger_start_status(0, 23) == 23",
    "rc_logger_start_status(17, 23) == 17",
    "rc_logger_start_status(-1, 0) == -1",
    "rc_logger_start_status(0, -1) == -1",
    'rc_logger_nvram_address_status(-1, EACCES, "ignored"',
    'rc_logger_nvram_port_status(-1, EIO, "1514"',
):
    assert contract in logger_test
assert '"trunk/user/rc/src/logger_start_policy.h"' in process_workflow
assert '"trunk/user/rc/src/tests/logger_start_policy.c"' in process_workflow
assert '"trunk/user/rc/src/logger_start_policy.h"' in xy_workflow
assert '"trunk/user/rc/src/tests/logger_start_policy.c"' in xy_workflow
assert "Compile and run RC logger startup result policy regression" in process_workflow

# Both boot logger-start branches may receive the raw -1/errno contract from
# start_logger()/logger_lifecycle_lock_finish(). Normalize it at the PID 1
# boundary before later startup work can overwrite the thread-local errno.
init_router_body = c_function_body(rc_source, "init_router(void)")
init_router_compact = "".join(init_router_body.split())
logger_start_errno_capture = (
    "errno=0;logger_start_status=start_logger(1);logger_start_errno=errno;"
    "boot_services_status=rc_service_start_status_with_errno("
    "boot_services_status,logger_start_status,logger_start_errno);"
)
assert init_router_compact.count(logger_start_errno_capture) == 2, (
    "both immediate and deferred logger starts must preserve their first errno"
)
logger_lifecycle_finish = c_function_body(
    services_source, "logger_lifecycle_lock_finish(int lock_fd, int status, const char *operation)"
)
logger_finish_compact = "".join(logger_lifecycle_finish.split())
assert "if(status==0){status=-1;saved_errno=release_errno;}" in logger_finish_compact
assert "if(status!=0&&saved_errno>0)errno=saved_errno;" in logger_finish_compact
assert "test_pid1_logger_start_errno_reaches_boot_status" in service_status_test
assert "test_pid1_logger_start_errno_reaches_boot_status();" in service_status_test


# start_wan_internal deliberately returns raw -1 only after restoring the
# first captured negative errno. PID 1 must snapshot it before logging and
# normalize it instead of retaining an errno-less -1 in boot_services_status.
wan_start_errno_capture = (
    "errno=0;wan_start_status=start_wan_with_remote_service_status("
    "&wan_remote_service_status);wan_start_errno=errno;"
)
wan_start_errno_normalize = (
    "boot_services_status=rc_service_start_status_with_errno("
    "boot_services_status,wan_start_status,wan_start_errno);"
)
wan_start_errno_diagnostic = (
    'logmessage(LOGNAME,"WANbootstartupincomplete(status=%d)",wan_start_status);'
)
assert init_router_compact.count(wan_start_errno_capture) == 1, (
    "init_router must capture the raw WAN startup errno immediately"
)
assert init_router_compact.count(wan_start_errno_normalize) == 1, (
    "init_router must normalize the WAN startup status with its saved errno"
)
wan_capture_at = init_router_compact.index(wan_start_errno_capture)
wan_diagnostic_at = init_router_compact.index(wan_start_errno_diagnostic, wan_capture_at)
wan_normalize_at = init_router_compact.index(wan_start_errno_normalize, wan_diagnostic_at)
assert wan_capture_at < wan_diagnostic_at < wan_normalize_at, (
    "WAN errno must be captured before diagnostics and consumed by boot status aggregation"
)
wan_internal_start = c_function_body(
    wan_source, "start_wan_internal(int *remote_service_status_out)"
)
wan_internal_compact = "".join(wan_internal_start.split())
assert (
    "if(wan_start_status<0&&wan_start_failure_errno>0)"
    "rc_service_lifecycle_restore_errno(wan_start_failure_errno);"
    "returnwan_start_status;"
) in wan_internal_compact, (
    "start_wan_internal must restore its first negative errno before returning"
)
wan_public_start = c_function_body(
    wan_source, "start_wan_with_remote_service_status(int *remote_service_status_out)"
)
assert "returnstart_wan_internal(remote_service_status_out);" in "".join(wan_public_start.split())
assert "test_pid1_wan_start_errno_reaches_boot_status" in service_status_test
assert "test_pid1_wan_start_errno_reaches_boot_status();" in service_status_test

print("RC logger and WAN startup status propagation and regression integration: PASS")


net_wan = (root / "trunk/user/rc/src/net_wan.c").read_text()
viptv_stop_declaration = (
    "static int\nstop_udhcpc_viptv_on_interface(const char *ifname);"
)
viptv_stop_definition = (
    "static int\nstop_udhcpc_viptv_on_interface(const char *ifname)\n{"
)
viptv_stop_callback = c_function_body(
    net_wan, "wan_viptv_dynamic_stop_callback(void *opaque)"
)
viptv_stop_declaration_at = net_wan.index(viptv_stop_declaration)
viptv_stop_callback_at = net_wan.index(
    "wan_viptv_dynamic_stop_callback(void *opaque)"
)
viptv_stop_definition_at = net_wan.index(viptv_stop_definition)
assert (
    viptv_stop_declaration_at
    < viptv_stop_callback_at
    < viptv_stop_definition_at
), "VIPTV DHCP stop helper must be declared before its callback and defined once"
assert viptv_stop_callback.count(
    "return stop_udhcpc_viptv_on_interface(context->ifname);"
) == 1
wan_stop = c_function_body(net_wan, "stop_wan_locked(void)")
net_wan_dhcp = net_wan
net_lan_dhcp = (root / "trunk/user/rc/src/net_lan.c").read_text()
lan_bound = c_function_body(
    net_lan_dhcp, "udhcpc_lan_bound(char *lan_ifname, int is_renew)"
)
lan_bound_iappd_call = 'iappd_wait_status = system("/usr/bin/iappd.sh restart");'
lan_bound_iappd_at = lan_bound.index(lan_bound_iappd_call)
lan_bound_iappd_clear = lan_bound.rfind("errno = 0;", 0, lan_bound_iappd_at)
lan_bound_iappd_capture = lan_bound.index("iappd_errno = errno;", lan_bound_iappd_at)
lan_bound_iappd_normalize = lan_bound.index(
    "iappd_status = rc_service_system_command_status(",
    lan_bound_iappd_capture,
)
lan_bound_iappd_log = lan_bound.index(
    "IAPP daemon restart after lease update failed on %s (status=%d, wait_status=%d, errno=%d)",
    lan_bound_iappd_normalize,
)
assert (
    lan_bound_iappd_clear < lan_bound_iappd_at
    < lan_bound_iappd_capture < lan_bound_iappd_normalize
    < lan_bound_iappd_log
)
assert (
    "iappd_status = rc_service_start_status_with_errno(" not in lan_bound
    and "iappd_status = system(" not in lan_bound
)
# The DHCP lease has already been committed to kernel/NVRAM. Do not return
# the ancillary IAPPD restart failure and desynchronize BusyBox's lease.
assert "return lan_dhcp_bound_callback_status(0, hosts_status);" in lan_bound
wan_dhcp_stop = net_wan_dhcp.split("static int\nstop_udhcpc_pidfile", 1)[1].split("\nint renew_udhcpc_wan", 1)[0]
lan_stop = net_lan_dhcp.split(
    "static int\nstop_lan_with_teardown_state(int is_ap_mode, int *interface_teardown_started)", 1
)[1].split("\nint\nstop_lan(int is_ap_mode)", 1)[0]
lan_public_stop = c_function_body(net_lan_dhcp, "stop_lan(int is_ap_mode)")
assert "stop_lan_with_teardown_state(is_ap_mode, NULL)" in lan_public_stop
assert "*interface_teardown_started = 0;" in lan_stop
assert "if (ap_dhcp_stop_status == 0 && interface_teardown_started)" in lan_stop
assert "*interface_teardown_started = 1;" in lan_stop
lan_restart = net_lan_dhcp.split("int\nfull_restart_lan(void)", 1)[1]
wan_stop_compact = "".join(wan_dhcp_stop.split())
wan_dhcp_release = 'signal_services_with_pidfiles_argv2(pidfiles,"udhcpc",expected_ifname,SIGUSR2)'
wan_dhcp_noforce_stop = 'kill_services_with_pidfiles_argv2(NULL,pidfiles,"udhcpc",expected_ifname,0,30,0)'
assert wan_dhcp_release in wan_stop_compact
assert wan_dhcp_noforce_stop in wan_stop_compact
assert "process_pidfile_signal(" not in wan_dhcp_stop
assert "signal_services_with_pidfiles(" not in wan_dhcp_stop
assert "kill_services_with_pidfiles(" not in wan_dhcp_stop
wan_signal_helper = c_function_body(net_wan_dhcp, "signal_udhcpc_wan(")
wan_signal_compact = "".join(wan_signal_helper.split())
assert "wan_udhcpc_read_expected_ifname(unit,wan_ifname)" in wan_signal_compact
assert 'signal_services_with_pidfiles_argv2(pidfiles,"udhcpc",wan_ifname,signal_number)' in wan_signal_compact
assert "signal_number!=SIGUSR1&&signal_number!=SIGUSR2" in wan_signal_compact
wan_renew = c_function_body(net_wan_dhcp, "int renew_udhcpc_wan(int unit)")
wan_release = c_function_body(net_wan_dhcp, "int release_udhcpc_wan(int unit)")
assert "signal_udhcpc_wan(unit,SIGUSR1)" in "".join(wan_renew.split())
assert "signal_udhcpc_wan(unit,SIGUSR2)" in "".join(wan_release.split())
wan_stop_compact = "".join(wan_dhcp_stop.split())
wan_identity_log = wan_stop_compact.index(
    "refusingDHCPclientstopfor%son%s:PIDidentityisunknown(errno=%d)"
)
wan_identity_restore = wan_stop_compact.index(
    "rc_service_lifecycle_restore_errno(signal_errno);", wan_identity_log
)
wan_identity_return = wan_stop_compact.index("return-1;", wan_identity_restore)
assert wan_identity_log < wan_identity_restore < wan_identity_return
wan_wait_log = wan_stop_compact.index(
    "refusingDHCPclientstopfor%son%s:deconfiggracewaitfailed(status=%d)"
)
wan_wait_restore = wan_stop_compact.index(
    "rc_service_lifecycle_restore_errno(status);", wan_wait_log
)
wan_wait_return = wan_stop_compact.index("returnstatus;", wan_wait_restore)
assert wan_wait_log < wan_wait_restore < wan_wait_return
assert "kill_pidfile(" not in net_wan_dhcp[net_wan_dhcp.index("static int\nstop_udhcpc_pidfile"):]
lan_dhcp_noforce_stop = 'kill_services_with_pidfiles_argv2(NULL, pidfiles, "udhcpc", IFNAME_BR, 0, 30, 0)'
lan_daemon_stop = "kill_services(svcs, 3, 1)"
assert "ap_dhcp_stop_status = stop_udhcpc_lan();" in lan_stop
assert lan_daemon_stop in lan_stop
assert "pause_status = notify_pause_detect_internet();" in lan_stop
lan_pause_call = lan_stop.index("pause_status = notify_pause_detect_internet();")
lan_pause_failure = lan_stop.index("if (pause_status != 0)", lan_pause_call)
lan_pause_return = lan_stop.index("return pause_status;", lan_pause_failure)
lan_dhcp_stop_call = lan_stop.index("ap_dhcp_stop_status = stop_udhcpc_lan();")
assert lan_pause_call < lan_pause_failure < lan_pause_return < lan_dhcp_stop_call
assert lan_stop.index("ap_dhcp_stop_status = stop_udhcpc_lan();") < lan_stop.index(lan_daemon_stop)
lan_pidfile_stop = net_lan_dhcp.split("stop_udhcpc_lan(void)", 1)[1].split("\n}", 1)[0]
lan_pidfile_stop_compact = "".join(lan_pidfile_stop.split())
lan_dhcp_noforce_stop_compact = "".join(lan_dhcp_noforce_stop.split())
assert '"/var/run/udhcpc_lan.pid"' in lan_pidfile_stop
assert 'signal_services_with_pidfiles_argv2(pidfiles,"udhcpc",IFNAME_BR,SIGUSR2)' in lan_pidfile_stop_compact
assert lan_dhcp_noforce_stop_compact in lan_pidfile_stop_compact
assert "process_pidfile_signal(" not in lan_pidfile_stop
assert "signal_services_with_pidfiles(" not in lan_pidfile_stop
assert "kill_services_with_pidfiles(" not in lan_pidfile_stop
assert "signal_errno != ENOENT && signal_errno != ESRCH" not in lan_pidfile_stop
assert "interface-scoped PID identity is unknown" in lan_pidfile_stop
lan_abort = lan_stop.index("if (status != 0)")
lan_resume = lan_stop.index("notify_run_detect_internet(2)", lan_abort)
lan_return = lan_stop.index("return status;", lan_resume)
lan_bridge_down = lan_stop.index("ifconfig(IFNAME_BR, 0, NULL, NULL);")
assert lan_abort < lan_resume < lan_return < lan_bridge_down
assert "lan_status = stop_lan_with_teardown_state(" in lan_restart
assert "lan_restart_router_interface_restore_required(" in lan_restart
assert "if (lan_status != 0)" in lan_restart
assert "LAN restart aborted" in lan_restart

lan_restart_body = c_function_body(net_lan_dhcp, "full_restart_lan(void)")
iappd_system = 'iappd_restart_wait_status = system("/usr/bin/iappd.sh restart");'
iappd_call_at = lan_restart_body.index(iappd_system)
iappd_errno_clear = lan_restart_body.rfind("errno = 0;", 0, iappd_call_at)
iappd_errno_capture = "iappd_restart_errno = errno;"
iappd_normalize_call = (
    "iappd_restart_status = rc_service_system_command_status("
)
iappd_record = (
    'lan_restart_record_status(&restart_status, "restart IAPP daemon",'
)
iappd_errno_at = lan_restart_body.index(iappd_errno_capture, iappd_call_at)
iappd_normalize_at = lan_restart_body.index(
    iappd_normalize_call, iappd_errno_at
)
iappd_normalize_end = lan_restart_body.index(";", iappd_normalize_at)
iappd_normalize_compact = "".join(
    lan_restart_body[iappd_normalize_at:iappd_normalize_end + 1].split()
)
assert iappd_normalize_compact == (
    "iappd_restart_status=rc_service_system_command_status("
    "iappd_restart_wait_status,iappd_restart_errno);"
)
iappd_log = (
    '"IAPP daemon restart after LAN restart failed (status=%d, wait_status=%d, errno=%d)"'
)
iappd_log_at = lan_restart_body.index(iappd_log, iappd_normalize_end)
iappd_record_at = lan_restart_body.index(iappd_record, iappd_log_at)
assert (
    0 <= iappd_errno_clear < iappd_call_at < iappd_errno_at
    < iappd_normalize_at < iappd_log_at < iappd_record_at
)
assert 'system("/usr/bin/iappd.sh restart")' not in lan_restart_body[iappd_record_at:]
man_deconfig = c_function_body(
    net_wan, "udhcpc_deconfig(char *wan_ifname, int is_zcip)"
)
assert 'rc_wan_nvram_copy_value(' in man_deconfig
assert 'wan_nvram_checked_get_callback, NULL, "wanx_ipaddr"' in man_deconfig
assert 'nvram_safe_get("wanx_ipaddr")' not in man_deconfig
assert "int man_addr_status;" in man_deconfig
assert "conntrack_status = man_addr_status;" in man_deconfig
assert "cannot read MAN old address for conntrack cleanup" in man_deconfig
man_deconfig_compact = "".join(man_deconfig.split())
assert (
    "route_status_accumulate(route_status_accumulate("
    "route_status_accumulate(proto_status,interface_status),conntrack_status),cleanup_status)"
) in man_deconfig_compact
print("WAN/LAN udhcpc PID-bound no-force stop and AP teardown-abort integration: PASS")

wan_start = c_function_body(
    net_wan, "start_wan_internal(int *remote_service_status_out)"
)
wan_up = net_wan.split("wan_up_internal_with_route_status(char *wan_ifname, int unit,", 1)[1].split(
    "\nint\nwan_up(", 1
)[0]
wan_down = c_function_body(
    net_wan, "wan_down_internal(char *wan_ifname, int unit, int is_static,"
)
wan_down_compact = "".join(wan_down.split())
wan_stop = c_function_body(net_wan, "stop_wan_locked(void)")
assert "stop_status = wan_down_internal(man_ifname, unit, 1, 1);" in wan_stop
assert wan_stop.index("stop_status = wan_down_internal(man_ifname, unit, 1, 1);") < wan_stop.index(
    "ifdown_status = wan_teardown_ifdown_interfaces("
)
assert (
    "if(wan_teardown_route_authenticator_stop_allowed("
    "defer_authenticator_stop,auth_status!=0||auth_mode==1)){"
) in wan_down_compact
# Compare source tokens rather than relying on indentation after
# a multiline call's opening parenthesis.
wan_start_compact = "".join(wan_start.split())
assert "auth_status=nvram_status;" in wan_start_compact
wan_auth_mode_guard = (
    "if(nvram_status==0)"
    "auth_status=rc_wan_nvram_auth_mode_status("
    "nvram_status,wan_auth_mode,&wan_auth_mode);"
)
wan_eapol_launch_gate = "if(auth_status==0&&wan_auth_mode>1)"
assert wan_auth_mode_guard in wan_start_compact
assert wan_eapol_launch_gate in wan_start_compact
assert "auth_status=start_auth_eapol(" in wan_start_compact
assert (
    wan_start_compact.index("auth_status=nvram_status;")
    < wan_start_compact.index(wan_auth_mode_guard)
    < wan_start_compact.index(wan_eapol_launch_gate)
    < wan_start_compact.index("auth_status=start_auth_eapol(")
    < wan_start_compact.index("if(auth_status!=0)")
)
wan_eapol_failure = wan_start.split("if (auth_status != 0)", 1)[1].split("/* We are done configuration */", 1)[0]
wan_eapol_compact = "".join(wan_eapol_failure.split())
assert "vlan_result=set_wan_unit_error_status(unit,1);" in wan_eapol_compact
assert "wan_start_status=rc_first_service_start_status(wan_start_status,vlan_result);" in wan_eapol_compact
assert 'ifconfig(wan_ifname, IFUP, "0.0.0.0", NULL)' in wan_eapol_failure
assert "continue;" in wan_eapol_failure
assert wan_start.index("if (auth_status != 0)") < wan_start.index("start_udhcpc_wan(wan_ifname, unit, 0)")
assert "route_status = start_auth_kabinet();" in wan_up
assert "status = route_status_accumulate(status, route_status);" in wan_up
assert "WAN kabinet authentication startup incomplete" in wan_up
assert "route_status = stop_auth_kabinet();" in wan_down
assert "status = route_status_accumulate(status, route_status);" in wan_down
assert "WAN kabinet authentication teardown incomplete" in wan_down
assert "passthrough_status = set_passthrough_pppoe(1);" in wan_start
assert "PPPoE passthrough startup incomplete" in wan_start
assert "stop_status = set_passthrough_pppoe(0);" in wan_stop
assert "refusing WAN interface teardown because PPPoE relay did not stop" in wan_stop
wan_relay_stop = "stop_status = set_passthrough_pppoe(0);"
wan_route_down = "stop_status = wan_down_internal(man_ifname, unit, 1, 1);"
wan_ifdown = "ifdown_status = wan_teardown_ifdown_interfaces("
wan_auth_gate = "if (wan_teardown_authenticator_stop_allowed(ifdown_status))"
wan_eapol_stop = "eapol_stop_status = stop_auth_eapol();"
wan_kabinet_stop = "kabinet_stop_status = stop_auth_kabinet();"
wan_callback_cleanup = "callback_cleanup_status = remove_cb_links("
wan_relay_failure = wan_stop.split(wan_relay_stop, 1)[1].split(
    "if ((proto_status != 0", 1
)[0]
assert "if (stop_status != 0)" in wan_relay_failure
assert "goto abort_resume_detect;" in wan_relay_failure
assert wan_stop.index(wan_relay_stop) < wan_stop.index(wan_route_down)
assert wan_stop.index(wan_route_down) < wan_stop.index(wan_ifdown)
assert wan_stop.index(wan_ifdown) < wan_stop.index(wan_auth_gate)
wan_auth_cleanup = wan_stop.split(wan_auth_gate, 1)[1].split("} else {", 1)[0]
assert wan_eapol_stop in wan_auth_cleanup
assert wan_kabinet_stop in wan_auth_cleanup
assert wan_stop.index(wan_eapol_stop) < wan_stop.index(wan_kabinet_stop)
assert "wan_teardown_wpacli_callback_remove_allowed(" in wan_stop
assert wan_stop.index(wan_kabinet_stop) < wan_stop.index(wan_callback_cleanup)
assert "preserving WAN authentication daemons because WAN interface shutdown is unconfirmed" in wan_stop
assert "wan_down(man_ifname, unit, 1)" not in wan_stop

wan_stop = c_function_body(net_wan, "stop_wan_locked(void)")
usb_modem = (root / "trunk/user/rc/src/usb_modem.c").read_text()
modem_remove = usb_modem.split("int\nsafe_remove_usb_modem(void)", 1)[1].split("\n}\n", 1)[0]
assert '"udhcpc"' not in wan_stop.split("char* svcs_wan[]", 1)[1].split("};", 1)[0]
# Check the interface-scoped DHCP stop path. WAN and IPTV clients are
# RELEASEd first, allowed to run deconfig cleanup, and then stopped by the
# same argv[2] interface identity before unrelated WAN daemons are stopped.
wan_stop_compact = " ".join(wan_stop.split())
wan_dhcp_signal = 'operation_status = signal_services_with_pidfiles_argv2( wan_udhcpc_pidfiles, "udhcpc", man_ifname, SIGUSR2);'
viptv_dhcp_signal = 'operation_status = signal_services_with_pidfiles_argv2( viptv_udhcpc_pidfiles, "udhcpc", viptv_ifname, SIGUSR2);'
wan_dhcp_stop = 'operation_status = kill_services_with_pidfiles_argv2( NULL, wan_udhcpc_pidfiles, "udhcpc", man_ifname, 0, 30, 0);'
viptv_dhcp_stop = 'operation_status = kill_services_with_pidfiles_argv2( NULL, viptv_udhcpc_pidfiles, "udhcpc", viptv_ifname, 0, 30, 0);'
wan_dhcp_grace_wait = "service_wait_microseconds(300000U) != 0"
wan_daemon_stop = "operation_status = kill_services(svcs_wan, 3, 1);"
assert wan_dhcp_signal in wan_stop_compact
assert viptv_dhcp_signal in wan_stop_compact
assert wan_dhcp_stop in wan_stop_compact
assert viptv_dhcp_stop in wan_stop_compact
assert wan_dhcp_grace_wait in wan_stop_compact
assert "signal_services_with_pidfiles(" not in wan_stop_compact
assert "kill_services_with_pidfiles(" not in wan_stop_compact
assert "process_pidfile_signal(" not in wan_stop_compact
assert wan_daemon_stop in wan_stop_compact
assert wan_stop_compact.index(wan_dhcp_signal) < wan_stop_compact.index(viptv_dhcp_signal)
assert wan_stop_compact.index(viptv_dhcp_signal) < wan_stop_compact.index(wan_dhcp_grace_wait)
assert wan_stop_compact.index(wan_dhcp_grace_wait) < wan_stop_compact.index(wan_dhcp_stop)
assert wan_stop_compact.index(wan_dhcp_stop) < wan_stop_compact.index(viptv_dhcp_stop)
assert wan_stop_compact.index(viptv_dhcp_stop) < wan_stop_compact.index(wan_daemon_stop)

wan_pidfile_stop = " ".join(c_function_body(
    net_wan, "stop_udhcpc_pidfile(const char *path, const char *expected_ifname)"
).split())
assert 'signal_services_with_pidfiles_argv2( pidfiles, "udhcpc", expected_ifname, SIGUSR2)' in wan_pidfile_stop
assert 'kill_services_with_pidfiles_argv2( NULL, pidfiles, "udhcpc", expected_ifname, 0, 30, 0)' in wan_pidfile_stop
assert "signal_services_with_pidfiles(" not in wan_pidfile_stop
assert "kill_services_with_pidfiles(" not in wan_pidfile_stop
assert "stop_udhcpc_wan(0)" in modem_remove
assert '"/var/run/ppp-wan0.pid"' in modem_remove
assert "kill_services_with_pidfiles(NULL, pidfiles, \"pppd\", 0, 10, 1)" in modem_remove
assert "set_usb_modem_dev_wan(0, 0)" in modem_remove
assert modem_remove.index("if (stop_status != 0)") < modem_remove.index("set_usb_modem_dev_wan(0, 0)")
print("WAN and USB modem DHCP/PPP identity-bound teardown integration: PASS")

usbnet_stop = usb_modem.split(
    "static int\nstop_wan_usbnet_interface(char *ndis_ifname, int modem_devnum)", 1
)[1].split("\n}\n", 1)[0]
usbnet_stop_compact = " ".join(usbnet_stop.split())
usbnet_hotplug_stop = usb_modem.split(
    "int\nstop_wan_usbnet(void)", 1
)[1].split("\n}\n", 1)[0]
usbnet_identity_stop = usb_modem.split(
    "int\nstop_wan_usbnet_for_identity(const char *expected_ifname, int expected_devnum)", 1
)[1].split("\n}\n", 1)[0]
assert "control_required = 0;" in usbnet_stop_compact
assert "ndis_control_network(ndis_ifname, modem_devnum, 0, &control_required)" in usbnet_stop_compact
assert "modem_ndis_control_failed(control_required, control_status)" in usbnet_stop_compact
assert 'ifdown_status = ifconfig(ndis_ifname, 0, "0.0.0.0", NULL)' in usbnet_stop
assert "ifdown_status != ENODEV" in usbnet_stop
assert 'is_usbnet_has_module(ndis_ifname, "cdc_mbim")' in usbnet_stop
assert "return stop_wan_usbnet_interface(ndis_ifname, modem_devnum);" in usbnet_hotplug_stop
assert "get_interface_flags((char *)expected_ifname)" in usbnet_identity_stop
assert "get_modem_ndis_ifname_for_identity(" in usbnet_identity_stop
assert "return stop_wan_usbnet_interface(ndis_ifname, expected_devnum);" in usbnet_identity_stop
assert "int  safe_remove_usb_modem(void);" in rc_header
assert "int  stop_wan_usbnet(void);" in rc_header

usb_modem_guard = usb_modem.split(
    "static int\nusb_modem_require_no_active_process(const char *process_name)", 1
)[1].split("\n}\n", 1)[0]
assert "process_inventory_scan(process_name, &snapshot)" in usb_modem_guard
assert "scan_error = snapshot.error;" in usb_modem_guard
assert usb_modem_guard.index("scan_error = snapshot.error;") < usb_modem_guard.index(
    "process_snapshot_release(&snapshot);"
)
assert usb_modem_guard.index("process_snapshot_release(&snapshot);") < usb_modem_guard.index(
    "if (presence == PROCESS_PRESENCE_ABSENT)"
)
assert "PROCESS_PRESENCE_RUNNING" in usb_modem_guard
assert "EBUSY" in usb_modem_guard and "scan_error ? scan_error : EIO" in usb_modem_guard

modem_remove = usb_modem.split("int\nsafe_remove_usb_modem(void)", 1)[1].split("\n}\n", 1)[0]
assert 'usb_modem_require_no_active_process("usb_modeswitch")' in modem_remove
assert 'usb_modem_require_no_active_process("eject")' in modem_remove
assert modem_remove.index('usb_modem_require_no_active_process("usb_modeswitch")') < modem_remove.index(
    "stop_udhcpc_wan(0)"
)
assert "killall" not in modem_remove
assert "stop_status = stop_wan_usbnet();" in modem_remove
assert "if (stop_status != 0)" in modem_remove
assert modem_remove.index("return stop_status;") < modem_remove.index("set_usb_modem_dev_wan(0, 0)")
assert "return 0;" in modem_remove

# USB RAS pppd eval() wait statuses are not errno values. Preserve credentials
# cleanup, but return the normalized operation errno to start_wan() callers.
modem_ras_start = c_function_body(usb_modem, "launch_wan_modem_ras(int unit)")
modem_ras_compact = "".join(modem_ras_start.split())
modem_ras_launch = 'launch_status=eval("/usr/sbin/pppd","call",call_file);'
modem_ras_cleanup_gate = "if(!modem_wan_ras_peer_cleanup_required(launch_status))returnlaunch_status;"
modem_ras_normalize = "saved_errno=rc_service_eval_failure_errno(launch_status,errno);"
modem_ras_cleanup = "ppp_options_file_remove(call_path)"
modem_ras_restore = "errno=saved_errno;returnsaved_errno;"
assert modem_ras_launch in modem_ras_compact
assert modem_ras_cleanup_gate in modem_ras_compact
assert modem_ras_normalize in modem_ras_compact
assert modem_ras_cleanup in modem_ras_compact
assert modem_ras_restore in modem_ras_compact
assert modem_ras_compact.index(modem_ras_launch) < modem_ras_compact.index(modem_ras_cleanup_gate)
assert modem_ras_compact.index(modem_ras_cleanup_gate) < modem_ras_compact.index(modem_ras_normalize)
assert modem_ras_compact.index(modem_ras_normalize) < modem_ras_compact.index(modem_ras_cleanup)
assert modem_ras_compact.index(modem_ras_cleanup) < modem_ras_compact.index(modem_ras_restore)

usb_modem_policy = (root / "trunk/user/shared/src/usb_modem_wan_policy.h").read_text()
assert '#include "usb_modem_wan_policy.h"' in netutils_source
assert "usb_modem_wan_devnum_matches_status(" in usb_modem_policy
modem_identity_reader = c_function_body(
    netutils_source,
    "get_usb_modem_dev_wan_status(int unit, int devnum, int *is_selected)"
)
legacy_modem_identity_reader = c_function_body(
    netutils_source, "get_usb_modem_dev_wan(int unit, int devnum)"
)
assert "nvram_get_checked(key, &value)" in modem_identity_reader
assert "usb_modem_wan_devnum_matches_status(" in modem_identity_reader
assert "errno = status;" in modem_identity_reader and "return status;" in modem_identity_reader
assert "get_usb_modem_dev_wan_status(unit, devnum, &is_selected)" in legacy_modem_identity_reader
assert "nvram_get_int(" not in legacy_modem_identity_reader

usb_remove = usb_services.split("int\nsafe_remove_usb_device(int port, const char *dev_name)", 1)[1].split("\n}\n", 1)[0]
assert "storage_hotplug_parse_decimal_token(dev_name, 1, INT_MAX" in usb_remove
assert "if (!has_modem_port)" in usb_remove
assert "modem_identity_status = get_usb_modem_dev_wan_status(" in usb_remove
assert "if (modem_identity_status != 0)" in usb_remove
assert "errno = modem_identity_status;" in usb_remove
assert "if (!is_selected_modem)" in usb_remove
assert "cannot verify selected USB modem identity before eject" in usb_remove
identity_read = usb_remove.index("modem_identity_status = get_usb_modem_dev_wan_status(")
identity_error = usb_remove.index("if (modem_identity_status != 0)", identity_read)
identity_mismatch = usb_remove.index("if (!is_selected_modem)", identity_error)
modem_remove_call = usb_remove.index("modem_remove_status = safe_remove_usb_modem();")
assert identity_read < identity_error < identity_mismatch < modem_remove_call
assert "if (modem_remove_status != 0)" in usb_remove
modem_failure_gate = usb_remove.index("if (modem_remove_status != 0)")
modem_failure_return = usb_remove.index("return -1;", modem_failure_gate)
assert modem_failure_gate < modem_failure_return < usb_remove.index("try_wan_reconnect(0, 0)")
assert "return safe_remove_stor_device(port, port, dev_name, 1);" in usb_remove
assert "return safe_remove_stor_device(1, BOARD_NUM_USB_PORTS, dev_name, 1);" in usb_remove
assert "skipping WAN reconnect after incomplete USB modem removal" in usb_remove
reconnect_call = usb_remove.index("wan_reconnect_status = try_wan_reconnect(0, 0);")
reconnect_gate = usb_remove.index("if (wan_reconnect_status != 0)", reconnect_call)
reconnect_failure_return = usb_remove.index("return -1;", reconnect_gate)
reconnect_success_return = usb_remove.index("return 0;", reconnect_failure_return)
assert usb_remove.rfind("errno = 0;", 0, reconnect_call) > usb_remove.index(
    "modem_remove_status = safe_remove_usb_modem();"
)
reconnect_errno_capture = usb_remove.index(
    "wan_reconnect_errno = wan_reconnect_status > 0 ?",
    reconnect_gate,
)
reconnect_errno_fallback = usb_remove.index(
    ": (errno > 0 ? errno : EIO);", reconnect_errno_capture
)
reconnect_errno_set = usb_remove.index(
    "errno = wan_reconnect_errno;", reconnect_errno_fallback
)
reconnect_log = usb_remove.index(
    "USB modem was removed but WAN reconnect failed",
    reconnect_errno_set,
)
reconnect_errno_restore = usb_remove.index(
    "rc_service_lifecycle_restore_errno(wan_reconnect_errno);",
    reconnect_log,
)
assert (
    reconnect_gate
    < reconnect_errno_capture
    < reconnect_errno_fallback
    < reconnect_errno_set
    < reconnect_log
    < reconnect_errno_restore
    < reconnect_failure_return
)
assert reconnect_call < reconnect_gate < reconnect_failure_return < reconnect_success_return
assert "USB modem was removed but WAN reconnect failed" in usb_remove
wan_reconnect_body = c_function_body(
    net_wan, "try_wan_reconnect(int try_use_modem, long pause_in_seconds)"
)
assert "status = stop_wan();" in wan_reconnect_body
assert "if (status != 0)" in wan_reconnect_body and "return status;" in wan_reconnect_body
assert "int wan_remote_service_status = 0;" in wan_reconnect_body
assert "status = start_wan_with_remote_service_status(\n\t\t&wan_remote_service_status);" in wan_reconnect_body
assert "status = rc_first_service_start_status(detect_link_status, status);" in wan_reconnect_body
wan_reconnect_compact = "".join(wan_reconnect_body.split())
wan_reconnect_call = (
    "status=start_wan_with_remote_service_status(&wan_remote_service_status);"
)
wan_reconnect_errno_capture = "wan_start_errno=errno;"
wan_reconnect_l2tp_merge = (
    "returnmerge_l2tp_server_start_status("
    "status,wan_remote_service_status,wan_start_errno);"
)
assert "int wan_start_errno;" in wan_reconnect_body
assert wan_reconnect_call in wan_reconnect_compact
assert wan_reconnect_errno_capture in wan_reconnect_compact
assert wan_reconnect_l2tp_merge in wan_reconnect_compact
assert (
    wan_reconnect_compact.index(wan_reconnect_call)
    < wan_reconnect_compact.index(wan_reconnect_errno_capture)
    < wan_reconnect_compact.index(wan_reconnect_l2tp_merge)
)

snapshot_stop_pos = wan_stop.index("modem_stop_status = stop_wan_usbnet_for_identity(")
wan_ifdown_pos = wan_stop.index("ifdown_status = wan_teardown_ifdown_interfaces(")
wan_failure_pos = wan_stop.index("stop_status = wan_teardown_first_error_status(")
wan_failure_gate_pos = wan_stop.index("if (stop_status != 0)", wan_failure_pos)
wan_clear_pos = wan_stop.index("stop_status = clear_wan_state_status();")
wan_clear_failure_pos = wan_stop.index("if (stop_status != 0)", wan_clear_pos)
wan_stop_compact = "".join(wan_stop.split())
assert snapshot_stop_pos < wan_ifdown_pos < wan_failure_pos < wan_failure_gate_pos < wan_clear_pos < wan_clear_failure_pos
assert "usbnet_ifname = NULL;" in wan_stop
assert "wan_teardown_ifdown_interfaces(man_ifname,IFNAME_WAN,NULL," in wan_stop_compact
assert "ifdown_status=rc_first_service_start_status(ifdown_status,modem_stop_status);" in wan_stop_compact
assert "stop_status, proto_status, ifdown_status, callback_cleanup_status" in wan_stop[wan_failure_pos:wan_failure_gate_pos]
assert wan_clear_failure_pos < wan_stop.index("control_wan_led_isp_state(0, 0);", wan_clear_failure_pos)
assert "callback_cleanup_status = remove_cb_links(" in wan_stop
assert "goto abort_resume_detect;" in wan_stop[wan_failure_pos:]
assert "goto abort_resume_detect;" in wan_stop[wan_clear_failure_pos:]
print("USB modem stop-result propagation and WAN restart gate: PASS")


lan_stop_transaction = net_lan_dhcp.split("static int\nstop_lan_with_teardown_state(int is_ap_mode, int *interface_teardown_started)", 1)[1].split("\nint\nstop_lan(int is_ap_mode)", 1)[0]
lan_pause = lan_stop_transaction.index("notify_pause_detect_internet()")
lan_preflight = lan_stop_transaction.index("ap_dhcp_stop_status = stop_udhcpc_lan();")
lan_preflight_failure = lan_stop_transaction.index("if (status != 0)", lan_preflight)
lan_preflight_resume = lan_stop_transaction.index("notify_run_detect_internet(2)", lan_preflight_failure)
lan_preflight_return = lan_stop_transaction.index("return status;", lan_preflight_failure)
lan_ifdown = lan_stop_transaction.index("ifconfig(IFNAME_BR, 0, NULL, NULL)")
lan_ap_restore = net_lan_dhcp.split("lan_ap_teardown_abort_restore(", 1)[1].split("\n}\n", 1)[0]
assert "start_lan(1, 1)" in lan_ap_restore
assert "notify_run_detect_internet(2)" in lan_ap_restore
assert "if (restore_status != 0)" in lan_ap_restore
assert "if (is_ap_mode && rc_lan_ap_teardown_recovery_required(" in lan_stop_transaction
lan_stop_compact = "".join(lan_stop_transaction.split())
assert "teardown_status=lan_ap_teardown_abort_restore(teardown_status," in lan_stop_compact
lan_dhcp_stop = net_lan_dhcp.split("stop_udhcpc_lan(void)", 1)[1].split("\n}\n", 1)[0]
lan_compact_stop = "".join(lan_dhcp_stop.split())
lan_release = lan_compact_stop.index(
    'signal_services_with_pidfiles_argv2(pidfiles,"udhcpc",IFNAME_BR,SIGUSR2)'
)
lan_signal_errno_capture = lan_compact_stop.index(
    "signal_errno=signal_status==0?0:(errno>0?errno:EIO);"
)
lan_wait_required = lan_compact_stop.index(
    "if(!udhcpc_stop_release_wait_required(signal_status))", lan_signal_errno_capture
)
lan_missing_status = lan_compact_stop.index(
    "udhcpc_stop_release_status(signal_status,signal_errno,0)", lan_wait_required
)
lan_signal_log = lan_compact_stop.index(
    "refusingLANDHCPstop:interface-scopedPIDidentityisunknown(errno=%d)", lan_missing_status
)
lan_signal_restore = lan_compact_stop.index(
    "rc_service_lifecycle_restore_errno(signal_errno);", lan_signal_log
)
lan_signal_return = lan_compact_stop.index("return-1;", lan_signal_restore)
assert (
    lan_compact_stop.index('signal_status=signal_services_with_pidfiles_argv2(pidfiles,"udhcpc",IFNAME_BR,SIGUSR2)')
    < lan_signal_errno_capture
    < lan_wait_required
    < lan_missing_status
    < lan_signal_log
    < lan_signal_restore
    < lan_signal_return
)
assert "signal_errno!=ENOENT&&signal_errno!=ESRCH" not in lan_compact_stop
lan_release_wait = lan_compact_stop.index(
    "service_wait_microseconds(UDHCPC_STOP_DECONFIG_GRACE_US)"
)
lan_wait_failure = lan_compact_stop.index("if(wait_status!=0)", lan_release_wait)
lan_wait_errno = lan_compact_stop.index("wait_status=errno>0?errno:EIO;", lan_wait_failure)
lan_release_status = lan_compact_stop.index(
    "udhcpc_stop_release_status(signal_status,signal_errno,wait_status)", lan_wait_errno
)
lan_wait_log = lan_compact_stop.index(
    "refusingLANDHCPstop:deconfiggracewaitfailed(status=%d)", lan_release_status
)
lan_wait_errno_restore = lan_compact_stop.index("errno=release_status;", lan_wait_log)
lan_wait_return = lan_compact_stop.index("returnrelease_status;", lan_wait_errno_restore)
lan_noforce_stop = lan_compact_stop.index(
    'kill_services_with_pidfiles_argv2(NULL,pidfiles,"udhcpc",IFNAME_BR,0,30,0)'
)
assert lan_signal_return < lan_release_wait < lan_wait_failure < lan_wait_errno < lan_release_status < lan_wait_log < lan_wait_errno_restore < lan_wait_return < lan_noforce_stop
assert "service_wait_microseconds(300000U)" not in lan_compact_stop
assert "if (wait_status != 0)" in lan_dhcp_stop
assert "refusing LAN DHCP stop: deconfig grace wait failed" in lan_dhcp_stop
assert "usleep(300000)" not in lan_dhcp_stop
assert lan_pause < lan_preflight < lan_preflight_failure < lan_preflight_resume < lan_preflight_return < lan_ifdown

lan_stop_compact = "".join(lan_stop_transaction.split())
assert "intgateway_status;" in lan_stop_compact
assert 'rc_wan_nvram_copy_value(lan_nvram_get_checked,NULL,"lan_gateway_t",ap_gateway,sizeof(ap_gateway))' in lan_stop_compact
ap_gateway_read = lan_stop_compact.index('"lan_gateway_t"')
ap_gateway_error = lan_stop_compact.index("if(gateway_status!=0)", ap_gateway_read)
ap_gateway_return = lan_stop_compact.index("returngateway_status;", ap_gateway_error)
assert ap_gateway_read < ap_gateway_error < ap_gateway_return < lan_stop_compact.index("notify_pause_detect_internet()")
assert 'nvram_safe_get("lan_gateway_t")' not in lan_stop_transaction
assert 'rc_wan_nvram_copy_value(lan_nvram_get_checked,NULL,"lan_ipaddr_t",lan_ip,sizeof(lan_ip))' in lan_stop_compact
assert 'nvram_safe_get("lan_ipaddr_t")' not in lan_stop_transaction
router_ip_read = lan_stop_compact.index('"lan_ipaddr_t"')
router_ip_error = lan_stop_compact.index("if(lan_ip_status!=0)", router_ip_read)
router_ip_record = lan_stop_compact.index("conntrack_status=lan_ip_status;", router_ip_error)
router_route_cleanup = lan_stop_compact.index("route_status=clear_if_route4(IFNAME_BR);", router_ip_record)
router_interface_down = lan_stop_compact.index("ifconfig(IFNAME_BR,0,NULL,NULL);", router_route_cleanup)
assert router_ip_read < router_ip_error < router_ip_record < router_route_cleanup < router_interface_down
assert "test_stop_lan_ap_gateway_snapshot_survives_cache_reuse" in bridge_init_regression
assert "test_stop_lan_router_address_read_failure_is_preserved" in bridge_init_regression
assert "test_unconfirmed_wan_quiesce_blocks_lan_bridge" in bridge_init_regression
assert "rc_bridge_init_setup_status_after_wan_quiesce" in bridge_init_policy
bridge_init_compact = "".join(bridge_init_function.split())
quiesce_status_merge = "rc_bridge_init_setup_status_after_wan_quiesce(bridge_setup_status,switch_wan_quiesce_status)"
assert quiesce_status_merge in bridge_init_compact
assert bridge_init_compact.index("rc_bridge_init_switch_phy_reconcile(") < bridge_init_compact.index(quiesce_status_merge)
quiesce_merge_position = bridge_init_compact.index(quiesce_status_merge)
bridge_block_status_position = bridge_init_compact.index(
    "lan_bridge_start_block_status=", quiesce_merge_position
)
bridge_block_status_calculation = (
    "lan_bridge_start_block_status=rc_bridge_init_bridge_up_block_status("
    "bridge_setup_status,operation_status);"
)
assert bridge_init_compact.index("rc_bridge_init_switch_phy_reconcile(") < quiesce_merge_position
assert quiesce_merge_position < bridge_block_status_position
assert "bridge_wait_status=operation_status;" in bridge_init_compact
assert "if(bridge_wait_status==0)" in bridge_init_compact
bridge_guest_isolation = bridge_init_compact.index(
    "guest_isolation_status=restart_guest_lan_isolation();"
)
bridge_guest_rollback = bridge_init_compact.index(
    "guest_rollback_status=wireless_guest_init_bridge_fail_closed("
)
bridge_required_status_merge = (
    "bridge_required_status=rc_first_service_start_status("
    "bridge_setup_status,radio_quiesce_status);"
)
bridge_required_status_position = bridge_init_compact.index(
    bridge_required_status_merge, bridge_guest_rollback
)
bridge_block_status_calculation = (
    "lan_bridge_start_block_status=rc_bridge_init_bridge_up_block_status_after_guest_rollback("
    "bridge_required_status,bridge_wait_status,guest_rollback_status);"
)
assert bridge_guest_isolation < bridge_guest_rollback < bridge_required_status_position
assert bridge_required_status_position < bridge_init_compact.index(bridge_block_status_calculation)
assert bridge_init_compact.count("radio_quiesce_status=rc_bridge_init_radio_quiesce_status(") == 2
bridge_up_position = bridge_init_compact.index(
    "RC_BRIDGE_CAPTURE_STATUS(operation_status,ifconfig(IFNAME_BR,IFUP,NULL,NULL));"
)
assert bridge_init_compact.index(bridge_block_status_calculation) < bridge_up_position
assert bridge_init_compact.index("lan_bridge_start_allowed=1;") < bridge_up_position
assert "lan_bridge_start_allowed=0;" in bridge_init_compact[bridge_up_position:]
lan_start_source = c_function_body(
    net_lan_notification, "start_lan(int is_ap_mode, int do_wait)"
)
lan_start_compact = "".join(lan_start_source.split())
assert lan_start_compact.index("if(!lan_bridge_start_allowed)") < lan_start_compact.index(
    "ifconfig(lan_ifname,IFUP,lan_ipaddr,lan_netmsk)"
)
assert "test_guest_rollback_failure_blocks_bridge_up" in bridge_init_regression
assert "not bringing up LAN bridge because required setup, wireless readiness or guest isolation rollback was not verified" in bridge_init_function
assert "blocking LAN bridge because WAN PHY quiesce could not be confirmed" in bridge_init_function
assert lan_preflight_failure < lan_preflight_resume < lan_preflight_return < lan_ifdown
print("AP LAN detect_internet pause rollback on failed teardown: PASS")

lan_restart_transaction = net_lan_dhcp.split("int\nfull_restart_lan(void)", 1)[1].split("\n}\n", 1)[0]
lan_vpn_stop = lan_restart_transaction.index("vpn_status = stop_vpn_server()")
lan_vpn_failure = lan_restart_transaction.index("if (vpn_status != 0)", lan_vpn_stop)
lan_vpn_abort = lan_restart_transaction.index("return restart_status;", lan_vpn_failure)
lan_first_other_stop = lan_restart_transaction.index("lltd_stop_status = stop_lltd();")
assert lan_vpn_stop < lan_vpn_failure < lan_vpn_abort < lan_first_other_stop
assert lan_restart_transaction.count("stop_vpn_server();") == 1
lan_restart_compact = "".join(lan_restart_transaction.split())
lan_mode_read = lan_restart_compact.index(
    "ap_mode_status=get_ap_mode_status(&is_ap_mode);"
)
lan_mode_error = lan_restart_compact.index(
    "if(ap_mode_status!=0)", lan_mode_read
)
wan_error_read = lan_restart_compact.index(
    'get_wan_unit_value_int_status(0,"err",&is_wan_err)'
)
lan_stp_read = lan_restart_compact.index(
    'nvram_get_checked("lan_stp",&lan_stp_value)'
)
lan_first_side_effect = lan_restart_compact.index(
    "vpn_status=stop_vpn_server();"
)
assert lan_mode_read < lan_mode_error < wan_error_read < lan_stp_read < lan_first_side_effect
assert "get_ap_mode()" not in lan_restart_compact
assert 'get_wan_unit_value_int(0,"err")' not in lan_restart_compact
assert "rc_wan_nvram_read_int_status(" in lan_restart_compact
assert "LAN restart aborted because AP/router mode cannot be verified" in lan_restart_transaction
assert "LAN restart aborted because WAN error state cannot be read" in lan_restart_transaction
assert "LAN restart aborted because bridge STP state cannot be read" in lan_restart_transaction

lan_dhcp_failure = lan_restart_transaction.index("if (lan_status != 0)")
lan_router_restore = lan_restart_transaction.index("start_lan(0, 1)", lan_dhcp_failure)
lan_dns_unlock = lan_restart_transaction.index("dnsmasq_lifecycle_lock_release(dnsmasq_lock)", lan_dhcp_failure)
lan_vpn_restore = lan_restart_transaction.index('lan_restart_record_status(&restart_status, "restore VPN after aborted LAN restart",', lan_dns_unlock)
assert lan_dhcp_failure < lan_router_restore < lan_dns_unlock < lan_vpn_restore
bridge_start_helper = c_function_body(
    net_lan_dhcp, "lan_restart_start_ready_bridge_services("
)
for selector, start_call in (
    ("should_start_lltd", "start_lltd()"),
    ("should_start_infosvr", "start_infosvr()"),
    ("should_start_networkmap", "start_networkmap(1)"),
):
    selector_gate = bridge_start_helper.index("if (" + selector + ")")
    assert bridge_start_helper.index(
        "rc_lan_interface_bound_services_start_allowed(lan_readiness_status)"
    ) < selector_gate < bridge_start_helper.index(start_call, selector_gate)

for stop_status, start_call in (
    ("logger_stop_status", "start_logger(0)"),
    ("lltd_stop_status", "start_lltd()"),
    ("infosvr_stop_status", "start_infosvr()"),
    ("networkmap_stop_status", "start_networkmap(1)"),
):
    stop_call = lan_restart_transaction.index(stop_status + " = stop_")
    # Earlier fail-closed LAN abort paths have their own restoration gate.
    # The logger remains a direct start; bridge-bound daemons are restored
    # through the shared readiness helper and its confirmed-stop selectors.
    if stop_status == "logger_stop_status":
        restore_gate = lan_restart_transaction.index(
            "rc_service_restart_after_stop(" + stop_status + ")", lan_vpn_restore
        )
        restore = lan_restart_transaction.index(start_call, restore_gate)
    else:
        restore_gate = lan_restart_transaction.index(
            "lan_restart_start_ready_bridge_services(", lan_vpn_restore
        )
        restore_end = lan_restart_transaction.index(";", restore_gate) + 1
        restore_call = lan_restart_transaction[restore_gate:restore_end]
        assert (
            "rc_service_restart_after_stop(" + stop_status + ")"
            in restore_call
        )
        restore = restore_gate
    assert lan_vpn_abort < stop_call < lan_dhcp_failure
    assert lan_vpn_restore < restore_gate <= restore

switch_vlan_restart = c_function_body(net_lan_dhcp, "restart_switch_config_vlan(void)")
switch_vlan_mode = switch_vlan_restart.index("get_ap_mode_status(&is_ap_mode)")
switch_vlan_error = switch_vlan_restart.index("if (ap_mode_status != 0)", switch_vlan_mode)
switch_vlan_mutation = switch_vlan_restart.index("notify_reset_detect_link();")
assert switch_vlan_mode < switch_vlan_error < switch_vlan_mutation
assert "return ap_mode_status;" in switch_vlan_restart[switch_vlan_error:switch_vlan_mutation]
assert "get_ap_mode()" not in switch_vlan_restart

lan_status_update = c_function_body(net_lan_dhcp, "update_lan_status_with_startup_identity(int is_auto,")
lan_status_snapshot = lan_status_update.index(
    "status = lan_dhcp_runtime_snapshot_copy(&snapshot)"
)
lan_status_snapshot_failure = lan_status_update.index(
    "if (status != 0)", lan_status_snapshot
)
lan_status_snapshot_restore = lan_status_update.index(
    "rc_service_lifecycle_restore_errno(status);", lan_status_snapshot_failure
)
lan_status_snapshot_return = lan_status_update.index(
    "return status;", lan_status_snapshot_restore
)
lan_status_snapshot_failure_body = lan_status_update[
    lan_status_snapshot_failure:lan_status_snapshot_return
]
assert (
    "lan_dhcp_runtime_snapshot_failure_requires_startup_identity("
    in lan_status_snapshot_failure_body
)
assert (
    "lan_interface_start_status ="
    in lan_status_snapshot_failure_body
)
lan_status_identity = lan_status_update.index(
    "status = lan_dhcp_runtime_snapshot_matches_startup_interface("
)
lan_status_identity_fail_closed = lan_status_update.index(
    "lan_interface_start_status = status;", lan_status_identity
)
lan_status_mode_read = lan_status_update.index(
    "mode_status = rc_ap_mode_read_status("
)
lan_status_legacy_wrapper = c_function_body(
    net_lan_dhcp, "update_lan_status(int is_auto)"
)
assert "update_lan_status_with_startup_identity(" in lan_status_legacy_wrapper
lan_readiness = c_function_body(
    net_lan_dhcp, "lan_interface_readiness_status(void)"
)
lan_identity_check = c_function_body(
    net_lan_dhcp, "lan_startup_identity_matches_current_nvram(void)"
)
assert "lan_startup_identity_matches_current_nvram()" in lan_readiness
assert "lan_startup_identity_valid" in lan_identity_check
for key in ("lan_ipaddr", "lan_netmask", "wan_route_x"):
    assert key in lan_identity_check
assert "rc_wan_nvram_copy_snapshot(" in lan_identity_check
assert "lan_dhcp_runtime_snapshot_matches_startup_interface(" in lan_identity_check
for saved_value in (
    "lan_startup_identity_address",
    "lan_startup_identity_netmask",
    "lan_startup_identity_route_mode",
):
    assert saved_value in lan_identity_check
assert "lan_interface_start_status =" in lan_readiness
assert "cannot verify LAN startup identity against current NVRAM" in lan_readiness
lan_start_identity_valid = lan_start_source.index("lan_startup_identity_valid = 1;")
lan_start_status_ready = lan_start_source.index("lan_interface_start_status = 0;", lan_start_identity_valid)
lan_start_ifup = lan_start_source.index(
    "operation_status = ifconfig(lan_ifname, IFUP, lan_ipaddr, lan_netmsk);"
)
assert lan_start_ifup < lan_start_identity_valid < lan_start_status_ready
assert "lan_startup_identity_valid = 0;" in lan_start_source

assert "is_auto, NULL, NULL, NULL" in lan_status_legacy_wrapper
lan_status_mode_resolve = lan_status_update.index(
    "status = lan_dhcp_runtime_mode_resolve("
)
lan_status_gateway = lan_status_update.index(
    "status = lan_dhcp_runtime_gateway_resolve("
)
lan_status_publish = lan_status_update.index(
    "status = lan_dhcp_nvram_state_publish("
)
assert (
    lan_status_snapshot < lan_status_identity < lan_status_identity_fail_closed
    < lan_status_mode_read < lan_status_mode_resolve
    < lan_status_gateway < lan_status_publish
)
assert "get_ap_mode_status(&is_ap_mode)" not in lan_status_update
assert "is_dhcpd_enabled_status(" not in lan_status_update
assert "get_ap_mode()" not in lan_status_update
assert "snapshot.route_mode" in lan_status_update
assert "snapshot.dhcp_enabled" in lan_status_update
assert "fields[9].param_name = \"wan_route_x\";" in net_lan_dhcp
assert "fields[10].param_name = \"dhcp_enable_x\";" in net_lan_dhcp
mode_failure = lan_status_update.index(
    "LAN status update cannot resolve mode/DHCP state from coherent NVRAM snapshot"
)
mode_restore = lan_status_update.index(
    "rc_service_lifecycle_restore_errno(status);", mode_failure
)
mode_return = lan_status_update.index("return status;", mode_restore)
assert mode_failure < mode_restore < mode_return

lan_dhcp_runtime_policy = (
    root / "trunk/user/rc/src/lan_dhcp_callback_policy.h"
).read_text()
lan_dhcp_runtime_test = (
    root / "trunk/user/rc/src/tests/lan_dhcp_callback_policy.c"
).read_text()
assert "lan_dhcp_runtime_mode_resolve(" in lan_dhcp_runtime_policy
assert 'strcmp(dhcp_enabled_value, "1") == 0' in lan_dhcp_runtime_policy
assert "test_runtime_gateway_mode_uses_coherent_snapshot" in lan_dhcp_runtime_test
assert "test_runtime_gateway_mode_uses_coherent_snapshot();" in lan_dhcp_runtime_test
assert "lan_dhcp_runtime_snapshot_failure_requires_startup_identity(" in lan_dhcp_runtime_policy
assert "test_runtime_snapshot_failure_requires_verified_startup_identity" in lan_dhcp_runtime_test
assert "test_runtime_snapshot_failure_requires_verified_startup_identity();" in lan_dhcp_runtime_test
assert "test_runtime_snapshot_must_match_configured_interface_generation" in lan_dhcp_runtime_test
assert "test_runtime_snapshot_must_match_configured_interface_generation();" in lan_dhcp_runtime_test

hosts_retry = c_function_body(
    net_lan_dhcp,
    "lan_dhcp_publish_hosts_and_schedule_retry(void)"
)
hosts_retry_mode = hosts_retry.index("get_ap_mode_status(&is_ap_mode)")
hosts_retry_error = hosts_retry.index("if (ap_mode_status != 0)", hosts_retry_mode)
hosts_retry_notify = hosts_retry.index("notify_rc_status(RCN_RESTART_DHCPD)")
assert hosts_retry_mode < hosts_retry_error < hosts_retry_notify
assert "errno = saved_errno;" in hosts_retry[hosts_retry_error:hosts_retry_notify]

print("LAN restart VPN fail-closed stop and rollback integration: PASS")

wan_stop_transaction = net_wan.split("static int\nstop_wan_locked(void)", 1)[1].split("\n}\n", 1)[0]
wan_ppp_stop_transaction = net_wan.split("static int\nstop_wan_ppp_locked(void)", 1)[1].split("\n}\n", 1)[0]
assert "abort_resume_detect:" in wan_stop_transaction
assert "notify_run_detect_internet(2)" in wan_stop_transaction
assert "goto abort_resume_detect;" in wan_stop_transaction
assert "abort_resume_detect:" in wan_ppp_stop_transaction
assert "notify_run_detect_internet(2)" in wan_ppp_stop_transaction
assert "goto abort_resume_detect;" in wan_ppp_stop_transaction
print("WAN PPP/WAN teardown detect_internet pause rollback: PASS")

xy_workflow = (root / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
xy_target_sources = (
    "trunk/user/busybox/busybox-1.24.x/networking/udhcp/dhcpc.c",
    "trunk/user/pppd/ppp-2.4.7/pppd/main.c",
    "trunk/user/pppd/ppp-2.4.7/pppd/pppd_pidfile_policy.h",
    "trunk/user/rc/src/common_ex.c",
    "trunk/user/rc/src/net.c",
    "trunk/user/rc/src/pppoe_relay_policy.h",
    "trunk/user/rc/src/net_lan.c",
    "trunk/user/rc/src/net_wan.c",
    "trunk/user/rc/src/rc.c",
    "trunk/user/rc/src/service_lifecycle_policy.h",
    "trunk/user/rc/src/services_ex.c",
    "trunk/user/rc/src/dnsmasq_reload_policy.h",
    "trunk/user/rc/src/usb_modem.c",
    "trunk/user/rc/src/vpn_client.c",
    "trunk/user/rc/src/vpn_server.c",
    "trunk/user/rc/src/inicd.c",
    "trunk/user/rc/src/net_wifi.c",
    "trunk/user/802.1x/src/rtdot1x.c",
    "trunk/user/802.1x/src/auth_startup_handshake.h",
    "trunk/user/rc/src/detect_wan.c",
    "trunk/user/rc/src/detect_wan_udhcpc_policy.h",
    "trunk/user/shared/src/process_pidfile.c",
    "trunk/user/shared/src/process_pidfile.h",
    "trunk/user/shared/src/process_pidfile_record.h",
)
for path in xy_target_sources:
    assert '"{}"'.format(path) in xy_workflow, (
        "XY-C1 target-build workflow does not watch {}".format(path)
    )
print("XY-C1 MIPS/uClibc source-trigger coverage: PASS")

wan_source = (root / "trunk/user/rc/src/detect_wan.c").read_text()
wan_policy = (root / "trunk/user/rc/src/detect_wan_udhcpc_policy.h").read_text()
wan_test = (root / "trunk/user/rc/src/tests/detect_wan_udhcpc_policy.c").read_text()
wan_arp_policy = (root / "trunk/user/rc/src/detect_wan_arp_result_policy.h").read_text()
wan_arp_test = (root / "trunk/user/rc/src/tests/detect_wan_arp_result_policy.c").read_text()
process_workflow = (root / ".github/workflows/process-lifecycle-regression.yml").read_text()

wan_renew = wan_source.split("static int\nchk_udhcpc(int ap_mode)", 1)[1].split("\n}\n", 1)[0]
wan_poll = wan_source.split("static int\npoll_gateway(void)", 1)[1].split("\n}\n", 1)[0]
assert "process_inventory_scan(\"udhcpc\", &snapshot)" in wan_renew
assert "detect_wan_udhcpc_should_renew(presence)" in wan_renew
assert "scan_error = snapshot.error;" in wan_renew
assert wan_renew.index("scan_error = snapshot.error;") < wan_renew.index("process_snapshot_release(&snapshot);")
assert wan_renew.index("process_snapshot_release(&snapshot);") < wan_renew.index('process_pidfile_signal(detect_wan_udhcpc_pidfile(ap_mode),')
assert "if (renew_decision < 0)" in wan_renew
renew_failure_errno = wan_renew.index(
    "failure_errno = detect_wan_udhcpc_failure_errno(-1, scan_error);"
)
renew_failure_log = wan_renew.index(
    '"Unable to verify udhcpc state; refusing gateway DHCP renew',
    renew_failure_errno,
)
renew_failure_restore = wan_renew.index(
    "rc_service_lifecycle_restore_errno(failure_errno);",
    renew_failure_log,
)
renew_failure_return = wan_renew.index("return -1;", renew_failure_restore)
assert (
    renew_failure_errno < renew_failure_log
    < renew_failure_restore < renew_failure_return
)
assert "detect_wan_udhcpc_failure_errno" in wan_policy
assert "test_udhcpc_failure_errno_survives_diagnostics" in wan_test
assert "if (renew_decision == 0)" in wan_renew
assert 'process_pidfile_signal(detect_wan_udhcpc_pidfile(ap_mode), "udhcpc", SIGUSR1)' in " ".join(wan_renew.split())
assert 'doSystem("killall %s %s", "-SIGUSR1", "udhcpc")' not in wan_renew
assert 'return ap_mode ? "/var/run/udhcpc_lan.pid" : "/var/run/udhcpc0.pid";' in wan_policy
assert 'detect_wan_udhcpc_pidfile(0), "/var/run/udhcpc0.pid"' in wan_test
assert 'detect_wan_udhcpc_pidfile(1), "/var/run/udhcpc_lan.pid"' in wan_test
assert 'pids("udhcpc")' not in wan_renew
assert "return -1;" in wan_renew
renew_call = wan_poll.index("renew_status = chk_udhcpc(ap_mode);")
renew_failure = wan_poll.index("if (renew_status != 0)", renew_call)
retry_delay = wan_poll.index(
    "detect_wan_arp_next_poll_delay(renew_status)", renew_failure
)
retry_log = wan_poll.index("retrying monitor after %u seconds", retry_delay)
cycle_wait = wan_poll.index("detect_wan_wait(next_poll_delay);", retry_log)
assert "unsigned int next_poll_delay;" in wan_poll
assert "next_poll_delay = DETECT_WAN_ARP_NORMAL_POLL_SECONDS;" in wan_poll
assert renew_call < renew_failure < retry_delay < retry_log < cycle_wait
assert "return -1;" not in wan_poll
assert "DETECT_WAN_ARP_NORMAL_POLL_SECONDS 20U" in wan_arp_policy
assert "DETECT_WAN_ARP_RETRY_POLL_SECONDS 5U" in wan_arp_policy
assert "detect_wan_arp_next_poll_delay" in wan_arp_policy
assert "test_failed_dhcp_renewal_retries_monitor_without_termination" in wan_arp_test
assert "test_failed_dhcp_renewal_retries_monitor_without_termination() == 0" in wan_arp_test
assert all(state in wan_policy for state in ("PROCESS_PRESENCE_RUNNING", "PROCESS_PRESENCE_ABSENT", "PROCESS_PRESENCE_UNKNOWN"))
assert "errno = EIO;" in wan_policy and "return -1;" in wan_policy
assert "PROCESS_PRESENCE_UNKNOWN) == -1" in wan_test
assert "PROCESS_PRESENCE_ABSENT) == 0" in wan_test
assert "PROCESS_PRESENCE_RUNNING) == 1" in wan_test
assert "WAN DHCP renewal tri-state policy: PASS" in wan_test
for path in (
    "trunk/user/rc/src/detect_wan.c",
    "trunk/user/rc/src/net.c",
    "trunk/user/rc/src/pppoe_relay_policy.h",
    "trunk/user/rc/src/tests/pppoe_relay_policy.c",
    "trunk/user/rc/src/detect_wan_udhcpc_policy.h",
    "trunk/user/rc/src/tests/detect_wan_udhcpc_policy.c",
):
    assert '"{}"'.format(path) in process_workflow, "process workflow missing {}".format(path)
assert "WAN DHCP renewal presence policy regression" in process_workflow

dnsmasq_services = (root / "trunk/user/rc/src/services_ex.c").read_text()
dnsmasq_notify_policy = (root / "trunk/user/rc/src/dnsmasq_reload_policy.h").read_text()
dnsmasq_notify_test = (root / "trunk/user/rc/src/tests/dnsmasq_reload_policy.c").read_text()
wan_resolver = (root / "trunk/user/rc/src/net_wan.c").read_text()
dnsmasq_status_body = dnsmasq_services.split("dnsmasq_process_status(int *scan_error)", 1)[1].split(
    "\nint\nis_dhcpd_enabled", 1
)[0]
resolver_update_body = wan_resolver.split("update_resolvconf(int is_first_run, int do_not_notify)", 1)[1].split(
    "\nstatic void\nrefresh_resolvconf_nonfatal_internal", 1
)[0]
dnsmasq_presence_body = c_function_body(
    dnsmasq_services, "dnsmasq_process_presence(int *scan_error)"
)
assert "dnsmasq_reload_presence_error(presence, snapshot.error, errno)" in dnsmasq_presence_body
assert dnsmasq_presence_body.index("dnsmasq_reload_presence_error(") < dnsmasq_presence_body.index(
    "process_snapshot_release(&snapshot)"
) < dnsmasq_presence_body.index("errno = saved_error;")
assert "*scan_error = saved_error;" in dnsmasq_presence_body
assert "dnsmasq_reload_status_errno(" in dnsmasq_status_body
miniupnpd_presence_body = c_function_body(
    lifecycle_services_ex, "miniupnpd_process_presence(int *scan_error)"
)
miniupnpd_confirm_started = c_function_body(
    lifecycle_services_ex, "miniupnpd_confirm_started(int launch_status)"
)
assert "process_presence_start_retryable_unknown(state, start_errno)" in miniupnpd_confirm_started
assert "state != PROCESS_PRESENCE_ABSENT" in miniupnpd_confirm_started
assert "miniupnpd startup inventory remained unknown after %d probes" in miniupnpd_confirm_started
assert "return start_errno;" in miniupnpd_confirm_started

miniupnpd_lock_finish = c_function_body(
    lifecycle_services_ex,
    "miniupnpd_lifecycle_lock_finish(int lock_fd, int operation_status,"
)
miniupnpd_lock_finish_compact = "".join(miniupnpd_lock_finish.split())
assert "intsaved_errno=miniupnpd_operation_errno(operation_status,errno);" in miniupnpd_lock_finish_compact
assert "errno=saved_errno;" in miniupnpd_lock_finish_compact
assert "errno=lock_errno;" in miniupnpd_lock_finish_compact

upnp_update_locked = c_function_body(
    lifecycle_services_ex, "update_upnp_locked(int allow_start)"
)
upnp_update_compact = "".join(upnp_update_locked.split())
for diagnostic, saved_name in (
    ("UPnPupdateaborted:processinventoryunknown(errno%d)", "saved_errno"),
    ("UPnPupdaterefusedanddaemonstoppedbecausebootfirewall/WANauthorizationwasdenied(status=%d)", "service_policy_status"),
    ("UPnPupdateaborted:serviceconfigurationisunreadable;daemonremainsactive(errno=%d)", "service_policy_status"),
    ("UPnPmappingreloadaborted:cannotinspectleasefile(errno=%d);keepingexistingmappings", "lease_file_status"),
    ("miniupnpdmappingreloadsignalfailed(errno%d)", "saved_errno"),
):
    log_at = upnp_update_compact.index(diagnostic)
    restore_at = upnp_update_compact.index(
        f"rc_service_lifecycle_restore_errno({saved_name});", log_at
    )
    return_at = upnp_update_compact.index(
        "return" + saved_name + ";" if saved_name != "saved_errno" else "return-1;",
        restore_at,
    )
    assert log_at < restore_at < return_at
inadyn_presence_body = c_function_body(
    lifecycle_services_ex, "inadyn_process_presence(int *scan_error)"
)
samba_presence_body = c_function_body(
    lifecycle_services_ex, "samba_ex_daemon_is_running(void *context, const char *daemon)"
)
samba_require_absent = c_function_body(
    lifecycle_services_ex, "samba_ex_require_absent(const char *daemon, const char *stage)"
)
samba_require_absent_compact = "".join(samba_require_absent.split())
samba_failure_errno = samba_require_absent_compact.index(
    "failure_errno=scan_error?scan_error:EIO;"
)
samba_logger = samba_require_absent_compact.index(
    'logmessage("SambaServer",'
)
samba_restore = samba_require_absent_compact.index(
    "rc_service_lifecycle_restore_errno(failure_errno);", samba_logger
)
samba_failure_return = samba_require_absent_compact.index(
    "return-1;", samba_restore
)
assert samba_failure_errno < samba_logger < samba_restore < samba_failure_return
assert "failure_errno=EBUSY;" in samba_require_absent_compact
assert "failure_errno=EIO;" in samba_require_absent_compact
assert "errno=failure_errno;" in samba_require_absent_compact
for function_name in (
    "samba_ex_daemon_is_running",
    "miniupnpd_process_presence",
    "inadyn_process_presence",
):
    duplicated_declaration = (
        "static enum process_presence\\n"
        "static enum process_presence\\n" + function_name
    )
    assert duplicated_declaration not in lifecycle_services_ex
for presence_body in (miniupnpd_presence_body, inadyn_presence_body, samba_presence_body):
    assert "process_inventory_presence_errno(" in presence_body
    assert presence_body.index("process_inventory_presence_errno(") < presence_body.index(
        "process_snapshot_release(&snapshot)"
    ) < presence_body.index("errno = saved_error;") if "saved_error" in presence_body else (
        presence_body.index("process_inventory_presence_errno(") <
        presence_body.index("process_snapshot_release(&snapshot)") <
        presence_body.index("errno = scan_error;")
    )
assert "process_inventory_presence_errno(enum process_presence presence" in process_inventory_header
assert "test_process_inventory_presence_errno" in process_inventory_test
assert "scan_error ? *scan_error : 0" in dnsmasq_status_body
assert "errno = saved_error;" in dnsmasq_status_body
assert "dnsmasq_reload_presence_error(enum process_presence presence" in dnsmasq_notify_policy
assert "dnsmasq_reload_status_errno(int scan_error, int operation_errno)" in dnsmasq_notify_policy
assert "test_process_presence_errno_survives_cleanup" in dnsmasq_notify_test
assert "PROCESS_PRESENCE_RUNNING" in dnsmasq_notify_policy
assert "PROCESS_PRESENCE_ABSENT" in dnsmasq_notify_policy
assert "return -1;" in dnsmasq_notify_policy
assert "dnsmasq_process_status(&dnsmasq_scan_error)" in resolver_update_body
assert "if (dnsmasq_status < 0)" in resolver_update_body
assert "if (dnsmasq_status > 0)" in resolver_update_body
assert "is_dns_dhcpd_run()" not in resolver_update_body
assert "resolver or split-DNS file published but DNSMasq process state is unknown" in resolver_update_body
assert "dnsmasq_reload_notification_decision(PROCESS_PRESENCE_RUNNING) == 1" in dnsmasq_notify_test
assert "dnsmasq_reload_notification_decision(PROCESS_PRESENCE_ABSENT) == 0" in dnsmasq_notify_test
assert "dnsmasq_reload_notification_decision(PROCESS_PRESENCE_UNKNOWN) == -1" in dnsmasq_notify_test
dnsmasq_workflow = (root / ".github/workflows/dnsmasq-lifecycle.yml").read_text()
for path in (
    "trunk/user/rc/src/net_wan.c",
    "trunk/user/rc/src/services_ex.c",
    "trunk/user/rc/src/rc.h",
    "trunk/user/rc/src/dnsmasq_reload_policy.h",
    "trunk/user/rc/src/tests/dnsmasq_reload_policy.c",
):
    assert '"{}"'.format(path) in dnsmasq_workflow, "DNSMasq workflow missing {}".format(path)
assert "Compile and run DNSMasq reload identity policy regression" in dnsmasq_workflow
lan_bridge_setup = c_function_body(net_wan, "config_soft_bridge_lan(int switch_bridge_mode)")
lan_bridge_snapshot = lan_bridge_setup.index("wan_vlan_nvram_snapshot_read(")
lan_bridge_validate = lan_bridge_setup.index("rc_wan_nvram_int_range_status(", lan_bridge_snapshot)
lan_bridge_probe = lan_bridge_setup.index("get_interface_flags(lan_ifname)", lan_bridge_validate)
lan_bridge_vlan_create = lan_bridge_setup.index("create_vlan_iface_tracked(", lan_bridge_probe)
assert "WAN_VLAN_SNAPSHOT_INCLUDE_SOFT_BRIDGE" in lan_bridge_setup
assert "snapshot.lan_hwaddr" in lan_bridge_setup
assert 'lan_hwaddr = bridge_enabled ? snapshot.lan_hwaddr : "";' in lan_bridge_setup
assert "wan_nvram_checked_get_callback" not in lan_bridge_setup
assert 'nvram_safe_get("lan_hwaddr")' not in lan_bridge_setup
assert lan_bridge_snapshot < lan_bridge_validate < lan_bridge_probe < lan_bridge_vlan_create

vlan_setup = c_function_body(net_wan, "config_vinet_wan(void)")
assert 'get_wan_unit_value_copy_status(\n\t\t0, "viflast"' in vlan_setup
assert "previous WAN VLAN cleanup identity is invalid" in vlan_setup
assert 'get_wan_unit_value(0, "viflast")' not in vlan_setup
assert vlan_setup.index('get_wan_unit_value_copy_status(') < vlan_setup.index("hw_vlan_tx_map(")
assert vlan_setup.index('wan_ifname_copy(vinet_iflast') < vlan_setup.index("hw_vlan_tx_map(")
vlan_setup_compact = "".join(vlan_setup.split())
assert 'rc_wan_nvram_copy_value(wan_nvram_checked_get_callback,NULL,"wan_hwaddr",wan_hwaddr,sizeof(wan_hwaddr))' in vlan_setup_compact
assert 'nvram_safe_get("wan_hwaddr")' not in vlan_setup
assert vlan_setup.index('rc_wan_nvram_copy_value(') < vlan_setup.index("hw_vlan_tx_map(")

resolver_body = c_function_body(
    net_wan, "update_resolvconf(int is_first_run, int do_not_notify)"
)
assert "rc_wan_nvram_copy_snapshot(" in resolver_body
assert all(f'"wan_dns{i}_x"' in resolver_body for i in range(1, 4))
assert 'get_wan_unit_value_copy_status(\n\t\t\t0, "dns"' in resolver_body
assert 'wan_nvram_checked_get_callback, NULL, "wanx_dns"' in resolver_body
assert 'get_wan_unit_value_copy_status(\n\t\t\t0, "dns6"' in resolver_body
assert "preserving existing resolver file" in resolver_body
assert "int wan_dns_config_status = 0;" in resolver_body
resolver_body_compact = "".join(resolver_body.split())
assert "file_unlock(lock);errno=wan_dns_config_status;returnwan_dns_config_status;" in resolver_body_compact

assert "dns_servers_error = 0;" not in resolver_body

assert 'nvram_safe_get(dns_name_x)' not in resolver_body
assert 'get_wan_unit_value(0, "dns")' not in resolver_body
assert 'nvram_safe_get("wanx_dns")' not in resolver_body
assert 'get_wan_unit_value(0, "dns6")' not in resolver_body

print("DNSMasq resolver notification tri-state integration: PASS")

presence_policy = (root / "trunk/user/rc/src/process_presence_start_policy.h").read_text()
presence_test = (root / "trunk/user/rc/src/tests/process_presence_start_policy.c").read_text()
assert "process_presence_start_postcondition" in presence_policy
assert "PROCESS_PRESENCE_START_PROBE_ATTEMPTS 4" in presence_policy
assert "process_presence_start_postcondition(0, PROCESS_PRESENCE_RUNNING)" in presence_test
assert "process_presence_start_postcondition(0, PROCESS_PRESENCE_UNKNOWN)" in presence_test
assert "process_presence_start_pidfile_ready" in presence_policy
assert "test_pidfile_readiness_requires_a_verified_executable_identity" in presence_test
detect_internet_source = (root / "trunk/user/rc/src/detect_internet.c").read_text()
detect_link_source = (root / "trunk/user/rc/src/detect_link.c").read_text()
di_notify = detect_internet_source.split(
    "int\nnotify_run_detect_internet(int delay_time)", 1
)[1].split("\n}\n", 1)[0]
dl_notify = detect_link_source.split(
    "int\nnotify_reset_detect_link(void)", 1
)[1].split("\n}\n", 1)[0]
assert "detect_link_notification_status(status, saved_errno)" in dl_notify
assert "return status;" in dl_notify
# The WAN gateway monitor's tri-state start gate is shared by firmware-abort
# recovery and normal WAN-up handling; keep this contract on that helper.
wan_gateway_start = c_function_body(net_wan, "start_detect_wan_if_absent(void)")
for source in (detect_internet_source, detect_link_source, net_wan):
    assert '#include "process_presence_start_policy.h"' in source
    assert '#include <process_inventory.h>' in source
for body, process_name in ((di_notify, "detect_internet"), (dl_notify, "detect_link")):
    assert 'process_inventory_scan("{}"'.format(process_name) in body
    assert "scan_error = snapshot.error;" in body
    assert body.index("scan_error = snapshot.error;") < body.index("process_snapshot_release(&snapshot);")
    assert body.index("process_snapshot_release(&snapshot);") < body.index("process_presence_start_action_for_state(presence)")
    assert "PROCESS_PRESENCE_START_NEW" in body
    assert "PROCESS_PRESENCE_START_NOTIFY" in body
    assert "skipping start/notification because process inventory is unknown" in body
    assert "pids(" not in body
assert di_notify.count("detect_internet_operation_result(operation_error);") == 2
assert "return operation_error;" not in di_notify
assert "operation_error = detect_internet_operation_error(-1, scan_error);" in di_notify
assert 'process_inventory_scan("detect_wan", &snapshot)' in wan_gateway_start
assert "scan_error = snapshot.error;" in wan_gateway_start
assert wan_gateway_start.index("scan_error = snapshot.error;") < wan_gateway_start.index("process_snapshot_release(&snapshot);")
assert wan_gateway_start.index("process_snapshot_release(&snapshot);") < wan_gateway_start.index("process_presence_start_action_for_state(presence)")
assert "PROCESS_PRESENCE_START_NEW" in wan_gateway_start
assert "PROCESS_PRESENCE_START_ABORT" in wan_gateway_start
assert 'pids("detect_wan")' not in wan_gateway_start
assert "PROCESS_PRESENCE_START_ABORT" in presence_policy
assert "PROCESS_PRESENCE_UNKNOWN" in process_inventory_header
for token in ("PROCESS_PRESENCE_ABSENT", "PROCESS_PRESENCE_RUNNING",
              "PROCESS_PRESENCE_UNKNOWN", "(enum process_presence)7"):
    assert token in presence_test
assert "Process presence start/notify and detached-daemon postcondition policy: PASS" in presence_test
for path in (
    "trunk/user/rc/src/detect_internet.c",
    "trunk/user/rc/src/detect_link.c",
    "trunk/user/rc/src/net_wan.c",
    "trunk/user/rc/src/process_presence_start_policy.h",
    "trunk/user/rc/src/tests/process_presence_start_policy.c",
):
    assert '"{}"'.format(path) in process_workflow, "process workflow missing {}".format(path)
    assert '"{}"'.format(path) in xy_workflow, "XY-C1 workflow missing {}".format(path)
print("detect_internet/detect_link/WAN gateway tri-state start-gate integration: PASS")

wifi_source = (root / "trunk/user/rc/src/net_wifi.c").read_text()
rc_source = (root / "trunk/user/rc/src/rc.c").read_text()
start_8021x_wl = wifi_source.split("int\nstart_8021x_wl(void)", 1)[1].split("\n}", 1)[0]
start_8021x_rt = wifi_source.split("int\nstart_8021x_rt(void)", 1)[1].split("\n}", 1)[0]
for band, function_body, daemon, interface_name in (
    ("5GHz", start_8021x_wl, "rt2860apd", "IFNAME_5G_MAIN"),
    ("2.4GHz", start_8021x_rt, "rtinicapd", "IFNAME_2G_MAIN"),
):
    compact = "".join(function_body.split())
    launch = (
        f'errno=0;start_status=eval("{daemon}","-i",{interface_name});'
        "operation_errno=errno;"
        "start_status=rc_service_eval_failure_errno(start_status,operation_errno);"
    )
    assert launch in compact, f"{band} authenticator launch must preserve errno before diagnostics"
    launch_at = compact.index(f'start_status=eval("{daemon}"')
    errno_at = compact.index("operation_errno=errno;", launch_at)
    normalize_at = compact.index(
        "start_status=rc_service_eval_failure_errno(start_status,operation_errno);",
        errno_at,
    )
    log_at = compact.index(f"802.1X{band}authenticatorlaunchfailed(status=%d)", normalize_at)
    assert launch_at < errno_at < normalize_at < log_at

    prefix = "wl" if band == "5GHz" else "rt"
    # doSystem() returns system(3) wait status; use its command normalizer,
    # not the daemon/eval start-status normalizer used above.
    for setting, variable in (
        ("KickStaRssiLow", f"{prefix}_KickStaRssiLow"),
        ("AssocReqRssiThres", f"{prefix}_AssocReqRssiThres"),
    ):
        operation = (
            f'errno=0;status=doSystem("iwpriv%sset%s=%d",'
            f'wifname,"{setting}",{variable});'
            "operation_errno=errno;"
            "status=rc_service_system_command_status(status,operation_errno);"
        )
        assert operation in compact, f"{band} {setting} command must preserve errno"
    assert "return start_status;" in function_body
    # The only negative return is the confirmed-main-AP/second-probe race.
    # Restore EIO after the logger so start_services_once cannot capture a
    # diagnostic-side errno and misreport the original failure.
    compact_fallback = compact
    fallback_log = compact_fallback.index("mainAPprobebecameunavailable")
    fallback_restore = compact_fallback.index(
        "rc_service_lifecycle_restore_errno(EIO);", fallback_log
    )
    fallback_return = compact_fallback.index("return-EIO;", fallback_restore)
    assert fallback_log < fallback_restore < fallback_return
services_source = (root / "trunk/user/rc/src/services.c").read_text()
boot_services = services_source.split("start_services_once(int is_ap_mode, int *fatal_rollback_status,", 1)[1].split("\n}", 1)[0]
wl_boot = boot_services.split("int wl_auth_start_status, wl_auth_start_errno;", 1)[1].split(
    "int rt_auth_start_status, rt_auth_start_errno;", 1
)[0]
rt_boot = boot_services.split("int rt_auth_start_status, rt_auth_start_errno;", 1)[1].split(
    "start_status = rc_first_service_start_status(start_status, start_httpd(0));", 1
)[0]
for band, block, stop_auth, stop_radio, status_var, errno_var, call in (
    ("5GHz", wl_boot, "stop_8021x_wl()", "wireless_restart_stop_band_with_retry(1)",
     "wl_auth_start_status", "wl_auth_start_errno", "start_8021x_wl()"),
    ("2.4GHz", rt_boot, "stop_8021x_rt()", "wireless_restart_stop_band_with_retry(0)",
     "rt_auth_start_status", "rt_auth_start_errno", "start_8021x_rt()"),
):
    compact = "".join(block.split())
    diagnostic = (
        f"{band} boot startup aborted: 802.1X startup failed "
        "(status=%d, errno=%d)"
    )
    assert diagnostic in block
    assert f"if ({status_var} != 0)" in block
    assert f"errno=0;{status_var}={call};{errno_var}=errno;" in compact
    diagnostic_at = compact.index(
        f'logmessage(LOGNAME,"{band}bootstartupaborted:802.1Xstartupfailed'
        '(status=%d,errno=%d)",'
    )
    saved_errno_at = compact.index(f"{errno_var}=errno;")
    normalized_errno = f"rc_service_start_failure_errno({status_var},{errno_var})"
    assert saved_errno_at < diagnostic_at
    assert normalized_errno in compact[diagnostic_at:]
    aggregate = (
        f"start_status=rc_service_start_status_with_errno("
        f"start_status,{status_var},{errno_var});"
    )
    assert aggregate in compact
    prefix = "wl" if band == "5GHz" else "rt"
    radio_stop_status = (
        f"{prefix}_radio_stop_status=wireless_restart_stop_band_with_retry("
        f"{1 if band == '5GHz' else 0});"
    )
    auth_gate = (
        "if(wireless_auth_cleanup_authenticator_allowed("
        f"{prefix}_radio_stop_status))"
    )
    skipped_auth_cleanup = f"{prefix}_auth_stop_status=-ECANCELED;"
    assert compact.index(f"if({status_var}!=0)") < compact.index(radio_stop_status)
    assert (
        compact.index(radio_stop_status)
        < compact.index(auth_gate)
        < compact.index(stop_auth)
        < compact.index(skipped_auth_cleanup)
        < compact.index(aggregate)
    ), f"{band} boot rollback must stop VIFs before gated authenticator cleanup"

# LAN STP is a boot-time bridge mutation: an unreadable selector must not be
# collapsed into the legacy "not disabled" result and must skip both writes.
boot_services_compact = "".join(boot_services.split())
# VPN startup logs its captured failure before aggregating the result. Keep
# the errno propagation contract ordered without requiring adjacent calls.
vpn_start_launch = boot_services_compact.index(
    "errno=0;vpn_start_status=start_vpn_server();"
)
vpn_start_errno_capture = boot_services_compact.index(
    "vpn_start_errno=errno;", vpn_start_launch
)
vpn_start_failure_diagnostic = boot_services_compact.index(
    'if(vpn_start_status!=0)logmessage(LOGNAME,"VPNserverbootstartupfailed(status=%d,errno=%d)",vpn_start_status,vpn_start_errno);',
    vpn_start_errno_capture,
)
vpn_start_aggregate = boot_services_compact.index(
    "start_status=rc_service_start_status_with_errno(start_status,vpn_start_status,vpn_start_errno);",
    vpn_start_failure_diagnostic,
)
assert (
    vpn_start_launch
    < vpn_start_errno_capture
    < vpn_start_failure_diagnostic
    < vpn_start_aggregate
)

for status_var, errno_var, setter, diagnostic in (
    ("bridge_stp_status", "bridge_stp_errno", "br_set_stp(IFNAME_BR, 1)",
     "LAN bridge STP enable failed"),
    ("bridge_forward_delay_status", "bridge_forward_delay_errno", "br_set_fd(IFNAME_BR, 15)",
     "LAN bridge forward-delay configuration failed"),
):
    call_at = boot_services.index(f"{status_var} = {setter};")
    clear_at = boot_services.rfind("errno = 0;", 0, call_at)
    capture_at = boot_services.index(f"{errno_var} = errno;", call_at)
    log_at = boot_services.index(diagnostic, capture_at)
    aggregate_at = boot_services.index(
        "rc_service_start_status_with_errno(", log_at
    )
    assert clear_at < call_at < capture_at < log_at < aggregate_at
    assert (
        f"start_status, {status_var}, {errno_var});"
    ) in boot_services[aggregate_at:aggregate_at + 220]
assert "rc_first_service_start_status(start_status, bridge_stp_status)" not in boot_services
assert "rc_first_service_start_status(start_status, bridge_forward_delay_status)" not in boot_services

lan_stp_read = 'lan_stp_read_status=service_nvram_match_status("lan_stp","0",0,&lan_stp_disabled);'
assert boot_services_compact.count(lan_stp_read) == 1
lan_stp_read_at = boot_services_compact.index(lan_stp_read)
lan_stp_error_at = boot_services_compact.index("if(lan_stp_read_status!=0)", lan_stp_read_at)
lan_stp_enable_at = boot_services_compact.index("elseif(!lan_stp_disabled)", lan_stp_error_at)
lan_stp_config_at = boot_services_compact.index("br_set_stp(IFNAME_BR,1)", lan_stp_enable_at)
lan_forward_delay_at = boot_services_compact.index("br_set_fd(IFNAME_BR,15)", lan_stp_config_at)
assert lan_stp_read_at < lan_stp_error_at < lan_stp_enable_at < lan_stp_config_at < lan_forward_delay_at
lan_stp_error_block = boot_services.split("if (lan_stp_read_status != 0)", 1)[1].split(
    "else if (!lan_stp_disabled)", 1
)[0]
assert "cannot read LAN STP selector; refusing bridge STP changes" in lan_stp_error_block
lan_stp_error_block_compact = "".join(lan_stp_error_block.split())
assert "rc_first_service_start_status(start_status,lan_stp_read_status)" in lan_stp_error_block_compact
assert 'nvram_match("lan_stp", "0")' not in boot_services
watchdog_start = services_source.split("int" + chr(10) + "start_watchdog_cpu(void)", 1)[1].split(chr(10) + "}", 1)[0]
common_source = (root / "trunk/user/rc/src/common_ex.c").read_text()
module_load_policy = (root / "trunk/user/rc/src/wireless_module_load_policy.h").read_text()
module_load_test = (root / "trunk/user/rc/src/tests/wireless_module_load_policy.c").read_text()
module_load_start = common_source.split("int" + chr(10) + "module_smart_load(", 1)[1].split(
    chr(10) + "}", 1
)[0]
module_probe_pos = module_load_start.index("module_status = is_module_loaded_status(module_name)")
module_preflight_pos = module_load_start.index("if (!rc_module_load_probe_allows_attempt(module_status))")
module_modprobe_pos = module_load_start.index('argv[argc++] = "modprobe"')
assert module_probe_pos < module_preflight_pos < module_modprobe_pos
assert "is_module_loaded(module_name)" not in module_load_start
assert "rc_module_load_probe_allows_attempt" in module_load_policy
assert "return module_status == 0;" in module_load_policy
assert "test_load_preflight_requires_confirmed_absence" in module_load_test
assert "rc_module_load_probe_allows_attempt(-EIO) == 0" in module_load_test
assert "return 0;" in module_load_start
assert "return (ret == 0) ? 1 : 0;" in module_load_start
assert watchdog_start.index('module_smart_load("rt_timer_wdg", NULL)') < watchdog_start.index(
    'module_status = is_module_loaded_status("rt_timer_wdg")'
)
assert "if (!module_smart_load(" not in watchdog_start
assert "module_start_status = rc_watchdog_cpu_module_start_status(module_status);" in watchdog_start
assert "if (module_start_status != 0)" in watchdog_start
assert "if (module_status < 0)" in watchdog_start
assert "CPU watchdog module state probe failed (errno=%d)" in watchdog_start
assert "CPU watchdog module startup failed (status=%d)" in watchdog_start
watchdog_status_check_at = watchdog_start.index(
    "module_start_status = rc_watchdog_cpu_module_start_status(module_status);"
)
watchdog_failure_at = watchdog_start.index("if (module_start_status != 0)")
watchdog_diagnostic_at = watchdog_start.index(
    "CPU watchdog module startup failed (status=%d)"
)
watchdog_errno_restore_at = watchdog_start.index(
    "errno = module_start_status;", watchdog_diagnostic_at
)
watchdog_status_return_at = watchdog_start.index(
    "return module_start_status;", watchdog_errno_restore_at
)
assert (
    watchdog_status_check_at < watchdog_failure_at < watchdog_diagnostic_at
    < watchdog_errno_restore_at < watchdog_status_return_at
)
assert "return 0;" in watchdog_start
assert "probe_error = rc_watchdog_cpu_module_probe_error(module_status);" not in watchdog_start
assert "is_module_loaded_status(const char *module_name)" in common_source
assert "return is_module_loaded_status(module_name) > 0;" in common_source
watchdog_cpu_boot_contract = (
    "errno=0;"
    "watchdog_cpu_start_status=start_watchdog_cpu();"
    "watchdog_cpu_start_errno=errno;"
    "start_status=rc_service_start_status_with_errno("
    "start_status,watchdog_cpu_start_status,watchdog_cpu_start_errno);"
)
assert watchdog_cpu_boot_contract in boot_services_compact
assert "rc_first_service_start_status(start_status,start_watchdog_cpu())" not in boot_services_compact
assert start_8021x_rt.index('start_status = eval("rtinicapd"') < start_8021x_rt.index(
    '802.1X 2.4GHz authenticator launch failed'
)
stop_8021x_wl = wifi_source.split("int\nstop_8021x_wl(void)", 1)[1].split("\n}", 1)[0]
stop_8021x_rt = wifi_source.split("int\nstop_8021x_rt(void)", 1)[1].split("\n}", 1)[0]
stop_8021x_all = wifi_source.split("int\nstop_8021x_all(void)", 1)[1].split("\n}", 1)[0]
stop_8021x_helper = wifi_source.split(
    "static int\nwireless_stop_8021x_service(const char *process_name)", 1
)[1].split("\n}\n\nint\nstop_8021x_wl", 1)[0]
assert "kill_services(svcs, 3, 1)" in stop_8021x_helper
assert "process_inventory_scan(process_name, &snapshot)" in stop_8021x_helper
assert "scan_error = snapshot.error;" in stop_8021x_helper
assert "process_snapshot_release(&snapshot);" in stop_8021x_helper
assert "wireless_restart_authenticator_stop_status(" in stop_8021x_helper
assert 'return wireless_stop_8021x_service("rt2860apd");' in stop_8021x_wl
assert "return 0;" in stop_8021x_wl
assert 'return wireless_stop_8021x_service("rtinicapd");' in stop_8021x_rt
stop_all_compact = "".join(stop_8021x_all.split())
assert stop_all_compact.index("wl_status=stop_8021x_wl();") < stop_all_compact.index(
    "rt_status=stop_8021x_rt();"
)
assert "if(wl_status!=0)" in stop_all_compact
assert "if(rt_status!=0)" in stop_all_compact
assert "returnwl_status;" in stop_all_compact
assert "returnrt_status;" in stop_all_compact
wireless_restart_policy = (
    root / "trunk/user/rc/src/wireless_restart_policy.h"
).read_text()
wireless_restart_tests = (
    root / "trunk/user/rc/src/tests/wireless_restart_policy.c"
).read_text()
assert "wireless_restart_authenticator_stop_status" in wireless_restart_policy
assert "test_authenticator_stop_requires_absent_postcondition" in wireless_restart_tests
restart_wifi_wl = wifi_source.split("restart_wifi_wl(int radio_on, int need_reload_conf)", 1)[1].split(
    "\nint\nrestart_wifi_rt", 1
)[0]
restart_wifi_rt = wifi_source.split("restart_wifi_rt(int radio_on, int need_reload_conf)", 1)[1].split(
    "\nint\n", 1
)[0]
restart_wifi_wl_compact = "".join(restart_wifi_wl.split())
restart_wifi_rt_compact = "".join(restart_wifi_rt.split())
for restart, band, own_auth_stop, peer_auth_stop in (
    (restart_wifi_wl_compact, "wl", "stop_status=stop_8021x_wl();", "stop_status=stop_8021x_rt();"),
    (restart_wifi_rt_compact, "rt", "stop_status=stop_8021x_rt();", "stop_status=stop_8021x_wl();"),
):
    if band == "wl":
        radio_stop_calls = (
            "stop_status=stop_wifi_all_wl();",
            "stop_status=stop_wifi_all_rt();",
        )
        marker_name = "reload_svc_wl"
        start_call = "start_status=start_wifi_ap_wl_with_mode_snapshot_and_cleanup_status(radio_on,wl_mode_x,&startup_cleanup_status);"
    else:
        radio_stop_calls = (
            "stop_status=stop_wifi_all_rt();",
            "stop_status=stop_wifi_all_wl();",
        )
        marker_name = "reload_svc_rt"
        start_call = "start_status=start_wifi_ap_rt_with_mode_snapshot_and_cleanup_status(radio_on,rt_mode_x,is_ap_mode,&startup_cleanup_status);"

    radio_stop_positions = [restart.index(call) for call in radio_stop_calls]
    radio_stop_guards = [
        restart.index("if(stop_status<0){", position + len(call))
        for call, position in zip(radio_stop_calls, radio_stop_positions)
    ]
    radio_stop_recoveries = [
        restart.index("wireless_restart_recover_after_stop_failure(", guard)
        for guard in radio_stop_guards
    ]
    radio_stop_returns = [
        restart.index("errno=-stop_status;returnstop_status;", recovery)
        for recovery in radio_stop_recoveries
    ]
    assert all(
        position < guard < recovery < result
        for position, guard, recovery, result in zip(
            radio_stop_positions, radio_stop_guards,
            radio_stop_recoveries, radio_stop_returns,
        )
    )
    own_auth_stop_position = restart.index(own_auth_stop)
    own_auth_guard_position = restart.index("if(stop_status!=0)", own_auth_stop_position)
    peer_auth_stop_position = restart.index(peer_auth_stop, own_auth_guard_position)
    peer_auth_guard_position = restart.index("if(stop_status!=0)", peer_auth_stop_position)
    peer_reload_gate_position = restart.rindex(
        "if(need_reload_conf){", 0, peer_auth_stop_position
    )

    marker_call = (
        "wireless_restart_publish_marker(need_reload_conf,"
        + chr(34) + marker_name + chr(34)
        + ",nvram_set_int_temp)"
    )
    marker_position = restart.index(marker_call)
    error_position = restart.index("if(marker_status!=0)", marker_position)
    errno_capture = "restart_errno=wireless_restart_failure_errno(marker_status,errno)"
    errno_position = restart.index(errno_capture, error_position)
    merge_call = (
        "if(restart_status==0)"
        "restart_status=wireless_restart_failure_status(marker_status,restart_errno);"
    )
    merge_position = restart.index(merge_call, error_position)
    start_position = restart.index(start_call)
    start_gate_position = restart.index("if(start_status<0){", start_position)
    start_wds = restart.index(
        ("if(start_status==0){errno=0;start_status=start_wifi_wds_wl_with_mode_snapshot_and_cleanup_status(radio_on,wl_mode_x,&startup_cleanup_status);}" if band == "wl" else "if(start_status==0){errno=0;start_status=start_wifi_wds_rt_with_mode_snapshot_and_cleanup_status(radio_on,rt_mode_x,&startup_cleanup_status);}"),
        start_position,
    )
    start_apcli = restart.index(
        ("if(start_status==0){errno=0;start_status=start_wifi_apcli_wl_internal(radio_on,1,wl_mode_x,&wl_apcli_snapshot,&startup_cleanup_status);}" if band == "wl" else "if(start_status==0){errno=0;start_status=start_wifi_apcli_rt_internal(radio_on,1,rt_mode_x,&rt_apcli_snapshot,&startup_cleanup_status);}"),
        start_wds,
    )
    auth_start = restart.index(
        "auth_start_status=start_8021x_" + band + "();", start_gate_position
    )

    assert max(radio_stop_returns) < own_auth_stop_position < own_auth_guard_position
    assert own_auth_guard_position < peer_reload_gate_position < peer_auth_stop_position
    assert peer_auth_stop_position < peer_auth_guard_position < marker_position
    assert (
        marker_position < error_position < errno_position < merge_position
        < start_position < start_wds < start_apcli < start_gate_position < auth_start
    )
    assert "returnmarker_status;" not in restart[marker_position:start_position]
assert "DBDC rollback could not stop the 5GHz 802.1X daemon" in restart_wifi_wl
assert "DBDC rollback could not stop the 2.4GHz 802.1X daemon" in restart_wifi_rt
assert "auth_start_status = start_8021x_wl();" in restart_wifi_wl
assert "auth_start_status = start_8021x_rt();" in restart_wifi_rt
assert "wireless restart aborted: 802.1X authenticator launch failed" in restart_wifi_wl
assert "wireless restart aborted: 802.1X authenticator launch failed" in restart_wifi_rt
for band, block in (("5GHz", restart_wifi_wl), ("2.4GHz", restart_wifi_rt)):
    assert "int iappd_restart_status, iappd_restart_errno;" in block
    system_call = 'iappd_restart_status = system("/usr/bin/iappd.sh restart");'
    errno_capture = "iappd_restart_errno = errno;"
    status_normalize = (
        "iappd_restart_status = wireless_restart_system_status("
        "iappd_restart_status, iappd_restart_errno);"
    )
    assert system_call in block
    assert errno_capture in block
    assert "".join(status_normalize.split()) in "".join(block.split())
    assert "if (iappd_restart_status != 0)" in block
    message = "Ralink IAPP restart after " + band + " wireless restart failed (status=%d, errno=%d)"
    assert message in block
    message_at = block.index(message)
    log_start = block.rfind("logmessage(LOGNAME,", 0, message_at)
    log_end = block.index(");", message_at)
    assert "iappd_restart_status, iappd_restart_errno" in block[log_start:log_end]
    assert "isolation_status = wireless_radio_restart_status(" in block
    assert "iappd_restart_status);" in block
    assert block.count('system("/usr/bin/iappd.sh restart")') == 1
    # The status normalizer call is split across source lines. Check the
    # ordering against a whitespace-free view, while retaining the raw-source
    # assertions above for the diagnostic and call-site spelling.
    block_compact = "".join(block.split())
    system_call_compact = "".join(system_call.split())
    errno_capture_compact = "".join(errno_capture.split())
    status_normalize_compact = "".join(status_normalize.split())
    system_at = block_compact.index(system_call_compact)
    clear_at = block_compact.rfind("errno=0;", 0, system_at)
    capture_at = block_compact.index(errno_capture_compact, system_at)
    normalize_at = block_compact.index(status_normalize_compact, capture_at)
    failure_at = block_compact.index("if(iappd_restart_status!=0)", normalize_at)
    merge_at = block_compact.index(
        "isolation_status=wireless_radio_restart_status(", failure_at
    )
    system_failure_errno = block_compact.index(
        "restart_errno=wireless_restart_system_failure_errno(iappd_restart_status,iappd_restart_errno);",
        capture_at,
    )
    errno_restore = block_compact.index(
        "rc_service_lifecycle_restore_errno(restart_errno>0?restart_errno:EIO);",
        merge_at,
    )
    return_status = block_compact.index("returnresult_status;", errno_restore)
    assert (
        clear_at < system_at < capture_at < system_failure_errno
        < normalize_at < failure_at < merge_at < errno_restore < return_status
    )
assert "wireless_restart_system_status(int system_status, int saved_errno)" in (
    root / "trunk/user/rc/src/wireless_restart_policy.h"
).read_text()
restart_policy_test = (root / "trunk/user/rc/src/tests/wireless_restart_policy.c").read_text()
assert "test_system_status_preserves_wait_status_and_errno" in restart_policy_test
assert "test_system_status_preserves_wait_status_and_errno()" in restart_policy_test
assert "test_first_failure_errno_is_not_replaced_by_later_cleanup" in restart_policy_test
assert "wireless_restart_system_failure_errno" in restart_policy_test
radio_policy_test = (root / "trunk/user/rc/src/tests/wireless_radio_policy.c").read_text()
radio_policy_header = (root / "trunk/user/rc/src/wireless_radio_policy.h").read_text()
assert "wireless_radio_restart_status(int previous_status, int operation_status)" in radio_policy_header
assert "test_restart_failure_wait_status_is_normalized_and_sticky" in radio_policy_test
assert "wireless_radio_restart_status(0, 256) >= 0" in radio_policy_test
assert "wireless_radio_restart_status(-EACCES, 256) != -EACCES" in radio_policy_test
shutdown_router = rc_source.split("shutdown_router(int level)", 1)[1].split("\n}\n", 1)[0]
shutdown_compact = "".join(shutdown_router.split())
assert "stop_8021x_all()" not in shutdown_compact
assert "auth_stop_status==0" in shutdown_compact
assert "intauth_stop_status,wl_auth_stop_status,rt_auth_stop_status;" in shutdown_compact
for band, radio_stop, auth_gate, auth_stop, skipped in (
    ("5GHz", "wifi_wl_stop_status=stop_wifi_all_wl();",
     "if(wireless_auth_cleanup_authenticator_allowed(wifi_wl_stop_status)){",
     "wl_auth_stop_status=stop_8021x_wl();",
     "else{wl_auth_stop_status=-ECANCELED;"),
    ("2.4GHz", "wifi_rt_stop_status=stop_wifi_all_rt();",
     "if(wireless_auth_cleanup_authenticator_allowed(wifi_rt_stop_status)){",
     "rt_auth_stop_status=stop_8021x_rt();",
     "else{rt_auth_stop_status=-ECANCELED;"),
):
    markers = (radio_stop, auth_gate, auth_stop, skipped)
    assert all(marker in shutdown_compact for marker in markers), (
        band + " shutdown 802.1X/radio gate missing"
    )
    positions = [shutdown_compact.index(marker) for marker in markers]
    assert positions == sorted(positions), (
        band + " shutdown must confirm band VIF teardown before stopping 802.1X"
    )
assert "auth_stop_status=rc_first_service_start_status(wl_auth_stop_status,rt_auth_stop_status);" in shutdown_compact
assert "wifi_wl_stop_status != 0" in shutdown_router
assert "wifi_rt_stop_status != 0" in shutdown_router
assert "int lan_stop_status = 0;" in shutdown_router
assert "lan_stop_status = stop_lan(is_ap_mode);" in shutdown_router
assert "if (lan_stop_status != 0)" in shutdown_router
assert "lan_stop_status == 0" in shutdown_router
assert 'LAN shutdown incomplete; continuing power-down without storage persistence' in shutdown_router
assert shutdown_router.count("stop_lan(is_ap_mode);") == 1
mtd_gate_pos = shutdown_router.index("storage_remove_status == 0")
assert shutdown_router.index("wifi_wl_stop_status = stop_wifi_all_wl();") < mtd_gate_pos
assert shutdown_router.index("wifi_rt_stop_status = stop_wifi_all_rt();") < mtd_gate_pos
lan_stop_pos = shutdown_router.index("lan_stop_status = stop_lan(is_ap_mode);")
assert shutdown_router.index("wifi_wl_stop_status = stop_wifi_all_wl();") < lan_stop_pos < mtd_gate_pos
assert lan_stop_pos < shutdown_router.index("rwfs_unmount_status = umount_rwfs_partition();")
assert shutdown_router.index("if (lan_stop_status != 0)") < mtd_gate_pos
assert shutdown_router.count("stop_lan(is_ap_mode);") == 1
assert shutdown_router.count("stop_wifi_all_wl();") == 1
assert shutdown_router.count("stop_wifi_all_rt();") == 1
assert shutdown_router.index("wifi_wl_stop_status = stop_wifi_all_wl();") < shutdown_router.index(
    "wl_auth_stop_status = stop_8021x_wl();"
)
assert shutdown_router.index("wifi_rt_stop_status = stop_wifi_all_rt();") < shutdown_router.index(
    "rt_auth_stop_status = stop_8021x_rt();"
)
assert '"trunk/user/rc/src/net_wifi.c"' in process_workflow
assert '"trunk/user/rc/src/rc.c"' in process_workflow
assert '"trunk/user/rc/src/common_ex.c"' in process_workflow
assert '"trunk/user/rc/src/rc.h"' in process_workflow
assert '"trunk/user/rc/src/char_to_ascii_policy.h"' in process_workflow
assert '"trunk/user/rc/src/tests/char_to_ascii_policy.c"' in process_workflow

auth_source = (root / "trunk/user/rc/src/auth.c").read_text()
auth_stop_kabinet = c_function_body(auth_source, "int stop_auth_kabinet(void)")
auth_stop_eapol = c_function_body(auth_source, "int stop_auth_eapol(void)")
auth_start_eapol = c_function_body(
    auth_source,
    "static int start_auth_eapol_internal(char *ifname, int unit, int eap_algo, int skip_if_unconfigured)",
)
auth_start_eapol_wrapper = c_function_body(
    auth_source, "start_auth_eapol(char *ifname, int unit, int eap_algo)"
)
auth_start_eapol_restore = c_function_body(
    auth_source, "start_auth_eapol_restore(int unit)"
)
auth_start_kabinet = c_function_body(auth_source, "int start_auth_kabinet(void)")
auth_nvram_get = c_function_body(auth_source, "auth_kabinet_nvram_get(void *context")
auth_read_value = c_function_body(auth_source, "auth_kabinet_read_value(void *context")
auth_start_service = c_function_body(auth_source, "auth_kabinet_start_service(void *context")
auth_policy = (root / "trunk/user/rc/src/auth_kabinet_restart_policy.h").read_text()
assert "return kill_services(svcs, 3, 1);" in auth_stop_kabinet
assert "return kill_services(svcs, 3, 1);" in auth_stop_eapol
assert "auth_kabinet_restart_with_ops(" in auth_start_kabinet
assert "nvram_safe_get(" not in auth_start_kabinet
assert "nvram_transaction_get((struct nvram_transaction *)context" in auth_nvram_get
assert "nvram_get_checked(name, value)" not in auth_nvram_get
assert "eapol_start_config_snapshot_read_with(" in auth_start_eapol
assert "eapol_start_config_snapshot_select_ifname(" in auth_start_eapol
assert "rc_wan_nvram_copy_value(auth_kabinet_nvram_get" in auth_read_value
assert 'eval("/usr/sbin/lanauth", "-f", credential_path)' in auth_start_service
auth_start_service_compact = " ".join(auth_start_service.split())
assert 'eval("/usr/sbin/lanauth", "-s", gateway, "-f", credential_path)' in auth_start_service_compact
assert '"-p", password' not in auth_start_service
auth_credential_writer = c_function_body(
    auth_source, "auth_kabinet_write_password_file("
)
assert "mkstemp(temporary_path)" in auth_credential_writer
assert "fchmod(fd, S_IRUSR | S_IWUSR)" in auth_credential_writer
assert "write(fd, password + written" in auth_credential_writer
assert "fsync(fd)" in auth_credential_writer
assert "memset(credential_path, 0, sizeof(credential_path))" in auth_source

auth_policy_body = auth_policy.split("auth_kabinet_restart_with_ops(", 1)[1].split("\n}", 1)[0]
assert auth_policy_body.index("AUTH_KABINET_GATEWAY_KEY") < auth_policy_body.index("AUTH_KABINET_PASSWORD_KEY")
assert auth_policy_body.index("AUTH_KABINET_PASSWORD_KEY") < auth_policy_body.index("stop_service(context)") < auth_policy_body.index("start_service(context, gateway, password)")
assert "memset(password, 0, password_size)" in auth_policy_body
assert "memset(gateway, 0, gateway_size)" in auth_policy_body

eapol_snapshot_policy = (root / "trunk/user/rc/src/eapol_start_config_snapshot_policy.h").read_text()
eapol_snapshot_test = (root / "trunk/user/rc/src/tests/eapol_start_config_snapshot_policy.c").read_text()
assert '#include "eapol_start_config_snapshot_policy.h"' in auth_source
assert "eapol_start_config_snapshot_read_with(" in eapol_snapshot_policy
assert "rc_wan_nvram_copy_snapshot(" in eapol_snapshot_policy
assert "auth_eapol_nvram_transaction_begin" in auth_source
assert "auth_eapol_nvram_transaction_end" in auth_source
for key in ("wan%d_proto", "wan%d_ifname", "wan%d_auth_mode",
            "wan%d_auth_user", "wan%d_auth_pass", "wan%d_modem_dev"):
    assert key in eapol_snapshot_policy
compact_eapol_snapshot_policy = "".join(eapol_snapshot_policy.split())
assert 'fields[0].param_name="wan_route_x"' in compact_eapol_snapshot_policy
assert "field_count=6;" in compact_eapol_snapshot_policy
assert "field_count=7;" in compact_eapol_snapshot_policy
assert "rc_wan_nvram_copy_snapshot(fields,field_count" in compact_eapol_snapshot_policy
assert "usb_modem_wan_parse_devnum_status(" in compact_eapol_snapshot_policy
assert "if(snapshot->modem_devnum!=0)returnEAGAIN;" in compact_eapol_snapshot_policy
assert "volatileunsignedchar*bytes" in compact_eapol_snapshot_policy
assert "for(i=0;i<sizeof(*snapshot);++i)bytes[i]=0;" in compact_eapol_snapshot_policy
assert compact_eapol_snapshot_policy.count(
    "eapol_start_config_snapshot_clear(&candidate)"
) == 2
assert "eapol_start_config_snapshot_clear(snapshot)" in compact_eapol_snapshot_policy
for marker in (
    "test_rollback_uses_interface_from_credential_snapshot",
    "test_normal_start_rejects_stale_caller_interface",
    "test_all_inputs_are_one_generation",
    "test_stale_protocol_interface_and_disabled_mode",
    "test_ap_mode_is_rejected",
    "test_invalid_interface_fails_closed",
    "test_read_failure_closes_and_clears",
    "test_close_failure_clears_snapshot",
    "test_snapshot_clear_wipes_full_buffer",
    "test_modem_identity_interleaving_is_rejected",
):
    assert marker in eapol_snapshot_test

assert "start_auth_eapol_internal(ifname, unit, eap_algo, 0)" in auth_start_eapol_wrapper
assert "start_auth_eapol_internal(NULL, unit, 0, 1)" in auth_start_eapol_restore
assert "get_wan_unit_value_copy_status(" not in auth_start_eapol
assert "auth_eapol_read_config_snapshot(" not in auth_source
assert "eapol_start_config_snapshot_read_with(" in auth_start_eapol
assert auth_start_eapol.index("eapol_start_config_snapshot_read_with(") < auth_start_eapol.index(
    "eapol_start_config_snapshot_select_ifname("
)
auth_snapshot_read = auth_start_eapol.index("eapol_start_config_snapshot_read_with(")
auth_temp_write = auth_start_eapol.index("write_wpa_config_temp(")
auth_stop = auth_start_eapol.index("ret = stop_auth_eapol();")
auth_stop_gate = auth_start_eapol.index("if (ret != 0)", auth_stop)
auth_publish = auth_start_eapol.index("rename(wpa_conf_temp, wpa_conf)")
auth_launch = auth_start_eapol.index("wpa_eapol_start_with_rollback(")
auth_cli_launch = auth_start_eapol.index(
    "wpa_eapol_start_with_rollback(", auth_launch + 1
)
assert auth_snapshot_read < auth_temp_write < auth_stop < auth_stop_gate < auth_publish < auth_launch < auth_cli_launch
assert auth_start_eapol.count("wpa_eapol_start_with_rollback(") == 2
assert "if (use_snapshot_ifname)" in auth_start_eapol
assert "wpa_argv[6] = ifname" in auth_start_eapol
assert "cli_argv[3] = ifname" in auth_start_eapol
assert "eapol_eval_argv, eapol_stop_rollback, wpa_argv" in auth_start_eapol
assert "eapol_eval_argv, eapol_stop_rollback, cli_argv" in auth_start_eapol
assert "wpa_supplicant launch failed" in auth_start_eapol
assert "wpa_cli event handler failed to start" in auth_start_eapol
assert 'get_wan_unit_value(unit, "auth_user")' not in auth_start_eapol
assert 'get_wan_unit_value(unit, "auth_pass")' not in auth_start_eapol
assert 'fopen(wpa_conf, "w")' not in auth_start_eapol

auth_config_writer = c_function_body(auth_source, "write_wpa_config_temp(")
assert "mkstemp(temporary_path)" in auth_config_writer
assert "fchmod(fd, S_IRUSR | S_IWUSR)" in auth_config_writer
assert "fsync(fileno(fp))" in auth_config_writer
assert "wpa_eapol_config_write_quoted(fp, username)" in auth_config_writer
assert "wpa_eapol_config_write_quoted(fp, password)" in auth_config_writer

auth_start_policy = (root / "trunk/user/rc/src/eapol_start_policy.h").read_text()
auth_start_test = (root / "trunk/user/rc/src/tests/eapol_start_policy.c").read_text()
assert '#include "eapol_start_policy.h"' in auth_source
assert "errno = start_errno" in auth_start_policy
for marker in ("test_failed_launch_cleans_up_and_preserves_errno",
               "test_cleanup_failure_does_not_mask_launch_error",
               "test_success_skips_cleanup",
               "test_invalid_callbacks_are_rejected"):
    assert marker in auth_start_test and marker + "() == 0" in auth_start_test
assert '"trunk/user/rc/src/auth.c"' in process_workflow
assert '"trunk/user/rc/src/auth.c"' in xy_workflow

lanauth_source = (root / "trunk/user/lanauth/src/lanauth.c").read_text()
lanauth_policy = (root / "trunk/user/lanauth/src/lanauth_credential_file_policy.h").read_text()
lanauth_privilege_policy = (root / "trunk/user/lanauth/src/lanauth_privilege_drop_policy.h").read_text()
lanauth_privilege_test = (root / "trunk/user/lanauth/src/tests/lanauth_privilege_drop_policy.c").read_text()
lanauth_main = c_function_body(lanauth_source, "int main(int argc, char **argv)")
lanauth_drop = c_function_body(lanauth_source, "lanauth_drop_privileges(")
assert "requested_uid = (uid_t)atoi(optarg)" in lanauth_main
assert "requested_gid = (gid_t)atoi(optarg)" in lanauth_main
assert "setuid(atoi(optarg))" not in lanauth_main
assert "setgid(atoi(optarg))" not in lanauth_main
assert lanauth_main.index("lanauth_read_private_password_file(") < lanauth_main.index("lanauth_drop_privileges(") < lanauth_main.index("daemon(0, 0)")
assert "setgid(gid)" in lanauth_source
assert "setuid(uid)" in lanauth_source
assert "lanauth_apply_privilege_drop_with_ops(" in lanauth_drop
lanauth_privilege_body = c_function_body(lanauth_privilege_policy, "lanauth_apply_privilege_drop_with_ops(")
assert lanauth_privilege_body.index("set_gid(context, gid)") < lanauth_privilege_body.index("set_uid(context, uid)")
for case in ("test_group_is_applied_before_user_and_option_order_is_irrelevant",
             "test_group_failure_prevents_user_drop",
             "test_user_failure_is_reported_after_group_drop",
             "test_unrequested_ids_are_not_changed",
             "test_missing_requested_callback_fails_closed"):
    assert case in lanauth_privilege_test
lanauth_io_policy = (root / "trunk/user/lanauth/src/lanauth_socket_io_policy.h").read_text()
lanauth_io_test = (root / "trunk/user/lanauth/src/tests/lanauth_socket_io_policy.c").read_text()
lanauth_main = c_function_body(lanauth_source, "int main(int argc, char **argv)")
lanauth_tmread_start = lanauth_source.rindex("static int tmread(char *buf, int size, int timeout)")
lanauth_tmread = c_function_body(lanauth_source[lanauth_tmread_start:], "static int tmread(char *buf, int size, int timeout)")
assert "lanauth_read_exact_with_ops(" in lanauth_tmread
assert "return size;" in lanauth_tmread
assert "lanauth_write_all_with_ops(" in lanauth_main
assert "read(sock," not in lanauth_main
assert "write(sock, digest" not in lanauth_main
assert "redirected_gateip[ch]" in lanauth_main
assert "FD_ISSET(fd, &read_fds)" in lanauth_source
assert "completed < size" in lanauth_io_policy
assert "ECONNRESET" in lanauth_io_policy and "ETIMEDOUT" in lanauth_io_policy
assert "test_read_exact_reassembles_fragments" in lanauth_io_test
assert "test_partial_write_failure_requires_reconnect" in lanauth_io_test
assert "signal(SIGPIPE, SIG_IGN)" in lanauth_source
lanauth_signal_policy = (root / "trunk/user/lanauth/src/lanauth_signal_level_policy.h").read_text()
lanauth_signal_test = (root / "trunk/user/lanauth/src/tests/lanauth_signal_level_policy.c").read_text()
lanauth_auth1_start = lanauth_source.rindex("static void auth1()")
lanauth_auth1 = c_function_body(lanauth_source[lanauth_auth1_start:], "static void auth1()")
lanauth_auth2_start = lanauth_source.rindex("static void auth2()")
lanauth_auth2 = c_function_body(lanauth_source[lanauth_auth2_start:], "static void auth2()")
assert "static volatile sig_atomic_t level = 2;" in lanauth_source
assert "lanauth_auth1_level_character(level)" in lanauth_auth1
assert "lanauth_auth2_level_byte(level)" in lanauth_auth2
assert "level += '0'" not in lanauth_source and "level -= '0'" not in lanauth_source
assert "sig_atomic_t" in lanauth_signal_policy
assert "test_auth1_uses_ascii_level_snapshot" in lanauth_signal_test
assert "test_auth2_uses_binary_level_snapshot" in lanauth_signal_test
assert 'getopt(argc, argv, "iv:b:ns:p:f:l:u:g:")' in lanauth_source
assert "case 'f':" in lanauth_source
assert "lanauth_read_private_password_file(" in lanauth_source
assert "O_NOFOLLOW" in lanauth_policy
assert "(opened_stat.st_mode & 07777) != 0600" in lanauth_policy
assert "opened_stat.st_nlink != 1" in lanauth_policy
assert "opened_stat.st_uid != geteuid()" in lanauth_policy
assert "lstat(path, &named_stat)" in lanauth_policy
assert "unlink(path)" in lanauth_policy
auth_policy_body = auth_policy.split("auth_kabinet_restart_with_ops(", 1)[1].split("\n}", 1)[0]
assert auth_policy_body.index("AUTH_KABINET_GATEWAY_KEY") < auth_policy_body.index("AUTH_KABINET_PASSWORD_KEY")
assert auth_policy_body.index("AUTH_KABINET_PASSWORD_KEY") < auth_policy_body.index("stop_service(context)") < auth_policy_body.index("start_service(context, gateway, password)")
assert "memset(password, 0, password_size)" in auth_policy_body
assert "memset(gateway, 0, gateway_size)" in auth_policy_body
watchdog_source = (root / "trunk/user/rc/src/watchdog.c").read_text()
watchdog_process_policy = (root / "trunk/user/rc/src/watchdog_process_executable_policy.h").read_text()
watchdog_process_test = (root / "trunk/user/rc/src/tests/watchdog_process_executable_policy.c").read_text()
watchdog_signal_policy = (root / "trunk/user/rc/src/watchdog_signal_policy.h").read_text()
watchdog_signal_test = (root / "trunk/user/rc/src/tests/watchdog_signal_policy.c").read_text()
watchdog_identity = watchdog_source.split(
    "static int\nwatchdog_process_identity_matches(", 1
)[1].split("\n}\n", 1)[0]
assert watchdog_identity.count("readlink(path,") == 2
assert "watchdog_process_executable_path_samples_match(" in watchdog_identity
assert "watchdog_process_executable_path_samples_match(" in watchdog_process_policy
assert "test_executable_path_samples_must_be_stable" in watchdog_process_test
reboot_schedule = watchdog_source.split(
    "int timecheck_reboot(char *activeSchedule)", 1
)[1].split("\n}\n", 1)[0]
assert '"timezone_env_policy.h"' in watchdog_source
assert 'nvram_get_checked("time_zone_x", &time_zone)' in reboot_schedule
assert "rc_timezone_env_format_status(" in reboot_schedule
assert 'setenv("TZ", timezone_env + 3, 1)' in reboot_schedule
assert "tzset();" in reboot_schedule
assert 'nvram_safe_get("time_zone_x")' not in reboot_schedule
timezone_read = reboot_schedule.index('nvram_get_checked("time_zone_x", &time_zone)')
timezone_validate = reboot_schedule.index("rc_timezone_env_format_status(")
timezone_apply = reboot_schedule.index('setenv("TZ", timezone_env + 3, 1)')
clock_read = reboot_schedule.index("time(&now)")
assert timezone_read < timezone_validate < timezone_apply < clock_read
assert "cannot evaluate scheduled action because timezone is unavailable" in reboot_schedule
assert "time(&now) == (time_t)-1" in reboot_schedule
assert "timezone_env_policy.h" in process_workflow
assert "timezone_env_policy.h" in xy_workflow

timezone_policy = (root / "trunk/user/rc/src/timezone_env_policy.h").read_text()
timezone_test = (root / "trunk/user/rc/src/tests/timezone_env_policy.c").read_text()
# Kernel timezone retries must not be suppressed after a failed settimeofday().
kernel_timezone = c_function_body(rc_source, "setkernel_tz(void)")
assert '#include "timezone_env_policy.h"' in rc_source
assert "rc_timezone_kernel_cache_status(" in kernel_timezone
assert kernel_timezone.index("settimeofday(tvp, &tz)") < kernel_timezone.index(
    "rc_timezone_kernel_cache_status("
)
assert "tz_minuteswest_last = tz.tz_minuteswest" not in kernel_timezone
assert "static int tz_minuteswest_valid = 0;" in kernel_timezone
assert "rc_timezone_kernel_cache_needs_update(" in kernel_timezone
assert "tz_minuteswest_valid = 1;" in kernel_timezone
assert "rc_timezone_kernel_cache_needs_update(int cache_valid" in timezone_policy
assert "test_cache_validity_does_not_collide_with_negative_one_offset();" in timezone_test
assert "cannot update kernel timezone" in kernel_timezone
assert "if (syscall_status != 0)" in timezone_policy
assert "*cached_minuteswest = requested_minuteswest;" in timezone_policy
assert "test_kernel_timezone_cache_changes_only_after_success();" in timezone_test

timezone_env = c_function_body(rc_source, "setenv_tz(void)")
assert "intsetenv_tz(void)" in "".join(rc_source.split())
timezone_apply = timezone_env.index("rc_timezone_env_apply(timezone_env + 3)")
assert timezone_env.index("rc_timezone_env_format_status(") < timezone_apply
assert timezone_apply < timezone_env.index("return 0;")
assert 'setenv("TZ"' not in timezone_env
timezone_apply_policy = "rc_timezone_env_apply(const char *time_zone)"
assert timezone_apply_policy in timezone_policy
assert 'setenv("TZ", time_zone, 1)' in timezone_policy
assert timezone_policy.index('setenv("TZ", time_zone, 1)') < timezone_policy.index("tzset();")
assert "test_timezone_apply_refreshes_localtime_r();" in timezone_test
assert "return status;" in timezone_env
assert "return 0;" in timezone_env
assert "return status;" in kernel_timezone
assert "time(&now) == (time_t)-1" in kernel_timezone
assert "gmtime_r(&now, &gm)" in kernel_timezone and "!gmtime_r" in kernel_timezone
assert "localtime_r(&now, &local)" in kernel_timezone and "!localtime_r" in kernel_timezone
assert "gm_time = mktime(&gm)" in kernel_timezone
assert "local_time = mktime(&local)" in kernel_timezone
assert kernel_timezone.index("gmtime_r(&now, &gm)") < kernel_timezone.index("gm.tm_isdst = local.tm_isdst")
assert kernel_timezone.index("localtime_r(&now, &local)") < kernel_timezone.index("local.tm_isdst")
assert "rc_timezone_conversion_status(0, errno)" in kernel_timezone
assert "test_time_conversion_failures_have_deterministic_status();" in timezone_test
assert "rc_timezone_conversion_status(int conversion_succeeded, int saved_errno)" in timezone_policy
timezone_update = c_function_body(rc_source, "set_timezone(void)")
timezone_update_compact = "".join(timezone_update.split())
assert "status = setenv_tz();" in timezone_update
assert "rc_timezone_kernel_update_after_env(status,setkernel_tz)" in timezone_update_compact
assert "kernel_status = setkernel_tz();" not in timezone_update
assert "test_environment_failure_skips_kernel_timezone_update();" in timezone_test
assert "rc_timezone_kernel_update_after_env(int environment_status" in timezone_policy
assert "return status;" in kernel_timezone
boot_router = c_function_body(rc_source, "init_router(void)")
assert "int timezone_status = set_timezone();" in boot_router
assert "boot_services_status = rc_first_service_start_status(" in boot_router
assert "boot_services_status, timezone_status" in boot_router
detect_link_call = "int detect_link_start_status = start_detect_link();"
detect_link_call_at = boot_router.index(detect_link_call)
detect_link_errno_at = boot_router.index("int detect_link_start_errno = errno;", detect_link_call_at)
detect_link_log_at = boot_router.index("detect_link boot launch failed (status=%d, errno=%d)", detect_link_errno_at)
assert detect_link_call_at < detect_link_errno_at < detect_link_log_at
assert "detect_link_start_status, detect_link_start_errno);" in boot_router[detect_link_log_at:]
detect_internet_call = "int detect_internet_start_status = start_detect_internet(0);"
detect_internet_call_at = boot_router.index(detect_internet_call)
detect_internet_errno_at = boot_router.index("int detect_internet_start_errno = errno;", detect_internet_call_at)
detect_internet_log_at = boot_router.index("detect_internet boot launch failed (status=%d, errno=%d)", detect_internet_errno_at)
assert detect_internet_call_at < detect_internet_errno_at < detect_internet_log_at
assert "detect_internet_start_status, detect_internet_start_errno);" in boot_router[detect_internet_log_at:]
# system(3) returns a wait status, so capture errno immediately and use
# the system-command normalizer rather than the daemon/eval start normalizer.
copyscripts_call = 'copyscripts_wait_status = system("/usr/bin/copyscripts.sh");'
copyscripts_call_at = boot_router.index(copyscripts_call)
copyscripts_errno_clear_at = boot_router.rfind("errno = 0;", 0, copyscripts_call_at)
copyscripts_errno_capture_at = boot_router.index(
    "copyscripts_errno = errno;", copyscripts_call_at
)
copyscripts_normalize_at = boot_router.index(
    "copyscripts_status = rc_service_system_command_status(",
    copyscripts_errno_capture_at,
)
copyscripts_log_at = boot_router.index(
    "startup script/CA trust-store preparation failed (status=%d, wait_status=%d, errno=%d)",
    copyscripts_normalize_at,
)
copyscripts_merge_at = boot_router.index(
    "boot_services_status, copyscripts_status", copyscripts_log_at
)
assert (
    copyscripts_errno_clear_at < copyscripts_call_at
    < copyscripts_errno_capture_at < copyscripts_normalize_at
    < copyscripts_log_at < copyscripts_merge_at
)
assert "copyscripts_wait_status, copyscripts_errno);" in boot_router[
    copyscripts_normalize_at:copyscripts_log_at
]
assert "copyscripts_status, copyscripts_wait_status," in boot_router[
    copyscripts_log_at:copyscripts_merge_at
]
assert "test_boot_start_errno_aggregation_preserves_errno_and_first_failure" in service_status_test
assert boot_router.index("storage_load_time();") < boot_router.index(
    "int timezone_status = set_timezone();"
), "kernel timezone offset must be initialized after persisted clock restore"
time_restart = rc_source.split(
    "strcmp(entry->d_name, RCN_RESTART_TIME) == 0", 1
)[1].split("RCN_RESTART_SYSCTL", 1)[0]
assert "int timezone_status = set_timezone();" in time_restart
assert "action_result, timezone_status" in time_restart


# Persisted clock state is a privileged boot input: reject links, non-regular
# files, unsafe ownership/mode, incomplete reads and non-decimal timestamps.
storage_time_load = c_function_body(rc_source, "storage_load_time(void)")
storage_time_policy = (root / "trunk/user/rc/src/storage_time_file_policy.h").read_text()
storage_time_test = (root / "trunk/user/rc/src/tests/storage_time_file_policy.c").read_text()
assert '#include "storage_time_file_policy.h"' in rc_source
assert 'open("/etc/storage/system_time"' in storage_time_load
assert "O_NOFOLLOW" in storage_time_load and "O_NONBLOCK" in storage_time_load
assert "fstat(fd, &st)" in storage_time_load and "S_ISREG(st.st_mode)" in storage_time_load
assert "st_uid != geteuid()" in storage_time_load and "st_nlink != 1" in storage_time_load
assert "S_IWGRP | S_IWOTH" in storage_time_load
storage_time_load_compact = "".join(storage_time_load.split())
assert "rc_storage_time_parse_status(buffer,length,&storage_time)" in storage_time_load_compact
assert "strtoul(buf, NULL, 0)" not in storage_time_load
assert "if (stime(&adjusted_time) != 0)" in storage_time_load
assert "test_overflow_and_invalid_arguments_fail_closed();" in storage_time_test
httpd_probe = watchdog_source.split("static int\nhttpd_check_v2()", 1)[1].split(
    "\nstatic int\nrefresh_ntp(void)", 1
)[0]
busybox_config = (root / "trunk/configs/boards/busybox.config").read_text()
assert 'char probe_directory[] = "/tmp/watchdog-httpd-probe.XXXXXX";' in httpd_probe
assert "mkdtemp(probe_directory)" in httpd_probe
assert 'snprintf(probe_file, sizeof(probe_file)' in httpd_probe
assert 'wget -q -T 1 http://127.0.0.1:%d/httpd_check.htm -O %s' in httpd_probe
assert "fopen(probe_file" in httpd_probe
assert "unlink(probe_file)" in httpd_probe and "rmdir(probe_directory)" in httpd_probe
assert "probe_cleanup:" in httpd_probe
assert "httpd_check_result" not in watchdog_source
assert "httpd_check.htm -O %s &" not in httpd_probe
assert 'pids("wget")' not in httpd_probe
assert 'killall wget' not in httpd_probe
assert httpd_probe.index("mkdtemp(probe_directory)") < httpd_probe.index("doSystem(")
assert httpd_probe.index("doSystem(") < httpd_probe.index("fopen(probe_file")
assert httpd_probe.index("probe_cleanup:") < httpd_probe.index("unlink(probe_file)")
assert "CONFIG_FEATURE_WGET_TIMEOUT=y" in busybox_config
watchdog_httpd = watchdog_source.split("static void httpd_process_check(void)", 1)[1].split(
    "/* Sometimes, dnsmasq crashed, try to re-run it */", 1
)[0]
watchdog_dnsmasq = watchdog_source.split("static void\ndnsmasq_process_check(void)", 1)[1].split(
    "\n}\n", 1
)[0]
watchdog_start = watchdog_source.split("int\nstart_watchdog(void)", 1)[1].split(
    "\n}\n", 1
)[0]
watchdog_notify = watchdog_source.split("int\nnotify_watchdog_time(void)", 1)[1].split(
    "\n}\n", 1
)[0]
watchdog_wifi_notify = c_function_body(
    watchdog_source, "notify_watchdog_wifi(int is_5ghz)"
)
for body, service in ((watchdog_httpd, "httpd"), (watchdog_dnsmasq, "dnsmasq")):
    assert 'process_inventory_scan("{}", &snapshot)'.format(service) in body
    assert "scan_error = snapshot.error;" in body
    assert body.index("scan_error = snapshot.error;") < body.index("process_snapshot_release(&snapshot);")
    assert body.index("process_snapshot_release(&snapshot);") < body.index("process_presence_start_action_for_state(presence)")
    assert "pids(" not in body
assert "watchdog_process_scan(&snapshot, &scan_error)" in watchdog_start
assert "scan_error = snapshot.error;" in watchdog_start
assert watchdog_start.index("process_snapshot_release(&snapshot);") < watchdog_start.index("process_presence_start_action_for_state(presence)")
assert "pids(" not in watchdog_start
assert "is_dns_dhcpd_run()" not in watchdog_dnsmasq
assert "PROCESS_PRESENCE_START_ABORT" in watchdog_httpd
assert "restart_status = restart_httpd();" in watchdog_httpd
assert watchdog_httpd.count("restart_httpd();") == 1
assert "if (restart_status != 0)" in watchdog_httpd
assert "HTTPD recovery restart failed" in watchdog_httpd
assert "stop_httpd(" not in watchdog_httpd
assert "start_httpd(0)" not in watchdog_httpd
assert "killall -9 httpd" not in watchdog_httpd
assert "system(" not in watchdog_httpd

# Watchdog recovery must use the single-lock stop/start transaction, rather
# than reacquiring the process-associated record lock between public calls.
httpd_restart = c_function_body(services_source, "restart_httpd(void)")
assert 'httpd_lifecycle_lock_acquire_status("restart", &lock_fd)' in httpd_restart
httpd_stop = httpd_restart.index("stop_httpd_locked();")
httpd_inventory = httpd_restart.index(
    "stopped_state = httpd_process_presence(&scan_error);", httpd_stop
)
httpd_restart_gate = httpd_restart.index(
    "httpd_restart_can_start(stop_status, stopped_state)", httpd_inventory
)
assert httpd_stop < httpd_inventory < httpd_restart_gate < httpd_restart.index(
    "start_httpd_locked(1);"
)
assert "enum process_presence stopped_state;" in httpd_restart
assert "httpd_lifecycle_lock_finish(lock_fd, status, \"restart\")" in httpd_restart
assert "PROCESS_PRESENCE_START_ABORT" in watchdog_dnsmasq
assert "process_presence_absence_streak_update(" in watchdog_httpd
assert "process_presence_absence_streak_update(" in watchdog_dnsmasq
assert "httpd_missing = process_presence_absence_streak_update(" in watchdog_httpd
assert "dnsmasq_missing = process_presence_absence_streak_update(" in watchdog_dnsmasq
assert "dnsmasq_missing >= PROCESS_PRESENCE_ABSENCE_CONFIRMATIONS" in watchdog_dnsmasq
assert "httpd_missing++" not in watchdog_httpd
assert "dnsmasq_missing++" not in watchdog_dnsmasq
for recovery_body in (watchdog_httpd, watchdog_dnsmasq):
    streak_update = recovery_body.index("process_presence_absence_streak_update(")
    inventory_abort = recovery_body.index("if (action == PROCESS_PRESENCE_START_ABORT)")
    assert streak_update < inventory_abort
assert "PROCESS_PRESENCE_ABSENCE_CONFIRMATIONS 2" in (root / "trunk/user/rc/src/process_presence_start_policy.h").read_text()
assert "test_watchdog_recovery_requires_consecutive_confirmed_absence();" in (root / "trunk/user/rc/src/tests/process_presence_start_policy.c").read_text()
assert "dnsmasq_missing = 0;" in watchdog_dnsmasq
assert "PROCESS_PRESENCE_START_ABORT" in watchdog_start
assert "already_running = (action == PROCESS_PRESENCE_START_NOTIFY);" in watchdog_start
assert "if (!already_running)" in watchdog_start
assert "launch_status = eval(\"/sbin/watchdog\")" in watchdog_start
assert "if (launch_status != 0)" in watchdog_start
assert "watchdog launcher failed (status=%d)" in watchdog_start
assert "watchdog_rollback_failed_start(" in watchdog_start
assert watchdog_start.count("watchdog_rollback_failed_start(") == 6
assert "return launch_status;" not in watchdog_start
assert watchdog_start.index("if (!already_running)") < watchdog_start.index(
    "launch_status = eval(\"/sbin/watchdog\")"
) < watchdog_start.index("if (launch_status != 0)")
watchdog_start_stop = c_function_body(
    watchdog_source, "watchdog_start_rollback_stop(void *context)"
)
watchdog_start_scan = c_function_body(
    watchdog_source, "watchdog_start_rollback_scan(void *context, int *scan_error)"
)
watchdog_start_rollback = c_function_body(
    watchdog_source, "watchdog_rollback_failed_start(int start_status, int start_errno,"
)
assert "detached_daemon_start_rollback_with_grace_ops(" in watchdog_start_rollback
assert "watchdog_start_rollback_wait" in watchdog_start_rollback
assert "PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS" in watchdog_start_rollback
assert "3U" in watchdog_start_rollback
watchdog_start_rollback_wait = c_function_body(
    watchdog_source, "watchdog_start_rollback_wait(void *context, unsigned int seconds)"
)
assert "return service_wait_seconds(seconds);" in watchdog_start_rollback_wait
assert "detached_daemon_start_rollback_with_ops(" not in watchdog_start_rollback
assert "watchdog_start_rollback_stop" in watchdog_start_rollback
assert "watchdog_start_rollback_scan" in watchdog_start_rollback
assert "errno = saved_errno;" in watchdog_start_rollback
assert "return result;" in watchdog_start_rollback
assert "watchdog_process_signal_instances(SIGTERM" in watchdog_start_stop
assert "watchdog_process_signal_instances(SIGKILL" in watchdog_start_stop
assert "service_wait_seconds(3)" in watchdog_start_stop
assert "service_wait_seconds(1)" in watchdog_start_stop
assert "kill_services(" not in watchdog_start_stop
assert "watchdog_process_scan(&snapshot, scan_error)" in watchdog_start_scan
assert "process_snapshot_release(&snapshot)" in watchdog_start_scan
for marker in (
    'launch_errno, launch_errno, "launcher"',
    'wait_status, wait_errno, "initial readiness wait"',
    '-1, scan_error, "process inventory"',
    '-1, EIO, "invalid process inventory state"',
    'wait_status, wait_errno, "retry readiness wait"',
    '-1, ETIMEDOUT, "readiness timeout"',
):
    assert marker in watchdog_start, marker
assert '#include "service_wait_policy.h"' in watchdog_source
assert "watchdog_start_probe_wait(unsigned int seconds)" in watchdog_source
assert "watchdog_start_probe_wait(" in watchdog_start
assert "PROCESS_PRESENCE_START_INITIAL_WAIT_SECONDS" in watchdog_start
assert "PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS" in watchdog_start
assert "PROCESS_PRESENCE_START_PROBE_ATTEMPTS" in watchdog_start
assert watchdog_start.count("watchdog_process_scan(&snapshot, &scan_error)") == 1
assert "process_presence_start_postcondition(launch_status, presence)" in watchdog_start
assert "presence == PROCESS_PRESENCE_UNKNOWN" in watchdog_start
assert "cannot verify watchdog PID-file readiness" in watchdog_start
assert "watchdog daemon did not remain ready after launch" in watchdog_start
assert "refusing watchdog start because process inventory is unknown" in watchdog_start
assert "watchdog_process_ready_scan(&scan_error)" in watchdog_start
assert "already_running" in watchdog_start
assert "start_watchdog()" in watchdog_notify
assert "pids(" not in watchdog_notify
assert "process_pidfile_signal(WD_PID_FILE, \"watchdog\", SIGHUP)" in watchdog_notify
assert "watchdog_time_notification_error(" in watchdog_notify
assert "return operation_error;" in watchdog_notify
assert "watchdog_wifi_signal_number(is_5ghz)" in watchdog_wifi_notify
assert "watchdog_wifi_notification_error(" in watchdog_wifi_notify
assert watchdog_wifi_notify.count("process_pidfile_signal(") == 2
assert watchdog_wifi_notify.index("process_pidfile_signal(") < watchdog_wifi_notify.index(
    "start_status = start_watchdog();"
) < watchdog_wifi_notify.rindex("process_pidfile_signal(")
assert "signal_errno == ENOENT || signal_errno == ESRCH" in watchdog_wifi_notify
assert "errno = operation_error;" in watchdog_wifi_notify
assert "return operation_error;" in watchdog_wifi_notify
assert "watchdog_wifi_notification_error(" in watchdog_signal_policy
assert "test_wifi_notification_restarts_missing_watchdog_and_retries_signal" in watchdog_signal_test
manual_radio_change = c_function_body(
    wifi_source, "manual_change_radio_status(int is_5g, int radio_on, int *was_enabled)"
)
manual_guest_change = c_function_body(
    wifi_source, "manual_change_guest_status(int is_5g, int guest_on)"
)
for body in (manual_radio_change, manual_guest_change):
    notify_at = body.index("notify_status = notify_watchdog_wifi(is_5g);")
    fail_gate_at = body.index("if (notify_status != 0)", notify_at)
    mutation_at = body.index("nvram_set_int(nvram_key,", fail_gate_at)
    assert notify_at < fail_gate_at < mutation_at
    assert "errno = notify_status;" in body[fail_gate_at:mutation_at]
    assert "return -notify_status;" in body[fail_gate_at:mutation_at]
manual_toggle = c_function_body(
    wifi_source, "manual_toggle_radio_operation(int is_5g, int requested_on,"
)
manual_toggle_compact = "".join(manual_toggle.split())
toggle_notify_at = manual_toggle_compact.index("notify_status=notify_watchdog_wifi(is_5g);")
toggle_gate_at = manual_toggle_compact.index(
    "notification_error=watchdog_wifi_toggle_notification_error(requested_on,notify_status);"
)
toggle_failure_at = manual_toggle_compact.index("if(notification_error!=0)", toggle_gate_at)
toggle_wl_at = manual_toggle_compact.index("returncontrol_radio_wl(requested_on,1);")
toggle_rt_at = manual_toggle_compact.index("returncontrol_radio_rt(requested_on,1);")
assert toggle_notify_at < toggle_gate_at < toggle_failure_at < min(toggle_wl_at, toggle_rt_at)
assert "errno=notification_error;" in manual_toggle_compact[toggle_failure_at:min(toggle_wl_at, toggle_rt_at)]
assert "return-notification_error;" in manual_toggle_compact[toggle_failure_at:min(toggle_wl_at, toggle_rt_at)]
assert "watchdog_wifi_toggle_notification_error(" in watchdog_signal_policy
assert "test_manual_toggle_notification_fails_closed_only_for_radio_on" in watchdog_signal_test
assert '"trunk/user/rc/src/watchdog_signal_policy.h"' in process_workflow
assert '"trunk/user/rc/src/tests/watchdog_signal_policy.c"' in process_workflow
assert '"trunk/user/rc/src/watchdog_signal_policy.h"' in xy_workflow
assert '"trunk/user/rc/src/watchdog.c"' in process_workflow
assert '"trunk/user/rc/src/watchdog.c"' in xy_workflow
assert '"trunk/user/rc/src/process_presence_start_policy.h"' in process_workflow
assert '"trunk/user/rc/src/tests/process_presence_start_policy.c"' in process_workflow
watchdog_process_identity = c_function_body(
    watchdog_source, "watchdog_process_identity_matches(const struct process_identity *identity,"
)
watchdog_process_scan_body = c_function_body(
    watchdog_source, "watchdog_process_scan(struct process_snapshot *snapshot, int *scan_error)"
)
watchdog_ready_scan = c_function_body(
    watchdog_source, "watchdog_process_ready_scan(int *scan_error)"
)
watchdog_ready_scan_compact = "".join(watchdog_ready_scan.split())
assert 'process_pidfile_read_identity(WD_PID_FILE,"watchdog",&identity)' in watchdog_ready_scan_compact
assert "watchdog_process_identity_matches(&identity,&check_error)" in watchdog_ready_scan_compact
assert "process_presence_start_pidfile_ready(state,match)" in watchdog_ready_scan_compact
assert watchdog_ready_scan.index("process_pidfile_read_identity(") < watchdog_ready_scan.index("process_presence_start_pidfile_ready(")
watchdog_signal_instances = c_function_body(
    watchdog_source, "watchdog_process_signal_instances(int signal_number, int *signalled,"
)
assert '"/proc/%ld/cmdline"' in watchdog_process_identity
assert '"/proc/%ld/exe"' in watchdog_process_identity
assert "watchdog_process_argv0_matches(cmdline)" in watchdog_process_identity
initial_exe_sample = watchdog_process_identity.index("readlink(path, executable_path")
initial_identity_validation = watchdog_process_identity.index(
    "process_identity_validate(\"watchdog\", identity)"
)
final_exe_sample = watchdog_process_identity.index(
    "readlink(path, executable_path_final", initial_exe_sample + 1
)
stable_exe_samples = watchdog_process_identity.index(
    "watchdog_process_executable_path_samples_match(", final_exe_sample
)
final_identity_validation = watchdog_process_identity.index(
    "process_identity_validate(\"watchdog\", identity)",
    initial_identity_validation + 1,
)
assert (
    initial_exe_sample
    < initial_identity_validation
    < final_exe_sample
    < stable_exe_samples
    < final_identity_validation
)
assert "process_inventory_scan(\"watchdog\", snapshot)" in watchdog_process_scan_body
assert "watchdog_process_identity_matches(" in watchdog_process_scan_body
signal_identity_check = watchdog_signal_instances.index(
    "watchdog_process_identity_matches(&snapshot.items[i],"
)
signal_delivery = watchdog_signal_instances.index(
    "kill(snapshot.items[i].pid, signal_number)"
)
assert signal_identity_check < signal_delivery
assert "process_identity_validate(" not in watchdog_signal_instances
assert '#include "watchdog_process_executable_policy.h"' in watchdog_source
assert '"/sbin/rc"' in watchdog_process_policy and '"/sbin/watchdog"' in watchdog_process_policy
assert "watchdog_process_argv0_matches" in watchdog_process_policy
assert "test_only_rc_watchdog_executable_aliases_are_accepted" in watchdog_process_test
assert "test_watchdog_argv0_is_exact_basename" in watchdog_process_test
assert "test_null_inputs_fail_closed" in watchdog_process_test
assert process_workflow.count('      - "trunk/user/rc/src/watchdog_process_executable_policy.h"') == 2
assert process_workflow.count('      - "trunk/user/rc/src/tests/watchdog_process_executable_policy.c"') == 2
assert process_workflow.count("Compile and run watchdog executable identity regression") == 1
assert xy_workflow.count("trunk/user/rc/src/watchdog_process_executable_policy.h") == 1
print("watchdog process inventory tri-state recovery/start integration: PASS")

# ChinaDNS may suppress launch only after the named executable identity scan;
# comm-only pidof results are insufficient for this idempotency decision.
shadowsocks_source = Path("trunk/user/shadowsocks/scripts/shadowsocks.sh").read_text()
chinadns_start = shadowsocks_source.split(
    "ss_start_chinadns_daemon() {", 1
)[1].split("\n}", 1)[0]
assert "ss_process_identity_count chinadns-ng" in chinadns_start
assert "ss_process_pid_count chinadns-ng" not in chinadns_start
print("ChinaDNS existing-daemon check requires executable identity: PASS")


lltd_start = c_function_body(services_source, "start_lltd_unlocked(void)")
compact_lltd_start = "".join(lltd_start.split())
assert '"lltd_enable", "1", 0, &enabled' in lltd_start
assert "if (config_status != 0)" in lltd_start
assert "if (!enabled)" in lltd_start
assert "return start_lltd_enabled_unlocked();" in lltd_start
assert "optional_daemon_start_status(" not in lltd_start

lltd_start_impl = c_function_body(services_source, "start_lltd_enabled_unlocked(void)")
compact_lltd_start_impl = "".join(lltd_start_impl.split())
lltd_start_readiness = lltd_start_impl.index(
    'services_lan_bound_service_start_status("LLTD")'
)
lltd_start_presence = lltd_start_impl.index(
    'optional_daemon_start_status("lld2d", "lld2d")'
)
assert lltd_start_readiness < lltd_start_presence
lltd_launcher = 'start_status = eval("/bin/lld2d", IFNAME_BR);'
assert lltd_launcher in lltd_start_impl
lltd_launch_call = 'start_status = eval("/bin/lld2d", IFNAME_BR);'
lltd_launch_compact = "".join(lltd_launch_call.split())
lltd_errno_compact = "start_errno=rc_service_eval_failure_errno(start_status,errno);"
lltd_log_compact = 'logmessage(LOGNAME,"LLTDdaemonlaunchfailed(status=%d,errno=%d)",start_status,start_errno);'
lltd_rollback_compact = 'returnoptional_daemon_rollback_failed_start("lld2d",start_status,start_errno);'
lltd_launch_at = compact_lltd_start_impl.index(lltd_launch_compact)
lltd_errno_at = compact_lltd_start_impl.index(lltd_errno_compact, lltd_launch_at)
lltd_log_at = compact_lltd_start_impl.index(lltd_log_compact, lltd_errno_at)
lltd_rollback_at = compact_lltd_start_impl.index(lltd_rollback_compact, lltd_log_at)
assert lltd_launch_at < lltd_errno_at < lltd_log_at < lltd_rollback_at
assert 'snprintf(pidfile_path,sizeof(pidfile_path),"/var/run/lld2d-%s.pid",IFNAME_BR)' in compact_lltd_start_impl
assert 'process_pidfile_read_identity(pidfile_path,"lld2d",&identity)' in compact_lltd_start_impl
assert 'optional_daemon_presence("lld2d",&scan_error)' not in compact_lltd_start_impl
assert "already_running = (start_status > 0);" in lltd_start_impl
assert "if (start_status > 0)" not in lltd_start_impl
assert "if (already_running)" in lltd_start_impl
assert 'cannot verify LLTD readiness (errno=%d)' in lltd_start_impl
assert "start_errno);" in lltd_start_impl[lltd_start_impl.index("cannot verify LLTD readiness"): ]
lltd_unknown_log = lltd_start_impl.index(
    'logmessage(LOGNAME, "cannot verify LLTD readiness (errno=%d)"'
)
lltd_unknown_restore = lltd_start_impl.index(
    "rc_service_lifecycle_restore_errno(start_errno);", lltd_unknown_log
)
lltd_unknown_gate = lltd_start_impl.index(
    "if (already_running)", lltd_unknown_restore
)
assert lltd_unknown_log < lltd_unknown_restore < lltd_unknown_gate

lltd_existing_timeout_log = lltd_start_impl.index(
    '"existing LLTD daemon did not publish a valid PID identity"'
)
lltd_existing_timeout_restore = lltd_start_impl.index(
    "rc_service_lifecycle_restore_errno(ETIMEDOUT);",
    lltd_existing_timeout_log,
)
lltd_existing_timeout_return = lltd_start_impl.index(
    "return ETIMEDOUT;", lltd_existing_timeout_restore
)
assert (
    lltd_existing_timeout_log
    < lltd_existing_timeout_restore
    < lltd_existing_timeout_return
)
lltd_launch_timeout_log = lltd_start_impl.index(
    '"LLTD daemon did not remain ready after launch"'
)
lltd_launch_timeout_restore = lltd_start_impl.index(
    "rc_service_lifecycle_restore_errno(ETIMEDOUT);",
    lltd_launch_timeout_log,
)
lltd_launch_timeout_rollback = lltd_start_impl.index(
    'optional_daemon_rollback_failed_start("lld2d", -1, ETIMEDOUT)',
    lltd_launch_timeout_restore,
)
assert (
    lltd_launch_timeout_log
    < lltd_launch_timeout_restore
    < lltd_launch_timeout_rollback
)
assert "existing LLTD daemon did not publish a valid PID identity" in lltd_start_impl
assert "process_presence_start_postcondition(start_status, process_state)" in lltd_start_impl
assert "process_presence_start_retryable_unknown(process_state,start_errno)" in compact_lltd_start_impl
assert "PROCESS_PRESENCE_START_INITIAL_WAIT_SECONDS" in lltd_start_impl
assert "PROCESS_PRESENCE_START_PROBE_ATTEMPTS" in lltd_start_impl
assert "PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS" in lltd_start_impl
assert 'optional_daemon_rollback_failed_start("lld2d",-1,ETIMEDOUT)' in compact_lltd_start_impl

lltd_stop = c_function_body(services_source, "stop_lltd_unlocked(void)")
compact_lltd_stop = "".join(lltd_stop.split())
assert 'snprintf(pidfile_path,sizeof(pidfile_path),"/var/run/lld2d-%s.pid",IFNAME_BR)' in compact_lltd_stop
assert 'kill_services_with_pidfiles(NULL,pidfiles,"lld2d",0,2,1)' in compact_lltd_stop
assert 'process_inventory_scan("lld2d",&snapshot)' in compact_lltd_stop
assert "optional_daemon_stop_complete(command_status,process_state)" in compact_lltd_stop
assert compact_lltd_stop.index('kill_services_with_pidfiles(NULL,pidfiles,"lld2d",0,2,1)') < compact_lltd_stop.index('process_inventory_scan("lld2d",&snapshot)') < compact_lltd_stop.index("optional_daemon_stop_complete(command_status,process_state)")
assert "process_snapshot_release(&snapshot)" in compact_lltd_stop
assert "optional_daemon_stop_failure_errno(" in compact_lltd_stop
assert "returnresult;" in compact_lltd_stop
assert "kill_services(" not in lltd_stop
lltd_restart = c_function_body(services_source, "restart_lltd_unlocked(void)")
compact_lltd_restart = "".join(lltd_restart.split())
assert compact_lltd_restart.index('service_nvram_match_status("lltd_enable","1",0,&enabled);') < compact_lltd_restart.index("stop_lltd_unlocked()")
assert compact_lltd_restart.index("if(config_status!=0)returnconfig_status;") < compact_lltd_restart.index("stop_lltd_unlocked()")
assert "return stop_status;" in lltd_restart
assert "if (!enabled)" in lltd_restart
assert "return start_lltd_enabled_unlocked();" in lltd_restart
assert 'nvram_match("lltd_enable", "1")' not in lltd_restart

for public_name, unlocked_name in (
    ("start_lltd", "start_lltd_unlocked"),
    ("stop_lltd", "stop_lltd_unlocked"),
    ("restart_lltd", "restart_lltd_unlocked"),
):
    wrapper = c_function_body(services_source, public_name + "(void)")
    assert "lltd_lifecycle_lock_acquire()" in wrapper
    assert "status = " + unlocked_name + "();" in wrapper
    assert "lltd_lifecycle_lock_finish(" in wrapper
    lock_errno = wrapper.index("errno = lock_status;")
    lock_log = wrapper.index("logmessage(", lock_errno)
    lock_restore = wrapper.index(
        "rc_service_lifecycle_restore_errno(lock_status);", lock_log
    )
    lock_return = wrapper.index("return lock_status;", lock_restore)
    assert lock_errno < lock_log < lock_restore < lock_return

# rstats is checked separately below using its published PID/start-time identity.


# rstats is checked separately below using its published PID/start-time identity.

# start_lltd()/start_rstats() already implement a checked enable read and
# return zero when disabled. Re-reading the same key with nvram_match() here
# used to swallow a real start/configuration error when that second read failed.
lltd_stop = c_function_body(services_source, "stop_lltd_unlocked(void)")
compact_lltd_stop = "".join(lltd_stop.split())
assert 'snprintf(pidfile_path,sizeof(pidfile_path),"/var/run/lld2d-%s.pid",IFNAME_BR)' in compact_lltd_stop
assert 'kill_services_with_pidfiles(NULL,pidfiles,"lld2d",0,2,1)' in compact_lltd_stop
assert 'process_inventory_scan("lld2d",&snapshot)' in compact_lltd_stop
assert "optional_daemon_stop_complete(command_status,process_state)" in compact_lltd_stop
assert compact_lltd_stop.index('kill_services_with_pidfiles(NULL,pidfiles,"lld2d",0,2,1)') < compact_lltd_stop.index('process_inventory_scan("lld2d",&snapshot)') < compact_lltd_stop.index("optional_daemon_stop_complete(command_status,process_state)")
assert "process_snapshot_release(&snapshot)" in compact_lltd_stop
assert "optional_daemon_stop_failure_errno(" in compact_lltd_stop
assert "returnresult;" in compact_lltd_stop
assert "kill_services(" not in lltd_stop
lltd_restart = c_function_body(services_source, "restart_lltd_unlocked(void)")
assert "stop_lltd_unlocked()" in lltd_restart
assert "return stop_status;" in lltd_restart
assert "return start_lltd_enabled_unlocked();" in lltd_restart
assert 'nvram_match("lltd_enable", "1")' not in lltd_restart

for public_name, unlocked_name in (
    ("start_lltd", "start_lltd_unlocked"),
    ("stop_lltd", "stop_lltd_unlocked"),
    ("restart_lltd", "restart_lltd_unlocked"),
):
    wrapper = c_function_body(services_source, public_name + "(void)")
    assert "lltd_lifecycle_lock_acquire()" in wrapper
    assert "status = " + unlocked_name + "();" in wrapper
    assert "lltd_lifecycle_lock_finish(" in wrapper

rstats_stop = c_function_body(services_source, "stop_rstats_unlocked(void)")
compact_rstats_stop = "".join(rstats_stop.split())
rstats_stop_command = 'kill_services_with_pidfiles(NULL,pidfiles,"rstats",0,3,1);'
rstats_stop_scan = 'process_inventory_scan("rstats",&snapshot);'
rstats_stop_postcondition = "optional_daemon_stop_complete(command_status,process_state)"
assert rstats_stop_command in compact_rstats_stop
assert rstats_stop_scan in compact_rstats_stop
assert rstats_stop_postcondition in compact_rstats_stop
assert compact_rstats_stop.index(rstats_stop_command) < compact_rstats_stop.index(rstats_stop_scan) < compact_rstats_stop.index(rstats_stop_postcondition)
assert "process_snapshot_release(&snapshot)" in compact_rstats_stop
assert "optional_daemon_stop_failure_errno(" in compact_rstats_stop
assert "returnresult;" in compact_rstats_stop
assert "RSTATS_PID_FILE" in rstats_stop
assert "kill_services(" not in rstats_stop

rstats_restart = c_function_body(services_source, "restart_rstats_unlocked(void)")
compact_rstats_restart = "".join(rstats_restart.split())
assert compact_rstats_restart.index('service_nvram_match_status("rstats_enable","1",0,&enabled);') < compact_rstats_restart.index("stop_rstats_unlocked()")
assert compact_rstats_restart.index("if(config_status!=0)returnconfig_status;") < compact_rstats_restart.index("stop_rstats_unlocked()")
assert "return stop_status;" in rstats_restart
assert "if (!enabled)" in rstats_restart
assert "return start_rstats_enabled_unlocked();" in rstats_restart
assert 'nvram_match("rstats_enable", "1")' not in rstats_restart

# Process-name presence is earlier than rstats initialization: its child
# publishes a start-time-bound PID file only after allocation succeeds.
rstats_start = c_function_body(services_source, "start_rstats_unlocked(void)")
assert '"rstats_enable", "1", 0, &enabled' in rstats_start
assert "if (config_status != 0)" in rstats_start
assert "if (!enabled)" in rstats_start
assert "return start_rstats_enabled_unlocked();" in rstats_start

rstats_start_impl = c_function_body(services_source, "start_rstats_enabled_unlocked(void)")
compact_rstats_start_impl = "".join(rstats_start_impl.split())
assert '#include "process_pidfile.h"' in services_source
assert '#include "rstats.h"' in services_source
rstats_ready_probe = "".join(
    'process_pidfile_read_identity(RSTATS_PID_FILE, "rstats", &identity)'.split()
)
assert rstats_ready_probe in compact_rstats_start_impl
assert compact_rstats_start_impl.index("service_start_probe_wait(") < compact_rstats_start_impl.index(rstats_ready_probe)
assert 'optional_daemon_presence("rstats", &scan_error)' not in rstats_start_impl
assert "already_running = (start_status > 0);" in rstats_start_impl
assert "if (start_status > 0)" not in rstats_start_impl
assert rstats_start_impl.index("if (!already_running)") < rstats_start_impl.index('eval("/sbin/rstats")')
assert "if (already_running)" in rstats_start_impl
assert "process_presence_start_postcondition(start_status, process_state)" in rstats_start_impl
assert "process_presence_start_retryable_unknown(process_state,start_errno)" in compact_rstats_start_impl
assert 'cannot verify rstats readiness (errno=%d)' in rstats_start_impl
assert "start_errno);" in rstats_start_impl[ rstats_start_impl.index("cannot verify rstats readiness"): ]
rstats_launch_call = 'start_status = eval("/sbin/rstats");'
rstats_launch_compact = "".join(rstats_launch_call.split())
rstats_errno_compact = "start_errno=rc_service_eval_failure_errno(start_status,errno);"
rstats_log_compact = 'logmessage(LOGNAME,"rstatsdaemonlaunchfailed(status=%d,errno=%d)",start_status,start_errno);'
rstats_rollback_compact = 'returnoptional_daemon_rollback_failed_start("rstats",start_status,start_errno);'
rstats_launch_at = compact_rstats_start_impl.index(rstats_launch_compact)
rstats_errno_at = compact_rstats_start_impl.index(rstats_errno_compact, rstats_launch_at)
rstats_log_at = compact_rstats_start_impl.index(rstats_log_compact, rstats_errno_at)
rstats_rollback_at = compact_rstats_start_impl.index(rstats_rollback_compact, rstats_log_at)
assert rstats_launch_at < rstats_errno_at < rstats_log_at < rstats_rollback_at


rstats_unknown_log = rstats_start_impl.index(
    'logmessage(LOGNAME, "cannot verify rstats readiness (errno=%d)"'
)
rstats_unknown_restore = rstats_start_impl.index(
    "rc_service_lifecycle_restore_errno(start_errno);", rstats_unknown_log
)
rstats_unknown_already = rstats_start_impl.index(
    "if (already_running)", rstats_unknown_restore
)
assert rstats_unknown_log < rstats_unknown_restore < rstats_unknown_already

rstats_timeout_log = rstats_start_impl.index(
    '"existing rstats daemon did not publish a valid PID identity"'
)
rstats_timeout_restore = rstats_start_impl.index(
    "rc_service_lifecycle_restore_errno(ETIMEDOUT);", rstats_timeout_log
)
rstats_timeout_return = rstats_start_impl.index(
    "return ETIMEDOUT;", rstats_timeout_restore
)
assert rstats_timeout_log < rstats_timeout_restore < rstats_timeout_return

for signature in (
    "notify_rstats_time(void)",
    "stop_rstats(void)",
    "start_rstats(void)",
    "restart_rstats(void)",
):
    wrapper = c_function_body(services_source, signature)
    lock_errno = wrapper.index("errno = lock_status;")
    lock_log = wrapper.index("logmessage(", lock_errno)
    lock_restore = wrapper.index(
        "rc_service_lifecycle_restore_errno(lock_status);", lock_log
    )
    lock_return = wrapper.index("return lock_status;", lock_restore)
    assert lock_errno < lock_log < lock_restore < lock_return, signature

rstats_main = c_function_body(rstats_source, "int rstats_main(int argc, char *argv[])")
assert rstats_main.index("if (daemon(0, 0) < 0)") < rstats_main.index("if (alloc_rstats() < 0)")
assert rstats_main.index("if (alloc_rstats() < 0)") < rstats_main.index('process_pidfile_write(RSTATS_PID_FILE, "rstats")')
assert rstats_main.index('process_pidfile_write(RSTATS_PID_FILE, "rstats")') < rstats_main.index("while (!stopping)")

lldt_conf_reader = c_function_body(lldt_main_source, "init_from_conf_file()")
assert '#include "lldt_config_path_policy.h"' in lldt_main_source
assert '#include "lldt_config_parse_policy.h"' in lldt_main_source
assert '#include <ctype.h>' in lldt_main_source
assert "lldt_config_parse_assignment(line, (size_t)numread," in lldt_conf_reader
assert "sscanf(" not in lldt_conf_reader and "consumed" not in lldt_conf_reader
assert "memchr(" not in lldt_conf_reader and "(size_t)numread" in lldt_conf_reader
assert lldt_conf_reader.count("lldt_config_path_copy(val, path, path_capacity)") == 2
assert lldt_conf_reader.count("size_t path_capacity = strlen(val) + 6") == 2
assert "strncpy(" not in lldt_conf_reader
assert "memchr(line, '\\0', length)" in lldt_config_parse_policy
assert "name_length >= name_capacity || value_length >= value_capacity" in lldt_config_parse_policy
assert "memcpy(name, line + name_start, name_length)" in lldt_config_parse_policy
assert "memcpy(path + prefix_len, value, value_len + 1)" in lldt_config_path_policy
for marker in ("LLTD bounded config parser and icon path regression", "embedded_nul",
               "ENAMETOOLONG", "100001", "strlen(long_path) == 260"):
    assert marker in lldt_config_path_test, marker

lldt_main = c_function_body(lldt_main_source, "main(int argc, char **argv)")
lldt_daemon = c_function_body(lldt_osl_source, "osl_become_daemon(osl_t *osl)")
assert lldt_main.index("if (!opt_debug)") < lldt_main.index("osl_become_daemon(g_osl);")
assert lldt_main.index("osl_become_daemon(g_osl);") < lldt_main.index("osl_write_pidfile(g_osl);") < lldt_main.index("event_mainloop();")
assert lldt_daemon.count("fork()") == 2 and "setsid()" in lldt_daemon
assert 'g_Progname = p+1;' in lldt_main_source
lldt_pidfile_writer = c_function_body(lldt_osl_source, "osl_write_pidfile(osl_t *osl)")
assert "lldt_pidfile_format_path(pidfile, sizeof(pidfile)," in lldt_pidfile_writer
assert '"/var/run/%s-%.10s.pid"' not in lldt_pidfile_writer
assert "LLDT_INTERFACE_NAME_MAX 15U" in lldt_pidfile_policy
assert "lldt_validate_interface_name(interface)" in lldt_pidfile_policy
assert "lldt_pidfile_format_path" in lldt_pidfile_policy
assert "test_interface_name_and_pidfile_path_identity" in lldt_pidfile_test
assert '#include "lldt_pidfile_policy.h"' in lldt_osl_source
assert "lldt_pidfile_parse_pid(pidbuf, pidbuf_length, &pid)" in lldt_pidfile_writer
assert "pidbuf_length == sizeof(pidbuf)" in lldt_pidfile_writer
assert "O_NOFOLLOW" in lldt_pidfile_writer and "O_NONBLOCK" in lldt_pidfile_writer
assert lldt_pidfile_writer.count("fstat(fd, &st)") == 1
lldt_pidfile_read_validation = lldt_pidfile_writer.index(
    "lldt_pidfile_validate_regular_file(&st, geteuid())")
assert lldt_pidfile_read_validation < lldt_pidfile_writer.index("io_status = read")
assert 'process_inventory_scan("lld2d", &snapshot)' in lldt_pidfile_writer
assert "lldt_pidfile_existing_pid_is_running(" in lldt_pidfile_writer
assert "process_pidfile_read_identity(" in lldt_pidfile_writer
assert 'process_pidfile_write(pidfile, "lld2d")' in lldt_pidfile_writer
assert "kill(pid, 0)" not in lldt_pidfile_writer
assert "ftruncate(fd, 0)" not in lldt_pidfile_writer
assert "while (written < pidbuf_length)" not in lldt_pidfile_writer
lldt_pidfile_lock = c_function_body(lldt_osl_source,
                                    "osl_open_pidfile_lock(const char *pidfile)")
assert lldt_pidfile_lock.index("fstat(fd, &lock_stat)") < lldt_pidfile_lock.index(
    "lldt_pidfile_validate_regular_file(&lock_stat, geteuid())")
assert lldt_pidfile_lock.index(
    "lldt_pidfile_validate_regular_file(&lock_stat, geteuid())") < lldt_pidfile_lock.index(
    "lldt_pidfile_try_exclusive_lock(fd)")
for marker in ("S_ISREG(st->st_mode)", "st->st_uid != expected_uid",
               "st->st_nlink != 1",
               "(st->st_mode & (S_IWGRP | S_IWOTH))"):
    assert marker in lldt_pidfile_policy, marker
assert "test_pidfile_descriptor_validation" in lldt_pidfile_test
assert "LLTD PID-file descriptor ownership/mode/hard-link regression: PASS" in lldt_pidfile_test
assert "test_stale_pid_reuse_does_not_block_lltd_start" in lldt_pidfile_test
assert "LLTD PID reuse and tri-state legacy identity regression: PASS" in lldt_pidfile_test
assert "lldt_pidfile_existing_pid_is_running" in lldt_pidfile_policy
assert "process_inventory_scan(\"lld2d\", &snapshot)" in lldt_pidfile_writer
assert "lldt_pidfile_existing_pid_is_running" in lldt_pidfile_writer
assert "process_pidfile_read_identity" in lldt_pidfile_writer
assert 'process_pidfile_write(pidfile, "lld2d")' in lldt_pidfile_writer
assert "strtol(" not in lldt_pidfile_writer
assert "#define LLDT_PIDFILE_MAX_TEXT 11U" in lldt_pidfile_policy
assert "value > ((unsigned long)INT_MAX - digit) / 10UL" in lldt_pidfile_policy
for marker in ("expect_valid(no_nul", "expect_valid(maximum", "expect_invalid(overflow",
               "expect_invalid(embedded_nul", "LLTD bounded PID-file parser regression"):
    assert marker in lldt_pidfile_test, marker
assert '"trunk/user/lldt/src/lldt_pidfile_policy.h"' in process_workflow
assert '"trunk/user/lldt/src/tests/lldt_pidfile_policy.c"' in process_workflow
assert '"trunk/user/lldt/src/lldt_config_path_policy.h"' in process_workflow
assert '"trunk/user/lldt/src/lldt_config_parse_policy.h"' in process_workflow
assert '"trunk/user/lldt/src/tests/lldt_config_path_policy.c"' in process_workflow
assert "Compile and run LLTD PID-file parser regression" in process_workflow
assert '"trunk/user/lldt/src/main.c"' in process_workflow
assert '"trunk/user/lldt/src/osl-linux.c"' in process_workflow
assert '"trunk/user/rc/src/rstats.c"' in process_workflow

assert '"trunk/user/rc/src/services.c"' in process_workflow
assert '"trunk/user/rc/src/services.c"' in xy_workflow
assert '"trunk/user/lldt/src/osl-linux.c"' in xy_workflow
assert '"trunk/user/lldt/src/lldt_pidfile_policy.h"' in xy_workflow
assert '"trunk/user/lldt/src/main.c"' in xy_workflow
assert '"trunk/user/lldt/src/lldt_config_path_policy.h"' in xy_workflow
assert '"trunk/user/lldt/src/lldt_config_parse_policy.h"' in xy_workflow
assert '"trunk/user/shared/src/shutils_pidfile_policy.h"' in xy_workflow
print("LLTD/rstats detached startup postconditions and daemonization contracts: PASS")

# Use the complete definition signature: the preceding comment mentions the same name.
iappd_boot = c_function_body(
    services_source,
    "start_services_once(int is_ap_mode, int *fatal_rollback_status,"
)
iappd_boot_compact = "".join(iappd_boot.split())
iappd_restart_at = iappd_boot.index(
    'iappd_restart_wait_status = system("/usr/bin/iappd.sh restart");')
tproxy_load_at = iappd_boot.index(
    'tproxy_module_status = module_smart_load_verified("xt_TPROXY", NULL);')
iappd_test_at = iappd_boot.index(
    'iappd_test_wait_status = system("/usr/bin/iappd.sh test");')
assert "Ralink IAPP restart command failed (status=%d, wait_status=%d, errno=%d)" in iappd_boot
assert "xt_TPROXY module load or state verification failed (status=%d, errno=%d)" in iappd_boot
assert "Ralink IAPP post-start test failed (status=%d, wait_status=%d, errno=%d)" in iappd_boot
assert iappd_restart_at < tproxy_load_at < iappd_test_at

# The IAPP script operations remain wait-status commands. The module load
# moved to the shared verified loader and therefore has no system()/wait status.
for status_name, wait_name, errno_name, command, message in (
    ("iappd_restart_status", "iappd_restart_wait_status",
     "iappd_restart_errno", 'system("/usr/bin/iappd.sh restart")',
     "Ralink IAPP restart command failed (status=%d, wait_status=%d, errno=%d)"),
    ("iappd_test_status", "iappd_test_wait_status",
     "iappd_test_errno", 'system("/usr/bin/iappd.sh test")',
     "Ralink IAPP post-start test failed (status=%d, wait_status=%d, errno=%d)"),
):
    call = wait_name + " = " + command + ";"
    call_at = iappd_boot.index(call)
    clear_at = iappd_boot.rfind("errno = 0;", 0, call_at)
    capture_at = iappd_boot.index(errno_name + " = errno;", call_at)
    normalize_at = iappd_boot.index(
        status_name + " = rc_service_system_command_status(", capture_at
    )
    normalize_end = iappd_boot.index(";", normalize_at)
    normalize_compact = "".join(iappd_boot[normalize_at:normalize_end + 1].split())
    assert normalize_compact == (
        status_name + "=rc_service_system_command_status(" +
        wait_name + "," + errno_name + ");"
    )
    assert clear_at < call_at < capture_at < normalize_at
    message_at = iappd_boot.index(message, normalize_end)
    log_start = iappd_boot.rfind("logmessage(LOGNAME,", 0, message_at)
    log_end = iappd_boot.index(");", message_at)
    log_body = iappd_boot[log_start:log_end]
    assert re.search(
        re.escape(status_name) + r"\s*,\s*" +
        re.escape(wait_name) + r"\s*,\s*" +
        re.escape(errno_name),
        log_body,
    )
    aggregate = (
        "start_status=rc_first_service_start_status(" +
        "start_status," + status_name + ");"
    )
    assert aggregate in iappd_boot_compact
    aggregate_match = re.search(
        r"start_status\s*=\s*rc_first_service_start_status\(\s*"
        r"start_status\s*,\s*" + re.escape(status_name) + r"\s*\)\s*;",
        iappd_boot[log_end:],
    )
    assert aggregate_match is not None
    aggregate_at = log_end + aggregate_match.start()
    assert normalize_at < message_at < log_end < aggregate_at
    assert (
        "rc_service_start_status_with_errno(start_status," +
        status_name + "," + errno_name + ");"
    ) not in iappd_boot_compact

tproxy_call = 'tproxy_module_status = module_smart_load_verified("xt_TPROXY", NULL);'
tproxy_call_at = iappd_boot.index(tproxy_call)
tproxy_clear_at = iappd_boot.rfind("errno = 0;", 0, tproxy_call_at)
tproxy_errno_at = iappd_boot.index("tproxy_module_errno = errno;", tproxy_call_at)
tproxy_message = "xt_TPROXY module load or state verification failed (status=%d, errno=%d)"
tproxy_message_at = iappd_boot.index(tproxy_message, tproxy_errno_at)
tproxy_log_start = iappd_boot.rfind("logmessage(LOGNAME,", 0, tproxy_message_at)
tproxy_log_end = iappd_boot.index(");", tproxy_message_at)
tproxy_log = iappd_boot[tproxy_log_start:tproxy_log_end]
assert re.search(r"tproxy_module_status\s*,\s*tproxy_module_errno", tproxy_log)
tproxy_aggregate = (
    "start_status=rc_service_start_status_with_errno(" +
    "start_status,tproxy_module_status,tproxy_module_errno);"
)
assert tproxy_aggregate in iappd_boot_compact
assert tproxy_clear_at < tproxy_call_at < tproxy_errno_at < tproxy_message_at < tproxy_log_end
tproxy_log_end_compact = len("".join(iappd_boot[:tproxy_log_end].split()))
assert iappd_boot_compact.index(tproxy_aggregate) > tproxy_log_end_compact
assert 'system("modprobe xt_TPROXY")' not in iappd_boot
assert not re.search(
    r'(?m)^\s*(?:iappd_restart_status|iappd_test_status|tproxy_module_status)\s*=\s*system\(',
    iappd_boot,
)

protected_stop_start = services_source.index(
    "services_protected_listener_boot_stop_functions[] = {"
)
protected_stop_end = services_source.index("};", protected_stop_start)
protected_stop_registry = services_source[protected_stop_start:protected_stop_end]
for service_name, operation, feature in (
    ("HTTPD", "stop_httpd", None),
    ("telnetd", "stop_telnetd", None),
    ("SSH", "stop_sshd", "APP_SSHD"),
    ("USB printer spoolers", "stop_usb_printer_spoolers", "USE_USB_SUPPORT"),
):
    assert operation in protected_stop_registry
    if feature:
        assert "#if defined(" + feature + ")" in protected_stop_registry

boot_preflight = c_function_body(
    services_source,
    "services_prepare_boot_listener_policy(int allow_protected_listeners,"
)
boot_preflight_compact = "".join(boot_preflight.split())
assert "firewall_startup_policy_stop_boot_listener_groups_if_denied(" in boot_preflight
for token in (
    "&protected_result", "&remote_result", "&upnp_result",
    "protected_result.saved_errno", "remote_result.saved_errno",
    "upnp_result.saved_errno", "first_errno=protected_result.saved_errno",
    "if(status!=0)errno=first_errno;",
):
    assert token in boot_preflight_compact, token
assert "protected wildcard listener pre-service containment failed" in boot_preflight
print("Firewall-denied management listener registry is enforced before service startup: PASS")
print("IAPPD RC restart, TPROXY load and post-start test status propagation: PASS")

optional_boot_calls = (
    ("APP_SCUT", "scut_start_status", "scut_start_errno",
     "start_scutclient()", "SCUT client boot startup failed (status=%d)"),
    ("APP_MENTOHUST", "mentohust_start_status", "mentohust_start_errno",
     "start_mentohust()", "MentoHUST boot startup failed (status=%d)"),
)
skipdb_boot_call = (
    "errno=0;skipdb_start_status=start_skipdbv2();skipdb_start_errno=errno;"
    "if(skipdb_start_status!=0)"
    'logmessage(LOGNAME,"SkipDBv2bootstartupfailed(status=%d)",skipdb_start_status);'
    "start_status=rc_service_start_status_with_errno("
    "start_status,skipdb_start_status,skipdb_start_errno);"
)
assert skipdb_boot_call in "".join(iappd_boot.split())
assert "rc_first_service_start_status(start_status,skipdb_start_status)" not in "".join(iappd_boot.split())

optional_call_positions = []
for feature, status_name, errno_name, start_call, diagnostic in optional_boot_calls:
    feature_at = iappd_boot.index("#if defined(" + feature + ")")
    feature_end = iappd_boot.index("#endif", feature_at)
    feature_block = iappd_boot[feature_at:feature_end]
    call_at = feature_block.index(status_name + " = " + start_call)
    check_at = feature_block.index("if (" + status_name + " != 0)", call_at)
    log_at = feature_block.index(diagnostic, check_at)
    feature_compact = "".join(feature_block.split())
    assert "int " + status_name + ", " + errno_name + ";" in feature_block
    assert (
        "errno=0;" + status_name + "=" + start_call + ";" +
        errno_name + "=errno;"
    ) in feature_compact
    assert feature_at + call_at < feature_at + check_at < feature_at + log_at
    assert "logmessage(LOGNAME," in feature_block[check_at:log_at]
    assert (
        "start_status=rc_service_start_status_with_errno("
        "start_status," + status_name + "," + errno_name + ");"
    ) in feature_compact
    assert (
        "rc_first_service_start_status(start_status," + status_name + ")"
        not in feature_compact
    )
    optional_call_positions.append(feature_at + call_at)
assert optional_call_positions == sorted(optional_call_positions)

protected_optional_boot_calls = (
    ("APP_DNSFORWARDER", "dnsforwarder_start_status",
     "start_dnsforwarder()", "stop_dnsforwarder()",
     "DNS Forwarder startup skipped: pre-service firewall listener containment completed",
     "DNS Forwarder boot startup/containment failed (status=%d)"),
    ("APP_ADGUARDHOME", "adguardhome_start_status",
     "start_adguardhome()", "stop_adguardhome()",
     "AdGuardHome startup skipped: pre-service firewall listener containment completed",
     "AdGuardHome boot startup/containment failed (status=%d)"),
    ("APP_ALDRIVER", "aldriver_start_status",
     "start_aldriver()", "stop_aldriver()",
     "AliyunDrive WebDAV startup skipped: pre-service firewall listener containment completed",
     "AliyunDrive WebDAV boot startup/containment failed (status=%d)"),
    ("APP_SHADOWSOCKS", "shadowsocks_start_status",
     "start_ss_for_firmware_restore()", "stop_ss()",
     "Shadowsocks startup skipped: pre-service firewall listener containment completed",
     "Shadowsocks boot startup/containment failed (status=%d)"),
    ("APP_TTYD", "ttyd_start_status",
     "start_ttyd()", "stop_ttyd()",
     "ttyd startup skipped: pre-service firewall listener containment completed",
     "ttyd boot startup/containment failed (status=%d, errno=%d)"),
    ("APP_VLMCSD", "vlmcsd_start_status",
     "start_vlmcsd()", "stop_vlmcsd()",
     "vlmcsd startup skipped: pre-service firewall listener containment completed",
     "vlmcsd boot startup/containment failed (status=%d)"),
    ("APP_IPERF3", "iperf3_start_status",
     "start_iperf3()", "stop_iperf3()",
     "iperf3 startup skipped: pre-service firewall listener containment completed",
     "iperf3 boot startup/containment failed (status=%d)"),
)
protected_call_positions = []
for feature, status_name, start_call, stop_call, skip_log, failure_log in protected_optional_boot_calls:
    feature_at = iappd_boot.index("#if defined(" + feature + ")")
    feature_end = iappd_boot.index("#endif", feature_at)
    feature_block = iappd_boot[feature_at:feature_end]
    feature_compact = "".join(feature_block.split())
    errno_name = status_name.replace("_start_status", "_start_errno")

    gate_at = feature_block.index("if (protected_listeners_boot_start_allowed)")
    denial_at = feature_block.index("} else {", gate_at)
    start_at = feature_block.index(status_name + " = " + start_call, gate_at)
    skip_at = feature_block.index(skip_log, denial_at)
    denied_compact = "".join(feature_block[denial_at:].split())
    check_at = feature_block.index("if (" + status_name + " != 0)")
    failure_at = feature_block.index(failure_log, check_at)

    assert "int " + status_name + ", " + errno_name + ";" in feature_block
    start_capture = (
        "errno=0;" + status_name + "=" + start_call + ";" +
        errno_name + "=errno;"
    )
    assert start_capture in feature_compact
    assert gate_at < start_at < denial_at < skip_at < check_at < failure_at
    assert status_name + "=0;" + errno_name + "=0;" in denied_compact
    assert (
        "start_status=rc_service_start_status_with_errno(" +
        "start_status," + status_name + "," + errno_name + ");"
    ) in feature_compact
    assert "rc_first_service_start_status(start_status," + status_name + ")" not in feature_compact
    assert feature_block.count(start_call) == 1
    assert stop_call not in feature_block
    registry_symbol = stop_call[:-2] if stop_call.endswith("()") else stop_call
    assert registry_symbol in protected_stop_registry
    assert "#if defined(" + feature + ")" in protected_stop_registry
    if feature == "APP_TTYD":
        failure_end = feature_block.index(");", failure_at)
        assert "ttyd_start_status, ttyd_start_errno" in feature_block[failure_at:failure_end]
    protected_call_positions.append(feature_at)
assert protected_call_positions == sorted(protected_call_positions)
standalone_boot_calls = {line.strip() for line in iappd_boot.splitlines()}
for statement in (
    'doSystem("/usr/sbin/skipd -d /etc/storage/db");',
    "start_scutclient();",
    "start_dnsforwarder();",
    "start_vlmcsd();",
    "start_iperf3();",
    "start_mentohust();",
):
    assert statement not in standalone_boot_calls
print("Optional RC daemon startup status propagation and feature guards: PASS")

# The Shadowsocks tunnel still performs stop/re-probe/start in its C lifecycle
# policy. VLMCSd and iperf3 delegate restart to one script transaction so their
# per-daemon lock spans stop, complete absence verification and replacement start.
ss_tunnel_restart = c_function_body(services_source, "restart_ss_tunnel(void)")
stop_call = ss_tunnel_restart.index("stop_status = stop_ss_tunnel()")
presence_check = ss_tunnel_restart.index(
    'process_state = optional_daemon_presence("ss-tunnel", &scan_error);',
    stop_call,
)
restart_gate = ss_tunnel_restart.index(
    "optional_daemon_restart_can_start(stop_status, process_state)",
    presence_check,
)
start_call = ss_tunnel_restart.index("start_ss_tunnel_with_mode(ss_tunnel_mode)", restart_gate)
assert stop_call < presence_check < restart_gate < start_call
assert "optional_daemon_stop_failure_errno(" in ss_tunnel_restart[restart_gate:start_call]
assert "PROCESS_PRESENCE_ABSENT" in ss_tunnel_restart
assert "PROCESS_PRESENCE_ABSENT" in ss_tunnel_restart and "process_state" in ss_tunnel_restart
assert "if (ss_tunnel_mode != 1)" in ss_tunnel_restart
assert "return stop_status;" in ss_tunnel_restart
assert "complete process inventory confirms absence; continuing restart" in ss_tunnel_restart

for signature, daemon, enable_key in (
    ("restart_vlmcsd(void)", "vlmcsd", "vlmcsd_enable"),
    ("restart_iperf3(void)", "iperf3", "iperf3_enable"),
):
    restart_body = c_function_body(services_source, signature)
    compact_restart = "".join(restart_body.split())
    config_read = (
        'service_enabled_mode_status("' + daemon + '","' +
        enable_key + '",&enabled);'
    )
    config_gate = "if(config_status!=0)"
    disabled_gate = "if(enabled!=1)returnstop_" + daemon + "();"
    listener_gate = (
        'services_protected_listener_start_status("' + daemon + '")'
    )
    restart_action = (
        'services_eval_script_action_status("' + daemon +
        '","/usr/bin/' + daemon + '.sh","restart")'
    )
    assert config_read in compact_restart
    assert config_gate in compact_restart
    assert disabled_gate in compact_restart
    assert listener_gate in compact_restart
    assert restart_action in compact_restart
    assert compact_restart.index(config_read) < compact_restart.index(config_gate)
    assert compact_restart.index(config_gate) < compact_restart.index(disabled_gate)
    assert compact_restart.index(disabled_gate) < compact_restart.index(listener_gate)
    assert compact_restart.index(listener_gate) < compact_restart.index(restart_action)
    assert "stop_status" not in compact_restart
    assert "optional_daemon_presence" not in compact_restart
    assert "start_" + daemon + "_with_mode" not in compact_restart

    config_gate = restart_body.index("if (config_status != 0)")
    config_log = restart_body.index("logmessage(", config_gate)
    config_restore = restart_body.index(
        "rc_service_lifecycle_restore_errno(config_status);", config_log
    )
    config_return = restart_body.index("return config_status;", config_restore)
    assert config_gate < config_log < config_restore < config_return

    # Stop/absence/start is owned by the daemon's script transaction. The
    # C wrapper intentionally delegates the whole restart rather than
    # reproducing a second, partially locked lifecycle.
service_enabled_mode = c_function_body(
    services_source, "service_enabled_mode_status("
)
service_enabled_log = service_enabled_mode.index("logmessage(")
service_enabled_restore = service_enabled_mode.index(
    "rc_service_lifecycle_restore_errno(status);", service_enabled_log
)
service_enabled_return = service_enabled_mode.index(
    "return status;", service_enabled_restore
)
assert service_enabled_mode.index("errno = status;") < service_enabled_log
assert service_enabled_log < service_enabled_restore < service_enabled_return

service_status_header = (root / "trunk/user/rc/src/service_start_status.h").read_text()
assert "rc_service_start_failure_errno" in service_status_header
assert "test_service_start_failure_errno_is_captured_before_diagnostics" in service_status_test
assert "test_service_lifecycle_restore_errno_survives_diagnostics" in service_status_test

# FRP start status is consumed by firmware-update recovery through errno. The
# launcher result and errno must be saved before logging, and errno restored
# before returning to that caller. Stop-side errors receive the same treatment.
frps_containment_stop = c_function_body(services_source, "services_stop_frps(void)")
frp_stop = c_function_body(services_source, "stop_frp(void)")
frp_start = c_function_body(services_source, "start_frp(void)")
frp_restart = c_function_body(services_source, "restart_frp(void)")
frps_authorization = c_function_body(
    services_source, "services_frps_start_authorization_status(void)"
)

for body, call, failure_helper, logger in (
    (frps_containment_stop, 'status = eval("/usr/bin/frp.sh", "stop-server");',
     "rc_service_stop_failure_errno(status, operation_errno)",
     '"FRPS containment stop failed (status=%d, errno=%d)"'),
    (frp_stop, 'status = eval("/usr/bin/frp.sh","stop");',
     "rc_service_stop_failure_errno(status, operation_errno)",
     '"FRP stop failed (status=%d, errno=%d)"'),
):
    call_at = body.index(call)
    clear_at = body.rfind("errno = 0;", 0, call_at)
    capture_at = body.index("operation_errno = errno;", call_at)
    normalize_at = body.index("failure_errno = " + failure_helper + ";", capture_at)
    restore_for_log_at = body.index("errno = failure_errno;", normalize_at)
    log_at = body.index(logger, restore_for_log_at)
    restore_after_log_at = body.index(
        "rc_service_lifecycle_restore_errno(failure_errno);", log_at
    )
    assert 0 <= clear_at < call_at < capture_at < normalize_at
    assert normalize_at < restore_for_log_at < log_at < restore_after_log_at
    assert "status, failure_errno);" in body[log_at:restore_after_log_at]

for body, operation, call, logger in (
    (frp_start, "start", 'status = eval("/usr/bin/frp.sh","start");',
     '"FRP start failed (status=%d, errno=%d)"'),
    (frp_restart, "restart", 'status = eval("/usr/bin/frp.sh","restart");',
     '"FRP restart failed (status=%d, errno=%d)"'),
):
    call_at = body.index(call)
    gate_at = body.index("status = services_frps_start_authorization_status();")
    clear_at = body.index("errno = 0;", gate_at)
    launch_clear_at = body.index("errno = 0;", call_at - 40)
    normalize_at = body.index("failure_errno = launch_attempted ?", call_at)
    eval_normalize_at = body.index(
        "rc_service_eval_failure_errno(status, errno)", normalize_at
    )
    generic_normalize_at = body.index(
        "rc_service_start_failure_errno(status, errno)", eval_normalize_at
    )
    restore_for_log_at = body.index("errno = failure_errno;", generic_normalize_at)
    log_at = body.index(logger, restore_for_log_at)
    restore_after_log_at = body.index(
        "rc_service_lifecycle_restore_errno(failure_errno);", log_at
    )
    assert "int launch_attempted = 0;" in body
    assert body.index("launch_attempted = 1;", call_at) > call_at
    assert gate_at < clear_at < call_at
    assert launch_clear_at < call_at < normalize_at
    assert normalize_at < eval_normalize_at < generic_normalize_at
    assert generic_normalize_at < restore_for_log_at < log_at < restore_after_log_at
    assert "status, failure_errno);" in body[log_at:restore_after_log_at]

stop_call_at = frps_authorization.index("stop_status = services_stop_frps();")
stop_errno_at = frps_authorization.index("stop_errno = errno;", stop_call_at)
stop_log_at = frps_authorization.index(
    '"FRPS authorization failure could not be fully contained (status=%d, errno=%d)"',
    stop_errno_at,
)
auth_restore_at = frps_authorization.index("errno = status;", stop_log_at)
assert stop_call_at < stop_errno_at < stop_log_at < auth_restore_at
assert "stop_status, stop_errno);" in frps_authorization[stop_log_at:auth_restore_at]


telnetd_start = c_function_body(services_source, "start_telnetd_unlocked(void)")
telnetd_impl = (root / "trunk/user/busybox/busybox-1.24.x/networking/telnetd.c").read_text()
assert "if (!(opt & OPT_FOREGROUND))" in telnetd_impl
assert "bb_daemonize_or_rexec(0 /*was DAEMON_CHDIR_ROOT*/, argv);" in telnetd_impl
assert telnetd_impl.index("bb_daemonize_or_rexec(0") < telnetd_impl.index("create_and_bind_stream_or_die")
assert "service_nvram_match_status(" in telnetd_start
assert '"telnetd", "1", 0, &telnet_enabled' in telnetd_start
telnet_enable_read = telnetd_start.index('"telnetd", "1", 0, &telnet_enabled')
telnet_config_failure = telnetd_start.index("if (config_status != 0)", telnet_enable_read)
telnet_disabled = telnetd_start.index("if (!telnet_enabled)", telnet_config_failure)
telnet_start_gate = telnetd_start.index('optional_daemon_start_status("telnetd", "telnetd")')
assert "return config_status;" in telnetd_start[telnet_config_failure:telnet_disabled]
assert "return 0;" in telnetd_start[telnet_disabled:telnet_start_gate]
assert telnet_config_failure < telnet_disabled < telnet_start_gate
assert 'nvram_match("telnetd", "1")' not in telnetd_start
telnetd_start_compact = " ".join(telnetd_start.split())
assert 'logmessage(LOGNAME, "telnetd start aborted: process inventory unavailable (status=%d, errno=%d)", start_status, failure_errno);' in telnetd_start_compact
assert "errno = 0;" in telnetd_start
assert 'start_status = eval("telnetd");' in telnetd_start
assert telnetd_start.index("errno = 0;") < telnetd_start.index('start_status = eval("telnetd");')
assert "rc_service_start_failure_errno(start_status, errno)" in telnetd_start
assert 'telnetd_start_failure_recover(failure_errno, failure_errno, "launcher")' in telnetd_start
assert 'logmessage(LOGNAME, "telnetd launcher failed (status=%d, errno=%d)", start_status, failure_errno);' in telnetd_start
launch_index = telnetd_start.index('start_status = eval("telnetd");')
launch_error_capture = telnetd_start.index("failure_errno = rc_service_eval_failure_errno(start_status, errno);", launch_index)
launch_error_log = telnetd_start.index('logmessage(LOGNAME, "telnetd launcher failed', launch_index)
launch_recovery = telnetd_start.index(
    'telnetd_start_failure_recover(failure_errno, failure_errno, "launcher")',
    launch_error_log,
)
assert launch_index < launch_error_capture < launch_error_log < launch_recovery
launcher_recovery_call = 'telnetd_start_failure_recover(failure_errno, failure_errno, "launcher");'
assert telnetd_start.startswith(launcher_recovery_call, launch_recovery)
assert "start_status, failure_errno);" in telnetd_start[launch_error_log:]
recovery_signature = "telnetd_start_failure_recover(int failure_status, int failure_errno, const char *phase)"
assert recovery_signature in services_source
telnetd_recovery = c_function_body(services_source, recovery_signature)
telnetd_recovery_scan = c_function_body(
    services_source, "telnetd_start_rollback_scan(void *context, int *scan_error)"
)
telnetd_recovery_stop = c_function_body(
    services_source, "telnetd_start_rollback_stop(void *context)"
)
telnetd_recovery_wait = c_function_body(
    services_source, "telnetd_start_rollback_wait(void *context, unsigned int seconds)"
)
assert "detached_daemon_start_rollback_with_grace_ops(" in telnetd_recovery
assert "telnetd_start_rollback_scan" in telnetd_recovery
assert "telnetd_start_rollback_stop" in telnetd_recovery
assert "telnetd_start_rollback_wait" in telnetd_recovery
assert "PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS" in telnetd_recovery
assert "3U" in telnetd_recovery
assert "detached_daemon_start_rollback_with_ops(" not in telnetd_recovery
assert 'optional_daemon_presence("telnetd", scan_error)' in telnetd_recovery_scan
assert "return stop_telnetd_unlocked();" in telnetd_recovery_stop
assert "return service_wait_seconds(seconds);" in telnetd_recovery_wait
assert "process_presence_start_postcondition" in telnetd_start
assert "PROCESS_PRESENCE_START_INITIAL_WAIT_SECONDS" in telnetd_start
assert "PROCESS_PRESENCE_START_PROBE_ATTEMPTS" in telnetd_start
assert 'optional_daemon_presence("telnetd", &scan_error)' in telnetd_start
assert "process_presence_start_retryable_unknown(process_state, failure_errno)" in telnetd_start
assert 'logmessage(LOGNAME, "cannot verify telnetd startup (errno=%d)",' in telnetd_start
assert "failure_errno);" in telnetd_start[telnetd_start.index("cannot verify telnetd startup"): ]
assert "failure_errno = scan_error > 0 ? scan_error : EIO;" in telnetd_start
assert "errno = ETIMEDOUT;" in telnetd_start
telnetd_launch = telnetd_start.index('start_status = eval("telnetd");')
telnetd_initial_wait = telnetd_start.index('service_start_probe_wait("telnetd", PROCESS_PRESENCE_START_INITIAL_WAIT_SECONDS);', telnetd_launch)
telnetd_probe = telnetd_start.index("for (attempt = 0; attempt < PROCESS_PRESENCE_START_PROBE_ATTEMPTS; attempt++)", telnetd_launch)
telnetd_inventory = telnetd_start.index('optional_daemon_presence("telnetd", &scan_error)', telnetd_probe)
telnetd_postcondition = telnetd_start.index("process_presence_start_postcondition(start_status, process_state)", telnetd_inventory)
assert telnetd_launch < telnetd_initial_wait < telnetd_probe < telnetd_inventory < telnetd_postcondition

scut_stop = c_function_body(services_source, "stop_scutclient(void)")
scut_start = c_function_body(services_source, "start_scutclient_with_mode(int enabled)")
scut_restart = c_function_body(services_source, "restart_scutclient(void)")
mentohust_stop = c_function_body(services_source, "stop_mentohust(void)")
mentohust_start = c_function_body(services_source, "start_mentohust_with_mode(int enabled)")
mentohust_restart = c_function_body(services_source, "restart_mentohust(void)")

for name, stop_body, start_body, restart_body, script in (
    ("SCUTClient", scut_stop, scut_start, scut_restart,
     root / "trunk/user/scutclient/scripts/scutclient.sh"),
    ("MentoHUST", mentohust_stop, mentohust_start, mentohust_restart,
     root / "trunk/user/mentohust/scripts/mentohust.sh"),
):
    script_source = script.read_text()
    script_name = "scutclient" if name == "SCUTClient" else "mentohust"
    script_path = "/usr/bin/" + script_name + ".sh"
    service_label = "SCUT client" if name == "SCUTClient" else "MentoHUST"
    assert has_script_action_status(stop_body, service_label, script_path, r'"stop"')
    assert "optional_daemon_stop_status(" not in stop_body
    assert has_script_action_status(start_body, service_label, script_path, r'"start"')
    assert "if (!enabled)" in start_body and "return 0;" in start_body
    assert "optional_daemon_start_status(" not in start_body
    assert "optional_daemon_presence(" not in start_body
    assert has_script_action_status(
        restart_body, service_label, script_path,
        r'enabled\s*\?\s*"restart"\s*:\s*"stop"'
    )
    assert "stop_" + script_name + "()" not in restart_body
    assert "start_" + script_name + "_with_mode(" not in restart_body
    assert "pl_lifecycle_lock_acquire " + script_name in script_source
    assert "pl_lifecycle_lock_release" in script_source
    launch_line = next(line for line in script_source.splitlines()
                       if "start-stop-daemon -S -b" in line)
    assert "8>&-" in launch_line, name + " daemon must not inherit lifecycle fd"
    dispatch = script_source[script_source.rfind('case "$1" in'):]
    assert "restart)" in dispatch
    # Earlier start/stop cases legitimately mention these helpers. Restrict
    # ordering checks to the restart arm so they pin stop-before-start rather
    # than comparing against unrelated earlier dispatch arms.
    restart_arm = dispatch.split("restart)", 1)[1].split("\n\t;;", 1)[0]
    assert restart_arm.index("func_stop") < restart_arm.index("func_start")
    assert "if func_stop; then" in restart_arm

ttyd_start = c_function_body(services_source, "start_ttyd_with_mode(int ttyd_mode)")
ttyd_start_wrapper = c_function_body(services_source, "start_ttyd(void)")
ttyd_restart_wrapper = c_function_body(services_source, "restart_ttyd(void)")
ttyd_shell = (root / "trunk/user/ttyd/ttyd.sh").read_text()
ttyd_lifecycle_test = (root / "trunk/user/ttyd/tests/ttyd_lifecycle.sh").read_text()
ttyd_stop_wrapper = c_function_body(services_source, "stop_ttyd(void)")
assert "if (ttyd_mode != 1)" in ttyd_start and "return 0;" in ttyd_start
assert 'services_protected_listener_start_status("ttyd")' in ttyd_start
ttyd_start_compact = "".join(ttyd_start.split())
ttyd_stop_compact = "".join(ttyd_stop_wrapper.split())
assert 'returnservices_eval_script_action_status("ttyd","/usr/bin/ttyd.sh","start");' in ttyd_start_compact
assert 'returnservices_eval_script_action_status("ttyd","/usr/bin/ttyd.sh","stop");' in ttyd_stop_compact
assert "eval(" not in ttyd_start and "eval(" not in ttyd_stop_wrapper
assert "service_start_probe_wait(" not in ttyd_start
assert "optional_daemon_presence(" not in ttyd_start
assert "optional_daemon_start_status(" not in ttyd_start
assert "optional_daemon_rollback_failed_start(" not in ttyd_start
ttyd_start_wrapper_compact = " ".join(ttyd_start_wrapper.split())
assert 'service_enabled_mode_status( "ttyd", "ttyd_enable", &ttyd_mode);' in ttyd_start_wrapper_compact
assert "return start_ttyd_with_mode(ttyd_mode);" in ttyd_start_wrapper
ttyd_restart_config_gate = ttyd_restart_wrapper.index("if (config_status != 0)")
ttyd_restart_config_log = ttyd_restart_wrapper.index(
    "logmessage(", ttyd_restart_config_gate
)
ttyd_restart_config_restore = ttyd_restart_wrapper.index(
    "rc_service_lifecycle_restore_errno(config_status);",
    ttyd_restart_config_log,
)
ttyd_restart_config_return = ttyd_restart_wrapper.index(
    "return config_status;", ttyd_restart_config_restore
)
assert (
    ttyd_restart_config_gate
    < ttyd_restart_config_log
    < ttyd_restart_config_restore
    < ttyd_restart_config_return
)
assert has_script_action_status(
    ttyd_restart_wrapper, "ttyd", "/usr/bin/ttyd.sh", r'"restart"'
)
assert "if (ttyd_mode != 1)" in ttyd_restart_wrapper
assert "return stop_ttyd();" in ttyd_restart_wrapper
assert "stop_status" not in ttyd_restart_wrapper
assert "start_ttyd_with_mode(" not in ttyd_restart_wrapper
assert "nvram_get_int(" not in ttyd_start_wrapper + ttyd_restart_wrapper
assert "nvram_safe_get(" not in ttyd_start_wrapper + ttyd_restart_wrapper
assert "pl_lifecycle_lock_acquire ttyd" in ttyd_shell
assert 'pl_wait_started "$ttyd_exec" 1 4 1' in ttyd_shell
assert 'pl_stop_named "$ttyd_exec" 3 2' in ttyd_shell
ttyd_launch_line = next(line for line in ttyd_shell.splitlines()
                        if "start-stop-daemon -S -b" in line)
assert "8>&-" in ttyd_launch_line
ttyd_prepare = ttyd_shell[
    ttyd_shell.index("func_prepare_restart()"):
    ttyd_shell.index("\nfunc_start(){")
]
assert ttyd_prepare.index("pl_process_state") < ttyd_prepare.index("ttyd_load_start_settings")
assert "ttyd_restart_settings_prepared=1" in ttyd_prepare
ttyd_load = ttyd_shell[
    ttyd_shell.index("ttyd_load_start_settings()"):
    ttyd_shell.index("\nfunc_prepare_restart()")
]
assert ttyd_load.index("nvram get_checked ttyd_port") < ttyd_load.index("ttyd_normalize_port")
ttyd_start = ttyd_shell[
    ttyd_shell.index("func_start(){"):
    ttyd_shell.index("\nfunc_stop(){")
]
assert 'if [ "$ttyd_restart_settings_prepared" -eq 1 ]; then' in ttyd_start
assert 'ttyd_normalize_port "$ttyd_restart_port"' in ttyd_start
ttyd_restart_impl = ttyd_shell[
    ttyd_shell.index("func_restart()"):
    ttyd_shell.index("\npl_lifecycle_locked=")
]
assert ttyd_restart_impl.index("func_prepare_restart") < ttyd_restart_impl.index("func_stop") < ttyd_restart_impl.index("func_start")
ttyd_dispatch = ttyd_shell[ttyd_shell.rfind('case "$1" in'):]
assert "restart)" in ttyd_dispatch
ttyd_restart_arm = ttyd_dispatch.split("restart)", 1)[1].split("\n\t;;", 1)[0]
assert "func_restart" in ttyd_restart_arm
assert ttyd_dispatch.rfind("pl_lifecycle_lock_release") > ttyd_dispatch.index("restart)")
assert "MOCK_NVRAM_FAIL_AFTER_STOP=1" in ttyd_lifecycle_test
assert "restart accepted a checked port read failure" in ttyd_lifecycle_test
assert "UNKNOWN daemon inventory" in ttyd_lifecycle_test

assert '#if defined(APP_SCUT) || defined(APP_MENTOHUST) || defined(APP_SHADOWSOCKS) || defined(APP_TTYD) || defined(APP_ZEROTIER) || defined(APP_ALDRIVER)' in services_source
script_action = c_function_body(
    services_source, "services_eval_script_action_status(const char *service_name,"
)
script_action_compact = "".join(script_action.split())
script_launch = "launch_status=eval(script_path,action);"
script_normalize = "failure_errno=rc_service_eval_failure_errno(launch_status,launch_errno);"
script_restore = "errno=failure_errno;returnfailure_errno;"
assert "errno=0;" in script_action_compact
assert script_launch in script_action_compact
assert "launch_errno=errno;" in script_action_compact
assert "if(launch_status==0)return0;" in script_action_compact
assert script_normalize in script_action_compact
assert script_restore in script_action_compact
assert script_action_compact.index("errno=0;") < script_action_compact.index(script_launch)
assert script_action_compact.index(script_launch) < script_action_compact.index("launch_errno=errno;")
assert script_action_compact.index("launch_errno=errno;") < script_action_compact.index(script_normalize)
assert script_action_compact.index(script_normalize) < script_action_compact.index(script_restore)

ss_stop = c_function_body(services_source, "stop_ss(void)")
ss_start = c_function_body(services_source, "start_ss(void)")
ss_restart = c_function_body(services_source, "restart_ss(void)")
ss_stop_compact = "".join(ss_stop.split())
ss_start_compact = "".join(ss_start.split())
ss_restart_compact = "".join(ss_restart.split())
assert 'returnservices_eval_script_action_status("Shadowsocks","/usr/bin/shadowsocks.sh","stop");' in ss_stop_compact
assert 'returnservices_eval_script_action_status("Shadowsocks","/usr/bin/shadowsocks.sh","start");' in ss_start_compact
assert 'returnservices_eval_script_action_status("Shadowsocks","/usr/bin/shadowsocks.sh","restart");' in ss_restart_compact
assert ss_start.index('services_protected_listener_start_status("Shadowsocks")') < ss_start.index("services_eval_script_action_status(")
assert ss_restart.index('services_protected_listener_start_status("Shadowsocks")') < ss_restart.index("services_eval_script_action_status(")
assert 'eval("/usr/bin/shadowsocks.sh"' not in ss_start + ss_stop + ss_restart

ss_tunnel_stop = c_function_body(services_source, "stop_ss_tunnel(void)")
ss_tunnel_start = c_function_body(services_source, "start_ss_tunnel_with_mode(int ss_tunnel_mode)")
assert has_script_action_status(
    ss_tunnel_stop, "Shadowsocks tunnel", "/usr/bin/ss-tunnel.sh", r'"stop"'
)
assert has_script_action_status(
    ss_tunnel_start, "Shadowsocks tunnel", "/usr/bin/ss-tunnel.sh", r'"start"'
)
assert 'eval("/usr/bin/ss-tunnel.sh"' not in ss_tunnel_stop + ss_tunnel_start
assert "ss_tunnel_script_status(&available)" in ss_tunnel_stop + ss_tunnel_start
assert "ss_tunnel_missing_helper_stop_status(presence, scan_error)" in ss_tunnel_stop

print("SCUT/MentoHUST/ttyd shell-owned lifecycle transactions and locked detached readiness: PASS")

optional_rollback = c_function_body(
    services_source, "optional_daemon_rollback_failed_start("
)
optional_rollback_compact = "".join(optional_rollback.split())
optional_wait = c_function_body(
    services_source,
    "optional_daemon_rollback_wait(void *context, unsigned int seconds)",
)
assert "detached_daemon_start_rollback_with_grace_ops_and_errno(" in optional_rollback
assert "&stop_status, &stop_errno, &final_state, &scan_error" in optional_rollback
assert "stop_errno=%d" in optional_rollback
assert "saved_errno = errno;" in optional_rollback
assert "errno = saved_errno;" in optional_rollback
assert "return result;" in optional_rollback
assert "optional_daemon_rollback_wait" in optional_rollback
assert "PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS" in optional_rollback
assert "3U" in optional_rollback
assert "detached_daemon_start_rollback_with_ops(" not in optional_rollback
assert "service_wait_seconds(seconds)" in optional_wait
detached_daemon_policy_test = (
    root / "trunk/user/rc/src/tests/detached_daemon_start_policy.c"
).read_text()
assert "test_initial_stop_errno_survives_grace_inventory_scans(void)" in detached_daemon_policy_test
assert "test_initial_stop_errno_survives_grace_inventory_scans();" in detached_daemon_policy_test

optional_start_contracts = (
    ("start_infosvr_unlocked(void)", "adsc_enable"),
    ("start_lltd_unlocked(void)", "lltd_enable"),
    ("start_rstats_unlocked(void)", "rstats_enable"),
)
for signature, flag in optional_start_contracts:
    service_body = c_function_body(services_source, signature)
    service_body_compact = "".join(service_body.split())
    config_read = service_body_compact.index(
        'service_nvram_match_status("' + flag + '","1",0,&enabled);'
    )
    config_error = service_body_compact.index("if(config_status!=0)", config_read)
    disabled = service_body_compact.index("if(!enabled)", config_error)
    assert config_read < config_error < disabled, (
        signature + " checked enable read must precede process preflight"
    )
    assert "returnconfig_status;" in service_body_compact[config_error:], (
        signature + " must propagate enable-read errors"
    )
    if flag in ("lltd_enable", "rstats_enable"):
        helper = "returnstart_" + ("lltd" if flag == "lltd_enable" else "rstats") + "_enabled_unlocked();"
        assert helper in service_body_compact[disabled:]
        assert "optional_daemon_start_status(" not in service_body_compact
    else:
        assert 'nvram_invmatch("' + flag + '","1")' not in service_body_compact

# The public RStats entry points serialize cross-process operations; inspect
# implementation details above in *_unlocked() and retain wrapper guarantees.
for public_name, unlocked_name in (
    ("start_rstats", "start_rstats_unlocked"),
    ("stop_rstats", "stop_rstats_unlocked"),
    ("restart_rstats", "restart_rstats_unlocked"),
):
    wrapper = c_function_body(services_source, public_name + "(void)")
    assert "rstats_lifecycle_lock_acquire()" in wrapper
    assert "status = " + unlocked_name + "();" in wrapper
    assert "rstats_lifecycle_lock_finish(" in wrapper

rstats_lock_finish = c_function_body(services_source, "rstats_lifecycle_lock_finish(")
rstats_lock_finish_compact = "".join(rstats_lock_finish.split())
rstats_release_error = rstats_lock_finish_compact.index("release_errno=errno>0?errno:EIO;")
rstats_release_log = rstats_lock_finish_compact.index(
    'logmessage(LOGNAME,"rstats%sfailed:cannotreleaselifecyclelock(errno=%d)",operation,release_errno);'
)
for stale_label in (
    "lifecycle lock (status=%d)",
    "lifecycle lock release failed (status=%d)",
):
    assert stale_label not in services_source
for diagnostic in (
    "infosvr startup refused: cannot acquire lifecycle lock (errno=%d)",
    "infosvr startup failed: cannot release lifecycle lock (errno=%d)",
    "crond startup refused: cannot acquire lifecycle lock (errno=%d)",
    "networkmap startup refused: cannot acquire lifecycle lock (errno=%d)",
    "telnetd startup refused: cannot acquire lifecycle lock (errno=%d)",
    "SSH start refused: cannot acquire lifecycle lock (errno=%d)",
    "rstats startup refused: cannot acquire lifecycle lock (errno=%d)",
    "LLTD startup refused: cannot acquire lifecycle lock (errno=%d)",
    "logger startup refused: cannot acquire lifecycle lock (errno=%d)",
):
    assert diagnostic in services_source
rstats_release_restore = rstats_lock_finish_compact.index(
    "rc_service_lifecycle_restore_errno(release_errno);"
)
rstats_release_return = rstats_lock_finish_compact.index("return-1;")
assert rstats_release_error < rstats_release_log < rstats_release_restore < rstats_release_return

infosvr_start_public = c_function_body(services_source, "start_infosvr(void)")
infosvr_start_public_compact = "".join(infosvr_start_public.split())
assert infosvr_start_public_compact.index("infosvr_lifecycle_lock_acquire();") < infosvr_start_public_compact.index("start_infosvr_unlocked();")
assert infosvr_start_public_compact.index("start_infosvr_unlocked();") < infosvr_start_public_compact.index("infosvr_lifecycle_lock_release(lock_fd)")

infosvr_start_wrapper = c_function_body(services_source, "start_infosvr_unlocked(void)")
infosvr_start_wrapper_compact = "".join(infosvr_start_wrapper.split())
assert infosvr_start_wrapper_compact.index(
    'service_nvram_match_status("adsc_enable","1",0,&enabled);'
) < infosvr_start_wrapper_compact.index("if(config_status!=0)")
assert infosvr_start_wrapper_compact.index("if(config_status!=0)") < infosvr_start_wrapper_compact.index("if(!enabled)")
assert "returnstart_infosvr_enabled_unlocked();" in infosvr_start_wrapper_compact
assert "optional_daemon_start_status(" not in infosvr_start_wrapper

infosvr_start = c_function_body(services_source, "start_infosvr_enabled_unlocked(void)")
infosvr_start_compact = "".join(infosvr_start.split())
infosvr_readiness = infosvr_start.index(
    'services_lan_bound_service_start_status("infosvr")'
)
infosvr_presence = infosvr_start.index(
    'optional_daemon_start_status("infosvr", "infosvr")'
)
assert infosvr_readiness < infosvr_presence
assert 'optional_daemon_start_status("infosvr","infosvr")' in infosvr_start_compact
assert '"adsc_enable"' not in infosvr_start
infosvr_launch = infosvr_start.index('start_status = eval("/usr/sbin/infosvr", IFNAME_BR);')
infosvr_failure = infosvr_start.index("if (start_status != 0)", infosvr_launch)
infosvr_failure_branch = infosvr_start[infosvr_failure:].split("\n\t}", 1)[0]
infosvr_failure_branch_compact = "".join(infosvr_failure_branch.split())
infosvr_errno_capture = infosvr_failure_branch_compact.index(
    "start_errno=rc_service_eval_failure_errno(start_status,errno);"
)
infosvr_failure_log = infosvr_failure_branch.index("logmessage(")
infosvr_failure_rollback = infosvr_failure_branch.index(
    'optional_daemon_rollback_failed_start("infosvr", -1, start_errno)'
)
assert infosvr_errno_capture < infosvr_failure_log < infosvr_failure_rollback
assert "return start_status;" not in infosvr_failure_branch

crond_start = c_function_body(services_source, "start_crond_enabled_unlocked(int timezone_prepared)")
crond_launch = crond_start.index("launch_status = _eval(crond_argv, NULL, 0, NULL);")
crond_failure = crond_start.index("if (launch_status != 0)", crond_launch)
crond_failure_branch = crond_start[crond_failure:].split("\n\t}", 1)[0]
crond_errno_capture = crond_failure_branch.index(
    "launch_errno = rc_service_eval_failure_errno(launch_status, errno);"
)
crond_failure_log = crond_failure_branch.index('logmessage(LOGNAME, "crond launcher failed (status=%d, errno=%d)", launch_status, launch_errno);')
crond_failure_rollback = crond_failure_branch.index(
    'optional_daemon_rollback_failed_start("crond", -1, launch_errno)'
)
assert crond_errno_capture < crond_failure_log < crond_failure_rollback
assert "launch_status, launch_errno);" in crond_failure_branch[crond_failure_log:]

networkmap_start = c_function_body(services_source, "start_networkmap_unlocked(int first_call)")
networkmap_readiness = networkmap_start.index(
    'services_lan_bound_service_start_status("networkmap")'
)
networkmap_inventory = networkmap_start.index(
    'process_inventory_scan("networkmap", &snapshot)'
)
assert networkmap_readiness < networkmap_inventory
networkmap_launch_call = 'launch_status = eval("/usr/sbin/networkmap", (first_call) ? "-w" : "");'
networkmap_launch_at = networkmap_start.index(networkmap_launch_call)
networkmap_errno_at = networkmap_start.index("launch_errno = rc_service_eval_failure_errno(launch_status, errno);", networkmap_launch_at)
networkmap_log_at = networkmap_start.index('"networkmap launch failed (status=%d, errno=%d)"', networkmap_errno_at)
networkmap_rollback_at = networkmap_start.index('optional_daemon_rollback_failed_start("networkmap", launch_status, launch_errno)', networkmap_log_at)
assert networkmap_launch_at < networkmap_errno_at < networkmap_log_at < networkmap_rollback_at
assert "launch_status, launch_errno);" in networkmap_start[networkmap_log_at:networkmap_rollback_at]


# A normal eval/_eval child exit code is not errno. Check direct wait-status
# callers here; helper-owned launchers (services_eval_script_action_status(),
# aliddns_run_action(), and TTYD) have dedicated action/errno contracts.
for signature, launch_call, errno_helper in (
    ("start_syslogd_unlocked(void)", "_eval(syslogd_argv, NULL, 0, NULL)", "rc_service_eval_failure_errno(start_status, errno)"),
    ("start_klogd_unlocked(void)", "eval(\"/sbin/klogd\")", "rc_service_eval_failure_errno(start_status, errno)"),
    ("start_infosvr_enabled_unlocked(void)", "eval(\"/usr/sbin/infosvr\", IFNAME_BR)", "rc_service_eval_failure_errno(start_status, errno)"),
    ("start_crond_enabled_unlocked(int timezone_prepared)", "_eval(crond_argv, NULL, 0, NULL)", "rc_service_eval_failure_errno(launch_status, errno)"),
    ("start_networkmap_unlocked(int first_call)", "eval(\"/usr/sbin/networkmap\", (first_call) ? \"-w\" : \"\")", "rc_service_eval_failure_errno(launch_status, errno)"),
    ("start_telnetd_unlocked(void)", "eval(\"telnetd\")", "rc_service_eval_failure_errno(start_status, errno)"),
    ("start_sshd_with_mode(int sshd_mode, int binary_preflight_done)", "eval(\"/usr/bin/sshd.sh\", \"start\")", "rc_service_eval_failure_errno(start_status, errno)"),
    ("start_frp(void)", "eval(\"/usr/bin/frp.sh\",\"start\")", "rc_service_eval_failure_errno(status, errno)"),
    ("restart_frp(void)", "eval(\"/usr/bin/frp.sh\",\"restart\")", "rc_service_eval_failure_errno(status, errno)"),
    ("start_httpd_locked(int restart_fw)", "_eval(httpd_argv, NULL, 0, NULL)", "rc_service_eval_failure_errno(launch_status, errno)"),
    ("start_rstats_enabled_unlocked(void)", "eval(\"/sbin/rstats\")", "rc_service_eval_failure_errno(start_status, errno)"),
    ("start_lltd_enabled_unlocked(void)", "eval(\"/bin/lld2d\", IFNAME_BR)", "rc_service_eval_failure_errno(start_status, errno)"),
):
    launcher = c_function_body(services_source, signature)
    compact_launcher = "".join(launcher.split())
    assert "".join(launch_call.split()) in compact_launcher, signature
    assert "".join(errno_helper.split()) in compact_launcher, signature

aliddns_action = c_function_body(services_source, "aliddns_run_action(const char *action)")
# The helper's argument list is intentionally wrapped across source lines;
# compare its compact form so formatting cannot break the semantic contract.
compact_aliddns_action = "".join(aliddns_action.split())
assert 'launch_status=eval("/usr/bin/aliddns.sh",action);' in compact_aliddns_action
assert "launch_errno=errno;" in compact_aliddns_action
assert "if(launch_status==0)return0;" in compact_aliddns_action
assert "failure_errno=rc_service_eval_failure_errno(launch_status,launch_errno);" in compact_aliddns_action
assert "errno=failure_errno;" in compact_aliddns_action
assert "returnfailure_errno;" in compact_aliddns_action
assert (compact_aliddns_action.index("errno=0;") <
        compact_aliddns_action.index('launch_status=eval("/usr/bin/aliddns.sh",action);') <
        compact_aliddns_action.index("launch_errno=errno;") <
        compact_aliddns_action.index("if(launch_status==0)return0;") <
        compact_aliddns_action.index("failure_errno=rc_service_eval_failure_errno(launch_status,launch_errno);") <
        compact_aliddns_action.index("errno=failure_errno;") <
        compact_aliddns_action.index("returnfailure_errno;"))
for signature, action in (
    ("start_aliddns(void)", "start"),
    ("stop_aliddns(void)", "stop"),
    ("restart_aliddns(void)", "restart"),
):
    wrapper = c_function_body(services_source, signature)
    assert 'return aliddns_run_action("' + action + '");' in wrapper, signature

infosvr_restart = c_function_body(services_source, "restart_infosvr_unlocked(void)")
infosvr_restart_compact = "".join(infosvr_restart.split())
assert infosvr_restart_compact.index('service_nvram_match_status("adsc_enable","1",0,&enabled);') < infosvr_restart_compact.index("stop_infosvr_unlocked()")
assert infosvr_restart_compact.index("if(config_status!=0)returnconfig_status;") < infosvr_restart_compact.index("stop_infosvr_unlocked()")
assert "returnstart_infosvr_enabled_unlocked();" in infosvr_restart_compact
assert "returnstart_infosvr_unlocked();" not in infosvr_restart_compact
infosvr_stop_call = infosvr_restart_compact.index("stop_status=stop_infosvr_unlocked();")
infosvr_inventory = infosvr_restart_compact.index(
    'process_state=process_inventory_scan("infosvr",&snapshot);', infosvr_stop_call
)
infosvr_restart_gate = infosvr_restart_compact.index(
    "infosvr_restart_can_start(stop_status,process_state)", infosvr_inventory
)
infosvr_disabled_gate = infosvr_restart_compact.index("if(!enabled){", infosvr_restart_gate)
infosvr_enabled_start = infosvr_restart_compact.index(
    "returnstart_infosvr_enabled_unlocked();", infosvr_disabled_gate
)
assert infosvr_stop_call < infosvr_inventory < infosvr_restart_gate < infosvr_disabled_gate < infosvr_enabled_start
assert "if(!infosvr_restart_can_start(stop_status,process_state)){" in infosvr_restart_compact
assert "if(!enabled){if(stop_status!=0&&stop_errno>0)errno=stop_errno;returnstop_status;}" in infosvr_restart_compact

infosvr_policy = (root / "trunk/user/rc/src/infosvr_daemon_policy.h").read_text()
infosvr_test = (root / "trunk/user/rc/src/tests/infosvr_daemon_policy.c").read_text()
infosvr_restart_policy = c_function_body(infosvr_policy, "infosvr_restart_can_start(")
assert "return process_state == PROCESS_PRESENCE_ABSENT;" in infosvr_restart_policy
assert "test_failed_stop_does_not_override_confirmed_absence" in infosvr_test
assert "test_remaining_process_blocks_replacement" in infosvr_test
assert "test_unknown_inventory_blocks_replacement" in infosvr_test
infosvr_postcondition = c_function_body(infosvr_policy, "infosvr_start_postcondition(")
assert "return -1;" in infosvr_postcondition
assert "return launch_status;" not in infosvr_postcondition
assert "test_start_normalizes_launcher_failure_for_pid1" in infosvr_test
boot_services = c_function_body(services_source, "start_services_once(int is_ap_mode, int *fatal_rollback_status,")
for call in ("start_infosvr()", "start_lltd()", "start_rstats()", "start_crond()", "start_watchdog()"):
    assert call in boot_services, "missing optional daemon startup: " + call
boot_services_compact = "".join(boot_services.split())
for contract in (
    "errno=0;watchdog_start_status=start_watchdog();watchdog_start_errno=errno;start_status=rc_service_start_status_with_errno(start_status,watchdog_start_status,watchdog_start_errno);",
    "errno=0;httpd_start_status=start_httpd(0);httpd_start_errno=errno;start_status=rc_service_start_status_with_errno(start_status,httpd_start_status,httpd_start_errno);",

    "errno=0;telnetd_start_status=start_telnetd();telnetd_start_errno=errno;start_status=rc_service_start_status_with_errno(start_status,telnetd_start_status,telnetd_start_errno);",
    "errno=0;sshd_start_status=start_sshd();sshd_start_errno=errno;start_status=rc_service_start_status_with_errno(start_status,sshd_start_status,sshd_start_errno);",
    "errno=0;crond_start_status=start_crond();crond_start_errno=errno;start_status=rc_service_start_status_with_errno(start_status,crond_start_status,crond_start_errno);",
    "errno=0;networkmap_start_status=start_networkmap(1);networkmap_start_errno=errno;",
    "start_status=rc_service_start_status_with_errno(start_status,networkmap_start_status,networkmap_start_errno);",
    "errno=0;rstats_start_status=start_rstats();rstats_start_errno=errno;start_status=rc_service_start_status_with_errno(start_status,rstats_start_status,rstats_start_errno);",
    "errno=0;infosvr_start_status=start_infosvr();infosvr_start_errno=errno;start_status=rc_service_start_status_with_errno(start_status,infosvr_start_status,infosvr_start_errno);",
    "errno=0;lltd_start_status=start_lltd();lltd_start_errno=errno;start_status=rc_service_start_status_with_errno(start_status,lltd_start_status,lltd_start_errno);",
):
    assert contract in boot_services_compact, "missing boot startup errno propagation: " + contract
assert "test_boot_start_errno_aggregation_preserves_errno_and_first_failure" in service_status_test
assert "rc_service_start_status_with_errno" in service_status_header
assert "rc_first_service_start_status(start_status,start_watchdog())" not in boot_services_compact
assert "rc_first_service_start_status(start_status,start_lltd())" not in boot_services_compact
assert "rc_first_service_start_status(start_status,start_infosvr())" not in boot_services_compact
upnp_boot_gate = boot_services.split("if (upnp_boot_start_allowed)", 1)[1].split("} else {", 1)[0]
assert "start_upnp()" in upnp_boot_gate
assert "if (!is_upnp_run())" not in upnp_boot_gate, (
    "boot UPnP start must not use an unlocked presence check before its lifecycle lock"
)
upnp_start_entry = c_function_body(lifecycle_services_ex, "int\nstart_upnp(void)")
assert upnp_start_entry.index("miniupnpd_lifecycle_lock_acquire()") < upnp_start_entry.index(
    "start_upnp_locked()"
)
upnp_start_locked = c_function_body(lifecycle_services_ex, "start_upnp_locked(void)")
already_running = upnp_start_locked.index('if (state == PROCESS_PRESENCE_RUNNING)')
config_publish = upnp_start_locked.index("miniupnpd_config_publish(")
assert already_running < config_publish
assert "miniupnpd is already running; duplicate start skipped" in upnp_start_locked
assert upnp_start_locked[already_running:config_publish].count("return 0;") >= 1
print("boot UPnP start is serialized and idempotent under the MiniUPnP lifecycle lock: PASS")
print("optional infosvr/LLTD/rstats disabled-start status aggregation: PASS")



# Shell eval/_eval results are child wait statuses, not errno-style
# service results. Rollback adapters preserve their start_status argument,
# so each launcher-failure path must pass the normalized errno to rollback.
launcher_watchdog_source = (root / "trunk/user/rc/src/watchdog.c").read_text()
launcher_gpio_source = (root / "trunk/user/rc/src/gpio_btn.c").read_text()
launcher_services_source = (root / "trunk/user/rc/src/services.c").read_text()
launcher_services_ex_source = (root / "trunk/user/rc/src/services_ex.c").read_text()
launcher_openvpn_source = (root / "trunk/user/rc/src/vpn_openvpn.c").read_text()
launcher_net_wan_source = (root / "trunk/user/rc/src/net_wan.c").read_text()

watchdog_launcher = c_function_body(launcher_watchdog_source, "start_watchdog(void)")
watchdog_launcher_compact = "".join(watchdog_launcher.split())
assert "launch_errno=rc_service_eval_failure_errno(launch_status,launch_errno);" in watchdog_launcher_compact
assert 'returnwatchdog_rollback_failed_start(launch_errno,launch_errno,"launcher");' in watchdog_launcher_compact

gpio_launcher = c_function_body(launcher_gpio_source, "start_gpio_btn(void)")
gpio_launcher_compact = "".join(gpio_launcher.split())
assert "start_errno=rc_service_eval_failure_errno(launch_status,launch_errno);" in gpio_launcher_compact
assert "gpio_btn_start_policy_status(start_errno,PROCESS_PRESENCE_UNKNOWN)" in gpio_launcher_compact

networkmap_launcher = c_function_body(
    launcher_services_source, "start_networkmap_unlocked(int first_call)"
)
networkmap_launcher_compact = "".join(networkmap_launcher.split())
assert 'returnoptional_daemon_rollback_failed_start("networkmap",launch_errno,launch_errno);' in networkmap_launcher_compact

telnetd_launcher = c_function_body(
    launcher_services_source, "start_telnetd_unlocked(void)"
)
assert 'returntelnetd_start_failure_recover(failure_errno,failure_errno,"launcher");' in "".join(telnetd_launcher.split())
sshd_launcher = c_function_body(
    launcher_services_source, "start_sshd_with_mode(int sshd_mode, int binary_preflight_done)"
)
assert 'returnsshd_start_failure_recover(start_errno,"launcher",NULL,NULL);' in "".join(sshd_launcher.split())
httpd_launcher = c_function_body(
    launcher_services_source, "start_httpd_locked(int restart_fw)"
)
assert 'returnhttpd_start_failure_recover(launch_errno,"launcher");' in "".join(httpd_launcher.split())

dnsmasq_start_launcher = c_function_body(
    launcher_services_ex_source, "start_dns_dhcpd_locked(int is_ap_mode)"
)
dnsmasq_start_compact = "".join(dnsmasq_start_launcher.split())
assert "rc_service_eval_failure_errno(launch_status,launch_errno)" in dnsmasq_start_compact
assert "if(launch_status!=0)status=start_errno;" in dnsmasq_start_compact
assert dnsmasq_start_compact.index(
    "if(launch_status!=0)status=start_errno;"
) < dnsmasq_start_compact.index("dnsmasq_rollback_failed_start(")

dnsmasq_restart_launcher = c_function_body(
    launcher_services_ex_source, "restart_dhcpd_locked(void)"
)
dnsmasq_restart_compact = "".join(dnsmasq_restart_launcher.split())
assert "if(launch_status!=0)start_status=start_errno;" in dnsmasq_restart_compact
assert dnsmasq_restart_compact.index(
    "if(launch_status!=0)start_status=start_errno;"
) < dnsmasq_restart_compact.index("dnsmasq_rollback_failed_start(")

miniupnp_launcher = c_function_body(
    launcher_services_ex_source, "start_upnp_locked(void)"
)
miniupnp_compact = "".join(miniupnp_launcher.split())
assert "detached_daemon_start_rollback_with_grace_ops(start_errno,start_errno,miniupnpd_rollback_stop" in miniupnp_compact
assert "ret=start_errno;" in miniupnp_compact

inadyn_launcher = c_function_body(
    launcher_services_ex_source, "start_ddns_locked(int clear_cache)"
)
assert 'inadyn_rollback_failed_start(start_errno,start_errno,"launcher",' in "".join(inadyn_launcher.split())

openvpn_server_launcher = c_function_body(
    launcher_openvpn_source, "start_openvpn_server(void)"
)
openvpn_client_launcher = c_function_body(
    launcher_openvpn_source, "start_openvpn_client(void)"
)
for openvpn_launcher in (openvpn_server_launcher, openvpn_client_launcher):
    openvpn_compact = "".join(openvpn_launcher.split())
    assert "launcher_status!=0?launch_errno:launch_status,launch_errno);" in openvpn_compact

mwan_cleanup = c_function_body(
    launcher_net_wan_source, "stop_pppoe_mwan_interfaces(void)"
)
mwan_cleanup_compact = "".join(mwan_cleanup.split())
assert "saved_errno=rc_service_eval_failure_errno(cleanup_status,errno);" in mwan_cleanup_compact
assert "returnsaved_errno;" in mwan_cleanup_compact
assert "return cleanup_status>0?cleanup_status:-1;" not in mwan_cleanup_compact
assert "rc_service_eval_failure_errno(37, 0)" in service_status_test
print("errno-style rollback status normalization for eval() launchers: PASS")


# WAN0 defaults/runtime identity must be checked before PID 1 permits boot
# services to start. A single failed write is fatal instead of leaving a
# partially initialized wan0_ tuple while initialization reports success.
wan0_get = c_function_body(rc_source, "rc_wan0_nvram_get_owned(")
assert "nvram_get_checked(param_name, &cached_value)" in wan0_get
assert "rc_wan_nvram_read_status(api_result, saved_errno)" in wan0_get
assert "malloc(strlen(cached_value) + 1)" in wan0_get
assert "memcpy(*value, cached_value, strlen(cached_value) + 1)" in wan0_get
wan0_set_default = c_function_body(rc_source, "rc_wan0_nvram_set_default(")
assert "nvram_set_temp(param_name, value)" in wan0_set_default
assert "rc_wan_nvram_write_status(api_result, saved_errno)" in wan0_set_default
wan0_runtime_set = c_function_body(rc_source, "set_wan0_runtime_value_status(")
assert "if (status != 0)" in wan0_runtime_set
assert (
    wan0_runtime_set.index("logmessage(LOGNAME,")
    < wan0_runtime_set.index("rc_service_lifecycle_restore_errno(status);")
    < wan0_runtime_set.index("return status;")
)
wan0_init = c_function_body(rc_source, "set_wan0_vars(void)")
assert "rc_wan_nvram_copy_missing_default(" in wan0_init
assert "rc_wan0_nvram_get_owned" in wan0_init
assert "rc_wan0_nvram_set_default" in wan0_init
assert "nvram_get(" not in wan0_init
assert "if (status != 0)" in wan0_init
wan0_default_failure = wan0_init.split("if (status != 0)", 1)[1].split("}", 1)[0]
assert (
    wan0_default_failure.index("logmessage(LOGNAME,")
    < wan0_default_failure.index("rc_service_lifecycle_restore_errno(status);")
    < wan0_default_failure.index("return status;")
)
assert "return status;" in wan0_init
assert "rc_wan_nvram_set_required_values(" in wan0_init
for field in (
    '"unit"', '"primary"', '"ifname"', '"uptime"', '"dltime"',
    '"bytes_rx"', '"bytes_tx"', '"ifname_t"',
):
    assert field in wan0_init, "WAN0 initialization field missing: " + field

char_to_ascii_impl = c_function_body(
    common_ex, "char_to_ascii(char *output, size_t output_size, const char *input)"
)
assert '#include "char_to_ascii_policy.h"' in common_ex
assert '#include "char_to_ascii_policy.h"' in rc_source
assert 'int char_to_ascii(char *output, size_t output_size, const char *input);' in rc_header
assert "void char_to_ascii(char *output, char *input);" not in rc_header
assert "#include <stddef.h>" in rc_header
assert "return rc_char_to_ascii_encode(output, output_size, input);" in char_to_ascii_impl
assert "sprintf(" not in char_to_ascii_impl and "strcpy(" not in char_to_ascii_impl
assert "const unsigned char *source" in char_to_ascii_policy
assert "input_length == RC_WLAN_SSID_MAX_LEN" in char_to_ascii_policy
assert "required > output_size" in char_to_ascii_policy
assert "hex[value >> 4]" in char_to_ascii_policy
assert "hex[value & 0x0f]" in char_to_ascii_policy
assert "errno = EMSGSIZE" in char_to_ascii_policy
assert "errno = ENOSPC" in char_to_ascii_policy
assert "RC_CHAR_TO_ASCII_MAX_OUTPUT_SIZE (RC_WLAN_SSID_MAX_LEN * 3U + 1U)" in char_to_ascii_policy
for marker in (
    "Bounded WLAN SSID percent-encoding regression: PASS",
    "RC_WLAN_SSID_MAX_LEN * 3U",
    '"ssid%20with%2525"',
    '"%C3%A9"',
    "errno == EMSGSIZE",
    "errno == ENOSPC",
):
    assert marker in char_to_ascii_test, marker

# Checked WLAN setters return positive errno-style statuses. Keep errno aligned
# with that status after diagnostics, because init_router consumes both.
for setter_signature in (
    "rc_nvram_wlan_set_checked(int is_aband, const char *param, const char *value)",
    "rc_nvram_wlan_set_int_checked(int is_aband, const char *param, int value)",
):
    setter_body = c_function_body(rc_source, setter_signature)
    setter_compact = "".join(setter_body.split())
    setter_log_at = setter_compact.index("logmessage(")
    setter_errno_restore_at = setter_compact.index(
        "rc_service_lifecycle_restore_errno(status);", setter_log_at
    )
    setter_return_at = setter_compact.index("returnstatus;", setter_errno_restore_at)
    assert setter_log_at < setter_errno_restore_at < setter_return_at
    assert "if(status!=0){" in setter_compact
    assert "intstatus=nvram_wlan_set" in setter_compact

misc_init = c_function_body(rc_source, "nvram_convert_misc_values(void)")
misc_init_compact = "".join(misc_init.split())
assert (
    'if(status!=0){rc_service_lifecycle_restore_errno(status);logmessage(LOGNAME,"routermodeNVRAMreadfailed(status=%d)",status);rc_service_lifecycle_restore_errno(status);returnstatus;}'
    in misc_init_compact
)
assert (
    'status=rc_router_mode_nvram_configure(sw_mode,rc_nvram_policy_set,NULL,&sw_mode);if(status!=0){saved_errno=rc_service_start_failure_errno(status,errno);logmessage(LOGNAME,"routermodeNVRAMpublicationfailed(status=%d)",status);rc_service_lifecycle_restore_errno(saved_errno);returnstatus;}'
    in misc_init_compact
)
for band in ("5 GHz", "2.4 GHz"):
    assert (
        'if(char_to_ascii(buff,sizeof(buff),wlan_value)!=0){status=errno?errno:EIO;'
        'logmessage(LOGNAME,"unabletoencode' + band.replace(" ", "") + 'SSID(status=%d)",status);'
        'rc_service_lifecycle_restore_errno(status);returnstatus;}'
    ) in misc_init_compact
assert misc_init.count("char_to_ascii(buff, sizeof(buff), wlan_value)") == 2
assert "rc_nvram_wlan_read_checked(" in misc_init
assert "rc_nvram_wlan_read_int_checked(" in misc_init
assert "nvram_wlan_get(" not in misc_init
assert "nvram_wlan_get_int(" not in misc_init
assert "char buff[RC_CHAR_TO_ASCII_MAX_OUTPUT_SIZE];" in misc_init
assert misc_init.count("if (char_to_ascii(") == 2
assert "return status;" in misc_init

assert "status = set_wan0_vars();" in misc_init
assert misc_init.index("status = set_wan0_vars();") < misc_init.index("set_usb_modem_dev_wan(0, 0);")
usb_clear_gate = misc_init.split(
    "status = set_usb_modem_dev_wan(0, 0);", 1
)[1].split("/* WAN reset stages", 1)[0]
usb_clear_gate_compact = "".join(usb_clear_gate.split())
assert (
    'logmessage(LOGNAME,"Routerinitializationstopped:cannotclearUSBmodemWANselection(status=%d)",status);'
    "rc_service_lifecycle_restore_errno(status);returnstatus;"
) in usb_clear_gate_compact
assert "reset_wan_vars();" in misc_init
wan_reset_status_gate = misc_init.split(
    "status = get_wan_vars_reset_status();", 1
)[1].split("/* Setup LAN identity", 1)[0]
wan_reset_status_gate_compact = "".join(wan_reset_status_gate.split())
assert (
    'logmessage(LOGNAME,"Routerinitializationstopped:WANresetfailed(status=%d)",status);'
    "rc_service_lifecycle_restore_errno(status);returnstatus;"
) in wan_reset_status_gate_compact
assert "if (status != 0) return status;" in re.sub(r"\s+", " ", misc_init)
net_wan_source = (root / "trunk/user/rc/src/net_wan.c").read_text()
wan_reset_definition = c_function_body(net_wan_source, "reset_wan_vars_status(void)")
assert "static int\nreset_wan_vars_status(void)" in net_wan_source
assert "return proto_status;" in wan_reset_definition
wan_reset_getter = c_function_body(net_wan_source, "get_wan_vars_reset_status(void)")
assert "return wan_vars_reset_status;" in wan_reset_getter
assert "int get_wan_vars_reset_status(void);" in rc_header

wan_reset_at = misc_init.index("reset_wan_vars();")
wan_reset_status_at = misc_init.index("status = get_wan_vars_reset_status();")
wan_reset_gate = misc_init[wan_reset_status_at:].split(
    "if (status != 0)", 1
)[1].split("/* Setup LAN identity", 1)[0]
assert "return status;" in wan_reset_gate
assert "reset_wan_vars_status();" not in misc_init
assert wan_reset_at < wan_reset_status_at < misc_init.index("reset_lan_vars_status();")

# LAN boot identity and runtime snapshot are checked operations. The cached
# MAC/address strings are copied before a write can invalidate NVRAM storage.
lan_get = c_function_body(net_lan_notification, "lan_nvram_get_checked(")
assert "nvram_get_checked(param_name, value)" in lan_get
lan_set = c_function_body(net_lan_notification, "lan_nvram_set_value_status(")
assert "nvram_set_temp(param_name, value)" in lan_set
assert "nvram_set(param_name, value)" in lan_set
assert "rc_wan_nvram_write_status(api_result, saved_errno)" in lan_set
lan_mac_reset = c_function_body(net_lan_notification, "reset_lan_vars_status(void)")
assert '"il0macaddr"' in lan_mac_reset
assert "rc_wan_nvram_copy_value(lan_nvram_get_checked" in lan_mac_reset
assert '"lan_hwaddr"' in lan_mac_reset
assert "rc_wan_nvram_set_required_values(" in lan_mac_reset
lan_temp_reset = c_function_body(net_lan_notification, "reset_lan_temp_status(void)")
for key in ('"lan_ipaddr"', '"lan_netmask"'):
    assert key in lan_temp_reset
assert "rc_wan_nvram_copy_snapshot(" in lan_temp_reset
assert 'snapshot_fields[0].param_name = "lan_ipaddr";' in lan_temp_reset
assert 'snapshot_fields[1].param_name = "lan_netmask";' in lan_temp_reset
assert "lan_dhcp_snapshot_begin" in lan_temp_reset
assert "lan_dhcp_snapshot_get" in lan_temp_reset
assert "lan_dhcp_snapshot_end" in lan_temp_reset
for key in (
    '"lan_ipaddr_t"', '"lan_netmask_t"', '"lan_gateway_t"',
    '"lan_domain_t"', '"lan_dns_t"',
):
    assert key in lan_temp_reset
assert "rc_wan_nvram_set_required_values(" in lan_temp_reset
assert "lan_default_subnet_publish_with(" in lan_temp_reset
assert '#include "lan_subnet_default_policy.h"' in net_lan_notification
lan_subnet_policy = (root / "trunk/user/rc/src/lan_subnet_default_policy.h").read_text()
lan_subnet_test = (root / "trunk/user/rc/src/tests/lan_subnet_default_policy.c").read_text()
assert 'values[0].param_name = "lan_netmask";' in lan_subnet_policy
assert 'values[1].param_name = "lan_ipaddr";' in lan_subnet_policy
assert "test_failed_address_write_keeps_address_retry_sentinel" in lan_subnet_test
assert "test_failed_mask_write_does_not_publish_address" in lan_subnet_test
wan_dhcp_workflow = (root / ".github/workflows/wan-dhcp-callback-stability.yml").read_text()
for path in (
    "trunk/user/rc/src/lan_subnet_default_policy.h",
    "trunk/user/rc/src/tests/lan_subnet_default_policy.c",
):
    assert wan_dhcp_workflow.count('"' + path + '"') == 2
assert "Compile and run LAN default subnet retry ordering regression" in wan_dhcp_workflow
assert "if (status != 0)" in lan_temp_reset

lan_mac_at = misc_init.index("status = reset_lan_vars_status();")
lan_mac_gate = misc_init[lan_mac_at:].split("if (status != 0)", 1)[1].split(
    "status = reset_lan_temp_status();", 1
)[0]
assert "return status;" in lan_mac_gate
lan_temp_at = misc_init.index("status = reset_lan_temp_status();")
lan_temp_gate = misc_init[lan_temp_at:].split("if (status != 0)", 1)[1].split(
    "time_zone_x_mapping();", 1
)[0]
assert "return status;" in lan_temp_gate
assert lan_mac_at < lan_temp_at < misc_init.index("time_zone_x_mapping();")
assert "int reset_lan_vars_status(void);" in rc_header
assert "int reset_lan_temp_status(void);" in rc_header

lan_nvram_test = (root / "trunk/user/rc/src/tests/wan_nvram_status_policy.c").read_text()
assert "test_lan_boot_runtime_snapshot_stops_at_each_failed_write" in lan_nvram_test
assert "test_lan_boot_runtime_snapshot_stops_at_each_failed_write();" in lan_nvram_test
assert '"trunk/user/rc/src/tests/wan_nvram_status_policy.c"' in process_workflow
assert "Compile and run WAN0 NVRAM initialization failure regression" in process_workflow
print("LAN MAC/default/runtime NVRAM fail-closed boot gate: PASS")

router_init = c_function_body(rc_source, "init_router(void)")
for probe, diagnostic in (
    ("rtl8367_node_status", "RTL8367devicenodeunavailableorunsafe(status=%d)"),
    ("mtk_esw_node_status", "MediaTekswitchdevicenodeunavailableorunsafe(status=%d)"),
):
    probe_call_at = router_init.index("status = " + probe + "();")
    probe_errno_at = router_init.rfind("errno = 0;", 0, probe_call_at)
    probe_return_at = router_init.index(
        "return INIT_ROUTER_RESULT_FATAL;", probe_call_at
    )
    assert probe_errno_at >= 0
    probe_gate_compact = "".join(
        router_init[probe_errno_at:probe_return_at].split()
    )
    assert probe_gate_compact.index("errno=0;") < probe_gate_compact.index(
        "status=" + probe + "();"
    )
    assert (
        "if(status!=0){intstatus_errno=rc_service_start_status_errno(status,errno);"
        'logmessage(LOGNAME,"' + diagnostic + '",status);'
        "rc_service_lifecycle_restore_errno(status_errno);"
    ) in probe_gate_compact
# Every raw startup operation whose -1 result relies on errno starts
# with an isolated snapshot; a previous successful stage must not leak errno.
for startup_call, assignment in (
    ("nvram_convert_old_params(&legacy_migration_changed)", "legacy_migration_status ="),
    ("get_eeprom_params()", "eeprom_params_status ="),
    ("rc_nvram_commit_if_needed(", "nvram_commit_status ="),
    ("gen_ralink_config_2g(0)", "wireless_config_status ="),
    ("gen_ralink_config_5g(0)", "wireless_config_status ="),
):
    startup_call_at = router_init.index(startup_call)
    startup_errno_reset_at = router_init.rfind("errno = 0;", 0, startup_call_at)
    assert startup_errno_reset_at >= 0
    reset_to_call = "".join(
        router_init[startup_errno_reset_at + len("errno = 0;"):startup_call_at].split()
    )
    assert reset_to_call == assignment.replace(" ", "")

misc_init_for_snapshot = c_function_body(
    rc_source, "nvram_convert_misc_values(void)"
)
mode_config_call_at = misc_init_for_snapshot.index("rc_router_mode_nvram_configure(")
mode_errno_reset_at = misc_init_for_snapshot.rfind("errno = 0;", 0, mode_config_call_at)
assert mode_errno_reset_at >= 0
mode_reset_to_call = "".join(
    misc_init_for_snapshot[mode_errno_reset_at + len("errno = 0;"):mode_config_call_at].split()
)
assert mode_reset_to_call == "status="

assert "nvram_setup_status = nvram_convert_misc_values();" in router_init
assert "if (nvram_setup_status != 0)" in router_init
failure_gate = router_init.split("if (nvram_setup_status != 0)", 1)[1].split("init_gpio_leds_buttons();", 1)[0]
assert "return INIT_ROUTER_RESULT_FATAL;" in failure_gate
assert router_init.index("nvram_setup_status = nvram_convert_misc_values();") < router_init.index("init_gpio_leds_buttons();")
restore_defaults_gate = router_init.split(
    "nvram_need_commit = nvram_restore_defaults(&nvram_restore_optional_status);", 1
)[1].split("if (legacy_migration_changed)", 1)[0]
restore_defaults_compact = "".join(restore_defaults_gate.split())
restore_errno_at = restore_defaults_compact.index(
    "intnvram_restore_errno=errno>0?errno:EIO;"
)
restore_log_at = restore_defaults_compact.index(
    "Routerinitializationstopped:NVRAMdefaultsarenottrustworthy"
)
restore_cleanup_at = restore_defaults_compact.index(
    "rc_service_lifecycle_restore_errno(nvram_restore_errno);"
)
restore_return_at = restore_defaults_compact.index(
    "returnINIT_ROUTER_RESULT_FATAL;", restore_cleanup_at
)
assert restore_errno_at < restore_log_at < restore_cleanup_at < restore_return_at
assert router_init.index("nvram_need_commit = nvram_restore_defaults(&nvram_restore_optional_status);") < router_init.index("if (legacy_migration_changed)")

eeprom_gate = router_init.split("eeprom_params_status = get_eeprom_params();", 1)[1].split(
    "nvram_setup_status =", 1
)[0]
eeprom_gate_compact = "".join(eeprom_gate.split())
assert (
    "if(eeprom_params_status!=0){inteeprom_params_errno=rc_service_start_status_errno(eeprom_params_status,errno);"
    'logmessage(LOGNAME,"Routerinitializationstopped:factoryEEPROM/NVRAMpublicationfailed(status=%d)",eeprom_params_status);'
    "rc_service_lifecycle_restore_errno(eeprom_params_errno);returnINIT_ROUTER_RESULT_FATAL;"
) in eeprom_gate_compact

for band, wrapper in (("2.4GHz", "2g"), ("5GHz", "5g")):
    config_call = f"gen_ralink_config_{wrapper}(0)"
    config_gate = router_init.split("wireless_config_status = " + config_call, 1)[1]
    config_gate = config_gate.split("return INIT_ROUTER_RESULT_FATAL;", 1)[0]
    config_gate_compact = "".join(config_gate.split())
    assert (
        "if(wireless_config_status<0){intwireless_config_errno=rc_service_start_status_errno(wireless_config_status,errno);"
        'logmessage(LOGNAME,"Routerinitializationstopped:failedtogenerate' + band + 'wirelessconfiguration");'
        "rc_service_lifecycle_restore_errno(wireless_config_errno);"
    ) in config_gate_compact

commit_gate = router_init.split(
    "nvram_commit_status = rc_nvram_commit_if_needed(", 1
)[1].split("rwfs_mount_status =", 1)[0]
commit_gate_compact = "".join(commit_gate.split())
assert (
    "if(nvram_commit_status<0){intnvram_commit_errno=rc_service_start_status_errno(nvram_commit_status,errno);"
    'logmessage(LOGNAME,"Routerinitializationstopped:NVRAMdefaultscommitfailed");'
    "rc_service_lifecycle_restore_errno(nvram_commit_errno);returnINIT_ROUTER_RESULT_FATAL;"
) in commit_gate_compact

legacy_nvram_policy = (
    root / "trunk/user/rc/src/rc_nvram_legacy_migration_policy.h"
).read_text()
legacy_nvram_test = (
    root / "trunk/user/rc/src/tests/rc_nvram_legacy_migration_policy.c"
).read_text()
legacy_nvram_reader = c_function_body(rc_source, "nvram_legacy_get_copy(")
assert legacy_nvram_reader.index("errno = 0;") < legacy_nvram_reader.index(
    "rc_nvram_policy_read(&rc_nvram_ops, NULL, name, &stored_value)")
assert legacy_nvram_reader.index("saved_errno = errno;") < legacy_nvram_reader.index(
    "rc_nvram_legacy_read_result_status(result, saved_errno)")
assert "return result;" in legacy_nvram_reader
assert "return -(saved_errno > 0 ? saved_errno : ENOMEM);" in legacy_nvram_reader
assert "return -(saved_errno > 0 ? saved_errno : EIO);" in legacy_nvram_policy

legacy_migration = c_function_body(rc_source, "nvram_convert_old_params(int *changed)")
legacy_migration_compact = "".join(legacy_migration.split())
assert (
    "intkey_errno=rc_service_start_status_errno(key_status,errno);"
    'logmessage(LOGNAME,"UnabletomigrateobsoleteNVRAMkey%s(status=%d)",obsolete_keys[i],key_status);'
    "rc_service_lifecycle_restore_errno(key_errno);"
    "if(cleanup_status==0){cleanup_status=key_status;cleanup_errno=key_errno;}"
) in legacy_migration_compact
assert (
    "intfailure_errno=rc_service_start_status_errno(status,errno);"
    'logmessage(LOGNAME,"Routerinitializationstopped:legacyNVRAMmigrationfailed(status=%d);affectedsourcekeysareretained",status);'
    "rc_service_lifecycle_restore_errno(failure_errno);}returnstatus;"
) in legacy_migration_compact
migration_gate = c_function_body(rc_source, "init_router(void)").split(
    "legacy_migration_status = nvram_convert_old_params(&legacy_migration_changed);", 1
)[1].split("nvram_need_commit =", 1)[0]
migration_gate_compact = "".join(migration_gate.split())
assert (
    "intlegacy_migration_errno=rc_service_start_status_errno(legacy_migration_status,errno);"
    'logmessage(LOGNAME,"Routerinitializationstopped:legacyNVRAMmigrationisincomplete(status=%d)",legacy_migration_status);'
    "rc_service_lifecycle_restore_errno(legacy_migration_errno);"
    "returnINIT_ROUTER_RESULT_FATAL;"
) in migration_gate_compact
assert "test_legacy_read_error_preserves_backend_errno" in legacy_nvram_test
assert "CHECK(test_legacy_read_error_preserves_backend_errno() == 0);" in legacy_nvram_test


wan_nvram_test = (root / "trunk/user/rc/src/tests/wan_nvram_status_policy.c").read_text()
wan_nvram_policy_header = (root / "trunk/user/rc/src/wan_nvram_status_policy.h").read_text()
assert "test_wan0_boot_values_stop_at_each_nvram_failure" in wan_nvram_test
assert "test_wan0_boot_values_stop_at_each_nvram_failure();" in wan_nvram_test
for case in (
    "test_wan0_default_copy_preserves_empty_existing_override",
    "test_wan0_default_copy_uses_checked_source_value",
    "test_wan0_default_copy_uses_factory_fallback_when_source_is_absent",
    "test_wan0_default_copy_stops_on_target_read_error",
    "test_wan0_default_copy_stops_on_source_read_error",
    "test_wan0_default_copy_propagates_write_error",
    "test_wan0_default_copy_rejects_invalid_arguments",
):
    assert case in wan_nvram_test
    assert case + "();" in wan_nvram_test
assert "rc_wan_nvram_copy_missing_default" in wan_nvram_policy_header
assert '"trunk/user/rc/src/tests/wan_nvram_status_policy.c"' in process_workflow
assert "Compile and run WAN0 NVRAM initialization failure regression" in process_workflow
print("WAN0 NVRAM defaults/runtime identity fail-closed boot gate: PASS")

shared_src = root / "trunk/user/shared/src"
netutils_source = (shared_src / "netutils.c").read_text()
netutils_header = (shared_src / "netutils.h").read_text()
ap_mode_policy = (shared_src / "ap_mode_read_policy.h").read_text()
ap_mode_test = (shared_src / "tests/ap_mode_read_policy.c").read_text()
rc_source = (root / "trunk/user/rc/src/rc.c").read_text()
net_source = (root / "trunk/user/rc/src/net.c").read_text()
wan_source = (root / "trunk/user/rc/src/net_wan.c").read_text()

ap_mode_reader = c_function_body(netutils_source, "get_ap_mode_status(int *is_ap_mode)")
assert 'nvram_get_checked("wan_route_x", &route_mode)' in ap_mode_reader
assert "rc_ap_mode_read_status(api_result, saved_errno, route_mode" in ap_mode_reader
assert "extern int       get_ap_mode_status(int *is_ap_mode);" in netutils_header
assert "rc_ap_mode_read_status" in ap_mode_policy
legacy_ap_mode = c_function_body(netutils_source, "get_ap_mode(void)")
assert "get_ap_mode_status(&is_ap_mode)" in legacy_ap_mode
assert "rc_ap_mode_read_legacy_fallback(status, is_ap_mode)" in legacy_ap_mode

usb_modules = c_function_body(rc_source, "load_usb_modules(void)")
assert "ap_mode_status = get_ap_mode_status(&is_ap_mode);" in usb_modules
assert "if (ap_mode_status != 0)" in usb_modules
assert "skipping modem-specific module selection" in usb_modules
assert "get_ap_mode()" not in usb_modules

# XHCI must use the checked integer reader and retain its legacy fallback
# without hiding NVRAM backend or parse failures from boot status.
# Normalize C whitespace before comparing calls: production formatting may
# wrap function arguments without changing the checked-read contract.
usb_modules_compact = " ".join(usb_modules.split())
usb3_read = 'nvram_status = rc_boot_nvram_read_int_status("usb3_disable", 0, &usb3_disable);'
assert usb3_read in usb_modules_compact
usb3_read_at = usb_modules_compact.index(usb3_read)
usb3_error_at = usb_modules_compact.index("if (nvram_status != 0)", usb3_read_at)
usb3_fallback_at = usb_modules_compact.index("usb3_disable = 0;", usb3_error_at)
usb3_error_block = usb_modules_compact[usb3_error_at:usb3_fallback_at]
assert "cannot read USB 3.0 disable setting during boot" in usb3_error_block
assert "rc_first_service_start_status" in usb3_error_block
usb3_param_at = usb_modules_compact.index("snprintf(xhci_param", usb3_fallback_at)
xhci_load_at = usb_modules_compact.index('load_boot_module("xhci_hcd", xhci_param)')
xhci_mtk_load_at = usb_modules_compact.index('load_boot_module("xhci_mtk", NULL)')
assert usb3_read_at < usb3_error_at < usb3_fallback_at < usb3_param_at < xhci_load_at < xhci_mtk_load_at
assert 'nvram_get_int("usb3_disable")' not in usb_modules_compact
print("USB XHCI checked NVRAM parameter and boot-status propagation: PASS")

router_init = c_function_body(rc_source, "init_router(void)")
assert 'nvram_get_checked("log_ipaddr", &log_remote_nvram_value)' in router_init
assert "firewall_nvram_string_value_status(" in router_init
assert "rc_logger_remote_start_deferred(" in router_init
assert 'nvram_invmatch("log_ipaddr", "")' not in router_init
assert router_init.index("rc_logger_remote_start_deferred(") < router_init.index("if (!log_remote)")
assert router_init.index("start_lan(is_ap_mode, 0)") < router_init.index("if (log_remote)")
assert "cannot determine remote syslog startup phase" in router_init
assert "rc_logger_remote_start_deferred" in logger_policy
assert "rc_logger_remote_start_deferred(EIO, NULL, &defer_until_lan) == EIO" in logger_test
mode_read = router_init.index("ap_mode_status = get_ap_mode_status(&is_ap_mode);")
mode_failure = router_init.index("if (ap_mode_status != 0)", mode_read)
mode_fallback = router_init.index("is_ap_mode = 1;", mode_failure)
mode_aggregate = router_init.index(
    "boot_services_status = rc_first_service_start_status(",
    mode_fallback
)
bridge_start = router_init.index("init_bridge(is_ap_mode, &switch_wan_status);")
switch_status_default = router_init.index("switch_wan_status = EIO;")
wan_gate = router_init.index("firewall_startup_policy_wan_failure_status(", bridge_start)
assert switch_status_default < bridge_start < wan_gate
assert "switch_wan_status" in router_init[bridge_start:wan_gate]
assert mode_read < mode_failure < mode_fallback < mode_aggregate < bridge_start
assert "blocking WAN startup" in router_init

firewall_wrapper = c_function_body(net_source, "restart_firewall(void)")
firewall_restart = c_function_body(
    lifecycle_services_ex,
    "restart_firewall_with_upnp_lifecycle_lock_status(int *firewall_rules_status_out)",
)
firewall_restart_compact = " ".join(firewall_restart.split())
firewall_policy = miniupnpd_firewall_policy
firewall_rules = c_function_body(net_source, "restart_firewall_rules(int *router_mode)")
firewall_mode = firewall_rules.index("get_ap_mode_status(&is_ap_mode)")
firewall_failure = firewall_rules.index("if (status != 0)", firewall_mode)
firewall_mutation = firewall_rules.index("start_firewall_ex();")
assert firewall_mode < firewall_failure < firewall_mutation
assert "return status;" in firewall_rules[firewall_failure:firewall_mutation]
assert "if (!router_mode)" in firewall_rules
assert "*router_mode = 0;" in firewall_rules
assert "*router_mode = 1;" in firewall_rules
assert "return restart_firewall_with_upnp_lifecycle_lock();" in firewall_wrapper
assert "miniupnpd_firewall_restart_preflight_status" in firewall_policy
assert "PROCESS_PRESENCE_UNKNOWN" in firewall_policy
assert "scan_error > 0 ? scan_error : EIO" in firewall_policy
assert "if (firewall_rules_status_out)" in firewall_restart_compact
assert "*firewall_rules_status_out = preflight_status;" in firewall_restart_compact
assert "*firewall_rules_status_out = firewall_status;" in firewall_restart_compact
assert "miniupnpd_lifecycle_lock_acquire()" in firewall_restart_compact
assert "miniupnpd_process_presence(&scan_error)" in firewall_restart_compact
assert "miniupnpd_firewall_restart_preflight_status(" in firewall_restart_compact
firewall_presence_gate = firewall_restart_compact.index(
    "if (presence == PROCESS_PRESENCE_RUNNING)"
)
# Firewall restart delegates the complete LAN readiness check to the
# live-identity helper; that helper validates the saved boot tuple before
# probing the bridge and rechecks it afterward.
firewall_lan_gate = firewall_restart_compact.index(
    'miniupnpd_lan_live_identity_status("firewall restart")'
)
firewall_live_identity = c_function_body(
    lifecycle_services_ex,
    "miniupnpd_lan_live_identity_status(const char *operation)",
)
firewall_live_identity_compact = "".join(firewall_live_identity.split())
assert firewall_live_identity_compact.count(
    "miniupnpd_lan_startup_readiness_status(operation)"
) == 2
assert "miniupnpd_lan_interface_check_live(lan_ifname,lan_addr)" in firewall_live_identity_compact
assert (
    "returnminiupnpd_lan_startup_readiness_status(operation);"
    in firewall_live_identity_compact
)
firewall_listener_revoke = firewall_restart_compact.index(
    "services_set_upnp_runtime_start_allowed(0);", firewall_lan_gate
)
firewall_restore = firewall_restart_compact.index(
    "restart_firewall_rules(&router_mode)"
)
assert (
    preflight < firewall_presence_gate < firewall_lan_gate
    < firewall_listener_revoke < firewall_restore
)
assert "preserving existing UPnP mappings" in firewall_restart_compact[
    firewall_lan_gate:firewall_listener_revoke
]
assert "restart_firewall_rules(&router_mode)" in firewall_restart_compact
assert "if (!router_mode)" in firewall_restart_compact
assert "update_upnp_locked(1)" in firewall_restart_compact
assert "update_upnp_locked(0)" in firewall_restart_compact
# VPN runtime authorization is a separate fail-closed step around the
# firewall transaction. Its revoke must succeed before a later regrant is
# attempted, and both statuses participate in the returned first error.
assert "vpn_revoke_status = services_set_vpn_server_runtime_start_allowed(0);" in firewall_restart_compact
assert "vpn_grant_status = services_set_vpn_server_runtime_start_allowed(" in firewall_restart_compact
assert "router_mode == 1 && firewall_status == 0 && vpn_revoke_status == 0" in firewall_restart_compact
assert "status = rc_service_start_status_with_errno( firewall_status, vpn_revoke_status, vpn_revoke_errno);" in firewall_restart_compact
assert "status = rc_first_service_start_status( vpn_revoke_status," in firewall_restart_compact
assert "if (vpn_revoke_status != 0) errno = vpn_revoke_errno;" in firewall_restart_compact
assert "else if (firewall_status != 0) errno = firewall_errno;" in firewall_restart_compact
assert "else if (vpn_grant_status != 0) errno = vpn_grant_errno;" in firewall_restart_compact
assert "errno = saved_errno;" in firewall_restart_compact
assert 'return miniupnpd_lifecycle_lock_finish( lock_fd, status, "firewall restart");' in firewall_restart_compact
lock = firewall_restart_compact.index("miniupnpd_lifecycle_lock_acquire()")
scan = firewall_restart_compact.index("miniupnpd_process_presence(&scan_error)")
preflight = firewall_restart_compact.index("miniupnpd_firewall_restart_preflight_status(")
restore = firewall_restart_compact.index("restart_firewall_rules(&router_mode)")
refresh = firewall_restart_compact.index("update_upnp_locked(1)")
aggregate = firewall_restart_compact.index("status = rc_first_service_start_status(", refresh)
unlock = firewall_restart_compact.rindex("miniupnpd_lifecycle_lock_finish(")
assert lock < scan < preflight < restore < refresh < aggregate < unlock

for signature in (
    "full_restart_wan_with_start_status(int *remote_service_status_out)",
    "try_wan_reconnect(int try_use_modem, long pause_in_seconds)",
    "manual_wan_disconnect(void)",
    "get_wan_ip4(int only_broadband_wan)",
):
    function = c_function_body(wan_source, signature)
    function_compact = "".join(function.split())
    assert "get_ap_mode()" not in function, signature
    if signature == "get_wan_ip4(int only_broadband_wan)":
        # Route mode and WAN identity now share one transaction generation.
        assert "get_ap_mode_status(&is_ap_mode)" not in function, signature
        assert "wan_nvram_transaction_begin_callback(&transaction)" in function_compact
        assert 'wan_nvram_transaction_get_callback(&transaction,"wan_route_x",&route_mode_value)' in function_compact
        assert "rc_ap_mode_read_status(api_result,saved_errno,route_mode_value,&is_ap_mode)" in function_compact
        assert "wan_nvram_transaction_end_callback(&transaction)" in function_compact
        assert "if (status != 0)" in function, signature
        status_errno = function_compact.index("errno=status;")
        status_return = function_compact.rindex("returnINADDR_ANY;")
        assert status_errno < status_return
        assert function_compact.index("wan_nvram_transaction_end_callback(&transaction)") < function_compact.index("returnget_interface_addr4(ifname);")
        assert "return INADDR_ANY;" in function, signature
    elif signature == "manual_wan_disconnect(void)":
        # Manual disconnect chooses its stop path from AP mode, modem identity
        # and (for wired WAN) protocol captured in one NVRAM transaction.
        assert "wan_manual_disconnect_snapshot_read_with(" in function
        assert "wan_nvram_transaction_begin_callback" in function
        assert "wan_nvram_transaction_get_callback" in function
        assert "wan_nvram_transaction_end_callback" in function
        assert "snapshot.is_ap_mode" in function
        assert "snapshot.modem_devnum" in function
        assert "snapshot.modem_type" in function
        assert "snapshot.wan_proto" in function
        assert "get_ap_mode_status(" not in function
        assert "get_usb_modem_wan_status(" not in function
        assert "get_wan_unit_proto_checked_status(" not in function
        assert "get_wan_modem_is_ndis_status(" not in function
        assert (
            "rc_wan_nvram_modem_is_ndis_status(0,snapshot.modem_type,&is_ndis_modem)"
            in function_compact
        )
        snapshot_call = function_compact.index(
            "wan_manual_disconnect_snapshot_read_with("
        )
        snapshot_failure = function_compact.index("if(status!=0)", snapshot_call)
        snapshot_errno = function_compact.index("errno=status;", snapshot_failure)
        snapshot_return = function_compact.index("returnstatus;", snapshot_errno)
        ap_mode_gate = function_compact.index("if(snapshot.is_ap_mode)return0;")
        modem_gate = function_compact.index("if(snapshot.modem_devnum!=0)")
        modem_transport = function_compact.index(
            "rc_wan_nvram_modem_is_ndis_status(0,snapshot.modem_type,&is_ndis_modem)"
        )
        assert (
            snapshot_call < snapshot_failure < snapshot_errno < snapshot_return
            < ap_mode_gate < modem_gate < modem_transport
        )
        assert (
            "if(is_ndis_modem)status=stop_wan();elsestatus=stop_wan_ppp();"
            in function_compact
        )
        assert "wan_proto=snapshot.wan_proto;" in function_compact
    else:
        assert "get_ap_mode_status(&is_ap_mode)" in function, signature
    if signature == "full_restart_wan_with_start_status(int *remote_service_status_out)":
        function_compact = "".join(function.split())
        assert "if(remote_service_status_out)*remote_service_status_out=EIO;" in function_compact
        assert "*remote_service_status_out=wan_remote_service_status;" in function_compact
        full_restart_wan_call = (
            "wan_start_status=start_wan_with_remote_service_status("
            "&wan_remote_service_status);"
        )
        full_restart_errno_capture = "wan_start_errno=errno;"
        full_restart_l2tp_merge = (
            "returnmerge_l2tp_server_start_status("
            "status,wan_remote_service_status,wan_start_errno);"
        )
        assert "intwan_start_errno;" in function_compact
        assert full_restart_wan_call in function_compact
        assert full_restart_errno_capture in function_compact
        assert full_restart_l2tp_merge in function_compact
        assert (
            function_compact.index(full_restart_wan_call)
            < function_compact.index(full_restart_errno_capture)
            < function_compact.index(full_restart_l2tp_merge)
        )
    elif signature == "try_wan_reconnect(int try_use_modem, long pause_in_seconds)":
        # This function still consumes the standalone checked mode reader.
        assert "if (ap_mode_status != 0)" in function, signature
        assert "return ap_mode_status;" in function, signature

for case in (
    "test_missing_and_routed_settings_keep_router_mode",
    "test_bridged_setting_selects_access_point_mode_exactly",
    "test_backend_failures_preserve_output_and_errno",
    "test_inconsistent_results_are_rejected_without_changing_output",
):
    assert case in ap_mode_test and case + "();" in ap_mode_test
assert "AP/router mode checked NVRAM read regression: PASS" in ap_mode_test
assert "test_legacy_boolean_fallback_blocks_router_mode_on_read_error();" in ap_mode_test
assert '"trunk/user/shared/src/ap_mode_read_policy.h"' in process_workflow
assert '"trunk/user/shared/src/tests/ap_mode_read_policy.c"' in process_workflow
assert "Compile and run AP/router mode checked-read regression" in process_workflow
xy_workflow = (root / ".github/workflows/xy-c1-firmware-validation.yml").read_text()
assert '"trunk/user/shared/src/tests/ap_mode_read_policy.c"' in xy_workflow
assert '"trunk/user/rc/src/rc.c"' in xy_workflow
assert '"trunk/user/rc/src/common_ex.c"' in xy_workflow
assert '"trunk/user/rc/src/rc.h"' in xy_workflow
assert '"trunk/user/rc/src/char_to_ascii_policy.h"' in xy_workflow
print("Checked AP/router mode NVRAM read and fail-closed boot/WAN/firewall gates: PASS")

shutdown = c_function_body(rc_source, "shutdown_router(int level)")
assert "get_ap_mode_status(&is_ap_mode)" in shutdown
assert "cannot determine AP/router mode during shutdown" in shutdown
assert "ap_mode_status == 0" in shutdown
assert "int is_ap_mode = 1;" in shutdown
notification_dispatch = c_function_body(rc_source, "handle_notifications(void)")
assert "get_ap_mode()" not in notification_dispatch
assert notification_dispatch.count("get_ap_mode_status(&is_ap_mode)") >= 5
ddns_mode_reader = c_function_body(
    lifecycle_services_ex,
    "inadyn_restart_read_ap_mode(void *context, int *ap_mode)"
)
assert "get_ap_mode_status(ap_mode)" in ddns_mode_reader
assert "DDNS restart skipped because AP/router mode cannot be verified" in ddns_mode_reader
ddns_restart_service = c_function_body(lifecycle_services_ex, "restart_ddns(void)")
assert 'inadyn_lifecycle_lock_acquire_status("restart", &lock_fd)' in ddns_restart_service
assert "rc_ddns_restart_checked(" in ddns_restart_service

# Inadyn update/manual-refresh failures return -1 and expose the concrete
# process, identity, config snapshot, or signal error through errno. Keep that
# error stable across diagnostics and snapshot cleanup.
ddns_update_locked = c_function_body(
    lifecycle_services_ex, "notify_ddns_update_locked(void)"
)
ddns_update_compact = "".join(ddns_update_locked.split())
for diagnostic in (
    "DDNSupdateaborted:inadynprocessinventoryunknown(errno%d)",
    "DDNSupdateaborted:inadynidentitypreflightfailed(errno%d)",
    "DDNSupdateaborted:cannotsnapshotlast-known-goodInadynconfig(errno=%d)",
    "Inadynreloadsignalfailed(errno=%d);last-known-goodconfigsnapshotretained:%s",
    "Inadynreloadsignalfailed(errno=%d);nopreviousconfigfilewasavailableforrollback",
):
    log_at = ddns_update_compact.index(diagnostic)
    restore_at = ddns_update_compact.index(
        "rc_service_lifecycle_restore_errno(saved_errno);", log_at
    )
    return_at = ddns_update_compact.index("return-1;", restore_at)
    assert log_at < restore_at < return_at

ddns_manual_locked = c_function_body(
    lifecycle_services_ex, "notify_ddns_manual_update_locked(void)"
)
ddns_manual_compact = "".join(ddns_manual_locked.split())
for diagnostic in (
    "manualDDNSrefreshaborted:inadyninventoryunknown(errno%d)",
    "manualDDNSrefreshaborted:inadynidentitypreflightfailed(errno%d)",
    "manualDDNSrefreshsignalfailed(errno%d)",
):
    log_at = ddns_manual_compact.index(diagnostic)
    restore_at = ddns_manual_compact.index(
        "rc_service_lifecycle_restore_errno(saved_errno);", log_at
    )
    return_at = ddns_manual_compact.index("return-1;", restore_at)
    assert log_at < restore_at < return_at

ddns_lock_finish = c_function_body(
    lifecycle_services_ex,
    "inadyn_lifecycle_lock_finish(int lock_fd, int operation_status,"
)
ddns_lock_finish_compact = "".join(ddns_lock_finish.split())
assert "intsaved_errno=operation_status==0?0:(operation_status>0?operation_status:(errno>0?errno:EIO));" in ddns_lock_finish_compact
ddns_release_at = ddns_lock_finish_compact.index(
    "if(inadyn_lifecycle_lock_release(lock_fd)!=0)"
)
assert ddns_lock_finish_compact.index("intsaved_errno=") < ddns_release_at
assert "if(operation_status==0){operation_status=release_error;saved_errno=release_error;}" in ddns_lock_finish_compact
assert ddns_lock_finish_compact.index("errno=saved_errno;") > ddns_release_at
assert "errno=saved_errno;" in ddns_lock_finish_compact
assert "saved_errno=release_error;" in ddns_lock_finish_compact


for marker in (
    "IPTV restart skipped because AP/router mode cannot be verified",
    "Internet detection skipped because AP/router mode cannot be verified",
    "DHCP service restart skipped because AP/router mode cannot be verified",
    "bridge configuration skipped because AP/router mode cannot be verified",
):
    assert marker in notification_dispatch, marker

ipv6_notification = notification_dispatch.split("RCN_RESTART_IPV6", 1)[1].split("RCN_RESTART_RADV", 1)[0]
ipv6_notification_compact = "".join(ipv6_notification.split())
for marker in (
    "AP/router mode is unavailable; applying an AP-safe IPv6 restart with forwarding disabled",
    "rc_notify_merge_action_result(action_result,ap_mode_status)",
    "ipv6_restart_status=full_restart_ipv6_with_forwarding(nvram_ipv6_type,0);",
    "rc_notify_merge_action_result(action_result,ipv6_restart_status)",
):
    assert marker in ipv6_notification if marker.startswith("AP/router mode") else marker in ipv6_notification_compact, marker
mode_read = ipv6_notification_compact.index("ap_mode_status=get_ap_mode_status(&is_ap_mode);")
mode_failure = ipv6_notification_compact.index("if(ap_mode_status!=0)", mode_read)
mode_fallback = ipv6_notification_compact.index("ipv6_restart_status=full_restart_ipv6_with_forwarding(nvram_ipv6_type,0);", mode_failure)
mode_fallback_merge = ipv6_notification_compact.index("rc_notify_merge_action_result(action_result,ipv6_restart_status)", mode_fallback)
mode_router_path = ipv6_notification_compact.index("}else{", mode_fallback_merge)
assert mode_read < mode_failure < mode_fallback < mode_fallback_merge < mode_router_path

di_notification = notification_dispatch.split(
    "strcmp(entry->d_name, RCN_RESTART_DI)", 1
)[1].split("strcmp(entry->d_name, RCN_RESTART_DHCPD)", 1)[0]
di_notification_compact = "".join(di_notification.split())
assert "has_wan_ip4(0)" not in di_notification
assert "rc_wan_ip4_lookup_status(" in di_notification
assert "errno=0;wan_address=get_wan_ip4(0);" in di_notification_compact
assert (
    "wan_ip_status=rc_wan_ip4_lookup_status("
    "(wan_address==INADDR_ANY&&errno>0)?errno:0,"
    "wan_address!=INADDR_ANY,&wan_ip_available);"
) in di_notification_compact
wan_ip_error = di_notification_compact.index("if(wan_ip_status!=0)")
wan_ip_error_merge = di_notification_compact.index(
    "rc_notify_merge_action_result(action_result,wan_ip_status)"
)
wan_ip_detect = di_notification_compact.index(
    "notify_run_detect_internet(2)", wan_ip_error
)
assert wan_ip_error < wan_ip_error_merge < wan_ip_detect
assert "Internet detection skipped because WAN address cannot be verified" in di_notification
assert "rc_wan_ip4_lookup_status(" in wan_nvram_policy_header
assert "test_wan_ip4_lookup_status_preserves_backend_errors" in wan_nvram_test
assert (
    "test_wan_ip4_lookup_status_preserves_backend_errors();"
) in wan_nvram_test

nat_reload = c_function_body(net_source, "reload_nat_modules(void)")
assert "get_ap_mode_status(&is_ap_mode)" in nat_reload
assert "aborting NAT helper reload because AP/router mode cannot be verified" in nat_reload
assert "get_ap_mode()" not in nat_reload

internet_state = c_function_body(wan_source, "queue_internet_lost_action_from_policy(int *skip_hook)")
assert "get_ap_mode_status(&is_ap_mode)" in internet_state
assert "router Internet-loss actions suppressed because AP/router mode cannot be verified" in internet_state
assert "get_ap_mode()" not in internet_state

services_source = (root / "trunk/user/rc/src/services_ex.c").read_text()
dnsmasq_restart = c_function_body(services_source, "restart_dhcpd_locked(void)")
assert "get_ap_mode_status(&is_ap_mode)" in dnsmasq_restart
assert "prepare_dns_dhcpd(is_ap_mode, &service_enabled)" in dnsmasq_restart
assert "DNSMasq restart aborted because AP/router mode cannot be verified" in dnsmasq_restart

dnsmasq_start = c_function_body(
    services_source, "start_dns_dhcpd_locked(int is_ap_mode)"
)
dnsmasq_restart = c_function_body(services_source, "restart_dhcpd_locked(void)")
for dnsmasq_body, result_name, rollback_call in (
    (dnsmasq_start, "status", 'dnsmasq_rollback_failed_start(\n\t\t\tstatus, start_errno, 0, "start"'),
    (dnsmasq_restart, "start_status", 'dnsmasq_rollback_failed_start(\n\t\t\tstart_status, start_errno, was_running, "restart"'),
):
    launch_at = dnsmasq_body.index('launch_status = eval("/usr/sbin/dnsmasq");')
    launch_errno_at = dnsmasq_body.index("launch_errno = errno;", launch_at)
    confirm_at = dnsmasq_body.index("dnsmasq_confirm_started(launch_status)", launch_errno_at)
    failure_at = dnsmasq_body.index("if (" + result_name + " != 0)", confirm_at)
    classify_at = dnsmasq_body.index(
        "rc_service_eval_failure_errno(launch_status, launch_errno)", failure_at
    )
    readiness_errno_at = dnsmasq_body.index(
        "rc_service_start_failure_errno(" + result_name + ", errno)", classify_at
    )
    rollback_at = dnsmasq_body.index(rollback_call, readiness_errno_at)
    assert launch_at < launch_errno_at < confirm_at < failure_at < classify_at < readiness_errno_at < rollback_at
    assert "start_errno = launch_status != 0 ?" in dnsmasq_body[failure_at:rollback_at]

dnsmasq_rollback_source = services_source[
    services_source.rindex("static int\ndnsmasq_rollback_failed_start("):
]
dnsmasq_rollback_body = c_function_body(
    dnsmasq_rollback_source, "dnsmasq_rollback_failed_start("
)
assert "int start_status, int start_errno, int was_running" in dnsmasq_rollback_source
assert "start_status > 0 ? start_status" not in dnsmasq_rollback_body
assert "start_status, start_errno, dnsmasq_rollback_stop" in dnsmasq_rollback_body

samba_header = c_function_body(services_source, "write_smb_conf_header(FILE *fp)")
samba_header_compact = "".join(samba_header.split())
assert "write_smb_conf_header_with_wins_enabled(fp,-1)" in samba_header_compact
samba_header_writer = c_function_body(
    services_source,
    "write_smb_conf_header_with_wins_enabled(FILE *fp, int wins_enabled)",
)
assert "samba_wins_config_snapshot_read(" in samba_header_writer
assert "snapshot.local_master" in samba_header_writer
assert "snapshot.workgroup" in samba_header_writer
assert "snapshot.hostname" in samba_header_writer
assert "snapshot.dhcp_wins" in samba_header_writer
assert "sanity_hostname(snapshot.hostname)" in samba_header_writer
assert "get_ap_mode_status(&is_ap_mode)" not in samba_header_writer
assert "is_dhcpd_enabled_status(is_ap_mode, &dhcp_enabled)" not in samba_header_writer
for transaction_adapter in (
    "samba_ex_nvram_transaction_begin",
    "samba_ex_nvram_transaction_get",
    "samba_ex_nvram_transaction_end",
):
    assert transaction_adapter in samba_header_writer
assert "samba_ex_nvram_get(void *context" not in services_source
assert "samba_ex_copy_nvram_value(" not in services_source
assert 'nvram_safe_get("st_samba_workgroup")' not in samba_header_writer
assert 'nvram_safe_get("dhcp_wins_x")' not in samba_header_writer


# Samba's generated config is explicitly bound to br0. Gate every nmbd
# lifecycle path on confirmed LAN readiness, before any publication, signal,
# or stop can change the daemon while bridge setup is incomplete.
samba_lan_readiness = c_function_body(
    services_source, "samba_require_lan_interface_ready(const char *operation)"
)
assert "lan_interface_readiness_status()" in samba_lan_readiness
assert "rc_lan_interface_bound_services_start_allowed(readiness_status)" in samba_lan_readiness
assert "readiness_status > 0 ? readiness_status : EIO" in samba_lan_readiness

samba_wins_start = c_function_body(services_source, "start_wins(void)")
wins_readiness_gate = samba_wins_start.index(
    'samba_require_lan_interface_ready("WINS startup")'
)
assert samba_wins_start.index("if (!wins_enabled)") < wins_readiness_gate
assert wins_readiness_gate < samba_wins_start.index("file_lock(PASSWD_ACCOUNT_TRANSACTION_LOCK_TAG)")

samba_nmbd_reload = c_function_body(services_source, "reload_nmbd(void)")
reload_readiness_gate = samba_nmbd_reload.index(
    'samba_require_lan_interface_ready("nmbd reload")'
)
assert reload_readiness_gate < samba_nmbd_reload.index('process_inventory_scan("nmbd"')

samba_nmbd_restart = c_function_body(services_source, "restart_nmbd(void)")
restart_readiness_gate = samba_nmbd_restart.index(
    'samba_require_lan_interface_ready("nmbd restart")'
)
assert restart_readiness_gate < samba_nmbd_restart.index(
    "storage_operation_lock_acquire(file_lock)"
)
assert restart_readiness_gate < samba_nmbd_restart.index("stop_nmbd()")

# run_samba() is the storage-triggered publication path and can be reached
# independently of router boot. It must refuse to snapshot credentials or
# publish Samba state before br0 has been confirmed ready.
samba_storage_start = c_function_body(storage_services, "run_samba(void)")
storage_readiness_gate = samba_storage_start.index(
    'samba_require_lan_interface_ready("Samba service startup")'
)
assert storage_readiness_gate < samba_storage_start.index(
    "file_lock(PASSWD_ACCOUNT_TRANSACTION_LOCK_TAG)"
)
assert storage_readiness_gate < samba_storage_start.index(
    "nvram_transaction_begin(&account_snapshot)"
)
assert "int samba_require_lan_interface_ready(const char *operation);" in rc_header

samba_nvram_regression = (
    root / "trunk/user/rc/src/tests/wan_nvram_status_policy.c"
).read_text()
for test_case in (
    "test_samba_workgroup_and_wins_values_survive_shared_cache_overwrite",
    "test_samba_wins_read_error_preserves_workgroup_copy",
):
    assert test_case + "();" in samba_nvram_regression

miniupnpd_snapshot = c_function_body(
    services_source,
    "miniupnpd_lan_identity_snapshot(",
)
miniupnpd_snapshot_compact = "".join(miniupnpd_snapshot.split())
assert "miniupnpd_lan_identity_snapshot_with(" in miniupnpd_snapshot_compact
assert "nvram_transaction_begin" in services_source
assert "nvram_transaction_get" in services_source
assert "nvram_transaction_end" in services_source
assert "miniupnpd_copy_nvram_value(" not in services_source

miniupnpd_start = c_function_body(services_source, "start_upnp_locked(void)")
miniupnpd_start_compact = "".join(miniupnpd_start.split())
assert "miniupnpd_lan_identity_snapshot(" in miniupnpd_start_compact
assert "miniupnpd_lan_hwaddr_status(lan_hwaddr,lan_mac)" in miniupnpd_start_compact
assert "ether_atoe(lan_hwaddr,lan_mac);" not in miniupnpd_start_compact
assert 'nvram_safe_get("lan_ipaddr")' not in miniupnpd_start
assert 'nvram_safe_get("lan_netmask")' not in miniupnpd_start
assert 'ether_atoe(nvram_safe_get("lan_hwaddr")' not in miniupnpd_start
assert miniupnpd_start_compact.index(
    "miniupnpd_lan_identity_snapshot("
) < miniupnpd_start_compact.index("miniupnpd_config_publish(")

miniupnpd_restart = c_function_body(
    services_source, "miniupnpd_restart_preflight_locked(void)"
)
miniupnpd_restart_compact = "".join(miniupnpd_restart.split())
restart_live_gate = miniupnpd_restart_compact.index(
    'miniupnpd_lan_live_identity_status("restart")'
)
live_identity = c_function_body(
    services_source, "miniupnpd_lan_live_identity_status(const char *operation)"
)
live_identity_compact = "".join(live_identity.split())
assert "miniupnpd_lan_identity_snapshot(" in live_identity_compact
assert "miniupnpd_lan_hwaddr_status(lan_hwaddr,lan_mac)" in live_identity_compact
assert "miniupnpd_lan_interface_check_live(lan_ifname,lan_addr)" in live_identity_compact
assert live_identity_compact.index(
    "miniupnpd_lan_identity_snapshot("
) < live_identity_compact.index("miniupnpd_lan_hwaddr_status(") < live_identity_compact.index(
    "miniupnpd_lan_interface_check_live("
)
assert "miniupnpd_lan_startup_readiness_status(operation)" in live_identity_compact
miniupnpd_policy_test = (
    root / "trunk/user/rc/src/tests/miniupnpd_daemon_policy_test.c"
).read_text()
for test_case in (
    "test_miniupnpd_lan_hwaddr_status",
    "test_miniupnpd_lan_identity_snapshot_transaction",
):
    assert test_case + "();" in miniupnpd_policy_test

ddns_start = c_function_body(services_source, "start_ddns_locked(int clear_cache)")
assert "get_ap_mode_status(&is_ap_mode)" in ddns_start
assert "return ap_mode_status;" in ddns_start
ddns_update = c_function_body(services_source, "notify_ddns_update_locked(void)")
assert "get_ap_mode_status(&is_ap_mode)" in ddns_update
assert "is_ap_mode" in ddns_update
wan_param_setter = c_function_body(
    wan_source, "set_wan_unit_param_status(int unit, const char *param_name)"
)
assert "if (unit < 0 || !param_name || !param_name[0])" in wan_param_setter
assert wan_param_setter.index("if (unit < 0") < wan_param_setter.index("nvram_transaction_begin")

# Router hostname publication must not hide failures from the running kernel.
wan_router_hosts = c_function_body(wan_source, "update_hosts_router(const char *lan_ipaddr)")
wan_hostname_setter = c_function_body(
    wan_source, "wan_sethostname_status(const char *name, size_t length)"
)
wan_domain_setter = c_function_body(
    wan_source, "wan_setdomainname_status(const char *name, size_t length)"
)
assert '#include "lan_kernel_name_policy.h"' in wan_source
for setter, syscall in (
    (wan_hostname_setter, "sethostname(name, length)"),
    (wan_domain_setter, "setdomainname(name, length)"),
):
    assert syscall in setter
    assert "return errno ? errno : EIO;" in setter
assert "lan_kernel_names_apply(lan_hname, lan_dname, &wan_kernel_name_ops)" in " ".join(wan_router_hosts.split())
assert "sethostname(" not in wan_router_hosts
assert "setdomainname(" not in wan_router_hosts
assert wan_router_hosts.index("dnsmasq_file_publish_pair(") < wan_router_hosts.index("lan_kernel_names_apply(")
assert wan_router_hosts.index("lan_kernel_names_apply(") < wan_router_hosts.index("dnsmasq_lifecycle_lock_release(")
assert "return saved_errno;" in wan_router_hosts
assert "first_error=%d" in wan_router_hosts
lan_kernel_policy = (root / "trunk/user/rc/src/lan_kernel_name_policy.h").read_text()
lan_kernel_test = (root / "trunk/user/rc/src/tests/lan_kernel_name_policy.c").read_text()
assert "ops->set_hostname(hostname, strlen(hostname))" in lan_kernel_policy
assert "ops->set_domainname(domainname, strlen(domainname))" in lan_kernel_policy
for case in (
    "test_hostname_failure_does_not_skip_domain_update",
    "test_domain_failure_is_reported_after_hostname_update",
    "test_invalid_inputs_fail_before_system_calls",
):
    assert case + "();" in lan_kernel_test
assert 'lan_kernel_names_apply("router", "home.arpa", &mock_ops) == EPERM' in lan_kernel_test

print("Remaining AP/router mode consumers use checked NVRAM reads: PASS")

# Standalone OpenSSH stop must use the shared bounded lifecycle transaction.
openssh_script = (root / "trunk/user/openssh/sshd.sh").read_text()
openssh_makefile = (root / "trunk/user/openssh/Makefile").read_text()
openssh_lifecycle_test = (root / "trunk/user/openssh/tests/sshd_pidfile_lifecycle.sh").read_text()
openssh_stop = openssh_script.split("func_stop()\n{", 1)[1].split("\n}\n", 1)[0]
openssh_workflow = (root / ".github/workflows/process-lifecycle-regression.yml").read_text()
assert 'PROCESS_LIFECYCLE_LIB="${PROCESS_LIFECYCLE_LIB:-/usr/lib/process_lifecycle.sh}"' in openssh_script
assert '. "$PROCESS_LIFECYCLE_LIB"' in openssh_stop
assert "pl_stop_named sshd 3 2" in openssh_stop
assert "killall" not in openssh_stop
assert "shared process lifecycle helper is missing or unsafe" in openssh_stop
assert '$(THISDIR)/../shared/scripts/process_lifecycle.sh /usr/lib/process_lifecycle.sh' in openssh_makefile
assert "func_stop()" in openssh_lifecycle_test
assert 'MOCK_STOP_STATUS=37' in openssh_lifecycle_test
assert "missing helper did not fail closed" in openssh_lifecycle_test
assert "trunk/user/openssh/Makefile" in openssh_workflow
assert "trunk/user/openssh/tests/sshd_pidfile_lifecycle.sh" in openssh_workflow

# The AP relay monitor must retain its lock until both independent workers exit.
ap_script = (root / "trunk/user/scripts/files/usr/bin/ap_script.sh").read_text()
ap_test = (root / "trunk/user/scripts/tests/ap_script_lock_cleanup.sh").read_text()
ap_publish_signature = "ap_publish_tmp_config()" + chr(10) + "("
ap_publish_start = ap_script.index(ap_publish_signature)
ap_publish_end = ap_script.index(chr(10) + ")" + chr(10), ap_publish_start) + 2
ap_publish_function = ap_script[ap_publish_start:ap_publish_end]
ap_publish_compact = "".join(ap_publish_function.split())
assert ap_script.count(ap_publish_signature) == 2
assert 'case "$_ap_publish_destination" in' in ap_publish_function
assert "/tmp/ap2g5g.txt|/tmp/ap2g5g" in ap_publish_function
ap_stage_signature = "ap_create_private_config_stage_file()" + chr(10) + "{"
ap_stage_start = ap_script.index(ap_stage_signature)
ap_stage_end = ap_script.index(chr(10) + "}" + chr(10), ap_stage_start) + 2
ap_stage_function = ap_script[ap_stage_start:ap_stage_end]
ap_stage_compact = "".join(ap_stage_function.split())
assert ap_script.count(ap_stage_signature) == 2
assert 'while [ "$_ap_stage_attempt" -lt 16 ]; do' in ap_stage_function
assert ('_ap_stage_candidate="/tmp/.ap-script-config.stage.' + chr(36) * 2 +
        "." + chr(36) + '_ap_stage_attempt"' in ap_stage_function)
assert '(umask 077; mkdir "$_ap_stage_candidate")' in ap_stage_function
assert '(umask 077; set -C; : > "$_ap_stage_file")' in ap_stage_function
assert '! chmod 600 "$_ap_stage_file"' in ap_stage_function
assert "mktemp" not in ap_stage_function
assert "unexpected mktemp use in AP relay regression" in ap_test
assert 'chmod600"$_ap_publish_tmp"' in ap_publish_compact
assert '[ -L "$_ap_publish_destination" ]' in ap_publish_function
assert '[ -L "$_ap_publish_destination" ]' in ap_publish_function
assert '[ ! -f "$_ap_publish_destination" ]' in ap_publish_function
assert 'mv -f "$_ap_publish_tmp" "$_ap_publish_destination"' in ap_publish_function
assert ap_script.count('mv -f "$_ap_publish_tmp" "$_ap_publish_destination"') == 2
assert ap_publish_function.index("chmod 600") < ap_publish_function.index('[ -L "$_ap_publish_destination" ]')
assert ap_publish_function.index('[ -L "$_ap_publish_destination" ]') < ap_publish_function.index('mv -f "$_ap_publish_tmp" "$_ap_publish_destination"')
assert ap_script.count("ap_publish_tmp_config /tmp/ap2g5g.txt <<-") == 1
assert ap_script.count("ap_publish_tmp_config /tmp/ap2g5g awk '!/^#/ && !/^$/'") == 2
assert "cat >/tmp/ap2g5g.txt" not in ap_script
assert "> /tmp/ap2g5g" not in ap_script
assert "AP relay private config publication, atomic refresh and symlink rejection" in ap_test
assert "AP_TEST_FAIL_PUBLISH_MOVE=1" in ap_test
assert "refreshed profile" in ap_test
assert "must not replace" in ap_test
assert "publisher followed a planted AP config symlink" in ap_test
assert "publisher accepted a failed content producer" in ap_test
ap_monitor_signature = "ap_refresh_scan_process_counts() {"
ap_monitor_start = ap_script.index(ap_monitor_signature)
ap_monitor_end = ap_script.index("\n}\n", ap_monitor_start) + 2
ap_monitor_gate = ap_script[ap_monitor_start:ap_monitor_end]
assert "if ap_process_snapshot=$(ps); then" in ap_monitor_gate
assert ap_monitor_gate.count("printf '%s' \"$ap_process_snapshot\"") == 2
assert "printf '%s\\n' \"$ap_process_snapshot\"" not in ap_monitor_gate
assert '[ -e /tmp/apc.lock ] || [ -L /tmp/apc.lock ]' in ap_monitor_gate
assert "ap_script_num=unknown" in ap_monitor_gate
assert "sh_ezscript_num=unknown" in ap_monitor_gate
assert ap_monitor_gate.count("$(ps)") == 1
assert ap_monitor_gate.index("ap_lock_existed=0") < ap_monitor_gate.index("$(ps)")
assert ap_monitor_gate.index("$(ps)") < ap_monitor_gate.index("rm -f /tmp/apc.lock")
for test_case in ("run_case helper_only keep", "run_case script_only keep",
                  "run_case both keep", "run_case none remove",
                  "run_case ps_failure keep", "run_case late_lock keep absent"):
    assert test_case in ap_test
assert '  eval "$AP_MONITOR_LOCK_SNIPPET"\n  ap_refresh_scan_process_counts' in ap_test
assert 's|/tmp/apc.lock|"$APC_LOCK_FILE"|g' in ap_test
assert "AP relay lock cleanup uses one checked snapshot and preserves live locks: PASS" in ap_test
process_workflow = Path(".github/workflows/process-lifecycle-regression.yml").read_text()
xy_workflow = Path(".github/workflows/xy-c1-firmware-validation.yml").read_text()
for changed_path in ("trunk/user/scripts/files/usr/bin/ap_script.sh",
                     "trunk/user/scripts/tests/ap_script_lock_cleanup.sh"):
    assert changed_path in process_workflow and changed_path in xy_workflow

# A module unload must fail closed when the sysfs refcount read is incomplete.
module_refcount_reader = c_function_body(
    common_ex, "get_module_refcount(const char *module_name)"
)
module_unloader = c_function_body(
    common_ex, "module_smart_unload(const char *module_name, int recurse_unload)"
)
assert "ferror(fp)" in module_refcount_reader
assert "fgetc(fp)" in module_refcount_reader
assert "trailing_char != EOF" in module_refcount_reader
assert "fclose(fp) != 0" in module_refcount_reader
assert "module_refcount_parse(mod_refval, &refcount)" in module_refcount_reader
assert module_refcount_reader.index("fgets(") < module_refcount_reader.index("ferror(fp)")
assert module_refcount_reader.index("ferror(fp)") < module_refcount_reader.index("fgetc(fp)")
assert module_refcount_reader.index("fgetc(fp)") < module_refcount_reader.index("fclose(fp)")
assert module_unloader.index("get_module_refcount(module_name)") < module_unloader.index("if (refcount < 0)")
assert module_unloader.index("if (refcount < 0)") < module_unloader.index("_eval(")
for token in (
    "module_refcount_parse",
    "INT_MAX",
    "digits >= 10",
):
    assert token in module_refcount_policy
for test_case in ("test_valid_refcounts", "test_invalid_or_partial_records"):
    assert "CHECK(" + test_case + "() == 0);" in module_refcount_test

# Page-cache reclaim must not mask NVRAM reads or kernel sysctl write failures.
pagecache_policy = (root / "trunk/user/rc/src/pagecache_reclaim_policy.h").read_text()
pagecache_test = (root / "trunk/user/rc/src/tests/pagecache_reclaim_policy.c").read_text()
pagecache_apply = c_function_body(common_ex, "int\nset_pagecache_reclaim(void)")
assert '#include "pagecache_reclaim_policy.h"' in common_ex
assert "nvram_get_checked(\"pcache_reclaim\", &pagecache_reclaim_value)" in pagecache_apply
assert "nvram_get_int(\"pcache_reclaim\")" not in pagecache_apply
assert pagecache_apply.index("rc_pagecache_reclaim_read_status(") < pagecache_apply.index('fput_int("/proc/sys/vm/pagecache_ratio"')
assert "rc_pagecache_reclaim_write_status(status, saved_errno)" in pagecache_apply
assert "errno = status;" in pagecache_apply
assert "rc_pagecache_reclaim_ratio" in pagecache_policy
for test_case in (
    "test_missing_setting_keeps_legacy_default",
    "test_present_values_keep_legacy_atoi_and_ratio_mapping",
    "test_read_failures_never_publish_a_default",
    "test_write_failures_are_preserved",
):
    assert "CHECK(" + test_case + "() == 0);" in pagecache_test

pagecache_boot = c_function_body(rc_source, "init_router(void)")
assert "int pagecache_status = set_pagecache_reclaim();" in pagecache_boot
assert "boot_services_status = rc_first_service_start_status(" in pagecache_boot
hddtune_event = rc_source.split(
    "strcmp(entry->d_name, RCN_RESTART_HDDTUNE) == 0", 1
)[1].split("#if defined(APP_FTPD)", 1)[0]
hddtune_call = 'hddtune_wait_status = system("/sbin/hddtune.sh");'
hddtune_call_at = hddtune_event.index(hddtune_call)
hddtune_errno_clear_at = hddtune_event.rfind("errno = 0;", 0, hddtune_call_at)
hddtune_errno_capture_at = hddtune_event.index(
    "hddtune_errno = errno;", hddtune_call_at
)
hddtune_normalize_at = hddtune_event.index(
    "hddtune_status = rc_service_system_command_status(",
    hddtune_errno_capture_at,
)
hddtune_log_at = hddtune_event.index(
    "HDD tuning script failed (status=%d, wait_status=%d, errno=%d)",
    hddtune_normalize_at,
)
hddtune_normalize_end = hddtune_event.index(";", hddtune_normalize_at)
hddtune_log_end = hddtune_event.index(");", hddtune_log_at)
hddtune_normalize_compact = "".join(
    hddtune_event[hddtune_normalize_at:hddtune_normalize_end].split()
)
assert hddtune_normalize_compact == (
    "hddtune_status=rc_service_system_command_status("
    "hddtune_wait_status,hddtune_errno)"
)
hddtune_log_body = hddtune_event[hddtune_log_at:hddtune_log_end]
hddtune_status_arg_at = hddtune_log_body.index("hddtune_status,")
hddtune_wait_arg_at = hddtune_log_body.index(
    "hddtune_wait_status,", hddtune_status_arg_at
)
hddtune_errno_arg_at = hddtune_log_body.index(
    "hddtune_errno", hddtune_wait_arg_at
)
assert (
    hddtune_status_arg_at < hddtune_wait_arg_at < hddtune_errno_arg_at
)
hddtune_merge_at = hddtune_event.index(
    "action_result = rc_notify_merge_action_result(", hddtune_log_at
)
assert (
    hddtune_errno_clear_at < hddtune_call_at < hddtune_errno_capture_at
    < hddtune_normalize_at < hddtune_log_at < hddtune_merge_at
)
assert "int pagecache_status = set_pagecache_reclaim();" in hddtune_event
assert "action_result = rc_notify_merge_action_result(" in hddtune_event
assert "return status;" in pagecache_apply
print("RC page-cache reclaim NVRAM and sysctl failure propagation: PASS")


# Synchronous _eval() must own its exact child before PID 1's catch-all
# SIGCHLD reaper can call waitpid(-1, WNOHANG).
sync_wait_policy = (root / "trunk/user/shared/src/shutils_sync_wait_policy.h").read_text()
sync_wait_test = (root / "trunk/user/shared/src/tests/shutils_sync_wait_policy.c").read_text()
eval_body = c_function_body(shared_source, "_eval(char *const argv[], char *path, int timeout, int *ppid)")
assert '#include "shutils_sync_wait_policy.h"' in shared_source
assert "sync_wait = (ppid == NULL);" in eval_body
assert eval_body.index("shutils_sync_wait_block_sigchld(") < eval_body.index("fork()")
assert eval_body.count("shutils_sync_wait_restore_mask(") == 2
assert eval_body.index("shutils_sync_waitpid_with_retry(") < eval_body.rindex(
    "shutils_sync_wait_restore_mask("
)
assert eval_body.index("if (ppid)") < eval_body.index("shutils_sync_waitpid_with_retry(")
assert "ret = shutils_sync_waitpid_with_retry(" in eval_body
assert "waitpid(pid, &status, 0)" not in eval_body
wait_adapter_signature = "static pid_t" + chr(10) + "shutils_waitpid_call("
wait_adapter_start = shared_source.index(wait_adapter_signature)
wait_adapter = c_function_body(
    shared_source[wait_adapter_start:], "shutils_waitpid_call("
)
assert "return waitpid(child_pid, status, options);" in wait_adapter
assert "sigprocmask(SIG_SETMASK, &set, NULL);" in eval_body
assert "wait_child(-1" not in eval_body
assert "change_mask(SIG_BLOCK, &blocked, previous_mask)" in sync_wait_policy
assert "change_mask(SIG_SETMASK, previous_mask, NULL)" in sync_wait_policy
assert "test_sigchld_reaper_cannot_steal_synchronous_child" in sync_wait_test
assert "test_mask_helpers_reject_invalid_inputs_and_report_failures" in sync_wait_test

# logmessage() must not overwrite errno while reporting the caller's failure.
logmessage_body = c_function_body(
    shared_source, "logmessage(char *logheader, char *fmt, ...)"
)
logmessage_compact = "".join(logmessage_body.split())
assert logmessage_compact.index("saved_errno=errno;") < logmessage_compact.index("va_start(args,fmt);")
assert logmessage_compact.index("va_end(args);") < logmessage_compact.index("errno=saved_errno;")
assert logmessage_compact.index("closelog();") < logmessage_compact.index("errno=saved_errno;")
for marker in ("errno = EBUSY;", "errno = ENOMEM;", "errno = ENOSPC;",
               'logmessage("errno-test", "probe %d: %s", 17, untrusted_value)',
               "assert(errno == EACCES)"):
    assert marker in shared_log_errno_test
assert "trunk/user/shared/src/tests/shutils_log_errno.c" in process_workflow
assert "Compile and run shared logmessage errno preservation regression" in process_workflow
assert 'cat > "$RUNNER_TEMP/shutils-test-include/ralink_board.h"' in process_workflow
assert '#define BOARD_PID "TEST"' in process_workflow

assert "trunk/user/shared/src/shutils_sync_wait_policy.h" in process_workflow
assert "trunk/user/shared/src/tests/shutils_sync_wait_policy.c" in process_workflow
assert 'ASAN_OPTIONS=detect_leaks=1 "$RUNNER_TEMP/shutils-sync-wait-policy"' in process_workflow
assert "trunk/user/shared/src/shutils_sync_wait_policy.h" in xy_workflow
print("Synchronous _eval child ownership against PID 1 SIGCHLD reaper: PASS")

# Dropbear's configure-time hardening checks are enabled by default. Keep the
# firmware package from opting out, and bind the host lifecycle regression to
# the same packaging contract.
dropbear_makefile = (root / "trunk/user/dropbear/Makefile").read_text()
dropbear_lifecycle_test = (
    root / "trunk/user/dropbear/tests/dropbear_daemon_lifecycle.sh"
).read_text()
assert "PKG_VERSION:=2025.87" in dropbear_makefile
assert "--disable-harden" not in dropbear_makefile
assert "grep -Fq -- '--disable-harden' \"$DROPBEAR_MAKEFILE\"" in dropbear_lifecycle_test
assert "Dropbear compiler hardening remains enabled by upstream configure default: PASS" in dropbear_lifecycle_test
dropbear_script = (root / "trunk/user/dropbear/sshd.sh").read_text()
assert 'chmod 700 "$dir_storage"' in dropbear_script
assert 'if [ -L "$extra_args" ]' in dropbear_script
assert 'set -C; printf' in dropbear_script
assert "stat -c '%u:%h' \"$extra_args\"" in dropbear_script
assert 'chmod 600 "$extra_args"' in dropbear_script
assert dropbear_script.count("process_owner=$(id -u 2>/dev/null)") == 2
assert '"/proc/$"' not in dropbear_script
assert "Dropbear private storage and daemon-argument permissions: PASS" in dropbear_lifecycle_test
assert "Dropbear daemon-argument symlink/special/hard-link rejection: PASS" in dropbear_lifecycle_test
assert "func_restore_key_rotation()" in dropbear_script
assert "func_recover_key_rotation()" in dropbear_script
dropbear_busybox_config = (root / "trunk/configs/boards/busybox.config").read_text()
assert "# CONFIG_MKTEMP is not set" in dropbear_busybox_config
assert 'mktemp -d "$dir_storage/' not in dropbear_script
assert 'mkdir "$key_stage_dir" 2>/dev/null' in dropbear_script
assert 'func_keygen rsa "$key_stage_dir/new_rsa_host_key"' in dropbear_script
assert 'mv "$key_stage_dir/new_$key_rotation_name" "$dir_storage/$key_rotation_name"' in dropbear_script
assert '"$key_stage_dir/rotation_started"' in dropbear_script
assert '"$key_stage_dir/rotation_committed"' in dropbear_script
assert 'rm -f "$rsa_key" "$dss_key" "$ecdsa_key" "$ed25519_key"' not in dropbear_script
for marker in (
    "Dropbear failed host-key rotation preserves previous identities: PASS",
    "Dropbear partial host-key publication rolls back: PASS",
    "Dropbear complete host-key rotation publishes all validated keys: PASS",
    "Dropbear startup restores interrupted host-key rotation: PASS",
    "Dropbear startup finalizes committed host-key rotation: PASS",
):
    assert marker in dropbear_lifecycle_test
print("Dropbear private storage, daemon arguments and crash-recoverable host-key rotation: PASS")
print("Dropbear configure-time hardening remains enabled: PASS")


# SkipDBv2 must not become process-visible before database/timer recovery.
# RC's start postcondition is process presence, so fork only after every
# operation that can still reject initialization has completed.
skipd_source = (root / "trunk/user/skipdbv2/skipdbv2/mgr/skipd.c").read_text()
skipd_main = skipd_source[skipd_source.index("int main("):]
skipd_startup_order = [
    skipd_main.index("if (server_init(server, max_queue) != 0)"),
    skipd_main.index("restore_status = server_init_delay(EV_A_ server);"),
    skipd_main.index("if (restore_status == 0)"),
    skipd_main.index("restore_status = server_init_time(EV_A_ server);"),
    skipd_main.index("if (restore_status == 0 && !SkipDB_isOpen(server->db))"),
    skipd_main.index("if (restore_status != 0)"),
    skipd_main.index("ev_io_init(&server->io"),
    skipd_main.index("ev_io_start(EV_A_ &server->io);"),
    skipd_main.index("ev_timer_init(EV_A_ &server->watcher"),
    skipd_main.index("skipd_daemonize(server->pid_path)"),
    skipd_main.index("ev_loop_fork(EV_A);"),
    skipd_main.index("ev_loop(EV_A_ 0);"),
]
assert skipd_startup_order == sorted(skipd_startup_order)
assert skipd_main.count("skipd_daemonize(server->pid_path)") == 1
failure_cleanup = skipd_main[skipd_main.index("if (restore_status != 0)"):skipd_main.index("ev_io_init(&server->io")]
assert "unix_socket_release_instance_lock();" in failure_cleanup
scheduler_source = Path("trunk/user/skipdbv2/skipdbv2/mgr/skipd_scheduler.c").read_text()
assert "int server_init_delay(" in scheduler_source
assert "int server_init_time(" in scheduler_source
print("SkipDBv2 persisted schedule allocation failures block daemon readiness: PASS")
print("SkipDBv2 daemon PID publication follows database and event-loop initialization: PASS")

# Public single-daemon stop entry points must preserve kill_services failures.
# Returning void hid process-inventory, signal and postcondition errors from
# service callers even though the common lifecycle layer already reports them.
net_stop_udpxy = c_function_body(net_source, "stop_udpxy_locked(void)")
assert "return kill_services(svcs, 3, 1);" in net_stop_udpxy
assert "kill_services(svcs, 3, 1);" not in net_stop_udpxy.replace(
    "return kill_services(svcs, 3, 1);", ""
)
assert process_workflow.count("Verify XUPnPD process-first startup and identity-checked stop") == 1
net_stop_xupnpd = c_function_body(net_source, "stop_xupnpd_locked(void)")
assert "is_xupnpd_support()" not in net_stop_xupnpd
assert "xupnpd_process_presence(NULL, &scan_error)" in net_stop_xupnpd
assert "xupnpd_daemon_stop_preflight(" in net_stop_xupnpd
assert "xupnpd_daemon_stop_postcondition(" in net_stop_xupnpd
assert "if (!stop_needed)" in net_stop_xupnpd
assert "stop_status = kill_services(svcs, 3, 1);" in net_stop_xupnpd
assert "if (stop_status != 0)" in net_stop_xupnpd
assert "return stop_status;" in net_stop_xupnpd
assert net_stop_xupnpd.count("xupnpd_process_presence(NULL, &scan_error)") == 2
stop_preflight = net_stop_xupnpd.index("xupnpd_daemon_stop_preflight(")
stop_signal = net_stop_xupnpd.index("kill_services(svcs, 3, 1)")
stop_postcondition = net_stop_xupnpd.index("xupnpd_daemon_stop_postcondition(")
assert stop_preflight < stop_signal < stop_postcondition
logger_services_source = (root / "trunk/user/rc/src/services.c").read_text()
logger_stop_finish = c_function_body(
    logger_services_source,
    "logger_lifecycle_stop_lock_finish(int lock_fd, int status, int operation_errno,",
)
assert "rc_service_stop_failure_errno(status, operation_errno)" in logger_stop_finish
assert "logger_lifecycle_lock_release(lock_fd)" in logger_stop_finish
for stop_name, daemon in (("stop_syslogd", "syslogd"), ("stop_klogd", "klogd")):
    stop_body = c_function_body(logger_services_source, stop_name + "(void)")
    stop_compact = "".join(stop_body.split())
    unlocked_stop = c_function_body(logger_services_source, stop_name + "_unlocked(void)")
    assert "logger_lifecycle_lock_acquire()" in stop_body
    assert stop_name + "_unlocked()" in stop_body
    assert "errno=0;" in stop_compact
    assert ("status=" + stop_name + "_unlocked();") in stop_compact
    assert "stop_errno=errno;" in stop_compact
    assert "logger_lifecycle_stop_lock_finish(" in stop_compact
    stop_call_at = stop_body.index("status = " + stop_name + "_unlocked();")
    stop_capture_at = stop_body.index("stop_errno = errno;", stop_call_at)
    stop_finish_at = stop_body.index("logger_lifecycle_stop_lock_finish(", stop_capture_at)
    assert stop_body.index("errno = 0;") < stop_call_at < stop_capture_at < stop_finish_at
    assert "return kill_services(svcs, 3, 1);" in unlocked_stop
    assert '"%s"' % daemon in unlocked_stop
for prototype in (
    "int stop_xupnpd(void);", "int stop_udpxy(void);",
    "int stop_syslogd(void);", "int stop_klogd(void);",
):
    assert prototype in rc_header
print("RC single-daemon stop wrappers preserve lifecycle errors: PASS")


# A failed parent-side exec-status read must not leave the detached worker
# running after the startup caller receives an error. SIGCHLD is held until the
# exact child is stopped so PID 1 cannot reap it and permit PID reuse mid-cleanup.
detached_exec = Path("trunk/user/rc/src/detached_exec_start.h").read_text()
detached_exec_test = Path("trunk/user/rc/src/tests/detached_exec_start.c").read_text()
detached_process_workflow = Path(".github/workflows/process-lifecycle-regression.yml").read_text()
detached_xy_workflow = Path(".github/workflows/xy-c1-firmware-validation.yml").read_text()
detached_read_failure = detached_exec.split(
    "handshake_status = rc_detached_exec_handshake_status(", 1
)[1].split("mask_status = rc_detached_exec_restore_mask", 1)[0]
assert "read_status, received, child_error" in detached_read_failure
assert "if (handshake_status != 0)" in detached_read_failure
assert "cleanup_status = rc_detached_exec_stop_unverified_child(" in detached_read_failure
detached_fork_failure = detached_exec.split(
    "child = fork();", 1
)[1].split("if (child_pid)", 1)[0]
assert "rc_detached_exec_first_cleanup_status(" in detached_fork_failure
assert "rc_detached_exec_primary_status(" in detached_fork_failure
assert "errno = primary_status;" in detached_fork_failure
assert "return primary_status;" in detached_fork_failure
detached_mask_failure = detached_exec[
    detached_exec.rfind("if (mask_status != 0)")
    :detached_exec.index("if (handshake_status != 0)", detached_exec.rfind("if (mask_status != 0)"))
]
assert "if (handshake_status == 0)" in detached_mask_failure
assert "fallback_status = rc_detached_exec_fallback_restore_sigchld(" in detached_mask_failure
assert "rc_detached_exec_primary_status(" in detached_mask_failure
assert "errno = primary_status;" in detached_mask_failure
assert "return primary_status;" in detached_mask_failure
assert "cleanup_status = mask_status;" in detached_mask_failure
assert "cleanup_status = fallback_status;" in detached_mask_failure
assert detached_mask_failure.index("cleanup_status = mask_status;") < detached_mask_failure.index("cleanup_status = fallback_status;")
assert "rc_detached_exec_handshake_status(int read_status, size_t received" in detached_exec
assert "return child_error > 0 ? child_error : EIO;" in detached_exec
assert "test_handshake_result_precedes_later_mask_recovery_error" in detached_exec_test
assert "rc_detached_exec_primary_status(ENOENT, EPERM) == ENOENT" in detached_exec_test
assert "rc_detached_exec_first_cleanup_status(EPERM, EIO) == EPERM" in detached_exec_test
assert "signal_child(child, SIGKILL)" in detached_exec
assert "sigprocmask(SIG_BLOCK, blocked_mask, original_mask)" in detached_exec
assert "sigprocmask(SIG_SETMASK, original_mask, NULL)" in detached_exec
assert "rc_detached_exec_start_report_cleanup(" in detached_exec
assert "test_interrupted_exec_handshake_kills_launched_worker" in detached_exec_test
assert "test_exec_handshake_error_remains_primary_when_rollback_fails" in detached_exec_test
assert "assert(cleanup_status == EPERM);" in detached_exec_test
detached_rc = Path("trunk/user/rc/src/rc.c").read_text()
detached_caller = detached_rc.split(
    "start_detached_script(const char *script_path, const char *script_argument)", 1
)[1].split("\n}", 1)[0]
assert "(char *)script_argument" in detached_caller
assert "rc_detached_exec_start_report_cleanup(" in detached_caller
detached_caller_compact = "".join(detached_caller.split())
assert "if (cleanup_status != 0)" in detached_caller
assert "rollback cleanup or SIGCHLD recovery incomplete (status=%d)" in detached_caller
assert "result_status=rc_first_service_start_status(launch_status,cleanup_status);" in detached_caller_compact
assert "if(result_status!=0)" in detached_caller_compact
assert "returnresult_status;" in detached_caller_compact
assert '#include "service_start_status.h"' in detached_rc
assert '#include "service_start_status.h"' in detached_exec_test
assert "test_detached_script_status_aggregates_launch_and_cleanup" in detached_exec_test
assert "assert(getsid(child) == child);" in detached_exec_test
assert "assert(getpgid(child) == child);" in detached_exec_test
assert "injected_read_saw_exec_eof == 1" in detached_exec_test
assert "sigismember(&after_mask, SIGCHLD)" in detached_exec_test
assert "wait_for_child_signal(child, SIGKILL)" in detached_exec_test
detached_read_body = detached_exec.split(
    "rc_detached_exec_read_error(int fd", 1
)[1].split("static int\nrc_detached_exec_block_sigchld", 1)[0]
assert "if (count == 0)" in detached_read_body
assert "if (completed != 0)" in detached_read_body
assert "errno = EIO;" in detached_read_body
assert "test_truncated_exec_error_frame_rolls_back_unverified_child" in detached_exec_test
assert "injected_partial_stop_pid == child" in detached_exec_test
for path in (
    "trunk/user/rc/src/detached_exec_start.h",
    "trunk/user/rc/src/tests/detached_exec_start.c",
):
    assert detached_process_workflow.count('      - "{}"'.format(path)) == 2
assert detached_process_workflow.count(
    "Compile and run detached worker exec-handshake and rollback regression"
) == 1
assert detached_xy_workflow.count(
    '      - "trunk/user/rc/src/detached_exec_start.h"'
) == 2
print("RC detached worker handshake failure rollback and regression integration: PASS")


# SIGCHLD's emergency unblock fallback must respect the caller's pre-fork mask.
detached_exec = Path("trunk/user/rc/src/detached_exec_start.h").read_text()
detached_exec_test = Path("trunk/user/rc/src/tests/detached_exec_start.c").read_text()
assert "rc_detached_exec_original_mask_has_sigchld(original_mask)" in detached_exec
assert "if (originally_blocked)" in detached_exec
assert "test_sigchld_fallback_preserves_original_mask" in detached_exec_test
assert "assert(rc_detached_exec_fallback_restore_sigchld(" in detached_exec_test
assert "SIG_UNBLOCK, &blocked_mask" not in detached_exec
print("RC detached worker SIGCHLD fallback preserves the original signal mask: PASS")

# Firmware preparation must roll back a partially completed VPN-client stop.
vpn_client_locked_wrapper = c_function_body(vpn_client, "stop_vpn_client_under_lifecycle_lock(void)")
assert "stop_status = stop_vpn_client_locked();" in vpn_client_locked_wrapper
assert "if (stop_status != 0)" in vpn_client_locked_wrapper
assert "restart_status = restart_vpn_client_locked();" in vpn_client_locked_wrapper
assert "VPN client stop failed and rollback restart was incomplete" in vpn_client_locked_wrapper
assert "errno = saved_errno;" in vpn_client_locked_wrapper
assert "return stop_status;" in vpn_client_locked_wrapper
vpn_client_restart = c_function_body(vpn_client, "restart_vpn_client_locked(void)")
assert "stop_vpn_client_force()" in vpn_client_restart
assert "start_vpn_client_locked()" in vpn_client_restart


# Diagnostic inventory scans and snapshot destruction must not replace the
# primary errno returned by the stop transaction.
common_lifecycle_source = Path("trunk/user/rc/src/common_ex.c").read_text()
kill_services_body = c_function_body(
    common_lifecycle_source, "kill_services(char* svc_name[]"
)
kill_services_compact = "".join(kill_services_body.split())
kill_services_errno_capture = "saved_errno=service_lifecycle_result_errno(result,errno);"
assert "errno=0;" in kill_services_compact
assert kill_services_compact.index("result=service_lifecycle_stop(") < kill_services_compact.index(kill_services_errno_capture)
assert kill_services_compact.index(kill_services_errno_capture) < kill_services_compact.index("process_inventory_scan(")
assert kill_services_compact.index("process_snapshot_release(") < kill_services_compact.rindex("errno=saved_errno;")
assert kill_services_compact.rindex("errno=saved_errno;") < kill_services_compact.rindex("returnresult;")

kill_services_pidfile_body = c_function_body(
    common_lifecycle_source, "kill_services_with_pidfiles(char *svc_name[]"
)
kill_services_pidfile_compact = "".join(kill_services_pidfile_body.split())
kill_services_pidfile_errno_capture = "saved_errno=service_lifecycle_result_errno(result,errno);"
assert "errno=0;" in kill_services_pidfile_compact
assert kill_services_pidfile_compact.index("result=service_lifecycle_stop_targets(") < kill_services_pidfile_compact.index(kill_services_pidfile_errno_capture)
assert kill_services_pidfile_compact.index(kill_services_pidfile_errno_capture) < kill_services_pidfile_compact.index("logmessage(")
assert kill_services_pidfile_compact.index("service_lifecycle_release_targets(") < kill_services_pidfile_compact.rindex("errno=saved_errno;")
assert kill_services_pidfile_compact.rindex("errno=saved_errno;") < kill_services_pidfile_compact.rindex("returnresult;")
print("RC service stop wrappers preserve the primary errno across diagnostics and cleanup: PASS")


# stop_services() is consumed by firmware update, which explicitly retains the
# first stop errno while continuing independent teardown attempts. Later stops
# and their log writes must not replace that first failure.
services_stop_source = Path("trunk/user/rc/src/services.c").read_text()
record_stop_body = c_function_body(
    services_stop_source,
    "record_service_stop_status(int *first_status, int *first_errno"
)
record_stop_compact = "".join(record_stop_body.split())
assert "operation_errno=errno;" in record_stop_compact
assert "*first_errno=rc_service_stop_failure_errno(status,operation_errno);" in record_stop_compact
assert record_stop_compact.index("logmessage(") < record_stop_compact.index("errno=*first_errno;")

service_stop_policy = Path("trunk/user/rc/src/service_start_status.h").read_text()
service_stop_policy_test = Path("trunk/user/rc/src/tests/service_start_status.c").read_text()
assert "errno=0;" in "".join(service_stop_policy.split("RC_SERVICE_STOP_INVOKE", 1)[1].split("}", 1)[0].split())
assert "returnoperation_errno>0?operation_errno:EIO;" in "".join(service_stop_policy.split())
service_start_policy_compact = "".join(service_stop_policy.split())
assert "staticinlineintrc_service_eval_failure_errno(intstatus,intoperation_errno)" in service_start_policy_compact
for marker in ("test_eval_child_exit_status_is_not_errno",
               "rc_service_eval_failure_errno(17, 0) == EIO",
               "rc_service_eval_failure_errno(127, 0) == EIO"):
    assert marker in service_stop_policy_test
for marker in ("test_service_stop_errno_is_scoped_to_each_operation",
               "service_stop_failure_without_errno",
               "rc_service_stop_failure_errno(-1, 0) == EIO"):
    assert marker in service_stop_policy_test

record_macro_start = services_stop_source.index("#define RECORD_SERVICE_STOP")
record_macro_end = services_stop_source.index("\n\nstatic enum process_presence", record_macro_start)
record_macro = "".join(services_stop_source[record_macro_start:record_macro_end].replace("\\", "").split())
assert "RC_SERVICE_STOP_INVOKE(operation_status,operation)" in record_macro
assert "record_service_stop_status(first_status,first_errno,service_name,operation_status)" in record_macro

stop_services_body = c_function_body(services_stop_source, "stop_services_internal(int stopall, int stop_usb_printer)")
stop_services_compact = "".join(stop_services_body.split())
assert stop_services_compact.count("RECORD_SERVICE_STOP(&stop_status,&stop_errno,") >= 25
assert "record_service_stop_status(&stop_status" not in stop_services_compact
assert stop_services_compact.rindex("errno=stop_errno;") < stop_services_compact.rindex("returnstop_status;")

stop_services_lan_wan_body = c_function_body(services_stop_source, "stop_services_lan_wan(void)")
stop_services_lan_wan_compact = "".join(stop_services_lan_wan_body.split())
assert stop_services_lan_wan_compact.count("RECORD_SERVICE_STOP(&stop_status,&stop_errno,") >= 3
assert "record_service_stop_status(&stop_status" not in stop_services_lan_wan_compact
assert stop_services_lan_wan_compact.rindex("errno=stop_errno;") < stop_services_lan_wan_compact.rindex("returnstop_status;")

stop_misc_body = c_function_body(services_stop_source, "stop_misc(void)")
stop_misc_compact = "".join(stop_misc_body.split())
supervisor_stop = "supervision_stop_status=kill_services(supervisor_svcs,4,1);"
supervisor_record = 'record_service_stop_status(&stop_status,&stop_errno,"GPIO/watchdog",supervision_stop_status);'
dependent_gate = "if(service_lifecycle_dependent_stop_allowed(supervision_stop_status)){"
assert supervisor_stop in stop_misc_compact
assert supervisor_record in stop_misc_compact
assert dependent_gate in stop_misc_compact
assert stop_misc_compact.index(supervisor_stop) < stop_misc_compact.index(supervisor_record) < stop_misc_compact.index(dependent_gate)
assert stop_misc_compact.count("RECORD_SERVICE_STOP(") == 3
assert stop_misc_compact.rindex("errno=stop_errno;") < stop_misc_compact.rindex("returnstop_status;")
print("RC service-stop aggregators preserve the first failing errno: PASS")

# Process-set changes and bounded stop timeouts expose deterministic errno.
lifecycle_policy_source = (root / "trunk/user/rc/src/service_lifecycle_policy.h").read_text()
preflight_func = c_function_body(lifecycle_policy_source, "service_lifecycle_preflight(")
probe_func = c_function_body(lifecycle_policy_source, "service_lifecycle_probe_targets(")
probe_compact = "".join(probe_func.split())
wait_func = c_function_body(lifecycle_policy_source, "service_lifecycle_wait_for_exit(")
stop_wrapper = c_function_body(lifecycle_policy_source, "service_lifecycle_stop(char *service_names[]")
notify_wrapper = c_function_body(lifecycle_policy_source, "service_lifecycle_notify(char *service_names[]")
notify_wrapper_compact = "".join(notify_wrapper.split())
targets_require_scan = c_function_body(
    lifecycle_policy_source, "service_lifecycle_targets_require_scan("
)
targets_require_pidfile_reader = c_function_body(
    lifecycle_policy_source, "service_lifecycle_targets_require_pidfile_reader("
)
notify_targets_body = c_function_body(
    lifecycle_policy_source, "service_lifecycle_notify_targets("
)
stop_targets_body = c_function_body(
    lifecycle_policy_source, "service_lifecycle_stop_targets("
)
assert "if (!targets[i].pidfile)" in targets_require_scan
assert "if (targets[i].pidfile)" in targets_require_pidfile_reader
assert "service_lifecycle_targets_require_scan(targets, count) && !ops->scan" in notify_targets_body
assert "service_lifecycle_targets_require_pidfile_reader(targets, count)" in notify_targets_body
assert "service_lifecycle_targets_require_scan(targets, count) && !ops->scan" in stop_targets_body
assert "service_lifecycle_targets_require_pidfile_reader(targets, count)" in stop_targets_body
assert notify_targets_body.index("if (count > (size_t)-1 / sizeof(*targets))") < notify_targets_body.index("service_lifecycle_targets_require_scan(targets, count)")
assert stop_targets_body.index("if (count > (size_t)-1 / sizeof(*targets))") < stop_targets_body.index("service_lifecycle_targets_require_scan(targets, count)")
assert notify_wrapper_compact.index("result=service_lifecycle_notify_targets(") < notify_wrapper_compact.index("saved_errno=errno;")
assert notify_wrapper_compact.index("saved_errno=errno;") < notify_wrapper_compact.index("service_lifecycle_release_targets(targets,count);")
assert notify_wrapper_compact.index("service_lifecycle_release_targets(targets,count);") < notify_wrapper_compact.index("errno=saved_errno;")
assert notify_wrapper_compact.index("errno=saved_errno;") < notify_wrapper_compact.index("returnresult;")
assert "errno = EAGAIN;" in preflight_func
assert "errno = EAGAIN;" in probe_func
assert (
    "intsaved_errno=errno>0?errno:EIO;process_snapshot_release(&current);"
    "errno=saved_errno;returnSERVICE_LIFECYCLE_UNKNOWN;"
) in probe_compact
assert (
    "intsaved_errno=service_lifecycle_result_errno(absence_result,errno);"
    "process_snapshot_release(&current);errno=saved_errno;returnabsence_result;"
) in probe_compact
assert "errno = ETIMEDOUT;" in wait_func
assert stop_wrapper.index("saved_errno = errno;") < stop_wrapper.index("service_lifecycle_release_targets(targets, count);")
assert stop_wrapper.index("service_lifecycle_release_targets(targets, count);") < stop_wrapper.index("errno = saved_errno;")
policy_errno_test = (root / "trunk/user/rc/src/tests/service_lifecycle_policy.c").read_text()
assert "test_pidfile_only_targets_do_not_require_process_scan" in policy_errno_test
assert "test_new_pid_during_preflight_is_eagain" in policy_errno_test
assert "test_changed_notification_preserves_eagain_after_snapshot_release" in policy_errno_test
assert "test_unknown_wait_probe_preserves_validation_errno_after_snapshot_release" in policy_errno_test
probe_absence_errno_test = c_function_body(
    policy_errno_test,
    "test_process_replacement_after_probe_absence_validation_blocks_stop_success("
)
assert "context.release_errno = EBUSY;" in probe_absence_errno_test
assert "snapshot->release_items = fake_release;" in policy_errno_test
assert "context.release_errno = EBUSY;" in policy_errno_test
assert "assert(errno == EAGAIN);" in policy_errno_test
assert "assert(errno == ETIMEDOUT);" in policy_errno_test
print("RC lifecycle CHANGED/TIMEOUT results provide deterministic errno: PASS")

# Delayed daemon fixtures must preserve the config directory inherited by each service.
assert 'STORAGE_TEST_CONFIG_FD_TARGET_FILE="$config_fd_target_file"' in storage_app_start_status_test
assert 'fd5_target=$(storage_test_realpath /proc/self/fd/5 2>/dev/null)' in storage_app_start_status_test
assert 'transmission-daemon) config_fd_number=5 ;;' in storage_app_start_status_test
assert 'aria2c) config_fd_number=7 ;;' in storage_app_start_status_test
assert 'ln -s "$config_fd_target" "$STORAGE_TEST_PROC_ROOT/123/fd/$config_fd_number"' in storage_app_start_status_test
assert 'storage_test_realpath "$transmission_proc_config_fd"' in storage_app_start_status_test
assert storage_app_start_status_test.count("printf '%s" + chr(92) + "000'") == 2
assert ("printf '%s" + chr(92) * 2 + "000'") not in storage_app_start_status_test

# Keep the static listener-revocation declaration before its first call.
# Otherwise old GNU C rules create an implicit external declaration, which
# conflicts with the later static definition and breaks target compilation.
protected_listener_stop_prototype = (
    "static int services_stop_protected_listeners_on_revoke(int allow_listeners);"
)
protected_listener_refresh_signature = (
    "services_refresh_protected_listeners_runtime_policy("
)
protected_listener_stop_call = (
    "stop_status = services_stop_protected_listeners_on_revoke(allow_listeners);"
)
prototype_offset = services_stop_source.find(protected_listener_stop_prototype)
refresh_offset = services_stop_source.find(protected_listener_refresh_signature)
first_call_offset = services_stop_source.find(protected_listener_stop_call)
assert prototype_offset >= 0 and prototype_offset < refresh_offset < first_call_offset, (
    "protected-listener revoke helper must be statically declared before runtime refresh"
)
assert services_stop_source.count(protected_listener_stop_prototype) == 1, (
    "protected-listener revoke helper must have exactly one forward declaration"
)
print("RC protected-listener revoke helper declaration precedes first use: PASS")

# USB printer lifecycle diagnostics must not replace the operation errno. The
# stop transaction continues across independent daemons but publishes the
# first failing errno through both the public stop and restart paths.
usb_kill_body = c_function_body(usb_services, "usb_printer_kill_services(")
usb_kill_compact = "".join(usb_kill_body.split())
assert "errno=0;" in usb_kill_compact
assert "saved_errno=service_lifecycle_result_errno(result,errno);" in usb_kill_compact
assert usb_kill_compact.index("saved_errno=service_lifecycle_result_errno(result,errno);") < usb_kill_compact.index("logmessage(") < usb_kill_compact.index("errno=saved_errno;") < usb_kill_compact.index("returnresult;")
assert 'executable-boundUSBprinterstopincomplete(status=%d,errno=%d)' in usb_kill_compact
assert "result,saved_errno);" in usb_kill_compact

usb_record_body = c_function_body(
    usb_services, "record_usb_printer_stop_status(int *first_status, int *first_errno"
)
usb_record_compact = "".join(usb_record_body.split())
assert "operation_errno=service_lifecycle_result_errno(status,errno);" in usb_record_compact
assert "if(*first_status==0){*first_status=status;*first_errno=operation_errno;}" in usb_record_compact
assert usb_record_compact.index("*first_errno=operation_errno;") < usb_record_compact.index("logmessage(") < usb_record_compact.index("errno=*first_errno;")
assert '%sstopfailed(status=%d,errno=%d)' in usb_record_compact

usb_group_stop_body = c_function_body(usb_services, "stop_usb_printer_spoolers_unlocked(void)")
usb_group_stop_compact = "".join(usb_group_stop_body.split())
assert "intstop_status=0,stop_errno=0;" in usb_group_stop_compact
for daemon_call in (
    'record_usb_printer_stop_status(&stop_status,&stop_errno,"u2ec",stop_u2ec())',
    'record_usb_printer_stop_status(&stop_status,&stop_errno,"lpd",stop_lpd())',
    'record_usb_printer_stop_status(&stop_status,&stop_errno,"p910nd",stop_p910nd())',
):
    assert daemon_call in usb_group_stop_compact
assert usb_group_stop_compact.index("errno=stop_status!=0?stop_errno:0;") < usb_group_stop_compact.index("returnstop_status;")

usb_start_transaction = c_function_body(
    usb_services, "usb_printer_spoolers_start_transaction(int call_fw)"
)
usb_start_transaction_compact = "".join(usb_start_transaction.split())
assert "stop_errno=service_lifecycle_result_errno(stop_status,errno);" in usb_start_transaction_compact
assert usb_start_transaction_compact.index("stop_errno=service_lifecycle_result_errno(stop_status,errno);") < usb_start_transaction_compact.index("logmessage(") < usb_start_transaction_compact.index("errno=stop_errno;") < usb_start_transaction_compact.index("returnusb_printer_lifecycle_finish(lock_fd,stop_status);")
assert 'printerstartabortedbecauseanexistingdaemondidnotstop;priorgrouprestoredwherepossible(status=%d,errno=%d)' in usb_start_transaction_compact

# USB printer ports are wildcard-bound unless p910nd receives an explicit -i
# address. Both the coldplug/restart and firmware-restore entry points use the
# same serialized start transaction, so authorization must be checked under
# that lock before stopping or starting any printer daemon.
p910nd_source = (root / "trunk/user/p910nd/p910nd.c").read_text()
p910nd_start = c_function_body(usb_services, "start_p910nd(char *devlp)")
assert "static char *bindaddr = 0;" in p910nd_source
assert "hints.ai_flags = AI_PASSIVE;" in p910nd_source
assert "getaddrinfo(bindaddr, service, &hints, &res)" in p910nd_source
assert '"-i"' not in p910nd_start
assert "stop_usb_printer_spoolers," in protected_stop_registry
assert "#if defined(USE_USB_SUPPORT)" in protected_stop_registry
assert "stop_torrent," in protected_stop_registry
assert "#if defined(USE_STORAGE) && defined(APP_TRMD)" in protected_stop_registry
authorization_gate = (
    'authorization_status=services_protected_listener_start_status('
    '"USBprinterspoolers");'
)
authorization_denial = (
    "if(authorization_status!=0)"
    "returnusb_printer_lifecycle_finish(lock_fd,authorization_status);"
)
assert authorization_gate in usb_start_transaction_compact
assert authorization_denial in usb_start_transaction_compact
lock_at = usb_start_transaction_compact.index("usb_printer_lifecycle_lock_acquire();")
authorize_at = usb_start_transaction_compact.index(authorization_gate)
deny_at = usb_start_transaction_compact.index(authorization_denial)
stop_at = usb_start_transaction_compact.index(
    "usb_printer_stop_spoolers_with_rollback_unlocked();"
)
launch_at = usb_start_transaction_compact.index("exec_printer_daemons(call_fw);")
assert lock_at < authorize_at < deny_at < stop_at < launch_at
assert "stop_usb_printer_spoolers_unlocked();" not in usb_start_transaction_compact
print("USB printer wildcard listener firewall authorization and revoke containment: PASS")
print("USB printer group stop preserves the first errno across diagnostics and daemon attempts: PASS")


# Shutdown MTD persistence is a separate fail-closed boundary from firmware
# update persistence. Keep its host policy matrix and workflow trigger wired.
shutdown_storage_policy = (
    root / "trunk/user/rc/src/storage_persistence_policy.h"
).read_text()
shutdown_storage_test = (
    root / "trunk/user/rc/src/tests/storage_persistence_policy.c"
).read_text()
shutdown_policy_compact = "".join(shutdown_storage_policy.split())
shutdown_test_compact = "".join(shutdown_storage_test.split())
assert "if(shutdown_level!=0&&shutdown_level!=1)" in shutdown_policy_compact
assert (
    "returnservice_stop_status==0&&lan_wan_stop_status==0&&"
    "logger_stop_status==0&&lan_stop_status==0;"
) in shutdown_policy_compact
for marker in (
    "storage_persistence_shutdown_services_verified(0,0,0,0,0)",
    "storage_persistence_shutdown_services_verified(1,0,0,0,0)",
    "storage_persistence_shutdown_services_verified(2,0,0,0,0)",
    "storage_persistence_shutdown_services_verified(-1,0,0,0,0)",
    "storage_persistence_shutdown_services_verified(0,EIO,0,0,0)",
    "storage_persistence_shutdown_services_verified(0,0,EIO,0,0)",
    "storage_persistence_shutdown_services_verified(0,0,0,EIO,0)",
    "storage_persistence_shutdown_services_verified(0,0,0,0,EIO)",
):
    assert marker in shutdown_test_compact, marker

shutdown_storage_body = c_function_body(rc_source, "shutdown_router(int level)")
shutdown_storage_compact = "".join(shutdown_storage_body.split())
shutdown_policy_call = (
    "shutdown_service_stops_verified="
    "storage_persistence_shutdown_services_verified(level,service_stop_status,"
    "lan_wan_stop_status,logger_stop_status,lan_stop_status);"
)
assert shutdown_policy_call in shutdown_storage_compact
shutdown_mtd_gate = shutdown_storage_compact.index(
    "if(ap_mode_status==0&&shutdown_service_stops_verified&&"
)
shutdown_time_save = shutdown_storage_compact.index(
    "storage_time_status=storage_save_time(10);", shutdown_mtd_gate
)
shutdown_mtd_gate_text = shutdown_storage_compact[shutdown_mtd_gate:shutdown_time_save]
for marker in (
    "ap_mode_status==0",
    "shutdown_service_stops_verified",
    "storage_remove_status==0",
    "misc_stop_status==0",
    "service_stop_status==0",
    "printer_stop_status==0",
    "wan_stop_status==0",
    "lan_wan_stop_status==0",
    "auth_stop_status==0",
    "logger_stop_status==0",
    "wifi_wl_stop_status==0",
    "wifi_rt_stop_status==0",
    "lan_stop_status==0",
    "optware_stop_status==0",
    "rwfs_unmount_status==0",
    "shutdown_script_status==0",
):
    assert marker in shutdown_mtd_gate_text, marker
assert shutdown_storage_compact.index(
    "rwfs_unmount_status=umount_rwfs_partition();"
) < shutdown_mtd_gate
process_workflow = (
    root / ".github/workflows/process-lifecycle-regression.yml"
).read_text()
assert process_workflow.count(
    '"trunk/user/rc/src/storage_persistence_policy.h"'
) == 2
assert process_workflow.count(
    '"trunk/user/rc/src/tests/storage_persistence_policy.c"'
) == 2
assert (
    "Compile and run shutdown MTD persistence fail-closed policy regression"
    in process_workflow
)
print("Shutdown MTD persistence gate and fail-closed regression wiring: PASS")
