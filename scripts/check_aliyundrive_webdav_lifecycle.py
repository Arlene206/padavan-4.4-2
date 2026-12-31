#!/usr/bin/env python3
"""Source and integration contracts for AliyunDrive WebDAV lifecycle safety."""

from pathlib import Path
import hashlib
import json
import re
import struct
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
LAUNCHER_PATH = ROOT / "trunk/user/aliyundrive-webdav/aliyundrive-webdav.sh"
TEST_PATH = ROOT / "trunk/user/aliyundrive-webdav/tests/aliyundrive_webdav_lifecycle.sh"
PACKAGE_PATH = ROOT / "trunk/user/aliyundrive-webdav/Makefile"
USER_MAKEFILE_PATH = ROOT / "trunk/user/Makefile"
SERVICES_PATH = ROOT / "trunk/user/rc/src/services.c"
RC_PATH = ROOT / "trunk/user/rc/src/rc.c"
VARIABLES_PATH = ROOT / "trunk/user/httpd/src/variables.c"
WEB_EX_PATH = ROOT / "trunk/user/httpd/src/web_ex.c"
WORKFLOW_PATH = ROOT / ".github/workflows/aliyundrive-webdav-lifecycle.yml"
BUSYBOX_CONFIG_PATH = ROOT / "trunk/configs/boards/busybox.config"
FLOCK_SOURCE_PATH = ROOT / "trunk/user/busybox/busybox-1.24.x/util-linux/flock.c"
DEV_INIT_PATH = ROOT / "trunk/user/scripts/files/sbin/dev_init.sh"
DEV_INIT_TEST_PATH = ROOT / "trunk/user/scripts/tests/dev_init_boot_policy.sh"
DEV_INIT_CHECKER_PATH = ROOT / "scripts/check_dev_init_boot.py"
ARCH_CONFIG_PATH = ROOT / "trunk/config.arch"
UCLIBC_CONFIG_PATH = ROOT / "trunk/configs/boards/uclibc-mipsel.config"
BOARD_TEMPLATES_PATH = ROOT / "trunk/configs/templates"
DAEMON_BINARY_PATH = ROOT / "trunk/user/aliyundrive-webdav/aliyundrive-webdav"

launcher = LAUNCHER_PATH.read_text()
test = TEST_PATH.read_text()
package = PACKAGE_PATH.read_text()
user_makefile = USER_MAKEFILE_PATH.read_text()
services = SERVICES_PATH.read_text()
rc_header = (ROOT / "trunk/user/rc/src/rc.h").read_text()
rc = RC_PATH.read_text()
variables = VARIABLES_PATH.read_text()
web_ex = WEB_EX_PATH.read_text()
workflow = WORKFLOW_PATH.read_text()
binary_test = (ROOT / "scripts/test_aliyundrive_webdav_binary.py").read_text()
busybox_config = BUSYBOX_CONFIG_PATH.read_text()
def require(condition: bool, message: str) -> None:
    if not condition:
        raise SystemExit(f"AliyunDrive WebDAV lifecycle contract: FAIL: {message}")

require("CONFIG_NC=y" in busybox_config, "BusyBox netcat applet must be enabled for local HTTP readiness probes")
flock_source = FLOCK_SOURCE_PATH.read_text()
dev_init = DEV_INIT_PATH.read_text()
dev_init_test = DEV_INIT_TEST_PATH.read_text()
dev_init_checker = DEV_INIT_CHECKER_PATH.read_text()
arch_config = ARCH_CONFIG_PATH.read_text()
uclibc_config = UCLIBC_CONFIG_PATH.read_text()
daemon_binary = DAEMON_BINARY_PATH.read_bytes()
daemon_sha256 = hashlib.sha256(daemon_binary).hexdigest()
env_names = (b"REFRESH_TOKEN", b"WEBDAV_AUTH_USER", b"WEBDAV_AUTH_PASSWORD")
capability_report_path = Path(tempfile.gettempdir()) / "padavan-aliyundrive-webdav-capability.json"
try:
    capability_report = json.loads(capability_report_path.read_text(encoding="utf-8"))
except (OSError, json.JSONDecodeError):
    capability_report = {}
required_env_names = [name.decode("ascii") for name in env_names]
reported_env_names = capability_report.get("credential_env", [])
missing_env_names = [name for name in required_env_names if name not in reported_env_names]
daemon_has_env_credentials = (
    capability_report.get("binary_sha256") == daemon_sha256
    and reported_env_names == required_env_names
)
daemon_elf = "unknown"
daemon_elf_class = None
daemon_elf_data = None
daemon_elf_type = None
daemon_elf_machine = None
daemon_elf_flags = None
daemon_elf_arch = "unknown"
daemon_elf_abi = "unknown"
daemon_elf_interpreter = "not found"
if daemon_binary[:4] == bytes((0x7F, 0x45, 0x4C, 0x46)) and len(daemon_binary) >= 52:
    daemon_elf_class = daemon_binary[4]
    daemon_elf_data = daemon_binary[5]
    byte_order = "<" if daemon_elf_data == 1 else ">"
    elf_class_name = {1: "ELF32", 2: "ELF64"}.get(daemon_elf_class, "ELF?")
    elf_data_name = {1: "little-endian", 2: "big-endian"}.get(daemon_elf_data, "unknown-endian")
    if daemon_elf_class == 1 and daemon_elf_data in (1, 2):
        daemon_elf_type, daemon_elf_machine = struct.unpack_from(f"{byte_order}HH", daemon_binary, 16)
        daemon_elf_flags = struct.unpack_from(f"{byte_order}I", daemon_binary, 36)[0]
        arch_code = daemon_elf_flags & 0xF0000000
        daemon_elf_arch = {
            0x00000000: "MIPS-I", 0x10000000: "MIPS-II",
            0x20000000: "MIPS-III", 0x30000000: "MIPS-IV",
            0x40000000: "MIPS-V", 0x50000000: "MIPS32",
            0x60000000: "MIPS64", 0x70000000: "MIPS32R2",
            0x80000000: "MIPS64R2", 0x90000000: "MIPS32R6",
            0xA0000000: "MIPS64R6",
        }.get(arch_code, f"MIPS-arch-flags-0x{arch_code:08x}")
        abi_code = daemon_elf_flags & 0x0000F000
        daemon_elf_abi = {
            0x00000000: "unspecified", 0x00001000: "O32",
            0x00002000: "O64", 0x00003000: "EABI32",
            0x00004000: "EABI64",
        }.get(abi_code, f"ABI-flags-0x{abi_code:04x}")
        if daemon_elf_flags & 0x20:
            daemon_elf_abi += "+ABI2"
        phoff = struct.unpack_from(f"{byte_order}I", daemon_binary, 28)[0]
        phentsize, phnum = struct.unpack_from(f"{byte_order}HH", daemon_binary, 42)
        if phentsize >= 32 and phoff + phentsize * phnum <= len(daemon_binary):
            for index in range(phnum):
                phdr = phoff + index * phentsize
                p_type = struct.unpack_from(f"{byte_order}I", daemon_binary, phdr)[0]
                if p_type == 3:  # PT_INTERP
                    p_offset = struct.unpack_from(f"{byte_order}I", daemon_binary, phdr + 4)[0]
                    p_filesz = struct.unpack_from(f"{byte_order}I", daemon_binary, phdr + 16)[0]
                    if p_offset + p_filesz <= len(daemon_binary):
                        daemon_elf_interpreter = daemon_binary[p_offset:p_offset + p_filesz].split(bytes((0,)), 1)[0].decode("ascii", "replace")
                    break
    daemon_elf = (
        f"{elf_class_name} {elf_data_name} e_machine={daemon_elf_machine} "
        f"e_type={daemon_elf_type} e_flags={f'0x{daemon_elf_flags:08x}' if daemon_elf_flags is not None else 'unknown'} "
        f"arch={daemon_elf_arch} abi={daemon_elf_abi} interpreter={daemon_elf_interpreter}"
    )

daemon_ascii_strings = [item.decode("ascii", "replace") for item in re.findall(rb"[\x20-\x7e]{4,}", daemon_binary)]
daemon_relevant_strings = [
    item for item in daemon_ascii_strings
    if re.search(r"aliyundrive-webdav|refresh-token|auth-user|auth-password|domain-id|workdir|read-only|no-trash|version|WEBDAV_AUTH|REFRESH_TOKEN", item, re.IGNORECASE)
][:60]

board_templates = sorted(BOARD_TEMPLATES_PATH.glob("*.config"))
board_template_settings = {}
for config_path in board_templates:
    config_text = config_path.read_text()
    match = re.search(r"(?m)^CONFIG_FIRMWARE_INCLUDE_ALDRIVER=(y|n)$", config_text)
    board_template_settings[config_path.stem] = match.group(1) if match else "unset"
board_aldriver_enabled = sorted(name for name, value in board_template_settings.items() if value == "y")
board_aldriver_disabled = sorted(name for name, value in board_template_settings.items() if value == "n")
board_aldriver_unset = sorted(name for name, value in board_template_settings.items() if value == "unset")



require(daemon_has_env_credentials,
        "the QEMU --help capability report must match this exact binary SHA and advertise all three credential environment names")


def function_body(source: str, signature: str) -> str:
    start = source.find(signature)
    require(start >= 0, f"missing function {signature}")
    opening = source.find("{", start)
    require(opening >= 0, f"missing opening brace for {signature}")
    closing = source.find("\n}", opening + 1)
    require(closing >= 0, f"missing closing brace for {signature}")
    return source[opening + 1:closing]


nvram_get = function_body(launcher, "ald_nvram_get() {")
pid_starttime = function_body(launcher, "ald_read_pid_starttime() {")
process_state = function_body(launcher, "ald_process_state() {")
wait_stopped = function_body(launcher, "ald_wait_stopped() {")
wait_started = function_body(launcher, "ald_wait_started() {")
cleanup_failed_start = function_body(launcher, "ald_cleanup_failed_start() {")
http_ready = function_body(launcher, "ald_http_ready() {")
lock = function_body(launcher, "ald_run_locked() {")
stop = function_body(launcher, "ald_kill_unlocked() {")
start = function_body(launcher, "ald_start_with_enable_unlocked() {")
launch = function_body(launcher, "ald_start_loaded_config_unlocked() {")
start_wrapper = function_body(launcher, "ald_start_unlocked() {")
restart = function_body(launcher, "ald_restart_unlocked() {")
restart_wrapper = function_body(launcher, "restart_ald() {")
stop_wrapper = function_body(launcher, "stop_ald() {")
status_action = function_body(launcher, "ald_status_unlocked() {")
status_wrapper = function_body(launcher, "status_ald() {")
require("ald_http_protocol=${ald_http_status_line%% *}" in http_ready and
        "ald_http_status=${ald_http_status_line#* }" in http_ready and
        "ald_http_status=${ald_http_status%% *}" in http_ready,
        "HTTP readiness must expand the response status line in POSIX shell")

require("HEAD / HTTP/1.0" in http_ready and
        'nc -w 1 "$1" "$2"' in http_ready and
        'HTTP/1.0|HTTP/1.1' in http_ready and
        '2[0-9][0-9]|3[0-9][0-9]|401|403|404|405' in http_ready and
        'ald_http_ready "$host" "$port"' in wait_started and
        'ald_wait_started' in start,
        "startup readiness must verify a bounded HTTP status response as well as the process")
require("TEST_TERM_BEHAVIOR=stuck\nTEST_RUNNING=1\nTEST_ENABLE=1\nTEST_HTTP_MODE=unavailable" in test and
        "TEST_TERM_BEHAVIOR=stuck\nTEST_RUNNING=1\nTEST_HTTP_MODE=delayed" in test,
        "HTTP readiness fixtures must reset stop-test state before repeated process probes")
require('TEST_PIDOF_MODE=normal' in test and
        'TEST_EXE_IDENTITY_MODE=valid' in test and
        'TEST_TERM_BEHAVIOR=immediate' in test and
        'TEST_HTTP_MODE=server-error' in test and
        'test_http_probe_count=$(wc -l < "$TEST_HTTP_LOG")' in test and
        '[ "$test_http_probe_count" -lt 1 ]' in test and
        '[ "$test_http_probe_count" -gt $((ALD_START_WAIT_SECONDS + 1)) ]' in test and
        '[ "$TEST_SLEEP_COUNT" -ne "$ALD_START_WAIT_SECONDS" ]' in test and
        '[ "$TEST_TERM_COUNT" -ne 1 ]' in test and
        '[ "$TEST_KILL_COUNT" -ne 0 ]' in test and
        '[ -e "$TEST_RUN_MARKER" ]' in test and
        'FAIL: unready launched daemon cleanup probes=' in test,
        "lifecycle regression must clean up a newly launched HTTP-unready daemon with bounded TERM and no KILL")
require("TEST_HTTP_MODE=unavailable" in test and
        "TEST_HTTP_MODE=delayed" in test and
        "HTTP 503 was accepted as readiness" in test and
        "ald_http_ready" in test,
        "lifecycle regression must cover missing/delayed HTTP listeners and reject server errors")
require('nvram get_checked "$1"' in nvram_get and
        "NVRAM key read failed" in nvram_get and
        "return 1" in nvram_get and
        launcher.count('nvram get_checked "$1"') == 1 and
        'nvram get "' not in launcher,
        "AliyunDrive must route startup reads through one checked NVRAM adapter")

network_settings = function_body(launcher, "ald_load_start_network_settings_unlocked() {")
complete_settings = function_body(launcher, "ald_load_start_settings_unlocked() {")
snapshot_decoder = function_body(launcher, "ald_decode_snapshot_field() {")
enable_snapshot = function_body(launcher, "ald_confirm_enable_snapshot_unlocked() {")
snapshot_keys = (
    "aliyundrive_enable", "ald_host", "ald_port", "ald_refresh_token",
    "ald_auth_user", "ald_auth_password", "ald_read_buffer_size",
    "ald_cache_size", "ald_cache_ttl", "ald_root", "ald_domain_id",
    "ald_no_trash", "ald_read_only",
)
network_snapshot_command = "".join(
    "nvram get_snapshot_checked -- aliyundrive_enable ald_host ald_port".split()
)
complete_snapshot_command = "".join(
    ("nvram get_snapshot_checked -- " + " ".join(snapshot_keys)).split()
)
complete_settings_compact = "".join(complete_settings.split())
network_settings_compact = "".join(network_settings.split())
require("base64 -d" in snapshot_decoder and
        "ALD_SNAPSHOT_DECODE_SENTINEL" in snapshot_decoder and
        "ALD_SNAPSHOT_DECODED=" in snapshot_decoder and
        network_snapshot_command in network_settings_compact and
        complete_snapshot_command in complete_settings_compact and
        complete_settings.count("nvram get_snapshot_checked") == 1 and
        all(f"ald_nvram_get {key}" not in (network_settings + complete_settings)
            for key in snapshot_keys[1:]) and
        "ald_secure_workdir || return 1" in complete_settings and
        complete_settings.index("ald_secure_workdir") >
        complete_settings.index("ald_start_domain_id=") and
        'ald_nvram_get aliyundrive_enable' in (start_wrapper + restart),
        "AliyunDrive start and restart must decode one checked, generation-coherent configuration snapshot before side effects")

enable_cases = start.split('case "$enable" in', 1)[1].split("\n  esac", 1)[0]
invalid_enable_branch = enable_cases.split("\n    *)\n", 1)[1].split("\n      ;;", 1)[0]
disabled_start_branch = enable_cases.split(
    "\n    ''|0|off|false|no|disabled|OFF|FALSE|NO|DISABLED)\n", 1)[1].split("\n      ;;", 1)[0]
restart_enable_cases = restart.split('case "$enable" in', 1)[1].split("\n  esac", 1)[0]
disabled_restart_branch = restart_enable_cases.split(
    "\n    ''|0|off|false|no|disabled|OFF|FALSE|NO|DISABLED)\n", 1)[1].split("\n      ;;", 1)[0]
require("nvram get_snapshot_checked -- aliyundrive_enable" in enable_snapshot and
        "ald_decode_snapshot_field" in enable_snapshot and
        '[ "$ALD_SNAPSHOT_DECODED" != "$1" ]' in enable_snapshot and
        'ald_confirm_enable_snapshot_unlocked "$enable"' in disabled_start_branch and
        'ald_confirm_enable_snapshot_unlocked "$enable"' in disabled_restart_branch,
        "disabled start and restart must revalidate a checked enable snapshot before stopping the service")

require("1|on|true|yes|enabled)" in enable_cases and
        "''|0|off|false|no|disabled|OFF|FALSE|NO|DISABLED)" in enable_cases and
        "NVRAM enable selector is invalid; preserving current service" in invalid_enable_branch and
        "return 1" in invalid_enable_branch and
        "ald_kill_unlocked" not in invalid_enable_branch,
        "only explicit disabled values may stop AliyunDrive; malformed selectors must preserve the existing service")
require("TEST_SNAPSHOT_ENABLE_OVERRIDE=1" in test and
        "TEST_SNAPSHOT_FAIL_KEY=aliyundrive_enable" in test and
        "changed disabled-start selector stopped the existing service" in test and
        "changed disabled-restart selector stopped the existing service" in test and
        "unreadable disabled-start selector stopped the existing service" in test and
        "unreadable disabled-restart selector stopped the existing service" in test,
        "lifecycle regression must cover changed and unreadable disabled-selector snapshots")
require("TEST_SNAPSHOT_OUTPUT_OVERRIDE_ENABLED=1" in test and
        "for TEST_SNAPSHOT_OUTPUT_OVERRIDE in not-base64 'YQ==:Yg==' ''; do" in test and
        "malformed disabled-selector snapshot stopped the service during start" in test and
        "malformed disabled-selector snapshot stopped the service during restart" in test,
        "lifecycle regression must reject empty, invalid-base64 and multi-field disable snapshots for start and restart")
require("TEST_ENABLE=unexpected" in test and
        "FAIL: malformed enable selector stopped or relaunched the healthy daemon" in test,
        "lifecycle regression must prove malformed enable values do not stop or relaunch a healthy daemon")
require("for TEST_ENABLE in '' off false no disabled OFF FALSE NO DISABLED; do" in test and
        "FAIL: explicit disabled selector" in test,
        "lifecycle regression must preserve every documented explicit disabled selector")

workdir = function_body(launcher, "ald_secure_workdir() {")

require('-L "$ALD_WORK_DIR"' in workdir and
        'stat -c %u "$ALD_WORK_DIR"' in workdir and 'id -u' in workdir and
        'chmod 700 "$ALD_WORK_DIR"' in workdir and
        '-L "$ald_token_file"' in workdir and
        'stat -c %u "$ald_token_file"' in workdir and
        'stat -c %h "$ald_token_file"' in workdir and
        'chmod 600 "$ald_token_file"' in workdir and
        'return 1' in workdir,
        "refresh-token workdir must reject symlinks, foreign ownership and hardlinks, and enforce private modes")

require('ald_secure_workdir || return 1' in complete_settings and
        complete_settings.index('ald_secure_workdir') >
        complete_settings.index('ald_start_domain_id=') and
        '"$ALD_BIN" "$@" --host "$host" --root "$root" -p "$port"' in launch and
        '--workdir "$ALD_WORK_DIR"' in launch and
        'umask 077' in launch and 'RUST_LOG=aliyundrive_webdav=warn' in launch and
        'exec 9>&-' in launch,
        "daemon launch must reuse private token workdir, suppress token-bearing INFO logs, and close inherited lifecycle lock")

proc_exe_scan = function_body(launcher, "ald_scan_proc_executable_pids() {")
proc_exe_identity = function_body(launcher, "ald_process_exe_identity_matches() {")
proc_no_image = function_body(launcher, "ald_pid_has_no_userspace_image() {")
proc_no_image_identity = function_body(launcher, "ald_confirm_no_userspace_identity() {")
require("ald_identity_exe_links=$(stat -L -c '%h' \"$ALD_PROC_ROOT/$ald_identity_pid/exe\" 2>/dev/null)" in proc_exe_identity and
        'case "$ald_identity_exe_links" in' in proc_exe_identity and
        '[ "$ald_identity_exe_links" -gt 0 ] 2>/dev/null || return 2' in proc_exe_identity and
        'ald_process_exe_identity_matches "$ald_proc_pid"' in proc_exe_scan and
        'ald_process_exe_identity_matches "$ald_check_pid"' in process_state and
        "readlink" not in launcher,
        "unlinked executables must remain UNKNOWN; lifecycle identity uses stat without invoking readlink")
require('pidof "$NAME"' in process_state and
        'case "$ald_pid_status" in' in process_state and
        '[ -z "$ald_pid_output" ] || return 2' in process_state and
        'ald_scan_proc_executable_pids' in process_state and
        'ald_process_pids=$ald_proc_exe_identities' in process_state and
        'for ald_proc_dir in "$ALD_PROC_ROOT"/[0-9]*' in proc_exe_scan and
        'ald_proc_actual_uid=$(stat -c %u "$ald_proc_dir" 2>/dev/null)' in proc_exe_scan and
        '[ "$ald_proc_actual_uid" = "$ald_proc_expected_uid" ] || continue' in proc_exe_scan and
        proc_exe_scan.index('ald_proc_actual_uid=$(stat -c %u') < proc_exe_scan.index('ald_proc_actual_exe=$(stat -L -c') and
        'ald_proc_comm_prefix' not in proc_exe_scan and
        'ald_proc_actual_exe=$(stat -L -c \'%d:%i\' "$ald_proc_dir/exe"' in proc_exe_scan and
        'ald_process_exe_identity_matches "$ald_proc_pid" "$ald_proc_actual_exe"' in proc_exe_scan and
        'ald_process_exe_identity_matches "$ald_proc_pid" "$ald_proc_final_exe"' in proc_exe_scan and
        '[ "$ald_pid_starttime" = "$ald_proc_first_starttime" ] || return 2' in proc_exe_scan and
        'ald_proc_final_uid=$(stat -c %u "$ald_proc_dir" 2>/dev/null)' in proc_exe_scan and
        '[ "$ald_proc_final_uid" = "$ald_proc_actual_uid" ] || return 2' in proc_exe_scan and
        'ald_proc_final_exe' in proc_exe_scan and
        '[ "$ald_proc_final_exe" = "$ald_proc_actual_exe" ] || return 2' in proc_exe_scan and
        proc_exe_scan.index('ald_proc_final_uid=$(stat -c %u') <
            proc_exe_scan.index('ald_proc_final_exe=') and
        proc_exe_scan.index('ald_proc_final_exe=') <
            proc_exe_scan.index('ald_proc_last_uid=') <
            proc_exe_scan.rindex('ald_read_pid_starttime "$ald_proc_pid"') and
        '[ "$ald_proc_last_uid" = "$ald_proc_actual_uid" ] || return 2' in proc_exe_scan and
        '[ "$ald_proc_actual_uid" = "$ald_proc_expected_uid" ] || continue' in proc_exe_scan and
        'ald_read_pid_starttime "$ald_pid" || return 2' in process_state and
        '[ "$ald_pid_starttime" = "$ald_first_starttime" ] || return 2' in process_state and
        'ald_actual_starttime=$ald_first_starttime' in process_state and
        'stat -c %u "$ALD_PROC_ROOT/$ald_pid"' in process_state and
        '[ "$ald_actual_uid" = "$ald_expected_uid" ] || return 2' in process_state and
        "stat -L -c '%d:%i' \"$ALD_BIN\"" in process_state and
        "stat -L -c '%d:%i' \"$ALD_PROC_ROOT/$ald_pid/exe\"" in process_state and
        'ald_process_exe_identity_matches "$ald_pid" "$ald_actual_exe"' in process_state and
        '$ald_pid:$ald_actual_starttime' in process_state and
        'return 2' in process_state,
        "procfs fallback must bind same-UID candidates to executable inode and stable starttime regardless of comm")
require(process_state.count("if ! ald_scan_proc_executable_pids; then") == 5 and
        "TEST_PROC_APPEAR_MODE=after-enumeration" in test and
        "AliyunDrive confirmed-absence double procfs scan race regression: PASS" in test,
        "pidof-negative and zombie-only paths must require a second complete procfs snapshot before reporting ABSENT")
require('for ald_proc_check_identity in $ald_proc_exe_identities; do' in proc_exe_scan and
        'ald_proc_check_starttime=${ald_proc_check_identity#*:}' in proc_exe_scan and
        'ald_proc_check_uid=$(stat -c %u "$ald_proc_check_dir" 2>/dev/null)' in proc_exe_scan and
        'ald_proc_check_exe=$(stat -L -c \'%d:%i\' "$ald_proc_check_dir/exe" 2>/dev/null)' in proc_exe_scan and
        '[ "$ald_proc_check_exe" = "$ald_proc_expected_exe" ] || return 2' in proc_exe_scan and
        'ald_proc_check_final_exe=' in proc_exe_scan and
        '[ "$ald_proc_check_final_exe" = "$ald_proc_check_exe" ] || return 2' in proc_exe_scan and
        'ald_proc_exe_identities=$ald_proc_verified_identities' in proc_exe_scan and
        proc_exe_scan.index('for ald_proc_check_identity in $ald_proc_exe_identities; do') >
            proc_exe_scan.index('ald_proc_exe_identities="${ald_proc_exe_identities}${ald_proc_exe_identities:+ }$ald_proc_pid:$ald_proc_first_starttime"') and
        proc_exe_scan.index('ald_proc_exe_identities=$ald_proc_verified_identities') <
            proc_exe_scan.index('[ "$ald_proc_scan_entries" -gt 0 ] || return 2') and
        'TEST_PROC_STAT_MODE=late-reused-after-scan' in test and
        'TEST_PRIMARY_PROCESS_UID_MODE=foreign-after-third' in test and
        'AliyunDrive procfs full-scan PID-generation revalidation regression: PASS' in test and
        'AliyunDrive procfs full-scan UID revalidation regression: PASS' in test,
        "procfs-only candidates must be revalidated after all later /proc entries have been scanned")
require('ald_stat_line=$(cat "$ALD_PROC_ROOT/$ald_stat_pid/stat" 2>/dev/null) || return 1' in pid_starttime and
        'ald_stat_comm_tail=${ald_stat_line#"$ald_stat_pid ("}' in pid_starttime and
        'ald_stat_fields=${ald_stat_line##*) }' in pid_starttime and
        'case "$ald_stat_field_count" in' in pid_starttime and
        '      1)' in pid_starttime and 'ald_pid_state=$ald_stat_field' in pid_starttime and
        '      7)' in pid_starttime and 'ald_pid_flags=$ald_stat_field' in pid_starttime and
        '      20)' in pid_starttime and 'ald_pid_starttime=$ald_stat_field' in pid_starttime and
        'case "$ald_stat_field" in' in pid_starttime and '*[1-9]*) ;;' in pid_starttime,
        "PID generation helper must reject zero field 22 and safely parse state/flags despite spaces/parentheses in comm")

require("Z|X)" in proc_no_image and
        "ald_pid_flags & 2097152" in proc_no_image and
        'ald_confirm_no_userspace_identity "$ald_proc_pid"' in proc_exe_scan and
        '"$ald_proc_first_starttime" "$ald_proc_actual_uid" || return 2' in proc_exe_scan and
        proc_exe_scan.index("ald_confirm_no_userspace_identity") < proc_exe_scan.index("ald_proc_actual_exe=") and
        'ald_confirm_no_userspace_identity "$ald_pid"' in process_state and
        '"$ald_first_starttime" "$ald_expected_uid" || return 2' in process_state and
        process_state.index("ald_first_starttime=$ald_pid_starttime") < process_state.index("ald_confirm_no_userspace_identity") <
            process_state.index("ald_actual_exe=") and
        proc_no_image_identity.count('ald_read_pid_starttime "$ald_skip_pid"') >= 2 and
        proc_no_image_identity.count('[ "$ald_pid_starttime" = "$ald_skip_starttime" ] || return 2') >= 2 and
        'ald_pid_has_no_userspace_image || return 2' in proc_no_image_identity and
        'stat -c %u "$ald_skip_proc_dir"' in proc_no_image_identity and
        '[ "$ald_skip_actual_uid" = "$ald_skip_uid" ] || return 2' in proc_no_image_identity and
        proc_no_image_identity.count('ald_pid_has_no_userspace_image || return 2') >= 2 and
        proc_no_image_identity.index('ald_read_pid_starttime "$ald_skip_pid"') <
            proc_no_image_identity.index('ald_pid_has_no_userspace_image || return 2') <
            proc_no_image_identity.index('stat -c %u "$ald_skip_proc_dir"') <
            proc_no_image_identity.index('[ "$ald_skip_actual_uid" = "$ald_skip_uid" ] || return 2') <
            proc_no_image_identity.rindex('ald_read_pid_starttime "$ald_skip_pid"') <
            proc_no_image_identity.rindex('[ "$ald_pid_starttime" = "$ald_skip_starttime" ] || return 2') <
            proc_no_image_identity.rindex('ald_pid_has_no_userspace_image || return 2') and
        'if [ "$ald_pid_count" -eq 0 ]; then' in process_state and
        'if [ -n "$ald_proc_exe_identities" ]; then' in process_state,
        "zombie/kernel-thread PID exclusions must revalidate generation, owner and fresh no-image state before ABSENT")

require("TEST_PROC_STAT_MODE=zero-starttime" in test and
        "zero-starttime) test_proc_starttime=0 ;;" in test and
        'if ald_read_pid_starttime 12345 > "$TEST_DIR/zero-starttime.out" 2>/dev/null; then' in test and
        '[ ! -s "$TEST_DIR/zero-starttime.out" ]' in test and
        "AliyunDrive zero process generation fails closed: PASS" in test,
        "zero-only procfs starttime must fail in its dedicated direct-parser fixture without publishing an identity")

require("TEST_PIDOF_MODE=only-zombie" in test and
        "2 (kthreadd) S 0 0 0 0 0 2097152" in test and
        "34567 (zombie) Z " in test and
        "AliyunDrive procfs kernel-thread/zombie inventory regression: PASS" in test and
        "AliyunDrive procfs no-image PID-reuse generation recheck regression: PASS" in test and
        "AliyunDrive pidof no-image PID-reuse generation recheck regression: PASS" in test and
        "AliyunDrive procfs no-image final-state recheck regression: PASS" in test and
        "AliyunDrive pidof no-image final-state recheck regression: PASS" in test and
        "AliyunDrive pidof zombie-only inventory regression: PASS" in test and
        "TEST_PIDOF_MODE=partial-success" in test and
        "23456 (renamed-worker)" in test and
        "TEST_SECOND_EXE_IDENTITY_MODE=valid" in test and
        "TEST_SECOND_PROCESS_UID_MODE=foreign-after-first" in test and
        'test_uid_reads=$(command cat "$TEST_PROCESS_UID_READS_FILE")' in test and
        '"$TEST_PROCESS_UID_READS_FILE"' in test and
        "procfs owner change during PID generation validation" in test and
        "TEST_PRIMARY_PROCESS_UID_MODE=foreign-after-second" in test and
        "TEST_PRIMARY_PROCESS_UID_MODE=foreign-after-fifth" in test and
        "TEST_PRIMARY_PROCESS_UID_MODE=foreign-after-sixth" in test and
        "TEST_PROC_STAT_MODE=late-reused-procfs" in test and
        "TEST_PROC_STAT_MODE=late-reused-pidof" in test and
        "AliyunDrive procfs post-executable UID recheck regression: PASS" in test and
        "AliyunDrive procfs post-executable PID-generation recheck regression: PASS" in test and
        "AliyunDrive pidof post-executable UID recheck regression: PASS" in test and
        "AliyunDrive pidof post-executable PID-generation recheck regression: PASS" in test and
        'test_primary_uid_reads=$(command cat "$TEST_PRIMARY_PROCESS_UID_READS_FILE")' in test and
        "AliyunDrive pidof owner-change/PID-reuse regression: PASS" in test and
        "TEST_PRIMARY_EXE_MODE=impostor-after-first" in test and
        "AliyunDrive procfs executable-change/PID-reuse regression: PASS" in test and
        "TEST_PRIMARY_EXE_MODE=impostor-after-fourth" in test and
        "AliyunDrive pidof executable-change/PID-reuse regression: PASS" in test and
        "TEST_PRIMARY_EXE_MODE=deleted" in test and
        "TEST_PRIMARY_EXE_LINK_MODE=deleted" in test and
        "TEST_PRIMARY_EXE_LINK_MODE=other-deleted" in test and
        "AliyunDrive deleted-executable identity fails closed without path resolution: PASS" in test and
        "AliyunDrive unrelated deleted-executable identity fails closed: PASS" in test and
        "AliyunDrive pidof deleted-executable identity fails closed: PASS" in test and
        "AliyunDrive lifecycle process identity is readlink-independent: PASS" in test and
        'test_exe_reads=$(command cat "$TEST_PRIMARY_EXE_READS_FILE")' in test and
        "same-binary process with a renamed comm" in test and
        "TEST_ALLOW_SECOND_PID=1" in test and
        "23456:654321" in test and
        "stop did not signal every exact validated daemon instance once" in test and
        "TEST_EXE_IDENTITY_MODE=impostor" in test and
        "TEST_EXE_IDENTITY_MODE=inaccessible" in test and
        "TEST_EXE_IDENTITY_MODE=malformed" in test and
        "same-name process with a different executable" in test and
        "executable mismatch caused a signal" in test and
        "for TEST_PROCESS_UID_MODE in foreign inaccessible malformed; do" in test and
        "same-binary process owned by another UID" in test and
        "foreign UID caused a signal" in test and
        "foreign UID process allowed a duplicate daemon launch" in test and
        "for TEST_PROC_STAT_MODE in inaccessible malformed; do" in test and
        "TEST_PROC_STAT_MODE=changing" in test and
        "PID generation changed during identity validation" in test and
        "TEST_PROC_STAT_MODE=reused" in test and
        "PID-reused process received a signal" in test,
        "lifecycle regression must reject spoofed executables, foreign UIDs and unstable/malformed process starttimes")

status_fixture = test.rfind('ALD_PROC_ROOT="$TEST_PROC_ROOT"')
status_assertion = test.find("status did not report a validated running daemon")
require(status_fixture >= 0 and status_fixture < status_assertion,
        "firmware rollback status fixture must use synthetic procfs so mocked PID identity reads stay deterministic")
status_absence_marker = test.find("confirmed-absent status returned RUNNING")
status_process_cleanup = test.find('rm -rf "$TEST_PROC_ROOT/12345"', status_assertion)
require(status_absence_marker > status_assertion and
        status_process_cleanup > status_assertion and status_process_cleanup < status_absence_marker,
        "confirmed-absent status fixture must remove its synthetic target PID before reconciling procfs")

require('while [ "$ald_wait" -lt "$ALD_STOP_WAIT_SECONDS" ]; do' in wait_stopped and
        'ald_process_state' in wait_stopped and 'sleep 1 || return 2' in wait_stopped and
        'return 1' in wait_stopped and 'return 2' in wait_stopped,
        "daemon stop polling must be bounded and propagate UNKNOWN/sleep failure")

signal_processes = function_body(launcher, "ald_signal_validated_processes() {")

require('ald_process_pids=' in process_state and
        'ald_validated_pids=' in process_state and
        'ald_process_pids=$ald_validated_pids' in process_state and
        'ald_actual_uid' in process_state and 'ald_actual_exe' in process_state and
        'if ! ald_scan_proc_executable_pids; then' in process_state and
        'for ald_scan_identity in $ald_proc_exe_identities; do' in process_state and
        'ald_check_identity in $ald_validated_pids' in process_state and
        'ald_check_starttime' in process_state and
        'ald_check_final_uid=$(stat -c %u "$ALD_PROC_ROOT/$ald_check_pid" 2>/dev/null)' in process_state and
        '[ "$ald_check_final_uid" = "$ald_expected_uid" ] || return 2' in process_state and
        'ald_process_exe_identity_matches "$ald_check_pid" "$ald_check_actual_exe"' in process_state and
        'ald_check_final_exe' in process_state and
        '[ "$ald_check_final_exe" = "$ald_check_actual_exe" ] || return 2' in process_state and
        'ald_check_last_uid=$(stat -c %u "$ALD_PROC_ROOT/$ald_check_pid" 2>/dev/null) || return 2' in process_state and
        '[ "$ald_check_last_uid" = "$ald_expected_uid" ] || return 2' in process_state and
        process_state.index('[ "$ald_pid_starttime" = "$ald_check_starttime" ] || return 2') <
            process_state.index('ald_check_final_uid=$(stat -c %u') <
            process_state.index('ald_check_final_exe=') <
            process_state.index('ald_check_last_uid=') <
            process_state.rindex('ald_read_pid_starttime "$ald_check_pid"') <
            process_state.index('ald_process_pids=$ald_validated_pids') and
        'case "$ald_check_expected_exe" in' in process_state,
        "process inventory must publish only a complete PID set after UID/executable validation")

require('ald_process_state' in signal_processes and
        signal_processes.count('ald_process_state') >= 2 and
        'ald_signal_targets=$ald_process_pids' in signal_processes and
        'ald_signal_pid=${ald_signal_target%%:*}' in signal_processes and
        'ald_signal_starttime=${ald_signal_target#*:}' in signal_processes and
        'case " $ald_process_pids " in' in signal_processes and
        '$ald_signal_pid:$ald_signal_starttime' in signal_processes and
        'kill "-$ald_signal" "$ald_signal_pid"' in signal_processes and
        'TERM|KILL)' in signal_processes and
        'killall' not in launcher,
        "signals must target exact PIDs from a validated inventory and revalidate before every signal")

require('ald_signal_validated_processes TERM' in stop and
        'ald_signal_validated_processes KILL' in stop and
        'if ald_wait_stopped; then' in stop and
        stop.index('ald_signal_validated_processes TERM') < stop.index('ald_wait_stopped') <
        stop.index('ald_signal_validated_processes KILL') < stop.rindex('ald_wait_stopped') and
        'TERM后进程状态未知，拒绝升级信号' in stop and
        'return 1' in stop,
        "stop must block KILL on UNKNOWN and use fresh validated exact-PID snapshots")

sleep_fixture = test.split("TEST_SLEEP_FAIL=1", 1)[1].split("TEST_SLEEP_FAIL=0", 1)[0]
require('TEST_TARGETED_SIGNAL_COUNT' in test and
        'TEST_UNEXPECTED_SIGNAL_COUNT' in test and
        'TEST_TARGETED_SIGNAL_COUNT=0' in sleep_fixture and
        'TEST_UNEXPECTED_SIGNAL_COUNT=0' in sleep_fixture and
        'foreign-after-term' in test and
        'FAIL: foreign UID after TERM received KILL or an unvalidated signal' in test and
        'spawn-after-term' in test and 'exit-after-two' in test and
        'AliyunDrive TERM-to-KILL process appearance reconciliation regression: PASS' in test and
        'TEST_UNREADABLE_UID_PID' in test and
        'AliyunDrive procfs incomplete numeric-entry inventory fails closed: PASS' in test and
        'FAIL: graceful stop did not signal exactly the validated PID once' in test and
        'FAIL: bounded TERM/KILL sequence did not target only the validated PID' in test and
        'AliyunDrive WebDAV bounded stop and validated-PID signaling regression: PASS' in test,
        "host lifecycle regression must assert validated-PID-only signals and foreign-UID recheck")
require('ald_process_state' in cleanup_failed_start and
        'case "$ald_cleanup_state" in' in cleanup_failed_start and
        '0)' in cleanup_failed_start and 'ald_kill_unlocked' in cleanup_failed_start and
        '1) return 0 ;;' in cleanup_failed_start and
        '启动失败后的进程状态未知，拒绝发送信号' in cleanup_failed_start and
        'return 1' in cleanup_failed_start,
        "failed startup cleanup must signal only a confirmed live process and preserve UNKNOWN")
require('if [ "$ald_start_status" -eq 2 ]; then' in launch and
        'ald_cleanup_failed_start' in launch and
        launch.index('ald_cleanup_failed_start') > launch.rindex('ald_wait_started'),
        "only a newly launched, known-unready daemon may enter bounded cleanup")
require('ald_process_state' in start and
        '无法确认进程状态，拒绝启动重复实例' in start and
        start.index('ald_process_state') < start.index('ald_load_start_settings_unlocked') and
        'ald_start_loaded_config_unlocked' in start and
        '跳过重复启动' in start,
        "duplicate start must exit before reading credentials or launching another daemon")

if daemon_has_env_credentials:
    require('set -- -I' in launch and
            '"$ALD_BIN" "$@" --host "$host" --root "$root" -p "$port"' in launch and
            'REFRESH_TOKEN="$refresh_token"' in launch and
            'WEBDAV_AUTH_USER="$auth_user"' in launch and
            'WEBDAV_AUTH_PASSWORD="$auth_password"' in launch and
            '-r "$refresh_token"' not in launch and
            '-U "$auth_user"' not in launch and
            '-W "$auth_password"' not in launch,
            "a daemon with compiled env support must receive secrets through env, never argv")
else:
    require('-r "$refresh_token" -U "$auth_user" -W "$auth_password"' in launch and
            'REFRESH_TOKEN="$refresh_token"' not in launch and
            'WEBDAV_AUTH_USER="$auth_user"' not in launch and
            'WEBDAV_AUTH_PASSWORD="$auth_password"' not in launch,
            "do not pass unsupported credential environment variables to the bundled daemon")
    print("WARNING: bundled daemon has no compiled credential environment interface; secrets remain in argv until a compatible binary is integrated.")

require('while [ "$ald_wait" -lt "$ALD_START_WAIT_SECONDS" ]; do' in wait_started and
        'ald_process_state' in wait_started and 'sleep 1 || return 2' in wait_started and
        'return 1' in wait_started and 'return 2' in wait_started and
        'ald_wait_started' in start and launch.count('ald_wait_started') == 1 and
        launch.index('"$ALD_BIN"') < launch.index('ald_wait_started'),
        "start must use the bounded readiness probe and fail unless the launched daemon becomes observable")

require('flock -n 9' in lock and 'flock -u 9' in lock and
        'exec 9>>"$ALD_LOCK_FILE"' in lock and 'exec 9>&-' in lock and
        'stat -c %u "$ald_lock_dir"' in lock and 'stat -c %a "$ald_lock_dir"' in lock and
        'ald_lock_dir_mode_value & 0022' in lock and
        'ald_lock_dir_mode_value & 01000' in lock and
        'stat -c %h "$ALD_LOCK_FILE"' in lock and
        '[ "$ald_lock_mode" != 600 ]' in lock and
        'mkdir -p "$ald_lock_dir"' not in lock and
        ': >> "$ALD_LOCK_FILE"' not in lock and
        ('ALD_LOCK_FILE=' + chr(36) + '{ALD_LOCK_FILE:-/tmp/aliyundrive-webdav.lock}') in launcher and
        ('ald_lock_dir=' + chr(36) + '{ALD_LOCK_FILE%/*}') in lock and
        'required_lock_file /tmp/aliyundrive-webdav.lock || exit 1' in dev_init and
        'required_lock_file "$tmpdir/aliyundrive-webdav.lock"' in dev_init_test and
        'aliyundrive_lock_provision < normalized.index("mdev -s || exit 1")' in dev_init_checker and
        'ald_run_locked ald_kill_unlocked' in launcher and
        'ald_run_locked ald_start_unlocked' in launcher and
        'ald_run_locked ald_restart_unlocked' in launcher and
        'ald_kill_unlocked' in start and
        'ald_run_locked ald_restart_unlocked' in restart_wrapper and
        'rm -f "$ALD_LOCK_FILE"' not in lock,
        "start/stop must use the pre-provisioned private lock inode and reject replaceable paths")

require('CONFIG_STAT=y' in busybox_config and 'CONFIG_FEATURE_STAT_FORMAT=y' in busybox_config and
        'CONFIG_ID=y' in busybox_config and 'CONFIG_CHMOD=y' in busybox_config and
        'CONFIG_MKDIR=y' in busybox_config and 'CONFIG_FLOCK=y' in busybox_config and
        'nonblock' in flock_source and 'unlock' in flock_source and
        'OPT_n' in flock_source and 'OPT_u' in flock_source,
        "target BusyBox must include flock with nonblocking and unlock support")

require('exec 9>&-\n    RUST_LOG=aliyundrive_webdav=warn' in launch and
        '>/dev/null 2>&1 9>&-\n  ) &' in launch,
        "background child must close the lifecycle lock and suppress token-bearing INFO output")

require('kill_ald' in stop_wrapper,
        "the public stop action must propagate the checked kill_ald result")
require("ald_process_state" in status_action and
        "1) return 3" in status_action and "*) return 4" in status_action and
        'NAME=aliyundrive-webdav' in status_action,
        "firmware status must map only a confirmed absent inventory to exit 3")
require("ald_run_locked ald_status_unlocked" in status_wrapper and
        "0|3|4) return" in status_wrapper and "*) return 4" in status_wrapper,
        "public status must use the pre-provisioned lifecycle lock and map lock failures to UNKNOWN")
require('status_ald' in launcher and '  status)\n    status_ald' in launcher,
        "the launcher dispatcher must expose the lock-serialized status action")

require('$(ROMFSINST) -p +x $(THISDIR)/aliyundrive-webdav.sh /usr/bin/aliyundrive-webdav.sh' in package and
        '$(ROMFSINST) -p +x $(THISDIR)/aliyundrive-webdav /usr/bin/aliyundrive-webdav' in package and
        'dir_$(CONFIG_FIRMWARE_INCLUDE_ALDRIVER)' in user_makefile,
        "ROMFS package installation and firmware configuration gate must remain intact")

stop_aldriver_body = function_body(services, "int stop_aldriver(void)")
restart_aldriver_body = function_body(services, "int restart_aldriver(void)")
stop_all = function_body(services, "stop_services_internal(int stopall, int stop_usb_printer)")
start_aldriver_body = function_body(services, "int start_aldriver(void)")
stop_aldriver_compact = "".join(stop_aldriver_body.split())
start_aldriver_compact = "".join(start_aldriver_body.split())
restart_aldriver_compact = "".join(restart_aldriver_body.split())
require('#if defined(APP_SCUT) || defined(APP_MENTOHUST) || defined(APP_SHADOWSOCKS) || defined(APP_TTYD) || defined(APP_ZEROTIER) || defined(APP_ALDRIVER)' in services and
        'services_eval_script_action_status("AliyunDriveWebDAV","/usr/bin/aliyundrive-webdav.sh","stop")' in stop_aldriver_compact and
        'services_eval_script_action_status("AliyunDriveWebDAV","/usr/bin/aliyundrive-webdav.sh","start")' in start_aldriver_compact and
        'int start_aldriver(void);' in rc_header and
        'service_enabled_mode_status(' in restart_aldriver_body and
        'if (config_status != 0)' in restart_aldriver_body and
        restart_aldriver_body.index('if (config_status != 0)') < restart_aldriver_body.index('services_eval_script_action_status(') and
        'services_eval_script_action_status("AliyunDriveWebDAV","/usr/bin/aliyundrive-webdav.sh","restart")' in restart_aldriver_compact and
        'restart)\n    restart_ald' in launcher and
        'if enable="$(ald_nvram_get aliyundrive_enable)"; then :; else return 1; fi' in restart and
        restart.index('ald_load_start_settings_unlocked') < restart.index('ald_kill_unlocked') < restart.index('ald_start_loaded_config_unlocked') and
        'ald_start_with_enable_unlocked' not in restart and
        'TEST_ENABLE=1' in test and
        'FAIL: restart stopped the existing daemon before validating its enable selector' in test and
        'FAIL: restart stopped the healthy daemon or mutated its workdir after' in test and
        'FAIL: enabled restart did not stop once and launch the replacement daemon' in test and
        'RECORD_SERVICE_STOP(&stop_status, &stop_errno, "AliyunDrive WebDAV", stop_aldriver());' in stop_all and
        "errno = stop_errno;" in stop_all and
        "int stop_aldriver(void);" in rc_header,
        "RC service wrapper must propagate checked stop status through restart, public declaration and shutdown aggregate")

boot_start = services.index("start_services_once(int is_ap_mode, int *fatal_rollback_status,")
boot_end = services.index("\nstatic int\nstop_services_internal(int stopall, int stop_usb_printer)", boot_start)
boot_services = services[boot_start:boot_end]
# AliyunDrive shares the fatal pre-service containment phase with every
# other wildcard-bound listener. Do not defer its stop into start_services_once:
# that would violate the ordering contract and duplicate late cleanup.
protected_stop_start = services.index("services_protected_listener_boot_stop_functions[] = {")
protected_stop_end = services.index("\n};", protected_stop_start)
protected_stop_group = services[protected_stop_start:protected_stop_end]
boot_preflight = function_body(
    services,
    "services_prepare_boot_listener_policy(int allow_protected_listeners,",
)
init_router = function_body(rc, "init_router(void)")
preflight_call = init_router.index("services_prepare_boot_listener_policy(")
preflight_errno = init_router.index("boot_listener_containment_errno = errno;", preflight_call)
preflight_fatal = init_router.index(
    "if (boot_listener_containment_status != 0)", preflight_call
)
preflight_return = init_router.index("return INIT_ROUTER_RESULT_FATAL;", preflight_fatal)
service_start = init_router.index("start_services_once(", preflight_call)
boot_services_compact = "".join(boot_services.split())
require("#if defined(APP_ALDRIVER)" in protected_stop_group and
        "stop_aldriver," in protected_stop_group and
        "services_protected_listener_boot_stop_functions" in boot_preflight and
        "firewall_startup_policy_stop_boot_listener_groups_if_denied(" in boot_preflight and
        "if (protected_listeners_boot_start_allowed)" in boot_services and
        "aldriver_start_status = start_aldriver();" in boot_services and
        "aldriver_start_status = stop_aldriver();" not in boot_services and
        "AliyunDrive WebDAV startup skipped: pre-service firewall listener containment completed" in boot_services and
        '"AliyunDrive WebDAV boot startup/containment failed (status=%d)"' in boot_services and
        "int aldriver_start_status, aldriver_start_errno;" in boot_services and
        "errno=0;aldriver_start_status=start_aldriver();aldriver_start_errno=errno;" in boot_services_compact and
        "aldriver_start_status=0;aldriver_start_errno=0;" in boot_services_compact and
        "start_status=rc_service_start_status_with_errno(start_status,aldriver_start_status,aldriver_start_errno);" in boot_services_compact and
        "rc_first_service_start_status(start_status,aldriver_start_status)" not in boot_services_compact and
        preflight_call < preflight_errno < preflight_fatal < preflight_return < service_start,
        "AliyunDrive must be contained in the fatal pre-service firewall gate before wildcard services can start")

require('RCN_RESTART_ALDRIVER' in rc and
        'rc_notify_merge_action_result(action_result, restart_aldriver())' in rc and
        '#if defined(APP_ALDRIVER)' in rc,
        "RC notification dispatch must merge AliyunDrive restart status")

ald_fields = (
    "aliyundrive_enable", "ald_refresh_token", "ald_auth_user",
    "ald_auth_password", "ald_read_buffer_size", "ald_cache_size",
    "ald_cache_ttl", "ald_host", "ald_port", "ald_root",
    "ald_domain_id", "ald_no_trash", "ald_read_only",
)
require(all(field in variables for field in ald_fields) and
        variables.count("EVM_RESTART_ALDRIVER") >= len(ald_fields) and
        "notify_rc(events_desc[i].notify_cmd)" in web_ex,
        "HTTPD settings must continue to notify RC when AliyunDrive configuration changes")

for marker in (
    "FAIL: NVRAM enable read failure stopped the existing daemon",
    "FAIL: NVRAM read failure for",
    "FAIL: NVRAM read failure allowed launch/workdir mutation",
    "FAIL: pidof error was accepted as process absence during start",
    "FAIL: pidof error was accepted as process absence during stop",
    "FAIL: procfs executable-inode fallback missed a daemon hidden by pidof",
    "FAIL: unreadable same-UID process stat was not reported as UNKNOWN",
    "FAIL: procfs scan with unreadable numeric PID owner was treated as complete",
    "FAIL: incomplete procfs owner metadata caused an unvalidated signal",
    "FAIL: process appearing after TERM was not included in the fresh KILL inventory",
    "FAIL: a different executable sharing the truncated comm prefix was not treated as ABSENT",
    "FAIL: UNKNOWN after TERM escalated or signaled an unvalidated PID",
    "FAIL: sleep failure escalated or signaled an unvalidated PID",
    "FAIL: graceful stop did not signal exactly the validated PID once",
    "FAIL: bounded TERM/KILL sequence did not target only the validated PID",
    "FAIL: permanently running daemon was reported stopped",
    "FAIL: duplicate start launched or stopped an existing daemon",
    "FAIL: non-secret NVRAM values were split, globbed or reordered in daemon argv",
    "FAIL: credentials and log filter were not passed as exact environment values",
    "FAIL: a credential value leaked into daemon argv",
    "FAIL: a symbolic-link lifecycle lock path was accepted",
    "FAIL: a multiply-linked lifecycle lock was accepted",
    "FAIL: a non-private lifecycle lock file was accepted",
    "FAIL: a missing lifecycle lock path was recreated",
    "FAIL: an insecure lifecycle lock directory was accepted",
    "AliyunDrive WebDAV pre-provisioned private lifecycle lock regression: PASS",
    "FAIL: lock contention allowed a lifecycle transition",
    "FAIL: secure workdir creation failed",
    "FAIL: existing workdir hardening failed",
    "FAIL: existing token path was not reduced to private modes",
    "FAIL: multiply-linked refresh-token file was accepted",
    "FAIL: symlink workdir was accepted",
    "FAIL: symlink refresh-token file was accepted",
    "FAIL: daemon did not inherit the private workdir umask",
    "FAIL: startup timeout was reported successful",
    "AliyunDrive WebDAV private token workdir and umask regression: PASS",
    "AliyunDrive WebDAV serialized lifecycle lock, restart preflight and startup readiness regression: PASS",
    "AliyunDrive WebDAV bounded stop and validated-PID signaling regression: PASS",
    "AliyunDrive procfs incomplete numeric-entry inventory fails closed: PASS",
    "AliyunDrive TERM-to-KILL process appearance reconciliation regression: PASS",
    "AliyunDrive WebDAV duplicate-start guard and argv integrity regression: PASS",
    "AliyunDrive WebDAV status query RUNNING/ABSENT/UNKNOWN and fail-closed flock regression: PASS",
    "contended status did not map to UNKNOWN exit 4",
    "UNKNOWN process inventory did not map to exit 4",
    "lock-path failure did not map to UNKNOWN exit 4",
):
    require(marker in test, f"host regression missing case or result marker: {marker}")

paths = [
    "trunk/user/aliyundrive-webdav/aliyundrive-webdav",
    ".github/workflows/aliyundrive-webdav-lifecycle.yml",
    "scripts/check_aliyundrive_webdav_lifecycle.py",
    "scripts/test_aliyundrive_webdav_binary.py",
    "trunk/user/aliyundrive-webdav/aliyundrive-webdav.sh",
    "trunk/user/aliyundrive-webdav/tests/aliyundrive_webdav_lifecycle.sh",
    "trunk/user/aliyundrive-webdav/Makefile",
    "trunk/user/Makefile",
    "trunk/user/rc/src/services.c",
    "trunk/user/rc/src/rc.h",
    "trunk/user/rc/src/rc.c",
    "trunk/user/httpd/src/variables.c",
    "trunk/user/httpd/src/web_ex.c",
    "trunk/configs/boards/busybox.config",
    "trunk/user/busybox/busybox-1.24.x/util-linux/flock.c",
    "trunk/user/scripts/files/sbin/dev_init.sh",
    "trunk/user/scripts/tests/dev_init_boot_policy.sh",
    "scripts/check_dev_init_boot.py",
]
push = workflow.split("  push:", 1)[1].split("  pull_request:", 1)[0]
pull = workflow.split("  pull_request:", 1)[1].split("permissions:", 1)[0]
for path in paths:
    token = f'      - "{path}"'
    require(push.count(token) == 1 and pull.count(token) == 1,
            f"{path} must appear exactly once in push and pull_request path filters")

require(daemon_elf_class == 1 and daemon_elf_data == 1 and daemon_elf_machine == 8,
        "bundled daemon must be ELF32 little-endian MIPS for the Padavan toolchain")
require("CPUFLAGS = -mips32r2 -march=mips32r2" in arch_config and "HOST_TARGET = mipsel-linux" in arch_config,
        "firmware compiler target changed; re-evaluate bundled daemon compatibility")
require('TARGET_ARCH="mips"' in uclibc_config and "TARGET_ARCH_BITS=32" in uclibc_config and "CONFIG_MIPS_O32_ABI=y" in uclibc_config and "ARCH_LITTLE_ENDIAN=y" in uclibc_config,
        "uClibc target is no longer the expected MIPS O32 little-endian ABI")
require(board_templates, "board template scan found no .config files")
require("qemu-user" in workflow and "scripts/test_aliyundrive_webdav_binary.py" in workflow,
        "workflow must install QEMU and run the bundled daemon CLI probe")
for option in ("--version", "--help", "--domain-id", "--workdir", "--no-trash", "--read-only"):
    require(option in binary_test, f"QEMU probe missing {option} coverage")
require('f"[env: {name}=]"' in binary_test and "json.dumps(report" in binary_test
        and "binary_sha256" in binary_test,
        "QEMU probe must verify all credential env annotations and publish a SHA-bound capability report")
print(f"AliyunDrive WebDAV bundled ELF: {daemon_elf}; size={len(daemon_binary)}; sha256={daemon_sha256}")
print(f"AliyunDrive WebDAV credential env support (QEMU help, SHA-bound): {daemon_has_env_credentials}; missing={missing_env_names}")
print(f"AliyunDrive WebDAV QEMU-verified CLI version: {capability_report.get('version', 'unavailable')}")
print(f"AliyunDrive WebDAV board templates: total={len(board_templates)}; enabled={board_aldriver_enabled}; disabled={board_aldriver_disabled}; unset={board_aldriver_unset}")
for item in daemon_relevant_strings:
    print(f"  ELF string: {item[:180]}")
print("AliyunDrive WebDAV bounded lifecycle, credential privacy and RC integration contracts: PASS")
