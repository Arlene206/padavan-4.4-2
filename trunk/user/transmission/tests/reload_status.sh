#!/bin/sh
set -eu
TEST_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
SCRIPT="$TEST_DIR/../transmission.sh"
TMP_DIR=$(mktemp -d "${TMPDIR:-/tmp}/transmission-reload.XXXXXX")
trap 'rm -rf "$TMP_DIR"' 0
trap 'exit 1' HUP INT TERM
fail() { echo "Transmission reload process-identity regression: FAIL: $*" >&2; exit 1; }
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
TEST_OTHER_CONFIG_DIR="$TMP_DIR/storage/other-config"
DIR_LINK="$TMP_DIR/storage"
SVC_PATH="$TEST_BIN"
TRANSMISSION_PROC_ROOT="$TEST_PROC_ROOT"
export DIR_LINK SVC_PATH TRANSMISSION_PROC_ROOT
mkdir -p "$TEST_PROC_ROOT" "$TMP_DIR/bin" "$TEST_CONFIG_DIR" "$TEST_OTHER_CONFIG_DIR"
: > "$TEST_BIN"; chmod 755 "$TEST_BIN"
EVENTS="$TMP_DIR/events"; : > "$EVENTS"
MOCK_SIGNAL_STATUS=0
logger() { :; }
kill() {
  [ "$#" -eq 2 ] || return 1
  printf '%s %s\n' "$1" "$2" >> "$EVENTS"
  return "$MOCK_SIGNAL_STATUS"
}
make_proc() {
  pid=$1; comm=$2; exe=$3; start=$4; config_dir=${5:-$TEST_CONFIG_DIR}
  mkdir -p "$TEST_PROC_ROOT/$pid/fd"
  ln -s "$exe" "$TEST_PROC_ROOT/$pid/exe"
  ln -s "$config_dir" "$TEST_PROC_ROOT/$pid/fd/5"
  printf '%s\000' "$TEST_BIN" \
    -g /proc/self/fd/5/. -P 9091 -p 9092 \
    -e /proc/self/fd/3 -x /proc/self/fd/5/./transmission.pid \
    > "$TEST_PROC_ROOT/$pid/cmdline"
  printf '%s (%s) S 1 1 1 0 -1 0 0 0 0 0 0 0 0 0 0 0 1 0 %s\n' "$pid" "$comm" "$start" > "$TEST_PROC_ROOT/$pid/stat"
}
reset_state() {
  rm -rf "$TEST_PROC_ROOT"; mkdir -p "$TEST_PROC_ROOT"
  : > "$EVENTS"; MOCK_SIGNAL_STATUS=0
  make_proc 1 init "$TEST_SPOOF_BIN" 1001
}
reset_state
func_reload > "$TMP_DIR/absent.out"
[ ! -s "$EVENTS" ] || fail "reload signalled when Transmission was absent"
reset_state
make_proc 456 transmission-daemon "$TEST_SPOOF_BIN" 2001
func_reload > "$TMP_DIR/spoof.out"
[ ! -s "$EVENTS" ] || fail "reload signalled a process that only spoofed the comm name"
echo "Transmission reload rejects process-name spoofing: PASS"
reset_state
make_proc 123 transmission-daemon "$TEST_BIN" 3501 "$TEST_OTHER_CONFIG_DIR"
func_reload > "$TMP_DIR/other-config.out"
[ ! -s "$EVENTS" ] || fail "reload signalled a same-binary process using another config directory"
[ -d "$TEST_PROC_ROOT/123" ] || fail "unmanaged same-binary process was removed"
echo "Transmission reload excludes same-binary processes using another config directory: PASS"
reset_state
make_proc 123 transmission-daemon "$TEST_BIN" 3001
make_proc 456 transmission-daemon "$TEST_BIN" 3002
if transmission_process_state; then state=0; else state=$?; fi
[ "$state" -eq 0 ] || fail "exact reload fixture was not inventoried (state=$state)"
[ "$transmission_process_pids" = "123:3001 456:3002" ] || fail "unexpected exact reload snapshot: $transmission_process_pids"
if transmission_process_identity_matches 123 3001; then state=0; else state=$?; fi
[ "$state" -eq 0 ] || fail "exact reload process identity failed direct revalidation (state=$state)"
MOCK_SIGNAL_STATUS=29
if transmission_signal_identity HUP 123 3001; then
  fail "direct reload signal hid mocked failure"
else
  direct_signal_status=$?
fi
[ "$direct_signal_status" -eq 29 ] || fail "direct reload signal returned $direct_signal_status instead of 29"
[ "$(cat "$EVENTS")" = "-HUP 123" ] || fail "direct reload signal did not target exact PID snapshot"
: > "$EVENTS"
if func_reload > "$TMP_DIR/failed.out"; then fail "reload hid failed SIGHUP operations"; else reload_status=$?; fi
[ "$reload_status" -eq 29 ] || fail "reload returned $reload_status instead of first signal status 29"
grep -Fq 'Reload Transmission config:.[FAILED]' "$TMP_DIR/failed.out" || fail "failed reload did not report [FAILED]"
[ "$(cat "$EVENTS")" = "$(printf '%s\n' '-HUP 123' '-HUP 456')" ] || fail "failed reload did not signal exact snapshot: $(cat "$EVENTS")"
MOCK_SIGNAL_STATUS=0
: > "$EVENTS"
func_reload > "$TMP_DIR/success.out"
grep -Fq 'Reload Transmission config:.[  OK  ]' "$TMP_DIR/success.out" || fail "successful reload did not report [  OK  ]"
[ "$(cat "$EVENTS")" = "$(printf '%s\n' '-HUP 123' '-HUP 456')" ] || fail "successful reload did not signal exact snapshot"
reset_state
make_proc 123 transmission-daemon "$TEST_BIN" 4001
if transmission_signal_identity HUP 123 3999; then
  fail "a live replacement PID generation was accepted for reload"
else
  stale_identity_status=$?
fi
[ "$stale_identity_status" -eq 2 ] || fail "live PID generation mismatch should be UNKNOWN (status=$stale_identity_status)"
[ ! -s "$EVENTS" ] || fail "reload signalled a PID whose start time changed"
echo "Transmission reload fails closed on live PID generation reuse: PASS"
reset_state
mkdir -p "$TEST_PROC_ROOT/501"
printf 'malformed process stat\n' > "$TEST_PROC_ROOT/501/stat"
if func_reload > "$TMP_DIR/unknown.out"; then fail "reload accepted incomplete procfs inventory"; else status=$?; fi
[ "$status" -eq 2 ] || fail "unknown inventory should return status 2 ($status)"
[ ! -s "$EVENTS" ] || fail "reload signalled after unknown process inventory"
reset_state
make_proc 601 transmission-daemon "$TEST_BIN" 6001
rm -f "$TEST_PROC_ROOT/601/exe"
ln -s "$TMP_DIR/missing-executable" "$TEST_PROC_ROOT/601/exe"
if func_reload > "$TMP_DIR/missing-exe.out"; then fail "reload accepted unreadable target executable"; else status=$?; fi
[ "$status" -eq 2 ] || fail "missing executable identity should be UNKNOWN ($status)"
[ ! -s "$EVENTS" ] || fail "reload signalled with incomplete executable identity"
echo "Transmission incomplete process identity fails closed: PASS"
