#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../../../.." && pwd)
TEST_TMP=$(mktemp -d "${TMPDIR:-/tmp}/mentohust-restart.XXXXXX")
TEST_BIN="$TEST_TMP/bin"
EVENT_LOG="$TEST_TMP/events.log"
STOP_LOG="$TEST_TMP/stops.log"
START_LOG="$TEST_TMP/starts.log"
STATE_FILE="$TEST_TMP/process-state"
mkdir -p "$TEST_BIN"
: > "$EVENT_LOG"
: > "$STOP_LOG"
: > "$START_LOG"
printf '%s\n' running > "$STATE_FILE"
trap 'rm -rf "$TEST_TMP"' EXIT HUP INT TERM

cat > "$TEST_BIN/nvram" <<'MOCK'
#!/bin/sh
if [ "$1" = "get_checked" ]; then
	key=$2
	printf 'read:%s\n' "$key" >> "$MENTOHUST_EVENT_LOG"
	if [ -n "${MENTOHUST_NVRAM_FAIL_KEY:-}" ] && [ "$key" = "$MENTOHUST_NVRAM_FAIL_KEY" ]; then
		exit "${MENTOHUST_NVRAM_FAIL_STATUS:-47}"
	fi
	case "$key" in
		mentohust_nic) printf '%s\n' br0 ;;
		mentohust_username) printf '%s\n' test-user ;;
		mentohust_password) printf '%s\n' test-secret ;;
		*) printf '\n' ;;
	esac
	exit 0
fi
case "$1" in set|commit) exit 0 ;; esac
exit 1
MOCK
cat > "$TEST_BIN/logger" <<'MOCK'
#!/bin/sh
exit 0
MOCK
cat > "$TEST_BIN/bin_mentohust" <<'MOCK'
#!/bin/sh
exit 0
MOCK
cat > "$TEST_BIN/start-stop-daemon" <<'MOCK'
#!/bin/sh
printf '%s\n' "$*" >> "$MENTOHUST_START_LOG"
printf '%s\n' running > "$MENTOHUST_STATE_FILE"
exit 0
MOCK
chmod 755 "$TEST_BIN/"*

cat > "$TEST_TMP/process_lifecycle_mock.sh" <<'MOCK'
pl_process_state()
{
	state=$(cat "$MENTOHUST_STATE_FILE")
	case "$state" in running) return 0 ;; absent) return 1 ;; *) return 2 ;; esac
}
pl_wait_started() { return 0; }
pl_stop_named()
{
	printf '%s\n' "$1" >> "$MENTOHUST_STOP_LOG"
	printf 'stop:%s\n' "$1" >> "$MENTOHUST_EVENT_LOG"
	if [ "${MENTOHUST_TEST_STOP_STATUS:-0}" -ne 0 ]; then
		return "$MENTOHUST_TEST_STOP_STATUS"
	fi
	printf '%s\n' absent > "$MENTOHUST_STATE_FILE"
	if [ "${MENTOHUST_TEST_FAIL_CONFIG_AFTER_STOP:-0}" -eq 1 ]; then
		MENTOHUST_NVRAM_FAIL_KEY=mentohust_password
		MENTOHUST_NVRAM_FAIL_STATUS=47
		export MENTOHUST_NVRAM_FAIL_KEY MENTOHUST_NVRAM_FAIL_STATUS
	fi
	return 0
}
pl_lifecycle_lock_acquire() { return 0; }
pl_lifecycle_lock_release() { :; }
MOCK

MENTOHUST_TEST_SOURCE="$TEST_TMP/mentohust-test.sh"
sed "s|/usr/bin/bin_mentohust|$TEST_BIN/bin_mentohust|g" \
	"$ROOT/trunk/user/mentohust/scripts/mentohust.sh" > "$MENTOHUST_TEST_SOURCE"
PATH="$TEST_BIN:$PATH"
PROCESS_LIFECYCLE_LIB="$TEST_TMP/process_lifecycle_mock.sh"
MENTOHUST_EVENT_LOG="$EVENT_LOG"
MENTOHUST_STOP_LOG="$STOP_LOG"
MENTOHUST_START_LOG="$START_LOG"
MENTOHUST_STATE_FILE="$STATE_FILE"
MENTOHUST_TEST_FAIL_CONFIG_AFTER_STOP=0
MENTOHUST_NVRAM_FAIL_KEY=mentohust_password
MENTOHUST_NVRAM_FAIL_STATUS=47
MENTOHUST_CONF_FILE="$TEST_TMP/read-failure/mentohust.conf"
MENTOHUST_BIN_CONF_FILE="$TEST_TMP/read-failure/storage/mentohust.conf"
mkdir -p "$TEST_TMP/read-failure/storage"
export PATH PROCESS_LIFECYCLE_LIB MENTOHUST_EVENT_LOG MENTOHUST_STOP_LOG MENTOHUST_START_LOG
export MENTOHUST_STATE_FILE MENTOHUST_TEST_FAIL_CONFIG_AFTER_STOP
export MENTOHUST_NVRAM_FAIL_KEY MENTOHUST_NVRAM_FAIL_STATUS MENTOHUST_CONF_FILE MENTOHUST_BIN_CONF_FILE

# Checked config failure must be discovered before stopping the live client.
if sh "$MENTOHUST_TEST_SOURCE" restart >/dev/null 2>&1; then
	echo "FAIL: restart accepted checked NVRAM failure" >&2; exit 1
else status=$?; fi
[ "$status" -eq 47 ] && [ "$(cat "$STATE_FILE")" = running ] &&
[ ! -s "$STOP_LOG" ] && [ ! -s "$START_LOG" ] && [ ! -e "$MENTOHUST_CONF_FILE" ] || {
	echo "FAIL: NVRAM error stopped client or published partial config" >&2; exit 1;
}

# UNKNOWN process inventory is rejected before config/NVRAM or lifecycle work.
: > "$EVENT_LOG"
printf '%s\n' unknown > "$STATE_FILE"
MENTOHUST_NVRAM_FAIL_KEY=
MENTOHUST_CONF_FILE="$TEST_TMP/unknown/mentohust.conf"
MENTOHUST_BIN_CONF_FILE="$TEST_TMP/unknown/storage/mentohust.conf"
mkdir -p "$TEST_TMP/unknown/storage"
export MENTOHUST_NVRAM_FAIL_KEY MENTOHUST_CONF_FILE MENTOHUST_BIN_CONF_FILE
if sh "$MENTOHUST_TEST_SOURCE" restart >/dev/null 2>&1; then
	echo "FAIL: restart accepted UNKNOWN process inventory" >&2; exit 1
else status=$?; fi
[ "$status" -eq 2 ] && [ ! -s "$EVENT_LOG" ] && [ ! -s "$STOP_LOG" ] && [ ! -s "$START_LOG" ] || {
	echo "FAIL: UNKNOWN inventory allowed config or lifecycle actions" >&2; exit 1;
}

# Fail the same read only after stop; successful restart proves snapshot reuse.
: > "$EVENT_LOG"
printf '%s\n' running > "$STATE_FILE"
MENTOHUST_TEST_FAIL_CONFIG_AFTER_STOP=1
MENTOHUST_CONF_FILE="$TEST_TMP/snapshot/mentohust.conf"
MENTOHUST_BIN_CONF_FILE="$TEST_TMP/snapshot/storage/mentohust.conf"
mkdir -p "$TEST_TMP/snapshot/storage"
export MENTOHUST_TEST_FAIL_CONFIG_AFTER_STOP MENTOHUST_CONF_FILE MENTOHUST_BIN_CONF_FILE
sh "$MENTOHUST_TEST_SOURCE" restart >/dev/null 2>&1 || {
	echo "FAIL: restart reread NVRAM or did not consume prepared config" >&2; exit 1;
}
[ "$(cat "$STATE_FILE")" = running ] &&
[ "$(wc -l < "$STOP_LOG" | tr -d ' ')" -eq 1 ] &&
[ "$(wc -l < "$START_LOG" | tr -d ' ')" -eq 1 ] || {
	echo "FAIL: successful restart did not stop and relaunch exactly once" >&2; exit 1;
}
[ -f "$MENTOHUST_CONF_FILE" ] && [ "$(stat -c '%a' "$MENTOHUST_CONF_FILE")" = 600 ] &&
[ -L "$MENTOHUST_BIN_CONF_FILE" ] &&
[ "$(readlink "$MENTOHUST_BIN_CONF_FILE")" = "$MENTOHUST_CONF_FILE" ] || {
	echo "FAIL: prepared config permissions or compatibility link are invalid" >&2; exit 1;
}
[ "$(tail -n 1 "$EVENT_LOG")" = "stop:bin_mentohust" ] || {
	echo "FAIL: NVRAM was read after stop instead of reusing prepared config" >&2; exit 1;
}

# A stop failure must preserve the active client and must never launch a
# replacement instance. Use an existing private config to avoid NVRAM writes.
: > "$STOP_LOG"
: > "$START_LOG"
: > "$EVENT_LOG"
printf '%s\n' running > "$STATE_FILE"
STOP_FAILURE_DIR="$TEST_TMP/stop-failure"
mkdir -p "$STOP_FAILURE_DIR/storage"
printf '[MentoHUST]\n' > "$STOP_FAILURE_DIR/storage/mentohust.conf"
chmod 600 "$STOP_FAILURE_DIR/storage/mentohust.conf"
MENTOHUST_CONF_FILE="$STOP_FAILURE_DIR/mentohust.conf"
MENTOHUST_BIN_CONF_FILE="$STOP_FAILURE_DIR/storage/mentohust.conf"
MENTOHUST_TEST_STOP_STATUS=53
export MENTOHUST_CONF_FILE MENTOHUST_BIN_CONF_FILE MENTOHUST_TEST_STOP_STATUS
if sh "$MENTOHUST_TEST_SOURCE" restart >/dev/null 2>&1; then
	echo "FAIL: restart accepted stop failure" >&2; exit 1
else status=$?; fi
[ "$status" -eq 53 ] && [ "$(cat "$STATE_FILE")" = running ] &&
[ "$(wc -l < "$STOP_LOG" | tr -d ' ')" -eq 1 ] && [ ! -s "$START_LOG" ] || {
	echo "FAIL: stop failure changed daemon state or launched a replacement" >&2; exit 1;
}
MENTOHUST_TEST_STOP_STATUS=0
export MENTOHUST_TEST_STOP_STATUS

# Missing replacement executable must be rejected before stopping the client.
: > "$STOP_LOG"
: > "$START_LOG"
printf '%s\n' running > "$STATE_FILE"
MISSING_SOURCE="$TEST_TMP/mentohust-missing.sh"
sed "s|$TEST_BIN/bin_mentohust|$TEST_TMP/missing-bin|g" "$MENTOHUST_TEST_SOURCE" > "$MISSING_SOURCE"
MENTOHUST_CONF_FILE="$TEST_TMP/missing/mentohust.conf"
MENTOHUST_BIN_CONF_FILE="$TEST_TMP/missing/storage/mentohust.conf"
mkdir -p "$TEST_TMP/missing/storage"
export MENTOHUST_CONF_FILE MENTOHUST_BIN_CONF_FILE
if sh "$MISSING_SOURCE" restart >/dev/null 2>&1; then
	echo "FAIL: restart accepted missing executable" >&2; exit 1
else status=$?; fi
[ "$status" -eq 127 ] && [ "$(cat "$STATE_FILE")" = running ] &&
[ ! -s "$STOP_LOG" ] && [ ! -s "$START_LOG" ] && [ ! -e "$MENTOHUST_CONF_FILE" ] || {
	echo "FAIL: missing executable caused teardown, config publication or launch" >&2; exit 1;
}
echo "MentoHUST restart preflight preserves running client and reuses prepared config: PASS"
