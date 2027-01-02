#!/usr/bin/env python3
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
script_path = ROOT / "trunk/user/zerotier/zerotier.sh"
test_path = ROOT / "trunk/user/zerotier/tests/zerotier_lifecycle.sh"
makefile_path = ROOT / "trunk/user/zerotier/Makefile"
services_path = ROOT / "trunk/user/rc/src/services.c"
rc_header_path = ROOT / "trunk/user/rc/src/rc.h"
rc_path = ROOT / "trunk/user/rc/src/rc.c"
workflow_path = ROOT / ".github/workflows/zerotier-lifecycle.yml"
busybox_config_path = ROOT / "trunk/configs/boards/busybox.config"
busybox_mv_path = ROOT / "trunk/user/busybox/busybox-1.24.x/coreutils/mv.c"
busybox_ln_path = ROOT / "trunk/user/busybox/busybox-1.24.x/coreutils/ln.c"
zerotier_page_path = ROOT / "trunk/user/www/n56u_ribbon_fixed/Advanced_zerotier.asp"
dev_init_path = ROOT / "trunk/user/scripts/files/sbin/dev_init.sh"
dev_init_test_path = ROOT / "trunk/user/scripts/tests/dev_init_boot_policy.sh"

script = script_path.read_text()
test = test_path.read_text()
makefile = makefile_path.read_text()
services = services_path.read_text()
rc_header = rc_header_path.read_text()
rc = rc_path.read_text()
workflow = workflow_path.read_text()
busybox_config = busybox_config_path.read_text()
busybox_mv = busybox_mv_path.read_text()
busybox_ln = busybox_ln_path.read_text()
zerotier_page = zerotier_page_path.read_text()
dev_init = dev_init_path.read_text()
dev_init_test = dev_init_test_path.read_text()


def require(condition: bool, message: str) -> None:
    if not condition:
        raise SystemExit(f"ZeroTier lifecycle source contract: FAIL: {message}")


def function_body(source: str, signature: str) -> str:
    start = source.find(signature)
    require(start >= 0, f"missing function {signature}")
    opening = source.find("{", start + len(signature))
    require(opening >= 0, f"missing opening brace for {signature}")

    depth = 0
    state = "code"
    pos = opening
    while pos < len(source):
        char = source[pos]
        nxt = source[pos + 1] if pos + 1 < len(source) else ""
        if state == "code":
            if char == '"':
                state = "string"
            elif char == "'":
                state = "char"
            elif char == "/" and nxt == "*":
                state = "block_comment"
                pos += 1
            elif char == "/" and nxt == "/":
                state = "line_comment"
                pos += 1
            elif char == "{":
                depth += 1
            elif char == "}":
                depth -= 1
                if depth == 0:
                    return source[opening + 1:pos]
        elif state in ("string", "char"):
            if char == "\\":
                pos += 1
            elif state == "string" and char == '"':
                state = "code"
            elif state == "char" and char == "'":
                state = "code"
        elif state == "block_comment":
            if char == "*" and nxt == "/":
                state = "code"
                pos += 1
        elif state == "line_comment" and char == "\n":
            state = "code"
        pos += 1
    raise AssertionError("unterminated function: " + signature)


# Exercise escaped quotes, braces inside strings/comments, and line-comment
# termination so the source parser cannot silently return a truncated body.
parser_fixture = r'''
int lexical_fixture(void)
{
    const char *escaped = "brace } after escaped quote: \" still string";
    // a closing brace } in this comment must remain ignored
    return escaped[0] == 'b' ? 7 : 0;
}
'''
parser_fixture_body = function_body(parser_fixture, "int lexical_fixture(void)")
require("return escaped[0]" in parser_fixture_body,
        "source parser must skip escaped quotes and resume after line comments")

wait_body = function_body(script, "zerotier_wait_stopped()")
kill_body = function_body(script, "kill_z()")
start_body = function_body(script, "start_zero()")
prepare_start_body = function_body(script, "zerotier_prepare_start_config()")
locked_action_body = function_body(script, "zerotier_lifecycle_locked_action()")
executable_body = function_body(script, "zerotier_require_executable()")
launch_prepared_body = function_body(script, "zerotier_launch_prepared()")
stop_body = function_body(script, "stop_zero()")
planet_body = function_body(script, "zerotier_publish_planet_base64()")
planet_import_body = function_body(script, "zerotier_import_planet_file()")
start_instance_body = function_body(script, "start_instance()")
nat_settings_body = function_body(script, "zerotier_read_nat_enabled()")
route_count_body = script.split("zerotier_validate_static_route_count() {", 1)[1].split("\n}\n", 1)[0]
route_preflight_body = function_body(script, "zerotier_preflight_static_routes()")
route_row_snapshot_body = function_body(script, "zerotier_static_route_read_snapshot()")
start_settings_body = script.split("zerotier_load_start_settings() {", 1)[1].split("\n}\n\nstart_instance() {", 1)[0]
moon_settings_body = function_body(script, "zerotier_preflight_moon_settings()")
moon_id_body = function_body(script, "zerotier_moon_id_is_valid()")
network_id_body = function_body(script, "zerotier_validate_network_id()")
creat_moon_body = script.split("creat_moon() {", 1)[1].split("\n\nzerotier_rollback_moon_remove()", 1)[0]
moon_ip_body = function_body(script, "zerotier_moon_ipv4_is_valid()")
moon_create_rollback_body = function_body(script, "zerotier_rollback_moon_create()")
remove_moon_body = script.split("remove_moon() {", 1)[1].split("\ncase $1 in", 1)[0]
moon_remove_rollback_body = function_body(script, "zerotier_rollback_moon_remove()")
config_dir_body = function_body(script, "zerotier_prepare_config_directory()")
identity_body = function_body(script, "zerotier_prepare_identity()")
add_join_body = function_body(script, "add_join()")
interface_body = function_body(script, "zerotier_interface_name()")
route_segment_body = function_body(script, "zerotier_kernel_route_segment()")
route_section = script.split("zerotier_kernel_route_segment() {", 1)[1].split("\nzerotier_wait_interface() {", 1)[0]
interface_wait_body = function_body(script, "zerotier_wait_interface()")
route_wait_body = function_body(script, "zerotier_wait_route()")
rules_section = script.split("rules() {", 1)[1].split("\ndel_rules() {", 1)[0]
firewall_helper_body = function_body(script, "zerotier_add_firewall_rule()")
cleanup_section = script.split("del_rules() {", 1)[1].split("\nzero_route() {", 1)[0]
del_rules_body = function_body(script, "del_rules()")
delete_rule_body = function_body(script, "zerotier_delete_firewall_rule()")
rule_action_body = function_body(script, "zerotier_firewall_rule_action()")
segment_body = function_body(script, "zerotier_ipv4_cidr_is_valid()")
route_tuple_body = function_body(script, "zerotier_static_route_tuple_is_valid()")
state_save_body = function_body(script, "zerotier_firewall_state_save()")
state_load_body = function_body(script, "zerotier_firewall_state_load()")
state_recover_body = function_body(script, "zerotier_firewall_state_recover_prefix()")
state_clear_body = function_body(script, "zerotier_firewall_state_clear()")
static_route_body = script.split("\nzero_route() {", 1)[1].split("\n}\nstart_zero() {", 1)[0]
route_match_body = function_body(script, "zero_route_entry_matches()")
route_state_load_body = function_body(script, "zerotier_static_route_state_load()")
route_state_save_body = function_body(script, "zerotier_static_route_state_save()")
route_state_owned_body = function_body(script, "zerotier_static_route_state_mark_owned()")
route_state_pending_body = function_body(script, "zerotier_static_route_state_remove_pending()")
route_state_clear_body = function_body(script, "zerotier_static_route_state_clear()")
route_replay_body = function_body(script, "zerotier_replay_firewall_state()")

process_start_time_body = function_body(script, "zerotier_read_process_start_time()")
process_file_identity_body = function_body(script, "zerotier_read_file_identity()")
process_matches_body = function_body(script, "zerotier_process_matches()")
process_pids_body = function_body(script, "zerotier_process_pids()")
process_state_body = function_body(script, "zerotier_process_state()")
signal_body = function_body(script, "zerotier_signal_all()")
require('while [ "$zerotier_wait" -lt 5 ]; do' in wait_body and
        'zerotier_process_state' in wait_body and 'if ! sleep 1; then' in wait_body,
        "daemon absence must be checked through five bounded one-second tri-state polls and fail closed if the wait primitive fails")
sleep_failure_body = wait_body.split('if ! sleep 1; then', 1)[1].split('fi', 1)[0]
require('return 2' in sleep_failure_body and
        'zerotier_wait=$((zerotier_wait + 1))' not in sleep_failure_body,
        "a failed grace-period sleep must return UNKNOWN without counting a failed wait as elapsed time")
identity_initial_stat = process_matches_body.index(
        'zerotier_read_process_start_time "$zt_match_pid"'
)
identity_exe = process_matches_body.index(
        'zt_match_exe=$(zerotier_read_file_identity "$zt_match_exe_path")'
)
identity_expected_exe = process_matches_body.index(
        'zt_match_expected_exe=$(zerotier_read_file_identity "$PROG")'
)
identity_cmdline = process_matches_body.index('zt_match_cmdline="$zt_match_proc_dir/cmdline"')
identity_middle_stat = process_matches_body.index(
        'zt_match_start_after=$(zerotier_read_process_start_time'
)
identity_final_cmdline = process_matches_body.index('zt_match_cmdline_final=$(hexdump')
identity_final_exe = process_matches_body.index(
        'zt_match_exe_verified=$(zerotier_read_file_identity "$zt_match_exe_path")'
)
identity_final_expected_exe = process_matches_body.index(
        'zt_match_expected_exe_verified=$(zerotier_read_file_identity "$PROG")'
)
identity_final_stat = process_matches_body.rindex(
        'zerotier_read_process_start_time "$zt_match_pid"'
)
require('field[1] !~ /^[RSDZTtXxKWPI]$/' in process_start_time_body and
        'field[20] !~ /^[0-9]+$/' in process_start_time_body and
        'field[20] !~ /[1-9]/' in process_start_time_body and
        "stat -L -c '%d:%i'" in process_file_identity_body and
        'case "$zt_file_identity" in' in process_file_identity_body and
        process_matches_body.count('zerotier_read_process_start_time "$zt_match_pid"') == 3 and
        identity_initial_stat < identity_exe < identity_expected_exe < identity_cmdline <
        identity_middle_stat < identity_final_cmdline < identity_final_exe <
        identity_final_expected_exe < identity_final_stat and
        '[ "$zt_match_start_after" = "$zt_match_start_before" ] || return 2' in process_matches_body and
        '[ "$zt_match_exe" = "$zt_match_expected_exe" ]' in process_matches_body and
        '[ "$zt_match_exe_matches" -eq 1 ] || return 2' in process_matches_body and
        '[ "$zt_match_exe_verified" = "$zt_match_exe" ] || return 2' in process_matches_body and
        '[ "$zt_match_exe_verified" = "$zt_match_expected_exe_verified" ] || return 2' in process_matches_body and
        '[ "$zt_match_cmdline_dump" = "$zt_match_expected_cmdline_dump" ] || return 1' in process_matches_body and
        '[ "$zt_match_cmdline_final" = "$zt_match_cmdline_dump" ] || return 2' in process_matches_body and
        '[ ! -s "$zt_match_cmdline" ]' not in process_matches_body and
        'stat -L -c %s "$ZT_PROC_ROOT/4330/cmdline"' in test and
        '[ -s "$ZT_PROC_ROOT/4330/cmdline" ]' in test and
        'ZeroTier accepts a readable zero-size procfs cmdline as exact identity: PASS' in test and
        'case "$zt_match_cmdline_dump" in' in process_matches_body and
        r"printf '%s\000%s\000'" in process_matches_body and
        'hexdump -v -e' in process_matches_body and '1/1 "%02x"' in process_matches_body and
        'readlink' not in script and 'readlink' not in test and
        'wc -l < "$zt_match_cmdline"' not in process_matches_body and
        r"tr '\000' '\n'" not in process_matches_body and
        'trailing empty argv cannot spoof exact ZeroTier process identity' in test and
        'CONFIG_HEXDUMP=y' in busybox_config and '# CONFIG_OD is not set' in busybox_config and
        'hexdump() {' in test and
        'zt_match_comm=$(cat "$zt_match_proc_dir/comm" 2>/dev/null)' in process_matches_body and
        "Recycle a PID during signal-time executable lookup" in test and
        "reused PID received TERM or KILL" in test and
        "execve preserves PID/start_time" in test and
        "for TEST_EXEC_MODE in executable argv executable-same-argv" in test and
        "same-argv executable-only replacement was not injected" in test and
        "TEST_HEXDUMP_COUNT" in test and
        "empty or all-NUL cmdline remains UNKNOWN" in test and
        "post-snapshot $TEST_EXEC_MODE change was signalled" in test and
        "replaced on-disk executable cannot produce a false ABSENT result" in test and
        "TEST_STAT_COUNT" in test and "zerotier-stat-count" in test and
        "TEST_ZEROTIER_EXE" in test,
        "process identity must validate executable device/inode across pre/post procfs observations and fail closed after on-disk replacement")
require("ZeroTier zero process start_time fails closed without signalling: PASS" in test,
        "zero procfs generations must not become signalable daemon identities")
candidate_match = process_pids_body.index('zerotier_process_matches "$zt_scan_pid"')
candidate_recheck = process_pids_body.index('zerotier_process_matches "$zt_validation_pid"')
candidate_emit_start = process_pids_body.index('for zt_verified_pid in $zt_verified_pids')
candidate_emit = process_pids_body.index('printf', candidate_emit_start)
require('"$ZT_PROC_ROOT"/[0-9]*' in process_pids_body and
        'zt_scan_pid="${zt_proc_dir##*/}"' in process_pids_body and
        "sed 's|.*/||'" not in process_pids_body and
        'zt_numeric_found=0' in process_pids_body and
        'zt_numeric_found=1' in process_pids_body and
        '[ "$zt_numeric_found" -eq 1 ] || return 2' in process_pids_body and
        'zt_candidate_records=' in process_pids_body and
        'zt_candidate_start="$zt_match_start_final"' in process_pids_body and
        'zt_candidate_records="$zt_candidate_records $zt_scan_pid:$zt_candidate_start"' in process_pids_body and
        candidate_match < candidate_recheck < candidate_emit and
        '[ "$zt_match_start_final" = "$zt_saved_start" ] || return 2' in process_pids_body and
        '[ -d "$ZT_PROC_ROOT/$zt_validation_pid" ] || continue' in process_pids_body and
        'case "$zt_validation_status" in' in process_pids_body and
        '1)' in process_pids_body and
        '2)' in process_pids_body and
        '*) return 2 ;;' in process_pids_body and
        'definite nonmatching PID reuse made the complete process inventory UNKNOWN' in test and
        'nonmatching recycled PID remained in the validated daemon snapshot' in test and
        'signal inventory included the recycled unrelated PID' in test and
        'ZeroTier late scan skips a definitively unrelated reused PID and signals only the remaining daemon: PASS' in test and
        'zt_verified_pids=' in process_pids_body and
        'procfs inventory derives PID names without external sed: PASS' in test and
        'complete procfs inventory with unrelated task remains ABSENT: PASS' in test and
        'PID 1 alone does not prove a complete procfs inventory: PASS' in test and
        'ZeroTier full-scan PID generation revalidation blocks mixed snapshots: PASS' in test and
        'TEST_FULL_SCAN_REUSE_LOOKUP_PID=4322' in test and
        'TEST_FULL_SCAN_REUSE_TARGET_PID=4321' in test and
        '[ -r "$ZT_PROC_ROOT" ]' in process_pids_body,
        "process inventory must revalidate all PID generations after complete enumeration and publish no partial list")
require('zt_process_pids=$(zerotier_process_pids)' in process_state_body and
        '[ -n "$zt_process_pids" ] && return 0' in process_state_body and
        'return 1' in process_state_body,
        "process inventory must distinguish RUNNING, confirmed ABSENT and UNKNOWN")
require('zerotier_process_pids' in signal_body and
        'zerotier_process_matches "$zt_signal_pid"' in signal_body and
        'kill "-$zt_signal" "$zt_signal_pid"' in signal_body and
        'killall' not in signal_body and
        'pidof' not in process_state_body,
        "signals must target only freshly revalidated exact executable PIDs")
require('if [ "$zerotier_stop_state" -ne 1 ]; then' in kill_body and
        kill_body.index('zerotier_wait_stopped') < kill_body.index('if [ "$zerotier_stop_state" -ne 1 ]; then') <
        kill_body.index('zerotier_signal_all KILL'),
        "UNKNOWN during graceful stop must block SIGKILL escalation")
require(kill_body.index('zerotier_signal_all TERM') < kill_body.index('zerotier_wait_stopped') <
        kill_body.index('zerotier_signal_all KILL') <
        kill_body.rindex('zerotier_wait_stopped'),
        "TERM grace period and force-stop absence postcondition are out of order")
require('return 1' not in kill_body or 'zerotier_wait_stopped' in kill_body,
        "stop failure must propagate the bounded absence result")
require('if ! kill_z; then' in launch_prepared_body and
        launch_prepared_body.index('if ! kill_z; then') <
        launch_prepared_body.index("start_instance 'zerotier'"),
        "start must not launch a new daemon unless the previous daemon is absent")

orbit_rollback_body = function_body(script, "zerotier_rollback_failed_start()")
orbit_command = start_instance_body.index(
    'if "$PROGCLI" -D"$config_path" orbit "$moonid" "$moonid"; then'
)
orbit_success_log = start_instance_body.index('orbit moonid $moonid ok!', orbit_command)
orbit_failure_status = start_instance_body.index("zt_orbit_status=$?", orbit_command)
orbit_rollback = start_instance_body.index(
    "if ! zerotier_rollback_failed_start; then", orbit_failure_status
)
orbit_failure_return = start_instance_body.index("return 1", orbit_rollback)
rollback_stop = orbit_rollback_body.index("if ! kill_z; then")
rollback_firewall = orbit_rollback_body.index("if ! del_rules; then")
rollback_route = orbit_rollback_body.index('if ! zero_route "del"; then')
rollback_checkpoint = orbit_rollback_body.index("zerotier_firewall_state_clear")
require(
    orbit_command < orbit_success_log < orbit_failure_status < orbit_rollback < orbit_failure_return
    and rollback_stop < rollback_firewall < rollback_route < rollback_checkpoint
    and 'return "$zt_start_rollback_status"' in orbit_rollback_body,
    "Moon orbit must propagate CLI failure and only clear network recovery state after confirmed stop and complete cleanup",
)
for token in (
    "start_instance_production orbit-failure",
    "production launcher reported success after the Moon orbit command failed",
    "successful orbit-failure rollback did not stop then clean network state in order",
    "production launcher accepted an orbit failure when daemon stop failed",
    "incomplete firewall rollback discarded its checkpoint",
    "Moon orbit did not receive the configured ID as two distinct argv values",
):
    require(token in test, "Moon orbit failure regression missing " + token)

# Root-owned config writers must not inherit a permissive umask or trust
# NVRAM path components and persistent symlink destinations.
for marker in ("private stage allocator did not skip an existing candidate",
               "private stage directory is not mode 700",
               "stage allocator did not restore umask",
               "private stage allocator accepted 32 occupied candidates",
               "private stage exhaustion changed pre-existing candidates"):
    require(marker in test, "ZeroTier private staging regression omits " + marker)
require("mktemp" not in script,
        "ZeroTier production path must work with BusyBox CONFIG_MKTEMP disabled")
require(script.count('zerotier_create_private_stage_dir "$config_path"') == 9,
        "all nine ZeroTier runtime staging paths must use the private allocator")
require('zerotier_create_private_stage_dir() {' in script and
        "IFS=' ' read -r zt_stage_pid _ < /proc/self/stat" in script and
        'while [ "$zt_stage_attempt" -lt 32 ]; do' in script and
        'if mkdir "$zt_stage_candidate" 2>/dev/null; then' in script and
        "umask 077" in script,
        "ZeroTier private staging must use bounded exclusive mkdir and restore umask")
require('zerotier_cleanup_private_stage_file() {' in script and
        'rmdir "$zt_cleanup_stage_dir"' in script,
        "ZeroTier staged-file cleanup must unlink the known file and rmdir")
require("umask 077" in script[:300],
        "ZeroTier must not inherit a permissive launcher umask")
require('if [ -L "$config_path" ]' in config_dir_body and
        'chmod 700 "$config_path"' in config_dir_body and
        'if [ -L "$zt_network_dir" ]' in config_dir_body and
        'chmod 700 "$zt_network_dir"' in config_dir_body,
        "ZeroTier configuration directories must reject symlinks and be private")
require('zerotier_create_private_stage_dir "$config_path" identity' in identity_body and
        'zt_identity_tmp_dir="$ZT_PRIVATE_STAGE_DIR"' in identity_body and
        'trap \'zt_identity_exit_status=$?; trap - EXIT; zerotier_identity_cleanup "$zt_identity_exit_status"; zt_identity_exit_status=$?; exit "$zt_identity_exit_status"\' EXIT' in identity_body and
        '"$PROGIDT" generate "$zt_identity_secret_tmp" "$zt_identity_public_tmp"' in identity_body and
        '"$PROGIDT" getpublic "$zt_identity_secret_tmp"' in identity_body and
        'ln "$config_path/identity.secret" "$zt_identity_secret_backup"' in identity_body and
        'ln "$config_path/identity.public" "$zt_identity_public_backup"' in identity_body and
        'mv -fT "$zt_identity_public_tmp" "$config_path/identity.public"' in identity_body and
        'mv -fT "$zt_identity_secret_tmp" "$config_path/identity.secret"' in identity_body and
        'mv -fT "$zt_identity_public_backup" "$config_path/identity.public"' in identity_body and
        'mv -fT "$zt_identity_secret_backup" "$config_path/identity.secret"' in identity_body and
        'CONFIG_MV=y' in busybox_config and
        'CONFIG_LN=y' in busybox_config and
        'getopt32(argv, "finvT")' in busybox_mv and
        'if ((flags & OPT_NO_TARGET_DIR) || !(dest_exists & 2))' in busybox_mv and
        'getopt32(argv, "sfnbS:vT", &suffix)' in busybox_ln and
        'if (opts & LN_LINKFILE)' in busybox_ln and
        'bb_error_msg_and_die' in busybox_ln and
        'zt_identity_secret_had_original' in identity_body and
        'zt_identity_public_had_original' in identity_body and
        'zt_identity_preserve_backup=1' in identity_body and
        'rm -rf "$zt_identity_tmp_dir"' in identity_body,
        "identity pair publication must retain hard-link recovery points and roll back partial renames");
require(identity_body.index('mv -fT "$zt_identity_secret_tmp" "$config_path/identity.secret"') <
        identity_body.index('nvram set zerotier_secret="$secret"') <
        identity_body.index('nvram commit') <
        identity_body.index('zt_identity_transaction_active=0'),
        "new identity secret must be persisted only after both files are published");
require('2|3) return 1' in test and
        'identity.public.previous' in test and
        'NVRAM commit failure was reported as success' in test and
        'NVRAM set failure was reported as success' in test,
        "identity rollback regression must cover second rename, failed recovery, and NVRAM failures")
require('identity preparation reported success after private stage cleanup failed' in test and
        'TEST_IDENTITY_RM_FAIL' in test,
        "identity stage cleanup failure must be fault-injected and propagated")
require('if [ -L "$zt_identity_dest" ]' in identity_body and
        'nvram set zerotier_secret="$secret"' in identity_body and
        'nvram commit' in identity_body and
        'identity publication retained a raced directory symlink' in test and
        'identity rollback retained a raced directory symlink' in test and
        'identity publication redirected the public key into a raced directory symlink target' in test and
        'TEST_IDENTITY_SECRET_PUBLISH_RACE_TARGET' in test and
        'TEST_IDENTITY_SECRET_ROLLBACK_RACE_TARGET' in test and
        'identity-secret publication did not replace a raced directory symlink' in test and
        'identity-secret rollback did not restore the previous key after a directory-symlink race' in test and
        'identity rollback redirected the recovery key into a raced directory symlink target' in test and
        'ln -T redirected a rollback hard link into a symlink-to-directory' in test,
        "identity publication must reject symlink destinations and persist generated secrets")
require('case "$zt_start_moon_enable" in' in start_settings_body and
        '""|0|1) ;;' in start_settings_body and
        'if ! zerotier_validate_network_id "$zt_start_network_id"; then' in start_settings_body and
        'if ! zerotier_validate_network_id "$zt_network_id"; then' in add_join_body and
        '*[!0123456789abcdefABCDEF]*' in network_id_body and
        '[ "${#1}" -eq 16 ]' in network_id_body,
        "startup Moon toggle and network ID values must be validated before stopping the existing daemon")
require('[ -n "$zt_network_id" ] || return 0' in add_join_body and
        'zerotier_validate_network_id "$zt_network_id"' in add_join_body and
        'touch "$zt_network_file"' in add_join_body and
        'chmod 600 "$zt_network_file"' in add_join_body and
        'if [ -L "$zt_network_file" ]' in add_join_body,
        "network join writer must validate 16 hex digits and refuse path/symlink abuse")
planet_snapshot_copy = planet_import_body.index('! cp "$zt_planet_source" "$zt_planet_stage"')
planet_snapshot_encode = planet_import_body.index('! base64 "$zt_planet_stage" > "$zt_planet_encoded"')
planet_snapshot_publish = planet_import_body.index('mv -fT "$zt_planet_stage" "$zt_planet_target"')
planet_snapshot_nvram = planet_import_body.index('zt_planet_new_value="$(cat "$zt_planet_encoded")"')
require(planet_snapshot_copy < planet_snapshot_encode < planet_snapshot_publish <
        planet_snapshot_nvram and
        '! base64 "$zt_planet_source" > "$zt_planet_encoded"' not in planet_import_body,
        "uploaded planet file and NVRAM value must derive from one private snapshot")
require('zerotier_create_private_stage_dir "$config_path" planet-import' in planet_import_body and
        'zt_planet_import_dir="$ZT_PRIVATE_STAGE_DIR"' in planet_import_body and
        planet_import_body.index("trap 'zerotier_planet_import_cleanup") <
        planet_import_body.index('zt_planet_old_value="$(nvram get_checked zerotier_planet)"') and
        'if [ "$zt_planet_transaction_active" = "1" ] &&' in planet_import_body and
        '[ "$zt_planet_delete_pending" = "1" ]; then' in planet_import_body and
        '[ -L "$zt_planet_source" ] || [ ! -f "$zt_planet_source" ]' in planet_import_body and
        'ln "$zt_planet_target" "$zt_planet_backup"' in planet_import_body and
        'mv -fT "$zt_planet_stage" "$zt_planet_target"' in planet_import_body and
        'zt_planet_delete_pending=1' in planet_import_body and
        'nvram set zerotier_planet="$zt_planet_new_value"' in planet_import_body and
        'nvram set zerotier_planet="$zt_planet_old_value"' in planet_import_body and
        'planet.nvram.previous' in planet_import_body and
        'printf \'%s\' "$zt_planet_old_value" > "$zt_planet_import_dir/planet.nvram.previous"' in planet_import_body and
        'zt_planet_preserve_backup=1' in planet_import_body and
        'ln -fT "$zt_planet_backup" "$zt_planet_target"' in planet_import_body and
        'exit "$zt_planet_exit_status"' in planet_import_body and
        'return "$zt_planet_exit_status"' not in planet_import_body,
        "uploaded planet import must retain rollback state and propagate EXIT-trap cleanup failures")
require('if ! zerotier_import_planet_file "$PLANET"; then' in start_instance_body and
        'if [ -L "$PLANET" ]' in start_instance_body and
        'cp -f $PLANET $config_path/planet' not in start_instance_body and
        'nvram commit' not in start_instance_body,
        "uploaded planet import must reject unsafe input and use rollback-capable writer")
for marker in ("uploaded planet contents were not published",
               "empty planet import left stale NVRAM data",
               "symlink upload referent was modified",
               "failed planet NVRAM commit did not restore the previous file",
               "failed planet NVRAM rollback did not retain its old-value recovery snapshot",
               "planet NVRAM recovery snapshot was not private",
               "failed planet publish changed NVRAM",
               "failed planet publish rollback leaked its recovery directory",
               "planet import reported success after private transaction cleanup failed",
               "cleanup failure did not retain its private recovery directory",
               "cleanup failure did not preserve the previous planet snapshot",
               "cleanup failure did not preserve the previous NVRAM snapshot",
               "failed NVRAM read leaked the private import directory",
               "planet import published a file that differs from the pre-encoding upload snapshot",
               "planet import NVRAM does not encode the published snapshot",
               "planet import accepted an in-place upload mutation during snapshot copy",
               "planet import accepted a torn snapshot after source content was restored",
               "torn snapshot import changed the original upload",
               "torn snapshot import changed the last-good planet file",
               "torn snapshot import changed NVRAM",
               "torn snapshot import leaked its private stage",
               "successful snapshot import deleted a same-inode upload update that arrived after the snapshot"):
    require(marker in test, f"uploaded planet import regression omits {marker}")
require('zerotier_create_private_stage_dir "$config_path" planet' in planet_body and
        'zt_planet_source_snapshot_checksum=$(md5sum "$zt_planet_source")' in planet_import_body and
        'zt_planet_source_current_checksum=$(md5sum "$zt_planet_source")' in planet_import_body and
        'zt_planet_stage_checksum=$(md5sum "$zt_planet_stage")' in planet_import_body and
        'zt_planet_stage_checksum=${zt_planet_stage_checksum%% *}' in planet_import_body and
        'if [ "$zt_planet_stage_checksum" != "$zt_planet_source_snapshot_checksum" ]; then' in planet_import_body and
        'zt_planet_tmp="$zt_planet_stage_dir/planet"' in planet_body and
        'printf \'%s\' "$1" | base64 -d > "$zt_planet_tmp"' in planet_body and
        'chmod 600 "$zt_planet_tmp"' in planet_body and
        'mv -fT "$zt_planet_tmp" "$zt_planet_target"' in planet_body and
        '[ -L "$zt_planet_target" ]' in planet_body and
        'if ! zerotier_publish_planet_base64 "$planet"; then' in start_instance_body and
        'echo "$planet" >$config_path/planet.tmp' not in start_instance_body,
        "NVRAM planet payload must be validated and privately staged before atomic publication")
require(
        planet_import_body.index('if ! cp "$zt_planet_source" "$zt_planet_stage"') <
        planet_import_body.index('zt_planet_stage_checksum=$(md5sum "$zt_planet_stage")') <
        planet_import_body.index('if ! zerotier_planet_source_snapshot_is_unchanged;') <
        planet_import_body.index('if ! base64 "$zt_planet_stage"'),
        "private planet snapshot must be checksum-matched before source recheck and encoding",
)
for marker in ("valid NVRAM planet payload was not published",
               "invalid planet payload damaged the last-good file",
               "planet symlink referent was modified",
               "directory planet destination was accepted",
               "planet publication retained a raced directory symlink",
               "planet publication redirected its staged file into a raced symlink target"):
    require(marker in test, f"planet publication regression omits {marker}")
startup_settings = (
    ("zerotier_moonid", "moonid", "moonid"),
    ("zerotier_secret", "secret", "secret"),
    ("zerotiermoon_enable", "moon_enable", "enablemoonserv"),
    ("zerotier_planet", "planet", "planet"),
    ("zerotier_id", "network_id", "zt_network_id"),
)
startup_snapshot_command = (
    "nvram get_snapshot_checked -- "
    "zerotier_moonid zerotier_secret zerotiermoon_enable zerotier_planet zerotier_id"
)
startup_decode_body = function_body(script, "zerotier_decode_snapshot_field()")
startup_read_compact = "".join(start_settings_body.split())
require(start_settings_body.count("nvram get_snapshot_checked") == 1 and
        startup_snapshot_command in start_settings_body and
        "base64 -d" in startup_decode_body and
        "ZT_SNAPSHOT_DECODE_SENTINEL" in startup_decode_body and
        "ZT_SNAPSHOT_DECODED=" in startup_decode_body,
        "ZeroTier startup selectors must be decoded from one checked NVRAM transaction snapshot")
startup_publish_positions = []
for key, temporary_name, public_name in startup_settings:
    require(f'nvram get_checked {key}' not in start_settings_body and
            f'nvram get {key}' not in start_settings_body and
            f'nvram get {key}' not in start_instance_body,
            f"startup selector {key} must not be fetched outside the transaction snapshot")
    require(f'zt_start_{temporary_name}="$ZT_SNAPSHOT_DECODED"' in start_settings_body,
            f"startup selector {key} must be decoded before publication")
    publish_expression = f'{public_name}="$zt_start_{temporary_name}"'
    require(start_settings_body.count(publish_expression) == 1,
            f"startup selector {key} must be published exactly once after the complete snapshot")
    startup_publish_positions.append(start_settings_body.index(publish_expression))
require(start_settings_body.index("nvram get_snapshot_checked") <
        start_settings_body.index('zt_start_moonid="$ZT_SNAPSHOT_DECODED"') <
        start_settings_body.index('zt_start_secret="$ZT_SNAPSHOT_DECODED"') <
        start_settings_body.index('zt_start_moon_enable="$ZT_SNAPSHOT_DECODED"') <
        start_settings_body.index('zt_start_planet="$ZT_SNAPSHOT_DECODED"') <
        start_settings_body.index('zt_start_network_id="$ZT_SNAPSHOT_DECODED"') <
        min(startup_publish_positions),
        "every startup selector must be decoded before any consumer-visible value is published")
require('case "$zt_start_snapshot" in' in start_settings_body and
        'case "$zt_start_network_id_encoded" in' in start_settings_body and
        'startup snapshot command did not request the exact five selectors' in test and
        'startup snapshot did not preserve trailing planet data' in test,
        "snapshot field framing and exact-value regressions must be present")
require('[ -f "$PROG" ]' in executable_body and
        '[ -x "$PROG" ]' in executable_body and
        'return 127' in executable_body and
        'if zerotier_require_executable; then' in prepare_start_body and
        prepare_start_body.index('if zerotier_require_executable; then') <
        prepare_start_body.index('if ! zerotier_load_start_settings; then') and
        'zt_start_preflight_status=$?' in start_body and
        'return "$zt_start_preflight_status"' in start_body and
        'zt_restart_preflight_status=$?' in locked_action_body and
        'return "$zt_restart_preflight_status"' in locked_action_body and
        'restart with unavailable executable signalled the live daemon' in test and
        'unavailable executable reached startup NVRAM reads' in test and
        'unavailable executable signalled the live daemon' in test and
        'TEST_ZEROTIER_NONEXEC_EXE=' in test and
        'if ! zerotier_load_start_settings; then' in prepare_start_body and
        'if ! zerotier_read_nat_enabled; then' in prepare_start_body and
        'if ! zerotier_preflight_static_routes; then' in prepare_start_body and
        'if ! zerotier_static_route_state_preflight_cleanup; then' in prepare_start_body and
        'if ! kill_z; then' in launch_prepared_body and
        'if ! zerotier_replay_firewall_state; then' in launch_prepared_body and
        "start_instance 'zerotier'" in launch_prepared_body and
        'if ! zerotier_load_start_settings; then' not in start_instance_body and
        'if ! zerotier_prepare_config_directory; then' in start_instance_body and
        'if ! zerotier_prepare_identity; then' in start_instance_body and
        'if ! zerotier_import_planet_file "$PLANET"; then' in start_instance_body and
        'if ! add_join "$zt_network_id"; then' in start_instance_body and
        'zt_network_id="$(nvram get zerotier_id)"' not in start_instance_body,
        "startup settings and network selectors must be checked before any service stop or launch")
startup_gate_position = prepare_start_body.index('if ! zerotier_load_start_settings; then')
require(startup_gate_position < prepare_start_body.index('if [ -n "$enablemoonserv" ] &&') <
        prepare_start_body.index('if ! zerotier_read_nat_enabled; then') <
        prepare_start_body.index('if ! zerotier_preflight_static_routes; then') <
        prepare_start_body.index('if ! zerotier_static_route_state_preflight_cleanup; then') and
        launch_prepared_body.index('if ! kill_z; then') <
        launch_prepared_body.index('if ! zerotier_replay_firewall_state; then') <
        launch_prepared_body.index("start_instance 'zerotier'"),
        "all ZeroTier startup config preflights must precede stopping the old daemon")
for marker in ("startup settings read error was accepted",
               "startup accepted invalid Moon-enable selector",
               "startup accepted invalid network ID",
               "start accepted invalid selector $setting",
               "invalid selector $setting stopped the existing daemon",
               "startup settings partially published secret",
               "static route preflight accepted invalid enable selector 2",
               "static route executor accepted invalid enable selector 2",
               "invalid route enable selector stopped the daemon during start",
               "invalid route enable selector stopped the daemon during stop",
               "missing identity secret did not retain the legacy empty default"):
    require(marker in test, f"startup NVRAM read regression omits {marker}")
for token in ['config directory was not restricted to mode 700',
              'config preparation followed a networks.d symlink',
              'path-traversal network ID',
              'network join writer followed a symlink leaf',
              'generated identity secret was not mode 600',
              'stored identity preparation failed',
              'failed identity staging replaced the prior secret',
              'identity publisher followed a symlink destination',
              'second identity-file publication failure was reported as success',
              'incomplete identity rollback was reported as success']:
    require(token in test, f"private ZeroTier writer regression missing {token}")


require('nvram get_checked zerotier_nat' in nat_settings_body and
        'nvram get zerotier_nat' not in nat_settings_body and
        'case "$nat_enable" in' in nat_settings_body and
        'if ! zerotier_read_nat_enabled; then' in rules_section and
        'if ! zerotier_read_nat_enabled; then' in stop_body,
        "runtime NAT state must use a checked read in both firewall publication and stop preflight")
require('ZT_MAX_STATIC_ROUTES=64' in script and
        'zt_route_count=${zt_route_count#"${zt_route_count%%[!0]*}"}' in route_count_body and
        'while [ "${zt_route_count#0}" != "$zt_route_count" ]; do' not in route_count_body and
        '[ "${#zt_route_count}" -le 2 ] || return 1' in route_count_body and
        '[ "$zt_route_count" -le "$ZT_MAX_STATIC_ROUTES" ]' in route_count_body and
        'zerotier_validate_static_route_count "$zt_preflight_route_count"' in route_preflight_body and
        'zerotier_static_route_state_save' in static_route_body and
        'zerotier_validate_static_route_count "$zt_preflight_route_count"' in route_state_save_body and
        'markGroupRULES(this, 64' in zerotier_page,
        "static route iteration must enforce the same 64-entry ceiling as the UI before seq")
require('static-route preflight accepted unsupported count' in test and
        'static-route executor accepted unsupported count' in test and
        '999999999999999999999999' in test and
        '00064' in test,
        "static route count regression must cover oversized, overflow-length and compatible normalized values")

require('1) ;;' in route_preflight_body and
        '1) ;;' in route_state_save_body and
        'if [ "$zt_preflight_enable" -eq 0 ]; then' not in route_preflight_body and
        'if [ "$zt_route_enable" -eq 0 ]; then' not in route_state_save_body,
        "static route enable selectors must accept only the UI's 0/1 values")
require('for invalid_ip in default blackhole' in test and
        '192.0.2.0/33' in test and
        '192.0.2.1/24' in test and
        'for invalid_gateway in default 192.0.2.256' in test and
        '192.0.2.1/24' in test and
        'valid 0.0.0.0/0 destination' in test,
        "static-route tuple regressions must reject iproute2 keywords and malformed tuples while retaining explicit default CIDR support")
require('nvram get_checked zero_staticnum_x' in route_preflight_body and
        'zerotier_static_route_read_snapshot "$zt_preflight_j"' in route_preflight_body and
        'nvram get_checked zero_enable_x$zt_preflight_j' not in route_preflight_body and
        'nvram get_checked zero_ip_x$zt_preflight_j' not in route_preflight_body and
        'nvram get_checked zero_route_x$zt_preflight_j' not in route_preflight_body and
        route_preflight_body.index('nvram get_checked zero_staticnum_x') <
        route_preflight_body.index('zerotier_static_route_read_snapshot "$zt_preflight_j"'),
        "static route rows must use one checked selector transaction before restarting or stopping the daemon")
require('zt_preflight_seen_destinations=" "' in route_preflight_body and
        'zt_preflight_destination_key="$zt_preflight_ip"' in route_preflight_body and
        'zt_preflight_destination_key="$zt_preflight_destination_key/32"' in route_preflight_body and
        '${zt_preflight_destination_key#*/}' in route_preflight_body and
        'if [ "$zt_preflight_destination_key" = "${zt_preflight_destination_key#*/}" ]; then' in route_preflight_body and
        '静态路由目标重复' in route_preflight_body and
        'duplicate static-route destination' in test and
        'duplicate static route stopped the existing daemon' in test,
        "duplicate static-route destinations, including implicit/explicit /32 aliases, must be rejected before daemon or kernel side effects")
require('nvram get_checked zero_staticnum_x' in route_state_save_body and
        'zerotier_static_route_read_snapshot "$zt_route_j"' in route_state_save_body and
        'nvram get_checked zero_enable_x$zt_route_j' not in route_state_save_body and
        'nvram get_checked zero_ip_x$zt_route_j' not in route_state_save_body and
        'nvram get_checked zero_route_x$zt_route_j' not in route_state_save_body and
        'nvram get zero_staticnum_x' not in route_state_save_body and
        'nvram get zero_enable_x$zt_route_j' not in route_state_save_body,
        "static-route executor must propagate checked row-snapshot errors during add/delete")
require('nvram get_snapshot_checked --' in route_row_snapshot_body and
        '"zero_enable_x$zt_static_route_index"' in route_row_snapshot_body and
        '"zero_ip_x$zt_static_route_index"' in route_row_snapshot_body and
        '"zero_route_x$zt_static_route_index"' in route_row_snapshot_body and
        route_row_snapshot_body.count("zerotier_decode_snapshot_field") == 3 and
        'zt_static_route_enable_snapshot=""' in route_row_snapshot_body and
        'zt_static_route_ip_snapshot=""' in route_row_snapshot_body and
        'zt_static_route_gateway_snapshot=""' in route_row_snapshot_body and
        'case "$zt_static_route_gateway_encoded" in' in route_row_snapshot_body and
        'static-route tuple was not read in one ordered NVRAM transaction' in test and
        'static-route snapshot accepted malformed $snapshot_error response' in test and
        'static-route snapshot accepted invalid row index' in test,
        "each static-route row must be decoded and published as one bounded three-key NVRAM snapshot")
require('prefix = 32' in segment_body and
        'if (octets[i] + 0 != 0)' in segment_body and
        'for (j = remaining; j < 8; ++j)' in segment_body and
        'if ((octets[i] + 0) % block != 0)' in segment_body,
        "IPv4 CIDR validation must reject host bits set in route destinations")
require('zerotier_ipv4_cidr_is_valid "$1" || return 1' in route_tuple_body and
        '[ "${2#*/}" = "$2" ] || return 1' in route_tuple_body and
        'zerotier_ipv4_cidr_is_valid "$2"' in route_tuple_body and
        'zerotier_static_route_tuple_is_valid "$zt_preflight_ip" "$zt_preflight_gateway"' in route_preflight_body and
        'zerotier_static_route_tuple_is_valid "$zt_route_ip" "$zt_route_gateway"' in route_state_save_body and
        'zerotier_static_route_tuple_is_valid "$zt_route_saved_ip" "$zt_route_saved_gateway"' in route_state_load_body,
        "static routes must validate IPv4/CIDR destinations and bare IPv4 gateways before invoking iproute2")
require('if [ "$zt_route_state_present" != 1 ] &&' in stop_body and
        '! zerotier_preflight_static_routes; then' in stop_body and
        stop_body.index('if [ "$zt_route_state_present" != 1 ] &&') <
        stop_body.index('if ! kill_z; then'),
        "stop must validate route configuration before signalling the daemon")

require('zt_state_file="$config_path/.firewall-state"' in stop_body and
        'if [ -e "$zt_state_file" ] || [ -L "$zt_state_file" ]; then' in stop_body and
        'if ! zerotier_firewall_state_load; then' in stop_body and
        'if ! zerotier_firewall_state_recover_prefix; then' in stop_body and
        'ZeroTier防火墙恢复检查点无效' in stop_body and
        stop_body.index('if ! zerotier_firewall_state_load; then') <
        stop_body.index('if ! zerotier_firewall_state_recover_prefix; then') <
        stop_body.index('if ! zerotier_read_nat_enabled; then') and
        'stop ignored a firewall deletion failure after recovering a valid checkpoint prefix' in test and
        'recovered checkpoint did not retain its canonical retry tuple' in test and
        'stop recovered a truncated checkpoint prefix' in test and
        'stop accepted an unterminated trailing checkpoint fragment' in test and
        'stop recovered a damaged checkpoint with an unreadable live route inventory' in test and
        'stop recovered a damaged checkpoint despite a live static route on the saved interface' in test and
        'stop recovered a damaged checkpoint with a multipath nexthop on the saved interface' in test,
        "stop may sanitize only a complete, validated checkpoint prefix; a truncated or semantically invalid tuple must still block shutdown")
require('for setting in zerotiermoon_ip zerotiermoon_id;' in test and
        'TEST_NVRAM_READ_FAIL_KEY="$setting"' in test and
        'Moon selector $setting read error stopped the existing daemon' in test,
        "Moon address and identity read failures must both preserve an existing daemon")
for marker in ("Moon selectors are consumed after startup settings",
               "invalid Moon IPv4 selector stopped the existing daemon",
               "invalid Moon identity stopped the existing daemon",
               "rules accepted an unreadable NAT selector as disabled",
               "NAT selector read failure stopped the daemon",
               "static-route add rejected an exact route which was already present",
               "pre-existing route was incorrectly claimed in the ZeroTier manifest",
               "ZeroTier deleted a route which predated service startup",
               "static-route add accepted an existing conflicting nexthop",
               "rollback without a published route manifest was not idempotent",
               "static-route add accepted a checked-read error",
               "stop accepted a static-route preflight error",
               "start stopped the daemon after"):
    require(marker in test, f"checked route/NAT regression omits {marker}")

moon_snapshot_command = (
    "nvram get_snapshot_checked -- zerotiermoon_ip zerotiermoon_id"
)
require(moon_settings_body.count("nvram get_snapshot_checked") == 1 and
        moon_snapshot_command in moon_settings_body and
        "zerotier_decode_snapshot_field" in moon_settings_body and
        "zt_moon_create_ip_decoded" in moon_settings_body and
        "zt_moon_create_old_id_decoded" in moon_settings_body and
        'ifconfig -a ppp0' in moon_settings_body and
        'zerotier_moon_ipv4_is_valid "$zt_moon_create_ip_snapshot"' in moon_settings_body and
        'zerotier_moon_id_is_valid "$zt_moon_remove_old_id_snapshot"' in moon_settings_body and
        'nvram get_checked zerotiermoon_ip' not in moon_settings_body and
        'nvram get_checked zerotiermoon_id' in moon_settings_body and
        'nvram get_checked zerotiermoon_ip' not in creat_moon_body and
        'nvram get_checked zerotiermoon_id' not in creat_moon_body and
        'nvram get_checked zerotiermoon_id' not in remove_moon_body and
        'zt_moon_create_ip_snapshot' in creat_moon_body and
        'zt_moon_create_old_id_snapshot' in creat_moon_body and
        'zt_moon_remove_old_id_snapshot' in remove_moon_body and
        'Moon IP and identity were not captured in one NVRAM transaction' in test and
        'Moon preflight accepted malformed $malformed_snapshot snapshot' in test,
        "Moon inputs must come from one checked two-key snapshot before service shutdown, then be consumed without late NVRAM reads")
require('NR != 1 || NF != 4 { exit 1 }' in moon_ip_body and
        '$1 + 0 == 127' in moon_ip_body and
        '127.0.0.1' in test and '127.255.255.254' in test and
        'invalid_moon_ip="$(printf \'%s\\n\' 192.0.2.10 198.51.100.20)"' in test,
        "Moon IPv4 endpoints must contain exactly one routable unicast address record")
require('return 0' in moon_id_body and
        '*[!0123456789abcdefABCDEF]*' in moon_id_body and
        '[ "${#1}" -eq 10 ]' in moon_id_body,
        "Moon identity selector must be empty or exactly ten hexadecimal digits")
require('if [ -n "$enablemoonserv" ] &&' in prepare_start_body and
        'zerotier_preflight_moon_settings "$enablemoonserv"' in prepare_start_body and
        launch_prepared_body.index('if ! kill_z; then') >= 0 and
        launch_prepared_body.index('zt_moon_use_preflight=1') <
        launch_prepared_body.index("start_instance 'zerotier'") <
        launch_prepared_body.index('zt_moon_use_preflight=0'),
        "start_zero must preflight Moon selectors before kill and scope their snapshot to the replacement start")
require('if ! zerotier_moon_ipv4_is_valid "$ip_addr"; then' in creat_moon_body and
        'zerotier_moon_id_is_valid' not in creat_moon_body,
        "Moon creation must consume a validated IPv4 snapshot")
require('if ! zerotier_moon_id_is_valid "$zt_moon_remove_old_id"; then' not in remove_moon_body and
        'case "$zt_moon_remove_old_id" in' in remove_moon_body and
        '"${#zt_moon_remove_old_id}" -ne 10' in remove_moon_body,
        "Moon removal retains defensive validation of the cached identity")
require('if ! "$PROGIDT" initmoon "$zt_moon_create_identity_public" > "$zt_moon_create_json_stage"; then' in creat_moon_body and
        'if ! sed -i ' in creat_moon_body and
        'if `sed -i ' not in creat_moon_body and
        'grep -F' in creat_moon_body and
        'if ! (cd "$zt_moon_create_stage_dir" && "$PROGIDT" genmoon' in creat_moon_body and
        '[ ! -s "$zt_moon_create_moon_stage" ]' in creat_moon_body,
        "Moon creation must check every generation/edit step before publication")
require('ln "$zt_moon_create_moon_file" "$zt_moon_create_moon_backup"' in creat_moon_body and
        'ln "$zt_moon_create_json_file" "$zt_moon_create_json_backup"' in creat_moon_body and
        'if ! mv -fT "$zt_moon_create_moon_stage" "$zt_moon_create_moon_file"; then' in creat_moon_body and
        'if ! mv -fT "$zt_moon_create_json_stage" "$zt_moon_create_json_file"; then' in creat_moon_body and
        'if ! nvram set zerotiermoon_id="$zt_moon_create_id" || ! nvram commit; then' in creat_moon_body,
        "Moon JSON/signature and persistent ID must be published as a checked transaction")
require('ln -fT "$zt_moon_create_moon_backup" "$zt_moon_create_moon_file"' in moon_create_rollback_body and
        'ln -fT "$zt_moon_create_json_backup" "$zt_moon_create_json_file"' in moon_create_rollback_body and
        'nvram set zerotiermoon_id="$zt_moon_create_old_id"' in moon_create_rollback_body,
        "Moon creation rollback must restore both file snapshots and the prior identity")
require('nvram get_checked zerotiermoon_id' not in remove_moon_body and
        'nvram get zerotiermoon_id' not in remove_moon_body and
        'zt_moon_remove_old_id_snapshot' in remove_moon_body and
        '*[!0123456789abcdefABCDEF]*' in remove_moon_body and
        '"${#zt_moon_remove_old_id}" -ne 10' in remove_moon_body and
        'ln "$zt_moon_remove_file" "$zt_moon_remove_file_backup"' in remove_moon_body and
        'ln "$zt_moon_remove_json" "$zt_moon_remove_json_backup"' in remove_moon_body and
        'if ! nvram set zerotiermoon_id="" || ! nvram commit; then' in remove_moon_body and
        'if ! rm -f "$zt_moon_remove_file" "$zt_moon_remove_json"; then' in remove_moon_body and
        remove_moon_body.index('if ! nvram set zerotiermoon_id="" || ! nvram commit; then') <
        remove_moon_body.index('if ! rm -f "$zt_moon_remove_file" "$zt_moon_remove_json"; then'),
        "Moon removal must back up files and persist ID clear before destructive cleanup")
require('ln -fT "$zt_moon_remove_file_backup" "$zt_moon_remove_file"' in moon_remove_rollback_body and
        'ln -fT "$zt_moon_remove_json_backup" "$zt_moon_remove_json"' in moon_remove_rollback_body and
        'nvram set zerotiermoon_id="$zt_moon_remove_old_id"' in moon_remove_rollback_body,
        "Moon removal rollback must restore both files and original NVRAM ID")
require('if ! rm -rf "$zt_moon_remove_stage_dir"; then' in remove_moon_body and
        'rm -rf "$zt_moon_remove_stage_dir" || logger' not in remove_moon_body and
        'Moon清理临时目录删除失败' in remove_moon_body and
        'return 1' in remove_moon_body[remove_moon_body.rfind('if ! rm -rf "$zt_moon_remove_stage_dir"; then'):],
        "Moon removal must propagate final private recovery-directory cleanup failures")
for marker in ("Moon removal reported success after final staging cleanup failed",
               "cleanup failure did not retain the private recovery directory",
               "cleanup failure lost the signed-file recovery snapshot",
               "cleanup failure lost the JSON recovery snapshot"):
    require(marker in test, "Moon removal cleanup regression missing " + marker)
require('TEST_MOON_REMOVE_STAGE_RM_FAIL' in test and
        '"$TEST_CONFIG"/.moon-remove.*' in test,
        "Moon removal cleanup failure must be independently fault injectable")
require('if ! creat_moon; then' in start_instance_body and
        'if ! remove_moon; then' in start_instance_body,
        "Moon setup/removal failures must reach the start result")
moon_manage_position = start_instance_body.index('if [ -n "$enablemoonserv" ]; then')
daemon_launch_position = start_instance_body.index('$PROG $args $config_path 9>&- >/dev/null 2>&1 &')
rules_position = start_instance_body.index('if ! rules; then')
require(moon_manage_position < daemon_launch_position < rules_position,
        "Moon creation/removal must finish before daemon launch or firewall setup")
for marker in ("Moon creation ignored initmoon failure",
               "Moon creation accepted an unsafe endpoint replacement string",
               "Moon creation ignored endpoint-edit failure",
               "Moon creation ignored genmoon failure",
               "Moon creation ignored NVRAM set failure after write",
               "Moon creation ignored JSON publication failure",
               "valid Moon generation failed",
               "successful Moon JSON did not include the configured stable endpoint",
               "successful Moon generation did not publish the signed file",
               "JSON publication rollback retained a staging directory",
               "NVRAM set failure rollback retained a staging directory",
               "NVRAM commit failure rollback retained a staging directory",
               "partial deletion rollback retained a staging directory",
               "Moon removal ignored NVRAM set failure",
               "Moon removal ignored NVRAM commit failure",
               "Moon removal ignored partial file deletion failure",
               "partial deletion failure did not restore the Moon signature",
               "partial deletion failure did not restore the Moon JSON",
               "partial deletion failure did not restore the Moon ID",
               "Moon creation accepted an unreadable address selector",
               "Moon address read failure triggered the WAN-interface fallback",
               "Moon removal accepted an unreadable identity selector",
               "Moon removal accepted an unsafe non-hex identity path",
               "valid Moon identity was not removed",
               "empty Moon ID deleted unrelated Moon JSON"):
    require(marker in test, f"Moon lifecycle regression omits {marker}")

require("ZEROTIER_RULE_DELETE_LIMIT=32" in script and
        'zerotier_rule_delete_count' in delete_rule_body and
        'zerotier_firewall_rule_action -C "$zerotier_rule_table" "$@"' in delete_rule_body and
        'zerotier_firewall_rule_action -D "$zerotier_rule_table" "$@"' in delete_rule_body and
        'case "$zerotier_rule_table" in' in delete_rule_body and
        'iptables -t "$zerotier_firewall_action_table" "$zerotier_firewall_action" "$@"' in rule_action_body and
        'iptables "$zerotier_firewall_action" "$@"' in rule_action_body,
        "firewall deletion must check rule presence, bound duplicates and put the table selector before -C/-D")
require('1) return 0' in delete_rule_body and
        'zerotier_rule_check_status' in delete_rule_body and
        'return 1' in delete_rule_body,
        "only iptables check status 1 may be treated as an absent rule; other failures must propagate")
require('zerotier_create_private_stage_dir "$config_path" firewall-state' in state_save_body and
        'zt_state_tmp="$zt_state_stage_dir/state"' in state_save_body and
        'chmod 600' in state_save_body and
        'mv -fT "$zt_state_tmp" "$zt_state_file"' in state_save_body,
        "firewall retry identity must be atomically published with private permissions")
require('[ -f "$zt_state_file" ] && [ ! -L "$zt_state_file" ]' in state_load_body and
        'zt_state_saved_interface' in state_load_body and
        'zt_state_saved_segment' in state_load_body,
        "firewall retry state must reject symlinks and restore the validated interface/network")

require('zt_state_extra=""' in state_load_body and
        '[ -z "$zt_state_extra" ] || return 1' in state_load_body,
        "strict checkpoint loading must reject unterminated trailing bytes instead of treating read's EOF status as an empty file")


require('[ -f "$zt_state_file" ] && [ ! -L "$zt_state_file" ]' in state_recover_body and
        'IFS= read -r zt_state_saved_interface || return 1' in state_recover_body and
        'IFS= read -r zt_state_saved_segment || return 1' in state_recover_body and
        'IFS= read -r zt_state_extra || return 1' in state_recover_body and
        'zerotier_ipv4_cidr_is_valid "$zt_state_saved_segment"' in state_recover_body and
        'zt_recovery_routes="$(ip route)" || return 1' in state_recover_body and
        'if ($i == "dev" && $(i + 1) == zt_if)' in state_recover_body and
        'dev = $(i + 1)' not in state_recover_body and
        'zt_recovery_routes="$(ip route)" || return 1' in state_recover_body and
        "printf '%s\\n' \"$zt_recovery_routes\"" in state_recover_body and
        '[ "$zt_recovery_route_found" = "0" ] || return 1' in state_recover_body and
        state_recover_body.index('[ "$zt_recovery_route_found" = "0" ] || return 1') <
        state_recover_body.index('zt_firewall_state_checkpoint_loaded=1'),
        "stop-only recovery requires a clean route inventory with no route on the saved interface, complete fields, safe path and canonical tuple")


require('zerotier_ipv4_cidr_is_valid "$ip_segment"' in state_save_body and
        'zerotier_ipv4_cidr_is_valid "$zt_state_saved_segment"' in state_load_body and
        'awk -F/' in segment_body and
        'octet_count != 4' in segment_body and
        'octets[i] + 0 > 255' in segment_body and
        '$2 + 0 > 32' in segment_body and
        'length($2) > 1' in segment_body,
        "firewall checkpoint save/load must validate canonical IPv4 host/CIDR tuples before using iptables source matches")
for marker in ("stop accepted malformed source-NAT checkpoint tuple",
               "malformed checkpoint signalled the daemon",
               "malformed checkpoint changed firewall state",
               "malformed checkpoint was rewritten"):
    require(marker in test, f"firewall checkpoint regression omits {marker}")
require(del_rules_body.count('zerotier_delete_firewall_rule') == 5 and
        'del_rules_status=1' in del_rules_body and
        'return "$del_rules_status"' in del_rules_body,
        "all applicable firewall rules must be attempted and aggregate deletion failures")
require('if ! del_rules; then' in rules_section and
        rules_section.index('if ! del_rules; then') < rules_section.index('zerotier_add_firewall_rule -A INPUT'),
        "new firewall rules must not publish when stale-rule cleanup is unverified")
require('if [ -n "$zt0" ] && ! zerotier_firewall_state_save; then' in stop_body and
        stop_body.index('if [ -n "$zt0" ] && ! zerotier_firewall_state_save; then') < stop_body.index('if ! kill_z; then') <
        stop_body.index('if ! del_rules; then') < stop_body.index('if ! zero_route "del"; then'),
        "stop must persist cleanup identity first and preserve config/routes until checked firewall deletion succeeds")

require('if [ -z "$zt0" ]; then' in stop_body and
        'zt_state_file="$config_path/.firewall-state"' in stop_body and
        'if [ ! -e "$zt_state_file" ] && [ ! -L "$zt_state_file" ]' in stop_body and
        'if ! ip_segment="$(zerotier_kernel_route_segment "$zt0")"; then' in stop_body and
        stop_body.index('zt0="$(zerotier_interface_name)"') <
        stop_body.index('if [ ! -e "$zt_state_file" ] && [ ! -L "$zt_state_file" ]') <
        stop_body.index('if ! kill_z; then'),
        "legacy stop must capture the NAT source segment before signalling and fail closed on unreadable route inventory")
require('ZeroTier接口或防火墙清理检查点' in stop_body and
        stop_body.index('zt0="$zt_state_saved_interface"') <
        stop_body.index('ZeroTier接口或防火墙清理检查点') <
        stop_body.index('if ! zerotier_read_nat_enabled; then') <
        stop_body.index('if ! kill_z; then'),
        "stop must abort before teardown when no live interface or saved firewall tuple identifies legacy rules")
require('无法确定ZeroTier接口或清理检查点' in del_rules_body and
        'return 1' in del_rules_body.split('无法确定ZeroTier接口或清理检查点',1)[1].split('fi',1)[0],
        "direct firewall cleanup must not report success when its target is unknown")
require('stop accepted an unknown firewall cleanup target' in test and
        'unknown firewall target still signalled the daemon' in test and
        'unknown firewall target changed firewall rules' in test and
        'unknown firewall target removed persistent identity' in test and
        'del_rules accepted an unknown firewall cleanup target' in test and
        'unknown firewall target changed route state' in test and
        'del_rules treated an unreadable route inventory as an empty source segment' in test and
        'route dump failure signalled daemon' in test and
        'route dump failure triggered firewall cleanup' in test and
        'route dump failure fabricated firewall checkpoint' in test and
        'TEST_SAVED_STATIC_ROUTE_COUNT="$TEST_STATIC_ROUTE_COUNT"' in test and
        'TEST_STATIC_ROUTE_COUNT="$TEST_SAVED_STATIC_ROUTE_COUNT"' in test and
        'TEST_STATIC_ROUTE_ENABLE="$TEST_SAVED_STATIC_ROUTE_ENABLE"' in test,
        "legacy missing-interface regression must preserve daemon, active rules, routes and identity without leaking fixture state")
checkpoint_load = stop_body.index("if ! zerotier_firewall_state_load; then")
checkpoint_recovery = stop_body.index("if ! zerotier_firewall_state_recover_prefix; then", checkpoint_load)
saved_interface = stop_body.index('zt0="$zt_state_saved_interface"', checkpoint_recovery)
saved_segment = stop_body.index('ip_segment="$zt_state_saved_segment"', saved_interface)
checkpoint_refresh = stop_body.index("zerotier_firewall_state_save", saved_segment)
require(
    checkpoint_load < checkpoint_recovery < saved_interface < saved_segment < checkpoint_refresh <
    stop_body.index("if ! kill_z; then"),
    "a valid or safely recovered checkpoint must remain authoritative and be atomically normalized before daemon signalling",
)

require(
    "live route can change while that older rule remains" in test
    and "stop did not delete the saved NAT source segment" in test
    and "stop deleted the newly observed route instead of the saved firewall source segment" in test,
    "regression must prove stop deletes the exact published NAT tuple when the live route changes",
)
require('if [ -e "$zt_state_file" ] || [ -L "$zt_state_file" ]; then' in del_rules_body and
        'zt0="$zt_state_saved_interface"' in del_rules_body and
        'ip_segment="$zt_state_saved_segment"' in del_rules_body and
        'if [ -z "$ip_segment" ] && [ "$zt_firewall_state_checkpoint_loaded" != 1 ]; then' in del_rules_body and
        'if ! ip_segment="$(zerotier_kernel_route_segment "$zt0")"; then' in del_rules_body and
        'return 1' in del_rules_body and
        'ZeroTier防火墙清理检查点无效' in del_rules_body,
        "firewall cleanup must honor an empty checkpoint, reuse saved segments and fail closed on corrupt state or unreadable legacy route inventory")
require('zt_firewall_state_checkpoint_loaded=1' in state_save_body and
        'zt_firewall_state_checkpoint_loaded=0' in state_load_body and
        'zt_firewall_state_checkpoint_loaded=1' in state_load_body and
        'zt_firewall_state_checkpoint_loaded=0' in state_clear_body,
        "checkpoint authority must be explicit across save, validated load and clear")
require("empty saved source segment is authoritative" in test and
        "empty checkpoint cleanup removed an unrelated source-NAT rule" in test and
        "empty checkpoint cleanup consulted or deleted the source segment from the current route" in test,
        "regression must preserve an unrelated source-NAT rule when a valid checkpoint has no source segment")
require("if grep -E -- '^-t nat -(C|D) POSTROUTING -s 10\\.148\\.18\\.0/24 -j MASQUERADE'" in test,
        "empty-checkpoint cleanup assertion must ignore fixture -A commands and reject only current-route checks/deletes")
require('if ! zerotier_read_nat_enabled; then' in stop_body and
        'if [ "$nat_enable" = "1" ] && [ -z "$ip_segment" ]; then' in stop_body and
        'return 1' in stop_body and
        stop_body.index('if ! zerotier_read_nat_enabled; then') <
        stop_body.index('if [ "$nat_enable" = "1" ] && [ -z "$ip_segment" ]; then') <
        stop_body.index('if ! kill_z; then'),
        "NAT-enabled stop must use the checked NAT selector and validate the cleanup route before daemon termination")
require('if ! kill_z; then' in stop_body and
        stop_body.index('if ! kill_z; then') < stop_body.index('del_rules') <
        stop_body.index('if ! zero_route "del"; then') <
        stop_body.index('rm -rf "$config_path"') and
        'return 1' in stop_body[stop_body.index('if ! zero_route "del"; then'):stop_body.index('rm -rf "$config_path"')],
        "failed daemon or route cleanup must preserve persistent identity/config")
require(not re.search(r'\bkill\s+-9\s+"?\$zerotier_process', script),
        "stale numeric PID must never be force-signalled")
require('pidof zerotier-one' not in kill_body and
        'killall' not in kill_body and
        'killall' not in signal_body,
        "managed ZeroTier stop must not use name-wide process signalling")
for marker in (
    "same-name impostor executable was signalled",
    "executable with mismatched argv[0] was signalled",
    "an independent ZeroTier instance was signalled",
    "stop signalled a same-name process without executable identity",
    "stop signalled a process with incomplete executable identity",
    "newline-containing argv cannot spoof exact ZeroTier process identity",
    "stop signalled with an unavailable procfs root",
    "stop escalated after process identity became UNKNOWN",
    "graceful stop did not signal only the exact daemon PID",
    "force stop did not revalidate and signal the exact PID",
):
    require(marker in test, f"exact-process stop regression omits {marker}")

require("ZT_READY_TIMEOUT=30" in script,
        "interface and kernel-route readiness must have a bounded 30-second deadline")
require("ifconfig | awk '$1 ~ /^zt/" in interface_body,
        "interface discovery must select actual ZeroTier interface names")
require('zt_kernel_routes="$(ip route)" || return 1' in route_segment_body and
        'printf \'%s\\n\' "$zt_kernel_routes" | awk -v zt_if="$1"' in route_segment_body and
        'dev == zt_if && proto == "kernel"' in route_section,
        "kernel route parsing must preserve iproute2 failure status and match exact interface/protocol fields")
require('while :' in interface_wait_body and
        'zerotier_interface_name' in interface_wait_body and
        'sleep 1' in interface_wait_body and
        '"$zerotier_wait" -ge "$ZT_READY_TIMEOUT"' in interface_wait_body,
        "interface readiness wait must be bounded and re-check at the deadline")
require('while :' in route_wait_body and
        'zerotier_kernel_route_segment "$1"' in route_wait_body and
        'sleep 1' in route_wait_body and
        '"$zerotier_wait" -ge "$ZT_READY_TIMEOUT"' in route_wait_body,
        "kernel-route readiness wait must be bounded and re-check at the deadline")
require('zerotier_wait_interface' in rules_section and
        'zerotier_wait_route "$zt0"' in rules_section and
        rules_section.index('zerotier_wait_route "$zt0"') < rules_section.index('del_rules') <
        rules_section.index('zerotier_add_firewall_rule -A INPUT'),
        "firewall rules must be published only after interface and required route readiness")
require('if iptables "$@"; then' in firewall_helper_body and
        'del_rules' in firewall_helper_body and
        'return 1' in firewall_helper_body,
        "a failed firewall append must trigger rollback and a nonzero result")
for required_rule in (
    'zerotier_add_firewall_rule -A INPUT -i "$zt0" -j ACCEPT',
    'zerotier_add_firewall_rule -A FORWARD -i "$zt0" -o "$zt0" -j ACCEPT',
    'zerotier_add_firewall_rule -A FORWARD -i "$zt0" -j ACCEPT',
    'zerotier_add_firewall_rule -t nat -A POSTROUTING -o "$zt0" -j MASQUERADE',
    'zerotier_add_firewall_rule -t nat -A POSTROUTING -s "$ip_segment" -j MASQUERADE',
):
    require(required_rule in rules_section,
            "every required INPUT/FORWARD/NAT append must use the checked firewall publisher")
require(rules_section.count('zerotier_add_firewall_rule') == 5,
        "the full three-filter/two-NAT firewall ruleset must use checked appends")
require('if ! zerotier_read_nat_enabled; then' in rules_section and
        '[ "$nat_enable" = "1" ]' in rules_section and
        'case "$nat_enable" in' in nat_settings_body,
        "NAT configuration must use the checked selector helper and a quoted policy comparison")
cleanup_branch = start_instance_body.index('if ! kill_z; then')
cleanup_failure_return = start_instance_body.index('return 1', cleanup_branch)
require('if ! rules; then' in start_instance_body and
        start_instance_body.index('if ! rules; then') < cleanup_branch < cleanup_failure_return,
        "daemon startup must fail and attempt cleanup when interface/route readiness times out")
require('if ! zero_route "add"; then' in rules_section and
        'del_rules' in rules_section and
        'zero_route "rollback"' in rules_section,
        "a failed static-route add must roll back the published firewall/route state")
require("grep -cE '(^-D |^-t nat -D )'" in test,
        "firewall regression must count both filter and table-qualified NAT deletes")
require('running-only' in test and
        'firewall cleanup lost the interface after daemon exit' in test and
        'static route cleanup lost the saved interface after daemon exit' in test and
        'daemon-only)' in test and
        'firewall cleanup lost the pre-stop NAT source segment' in test and
        'stop accepted iptables deletion failure' in test and
        'firewall deletion failure did not persist retry state' in test and
        'stop could not retry firewall cleanup from saved state after daemon exit' in test and
        'retry did not check the saved NAT source segment' in test and
        '"-t nat -C POSTROUTING -s 10.147.17.0/24 -j MASQUERADE"' in test and
        'stop accepted NAT-enabled shutdown without a connected route segment' in test,
        "stop regression must model disappearance of both the interface and kernel NAT source route")
missing_nat_route_case = test.split("# Missing NAT route is bounded", 1)[1].split("# Malformed NVRAM NAT state", 1)[0]
require("TEST_NAT_ENABLE=1" in missing_nat_route_case,
        "missing-kernel-route regression must explicitly enable NAT before expecting route readiness to fail")
require('if ! ip route add "$zero_ip" via "$zero_route" dev "$zt0"; then' in static_route_body and
        'return 1' in static_route_body and
        '静态路由安装失败' in static_route_body,
        "static-route add errors must propagate instead of being discarded")

require('zerotier_static_route_state_save' in static_route_body and
        'zerotier_static_route_state_load' in static_route_body and
        'zerotier_static_route_state_clear' in static_route_body and
        'ip route add "$zero_ip" via "$zero_route" dev "$zt0"' in static_route_body and
        'ip route show "$zero_ip"' in static_route_body and
        'ip route del "$zero_ip" via "$zero_route" dev "$zt0"' in static_route_body,
        "static-route add/delete must share a persisted exact-tuple manifest")
require('zt_route_add_confirmed_tuple="$zero_ip $zero_route"' in static_route_body and
        'if [ "$1" = "rollback" ] &&' in static_route_body and
        '[ "${zt_route_add_confirmed_tuple:-}" = "$zero_ip $zero_route" ]' in static_route_body and
        'zerotier_static_route_state_mark_owned "$zero_ip" "$zero_route"' in static_route_body and
        'zt_route_record_state=A' in static_route_body,
        "same-process rollback must durably promote only the exact route whose add just succeeded")
require('ZT_ROUTE_STATE_MV_CALLS' in test and
        'same-invocation rollback leaked a route after ownership promotion failed' in test and
        'same-invocation rollback retained a resolved ownership manifest' in test and
        'failed rollback did not preserve a durable owned-route record' in test and
        'later cleanup could not retry a durably owned route' in test,
        "ownership-promotion and deletion failures must preserve retryable route ownership")
require('nvram get_checked zero_staticnum_x' in route_state_save_body and
        'zerotier_static_route_read_snapshot "$zt_route_j"' in route_state_save_body and
        'zt_route_snapshot_mode="$1"' in route_state_save_body and
        'ip route show "$zt_route_ip"' in route_state_save_body and
        'zero_route_entry_matches "$zt_route_ip" "$zt_route_gateway" "$zt0"' in route_state_save_body and
        'continue' in route_state_save_body and
        'chmod 600 "$zt_route_state_tmp"' in route_state_save_body and
        'mv -fT "$zt_route_state_tmp" "$zt_route_state_file"' in route_state_save_body and
        'mv -fT "$zt_route_state_tmp" "$zt_route_state_file"' in route_state_owned_body and
        'mv -fT "$zt_route_state_tmp" "$zt_route_state_file"' in route_state_pending_body,
        "route manifest must be checked, private and atomically published before route additions")
require('zerotier_static_route_tuple_is_valid "$zt_route_saved_ip" "$zt_route_saved_gateway"' in route_state_load_body and
        'zt_route_saved_interface' in route_state_load_body and
        'zt_route_saved_count' in route_state_load_body and
        'A non-empty final fragment is an incomplete manifest record' in route_state_load_body,
        "route manifest loading must validate interface, tuples, size and complete records")
require('zerotier_static_route_state_load' in stop_body and
        'if [ "$zt_route_state_present" != 1 ]' in stop_body and
        'zerotier_preflight_static_routes' in stop_body,
        "stop must use the applied route snapshot instead of mutable NVRAM when available")
require('zerotier_static_route_state_load' in route_replay_body and
        'if [ "$zt_route_state_present" = 1 ]' in route_replay_body and
        'zero_route "del"' in route_replay_body,
        "startup replay must clean a saved route manifest, including route-only recovery state")
require('static-route cleanup used changed NVRAM instead of the applied tuple snapshot' in test and
        'static-route cleanup accepted an unterminated manifest record' in test and
        'replacement daemon started before stale static-route checkpoint was cleared' in test,
        "route snapshot regression must cover configuration drift, corruption and restart ordering")

require('ip route show "$zero_ip"' in static_route_body and
        'ip route del "$zero_ip" via "$zero_route" dev "$zt0"' in static_route_body and
        'route_match_status' in static_route_body and
        '静态路由删除失败' in static_route_body and
        '静态路由删除后仍然存在' in static_route_body,
        "static-route cleanup must inspect the exact tuple, propagate delete failure and verify absence")
require('function route_destination_key(value, slash)' in route_match_body and
        'route_destination_key($1) == route_destination_key(destination)' in route_match_body and
        'return value "/32"' in route_match_body and
        'substr(value, slash + 1) == "32"' in route_match_body and
        'destination_found = 1' in route_match_body and
        'route_hop_count++' in route_match_body and
        'if ($i == "nexthop")' in route_match_body and
        'if (route_hop_count > 0)' in route_match_body and
        'nexthop dev IFACE' in route_match_body and
        'if (route_hop_count > 1)' in route_match_body and
        'multipath_found = 1' in route_match_body and
        'if (multipath_found)' in route_match_body and
        'hop_gateway == gateway && hop_interface == interface' in route_match_body and
        'if (destination_found)' in route_match_body and
        'exit 2' in route_match_body,
        "static-route matching must normalize host routes and reject multipath aliases that Linux 4.4 cannot partially delete")
require('TEST_ROUTE_SHOW_OUTPUT' in test and
        'stop accepted a conflicting route to the configured destination' in test and
        'stop accepted and deleted a multipath route containing a configured first nexthop' in test and
        'stop accepted a multipath route with a configured gateway and an on-link second nexthop' in test and
        'stop accepted a multipath route with an on-link first nexthop and configured later gateway' in test and
        'stop accepted a multipath route containing a configured later nexthop' in test and
        'stop failed to match a /32 route displayed without its prefix' in test,
        "static-route regressions must reject first- and later-hop multipath aliases while preserving /32 display handling")

require('if ! ip_segment="$(zerotier_kernel_route_segment "$zt0")"; then' in cleanup_section and
        'zerotier_kernel_route_segment "$zt0"' in cleanup_section,
        "legacy firewall cleanup must reject an unreadable route inventory before changing firewall rules")

require('$(ROMFSINST) -p +x $(THISDIR)/zerotier.sh /usr/bin/zerotier.sh' in makefile,
        "ROMFS must install the exercised ZeroTier launcher")
start = function_body(services, "int start_zerotier(void)")
start_compact = "".join(start.split())
services_compact = "".join(services.split())
require('#ifdefined(APP_SCUT)||defined(APP_MENTOHUST)||defined(APP_SHADOWSOCKS)||defined(APP_TTYD)||defined(APP_ZEROTIER)||defined(APP_ALDRIVER)' in services_compact and
        'services_eval_script_action_status("ZeroTier","/usr/bin/zerotier.sh","stop")' in services_compact and
        'service_nvram_match_status("zerotier_enable","1",0,&zerotier_enabled);' in start_compact and
        'if(config_status!=0)returnconfig_status;' in start_compact and
        'if(!zerotier_enabled)return0;' in start_compact and
        'returnservices_eval_script_action_status("ZeroTier","/usr/bin/zerotier.sh","start");' in start_compact and
        'int start_zerotier(void);' in rc_header and
        'nvram_match("zerotier_enable", "1")' not in start,
        "RC ZeroTier start wrapper must propagate checked enable-read and launch statuses and preserve exact disabled mode")
stop = function_body(services, "int stop_zerotier(void)")
stop_compact = "".join(stop.split())
require('returnservices_eval_script_action_status("ZeroTier","/usr/bin/zerotier.sh","stop");' in stop_compact and
        'int stop_zerotier(void);' in rc_header,
        "RC ZeroTier stop wrapper must propagate launcher status")
restart_start = services.rfind("int restart_zerotier(void)")
require(restart_start >= 0, "missing checked ZeroTier restart wrapper")
restart = function_body(services[restart_start:], "int restart_zerotier(void)")
restart_compact = "".join(restart.split())
def shell_function_body(source, signature):
    start = source.find(signature)
    require(start >= 0, f"missing shell function {signature}")
    opening = source.find("{", start + len(signature))
    require(opening >= 0, f"missing shell function body {signature}")
    line_end = source.find(chr(10), opening)
    closing = source.find(chr(10) + "}" + chr(10), line_end)
    require(line_end >= 0 and closing >= 0,
            f"unterminated shell function {signature}")
    return source[line_end + 1:closing]


lock_prepare = shell_function_body(script, "zerotier_lifecycle_lock_prepare()")
lock_execute = shell_function_body(script, "zerotier_lifecycle_lock_execute()")
lock_run = shell_function_body(script, "zerotier_lifecycle_lock_run()")
locked_action = shell_function_body(script, "zerotier_lifecycle_locked_action()")
read_enable = shell_function_body(script, "zerotier_read_enable_state()")
start_instance = shell_function_body(script, "start_instance()")
require("CONFIG_FLOCK=y" in busybox_config and "CONFIG_STAT=y" in busybox_config and
        "CONFIG_FEATURE_STAT_FORMAT=y" in busybox_config and
        "CONFIG_READLINK=y" in busybox_config,
        "the target BusyBox build must include formatted stat/hexdump/readlink and retain fail-closed lifecycle locking")
require("ZT_LIFECYCLE_LOCK_FILE=${ZT_LIFECYCLE_LOCK_FILE:-/var/lock/zerotier/lifecycle.lock}" in script,
        "ZeroTier must use its PID1-provisioned private /var/lock namespace")
require("zt_lock_parent_dir" in lock_prepare and
        'stat -c \'%u %a\' "$zt_lock_parent_dir"' in lock_prepare and
        '[ "$2" != 1777 ]' in lock_prepare and
        'stat -c \'%u %a\' "$zt_lock_dir"' in lock_prepare and
        '[ "$2" != 700 ]' in lock_prepare and
        '(umask 077; set -C; : > "$zt_lock_file")' in lock_prepare and
        'stat -c \'%u %a %h\' "$zt_lock_file"' in lock_prepare and
        '[ "$3" != 1 ]' in lock_prepare and
        '[ -L "$zt_lock_file" ]' in lock_prepare,
        "lock preparation must require a sticky shared parent, private child and exclusive single-link lock inode")
lock_parent_line = 'required_dir 1777 /var/lock || exit 1'
lock_dir_line = 'required_dir 700 /var/lock/zerotier || exit 1'
mdev_line = 'mdev -s || exit 1'
require(lock_parent_line in dev_init and lock_dir_line in dev_init and mdev_line in dev_init and
        dev_init.index(lock_parent_line) < dev_init.index(lock_dir_line) < dev_init.index(mdev_line),
        "PID1 must reserve ZeroTier's private lifecycle lock namespace below sticky /var/lock before mdev")
require("zerotier_lock_dir_line" in dev_init_test and
        '"$zerotier_lock_dir_line" -lt "$mdev_scan_line"' in dev_init_test and
        '"-p /var/lock/zerotier"' in dev_init_test and
        '"700 /var/lock/zerotier"' in dev_init_test and
        '"$mkdir_calls" -eq 9' in dev_init_test and
        '"$chmod_calls" -eq 7' in dev_init_test,
        "dev_init regression must verify ZeroTier lock-directory creation and pre-coldplug ordering")
require("name: Check and run PID1 pre-coldplug ZeroTier lock namespace regression" in workflow and
        'sh trunk/user/scripts/tests/dev_init_boot_policy.sh' in workflow,
        "ZeroTier workflow must execute PID1 lock namespace regression")
require('( : <&9 )' in lock_execute and 'flock -n 9' in lock_execute and
        'exec 9>&-' in lock_execute and 'return "$zt_action_status"' in lock_execute and
        'Timed out waiting for ZeroTier lifecycle lock' in lock_execute,
        "lock execution must reserve FD 9, fail closed on flock errors and preserve action status")
require('9>&-' in start_instance,
        "the background ZeroTier daemon must close the inherited lifecycle lock descriptor")
require('nvram get_checked zerotier_enable' in read_enable and
        "''|0|1" in read_enable and 'return 22' in read_enable,
        "restart must validate the checked enable selector before changing service state")
prepare_start = shell_function_body(script, "zerotier_prepare_start_config()")
launch_prepared = shell_function_body(script, "zerotier_launch_prepared()")
start = shell_function_body(script, "start_zero()")
require("zerotier_load_start_settings" in prepare_start and
        "zerotier_preflight_moon_settings" in prepare_start and
        "zerotier_read_nat_enabled" in prepare_start and
        "zerotier_preflight_static_routes" in prepare_start and
        "zerotier_static_route_state_preflight_cleanup" in prepare_start and
        start.index("zerotier_prepare_start_config") < start.index("zerotier_launch_prepared") and
        "kill_z" in launch_prepared and "zerotier_replay_firewall_state" in launch_prepared,
        "ZeroTier start must separate complete non-destructive config preflight from launch side effects")
restart_branch = locked_action.split("restart)", 1)[1].split(";;", 1)[0]
restart_order = [restart_branch.find(token) for token in
                 ("zerotier_read_enable_state", 'if [ "$zt_enable_value" = 1 ]; then',
                  "zerotier_prepare_start_config", "stop_zero", "zerotier_launch_prepared")]
require(all(position >= 0 for position in restart_order) and restart_order == sorted(restart_order) and
        '[ "$zt_enable_value" = 1 ] || return 0' in restart_branch,
        "restart must preflight enabled replacement settings before stop, then launch only after successful stop")
require("restart with invalid selector" in test and
        'TEST_ZEROTIER_ENABLE_STATE=1' in test and
        "read\\nprepare\\nstop\\nlaunch" in test,
        "ZeroTier regression must prove failed replacement preflight preserves a live daemon and restart phase order")
dispatcher = script[script.rfind('case "${1:-}" in'):]
require('start|stop|restart)' in dispatcher and
        'zerotier_lifecycle_lock_run "$1" 10' in dispatcher and
        'zerotier_lifecycle_lock_prepare "$zt_lock_file"' in lock_run and
        'zerotier_lifecycle_lock_execute "$zt_lock_file" "$zt_wait_seconds"' in lock_run,
        "all public ZeroTier start/stop/restart commands must use the shared operation-wide lock")
for token in ("zt-lock-hardlink", "zt-lock-symlink", "zt-fd9-held",
              "shared-dir squatting", "reject non-sticky shared parent",
              "reject permissive private child", "reject pre-created private namespace file",
              "reject symlinked private child",
              "ZeroTier lifecycle lock validation, concurrency or status regression",
              "ZeroTier restart selector, ordering or failure propagation regression"):
    require(token in test, f"missing ZeroTier lock/restart regression: {token}")

require('returnservices_eval_script_action_status("ZeroTier","/usr/bin/zerotier.sh","restart");' in restart_compact and
        'stop_zerotier();' not in restart_compact and
        'start_zerotier();' not in restart_compact,
        "RC ZeroTier restart must enter the shell's single locked transaction")
require('int restart_zerotier(void);' in rc_header and
        'action_result = rc_notify_merge_action_result(action_result, restart_zerotier());' in rc,
        "RC ZeroTier restart status must reach the notification result")
stop_services = function_body(services, "static int\nstop_services_internal(int stopall, int stop_usb_printer)")
require('RECORD_SERVICE_STOP(&stop_status, &stop_errno, "ZeroTier", stop_zerotier())' in stop_services,
        "stop_services must aggregate ZeroTier stop status")
require("errno = stop_errno;" in stop_services,
        "stop_services must restore the first stop errno")

for token in ['graceful', '-9-exits', 'stuck', 'start_zero', 'stop_zero',
              'identity.secret', 'same-name impostor executable was signalled',
              'unavailable procfs root', 'exact daemon PID', 'five one-second polls',
              'sleep failure after TERM',
              'interface readiness', 'kernel route', 'single-space',
              'configured static route add failed', 'zero_route:add',
              'failed static route deletion', 'unreadable static route inventory',
              'route that remained after a successful delete command']:
    require(token in test, f"regression coverage missing {token}")
require('grep -Fqx -- "-t nat -D POSTROUTING -o ztunit -j MASQUERADE" "$TEST_IPTABLES_LOG"' in test,
        "NAT append rollback must assert the table-qualified deletion command")
require("grep -cE '(^| )-A '" in test,
        "static-route rollback regression must count filter and NAT appends whose -A token occurs at different columns")

paths = [
    '.github/workflows/zerotier-lifecycle.yml',
    'scripts/check_zerotier_lifecycle.py',
    'trunk/user/zerotier/zerotier.sh',
    'trunk/user/zerotier/tests/zerotier_lifecycle.sh',
    'trunk/user/scripts/files/sbin/dev_init.sh',
    'trunk/user/scripts/tests/dev_init_boot_policy.sh',
    'trunk/user/zerotier/Makefile',
    'trunk/user/rc/src/services.c',
    'trunk/user/rc/src/rc.h',
    'trunk/user/rc/src/rc.c',
    'trunk/configs/boards/busybox.config',
    'trunk/user/busybox/busybox-1.24.x/coreutils/mv.c',
    'trunk/user/busybox/busybox-1.24.x/coreutils/ln.c',
    'trunk/user/busybox/busybox-1.24.x/util-linux/flock.c',
]
push = workflow.split('  push:', 1)[1].split('  pull_request:', 1)[0]
pull = workflow.split('  pull_request:', 1)[1].split('permissions:', 1)[0]
for path in paths:
    token = f'      - "{path}"'
    require(push.count(token) == 1 and pull.count(token) == 1,
            f"{path} must appear exactly once in push and pull_request path filters")


require('mv -f "' not in script and 'ln -f "' not in script,
        "all ZeroTier staged-file publications and rollback hard links must use direct-target -T mode")
require('mv -fT "$zt_planet_tmp" "$zt_planet_target"' in planet_body and
        'mv -fT "$zt_planet_stage" "$zt_planet_target"' in planet_import_body and
        'mv -fT "$zt_planet_original_source" "$zt_planet_consume_file"' in planet_import_body and
        'mv -nT "$zt_planet_consume_file" "$zt_planet_original_source"' in planet_import_body and
        'zerotier_cleanup_private_stage_file "$zt_planet_consume_file" "$zt_planet_consume_dir"' in planet_import_body and
        'if ! rm -f "$zt_planet_source"' not in planet_import_body and
        'planet-upload-consume-race' in test and
        'replacement at consume boundary' in test and
        'mv -fT "$zt_state_tmp" "$zt_state_file"' in state_save_body and
        'mv -fT "$zt_route_state_tmp" "$zt_route_state_file"' in route_state_owned_body and
        'mv -fT "$zt_route_state_tmp" "$zt_route_state_file"' in route_state_pending_body,
        "planet upload consumption must quarantine and revalidate the renamed leaf, never unlink a pathname after a check")

print("ZeroTier bounded lifecycle, persistent-config and RC integration contracts: PASS")
