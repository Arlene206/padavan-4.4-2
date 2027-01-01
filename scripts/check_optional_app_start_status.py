#!/usr/bin/env python3
from pathlib import Path
import os
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
AUTOSTART_SCRIPT = ROOT / "trunk/user/scripts/files/usr/bin/autostart.sh"
AUTOSTART_TEST = ROOT / "trunk/user/scripts/tests/autostart_optional_start_status.sh"
SCUT_SCRIPT = ROOT / "trunk/user/scutclient/scripts/scutclient.sh"
MENTOHUST_SCRIPT = ROOT / "trunk/user/mentohust/scripts/mentohust.sh"
PROCESS_LIFECYCLE_LIB = ROOT / "trunk/user/shared/scripts/process_lifecycle.sh"
PROCESS_LIFECYCLE_TEST = ROOT / "trunk/user/shared/tests/process_lifecycle.sh"
SHARED_MAKEFILE = ROOT / "trunk/user/shared/Makefile"
VLM_SCRIPT = ROOT / "trunk/user/vlmcsd/vlmcsd.sh"
RC_SERVICES_SOURCE = ROOT / "trunk/user/rc/src/services.c"
SHADOWSOCKS_SCRIPT = ROOT / "trunk/user/shadowsocks/scripts/shadowsocks.sh"
OPTIONAL_DAEMON_POLICY = ROOT / "trunk/user/rc/src/optional_daemon_policy.h"
RC_SOURCE = ROOT / "trunk/user/rc/src/rc.c"
IAPPD_SCRIPT = ROOT / "trunk/user/ralinkiappd/iappd.sh"
ARIA2_SCRIPT = ROOT / "trunk/user/aria2/aria.sh"
ARIA2_MAKEFILE = ROOT / "trunk/user/aria2/Makefile"
ARIA2_NVRAM_TEST = ROOT / "trunk/user/aria2/tests/aria2_nvram_read_fail_closed.sh"
IAPPD_TEST = ROOT / "trunk/user/ralinkiappd/tests/iappd_lifecycle.sh"
IAPPD_MAKEFILE = ROOT / "trunk/user/ralinkiappd/Makefile"
PROCESS_WORKFLOW = ROOT / ".github/workflows/process-lifecycle-regression.yml"


def check_autostart_seed_staging_avoids_unavailable_mktemp():
    source = AUTOSTART_SCRIPT.read_text()
    start = source.index("autostart_seed_storage_script()")
    end = source.index("\n# ap relay monitor", start)
    helper = source[start:end]
    test = AUTOSTART_TEST.read_text()
    test = AUTOSTART_TEST.read_text()
    assert "mktemp" not in helper
    assert 'mkdir -m 700 "$_autostart_stage_dir"' in helper
    assert '"${_autostart_destination}.stage.$$.${_autostart_attempt}"' in helper
    assert "autostart_seed_cleanup_stage" in helper
    assert 'cat > "$TMP_DIR/bin/mktemp"' in test
    assert "exit 127" in test
    assert "packaged sh_ezscript default was not seeded without mktemp" in test
    print("autostart default seeding without unavailable mktemp applet: PASS")


def check_shadowsocks_autostart_avoids_duplicate_boot_start():
    source = AUTOSTART_SCRIPT.read_text()
    test = AUTOSTART_TEST.read_text()
    start = source.index('if autostart_nvram_enabled ss_enable; then')
    end_marker = "\n\nif autostart_nvram_enabled sdns_enable; then"
    end = source.index(end_marker, start)
    block = source[start:end]
    status_probe = block.index('/usr/bin/shadowsocks.sh status')
    absent_case = block.index('3)')
    start_call = block.index('run_optional_protected_listener_start "Shadowsocks" "shadowsocks"')
    unknown_case = block.index('4)')
    assert status_probe < absent_case < start_call < unknown_case
    assert '/usr/bin/shadowsocks.sh start' not in block
    assert 'Shadowsocks 已由路由启动阶段启动，跳过重复启动' in block
    assert 'Shadowsocks 进程状态未知 (status=4)，拒绝重复启动' in block
    for token in (
        'SHADOWSOCKS_STATUS=0',
        'SHADOWSOCKS_STATUS=3',
        'SHADOWSOCKS_STATUS=4',
        'duplicated the Shadowsocks workers already launched by RC',
        'confirmed-absent Shadowsocks was not queued through PID 1',
        'autostart bypassed PID 1 for Shadowsocks',
        'protected-listener:shadowsocks',
        'UNKNOWN process inventory',
    ):
        assert token in test, 'missing Shadowsocks autostart regression: ' + token
    print('Shadowsocks late autostart avoids duplicate RC boot workers: PASS')


def executable(path, content):
    path.write_text(content)
    path.chmod(0o755)


def mock_bin(directory):
    directory.mkdir()
    executable(directory / "logger", """#!/bin/sh
printf '%s\\n' "$*" >> "$MOCK_LOG"
exit 0
""")
    return directory


def run(command, env, timeout=10):
    return subprocess.run(
        command, env=env, text=True, stdout=subprocess.PIPE,
        stderr=subprocess.PIPE, timeout=timeout, check=False
    )


def extract_c_function_body(source, signature):
    """Return one C function body while ignoring braces in comments and literals."""
    signature_start = source.index(signature)
    opening = source.index("{", signature_start)
    depth = 0
    state = "code"
    quote = ""
    index = opening

    while index < len(source):
        char = source[index]
        next_char = source[index + 1] if index + 1 < len(source) else ""

        if state == "code":
            if char == "/" and next_char == "*":
                state = "block_comment"
                index += 2
                continue
            if char == "/" and next_char == "/":
                state = "line_comment"
                index += 2
                continue
            if char in ("'", '"'):
                quote = char
                state = "quoted"
            elif char == "{":
                depth += 1
            elif char == "}":
                depth -= 1
                if depth == 0:
                    return source[opening + 1:index]
        elif state == "quoted":
            if char == "\\":
                index += 2
                continue
            if char == quote:
                state = "code"
        elif state == "line_comment":
            if char == "\n":
                state = "code"
        elif state == "block_comment":
            if char == "*" and next_char == "/":
                state = "code"
                index += 2
                continue

        index += 1

    raise AssertionError(f"unterminated C function body: {signature}")


def check_dns_forwarder_rc_shutdown_registration():
    services = RC_SERVICES_SOURCE.read_text()
    start_body = extract_c_function_body(
        services, "start_services_once(int is_ap_mode, int *fatal_rollback_status,"
    )
    stop_body = extract_c_function_body(services, "stop_services_internal(int stopall, int stop_usb_printer)")

    start_guard = start_body.index("#if defined(APP_DNSFORWARDER)")
    start_end = start_body.index("#endif", start_guard)
    start_block = start_body[start_guard:start_end]
    assert "start_dnsforwarder()" in start_block
    start_call = start_block.index("dnsforwarder_start_status = start_dnsforwarder();")
    errno_capture = start_block.index("dnsforwarder_start_errno = errno;", start_call)
    aggregate_call = start_block.index("rc_service_start_status_with_errno(", errno_capture)
    aggregate = "".join(start_block[aggregate_call:].split())
    assert "start_status,dnsforwarder_start_status,dnsforwarder_start_errno" in aggregate

    stop_guard = stop_body.index("#if defined(APP_DNSFORWARDER)")
    stop_end = stop_body.index("#endif", stop_guard)
    stop_block = stop_body[stop_guard:stop_end]
    assert 'RECORD_SERVICE_STOP(&stop_status, &stop_errno, "DNS Forwarder", stop_dnsforwarder());' in stop_block
    assert "errno = stop_errno;" in stop_body
    assert stop_body.index("return stop_status;") > stop_guard

    stop_wrapper = extract_c_function_body(services, "stop_dnsforwarder(void)")
    start_wrapper = extract_c_function_body(services, "start_dnsforwarder(void)")
    restart_wrapper = extract_c_function_body(services, "restart_dnsforwarder(void)")
    action_helper = extract_c_function_body(
        services, "dns_forwarder_run_action(const char *action)"
    )

    for wrapper, action in (
        (stop_wrapper, "stop"),
        (start_wrapper, "start"),
        (restart_wrapper, "restart"),
    ):
        assert f'return dns_forwarder_run_action("{action}");' in wrapper

    launch_call = 'launch_status = eval("/usr/bin/dns-forwarder.sh", action);'
    errno_clear = action_helper.index("errno = 0;")
    launch_at = action_helper.index(launch_call)
    errno_capture = action_helper.index("launch_errno = errno;", launch_at)
    success_gate = action_helper.index("if (launch_status == 0)", errno_capture)
    normalize = action_helper.index("failure_errno = rc_service_eval_failure_errno(", success_gate)
    diagnostic = action_helper.index("logmessage(LOGNAME,", normalize)
    errno_restore = action_helper.index("errno = failure_errno;", diagnostic)
    failure_return = action_helper.index("return failure_errno;", errno_restore)
    assert errno_clear < launch_at < errno_capture < success_gate < normalize
    assert normalize < diagnostic < errno_restore < failure_return
    assert "return launch_status;" not in action_helper

    rc_source = RC_SOURCE.read_text()
    shutdown_body = extract_c_function_body(rc_source, "shutdown_router(int level)")
    assert "service_stop_status = stop_services(use_halt);" in shutdown_body
    assert "service_stop_status == 0" in shutdown_body

    firmware_update_body = extract_c_function_body(rc_source, "flash_firmware(void)")
    upnp_stop_call = "upnp_stop_status = stop_upnp();"
    services_stop_call = "service_stop_status = stop_services_without_usb_printer(0);"
    stop_failure = "if (upnp_stop_status != 0 || service_stop_status != 0 ||"
    assert upnp_stop_call in firmware_update_body
    assert services_stop_call in firmware_update_body
    assert firmware_update_body.index(upnp_stop_call) < firmware_update_body.index(services_stop_call)
    assert stop_failure in firmware_update_body
    assert "MiniUPnPd did not stop" in firmware_update_body
    assert "UPnP, checked services, or KMS DNS convergence failed" in firmware_update_body
    dns_refresh_call = "vlmcsd_dns_stop_refresh_status = restart_dhcpd();"
    assert dns_refresh_call in firmware_update_body
    assert "vlmcsd_dns_stop_refresh_status != 0" in firmware_update_body
    assert firmware_update_body.index(services_stop_call) < firmware_update_body.index(dns_refresh_call) < firmware_update_body.index(stop_failure)
    stop_errno_capture = "saved_errno = firmware_update_stop_first_errno("
    assert stop_errno_capture in firmware_update_body
    # VPN client/server, lifecycle-lock release, UPnP, transactional USB printer,
    # checked services, KMS DNS convergence and PPPoE relay each capture results.
    # WAN/AP authenticators stay up.
    assert firmware_update_body.count(stop_errno_capture) == 8
    assert "stop_auth_eapol();" not in firmware_update_body
    assert "stop_auth_kabinet();" not in firmware_update_body
    assert "stop_8021x_all();" not in firmware_update_body
    service_stop_position = firmware_update_body.index(services_stop_call)
    service_errno_position = firmware_update_body.index(
        stop_errno_capture, service_stop_position
    )
    assert service_stop_position < service_errno_position
    assert "saved_errno ? saved_errno : EIO" in firmware_update_body
    assert (
        "rc_service_lifecycle_restore_errno(saved_errno > 0 ? saved_errno : EIO);"
        in firmware_update_body
    )
    assert firmware_update_body.index(stop_failure) < firmware_update_body.index("storage_time_status = storage_save_time(60)")
    assert firmware_update_body.index(stop_failure) < firmware_update_body.index('flash_status = eval("/tmp/mtd_write"')
    print("DNS Forwarder RC shutdown registration and failure gates: PASS")


def check_ralink_iappd_rc_shutdown_registration():
    services = RC_SERVICES_SOURCE.read_text()
    start_body = extract_c_function_body(
        services, "start_services_once(int is_ap_mode, int *fatal_rollback_status,"
    )
    stop_body = extract_c_function_body(services, "stop_services_internal(int stopall, int stop_usb_printer)")

    assert 'system("/usr/bin/iappd.sh restart")' in start_body
    assert 'system("/usr/bin/iappd.sh test")' in start_body

    stop_call = (
        'RECORD_SERVICE_STOP(&stop_status, &stop_errno, "Ralink IAPP", '
        'stop_ralink_iappd_script());'
    )
    stop_compact = "".join(stop_body.split())
    assert "".join(stop_call.split()) in stop_compact
    assert stop_body.index("stop_ralink_iappd_script()") < stop_body.index(
        "return stop_status;"
    )

    iappd_stop = extract_c_function_body(
        services, "stop_ralink_iappd_script(void)"
    )
    stop_command = 'wait_status = system("/usr/bin/iappd.sh stop");'
    stop_command_at = iappd_stop.index(stop_command)
    stop_errno_capture = iappd_stop.index("wait_errno = errno;", stop_command_at)
    stop_normalize = iappd_stop.index(
        "status = rc_service_system_command_status(wait_status, wait_errno);",
        stop_errno_capture,
    )
    stop_errno_restore = iappd_stop.index("errno = status;", stop_normalize)
    stop_return = iappd_stop.index("return status;", stop_errno_restore)
    assert "int wait_status, wait_errno, status;" in iappd_stop
    assert iappd_stop.index("errno = 0;") < stop_command_at
    assert (
        stop_command_at < stop_errno_capture < stop_normalize
        < stop_errno_restore < stop_return
    )

    makefile = IAPPD_MAKEFILE.read_text()
    assert "$(INSTALL_BIN) ./iappd.sh $(ROMFSDIR)/usr/bin/iappd.sh" in makefile
    script_source = IAPPD_SCRIPT.read_text()
    for token in (
        "iappd_process_identity()",
        "/sbin/ralinkiappd",
        "start_time",
        'kill "-$signal_name" "$pid"',
        "iappd_signal_snapshot TERM",
        "iappd_signal_snapshot KILL",
    ):
        assert token in script_source, f"Ralink IAPP process identity contract missing {token}"
    assert "killall -q ralinkiappd" not in script_source

    script_test = IAPPD_TEST.read_text()
    for token in (
        "unavailable process inventory",
        "unreadable process stat",
        "zombie process",
        "same-name non-daemon process",
        "unreadable executable identity",
        "signal TERM 123",
        "launcher failure",
        "failed targeted signal lost daemon marker",
        "stop postcondition false positive",
        "restart ran after failed stop",
    ):
        assert token in script_test, f"Ralink IAPP regression missing {token}"

    workflow = PROCESS_WORKFLOW.read_text()
    assert '"trunk/user/ralinkiappd/iappd.sh"' in workflow
    assert '"trunk/user/ralinkiappd/tests/iappd_lifecycle.sh"' in workflow
    assert "sh trunk/user/ralinkiappd/tests/iappd_lifecycle.sh" in workflow

    for path in (IAPPD_SCRIPT, IAPPD_TEST):
        syntax = run(["/bin/sh", "-n", str(path)], os.environ.copy())
        assert syntax.returncode == 0, syntax.stderr
    result = run(["/bin/sh", str(IAPPD_TEST)], os.environ.copy())
    assert result.returncode == 0, result.stderr
    assert "Ralink IAPP daemon lifecycle regressions: PASS" in result.stdout
    print("Ralink IAPP RC shutdown registration and lifecycle regression: PASS")


def check_vlmcsd():
    source = VLM_SCRIPT.read_text()
    assert '. "$PROCESS_LIFECYCLE_LIB" || exit 127' in source
    assert "pl_lifecycle_lock_acquire vlmcsd" in source
    assert "pl_lifecycle_lock_release" in source
    assert 'vlmcsd_run_locked "$1"' in source
    assert 'vlmcsd 8>&- -A 30d -R 30d' in source
    assert "pl_process_state vlmcsd" in source
    assert "pl_wait_started vlmcsd 1 4 1" in source
    assert "pl_stop_named vlmcsd 3 2" in source
    assert 'vlmcsd_start_rollback "$readiness_status"' in source
    assert "vlmcsd_start_rollback()" in source
    rollback_start = source.index("vlmcsd_start_rollback()")
    rollback_end = source.index("\n}\n\nfunc_start()", rollback_start)
    rollback_body = source[rollback_start:rollback_end]
    assert rollback_body.count("if func_stop; then") == 2
    assert 'while [ "$vlmcsd_rollback_attempt" -lt 3 ]' in rollback_body
    assert "if sleep 1; then" in rollback_body
    assert "if pl_process_state vlmcsd; then" in rollback_body
    assert "vlmcsd_rollback_unknown" in rollback_body
    assert "UNKNOWN in any grace probe" in rollback_body
    assert "confirmed absence after grace window" in rollback_body
    assert "startup rollback incomplete" in rollback_body
    assert 'return "$vlmcsd_rollback_primary_status"' in rollback_body
    restart_start = source.index("func_restart()")
    restart_end = source.index("\n}\n\n# Keep process inventory", restart_start)
    restart_body = source[restart_start:restart_end]
    assert "if func_stop; then" in restart_body
    assert "pl_process_state vlmcsd" in restart_body
    assert "1)" in restart_body and "0)" in restart_body
    assert restart_body.index("pl_process_state vlmcsd") < restart_body.index("func_start")
    assert 'return "$restart_stop_status"' in restart_body
    locked_start = source.index("vlmcsd_run_locked()")
    locked_end = source.index("\n}\n\ncase ", locked_start)
    locked_body = source[locked_start:locked_end]
    assert 'restart)func_restart||vlmcsd_action_status=$?;;' in "".join(locked_body.split())

    services = RC_SERVICES_SOURCE.read_text()
    restart_c = extract_c_function_body(services, "restart_vlmcsd(void)")
    compact_restart_c = "".join(restart_c.split())
    assert 'service_enabled_mode_status("vlmcsd","vlmcsd_enable",&enabled);' in compact_restart_c
    assert "if(enabled!=1)returnstop_vlmcsd();" in compact_restart_c
    assert 'services_protected_listener_start_status("vlmcsd")' in compact_restart_c
    assert 'services_eval_script_action_status("vlmcsd","/usr/bin/vlmcsd.sh","restart")' in compact_restart_c
    assert "start_vlmcsd_with_mode" not in compact_restart_c
    assert "stop_status" not in compact_restart_c

    action_guard = '#if defined(APP_SCUT) || defined(APP_MENTOHUST) || defined(APP_SHADOWSOCKS) || defined(APP_TTYD) || defined(APP_ZEROTIER) || defined(APP_ALDRIVER) || defined(APP_SMARTDNS) || defined(APP_DDNSTO) || defined(APP_VLMCSD)'
    assert action_guard in services
    action_helper = extract_c_function_body(services, "services_eval_script_action_status(")
    compact_action_helper = "".join(action_helper.split())
    action_at = compact_action_helper.index("launch_status=eval(script_path,action);")
    clear_errno_at = compact_action_helper.rfind("errno=0;", 0, action_at)
    capture_errno_at = compact_action_helper.index("launch_errno=errno;", action_at)
    normalize_at = compact_action_helper.index("failure_errno=rc_service_eval_failure_errno(", capture_errno_at)
    assert clear_errno_at < action_at < capture_errno_at < normalize_at

    shell_test = (ROOT / "trunk/user/vlmcsd/tests/vlmcsd_start_rollback.sh").read_text()
    for token in (
        "confirmed ABSENT did not permit restart",
        "RUNNING inventory authorized replacement start",
        "UNKNOWN inventory authorized replacement start",
        "vlmcsd restart keeps one cross-process lock",
    ):
        assert token in shell_test, f"VLMCSd restart regression missing {token}"

    start_start = source.index("func_start()")
    start_end = source.index("\n}\n\nfunc_stop()", start_start)
    start_body = source[start_start:start_end]
    launch_failure = start_body.index('vlmcsd_start_rollback "$launch_status"')
    launch_return = start_body.index('return "$launch_status"', launch_failure)
    assert launch_failure < launch_return

    with tempfile.TemporaryDirectory(prefix="vlmcsd-start-") as tmp:
        base = Path(tmp)
        lock_root = base / "locks"
        lock_root.mkdir(mode=0o700)
        bin_dir = mock_bin(base / "bin")
        executable(bin_dir / "logger", """#!/bin/sh
printf '%s\\n' "$*" >> "$MOCK_LOG"
case "$*" in
    *"startup timed out"*)
        if [ "${MOCK_LATE_CHILD_ON_TIMEOUT:-0}" = 1 ]; then
            echo running > "$MOCK_STATE_FILE"
        fi
        ;;
esac
exit 0
""")
        state = base / "state"
        state.write_text("absent")
        starts = base / "starts.log"
        sleeps = base / "sleeps.log"
        signal_log = base / "signals.log"
        executable(bin_dir / "vlmcsd", """#!/bin/sh
echo "$*" >> "$MOCK_START_LOG"
status="${MOCK_LAUNCH_STATUS:-0}"
[ "$status" -eq 0 ] || exit "$status"
[ -n "${MOCK_START_STATE:-}" ] && echo "$MOCK_START_STATE" > "$MOCK_STATE_FILE"
exit 0
""")
        proc_root = base / "proc"
        proc_one = proc_root / "1"
        proc_one.mkdir(parents=True)
        proc_stat_fields = " ".join(["0"] * 18 + ["1000"])
        (proc_one / "stat").write_text(
            f"1 (init) S {proc_stat_fields}\n"
        )
        executable(bin_dir / "pidof", """#!/bin/sh
case "$(cat "$MOCK_STATE_FILE")" in
    running)
        mkdir -p "$PL_PROC_ROOT/123"
        printf '123 (vlmcsd) S %s\\n' "$MOCK_PROC_STAT_FIELDS" > "$PL_PROC_ROOT/123/stat"
        echo 123; exit 0 ;;
    absent) rm -rf "$PL_PROC_ROOT/123"; exit 1 ;;
    unknown) exit 2 ;;
    *) exit 2 ;;
esac
""")
        executable(bin_dir / "sleep", """#!/bin/sh
echo "$1" >> "$MOCK_SLEEP_LOG"
exit "${MOCK_SLEEP_STATUS:-0}"
""")
        lifecycle_wrapper = base / "process_lifecycle_test.sh"
        lifecycle_wrapper.write_text(
            '. "' + str(PROCESS_LIFECYCLE_LIB) + '" || exit 127\n'
            + """pl_signal_pid()
{
    [ "$#" -eq 2 ] || return 2
    signal_name="$1"
    target_pid="$2"
    printf '%s:%s\\n' "$signal_name" "$target_pid" >> "$MOCK_SIGNAL_LOG"
    case "$signal_name" in
        TERM) next_state="$MOCK_TERM_STATE" ;;
        KILL) next_state="$MOCK_KILL_STATE" ;;
        *) return 2 ;;
    esac
    printf '%s\\n' "$next_state" > "$MOCK_STATE_FILE"
    case "$next_state" in
        absent) rm -rf "$PL_PROC_ROOT/$target_pid" ;;
        running)
            mkdir -p "$PL_PROC_ROOT/$target_pid"
            printf '%s (vlmcsd) S %s\\n' "$target_pid" "$MOCK_PROC_STAT_FIELDS" > "$PL_PROC_ROOT/$target_pid/stat" ;;
        *) return 2 ;;
    esac
    return "$MOCK_SIGNAL_STATUS"
}
"""
        )
        log = base / "logger.log"
        env = os.environ.copy()
        env.update({
            "PATH": str(bin_dir) + os.pathsep + env.get("PATH", ""),
            "MOCK_LOG": str(log),
            "MOCK_START_LOG": str(starts),
            "MOCK_SLEEP_LOG": str(sleeps),
            "MOCK_SIGNAL_LOG": str(signal_log),
            "MOCK_STATE_FILE": str(state),
            "MOCK_LAUNCH_STATUS": "23",
            "MOCK_SIGNAL_STATUS": "0",
            "MOCK_TERM_STATE": "absent",
            "MOCK_KILL_STATE": "absent",
            "MOCK_PROC_STAT_FIELDS": proc_stat_fields,
            "PL_PROC_ROOT": str(proc_root),
            "PROCESS_LIFECYCLE_LIB": str(lifecycle_wrapper),
            "PL_LIFECYCLE_LOCK_ROOT": str(lock_root),
        })

        # The detached launcher must preserve its own failure status.
        failed = run(["/bin/sh", str(VLM_SCRIPT), "start"], env)
        assert failed.returncode == 23, (
            f"vlmcsd must propagate launcher status 23, got "
            f"{failed.returncode}: {failed.stderr}"
        )
        assert "launch failed (status=23)" in log.read_text()
        assert len(sleeps.read_text().splitlines()) == 3, "failed launcher must run only the three rollback grace probes"

        # A successful daemon fork is not proof the detached process survived.
        log.write_text("")
        env["MOCK_LAUNCH_STATUS"] = "0"
        env["MOCK_START_STATE"] = "running"
        state.write_text("absent")
        started = run(["/bin/sh", str(VLM_SCRIPT), "start"], env)
        assert started.returncode == 0, (started.stderr, started.stdout, log.read_text())
        assert "KMS Activation server is running." in log.read_text()
        assert len(starts.read_text().splitlines()) == 2

        # A pre-existing daemon is a no-op; do not start a duplicate.
        log.write_text("")
        state.write_text("running")
        starts_before = len(starts.read_text().splitlines())
        duplicate = run(["/bin/sh", str(VLM_SCRIPT), "start"], env)
        assert duplicate.returncode == 0, duplicate.stderr
        assert len(starts.read_text().splitlines()) == starts_before
        assert "already running" in log.read_text()

        # An UNKNOWN initial inventory must fail closed without launching.
        log.write_text("")
        state.write_text("unknown")
        unknown_preflight = run(["/bin/sh", str(VLM_SCRIPT), "start"], env)
        assert unknown_preflight.returncode == 2, unknown_preflight.stderr
        assert len(starts.read_text().splitlines()) == starts_before
        assert "state is unknown" in log.read_text()

        # If daemonization succeeds but no process appears, bounded readiness times out.
        log.write_text("")
        state.write_text("absent")
        del env["MOCK_START_STATE"]
        if sleeps.exists():
            sleeps.unlink()
        timeout = run(["/bin/sh", str(VLM_SCRIPT), "start"], env)
        assert timeout.returncode == 1, (
            f"vlmcsd accepted an absent daemon after launch: {timeout.returncode}"
        )
        assert "startup timed out" in log.read_text()
        assert len(sleeps.read_text().splitlines()) == 7, "four readiness waits plus three rollback grace probes must be bounded"

        # A child appearing after the last readiness probe is still owned by
        # this failed start attempt and must be stopped by its verified PID.
        log.write_text("")
        signal_log.write_text("")
        state.write_text("absent")
        sleeps.unlink()
        env["MOCK_LATE_CHILD_ON_TIMEOUT"] = "1"
        late_timeout = run(["/bin/sh", str(VLM_SCRIPT), "start"], env)
        assert late_timeout.returncode == 1, (
            f"vlmcsd rollback changed the primary timeout status: {late_timeout.returncode}"
        )
        assert state.read_text().strip() == "absent", "late vlmcsd child survived readiness rollback"
        assert signal_log.read_text().splitlines() == ["TERM:123"], (
            f"late vlmcsd child was not stopped by its verified PID: "
            f"signals={signal_log.read_text()!r}, state={state.read_text()!r}, "
        )
        assert "startup rollback confirmed absence after grace window" in log.read_text()
        assert len(sleeps.read_text().splitlines()) == 7
        env["MOCK_LATE_CHILD_ON_TIMEOUT"] = "0"

        # UNKNOWN during readiness is distinct from a confirmed absence timeout.
        log.write_text("")
        state.write_text("absent")
        env["MOCK_START_STATE"] = "unknown"
        sleeps.unlink()
        unknown_ready = run(["/bin/sh", str(VLM_SCRIPT), "start"], env)
        assert unknown_ready.returncode == 2, unknown_ready.stderr
        assert "could not be verified" in log.read_text()
        assert len(sleeps.read_text().splitlines()) == 4, "UNKNOWN readiness plus rollback grace probes must remain bounded"
        assert signal_log.read_text().splitlines() == ["TERM:123"], (
            "UNKNOWN readiness rollback must not signal an unverified process"
        )
        assert "startup rollback incomplete (status=2 state=2 unknown=1)" in log.read_text()

        # Stop must wait for the verified postcondition, even if the
        # PID-scoped signal primitive reports an error after the process exits.
        log.write_text("")
        signal_log.write_text("")
        state.write_text("running")
        env["MOCK_TERM_STATE"] = "absent"
        env["MOCK_SIGNAL_STATUS"] = "17"
        stopped = run(["/bin/sh", str(VLM_SCRIPT), "stop"], env)
        assert stopped.returncode == 0, stopped.stderr
        assert state.read_text().strip() == "absent"
        assert "stopped." in log.read_text()
        assert signal_log.read_text().splitlines() == ["TERM:123"]

        # A failed stop must prevent restart from launching a second daemon.
        log.write_text("")
        state.write_text("running")
        env["MOCK_TERM_STATE"] = "running"
        env["MOCK_KILL_STATE"] = "running"
        env["MOCK_SIGNAL_STATUS"] = "0"
        signal_log.write_text("")
        starts_before = len(starts.read_text().splitlines())
        restart = run(["/bin/sh", str(VLM_SCRIPT), "restart"], env)
        assert restart.returncode == 1, (
            f"vlmcsd restart ignored a stuck daemon: {restart.returncode}"
        )
        assert len(starts.read_text().splitlines()) == starts_before, (
            "vlmcsd restart launched after stop postcondition failed"
        )
        assert "restart aborted" in log.read_text().lower()
        assert signal_log.read_text().splitlines() == ["TERM:123", "KILL:123"]


def check_rc_optional_daemon_enable_reads():
    services = RC_SERVICES_SOURCE.read_text()
    reader = extract_c_function_body(
        services, "\nservice_enabled_mode_status(const char *service_name"
    )
    assert "nvram_get_checked(nvram_key, &value)" in reader
    assert "rc_wan_nvram_read_int_status(" in reader
    assert "rc_service_enabled_mode_decide(" in reader
    assert "preserving existing daemon state" in reader

    rollback_helper = extract_c_function_body(
        services, "optional_daemon_rollback_failed_start("
    )
    rollback_stop = extract_c_function_body(
        services, "optional_daemon_rollback_stop(void *context)"
    )
    rollback_scan = extract_c_function_body(
        services, "optional_daemon_rollback_scan(void *context, int *scan_error)"
    )
    rollback_wait = extract_c_function_body(
        services, "optional_daemon_rollback_wait(void *context, unsigned int seconds)"
    )
    rollback_compact = "".join(rollback_helper.split())
    assert "detached_daemon_start_rollback_with_grace_ops_and_errno(" in rollback_compact
    assert "intstop_status=0;" in rollback_compact
    assert "intstop_errno=0;" in rollback_compact
    assert "&stop_status,&stop_errno,&final_state,&scan_error" in rollback_compact
    assert "stop_errno=%d" in rollback_helper
    assert "optional_daemon_rollback_stop" in rollback_helper
    assert "optional_daemon_rollback_scan" in rollback_helper
    assert "optional_daemon_rollback_wait" in rollback_helper
    assert "PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS" in rollback_helper
    assert "3U" in rollback_helper
    assert "PROCESS_PRESENCE_UNKNOWN" in rollback_helper
    assert "errno = saved_errno;" in rollback_helper
    assert "return result;" in rollback_helper
    assert "return kill_services(service_names, 3, 1);" in rollback_stop
    assert "optional_daemon_presence((const char *)context, scan_error)" in rollback_scan
    assert "return service_wait_seconds(seconds);" in rollback_wait
    rollback_call = rollback_compact.index(
        "detached_daemon_start_rollback_with_grace_ops_and_errno("
    )
    assert (
        rollback_call
        < rollback_compact.index("saved_errno=errno;", rollback_call)
        < rollback_compact.index("errno=saved_errno;", rollback_call)
        < rollback_compact.index("returnresult;", rollback_call)
    )

    # Public lifecycle entry points own their cross-process locks; the
    # lock-held implementation retains the checked NVRAM preflight.
    infosvr_wrapper = extract_c_function_body(services, "start_infosvr(void)")
    infosvr_acquire = infosvr_wrapper.index("infosvr_lifecycle_lock_acquire();")
    infosvr_start = infosvr_wrapper.index("start_infosvr_unlocked();")
    infosvr_release = infosvr_wrapper.index("infosvr_lifecycle_lock_release(lock_fd)")
    assert infosvr_acquire < infosvr_start < infosvr_release

    crond_wrapper = extract_c_function_body(services, "start_crond(void)")
    crond_acquire = crond_wrapper.index("crond_lifecycle_lock_acquire();")
    crond_start = crond_wrapper.index("start_crond_unlocked();")
    crond_finish = crond_wrapper.index('crond_lifecycle_lock_finish(lock_fd, status, "startup")')
    assert crond_acquire < crond_start < crond_finish

    for signature, key in (
        ("start_infosvr_unlocked(void)", "adsc_enable"),
        ("start_crond_unlocked(void)", "crond_enable"),
        ("start_rstats_unlocked(void)", "rstats_enable"),
        ("start_lltd_unlocked(void)", "lltd_enable"),
    ):
        start_body = extract_c_function_body(services, signature)
        compact_start = "".join(start_body.split())
        read_call = (
            'service_nvram_match_status("' + key + '","1",0,&enabled);'
        )
        assert read_call in compact_start, signature
        assert compact_start.index(read_call) < compact_start.index("if(config_status!=0)")
        assert compact_start.index("if(config_status!=0)") < compact_start.index("if(!enabled)")
        assert "nvram_invmatch(" not in start_body
        assert "nvram_match(" not in start_body
        assert "nvram_get_int(" not in start_body
        if key == "crond_enable":
            # The selector preflight is intentionally separate from the
            # enabled-only startup body so restart can preflight timezone
            # and configuration before it tears down a running scheduler.
            crond_enabled_start = extract_c_function_body(
                services, "start_crond_enabled_unlocked(int timezone_prepared)"
            )
            compact_crond_enabled_start = "".join(crond_enabled_start.split())
            assert 'service_nvram_match_status("crond_log","0",0,&debug_logging);' in compact_crond_enabled_start
            assert "cannot read crond logging mode" in crond_enabled_start
            assert "continuing with default logging" in crond_enabled_start

    # rstats publishes a PID/start-time identity only after allocation. A
    # process-name match is not a valid readiness signal for this daemon.
    rstats_start = extract_c_function_body(services, "start_rstats_unlocked(void)")
    compact_rstats_start = "".join(rstats_start.split())
    assert 'service_nvram_match_status("rstats_enable","1",0,&enabled);' in compact_rstats_start
    assert "if(config_status!=0)returnconfig_status;" in compact_rstats_start
    assert "if(!enabled)return0;" in compact_rstats_start
    assert "returnstart_rstats_enabled_unlocked();" in compact_rstats_start
    assert "optional_daemon_start_status(" not in compact_rstats_start

    rstats_start_impl = extract_c_function_body(services, "start_rstats_enabled_unlocked(void)")
    compact_rstats_start_impl = "".join(rstats_start_impl.split())
    assert "process_pidfile_read_identity(RSTATS_PID_FILE,\"rstats\",&identity)" in compact_rstats_start_impl
    assert 'optional_daemon_presence("rstats",&scan_error)' not in compact_rstats_start_impl
    assert "already_running=(start_status>0);" in compact_rstats_start_impl
    assert compact_rstats_start_impl.index("if(!already_running){") < compact_rstats_start_impl.index('eval("/sbin/rstats")')
    assert compact_rstats_start_impl.index("service_start_probe_wait(") < compact_rstats_start_impl.index("process_pidfile_read_identity(")
    assert "process_presence_start_postcondition(start_status,process_state)" in compact_rstats_start_impl
    assert "process_presence_start_retryable_unknown(process_state,start_errno)" in compact_rstats_start_impl
    assert "cannotverifyrstatsreadiness(errno=%d)" in compact_rstats_start_impl
    assert "existing rstats daemon did not publish a valid PID identity" in rstats_start_impl
    assert 'optional_daemon_rollback_failed_start("rstats",-1,ETIMEDOUT)' in compact_rstats_start_impl

    rstats_restart = extract_c_function_body(services, "restart_rstats_unlocked(void)")
    compact_rstats_restart = "".join(rstats_restart.split())
    assert compact_rstats_restart.index('service_nvram_match_status("rstats_enable","1",0,&enabled);') < compact_rstats_restart.index("stop_rstats_unlocked()")
    assert compact_rstats_restart.index("if(config_status!=0)returnconfig_status;") < compact_rstats_restart.index("stop_rstats_unlocked()")
    stop_call = compact_rstats_restart.index("stop_rstats_unlocked()")
    inventory = compact_rstats_restart.index('process_state=process_inventory_scan("rstats",&snapshot);', stop_call)
    scan_error = compact_rstats_restart.index("scan_error=snapshot.error;", inventory)
    gate = compact_rstats_restart.index("optional_daemon_restart_can_start(stop_status,process_state)", scan_error)
    snapshot_release = compact_rstats_restart.index("process_snapshot_release(&snapshot);", gate)
    blocked_error = compact_rstats_restart.index("optional_daemon_stop_failure_errno(stop_status,stop_errno,process_state,scan_error)", gate)
    disabled = compact_rstats_restart.index("if(!enabled){", snapshot_release)
    start_call = compact_rstats_restart.index("returnstart_rstats_enabled_unlocked();", disabled)
    assert stop_call < inventory < scan_error < gate < snapshot_release < blocked_error < disabled < start_call
    assert "if(stop_status!=0)returnstop_status;" not in compact_rstats_restart
    assert "start_rstats_unlocked()" not in compact_rstats_restart


    # LLTD publishes a per-interface PID/start-time identity only after
    # packet-interface setup. Concurrent starters must wait for that marker.
    lltd_start = extract_c_function_body(services, "start_lltd_unlocked(void)")
    compact_lltd_start = "".join(lltd_start.split())
    assert 'service_nvram_match_status("lltd_enable","1",0,&enabled);' in compact_lltd_start
    assert "if(config_status!=0)returnconfig_status;" in compact_lltd_start
    assert "if(!enabled)return0;" in compact_lltd_start
    assert "returnstart_lltd_enabled_unlocked();" in compact_lltd_start
    assert "optional_daemon_start_status(" not in compact_lltd_start

    lltd_start_impl = extract_c_function_body(services, "start_lltd_enabled_unlocked(void)")
    compact_lltd_start_impl = "".join(lltd_start_impl.split())
    assert 'snprintf(pidfile_path,sizeof(pidfile_path),"/var/run/lld2d-%s.pid",IFNAME_BR)' in compact_lltd_start_impl
    assert 'process_pidfile_read_identity(pidfile_path,"lld2d",&identity)' in compact_lltd_start_impl
    assert 'optional_daemon_presence("lld2d",&scan_error)' not in compact_lltd_start_impl
    assert "already_running=(start_status>0);" in compact_lltd_start_impl
    assert "if(start_status>0)" not in compact_lltd_start_impl
    assert "if(!already_running)" in compact_lltd_start_impl
    assert "if(already_running)" in compact_lltd_start_impl
    assert "process_presence_start_retryable_unknown(process_state,start_errno)" in compact_lltd_start_impl
    assert "cannotverifyLLTDreadiness(errno=%d)" in compact_lltd_start_impl
    assert "existingLLTDdaemondidnotpublishavalidPIDidentity" in compact_lltd_start_impl
    assert compact_lltd_start_impl.index("service_start_probe_wait(") < compact_lltd_start_impl.index("process_pidfile_read_identity(")

    lltd_restart = extract_c_function_body(services, "restart_lltd_unlocked(void)")
    compact_lltd_restart = "".join(lltd_restart.split())
    assert compact_lltd_restart.index('service_nvram_match_status("lltd_enable","1",0,&enabled);') < compact_lltd_restart.index("stop_lltd_unlocked()")
    assert compact_lltd_restart.index("if(config_status!=0)returnconfig_status;") < compact_lltd_restart.index("stop_lltd_unlocked()")
    stop_call = compact_lltd_restart.index("stop_lltd_unlocked()")
    inventory = compact_lltd_restart.index('process_state=process_inventory_scan("lld2d",&snapshot);', stop_call)
    scan_error = compact_lltd_restart.index("scan_error=snapshot.error;", inventory)
    gate = compact_lltd_restart.index("optional_daemon_restart_can_start(stop_status,process_state)", scan_error)
    snapshot_release = compact_lltd_restart.index("process_snapshot_release(&snapshot);", gate)
    blocked_error = compact_lltd_restart.index("optional_daemon_stop_failure_errno(stop_status,stop_errno,process_state,scan_error)", gate)
    disabled = compact_lltd_restart.index("if(!enabled){", snapshot_release)
    start_call = compact_lltd_restart.index("returnstart_lltd_enabled_unlocked();", disabled)
    assert stop_call < inventory < scan_error < gate < snapshot_release < blocked_error < disabled < start_call
    assert "if(stop_status!=0)returnstop_status;" not in compact_lltd_restart
    assert "start_lltd_unlocked()" not in compact_lltd_restart


    # ttyd moved its process inventory, detached-child readiness and rollback
    # into ttyd.sh so start/stop/restart share the same process lock.
    ttyd_start_helper = extract_c_function_body(
        services, "start_ttyd_with_mode(int ttyd_mode)"
    )
    ttyd_start_wrapper = extract_c_function_body(services, "start_ttyd(void)")
    ttyd_stop_wrapper = extract_c_function_body(services, "stop_ttyd(void)")
    ttyd_restart_wrapper = extract_c_function_body(services, "restart_ttyd(void)")
    compact_ttyd_start_helper = "".join(ttyd_start_helper.split())
    compact_ttyd_start_wrapper = "".join(ttyd_start_wrapper.split())
    compact_ttyd_restart = "".join(ttyd_restart_wrapper.split())
    assert "if(ttyd_mode!=1)return0;" in compact_ttyd_start_helper
    assert 'services_protected_listener_start_status("ttyd")' in ttyd_start_helper
    assert 'returnservices_eval_script_action_status("ttyd","/usr/bin/ttyd.sh","start");' in compact_ttyd_start_helper
    assert "eval(" not in ttyd_start_helper
    assert "optional_daemon_presence(" not in ttyd_start_helper
    assert "optional_daemon_start_status(" not in ttyd_start_helper
    assert "optional_daemon_rollback_failed_start(" not in ttyd_start_helper
    ttyd_read = 'service_enabled_mode_status("ttyd","ttyd_enable",&ttyd_mode);'
    assert ttyd_read in compact_ttyd_start_wrapper
    assert compact_ttyd_start_wrapper.index(ttyd_read) < compact_ttyd_start_wrapper.index("if(config_status!=0)")
    assert compact_ttyd_start_wrapper.index("if(config_status!=0)") < compact_ttyd_start_wrapper.index(
        "returnstart_ttyd_with_mode(ttyd_mode);"
    )
    assert 'returnservices_eval_script_action_status("ttyd","/usr/bin/ttyd.sh","stop");' in "".join(ttyd_stop_wrapper.split())
    assert "eval(" not in ttyd_stop_wrapper
    assert ttyd_read in compact_ttyd_restart
    assert compact_ttyd_restart.index(ttyd_read) < compact_ttyd_restart.index("if(config_status!=0)")
    assert "if(ttyd_mode!=1)returnstop_ttyd();" in compact_ttyd_restart
    assert 'returnservices_eval_script_action_status("ttyd","/usr/bin/ttyd.sh","restart");' in compact_ttyd_restart
    assert "eval(" not in ttyd_restart_wrapper
    assert "stop_status" not in ttyd_restart_wrapper
    assert "start_ttyd_with_mode(" not in ttyd_restart_wrapper

    detached_start_cases = (
        ("start_skipdbv2(void)", "skipd", "launch_status", "launch_errno"),
    )
    for signature, process_name, status_var, errno_var in detached_start_cases:
        start_body = extract_c_function_body(services, signature)
        compact_start_body = "".join(start_body.split())
        assert (
            'optional_daemon_presence("' + process_name + '",&scan_error)'
            in compact_start_body
        )
        for call in (
            'optional_daemon_rollback_failed_start("' + process_name + '",' +
            status_var + "," + errno_var + ")",
            'optional_daemon_rollback_failed_start("' + process_name + '",-1,' +
            errno_var + ")",
            'optional_daemon_rollback_failed_start("' + process_name + '",-1,ETIMEDOUT)',
        ):
            assert call in compact_start_body, signature + ": " + call
        assert "PROCESS_PRESENCE_START_INITIAL_WAIT_SECONDS" in start_body
        assert "PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS" in start_body
        assert "PROCESS_PRESENCE_UNKNOWN" in start_body

    telnetd_recovery = extract_c_function_body(
        services, "telnetd_start_failure_recover(int failure_status, int failure_errno, const char *phase)"
    )
    telnetd_stop = extract_c_function_body(
        services, "telnetd_start_rollback_stop(void *context)"
    )
    telnetd_scan = extract_c_function_body(
        services, "telnetd_start_rollback_scan(void *context, int *scan_error)"
    )
    telnetd_wait = extract_c_function_body(
        services, "telnetd_start_rollback_wait(void *context, unsigned int seconds)"
    )
    assert "detached_daemon_start_rollback_with_grace_ops(" in telnetd_recovery
    assert "telnetd_start_rollback_stop" in telnetd_recovery
    assert "telnetd_start_rollback_scan" in telnetd_recovery
    assert "telnetd_start_rollback_wait" in telnetd_recovery
    assert "PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS" in telnetd_recovery
    assert "3U" in telnetd_recovery
    assert "PROCESS_PRESENCE_UNKNOWN" in telnetd_recovery
    assert "errno = saved_errno;" in telnetd_recovery
    assert "return result;" in telnetd_recovery
    assert "return stop_telnetd_unlocked();" in telnetd_stop
    assert 'return optional_daemon_presence("telnetd", scan_error);' in telnetd_scan
    assert "return service_wait_seconds(seconds);" in telnetd_wait
    assert telnetd_recovery.index("detached_daemon_start_rollback_with_grace_ops(") < telnetd_recovery.index(
        "saved_errno = errno;"
    ) < telnetd_recovery.index("errno = saved_errno;") < telnetd_recovery.index("return result;")

    telnetd_start = extract_c_function_body(services, "start_telnetd_unlocked(void)\n{")
    for recovery_call in (
        'telnetd_start_failure_recover(failure_errno, failure_errno, "launcher")',
        'telnetd_start_failure_recover(start_status, failure_errno, "initial startup")',
        'telnetd_start_failure_recover(-1, failure_errno, "process inventory")',
        'telnetd_start_failure_recover(start_status, failure_errno, "retry")',
    ):
        assert recovery_call in telnetd_start
    assert "process_presence_start_postcondition(start_status, process_state) == 0" in telnetd_start
    assert "rc_service_eval_failure_errno(start_status, errno)" in telnetd_start
    assert "rc_service_start_failure_errno(start_status, errno)" in telnetd_start
    launch = telnetd_start.index('start_status = eval("telnetd");')
    launch_reset = telnetd_start.rindex("errno = 0;", 0, launch)
    launch_capture = telnetd_start.index(
        "failure_errno = rc_service_eval_failure_errno(start_status, errno);", launch
    )
    launch_log = telnetd_start.index('logmessage(LOGNAME, "telnetd launcher failed', launch)
    assert launch_reset < launch < launch_capture < launch_log
    assert "PROCESS_PRESENCE_ABSENT)" not in telnetd_start
    timeout_status = telnetd_start.index("failure_errno = ETIMEDOUT;")
    timeout_log = telnetd_start.index("telnetd daemon did not remain running after launch", timeout_status)
    timeout_recovery = telnetd_start.index(
        'return telnetd_start_failure_recover(-1, failure_errno, "readiness timeout");', timeout_log
    )
    assert timeout_status < timeout_log < timeout_recovery
    assert "optional_daemon_failed_start_may_survive" in OPTIONAL_DAEMON_POLICY.read_text()

    for name, service_name, key in (
        ("adguardhome", "AdGuardHome", "adg_enable"),
        ("ddnsto", "DDNS.to", "ddnsto_enable"),
        ("sqm", "SQM", "sqm_enable"),
        ("aldriver", "AliyunDrive WebDAV", "aliyundrive_enable"),
        ("wireguard", "WireGuard", "wireguard_enable"),
        ("adbyby", "Adbyby", "adbyby_enable"),
    ):
        start_body = extract_c_function_body(services, "start_" + name + "(void)")
        compact_start = "".join(start_body.split())
        mode_var = {
            "adguardhome": "adg_mode",
            "zerotier": "zerotier_enable",
            "ddnsto": "ddnsto_enable",
            "sqm": "sqm_mode",
            "aldriver": "aldriver_enable",
            "wireguard": "wireguard_enable",
            "adbyby": "adbyby_mode",
        }[name]
        compact_service_name = service_name.replace(" ", "")
        read_call = (
            'service_enabled_mode_status("' + compact_service_name + '","' + key +
            '",&' + mode_var + ');'
        )
        assert read_call in compact_start, name
        assert compact_start.index(read_call) < compact_start.index("if(config_status!=0)"), name
        if name == "ddnsto":
            assert compact_start.index("if(config_status!=0)") < compact_start.index(
                "returnconfig_status;"
            ), name
            assert 'returnservices_eval_script_action_status("DDNS.to","/usr/bin/ddnsto.sh","start");' in compact_start
            assert compact_start.index("if(ddnsto_enable!=1)") < compact_start.index("return0;"), name
            assert "eval(" not in start_body
        else:
            assert compact_start.index("if(config_status!=0)") < compact_start.index(
                "returnconfig_status;"
            ), name
            assert compact_start.index("if(config_status!=0)") < compact_start.index("return0;"), name
        assert "nvram_get_int(" not in start_body
        assert "nvram_safe_get(" not in start_body

    telnetd_start = extract_c_function_body(services, "start_telnetd_unlocked(void)\n{")
    telnetd_compact = "".join(telnetd_start.split())
    telnetd_read = 'service_nvram_match_status("telnetd","1",0,&telnet_enabled);'
    assert telnetd_read in telnetd_compact
    assert telnetd_compact.index(telnetd_read) < telnetd_compact.index("if(config_status!=0)")
    assert telnetd_compact.index("if(config_status!=0)") < telnetd_compact.index(
        "if(!telnet_enabled)"
    )
    assert 'nvram_match("telnetd", "1")' not in telnetd_start

    zerotier_start = extract_c_function_body(services, "start_zerotier(void)")
    zerotier_compact = "".join(zerotier_start.split())
    zerotier_read = 'service_nvram_match_status("zerotier_enable","1",0,&zerotier_enabled);'
    assert zerotier_read in zerotier_compact
    assert zerotier_compact.index(zerotier_read) < zerotier_compact.index("if(config_status!=0)")
    assert zerotier_compact.index("if(config_status!=0)") < zerotier_compact.index(
        "if(!zerotier_enabled)"
    )
    assert zerotier_compact.index("if(!zerotier_enabled)") < zerotier_compact.index(
        'returnservices_eval_script_action_status("ZeroTier","/usr/bin/zerotier.sh","start");'
    )
    assert "nvram_get_int(" not in zerotier_start
    assert "nvram_match(" not in zerotier_start
    assert "nvram_safe_get(" not in zerotier_start

    smartdns_start = extract_c_function_body(services, "start_smartdns(void)")
    smartdns_compact = "".join(smartdns_start.split())
    smartdns_read = 'service_enabled_mode_status("SmartDNS","sdns_enable",&smartdns_mode);'
    assert smartdns_read in smartdns_compact
    assert smartdns_compact.index(smartdns_read) < smartdns_compact.index("if(config_status!=0)")
    assert smartdns_compact.index("if(config_status!=0)") < smartdns_compact.index(
        'returnservices_eval_script_action_status("SmartDNS","/usr/bin/smartdns.sh","start");'
    )
    assert "eval(" not in smartdns_start
    assert "nvram_get_int(" not in smartdns_start
    assert "nvram_safe_get(" not in smartdns_start

    aliddns_start = extract_c_function_body(services, "start_aliddns(void)")
    aliddns_stop = extract_c_function_body(services, "stop_aliddns(void)")
    aliddns_restart = extract_c_function_body(services, "restart_aliddns(void)")
    aliddns_action = extract_c_function_body(
        services, "aliddns_run_action(const char *action)"
    )
    aliddns_compact = "".join(aliddns_start.split())
    aliddns_action_compact = "".join(aliddns_action.split())
    aliddns_read = 'service_enabled_mode_status("AliDDNS","aliddns_enable",&aliddns_mode);'
    assert aliddns_read in aliddns_compact
    assert aliddns_compact.index(aliddns_read) < aliddns_compact.index("if(config_status!=0)")
    aliddns_error_gate = aliddns_compact.index("if(config_status!=0)")
    aliddns_disabled_gate = aliddns_compact.index("if(aliddns_mode!=1)")
    aliddns_disabled_return = aliddns_compact.index("return0;", aliddns_disabled_gate)
    aliddns_dispatch = 'returnaliddns_run_action("start");'
    assert aliddns_error_gate < aliddns_disabled_gate
    assert aliddns_disabled_gate < aliddns_disabled_return < aliddns_compact.index(aliddns_dispatch)
    assert 'eval("/usr/bin/aliddns.sh",action)' in aliddns_action_compact
    assert 'returnaliddns_run_action("stop");' in "".join(aliddns_stop.split())
    assert 'returnaliddns_run_action("restart");' in "".join(aliddns_restart.split())
    clear_errno = aliddns_action.index("errno = 0;")
    launch = aliddns_action.index('launch_status = eval("/usr/bin/aliddns.sh", action);')
    capture_errno = aliddns_action.index("launch_errno = errno;", launch)
    success_gate = aliddns_action.index("if (launch_status == 0)", capture_errno)
    normalize = aliddns_action.index("failure_errno = rc_service_eval_failure_errno(", success_gate)
    diagnostic = aliddns_action.index("logmessage(LOGNAME,", normalize)
    restore_errno = aliddns_action.index("errno = failure_errno;", diagnostic)
    failure_return = aliddns_action.index("return failure_errno;", restore_errno)
    assert clear_errno < launch < capture_errno < success_gate < normalize
    assert normalize < diagnostic < restore_errno < failure_return
    assert "nvram_get_int(" not in aliddns_start
    assert "nvram_safe_get(" not in aliddns_start

    for name, key in (
        ("scutclient", "scutclient_enable"),
        ("mentohust", "mentohust_enable"),
    ):
        service_name = "SCUT client" if name == "scutclient" else "MentoHUST"
        script_path = "/usr/bin/" + name + ".sh"
        start_body = extract_c_function_body(services, "start_" + name + "(void)")
        start_helper = extract_c_function_body(
            services, "start_" + name + "_with_mode(int enabled)"
        )
        stop_body = extract_c_function_body(services, "stop_" + name + "(void)")
        restart_body = extract_c_function_body(services, "restart_" + name + "(void)")
        compact_start = "".join(start_body.split())
        compact_helper = "".join(start_helper.split())
        compact_stop = "".join(stop_body.split())
        compact_restart = "".join(restart_body.split())
        compact_service_name = service_name.replace(" ", "")
        read_call = (
            'service_enabled_mode_status("' + compact_service_name + '","' + key + '",&enabled);'
        )
        assert read_call in compact_start
        assert read_call in compact_restart
        assert compact_start.index(read_call) < compact_start.index("if(config_status!=0)")
        assert compact_start.index("if(config_status!=0)") < compact_start.index(
            "returnstart_" + name + "_with_mode(enabled);"
        )
        assert "if(!enabled)return0;" in compact_helper
        action_service_name = service_name.replace(" ", "")
        start_dispatch = (
            'returnservices_eval_script_action_status("' + action_service_name
            + '","' + script_path + '","start");'
        )
        restart_dispatch = (
            'returnservices_eval_script_action_status("' + action_service_name
            + '","' + script_path + '",enabled?"restart":"stop");'
        )
        assert start_dispatch in compact_helper
        assert "optional_daemon_start_status(" not in start_helper
        assert "optional_daemon_presence(" not in start_helper
        stop_dispatch = (
            'returnservices_eval_script_action_status("' + action_service_name
            + '","' + script_path + '","stop");'
        )
        assert stop_dispatch in compact_stop
        assert "optional_daemon_stop_status(" not in stop_body
        assert compact_restart.index(read_call) < compact_restart.index("if(config_status!=0)")
        assert restart_dispatch in compact_restart
        assert "stop_status" not in restart_body
        assert "stop_" + name + "()" not in restart_body
        assert "start_" + name + "_with_mode(" not in restart_body
        for token in ("nvram_get_int(", "nvram_safe_get("):
            assert token not in start_body
            assert token not in restart_body


    ss_script = SHADOWSOCKS_SCRIPT.read_text()
    ss_start = extract_c_function_body(services, "start_ss(void)")
    ss_restore_start = extract_c_function_body(services, "start_ss_for_firmware_restore(void)")
    ss_stop = extract_c_function_body(services, "stop_ss(void)")
    ss_restart = extract_c_function_body(services, "restart_ss(void)")
    ss_start_compact = "".join(ss_start.split())
    ss_restore_compact = "".join(ss_restore_start.split())
    ss_stop_compact = "".join(ss_stop.split())
    ss_restart_compact = "".join(ss_restart.split())
    assert 'returnservices_eval_script_action_status("Shadowsocks","/usr/bin/shadowsocks.sh","start");' in ss_start_compact
    assert (
        'returnservices_eval_script_action_status("Shadowsocks","/usr/bin/shadowsocks.sh","start-for-firmware-restore");'
        in ss_restore_compact
    )
    ss_eval_action = extract_c_function_body(
        services, "services_eval_script_action_status(const char *service_name,"
    )
    ss_eval_compact = "".join(ss_eval_action.split())
    assert "eval(script_path,action)" in ss_eval_compact
    assert "rc_service_eval_failure_errno(" in ss_eval_compact
    assert "errno=failure_errno;" in ss_eval_compact
    assert 'returnservices_eval_script_action_status("Shadowsocks","/usr/bin/shadowsocks.sh","stop");' in ss_stop_compact
    assert 'returnservices_eval_script_action_status("Shadowsocks","/usr/bin/shadowsocks.sh","restart");' in ss_restart_compact
    assert 'services_protected_listener_start_status("Shadowsocks")' in ss_start
    assert 'services_protected_listener_start_status("Shadowsocks")' in ss_restart
    assert "service_enabled_mode_status(" not in ss_start_compact
    assert "service_enabled_mode_status(" not in ss_restore_compact
    assert "service_enabled_mode_status(" not in ss_restart_compact
    assert "start_ss_with_mode" not in services
    assert "stop_ss()" not in ss_restart_compact

    selector_start = ss_script.index("ss_load_enabled_selector() {")
    selector_end = ss_script.index("\n}", selector_start) + 2
    selector = ss_script[selector_start:selector_end]
    assert "nvram get_checked ss_enable" in selector
    assert "''|0|1" in selector
    assert "return 22" in selector

    for name, service_name, key, mode_var, stop_name, start_helper in (
        ("ss_tunnel", "Shadowsocks tunnel", "ss-tunnel_enable", "ss_tunnel_mode",
         "stop_ss_tunnel()", "start_ss_tunnel_with_mode(ss_tunnel_mode)"),
    ):
        start_body = extract_c_function_body(services, "start_" + name + "(void)")
        restart_body = extract_c_function_body(services, "restart_" + name + "(void)")
        compact_start = "".join(start_body.split())
        compact_restart = "".join(restart_body.split())
        compact_service_name = service_name.replace(" ", "")
        read_call = (
            'service_enabled_mode_status("' + compact_service_name + '","' + key + '",&' + mode_var + ');'
        )
        assert read_call in compact_start
        assert read_call in compact_restart
        assert compact_start.index(read_call) < compact_start.index("if(config_status!=0)")
        assert compact_start.index("if(config_status!=0)") < compact_start.index("return" + start_helper + ";")
        assert compact_restart.index(read_call) < compact_restart.index("if(config_status!=0)")
        assert compact_restart.index("if(config_status!=0)") < compact_restart.index(stop_name)
        assert compact_restart.index(stop_name) < compact_restart.index("if(stop_status!=0)")
        assert compact_restart.index("if(stop_status!=0)") < compact_restart.index("return" + start_helper + ";")
        for token in ("nvram_get_int(", "nvram_safe_get("):
            assert token not in start_body
            assert token not in restart_body



def check_services_eval_script_action_status():
    services = RC_SERVICES_SOURCE.read_text()
    helper = extract_c_function_body(
        services,
        "services_eval_script_action_status(const char *service_name,",
    )

    clear_errno = helper.index("errno = 0;")
    launch = helper.index("launch_status = eval(script_path, action);", clear_errno)
    capture_errno = helper.index("launch_errno = errno;", launch)
    success_gate = helper.index("if (launch_status == 0)", capture_errno)
    success_return = helper.index("return 0;", success_gate)
    normalize = helper.index("failure_errno = rc_service_eval_failure_errno(", success_return)
    diagnostic = helper.index("logmessage(LOGNAME,", normalize)
    restore_errno = helper.index("errno = failure_errno;", diagnostic)
    failure_return = helper.index("return failure_errno;", restore_errno)
    assert (
        clear_errno < launch < capture_errno < success_gate
        < success_return < normalize < diagnostic < restore_errno < failure_return
    )
    assert "return launch_status;" not in helper

    wrappers = (
        ("start_scutclient_with_mode(int enabled)",
         'services_eval_script_action_status("SCUTclient","/usr/bin/scutclient.sh","start")'),
        ("restart_scutclient(void)",
         'services_eval_script_action_status("SCUTclient","/usr/bin/scutclient.sh",enabled?"restart":"stop");'),
        ("start_mentohust_with_mode(int enabled)",
         'services_eval_script_action_status("MentoHUST","/usr/bin/mentohust.sh","start")'),
        ("stop_scutclient(void)",
         'services_eval_script_action_status("SCUTclient","/usr/bin/scutclient.sh","stop")'),
        ("stop_mentohust(void)",
         'services_eval_script_action_status("MentoHUST","/usr/bin/mentohust.sh","stop")'),
        ("stop_aldriver(void)",
         'services_eval_script_action_status("AliyunDriveWebDAV","/usr/bin/aliyundrive-webdav.sh","stop")'),
        ("start_aldriver(void)",
         'services_eval_script_action_status("AliyunDriveWebDAV","/usr/bin/aliyundrive-webdav.sh","start")'),
        ("restart_aldriver(void)",
         'services_eval_script_action_status("AliyunDriveWebDAV","/usr/bin/aliyundrive-webdav.sh","restart")'),
        ("restart_mentohust(void)",
         'services_eval_script_action_status("MentoHUST","/usr/bin/mentohust.sh",enabled?"restart":"stop");'),
    )
    for signature, dispatch in wrappers:
        body = extract_c_function_body(services, signature)
        compact_body = "".join(body.split())
        assert dispatch in compact_body, signature + " bypasses errno-style eval normalization"

    for signature, setting in (
        ("start_scutclient(void)", "scutclient_enable"),
        ("restart_scutclient(void)", "scutclient_enable"),
        ("start_mentohust(void)", "mentohust_enable"),
        ("restart_mentohust(void)", "mentohust_enable"),
    ):
        body = extract_c_function_body(services, signature)
        config_read = body.index("service_enabled_mode_status(")
        config_gate = body.index("if (config_status != 0)", config_read)
        config_return = body.index("return config_status;", config_gate)
        if signature.startswith("start_"):
            next_action = body.index(
                "start_scutclient_with_mode(" if "scutclient" in signature
                else "start_mentohust_with_mode(",
                config_gate,
            )
        else:
            next_action = body.index("services_eval_script_action_status(", config_gate)
        assert config_return < next_action
        assert setting in body

    startup = extract_c_function_body(
        services, "start_services_once(int is_ap_mode, int *fatal_rollback_status,"
    )
    for status_name, launcher in (
        ("scut_start_status", "start_scutclient()"),
        ("mentohust_start_status", "start_mentohust()"),
    ):
        launch = startup.index(f"{status_name} = {launcher};")
        capture = startup.index(f"{status_name.replace('_status', '_errno')} = errno;", launch)
        aggregate = startup.index("rc_service_start_status_with_errno(", capture)
        assert launch < capture < aggregate
    print("SCUT/MentoHUST launcher wait-status normalization and boot aggregation: PASS")


def check_scutclient():
    source = SCUT_SCRIPT.read_text()
    assert '. "$PROCESS_LIFECYCLE_LIB" || exit 127' in source
    assert 'pl_stop_named "$scutclient_exec" 3 2' in source
    assert 'pl_wait_started "$scutclient_exec" 1 4 1' in source
    assert source.index("if start-stop-daemon ") < source.index(
        'if pl_wait_started "$scutclient_exec" 1 4 1'
    ) < source.index('if pl_stop_named "$scutclient_exec" 3 2')
    assert "primary_status=$readiness_status" in source
    with tempfile.TemporaryDirectory(prefix="scutclient-lifecycle-") as tmp:
        base = Path(tmp)
        bin_dir = mock_bin(base / "bin")
        proc_root = base / "proc"
        (proc_root / "1").mkdir(parents=True)
        proc_stat_fields = " ".join(["0"] * 18 + ["1000"])
        (proc_root / "1" / "stat").write_text(
            f"1 (init) S {proc_stat_fields}\n"
        )
        executable(bin_dir / "nvram", """#!/bin/sh
if [ "$1" = get ]; then
    case "$2" in
        scutclient_debug|scutclient_skip_udp_hb) echo 0 ;;
        wan_dns1_x) echo 1.1.1.1 ;;
        wan_ifname) echo br0 ;;
        *) echo test ;;
    esac
fi
""")
        executable(bin_dir / "pidof", """#!/bin/sh
count=0
[ -r "$MOCK_PIDOF_COUNT_FILE" ] && count=$(cat "$MOCK_PIDOF_COUNT_FILE")
count=$((count + 1))
echo "$count" > "$MOCK_PIDOF_COUNT_FILE"
if [ "${MOCK_PIDOF_RUNNING_AT:-0}" -gt 0 ] &&
   [ "$count" -eq "$MOCK_PIDOF_RUNNING_AT" ]; then
    echo running > "$MOCK_STATE_FILE"
fi
case "$(cat "$MOCK_STATE_FILE")" in
    running)
        mkdir -p "$PL_PROC_ROOT/123"
        printf '123 (bin_scutclient) S %s\\n' "$MOCK_PROC_STAT_FIELDS" > "$PL_PROC_ROOT/123/stat"
        echo 123
        exit 0
        ;;
    absent)
        rm -rf "$PL_PROC_ROOT/123"
        exit 1
        ;;
    unknown)
        rm -rf "$PL_PROC_ROOT/123"
        exit 2
        ;;
    *) exit 2 ;;
esac
""")
        executable(bin_dir / "start-stop-daemon", """#!/bin/sh
echo "$*" >> "$MOCK_START_LOG"
status="$MOCK_START_STATUS"
[ "$status" -eq 0 ] || exit "$status"
credentials_file=
while [ "$#" -gt 0 ]; do
    case "$1" in
        --credentials-file)
            shift
            [ "$#" -gt 0 ] || exit 64
            credentials_file=$1
            ;;
    esac
    shift
done
if [ -n "$credentials_file" ]; then
    [ -f "$credentials_file" ] || exit 65
    rm -f "$credentials_file"
fi
if [ -n "${MOCK_START_STATE:-}" ]; then
    echo "$MOCK_START_STATE" > "$MOCK_STATE_FILE"
elif [ "$MOCK_START_APPEARS" = 1 ]; then
    echo running > "$MOCK_STATE_FILE"
fi
exit 0
""")
        real_lifecycle_lib = str(PROCESS_LIFECYCLE_LIB)
        signal_wrapper = base / "process_lifecycle_test.sh"
        executable(signal_wrapper, """#!/bin/sh
. "$REAL_PROCESS_LIFECYCLE_LIB" || exit 127
pl_signal_pid()
{
    signal_name=$1
    target_pid=$2
    printf '%s:%s\\n' "$signal_name" "$target_pid" >> "$MOCK_STOP_LOG"
    case "$signal_name" in
        TERM) target_state=$MOCK_TERM_STATE ;;
        KILL) target_state=$MOCK_KILL_STATE ;;
        *) return 2 ;;
    esac
    echo "$target_state" > "$MOCK_STATE_FILE"
    if [ "$target_state" = absent ]; then
        rm -rf "$PL_PROC_ROOT/$target_pid"
    else
        mkdir -p "$PL_PROC_ROOT/$target_pid"
        printf '123 (bin_scutclient) S %s\\n' "$MOCK_PROC_STAT_FIELDS" > "$PL_PROC_ROOT/$target_pid/stat"
    fi
    return "$MOCK_STOP_STATUS"
}
""")
        executable(bin_dir / "sleep", """#!/bin/sh
count=0
[ -r "$MOCK_SLEEP_COUNT_FILE" ] && count=$(cat "$MOCK_SLEEP_COUNT_FILE")
count=$((count + 1))
echo "$count" > "$MOCK_SLEEP_COUNT_FILE"
if [ "${MOCK_SLEEP_APPEARS_AFTER:-0}" -gt 0 ] && [ "$count" -ge "$MOCK_SLEEP_APPEARS_AFTER" ]; then
    echo running > "$MOCK_STATE_FILE"
fi
exit "$MOCK_SLEEP_STATUS"
""")
        executable(bin_dir / "bin_scutclient", """#!/bin/sh
echo logout >> "$MOCK_LOGOUT_LOG"
exit 0
""")
        state = base / "state"
        state.write_text("absent")
        start_log = base / "start.log"
        stop_log = base / "stop.log"
        logout_log = base / "logout.log"
        sleep_count = base / "sleep.count"
        sleep_count.write_text("0")
        log = base / "logger.log"
        env = os.environ.copy()
        env.update({
            "PATH": str(bin_dir) + os.pathsep + env.get("PATH", ""),
            "MOCK_LOG": str(log),
            "MOCK_STATE_FILE": str(state),
            "MOCK_START_LOG": str(start_log),
            "MOCK_STOP_LOG": str(stop_log),
            "MOCK_LOGOUT_LOG": str(logout_log),
            "MOCK_START_STATUS": "29",
            "MOCK_START_APPEARS": "1",
            "MOCK_STOP_STATUS": "47",
            "MOCK_TERM_STATE": "absent",
            "MOCK_SLEEP_STATUS": "0",
            "MOCK_SLEEP_COUNT_FILE": str(sleep_count),
            "MOCK_PIDOF_COUNT_FILE": str(base / "pidof.count"),
            "MOCK_PIDOF_RUNNING_AT": "0",
            "MOCK_KILL_STATE": "absent",
            "MOCK_SLEEP_APPEARS_AFTER": "0",
            "REAL_PROCESS_LIFECYCLE_LIB": real_lifecycle_lib,
            "PROCESS_LIFECYCLE_LIB": str(signal_wrapper),
            # Use the private, current-user-owned temporary directory for the
            # shared helper lock; CI runners do not own the system /tmp root.
            "PL_LIFECYCLE_LOCK_ROOT": str(base),
            "PL_PROC_ROOT": str(proc_root),
            "MOCK_PROC_STAT_FIELDS": proc_stat_fields,
        })

        failed = run(["/bin/sh", str(SCUT_SCRIPT), "start"], env)
        assert failed.returncode == 29, (
            f"SCUT must propagate launcher status 29, got {failed.returncode}: {failed.stderr}"
        )
        assert "[FAILED]" in failed.stdout
        assert "Daemon launch failed (status=29)" in log.read_text()
        assert state.read_text().strip() == "absent"

        env["MOCK_START_STATUS"] = "0"
        started = run(["/bin/sh", str(SCUT_SCRIPT), "start"], env)
        assert started.returncode == 0, started.stderr
        assert state.read_text().strip() == "running"
        starts_before = len(start_log.read_text().splitlines())
        duplicate = run(["/bin/sh", str(SCUT_SCRIPT), "start"], env)
        assert duplicate.returncode == 0, duplicate.stderr
        assert len(start_log.read_text().splitlines()) == starts_before

        # A nonzero signal result is harmless when a fresh scan proves ABSENT.
        stopped = run(["/bin/sh", str(SCUT_SCRIPT), "stop"], env)
        assert stopped.returncode == 0, stopped.stderr
        assert state.read_text().strip() == "absent"
        assert len(stop_log.read_text().splitlines()) == 1
        assert len(logout_log.read_text().splitlines()) == 1

        # ABSENT after the bounded wait needs no signal; a late child appearing
        # at the rollback recheck must be stopped without changing primary status.
        env["MOCK_START_APPEARS"] = "0"
        log.write_text("")
        stop_count_before = len(stop_log.read_text().splitlines())
        sleep_count.write_text("0")
        pidof_count = Path(env["MOCK_PIDOF_COUNT_FILE"])
        pidof_count.write_text("0")
        missing_child = run(["/bin/sh", str(SCUT_SCRIPT), "start"], env)
        assert missing_child.returncode == 1, f"SCUT accepted absent child: {missing_child.returncode}"
        assert "startup readiness timed out" in log.read_text()
        assert "Daemon startup rollback confirmed process absent" in log.read_text()
        assert state.read_text().strip() == "absent"
        assert sleep_count.read_text().strip() == "4"
        assert len(stop_log.read_text().splitlines()) == stop_count_before

        log.write_text("")
        # Calls 1-2 are the initial process-state probe and its procfs
        # post-scan. Four readiness probes consume calls 3-10 (probe plus
        # post-scan each); call 11 is the rollback snapshot itself. Make the
        # child appear on that snapshot so it is identity-checked and signalled.
        env["MOCK_PIDOF_RUNNING_AT"] = "11"
        env["MOCK_STOP_STATUS"] = "47"
        env["MOCK_TERM_STATE"] = "absent"
        env["MOCK_KILL_STATE"] = "absent"
        pidof_count.write_text("0")
        sleep_count.write_text("0")
        late_child = run(["/bin/sh", str(SCUT_SCRIPT), "start"], env)
        assert late_child.returncode == 1, "SCUT replaced readiness failure with rollback success"
        assert state.read_text().strip() == "absent"
        stop_lines = stop_log.read_text().splitlines()
        assert len(stop_lines) == stop_count_before + 1 and stop_lines[-1] == "TERM:123"
        assert "Daemon startup rollback confirmed process absent" in log.read_text()
        env["MOCK_PIDOF_RUNNING_AT"] = "0"
        pidof_count.write_text("0")

        log.write_text("")
        # The stubborn-process rollback uses the same post-readiness snapshot
        # boundary as the late-child case: make PID 123 visible on call 11 so
        # TERM and KILL exercise the same captured PID/start-time tuple.
        env["MOCK_PIDOF_RUNNING_AT"] = "11"
        env["MOCK_STOP_STATUS"] = "0"
        env["MOCK_TERM_STATE"] = "running"
        env["MOCK_KILL_STATE"] = "running"
        pidof_count.write_text("0")
        sleep_count.write_text("0")
        cleanup_failed = run(["/bin/sh", str(SCUT_SCRIPT), "start"], env)
        assert cleanup_failed.returncode == 1
        assert "Daemon startup rollback incomplete (primary_status=1, rollback_status=1)" in log.read_text()
        assert stop_log.read_text().splitlines()[-1] == "KILL:123"
        assert state.read_text().strip() == "running"
        env["MOCK_STOP_STATUS"] = "47"
        env["MOCK_TERM_STATE"] = "absent"
        env["MOCK_KILL_STATE"] = "absent"
        env["MOCK_PIDOF_RUNNING_AT"] = "0"
        pidof_count.write_text("0")
        state.write_text("absent")
        stop_count_before = len(stop_log.read_text().splitlines())
        sleep_count.write_text("0")
        env["MOCK_SLEEP_APPEARS_AFTER"] = "2"
        delayed_child = run(["/bin/sh", str(SCUT_SCRIPT), "start"], env)
        assert delayed_child.returncode == 0, delayed_child.stderr
        assert state.read_text().strip() == "running"
        assert sleep_count.read_text().strip() == "2"
        stopped_delayed = run(["/bin/sh", str(SCUT_SCRIPT), "stop"], env)
        assert stopped_delayed.returncode == 0, stopped_delayed.stderr
        assert state.read_text().strip() == "absent"
        assert len(logout_log.read_text().splitlines()) == 2
        env["MOCK_SLEEP_APPEARS_AFTER"] = "0"
        env["MOCK_START_STATE"] = "unknown"
        log.write_text("")
        sleep_count.write_text("0")
        pidof_count.write_text("0")
        stop_count_before = len(stop_log.read_text().splitlines())
        unknown_child = run(["/bin/sh", str(SCUT_SCRIPT), "start"], env)
        assert unknown_child.returncode == 2, f"SCUT accepted UNKNOWN child: {unknown_child.returncode}"
        assert "startup readiness could not be verified" in log.read_text()
        assert "Daemon startup rollback incomplete (primary_status=2, rollback_status=2)" in log.read_text()
        assert sleep_count.read_text().strip() == "1"
        assert len(stop_log.read_text().splitlines()) == stop_count_before, "UNKNOWN rollback must not signal"
        del env["MOCK_START_STATE"]

        # UNKNOWN blocks start, stop, restart, signal and logoff.
        state.write_text("unknown")
        starts_before = len(start_log.read_text().splitlines())
        stops_before = len(stop_log.read_text().splitlines())
        for action in ("start", "stop", "restart"):
            result = run(["/bin/sh", str(SCUT_SCRIPT), action], env)
            assert result.returncode == 2, (
                f"SCUT {action} must reject UNKNOWN, got {result.returncode}"
            )
        assert len(start_log.read_text().splitlines()) == starts_before
        assert len(stop_log.read_text().splitlines()) == stops_before
        assert len(logout_log.read_text().splitlines()) == 2


IPERF_SCRIPT = ROOT / "trunk/user/iperf3/iperf3.sh"
IPERF_MAKEFILE = ROOT / "trunk/user/iperf3/Makefile"
IPERF_SHARED_HELPER = ROOT / "trunk/user/shared/scripts/process_lifecycle.sh"
IPERF_SHARED_MAKEFILE = ROOT / "trunk/user/shared/Makefile"


IPERF3_TEST = ROOT / "trunk/user/iperf3/tests/iperf3_process_lifecycle.sh"

def check_iperf3():
    iperf_source = IPERF_SCRIPT.read_text()
    restart_shell_start = iperf_source.index("func_restart()")
    restart_shell_end = iperf_source.index(chr(10) + "}" + chr(10) + chr(10) + "# Protect procfs discovery", restart_shell_start)
    restart_shell = iperf_source[restart_shell_start:restart_shell_end]
    assert "func_stop" in restart_shell and "iperf3_process_state" in restart_shell
    assert "func_start" in restart_shell
    assert "1)" in restart_shell and "0)" in restart_shell
    locked_start = iperf_source.index("iperf3_run_locked()")
    locked_end = iperf_source.index(chr(10) + "}" + chr(10) + chr(10) + "case ", locked_start)
    locked_shell = iperf_source[locked_start:locked_end]
    assert 'restart)func_restart||action_status=$?;;' in "".join(locked_shell.split())

    services = RC_SERVICES_SOURCE.read_text()
    restart_c = extract_c_function_body(services, "restart_iperf3(void)")
    compact_restart_c = "".join(restart_c.split())
    assert 'service_enabled_mode_status("iperf3","iperf3_enable",&enabled);' in compact_restart_c
    assert "if(enabled!=1)returnstop_iperf3();" in compact_restart_c
    assert 'services_protected_listener_start_status("iperf3")' in compact_restart_c
    assert 'services_eval_script_action_status("iperf3","/usr/bin/iperf3.sh","restart")' in compact_restart_c
    assert "start_iperf3_with_mode" not in compact_restart_c
    assert "stop_status" not in compact_restart_c

    shell_test = IPERF3_TEST.read_text()
    for token in (
        "confirmed ABSENT did not permit restart",
        "RUNNING server inventory authorized replacement start",
        "UNKNOWN inventory authorized replacement start",
        "iperf3 restart holds one cross-process lock",
    ):
        assert token in shell_test, f"iperf3 restart regression missing {token}"

    assert 'IPERF3_PROC_ROOT="${IPERF3_PROC_ROOT:-/proc}"' in iperf_source
    assert "iperf3_read_identity()" in iperf_source
    assert "field[20]" in iperf_source, "procfs start_time must be validated"
    assert "close_pos = 0" in iperf_source, "AWK must not shadow its close() builtin"
    assert '[ "$iperf3_identity_argv1" = "-s" ]' in iperf_source
    assert 'busybox kill "$iperf3_signal_name" "$iperf3_signal_pid"' in iperf_source
    assert "killall -q iperf3" not in iperf_source
    assert "IPERF3_KILL_CMD" not in iperf_source
    assert "$(INSTALL_BIN) $(CURDIR)/scripts/process_lifecycle.sh $(ROMFSDIR)/usr/lib/process_lifecycle.sh" in IPERF_SHARED_MAKEFILE.read_text()

    subprocess.run(["/bin/sh", "-n", str(IPERF_SCRIPT)], check=True)
    subprocess.run(["/bin/sh", "-n", str(IPERF3_TEST)], check=True)

    # ROMFS is invoked with "make -C iperf3", where THISDIR is unset.
    # CURDIR is GNU make's defined current-directory variable for this submake.
    package_makefile = IPERF_MAKEFILE.read_text()
    expected_script_install = (
        "$(INSTALL_BIN) $(CURDIR)/iperf3.sh $(ROMFSDIR)/usr/bin/iperf3.sh"
    )
    assert expected_script_install in package_makefile
    assert "$(THISDIR)/iperf3.sh" not in package_makefile

    # The executable/argv/start_time process fixtures are shared with the
    # dedicated iperf3 workflow; don't retain a second, stale pidof/killall
    # mock that would reintroduce name-based signal semantics.
    subprocess.run(["/bin/sh", str(IPERF3_TEST)], check=True)


MENTOHUST_SCRIPT = ROOT / "trunk/user/mentohust/scripts/mentohust.sh"


def check_mentohust():
    source = MENTOHUST_SCRIPT.read_text()
    assert '. "$PROCESS_LIFECYCLE_LIB" || exit 127' in source
    assert 'mentohust_process_name="bin_mentohust"' in source
    assert 'mentohust_binary="/usr/bin/bin_mentohust"' in source
    assert "MENTOHUST_BINARY" not in source
    assert 'pl_stop_named "$mentohust_process_name" 3 2' in source
    assert 'pl_wait_started "$mentohust_process_name" 1 4 1' in source
    assert 'start-stop-daemon -S -b -x "$mentohust_binary"' in source
    assert source.index("if start-stop-daemon ") < source.index(
        'if pl_wait_started "$mentohust_process_name" 1 4 1'
    ) < source.index('if pl_stop_named "$mentohust_process_name" 3 2')
    assert "primary_status=$readiness_status" in source
    with tempfile.TemporaryDirectory(prefix="mentohust-lifecycle-") as tmp:
        base = Path(tmp)
        bin_dir = mock_bin(base / "bin")
        # Host CI has no ROMFS mount. Keep the production path pinned and
        # redirect only a private test copy to a temporary executable.
        production_binary = "/usr/bin/bin_mentohust"
        assert source.count('mentohust_binary="' + production_binary + '"') == 1
        test_binary = base / "bin_mentohust"
        test_binary.write_text("\n".join(("#!/bin/sh", "exit 0", "")))
        test_binary.chmod(0o755)
        test_script = base / "mentohust-test.sh"
        test_script.write_text(source.replace(
            'mentohust_binary="' + production_binary + '"',
            'mentohust_binary="' + str(test_binary) + '"'
        ))
        proc_root = base / "proc"
        proc_one = proc_root / "1"
        proc_one.mkdir(parents=True)
        proc_stat_fields = " ".join(["0"] * 18 + ["1000"])
        (proc_one / "stat").write_text(
            f"1 (init) S {proc_stat_fields}\n"
        )
        executable(bin_dir / "pidof", """#!/bin/sh
count=0
[ -r "$MOCK_PIDOF_COUNT_FILE" ] && count=$(cat "$MOCK_PIDOF_COUNT_FILE")
count=$((count + 1))
echo "$count" > "$MOCK_PIDOF_COUNT_FILE"
if [ "${MOCK_PIDOF_RUNNING_AT:-0}" -gt 0 ] &&
   [ "$count" -eq "$MOCK_PIDOF_RUNNING_AT" ]; then
    echo running > "$MOCK_STATE_FILE"
fi
case "$(cat "$MOCK_STATE_FILE")" in
    running)
        mkdir -p "$PL_PROC_ROOT/456"
        printf '456 (bin_mentohust) S %s\\n' "$MOCK_PROC_STAT_FIELDS" > "$PL_PROC_ROOT/456/stat"
        echo 456; exit 0 ;;
    absent) rm -rf "$PL_PROC_ROOT/456"; exit 1 ;;
    unknown) exit 2 ;;
    *) exit 2 ;;
esac
""")
        executable(bin_dir / "start-stop-daemon", """#!/bin/sh
echo "$*" >> "$MOCK_START_LOG"
status="$MOCK_START_STATUS"
[ "$status" -eq 0 ] || exit "$status"
if [ -n "${MOCK_START_STATE:-}" ]; then
    echo "$MOCK_START_STATE" > "$MOCK_STATE_FILE"
elif [ "$MOCK_START_APPEARS" = 1 ]; then
    echo running > "$MOCK_STATE_FILE"
fi
exit 0
""")
        lifecycle_wrapper = base / "process_lifecycle_test.sh"
        lifecycle_wrapper.write_text(
            '. "' + str(PROCESS_LIFECYCLE_LIB) + '" || exit 127\n'
            + """pl_signal_pid()
{
    [ "$#" -eq 2 ] || return 2
    signal_name="$1"
    target_pid="$2"
    printf '%s:%s\\n' "$signal_name" "$target_pid" >> "$MOCK_SIGNAL_LOG"
    case "$signal_name" in
        TERM) next_state="$MOCK_TERM_STATE" ;;
        KILL) next_state="$MOCK_KILL_STATE" ;;
        *) return 2 ;;
    esac
    printf '%s\\n' "$next_state" > "$MOCK_STATE_FILE"
    case "$next_state" in
        absent) rm -rf "$PL_PROC_ROOT/$target_pid" ;;
        running)
            mkdir -p "$PL_PROC_ROOT/$target_pid"
            printf '%s (bin_mentohust) S %s\\n' "$target_pid" "$MOCK_PROC_STAT_FIELDS" > "$PL_PROC_ROOT/$target_pid/stat" ;;
        *) return 2 ;;
    esac
    return "$MOCK_STOP_STATUS"
}
"""
        )
        executable(bin_dir / "sleep", """#!/bin/sh
count=0
[ -r "$MOCK_SLEEP_COUNT_FILE" ] && count=$(cat "$MOCK_SLEEP_COUNT_FILE")
count=$((count + 1))
echo "$count" > "$MOCK_SLEEP_COUNT_FILE"
if [ "${MOCK_SLEEP_APPEARS_AFTER:-0}" -gt 0 ] && [ "$count" -ge "$MOCK_SLEEP_APPEARS_AFTER" ]; then
    echo running > "$MOCK_STATE_FILE"
fi
exit "$MOCK_SLEEP_STATUS"
""")
        config = base / "existing-mentohust.conf"
        config.write_text("[MentoHUST]\n")
        state = base / "state"
        state.write_text("absent")
        start_log = base / "start.log"
        signal_log = base / "signals.log"
        sleep_count = base / "sleep.count"
        sleep_count.write_text("0")
        log = base / "logger.log"
        env = os.environ.copy()
        env.update({
            "PATH": str(bin_dir) + os.pathsep + env.get("PATH", ""),
            "MOCK_START_LOG": str(start_log),
            "MOCK_SIGNAL_LOG": str(signal_log),
            "MOCK_STATE_FILE": str(state),
            "MOCK_START_STATUS": "43",
            "MOCK_START_APPEARS": "1",
            "MOCK_STOP_STATUS": "47",
            "MOCK_TERM_STATE": "absent",
            "MOCK_SLEEP_STATUS": "0",
            "MOCK_SLEEP_COUNT_FILE": str(sleep_count),
            "MOCK_PIDOF_COUNT_FILE": str(base / "pidof.count"),
            "MOCK_PIDOF_RUNNING_AT": "0",
            "MOCK_KILL_STATE": "absent",
            "MOCK_SLEEP_APPEARS_AFTER": "0",
            "MOCK_LOG": str(log),
            "MENTOHUST_BIN_CONF_FILE": str(config),
            "MOCK_PROC_STAT_FIELDS": proc_stat_fields,
            "PL_PROC_ROOT": str(proc_root),
            "PROCESS_LIFECYCLE_LIB": str(lifecycle_wrapper),
            # Use this mode-0700 fixture directory instead of runner-owned /tmp.
            "PL_LIFECYCLE_LOCK_ROOT": str(base),
        })

        failed_start = run(["/bin/sh", str(test_script), "start"], env)
        assert failed_start.returncode == 43, (
            f"mentohust must propagate launch status 43, got {failed_start.returncode}"
        )
        assert "Daemon launch failed (status=43)" in log.read_text()
        assert state.read_text().strip() == "absent"

        env["MOCK_START_STATUS"] = "0"
        started = run(["/bin/sh", str(test_script), "start"], env)
        assert started.returncode == 0, started.stderr
        assert state.read_text().strip() == "running"
        assert "-x " + str(test_binary) in start_log.read_text(), (
            "MentoHUST must launch the absolute test-copy executable"
        )
        starts_before = len(start_log.read_text().splitlines())
        duplicate = run(["/bin/sh", str(test_script), "start"], env)
        assert duplicate.returncode == 0, duplicate.stderr
        assert len(start_log.read_text().splitlines()) == starts_before

        # A PID-scoped signal may report an error after the target exits;
        # the verified ABSENT postcondition remains authoritative.
        signal_log.write_text("")
        stopped = run(["/bin/sh", str(test_script), "stop"], env)
        assert stopped.returncode == 0, stopped.stderr
        assert "[  OK  ]" in stopped.stdout
        assert state.read_text().strip() == "absent"
        assert signal_log.read_text().splitlines() == ["TERM:456"]
        env["MOCK_STOP_STATUS"] = "0"

        # A successful background fork must be followed by a visible child.
        # Recheck/rollback closes the race where the daemon appears just after
        # the last readiness probe, while retaining the primary timeout.
        env["MOCK_START_APPEARS"] = "0"
        log.write_text("")
        stop_count_before = len(signal_log.read_text().splitlines())
        sleep_count.write_text("0")
        pidof_count = Path(env["MOCK_PIDOF_COUNT_FILE"])
        pidof_count.write_text("0")
        missing_child = run(["/bin/sh", str(test_script), "start"], env)
        assert missing_child.returncode == 1, f"mentohust accepted absent child: {missing_child.returncode}"
        assert "startup readiness timed out" in log.read_text()
        assert "Daemon startup rollback confirmed process absent" in log.read_text()
        assert state.read_text().strip() == "absent"
        assert sleep_count.read_text().strip() == "4"
        assert len(signal_log.read_text().splitlines()) == stop_count_before

        log.write_text("")
        env["MOCK_PIDOF_RUNNING_AT"] = "11"
        pidof_count.write_text("0")
        sleep_count.write_text("0")
        signal_log.write_text("")
        late_child = run(["/bin/sh", str(test_script), "start"], env)
        assert late_child.returncode == 1, "MentoHUST replaced readiness failure with rollback success"
        assert state.read_text().strip() == "absent"
        assert signal_log.read_text().splitlines() == ["TERM:456"]
        assert "Daemon startup rollback confirmed process absent" in log.read_text()
        env["MOCK_PIDOF_RUNNING_AT"] = "0"
        pidof_count.write_text("0")

        log.write_text("")
        env["MOCK_PIDOF_RUNNING_AT"] = "11"
        env["MOCK_TERM_STATE"] = "running"
        env["MOCK_KILL_STATE"] = "running"
        pidof_count.write_text("0")
        sleep_count.write_text("0")
        signal_log.write_text("")
        cleanup_failed = run(["/bin/sh", str(test_script), "start"], env)
        assert cleanup_failed.returncode == 1
        assert "Daemon startup rollback incomplete (primary_status=1, rollback_status=1)" in log.read_text()
        assert signal_log.read_text().splitlines() == ["TERM:456", "KILL:456"]
        assert state.read_text().strip() == "running"
        env["MOCK_TERM_STATE"] = "absent"
        env["MOCK_KILL_STATE"] = "absent"
        env["MOCK_PIDOF_RUNNING_AT"] = "0"
        pidof_count.write_text("0")
        state.write_text("absent")
        stop_count_before = len(signal_log.read_text().splitlines())
        sleep_count.write_text("0")
        env["MOCK_SLEEP_APPEARS_AFTER"] = "2"
        delayed_child = run(["/bin/sh", str(test_script), "start"], env)
        assert delayed_child.returncode == 0, delayed_child.stderr
        assert state.read_text().strip() == "running"
        assert sleep_count.read_text().strip() == "2"
        signal_log.write_text("")
        stopped_delayed = run(["/bin/sh", str(test_script), "stop"], env)
        assert signal_log.read_text().splitlines() == ["TERM:456"]
        assert stopped_delayed.returncode == 0, stopped_delayed.stderr
        assert state.read_text().strip() == "absent"
        env["MOCK_SLEEP_APPEARS_AFTER"] = "0"
        env["MOCK_START_STATE"] = "unknown"
        log.write_text("")
        sleep_count.write_text("0")
        pidof_count.write_text("0")
        stop_count_before = len(signal_log.read_text().splitlines())
        unknown_child = run(["/bin/sh", str(test_script), "start"], env)
        assert unknown_child.returncode == 2, f"mentohust accepted UNKNOWN child: {unknown_child.returncode}"
        assert "startup readiness could not be verified" in log.read_text()
        assert "Daemon startup rollback incomplete (primary_status=2, rollback_status=2)" in log.read_text()
        assert sleep_count.read_text().strip() == "1"
        assert len(signal_log.read_text().splitlines()) == stop_count_before, "UNKNOWN rollback must not signal"
        del env["MOCK_START_STATE"]

        # UNKNOWN blocks both stop and restart; no signal or replacement launch.
        state.write_text("unknown")
        starts_before = len(start_log.read_text().splitlines())
        stops_before = len(signal_log.read_text().splitlines())
        for action in ("stop", "restart"):
            result = run(["/bin/sh", str(test_script), action], env)
            assert result.returncode == 2, (
                f"mentohust {action} must reject UNKNOWN, got {result.returncode}"
            )
        assert len(start_log.read_text().splitlines()) == starts_before
        assert len(signal_log.read_text().splitlines()) == stops_before


TTYD_SCRIPT = ROOT / "trunk/user/ttyd/ttyd.sh"
TTYD_TEST = ROOT / "trunk/user/ttyd/tests/ttyd_lifecycle.sh"


def check_ttyd_start_errno_contract():
    services = RC_SERVICES_SOURCE.read_text()
    start = extract_c_function_body(
        services, "start_ttyd_with_mode(int ttyd_mode)"
    )

    compact_start = "".join(start.split())
    protected_gate = start.index('services_protected_listener_start_status("ttyd")')
    action_dispatch = start.index("services_eval_script_action_status(")
    assert protected_gate < action_dispatch
    assert 'returnservices_eval_script_action_status("ttyd","/usr/bin/ttyd.sh","start");' in compact_start
    assert "eval(" not in start
    protected_return = start.index("return start_status;", protected_gate)
    assert protected_gate < protected_return < action_dispatch
    shared_action = extract_c_function_body(
        services, "services_eval_script_action_status(const char *service_name,"
    )
    normalize = shared_action.index("rc_service_eval_failure_errno(")
    restore_errno = shared_action.index("errno = failure_errno;", normalize)
    failure_return = shared_action.index("return failure_errno;", restore_errno)
    assert normalize < restore_errno < failure_return

    # PID1 treats positive service returns as errno-style statuses, not
    # as shell child exit codes; the errno side channel is captured as well.
    boot = extract_c_function_body(
        services, "start_services_once(int is_ap_mode, int *fatal_rollback_status,"
    )
    boot_launch = boot.index("ttyd_start_status = start_ttyd();")
    boot_errno = boot.index("ttyd_start_errno = errno;", boot_launch)
    boot_aggregate = boot.index(
        "rc_service_start_status_with_errno(", boot_errno
    )
    assert boot_launch < boot_errno < boot_aggregate
    print("ttyd startup wait-status normalization before PID1 aggregation: PASS")


def check_ttyd():
    for path in (TTYD_SCRIPT, TTYD_TEST):
        syntax_check = run(["/bin/sh", "-n", str(path)], os.environ.copy())
        assert syntax_check.returncode == 0, syntax_check.stderr

    env = os.environ.copy()
    env["PROCESS_LIFECYCLE_LIB"] = str(
        ROOT / "trunk/user/shared/scripts/process_lifecycle.sh"
    )
    result = run(["/bin/sh", str(TTYD_TEST)], env)
    assert result.returncode == 0, (
        f"ttyd tri-state lifecycle regression failed: {result.stderr}\n{result.stdout}"
    )
    assert "ttyd tri-state lifecycle, checked NVRAM, detached-child readiness, restart gate, initialization and lock-release status regression: PASS" in result.stdout


SSHD_SCRIPT = ROOT / "trunk/user/openssh/sshd.sh"
DROPBEAR_SSHD_SCRIPT = ROOT / "trunk/user/dropbear/sshd.sh"


def check_sshd():
    syntax_check = run(["/bin/sh", "-n", str(SSHD_SCRIPT)], os.environ.copy())
    sshd_source = SSHD_SCRIPT.read_text()
    assert "func_config_path_check()" in sshd_source
    assert "func_storage_dir_check()" in sshd_source
    assert "func_storage_dir_prepare()" in sshd_source
    assert 'func_storage_dir_check || return $?' in sshd_source
    assert 'cat > "$config_tmp" <<EOF' in sshd_source
    assert 'mv "$config_tmp" "$sshd_config"' in sshd_source
    assert "config_tmp_id=$(stat -L -c '%i' /proc/self 2>/dev/null)" in sshd_source
    assert 'config_tmp="${sshd_config}.tmp.${config_tmp_id}"' in sshd_source
    assert "func_validate_host_key()" in sshd_source
    assert "func_validate_host_keys()" in sshd_source
    assert '"$ssh_keygen_bin" -y -P "" -f "$key_path"' in sshd_source
    assert "refusing multiply-linked host key" in sshd_source
    assert 'if [ "$key_requirement" = "required" ]; then' in sshd_source
    assert 'required host key is missing: $key_path' in sshd_source
    assert 'func_validate_host_keys required' in sshd_source
    assert syntax_check.returncode == 0, syntax_check.stderr
    with tempfile.TemporaryDirectory(prefix="sshd-lifecycle-") as tmp:
        base = Path(tmp)
        bin_dir = mock_bin(base / "bin")
        storage = base / "storage"
        storage.mkdir()
        old_path = base / "old-storage"
        old_path.mkdir()
        for name in ("ssh_host_rsa_key", "ssh_host_ed25519_key"):
            (storage / name).write_text("test-key")
        config = storage / "sshd_config"
        config.write_text("Port 22\\n")
        run_dir = base / "run"
        run_dir.mkdir()
        sshd_log = base / "sshd.log"
        killall_log = base / "killall.log"
        lifecycle_helper = base / "process_lifecycle.sh"
        lifecycle_helper.write_text(
            'pl_stop_named()\n{\n\tkillall -q "$1"\n}\n'
        )
        executable(bin_dir / "sshd", """#!/bin/sh
echo "$*" >> "$MOCK_SSHD_LOG"
exit "${MOCK_SSHD_STATUS:-0}"
""")
        executable(bin_dir / "killall", """#!/bin/sh
printf '%s\\n' "$*" >> "$MOCK_KILLALL_LOG"
exit "${MOCK_KILLALL_STATUS:-0}"
""")
        executable(bin_dir / "ssh-keygen", """#!/bin/sh
case "$1" in
  -A)
    for path in "$SSHD_RSA_KEY" "$SSHD_ED25519_KEY"; do
      if [ "$path" = "$SSHD_ED25519_KEY" ] && [ "${MOCK_KEYGEN_OMIT_ED25519:-0}" = 1 ]; then
        continue
      fi
      [ -f "$path" ] || printf '%s\\n' generated-key > "$path" || exit 1
    done
    exit "${MOCK_KEYGEN_STATUS:-0}"
    ;;
  -y)
    [ "$2" = "-P" ] && [ -z "$3" ] && [ "$4" = "-f" ] || exit 64
    [ -s "$5" ] || exit 1
    IFS= read -r key_data < "$5" || [ -n "$key_data" ] || exit 1
    case "$key_data" in test-key|generated-key) exit 0 ;; *) exit 1 ;; esac
    ;;
  *) exit 64 ;;
esac
""")

        env = os.environ.copy()
        env.update({
            "PATH": str(bin_dir) + os.pathsep + env.get("PATH", ""),
            "MOCK_SSHD_LOG": str(sshd_log),
            "MOCK_KILLALL_LOG": str(killall_log),
            "PROCESS_LIFECYCLE_LIB": str(lifecycle_helper),
            "MOCK_LOG": str(base / "logger.log"),
            "MOCK_SSHD_STATUS": "59",
            "MOCK_KILLALL_STATUS": "61",
            "SSHD_STORAGE_DIR": str(storage),
            "SSHD_CONFIG_FILE": str(config),
            "SSHD_RSA_KEY": str(storage / "ssh_host_rsa_key"),
            "SSHD_ED25519_KEY": str(storage / "ssh_host_ed25519_key"),
            "SSHD_OLD_PATH": str(old_path),
            "SSHD_BIN": str(bin_dir / "sshd"),
            "SSHD_KEYGEN_BIN": str(bin_dir / "ssh-keygen"),
            "SSHD_UTMP_FILE": str(run_dir / "utmp"),
            "SSHD_PID_FILE": str(run_dir / "sshd.pid"),
        })
        # Existing supported host keys must be parseable, private and single-linked.
        rsa_key = storage / "ssh_host_rsa_key"
        ed25519_key = storage / "ssh_host_ed25519_key"
        base_calls = sshd_log.read_text().splitlines() if sshd_log.exists() else []
        rsa_key.write_text("truncated-private-key")
        invalid_key = run(["/bin/sh", str(SSHD_SCRIPT), "start"], env)
        assert invalid_key.returncode != 0, "sshd accepted a malformed existing host key"
        assert rsa_key.read_text() == "truncated-private-key", "malformed host key was overwritten"
        assert (sshd_log.read_text().splitlines() if sshd_log.exists() else []) == base_calls

        rsa_key.write_text("test-key")
        ed25519_key.write_text("test-key")
        ed25519_key.chmod(0o644)
        external_key = base / "external-host-key"
        external_key.write_text("test-key")
        ed25519_key.unlink()
        ed25519_key.symlink_to(external_key)
        linked_key = run(["/bin/sh", str(SSHD_SCRIPT), "start"], env)
        assert linked_key.returncode != 0, "sshd accepted a symlinked host key"
        assert external_key.stat().st_mode & 0o777 == 0o644, "symlink target permissions changed"
        assert (sshd_log.read_text().splitlines() if sshd_log.exists() else []) == base_calls

        ed25519_key.unlink()
        ed25519_key.write_text("test-key\\n")
        ed25519_key.chmod(0o644)
        hardlink_key = base / "external-hardlink-host-key"
        if hardlink_key.exists():
            hardlink_key.unlink()
        os.link(ed25519_key, hardlink_key)
        multiply_linked = run(["/bin/sh", str(SSHD_SCRIPT), "start"], env)
        assert multiply_linked.returncode != 0, "sshd accepted a multiply-linked host key"
        assert ed25519_key.stat().st_mode & 0o777 == 0o644, "multiply-linked key permissions changed"
        assert (sshd_log.read_text().splitlines() if sshd_log.exists() else []) == base_calls

        # OpenSSH 9.7 ssh-keygen -A creates the supported key set; DSA is not required.
        hardlink_key.unlink()
        ed25519_key.unlink()
        generated_env = env.copy()
        generated_env["MOCK_SSHD_STATUS"] = "0"
        generated = run(["/bin/sh", str(SSHD_SCRIPT), "start"], generated_env)
        assert generated.returncode == 0, generated.stderr
        assert ed25519_key.read_text().strip() == "generated-key"
        assert ed25519_key.stat().st_mode & 0o777 == 0o600
        assert not (storage / "ssh_host_dsa_key").exists(), "OpenSSH 9.7 unexpectedly generated a DSA key"
        assert "ssh_host_dsa_key" not in config.read_text(), "fresh sshd_config advertises a DSA host key"

        # A successful generator exit is not proof that each supported key exists.
        ed25519_key.unlink()
        before_omitted_launch = sshd_log.read_text().splitlines()
        omitted_env = generated_env.copy()
        omitted_env["MOCK_KEYGEN_OMIT_ED25519"] = "1"
        omitted = run(["/bin/sh", str(SSHD_SCRIPT), "start"], omitted_env)
        assert omitted.returncode != 0, "sshd accepted incomplete host-key generation"
        assert not ed25519_key.exists(), "mock generator unexpectedly created the omitted ED25519 key"
        assert sshd_log.read_text().splitlines() == before_omitted_launch, "sshd launched without all required host keys"

        # The config path is privileged input: reject symlinks (including dangling
        # ones) before SSHD or any other startup side effect can follow them.
        external_config = base / "external-sshd-config"
        external_config.write_text("do-not-overwrite\\n")
        config_link = storage / "sshd_config-link"
        config_link.symlink_to(external_config)
        before_calls = sshd_log.read_text().splitlines() if sshd_log.exists() else []
        linked_env = env.copy()
        linked_env["SSHD_CONFIG_FILE"] = str(config_link)
        linked = run(["/bin/sh", str(SSHD_SCRIPT), "start"], linked_env)
        assert linked.returncode != 0, "sshd followed a symlinked config path"
        assert external_config.read_text() == "do-not-overwrite\\n"
        assert (sshd_log.read_text().splitlines() if sshd_log.exists() else []) == before_calls

        dangling_target = base / "dangling-sshd-target"
        dangling_link = storage / "dangling-sshd-config"
        dangling_link.symlink_to(dangling_target)
        dangling_env = env.copy()
        dangling_env["SSHD_CONFIG_FILE"] = str(dangling_link)
        dangling = run(["/bin/sh", str(SSHD_SCRIPT), "start"], dangling_env)
        assert dangling.returncode != 0, "sshd accepted a dangling config symlink"
        assert not dangling_target.exists(), "config creation followed a dangling symlink"
        assert not sshd_log.exists() or sshd_log.read_text().splitlines() == before_calls

        # A symlinked storage directory must not redirect root key/config writes.
        external_storage = base / "external-ssh-storage"
        external_storage.mkdir()
        external_keys = {
            "ssh_host_rsa_key": "test-key",
            "ssh_host_ed25519_key": "test-key",
        }
        for name, value in external_keys.items():
            key_path = external_storage / name
            key_path.write_text(value)
            key_path.chmod(0o644)
        linked_storage = base / "linked-ssh-storage"
        linked_storage.symlink_to(external_storage, target_is_directory=True)
        linked_storage_env = env.copy()
        linked_storage_env.update({
            "SSHD_STORAGE_DIR": str(linked_storage),
            "SSHD_CONFIG_FILE": str(linked_storage / "sshd_config"),
            "SSHD_RSA_KEY": str(linked_storage / "ssh_host_rsa_key"),
            "SSHD_ED25519_KEY": str(linked_storage / "ssh_host_ed25519_key"),
        })
        before_linked_storage_calls = (
            sshd_log.read_text().splitlines() if sshd_log.exists() else []
        )
        linked_storage_start = run(
            ["/bin/sh", str(SSHD_SCRIPT), "start"], linked_storage_env
        )
        assert linked_storage_start.returncode != 0, (
            "sshd accepted a symlinked host-key storage directory"
        )
        assert linked_storage.is_symlink(), "unsafe storage symlink was replaced"
        for name, value in external_keys.items():
            key_path = external_storage / name
            assert key_path.read_text() == value, (
                f"symlinked storage operation changed {name}"
            )
            assert key_path.stat().st_mode & 0o777 == 0o644, (
                f"symlinked storage operation changed {name} permissions"
            )
        assert not (external_storage / "sshd_config").exists(), (
            "sshd published a config through its symlinked storage directory"
        )
        assert (
            sshd_log.read_text().splitlines() if sshd_log.exists() else []
        ) == before_linked_storage_calls, (
            "sshd launched despite a symlinked host-key storage directory"
        )

        # Missing configuration is staged privately and atomically published.
        fresh_config = storage / "fresh_sshd_config"
        fresh_env = env.copy()
        fresh_env["SSHD_CONFIG_FILE"] = str(fresh_config)
        fresh_env["MOCK_SSHD_STATUS"] = "0"
        fresh_start = run(["/bin/sh", str(SSHD_SCRIPT), "start"], fresh_env)
        assert fresh_start.returncode == 0, fresh_start.stderr
        assert fresh_config.is_file() and not fresh_config.is_symlink()
        assert fresh_config.stat().st_mode & 0o777 == 0o644
        assert "HostKey " in fresh_config.read_text()
        assert not list(storage.glob("fresh_sshd_config.tmp.*")), "config staging file leaked"

        failed_start = run(["/bin/sh", str(SSHD_SCRIPT), "start"], env)
        assert failed_start.returncode == 59, (
            f"sshd must propagate launch status 59, got {failed_start.returncode}"
        )
        assert "daemon launch failed (status=59)" in (base / "logger.log").read_text()
        env["MOCK_SSHD_STATUS"] = "0"
        started = run(["/bin/sh", str(SSHD_SCRIPT), "start"], env)
        assert started.returncode == 0, started.stderr
        stopped = run(["/bin/sh", str(SSHD_SCRIPT), "stop"], env)
        assert stopped.returncode == 61, (
            f"sshd must propagate lifecycle stop status 61, got {stopped.returncode}"
        )
        assert killall_log.read_text().splitlines() == ["-q sshd"], (
            "sshd direct stop must delegate exactly one stop to the process helper"
        )


def check_dropbear():
    script = DROPBEAR_SSHD_SCRIPT.read_text()
    assert "dropbear_process_identity_matches()" in script
    assert "dropbear_process_state()" in script
    assert "stat -L -c '%d:%i'" in script
    assert "dropbear_identity_start_time" in script
    assert 'kill -TERM "$dropbear_stop_pid"' in script
    assert 'kill -KILL "$dropbear_stop_pid"' in script
    assert "pidof dropbear" not in script
    assert "killall -q dropbear" not in script
    assert "func_validate_key()" in script
    assert "func_storage_dir_check()" in script
    assert "func_storage_dir_prepare()" in script
    assert "Refusing unsafe host-key storage directory" in script
    assert '"$dropbearkey_bin" -y -f "$key_file"' in script
    assert '[ ! -s "$key_file" ]' in script
    assert "stat -c '%h' \"$ensure_key_path\"" in script
    assert "Refusing multiply-linked" in script
    assert r"\\${" not in script

    syntax = run(["/bin/sh", "-n", str(DROPBEAR_SSHD_SCRIPT)], os.environ.copy())
    assert syntax.returncode == 0, syntax.stderr
    makefile = (ROOT / "trunk/user/dropbear/Makefile").read_text()
    assert "$(INSTALL_BIN) ./sshd.sh $(ROMFSDIR)/usr/bin/sshd.sh" in makefile
    lifecycle_test = ROOT / "trunk/user/dropbear/tests/dropbear_daemon_lifecycle.sh"
    assert lifecycle_test.is_file()
    fixture_syntax = run(["/bin/sh", "-n", str(lifecycle_test)], os.environ.copy())
    assert fixture_syntax.returncode == 0, fixture_syntax.stderr

def check_aria2_reload():
    source = ARIA2_SCRIPT.read_text()
    makefile = ARIA2_MAKEFILE.read_text()
    assert "--no-check-certificate" not in makefile
    assert "hexdump -v -n 16" in source
    assert "aria2.rpc-secret" in source
    assert "rpc-secret=$aria_rpc_secret" in source
    assert "mktemp" not in source
    assert "ARIA_FILE_OPS=/sbin/storage_file" in source
    assert '"$ARIA_FILE_OPS" exists 7 aria2.conf' in source
    assert '"$ARIA_FILE_OPS" read 7 aria2.conf' in source
    assert '"$ARIA_FILE_OPS" create 7 aria2.conf 600' in source
    assert '"$ARIA_FILE_OPS" publish 7 aria2.conf 600' in source
    assert '"$ARIA_FILE_OPS" create 7 aria2.rpc-secret 600' in source
    assert 'CONFIG_TMP=' not in source
    assert "nvram get http_passwd" not in source
    assert "check-certificate=true" in source
    assert "check-certificate=false" not in source
    assert "aria_process_identity_matches()" in source
    assert "aria_process_state()" in source
    assert "aria_signal_identity()" in source
    assert "stat -L -c '%d:%i'" in source
    assert "aria_stat_start_time" in source
    assert "pidof aria2c" not in source
    assert "killall -q aria2c" not in source
    assert "aria_read_start_settings()" in source
    assert "nvram get_checked aria_pport" in source
    assert "nvram get_checked aria_rport" in source
    assert "nvram get_checked http_proto" in source
    assert "nvram get aria_pport" not in source
    assert "nvram get aria_rport" not in source
    assert "nvram get http_proto" not in source
    assert 'if [ "$aria_http_proto" != "0" ]; then' in source
    start_body = source[source.index("func_start()"):source.index("\nfunc_stop()", source.index("func_start()"))]
    pin_call = "if ! aria_pin_start_directories; then"
    assert pin_call in start_body
    assert start_body.index("if aria_read_start_settings; then") < start_body.index(pin_call)
    assert start_body.index(pin_call) < start_body.index("FILE_CONF=")
    ensure_call = '"$ARIA_FILE_OPS" ensure 7 incomplete.lst 0666'
    config_check = '"$ARIA_FILE_OPS" exists 7 aria2.conf'
    assert ensure_call in start_body
    assert config_check in start_body
    assert start_body.index(pin_call) < start_body.index(ensure_call)
    assert start_body.index(ensure_call) < start_body.index(config_check)

    syntax = run(["/bin/sh", "-n", str(ARIA2_SCRIPT)], os.environ.copy())
    assert syntax.returncode == 0, syntax.stderr
    reload_start = source.index("func_reload()")
    reload_end = source.index("\ncase", reload_start)
    reload_body = source[reload_start:reload_end]
    assert "aria_process_state" in reload_body
    assert 'aria_signal_identity HUP "$tr_reload_pid" "$tr_reload_start"' in reload_body
    assert '1) echo "Error: $SVC_NAME is not started!"; return 1 ;;' in reload_body

    lifecycle_test = ROOT / "trunk/user/aria2/tests/aria2_process_identity.sh"
    assert lifecycle_test.is_file()
    fixture_syntax = run(["/bin/sh", "-n", str(lifecycle_test)], os.environ.copy())
    assert fixture_syntax.returncode == 0, fixture_syntax.stderr
    # The complete procfs/PID-reuse matrix can exceed ten seconds on a loaded CI worker.
    result = run(["/bin/sh", str(lifecycle_test)], os.environ.copy(), timeout=30)
    assert result.returncode == 0, result.stdout + result.stderr
    assert "Aria2 malformed procfs fails closed for all lifecycle operations: PASS" in result.stdout
    assert "Aria2 default HTTPS certificate verification is enabled: PASS" in result.stdout
    nvram_test = ARIA2_NVRAM_TEST
    assert nvram_test.is_file()
    nvram_syntax = run(["/bin/sh", "-n", str(nvram_test)], os.environ.copy())
    assert nvram_syntax.returncode == 0, nvram_syntax.stderr
    nvram_result = run(["/bin/sh", str(nvram_test)], os.environ.copy())
    assert nvram_result.returncode == 0, nvram_result.stdout + nvram_result.stderr
    assert "Aria2 checked NVRAM ports and HTTP protocol fail closed before storage mutation: PASS" in nvram_result.stdout



def check_shared_process_lifecycle():
    helper = PROCESS_LIFECYCLE_LIB.read_text()
    test = PROCESS_LIFECYCLE_TEST.read_text()
    makefile = SHARED_MAKEFILE.read_text()
    assert "pl_process_state()" in helper
    assert "pl_wait_stopped()" in helper
    assert "pl_wait_started()" in helper
    assert "pl_stop_named()" in helper
    assert "$(INSTALL_BIN) $(CURDIR)/scripts/process_lifecycle.sh $(ROMFSDIR)/usr/lib/process_lifecycle.sh" in makefile
    for token in ("empty-success", "malformed", "inconsistent", "post-TERM UNKNOWN accepted",
                  "sleep failure", "stubborn daemon accepted", "UNKNOWN authorized a signal",
                  "count_event 'KILL:123'", "ABSENT startup timeout accepted",
                  "UNKNOWN inventory accepted", "interrupted startup wait", "delayed RUNNING start"):
        assert token in test, f"shared lifecycle regression missing {token}"
    for path in (PROCESS_LIFECYCLE_LIB, PROCESS_LIFECYCLE_TEST):
        syntax = run(["/bin/sh", "-n", str(path)], os.environ.copy())
        assert syntax.returncode == 0, syntax.stderr
    result = run(["/bin/sh", str(PROCESS_LIFECYCLE_TEST)], os.environ.copy())
    assert result.returncode == 0, result.stderr
    assert "shared process lifecycle regression: PASS" in result.stdout


def check_vlmcsd_iperf3_checked_enable_reads():
    services = RC_SERVICES_SOURCE.read_text()
    launch_helper = extract_c_function_body(
        services,
        "optional_daemon_start_launcher_status(const char *service_name, const char *script_path)\n{",
    )
    compact_launch_helper = "".join(launch_helper.split())
    launch_at = compact_launch_helper.index('launch_status=eval(script_path,"start");')
    errno_clear_at = compact_launch_helper.rfind("errno=0;", 0, launch_at)
    errno_capture_at = compact_launch_helper.index("launch_errno=errno;", launch_at)
    success_gate_at = compact_launch_helper.index(
        "if(launch_status==0)", errno_capture_at
    )
    normalize_at = compact_launch_helper.index(
        "failure_errno=rc_service_eval_failure_errno(", success_gate_at
    )
    log_at = compact_launch_helper.index("logmessage(", normalize_at)
    errno_restore_at = compact_launch_helper.index("errno=failure_errno;", log_at)
    failure_return_at = compact_launch_helper.index(
        "returnfailure_errno;", errno_restore_at
    )
    assert (
        errno_clear_at < launch_at < errno_capture_at < success_gate_at
        < normalize_at < log_at < errno_restore_at < failure_return_at
        and "returnlaunch_status;" not in compact_launch_helper
    )

    for name, key, stop_name in (
        ("vlmcsd", "vlmcsd_enable", "vlmcsd"),
        ("iperf3", "iperf3_enable", "iperf3"),
    ):
        start_body = extract_c_function_body(services, "start_" + name + "(void)")
        restart_body = extract_c_function_body(services, "restart_" + name + "(void)")
        helper_body = extract_c_function_body(
            services, "start_" + name + "_with_mode(int enabled)"
        )
        compact_start = "".join(start_body.split())
        compact_restart = "".join(restart_body.split())
        compact_helper = "".join(helper_body.split())
        read_call = (
            'service_enabled_mode_status("' + name + '","' + key + '",&enabled);'
        )
        assert read_call in compact_start
        assert compact_start.index(read_call) < compact_start.index("if(config_status!=0)")
        assert compact_start.index("if(config_status!=0)") < compact_start.index(
            "returnstart_" + name + "_with_mode(enabled);"
        )
        assert read_call in compact_restart
        config_failure = compact_restart.index("if(config_status!=0)")
        disabled_stop = "if(enabled!=1)returnstop_" + stop_name + "();"
        listener_check = 'services_protected_listener_start_status("' + name + '")'
        restart_action = (
            'services_eval_script_action_status("' + name + '","/usr/bin/' +
            name + '.sh","restart")'
        )
        assert compact_restart.index(read_call) < config_failure < compact_restart.index(disabled_stop)
        assert disabled_stop in compact_restart
        assert listener_check in compact_restart and restart_action in compact_restart
        assert compact_restart.index(disabled_stop) < compact_restart.index(listener_check) < compact_restart.index(restart_action)
        assert "stop_status" not in compact_restart
        assert "start_" + name + "_with_mode" not in compact_restart
        assert "if(enabled!=1)" in compact_helper
        assert "return0;" in compact_helper
        assert 'optional_daemon_start_status("' + name + '", "' + name + '")' in helper_body
        adapter_call = (
            'returnoptional_daemon_start_launcher_status("' + name +
            '","/usr/bin/' + name + '.sh");'
        )
        assert adapter_call in compact_helper
        assert "eval(" not in compact_helper
        assert compact_helper.index("services_protected_listener_start_status(") < compact_helper.index(
            'optional_daemon_start_status("' + name + '","' + name + '")'
        ) < compact_helper.index("if(start_status>0)return0;") < compact_helper.index(
            "if(start_status<0)returnstart_status;"
        ) < compact_helper.index(adapter_call)
        assert "nvram_get_int(" not in start_body
        assert "nvram_safe_get(" not in start_body
        assert "nvram_get_int(" not in restart_body
        assert "nvram_safe_get(" not in restart_body



def check_optional_daemon_launcher_status_normalization():
    services = RC_SERVICES_SOURCE.read_text()
    cases = (
        ("start_syslogd_unlocked(", "syslogd", "_eval("),
        ("start_klogd_unlocked(", "klogd", "eval("),
        ("start_rstats_enabled_unlocked(", "rstats", "eval("),
        ("start_lltd_enabled_unlocked(", "lld2d", "eval("),
    )

    for signature, service_name, launcher in cases:
        body = extract_c_function_body(services, signature)
        launch = body.index("start_status = " + launcher)
        clear_errno = body.rfind("errno = 0;", 0, launch)
        assert clear_errno >= 0, service_name + " launcher must clear stale errno"
        normalize = body.index(
            "start_errno = rc_service_eval_failure_errno(start_status, errno);",
            launch,
        )
        rollback = body.index(
            'optional_daemon_rollback_failed_start("' + service_name + '"',
            normalize,
        )
        rollback_call = body[rollback:body.index(";", rollback) + 1]
        compact_call = "".join(rollback_call.split())
        assert compact_call == (
            'optional_daemon_rollback_failed_start("' + service_name
            + '",start_errno,start_errno);'
        )
        assert normalize < rollback
        # Later rollback calls in this function can consume positive
        # errno-style probe results. The launcher-specific call above is
        # already checked exactly; do not reject unrelated status domains
        # with a whole-function search.

    for signature in (
        "logger_lifecycle_lock_finish(",
        "rstats_lifecycle_lock_finish(",
        "lltd_lifecycle_lock_finish(",
    ):
        finish = extract_c_function_body(services, signature)
        assert "status > 0" in finish and "errno" in finish

    print(
        "syslogd/klogd/rstats/LLTD return normalized errno, not shell wait status: PASS"
    )


def check_optional_daemon_start_errno_preservation():
    services = RC_SERVICES_SOURCE.read_text()
    policy = OPTIONAL_DAEMON_POLICY.read_text()
    test = (ROOT / "trunk/user/rc/src/tests/optional_daemon_policy.c").read_text()

    start_body = extract_c_function_body(
        services,
        "optional_daemon_start_status(const char *service_name, const char *process_name)\n{",
    )
    compact_start = "".join(start_body.split())
    assert (
        "returnoptional_daemon_start_failure_status("
        "scan_error,service_name,optional_daemon_start_log_failure);"
    ) in compact_start

    logger_body = extract_c_function_body(
        services, "optional_daemon_start_log_failure(const char *service_name, int failure_errno)\n{"
    )
    assert "logmessage(LOGNAME," in logger_body
    assert "failure_errno" in logger_body

    policy_body = extract_c_function_body(
        policy, "optional_daemon_start_failure_status("
    )
    compact_policy = "".join(policy_body.split())
    first_errno = compact_policy.index("errno=failure_errno;")
    logger_call = compact_policy.index("logger(service_name,failure_errno);")
    restored_errno = compact_policy.rindex("errno=failure_errno;")
    assert first_errno < logger_call < restored_errno
    assert compact_policy.count("errno=failure_errno;") == 2
    assert "failure_errno=scan_error>0?scan_error:EIO;" in compact_policy
    assert "if(!service_name||!service_name[0]||!logger)return-EINVAL;" in compact_policy

    compact_test = "".join(test.split())
    for token in (
        "test_start_failure_errno_survives_logging",
        "errno=EBADF;",
        'EACCES,"crond",fake_start_failure_logger)==-1',
        "assert(errno==EACCES)",
        '0,"dnsmasq",fake_start_failure_logger)==-1',
        "assert(errno==EIO)",
    ):
        assert token in compact_test, token

    print("optional daemon UNKNOWN-start errno survives logging regression: PASS")


def check_optional_daemon_stop_errno_preservation():
    services = RC_SERVICES_SOURCE.read_text()
    policy = (ROOT / "trunk/user/rc/src/optional_daemon_policy.h").read_text()
    test = (ROOT / "trunk/user/rc/src/tests/optional_daemon_policy.c").read_text()

    stop_signature = (
        "optional_daemon_stop_status(const char *service_name, "
        "const char *process_name,\n\t\t\t    int command_status)"
    )
    stop_body = extract_c_function_body(services, stop_signature)
    compact_stop = "".join(stop_body.split())
    assert compact_stop.index("intcommand_errno=errno;") < compact_stop.index(
        "optional_daemon_presence(process_name,&scan_error)"
    )
    assert "optional_daemon_stop_failure_errno(command_status,command_errno,presence,scan_error)" in compact_stop
    assert "intfailure_errno;" in compact_stop
    failure_assignment = compact_stop.index("failure_errno=optional_daemon_stop_failure_errno(")
    log_call = compact_stop.index("logmessage(LOGNAME,")
    errno_restore = compact_stop.rindex("errno=failure_errno;")
    assert compact_stop.count("errno=failure_errno;") == 2
    assert failure_assignment < log_call < errno_restore

    policy_body = extract_c_function_body(policy, "optional_daemon_stop_failure_errno(")
    compact_policy = "".join(policy_body.split())
    assert compact_policy.index("if(command_status!=0)") < compact_policy.index(
        "if(state==PROCESS_PRESENCE_UNKNOWN)"
    )
    assert "returncommand_errno>0?command_errno:EIO;" in compact_policy
    assert "returnscan_error>0?scan_error:EIO;" in compact_policy
    assert "returnEBUSY;" in compact_policy

    compact_test = "".join(test.split())
    for token in (
        "test_stop_failure_preserves_primary_errno",
        "EPERM,PROCESS_PRESENCE_UNKNOWN,EACCES",
        "PROCESS_PRESENCE_RUNNING,0)==EBUSY",
    ):
        assert token in compact_test, token

    for function, launcher in (
        ("stop_vlmcsd(void)", 'eval("/usr/bin/vlmcsd.sh","stop")'),
        ("stop_iperf3(void)", 'eval("/usr/bin/iperf3.sh","stop")'),
    ):
        body = "".join(extract_c_function_body(services, function).split())
        assert body.index("errno=0;") < body.index(launcher)
        assert body.index(launcher) < body.index("optional_daemon_stop_status(")


def check_shadowsocks_detached_worker_rollback_diagnostics():
    services = RC_SERVICES_SOURCE.read_text()
    helper = extract_c_function_body(
        services,
        "start_detached_ss_worker(const char *script_path, char *const argv[])",
    )
    compact_helper = "".join(helper.split())

    assert (
        "rc_detached_exec_start_report_cleanup(argv,NULL,&cleanup_status)"
        in compact_helper
    )
    assert (
        "rc_first_service_start_status(launch_status,cleanup_status)"
        in compact_helper
    )
    assert "if(cleanup_status!=0)" in compact_helper
    assert "rollback cleanup or SIGCHLD recovery incomplete" in helper
    assert "if(launch_status!=0)" in compact_helper
    assert 'errno=saved_errno;' in compact_helper

    for signature in (
        "update_chnroute(void)",
        "update_gfwlist(void)",
        "update_dlink(void)",
        "reset_dlink(void)",
    ):
        body = extract_c_function_body(services, signature)
        compact_body = "".join(body.split())
        assert "returnstart_detached_ss_worker(argv[0],argv);" in compact_body, (
            signature + " must preserve cleanup diagnostics from detached worker launch"
        )
        assert "rc_detached_exec_start(" not in body

    print("Shadowsocks detached worker rollback diagnostics source contract: PASS")

if __name__ == "__main__":
    check_autostart_seed_staging_avoids_unavailable_mktemp()
    check_shadowsocks_autostart_avoids_duplicate_boot_start()
    check_dns_forwarder_rc_shutdown_registration()
    check_ralink_iappd_rc_shutdown_registration()
    check_shared_process_lifecycle()
    check_rc_optional_daemon_enable_reads()
    check_vlmcsd_iperf3_checked_enable_reads()
    check_services_eval_script_action_status()
    check_scutclient()
    check_vlmcsd()
    check_iperf3()
    check_mentohust()
    check_ttyd_start_errno_contract()
    check_ttyd()
    check_sshd()
    check_dropbear()
    check_aria2_reload()
    check_optional_daemon_start_errno_preservation()
    check_optional_daemon_launcher_status_normalization()
    check_optional_daemon_stop_errno_preservation()
    check_shadowsocks_detached_worker_rollback_diagnostics()
    print("optional app launch/lifecycle status regressions: PASS")
