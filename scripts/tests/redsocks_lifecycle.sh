#!/bin/bash
set -euo pipefail

ROOT=$(cd -- "$(dirname -- "$0")/../.." && pwd)
TEST_TMP=$(mktemp -d "${TMPDIR:-/tmp}/redsocks-lifecycle.XXXXXX")
trap 'rm -rf "$TEST_TMP"' EXIT HUP INT TERM
TEST_STATE="$TEST_TMP/state"
TEST_SIGNALS="$TEST_TMP/signals"
TEST_SLEEP_LOG="$TEST_TMP/sleep.log"
TEST_START_LOG="$TEST_TMP/start.log"
TEST_LOG="$TEST_TMP/launcher.log"
TEST_SAVE_LOG="$TEST_TMP/save.log"
TEST_PROC_ROOT="$TEST_TMP/proc"
RED_SOCKS_PROC_ROOT="$TEST_PROC_ROOT"
mkdir -p "$TEST_PROC_ROOT/1"
printf '%s\n' "1 (init) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 2000" > "$TEST_PROC_ROOT/1/stat"
export TEST_STATE TEST_SIGNALS TEST_SLEEP_LOG TEST_START_LOG TEST_LOG TEST_SAVE_LOG TEST_PROC_ROOT RED_SOCKS_PROC_ROOT

BINARY_NAME=redsocks
REDSOCKS_DIR="$TEST_TMP"
REDSOCKS_CONF="$TEST_TMP/redsocks.conf"
BINARY_PATH="$TEST_TMP/redsocks"
touch "$BINARY_PATH"
chmod 755 "$BINARY_PATH"
touch "$TEST_TMP/not-redsocks"
touch "$REDSOCKS_CONF"

logger() {
  printf '%s\n' "$*" >> "$TEST_LOG"
  case "$*" in
    *"startup timed out; daemon did not become RUNNING"*)
      if [[ "${TEST_LATE_CHILD_ON_TIMEOUT:-0}" == 1 ]]; then
        TEST_LATE_CHILD_ON_TIMEOUT=0
        echo running > "$TEST_STATE"
        sync_test_proc
      fi
      ;;
  esac
}
sync_test_proc() {
  local state start_time exe_target
  state=$(cat "$TEST_STATE")
  case "$state" in
    running|stuck|replaced|false-negative-running|multi-running|false-negative-multi|zero-start|malformed-start)
      start_time=4000
      [[ "$state" == replaced ]] && start_time=5000
      [[ "$state" == zero-start ]] && start_time=0
      [[ "$state" == malformed-start ]] && start_time=4000x
      mkdir -p "$TEST_PROC_ROOT/12345"
      printf '%s\n' "12345 (redsocks) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 $start_time" > "$TEST_PROC_ROOT/12345/stat"
      rm -f "$TEST_PROC_ROOT/12345/exe"
      case "${TEST_EXE_MODE:-valid}" in
        valid) exe_target="$BINARY_PATH" ;;
        deleted) exe_target="$BINARY_PATH (deleted)" ;;
        *) exe_target="$TEST_TMP/not-redsocks" ;;
      esac
      ln -s "$exe_target" "$TEST_PROC_ROOT/12345/exe"
      if [[ "$state" == multi-running || "$state" == false-negative-multi ]]; then
        mkdir -p "$TEST_PROC_ROOT/23456"
        printf '%s\n' "23456 (redsocks) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 4100" > "$TEST_PROC_ROOT/23456/stat"
        ln -s "$BINARY_PATH" "$TEST_PROC_ROOT/23456/exe"
      else
        rm -rf "$TEST_PROC_ROOT/23456"
      fi
      ;;
    *) rm -rf "$TEST_PROC_ROOT/12345" "$TEST_PROC_ROOT/23456" ;;
  esac
}
pidof() {
  [[ "$1" == "$BINARY_NAME" ]] || return 2
  sync_test_proc
  case "$(cat "$TEST_STATE")" in
    running|stuck|replaced|zero-start|malformed-start) echo 12345; return 0 ;;
    multi-running) echo "12345 23456"; return 0 ;;
    false-negative-running|false-negative-multi) return 1 ;;
    error) return 2 ;;
    malformed) echo "12345 nope"; return 0 ;;
    empty-success) return 0 ;;
    inconsistent) echo 12345; return 1 ;;
    *) return 1 ;;
  esac
}
kill() {
  local signal="$1" pid="$2"
  [[ "$pid" == 12345 ]] || return 97
  printf '%s %s\n' "$signal" "$pid" >> "$TEST_SIGNALS"
  if [[ "$signal" == -TERM ]]; then
    [[ "${TEST_TERM_MODE:-stop}" == stop ]] && echo absent > "$TEST_STATE"
    [[ "${TEST_TERM_MODE:-stop}" == unknown ]] && echo error > "$TEST_STATE"
  elif [[ "$signal" == -KILL ]]; then
    [[ "${TEST_KILL_MODE:-stop}" == stop ]] && echo absent > "$TEST_STATE"
  else
    return 98
  fi
  return 0
}
sleep() {
  printf '%s\n' "$*" >> "$TEST_SLEEP_LOG"
  [[ "${TEST_SLEEP_FAIL:-0}" == 0 ]] || return 1
  sleep_count=$(wc -l < "$TEST_SLEEP_LOG")
  if [[ "${TEST_READY_AFTER_SLEEP:-0}" -gt 0 && "$sleep_count" -ge "${TEST_READY_AFTER_SLEEP}" ]]; then
    echo running > "$TEST_STATE"
  fi
  if [[ "${TEST_REPLACE_AFTER_SLEEP:-0}" -gt 0 && "$sleep_count" -ge "${TEST_REPLACE_AFTER_SLEEP}" ]]; then
    echo replaced > "$TEST_STATE"
  fi
  if [[ "${TEST_LATE_CHILD_AFTER_SLEEP:-0}" -gt 0 && "$sleep_count" -ge "${TEST_LATE_CHILD_AFTER_SLEEP}" ]]; then
    echo running > "$TEST_STATE"
    TEST_LATE_CHILD_AFTER_SLEEP=0
  fi
  return 0
}
func_redsocks() {
  echo start >> "$TEST_START_LOG"
  launch_status="${TEST_LAUNCH_STATUS:-0}"
  [[ "$launch_status" == 0 ]] || return "$launch_status"
  case "${TEST_LAUNCH_STATE:-running}" in
    running) echo running > "$TEST_STATE" ;;
    unknown) echo error > "$TEST_STATE" ;;
    *) echo absent > "$TEST_STATE" ;;
  esac
  return 0
}
func_save() { :; }

# Firmware BusyBox has CONFIG_MKTEMP disabled; production must not call it.
TEST_MKTEMP_CALLS=0
mktemp() {
  TEST_MKTEMP_CALLS=$((TEST_MKTEMP_CALLS + 1))
  return 97
}

# Source the complete production script with its explicit test-only
# dispatcher guard; this keeps heredoc-containing functions intact.
set -- check nolog test
RED_SOCKS_TEST_MODE=1
export RED_SOCKS_TEST_MODE
. "$ROOT/trunk/user/redsocks/redsocks.sh"
TEST_REAL_READLINK=$(type -P readlink)
TEST_EXE_LINK_LOOKUPS="$TEST_TMP/exe-link-lookups"
printf '0\n' > "$TEST_EXE_LINK_LOOKUPS"
TEST_EXE_LINK_SWITCH_AFTER_FIRST=0
readlink() {
  if [[ "$#" == 1 && "$1" == "$RED_SOCKS_PROC_ROOT/23456/exe" &&
        "${TEST_REUSE_DURING_FULL_SCAN:-0}" == 1 &&
        ! -e "$TEST_FULL_SCAN_REUSE_TRIGGERED" ]]; then
    : > "$TEST_FULL_SCAN_REUSE_TRIGGERED"
    printf '%s\n' '12345 (redsocks) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 5000' > "$RED_SOCKS_PROC_ROOT/12345/stat"
  fi
  if [[ "$#" == 1 && "$1" == "$RED_SOCKS_PROC_ROOT/12345/exe" &&
        "$TEST_EXE_LINK_SWITCH_AFTER_FIRST" == 1 ]]; then
    local lookup_count
    lookup_count=$(cat "$TEST_EXE_LINK_LOOKUPS") || return 1
    lookup_count=$((lookup_count + 1))
    printf '%s\n' "$lookup_count" > "$TEST_EXE_LINK_LOOKUPS"
    if [[ "$lookup_count" -gt 1 ]]; then
      printf '%s\n' "$TEST_TMP/replacement/redsocks"
    else
      printf '%s\n' "$BINARY_PATH"
    fi
    return 0
  fi
  "$TEST_REAL_READLINK" "$@"
}
BINARY_NAME=redsocks
REDSOCKS_DIR="$TEST_TMP"
REDSOCKS_CONF="$TEST_TMP/redsocks.conf"
BINARY_PATH="$TEST_TMP/redsocks"
touch "$BINARY_PATH"
chmod 755 "$BINARY_PATH"
touch "$TEST_TMP/not-redsocks"
touch "$REDSOCKS_CONF"
# Reinstall launch/save stubs after sourcing, which defines production versions.
func_redsocks() {
  echo start >> "$TEST_START_LOG"
  launch_status="${TEST_LAUNCH_STATUS:-0}"
  [[ "$launch_status" == 0 ]] || return "$launch_status"
  case "${TEST_LAUNCH_STATE:-running}" in
    running) echo running > "$TEST_STATE" ;;
    unknown) echo error > "$TEST_STATE" ;;
    *) echo absent > "$TEST_STATE" ;;
  esac
  return 0
}
func_save() {
  printf 'save\n' >> "$TEST_SAVE_LOG"
  return "${TEST_SAVE_STATUS:-0}"
}

fail() { echo "Redsocks lifecycle regression: FAIL: $*" >&2; exit 1; }
reset() {
  echo "$1" > "$TEST_STATE"
  : > "$TEST_SIGNALS"
  : > "$TEST_SLEEP_LOG"
  : > "$TEST_START_LOG"
  : > "$TEST_LOG"
  : > "$TEST_SAVE_LOG"
  TEST_SAVE_STATUS=0
  TEST_EXE_LINK_SWITCH_AFTER_FIRST=0
  printf '0\n' > "$TEST_EXE_LINK_LOOKUPS"
  unset TEST_SLEEP_FAIL TEST_TERM_MODE TEST_KILL_MODE TEST_EXE_MODE TEST_REPLACE_AFTER_SLEEP TEST_REUSE_DURING_FULL_SCAN TEST_LATE_CHILD_AFTER_SLEEP
  TEST_FULL_SCAN_REUSE_TRIGGERED="$TEST_TMP/full-scan-reuse-triggered"
  rm -f "$TEST_FULL_SCAN_REUSE_TRIGGERED"
  TEST_LAUNCH_STATUS=0
  TEST_LAUNCH_STATE=running
  TEST_READY_AFTER_SLEEP=0
}

# A complete procfs inventory must still resolve ABSENT when the optional
# ash "command" builtin is unavailable; ls itself is the checked operation.
reset absent
# Bash normally supplies this optional builtin; shadow it only during the
# production probe, then restore it for test helpers that deliberately use it.
TEST_COMMAND_CALLS=0
command() {
  TEST_COMMAND_CALLS=$((TEST_COMMAND_CALLS + 1))
  return 127
}
if redsocks_procfs_state; then procfs_status=0; else procfs_status=$?; fi
[[ "$procfs_status" == 1 ]] || fail "complete procfs inventory did not resolve ABSENT without command builtin"
[[ "$TEST_COMMAND_CALLS" == 0 ]] || fail "procfs scan invoked optional command builtin"
unset -f command
echo "Redsocks procfs inventory works without optional ash command builtin: PASS"

# UNKNOWN initial process inventory must never be interpreted as ABSENT.
for mode in error malformed empty-success inconsistent; do
  reset "$mode"
  if func_stop; then fail "stop accepted UNKNOWN inventory: $mode"; fi
  [[ ! -s "$TEST_SIGNALS" ]] || fail "stop signalled UNKNOWN inventory: $mode"
done
reset error
if func_start; then fail "start accepted UNKNOWN process inventory"; fi
[[ ! -s "$TEST_START_LOG" && ! -s "$TEST_SIGNALS" ]] || fail "UNKNOWN start launched or signalled a daemon"

# A matching executable and comm do not make an all-zero start_time
# into a process generation. Stop must fail closed before any signal.
reset zero-start
if func_stop; then fail "zero start_time was accepted as a Redsocks identity"; fi
[[ ! -s "$TEST_SIGNALS" ]] || fail "zero-generation Redsocks process received a signal"
echo "Redsocks zero process start-time fails closed without signalling: PASS"

# Non-decimal field 22 is malformed identity evidence, not a valid generation.
reset malformed-start
if func_stop; then fail "malformed start_time was accepted as a Redsocks identity"; fi
[[ ! -s "$TEST_SIGNALS" ]] || fail "malformed-generation Redsocks process received a signal"
echo "Redsocks malformed start_time fails closed without signalling: PASS"

# BusyBox pidof may report ABSENT for a live process when procfs enumeration
# is incomplete. The validated procfs fallback must still find and stop it.
reset false-negative-running
func_stop || fail "procfs fallback did not find a live Redsocks process hidden by pidof"
[[ "$(cat "$TEST_SIGNALS")" == "-TERM 12345" ]] || fail "procfs fallback did not signal the captured daemon"
[[ "$(cat "$TEST_STATE")" == absent ]] || fail "procfs fallback stop did not observe final absence"
echo "Redsocks procfs fallback catches pidof false-negative before stop: PASS"

# A later candidate's executable lookup can recycle an earlier PID after its
# first identity check. Both pidof and procfs-fallback paths must reject the
# mixed-generation inventory and leave the public snapshot entirely empty.
for mode in multi-running false-negative-multi; do
  reset "$mode"
  TEST_REUSE_DURING_FULL_SCAN=1
  if redsocks_process_state; then scan_status=0; else scan_status=$?; fi
  [[ "$scan_status" == 2 ]] || fail "full-scan PID reuse was accepted: $mode (status=$scan_status)"
  [[ -e "$TEST_FULL_SCAN_REUSE_TRIGGERED" ]] || fail "later-PID reuse injection did not run: $mode"
  grep -Fq '18 5000' "$TEST_PROC_ROOT/12345/stat" || fail "earlier PID generation was not replaced: $mode"
  [[ "${#redsocks_pids[@]}" == 0 ]] || fail "UNKNOWN process snapshot exposed partial PIDs: $mode"
  [[ "${#redsocks_identity_start[@]}" == 0 ]] || fail "UNKNOWN process snapshot exposed partial identities: $mode"
done
echo "Redsocks full-scan identity revalidation rejects PID reuse in pidof and procfs paths: PASS"

# An unavailable procfs root cannot be treated as a complete empty inventory.
reset absent
saved_proc_root="$RED_SOCKS_PROC_ROOT"
RED_SOCKS_PROC_ROOT="$TEST_TMP/missing-proc"
if redsocks_process_state; then fail "missing procfs root was accepted as RUNNING"; else procfs_status=$?; fi
[[ "$procfs_status" == 2 ]] || fail "missing procfs root returned status $procfs_status"
RED_SOCKS_PROC_ROOT="$saved_proc_root"

# A PID recycled under the same comm is not the original daemon and must not
# receive KILL after the bounded TERM wait.
reset running
TEST_TERM_MODE=keep
TEST_REPLACE_AFTER_SLEEP=5
export TEST_TERM_MODE TEST_REPLACE_AFTER_SLEEP
if func_stop; then fail "recycled PID was reported stopped"; fi
[[ "$(cat "$TEST_SIGNALS")" == "-TERM 12345" ]] || fail "KILL was sent to a recycled PID"
echo "Redsocks stop refuses PID reuse between TERM and KILL: PASS"

# pidof's same-name result is insufficient unless /proc/PID/exe resolves to
# the configured binary.
reset running
TEST_EXE_MODE=wrong
export TEST_EXE_MODE
if func_stop; then fail "same-comm foreign executable was accepted"; fi
[[ ! -s "$TEST_SIGNALS" ]] || fail "foreign executable received a signal"
echo "Redsocks refuses same-comm foreign executable: PASS"

# An old daemon may retain the configured image after an atomic package update unlinks it.
# Accept only the kernel exact deleted suffix so the old process remains safely stoppable.
reset running
TEST_EXE_MODE=deleted
export TEST_EXE_MODE
if ! func_stop; then fail "configured Redsocks daemon with deleted executable path was rejected"; fi
[[ "$(cat "$TEST_SIGNALS")" == "-TERM 12345" ]] || fail "deleted configured executable did not receive identity-bound TERM"
[[ "$(cat "$TEST_STATE")" == absent ]] || fail "deleted configured executable was not observed stopped"
echo "Redsocks accepts exact configured executable path after unlink for safe stop: PASS"

# execve() preserves PID start_time. A path change between the initial and
# final executable reads must make identity UNKNOWN and block every signal.
reset running
TEST_EXE_LINK_SWITCH_AFTER_FIRST=1
: > "$TEST_SIGNALS"
if func_stop; then fail "execve during identity collection was accepted as the configured daemon"; else exec_status=$?; fi
[[ "$exec_status" == 1 || "$exec_status" == 2 ]] || fail "execve identity change returned unexpected status $exec_status"
[[ "$(cat "$TEST_EXE_LINK_LOOKUPS")" == 2 ]] || fail "final executable identity read did not run"
[[ ! -s "$TEST_SIGNALS" ]] || fail "execve replacement received a signal from mixed procfs observations"
echo "Redsocks revalidates executable path after start-time check to reject execve races: PASS"

# A daemon that exits after TERM must not receive KILL.
reset running
TEST_TERM_MODE=stop
export TEST_TERM_MODE
func_stop || fail "graceful stop failed"
[[ "$(cat "$TEST_SIGNALS")" == "-TERM 12345" ]] || fail "graceful stop did not signal the captured PID"
[[ ! -s "$TEST_SLEEP_LOG" ]] || fail "graceful stop did not observe absence immediately"

# UNKNOWN after TERM and failed sleep both block KILL escalation.
reset running
TEST_TERM_MODE=unknown
export TEST_TERM_MODE
if func_stop; then fail "UNKNOWN after TERM was accepted"; fi
[[ "$(cat "$TEST_SIGNALS")" == "-TERM 12345" ]] || fail "UNKNOWN after TERM escalated to KILL"
reset running
TEST_TERM_MODE=keep
TEST_SLEEP_FAIL=1
export TEST_TERM_MODE TEST_SLEEP_FAIL
if func_stop; then fail "sleep failure was accepted as a successful stop"; fi
[[ "$(cat "$TEST_SIGNALS")" == "-TERM 12345" ]] || fail "sleep failure escalated to KILL"
[[ "$(wc -l < "$TEST_SLEEP_LOG" | tr -d ' ')" == 1 ]] || fail "sleep failure was not observed once"

# TERM-resistant process receives KILL only after five bounded polls.
reset stuck
TEST_TERM_MODE=keep
TEST_KILL_MODE=stop
export TEST_TERM_MODE TEST_KILL_MODE
func_stop || fail "force stop failed"
[[ "$(cat "$TEST_SIGNALS")" == "$(printf '%s\n' '-TERM 12345' '-KILL 12345')" ]] || fail "force stop signal sequence incorrect"
[[ "$(wc -l < "$TEST_SLEEP_LOG" | tr -d ' ')" == 5 ]] || fail "TERM wait was not bounded to five polls"
[[ "$(cat "$TEST_STATE")" == absent ]] || fail "force stop did not verify absence"

# A daemon that survives KILL remains a failed stop.
reset stuck
TEST_TERM_MODE=keep
TEST_KILL_MODE=keep
export TEST_TERM_MODE TEST_KILL_MODE
if func_stop; then fail "stuck daemon was reported stopped"; fi
[[ "$(wc -l < "$TEST_SLEEP_LOG" | tr -d ' ')" == 10 ]] || fail "TERM/KILL waits were not bounded"

# Start must not launch a replacement when stop postconditions fail.
reset stuck
TEST_TERM_MODE=keep
TEST_KILL_MODE=keep
export TEST_TERM_MODE TEST_KILL_MODE
if func_start; then fail "start launched over a daemon that could not be stopped"; fi
[[ ! -s "$TEST_START_LOG" ]] || fail "replacement daemon launched after failed stop"

# Running start performs a verified stop before launching; absent start is direct.
reset running
TEST_TERM_MODE=stop
export TEST_TERM_MODE
func_start || fail "start did not replace a stoppable existing daemon"
[[ "$(cat "$TEST_START_LOG")" == start ]] || fail "replacement launch missing"
reset absent
func_start || fail "start from confirmed ABSENT failed"
[[ "$(cat "$TEST_START_LOG")" == start ]] || fail "initial launch missing"

# Detached startup is not successful until the child is visible in pidof.
reset absent
TEST_LAUNCH_STATE=absent
TEST_READY_AFTER_SLEEP=2
func_start || fail "delayed detached child was not accepted"
[[ "$(cat "$TEST_STATE")" == running ]] || fail "delayed child never became RUNNING"
[[ "$(wc -l < "$TEST_SLEEP_LOG" | tr -d ' ')" == 2 ]] || fail "delayed readiness polling count incorrect"
grep -F "STARTED." "$TEST_LOG" >/dev/null || fail "STARTED was not logged after readiness"

# A successful launch with no child must time out, not report STARTED.
reset absent
TEST_LAUNCH_STATE=absent
if func_start; then fail "ABSENT startup timeout was accepted"; fi
[[ "$(wc -l < "$TEST_SLEEP_LOG" | tr -d ' ')" == 7 ]] || fail "startup timeout did not include four readiness waits and three rollback grace probes"
if grep -F "STARTED." "$TEST_LOG" >/dev/null; then fail "timed-out daemon was logged STARTED"; fi

# A detached child can appear only after the final readiness probe. The failed
# start must rescan, signal the verified PID, and preserve timeout status.
reset absent
TEST_LAUNCH_STATE=absent
TEST_LATE_CHILD_ON_TIMEOUT=1
if func_start; then fail "late-child startup rollback was reported successful"; else late_start_status=$?; fi
[[ "$late_start_status" == 1 ]] || fail "late-child rollback changed timeout status to $late_start_status"
[[ "$(cat "$TEST_STATE")" == absent ]] || fail "late child survived startup rollback"
[[ "$(cat "$TEST_SIGNALS")" == "-TERM 12345" ]] || fail "late child was not stopped by its verified PID: $(cat "$TEST_SIGNALS")"
grep -F "startup rollback confirmed daemon absence after grace window" "$TEST_LOG" >/dev/null || fail "successful startup rollback was not logged"
echo "Redsocks late detached child is stopped without masking readiness timeout: PASS"

# A child can appear after the first rollback stop has already observed ABSENT.
reset absent
TEST_LAUNCH_STATE=absent
TEST_LATE_CHILD_AFTER_SLEEP=5
if func_start; then fail "post-stop late-child rollback was reported successful"; else late_start_status=$?; fi
[[ "$late_start_status" == 1 ]] || fail "post-stop late-child cleanup changed timeout status to $late_start_status"
[[ "$(cat "$TEST_STATE")" == absent ]] || fail "child appearing after initial rollback stop survived"
[[ "$(cat "$TEST_SIGNALS")" == "-TERM 12345" ]] || fail "post-stop late child was not signalled by verified PID"
[[ "$(wc -l < "$TEST_SLEEP_LOG" | tr -d ' ')" == 7 ]] || fail "post-stop late child did not receive three grace probes"
grep -F "startup rollback confirmed daemon absence after grace window" "$TEST_LOG" >/dev/null || fail "post-stop grace-window absence was not confirmed"
echo "Redsocks grace window stops a child appearing after the first ABSENT rollback scan: PASS"

# UNKNOWN inventory and a failed wait primitive fail closed; UNKNOWN remains
# sticky throughout its separate rollback grace window.
reset absent
TEST_LAUNCH_STATE=unknown
if func_start; then fail "UNKNOWN startup inventory was accepted"; fi
[[ "$(wc -l < "$TEST_SLEEP_LOG" | tr -d ' ')" == 3 ]] || fail "UNKNOWN startup rollback did not use three bounded grace probes"
[[ ! -s "$TEST_SIGNALS" ]] || fail "UNKNOWN startup rollback signalled an unverified process"
grep -F "startup rollback incomplete" "$TEST_LOG" >/dev/null || fail "UNKNOWN startup rollback was reported complete"
reset absent
TEST_LAUNCH_STATE=absent
TEST_SLEEP_FAIL=1
if func_start; then fail "startup sleep failure was accepted"; fi
[[ "$(wc -l < "$TEST_SLEEP_LOG" | tr -d ' ')" == 2 ]] || fail "startup and rollback sleep failures were not both observed"

# Preserve the launcher's exact error and never enter readiness polling.
reset absent
TEST_LAUNCH_STATUS=23
if func_start; then fail "launcher error status 23 was accepted"; else launch_result=$?; fi
[[ "$launch_result" == 23 ]] || fail "launcher status was changed to $launch_result"
[[ "$(wc -l < "$TEST_SLEEP_LOG" | tr -d ' ')" == 3 ]] || fail "launcher failure must skip readiness polling but run three rollback grace probes"

# A daemonizer may fork its child and still return nonzero. The child remains
# owned by this failed start and must be reclaimed even if it appears late.
reset absent
TEST_LAUNCH_STATUS=23
TEST_LAUNCH_STATE=absent
TEST_LATE_CHILD_AFTER_SLEEP=1
if func_start; then fail "late child after launcher failure was accepted"; else launch_result=$?; fi
[[ "$launch_result" == 23 ]] || fail "late-child launcher rollback changed original status to $launch_result"
[[ "$(cat "$TEST_STATE")" == absent ]] || fail "launcher-failure late child survived rollback"
[[ "$(cat "$TEST_SIGNALS")" == "-TERM 12345" ]] || fail "launcher-failure late child was not signalled by verified PID"
[[ "$(wc -l < "$TEST_SLEEP_LOG" | tr -d ' ')" == 3 ]] || fail "launcher-failure rollback did not use three grace probes"
grep -F "launch failed (status=23)" "$TEST_LOG" >/dev/null || fail "launcher failure status was not logged"
grep -F "startup rollback confirmed daemon absence after grace window" "$TEST_LOG" >/dev/null || fail "launcher-failure child absence was not confirmed"
echo "Redsocks nonzero daemonizer status preserves the error and cleans up a late detached child: PASS"

# A missing config and no endpoint is a safe no-op; do not stop a healthy daemon.
reset running
rm -f "$REDSOCKS_CONF"
ARG2=
ARG3=
func_start || fail "missing config without endpoint was not a safe no-op"
[[ "$(cat "$TEST_STATE")" == running ]] || fail "missing config stopped the existing daemon"
[[ ! -s "$TEST_SIGNALS" && ! -s "$TEST_START_LOG" ]] ||
  fail "missing config without endpoint signalled or launched a daemon"

# Invalid endpoints and line injection are rejected before any process change.
bad_ip_injected=$(printf '192.0.2.10\nbase {')
for bad_ip in 300.0.0.1 010.0.0.7 "$bad_ip_injected"; do
  reset running
  rm -f "$REDSOCKS_CONF"
  ARG2="$bad_ip"
  ARG3=1080
  if func_start; then fail "invalid SOCKS5 address was accepted"; else status=$?; fi
  [[ "$status" == 2 ]] || fail "invalid SOCKS5 address status was $status"
  [[ "$(cat "$TEST_STATE")" == running ]] || fail "invalid address stopped the existing daemon"
  [[ ! -s "$TEST_SIGNALS" && ! -s "$TEST_START_LOG" ]] ||
    fail "invalid address signalled or launched a daemon"
  [[ ! -e "$REDSOCKS_CONF" ]] || fail "invalid address created a config file"
done
bad_port_injected=$(printf '1080\nbase {')
for bad_port in 0 65536 abc 000000 "$bad_port_injected"; do
  reset running
  rm -f "$REDSOCKS_CONF"
  ARG2=192.0.2.10
  ARG3="$bad_port"
  if func_start; then fail "invalid SOCKS5 port was accepted"; else status=$?; fi
  [[ "$status" == 2 ]] || fail "invalid SOCKS5 port status was $status"
  [[ "$(cat "$TEST_STATE")" == running ]] || fail "invalid port stopped the existing daemon"
  [[ ! -s "$TEST_SIGNALS" && ! -s "$TEST_START_LOG" ]] ||
    fail "invalid port signalled or launched a daemon"
  [[ ! -e "$REDSOCKS_CONF" ]] || fail "invalid port created a config file"
done
echo "Redsocks endpoint validation rejects directive injection before process changes: PASS"

# The generated-config path must use the same detached-child postcondition.
reset absent
rm -f "$REDSOCKS_CONF"
ARG2=192.0.2.10
ARG3=01080
func_start || fail "generated-config detached startup failed"
[[ -s "$REDSOCKS_CONF" ]] || fail "generated configuration was not written"
[[ "$(cat "$TEST_STATE")" == running ]] || fail "generated-config launch skipped readiness"
grep -Fqx 'ip = 192.0.2.10;' "$REDSOCKS_CONF" || fail "validated endpoint address was not emitted"
grep -Fqx 'port = 1080;' "$REDSOCKS_CONF" || fail "leading-zero port was not normalized"
[[ "$(cat "$TEST_SAVE_LOG")" == save ]] || fail "generated config did not invoke persistent storage save"

# Failed flash persistence must preserve the error and roll back the newly
# published config, so a later start cannot mistake it for saved state.
reset absent
rm -f "$REDSOCKS_CONF"
ARG2=192.0.2.10
ARG3=1080
TEST_SAVE_STATUS=29
if func_start; then fail "generated config ignored persistent storage save failure"; else save_result=$?; fi
[[ "$save_result" == 29 ]] || fail "persistence failure status was changed to $save_result"
[[ "$(cat "$TEST_SAVE_LOG")" == save ]] || fail "persistence failure did not invoke the save helper"
[[ ! -e "$REDSOCKS_CONF" && ! -L "$REDSOCKS_CONF" ]] || fail "unpersisted generated config was retained after save failure"
[[ ! -s "$TEST_START_LOG" ]] || fail "Redsocks launched after persistence failed"
if grep -F "CONFIG FILE SAVED." "$TEST_LOG" >/dev/null; then fail "failed persistence was logged as saved"; fi
grep -F "CONFIG FILE SAVE FAILED (status=29)" "$TEST_LOG" >/dev/null || fail "persistence failure was not logged"
echo "Redsocks generated config persistence failures abort and roll back publication: PASS"
# Symlinked config directories and config files must be rejected before a
# currently running process is stopped or a privileged write follows the link.
REAL_CONFIG_DIR="$TEST_TMP/redsocks-real"
LINK_CONFIG_DIR="$TEST_TMP/redsocks-link"
mkdir -m 700 "$REAL_CONFIG_DIR"
printf 'keep-this-config\n' > "$REAL_CONFIG_DIR/marker"
ln -s "$REAL_CONFIG_DIR" "$LINK_CONFIG_DIR"
REDSOCKS_DIR="$LINK_CONFIG_DIR"
REDSOCKS_CONF="$REDSOCKS_DIR/redsocks.conf"
reset running
ARG2=192.0.2.10
ARG3=1080
if func_start; then fail "symlinked Redsocks config directory was accepted"; else status=$?; fi
[[ "$status" == 1 ]] || fail "symlinked config directory returned status $status"
[[ "$(cat "$TEST_STATE")" == running ]] || fail "symlinked config directory stopped the daemon"
[[ ! -s "$TEST_SIGNALS" && ! -s "$TEST_START_LOG" ]] ||
  fail "symlinked config directory signalled or launched a daemon"
[[ "$(cat "$REAL_CONFIG_DIR/marker")" == keep-this-config ]] ||
  fail "symlinked config directory changed its target"

REDSOCKS_DIR="$REAL_CONFIG_DIR"
REDSOCKS_CONF="$REDSOCKS_DIR/redsocks.conf"
ln -s "$TEST_TMP/dangling-config-target" "$REDSOCKS_CONF"
reset running
if func_start; then fail "dangling Redsocks config symlink was accepted"; else status=$?; fi
[[ "$status" == 1 ]] || fail "dangling config symlink returned status $status"
[[ "$(cat "$TEST_STATE")" == running ]] || fail "dangling config symlink stopped the daemon"
[[ ! -e "$TEST_TMP/dangling-config-target" ]] ||
  fail "dangling config symlink target was created"
[[ ! -s "$TEST_SIGNALS" && ! -s "$TEST_START_LOG" ]] ||
  fail "dangling config symlink signalled or launched a daemon"

rm -f "$REDSOCKS_CONF"
redsocks_config_paths_validate || fail "real config directory with absent target was rejected"
echo "Redsocks config directory and target symlinks fail closed before process changes: PASS"

# A predictable staging-name collision must fail before stopping a healthy daemon.
# Existing config directories may retain broad permissions from older releases.
chmod 755 "$REDSOCKS_DIR"
rm -f "$REDSOCKS_CONF"
reset absent
ARG2=192.0.2.10
ARG3=1080
func_start || fail "config generation failed after securing an existing directory"
[[ "$(stat -c %a "$REDSOCKS_DIR")" == 700 ]] ||
  fail "existing Redsocks config directory was not secured to mode 0700"
[[ -f "$REDSOCKS_CONF" ]] || fail "generated Redsocks config was not published"
rm -f "$REDSOCKS_CONF"
echo "Redsocks existing config directory is secured before generated config publication: PASS"

STAGING_DIR_TARGET="$TEST_TMP/staging-directory-target"
STAGING_DIR="$REDSOCKS_DIR/.${BINARY_NAME}.conf.$$"
mkdir -m 700 "$STAGING_DIR_TARGET"
printf 'staging target must survive\n' > "$STAGING_DIR_TARGET/marker"
ln -s "$STAGING_DIR_TARGET" "$STAGING_DIR"
reset running
ARG2=192.0.2.10
ARG3=1080
if func_start; then fail "pre-existing staging directory symlink was accepted"; else status=$?; fi
[[ "$status" == 1 ]] || fail "staging directory symlink returned status $status"
[[ "$(cat "$TEST_STATE")" == running ]] || fail "staging directory symlink stopped the daemon"
[[ ! -s "$TEST_SIGNALS" && ! -s "$TEST_START_LOG" ]] || fail "staging directory symlink signalled or launched a daemon"
[[ "$(cat "$STAGING_DIR_TARGET/marker")" == "staging target must survive" ]] || fail "staging directory symlink target was modified"
rm -f "$STAGING_DIR"
echo "Redsocks exclusive staging reservation rejects symlinks before process changes: PASS"

# Inject a destination symlink at publication time. Exclusive hard-link creation
# must fail without following the link or modifying its referent.
ln() {
  if [[ "${TEST_CONFIG_PUBLISH_RACE:-0}" == 1 && "$#" == 2 && "$2" == "$REDSOCKS_CONF" ]]; then
    TEST_CONFIG_PUBLISH_RACE=0
    command ln -s "$TEST_CONFIG_RACE_TARGET" "$REDSOCKS_CONF" || return $?
  fi
  command ln "$@"
}
TEST_CONFIG_RACE_TARGET="$TEST_TMP/publish-race-target"
printf 'publication target must survive\n' > "$TEST_CONFIG_RACE_TARGET"
rm -f "$REDSOCKS_CONF"
TEST_CONFIG_PUBLISH_RACE=1
reset absent
ARG2=192.0.2.10
ARG3=1080
if func_start; then fail "destination symlink publication race was accepted"; else status=$?; fi
[[ "$status" == 1 ]] || fail "publication race returned status $status"
[[ -L "$REDSOCKS_CONF" ]] || fail "publication race did not retain the injected symlink"
[[ "$(cat "$TEST_CONFIG_RACE_TARGET")" == "publication target must survive" ]] || fail "publication race wrote through the destination symlink"
[[ ! -s "$TEST_START_LOG" ]] || fail "daemon launched after config publication race"
rm -f "$REDSOCKS_CONF"
unset TEST_CONFIG_PUBLISH_RACE
echo "Redsocks atomic config publication refuses destination symlink races: PASS"

ARG2=nolog
ARG3=test


# Firewall programming must be idempotent and every command status is authoritative.
TEST_IPTABLES_RULES="$TEST_TMP/iptables.rules"
TEST_IPTABLES_CHAINS="$TEST_TMP/iptables.chains"
TEST_IPTABLES_LOG="$TEST_TMP/iptables.log"
: > "$TEST_IPTABLES_RULES"
: > "$TEST_IPTABLES_CHAINS"
: > "$TEST_IPTABLES_LOG"
REDSOCKS_DIR="$TEST_TMP/firewall"
mkdir -m 700 "$REDSOCKS_DIR"
REDSOCKS_CONF="$REDSOCKS_DIR/redsocks.conf"
CNZONE_FILE="$REDSOCKS_DIR/cn.zone"
TEST_MARKER_DIR="$TEST_TMP/marker-dir"
mkdir -m 1777 "$TEST_MARKER_DIR"
LOCK="$TEST_MARKER_DIR/set_lock"
CHAIN_NAME=REDSOCKS
SET_NAME=china
printf '203.0.113.0/24\n' > "$CNZONE_FILE"
: > "$LOCK"
chmod 644 "$LOCK"
TEST_COMMAND_CALLS=0
command() {
  TEST_COMMAND_CALLS=$((TEST_COMMAND_CALLS + 1))
  return 127
}
redsocks_set_marker_validate || fail "legacy Redsocks set marker could not be secured without command builtin"
[[ "$TEST_COMMAND_CALLS" == 0 ]] || fail "marker parent validation invoked optional command builtin"
unset -f command
[[ "$(stat -c %a "$LOCK")" == 600 ]] || fail "legacy Redsocks set marker was not restricted to mode 0600"
echo "Redsocks set marker owner, link count and permissions are validated: PASS"

chmod 700 "$TEST_MARKER_DIR"
if redsocks_set_marker_validate; then fail "non-sticky marker parent was accepted"; fi
chmod 1777 "$TEST_MARKER_DIR"
echo "non-sticky Redsocks marker parent is rejected: PASS"

# A dangling marker symlink must not be followed to create its referent.
rm -f "$LOCK"
SET_MARKER_TARGET="$TEST_TMP/set-marker-target"
rm -f "$SET_MARKER_TARGET"
ln -s "$SET_MARKER_TARGET" "$LOCK"
if redsocks_set_marker_ensure; then fail "dangling Redsocks set-marker symlink was accepted"; fi
[[ -L "$LOCK" && ! -e "$SET_MARKER_TARGET" ]] || fail "dangling set-marker symlink created or replaced its target"
echo "dangling Redsocks set-marker symlink is rejected without following it: PASS"

# A hard-linked marker must not cause chmod to alter its unrelated referent.
rm -f "$LOCK"
printf '%s\n' 'preserve marker referent' > "$SET_MARKER_TARGET"
ln "$SET_MARKER_TARGET" "$LOCK"
marker_target_mode=$(stat -c %a "$SET_MARKER_TARGET")
if redsocks_set_marker_ensure; then fail "hard-linked Redsocks set-marker was accepted"; fi
[[ "$(stat -c %h "$SET_MARKER_TARGET")" == 2 ]] || fail "hard-linked marker was unexpectedly replaced"
[[ "$(stat -c %a "$SET_MARKER_TARGET")" == "$marker_target_mode" ]] || fail "hard-linked marker changed referent permissions"
echo "hard-linked Redsocks set-marker is rejected without modifying its referent: PASS"

rm -f "$LOCK" "$SET_MARKER_TARGET"
redsocks_set_marker_ensure || fail "exclusive Redsocks set-marker creation failed"
[[ "$(stat -c %a "$LOCK")" == 600 && "$(stat -c %h "$LOCK")" == 1 ]] || fail "new Redsocks set marker is not private and single-linked"
echo "Redsocks set marker is exclusively created as a private single-link file: PASS"

ARG2=192.0.2.77
REMOTE_IP=127.0.0.1
func_save() { :; }
TEST_IPSET_DIR="$TEST_TMP/ipsets"
mkdir -m 700 "$TEST_IPSET_DIR"
TEST_IPSET_LOG="$TEST_TMP/ipsets.log"
: > "$TEST_IPSET_LOG"
ipset() {
  local operation="$1" first="${2:-}" second="${3:-}" source_file target_file temporary move_status
  printf '%s\n' "$*" >> "$TEST_IPSET_LOG"
  case "$operation" in
    -N)
      [[ "$second" == hash:net ]] || return 2
      target_file="$TEST_IPSET_DIR/$first"
      [[ ! -e "$target_file" ]] || return 1
      : > "$target_file"
      ;;
    -A)
      target_file="$TEST_IPSET_DIR/$first"
      [[ -f "$target_file" ]] || return 1
      [[ "${TEST_IPSET_FAIL_ADD_ENTRY:-}" != "$second" ]] || return 23
      printf '%s\n' "$second" >> "$target_file"
      ;;
    list)
      [[ "${TEST_IPSET_FAIL_LIST:-}" != "$first" ]] || return 24
      [[ -f "$TEST_IPSET_DIR/$first" ]]
      ;;
    -W)
      source_file="$TEST_IPSET_DIR/$first"
      target_file="$TEST_IPSET_DIR/$second"
      [[ -f "$source_file" && -f "$target_file" ]] || return 1
      temporary="$TEST_IPSET_DIR/.swap"
      command mv "$source_file" "$temporary" || return $?
      if command mv "$target_file" "$source_file"; then
        :
      else
        move_status=$?
        command mv "$temporary" "$source_file" >/dev/null 2>&1 || :
        return "$move_status"
      fi
      command mv "$temporary" "$target_file"
      ;;
    -E)
      source_file="$TEST_IPSET_DIR/$first"
      target_file="$TEST_IPSET_DIR/$second"
      [[ -f "$source_file" && ! -e "$target_file" ]] || return 1
      command mv "$source_file" "$target_file"
      ;;
    destroy)
      rm -f "$TEST_IPSET_DIR/$first"
      ;;
    *)
      printf 'unexpected ipset operation: %s\n' "$*" >&2
      return 97
      ;;
  esac
}
wget() { printf 'unexpected wget call: %s\n' "$*" >&2; return 98; }

iptables() {
  local table=filter operation chain rule key tmp_file
  [[ "$1" == -t && "$2" == nat ]] || return 2
  table=$2
  shift 2
  operation=$1
  shift
  chain=$1
  rule="$*"
  printf '%s %s %s %s\n' "$table" "$operation" "$chain" "$rule" >> "$TEST_IPTABLES_LOG"
  case "$operation" in
    -C)
      [[ "${TEST_IPTABLES_FAIL_CHECK:-0}" == 0 ]] || return 4
      key="$table|$rule"
      grep -Fqx -- "$key" "$TEST_IPTABLES_RULES" && return 0
      return 1
      ;;
    -D)
      [[ "${TEST_IPTABLES_FAIL_DELETE:-0}" == 0 ]] || return 7
      key="$table|$rule"
      grep -Fqx -- "$key" "$TEST_IPTABLES_RULES" || return 1
      tmp_file="$TEST_IPTABLES_RULES.tmp"
      awk -v key="$key" 'BEGIN { removed=0 } !removed && $0==key { removed=1; next } { print }' "$TEST_IPTABLES_RULES" > "$tmp_file" || return 90
      mv "$tmp_file" "$TEST_IPTABLES_RULES"
      ;;
    -S)
      grep -Fqx -- "$chain" "$TEST_IPTABLES_CHAINS" && return 0
      return 1
      ;;
    -N)
      grep -Fqx -- "$chain" "$TEST_IPTABLES_CHAINS" && return 1
      printf '%s\n' "$chain" >> "$TEST_IPTABLES_CHAINS"
      ;;
    -F)
      tmp_file="$TEST_IPTABLES_RULES.tmp"
      awk -F'|' -v chain="$chain" '$2 !~ ("^" chain "($| )") { print }' "$TEST_IPTABLES_RULES" > "$tmp_file" || return 90
      mv "$tmp_file" "$TEST_IPTABLES_RULES"
      ;;
    -X)
      grep -Fq -- "$table|$chain " "$TEST_IPTABLES_RULES" && return 1
      grep -Fqx -- "$chain" "$TEST_IPTABLES_CHAINS" || return 1
      grep -Fvx -- "$chain" "$TEST_IPTABLES_CHAINS" > "$TEST_IPTABLES_CHAINS.tmp" || :
      mv "$TEST_IPTABLES_CHAINS.tmp" "$TEST_IPTABLES_CHAINS"
      ;;
    -A)
      if [[ "${TEST_IPTABLES_FAIL_APPEND:-}" == "$rule" ]]; then return 23; fi
      printf '%s|%s\n' "$table" "$rule" >> "$TEST_IPTABLES_RULES"
      ;;
    *)
      return 2
      ;;
  esac
}

firewall_reset() {
  : > "$TEST_IPTABLES_RULES"
  : > "$TEST_IPTABLES_CHAINS"
  : > "$TEST_IPTABLES_LOG"
  unset TEST_IPTABLES_FAIL_CHECK TEST_IPTABLES_FAIL_DELETE TEST_IPTABLES_FAIL_APPEND
}
firewall_rule_count() {
  grep -Fxc -- "nat|$1" "$TEST_IPTABLES_RULES" || :
}
firewall_expect_clean() {
  [[ ! -s "$TEST_IPTABLES_RULES" ]] || fail "firewall rollback left active NAT rules"
  [[ ! -s "$TEST_IPTABLES_CHAINS" ]] || fail "firewall rollback left the REDSOCKS chain"
}

# A malicious marker must abort before deleting the currently active policy.
firewall_reset
printf '%s\n' 'nat|PREROUTING -p tcp -j REDSOCKS' > "$TEST_IPTABLES_RULES"
printf '%s\n' 'REDSOCKS' > "$TEST_IPTABLES_CHAINS"
rm -f "$LOCK"
ln -s "$TEST_TMP/missing-marker-target" "$LOCK"
if func_iptables; then fail "dangling set-marker symlink was accepted by firewall setup"; else marker_status=$?; fi
[[ "$marker_status" == 1 ]] || fail "unsafe marker returned status $marker_status"
[[ "$(cat "$TEST_IPTABLES_RULES")" == 'nat|PREROUTING -p tcp -j REDSOCKS' ]] || fail "unsafe marker removed an existing firewall jump"
[[ "$(cat "$TEST_IPTABLES_CHAINS")" == REDSOCKS ]] || fail "unsafe marker removed the existing firewall chain"
[[ ! -s "$TEST_IPTABLES_LOG" ]] || fail "unsafe marker reached iptables before rejection"
[[ ! -e "$TEST_TMP/missing-marker-target" ]] || fail "firewall setup followed a dangling marker symlink"
rm -f "$LOCK"
redsocks_set_marker_ensure || fail "safe marker could not be recreated after symlink rejection"
echo "unsafe Redsocks set marker is rejected before firewall cleanup: PASS"

# Failed downloads must preserve both the old cache and the active firewall policy.
rm -f "$CNZONE_FILE"
printf '%s\n' 'nat|PREROUTING -p tcp -j REDSOCKS' >> "$TEST_IPTABLES_RULES"
printf '%s\n' 'REDSOCKS' >> "$TEST_IPTABLES_CHAINS"
COUNTRY_ZONE_WGET_CALLS=0
COUNTRY_ZONE_STAGE_PATHS=()
wget() {
  [[ "$1" == "-O" && "$3" == "https://www.ipdeny.com/ipblocks/data/countries/cn.zone" ]] || return 97
  local output="$2"
  COUNTRY_ZONE_STAGE_PATHS+=("$output")
  COUNTRY_ZONE_WGET_CALLS=$((COUNTRY_ZONE_WGET_CALLS + 1))
  if [[ "$COUNTRY_ZONE_WGET_CALLS" == 1 ]]; then
    printf '203.0.113.0/24\n' > "$output"
    return 23
  fi
  printf '198.51.100.0/24\n203.0.113.0/24\n' > "$output"
  return 0
}
if func_iptables; then fail "partial country-zone download was accepted"; else zone_status=$?; fi
[[ "$zone_status" == 23 ]] || fail "country-zone download failure status was $zone_status"
[[ ! -e "$CNZONE_FILE" ]] || fail "partial country-zone download replaced the cache"
grep -Fqx 'nat|PREROUTING -p tcp -j REDSOCKS' "$TEST_IPTABLES_RULES" ||
  fail "failed country-zone download removed the active firewall jump"
grep -Fqx 'REDSOCKS' "$TEST_IPTABLES_CHAINS" ||
  fail "failed country-zone download removed the active firewall chain"
shopt -s nullglob
country_zone_stages=( "$REDSOCKS_DIR"/.cn.zone.* )
[[ "${#country_zone_stages[@]}" == 0 ]] || fail "failed country-zone download left a staging file"
shopt -u nullglob
func_iptables || fail "country-zone retry after failed download did not recover"
[[ "$COUNTRY_ZONE_WGET_CALLS" == 2 ]] || fail "partial country-zone cache suppressed the retry"
[[ "${#COUNTRY_ZONE_STAGE_PATHS[@]}" == 2 ]] || fail "failed and successful staging paths were not both observed"
expected_zone_stage_prefix="$REDSOCKS_DIR/.cn.zone.stage.$$."
[[ "${COUNTRY_ZONE_STAGE_PATHS[0]}" == "${expected_zone_stage_prefix}0/file" ]] ||
  fail "failed-download staging path is not scoped to this process ID"
[[ "${COUNTRY_ZONE_STAGE_PATHS[1]}" == "${expected_zone_stage_prefix}0/file" ]] ||
  fail "retry staging path is not scoped to this process ID"
[[ "$TEST_MKTEMP_CALLS" == 0 ]] || fail "firmware country-zone staging called unavailable mktemp"
printf '%s\n' '198.51.100.0/24' '203.0.113.0/24' > "$TEST_TMP/expected-zone"
cmp -s "$CNZONE_FILE" "$TEST_TMP/expected-zone" || fail "completed country-zone cache content mismatch"
shopt -s nullglob
country_zone_stages=( "$REDSOCKS_DIR"/.cn.zone.* )
[[ "${#country_zone_stages[@]}" == 0 ]] || fail "successful country-zone publication left a staging file"
shopt -u nullglob
wget() { printf 'unexpected wget call: %s\n' "$*" >&2; return 98; }
echo "Redsocks country-zone download is staged, atomic and retryable after partial failure: PASS"

# An ipset import error must not delete the live redirect chain or replace its
# currently referenced set. The next invocation must recover atomically.
rm -f "$LOCK"
firewall_reset
printf '%s\n' '192.0.2.0/24' > "$TEST_IPSET_DIR/china"
printf '%s\n' 'nat|PREROUTING -p tcp -j REDSOCKS' > "$TEST_IPTABLES_RULES"
printf '%s\n' 'REDSOCKS' > "$TEST_IPTABLES_CHAINS"
printf '%s\n' '198.51.100.0/24' '203.0.113.0/24' > "$CNZONE_FILE"
TEST_IPSET_FAIL_ADD_ENTRY='203.0.113.0/24'
if func_iptables; then fail "failed staged ipset import was accepted"; else ipset_status=$?; fi
[[ "$ipset_status" == 23 ]] || fail "staged ipset import returned status $ipset_status"
printf '%s\n' '192.0.2.0/24' > "$TEST_TMP/expected-old-ipset"
cmp -s "$TEST_IPSET_DIR/china" "$TEST_TMP/expected-old-ipset" ||
  fail "failed staged import changed the live ipset contents"
grep -Fqx 'nat|PREROUTING -p tcp -j REDSOCKS' "$TEST_IPTABLES_RULES" ||
  fail "failed staged ipset import removed the active firewall jump"
grep -Fqx 'REDSOCKS' "$TEST_IPTABLES_CHAINS" ||
  fail "failed staged ipset import removed the active firewall chain"
[[ ! -e "$LOCK" ]] || fail "failed staged ipset import published its marker"
[[ ! -s "$TEST_IPTABLES_LOG" ]] || fail "failed staged ipset import touched active firewall rules"
shopt -s nullglob
staged_ipsets=( "$TEST_IPSET_DIR"/rs_tmp_* )
[[ "${#staged_ipsets[@]}" == 0 ]] || fail "failed staged ipset import leaked a replacement set"
shopt -u nullglob
unset TEST_IPSET_FAIL_ADD_ENTRY
func_iptables || fail "staged ipset retry did not recover"
cmp -s "$CNZONE_FILE" "$TEST_IPSET_DIR/china" ||
  fail "successful ipset swap did not publish the complete country-zone cache"
[[ "$(firewall_rule_count 'PREROUTING -p tcp -j REDSOCKS')" == 1 ]] ||
  fail "firewall jump was not restored after successful ipset replacement"
[[ "$(stat -c %a "$LOCK")" == 600 ]] || fail "successful ipset replacement did not publish a private marker"
shopt -s nullglob
staged_ipsets=( "$TEST_IPSET_DIR"/rs_tmp_* )
[[ "${#staged_ipsets[@]}" == 0 ]] || fail "successful ipset swap leaked the superseded set"
shopt -u nullglob
echo "Redsocks failed ipset staging preserves the live policy and successful retry swaps atomically: PASS"

# If the cache is missing but the marker survived, force a live-set refresh.
rm -f "$CNZONE_FILE"
wget() {
  [[ "$1" == "-O" && "$3" == "https://www.ipdeny.com/ipblocks/data/countries/cn.zone" ]] || return 97
  printf '%s\n' '100.64.0.0/10' '203.0.113.0/24' > "$2"
  return 0
}
func_iptables || fail "country-zone cache recovery did not refresh an existing marked set"
cmp -s "$CNZONE_FILE" "$TEST_IPSET_DIR/china" ||
  fail "surviving marker suppressed refresh of the rebuilt country-zone cache"
echo "Redsocks cache recovery refreshes ipset even when its marker survives: PASS"

# The marker can outlive the kernel ipset (for example after an external
# firewall/ipset reset). Do not trust it without confirming the named set.
rm -f "$TEST_IPSET_DIR/china"
func_iptables || fail "stale marker did not recreate a missing live ipset"
cmp -s "$CNZONE_FILE" "$TEST_IPSET_DIR/china" ||
  fail "stale marker suppressed recreation of the missing live ipset"
[[ -f "$LOCK" ]] || fail "missing live ipset recovery discarded the persistent marker"
echo "Redsocks stale marker detects and rebuilds a missing live ipset: PASS"

# A failed live-set probe is not permission to replace an existing set. The
# staging rename must collide safely and leave the active firewall untouched.
cp "$TEST_IPSET_DIR/china" "$TEST_TMP/expected-probed-ipset"
before_iptables_log=$(wc -l < "$TEST_IPTABLES_LOG" | tr -d ' ')
TEST_IPSET_FAIL_LIST=china
if func_iptables; then fail "unavailable ipset listing was treated as a missing set"; else ipset_status=$?; fi
[[ "$ipset_status" != 0 ]] || fail "failed ipset listing returned success"
cmp -s "$TEST_IPSET_DIR/china" "$TEST_TMP/expected-probed-ipset" ||
  fail "failed ipset listing replaced the existing set"
[[ -f "$LOCK" ]] || fail "failed ipset listing discarded its valid marker"
[[ "$(wc -l < "$TEST_IPTABLES_LOG" | tr -d ' ')" == "$before_iptables_log" ]] ||
  fail "failed ipset listing touched active firewall rules"
shopt -s nullglob
staged_ipsets=( "$TEST_IPSET_DIR"/rs_tmp_* )
[[ "${#staged_ipsets[@]}" == 0 ]] || fail "failed ipset listing leaked a staging set"
shopt -u nullglob
unset TEST_IPSET_FAIL_LIST
func_iptables || fail "ipset listing retry did not restore firewall policy"
echo "Redsocks failed ipset probes preserve the existing set and firewall: PASS"

# First-time setup has no live set to swap, so the staged set must be renamed.
rm -f "$LOCK" "$TEST_IPSET_DIR/china"
firewall_reset
func_iptables || fail "first-time staged ipset rename failed"
cmp -s "$CNZONE_FILE" "$TEST_IPSET_DIR/china" ||
  fail "first-time ipset rename did not publish the complete cache"
[[ -f "$LOCK" ]] || fail "first-time ipset rename did not publish its marker"
shopt -s nullglob
staged_ipsets=( "$TEST_IPSET_DIR"/rs_tmp_* )
[[ "${#staged_ipsets[@]}" == 0 ]] || fail "first-time ipset rename leaked its staging set"
shopt -u nullglob
echo "Redsocks first-time ipset replacement uses atomic rename: PASS"

wget() { printf 'unexpected wget call: %s\n' "$*" >&2; return 98; }
firewall_reset
printf '%s\n' 'nat|PREROUTING -p tcp -j REDSOCKS' >> "$TEST_IPTABLES_RULES"
ARG2=010.0.0.7
before_log=$(wc -l < "$TEST_IPTABLES_LOG" | tr -d ' ')
if func_iptables; then fail "octal-ambiguous Redsocks REMOTE_IP was accepted"; else firewall_status=$?; fi
[[ "$firewall_status" == 2 ]] || fail "invalid Redsocks REMOTE_IP status was $firewall_status"
[[ "$(wc -l < "$TEST_IPTABLES_LOG" | tr -d ' ')" == "$before_log" ]] || fail "invalid REMOTE_IP changed firewall rules"
[[ "$(firewall_rule_count 'PREROUTING -p tcp -j REDSOCKS')" == 1 ]] || fail "invalid REMOTE_IP removed existing jump"
echo "Redsocks rejects ambiguous REMOTE_IP before cleanup: PASS"

firewall_reset
ARG2=192.0.2.77
if func_iptables; then
  :
else
  firewall_status=$?
  echo "Redsocks firewall command trace after initial setup failure:" >&2
  cat "$TEST_IPTABLES_LOG" >&2
  fail "initial Redsocks firewall setup failed (status=$firewall_status)"
fi
[[ "$(firewall_rule_count 'PREROUTING -p tcp -j REDSOCKS')" == 1 ]] || fail "PREROUTING jump was not installed exactly once"
[[ "$(firewall_rule_count 'OUTPUT -p tcp -j REDSOCKS')" == 1 ]] || fail "OUTPUT jump was not installed exactly once"
[[ "$(firewall_rule_count 'REDSOCKS -p tcp -j REDIRECT --to-ports 12345')" == 1 ]] || fail "redirect rule was not installed exactly once"
printf '%s\n' 'nat|PREROUTING -p tcp -j REDSOCKS' 'nat|PREROUTING -p tcp -j REDSOCKS' 'nat|OUTPUT -p tcp -j REDSOCKS' >> "$TEST_IPTABLES_RULES"
func_iptables || fail "reapplying Redsocks firewall policy failed"
[[ "$(firewall_rule_count 'PREROUTING -p tcp -j REDSOCKS')" == 1 ]] || fail "duplicate PREROUTING jumps survived cleanup"
[[ "$(firewall_rule_count 'OUTPUT -p tcp -j REDSOCKS')" == 1 ]] || fail "duplicate OUTPUT jumps survived cleanup"
[[ "$(firewall_rule_count 'REDSOCKS -p tcp -j REDIRECT --to-ports 12345')" == 1 ]] || fail "duplicate chain rules survived rebuild"
echo "Redsocks firewall reapply drains legacy duplicates and remains idempotent: PASS"

TEST_IPTABLES_FAIL_CHECK=1
if func_iptables; then fail "iptables -C error was treated as an absent rule"; else firewall_status=$?; fi
[[ "$firewall_status" == 4 ]] || fail "iptables -C error status was $firewall_status"
[[ -s "$TEST_IPTABLES_RULES" ]] || fail "check error unexpectedly removed existing firewall state"
unset TEST_IPTABLES_FAIL_CHECK
echo "Redsocks firewall check errors fail closed: PASS"

# Isolate the trace so old successful -N calls cannot mask this failure assertion.
: > "$TEST_IPTABLES_LOG"
TEST_IPTABLES_FAIL_DELETE=1
if func_iptables; then fail "iptables -D error was ignored"; else firewall_status=$?; fi
[[ "$firewall_status" == 7 ]] || fail "iptables -D error status was $firewall_status"
[[ -s "$TEST_IPTABLES_RULES" ]] || fail "delete failure removed prior rules"
if grep -Fq 'nat -N REDSOCKS' "$TEST_IPTABLES_LOG"; then fail "chain was recreated after cleanup failure"; fi
unset TEST_IPTABLES_FAIL_DELETE
echo "Redsocks firewall delete failures block replacement policy: PASS"

firewall_reset
TEST_IPTABLES_FAIL_APPEND='OUTPUT -p tcp -j REDSOCKS'
if func_iptables; then fail "partial jump installation was accepted"; else firewall_status=$?; fi
[[ "$firewall_status" == 23 ]] || fail "iptables append failure status was $firewall_status"
firewall_expect_clean
echo "Redsocks partial firewall setup rolls back before returning failure: PASS"

echo "Redsocks tri-state inventory, bounded stop and fail-closed restart regression: PASS"
