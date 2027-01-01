#!/bin/sh
set -eu
TEST_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(CDPATH= cd -- "$TEST_DIR/../../../../" && pwd)
SCRIPT="$REPO_ROOT/trunk/user/shadowsocks/scripts/shadowsocks.sh"
LOCK_HELPER="$REPO_ROOT/trunk/user/shadowsocks/scripts/shadowsocks_lifecycle_lock.sh"
TMP_DIR=$(mktemp -d /tmp/shadowsocks-lifecycle.XXXXXX)
trap 'rm -rf "$TMP_DIR"' EXIT HUP INT TERM
fail() { echo "Shadowsocks lifecycle regression: FAIL: $*" >&2; exit 1; }

. "$LOCK_HELPER"
lock_file="$TMP_DIR/shadowsocks.lifecycle.lock"
ss_lifecycle_lock_prepare "$lock_file" || fail "safe lock preparation failed"
[ "$(stat -c '%a' "$lock_file")" = 600 ] || fail "lock mode is not 0600"
[ "$(stat -c '%h' "$lock_file")" = 1 ] || fail "lock has extra hard links"
lock_inode=$(stat -c '%i' "$lock_file")
events="$TMP_DIR/events"
marker="$TMP_DIR/held"
: > "$events"
record_action() { printf '%s\n' "$1" >> "$events"; }
ss_lifecycle_lock_execute "$lock_file" 2 record_action first || fail "locked action failed"
[ "$(cat "$events")" = first ] || fail "locked action was not invoked"
if ( : >&9 ) 2>/dev/null; then fail "FD 9 leaked after successful action"; fi
[ "$(stat -c '%i' "$lock_file")" = "$lock_inode" ] || fail "lock inode changed"
[ -f "$lock_file" ] || fail "stable lock file was unlinked"

(
	flock() { return 127; }
	: > "$events"
	if ss_lifecycle_lock_execute "$lock_file" 2 record_action must-not-run; then fail "missing flock was accepted"; else status=$?; fi
	[ "$status" -eq 127 ] || fail "missing flock status changed to $status"
	[ ! -s "$events" ] || fail "action ran without flock"
	if ( : >&9 ) 2>/dev/null; then fail "FD 9 leaked after missing flock"; fi
)

slow_action() {
	printf 'begin\n' >> "$events"
	: > "$marker"
	sleep 2
	printf 'end\n' >> "$events"
}
: > "$events"
rm -f "$marker"
ss_lifecycle_lock_execute "$lock_file" 5 slow_action &
holder_pid=$!
attempt=0
while [ ! -e "$marker" ]; do
	attempt=$((attempt + 1))
	[ "$attempt" -lt 100 ] || fail "first lifecycle action did not acquire the lock"
	sleep 0.05
done
if ss_lifecycle_lock_execute "$lock_file" 0 record_action interleaved; then fail "contending lifecycle action bypassed the lock"; else status=$?; fi
[ "$status" -eq 1 ] || fail "lock contention returned $status instead of 1"
wait "$holder_pid" || fail "first lifecycle action failed"
[ "$(cat "$events")" = "$(printf 'begin\nend')" ] || fail "lifecycle actions interleaved"

rm -f "$lock_file"
sentinel="$TMP_DIR/sentinel"
printf 'preserve\n' > "$sentinel"
ln -s "$sentinel" "$lock_file"
if ss_lifecycle_lock_prepare "$lock_file"; then fail "symlink lock accepted"; fi
[ "$(cat "$sentinel")" = preserve ] || fail "symlink target changed"
rm -f "$lock_file"
: > "$lock_file"
chmod 644 "$lock_file"
if ss_lifecycle_lock_prepare "$lock_file"; then fail "permissive lock accepted"; fi
rm -f "$lock_file"
: > "$lock_file"
chmod 600 "$lock_file"
ln "$lock_file" "$TMP_DIR/extra-link"
if ss_lifecycle_lock_prepare "$lock_file"; then fail "hard-linked lock accepted"; fi

ACTION_FILE="$TMP_DIR/actions.sh"
awk '
	/^(ss_load_runtime_state|ss_load_enabled_selector|ss_read_backup_server|ss_drop_caches|ss_lifecycle_locked_action)\(\) \{$/ { capture = 1; found++ }
	capture { print }
	capture && /^}$/ { capture = 0; print "" }
	END { if (found != 5) exit 1 }
' "$SCRIPT" > "$ACTION_FILE"
[ -s "$ACTION_FILE" ] || fail "could not extract lifecycle action functions"
. "$ACTION_FILE"
: > "$events"
test_enable=1
test_adblock=0
fail_selector=0
fail_backup_selector=0
test_backup_server=backup-node
fail_close=0
fail_start=0
log() { :; }
nvram() {
	case "$1:$2" in
		get:ss_adblock) printf '%s\n' "$test_adblock" ;;
		get_checked:ss_enable)
			[ "$fail_selector" -eq 0 ] || return "$fail_selector"
			printf '%s\n' "$test_enable"
			;;
		get_checked:backup_server)
			printf 'backup-selector\n' >> "$events"
			[ "$fail_backup_selector" -eq 0 ] || return "$fail_backup_selector"
			printf '%s\n' "$test_backup_server"
			;;
		get:*) printf '\n' ;;
		*) return 2 ;;
	esac
}
ss_load_runtime_state() { printf 'state\n' >> "$events"; }
ss_drop_caches() { printf 'caches\n' >> "$events"; }
ssp_close() { printf 'close\n' >> "$events"; [ "$fail_close" -eq 0 ] || return "$fail_close"; }
ssp_start() { printf 'start\n' >> "$events"; [ "$fail_start" -eq 0 ] || return "$fail_start"; }
ssp_start_for_firmware_restore() { printf 'restore-start\n' >> "$events"; }
ressp() { printf 'reserver:%s\n' "$1" >> "$events"; }

: > "$events"
ss_lifecycle_locked_action restart || fail "enabled restart failed"
[ "$(cat "$events")" = "$(printf 'state\nclose\nstart\ncaches')" ] || fail "restart was not serialized stop-before-start"
: > "$events"
test_enable=0
ss_lifecycle_locked_action restart || fail "disabled restart failed"
[ "$(cat "$events")" = "$(printf 'state\nclose\ncaches')" ] || fail "disabled restart unexpectedly started the proxy"
: > "$events"
test_enable=2
if ss_lifecycle_locked_action restart; then fail "invalid enable selector was accepted"; else status=$?; fi
[ "$status" -eq 22 ] || fail "invalid selector returned $status instead of 22"
[ ! -s "$events" ] || fail "invalid selector changed service state"
: > "$events"
test_enable=1
fail_selector=41
if ss_lifecycle_locked_action restart; then fail "selector read failure was accepted"; else status=$?; fi
[ "$status" -eq 41 ] || fail "selector read failure changed to $status"
[ ! -s "$events" ] || fail "restart stopped the service after selector read failure"
: > "$events"
fail_selector=0
fail_close=37
if ss_lifecycle_locked_action restart; then fail "restart continued after stop failure"; else status=$?; fi
[ "$status" -eq 37 ] || fail "stop failure changed to $status"
[ "$(cat "$events")" = "$(printf 'state\nclose')" ] || fail "restart launched after stop failure"
: > "$events"
fail_close=0
fail_start=39
if ss_lifecycle_locked_action restart; then fail "restart hid startup failure"; else status=$?; fi
[ "$status" -eq 39 ] || fail "startup failure changed to $status"
[ "$(cat "$events")" = "$(printf 'state\nclose\nstart')" ] || fail "cache flush ran after startup failure"
: > "$events"
fail_start=0
fail_selector=0
test_enable=0
ss_lifecycle_locked_action start || fail "disabled start failed"
[ ! -s "$events" ] || fail "disabled start performed service work"
: > "$events"
test_enable=1
ss_lifecycle_locked_action start || fail "enabled start failed"
[ "$(cat "$events")" = "$(printf 'state\nstart\ncaches')" ] || fail "enabled start order changed"
: > "$events"
test_enable=1
ss_lifecycle_locked_action start-for-firmware-restore || fail "firmware restore start failed"
[ "$(cat "$events")" = "$(printf 'state\nrestore-start\ncaches')" ] || fail "firmware restore action changed"
: > "$events"
test_backup_server=backup-node
fail_backup_selector=0
ss_lifecycle_locked_action reserver || fail "backup switch failed with a valid selector"
[ "$(cat "$events")" = "$(printf 'state\nbackup-selector\nclose\nreserver:backup-node\ncaches')" ] || fail "backup selector was not validated and captured before primary shutdown"

: > "$events"
fail_backup_selector=43
if ss_lifecycle_locked_action reserver; then fail "backup switch accepted an unreadable selector"; else status=$?; fi
[ "$status" -eq 43 ] || fail "backup selector failure returned $status instead of 43"
[ "$(cat "$events")" = "$(printf 'state\nbackup-selector')" ] || fail "backup selector failure stopped or changed the primary proxy"

: > "$events"
fail_backup_selector=0
fail_close=37
if ss_lifecycle_locked_action reserver; then fail "backup switch continued after stop failure"; else status=$?; fi
[ "$status" -eq 37 ] || fail "backup-switch stop failure returned $status instead of 37"
[ "$(cat "$events")" = "$(printf 'state\nbackup-selector\nclose')" ] || fail "backup launch ran after primary stop failed"

: > "$events"
fail_close=0
fail_selector=41
ss_lifecycle_locked_action stop || fail "explicit stop depended on enable selector availability"
[ "$(cat "$events")" = "$(printf 'state\nclose\ncaches')" ] || fail "explicit stop was skipped after selector failure"

echo "Shadowsocks lifecycle lock, FD hygiene and action serialization regressions: PASS"
