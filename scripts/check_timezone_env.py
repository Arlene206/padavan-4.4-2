#!/usr/bin/env python3
from pathlib import Path

init = Path("trunk/user/rc/src/init.c").read_text()
rc = Path("trunk/user/rc/src/rc.c").read_text()
watchdog = Path("trunk/user/rc/src/watchdog.c").read_text()
policy = Path("trunk/user/rc/src/timezone_env_policy.h").read_text()
regression = Path("trunk/user/rc/src/tests/timezone_env_policy.c").read_text()
workflow = Path(".github/workflows/timezone-env-stability.yml").read_text()
xy_workflow = Path(".github/workflows/xy-c1-firmware-validation.yml").read_text()
shutils = Path("trunk/user/shared/src/shutils.c").read_text()
shutils_header = Path("trunk/user/shared/src/shutils.h").read_text()
mapping_policy = Path("trunk/user/shared/src/time_zone_mapping_policy.h").read_text()
mapping_regression = Path("trunk/user/shared/src/tests/time_zone_mapping_policy.c").read_text()
storage_time_policy = Path("trunk/user/rc/src/storage_time_file_policy.h").read_text()
storage_time_test = Path("trunk/user/rc/src/tests/storage_time_file_policy.c").read_text()


def body(source, signature):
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


mapping = body(shutils, "time_zone_x_mapping(void)")
mapping_compact = " ".join(mapping.split())
assert '#include "time_zone_mapping_policy.h"' in shutils
assert "extern int time_zone_x_mapping(void);" in shutils_header
assert 'nvram_get_checked("time_zone", &time_zone)' in mapping_compact
assert "shutils_time_zone_x_map(" in mapping_compact
assert 'nvram_set("time_zone_x", mapped)' in mapping_compact
assert 'fput_string("/etc/TZ", timezone_file)' in mapping_compact
assert "nvram_safe_get" not in mapping
assert "if (status != 0)" in mapping
assert "file_length < 0" in mapping
for marker in (
    "read_result < 0",
    "read_result > 1",
    "length >= sizeof(normalized)",
    'strcmp(normalized, "JST") == 0',
    'strcmp(normalized, "CST-9:30CDT") == 0',
    'strcmp(normalized, "MET-1METDST") == 0',
    "length >= destination_size",
    "memcpy(destination, mapped, length + 1U)",
):
    assert marker in mapping_policy, marker
for marker in (
    "test_legacy_special_mappings_are_preserved",
    "test_missing_key_keeps_legacy_empty_value",
    "test_read_and_argument_failures_preserve_destination",
    "test_overlong_and_small_destination_are_not_truncated",
    "Shared timezone mapping checked-read policy: PASS",
):
    assert marker in mapping_regression, marker

timezone = body(rc, "setenv_tz(void)")
timezone_kernel = body(rc, "setkernel_tz(void)")

def require_errno_survives_log(function_body, diagnostic, label):
    diagnostic_at = function_body.index(diagnostic)
    log_at = function_body.rfind("logmessage(", 0, diagnostic_at)
    errno_before = function_body.rfind("errno = status;", 0, log_at)
    errno_after = function_body.index("errno = status;", diagnostic_at)
    return_at = function_body.index("return status;", errno_after)
    assert errno_before >= 0, label + ": errno must be set before logging"
    assert log_at < diagnostic_at < errno_after < return_at, label

for diagnostic in (
    "cannot update timezone environment because NVRAM read or value validation failed",
    "cannot publish timezone environment",
):
    require_errno_survives_log(timezone, diagnostic, "setenv_tz")

for diagnostic in (
    "cannot read system time for kernel timezone update",
    "cannot convert UTC time for kernel timezone update",
    "cannot convert local time for kernel timezone update",
    "cannot normalize UTC time for kernel timezone update",
    "cannot normalize local time for kernel timezone update",
    "cannot update kernel timezone (minuteswest=%d, status=%d)",
):
    require_errno_survives_log(timezone_kernel, diagnostic, "setkernel_tz")

compact = " ".join(timezone.split())
assert '#include "timezone_env_policy.h"' in rc
assert 'nvram_get_checked("time_zone_x", &time_zone)' in compact
assert "rc_timezone_env_format_status(" in compact
timezone_apply_call = "rc_timezone_env_apply(timezone_env + 3)"
assert compact.index("rc_timezone_env_format_status(") < compact.index(timezone_apply_call)
assert timezone_apply_call in compact
assert 'setenv("TZ", timezone_env + 3, 1)' not in compact
assert "if (status != 0)" in compact
assert "nvram_safe_get" not in timezone
assert "putenv(" not in timezone

for marker in (
    "read_result < 0",
    "read_result > 1",
    "if (read_result == 0)",
    "if (!time_zone)",
    "value_length > destination_size - 4U",
    'memcpy(destination, "TZ=", 3U)',
    "rc_timezone_env_apply(const char *time_zone)",
    'setenv("TZ", time_zone, 1)',
    "tzset();",
):

    assert marker in policy, marker

for marker in (
    "test_present_value_is_formatted_exactly",
    "test_missing_key_preserves_legacy_empty_timezone",
    "test_backend_error_leaves_destination_untouched",
    "test_invalid_read_results_and_present_null_are_rejected",
    "test_timezone_length_boundary_is_checked_without_truncation",
    "test_timezone_apply_refreshes_localtime_r",
    "test_command_result_reports_timezone_error_without_masking_command_failure",
    "test_environment_failure_skips_kernel_timezone_update",
    "RC timezone environment checked-read policy: PASS",
):
    assert marker in regression, marker

misc_setup = body(rc, "nvram_convert_misc_values(void)")
misc_setup_compact = " ".join(misc_setup.split())
assert "status = time_zone_x_mapping(); if (status != 0) return status;" in misc_setup_compact

paths = (
    ".github/workflows/timezone-env-stability.yml",
    "scripts/check_timezone_env.py",
    "trunk/user/rc/src/rc.c",
    "trunk/user/rc/src/storage_time_file_policy.h",
    "trunk/user/rc/src/tests/storage_time_file_policy.c",
    "trunk/user/rc/src/init.c",
    "trunk/user/rc/src/watchdog.c",
    "trunk/user/rc/src/timezone_env_policy.h",
    "trunk/user/rc/src/tests/timezone_env_policy.c",
    "trunk/user/shared/src/shutils.c",
    "trunk/user/shared/src/shutils.h",
    "trunk/user/shared/src/time_zone_mapping_policy.h",
    "trunk/user/shared/src/tests/time_zone_mapping_policy.c",
)
push = workflow.split("  pull_request:", 1)[0]
pr = workflow.split("  workflow_dispatch:", 1)[0].split("  pull_request:", 1)[1]
for path in paths:
    assert push.count('"' + path + '"') == 1, path
    assert pr.count('"' + path + '"') == 1, path
xy_push = xy_workflow.split("  workflow_dispatch:", 1)[0]
assert xy_push.count('"trunk/user/shared/src/shutils.c"') == 1
assert xy_push.count('"trunk/user/shared/src/time_zone_mapping_policy.h"') == 1

recovery_shell = body(init, "run_shell(int timeout, int nowait,")
recovery_compact = "".join(recovery_shell.split())
assert '#include "timezone_env_policy.h"' in init
assert 'nvram_get_checked("time_zone_x",&time_zone)' in recovery_compact
assert "rc_timezone_env_format_status(" in recovery_compact
tz_read_marker = 'tz_read_result=nvram_get_checked("time_zone_x",&time_zone)'
tz_read_position = recovery_compact.index(tz_read_marker)
tz_status_position = recovery_compact.index("if(tz_status!=0)", tz_read_position)
tz_clear_position = recovery_compact.index("envp[6]=NULL", tz_read_position)
assert tz_read_position < tz_status_position < tz_clear_position
assert "tz_mapping_status=time_zone_x_mapping();" in recovery_compact
assert "if(tz_mapping_status!=0)" in recovery_compact
assert recovery_compact.index("tz_mapping_status=time_zone_x_mapping();") < recovery_compact.index(
    "if(tz_mapping_status!=0)"
)
assert recovery_compact.index("if(tz_mapping_status!=0)") < recovery_compact.index("envp[6]=NULL")
assert "}else{errno=0;tz_read_result=nvram_get_checked(\"time_zone_x\",&time_zone)" in recovery_compact
assert 'nvram_safe_get("time_zone_x")' not in recovery_compact

rc_main = body(rc, "\nmain(int argc, char **argv)")
rc_main_compact = "".join(rc_main.split())
assert "timezone_status=setenv_tz();" in rc_main_compact
assert "rc_timezone_command_result(notify_rc_status(RCN_RESTART_FRP),timezone_status)" in rc_main_compact
assert "rc_timezone_command_result(app->main(argc,argv),timezone_status)" in rc_main_compact
assert "returnrc_timezone_command_result(ret,timezone_status);" in rc_main_compact
assert "return app->main(argc,argv);" not in rc_main_compact
assert "return notify_rc_status(RCN_RESTART_FRP);" not in rc_main_compact

startup_timezone = body(rc, "set_timezone(void)")
require_errno_survives_log(
    startup_timezone, "cannot map configured timezone", "set_timezone")
startup_compact = " ".join(startup_timezone.split())
assert "status = time_zone_x_mapping();" in startup_compact
assert "status = setenv_tz();" in startup_compact
assert "if (status != 0)" in startup_compact
assert startup_compact.index("status = time_zone_x_mapping();") < startup_compact.index(
    "if (status != 0)"
)
assert startup_compact.index("if (status != 0)") < startup_compact.index("status = setenv_tz();")
assert "rc_timezone_kernel_update_after_env(status, setkernel_tz)" in startup_compact
assert startup_compact.index("status = setenv_tz();") < startup_compact.index(
    "rc_timezone_kernel_update_after_env(status, setkernel_tz)"
)
assert "rc_timezone_kernel_update_after_env" in policy
assert "rc_timezone_command_result(int command_status, int timezone_status)" in policy
assert "if (command_status != 0)" in policy
assert "errno = timezone_status;" in policy

# The watchdog timer previously called setkernel_tz() directly. That helper
# uses localtime_r(), so a failed time_zone_x read could publish an offset
# derived from stale inherited libc TZ state. Require the same checked gate
# used by PID 1 startup.
watchdog_timer = body(watchdog, "watchdog_on_timer(void)")
watchdog_compact = "".join(watchdog_timer.split())
assert "timezone_status=setenv_tz();" in watchdog_compact
assert "rc_timezone_kernel_update_after_env(timezone_status,setkernel_tz)" in watchdog_compact
assert watchdog_compact.index("timezone_status=setenv_tz();") < watchdog_compact.index(
    "rc_timezone_kernel_update_after_env(timezone_status,setkernel_tz)"
)
assert "cannotrefreshkerneltimezone;preservingpreviousoffset" in watchdog_compact
assert "setkernel_tz();" not in watchdog_timer
assert "if: github.event_name == 'pull_request' || github.ref == 'refs/heads/main'" in workflow


# Persisted system-time overflow must preserve EOVERFLOW across syslog.
storage_load = body(rc, "storage_load_time(void)")
overflow_start = storage_load.index(
    "if (adjusted_time > (time_t)(LONG_MAX - 5L))")
overflow_return = storage_load.index("return status;", overflow_start)
overflow_branch = storage_load[overflow_start:overflow_return]
overflow_log = overflow_branch.index("logmessage(")
assert overflow_branch.index("errno = status;") < overflow_log
assert overflow_branch.rindex("errno = status;") > overflow_log
assert overflow_branch.count("errno = status;") == 2


# Persisted system-time save failures must report cleanup errors without
# replacing the original write/sync/rename errno.
storage_save = body(rc, "storage_save_time(time_t delta)")
storage_save_fail = storage_save[storage_save.index("\nfail:"):]
assert "(void)fclose(fp)" not in storage_save_fail
assert "(void)close(fd)" not in storage_save_fail
assert "close_status = fclose(fp);" in storage_save_fail
assert "close_status = close(fd);" in storage_save_fail
assert "rc_storage_time_restore_operation_status(" in storage_save_fail
assert "rc_storage_time_restore_first_error(" in storage_save_fail
assert "cannot close failed system-time stream" in storage_save_fail
assert "cannot close failed system-time descriptor" in storage_save_fail
assert "cannot remove failed system-time temporary file" in storage_save_fail
assert storage_save_fail.index("saved_errno = errno > 0 ? errno : EIO;") < storage_save_fail.index(
    "close_status = fclose(fp);"
)
assert storage_save_fail.index("config_file_unlink_staged(temp_path)") < storage_save_fail.index(
    "errno = saved_errno;"
)
for marker in (
    "rc_storage_time_restore_first_error(EINVAL, EBADF) == EINVAL",
    "rc_storage_time_restore_first_error(EINVAL, EACCES) == EINVAL",
    "rc_storage_time_restore_operation_status(-1, 0, EIO)",
):
    assert marker in storage_time_test, marker
assert "rc_storage_time_restore_first_error" in storage_time_policy

print("RC timezone checked-read and failure-preserving integration: PASS")
