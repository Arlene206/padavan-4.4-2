#!/usr/bin/env python3
"""Source-contract checks for Transmission's PID reuse race guard."""

from pathlib import Path

root = Path(__file__).resolve().parents[1]
source = (root / "trunk/user/transmission/transmission.sh").read_text(encoding="utf-8")
test = (root / "trunk/user/transmission/tests/stop_pid_snapshot.sh").read_text(
    encoding="utf-8"
)
reload_test = (root / "trunk/user/transmission/tests/reload_status.sh").read_text(
    encoding="utf-8"
)
workflow = (root / ".github/workflows/transmission-process-identity.yml").read_text(
    encoding="utf-8"
)
lifecycle_helper = (root / "trunk/user/scripts/files/sbin/optware_lifecycle_lock.sh").read_text(encoding="utf-8")
lifecycle_test = (root / "trunk/user/scripts/tests/optware_lifecycle_lock.sh").read_text(encoding="utf-8")

start = source.index("transmission_process_identity_matches()")
end = source.index("\n}\n\ntransmission_process_state_once", start)
identity = source[start:end]
proc_stat_start = source.index("transmission_proc_stat()")
proc_stat_end = source.index("# Resolve the currently managed config directory", proc_stat_start)
proc_stat = source[proc_stat_start:proc_stat_end]
first_stat = identity.index('transmission_proc_stat "$transmission_identity_pid"')
exe_stat = identity.index(
    'transmission_actual_exe=$(stat -L -c \'%d:%i\' "$transmission_identity_dir/exe"'
)
second_stat = identity.index(
    'transmission_proc_stat "$transmission_identity_pid"', first_stat + 1
)
start_match = identity.index(
    '[ "$transmission_stat_start_time" = "$transmission_identity_initial_start_time" ]'
)
required_match = identity.index(
    '[ "$transmission_stat_start_time" != "$transmission_identity_required_start" ]'
)
config_fd_stat = identity.index('transmission_actual_config_dir_identity=$(stat -L -c \'%d:%i\' "$transmission_identity_config_fd"')
start_match_pos = identity.index('[ "$transmission_stat_start_time" = "$transmission_identity_initial_start_time" ]')
final_exe = identity.index('transmission_identity_final_exe=$(stat -L -c \'%d:%i\' "$transmission_identity_dir/exe"')
final_config_fd = identity.index('transmission_identity_final_config_dir_identity=$(stat -L -c \'%d:%i\' "$transmission_identity_config_fd"')
final_stat = identity.index('transmission_proc_stat "$transmission_identity_pid"', second_stat + 1)
cmdline_check = identity.index('transmission_process_cmdline_matches "$transmission_identity_pid"')
final_cmdline_check = identity.index('transmission_process_cmdline_matches "$transmission_identity_pid"', cmdline_check + 1)
final_cmdline_stable = identity.index('[ "$transmission_identity_cmdline_hex" = "$transmission_identity_initial_cmdline_hex" ] || return 2')
assert first_stat < exe_stat < config_fd_stat < cmdline_check < second_stat < start_match_pos < final_exe < final_config_fd < final_cmdline_check < final_cmdline_stable < final_stat < required_match
assert 'case "$transmission_stat_comm" in' in identity
assert "transmission-da|transmission-daemon" in identity
assert "return 3" in identity
assert '[ "$transmission_stat_start_time" = "$transmission_identity_initial_start_time" ] || return 2' in identity
assert 'case "$transmission_stat_start_time" in *[!0]*) ;; *) return 2 ;; esac' in proc_stat
assert ' [ "$transmission_stat_start_time" != "$transmission_identity_required_start" ]; then\n\t\treturn 2' in identity
assert "command -v stat" not in source
assert 'DIR_CFG="/proc/self/fd/5/."' in source
assert '-g "$DIR_CFG"' in source
assert '-x "$DIR_CFG/transmission.pid"' in source
assert "transmission_process_config_dir_identity()" in source
assert 'stat -L -c \'%d:%i\' "$transmission_identity_config_fd"' in source
assert '[ "$transmission_actual_config_dir_identity" = "$transmission_expected_config_dir_identity" ] || return 3' in source
assert '[ "$transmission_identity_final_config_dir_identity" = "$transmission_actual_config_dir_identity" ] || return 3' in source
assert 'transmission_process_config_dir_identity || return 2' in source
assert '[ "$transmission_expected_config_dir_identity" = "$transmission_expected_config_dir_identity_initial" ] || return 2' in source
assert 'config_dir=${5:-$TEST_CONFIG_DIR}' in test
assert 'fd/5' in test
assert "Transmission excludes same-binary instances on another config directory: PASS" in test
assert "Transmission unreadable config fd fails closed: PASS" in test
assert "Transmission zero process start-time fails closed without signalling: PASS" in test
assert "transmission_process_cmdline_matches()" in source
assert "transmission_cmdline_count_option_prefix()" in source
assert 'transmission_cmdline_count_option_prefix "2d67"' in source
assert 'transmission_cmdline_count_option_prefix "2d2d636f6e6669672d646972"' in source
assert '[ "$transmission_config_option_count" -eq 1 ] || return 3' in source
assert 'transmission_cmdline_count_option_prefix "2d77"' in source
assert 'transmission_cmdline_count_option_prefix "2d2d646f776e6c6f61642d646972"' in source
assert 'transmission_cmdline_count_option_prefix "2d2d696e636f6d706c6574652d646972"' in source
assert "Transmission rejects duplicate identity and storage path option overrides: PASS" in test
assert "earlier-config-dir" in test and "long-download-dir" in test
assert '"002d6700' in source and '2f70726f632f73656c662f66642f352f2e00' in source
assert '"002d6500' in source and '2f70726f632f73656c662f66642f3300' in source
assert '"002d7800' in source and '2f70726f632f73656c662f66642f352f2e2f7472616e736d697373696f6e2e70696400' in source
assert "Transmission excludes same-binary/config instances with different launch arguments: PASS" in test
assert "Transmission unreadable cmdline fails closed: PASS" in test
assert "command() { return 127; }" in test
assert "process inventory required optional command builtin" in test
assert "TEST_EXE_REUSE_ON_STAT=1" in test
assert "transmission_signal_identity HUP 123 7101" in test
assert "exec-time PID generation change did not fail closed" in test
assert "PID generation change should be UNKNOWN" in test
assert "stale generation did not fail closed at the signal boundary" in test
assert "replacement Transmission process received a signal" in test
assert 'transmission_signal_identity HUP 123 3999' in reload_test
assert "live replacement PID generation was accepted for reload" in reload_test
assert "live PID generation mismatch should be UNKNOWN" in reload_test
assert '[ "$stale_identity_status" -eq 2 ]' in reload_test
assert 'reload signalled a PID whose start time changed' in reload_test
assert 'DIR_LINK="$TMP_DIR/storage"' in reload_test
assert 'config_dir=${5:-$TEST_CONFIG_DIR}' in reload_test
assert 'ln -s "$config_dir" "$TEST_PROC_ROOT/$pid/fd/5"' in reload_test
assert 'printf \'%s\\000\' "$TEST_BIN" \\' in reload_test
assert '-g /proc/self/fd/5/. -P 9091 -p 9092 \\' in reload_test
assert '-e /proc/self/fd/3 -x /proc/self/fd/5/./transmission.pid \\' in reload_test
assert '> "$TEST_PROC_ROOT/$pid/cmdline"' in reload_test
assert "Transmission reload excludes same-binary processes using another config directory: PASS" in reload_test
state_start = source.index("transmission_process_state_once()")
state_end = source.index("\n}\n\ntransmission_process_state()", state_start)
process_scan = source[state_start:state_end]
candidate_append = process_scan.index('transmission_process_candidates="${transmission_process_candidates}${transmission_process_candidates:+ }$transmission_proc_pid:$transmission_identity_start_time"')
post_scan = process_scan.index("for transmission_scan_entry in $transmission_process_candidates; do")
generation_check = process_scan.index('transmission_process_identity_matches "$transmission_scan_pid" "$transmission_scan_start"', post_scan)
vanished_check = process_scan.index('[ -d "$transmission_scan_dir" ] || continue', generation_check)
binary_recheck = process_scan.index('transmission_expected_exe_after=$(stat -L -c \'%d:%i\' "$SVC_PATH" 2>/dev/null)')
publish_snapshot = process_scan.index('transmission_process_pids=$transmission_scan_verified_pids')
assert candidate_append < post_scan < generation_check < binary_recheck < publish_snapshot
scan_failure_status = process_scan.index("transmission_scan_identity_status=$?", generation_check)
scan_failure_case = process_scan.index('case "$transmission_scan_identity_status" in', scan_failure_status)
assert generation_check < scan_failure_status < scan_failure_case < binary_recheck
assert "1|3)" in process_scan and '[ -d "$transmission_scan_dir" ] || continue' in process_scan
assert "TEST_FULL_SCAN_REUSE_ON_STAT=1" in test
assert '"$TRANSMISSION_PROC_ROOT/124/exe"' in test
assert "Transmission full procfs scan revalidates original PID generations: PASS" in test
assert "TEST_FULL_SCAN_NONMATCH_ON_STAT=1" in test
assert "Transmission late unrelated PID reuse is skipped while remaining verified daemon is signalled: PASS" in test
assert '[ "$transmission_process_pids" = "124:7202" ]' in test
assert 'late scan signalled a recycled PID or missed the valid daemon' in test
assert '[ -z "$transmission_process_pids" ]' in test

start_pos = source.index("func_start()")
stop_pos = source.index("\nfunc_restart()", start_pos)
start_body = source[start_pos:stop_pos]
executable_helper_pos = source.index("transmission_require_executable()")
executable_helper_end = source.index("return 127", executable_helper_pos)
executable_helper = source[executable_helper_pos:executable_helper_end]
assert '[ -f "$SVC_PATH" ] && [ -x "$SVC_PATH" ]' in executable_helper

restart_pos = source.index("func_restart()")
restart_stop_pos = source.index("if func_stop; then", restart_pos)
restart_start_pos = source.index("if func_start; then", restart_stop_pos)
assert restart_pos < restart_stop_pos < restart_start_pos

restart_case_pos = source.rindex("restart)")
restart_case_end = source.index(";;", restart_case_pos)
restart_case = source[restart_case_pos:restart_case_end]
assert "func_restart" in restart_case and "transmission_lifecycle_action_status=$?" in restart_case
assert "func_stop" not in restart_case

assert "Transmission restart preserves the live daemon when replacement executable is unavailable: PASS" in test
assert "Transmission direct start rejects non-executable image before storage mutation: PASS" in test
wait_pos = start_body.index("if transmission_wait_started; then")
readiness_status_pos = start_body.index("transmission_readiness_status=$?", wait_pos)
rollback_call_pos = start_body.index(
    'transmission_start_rollback "$transmission_readiness_status"',
    readiness_status_pos,
)
assert wait_pos < readiness_status_pos < rollback_call_pos
assert "if ! transmission_wait_started" not in start_body
rollback_pos = source.index("transmission_start_rollback()")
rollback_end = source.index("\n}\n\nfunc_start()", rollback_pos)
rollback_body = source[rollback_pos:rollback_end]
assert rollback_body.count("if func_stop; then") == 2
assert 'while [ "$transmission_rollback_attempt" -lt 3 ]' in rollback_body
assert "if sleep 1; then" in rollback_body
assert "if transmission_process_state; then" in rollback_body
assert "transmission_rollback_grace_unknown" in rollback_body
assert "UNKNOWN is sticky" in rollback_body
assert "Startup rollback confirmed daemon absence after grace window" in rollback_body
assert "Startup rollback could not confirm daemon absence" in rollback_body
assert 'return "$transmission_rollback_primary_status"' in rollback_body
launch_command_at = start_body.index('if "$TRANSMISSION_FILE_OPS" exec-leaf')
launch_failure_at = start_body.index("transmission_launch_status=$?", launch_command_at)
launch_rollback_at = start_body.index('transmission_start_rollback "$transmission_launch_status"', launch_failure_at)
launch_return_at = start_body.index('return "$transmission_launch_status"', launch_rollback_at)
assert launch_command_at < launch_failure_at < launch_rollback_at < launch_return_at
assert "Transmission detached-start rollback stops late children and fails closed on unknown inventory: PASS" in test

for path in (
    ".github/workflows/transmission-process-identity.yml",
    "scripts/check_transmission_process_identity.py",
    "trunk/user/transmission/transmission.sh",
    "trunk/user/transmission/tests/stop_pid_snapshot.sh",
    "trunk/user/transmission/tests/reload_status.sh",
    "trunk/user/scripts/files/sbin/optware_lifecycle_lock.sh",
    "trunk/user/scripts/tests/optware_lifecycle_lock.sh",
):
    assert workflow.count(f'"{path}"') == 2, f"missing push/PR path filter: {path}"

# Transmission's status/start/stop/reload/restart operations share the
# same try-lock semantics as Optware unmount and its K95 parent.
assert "optware_lifecycle_lock_enter_daemon_service" in source
assert "optware_lifecycle_lock_leave_daemon_service" in source
assert "optware_lifecycle_lock_try_acquire" in lifecycle_helper
assert "S??aria2|S??transmission|K95aria2|K95transmission" in lifecycle_helper
trans_daemon_launch_at = source.index("start-stop-daemon -S")
trans_daemon_launch_end = source.index("; then", trans_daemon_launch_at)
assert "0<&-" in source[trans_daemon_launch_at:trans_daemon_launch_end]
assert "9>&-" not in source[trans_daemon_launch_at:trans_daemon_launch_end]
trans_lock_at = source.index('if ! optware_lifecycle_lock_enter_daemon_service "$transmission_lifecycle_lock_file"; then')
trans_dispatch_at = source.index('case "$1" in', trans_lock_at)
assert trans_lock_at < trans_dispatch_at
assert 'exit 2' in source[trans_lock_at - 160:trans_dispatch_at]
assert "func_stop || exit 1" not in source
assert "optware_lifecycle_lock_leave_daemon_service" in source
assert "K95aria2" in lifecycle_test and "K95transmission" in lifecycle_test

print("Transmission executable/PID-reuse source contract: PASS")

# Keep the reload-status regression connected to the dedicated identity workflow.
from pathlib import Path as _TransmissionWorkflowPath
_transmission_identity_workflow = (_TransmissionWorkflowPath(__file__).resolve().parents[1] / ".github/workflows/transmission-process-identity.yml").read_text(encoding="utf-8")
if "Exercise Transmission reload status propagation" not in _transmission_identity_workflow or "run: sh trunk/user/transmission/tests/reload_status.sh" not in _transmission_identity_workflow:
    raise SystemExit("Transmission reload status propagation regression must run in its identity workflow")



# The C storage manager must consume the same strict identity contract as the
# Transmission shell controller; generic process-name inventory does not
# validate the pinned config-directory inode and complete launch argv.
_storage_source = (root / "trunk/user/rc/src/services_stor.c").read_text(encoding="utf-8")


def _storage_function(signature: str) -> str:
    start = _storage_source.index(signature)
    opening = _storage_source.index("{", start)
    depth = 0
    for index in range(opening, len(_storage_source)):
        if _storage_source[index] == "{":
            depth += 1
        elif _storage_source[index] == "}":
            depth -= 1
            if depth == 0:
                return _storage_source[opening + 1:index]
    raise AssertionError("unterminated C function: " + signature)


_torrent_state = "".join(_storage_function("int is_torrent_run(void)").split())
assert 'command_status=eval("/usr/bin/transmission.sh","status");' in _torrent_state
assert "switch(command_status)" in _torrent_state
assert "case0:" in _torrent_state and "case1:" in _torrent_state and "default:" in _torrent_state
assert "returnPROCESS_PRESENCE_RUNNING;" in _torrent_state
assert "returnPROCESS_PRESENCE_ABSENT;" in _torrent_state
assert "returnPROCESS_PRESENCE_UNKNOWN;" in _torrent_state
assert "command_errno>0?command_errno:EIO" in _torrent_state

_torrent_stop = "".join(_storage_function("static int stop_torrent_locked(void)").split())
assert 'command_status=eval("/usr/bin/transmission.sh","stop");' in _torrent_stop
assert "kill_services(" not in _torrent_stop
assert "process_state=is_torrent_run();" in _torrent_stop
assert "process_state==PROCESS_PRESENCE_ABSENT" in _torrent_stop
assert "process_state!=PROCESS_PRESENCE_RUNNING" in _torrent_stop
assert "storage_service_stop_complete(command_status,final_state)" in _torrent_stop
assert "storage_service_stop_failure_errno(command_status,command_errno,final_state,probe_errno)" in _torrent_stop

_torrent_start = "".join(_storage_function("run_torrent_with_enable_state(int *started, int service_enabled)").split())
_support_check = _torrent_start.index("storage_daemon_binary_support_status(")
_no_binary = _torrent_start.index("if(!binary_supported)")
_process_check = _torrent_start.index("process_state=is_torrent_run();")
assert _support_check < _no_binary < _process_check
assert "startupskippedbecauseprocessidentityisunknown" in _torrent_start
assert workflow.count('"trunk/user/rc/src/services_stor.c"') == 2
assert "func_status()" in source and 'status)\n\tfunc_status\n\ttransmission_lifecycle_action_status=$?\n\t;;' in source
assert "func_status || fail" in test
assert 'if func_status > "$TMP_DIR/spoof-status.out"' in test
assert 'if func_status > "$TMP_DIR/unreadable-config-status.out"' in test
assert 'Usage: $0 {status|start|stop|reload|restart}' in source

# Pin the Transmission archive helper invocation and serialized make dependency graph.
_transmission_makefile = (root / "trunk/user/transmission/Makefile").read_text(encoding="utf-8")
_transmission_downloader = (root / "trunk/user/transmission/download_source.sh").read_text(encoding="utf-8")
_transmission_download_test = (root / "trunk/user/transmission/tests/source_download.sh").read_text(encoding="utf-8")
assert 'sh "$(THISDIR)/download_source.sh" "$(SRC_NAME).tar.xz" "$(SRC_URL)"' in _transmission_makefile
assert "all: config_test" in _transmission_makefile.splitlines()
assert "extract_test: download_test" in _transmission_makefile.splitlines()
assert "config_test: extract_test" in _transmission_makefile.splitlines()
assert 'tar -tJf "$candidate" > "$validation_listing" 2>/dev/null' in _transmission_downloader
assert '[ -s "$validation_listing" ]' in _transmission_downloader
assert 'mv -f "$temporary_archive" "$archive"' in _transmission_downloader
assert 'sh "$FETCHER" "$ARCHIVE" "$url"' in _transmission_download_test
for _path in (
    "trunk/user/transmission/download_source.sh",
    "trunk/user/transmission/tests/source_download.sh",
):
    assert workflow.count(f'"{_path}"') == 2, f"missing push/PR path filter: {_path}"
assert "run: sh trunk/user/transmission/tests/source_download.sh" in workflow

print("Transmission C/shell identity integration contract: PASS")
