#!/bin/sh
set -eu
TEST_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$TEST_DIR/../../../.." && pwd)
TEST_TMP=$(mktemp -d "${TMPDIR:-/tmp}/transmission-nvram.XXXXXX")
BIN="$TEST_TMP/bin"
MEDIA_ROOT="$TEST_TMP/media"
VOLUME_ROOT="$MEDIA_ROOT/volume1"
STORAGE="$VOLUME_ROOT/transmission"
STORAGE_LINK="$TEST_TMP/transmission-link"
NVRAM_LOG="$TEST_TMP/nvram.log"
START_LOG="$TEST_TMP/start.log"
GENERATOR_ARGS="$TEST_TMP/generator.args"
FUNC_FILE="$TEST_TMP/functions.sh"
trap 'rm -rf "$TEST_TMP"' 0
trap 'exit 1' HUP INT TERM
mkdir -p "$BIN" "$STORAGE/config" "$STORAGE/downloads" "$STORAGE/incomplete" "$STORAGE/watch"
ln -s "$STORAGE" "$STORAGE_LINK"
fail() { echo "Transmission checked-NVRAM regression: FAIL: $*" >&2; exit 1; }
sed -e 's#transmission_require_storage_root || return 1#transmission_require_storage_root "$TEST_MEDIA_ROOT" || return 1#' \
    -e "s#^TRANSMISSION_FILE_OPS=.*#TRANSMISSION_FILE_OPS=\"$BIN/storage_file\"#" \
    -e "s#^TRANSMISSION_TREE_PERMISSIONS=.*#TRANSMISSION_TREE_PERMISSIONS=\"$BIN/storage_tree_permissions\"#" \
    -e '/^case "${1:-}" in/,$d' "$ROOT/trunk/user/transmission/transmission.sh" > "$FUNC_FILE"
[ -s "$FUNC_FILE" ] || fail "could not extract Transmission functions"
if grep -F 'case "${1:-}" in' "$FUNC_FILE" >/dev/null; then
  fail "Transmission argument validation leaked into the sourced function fixture"
fi
. "$FUNC_FILE"
logger() { :; }
transmission_process_state() { return 1; }
transmission_wait_started() { return 0; }
nvram()
{
  [ "$1" = get_checked ] && [ "$#" -eq 2 ] || return 90
  printf '%s\n' "$2" >> "$MOCK_NVRAM_LOG"
  if [ "$2" = "$MOCK_FAIL_KEY" ]; then
    return "$MOCK_FAIL_STATUS"
  fi
  case "$2" in
    trmd_pport) printf '%s\n' 51413 ;;
    trmd_rport) printf '%s\n' 9091 ;;
    http_username) printf '%s\n' transmission-user ;;
    http_passwd) printf '%s\n' transmission-pass ;;
    *) return 91 ;;
  esac
}
cat > "$BIN/storage_file" <<'STUB'
#!/bin/sh
case "$1" in
  exists)
    [ "$#" -eq 3 ] && [ "$2" = 5 ] && [ "$3" = settings.json ] || exit 90
    path="/proc/self/fd/$2/$3"
    [ -e "$path" ] || exit 1
    [ ! -L "$path" ] || exit 40
    [ -f "$path" ] || exit 40
    [ "$(stat -c '%h' "$path" 2>/dev/null)" = 1 ] || exit 31
    exit 0
    ;;
  ensure)
    [ "$#" -eq 4 ] && [ "$2" = 5 ] && [ "$3" = settings.json ] && [ "$4" = 600 ] || exit 90
    path="/proc/self/fd/$2/$3"
    [ ! -L "$path" ] && [ -f "$path" ] || exit 40
    [ "$(stat -c '%h' "$path" 2>/dev/null)" = 1 ] || exit 31
    exit "${MOCK_ENSURE_STATUS:-0}"
    ;;
  create|publish)
    [ "$#" -eq 4 ] && [ "$2" = 5 ] && [ "$3" = settings.json ] && [ "$4" = 600 ] || exit 90
    path="/proc/self/fd/$2/$3"
    [ ! -L "$path" ] || exit 40
    if [ "$1" = create ]; then
      if [ -e "$path" ] || [ -L "$path" ]; then exit 17; fi
      if (umask 077; set -C; cat > "$path"); then
        chmod 0600 "$path" || exit 1
        exit 0
      fi
      if [ -e "$path" ] || [ -L "$path" ]; then exit 17; fi
      exit 1
    fi
    temporary="${path}.publish.$$"
    (umask 077; set -C; cat > "$temporary") 2>/dev/null || exit 1
    chmod 0600 "$temporary" || { rm -f "$temporary"; exit 1; }
    mv -f "$temporary" "$path" || { rm -f "$temporary"; exit 1; }
    exit 0
    ;;
  ensure-dir)
    [ "$#" -eq 4 ] && [ "$2" = 5 ] && [ "$4" = 0700 ] || exit 90
    case "$3" in resume|torrents|blocklists) ;; *) exit 90 ;; esac
    path="/proc/self/fd/$2/$3"
    [ ! -L "$path" ] || exit 40
    if [ -e "$path" ]; then
      [ -d "$path" ] || exit 40
    else
      mkdir "$path" || {
        [ ! -L "$path" ] && [ -d "$path" ] || exit 1
      }
    fi
    [ ! -L "$path" ] && [ -d "$path" ] || exit 40
    chmod 0700 "$path" || exit 1
    [ "$(stat -c '%a' "$path" 2>/dev/null)" = 700 ] || exit 1
    exit 0
    ;;
  exec-leaf)
    [ "$#" -ge 6 ] && [ "$2" = 8 ] && [ "$3" = transmission.log ] && [ "$4" = current ] && [ "$5" = -- ] || exit 90
    exec 3>>"/proc/self/fd/$2/$3" || exit 1
    shift 5
    exec "$@"
    ;;
  *)
    exit 90
    ;;
esac
STUB
cat > "$BIN/storage_tree_permissions" <<'STUB'
#!/bin/sh
[ "$#" -eq 3 ] && [ "$1" = 5 ] && [ "$2" = - ] && [ "$3" = - ] || exit 90
[ -d "/proc/self/fd/$1" ] || exit 9
exit 0
STUB
cat > "$BIN/transmission-daemon" <<'STUB'
#!/bin/sh
printf '%s\n' "$@" > "$MOCK_GENERATOR_ARGS"
printf '"umask": 18,\n' >&2
STUB
cat > "$BIN/start-stop-daemon" <<'STUB'
#!/bin/sh
printf '%s\n' "$*" >> "$MOCK_START_LOG"
exit 0
STUB
mkdir -p "$BIN" "$STORAGE/config" "$STORAGE/downloads" "$STORAGE/incomplete" "$STORAGE/watch"
chmod 755 "$BIN/storage_file" "$BIN/storage_tree_permissions" "$BIN/transmission-daemon" "$BIN/start-stop-daemon"
PATH="$BIN:$PATH"
export PATH
export MOCK_NVRAM_LOG="$NVRAM_LOG" MOCK_START_LOG="$START_LOG" MOCK_GENERATOR_ARGS="$GENERATOR_ARGS"
MOCK_FAIL_KEY=; MOCK_FAIL_STATUS=0; MOCK_ENSURE_STATUS=0
export MOCK_FAIL_KEY MOCK_FAIL_STATUS MOCK_ENSURE_STATUS
SVC_ROOT=1; SVC_PRIORITY=5; SVC_NAME=Transmission; SVC_PATH="$BIN/transmission-daemon"; DIR_LINK="$STORAGE_LINK"
export SVC_ROOT SVC_PRIORITY SVC_NAME SVC_PATH DIR_LINK TEST_MEDIA_ROOT="$MEDIA_ROOT"
reset_fixture() {
  DIR_LINK="$STORAGE_LINK"
  : > "$NVRAM_LOG"; : > "$START_LOG"; : > "$GENERATOR_ARGS"
  rm -f "$STORAGE/config/settings.json" "$STORAGE/config"/settings.json.tmp.*
  mkdir -p "$STORAGE/config" "$STORAGE/downloads" "$STORAGE/incomplete" "$STORAGE/watch"
  CONFIG_TMP=; CONFIG_TMP_OWNED=0
}
assert_no_config_or_launch() {
  [ ! -e "$STORAGE/config/settings.json" ] || fail "failed read published a settings file"
  for candidate in "$STORAGE/config"/settings.json.tmp.*; do
    [ ! -e "$candidate" ] || fail "failed read left a staging file: $candidate"
  done
  [ ! -s "$START_LOG" ] || fail "failed read launched Transmission"
}
check_read_failure() {
  key=$1; expected_status=$2; expected_log=$3
  reset_fixture
  MOCK_FAIL_KEY=$key; MOCK_FAIL_STATUS=$expected_status; export MOCK_FAIL_KEY MOCK_FAIL_STATUS
  if func_start > "$TEST_TMP/start.out" 2>&1; then fail "NVRAM read failure for $key was accepted"; else actual_status=$?; fi
  [ "$actual_status" -eq "$expected_status" ] || fail "$key returned $actual_status, expected $expected_status"
  [ "$(cat "$NVRAM_LOG")" = "$expected_log" ] || fail "$key read ordering changed: $(cat "$NVRAM_LOG")"
  assert_no_config_or_launch
}
check_read_failure trmd_pport 41 "trmd_pport"
check_read_failure trmd_rport 42 "$(printf 'trmd_pport\ntrmd_rport')"
check_read_failure http_username 43 "$(printf 'trmd_pport\ntrmd_rport\nhttp_username')"
check_read_failure http_passwd 44 "$(printf 'trmd_pport\ntrmd_rport\nhttp_username\nhttp_passwd')"

# Successful checked reads preserve configured ports and credentials.
reset_fixture
MOCK_FAIL_KEY=; MOCK_FAIL_STATUS=0; export MOCK_FAIL_KEY MOCK_FAIL_STATUS
if func_start > "$TEST_TMP/success.out" 2>&1; then :; else status=$?; fail "valid settings failed to start (status=$status)"; fi
[ "$(cat "$NVRAM_LOG")" = "$(printf 'trmd_pport\ntrmd_rport\nhttp_username\nhttp_passwd')" ] || fail "expected checked NVRAM reads were not completed"
[ -s "$START_LOG" ] || fail "successful settings did not launch Transmission"
grep -F -- '-x /proc/self/fd/5/./transmission.pid' "$START_LOG" >/dev/null ||
  fail "daemon pidfile was not confined beneath the pinned config directory"
[ -s "$STORAGE/config/settings.json" ] || fail "default settings were not published"
grep -F '"umask": 0,' "$STORAGE/config/settings.json" >/dev/null || fail "default settings transform was not applied"
grep -Fx -- '-u' "$GENERATOR_ARGS" >/dev/null || fail "RPC username option was not passed"
grep -Fx 'transmission-user' "$GENERATOR_ARGS" >/dev/null || fail "RPC username was not passed"
grep -Fx -- '-v' "$GENERATOR_ARGS" >/dev/null || fail "RPC password option was not passed"
grep -Fx 'transmission-pass' "$GENERATOR_ARGS" >/dev/null || fail "RPC password was not passed"
# Existing settings must be re-synced before they are trusted. If the
# directory fsync cannot be confirmed, preserve the file but do not launch.
reset_fixture
printf '{"umask": 0, "marker": "pre-existing"}\n' > "$STORAGE/config/settings.json"
MOCK_ENSURE_STATUS=5; export MOCK_ENSURE_STATUS
if func_start > "$TEST_TMP/ensure-failure.out" 2>&1; then
  fail "existing settings with a failed durability repair were accepted"
else
  actual_status=$?
fi
[ "$actual_status" -eq 5 ] || fail "existing settings ensure returned $actual_status, expected 5"
[ "$(cat "$STORAGE/config/settings.json")" = '{"umask": 0, "marker": "pre-existing"}' ] ||
  fail "failed durability repair changed pre-existing settings"
[ ! -s "$START_LOG" ] || fail "failed settings durability repair launched Transmission"
[ ! -s "$GENERATOR_ARGS" ] || fail "existing settings unexpectedly invoked the default generator"
[ "$(cat "$NVRAM_LOG")" = "$(printf 'trmd_pport\ntrmd_rport')" ] ||
  fail "existing-settings durability failure read credentials or changed NVRAM ordering"
echo "Transmission existing settings durability failure blocks daemon startup without modifying the file: PASS"

echo "Transmission checked NVRAM ports and RPC credentials fail closed before config publication and daemon launch: PASS"
