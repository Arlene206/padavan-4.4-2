#!/usr/bin/env python3
"""Check DNS Forwarder launch-path independence from the caller's CWD."""
from __future__ import annotations

import errno
import os
import re
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def read(relative: str) -> str:
    return (ROOT / relative).read_text(encoding="utf-8")


def function_body(source: str, signature: str) -> str:
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 0
    pos = brace
    state = "code"
    while pos < len(source):
        ch = source[pos]
        nxt = source[pos + 1] if pos + 1 < len(source) else ""
        if state == "code":
            if ch == '"':
                state = "string"
            elif ch == "'":
                state = "char"
            elif ch == "/" and nxt == "*":
                state = "block_comment"
                pos += 1
            elif ch == "/" and nxt == "/":
                state = "line_comment"
                pos += 1
            elif ch == "{":
                depth += 1
            elif ch == "}":
                depth -= 1
                if depth == 0:
                    return source[brace + 1:pos]
        elif state in ("string", "char"):
            if ch == "\\":
                pos += 1
            elif state == "string" and ch == '"':
                state = "code"
            elif state == "char" and ch == "'":
                state = "code"
        elif state == "block_comment":
            if ch == "*" and nxt == "/":
                state = "code"
                pos += 1
        elif state == "line_comment" and ch == "\n":
            state = "code"
        pos += 1
    raise AssertionError("unterminated function: " + signature)


services = read("trunk/user/rc/src/services.c")
service_status = read("trunk/user/rc/src/service_start_status.h")
service_status_test = read("trunk/user/rc/src/tests/service_start_status.c")
rc = read("trunk/user/rc/src/rc.c")
rc_header = read("trunk/user/rc/src/rc.h")
init = read("trunk/user/rc/src/init.c")
shutils = read("trunk/user/shared/src/shutils.c")
shutils_header = read("trunk/user/shared/src/shutils.h")
package_makefile = read("trunk/user/dns-forwarder/Makefile")
launcher_script = read("trunk/user/dns-forwarder/dns-forwarder.sh")
process_lifecycle_helper = read("trunk/user/shared/scripts/process_lifecycle.sh")
forwarder_core = read("trunk/user/dns-forwarder/dns-forwarder-1.2.1/hev-dns-forwarder.c")
session_io_policy = read("trunk/user/dns-forwarder/dns-forwarder-1.2.1/hev-dns-session-io-policy.h")
session_io_test = read("trunk/user/dns-forwarder/tests/hev_dns_session_io_policy.c")
event_source_core = read("trunk/user/dns-forwarder/dns-forwarder-1.2.1/hev-event-source.c")
session_core = read("trunk/user/dns-forwarder/dns-forwarder-1.2.1/hev-dns-session.c")
main_core = read("trunk/user/dns-forwarder/dns-forwarder-1.2.1/hev-main.c")
forwarder_policy = read("trunk/user/dns-forwarder/dns-forwarder-1.2.1/hev-dns-forwarder-policy.h")
forwarder_policy_test = read("trunk/user/dns-forwarder/tests/hev_dns_forwarder_policy.c")
forwarder_init_test = read("trunk/user/dns-forwarder/tests/hev_dns_forwarder_init_failure.c")
forwarder_init_hooks = read("trunk/user/dns-forwarder/tests/hev_dns_forwarder_init_test_hooks.h")
core_dir = "trunk/user/dns-forwarder/dns-forwarder-1.2.1/"
event_loop = read(core_dir + "hev-event-loop.c")
event_loop_test = read("trunk/user/dns-forwarder/tests/hev_event_loop_lifecycle.c")
event_source = read(core_dir + "hev-event-source.c")
timeout_source = read(core_dir + "hev-event-source-timeout.c")
signal_source = read(core_dir + "hev-event-source-signal.c")
signal_test_hooks = read("trunk/user/dns-forwarder/tests/hev_event_source_signal_test_hooks.h")
lifecycle_test = read("trunk/user/dns-forwarder/tests/dns_forwarder_lifecycle.sh")
dns_forwarder_ui = read("trunk/user/www/n56u_ribbon_fixed/dns-forwarder.asp")
shared_process_helper = read("trunk/user/shared/scripts/process_lifecycle.sh")
shared_makefile = read("trunk/user/shared/Makefile")
assert r"*[!0123456789\ ]*" in launcher_script
subprocess.run(["/bin/sh", "-n", str(ROOT / "trunk/user/dns-forwarder/dns-forwarder.sh")], check=True)
workflow = read(".github/workflows/dns-forwarder-launch-path.yml")
busybox_config = read("trunk/configs/boards/busybox.config")
assert "CONFIG_FLOCK=y" in busybox_config
assert "CONFIG_PIDOF=y" in busybox_config
assert "CONFIG_KILLALL=y" in busybox_config
assert "CONFIG_START_STOP_DAEMON=y" in busybox_config

action_runner = function_body(
    services, "static int\ndns_forwarder_run_action(const char *action)"
)
start = function_body(services, "int start_dnsforwarder(void)")
stop = function_body(services, "int stop_dnsforwarder(void)")
restart = function_body(services, "int restart_dnsforwarder(void)")
launch_at = action_runner.index('launch_status = eval("/usr/bin/dns-forwarder.sh", action);')
errno_clear_at = action_runner.rfind("errno = 0;", 0, launch_at)
errno_capture_at = action_runner.index("launch_errno = errno;", launch_at)
success_gate_at = action_runner.index("if (launch_status == 0)", errno_capture_at)
normalize_at = action_runner.index(
    "failure_errno = rc_service_eval_failure_errno(", success_gate_at
)
log_at = action_runner.index("logmessage(", normalize_at)
errno_restore_at = action_runner.index("errno = failure_errno;", log_at)
failure_return_at = action_runner.index("return failure_errno;", errno_restore_at)
assert (
    errno_clear_at < launch_at < errno_capture_at < success_gate_at
    < normalize_at < log_at < errno_restore_at < failure_return_at
)
assert "return launch_status;" not in action_runner
assert "rc_service_eval_failure_errno(int status, int operation_errno)" in service_status
for marker in (
    "test_eval_child_exit_status_is_not_errno",
    "rc_service_eval_failure_errno(1, 0) == EIO",
    "rc_service_eval_failure_errno(17, 0) == EIO",
    "rc_service_eval_failure_errno(127, 0) == EIO",
    "rc_service_eval_failure_errno(-1, 0) == EIO",
):
    assert marker in service_status_test, marker
assert 'return dns_forwarder_run_action("start");' in start
assert 'return dns_forwarder_run_action("stop");' in stop
assert 'return dns_forwarder_run_action("restart");' in restart
assert "stop_dnsforwarder();" not in restart
dns_boot = function_body(
    services, "start_services_once(int is_ap_mode, int *fatal_rollback_status,"
)
dns_boot_guard = dns_boot.index("#if defined(APP_DNSFORWARDER)")
dns_boot_end = dns_boot.index("#endif", dns_boot_guard)
dns_boot_block = dns_boot[dns_boot_guard:dns_boot_end]
assert "default_listen_addr" in main_core and "0.0.0.0" in main_core
assert 'name="dns_forwarder_bind"' in dns_forwarder_ui
assert ' -b "$bind_address" -p "$bind_port" ' in launcher_script
assert "int dnsforwarder_start_status, dnsforwarder_start_errno;" in dns_boot_block
assert "if (protected_listeners_boot_start_allowed)" in dns_boot_block
assert "dnsforwarder_start_status = start_dnsforwarder();" in dns_boot_block
assert "DNS Forwarder startup skipped: pre-service firewall listener containment completed" in dns_boot_block

# A denied wildcard-bound daemon is stopped by the pre-service listener
# barrier before start_services_once(), not inside its start-status block.
protected_stop_registry = services.split(
    "services_protected_listener_boot_stop_functions[]", 1
)[1].split("};", 1)[0]
assert "#if defined(APP_DNSFORWARDER)" in protected_stop_registry
assert "stop_dnsforwarder" in protected_stop_registry
boot_listener_preflight = function_body(
    services,
    "services_prepare_boot_listener_policy(int allow_protected_listeners,",
)
boot_listener_preflight_compact = "".join(boot_listener_preflight.split())
assert "firewall_startup_policy_stop_boot_listener_groups_if_denied(" in boot_listener_preflight
assert "services_protected_listener_boot_stop_functions" in boot_listener_preflight
assert "&protected_result" in boot_listener_preflight
assert "protected_result.saved_errno" in boot_listener_preflight
assert "return status;" in boot_listener_preflight
assert "DNS Forwarder boot startup/containment failed (status=%d)" in dns_boot_block
dns_boot_block_compact = "".join(dns_boot_block.split())
assert "errno=0;dnsforwarder_start_status=start_dnsforwarder();dnsforwarder_start_errno=errno;" in dns_boot_block_compact
assert ("start_status=rc_service_start_status_with_errno("
        "start_status,dnsforwarder_start_status,dnsforwarder_start_errno);") in dns_boot_block_compact
assert "rc_first_service_start_status(start_status,dnsforwarder_start_status)" not in dns_boot_block_compact
notify = function_body(rc, "handle_notifications(void)")
assert "action_result = rc_notify_merge_action_result(action_result, restart_dnsforwarder());" in notify
assert "RCN_RESTART_DNSFORWARDER" in notify
assert "int start_dnsforwarder(void);" in rc_header
assert "int stop_dnsforwarder(void);" in rc_header
assert "int restart_dnsforwarder(void);" in rc_header

# The UI is a binary selector. Missing remains legacy-disabled, while corrupt
# values must fail closed; every selector and launch argument is read under one
# transaction before restart can stop the existing daemon.
assert '<input type="radio" value="1" name="dns_forwarder_enable"' in dns_forwarder_ui
assert '<input type="radio" value="0" name="dns_forwarder_enable"' in dns_forwarder_ui
assert "nvram get_snapshot_checked -- dns_forwarder_enable dns_forwarder_bind dns_forwarder_port dns_forwarder_server" in launcher_script
assert "nvram get_checked" not in launcher_script
assert "dns_forwarder_read_nvram_checked" not in launcher_script
snapshot_decode_body = function_body(launcher_script, "dns_forwarder_decode_snapshot_field()")
assert 'base64 -d' in snapshot_decode_body
assert "return 22" in snapshot_decode_body
start_body = function_body(launcher_script, "func_start()")
prepare_body = function_body(launcher_script, "dns_forwarder_prepare_start_config()")
clear_body = function_body(launcher_script, "dns_forwarder_clear_start_config()")
prepared_body = function_body(launcher_script, "dns_forwarder_launch_prepared()")
assert "dns_forwarder_prepare_start_config || return $?" in start_body
assert 'dns_forwarder_enable_snapshot' in start_body
assert '[ "$dns_forwarder_enable_value" != "1" ]' in start_body
assert "enabled service has no complete startup configuration snapshot" in start_body
assert 'dns_forwarder_launch_prepared' in start_body
assert 'dns_forwarder_clear_start_config' in start_body
assert prepare_body.index("nvram get_snapshot_checked -- dns_forwarder_enable") < prepare_body.index('IFS=:') < prepare_body.index('if [ "$#" -ne 4 ]')
assert "dns_forwarder_decode_snapshot_field \"$1\"" in prepare_body
assert "dns_forwarder_decode_snapshot_field \"$2\"" in prepare_body
assert "dns_forwarder_decode_snapshot_field \"$3\"" in prepare_body
assert "dns_forwarder_decode_snapshot_field \"$4\"" in prepare_body
assert 'case "$dns_forwarder_enable_value" in' in prepare_body
assert "''|0|1)" in prepare_body
assert prepare_body.index('case "$dns_forwarder_enable_value" in') < prepare_body.index('[ "$dns_forwarder_enable_value" = "1" ] || return 0')
assert prepare_body.index('[ "$dns_forwarder_enable_value" = "1" ] || return 0') < prepare_body.index('[ ! -x "$dns_forwarder_bin" ]')
assert prepare_body.index('[ ! -x "$dns_forwarder_bin" ]') < prepare_body.index('dns_forwarder_decode_snapshot_field "$2"')
assert "dns_forwarder_bind_snapshot=\"$dns_forwarder_snapshot_value\"" in prepare_body
assert "dns_forwarder_port_snapshot=\"$dns_forwarder_snapshot_value\"" in prepare_body
assert "dns_forwarder_server_snapshot=\"$dns_forwarder_snapshot_value\"" in prepare_body
assert "dns_forwarder_enable_snapshot=1" in prepare_body
assert "dns_forwarder_start_config_ready=1" in prepare_body
assert "dns_forwarder_enable_snapshot=0" in clear_body
assert "dns_forwarder_start_config_ready=0" in clear_body
assert 'return 22' in prepared_body
restart_body = function_body(launcher_script, "dns_forwarder_locked_action()")
restart_case = restart_body[restart_body.index("restart)"):]
assert restart_case.index("dns_forwarder_prepare_start_config") < restart_case.index("if func_stop; then")
assert "dns_forwarder_read_enable_state" not in restart_case
assert "dns_forwarder_clear_start_config" in restart_case
assert restart_case.index("if func_stop; then") < restart_case.index("func_start")
assert "FAKE_ENABLED=" in lifecycle_test
assert "FAKE_ENABLED=2" in lifecycle_test
assert "for invalid_enable in 2 invalid; do" in lifecycle_test
assert "run_status 22 start" in lifecycle_test
assert "run_status 22 restart" in lifecycle_test
assert "DNS Forwarder restart preserves active daemon when replacement executable is unavailable: PASS" in lifecycle_test


# The package installs the exact absolute script path used by the RC service.
assert (
    "$(ROMFSINST) -p +x $(THISDIR)/dns-forwarder.sh /usr/bin/dns-forwarder.sh"
    in package_makefile
)
assert "dns_forwarder_lifecycle_lock_prepare" in launcher_script
assert "dns_forwarder_lifecycle_lock_execute" in launcher_script
assert "flock -n 9" in launcher_script
assert "command -v flock" not in launcher_script
assert "command -v pidof" not in launcher_script
assert '127)' in function_body(launcher_script, "dns_forwarder_lifecycle_lock_execute()")
assert 'return 127' in function_body(launcher_script, "dns_forwarder_lifecycle_lock_execute()")
assert 'command() { return 127; }' in lifecycle_test
assert 'flock() { return 127; }' in lifecycle_test
assert "command -v" not in process_lifecycle_helper
assert "command() { return 127; }" in lifecycle_test
assert "pidof dns-forwarder" in launcher_script
assert "dns_forwarder_process_state()" in launcher_script
assert 'PROCESS_LIFECYCLE_LIB="/usr/lib/process_lifecycle.sh"' in launcher_script
assert "PROCESS_LIFECYCLE_LIB:-" not in launcher_script
assert lifecycle_test.count("$PROCESS_LIFECYCLE_LIB") >= 1
assert '. "$PROCESS_LIFECYCLE_LIB" || exit 127' in launcher_script
process_state_body = function_body(launcher_script, "dns_forwarder_process_state()")
assert "dns_forwarder_read_identity" in process_state_body
assert "dns_forwarder_snapshot" in process_state_body
proc_start_body = function_body(launcher_script, "dns_forwarder_read_proc_start_time()")
assert "dns_forwarder_stat_fields=${dns_forwarder_stat_line##*) }" in proc_start_body
assert 'case "${20}" in' in proc_start_body
assert "Z|X|x" in proc_start_body
identity_body = function_body(launcher_script, "dns_forwarder_read_identity()")
assert "dns_forwarder_executable_matches" in identity_body
assert identity_body.count("dns_forwarder_read_proc_start_time") >= 2
assert "stat -c %u" in identity_body
assert identity_body.count("dns_forwarder_executable_matches") >= 2
scan_body = function_body(launcher_script, "dns_forwarder_scan_executable_pids()")
assert 'for dns_forwarder_scan_dir in "$dns_forwarder_scan_root"/[0-9]*' in scan_body
assert "dns_forwarder_read_identity" in scan_body
assert "dns_forwarder_read_proc_start_time" in scan_body
assert "dns_forwarder_scan_comm=${dns_forwarder_stat_line#*(}" in scan_body
assert '[ "$dns_forwarder_scan_comm" = "dns-forwarder" ]' in scan_body
assert "DNS_FORWARDER_SCAN_TOKENS" in scan_body
assert "dns_forwarder_scan_candidate_tokens=$DNS_FORWARDER_SCAN_TOKENS" in scan_body
assert 'for dns_forwarder_scan_identity in $dns_forwarder_scan_candidate_tokens; do' in scan_body
assert 'dns_forwarder_read_identity "$dns_forwarder_recheck_pid" "$dns_forwarder_recheck_start"' in scan_body
assert 'DNS_FORWARDER_SCAN_TOKENS=$dns_forwarder_verified_tokens' in scan_body
assert "full-scan-race-test" in lifecycle_test
assert "return 3" in identity_body
assert "dns_forwarder_scan_identity_status" in scan_body
assert "case \"$dns_forwarder_recheck_status\" in" in scan_body
assert "3)" in scan_body
assert "full-scan-unrelated-reuse-test" in lifecycle_test
assert "DNS Forwarder late unrelated executable is skipped without losing remaining verified daemon: PASS" in lifecycle_test
assert "DNS Forwarder full procfs scan revalidates original PID generations: PASS" in lifecycle_test
assert r'print "  grep -F \" 2000\"' in lifecycle_test
assert "awk '{print $NF}'" not in lifecycle_test
assert 'case "$-" in *f*) set +f; dns_forwarder_scan_restore_glob=1 ;; *) dns_forwarder_scan_restore_glob=0 ;; esac' in scan_body
assert '[ "$dns_forwarder_scan_restore_glob" -eq 0 ] || set -f' in scan_body
assert "dns-forwarder-glob-test.sh" in lifecycle_test
assert "glob-state-test" in lifecycle_test
assert "preserve the caller set -f option" in lifecycle_test
assert "partial successful pidof result" in lifecycle_test
assert "untrusted executable" in lifecycle_test
process_state_body = function_body(launcher_script, "dns_forwarder_process_state()")
assert "dns_forwarder_scan_executable_pids" in process_state_body
assert "dns_forwarder_scan_token" in process_state_body
assert "dns_forwarder_candidate_snapshot=" in process_state_body
assert 'dns_forwarder_snapshot="${dns_forwarder_snapshot}' not in process_state_body
assert 'dns_forwarder_candidate_snapshot="${dns_forwarder_candidate_snapshot}' in process_state_body
assert "dns_forwarder_snapshot=$dns_forwarder_verified_snapshot" in process_state_body
assert process_state_body.index("pl_process_state dns-forwarder") < process_state_body.index("dns_forwarder_snapshot=$dns_forwarder_verified_snapshot")
assert "dns_forwarder_read_identity" in process_state_body
assert "dns_forwarder_candidate_pid" in process_state_body
assert "dns_forwarder_candidate_start" in process_state_body
assert '1|3) continue ;;' in process_state_body
assert "pidof-postscan-race-test" in lifecycle_test
assert "FAKE_PIDOF_POSTSCAN_REUSE=1" in lifecycle_test
assert "pidof-early-unknown-snapshot-test" in lifecycle_test
assert "UNKNOWN never publishes a partial pidof snapshot" in lifecycle_test
assert "FAKE_PIDOF_PARTIAL=1" in lifecycle_test
assert "renamed-worker" in lifecycle_test
assert "same executable" in lifecycle_test
assert '"$dns_forwarder_identity_start_after" = "$dns_forwarder_identity_start"' in identity_body
exe_match_body = function_body(launcher_script, "dns_forwarder_executable_matches()")
assert '[ "$1" -ef "$2" ]' in exe_match_body
assert "$(readlink " not in identity_body
busybox_config = read("trunk/configs/boards/busybox.config")
assert "CONFIG_READLINK=y" in busybox_config
assert "CONFIG_TEST=y" in busybox_config
assert "pl_process_state dns-forwarder" in process_state_body
assert "dns_forwarder_inventory_status" in process_state_body
assert "pl_process_state()" in shared_process_helper
assert "$(INSTALL_BIN) $(CURDIR)/scripts/process_lifecycle.sh $(ROMFSDIR)/usr/lib/process_lifecycle.sh" in shared_makefile
assert "cannot verify existing daemon state" in launcher_script
assert "cannot verify daemon stop postcondition" in launcher_script
stop_body = function_body(launcher_script, "func_stop()")
assert "dns_forwarder_signal_one" in stop_body
signal_body = function_body(launcher_script, "dns_forwarder_signal_one()")
assert 'kill -TERM "$dns_forwarder_signal_pid"' in signal_body
assert "dns_forwarder_read_identity" in signal_body
assert "killall -q dns-forwarder" not in stop_body
assert 'dns_forwarder_snapshot="${dns_forwarder_snapshot}' not in process_state_body
assert '123 456' in lifecycle_test
assert '-TERM 123' in lifecycle_test and '-TERM 456' in lifecycle_test
assert "FAKE_PIDOF_STATUS=2" in lifecycle_test
assert "FAKE_PID_REUSE_BEFORE_SIGNAL=1" in lifecycle_test
assert "FAKE_READLINK_REUSE" not in lifecycle_test
assert "different executable" in lifecycle_test
assert "PID reuse after the stop snapshot" in lifecycle_test
assert 'PROCESS_LIFECYCLE_LIB="$script_dir/../../shared/scripts/process_lifecycle.sh"' in lifecycle_test
assert 'PL_PROC_ROOT="$tmp/proc"' in lifecycle_test
assert "4242 (dns-forwarder)" in lifecycle_test
assert 'PL_PROC_ROOT="$tmp/missing-proc"' in lifecycle_test
assert 'dns_forwarder_bin="/usr/bin/dns-forwarder"' in launcher_script
assert "DNS_FORWARDER_BIN" not in launcher_script
assert lifecycle_test.count("$DNS_FORWARDER_BIN") >= 2
assert 'start-stop-daemon -S -b -x "$dns_forwarder_bin" --' in launcher_script
assert 'grep -F "$DNS_FORWARDER_BIN" "$FAKE_LAUNCH_LOG"' in lifecycle_test
assert "-lt 18" in lifecycle_test
assert "-lt 19" not in lifecycle_test
assert "wc -l <" in lifecycle_test
assert "sed -n" in lifecycle_test
assert "launcher returned success but no daemon appeared" in launcher_script
assert "restart aborted because stop did not complete" in launcher_script
restart_stop = restart_case[restart_case.index("if func_stop; then"):]
assert "dns_forwarder_stop_status=$?" in restart_stop
assert 'return "$dns_forwarder_stop_status"' in restart_stop
assert "return 1" not in restart_stop.split("func_start", 1)[0]
assert "Restart must preserve the UNKNOWN result from its stop precondition" in lifecycle_test
assert "run_status 2 restart" in lifecycle_test
assert "FAKE_PIDOF_STATUS=2 FAKE_PIDOF_OUTPUT=" in lifecycle_test
assert "nvram get_snapshot_checked -- dns_forwarder_enable dns_forwarder_bind dns_forwarder_port dns_forwarder_server" in launcher_script
assert "get_checked" not in launcher_script
assert "FAKE_NVRAM_CALL_LOG" in lifecycle_test
assert "get_snapshot_checked" in lifecycle_test
assert 'printf \'%s\' \'-\'' in lifecycle_test
assert "if [ -z \"$1\" ]; then" in lifecycle_test
assert "successful restart did not use exactly one complete NVRAM snapshot transaction" in lifecycle_test
assert "restart mixed launch arguments instead of using one captured configuration tuple" in lifecycle_test
assert "FAKE_NVRAM_BAD_SNAPSHOT" in lifecycle_test
assert "FAKE_NVRAM_FAIL_KEY" in lifecycle_test
assert "run_status 73 start" in lifecycle_test
assert "run_status 73 restart" in lifecycle_test
assert "restart stopped the active daemon before preflighting" in lifecycle_test
assert "successful restart did not reuse one checked snapshot" in lifecycle_test
assert 'get_snapshot_checked -- dns_forwarder_enable dns_forwarder_bind dns_forwarder_port dns_forwarder_server' in lifecycle_test
assert "FAKE_NVRAM_LOG" in lifecycle_test
assert '[ -s "$FAKE_RUNNING_FILE" ]' in lifecycle_test
assert lifecycle_test.count('printf \'%s\\n\' 123 > "$FAKE_RUNNING_FILE"') >= 3

# eval() delegates argv[0] to execvp(). A pathname containing a slash is
# resolved from CWD; PATH search is not performed for this relative pathname.
assert "#define eval(cmd, args...)" in shutils_header
assert "_eval(argv, NULL, 0, NULL)" in shutils_header
eval_body = function_body(
    shutils, "_eval(char *const argv[], char *path, int timeout, int *ppid)"
)
assert "execvp(argv[0], argv);" in eval_body
assert "chdir(" not in eval_body
assert 'chdir("/")' in function_body(init, "init_main_loop(void)")

# The old slash-containing relative name fails from an unrelated CWD, while
# the absolute equivalent succeeds, matching the contract above.
with tempfile.TemporaryDirectory(prefix="dns-forwarder-cwd-") as tmp:
    root = Path(tmp)
    fake_script = root / "usr" / "bin" / "dns-forwarder.sh"
    fake_script.parent.mkdir(parents=True)
    marker = root / "invoked"
    fake_script.write_text(
        '#!/bin/sh\nprintf "%s" "$1" > "$MARKER"\n',
        encoding="utf-8",
    )
    fake_script.chmod(0o755)
    caller_cwd = root / "caller-cwd"
    caller_cwd.mkdir()
    env = os.environ.copy()
    env["MARKER"] = str(marker)

    try:
        subprocess.run(
            ["usr/bin/dns-forwarder.sh", "start"],
            cwd=caller_cwd, env=env, check=False,
            stdout=subprocess.PIPE, stderr=subprocess.PIPE,
        )
    except OSError as exc:
        assert exc.errno == errno.ENOENT, exc
    else:
        raise AssertionError("relative slash-containing launch unexpectedly worked")

    result = subprocess.run(
        [str(fake_script.resolve()), "start"],
        cwd=caller_cwd, env=env, check=False,
        stdout=subprocess.PIPE, stderr=subprocess.PIPE,
    )
    assert result.returncode == 0, result.stderr.decode(errors="replace")
    assert marker.read_text(encoding="utf-8") == "start"

prepared_pos = launcher_script.index("dns_forwarder_launch_prepared() {")
prepared_end = launcher_script.index("\n}\n\nfunc_start() {", prepared_pos)
prepared_launch_body = launcher_script[prepared_pos:prepared_end]
unknown_pos = prepared_launch_body.index('logger -t "DNS Forwarder" "cannot verify startup daemon state"')
unknown_rollback_pos = prepared_launch_body.index("dns_forwarder_start_rollback 2", unknown_pos)
timeout_pos = prepared_launch_body.index('logger -t "DNS Forwarder" "launcher returned success but no daemon appeared"')
timeout_rollback_pos = prepared_launch_body.index("dns_forwarder_start_rollback 1", timeout_pos)
assert unknown_pos < unknown_rollback_pos
assert timeout_pos < timeout_rollback_pos
rollback_pos = launcher_script.index("dns_forwarder_start_rollback() {")
rollback_end = launcher_script.index("\n}\n\ndns_forwarder_launch_prepared() {", rollback_pos)
rollback_body = launcher_script[rollback_pos:rollback_end]
assert "if func_stop; then" in rollback_body
assert "dns_forwarder_rollback_attempt" in rollback_body
assert '[ "$dns_forwarder_rollback_attempt" -lt 3 ]' in rollback_body
assert "sleep 1" in rollback_body
assert "dns_forwarder_rollback_unknown=1" in rollback_body
assert "dns_forwarder_rollback_state=2" in rollback_body
assert "startup rollback found a late child" in rollback_body
assert "startup rollback confirmed daemon absence after grace window" in rollback_body
assert "startup rollback could not confirm daemon absence after grace window" in rollback_body
assert 'return "$dns_forwarder_rollback_primary_status"' in rollback_body
assert "FAKE_START_LATE_PID=1" in lifecycle_test
assert "FAKE_ROLLBACK_LATE_PID=1" in lifecycle_test
assert "FAKE_ROLLBACK_UNKNOWN_ONCE=1" in lifecycle_test
assert "rollback incorrectly cleared an earlier UNKNOWN sample" in lifecycle_test
assert '[ "$(cat "$FAKE_SIGNAL_LOG")" = "-TERM 123" ]' in lifecycle_test

print("DNS Forwarder launch path working-directory regression: PASS")
print("DNS Forwarder service, installer and execvp source contracts: PASS")

paths = (
    ".github/workflows/dns-forwarder-launch-path.yml",
    "trunk/user/rc/src/services.c",
    "trunk/user/rc/src/service_start_status.h",
    "trunk/user/rc/src/tests/service_start_status.c",
    "trunk/user/rc/src/rc.c",
    "trunk/user/rc/src/rc.h",
    "trunk/user/rc/src/init.c",
    "trunk/user/shared/src/shutils.c",
    "trunk/user/shared/src/shutils.h",
    "trunk/user/shared/Makefile",
    "trunk/user/shared/scripts/process_lifecycle.sh",
    "trunk/user/dns-forwarder/Makefile",
    "trunk/user/dns-forwarder/dns-forwarder.sh",
    "trunk/user/dns-forwarder/tests/dns_forwarder_lifecycle.sh",
    "trunk/user/www/n56u_ribbon_fixed/dns-forwarder.asp",
    "trunk/configs/boards/busybox.config",
    "scripts/check_dns_forwarder_launch.py",
    "trunk/user/dns-forwarder/dns-forwarder-1.2.1/hev-event-loop.c",
    "trunk/user/dns-forwarder/dns-forwarder-1.2.1/hev-event-source.c",
    "trunk/user/dns-forwarder/dns-forwarder-1.2.1/hev-event-source-timeout.c",
    "trunk/user/dns-forwarder/dns-forwarder-1.2.1/hev-event-source-signal.c",
    "trunk/user/dns-forwarder/dns-forwarder-1.2.1/hev-main.c",
    "trunk/user/dns-forwarder/tests/hev_event_loop_lifecycle.c",
    "trunk/user/dns-forwarder/tests/hev_event_source_signal_test_hooks.h",
    "trunk/user/dns-forwarder/dns-forwarder-1.2.1/hev-dns-forwarder-policy.h",
    "trunk/user/dns-forwarder/dns-forwarder-1.2.1/hev-dns-forwarder.c",
    "trunk/user/dns-forwarder/tests/hev_dns_forwarder_policy.c",
    "trunk/user/dns-forwarder/tests/hev_dns_forwarder_init_failure.c",
    "trunk/user/dns-forwarder/tests/hev_dns_forwarder_init_test_hooks.h",
)
filters = workflow.split("jobs:", 1)[0]
push_filters, pr_filters = filters.split("  pull_request:", 1)
for path in paths:
    quoted = '"' + path + '"'
    assert push_filters.count(quoted) == 1, "push path count: " + path
    assert pr_filters.count(quoted) == 1, "pull_request path count: " + path

# Event-loop/source lifetime and registration errors must be fail-closed.
loop_ctor = function_body(event_loop, "hev_event_loop_new (void)")
assert "self->epoll_fd < 0" in loop_ctor
assert "return NULL;" in loop_ctor
add_source = function_body(event_loop, "hev_event_loop_add_source (HevEventLoop *self, HevEventSource *source)")
assert "source->loop" in add_source
assert "!_hev_event_loop_add_fd (self, fd)" in add_source
assert "if (!source->funcs.prepare (source))" in add_source
assert "_hev_event_source_set_loop (source, NULL)" in add_source
assert "hev_event_source_unref (source);" in add_source
source_setter = function_body(event_source, "_hev_event_source_set_loop (HevEventSource *self, HevEventLoop *loop)")
assert "self->loop = loop;" in source_setter
source_add_fd = function_body(event_source, "hev_event_source_add_fd (HevEventSource *self, int fd, uint32_t events)")
assert "new_fds = hev_slist_append (self->fds, efd);" in source_add_fd
assert "hev_slist_remove (self->fds, efd)" in source_add_fd
assert "_hev_event_loop_add_fd (self->loop, efd)" in source_add_fd
assert "!hev_event_source_add_fd (source, self->timer_fd" in timeout_source
assert "return (0 == timerfd_settime" in timeout_source
assert "DNS_EVENT_SOURCE_SIGNAL_ADD_FD (" in signal_source
assert "hev_event_loop_add_source (first, source)" in event_loop_test
assert "hev_event_loop_add_source (second, source)" in event_loop_test
loop_run = function_body(event_loop, "hev_event_loop_run (HevEventLoop *self)")
assert "!source->funcs.prepare (source)" in loop_run
assert "test_source_removed_when_post_dispatch_prepare_fails" in event_loop_test
assert "hev_event_source_add_fd (source, -1, EPOLLIN)" in event_loop_test
assert "hev_event_source_get_loop (source)" in event_loop_test

forwarder_constructor = function_body(
    forwarder_core, "hev_dns_forwarder_new (HevEventLoop *loop"
)
assert "if (!loop || !addr || !*addr || !port || !*port || !upstream)" in forwarder_constructor
assert "hev_dns_forwarder_parse_port (" in forwarder_constructor

# Constructor dependency hooks must exercise the real production constructor.
assert "#ifdef HEV_DNS_FORWARDER_TESTING" in forwarder_core
for operation in ("GETADDRINFO", "SOCKET", "IOCTL", "SETSOCKOPT", "BIND",
                  "FREEADDRINFO", "CLOSE", "EVENT_SOURCE_FDS_NEW",
                  "EVENT_SOURCE_TIMEOUT_NEW", "EVENT_SOURCE_ADD_FD",
                  "EVENT_LOOP_ADD_SOURCE", "EVENT_LOOP_DEL_SOURCE",
                  "EVENT_SOURCE_UNREF"):
    assert "DNS_FORWARDER_" + operation in forwarder_core
for failure_case in ("FAIL_GETADDRINFO", "FAIL_SOCKET", "FAIL_IOCTL",
                     "FAIL_SETSOCKOPT", "FAIL_BIND", "FAIL_LISTENER_SOURCE_NEW",
                     "FAIL_LISTENER_SOURCE_ADD_FD",
                     "FAIL_LISTENER_SOURCE_REGISTER", "FAIL_TIMEOUT_SOURCE_NEW",
                     "FAIL_TIMEOUT_SOURCE_REGISTER"):
    assert failure_case in forwarder_init_test
assert "open_fd_count()" in forwarder_init_test
assert "dns_forwarder_test_event_loop_del_source" in forwarder_init_hooks
assert "inet_aton (upstream, &upstream_addr)" in forwarder_constructor
assert forwarder_constructor.index("DNS_FORWARDER_GETADDRINFO (") < forwarder_constructor.index("DNS_FORWARDER_SOCKET (")
assert "if (0 > DNS_FORWARDER_IOCTL (self->listen_fd, FIONBIO" in forwarder_constructor
assert "if (0 > DNS_FORWARDER_SETSOCKOPT (self->listen_fd, SOL_SOCKET, SO_REUSEADDR" in forwarder_constructor
assert "if (0 != DNS_FORWARDER_BIND (self->listen_fd" in forwarder_constructor
assert "if (!DNS_FORWARDER_EVENT_SOURCE_ADD_FD (" in forwarder_constructor
assert forwarder_constructor.count("if (!DNS_FORWARDER_EVENT_LOOP_ADD_SOURCE (") == 2
assert forwarder_constructor.count("DNS_FORWARDER_EVENT_SOURCE_GET_LOOP (") == 2
assert "DNS_FORWARDER_EVENT_LOOP_DEL_SOURCE (loop, self->timeout_source)" in forwarder_constructor
assert "DNS_FORWARDER_EVENT_LOOP_DEL_SOURCE (loop, self->listener_source)" in forwarder_constructor
assert "DNS_FORWARDER_FREEADDRINFO (addr_ip);" in forwarder_constructor
assert "DNS_FORWARDER_CLOSE (self->listen_fd);" in forwarder_constructor
assert "HEV_MEMORY_ALLOCATOR_FREE (self);" in forwarder_constructor

assert '#include "hev-dns-forwarder-policy.h"' in forwarder_core
assert re.search(r"hev_dns_forwarder_parse_port\s*\(\s*upstream_port\s*,\s*&parsed_upstream_port\s*\)", forwarder_core)
assert "htons (parsed_upstream_port)" in forwarder_core
assert "atoi (upstream_port)" not in forwarder_core
event_source_constructor = function_body(event_source_core, "hev_event_source_new (")
assert "memset (&self->funcs, 0, sizeof (self->funcs));" in event_source_constructor
assert event_source_constructor.index("memset (&self->funcs") < event_source_constructor.index("if (funcs)")
assert "test_default_event_source_functions_are_initialized" in event_loop_test

event_source_name_setter = function_body(event_source_core, "hev_event_source_set_name (")
assert "strlen (name) + 1" in event_source_name_setter
assert "HEV_MEMORY_ALLOCATOR_ALLOC (name_length)" in event_source_name_setter
assert "memcpy (new_name, name, name_length)" in event_source_name_setter
assert event_source_name_setter.index("memcpy (new_name") < event_source_name_setter.index("HEV_MEMORY_ALLOCATOR_FREE (old_name)")
assert "test_event_source_name_storage_is_safe" in event_loop_test
assert "add_signal_source (loop, SIGINT)" in main_core
assert "add_signal_source (loop, SIGTERM)" in main_core
signal_setup = function_body(main_core, "add_signal_source (HevEventLoop *loop, int signal_number)")
assert "hev_event_source_signal_new (signal_number)" in signal_setup
assert "if (!hev_event_loop_add_source (loop, source))" in signal_setup
assert "test_sigterm_is_consumed_by_event_source" in event_loop_test
signal_constructor = function_body(signal_source, "hev_event_source_signal_new (int signal)")
assert "sigemptyset (&mask)" in signal_constructor
assert "sigaddset (&mask, signal)" in signal_constructor
assert "sigprocmask (SIG_BLOCK, &mask, &old_mask)" in signal_constructor
assert "DNS_EVENT_SOURCE_SIGNALFD (-1, &mask, SFD_NONBLOCK)" in signal_constructor
assert "restore_signal_mask (&mask, &old_mask, was_blocked, saved_errno)" in signal_constructor
assert "SIG_UNBLOCK, mask, NULL" in signal_source
assert "SIG_SETMASK, old_mask, NULL" in signal_source
signal_finalize = function_body(
    signal_source,
    "static void\nhev_event_source_signal_finalize (HevEventSource *source)\n{"
)
assert "self->restore_signal_mask_on_finalize" in signal_finalize
assert "SIG_UNBLOCK, &self->signal_mask, NULL" in signal_finalize
assert "self->restore_signal_mask_on_finalize = 0" in signal_constructor
assert signal_constructor.index("self->restore_signal_mask_on_finalize = 0") < signal_constructor.index("DNS_EVENT_SOURCE_SIGNAL_ADD_FD (")
assert "self->signal_mask = mask" in signal_constructor
assert "self->restore_signal_mask_on_finalize = (0 == was_blocked)" in signal_constructor
assert "test_signal_source_finalize_preserves_preblocked_signal" in event_loop_test
assert "dns_event_source_signal_test_signalfd" in signal_test_hooks
assert "dns_event_source_signal_test_add_fd" in signal_test_hooks

listener = function_body(
    forwarder_core,
    "listener_source_handler (HevEventSourceFD *fd, void *data)\n{"
)
session_new = function_body(
    session_core, "hev_dns_session_new (int fd, struct sockaddr_in *upstream,"
)
assert "for (;;)" in listener
assert "MSG_PEEK | MSG_DONTWAIT" in listener
assert "hev_dns_forwarder_udp_drain_action" in listener
assert "HEV_DNS_FORWARDER_UDP_DRAIN_RETRY" in listener
assert "fd->revents &= ~EPOLLIN" in listener
assert listener.index("hev_slist_append") < listener.index("hev_event_loop_add_source")
assert "if (!session)" in listener
assert "if (!source)" in listener
assert "if (!new_sessions)" in listener
assert "hev_slist_remove" in listener
assert "hev_dns_session_start (session)" in listener
assert "if (!self->forward_buffer || !self->backward_buffer)" in session_new
assert "hev_dns_session_unref (self)" in session_new
session_connect = function_body(session_core, "static void\ndns_do_connect (")
assert "DNS_SESSION_IOCTL" in session_connect
assert "if (!self->source)" in session_connect
assert "DNS_SESSION_EVENT_SOURCE_ADD_FD" in session_connect
assert "if (!self->remote_fd)" in session_connect
assert session_connect.index("if (!self->remote_fd)") < session_connect.index("DNS_SESSION_CONNECT")
assert "test_session_connect_setup_failures" in forwarder_init_test
assert "SESSION_FAIL_IOCTL" in forwarder_init_test
assert "SESSION_FAIL_ADD_FD" in forwarder_init_test
assert "SESSION_FAIL_CONNECT" in forwarder_init_test
assert "hev_dns_session_sendmsg_no_sigpipe" in session_io_policy
assert "sendmsg(fd, message, MSG_NOSIGNAL)" in session_io_policy
assert "hev_dns_session_recvmsg_retry_eintr" in session_io_policy
assert "recvmsg(fd, message, 0)" in session_io_policy
assert "while (result < 0 && errno == EINTR)" in session_io_policy
assert "test_sendmsg_to_closed_peer_does_not_raise_sigpipe" in session_io_test
assert "assert(errno == EPIPE)" in session_io_test
assert "hev_dns_session_datagram_truncated" in session_io_policy
assert "MSG_TRUNC" in session_io_policy
read_data = function_body(session_core, "read_data (int fd, HevRingBuffer *buffer, struct sockaddr_in *addr)")
assert "addr &&" in read_data
assert "hev_dns_session_datagram_truncated (&mh)" in read_data
assert "errno = EMSGSIZE" in read_data
assert "test_truncated_udp_datagrams_are_detected" in session_io_test
assert "HEV_DNS_SESSION_BUFFER_SIZE (4096U + 2U)" in session_io_policy
assert "hev_dns_session_response_action" in session_core
assert "HEV_DNS_SESSION_RESPONSE_TOO_LARGE" in session_core
assert "self->step = STEP_CLOSE_SESSION" in session_core
assert "hev_ring_buffer_new (HEV_DNS_SESSION_BUFFER_SIZE)" in session_core
assert "test_dns_response_frame_capacity_policy" in session_io_test
assert "hev_dns_session_read_frame_length" in session_io_policy
assert "memcpy(prefix + copied" in session_io_policy
response_reader = function_body(session_core, "dns_read_response (HevDNSSession *self)")
assert "hev_dns_session_read_frame_length" in response_reader
assert "plen = iovec[0].iov_base" not in response_reader
assert "test_tcp_dns_frame_length_handles_ring_wrap" in session_io_test
assert "HEV_DNS_SESSION_MIN_MESSAGE_SIZE 12U" in session_io_policy
assert "hev_dns_session_message_size_valid" in session_io_policy
assert "!hev_dns_session_message_size_valid ((size_t)size)" in session_core
assert "!hev_dns_session_message_size_valid (frame_length)" in session_core
assert "test_dns_message_size_policy" in session_io_test
assert "hev_dns_forwarder_udp_drain_action(-1, EINTR)" in forwarder_policy_test
assert "hev_dns_forwarder_udp_drain_action(0, 0)" in forwarder_policy_test

assert "value > 65535" in forwarder_policy
for port_case in ('"1"', '"53"', '"00053"', '"65535"', '"0"', '"65536"', '"-1"', '"+53"', '"53x"'):
    assert port_case in forwarder_policy_test

# CLI startup failures must be visible to init/supervisor and release all owned args.
assert "if (!loop)" in main_core
assert "if (!source)" in main_core
assert "if (!hev_event_loop_add_source (loop, source))" in main_core
assert "if (!forwarder)" in main_core
assert "exit_status = 1;" in main_core
assert "dns_port_allocated = 1;" in main_core
assert "dns_port = dns_delimiter + 1;" in main_core
assert "if (dns_port_allocated)" in main_core
assert "free (dns_port);" in main_core
assert "hev_event_source_unref (source);" in main_core
assert "hev_event_loop_unref (loop);" in main_core
assert "hev_dns_forwarder_unref (forwarder);" in main_core

print("DNS Forwarder push/pull_request path filters: PASS")
