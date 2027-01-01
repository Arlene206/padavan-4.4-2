#!/bin/sh
set -eu
TEST_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
SCRIPT="$TEST_DIR/../transmission.sh"
TMP_DIR=$(mktemp -d "${TMPDIR:-/tmp}/transmission-stop-pids.XXXXXX")
trap 'rm -rf "$TMP_DIR"' 0
trap 'exit 1' HUP INT TERM
fail() { echo "Transmission stop process-identity regression: FAIL: $*" >&2; exit 1; }
sed '/^[[:space:]]*case "\${1:-}" in/,$d' "$SCRIPT" > "$TMP_DIR/functions.sh"
[ -s "$TMP_DIR/functions.sh" ] || fail "could not extract lifecycle functions"
if grep -F 'case "${1:-}" in' "$TMP_DIR/functions.sh" >/dev/null; then
    fail "lifecycle argument validation must not be sourced by the regression"
fi
. "$TMP_DIR/functions.sh"
TEST_PROC_ROOT="$TMP_DIR/proc"
TEST_BIN="$TMP_DIR/bin/transmission-daemon"
TEST_SPOOF_BIN="/bin/sleep"
TEST_CONFIG_DIR="$TMP_DIR/storage/config"
TEST_OTHER_CONFIG_DIR="$TMP_DIR/storage/manual-config"
DIR_LINK="$TMP_DIR/storage"
SVC_PATH="$TEST_BIN"
TRANSMISSION_PROC_ROOT="$TEST_PROC_ROOT"
export DIR_LINK SVC_PATH TRANSMISSION_PROC_ROOT
mkdir -p "$TEST_PROC_ROOT" "$TMP_DIR/bin" "$TEST_CONFIG_DIR" "$TEST_OTHER_CONFIG_DIR"
: > "$TEST_BIN"; chmod 755 "$TEST_BIN"
EVENTS="$TMP_DIR/events"; : > "$EVENTS"
TEST_EXE_REUSE_TRIGGERED="$TMP_DIR/exe-reuse-triggered"
TEST_FULL_SCAN_REUSE_TRIGGERED="$TMP_DIR/full-scan-reuse-triggered"
TEST_FULL_SCAN_NONMATCH_TRIGGERED="$TMP_DIR/full-scan-nonmatch-triggered"
TEST_EXE_REUSE_ON_STAT=0
TEST_FULL_SCAN_REUSE_ON_STAT=0
TEST_FULL_SCAN_NONMATCH_ON_STAT=0
TEST_TERM_STUCK=0; TEST_SIGNAL_FAILURE=0
logger() {
  :
}
sleep() { :; }

# The firmware image has hexdump but deliberately does not ship od. Keep the
# production path honest while using host coreutils only to implement the test
# double's byte-to-hex output.
od() { return 127; }
hexdump() {
  [ "$#" -eq 4 ] && [ "$1" = "-v" ] && [ "$2" = "-e" ] &&
    [ "$3" = '1/1 "%02x"' ] || return 2
  /usr/bin/od -A n -v -t x1 "$4"
}
stat() {
  if [ "${TEST_FULL_SCAN_REUSE_ON_STAT:-0}" = 1 ] &&
     [ "${4:-}" = "$TRANSMISSION_PROC_ROOT/124/exe" ] &&
     [ ! -e "$TEST_FULL_SCAN_REUSE_TRIGGERED" ]; then
    : > "$TEST_FULL_SCAN_REUSE_TRIGGERED"
    printf '%s (%s) S 1 1 1 0 -1 0 0 0 0 0 0 0 0 0 0 0 1 0 %s\n' \
      123 transmission-daemon 7103 > "$TRANSMISSION_PROC_ROOT/123/stat"
  fi
  if [ "${TEST_FULL_SCAN_NONMATCH_ON_STAT:-0}" = 1 ] &&
     [ "${4:-}" = "$TRANSMISSION_PROC_ROOT/124/exe" ] &&
     [ ! -e "$TEST_FULL_SCAN_NONMATCH_TRIGGERED" ]; then
    : > "$TEST_FULL_SCAN_NONMATCH_TRIGGERED"
    ln -sfn "$TEST_SPOOF_BIN" "$TRANSMISSION_PROC_ROOT/123/exe"
  fi
  if [ "${TEST_EXE_REUSE_ON_STAT:-0}" = 1 ] &&
     [ "${4:-}" = "$TRANSMISSION_PROC_ROOT/123/exe" ] &&
     [ ! -e "$TEST_EXE_REUSE_TRIGGERED" ]; then
    : > "$TEST_EXE_REUSE_TRIGGERED"
    printf '%s (%s) S 1 1 1 0 -1 0 0 0 0 0 0 0 0 0 0 0 1 0 %s\n' \
      123 transmission-daemon 7102 > "$TRANSMISSION_PROC_ROOT/123/stat"
  fi
  /usr/bin/stat "$@"
}
kill() {
  [ "$#" -eq 2 ] || return 1
  printf '%s %s\n' "$1" "$2" >> "$EVENTS"
  case "$1" in
    -TERM) [ "$TEST_SIGNAL_FAILURE" -eq 0 ] || return 77; if [ "$TEST_TERM_STUCK" -eq 0 ]; then rm -rf "$TEST_PROC_ROOT/$2"; fi ;;
    -9) rm -rf "$TEST_PROC_ROOT/$2" ;;
    *) return 1 ;;
  esac
  return 0
}
make_proc() {
  pid=$1; comm=$2; exe=$3; start=$4; config_dir=${5:-$TEST_CONFIG_DIR}
  mkdir -p "$TEST_PROC_ROOT/$pid/fd"
  ln -s "$exe" "$TEST_PROC_ROOT/$pid/exe"
  ln -s "$config_dir" "$TEST_PROC_ROOT/$pid/fd/5"
  printf '%s (%s) S 1 1 1 0 -1 0 0 0 0 0 0 0 0 0 0 0 1 0 %s\n' "$pid" "$comm" "$start" > "$TEST_PROC_ROOT/$pid/stat"
  printf '%s\000' "$TEST_BIN" "-g" "/proc/self/fd/5/." \
    "-P" "51413" "-p" "9091" "-e" "/proc/self/fd/3" \
    "-x" "/proc/self/fd/5/./transmission.pid" > "$TEST_PROC_ROOT/$pid/cmdline"
}
reset_state() {
  rm -rf "$TEST_PROC_ROOT"; mkdir -p "$TEST_PROC_ROOT"
  : > "$EVENTS"; rm -f "$TEST_EXE_REUSE_TRIGGERED" "$TEST_FULL_SCAN_REUSE_TRIGGERED" "$TEST_FULL_SCAN_NONMATCH_TRIGGERED"
  TEST_EXE_REUSE_ON_STAT=0
  TEST_FULL_SCAN_REUSE_ON_STAT=0
  TEST_FULL_SCAN_NONMATCH_ON_STAT=0
  TEST_TERM_STUCK=0; TEST_SIGNAL_FAILURE=0
  make_proc 1 init "$TEST_SPOOF_BIN" 1001
}
# A missing or non-executable replacement must be rejected before stop.
# The non-executable fixture deliberately retains a stable inode, so the
# existing process inventory still recognizes the running daemon.
reset_state
make_proc 123 transmission-daemon "$TEST_BIN" 6051
SVC_PATH="$TMP_DIR/missing/transmission-daemon"
if func_restart > "$TMP_DIR/missing-restart.out" 2>&1; then
  fail "restart accepted a missing replacement executable"
else
  restart_status=$?
fi
[ "$restart_status" -eq 127 ] || fail "missing replacement returned the wrong status ($restart_status)"
[ -d "$TEST_PROC_ROOT/123" ] || fail "missing replacement stopped the active daemon"
[ ! -s "$EVENTS" ] || fail "missing replacement sent a signal before failing"

: > "$TMP_DIR/non-executable-transmission"
chmod 644 "$TMP_DIR/non-executable-transmission"
reset_state
SVC_PATH="$TMP_DIR/non-executable-transmission"
make_proc 123 transmission-daemon "$SVC_PATH" 6052
if func_restart > "$TMP_DIR/non-executable-restart.out" 2>&1; then
  fail "restart accepted a non-executable replacement"
else
  restart_status=$?
fi
[ "$restart_status" -eq 127 ] || fail "non-executable replacement returned the wrong status ($restart_status)"
[ -d "$TEST_PROC_ROOT/123" ] || fail "non-executable replacement stopped the active daemon"
[ ! -s "$EVENTS" ] || fail "non-executable replacement sent a signal before failing"
echo "Transmission restart preserves the live daemon when replacement executable is unavailable: PASS"

# Direct start must reject an unusable image before storage setup or NVRAM reads.
reset_state
SVC_PATH="$TMP_DIR/non-executable-transmission"
(
  transmission_require_storage_root() {
    printf '%s\n' storage-root >> "$EVENTS"
    return 0
  }
  if func_start > "$TMP_DIR/non-executable-start.out" 2>&1; then
    start_status=0
  else
    start_status=$?
  fi
  [ "$start_status" -eq 127 ] || exit 1
  [ ! -s "$EVENTS" ] || exit 1
) || fail "direct start reached storage setup with a non-executable image"
echo "Transmission direct start rejects non-executable image before storage mutation: PASS"
SVC_PATH="$TEST_BIN"

reset_state
# A zero start_time is not a usable Transmission process-generation token.
make_proc 123 transmission-daemon "$TEST_BIN" 0
if transmission_proc_stat 123; then zero_parse_status=0; else zero_parse_status=$?; fi
[ "$zero_parse_status" -eq 2 ] || fail "zero start_time was not classified as UNKNOWN ($zero_parse_status)"
if transmission_process_state; then zero_state_status=0; else zero_state_status=$?; fi
[ "$zero_state_status" -eq 2 ] || fail "zero-generation Transmission process was not UNKNOWN ($zero_state_status)"
if func_status > "$TMP_DIR/zero-start-status.out"; then fail "status accepted zero-generation process"; else zero_status=$?; fi
[ "$zero_status" -eq 2 ] || fail "status did not preserve UNKNOWN for zero start_time ($zero_status)"
if func_stop > "$TMP_DIR/zero-start-stop.out"; then fail "stop accepted zero-generation process identity"; else zero_stop_status=$?; fi
[ "$zero_stop_status" -eq 2 ] || fail "stop did not fail closed on zero start_time ($zero_stop_status)"
[ ! -s "$EVENTS" ] || fail "zero-generation Transmission process received a signal"
echo "Transmission zero process start-time fails closed without signalling: PASS"
reset_state
make_proc 123 transmission-daemon "$TEST_BIN" 2001
make_proc 456 transmission-daemon "$TEST_SPOOF_BIN" 2002
if transmission_process_state; then state=0; else state=$?; fi
[ "$state" -eq 0 ] || fail "exact executable was not inventoried (state=$state)"
[ "$transmission_process_pids" = "123:2001" ] || fail "spoofed executable entered snapshot: $transmission_process_pids"
func_status || fail "status did not report the exact managed daemon as running"
(
	# Firmware ash may omit CONFIG_ASH_CMDCMD; direct stat invocation below
	# must still build the checked Transmission process snapshot.
	command() { return 127; }
	if transmission_process_state; then no_command_status=0; else no_command_status=$?; fi
	[ "$no_command_status" -eq 0 ] || fail "process inventory required optional command builtin ($no_command_status)"
	[ "$transmission_process_pids" = "123:2001" ] || fail "process identity changed without command builtin"
)
func_start > "$TMP_DIR/already-running.out" || fail "start did not recognize the exact running daemon"
[ ! -s "$EVENTS" ] || fail "start signalled an existing daemon"
func_stop > "$TMP_DIR/graceful.out" || fail "graceful stop failed"
[ "$(cat "$EVENTS")" = "-TERM 123" ] || fail "unexpected signals: $(cat "$EVENTS")"
[ -d "$TEST_PROC_ROOT/456" ] || fail "comm-spoofed process was removed"
echo "Transmission stop signals exact executable/start-time snapshot: PASS"
reset_state
make_proc 456 transmission-daemon "$TEST_SPOOF_BIN" 3001
if func_status > "$TMP_DIR/spoof-status.out"; then fail "status accepted a process-name spoof"; else state=$?; fi
[ "$state" -eq 1 ] || fail "spoof-only status should be confirmed ABSENT ($state)"
func_stop > "$TMP_DIR/spoof.out" || fail "spoof-only state should be a clean no-op"
[ ! -s "$EVENTS" ] || fail "signal sent to comm-spoofed process"
echo "Transmission process-name spoof rejection: PASS"

# A second process with the exact same executable but a different config root
# must not enter the managed service snapshot or receive lifecycle signals.
reset_state
make_proc 123 transmission-daemon "$TEST_BIN" 3101 "$TEST_OTHER_CONFIG_DIR"
if transmission_process_state; then state=0; else state=$?; fi
[ "$state" -eq 1 ] || fail "same-binary process with a different config directory was accepted (state=$state)"
func_stop > "$TMP_DIR/other-config-stop.out" || fail "other-config process should be a no-op stop"
[ ! -s "$EVENTS" ] || fail "same-binary process on another config directory received a signal"
[ -d "$TEST_PROC_ROOT/123" ] || fail "unmanaged same-binary process was removed"
echo "Transmission excludes same-binary instances on another config directory: PASS"

# A live matching executable whose pinned config fd cannot be resolved is UNKNOWN.
reset_state
make_proc 123 transmission-daemon "$TEST_BIN" 3201
rm "$TEST_PROC_ROOT/123/fd/5"
ln -s "$TMP_DIR/missing-config" "$TEST_PROC_ROOT/123/fd/5"
if transmission_process_state; then state=0; else state=$?; fi
[ "$state" -eq 2 ] || fail "unreadable config fd should make identity UNKNOWN ($state)"
if func_status > "$TMP_DIR/unreadable-config-status.out"; then fail "status accepted an unreadable config fd"; else state=$?; fi
[ "$state" -eq 2 ] || fail "status should preserve UNKNOWN for an unreadable config fd ($state)"
if func_stop > "$TMP_DIR/unreadable-config-stop.out"; then fail "stop accepted an unreadable config fd"; else state=$?; fi
[ "$state" -eq 2 ] || fail "stop should fail closed on unreadable config fd ($state)"
[ ! -s "$EVENTS" ] || fail "process with unreadable config fd received a signal"
echo "Transmission unreadable config fd fails closed: PASS"

# Same executable and config directory do not prove this is the managed daemon:
# a manual instance can redirect its log or pidfile while retaining those two
# identity markers.
reset_state
make_proc 123 transmission-daemon "$TEST_BIN" 3202
printf '%s\000' "$TEST_BIN" "-g" "/proc/self/fd/5/." \
  "-e" "/tmp/manual.log" "-x" "/tmp/manual.pid" > "$TEST_PROC_ROOT/123/cmdline"
if transmission_process_state; then state=0; else state=$?; fi
[ "$state" -eq 1 ] || fail "same-binary/config process with different launch arguments was accepted ($state)"
func_stop > "$TMP_DIR/other-argv-stop.out" || fail "different-argv process should be a no-op stop"
[ ! -s "$EVENTS" ] || fail "same-binary/config process with different launch arguments received a signal"
echo "Transmission excludes same-binary/config instances with different launch arguments: PASS"

# A process may carry the pinned argv fragments and fd 5 while an earlier
# config-dir or a later path option changes what Transmission actually uses.
# Every such instance is a definite non-match and must never be signalled.
for override_kind in earlier-config-dir duplicate-config-dir long-config-dir duplicate-logfile long-logfile duplicate-pid-file long-pid-file download-dir long-download-dir watch-dir long-watch-dir incomplete-dir no-incomplete-dir; do
  reset_state
  make_proc 123 transmission-daemon "$TEST_BIN" 3204
  case "$override_kind" in
    earlier-config-dir)
      printf '%s\000' "$TEST_BIN" "-g" "/tmp/unmanaged-config" "-g" "/proc/self/fd/5/." "-P" "51413" "-p" "9091" "-e" "/proc/self/fd/3" "-x" "/proc/self/fd/5/./transmission.pid" > "$TEST_PROC_ROOT/123/cmdline"
      ;;
    duplicate-config-dir) printf '%s\000' "-g" "/tmp/unmanaged-config" >> "$TEST_PROC_ROOT/123/cmdline" ;;
    long-config-dir) printf '%s\000' "--config-dir" "/tmp/unmanaged-config" >> "$TEST_PROC_ROOT/123/cmdline" ;;
    duplicate-logfile) printf '%s\000' "-e" "/tmp/unmanaged.log" >> "$TEST_PROC_ROOT/123/cmdline" ;;
    long-logfile) printf '%s\000' "--logfile" "/tmp/unmanaged.log" >> "$TEST_PROC_ROOT/123/cmdline" ;;
    duplicate-pid-file) printf '%s\000' "-x" "/tmp/unmanaged.pid" >> "$TEST_PROC_ROOT/123/cmdline" ;;
    long-pid-file) printf '%s\000' "--pid-file" "/tmp/unmanaged.pid" >> "$TEST_PROC_ROOT/123/cmdline" ;;
    download-dir) printf '%s\000' "-w" "/tmp/unmanaged-downloads" >> "$TEST_PROC_ROOT/123/cmdline" ;;
    long-download-dir) printf '%s\000' "--download-dir" "/tmp/unmanaged-downloads" >> "$TEST_PROC_ROOT/123/cmdline" ;;
    watch-dir) printf '%s\000' "-c" "/tmp/unmanaged-watch" >> "$TEST_PROC_ROOT/123/cmdline" ;;
    long-watch-dir) printf '%s\000' "--watch-dir" "/tmp/unmanaged-watch" >> "$TEST_PROC_ROOT/123/cmdline" ;;
    incomplete-dir) printf '%s\000' "--incomplete-dir" "/tmp/unmanaged-incomplete" >> "$TEST_PROC_ROOT/123/cmdline" ;;
    no-incomplete-dir) printf '%s\000' "--no-incomplete-dir" >> "$TEST_PROC_ROOT/123/cmdline" ;;
  esac
  if transmission_process_state; then
    fail "Transmission accepted $override_kind process options"
  else
    override_state=$?
  fi
  [ "$override_state" -eq 1 ] || fail "$override_kind should be a definite non-match ($override_state)"
  func_stop > "$TMP_DIR/$override_kind-stop.out" || fail "$override_kind should be a no-op stop"
  [ ! -s "$EVENTS" ] || fail "$override_kind process received a lifecycle signal"
  [ -d "$TEST_PROC_ROOT/123" ] || fail "$override_kind process was removed"
done
echo "Transmission rejects duplicate identity and storage path option overrides: PASS"

# A live matching executable whose cmdline cannot be read is UNKNOWN.
reset_state
make_proc 123 transmission-daemon "$TEST_BIN" 3203
rm "$TEST_PROC_ROOT/123/cmdline"
if transmission_process_state; then state=0; else state=$?; fi
[ "$state" -eq 2 ] || fail "unreadable cmdline should make identity UNKNOWN ($state)"
if func_stop > "$TMP_DIR/unreadable-cmdline-stop.out"; then fail "stop accepted an unreadable cmdline"; else state=$?; fi
[ "$state" -eq 2 ] || fail "stop should fail closed on unreadable cmdline ($state)"
[ ! -s "$EVENTS" ] || fail "process with unreadable cmdline received a signal"
echo "Transmission unreadable cmdline fails closed: PASS"

reset_state
make_proc 123 transmission-daemon "$TEST_BIN" 4001
if transmission_process_identity_matches 123 3999; then fail "stale start time was accepted"; else status=$?; fi
[ "$status" -eq 2 ] || fail "PID generation change should be UNKNOWN, not a definite non-match"
if transmission_signal_identity HUP 123 3999; then
  fail "stale generation was treated as a verified signal target"
else
  signal_status=$?
fi
[ "$signal_status" -eq 2 ] || fail "stale generation did not fail closed at the signal boundary ($signal_status)"
[ ! -s "$EVENTS" ] || fail "stale PID snapshot signalled a replacement process"
echo "Transmission PID reuse/start-time fencing: PASS"
reset_state
make_proc 123 transmission-daemon "$TEST_BIN" 7101
TEST_EXE_REUSE_ON_STAT=1
if transmission_signal_identity HUP 123 7101; then
  fail "a PID generation changed during executable lookup but was accepted for signalling"
else
  execve_race_status=$?
fi
[ "$execve_race_status" -eq 2 ] || fail "exec-time PID generation change did not fail closed ($execve_race_status)"
[ -e "$TEST_EXE_REUSE_TRIGGERED" ] || fail "PID-reuse injection did not run during executable lookup"
[ ! -s "$EVENTS" ] || fail "replacement Transmission process received a signal"
transmission_proc_stat 123 || fail "replacement process stat fixture is unreadable"
[ "$transmission_stat_start_time" = 7102 ] || fail "PID-reuse fixture did not install replacement start_time"
echo "Transmission revalidates start_time after executable lookup before PID-scoped signals: PASS"
reset_state
make_proc 123 transmission-daemon "$TEST_BIN" 7201
make_proc 124 transmission-daemon "$TEST_BIN" 7202
TEST_FULL_SCAN_REUSE_ON_STAT=1
if transmission_process_state_once; then
  full_scan_state=0
else
  full_scan_state=$?
fi
[ -e "$TEST_FULL_SCAN_REUSE_TRIGGERED" ] || fail "late-PID generation-reuse injection did not run"
[ "$full_scan_state" -eq 2 ] || fail "full procfs scan accepted a recycled earlier PID ($full_scan_state)"
transmission_proc_stat 123 || fail "recycled PID stat fixture is unreadable"
[ "$transmission_stat_start_time" = 7103 ] || fail "late-PID fixture did not install the replacement start_time"
[ -z "$transmission_process_pids" ] || fail "UNKNOWN full-scan snapshot published a partial PID list: $transmission_process_pids"
echo "Transmission full procfs scan revalidates original PID generations: PASS"
reset_state
make_proc 123 transmission-daemon "$TEST_BIN" 7201
make_proc 124 transmission-daemon "$TEST_BIN" 7202
TEST_FULL_SCAN_NONMATCH_ON_STAT=1
if transmission_process_state_once; then
  nonmatch_scan_state=0
else
  nonmatch_scan_state=$?
fi
[ -e "$TEST_FULL_SCAN_NONMATCH_TRIGGERED" ] || fail "late unrelated-image injection did not run"
[ "$nonmatch_scan_state" -eq 0 ] || fail "definite unrelated PID reuse poisoned the complete inventory ($nonmatch_scan_state)"
[ "$transmission_process_pids" = "124:7202" ] || fail "scan did not retain only the remaining verified daemon: $transmission_process_pids"
[ "$TEST_PROC_ROOT/123/exe" -ef "$TEST_SPOOF_BIN" ] || fail "unrelated executable was not installed on the stale PID"
transmission_signal_snapshot TERM "$transmission_process_pids" || fail "remaining verified daemon could not be signalled"
[ "$(cat "$EVENTS")" = "-TERM 124" ] || fail "late scan signalled a recycled PID or missed the valid daemon: $(cat "$EVENTS")"
echo "Transmission late unrelated PID reuse is skipped while remaining verified daemon is signalled: PASS"
reset_state
make_proc 123 transmission-daemon "$TEST_BIN" 5001
TEST_TERM_STUCK=1
func_stop > "$TMP_DIR/timeout.out" || fail "SIGKILL fallback did not confirm process absence"
[ "$(cat "$EVENTS")" = "$(printf '%s\n' '-TERM 123' '-9 123')" ] || fail "unexpected TERM/KILL sequence: $(cat "$EVENTS")"
echo "Transmission bounded TERM/KILL identity revalidation: PASS"
reset_state
make_proc 123 transmission-daemon "$TEST_BIN" 6001
TEST_SIGNAL_FAILURE=1
if func_stop > "$TMP_DIR/signal-failure.out"; then fail "failed TERM was reported as success"; else status=$?; fi
[ "$status" -eq 77 ] || fail "TERM failure status was not propagated ($status)"
[ -d "$TEST_PROC_ROOT/123" ] || fail "fixture unexpectedly disappeared after failed TERM"
[ "$(cat "$EVENTS")" = "-TERM 123" ] || fail "unexpected signal after failed TERM"
reset_state
if transmission_process_state; then state=0; else state=$?; fi
[ "$state" -eq 1 ] || fail "clean process inventory should be ABSENT ($state)"
TRANSMISSION_PROC_ROOT="$TMP_DIR/missing-proc"; export TRANSMISSION_PROC_ROOT
if func_stop > "$TMP_DIR/missing-proc.out"; then fail "stop succeeded with missing procfs"; else status=$?; fi
[ "$status" -eq 2 ] || fail "missing procfs should fail closed ($status)"
[ ! -s "$EVENTS" ] || fail "signal sent with missing procfs"
TRANSMISSION_PROC_ROOT="$TEST_PROC_ROOT"; export TRANSMISSION_PROC_ROOT
reset_state
mkdir -p "$TEST_PROC_ROOT/701"
printf 'malformed process stat\n' > "$TEST_PROC_ROOT/701/stat"
if transmission_process_state; then state=0; else state=$?; fi
[ "$state" -eq 2 ] || fail "malformed procfs entry should be UNKNOWN ($state)"
if func_start > "$TMP_DIR/malformed-start.out"; then fail "start accepted an UNKNOWN process inventory"; else status=$?; fi
[ "$status" -eq 2 ] || fail "start should fail closed when procfs is malformed ($status)"
if func_stop > "$TMP_DIR/malformed.out"; then fail "stop succeeded with malformed procfs"; else status=$?; fi
[ "$status" -eq 2 ] || fail "malformed procfs should fail closed ($status)"
[ ! -s "$EVENTS" ] || fail "signal sent with malformed procfs"
echo "Transmission incomplete procfs inventory fails closed: PASS"
if grep -F 'pidof transmission-daemon' "$SCRIPT" >/dev/null 2>&1; then fail "pidof process-name lookup remains"; fi
if grep -F 'killall' "$SCRIPT" >/dev/null 2>&1; then fail "process-name-wide signaling remains"; fi
echo "Transmission PID-only lifecycle control removed: PASS"

# Exercise a detached child becoming visible just after the initial stop.
ROLLBACK_LOG="$TMP_DIR/start-rollback.log"
: > "$ROLLBACK_LOG"
logger() { printf '%s\n' "$*" >> "$ROLLBACK_LOG"; }
TEST_ROLLBACK_CALLS=0
TEST_ROLLBACK_STOP_STATUS=0
TEST_ROLLBACK_SCAN_CALLS=0
TEST_ROLLBACK_SLEEP_CALLS=0
TEST_ROLLBACK_SCENARIO=late_child
func_stop()
{
	TEST_ROLLBACK_CALLS=$((TEST_ROLLBACK_CALLS + 1))
	return "$TEST_ROLLBACK_STOP_STATUS"
}
transmission_process_state()
{
	TEST_ROLLBACK_SCAN_CALLS=$((TEST_ROLLBACK_SCAN_CALLS + 1))
	case "$TEST_ROLLBACK_SCENARIO:$TEST_ROLLBACK_SCAN_CALLS" in
		late_child:1) return 0 ;;
		unknown:1) return 2 ;;
		stubborn:*) return 0 ;;
		*) return 1 ;;
	esac
}
sleep()
{
	TEST_ROLLBACK_SLEEP_CALLS=$((TEST_ROLLBACK_SLEEP_CALLS + 1))
	return 0
}
if transmission_start_rollback 2; then rollback_status=0; else rollback_status=$?; fi
[ "$rollback_status" -eq 2 ] && [ "$TEST_ROLLBACK_CALLS" -eq 2 ] &&
[ "$TEST_ROLLBACK_SCAN_CALLS" -eq 4 ] && [ "$TEST_ROLLBACK_SLEEP_CALLS" -eq 3 ] ||
	fail "late child was not stopped through all three grace probes"
grep -F "Startup rollback confirmed daemon absence after grace window" "$ROLLBACK_LOG" >/dev/null ||
	fail "late-child rollback did not confirm stable absence"

# UNKNOWN remains sticky even when later scans report ABSENT.
TEST_ROLLBACK_SCENARIO=unknown
TEST_ROLLBACK_CALLS=0
TEST_ROLLBACK_SCAN_CALLS=0
TEST_ROLLBACK_SLEEP_CALLS=0
TEST_ROLLBACK_STOP_STATUS=23
if transmission_start_rollback 1; then rollback_status=0; else rollback_status=$?; fi
[ "$rollback_status" -eq 1 ] && [ "$TEST_ROLLBACK_CALLS" -eq 1 ] &&
[ "$TEST_ROLLBACK_SCAN_CALLS" -eq 3 ] && [ "$TEST_ROLLBACK_SLEEP_CALLS" -eq 3 ] ||
	fail "UNKNOWN rollback scan did not retain the primary error and complete grace probes"
grep -F "Startup rollback could not confirm daemon absence (status=23 state=1 unknown=1)" "$ROLLBACK_LOG" >/dev/null ||
	fail "later ABSENT samples incorrectly erased an UNKNOWN grace sample"

# A process that survives each cleanup retry remains explicitly unconfirmed.
TEST_ROLLBACK_SCENARIO=stubborn
TEST_ROLLBACK_CALLS=0
TEST_ROLLBACK_SCAN_CALLS=0
TEST_ROLLBACK_SLEEP_CALLS=0
if transmission_start_rollback 2; then rollback_status=0; else rollback_status=$?; fi
[ "$rollback_status" -eq 2 ] && [ "$TEST_ROLLBACK_CALLS" -eq 4 ] &&
[ "$TEST_ROLLBACK_SCAN_CALLS" -eq 6 ] && [ "$TEST_ROLLBACK_SLEEP_CALLS" -eq 3 ] ||
	fail "persistent late daemon did not receive bounded repeated cleanup"
grep -F "Startup rollback could not confirm daemon absence (status=23 state=0 unknown=0)" "$ROLLBACK_LOG" >/dev/null ||
	fail "persistent late daemon was incorrectly reported absent"
logger() { :; }
echo "Transmission detached-start rollback stops late children and fails closed on unknown inventory: PASS"
