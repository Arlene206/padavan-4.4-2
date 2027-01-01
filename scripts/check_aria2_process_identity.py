#!/usr/bin/env python3
"""Source-contract checks for the Aria2 process identity race regression."""

from pathlib import Path

root = Path(__file__).resolve().parents[1]
source = (root / "trunk/user/aria2/aria.sh").read_text(encoding="utf-8")
test = (root / "trunk/user/aria2/tests/aria2_process_identity.sh").read_text(
    encoding="utf-8"
)
nvram_test = (root / "trunk/user/aria2/tests/aria2_nvram_read_fail_closed.sh").read_text(
    encoding="utf-8"
)
workflow = (root / ".github/workflows/aria2-process-identity.yml").read_text(
    encoding="utf-8"
)
storage = (root / "trunk/user/rc/src/services_stor.c").read_text(
    encoding="utf-8"
)
busybox_config = (root / "trunk/configs/boards/busybox.config").read_text(
    encoding="utf-8"
)
lifecycle_helper = (root / "trunk/user/scripts/files/sbin/optware_lifecycle_lock.sh").read_text(encoding="utf-8")
lifecycle_test = (root / "trunk/user/scripts/tests/optware_lifecycle_lock.sh").read_text(encoding="utf-8")
storage_start_test = (root / "trunk/user/scripts/tests/storage_app_start_status.sh").read_text(encoding="utf-8")

start = source.index("aria_process_identity_matches()")
end = source.index("\n}\n\naria_process_state_once", start)
identity = source[start:end]
proc_stat_start = source.index("aria_proc_stat()")
proc_stat_end = source.index("# Accept the installed executable", proc_stat_start)
proc_stat = source[proc_stat_start:proc_stat_end]
state_start = source.index("aria_process_state_once()")
state_end = source.index("\n}\n\naria_process_state()", state_start)
process_scan = source[state_start:state_end]
first_stat = identity.index('aria_proc_stat "$aria_identity_pid"')
exe_stat = identity.index(
    'aria_actual_exe=$(stat -L -c \'%d:%i\' "$aria_identity_dir/exe"'
)
second_stat = identity.index('aria_proc_stat "$aria_identity_pid"', first_stat + 1)
start_match = identity.index(
    '[ "$aria_stat_start_time" = "$aria_identity_initial_start_time" ]'
)
final_exe = identity.index(
    'aria_identity_final_exe=$(stat -L -c \'%d:%i\' "$aria_identity_dir/exe"'
)
final_inode_match = identity.index(
    '[ "$aria_identity_final_exe" = "$aria_actual_exe" ]'
)
required_match = identity.index(
    '[ "$aria_stat_start_time" != "$aria_identity_required_start" ]'
)
config_fd_stat = identity.index('aria_actual_config_dir_identity=$(stat -L -c \'%d:%i\' "$aria_identity_config_fd" 2>/dev/null)')
download_fd_stat = identity.index('aria_actual_download_dir_identity=$(stat -L -c \'%d:%i\' "$aria_identity_download_fd" 2>/dev/null)')
cmdline_check = identity.index('aria_process_cmdline_matches "$aria_identity_pid"')
start_match_pos = identity.index('[ "$aria_stat_start_time" = "$aria_identity_initial_start_time" ]')
final_exe_pos = identity.index('aria_identity_final_exe=$(stat -L -c \'%d:%i\' "$aria_identity_dir/exe"')
final_inode_match = identity.index('[ "$aria_identity_final_exe" = "$aria_actual_exe" ]')
final_config_fd = identity.index('aria_identity_final_config_dir_identity=$(stat -L -c \'%d:%i\' "$aria_identity_config_fd" 2>/dev/null)')
final_download_fd = identity.index('aria_identity_final_download_dir_identity=$(stat -L -c \'%d:%i\' "$aria_identity_download_fd" 2>/dev/null)')
final_stat = identity.index('aria_proc_stat "$aria_identity_pid"', second_stat + 1)
final_cmdline_check = identity.index('aria_process_cmdline_matches "$aria_identity_pid"', cmdline_check + 1)
final_cmdline_stable = identity.index('[ "$aria_identity_cmdline_hex" = "$aria_identity_initial_cmdline_hex" ] || return 2')
assert first_stat < exe_stat < config_fd_stat < download_fd_stat < cmdline_check < second_stat < start_match_pos < final_exe_pos < final_inode_match < final_config_fd < final_download_fd < final_cmdline_check < final_cmdline_stable < final_stat < required_match
assert "aria_process_exe_identity_matches()" in source
assert "CONFIG_READLINK=y" in busybox_config
assert "CONFIG_FEATURE_READLINK_FOLLOW=y" in busybox_config
assert "CONFIG_HEXDUMP=y" in busybox_config
assert "# CONFIG_OD is not set" in busybox_config

cmdline_start = source.index("aria_process_cmdline_matches()")
cmdline_end = source.index("aria_process_identity_matches()", cmdline_start)
cmdline_reader = source[cmdline_start:cmdline_end]
assert 'aria_cmdline_dump=$(hexdump -v -e \'1/1 "%02x"\' "$aria_cmdline_path" 2>/dev/null)' in cmdline_reader
assert "od -A n -v -t x1" not in cmdline_reader
assert "argv element is NUL-delimited in the hexdump string" in source
assert "hexdump()" in test
assert "Aria2 process identity uses firmware-enabled hexdump applet: PASS" in test
assert "Aria2 zero process start-time fails closed without signalling: PASS" in test
assert 'aria_exe_identity_path=$(readlink "$aria_exe_identity_root/$aria_exe_identity_pid/exe" 2>/dev/null)' in source
assert "2=unreadable procfs or changed PID generation, 3=definite nonmatching image" in source
assert "return 3" in identity
assert '[ "$aria_stat_start_time" = "$aria_identity_initial_start_time" ] || return 2' in identity
assert 'case "$aria_stat_start_time" in *[!0]*) ;; *) return 2 ;; esac' in proc_stat
assert "aria_process_candidates=" in process_scan
assert 'for aria_scan_entry in $aria_process_candidates; do' in process_scan
assert 'aria_process_identity_matches "$aria_scan_pid" "$aria_scan_start"' in process_scan
assert 'case "$aria_scan_status" in' in process_scan
assert "1|3)" in process_scan
assert '[ -d "$aria_scan_dir" ] || continue' in process_scan
assert 'aria_expected_exe_after=$(stat -L -c \'%d:%i\' "$SVC_PATH" 2>/dev/null)' in process_scan
assert 'aria_expected_exe_path_after=$(readlink -f "$SVC_PATH" 2>/dev/null)' in process_scan
assert 'aria_process_pids=$aria_scan_verified_pids' in process_scan
assert process_scan.index('aria_process_pids=$aria_scan_verified_pids') > process_scan.index('for aria_scan_entry in $aria_process_candidates; do')
# A complete scan with no managed candidate is ABSENT even before storage is
# published; only a live candidate requires the managed config/download roots.
exe_recheck = process_scan.index('aria_expected_exe_after=$(stat -L -c')
exe_path_recheck = process_scan.index('aria_expected_exe_path_after=$(readlink -f')
empty_inventory = process_scan.index('[ -n "$aria_scan_verified_pids" ] || return 1')
config_recheck = process_scan.index('aria_process_config_dir_identity || return 2')
download_recheck = process_scan.index('aria_process_download_dir_identity || return 2')
assert exe_recheck < empty_inventory < config_recheck < download_recheck
assert exe_path_recheck < empty_inventory
assert "TEST_FULL_SCAN_REUSE_ON_STAT=1" in test
assert "TEST_FULL_SCAN_NONMATCH_ON_STAT=1" in test
reset_state = test.split("reset_state() {", 1)[1].split("\n}", 1)[0]
assert "export TEST_EXE_REUSE_ON_STAT TEST_FULL_SCAN_REUSE_ON_STAT TEST_FULL_SCAN_NONMATCH_ON_STAT" in reset_state
assert "Aria2 late unrelated PID reuse is skipped while remaining verified daemon is signalled: PASS" in test
assert '[ "$aria_process_pids" = "124:9302" ]' in test
assert "Aria2 full procfs scan revalidates original PID generations: PASS" in test
assert '[ "$aria_exe_identity_path" = "$aria_expected_exe_path (deleted)" ] && return 0' in source
assert 'aria_expected_exe_path=$(readlink -f "$SVC_PATH" 2>/dev/null)' in source
assert 'case "$aria_stat_comm" in' in identity
assert '[ "$aria_stat_comm" = "aria2c" ]' in identity
status_start = source.index("aria_status()")
status_end = source.index("\n}\n\naria_wait_started", status_start)
status_body = source[status_start:status_end]
assert "if aria_process_state; then" in status_body
assert "1) return 1 ;;" in status_body
assert "*) return 2 ;;" in status_body
assert 'status)\n\taria_status\n\taria_lifecycle_action_status=$?\n\t;;' in source
assert "aria_expected_config_dir_identity_initial=" in process_scan
assert "if aria_process_config_dir_identity; then" in process_scan
assert "Aria2 status proves absence before managed storage publication: PASS" in test
assert "status did not report the exact managed daemon as RUNNING" in test
assert "status did not preserve UNKNOWN for an unreadable config fd" in test
assert "command -v stat" not in source
assert "aria_process_config_dir_identity()" in source
assert 'aria_identity_config_fd="$aria_identity_dir/fd/7"' in source
assert 'aria_actual_config_dir_identity=$(stat -L -c \'%d:%i\' "$aria_identity_config_fd" 2>/dev/null)' in source
assert '[ "$aria_actual_config_dir_identity" = "$aria_expected_config_dir_identity" ] || return 3' in source
assert '[ "$aria_identity_final_config_dir_identity" = "$aria_actual_config_dir_identity" ] || return 3' in source
assert 'aria_process_config_dir_identity || return 2' in source
assert '[ "$aria_expected_config_dir_identity" = "$aria_expected_config_dir_identity_initial" ] || return 2' in source
assert '--conf-path=/proc/self/fd/3' in source
assert '--save-session=/proc/self/fd/7/incomplete.lst' in source
assert 'config_dir=${5:-$TEST_CONFIG_DIR}' in test
assert 'fd/7' in test
assert "Aria2 excludes same-binary instances on another config directory: PASS" in test
assert "Aria2 unreadable config fd fails closed: PASS" in test
assert "aria_process_cmdline_matches()" in source
assert "aria_cmdline_count_option_prefix()" in source
assert 'aria_cmdline_count_option_prefix "2d2d646972"' in cmdline_reader
assert 'aria_cmdline_count_option_prefix "2d64"' in cmdline_reader
assert '[ "$aria_cmdline_dir_count" -eq 1 ] || return 3' in cmdline_reader
assert 'aria_cmdline_count_option_prefix "2d2d636f6e662d70617468"' in cmdline_reader
assert '[ "$aria_cmdline_option_count" -eq 1 ] || return 3' in cmdline_reader
assert "Aria2 rejects duplicate path/config command-line overrides: PASS" in test
assert "long-dir" in test and "short-dir" in test and "config-path" in test
assert 'aria_cmdline_root="${ARIA_PROC_ROOT:-/proc}"' in source
assert '*"002d2d636f6e662d706174683d2f70726f632f73656c662f66642f3300"*' in source
assert '*"002d2d736176652d73657373696f6e3d2f70726f632f73656c662f66642f372f696e636f6d706c6574652e6c737400"*' in source
assert 'aria_cmdline_count_option_prefix "2d2d6468742d66696c652d70617468"' in cmdline_reader
option_counter_start = source.index("aria_cmdline_count_option_prefix()")
option_counter_end = source.index("# Verify the daemon's fixed launch contract", option_counter_start)
option_counter = source[option_counter_start:option_counter_end]
assert 'aria_cmdline_option_byte=${aria_cmdline_option_rest%"${aria_cmdline_option_rest#??}"}' in option_counter
assert 'aria_cmdline_option_rest=${aria_cmdline_option_rest#??}' in option_counter
assert 'if [ "$aria_cmdline_option_byte" = "00" ]; then' in option_counter
assert 'aria_cmdline_dht_path_count=$aria_cmdline_option_count' in cmdline_reader
assert 'aria_cmdline_count_option_prefix "2d2d6468742d66696c652d7061746836"' in cmdline_reader
assert '[ "$aria_cmdline_dht_path_count" -eq 2 ] || return 3' in cmdline_reader
assert '*"002d2d6468742d66696c652d706174683d2f70726f632f73656c662f66642f372f2e2f2e63616368652f61726961322f6468742e64617400"*' in source
assert '*"002d2d6468742d66696c652d70617468363d2f70726f632f73656c662f66642f372f2e2f2e63616368652f61726961322f646874362e64617400"*' in source
assert '"--dht-file-path=/proc/self/fd/7/./.cache/aria2/dht.dat"' in storage_start_test
assert '"--dht-file-path6=/proc/self/fd/7/./.cache/aria2/dht6.dat"' in storage_start_test
assert 'aria_cmdline_count_option_prefix "2d2d6468742d66696c652d70617468"' in test
assert '[ "$aria_cmdline_option_count" -eq 2 ]' in test
assert "Aria2 byte-aligned option counter counts both DHT argv entries: PASS" in test
assert "Aria2 rejects missing or redirected DHT state path arguments: PASS" in test
assert "Aria2 excludes same-binary/config instances with different launch arguments: PASS" in test
assert "Aria2 unreadable cmdline fails closed: PASS" in test
assert "command() { return 127; }" in test
assert "process inventory required optional command builtin" in test
assert "TEST_EXE_REUSE_ON_STAT=1" in test
assert "TEST_EXE_IDENTITY_MODE=deleted" in test
assert "TEST_EXE_LINK_MODE=deleted" in test
assert "Aria2 exact deleted-executable identity prevents duplicate start and permits targeted stop: PASS" in test
assert "TEST_EXE_LINK_MODE=other-deleted" in test
assert "Aria2 rejects unrelated deleted executable paths without signalling: PASS" in test
assert "TEST_EXE_IDENTITY_MODE=changed-after-first" in test
assert "TEST_EXE_IDENTITY_MODE=live" in reset_state
assert "TEST_EXE_LINK_MODE=live" in reset_state
assert ': > "$TEST_EXE_STAT_READS"' in reset_state
assert "Aria2 revalidates executable inode after start-time check to reject execve races: PASS" in test
assert "aria_signal_identity HUP 123 9101" in test
assert "exec-time PID generation change did not fail closed" in test
assert "PID generation change should be UNKNOWN" in test
assert "[ ! -s \"$EVENTS\" ]" in test
assert "revalidates start_time after executable lookup" in test

start_pos = source.index("func_start()")
stop_pos = source.index("\nfunc_stop()", start_pos)
start_body = source[start_pos:stop_pos]
wait_pos = start_body.index("if aria_wait_started; then")
readiness_status_pos = start_body.index("aria_readiness_status=$?", wait_pos)
rollback_call_pos = start_body.index('aria_start_rollback "$aria_readiness_status"', readiness_status_pos)
assert wait_pos < readiness_status_pos < rollback_call_pos
assert 'if ! aria_wait_started' not in start_body

settings_clear_pos = source.index("aria_clear_start_settings()")
settings_prepare_pos = source.index("aria_prepare_start_settings()")
settings_clear_end = source.index("\n}\n\naria_prepare_start_settings()", settings_clear_pos)
settings_prepare_end = source.index("\n}\n\n# A detached launcher", settings_prepare_pos)
settings_clear_body = source[settings_clear_pos:settings_clear_end]
settings_prepare_body = source[settings_prepare_pos:settings_prepare_end]
assert "aria_start_settings_ready=0" in settings_clear_body
assert all(f"{name}=" in settings_clear_body for name in ("aria_pport", "aria_rport", "aria_http_proto"))
assert settings_prepare_body.index("aria_clear_start_settings") < settings_prepare_body.index("aria_read_start_settings") < settings_prepare_body.index("aria_start_settings_ready=1")
start_guard = 'if [ "${aria_start_settings_ready:-0}" != 1 ]; then'
assert start_guard in start_body
assert start_body.index(start_guard) < start_body.index("if aria_read_start_settings; then")
restart_pos = source.index("func_restart()")
restart_end = source.index("\n}\n", restart_pos)
restart_body = source[restart_pos:restart_end]
executable_start = source.index("aria_require_executable()")
executable_end = source.index("\n}\n", executable_start)
executable_body = source[executable_start:executable_end]
assert '[ -f "$SVC_PATH" ] && [ -x "$SVC_PATH" ]' in executable_body
assert "return 127" in executable_body
assert restart_body.index("aria_require_executable") < restart_body.index("aria_prepare_start_settings") < restart_body.index("if func_stop; then") < restart_body.index("if func_start; then")
assert start_body.index("aria_require_executable") < start_body.index('if [ "${aria_start_settings_ready:-0}" != 1 ]; then')
assert "aria_clear_start_settings" in restart_body
assert 'return "$aria_restart_prepare_status"' in restart_body
assert 'return "$aria_restart_stop_status"' in restart_body
dispatch_case = source.index('restart)\n\tfunc_restart\n', source.index('case "$1" in', restart_pos))
assert dispatch_case >= 0
assert "Aria2 restart preflights checked NVRAM before stopping and reuses one snapshot: PASS" in nvram_test
assert "check_restart_failure aria_pport 51" in nvram_test
assert "check_restart_failure aria_rport 52" in nvram_test
assert "check_restart_failure http_proto 53" in nvram_test
assert 'check_restart_executable_failure "$TMP_DIR/missing/aria2c"' in nvram_test
assert 'check_restart_executable_failure "$TMP_DIR/non-executable-aria2c"' in nvram_test
assert "missing executable reached storage mutation" in nvram_test
assert "restart stopped or launched daemon after executable preflight failed" in nvram_test
assert "restart called stop/start after" in nvram_test
assert workflow.count('"trunk/user/aria2/tests/aria2_nvram_read_fail_closed.sh"') == 2
assert "sh -n trunk/user/aria2/tests/aria2_nvram_read_fail_closed.sh" in workflow
assert "sh trunk/user/aria2/tests/aria2_nvram_read_fail_closed.sh" in workflow
rollback_pos = source.index("aria_start_rollback()")
rollback_end = source.index("\n}\n\nfunc_start()", rollback_pos)
rollback_body = source[rollback_pos:rollback_end]
assert rollback_body.count("if func_stop; then") == 2
assert 'while [ "$aria_rollback_attempt" -lt 3 ]' in rollback_body
assert "if sleep 1; then" in rollback_body
assert "if aria_process_state; then" in rollback_body
assert "aria_rollback_grace_unknown" in rollback_body
assert "UNKNOWN is sticky" in rollback_body
assert "Startup rollback confirmed daemon absence after grace window" in rollback_body
assert "Startup rollback could not confirm daemon absence" in rollback_body
assert 'return "$aria_rollback_primary_status"' in rollback_body
launch_command_at = start_body.index('if "$ARIA_FILE_OPS"')
launch_failure_at = start_body.index("aria_launch_status=$?", launch_command_at)
launch_rollback_at = start_body.index('aria_start_rollback "$aria_launch_status"', launch_failure_at)
launch_return_at = start_body.index('return "$aria_launch_status"', launch_rollback_at)
assert launch_command_at < launch_failure_at < launch_rollback_at < launch_return_at
assert "Aria2 detached-start rollback stops late children and fails closed on unknown inventory: PASS" in test

# C storage management must query and stop only the strict shell identity.
aria_presence_start = storage.index("int is_aria_run(void)")
aria_stop_start = storage.index("static int stop_aria_locked(void)", aria_presence_start)
aria_presence = storage[aria_presence_start:aria_stop_start]
assert 'command_status = eval("/usr/bin/aria.sh", "status");' in aria_presence
assert "storage_daemon_presence" not in aria_presence
assert "\nstatic int\nstatic int\nrun_aria_with_enable_state" not in storage
assert "\nstatic int\nrun_aria_with_enable_state" in storage
aria_stop_end = storage.index("\nint\nstop_aria(void)", aria_stop_start)
aria_stop = storage[aria_stop_start:aria_stop_end]
assert 'command_status = eval("/usr/bin/aria.sh", "stop");' in aria_stop
assert "kill_services(" not in aria_stop
assert "svcs" not in aria_stop
aria_run_start = storage.index("static int\nrun_aria_with_enable_state", aria_stop_end)
aria_run_end = storage.index("\nstatic int\nrun_aria_with_start_state", aria_run_start)
aria_run = storage[aria_run_start:aria_run_end]
assert aria_run.index("storage_daemon_binary_support_status(") < aria_run.index("process_state = is_aria_run();")

required_paths = (
    ".github/workflows/aria2-process-identity.yml",
    "scripts/check_aria2_process_identity.py",
    "trunk/user/aria2/aria.sh",
    "trunk/user/aria2/tests/aria2_process_identity.sh",
    "trunk/user/aria2/tests/aria2_nvram_read_fail_closed.sh",
    "trunk/user/rc/src/services_stor.c",
    "trunk/user/scripts/files/sbin/optware_lifecycle_lock.sh",
    "trunk/user/scripts/tests/optware_lifecycle_lock.sh",
)
push_paths = workflow.split("  push:\n    paths:\n", 1)[1].split("\n  pull_request:", 1)[0]
pull_request_paths = workflow.split("  pull_request:\n    paths:\n", 1)[1].split("\n\npermissions:", 1)[0]
for path in required_paths:
    path_entry = f'"{path}"'
    assert push_paths.count(path_entry) == 1, f"push path filter must contain {path} exactly once"
    assert pull_request_paths.count(path_entry) == 1, f"pull_request path filter must contain {path} exactly once"

# The package daemon controller shares the Optware mount/eject lock.
# Busy/unknown is deliberately status 2, not "confirmed absent" (1).
assert "optware_lifecycle_lock_enter_daemon_service" in source
assert "optware_lifecycle_lock_leave_daemon_service" in source
assert "optware_lifecycle_lock_try_acquire" in lifecycle_helper
assert "S??aria2|S??transmission|K95aria2|K95transmission" in lifecycle_helper
aria_daemon_launch_at = source.index('-- start-stop-daemon "$@"')
aria_daemon_launch_end = source.index("; then", aria_daemon_launch_at)
assert "0<&-" in source[aria_daemon_launch_at:aria_daemon_launch_end]
assert "9>&-" not in source[aria_daemon_launch_at:aria_daemon_launch_end]
aria_lock_at = source.index('if ! optware_lifecycle_lock_enter_daemon_service "$aria_lifecycle_lock_file"; then')
aria_dispatch_at = source.index('case "$1" in', aria_lock_at)
assert aria_lock_at < aria_dispatch_at
assert "aria_lifecycle_action_status=2" in source or 'exit 2' in source[aria_lock_at - 150:aria_dispatch_at]
assert "func_stop || exit 1" not in source
assert "optware_lifecycle_lock_leave_daemon_service" in source
assert "K95aria2" in lifecycle_test and "K95transmission" in lifecycle_test
assert "service controller blocked or bypassed the startup lifecycle lock" in lifecycle_test


assert "aria_process_download_dir_identity()" in source
assert 'aria_identity_download_fd="$aria_identity_dir/fd/9"' in identity
assert '[ "$aria_actual_download_dir_identity" = "$aria_expected_download_dir_identity" ] || return 3' in identity
assert "aria_identity_final_download_dir_identity=$(stat -L -c '%d:%i' \"$aria_identity_download_fd\" 2>/dev/null)" in identity
assert '[ "$aria_identity_final_download_dir_identity" = "$aria_actual_download_dir_identity" ] || return 2' in identity
assert "descriptor that changes after the initial match is an unstable observation" in identity
assert "Aria2 process status preserves UNKNOWN after download-fd reassignment: PASS" in test
assert "Aria2 stop fails closed on download-fd reassignment without signalling: PASS" in test

assert "aria_expected_download_dir_identity_initial" in process_scan
assert "aria_process_download_dir_identity || return 2" in process_scan
assert 'ln -s "$download_dir" "$TEST_PROC_ROOT/$pid/fd/9"' in test
assert "Aria2 excludes same-binary instance on another download directory: PASS" in test
assert "Aria2 unreadable download fd fails closed: PASS" in test
assert "Aria2 process status preserves UNKNOWN after download-fd reassignment: PASS" in test
assert "Aria2 stop fails closed on download-fd reassignment without signalling: PASS" in test
assert "Aria2 status identity derives the preferred removable-volume Downloads directory: PASS" in test
assert "Aria2 status rejects a non-selected removable-volume download directory: PASS" in test
assert 'aria_identity_media_root="${ARIA_MEDIA_ROOT:-/media}"' in source

print("Aria2 executable/PID-reuse source contract: PASS")
