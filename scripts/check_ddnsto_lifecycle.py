#!/usr/bin/env python3
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
script_path = ROOT / "trunk/user/ddnsto/ddnsto.sh"
test_path = ROOT / "trunk/user/ddnsto/tests/ddnsto_lifecycle.sh"
makefile_path = ROOT / "trunk/user/ddnsto/Makefile"
services_path = ROOT / "trunk/user/rc/src/services.c"
rc_header_path = ROOT / "trunk/user/rc/src/rc.h"
rc_path = ROOT / "trunk/user/rc/src/rc.c"
workflow_path = ROOT / ".github/workflows/ddnsto-lifecycle.yml"
xy_workflow_path = ROOT / ".github/workflows/xy-c1-firmware-validation.yml"

script = script_path.read_text()
test = test_path.read_text()
makefile = makefile_path.read_text()
services = services_path.read_text()
rc_header = rc_header_path.read_text()
rc = rc_path.read_text()
workflow = workflow_path.read_text()

for helper_name in ('ddnsto_clear_start_config', 'ddnsto_prepare_start_config', 'ddnsto_launch_prepared'):
    helper_lines = [line for line in test.splitlines() if "'/^" + helper_name + "() {" in line]
    assert len(helper_lines) == 1 and helper_lines[0].endswith("\\") and not helper_lines[0].endswith("\\\\"), \
        f"{helper_name} sed extraction must end in exactly one POSIX continuation"
shared_makefile = (ROOT / "trunk/user/shared/Makefile").read_text()
xy_workflow = xy_workflow_path.read_text()


def require(condition: bool, message: str) -> None:
    if not condition:
        raise SystemExit(f"DDNSTO lifecycle source contract: FAIL: {message}")


def function_body(source: str, signature: str) -> str:
    match = re.search(rf"(?m)^{re.escape(signature)}[ \t]*\{{(.*?)^[ \t]*\}}", source, re.S)
    require(match is not None, f"missing function {signature}")
    return match.group(1)


state_body = function_body(script, "ddnsto_process_state()")
wait_body = function_body(script, "ddnsto_wait_stopped()")
wait_started_body = function_body(script, "ddnsto_wait_started()")
kill_body = function_body(script, "kill_z()")
signal_body = function_body(script, "ddnsto_signal_validated_processes()")
absence_body = function_body(script, "ddnsto_confirm_absent()")
start_body = function_body(script, "start_zero()")
prepare_start_body = function_body(script, "ddnsto_prepare_start_config()")
clear_start_body = function_body(script, "ddnsto_clear_start_config()")
launch_prepared_body = function_body(script, "ddnsto_launch_prepared()")
stop_body = function_body(script, "stop_zero()")
lock_path_body = function_body(script, "ddnsto_lifecycle_lock_path()")
lock_prepare_body = function_body(script, "ddnsto_lifecycle_lock_prepare()")
lock_execute_body = function_body(script, "ddnsto_lifecycle_lock_execute()")
locked_action_body = function_body(script, "ddnsto_lifecycle_locked_action()")
lock_run_body = function_body(script, "ddnsto_lifecycle_lock_run()")

require('pidof ddnsto' in state_body and 'ddnsto_pidof_status' in state_body and
        'return 2' in state_body and 'ddnsto_confirm_absent' in state_body and
        'return $?' in state_body and 'return 0' in state_body,
        "DDNSTO process inventory must distinguish RUNNING, confirmed ABSENT and UNKNOWN")
require('while [ "$ddnsto_wait" -lt 5 ]; do' in wait_body and
        'ddnsto_process_state' in wait_body and 'sleep 1' in wait_body and
        'return 2' in wait_body,
        "stop wait must use five bounded tri-state polls and preserve UNKNOWN")
require('DDNSTO_START_WAIT_ATTEMPTS=5' in script and
        'while [ "$ddnsto_start_wait" -lt "$DDNSTO_START_WAIT_ATTEMPTS" ]; do' in wait_started_body and
        'ddnsto_process_state' in wait_started_body and
        '1) ;;' in wait_started_body and '*) return 2 ;;' in wait_started_body and
        'if ! sleep 1; then' in wait_started_body and 'return 1' in wait_started_body,
        "startup must retry only confirmed ABSENT and fail closed on UNKNOWN/wait errors")
require('ddnsto_start_snapshot=$(nvram get_snapshot_checked -- ddnsto_enable ddnsto_id)' in prepare_start_body and
        'ddnsto_start_snapshot_status=$?' in prepare_start_body and
        'return "$ddnsto_start_snapshot_status"' in prepare_start_body and
        '[ -z "$ddnsto_start_id" ]' in prepare_start_body and
        'DDNSTO_START_CONFIG_READY=1' in prepare_start_body and
        'ddnsto_enable_value=' in clear_start_body and
        'ddnsto_start_id=' in clear_start_body,
        "DDNSTO executable and identity must be captured in a reusable transaction-backed preflight before teardown")
require('ddnsto_prepare_start_config || return $?' in start_body and
        'if ! kill_z; then' in start_body and
        'ddnsto_clear_start_config' in start_body and
        'ddnsto_launch_prepared' in start_body and
        start_body.index('ddnsto_prepare_start_config || return $?') <
        start_body.index('if ! kill_z; then') <
        start_body.index('ddnsto_launch_prepared'),
        "start must preflight before stopping and consume the prepared launch snapshot")
require('[ "$DDNSTO_START_CONFIG_READY" != 1 ]' in launch_prepared_body and
        '"$DDNSTO_BIN" -u "$ddnsto_start_id"' in launch_prepared_body and
        'ddnsto_wait_started' in launch_prepared_body and
        'ddnsto_clear_start_config' in launch_prepared_body,
        "prepared DDNSTO launch must require and clear the checked identity snapshot")
require("stat -L -c '%d:%i'" in state_body and
        'pl_process_start_time "$ddnsto_process_pid" ddnsto' in state_body and
        "ddnsto_process_snapshot" in state_body and
        'stat -c %u "/proc/$ddnsto_process_pid"' in state_body and
        'stat -L -c \'%d:%i\' "/proc/$ddnsto_process_pid/exe"' in state_body and
        '[ "$ddnsto_actual_exe" = "$ddnsto_expected_exe" ]' in state_body and
        '[ "$ddnsto_actual_uid" = "$ddnsto_expected_uid" ]' in state_body,
        "RUNNING must bind each candidate to the installed executable inode and service UID")
require(
        state_body.index('ddnsto_actual_start=$(pl_process_start_time') <
        state_body.index('stat -c %u "/proc/$ddnsto_process_pid"') <
        state_body.index('stat -L -c \'%d:%i\' "/proc/$ddnsto_process_pid/exe"') <
        state_body.index('ddnsto_actual_start_after=$(pl_process_start_time') <
        state_body.index('[ "$ddnsto_actual_start_after" = "$ddnsto_actual_start" ] || continue') and
        'ddnsto_actual_start_after=$(pl_process_start_time "$ddnsto_process_pid" ddnsto)' in state_body,
        "UID and executable metadata must be bracketed by matching procfs starttime snapshots")
require('ddnsto_scan_candidate_snapshot=$ddnsto_validated_snapshot' in state_body and
        'while [ "$#" -ge 2 ]; do' in state_body and
        'ddnsto_scan_start_before=$(pl_process_start_time "$ddnsto_scan_pid" ddnsto)' in state_body and
        'ddnsto_scan_exe=$(stat -L -c \'%d:%i\' "/proc/$ddnsto_scan_pid/exe" 2>/dev/null)' in state_body and
        'ddnsto_scan_exe_after=$(stat -L -c \'%d:%i\' "/proc/$ddnsto_scan_pid/exe" 2>/dev/null)' in state_body and
        '[ "$ddnsto_scan_exe_after" = "$ddnsto_scan_exe" ]' in state_body and
        '[ "$ddnsto_scan_start_after" = "$ddnsto_scan_start" ] || return 2' in state_body and
        state_body.index('ddnsto_scan_uid_after=$(stat -c %u') <
            state_body.index('ddnsto_scan_exe_after=$(stat -L') <
            state_body.index('ddnsto_scan_start_after=$(pl_process_start_time') and
        'ddnsto_process_snapshot=$ddnsto_verified_snapshot' in state_body and
        'DDNSTO exec identity change during final procfs revalidation is not signalled: PASS' in test and
        'DDNSTO full pidof inventory revalidates original PID generations: PASS' in test,
        "DDNSTO must re-read executable identity after UID revalidation and before publishing the full PID snapshot")
require('DDNSTO_PROCESS_LIFECYCLE_LIB' in absence_body and
        'pl_process_state ddnsto' in absence_body and
        '[ "$ddnsto_procfs_status" -eq 1 ]' in absence_body,
        "pidof status 1 must be confirmed ABSENT by the shared procfs scanner")
require('killall' not in script and
        'ddnsto_signal_validated_processes TERM' in kill_body and
        'ddnsto_signal_validated_processes KILL' in kill_body and
        kill_body.index('ddnsto_signal_validated_processes TERM') < kill_body.index('ddnsto_wait_stopped') < kill_body.index('ddnsto_signal_validated_processes KILL') < kill_body.rindex('ddnsto_wait_stopped') and
        'kill "-$ddnsto_signal" "$ddnsto_signal_pid"' in signal_body and
        'case " $ddnsto_process_pids " in' in signal_body and
        "ddnsto_signal_start" in signal_body and
        'case " $ddnsto_process_snapshot " in' in signal_body,
        "TERM/KILL must use fresh exact-PID snapshots in bounded TERM-before-KILL order")
require('return 1' in kill_body and 'ddnsto_process_state' in kill_body and
        'ddnsto_wait_status' in kill_body and 'TERM后进程状态未知' in kill_body and
        'if ! kill_z; then' in start_body and
        start_body.index('if ! kill_z; then') < start_body.index('ddnsto_launch_prepared'),
        "UNKNOWN must block TERM/KILL escalation and replacement daemon launch")
require('9>&- &' in launch_prepared_body and 'DDNSTO_BIN="/usr/bin/ddnsto"' in script,
        "detached daemon launch must use the fixed ROMFS binary and close the lifecycle lock FD")
require("return kill_z" in stop_body or "kill_z" in stop_body,
        "stop action must propagate kill_z status")

require("'/tmp/.ddnsto.lifecycle.lock'" in lock_path_body,
        "DDNSTO must use one stable boot-lifetime lock path")
for marker in ("stat -c '%u %a'", "stat -c '%u %a %h'", "set -C",
               '[ -L "$ddnsto_lock_file" ]', '[ "$2" != 600 ]', '[ "$3" != 1 ]'):
    require(marker in lock_prepare_body,
            f"DDNSTO lock validation omits {marker}")
for marker in ("flock -n 9", "ddnsto_wait_seconds", "exec 9>&-",
               "生命周期锁FD 9已被占用", "等待生命周期锁超时"):
    require(marker in lock_execute_body,
            f"DDNSTO lock execution omits {marker}")
require(lock_execute_body.index("flock -n 9") <
        lock_execute_body.index('"$@"') <
        lock_execute_body.rindex("exec 9>&-"),
        "DDNSTO lock must enclose the complete operation and release after it")
require("ddnsto_lifecycle_lock_prepare" in lock_run_body and
        "command -v flock" not in lock_run_body and
        "ddnsto_lifecycle_lock_execute" in lock_run_body and
        "start|stop|restart|status)" in lock_run_body,
        "all DDNSTO external lifecycle actions must use the actual flock invocation without optional ash builtins")
require('command() { return 127; }' in test and
        "status required the optional command builtin" in test and
        'flock() { return 127; }' in test and
        "missing flock status changed" in test,
        "DDNSTO ash compatibility regression must cover absent command builtin and missing flock")
status_action_body = locked_action_body.split("status)", 1)[1].split("start)", 1)[0]
require("ddnsto_process_state" in status_action_body and
        "1) return 3" in status_action_body and
        "*) return 4" in status_action_body and
        "ddnsto_read_enable_state" not in status_action_body,
        "status must return RUNNING/ABSENT/UNKNOWN without consulting NVRAM")
status_lock_body = lock_run_body.split('if [ "$ddnsto_action" = "status" ]; then', 1)[1].split("\n\tfi", 1)[0]
for marker in ("ddnsto_lifecycle_lock_path", "ddnsto_lifecycle_lock_prepare",
               "ddnsto_lifecycle_lock_execute", "ddnsto_lifecycle_locked_action status",
               "0|3|4) return", "*) return 4"):
    require(marker in status_lock_body, f"status lock wrapper omits {marker}")
require('ddnsto_lifecycle_lock_run "$1"' in script and "start|stop|restart|status)" in script,
        "public dispatcher must expose the locked status action")
require('DDNSTO_PROC_ROOT="/proc"' in script,
        "privileged process identity checks must use the fixed kernel procfs root")
for marker in ("DDNSTO status is lock-serialized",
               "direct status did not map confirmed ABSENT to exit 3",
               "locked status did not preserve UNKNOWN exit 4",
               "lock-path failure did not map to UNKNOWN exit 4"):
    require(marker in test, f"status regression omits {marker}")
require('ddnsto_start_snapshot=$(nvram get_snapshot_checked -- ddnsto_enable ddnsto_id)' in prepare_start_body and
        'ddnsto_start_snapshot_status=$?' in prepare_start_body and
        'return "$ddnsto_start_snapshot_status"' in prepare_start_body and
        'DDNSTO_START_CONFIG_READY=1' in prepare_start_body and
        'ddnsto_start_id=' in clear_start_body,
        "DDNSTO enable selector and identity must come from one status-bearing NVRAM snapshot")
require('ddnsto_decode_snapshot_field()' in script and 'base64 -d' in script and
        'ddnsto_decode_snapshot_field "$1"' in prepare_start_body and
        'ddnsto_decode_snapshot_field "$2"' in prepare_start_body and
        "-e '/^ddnsto_decode_snapshot_field() {$/,/^}/p'" in test,
        "DDNSTO snapshot fields must be imported, validated and decoded before process changes")
require('case "$ddnsto_enable_value" in' in prepare_start_body and
        "''|0|1)" in prepare_start_body and
        'DDNSTO启用选择值无效' in prepare_start_body and
        'return 22' in prepare_start_body,
        "DDNSTO start/restart must reject malformed non-empty enable selectors before process changes")
require("nvram get_checked ddnsto_id" not in script and
        "nvram get_checked ddnsto_enable" not in script and
        "ddnsto_read_enable_state" not in script,
        "DDNSTO must not split the startup selector/identity across separate NVRAM reads")
require("DDNSTO invalid enable selectors cannot stop or launch a daemon: PASS" in test,
        "DDNSTO regression must cover malformed enable selectors for both start and restart")
start_action_body = locked_action_body.split("start)", 1)[1].split(";;", 1)[0]
restart_action_body = locked_action_body.split("restart)", 1)[1].split("*)", 1)[0]
require("start_zero" in start_action_body and "ddnsto_read_enable_state" not in start_action_body,
        "start must use the single transaction-backed preflight in start_zero")
require(restart_action_body.index("ddnsto_prepare_start_config || return $?") <
        restart_action_body.index("if stop_zero; then") <
        restart_action_body.index('if [ "$ddnsto_enable_value" = "1" ]') <
        restart_action_body.index("ddnsto_launch_prepared") and
        "ddnsto_read_enable_state" not in restart_action_body,
        "restart must capture selector/identity once before stop, then reuse that snapshot")
require('kill_z' in stop_body, "stop action must propagate kill_z status")
require(not re.search(r'\bkill\s+-9\s+"?\$ddnsto_process', script),
        "stale pidof snapshot must never be force-signalled")
require('$(pidof ddnsto)' not in script, "no cached numeric pidof snapshot is permitted")
require('$(ROMFSINST) -p +x $(THISDIR)/ddnsto.sh /usr/bin/ddnsto.sh' in makefile,
        "ROMFS must install the exercised DDNSTO launcher")
require('$(INSTALL_BIN) $(CURDIR)/scripts/process_lifecycle.sh $(ROMFSDIR)/usr/lib/process_lifecycle.sh' in shared_makefile,
        "shared package must install the procfs absence helper used by DDNSTO")
stop_ddnsto_body = function_body(services, "int stop_ddnsto(void)")
start_ddnsto_body = function_body(services, "int start_ddnsto(void)")
restart_body = function_body(services, "int restart_ddnsto(void)")
stop_ddnsto_compact = "".join(stop_ddnsto_body.split())
start_ddnsto_compact = "".join(start_ddnsto_body.split())
restart_ddnsto_compact = "".join(restart_body.split())
services_compact = "".join(services.split())
require('#ifdefined(APP_SCUT)||defined(APP_MENTOHUST)||defined(APP_SHADOWSOCKS)||defined(APP_TTYD)||defined(APP_ZEROTIER)||defined(APP_ALDRIVER)||defined(APP_SMARTDNS)||defined(APP_DDNSTO)' in services_compact and
        'returnservices_eval_script_action_status("DDNS.to","/usr/bin/ddnsto.sh","stop");' in stop_ddnsto_compact and
        'returnservices_eval_script_action_status("DDNS.to","/usr/bin/ddnsto.sh","start");' in start_ddnsto_compact and
        'returnservices_eval_script_action_status("DDNS.to","/usr/bin/ddnsto.sh","restart");' in restart_ddnsto_compact,
        "all DDNSTO RC actions must use the shared errno-normalizing launcher adapter")
require('service_enabled_mode_status("DDNS.to","ddnsto_enable",&ddnsto_enable);' in start_ddnsto_compact and
        'if(config_status!=0)returnconfig_status;' in start_ddnsto_compact and
        'if(ddnsto_enable!=1)return0;' in start_ddnsto_compact and
        'int start_ddnsto(void);' in rc_header and
        'void start_ddnsto(void);' not in rc_header and
        'eval(' not in stop_ddnsto_body+start_ddnsto_body+restart_body,
        "DDNSTO start must return checked config/launcher status without weakening its disabled-mode no-op")
require('int restart_ddnsto(void);' in rc_header and
        'rc_notify_merge_action_result(action_result, restart_ddnsto())' in rc,
        "RC declaration / notification caller must remain wired")
require('returnservices_eval_script_action_status("DDNS.to","/usr/bin/ddnsto.sh","restart");' in restart_ddnsto_compact and
        'stop_ddnsto()' not in restart_body and 'start_ddnsto()' not in restart_body,
        "RC must not split DDNSTO restart across independently locked commands")
for marker in ("spoofed executable", "foreign UID", "unreadable executable metadata",
               "pidof absence is verified against procfs",
               "UNKNOWN process inventory", "UNKNOWN after TERM", "sleep failure",
               "missing DDNSTO executable", "NVRAM identity read failure",
               "NVRAM enable-state read failure", "after an NVRAM read failure",
               "empty DDNSTO identity", "DDNSTO restart preflight preserves running daemon on ID read failure: PASS",
               "DDNSTO restart preflight validates binary and identity before stop: PASS",
               "immediate-exit daemon", "exactly five bounded polls", "UNKNOWN post-launch process inventory",
               "failed startup wait primitive", "delayed but confirmed daemon",
               "private inode", "unsafe paths", "bounds lock contention",
               "inherited FD 9", "concurrent start", "TERM-END",
               "detached daemons do not retain FD 9", "serialized restart",
               "numeric PID", "lock-serialized", "confirmed ABSENT",
                "PID reuse between process snapshots",
                "PID reuse during procfs metadata collection is not signalled",
               "exec identity change during final procfs revalidation is not signalled",
               "exit 3", "exit 4"):
    require(marker in test, f"regression omits lifecycle lock contract {marker}")
require('flock -n 8' in test and 'TERM-BEGIN' in test and
        'awk ' in test, "regression must exercise two independent launchers and stop/start ordering")
require('echo $$ > "$TEST_DAEMON_PID"' in test and
        'if [ -s "$TEST_DAEMON_PID" ]; then' in test,
        "daemon fixtures must publish their actual numeric PID to process inventory")
require('start_after_stop_attempt' in test and
        '[ "$(grep -Fxc START "$TEST_OPS" || :)" -lt 2 ]' in test,
        "concurrent start ordering must wait for its asynchronous launch marker")

paths = [
    '.github/workflows/ddnsto-lifecycle.yml',
    'scripts/check_ddnsto_lifecycle.py',
    'trunk/user/ddnsto/ddnsto.sh',
    'trunk/user/ddnsto/tests/ddnsto_lifecycle.sh',
    'trunk/user/shared/scripts/process_lifecycle.sh',
    'trunk/user/shared/Makefile',
    'trunk/user/ddnsto/Makefile',
    'trunk/user/rc/src/services.c',
    'trunk/user/rc/src/rc.h',
    'trunk/user/rc/src/rc.c',
]
push = workflow.split('  push:', 1)[1].split('  pull_request:', 1)[0]
pull = workflow.split('  pull_request:', 1)[1].split('permissions:', 1)[0]
for path in paths:
    token = f'      - "{path}"'
    require(push.count(token) == 1 and pull.count(token) == 1,
            f"{path} must appear exactly once in push and pull_request path filters")

xy_push = xy_workflow.split('  push:', 1)[1].split('  workflow_dispatch:', 1)[0]
require(xy_push.count('      - "trunk/user/ddnsto/ddnsto.sh"') == 1 and
        xy_push.count('      - "trunk/user/shared/scripts/process_lifecycle.sh"') == 1 and
        xy_push.count('      - "trunk/user/shared/Makefile"') == 1,
        "XY-C1 firmware workflow must trigger for DDNSTO and shared process packaging changes")

print("DDNSTO lifecycle, RC integration and XY-C1 packaging contracts: PASS")
