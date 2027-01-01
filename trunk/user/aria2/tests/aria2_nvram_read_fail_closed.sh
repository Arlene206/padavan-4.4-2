#!/bin/sh
set -eu
TEST_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$TEST_DIR/../../../.." && pwd)
TMP_DIR=$(mktemp -d "${TMPDIR:-/tmp}/aria2-nvram.XXXXXX")
BIN="$TMP_DIR/bin"
NVRAM_LOG="$TMP_DIR/nvram.log"
FUNC_FILE="$TMP_DIR/functions.sh"
trap 'rm -rf "$TMP_DIR"' 0
trap 'exit 1' HUP INT TERM
fail() { echo "Aria2 checked-NVRAM regression: FAIL: $*" >&2; exit 1; }
mkdir -p "$BIN"
SVC_PATH="$TMP_DIR/aria2c"
: > "$SVC_PATH"
chmod 755 "$SVC_PATH"
sed '/^case "${1:-}" in/,$d' "$ROOT/trunk/user/aria2/aria.sh" > "$FUNC_FILE"
[ -s "$FUNC_FILE" ] || fail "could not extract Aria2 functions"
if grep -F 'case "${1:-}" in' "$FUNC_FILE" >/dev/null; then
  fail "Aria2 argument validation leaked into the sourced function fixture"
fi
. "$FUNC_FILE"
logger() { :; }
aria_process_state() { return 1; }
cat > "$BIN/nvram" <<'STUB'
#!/bin/sh
[ "$1" = get_checked ] && [ "$#" -eq 2 ] || exit 90
printf '%s\n' "$2" >> "$ARIA_TEST_NVRAM_LOG"
if [ "$2" = "${ARIA_TEST_FAIL_KEY-}" ]; then exit "${ARIA_TEST_FAIL_STATUS:-1}"; fi
case "$2" in
 aria_pport) printf '%s\n' "${ARIA_TEST_PPORT-16888}" ;;
 aria_rport) printf '%s\n' "${ARIA_TEST_RPORT-6800}" ;;
 http_proto) printf '%s\n' "${ARIA_TEST_HTTP_PROTO-0}" ;;
 *) exit 91 ;;
esac
STUB
chmod 755 "$BIN/nvram"
PATH="$BIN:$PATH"; export PATH
ARIA_TEST_NVRAM_LOG="$NVRAM_LOG"; export ARIA_TEST_NVRAM_LOG
ARIA_TEST_FAIL_KEY=; ARIA_TEST_FAIL_STATUS=0; export ARIA_TEST_FAIL_KEY ARIA_TEST_FAIL_STATUS
DIR_LINK="$TMP_DIR/storage-must-not-exist"; export DIR_LINK
assert_status() { [ "$1" -eq "$2" ] || fail "expected status $1, got $2"; }
check_failure() {
  failed_key=$1; expected_status=$2; expected_reads=$3
  : > "$NVRAM_LOG"
  ARIA_TEST_FAIL_KEY=$failed_key; ARIA_TEST_FAIL_STATUS=$expected_status; export ARIA_TEST_FAIL_KEY ARIA_TEST_FAIL_STATUS
  if func_start > "$TMP_DIR/start.out" 2>&1; then status=0; else status=$?; fi
  assert_status "$expected_status" "$status"
  [ "$(cat "$NVRAM_LOG")" = "$expected_reads" ] || fail "wrong read sequence for $failed_key: $(cat "$NVRAM_LOG")"
  [ ! -e "$DIR_LINK" ] || fail "$failed_key failure reached storage directory operations"
}
check_failure aria_pport 41 "aria_pport"
check_failure aria_rport 42 "$(printf 'aria_pport\naria_rport')"
check_failure http_proto 43 "$(printf 'aria_pport\naria_rport\nhttp_proto')"

# Direct start rejects an unusable executable before NVRAM reads or storage
# mutation, even when procfs has authoritatively reported ABSENT.
SVC_PATH="$TMP_DIR/missing/aria2c"
: > "$NVRAM_LOG"
if func_start > "$TMP_DIR/missing-start.out" 2>&1; then status=0; else status=$?; fi
assert_status 127 "$status"
[ ! -s "$NVRAM_LOG" ] || fail "missing executable reached NVRAM reads"
[ ! -e "$DIR_LINK" ] || fail "missing executable reached storage mutation"
: > "$TMP_DIR/non-executable-aria2c"
chmod 644 "$TMP_DIR/non-executable-aria2c"
SVC_PATH="$TMP_DIR/non-executable-aria2c"
: > "$NVRAM_LOG"
if func_start > "$TMP_DIR/non-executable-start.out" 2>&1; then status=0; else status=$?; fi
assert_status 127 "$status"
[ ! -s "$NVRAM_LOG" ] || fail "non-executable image reached NVRAM reads"
[ ! -e "$DIR_LINK" ] || fail "non-executable image reached storage mutation"
SVC_PATH="$TMP_DIR/aria2c"

# Restart preflights executable and settings while the current daemon is still running.
aria_process_state() { return 0; }
RESTART_LOG="$TMP_DIR/restart.log"
: > "$RESTART_LOG"
func_stop() { printf '%s\n' stop >> "$RESTART_LOG"; return 0; }
func_start() {
  printf '%s\n' start >> "$RESTART_LOG"
  [ "$aria_start_settings_ready" = 1 ] || fail "restart did not pass a prepared NVRAM snapshot to start"
  [ "$aria_pport" = 27888 ] || fail "restart lost the snapshotted peer port"
  [ "$aria_rport" = 6999 ] || fail "restart lost the snapshotted RPC port"
  [ "$aria_http_proto" = 1 ] || fail "restart lost the snapshotted HTTP protocol"
  return 0
}
check_restart_executable_failure() {
  SVC_PATH=$1
  : > "$NVRAM_LOG"
  : > "$RESTART_LOG"
  if func_restart; then status=0; else status=$?; fi
  assert_status 127 "$status"
  [ ! -s "$NVRAM_LOG" ] || fail "restart read settings after executable preflight failed"
  [ ! -s "$RESTART_LOG" ] || fail "restart stopped or launched daemon after executable preflight failed"
  [ "$aria_start_settings_ready" = 0 ] || fail "failed executable preflight retained prepared settings"
  [ -z "$aria_pport$aria_rport$aria_http_proto" ] || fail "failed executable preflight retained settings snapshot"
}
check_restart_executable_failure "$TMP_DIR/missing/aria2c"
check_restart_executable_failure "$TMP_DIR/non-executable-aria2c"
SVC_PATH="$TMP_DIR/aria2c"
check_restart_failure() {
  failed_key=$1; expected_status=$2; expected_reads=$3
  : > "$NVRAM_LOG"
  : > "$RESTART_LOG"
  ARIA_TEST_FAIL_KEY=$failed_key; ARIA_TEST_FAIL_STATUS=$expected_status
  export ARIA_TEST_FAIL_KEY ARIA_TEST_FAIL_STATUS
  if func_restart; then status=0; else status=$?; fi
  assert_status "$expected_status" "$status"
  [ "$(cat "$NVRAM_LOG")" = "$expected_reads" ] || fail "wrong restart preflight reads for $failed_key: $(cat "$NVRAM_LOG")"
  [ ! -s "$RESTART_LOG" ] || fail "restart called stop/start after $failed_key preflight failed: $(cat "$RESTART_LOG")"
  [ "$aria_start_settings_ready" = 0 ] || fail "restart retained its prepared flag after $failed_key failed"
  [ -z "$aria_pport$aria_rport$aria_http_proto" ] || fail "restart retained a partial settings snapshot after $failed_key failed"
}
check_restart_failure aria_pport 51 "aria_pport"
check_restart_failure aria_rport 52 "$(printf 'aria_pport\naria_rport')"
check_restart_failure http_proto 53 "$(printf 'aria_pport\naria_rport\nhttp_proto')"

# Successful restart reads each selector once and reuses the prepared snapshot.
: > "$NVRAM_LOG"
: > "$RESTART_LOG"
ARIA_TEST_FAIL_KEY=
ARIA_TEST_FAIL_STATUS=0
ARIA_TEST_PPORT=27888
ARIA_TEST_RPORT=6999
ARIA_TEST_HTTP_PROTO=1
export ARIA_TEST_FAIL_KEY ARIA_TEST_FAIL_STATUS ARIA_TEST_PPORT ARIA_TEST_RPORT ARIA_TEST_HTTP_PROTO
func_restart || fail "restart failed despite a complete replacement snapshot"
[ "$(cat "$RESTART_LOG")" = "$(printf 'stop\nstart')" ] || fail "successful restart did not stop then start exactly once"
[ "$(cat "$NVRAM_LOG")" = "$(printf 'aria_pport\naria_rport\nhttp_proto')" ] || fail "successful restart reread settings after teardown"
[ "$aria_start_settings_ready" = 0 ] || fail "successful restart retained the prepared flag"
[ -z "$aria_pport$aria_rport$aria_http_proto" ] || fail "successful restart retained the prepared settings"
echo "Aria2 restart preflights checked NVRAM before stopping and reuses one snapshot: PASS"
# Empty values are successful reads and keep the legacy defaults / TLS choice.
: > "$NVRAM_LOG"
ARIA_TEST_FAIL_KEY=; ARIA_TEST_FAIL_STATUS=0; ARIA_TEST_PPORT=; ARIA_TEST_RPORT=; ARIA_TEST_HTTP_PROTO=0
export ARIA_TEST_FAIL_KEY ARIA_TEST_FAIL_STATUS ARIA_TEST_PPORT ARIA_TEST_RPORT ARIA_TEST_HTTP_PROTO
aria_read_start_settings || fail "successful empty NVRAM values were rejected"
[ "$aria_pport" = 16888 ] || fail "empty peer port lost its default"
[ "$aria_rport" = 6800 ] || fail "empty RPC port lost its default"
[ "$aria_http_proto" = 0 ] || fail "HTTP protocol value was not preserved"
[ "$(cat "$NVRAM_LOG")" = "$(printf 'aria_pport\naria_rport\nhttp_proto')" ] || fail "successful reads were duplicated or reordered"

# Non-empty values are snapshotted without coercion.
: > "$NVRAM_LOG"
ARIA_TEST_PPORT=27888; ARIA_TEST_RPORT=6999; ARIA_TEST_HTTP_PROTO=1
export ARIA_TEST_PPORT ARIA_TEST_RPORT ARIA_TEST_HTTP_PROTO
aria_read_start_settings || fail "valid non-empty NVRAM values were rejected"
[ "$aria_pport" = 27888 ] || fail "peer port changed"
[ "$aria_rport" = 6999 ] || fail "RPC port changed"
[ "$aria_http_proto" = 1 ] || fail "HTTPS selector changed"
echo "Aria2 checked NVRAM ports and HTTP protocol fail closed before storage mutation: PASS"
