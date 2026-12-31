#!/usr/bin/env python3
"""Guard the MentoHUST ROMFS executable path and process identity contract."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SCRIPT = (ROOT / "trunk/user/mentohust/scripts/mentohust.sh").read_text()
MAKEFILE = (ROOT / "trunk/user/mentohust/Makefile").read_text()
SERVICES = (ROOT / "trunk/user/rc/src/services.c").read_text()
START_STOP_DAEMON = (ROOT / "trunk/user/busybox/busybox-1.24.x/debianutils/start_stop_daemon.c").read_text()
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
assert "mentohust_exec=" not in SCRIPT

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
print("MentoHUST absolute binary path and basename process identity: PASS")
