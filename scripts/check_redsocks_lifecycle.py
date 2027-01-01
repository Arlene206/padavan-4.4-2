#!/usr/bin/env python3
"""Source and regression contracts for Redsocks process lifecycle."""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "trunk/user/redsocks/redsocks.sh"
TEST = ROOT / "scripts/tests/redsocks_lifecycle.sh"
RESTART_TEST = ROOT / "trunk/user/redsocks/tests/redsocks_restart_preflight.sh"
WORKFLOW = ROOT / ".github/workflows/redsocks-lifecycle.yml"
source = SOURCE.read_text()
test = TEST.read_text()
restart_test = RESTART_TEST.read_text()
workflow = WORKFLOW.read_text()

def require(condition, message):
    if not condition:
        raise SystemExit(f"Redsocks lifecycle contract: FAIL: {message}")

def body(signature):
    match = re.search(rf"(?m)^{re.escape(signature)}\s*\{{(.*?)^\}}", source, re.S)
    require(match is not None, f"missing {signature}")
    return match.group(1)

state = body("redsocks_process_state()")
procfs_state = body("redsocks_procfs_state()")
validate_candidates = body("redsocks_validate_candidates()")
marker_parent = body("redsocks_set_marker_parent_validate()")
marker_validate = body("redsocks_set_marker_validate()")
marker_ensure = body("redsocks_set_marker_ensure()")
stat_identity = body("redsocks_read_stat_identity()")
identity = body("redsocks_read_identity()")
signal_snapshot = body("redsocks_signal_snapshot()")
wait = body("redsocks_wait_stopped()")
wait_start = body("redsocks_wait_started()")
start_rollback = body("redsocks_start_rollback()")
start_verify = body("redsocks_start_and_verify()")
start_offset = source.index("func_start(){")
clean_match = re.search(r"(?m)^func_clean\(\)\s*\{", source[start_offset:])
require(clean_match is not None, "missing func_clean() after func_start")
start_end_offset = start_offset + clean_match.start()
start = source[start_offset:start_end_offset]
stop = body("func_stop()")
require('pidof "$BINARY_NAME"' in state and 'redsocks_pid_status' in state and
        'redsocks_read_identity "$pid"' in state and 'redsocks_identity_start' in state and
        'return 2' in state and 'return 0' in state and 'return 1' in procfs_state,
        "process inventory must validate target executable and preserve PID/start-time identities and delegate ABSENT to procfs")
require('redsocks_procfs_state' in state and
        'return $?' in state and
        'ls -1 "$RED_SOCKS_PROC_ROOT"' in procfs_state and
        'redsocks_read_stat_identity "$pid"' in procfs_state and
        'redsocks_read_identity "$pid"' in procfs_state and
        'numeric_found' in procfs_state and
        'postscan_output' in procfs_state,
        "pidof status 1 must be resolved through a complete, identity-checked procfs inventory before ABSENT")
require('redsocks_validate_candidates' in state and
        'redsocks_validate_candidates' in procfs_state and
        'candidate_ids+=("$pid:$candidate_start")' in procfs_state and
        'candidate_ids+=("$pid:$candidate_start")' in state and
        'redsocks_read_identity "$pid"' in validate_candidates and
        '[ "$redsocks_identity_start_time" = "$saved_start" ]' in validate_candidates and
        'redsocks_pids=()' in validate_candidates and
        'redsocks_identity_start=()' in validate_candidates and
        'redsocks_pids=( "${verified_pids[@]}" )' in validate_candidates,
        "both pidof and procfs paths must publish only complete post-scan PID/start-time revalidation")

require(re.search(r"(?m)^[ \t]*command[ \t]+-v(?:[ \t]|$)", source) is None and
        "TEST_COMMAND_CALLS" in test and
        "command builtin" in test,
        "Redsocks procfs and marker validation must not depend on optional ash CONFIG_ASH_CMDCMD")
require('[ ! -L "$marker_parent" ]' in marker_parent and
        'stat -c \'%u %a\'' in marker_parent and
        '[ "$mode" = 1777 ]' in marker_parent and
        '[ -f "$LOCK" ] && [ ! -L "$LOCK" ]' in marker_validate and
        '[ -O "$LOCK" ]' in marker_validate and
        "stat -c '%u %h %a'" in marker_validate and
        '[ "$links" = 1 ]' in marker_validate and
        'chmod 600 "$LOCK"' in marker_validate and
        'umask 077' in marker_ensure and 'set -C' in marker_ensure and
        ': > "$LOCK"' in marker_ensure and 'redsocks_set_marker_validate' in marker_ensure,
        "Redsocks set marker must be in a trusted sticky parent and be caller-owned, single-link, mode 0600 and exclusively created")
require('stat_fields[19]' in stat_identity and
        "''|*[!0-9]*) return 2 ;;" in stat_identity and
        '*[1-9]*) ;;' in stat_identity and
        'readlink -f "$BINARY_PATH"' in identity and
        identity.count('readlink "$RED_SOCKS_PROC_ROOT/$pid/exe"') == 2 and
        identity.count('redsocks_read_stat_identity "$pid"') == 3 and
        identity.index('final_exe=$(readlink "$RED_SOCKS_PROC_ROOT/$pid/exe"') <
            identity.rindex('redsocks_read_stat_identity "$pid"') and
        '[ "$actual_exe" = "$expected_exe (deleted)" ] || return 2' in identity and
        '[ "$final_exe" = "$actual_exe" ] || return 2' in identity and
        re.search(r"(?m)^\s*local\b[^\n]*\bfinal_exe\b", identity) and
        'redsocks_stat_start_time' in identity and 'return 2' in identity,
        "process identity must revalidate executable across execve and bracket its final read with a third stat generation check")
require('redsocks_target_start[$pid]' in signal_snapshot and
        'kill "-$requested_signal" "$pid"' in signal_snapshot and 'killall' not in signal_snapshot,
        "signals must target only the original PID/start-time snapshot, never a process name")
require('while [ "$redsocks_wait" -lt 5 ]; do' in wait and
        'redsocks_process_state' in wait and 'sleep 1 || return 2' in wait,
        "stop wait must use bounded tri-state polling and preserve sleep errors")
require('while [ "$redsocks_wait" -lt 5 ]; do' in wait_start and
        'redsocks_process_state' in wait_start and 'sleep 1 || return 2' in wait_start and
        'return 1' in wait_start,
        "detached startup must use bounded tri-state RUNNING confirmation")
require('func_redsocks' in start_verify and 'redsocks_launch_status' in start_verify and
        'return "$redsocks_launch_status"' in start_verify and
        'redsocks_wait_started' in start_verify and
        'startup timed out' in start_verify and 'startup state is UNKNOWN' in start_verify and
        'redsocks_start_rollback 1' in start_verify and
        'redsocks_start_rollback 2' in start_verify,
        "startup must preserve launcher errors and roll back timeout/UNKNOWN readiness failures")
require('redsocks_start_rollback "$redsocks_launch_status"' in start_verify and
        start_verify.index('launch failed (status=$redsocks_launch_status)') <
        start_verify.index('redsocks_start_rollback "$redsocks_launch_status"') <
        start_verify.index('return "$redsocks_launch_status"'),
        "a nonzero daemonizer exit must roll back detached children and preserve its exact status")

require('if func_stop; then' in start_rollback and
        'while [ "$attempt" -lt 3 ]; do' in start_rollback and
        'sleep 1' in start_rollback and
        'redsocks_process_state' in start_rollback and
        'grace_unknown' in start_rollback and
        'startup rollback confirmed daemon absence after grace window' in start_rollback and
        'startup rollback incomplete' in start_rollback and
        'return "$primary_status"' in start_rollback,
        "failed-start cleanup must use identity-safe bounded probes, stop late children, keep UNKNOWN sticky, and preserve the primary error")
require(start.count('redsocks_start_and_verify') == 2 and
        'func_redsocks' not in start and
        (start.count('logger -t $BINARY_NAME "STARTED."') +
         start.count('logger -t "$BINARY_NAME" "STARTED."')) == 1,
        "both configuration paths must verify detached readiness before STARTED")
require('redsocks_signal_snapshot TERM' in stop and
        'redsocks_signal_snapshot KILL' in stop and
        stop.index('redsocks_signal_snapshot TERM') < stop.index('redsocks_wait_stopped') <
        stop.index('redsocks_signal_snapshot KILL') < stop.rindex('redsocks_wait_stopped'),
        "identity-bound TERM, bounded wait, revalidation, KILL and final absence verification must be ordered")
require('TERM postcondition unknown; refusing KILL escalation' in stop and
        'daemon identity changed before KILL; refusing escalation' in stop and
        'return 1' in stop,
        "UNKNOWN or changed process identity must block destructive escalation and propagate stop failure")
start_offset = source.index("func_start(){")
start_gate_offset = source.index("if ! func_stop; then", start_offset)
start_launch_offset = source.index("redsocks_start_and_verify", start_offset)
require('redsocks_process_state' in start and
        'if ! func_stop; then' in start and
        start_gate_offset < start_launch_offset,
        "start must refuse duplicate launch when existing daemon stop fails")
restart = body("func_restart()")
require('if [ ! -f "$REDSOCKS_CONF" ] && [ -z "$ARG2" ] && [ -z "$ARG3" ]; then' in restart and
        restart.rstrip().endswith("func_start") and
        'if ! func_stop; then' in start and
        start.index('if ! func_stop; then') < start.index('redsocks_start_and_verify'),
        "restart must reject an unconfigured teardown and otherwise enter the stop-gated start transaction")
require('func_save' in start and
        'if func_save; then' in start and
        'redsocks_save_status=$?' in start and
        'return "$redsocks_save_status"' in start and
        start.index('if func_save; then') < start.index('CONFIG FILE SAVED.') <
        start.index('redsocks_start_and_verify'),
        "generated config must propagate persistent-storage save failures and abort before daemon launch")
port_normalize = body("redsocks_port_normalize()")
require('[[ "$port" =~ ^[0-9]{1,5}$ ]]' in port_normalize and
        'numeric=$((10#$port))' in port_normalize and
        '[ "$numeric" -ge 1 ] && [ "$numeric" -le 65535 ]' in port_normalize,
        "SOCKS5 port must be a decimal value in 1..65535 and normalized before config emission")
binary_gate = 'if [ ! -f "$BINARY_PATH" ] || [ ! -x "$BINARY_PATH" ]; then'
require(start.index('if [ ! -f "$REDSOCKS_CONF" ]') <
        start.index(binary_gate) <
        start.index("if redsocks_process_state"),
        "replacement executable must be verified before stopping an existing daemon")
require('BINARY_PATH="$TEST_TMP/missing/redsocks"' in restart_test and
        'BINARY_PATH="$TEST_TMP/non-executable/redsocks"' in restart_test and
        'missing executable stopped or relaunched the live daemon' in restart_test and
        'non-executable binary stopped or relaunched the live daemon' in restart_test,
        "restart preflight regression must prove missing and non-executable binaries preserve the active daemon")
require(start.index('if [ ! -f "$REDSOCKS_CONF" ]') <
        start.index('redsocks_ipv4_valid "$SOCKS5_IP"') <
        start.index("if redsocks_process_state") and
        'SOCKS5_PORT=$(redsocks_port_normalize "$ARG3")' in start and
        'CONFIG FILE NOT FOUND' in start,
        "config endpoint preflight must run before stopping an existing daemon and preserve no-config no-op")
config_paths = body("redsocks_config_paths_validate()")
require('[ ! -L "$config_parent" ]' in config_paths and
        '[ -L "$REDSOCKS_DIR" ]' in config_paths and
        '[ -L "$REDSOCKS_CONF" ]' in config_paths and
        '[ "$REDSOCKS_CONF" = "$REDSOCKS_DIR/$BINARY_NAME.conf" ]' in config_paths,
        "Redsocks config directory and target must be real expected paths, not symlinks")
require('redsocks_config_paths_validate' in start and
        start.index('redsocks_config_paths_validate') < start.index('if redsocks_process_state') and
        'mkdir -m 700 "$REDSOCKS_DIR"' in start and
        'Redsocks config path changed during directory preparation' in start and
        'chmod 700 "$REDSOCKS_DIR"' in start and
        start.index('chmod 700 "$REDSOCKS_DIR"') < start.index('if redsocks_process_state'),
        "config path and directory creation must be validated before stopping a daemon")
require('local redsocks_config_tmp_dir="" redsocks_config_tmp="" redsocks_config_status' in start and
        'redsocks_config_tmp_dir="$REDSOCKS_DIR/.${BINARY_NAME}.conf.$$"' in start and
        'mkdir -m 700 "$redsocks_config_tmp_dir"' in start and
        'cat > "$redsocks_config_tmp" <<EOF' in start and
        'ln "$redsocks_config_tmp" "$REDSOCKS_CONF"' in start and
        'cat > "$REDSOCKS_CONF"' not in start and
        start.index('mkdir -m 700 "$redsocks_config_tmp_dir"') < start.index('if redsocks_process_state') and
        start.index('ln "$redsocks_config_tmp" "$REDSOCKS_CONF"') < start.index('func_save'),
        "generated Redsocks config must use an exclusively-created private staging directory and no-follow publication")
require('if [ "${RED_SOCKS_TEST_MODE:-0}" != 1 ]; then' in source and
        'case "$ARG1" in' in source,
        "test mode must skip only the CLI dispatcher while preserving production function definitions")
for marker in ("non-sticky Redsocks marker parent", "dangling Redsocks set-marker symlink", "hard-linked Redsocks set-marker", "Redsocks set marker is exclusively created", "unsafe Redsocks set marker is rejected before firewall cleanup", "UNKNOWN inventory", "pidof false-negative", "procfs root", "UNKNOWN after TERM", "sleep failure",
               "force stop signal sequence incorrect", "stuck daemon was reported stopped",
               "replacement daemon launched after failed stop",
               "delayed detached child", "ABSENT startup timeout",
               "Redsocks late detached child is stopped without masking readiness timeout",
               "Redsocks grace window stops a child appearing after the first ABSENT rollback scan",
               "Redsocks nonzero daemonizer status preserves the error and cleans up a late detached child",
               "UNKNOWN startup inventory", "startup sleep failure",
               "launcher status was changed", "generated-config detached startup",
               "PID reuse between TERM and KILL", "same-comm foreign executable",
               "Redsocks accepts exact configured executable path after unlink for safe stop",
               "Redsocks revalidates executable path after start-time check to reject execve races",
               "Redsocks zero process start-time fails closed without signalling",
               "Redsocks malformed start_time fails closed without signalling",
               "Redsocks full-scan identity revalidation rejects PID reuse in pidof and procfs paths",
               "exclusive staging reservation rejects symlinks",
               "atomic config publication refuses destination symlink races"):
    require(marker in test, f"missing regression marker {marker}")
paths = (
    ".github/workflows/redsocks-lifecycle.yml",
    "scripts/check_redsocks_lifecycle.py",
    "scripts/tests/redsocks_lifecycle.sh",
    "trunk/user/redsocks/redsocks.sh",
)
for block in (workflow.split("  push:",1)[1].split("  pull_request:",1)[0],
              workflow.split("  pull_request:",1)[1].split("permissions:",1)[0]):
    for path in paths:
        require(block.count(f'      - "{path}"') == 1, f"path filter missing or duplicated: {path}")
ipv4 = body("redsocks_ipv4_valid()")
delete_all = body("redsocks_iptables_delete_all()")
clean = body("func_clean()")
add_rule = body("redsocks_iptables_add_rule()")
add_once = body("redsocks_iptables_add_rule_once()")
firewall = body("func_iptables()")
zone_stage_create = body("redsocks_create_zone_stage()")
zone_stage_cleanup = body("redsocks_cleanup_zone_stage()")
require('iptables -t "$table" -C "$@"' in delete_all and
        'iptables -t "$table" -D "$@"' in delete_all and
        '[ "$check_status" -eq 1 ] && return 0' in delete_all,
        "firewall cleanup must distinguish absent rules from real iptables errors")
require('attempt" -lt 64' in delete_all and 'return "$check_status"' in delete_all,
        "duplicate jump cleanup must be bounded and propagate check failures")
require('redsocks_iptables_delete_all nat PREROUTING -p tcp -j "$CHAIN_NAME"' in clean and
        'redsocks_iptables_delete_all nat OUTPUT -p tcp -j "$CHAIN_NAME"' in clean and
        'iptables -t nat -F "$CHAIN_NAME"' in clean and
        'iptables -t nat -X "$CHAIN_NAME"' in clean and
        'iptables -t nat -L' not in clean,
        "chain cleanup must remove exact jumps and check flush/delete results")
require('0*) return 1' in ipv4 and ' -le 255 ' in ipv4,
        "REMOTE_IP must reject base-0 octal aliases and out-of-range IPv4 octets")
require('redsocks_ipv4_valid "$REMOTE_IP"' in firewall and
        firewall.index('redsocks_ipv4_valid "$REMOTE_IP"') < firewall.index("func_clean"),
        "invalid REMOTE_IP must fail before the active NAT policy is touched")
require('attempt" -lt 16' in zone_stage_create and
        'stage_dir="$REDSOCKS_DIR/.cn.zone.stage.$$.$attempt"' in zone_stage_create and
        '( umask 077; mkdir "$stage_dir" )' in zone_stage_create and
        '( umask 077; set -C; : > "$stage_file" )' in zone_stage_create and
        'chmod 600 "$stage_file"' in zone_stage_create and
        'local stage_file stage_dir' in zone_stage_cleanup and
        '[ ! -L "$stage_dir" ] && [ -d "$stage_dir" ]' in zone_stage_cleanup and
        'rmdir "$stage_dir"' in zone_stage_cleanup,
        "country-zone staging must use bounded exclusive private mkdir and securely clean its sibling directory")
require('second="${3:-}"' in test,
        "ipset test double must tolerate the two-argument list command under nounset")
ipset_replace = body("redsocks_ipset_replace_from_zone()")
require('redsocks_set_marker_parent_validate' in firewall and
        'redsocks_set_marker_validate' in firewall and
        'redsocks_ipset_replace_from_zone' in firewall and
        'touch "$LOCK"' not in firewall and
        firewall.index('redsocks_set_marker_validate') < firewall.index('redsocks_ipset_replace_from_zone') <
        firewall.index('func_clean'),
        "firewall setup must validate the marker and stage the ipset before touching the active NAT policy")
require('rs_tmp_$_$RANDOM' in ipset_replace and
        'ipset -N "$stage_set" hash:net' in ipset_replace and
        'ipset -A "$stage_set" "$ipset_entry"' in ipset_replace and
        'entry_count' in ipset_replace and
        'ipset list "$SET_NAME"' in ipset_replace and
        'ipset -W "$stage_set" "$SET_NAME"' in ipset_replace and
        'ipset -E "$stage_set" "$SET_NAME"' in ipset_replace and
        'if redsocks_set_marker_ensure; then' in ipset_replace and
        'if [ "$swapped" -eq 1 ]; then' in ipset_replace and
        ipset_replace.index('ipset -A "$stage_set"') < ipset_replace.index('ipset -W "$stage_set" "$SET_NAME"') <
        ipset_replace.index('redsocks_set_marker_ensure'),
        "country-zone entries must be fully imported into a private set before atomic swap/rename and marker publication")
require('if [ "$marker_ready" -eq 1 ] &&' in firewall and
        '! ipset list "$SET_NAME" >/dev/null 2>&1' in firewall and
        'Redsocks ipset marker is stale' in firewall and
        firewall.index('! ipset list "$SET_NAME"') < firewall.index('redsocks_ipset_replace_from_zone'),
        "a persistent marker must not suppress recovery when its kernel ipset disappeared")
require('TEST_IPSET_FAIL_LIST' in test and
        'failed ipset probes preserve the existing set and firewall' in test and
        'unavailable ipset listing was treated as a missing set' in test,
        "an inconclusive ipset listing must fail closed without replacing an existing set or touching firewall rules")
require('if [ "$zone_updated" -eq 1 ]; then\n\t\tmarker_ready=0' in firewall and
        firewall.index('marker_ready=0') < firewall.index('redsocks_ipset_replace_from_zone') <
        firewall.index('func_save || return $?') < firewall.index('func_clean || return $?'),
        "a republished cache must refresh the live set, and cache persistence must precede destructive firewall cleanup")
require('redsocks_config_paths_validate' in firewall and
        '[ "$CNZONE_FILE" = "$REDSOCKS_DIR/cn.zone" ]' in firewall and
        'if [ -L "$CNZONE_FILE" ]' in firewall and
        'if zone_tmp=$(redsocks_create_zone_stage); then' in firewall and
        'mktemp' not in firewall and
        'CNZONE_URL="https://www.ipdeny.com/ipblocks/data/countries/cn.zone"' in source and
        'http://www.ipdeny.com/ipblocks/data/countries/cn.zone' not in source and
        '--no-check-certificate' not in source and
        'wget -O "$zone_tmp" "$CNZONE_URL"' in firewall and
        'mv -f "$zone_tmp" "$CNZONE_FILE"' in firewall and
        firewall.index('wget -O "$zone_tmp"') < firewall.index('mv -f "$zone_tmp" "$CNZONE_FILE"') <
        firewall.index('func_save || return $?') < firewall.index('func_clean || return $?'),
        "country-zone downloads must avoid disabled mktemp, validate paths, stage privately, publish atomically, and retain the old firewall policy until cache completion")
require('return "$wget_status"' in firewall and
        'redsocks_cleanup_zone_stage "$zone_tmp"' in firewall and
        'TEST_MKTEMP_CALLS' in test and
        'mktemp() {' in test and
        'failed country-zone download removed the active firewall jump' in test and
        'cmp -s "$CNZONE_FILE" "$TEST_TMP/expected-zone"' in test and
        'partial country-zone cache suppressed the retry' in test and
        'country-zone download is staged, atomic and retryable' in test,
        "failed or partial country-zone downloads must clean private stages, avoid disabled mktemp, preserve active firewall rules, and retry")
require('iptables -t nat -A "$@"' in add_rule and 'redsocks_iptables_rollback "$add_status"' in add_rule and
        'iptables -t nat -C "$@"' in add_once,
        "every firewall append must propagate failure and roll back partial policy")
require('redsocks_iptables_add_rule_once PREROUTING' in firewall and
        'redsocks_iptables_add_rule_once OUTPUT' in firewall and
        'iptables -t nat -A PREROUTING' not in firewall and
        'iptables -t nat -A OUTPUT' not in firewall,
        "PREROUTING/OUTPUT publication must avoid duplicate jumps through checked wrappers")
for marker in ("octal-ambiguous Redsocks REMOTE_IP", "drains legacy duplicates",
               "check errors fail closed", "delete failures block replacement",
               "partial firewall setup rolls back",
               "failed ipset staging preserves the live policy",
               "cache recovery refreshes ipset even when its marker survives",
               "stale marker detects and rebuilds a missing live ipset",
               "first-time ipset replacement uses atomic rename"):
    require(marker in test, f"missing firewall regression marker: {marker}")
print("Redsocks lifecycle source and restart contracts: PASS")
