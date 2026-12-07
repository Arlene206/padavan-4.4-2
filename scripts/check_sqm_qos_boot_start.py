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
    boot = region(source, "start_services_once(int is_ap_mode)",
                  "\nint\nstop_services(int stopall)")
    wrapper = region(source, "int start_sqm(void){",
                     "\nint restart_sqm(void){")
    restart_wrapper = region(source, "int restart_sqm(void){", "\n#endif")
    run_script = (ROOT / "trunk/user/sqm-qos/files/usr/lib/sqm/run.sh").read_text()
    functions = (ROOT / "trunk/user/sqm-qos/files/usr/lib/sqm/functions.sh").read_text()
    start_script = (ROOT / "trunk/user/sqm-qos/files/usr/lib/sqm/start-sqm").read_text()
    state_test = (ROOT / "trunk/user/sqm-qos/tests/state_file_quote.sh").read_text()
    start_test = (ROOT / "trunk/user/sqm-qos/tests/start_status.sh").read_text()
    state_writer = region(functions, "write_state_file() {", "\n}\n")
    start_rollback = region(start_script, "if sqm_stop; then", '\nexit "${start_status}"')
    workflow = (ROOT / ".github/workflows/sqm-qos-lifecycle.yml").read_text()

    assert "#if defined(APP_SQM)" in boot
    assert "int sqm_start_status = start_sqm();" in boot
    assert '"SQM boot startup failed (status=%d)"' in boot
    assert "start_status, sqm_start_status" in boot
    assert "rc_first_service_start_status(" in boot
    assert '"SQM", "sqm_enable", &sqm_mode' in wrapper
    assert "if (config_status != 0)" in wrapper
    assert "if (sqm_mode != 1)" in wrapper
    assert 'return eval("/usr/lib/sqm/run.sh");' in wrapper

    assert '"SQM", "sqm_enable", &sqm_mode' in restart_wrapper
    assert "if (config_status != 0)" in restart_wrapper
    assert "if (sqm_mode != 1)" in restart_wrapper
    assert "return stop_sqm();" in restart_wrapper
    assert 'return eval("/usr/lib/sqm/run.sh","restart");' in restart_wrapper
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
        "scripts/check_sqm_qos_boot_start.py",
    ):
        needle = '      - "' + path + '"'
        assert paths.count(needle) == 1, path
        assert pull_paths.count(needle) == 1, path

    print("SQM normal boot and serialized lifecycle source contract: PASS")


if __name__ == "__main__":
    main()
