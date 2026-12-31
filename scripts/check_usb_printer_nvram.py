#!/usr/bin/env python3
"""Pin checked NVRAM reads before USB printer daemon lifecycle side effects."""
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
RC=ROOT/"trunk/user/rc/src"
SOURCE=(RC/"services_usb.c").read_text()
COMMON_EX=(RC/"common_ex.c").read_text()
FILE_POLICY=(RC/"file_presence_policy.h").read_text()
FILE_TEST=(RC/"tests/file_presence_policy.c").read_text()
POLICY=(RC/"usb_printer_nvram_policy.h").read_text()
TEST=(RC/"tests/usb_printer_nvram_policy.c").read_text()
P910_POLICY=(RC/"usb_printer_p910nd_policy.h").read_text()
P910_TEST=(RC/"tests/usb_printer_p910nd_policy.c").read_text()
EXE_POLICY=(RC/"usb_printer_executable_policy.h").read_text()
EXE_TEST=(RC/"tests/usb_printer_executable_policy.c").read_text()
START_POLICY=(RC/"usb_printer_start_policy.h").read_text()
START_TEST=(RC/"tests/usb_printer_start_policy.c").read_text()
SERVICE_START=(RC/"service_start_status.h").read_text()
SERVICE_START_TEST=(RC/"tests/service_start_status.c").read_text()
LOCK_POLICY=(RC/"usb_printer_lifecycle_lock.h").read_text()
LOCK_TEST=(RC/"tests/usb_printer_lifecycle_lock.c").read_text()
SYNC_HELPER=(RC/"config_file_sync.h").read_text()
SYNC_TEST=(RC/"tests/config_file_sync_parent_path.c").read_text()
WORKFLOW=(ROOT/".github/workflows/usb-modem-identity-stability.yml").read_text()
def body(signature, source=SOURCE):
    start=source.index(signature); opening=source.index("{",start); depth=0
    for pos in range(opening,len(source)):
        if source[pos]=="{": depth+=1
        elif source[pos]=="}":
            depth-=1
            if depth==0:return source[opening+1:pos]
    raise AssertionError("unterminated "+signature)
assert '#include "usb_printer_nvram_policy.h"' in SOURCE
assert '#include "usb_printer_executable_policy.h"' in SOURCE
assert "nvram_get_checked(name, value)" in SOURCE
assert "usb_printer_nvram_copy_setting_status(" in SOURCE
assert "usb_printer_nvram_write_status" in POLICY
assert "usb_printer_enable_mode_status" in POLICY
assert "usb_printer_executable_path" in EXE_POLICY
assert "usb_printer_executable_path_matches" in EXE_POLICY
assert "usb_printer_start_policy_preflight" in START_POLICY
assert "process_presence_start_retryable_unknown(" in START_POLICY
assert '#include "usb_printer_lifecycle_lock.h"' in SOURCE
assert "USB_PRINTER_LIFECYCLE_LOCK_FILE" in LOCK_POLICY
assert "O_NOFOLLOW" in LOCK_POLICY and "st_nlink != 1" in LOCK_POLICY
exe_test_compact = "".join(EXE_TEST.split())
for marker in ("test_dedicated_printer_executables_resolve",
               "test_unknown_or_malformed_process_names_are_rejected",
               "test_executable_identity_requires_exact_installed_binary",
               "test_executable_match_rejects_invalid_arguments"):
    assert marker in EXE_TEST and ("CHECK(" + marker + "()==0);") in exe_test_compact

for marker in ("test_confirmed_absence_allows_new_launch_without_wait",
               "test_confirmed_running_suppresses_duplicate_launch",
               "test_transient_eagain_retries_until_running",
               "test_transient_eagain_retries_until_absent",
               "test_repeated_eagain_times_out_with_inter_probe_waits_only",
               "test_permanent_unknown_fails_closed_without_retry",
               "test_missing_errno_and_invalid_enum_fail_closed",
               "test_wait_failure_preserves_errno_and_stops_probing",
               "test_invalid_arguments_fail_closed"):
    assert marker in START_TEST and marker + "();" in START_TEST
for marker in ("test_write_status_accepts_success",
               "test_write_status_preserves_backend_errno",
               "test_write_status_without_errno_defaults_to_eio",
               "test_write_status_rejects_unexpected_result",
               "test_enable_mode_parser_preserves_missing_key_default",
               "test_enable_mode_parser_accepts_supported_modes",
               "test_enable_mode_parser_rejects_unknown_or_multidigit_values",
               "test_enable_mode_parser_rejects_invalid_contract_arguments"):
    assert marker in TEST and marker + "();" in TEST
u2ec = body("start_u2ec(void)")
marker = u2ec.index('marker_result = nvram_set("apps_u2ec_ex", "1");')
saved = u2ec.index("marker_errno = errno;", marker)
normalize = u2ec.index("usb_printer_nvram_write_status(marker_result, marker_errno)", saved)
failure = u2ec.index("if (marker_status != 0)", normalize)
failure_return = u2ec.index("return marker_status;", failure)
success_return = u2ec.index("return 0;", failure_return)
assert marker < saved < normalize < failure < failure_return < success_return
assert "u2ec started but runtime marker publication failed" in u2ec
assert "if (result < 0)" in POLICY and "EIO" in POLICY
assert "if (result == 0)" in POLICY and "ENAMETOOLONG" in POLICY
for name,key,launch,pid_file in (
    ("start_u2ec(void)","u2ec_enable",
     'start_usb_printer_daemon(argv, "u2ec", "/var/run/u2ec.pid")',
     'unlink("/var/run/u2ec.pid")'),
    ("start_lpd(void)","lprd_enable",
     'start_usb_printer_daemon(argv, "lpd", "/var/run/lpdparent.pid")',
     'unlink("/var/run/lpdparent.pid")')):
    fn=body(name); read=fn.index("read_usb_printer_setting_status(")
    gate=fn.index("if (setting_status != 0)",read)
    prop=fn.index("return setting_status;",gate)
    parse_mode=fn.index("usb_printer_enable_mode_status(setting, 1, &enable_mode)",prop)
    decision=fn.index("if (enable_mode == 0)",parse_mode)
    effect=fn.index(launch,decision)
    assert f'"{key}"' in fn and read<gate<prop<parse_mode<decision<effect
    assert pid_file not in fn
    assert f'nvram_match("{key}"' not in fn

# The shared launcher must never erase a live PID file or duplicate a daemon.
scan=body("usb_printer_daemon_scan(void *context, int *scan_error)")
assert "usb_printer_executable_path(process_name)" in scan
assert "usb_printer_daemon_identity_executable_matches(" in scan
assert "PROCESS_PRESENCE_UNKNOWN" in scan
identity_contract=body("usb_printer_daemon_identity_executable_matches(")
readlink_at=identity_contract.index("readlink(proc_path")
revalidate_at=identity_contract.index("process_identity_validate(process_name, identity)", readlink_at)
assert readlink_at < revalidate_at
assert "usb_printer_executable_path_matches(expected_executable" in identity_contract
launcher = body("start_usb_printer_daemon(char *const argv[], const char *process_name,\n                         const char *pid_file)")
preflight = launcher.index("usb_printer_start_policy_preflight(")
action = launcher.index("process_presence_start_action_for_state(presence)")
status = launcher.index("process_presence_start_status_for_action(", action)
failure = launcher.index("if (start_status != 0)", status)
running = launcher.index("if (start_action == PROCESS_PRESENCE_START_NOTIFY)", failure)
cleanup = launcher.index("config_file_unlink_staged(pid_file)", running)
fork_pipe = launcher.index("pipe(exec_pipe)", cleanup)
assert preflight<action<status<failure<running<cleanup<fork_pipe
assert "process inventory did not stabilize" in launcher
assert "usb_printer_start_retry_wait" in SOURCE
assert "already running; skipping duplicate launch" in launcher
assert "cannot remove stale %s PID file" in launcher
assert '#include "config_file_sync.h"' in SOURCE
assert "unlink(pid_file)" not in launcher
assert "CONFIG_FILE_SYNC_MAX_UNLINK_EINTR_RETRIES" in SYNC_HELPER
assert "test_staged_unlink_retries_eintr_and_preserves_errors" in SYNC_TEST
rollback_stop = body("usb_printer_daemon_rollback_stop(void *context)")
assert "usb_printer_kill_services(service_names, 3, 1)" in rollback_stop
recovery = body("usb_printer_daemon_start_failure_recover(const char *process_name,")
assert "detached_daemon_start_rollback_with_grace_ops(" in recovery
assert "usb_printer_daemon_rollback_stop" in recovery
assert "usb_printer_daemon_scan" in recovery
assert "usb_printer_daemon_wait" in recovery
assert "PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS" in recovery
assert "3U" in recovery
assert "detached_daemon_start_rollback_with_ops(" not in recovery
rollback_wait = body("usb_printer_daemon_wait(void *context, unsigned int seconds)")
assert "return service_wait_seconds(seconds);" in rollback_wait
assert "PROCESS_PRESENCE_ABSENT" in recovery
assert "startup rollback incomplete" in recovery
assert "usb_printer_daemon_start_failure_recover(process_name," in launcher
partial_status = launcher.index("/* A partial status write")
partial_reap = launcher.index(
    "usb_printer_reap_failed_exec_child(child, &child_status, waitpid)",
    partial_status,
)
partial_recovery = launcher.index(
    "usb_printer_daemon_start_failure_recover(process_name, EIO)",
    partial_reap,
)
assert partial_status < partial_reap < partial_recovery
assert '#include <sys/wait.h>' in SOURCE
assert '#include "usb_printer_child_reap_policy.h"' in SOURCE
full_status = launcher.index("if (received == sizeof(exec_error))")
full_reap = launcher.index("usb_printer_reap_failed_exec_child(child, &child_status, waitpid)", full_status)
full_return = launcher.index("return saved_exec_error;", full_status)
assert full_status < full_reap < full_return
reap_policy = (RC/"usb_printer_child_reap_policy.h").read_text()
reap_test = (RC/"tests/usb_printer_child_reap_policy.c").read_text()
retry_policy = (RC/"rc_io_retry_policy.h").read_text()
assert '#include "rc_io_retry_policy.h"' in reap_policy
assert "rc_io_retry_on_eintr(errno, &interruptions)" in reap_policy
assert "RC_IO_MAX_EINTR_RETRIES 8U" in retry_policy
assert "while (result < 0 && errno == EINTR)" not in reap_policy
for marker in ("test_waitpid_retries_eintr", "test_waitpid_eintr_retries_are_bounded",
               "test_invalid_arguments_fail", "test_waitpid_error_is_preserved",
               "test_real_exec_failure_child_is_reaped"):
    assert marker in reap_test
raw=body("start_p910nd(char *devlp)")
read=raw.index('read_usb_printer_setting_status("rawd_enable"')
gate=raw.index("if (setting_status != 0)",read)
prop=raw.index("return setting_status;",gate)
parse_mode=raw.index("usb_printer_enable_mode_status(setting, 2, &enable_mode)",prop)
disabled=raw.index("if (enable_mode == 0)",parse_mode)
port_prepare=raw.index("usb_printer_p910nd_port_from_device(")
process_name=raw.index("usb_printer_p910nd_process_name(")
preflight=raw.index("usb_printer_start_policy_preflight(")
action=raw.index("process_presence_start_action_for_state(presence)",preflight)
status=raw.index("process_presence_start_status_for_action(",action)
failure=raw.index("if (start_status != 0)",status)
notify=raw.index("if (start_action == PROCESS_PRESENCE_START_NOTIFY)",failure)
mode=raw.index("if (enable_mode == 2)",notify)
bidir_launch=raw.index('eval("/usr/sbin/p910nd", "-b", "-f", devlp, port)')
single_launch=raw.index('eval("/usr/sbin/p910nd", "-f", devlp, port)')
readiness_port=raw.index("start_status = usb_printer_daemon_postcondition(process_name);")
failure_gate=raw.index("if (start_status != 0)",readiness_port)
rollback=raw.index("usb_printer_daemon_start_failure_recover(",failure_gate)
assert read<gate<prop<disabled<port_prepare<process_name<preflight<action<status<failure<notify<mode<bidir_launch<readiness_port<failure_gate<rollback
assert mode<single_launch<readiness_port
assert "refusing duplicate launch" in raw[preflight:mode]
raw_compact = "".join(raw.split())
assert "usb_printer_daemon_start_failure_recover(process_name,start_status)" in raw_compact
assert "return start_status;" in raw[rollback:]
stop_unlocked=body("stop_usb_printer_spoolers_unlocked(void)")
stop_public=body("stop_usb_printer_spoolers(void)")
start_transaction=body("usb_printer_spoolers_start_transaction(int call_fw)")
restart_public=body("restart_usb_printer_spoolers(void)")
try_public=body("try_start_usb_printer_spoolers(void)")
for public_body in (stop_public, start_transaction):
    assert "usb_printer_lifecycle_lock_acquire()" in public_body
    assert "usb_printer_lifecycle_finish(" in public_body
assert "stop_usb_printer_spoolers_unlocked()" in stop_public
transaction_lock = start_transaction.index("usb_printer_lifecycle_lock_acquire()")
transaction_authorization = start_transaction.index(
    "services_protected_listener_start_status("
)
transaction_stop = start_transaction.index(
    "usb_printer_stop_spoolers_with_rollback_unlocked()"
)
transaction_failure = start_transaction.index("if (stop_status != 0)", transaction_stop)
transaction_abort = start_transaction.index("return usb_printer_lifecycle_finish(lock_fd, stop_status);", transaction_failure)
transaction_exec = start_transaction.index("exec_printer_daemons(call_fw)", transaction_abort)
transaction_finish = start_transaction.index("return usb_printer_lifecycle_finish(lock_fd, stop_status);", transaction_exec)
assert transaction_lock < transaction_authorization < transaction_stop < transaction_failure < transaction_abort < transaction_exec < transaction_finish
assert "stop_usb_printer_spoolers_unlocked()" not in start_transaction
assert "stop_usb_printer_spoolers()" not in start_transaction
assert "usb_printer_spoolers_start_transaction(0)" in restart_public
assert "usb_printer_spoolers_start_transaction(1)" in try_public
assert "return usb_printer_lifecycle_lock_release(lock_fd);" not in start_transaction
for marker in ("test_lock_serializes_forked_printer_lifecycle_operations",
               "test_lock_interrupt_retries_are_bounded",
               "test_invalid_paths_are_rejected"):
    assert marker + "(" in LOCK_TEST
    assert "assert(" + marker + "() == 0);" in LOCK_TEST
stop_raw=body("stop_p910nd(void)")
for index in range(10):
    assert f'"p910{index}d"' in stop_raw
assert '"p910nd"' in stop_raw
assert "usb_printer_p910nd_port_from_device" in P910_POLICY
assert "usb_printer_p910nd_process_name" in P910_POLICY
p910_test_compact = "".join(P910_TEST.split())
for marker in ("test_each_supported_device_maps_to_its_port",
               "test_invalid_device_paths_fail_without_mutation",
               "test_process_name_tracks_port_number",
               "test_invalid_process_names_fail_without_mutation"):
    assert marker in P910_TEST and ("CHECK(" + marker + "()==0);") in p910_test_compact
assert 'nvram_match("rawd_enable"' not in raw
for marker in ("test_present_setting_is_copied_from_shared_cache","test_missing_setting_preserves_empty_legacy_default","test_backend_error_is_not_collapsed_to_default","test_errno_less_backend_failure_becomes_eio","test_unexpected_result_and_null_cache_are_rejected","test_overlong_setting_fails_before_use","test_invalid_arguments_are_rejected"):
    assert marker in TEST and marker+"();" in TEST
printer_start = body("exec_printer_daemons(int call_fw)")
printer_start_compact = "".join(printer_start.split())
printer_inspect = printer_start.index("check_if_file_exist_status(")
printer_error = printer_start.index("if (script_check_status != 0)", printer_inspect)
printer_error_merge = printer_start.index(
    "rc_service_start_record_first_failure(", printer_error)
printer_exists = printer_start.index("else if (script_exists)", printer_error)
printer_core = printer_start.index("start_status = start_p910nd(dev_lp);", printer_exists)
assert "check_if_file_exist_status(opt_printer_script,&script_exists)" in printer_start_compact
assert "check_if_file_exist(opt_printer_script)" not in printer_start
assert "cannot inspect optional printer hook" in printer_start
assert "script_check_status = errno > 0 ? errno : EIO;" in printer_start
assert printer_inspect < printer_error < printer_error_merge < printer_exists < printer_core
assert "test_usb_printer_optional_hook_inspection_failure_is_reported_and_core_launches_continue" in TEST
assert "test_usb_printer_optional_hook_inspection_failure_is_reported_and_core_launches_continue();" in TEST
device_helper = body("check_if_dev_exist_status(const char *devpath, int *exists)", COMMON_EX)
assert "rc_device_node_presence_status(" in device_helper
assert "saved_errno = errno;" in device_helper
assert "errno = status;" in device_helper
assert "(S_ISCHR(stat_buf.st_mode) || S_ISBLK(stat_buf.st_mode))" in device_helper
assert "int check_if_dev_exist_status(const char *devpath, int *exists);" in (RC/"rc.h").read_text()
assert "rc_device_node_presence_status" in FILE_POLICY
for marker in ("test_character_and_block_device_nodes_are_present", "test_non_device_paths_keep_absence_semantics", "test_missing_device_paths_are_optional_absence", "test_unexpected_device_stat_errors_are_propagated", "test_device_presence_rejects_invalid_inputs_and_results"):
    assert marker in FILE_TEST and marker + "();" in FILE_TEST
printer_device_inspect = printer_start.index("check_if_dev_exist_status(dev_lp, &device_exists)")
printer_device_error = printer_start.index("if (device_check_status != 0)", printer_device_inspect)
printer_device_merge = printer_start.index("rc_service_start_record_first_failure(", printer_device_error)
printer_device_continue = printer_start.index("continue;", printer_device_merge)
assert printer_start.count("rc_service_start_record_first_failure(") == 6
assert "rc_service_start_record_first_failure" in SERVICE_START
assert "test_start_failure_recorder_preserves_first_status_and_errno" in SERVICE_START_TEST
printer_device_hook = printer_start.index("if (call_fw)", printer_device_continue)
assert "check_if_dev_exist(dev_lp)" not in printer_start
assert "cannot inspect printer device" in printer_start
assert printer_device_inspect < printer_device_error < printer_device_merge < printer_device_continue < printer_device_hook < printer_core

FILTERS=WORKFLOW.split("permissions:",1)[0]
for path in (".github/workflows/usb-modem-identity-stability.yml","trunk/user/rc/src/services_usb.c","trunk/user/rc/src/common_ex.c","trunk/user/rc/src/rc.h","trunk/user/rc/src/file_presence_policy.h","trunk/user/rc/src/tests/file_presence_policy.c","trunk/user/rc/src/usb_printer_child_reap_policy.h","trunk/user/rc/src/tests/usb_printer_child_reap_policy.c","trunk/user/rc/src/usb_printer_nvram_policy.h","trunk/user/rc/src/tests/usb_printer_nvram_policy.c","trunk/user/rc/src/usb_printer_p910nd_policy.h","trunk/user/rc/src/tests/usb_printer_p910nd_policy.c","trunk/user/rc/src/usb_printer_executable_policy.h","trunk/user/rc/src/tests/usb_printer_executable_policy.c","trunk/user/rc/src/usb_printer_start_policy.h","trunk/user/rc/src/tests/usb_printer_start_policy.c","scripts/check_usb_printer_nvram.py"):
    assert FILTERS.count(path)==2,f"workflow filter missing {path}"
assert "tests/file_presence_policy.c" in WORKFLOW
assert "Compile and run checked file and device-node presence regression" in WORKFLOW
assert "usb_printer_nvram_policy.c" in WORKFLOW
assert "python3 scripts/check_usb_printer_nvram.py" in WORKFLOW
assert "usb_printer_p910nd_policy.c" in WORKFLOW
assert "usb_printer_executable_policy.c" in WORKFLOW
print("USB printer checked NVRAM lifecycle contract: PASS")
