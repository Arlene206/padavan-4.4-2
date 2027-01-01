#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../../../.." && pwd)
TEST_TMP=$(mktemp -d "${TMPDIR:-/tmp}/scutclient-restart.XXXXXX")
TEST_BIN="$TEST_TMP/bin"
TEST_TMPDIR="$TEST_TMP/private-tmp"
EVENT_LOG="$TEST_TMP/events.log"
STOP_LOG="$TEST_TMP/stops.log"
LOGOUT_LOG="$TEST_TMP/logouts.log"
START_LOG="$TEST_TMP/starts.log"
STATE_FILE="$TEST_TMP/process-state"
mkdir -p "$TEST_BIN" "$TEST_TMPDIR"
: > "$EVENT_LOG"
: > "$STOP_LOG"
: > "$LOGOUT_LOG"
: > "$START_LOG"
printf '%s\n' running > "$STATE_FILE"
trap 'rm -rf "$TEST_TMP"' EXIT HUP INT TERM

cat > "$TEST_BIN/nvram" <<'MOCK'
#!/bin/sh
if [ "$1" != get_checked ]; then
	case "$1" in set|commit) exit 0 ;; esac
	exit 1
fi
key=$2
printf 'read:%s\n' "$key" >> "$SCUTCLIENT_EVENT_LOG"
if [ "${SCUTCLIENT_NVRAM_FAIL_KEY:-}" = "$key" ]; then
	exit "${SCUTCLIENT_NVRAM_FAIL_STATUS:-47}"
fi
if [ "${SCUTCLIENT_FAIL_READ_AFTER_STOP:-0}" -eq 1 ] &&
   [ "$(cat "$SCUTCLIENT_STATE_FILE")" = absent ] &&
   [ "$key" = scutclient_debug ]; then
	exit 47
fi
case "$key" in
	scutclient_debug) printf '%s\n' 1 ;;
	scutclient_skip_udp_hb) printf '%s\n' 0 ;;
	scutclient_auth_exec) printf '%s\n' '/usr/bin/scutclient_status_file.sh 0' ;;
	scutclient_fail_exec) printf '%s\n' '/usr/bin/scutclient_status_file.sh 1' ;;
	wan_dns1_x) printf '%s\n' '1.1.1.1 8.8.8.8' ;;
	scutclient_username) printf '%s\n' test-user ;;
	scutclient_password) printf '%s\n' test-secret ;;
	wan_ifname) printf '%s\n' eth1 ;;
	scutclient_hostname) printf '%s\n' test-host ;;
	scutclient_server_auth_ip) printf '%s\n' 192.0.2.1 ;;
	scutclient_version) printf '%s\n' 2 ;;
	scutclient_hash) printf '%s\n' test-hash ;;
	*) printf '\n' ;;
esac
exit 0
MOCK
cat > "$TEST_BIN/logger" <<'MOCK'
#!/bin/sh
exit 0
MOCK
cat > "$TEST_BIN/bin_scutclient" <<'MOCK'
#!/bin/sh
printf 'logout:%s\n' "$*" >> "$SCUTCLIENT_LOGOUT_LOG"
printf '%s\n' logout >> "$SCUTCLIENT_EVENT_LOG"
exit 0
MOCK
cat > "$TEST_BIN/start-stop-daemon" <<'MOCK'
#!/bin/sh
credentials_file=
while [ "$#" -gt 0 ]; do
	if [ "$1" = --credentials-file ]; then
		shift
		credentials_file=$1
	fi
	shift
done
[ -n "$credentials_file" ] && [ -f "$credentials_file" ] || exit 81
[ "$(stat -c '%a' "$credentials_file")" = 600 ] || exit 82
grep -q '^username=test-user$' "$credentials_file" || exit 83
grep -q '^password=test-secret$' "$credentials_file" || exit 84
printf 'launch\n' >> "$SCUTCLIENT_EVENT_LOG"
printf '%s\n' "$credentials_file" >> "$SCUTCLIENT_START_LOG"
rm -f "$credentials_file" || exit 85
printf '%s\n' running > "$SCUTCLIENT_STATE_FILE"
exit 0
MOCK
chmod 755 "$TEST_BIN/"*

cat > "$TEST_TMP/process_lifecycle_mock.sh" <<'MOCK'
pl_process_state()
{
	state=$(cat "$SCUTCLIENT_STATE_FILE")
	case "$state" in running) return 0 ;; absent) return 1 ;; *) return 2 ;; esac
}
pl_stop_named()
{
	printf '%s\n' "$1" >> "$SCUTCLIENT_STOP_LOG"
	printf '%s\n' stop >> "$SCUTCLIENT_EVENT_LOG"
	printf '%s\n' absent > "$SCUTCLIENT_STATE_FILE"
	return 0
}
pl_wait_started() { return 0; }
pl_lifecycle_lock_acquire() { return 0; }
pl_lifecycle_lock_release() { :; }
MOCK

TEST_SOURCE="$TEST_TMP/scutclient-test.sh"
cp "$ROOT/trunk/user/scutclient/scripts/scutclient.sh" "$TEST_SOURCE"
PATH="$TEST_BIN:$PATH"
TMPDIR="$TEST_TMPDIR"
PROCESS_LIFECYCLE_LIB="$TEST_TMP/process_lifecycle_mock.sh"
SCUTCLIENT_EVENT_LOG="$EVENT_LOG"
SCUTCLIENT_STOP_LOG="$STOP_LOG"
SCUTCLIENT_LOGOUT_LOG="$LOGOUT_LOG"
SCUTCLIENT_START_LOG="$START_LOG"
SCUTCLIENT_STATE_FILE="$STATE_FILE"
SCUTCLIENT_NVRAM_FAIL_KEY=scutclient_password
SCUTCLIENT_NVRAM_FAIL_STATUS=47
SCUTCLIENT_FAIL_READ_AFTER_STOP=0
export PATH TMPDIR PROCESS_LIFECYCLE_LIB SCUTCLIENT_EVENT_LOG SCUTCLIENT_STOP_LOG
export SCUTCLIENT_LOGOUT_LOG SCUTCLIENT_START_LOG SCUTCLIENT_STATE_FILE
export SCUTCLIENT_NVRAM_FAIL_KEY SCUTCLIENT_NVRAM_FAIL_STATUS SCUTCLIENT_FAIL_READ_AFTER_STOP

# Startup-config failure must be discovered before stopping a running session.
if sh "$TEST_SOURCE" restart nolog >/dev/null 2>&1; then
	echo "FAIL: restart accepted checked NVRAM failure" >&2; exit 1
else status=$?; fi
[ "$status" -eq 47 ] && [ "$(cat "$STATE_FILE")" = running ] &&
[ ! -s "$STOP_LOG" ] && [ ! -s "$LOGOUT_LOG" ] && [ ! -s "$START_LOG" ] || {
	echo "FAIL: NVRAM failure stopped, logged out or relaunched the current session" >&2; exit 1;
}
[ -z "$(find "$TEST_TMPDIR" -mindepth 1 -maxdepth 1 -name '.scutclient-auth.*' -print)" ] || {
	echo "FAIL: failed preflight left private credentials behind" >&2; exit 1;
}

# UNKNOWN process inventory must be rejected before NVRAM or credential staging.
: > "$EVENT_LOG"
printf '%s\n' unknown > "$STATE_FILE"
SCUTCLIENT_NVRAM_FAIL_KEY=
export SCUTCLIENT_NVRAM_FAIL_KEY
if sh "$TEST_SOURCE" restart nolog >/dev/null 2>&1; then
	echo "FAIL: restart accepted UNKNOWN process inventory" >&2; exit 1
else status=$?; fi
[ "$status" -eq 2 ] && [ ! -s "$EVENT_LOG" ] && [ ! -s "$STOP_LOG" ] &&
[ ! -s "$LOGOUT_LOG" ] && [ ! -s "$START_LOG" ] &&
[ -z "$(find "$TEST_TMPDIR" -mindepth 1 -maxdepth 1 -name '.scutclient-auth.*' -print)" ] || {
	echo "FAIL: UNKNOWN inventory allowed config, credentials or lifecycle actions" >&2; exit 1;
}

# Force every post-stop config read to fail. Restart succeeds only by reusing
# its complete NVRAM snapshot, saved logout interface and private credential file.
: > "$EVENT_LOG"
printf '%s\n' running > "$STATE_FILE"
SCUTCLIENT_FAIL_READ_AFTER_STOP=1
export SCUTCLIENT_FAIL_READ_AFTER_STOP
sh "$TEST_SOURCE" restart nolog >/dev/null 2>&1 || {
	echo "FAIL: restart re-read NVRAM or lost prepared credentials after stop" >&2; exit 1;
}
[ "$(cat "$STATE_FILE")" = running ] &&
[ "$(wc -l < "$STOP_LOG" | tr -d ' ')" -eq 1 ] &&
[ "$(wc -l < "$LOGOUT_LOG" | tr -d ' ')" -eq 1 ] &&
[ "$(wc -l < "$START_LOG" | tr -d ' ')" -eq 1 ] || {
	echo "FAIL: successful restart did not stop, logout and launch exactly once" >&2; exit 1;
}
[ "$(grep -c '^read:scutclient_debug$' "$EVENT_LOG")" -eq 1 ] &&
[ "$(grep -c '^read:wan_ifname$' "$EVENT_LOG")" -eq 1 ] || {
	echo "FAIL: restart re-read startup settings after snapshot" >&2; exit 1;
}
awk '
  /^stop$/ { stopped=1; next }
  stopped && /^read:/ { exit 1 }
  END { if (!stopped) exit 1 }
' "$EVENT_LOG" || {
	echo "FAIL: NVRAM read occurred after teardown began" >&2; exit 1;
}
[ -z "$(find "$TEST_TMPDIR" -mindepth 1 -maxdepth 1 -name '.scutclient-auth.*' -print)" ] || {
	echo "FAIL: successful restart left private credential staging behind" >&2; exit 1;
}
echo "SCUTClient restart preflight preserves the live session and reuses its NVRAM/credential snapshot: PASS"
