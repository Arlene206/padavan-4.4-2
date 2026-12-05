#!/bin/sh
set -eu

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$SCRIPT_DIR/../../../../" && pwd)
SCRIPT="$ROOT/trunk/user/adguardhome/adguardhome.sh"
TMP_DIR=$(mktemp -d "${TMPDIR:-/tmp}/adguardhome-identity.XXXXXX")
trap 'rm -rf "$TMP_DIR"' EXIT HUP INT TERM

ADG_PROC_ROOT="$TMP_DIR/proc"
ADG_EXECUTABLE="$TMP_DIR/bin/AdGuardHome"
ADG_CONFIG_FILE="$TMP_DIR/adg.sh"
ADG_WORKDIR="$TMP_DIR/work"
mkdir -p "$ADG_PROC_ROOT/123" "$TMP_DIR/bin" "$ADG_WORKDIR"
: > "$ADG_EXECUTABLE"
chmod 755 "$ADG_EXECUTABLE"
: > "$ADG_CONFIG_FILE"
export ADG_PROC_ROOT ADG_EXECUTABLE ADG_CONFIG_FILE ADG_WORKDIR

fail() {
  echo "AdGuardHome process identity regression: FAIL: $*" >&2
  exit 1
}

write_stat() {
  printf '%s (AdGuardHome) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 %s\n' \
    "$1" "${2:-90}" > "$ADG_PROC_ROOT/$1/stat"
}

write_stat 123 90
ln -s "$ADG_EXECUTABLE" "$ADG_PROC_ROOT/123/exe"
printf '%s\000-c\000%s\000-w\000%s\000-v\000' \
  "$ADG_EXECUTABLE" "$ADG_CONFIG_FILE" "$ADG_WORKDIR" > "$ADG_PROC_ROOT/123/cmdline"

# Import only the two production functions under test.
sed -n \
  -e '/^adg_read_process_start_time() {$/,/^}/p' \
  -e '/^adg_process_identity() {$/,/^}/p' \
  -e '/^adg_process_scan_once() {$/,/^}/p' \
  -e '/^adg_lifecycle_lock_path() {$/,/^}/p' \
  -e '/^adg_lifecycle_lock_prepare() {$/,/^}/p' \
  -e '/^adg_lifecycle_lock_execute() {$/,/^}/p' \
  -e '/^adg_lifecycle_lock_run() {$/,/^}/p' \
  "$SCRIPT" > "$TMP_DIR/functions.sh"
[ -s "$TMP_DIR/functions.sh" ] || fail "production helper extraction returned no functions"
. "$TMP_DIR/functions.sh"

readlink() {
  if [ "${ADG_TEST_REUSE_DURING_EXE_LOOKUP:-0}" = 1 ] &&
     [ "$1" = "$ADG_PROC_ROOT/123/exe" ] &&
     [ ! -e "$ADG_TEST_REUSE_TRIGGERED" ]; then
    : > "$ADG_TEST_REUSE_TRIGGERED"
    write_stat 123 91
  fi
  if [ "${ADG_TEST_EXEC_CHANGE_AFTER_FIRST:-0}" = 1 ] &&
     [ "$1" = "$ADG_PROC_ROOT/123/exe" ]; then
    adg_exe_lookups=$(cat "$ADG_TEST_EXE_LOOKUP_COUNT") || return 2
    adg_exe_lookups=$((adg_exe_lookups + 1))
    printf '%s\n' "$adg_exe_lookups" > "$ADG_TEST_EXE_LOOKUP_COUNT"
    if [ "$adg_exe_lookups" -gt 1 ]; then
      printf '%s\n' "$TMP_DIR/replacement/AdGuardHome"
      return 0
    fi
  fi
  /usr/bin/readlink "$@"
}

[ "$(adg_process_identity 123)" = 90 ] || fail "stable process identity was not accepted"
write_stat 123 90
ADG_TEST_REUSE_TRIGGERED="$TMP_DIR/reuse-triggered"
ADG_TEST_EXE_LOOKUP_COUNT="$TMP_DIR/exe-lookup-count"
printf '0\n' > "$ADG_TEST_EXE_LOOKUP_COUNT"
export ADG_TEST_REUSE_TRIGGERED ADG_TEST_EXE_LOOKUP_COUNT
ADG_TEST_REUSE_DURING_EXE_LOOKUP=1
export ADG_TEST_REUSE_DURING_EXE_LOOKUP
if adg_process_identity 123 >/dev/null; then
  fail "PID reuse during executable lookup was accepted"
else
  status=$?
fi
[ "$status" -eq 1 ] || fail "PID reuse returned $status instead of replaced-identity status 1"
[ -e "$ADG_TEST_REUSE_TRIGGERED" ] || fail "PID reuse injection did not run"
[ "$(cat "$ADG_PROC_ROOT/123/stat" | awk '{print $NF}')" = 91 ] ||
  fail "PID-reuse start_time fixture was not installed"

# execve() keeps PID start_time constant. Switch the reported executable only
# for the final readlink after argv validation and require the mixed scan to fail.
write_stat 123 92
ADG_TEST_REUSE_DURING_EXE_LOOKUP=0
ADG_TEST_EXEC_CHANGE_AFTER_FIRST=1
export ADG_TEST_REUSE_DURING_EXE_LOOKUP ADG_TEST_EXEC_CHANGE_AFTER_FIRST
printf '0\n' > "$ADG_TEST_EXE_LOOKUP_COUNT"
if adg_process_identity 123 >/dev/null; then
  fail "execve during argv validation was accepted with an unchanged start_time"
else
  status=$?
fi
[ "$status" -eq 1 ] || fail "execve race returned $status instead of identity mismatch status 1"
[ "$(cat "$ADG_TEST_EXE_LOOKUP_COUNT")" -eq 2 ] || fail "final executable recheck did not run"
echo "AdGuardHome rechecks executable path after argv validation to reject execve races: PASS"
[ "$(cat "$ADG_PROC_ROOT/123/stat" | awk '{print $NF}')" = 92 ] ||
  fail "execve-race start_time fixture was not installed"
ADG_TEST_EXEC_CHANGE_AFTER_FIRST=0
write_stat 123 91
export ADG_TEST_EXEC_CHANGE_AFTER_FIRST

# Process inventory must work when ash omits CONFIG_ASH_CMDCMD. ls, awk and
# grep remain external applets and are validated by their real invocations.
(
  command() { return 127; }
  adg_process_scan_once 123 || fail "process scan required the optional command builtin"
  [ "$adg_process_pids" = 123 ] || fail "process scan lost the exact daemon PID without command builtin"
)

# Lifecycle locking also invokes flock directly and reports a genuinely
# missing applet immediately instead of waiting through the contention timeout.
ADG_TEST_LOCK="$TMP_DIR/.adguardhome.lifecycle.lock"
adg_lifecycle_lock_path() { printf '%s\\n' "$ADG_TEST_LOCK"; }
adg_lifecycle_lock_prepare() { :; }
adg_lifecycle_locked_action() { [ "$1" = start ]; }
(
  command() { return 127; }
  adg_lifecycle_lock_run start 0 || fail "lifecycle lock required the optional command builtin"
)
(
  flock() { return 127; }
  if adg_lifecycle_lock_execute "$ADG_TEST_LOCK" 0 adg_lifecycle_locked_action start; then
    fail "lifecycle lock accepted a missing flock applet"
  else
    missing_flock_status=$?
  fi
  [ "$missing_flock_status" -eq 127 ] || fail "missing flock status changed to $missing_flock_status"
  if ( : >&9 ) 2>/dev/null; then fail "FD 9 leaked after missing flock"; fi
)
[ "$(cat "$ADG_PROC_ROOT/123/stat" | awk '{print $NF}')" = 91 ] ||
  fail "restored PID-reuse start_time fixture was not preserved"

echo "AdGuardHome start_time is sampled before and after executable/argv validation: PASS"
