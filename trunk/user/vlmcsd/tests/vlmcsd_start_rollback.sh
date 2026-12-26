#!/bin/sh
set -eu
TEST_ROOT=$(mktemp -d /tmp/vlmcsd-start-rollback.XXXXXX)
trap 'rm -rf "$TEST_ROOT"' EXIT HUP INT TERM
: > "$TEST_ROOT/process-lifecycle.sh"
PROCESS_LIFECYCLE_LIB="$TEST_ROOT/process-lifecycle.sh"
export PROCESS_LIFECYCLE_LIB
SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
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
