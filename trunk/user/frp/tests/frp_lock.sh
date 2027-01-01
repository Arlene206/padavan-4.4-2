#!/bin/sh
# Host regression for FRP's stable lifecycle lock and bounded serialization.
set -eu
repo_root=$(CDPATH= cd -- "$(dirname "$0")/../../../.." && pwd)
test_root=$(mktemp -d /tmp/frp-lock-test.XXXXXX)
trap 'rm -rf "$test_root"' EXIT HUP INT TERM

TEST_FRPC_ENABLE=1
TEST_FRPS_ENABLE=1
TEST_HTTP_USERNAME=root
nvram()
{
	case "$2" in
		frpc_enable) printf '%s\n' "$TEST_FRPC_ENABLE" ;;
		frps_enable) printf '%s\n' "$TEST_FRPS_ENABLE" ;;
		http_username) printf '%s\n' "$TEST_HTTP_USERNAME" ;;
		*) printf '\n' ;;
	esac
}
logger() { :; }
set -- __test_source__
. "$repo_root/trunk/user/frp/frp.sh" __test_source__

# Model the boot-created sticky /var/lock plus root-private FRP child.
shared_lock_root="$test_root/shared"
LOCK_DIR="$shared_lock_root/frp"
mkdir "$shared_lock_root"
chmod 1777 "$shared_lock_root"
mkdir "$LOCK_DIR"
chmod 700 "$LOCK_DIR"
LOCK_PATH="$LOCK_DIR/lifecycle.lock"
frp_lifecycle_lock_path() { printf '%s\n' "$LOCK_PATH"; }
fail() { echo "FRP lock regression: FAIL: $*" >&2; exit 1; }

command -v flock >/dev/null 2>&1 || fail "host flock command is unavailable"
frp_lifecycle_lock_prepare "$LOCK_PATH" || fail "safe pre-provisioned private lock file was rejected"
[ "$(stat -c '%a' "$LOCK_DIR")" = 700 ] || fail "private lock directory mode is not 0700"
[ "$(stat -c '%a' "$LOCK_PATH")" = 600 ] || fail "lock file mode is not 0600"
[ "$(stat -c '%h' "$LOCK_PATH")" = 1 ] || fail "lock file has more than one hard link"
first_inode=$(stat -c '%i' "$LOCK_PATH")
frp_lifecycle_lock_prepare "$LOCK_PATH" || fail "existing lock file was rejected"
[ "$(stat -c '%i' "$LOCK_PATH")" = "$first_inode" ] ||
	fail "lock preparation replaced the stable inode"

# Never follow a symlink, even when its referent is a regular file.
printf 'untouched\n' > "$test_root/referent"
ln -s "$test_root/referent" "$LOCK_DIR/symlink.lock"
LOCK_PATH="$LOCK_DIR/symlink.lock"
if frp_lifecycle_lock_prepare "$LOCK_PATH"; then fail "symlink lock path was accepted"; fi
[ "$(cat "$test_root/referent")" = untouched ] || fail "symlink referent was modified"

# A hard-linked or world-readable lock could split ownership or disclose lock state.
printf 'lock\n' > "$LOCK_DIR/hardlink.lock"
chmod 600 "$LOCK_DIR/hardlink.lock"
ln "$LOCK_DIR/hardlink.lock" "$LOCK_DIR/second-link"
LOCK_PATH="$LOCK_DIR/hardlink.lock"
if frp_lifecycle_lock_prepare "$LOCK_PATH"; then fail "hard-linked lock path was accepted"; fi
printf 'lock\n' > "$LOCK_DIR/world-readable.lock"
chmod 644 "$LOCK_DIR/world-readable.lock"
LOCK_PATH="$LOCK_DIR/world-readable.lock"
if frp_lifecycle_lock_prepare "$LOCK_PATH"; then fail "world-readable lock path was accepted"; fi
mkfifo "$LOCK_DIR/fifo.lock"
LOCK_PATH="$LOCK_DIR/fifo.lock"
if frp_lifecycle_lock_prepare "$LOCK_PATH"; then fail "FIFO lock path was accepted"; fi
mkdir "$test_root/real-dir"
chmod 700 "$test_root/real-dir"
ln -s "$test_root/real-dir" "$shared_lock_root/link-dir"
LOCK_PATH="$shared_lock_root/link-dir/nested.lock"
if frp_lifecycle_lock_prepare "$LOCK_PATH"; then fail "symlink lock directory was accepted"; fi
# A pre-created non-directory cannot occupy the private lock namespace.
printf 'squat\n' > "$shared_lock_root/squatted"
LOCK_PATH="$shared_lock_root/squatted/lifecycle.lock"
if frp_lifecycle_lock_prepare "$LOCK_PATH"; then fail "pre-created lock namespace file was accepted"; fi
# The lock's shared parent must retain sticky protection.
mkdir "$test_root/nonsticky"
chmod 755 "$test_root/nonsticky"
mkdir "$test_root/nonsticky/frp"
chmod 700 "$test_root/nonsticky/frp"
LOCK_PATH="$test_root/nonsticky/frp/lifecycle.lock"
if frp_lifecycle_lock_prepare "$LOCK_PATH"; then fail "non-sticky lock parent was accepted"; fi

# Firmware ash may omit CONFIG_ASH_CMDCMD; the lock wrapper must rely on
# the real flock operation rather than the optional command builtin.
(
	command() { return 127; }
	frp_lifecycle_lock_prepare() { :; }
	frp_lifecycle_lock_execute() { shift 2; "$@"; }
	frp_lifecycle_locked_action() {
		[ "$1" = status ] || return 2
		return 3
	}
	if frp_lifecycle_lock_run status; then
		no_command_status=0
	else
		no_command_status=$?
	fi
	[ "$no_command_status" -eq 3 ] ||
		fail "status required the optional command builtin (got $no_command_status)"
)

# A missing flock applet is not lock contention and must fail immediately.
(
	flock() { return 127; }
	if frp_lifecycle_lock_execute "$LOCK_PATH" 0 lock_action; then
		fail "lock execution accepted missing flock"
	else
		missing_flock_status=$?
	fi
	[ "$missing_flock_status" -eq 127 ] ||
		fail "missing flock status changed to $missing_flock_status"
	if ( : >&9 ) 2>/dev/null; then
		fail "FD 9 leaked after missing flock"
	fi
)

# Lock actions propagate success and failure, and always close reserved FD 9.
LOCK_PATH="$LOCK_DIR/lifecycle.lock"
ACTION_CALLS=0
lock_action() { ACTION_CALLS=$((ACTION_CALLS + 1)); return 0; }
frp_lifecycle_lock_execute "$LOCK_PATH" 0 lock_action ||
	fail "uncontended lock action failed"
[ "$ACTION_CALLS" -eq 1 ] || fail "successful action was not invoked exactly once"
if ( : <&9 ) 2>/dev/null || ( : >&9 ) 2>/dev/null; then
	fail "launcher left reserved FD 9 open"
fi
lock_fail_action() { return 7; }
if frp_lifecycle_lock_execute "$LOCK_PATH" 0 lock_fail_action; then
	fail "action failure was swallowed"
else
	action_status=$?
fi
[ "$action_status" -eq 7 ] || fail "action failure status was not propagated"

# The launcher reserves FD 9; an inherited descriptor must be rejected.
exec 9>&1
if frp_lifecycle_lock_execute "$LOCK_PATH" 0 lock_action; then
	fail "inherited lock FD 9 was accepted"
fi
exec 9>&-
[ "$ACTION_CALLS" -eq 1 ] || fail "action ran while FD 9 was already occupied"

# A competing launcher owns the same inode. The waiting caller must time out
# without executing its action or leaving the reserved descriptor open.
READY="$test_root/holder-ready"
(
	exec 8>>"$LOCK_PATH"
	flock -n 8 || exit 1
	: > "$READY"
	command sleep 3
) &
holder_pid=$!
ready_attempt=0
while [ ! -f "$READY" ] && [ "$ready_attempt" -lt 100 ]; do
	command sleep 0.02
	ready_attempt=$((ready_attempt + 1))
done
[ -f "$READY" ] || fail "competing lock holder did not acquire the fixture lock"

# A failed sleep must abort lock waiting instead of spinning through retries.
ACTION_CALLS=0
LOCK_SLEEP_STATUS=73
LOCK_SLEEP_CALLS=0
sleep() { LOCK_SLEEP_CALLS=$((LOCK_SLEEP_CALLS + 1)); return "$LOCK_SLEEP_STATUS"; }
if frp_lifecycle_lock_execute "$LOCK_PATH" 5 lock_action; then
	fail "lock retry sleep failure was ignored"
else
	lock_sleep_status=$?
fi
unset -f sleep
[ "$lock_sleep_status" -eq "$LOCK_SLEEP_STATUS" ] ||
	fail "lock retry sleep failure status was not preserved"
[ "$LOCK_SLEEP_CALLS" -eq 1 ] || fail "lock retry sleep failure caused a busy retry loop"
[ "$ACTION_CALLS" -eq 0 ] || fail "lock action ran after retry sleep failed"
if ( : <&9 ) 2>/dev/null || ( : >&9 ) 2>/dev/null; then
	fail "sleep failure left reserved FD 9 open"
fi

echo "FRP lifecycle lock aborts failed backoff without spinning or leaking FD 9: PASS"

ACTION_CALLS=0
LOCK_SLEEP_CALLS=0
sleep() { LOCK_SLEEP_CALLS=$((LOCK_SLEEP_CALLS + 1)); command sleep "$1"; }
if frp_lifecycle_lock_execute "$LOCK_PATH" 1 lock_action; then
	fail "contended lock action did not time out"
fi
unset -f sleep
[ "$ACTION_CALLS" -eq 0 ] || fail "action ran without acquiring the lock"
[ "$LOCK_SLEEP_CALLS" -eq 1 ] || fail "lock wait was not bounded to one retry interval"
if ( : <&9 ) 2>/dev/null || ( : >&9 ) 2>/dev/null; then
	fail "timeout left reserved FD 9 open"
fi
wait "$holder_pid" || fail "competing lock holder failed"

# The lock remains usable after the previous holder releases it.
ACTION_CALLS=0
frp_lifecycle_lock_execute "$LOCK_PATH" 0 lock_action ||
	fail "lock did not recover after contention"
[ "$ACTION_CALLS" -eq 1 ] || fail "recovered lock action did not run"

echo "FRP lifecycle lock protects launcher actions with a stable private inode: PASS"
echo "FRP lifecycle lock rejects unsafe paths and does not leak FD 9: PASS"
echo "FRP lifecycle lock rejects shared-directory lock squatting and unsafe parents: PASS"
echo "FRP lifecycle lock bounds contention and propagates action status: PASS"
