#!/usr/bin/env python3
"""Guard the RC boot-to-SQM shaping integration."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def region(source: str, start: str, end: str) -> str:
    begin = source.find(start)
    if begin < 0:
        raise AssertionError(f"missing source marker: {start}")
    finish = source.find(end, begin + len(start))
    if finish < 0:
        raise AssertionError(f"missing source marker: {end}")
    return source[begin:finish]


def main() -> None:
    source = (ROOT / "trunk/user/rc/src/services.c").read_text()
    service_status = (ROOT / "trunk/user/rc/src/service_start_status.h").read_text()
    service_status_test = (ROOT / "trunk/user/rc/src/tests/service_start_status.c").read_text()
    boot = region(source, "start_services_once(int is_ap_mode, int *fatal_rollback_status)",
                  "\nint\nstop_services(int stopall)")
    launcher = region(source, "static int\nsqm_run_action(const char *action)",
                      "\nint stop_sqm(void){")
    stop_wrapper = region(source, "int stop_sqm(void){", "\nint start_sqm(void){")
    wrapper = region(source, "int start_sqm(void){",
                     "\nint restart_sqm(void){")
    restart_wrapper = region(source, "int restart_sqm(void){", "\n#endif")
    run_script = (ROOT / "trunk/user/sqm-qos/files/usr/lib/sqm/run.sh").read_text()
    functions = (ROOT / "trunk/user/sqm-qos/files/usr/lib/sqm/functions.sh").read_text()
    start_script = (ROOT / "trunk/user/sqm-qos/files/usr/lib/sqm/start-sqm").read_text()
    stop_script = (ROOT / "trunk/user/sqm-qos/files/usr/lib/sqm/stop-sqm").read_text()
    run_test = (ROOT / "trunk/user/sqm-qos/tests/run_lifecycle.sh").read_text()
    stop_test = (ROOT / "trunk/user/sqm-qos/tests/stop_status.sh").read_text()
    state_test = (ROOT / "trunk/user/sqm-qos/tests/state_file_quote.sh").read_text()
    start_test = (ROOT / "trunk/user/sqm-qos/tests/start_status.sh").read_text()
    state_writer = region(functions, "write_state_file() {", "\n}\n")
    iface_validator = region(functions, "sqm_iface_name_is_valid() {", "\n}\n")
    script_validator = region(functions, "sqm_qos_script_name_is_valid() {", "\n}\n")
    start_rollback = region(start_script, "if sqm_stop; then", '\nexit "${start_status}"')
    workflow = (ROOT / ".github/workflows/sqm-qos-lifecycle.yml").read_text()

    assert "#if defined(APP_SQM)" in boot
    assert "int sqm_start_status, sqm_start_errno;" in boot
    assert '"SQM boot startup failed (status=%d)"' in boot
    boot_compact = "".join(boot.split())
    assert "errno=0;sqm_start_status=start_sqm();sqm_start_errno=errno;" in boot_compact
    assert ("start_status=rc_service_start_status_with_errno("
            "start_status,sqm_start_status,sqm_start_errno);") in boot_compact
    assert "rc_first_service_start_status(start_status,sqm_start_status)" not in boot_compact
    assert "errno = 0;" in launcher
    launch_at = launcher.index('launch_status = eval("/usr/lib/sqm/run.sh", action);')
    errno_clear_at = launcher.rfind("errno = 0;", 0, launch_at)
    errno_capture_at = launcher.index("launch_errno = errno;", launch_at)
    success_gate_at = launcher.index("if (launch_status == 0)", errno_capture_at)
    normalize_at = launcher.index(
        "failure_errno = rc_service_eval_failure_errno(",
        success_gate_at,
    )
    log_at = launcher.index("logmessage(", normalize_at)
    errno_restore_at = launcher.index("errno = failure_errno;", log_at)
    failure_return_at = launcher.index("return failure_errno;", errno_restore_at)
    assert (
        errno_clear_at < launch_at < errno_capture_at < success_gate_at
        < normalize_at < log_at < errno_restore_at < failure_return_at
    )
    assert "return launch_status;" not in launcher
    assert "rc_service_eval_failure_errno(int status, int operation_errno)" in service_status
    for marker in (
        "test_eval_child_exit_status_is_not_errno",
        "rc_service_eval_failure_errno(1, 0) == EIO",
        "rc_service_eval_failure_errno(17, 0) == EIO",
        "rc_service_eval_failure_errno(127, 0) == EIO",
        "rc_service_eval_failure_errno(-1, 0) == EIO",
    ):
        assert marker in service_status_test, marker

    assert 'return sqm_run_action("stop");' in stop_wrapper
    assert '"SQM", "sqm_enable", &sqm_mode' in wrapper
    assert "if (config_status != 0)" in wrapper
    assert "if (sqm_mode != 1)" in wrapper
    assert 'return sqm_run_action("start");' in wrapper

    assert '"SQM", "sqm_enable", &sqm_mode' in restart_wrapper
    assert "if (config_status != 0)" in restart_wrapper
    assert "if (sqm_mode != 1)" in restart_wrapper
    assert "return stop_sqm();" in restart_wrapper
    assert 'return sqm_run_action("restart");' in restart_wrapper
    assert "[ \"${#1}\" -le 15 ]" in iface_validator
    assert "|*[!A-Za-z0-9_.:-]*" in iface_validator
    assert "*.qos) return 0 ;;" in script_validator
    assert "*/*" in script_validator
    assert '. "$SQM_LIB_DIR/functions.sh"' in run_script
    assert 'sqm_iface_name_is_valid "$RUN_IFACE"' in run_script
    start_section = region(run_script, "start_sqm_section() {", "\nsqm_stop_all()")
    assert start_section.index('case "$runmode" in') < start_section.index('sqm_iface_name_is_valid "$IFACE"')
    assert start_section.index('sqm_iface_name_is_valid "$IFACE"') < start_section.index('if [ -L "${SQM_STATE_DIR}/${IFACE}.state" ]')
    assert start_section.index('if [ -L "${SQM_STATE_DIR}/${IFACE}.state" ]') < start_section.index('[ -f "${SQM_STATE_DIR}/${IFACE}.state" ]')
    assert 'echo "sqm: state file must not be a symlink" >&2' in start_section
    assert start_section.index('if [ -e "${SQM_STATE_DIR}/${IFACE}.state" ]') < start_section.index('[ -f "${SQM_STATE_DIR}/${IFACE}.state" ]')
    assert 'echo "sqm: state file must be a regular file" >&2' in start_section
    assert 'ln -s "$TMP_DIR/state-victim" "$STATE_DIR/lo.state"' in run_test
    assert 'mkdir "$STATE_DIR/lo.state"' in run_test
    assert 'non-regular state-file status=$actual expected=1' in run_test
    assert 'symlink state-file status=$actual expected=1' in run_test
    nvram_reader = region(run_script, "sqm_nvram_read() {", "\n}")
    nvram_exporter = region(run_script, "sqm_nvram_export() {", "\n}")
    assert 'SQM_NVRAM_VALUE=$(nvram get "$1")' in nvram_reader
    assert "cannot read NVRAM key" in nvram_reader
    assert 'sqm_nvram_read "$2" || return $?' in nvram_exporter
    assert 'export "$1=$SQM_NVRAM_VALUE"' in nvram_exporter
    assert "sqm_nvram_read sqm_flag || return $?" in start_section
    assert "sqm_nvram_read sqm_active || return $?" in start_section
    assert "sqm_nvram_read sqm_enable || return $?" in start_section
    assert "sqm_nvram_export DOWNLINK sqm_up_speed || return $?" in start_section
    assert "sqm_nvram_export SCRIPT sqm_script || return $?" in start_section
    assert start_section.index("sqm_nvram_read sqm_flag") < start_section.index("sqm_nvram_export DOWNLINK sqm_up_speed")
    assert start_section.index("sqm_nvram_export SCRIPT sqm_script") < start_section.index("runmode_1")
    mode2 = region(run_script, "runmode_2(){", "\n}")
    assert "sqm_nvram_read vlan_filter || return $?" in mode2
    assert "sqm_nvram_read vlan_vid_cpu || return $?" in mode2
    assert mode2.index("sqm_nvram_read vlan_filter") < mode2.index("nvram set hw_nat_mode=2")
    assert mode2.index("sqm_nvram_read vlan_vid_cpu") < mode2.index("rmmod hw_nat")
    assert 'while [ "$vlanenable" != "0" ]' in mode2
    assert "runmode_2 || return $?" in start_section
    assert "run_nvram_read_failure sqm_flag" in run_test
    assert "run_nvram_read_failure sqm_up_speed" in run_test
    assert "run_nvram_mode2_read_failure vlan_filter" in run_test
    assert "run_nvram_mode2_read_failure vlan_vid_cpu" in run_test
    runmode_four = region(run_script, "runmode_4(){", "\n}")
    assert "export IFACE" in runmode_four and "nvram get sqm_active" not in runmode_four
    assert '[ ! -L "$SQM_STATE_DIR" ]' in region(run_script, "sqm_stop_all() {", "\nsqm_start_all()")
    assert 'sqm_iface_name_is_valid "$IFACE"' in start_script
    assert 'sqm_qos_script_name_is_valid "$SCRIPT"' in start_script
    assert start_script.index('sqm_qos_script_name_is_valid "$SCRIPT"') < start_script.index('. "${SQM_LIB_DIR}/${SCRIPT}"')
    assert '[ -L "${SQM_LIB_DIR}/${SCRIPT}" ]' in start_script
    assert 'sqm_iface_name_is_valid "$IFACE"' in stop_script
    assert 'sqm_qos_script_name_is_valid "$SCRIPT"' in stop_script
    assert stop_script.index('sqm_qos_script_name_is_valid "$SCRIPT"') < stop_script.index('. "${SQM_LIB_DIR}/${SCRIPT}"')
    assert '[ ! -L "$STATE_FILE" ]' in stop_script
    assert "SQM start rejects interface and shaper-script path traversal: PASS" in start_test
    assert "SQM stop rejects interface and shaper-script path traversal: PASS" in stop_test
    assert "SQM_LIFECYCLE_LOCK_FILE=/tmp/.sqm-qos.lifecycle.lock" in run_script

    assert "flock -n 9" in run_script
    assert '[ "$1" != "$sqm_lock_uid" ] && [ "$1" != 0 ]' in run_script
    assert "[ $((sqm_lock_dir_mode & 01000)) -eq 0 ]" in run_script
    assert "sqm_lifecycle_lock_acquire" in run_script
    assert "sqm_lifecycle_run_action" in run_script
    assert "start|stop|restart)" in run_script
    assert "if sqm_stop_all; then" in run_script
    assert run_script.index('if [ "$ACTION" = "status" ]') < run_script.index("sqm_lifecycle_lock_acquire")
    assert 'case "$var" in' in state_writer
    assert 'val=$(eval "printf' in state_writer
    assert 'sed "s/' in state_writer
    assert '(umask 077; set -C; : > "$temp_file")' in state_writer
    assert 'chmod 600 "$temp_file"' in state_writer
    assert 'mv -fT "$temp_file" "$filename"' in state_writer
    assert ') > "$temp_file"; then' in state_writer
    assert '> "$filename"' not in state_writer
    assert start_script.index('if write_state_file "${STATE_FILE}" ${ALL_SQM_VARS}; then') < start_script.index('if sqm_start; then')
    assert 'if sqm_stop; then' in start_script
    assert 'if rm -f "${STATE_FILE}"; then' in start_rollback
    assert 'retaining recovery marker' in start_rollback
    assert 'SQM state writer safely quotes, atomically publishes and preserves last-good snapshots: PASS' in state_test
    assert 'SQM failed-start rollback preserves recovery state when cleanup fails: PASS' in start_test
    assert run_script.index("sqm_lifecycle_lock_acquire") < run_script.index("sqm_lifecycle_run_action")

    paths, _, remainder = workflow.partition("  pull_request:")
    pull_paths = remainder.split("permissions:", 1)[0]
    for path in (
        ".github/workflows/sqm-qos-lifecycle.yml",
        "trunk/user/rc/src/services.c",
        "trunk/user/sqm-qos/files/usr/lib/sqm/run.sh",
        "trunk/user/sqm-qos/tests/run_lifecycle.sh",
        "trunk/user/sqm-qos/tests/start_status.sh",
        "trunk/user/sqm-qos/tests/state_file_quote.sh",
        "trunk/user/sqm-qos/files/usr/lib/sqm/functions.sh",
        "trunk/user/sqm-qos/files/usr/lib/sqm/start-sqm",
        "trunk/user/sqm-qos/files/usr/lib/sqm/stop-sqm",
        "scripts/check_sqm_qos_boot_start.py",
    ):
        needle = '      - "' + path + '"'
        assert paths.count(needle) == 1, path
        assert pull_paths.count(needle) == 1, path

    print("SQM normal boot and serialized lifecycle source contract: PASS")


if __name__ == "__main__":
    main()
