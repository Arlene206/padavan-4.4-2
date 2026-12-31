#!/bin/sh
set -eu
TEST_ROOT=$(mktemp -d /tmp/vlmcsd-start-rollback.XXXXXX)
trap 'rm -rf "$TEST_ROOT"' EXIT HUP INT TERM
SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
PROCESS_LIFECYCLE_LIB="$SCRIPT_DIR/../../shared/scripts/process_lifecycle.sh"
PL_LIFECYCLE_LOCK_ROOT="$TEST_ROOT/locks"
mkdir -m 700 "$PL_LIFECYCLE_LOCK_ROOT"
export PROCESS_LIFECYCLE_LIB PL_LIFECYCLE_LOCK_ROOT
sed '/^case "$1" in/,$d' "$SCRIPT_DIR/../vlmcsd.sh" > "$TEST_ROOT/functions.sh"
. "$TEST_ROOT/functions.sh"

TEST_STATE=absent
TEST_STOP_CALLS=0
TEST_SLEEP_CALLS=0
TEST_LATE_AFTER_SLEEP=0
TEST_UNKNOWN_AFTER_SLEEP=0
TEST_LAUNCH_STATUS=0
TEST_READINESS_STATUS=1
TEST_LOG="$TEST_ROOT/log"
: > "$TEST_LOG"
logger() { echo "$*" >> "$TEST_LOG"; }
pl_process_state() {
    [ "$#" -eq 1 ] && [ "$1" = vlmcsd ] || return 2
    case "$TEST_STATE" in absent) return 1 ;; running) return 0 ;; unknown) return 2 ;; *) return 2 ;; esac
}
pl_stop_named() {
    [ "$#" -eq 3 ] && [ "$1" = vlmcsd ] || return 2
    TEST_STOP_CALLS=$((TEST_STOP_CALLS + 1))
    case "$TEST_STATE" in running) TEST_STATE=absent; return 0 ;; absent) return 0 ;; *) return 2 ;; esac
}
vlmcsd() { return "$TEST_LAUNCH_STATUS"; }
pl_wait_started() { return "$TEST_READINESS_STATUS"; }
sleep() {
    TEST_SLEEP_CALLS=$((TEST_SLEEP_CALLS + 1))
    if [ "$TEST_SLEEP_CALLS" -eq "$TEST_LATE_AFTER_SLEEP" ] && [ "$TEST_LATE_AFTER_SLEEP" -gt 0 ]; then TEST_STATE=running; fi
    if [ "$TEST_SLEEP_CALLS" -eq "$TEST_UNKNOWN_AFTER_SLEEP" ] && [ "$TEST_UNKNOWN_AFTER_SLEEP" -gt 0 ]; then
        TEST_STATE=unknown
    elif [ "$TEST_UNKNOWN_AFTER_SLEEP" -gt 0 ] && [ "$TEST_SLEEP_CALLS" -gt "$TEST_UNKNOWN_AFTER_SLEEP" ]; then
        TEST_STATE=absent
    fi
    return 0
}
fail() { echo "FAIL: $*" >&2; exit 1; }

# Child appears just after the initial rollback stop saw ABSENT.
TEST_STATE=absent TEST_STOP_CALLS=0 TEST_SLEEP_CALLS=0
TEST_LATE_AFTER_SLEEP=1 TEST_UNKNOWN_AFTER_SLEEP=0
TEST_LAUNCH_STATUS=0 TEST_READINESS_STATUS=1
if func_start; then status=0; else status=$?; fi
[ "$status" -eq 1 ] || fail "readiness failure status changed to $status"
[ "$TEST_STOP_CALLS" -eq 2 ] || fail "late child was not stopped after initial ABSENT scan"
[ "$TEST_SLEEP_CALLS" -eq 3 ] || fail "rollback did not run three grace probes"
[ "$TEST_STATE" = absent ] || fail "late child survived rollback"
grep -F "confirmed absence after grace window" "$TEST_LOG" >/dev/null || fail "stable absence not logged"
echo "vlmcsd readiness timeout stops a child appearing after initial ABSENT: PASS"

# Even a nonzero daemonizer result can leave a detached child to reclaim.
TEST_STATE=absent TEST_STOP_CALLS=0 TEST_SLEEP_CALLS=0
TEST_LATE_AFTER_SLEEP=1 TEST_UNKNOWN_AFTER_SLEEP=0
TEST_LAUNCH_STATUS=23 TEST_READINESS_STATUS=1
if func_start; then status=0; else status=$?; fi
[ "$status" -eq 23 ] || fail "launch failure status changed to $status"
[ "$TEST_STOP_CALLS" -eq 2 ] || fail "launch-failure child was not stopped"
[ "$TEST_SLEEP_CALLS" -eq 3 ] || fail "launch-failure rollback skipped grace probes"
[ "$TEST_STATE" = absent ] || fail "launch-failure child survived rollback"
echo "vlmcsd launcher failure preserves status and reclaims a late child: PASS"

# UNKNOWN is sticky even when later samples report ABSENT.
TEST_STATE=absent TEST_STOP_CALLS=0 TEST_SLEEP_CALLS=0
TEST_LATE_AFTER_SLEEP=0 TEST_UNKNOWN_AFTER_SLEEP=1
TEST_LAUNCH_STATUS=0 TEST_READINESS_STATUS=2
if func_start; then status=0; else status=$?; fi
[ "$status" -eq 2 ] || fail "UNKNOWN readiness status changed to $status"
[ "$TEST_STOP_CALLS" -eq 1 ] || fail "UNKNOWN inventory authorized another stop"
[ "$TEST_SLEEP_CALLS" -eq 3 ] || fail "UNKNOWN rollback skipped grace probes"
[ "$TEST_STATE" = absent ] || fail "UNKNOWN fixture did not return to ABSENT"
grep -F "state=1 unknown=1" "$TEST_LOG" >/dev/null || fail "later ABSENT samples erased UNKNOWN"
echo "vlmcsd rollback keeps UNKNOWN sticky across later ABSENT samples: PASS"

# A direct rc command can revoke this listener while PID 1 starts it. The
# script-level lock must serialize both operations, including the startup
# interval before the daemon becomes visible in procfs.
LOCK_TEST_DIR="$TEST_ROOT/concurrent-lock"
mkdir -m 700 "$LOCK_TEST_DIR"
export TEST_ROOT LOCK_TEST_DIR
# Use separate shell processes, not POSIX subshells: the shared lock helper
# validates /proc/$/fd/8, and $ remains the parent PID in a subshell.
cat > "$TEST_ROOT/start-locked.sh" <<'START'
#!/bin/sh
. "$TEST_ROOT/functions.sh"
logger() { :; }
func_start() {
    : > "$LOCK_TEST_DIR/start-entered"
    lock_wait=0
    while [ ! -e "$LOCK_TEST_DIR/release-start" ]; do
        /bin/sleep 0.02
        lock_wait=$((lock_wait + 1))
        [ "$lock_wait" -lt 200 ] || return 2
    done
    : > "$LOCK_TEST_DIR/running"
    return 0
}
vlmcsd_run_locked start
START
cat > "$TEST_ROOT/stop-locked.sh" <<'STOP'
#!/bin/sh
. "$TEST_ROOT/functions.sh"
logger() { :; }
func_stop() {
    : > "$LOCK_TEST_DIR/stop-entered"
    rm -f "$LOCK_TEST_DIR/running"
    return 0
}
vlmcsd_run_locked stop
STOP
chmod 700 "$TEST_ROOT/start-locked.sh" "$TEST_ROOT/stop-locked.sh"
"$TEST_ROOT/start-locked.sh" &
lock_start_pid=$!
lock_wait=0
while [ ! -e "$LOCK_TEST_DIR/start-entered" ]; do
    /bin/sleep 0.02
    lock_wait=$((lock_wait + 1))
    [ "$lock_wait" -lt 200 ] || {
        : > "$LOCK_TEST_DIR/release-start"
        wait "$lock_start_pid" || :
        fail "locked VLMCSd start did not reach its launch phase"
    }
done

"$TEST_ROOT/stop-locked.sh" &
lock_stop_pid=$!
/bin/sleep 0.1
[ ! -e "$LOCK_TEST_DIR/stop-entered" ] || {
    : > "$LOCK_TEST_DIR/release-start"
    wait "$lock_start_pid" || :
    wait "$lock_stop_pid" || :
    fail "VLMCSd stop bypassed the lock held by an in-progress start"
}
: > "$LOCK_TEST_DIR/release-start"
wait "$lock_start_pid" || fail "VLMCSd locked start failed"
wait "$lock_stop_pid" || fail "VLMCSd lock waiter failed after startup"
[ -e "$LOCK_TEST_DIR/stop-entered" ] || fail "VLMCSd stop never acquired the released lock"
[ ! -e "$LOCK_TEST_DIR/running" ] || fail "serialized VLMCSd stop left the server running"
echo "vlmcsd start/stop operations share one cross-process lifecycle lock: PASS"
