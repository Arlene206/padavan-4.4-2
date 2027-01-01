#!/usr/bin/env python3
"""Guard the MentoHUST ROMFS executable path and process identity contract."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SCRIPT = (ROOT / "trunk/user/mentohust/scripts/mentohust.sh").read_text()
MAKEFILE = (ROOT / "trunk/user/mentohust/Makefile").read_text()
SERVICES = (ROOT / "trunk/user/rc/src/services.c").read_text()
START_STOP_DAEMON = (ROOT / "trunk/user/busybox/busybox-1.24.x/debianutils/start_stop_daemon.c").read_text()
LEGACY_TEST = (ROOT / "scripts/tests/legacy_wrapper_pidfile_safety.sh").read_text()
RESTART_TEST = (ROOT / "trunk/user/mentohust/tests/mentohust_restart_preflight.sh").read_text()
AUTH_TEST = (ROOT / "trunk/user/scripts/tests/auth_client_nvram_read_failure.sh").read_text()
EXECUTABLE = "/usr/bin/bin_mentohust"
PROCESS_NAME = "bin_mentohust"


def function_body(source: str, start: str, end: str) -> str:
    first = source.index(start)
    last = source.index(end, first)
    if last <= first:
        raise AssertionError(f"invalid function boundary: {start!r}")
    return source[first:last]


assert any(
    "$(ROMFSINST)" in line and line.strip().endswith(f" {EXECUTABLE}")
    for line in MAKEFILE.splitlines()
), "ROMFS install path must match the MentoHUST executable constant"
assert f'mentohust_process_name="{PROCESS_NAME}"' in SCRIPT
assert f'mentohust_binary="{EXECUTABLE}"' in SCRIPT
assert "MENTOHUST_BINARY" not in SCRIPT
assert "mentohust_exec=" not in SCRIPT
assert 'MENTOHUST_TEST_BINARY="$TEST_BIN/bin_mentohust"' in LEGACY_TEST
assert 'sed "s|/usr/bin/bin_mentohust|$MENTOHUST_TEST_BINARY|g"' in LEGACY_TEST
assert 'sh "$test_source" start' in LEGACY_TEST
assert 'MENTOHUST_TEST_BINARY="$TEST_ROOT/bin/bin_mentohust"' in AUTH_TEST
assert 'sed "s|/usr/bin/bin_mentohust|$MENTOHUST_TEST_BINARY|g" "$MENTOHUST_SOURCE" > "$MENTOHUST_TEST_SOURCE"' in AUTH_TEST
assert 'bin_mentohust|*/bin_mentohust)' in AUTH_TEST
assert '[ "$start_status" -eq 127 ]' in LEGACY_TEST
for invalid_binary, invalid_case in (
    ("missing-bin", "missing"),
    ("not-a-binary", "directory"),
    ("not-executable", "non-executable"),
):
    assert f'check_mentohust_binary_preflight "$TEST_TMP/bin/{invalid_binary}" {invalid_case}' in LEGACY_TEST

start = function_body(SCRIPT, "func_start(){", "\nfunc_stop(){")
stop = function_body(SCRIPT, "func_stop(){", "\npl_lifecycle_locked=")
state_check = start.index('pl_process_state "$mentohust_process_name"')
binary_check = start.index('if [ ! -f "$mentohust_binary" ] || [ ! -x "$mentohust_binary" ]; then')
config_handling = start.index('if [ -d "$bin_conf_file" ]; then')
launch = start.index('start-stop-daemon -S -b -x "$mentohust_binary"')
assert state_check < binary_check < config_handling < launch, (
    "check the fixed executable after already-running detection and before config generation"
)
assert 'pl_wait_started "$mentohust_process_name"' in start
assert 'pl_stop_named "$mentohust_process_name"' in start
assert 'pl_stop_named "$mentohust_process_name"' in stop
assert 'start-stop-daemon -S -b -x "$mentohust_process_name"' not in start
assert "startas = execname;" in START_STOP_DAEMON
assert "execvp(startas, argv);" in START_STOP_DAEMON
assert 'return optional_daemon_presence("bin_mentohust", NULL);' in SERVICES
assert '"/usr/bin/mentohust.sh"' in SERVICES

prepare = function_body(SCRIPT, "func_prepare_restart()", "\\nfunc_start(){")
prepare_state = prepare.index('pl_process_state "$mentohust_process_name"')
prepare_binary = prepare.index('if [ ! -f "$mentohust_binary" ] || [ ! -x "$mentohust_binary" ]; then')
prepare_config = prepare.index('if [ -d "$bin_conf_file" ]; then')
prepare_publish = prepare.index("func_gen_conf")
assert prepare_state < prepare_binary < prepare_config < prepare_publish
assert 'mentohust_restart_config_prepared=1' in prepare
start_prepared = start.index('if [ "$mentohust_restart_config_prepared" -eq 1 ]; then')
start_fallback = start.index("func_gen_conf", start_prepared)
assert start_prepared < start_fallback
assert 'readlink "$bin_conf_file"' in start[start_prepared:start_fallback]
restart_start = SCRIPT.rindex("\\nrestart)\\n")
restart_action = SCRIPT[restart_start:]
assert restart_action.index("func_prepare_restart") < restart_action.index("func_stop")
assert "MENTOHUST_NVRAM_FAIL_KEY=mentohust_password" in RESTART_TEST
assert "MENTOHUST_TEST_FAIL_CONFIG_AFTER_STOP=1" in RESTART_TEST
assert "unknown > \"$STATE_FILE\"" in RESTART_TEST
assert "MentoHUST restart preflight preserves running client and reuses prepared config: PASS" in RESTART_TEST
print("MentoHUST absolute binary path, restart preflight and config snapshot reuse: PASS")
