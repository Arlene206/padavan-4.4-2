#!/bin/sh
set -eu

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
SCRIPT="$SCRIPT_DIR/../iperf3.sh"
TMP_DIR=$(mktemp -d "${TMPDIR:-/tmp}/iperf3-process.XXXXXX")
export TMP_DIR
trap 'rm -rf "$TMP_DIR"' EXIT HUP INT TERM
PROCESS_LIFECYCLE_LIB="$SCRIPT_DIR/../../shared/scripts/process_lifecycle.sh"
PL_LIFECYCLE_LOCK_ROOT="$TMP_DIR/lifecycle-locks"
mkdir -m 700 "$PL_LIFECYCLE_LOCK_ROOT"
export PROCESS_LIFECYCLE_LIB PL_LIFECYCLE_LOCK_ROOT

BIN_DIR="$TMP_DIR/bin"
PROC_ROOT="$TMP_DIR/proc"
EVENTS="$TMP_DIR/events"
mkdir -p "$BIN_DIR" "$PROC_ROOT/1"
: > "$EVENTS"
IPERF3_TEST_LOGS="$TMP_DIR/logger.log"
: > "$IPERF3_TEST_LOGS"
export IPERF3_TEST_LOGS

write_stat() {
    printf '%s (%s) S 0 1 1 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 %s\n' \
        "$1" "$2" "${3:-100}" > "$PROC_ROOT/$1/stat"
}
write_stat 1 init

cat > "$BIN_DIR/start-stop-daemon" <<'STUB'
#!/bin/sh
printf 'start:%s\n' "$*" >> "$IPERF3_TEST_EVENTS"
if [ "${IPERF3_TEST_HOLD_LAUNCH:-0}" -eq 1 ]; then
    : > "$IPERF3_TEST_LAUNCH_ENTERED"
    while [ ! -e "$IPERF3_TEST_LAUNCH_RELEASE" ]; do
        /bin/sleep 0.02
    done
    launch_status=${IPERF3_LAUNCH_STATUS:-0}
    if [ "$launch_status" -eq 0 ]; then
        launch_pid=${IPERF3_TEST_SERVER_PID:-450}
        mkdir -p "$IPERF3_TEST_PROC_ROOT/$launch_pid"
        printf '%s (%s) S 0 1 1 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 %s\n' \
            "$launch_pid" iperf3 "${launch_pid}00" > "$IPERF3_TEST_PROC_ROOT/$launch_pid/stat"
        ln -s "$IPERF3_TEST_BIN" "$IPERF3_TEST_PROC_ROOT/$launch_pid/exe"
        printf '%s\000-s\000' "$IPERF3_TEST_BIN" > "$IPERF3_TEST_PROC_ROOT/$launch_pid/cmdline"
    fi
    exit "$launch_status"
fi
exit "${IPERF3_LAUNCH_STATUS:-0}"
STUB

cat > "$BIN_DIR/killall" <<'STUB'
#!/bin/sh
printf 'killall:%s\n' "$*" >> "$IPERF3_TEST_EVENTS"
exit 99
STUB

cat > "$BIN_DIR/busybox" <<'STUB'
#!/bin/sh
[ "$1" = "kill" ] || exit 99
shift
printf 'signal:%s %s\n' "$1" "$2" >> "$IPERF3_TEST_EVENTS"
case "${IPERF3_KILL_MODE:-graceful}:$1" in
    term-stalls:-TERM|kill-fails:-TERM) ;;
    term-fails:-TERM|kill-fails:-KILL) exit 8 ;;
    *:-TERM|*:-KILL) rm -rf "$IPERF3_PROC_ROOT/$2" ;;
    *) exit 2 ;;
esac
STUB

cat > "$BIN_DIR/sleep" <<'STUB'
#!/bin/sh
sleep_count=0
[ ! -r "$IPERF3_TEST_SLEEP_COUNT" ] ||
    IFS= read -r sleep_count < "$IPERF3_TEST_SLEEP_COUNT"
sleep_count=$((sleep_count + 1))
printf '%s\n' "$sleep_count" > "$IPERF3_TEST_SLEEP_COUNT"
if [ "${IPERF3_TEST_LATE_AFTER_SLEEP:-0}" -eq "$sleep_count" ] &&
   [ -n "${IPERF3_TEST_LATE_PID:-}" ] &&
   [ ! -e "$IPERF3_TEST_LATE_MARKER" ]; then
    : > "$IPERF3_TEST_LATE_MARKER"
    mkdir -p "$IPERF3_TEST_PROC_ROOT/$IPERF3_TEST_LATE_PID"
    printf '%s (%s) S 0 1 1 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 %s\n' \
        "$IPERF3_TEST_LATE_PID" iperf3 "${IPERF3_TEST_LATE_PID}00" > \
        "$IPERF3_TEST_PROC_ROOT/$IPERF3_TEST_LATE_PID/stat"
    ln -s "$IPERF3_TEST_BIN" \
        "$IPERF3_TEST_PROC_ROOT/$IPERF3_TEST_LATE_PID/exe"
    printf '%s\000-s\000' "$IPERF3_TEST_BIN" > \
        "$IPERF3_TEST_PROC_ROOT/$IPERF3_TEST_LATE_PID/cmdline"
fi
exit 0
STUB

cat > "$BIN_DIR/logger" <<'STUB'
#!/bin/sh
printf '%s\n' "$*" >> "$IPERF3_TEST_LOGS"
exit 0
STUB
chmod 700 "$BIN_DIR/"*

: > "$TMP_DIR/iperf3"
chmod 700 "$TMP_DIR/iperf3"
export IPERF3_TEST_EVENTS="$EVENTS" IPERF3_PROC_ROOT="$PROC_ROOT"
IPERF3_TEST_SLEEP_COUNT="$TMP_DIR/sleep-count"
IPERF3_TEST_LATE_MARKER="$TMP_DIR/late-child-created"
IPERF3_TEST_PROC_ROOT="$PROC_ROOT"
IPERF3_TEST_BIN="$TMP_DIR/iperf3"
IPERF3_TEST_LAUNCH_ENTERED="$TMP_DIR/launch-entered"
IPERF3_TEST_LAUNCH_RELEASE="$TMP_DIR/launch-release"
IPERF3_TEST_SERVER_PID=450
export IPERF3_TEST_SLEEP_COUNT IPERF3_TEST_LATE_MARKER
export IPERF3_TEST_PROC_ROOT IPERF3_TEST_BIN
export IPERF3_TEST_LAUNCH_ENTERED IPERF3_TEST_LAUNCH_RELEASE IPERF3_TEST_SERVER_PID
export IPERF3_BIN="$TMP_DIR/iperf3"
PATH="$BIN_DIR:$PATH"
export PATH

fail() {
    echo "iperf3 process lifecycle regression: FAIL: $*" >&2
    exit 1
}

run_action() {
    sh "$SCRIPT" "$1"
}

# Source production functions for a deterministic signal-time PID-reuse test.
sed '/^case "$1" in/,$d' "$SCRIPT" > "$TMP_DIR/functions.sh"
. "$TMP_DIR/functions.sh"

readlink() {
    if [ "${IPERF3_SCAN_REUSE_DURING_EXE_LOOKUP:-0}" = 1 ] &&
       [ "$#" -eq 1 ] &&
       [ "$1" = "$IPERF3_PROC_ROOT/331/exe" ] &&
       [ ! -e "$IPERF3_SCAN_REUSE_TRIGGERED" ]; then
        : > "$IPERF3_SCAN_REUSE_TRIGGERED"
        write_stat 330 iperf3 200
    fi
    if [ "${IPERF3_REUSE_DURING_EXE_LOOKUP:-0}" = 1 ] &&
       [ "$#" -eq 1 ] &&
       [ "$1" = "$IPERF3_PROC_ROOT/328/exe" ] &&
       [ ! -e "$IPERF3_REUSE_TRIGGERED" ]; then
        : > "$IPERF3_REUSE_TRIGGERED"
        printf '%s (%s) S 0 1 1 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 101\n' \
            328 iperf3 > "$IPERF3_PROC_ROOT/328/stat"
    fi
    /usr/bin/readlink "$@"
}

# Create a server-shaped procfs fixture. Matching comm alone is insufficient:
# executable path, server argv and start_time must all be available.
write_server() {
    pid="$1"
    mode="${2:-server}"
    mkdir -p "$PROC_ROOT/$pid"
    write_stat "$pid" iperf3
    ln -s "$IPERF3_BIN" "$PROC_ROOT/$pid/exe"
    case "$mode" in
        server) printf '%s\000-s\000' "$IPERF3_BIN" > "$PROC_ROOT/$pid/cmdline" ;;
        client) printf '%s\000-c\000127.0.0.1\000' "$IPERF3_BIN" > "$PROC_ROOT/$pid/cmdline" ;;
    esac
}

# Exact executable + server argv is recognized and stopped by PID only.
write_server 321
if run_action start; then
    :
else
    action_status=$?
    fail "verified server was not accepted as RUNNING (status=$action_status)"
fi
[ ! -s "$EVENTS" ] || fail "duplicate start was launched for a live server"
run_action stop || fail "verified server was not stopped"
grep -Fqx 'signal:-TERM 321' "$EVENTS" || fail "TERM was not sent to the exact server PID"
[ ! -d "$PROC_ROOT/321" ] || fail "stop fixture did not remove the verified server"
[ "$(grep -c '^killall:' "$EVENTS" || :)" -eq 0 ] || fail "stop used process-name-wide killall"

# Same comm and argv are insufficient when the executable is another file.
: > "$TMP_DIR/not-iperf3"
mkdir -p "$PROC_ROOT/322"
write_stat 322 iperf3
ln -s "$TMP_DIR/not-iperf3" "$PROC_ROOT/322/exe"
printf '%s\000-s\000' "$IPERF3_BIN" > "$PROC_ROOT/322/cmdline"
run_action stop || fail "same-name executable impostor should be treated as absent"
[ "$(grep -c '^signal:' "$EVENTS")" -eq 1 ] || fail "same-name impostor was signalled"

# The exact binary running in client mode is not the managed server.
rm -rf "$PROC_ROOT/322"
write_server 323 client
run_action stop || fail "iperf3 client must not be treated as the managed server"
[ "$(grep -c '^signal:' "$EVENTS")" -eq 1 ] || fail "iperf3 client was signalled"

# A decimal but zero start_time is not a process-generation identity.
# Stop must preserve UNKNOWN and must not issue a PID-scoped signal.
write_server 332
write_stat 332 iperf3 0
if run_action stop; then
    fail "zero start_time was accepted as a server identity"
else
    action_status=$?
fi
[ "$action_status" -eq 2 ] || fail "zero start_time returned $action_status, expected UNKNOWN 2"
[ "$(grep -c '^signal:' "$EVENTS")" -eq 1 ] || fail "zero-generation server received a signal"
rm -rf "$PROC_ROOT/332"
echo "iperf3 zero process start-time fails closed without signalling: PASS"

# A matching comm and executable with missing argv metadata is UNKNOWN.
rm -rf "$PROC_ROOT/323"
mkdir -p "$PROC_ROOT/324"
write_stat 324 iperf3
ln -s "$IPERF3_BIN" "$PROC_ROOT/324/exe"
: > "$PROC_ROOT/324/cmdline"
if run_action stop; then
    fail "missing server argv metadata was accepted as ABSENT"
else
    action_status=$?
fi
[ "$action_status" -eq 2 ] || fail "missing argv metadata returned $action_status, expected UNKNOWN"
[ "$(grep -c '^signal:' "$EVENTS")" -eq 1 ] || fail "UNKNOWN argv metadata authorized a signal"

# An incomplete unrelated proc entry is also UNKNOWN and blocks lifecycle ops.
mkdir -p "$PROC_ROOT/404"
if run_action start; then
    fail "startup accepted an incomplete procfs inventory"
else
    action_status=$?
fi
[ "$action_status" -eq 2 ] || fail "incomplete startup inventory returned $action_status, expected 2"
if run_action stop; then
    fail "stop accepted an incomplete procfs inventory"
else
    action_status=$?
fi
[ "$action_status" -eq 2 ] || fail "incomplete stop inventory returned $action_status, expected 2"
[ "$(grep -c '^signal:' "$EVENTS")" -eq 1 ] || fail "UNKNOWN procfs state authorized an extra signal"

# A stubborn verified server receives TERM then KILL after the bounded wait.
rm -rf "$PROC_ROOT/404" "$PROC_ROOT/324"
write_server 325
IPERF3_KILL_MODE=term-stalls run_action stop || fail "stubborn server did not complete force-stop"
[ "$(grep -Fxc 'signal:-TERM 325' "$EVENTS")" -eq 1 ] || fail "graceful TERM was not sent exactly once"
[ "$(grep -Fxc 'signal:-KILL 325' "$EVENTS")" -eq 1 ] || fail "validated KILL escalation was not sent exactly once"
[ ! -d "$PROC_ROOT/325" ] || fail "force-stop fixture did not remove the server"
[ "$(grep -c '^killall:' "$EVENTS" || :)" -eq 0 ] || fail "a stop path used process-name-wide killall"

# Signal helper failures must reach func_stop instead of being discarded.
write_server 326
export IPERF3_KILL_MODE=term-fails
if run_action stop; then
    fail "failed TERM signal was reported as a successful stop"
else
    action_status=$?
fi
unset IPERF3_KILL_MODE
[ "$action_status" -eq 2 ] || fail "failed TERM returned $action_status, expected UNKNOWN/error 2"
[ "$(grep -Fxc 'signal:-TERM 326' "$EVENTS")" -eq 1 ] || fail "failed TERM attempt was not recorded"
[ "$(grep -Fxc 'signal:-KILL 326' "$EVENTS" || :)" -eq 0 ] || fail "KILL was attempted after TERM failed"
[ -d "$PROC_ROOT/326" ] || fail "failed TERM unexpectedly removed the server fixture"
rm -rf "$PROC_ROOT/326"

# The same contract applies to a failed force-kill after a stubborn TERM.
write_server 327
export IPERF3_KILL_MODE=kill-fails
if run_action stop; then
    fail "failed KILL signal was reported as a successful stop"
else
    action_status=$?
fi
unset IPERF3_KILL_MODE
[ "$action_status" -eq 2 ] || fail "failed KILL returned $action_status, expected UNKNOWN/error 2"
[ "$(grep -Fxc 'signal:-TERM 327' "$EVENTS")" -eq 1 ] || fail "stubborn server did not receive TERM"
[ "$(grep -Fxc 'signal:-KILL 327' "$EVENTS")" -eq 1 ] || fail "failed KILL attempt was not recorded"
[ -d "$PROC_ROOT/327" ] || fail "failed KILL unexpectedly removed the server fixture"
rm -rf "$PROC_ROOT/327"

# Confirmed ABSENT permits the normal launcher; the fake launcher does not
# create a daemon, so the bounded startup readiness check must fail.
if run_action start; then
    action_status=0
else
    action_status=$?
fi
[ "$action_status" -eq 1 ] || fail "mock launcher without a daemon returned $action_status, expected 1"
grep -Fq 'start:-S -b -x ' "$EVENTS" || fail "confirmed ABSENT state did not invoke the launcher"

# Recycle the PID during the executable-link lookup. The post-lookup stat
# sample must reject the mixed identity before any PID-scoped signal.
rm -rf "$PROC_ROOT/321"
write_server 328
IPERF3_EXPECTED_EXE=$(/usr/bin/readlink -f "$IPERF3_BIN")
IPERF3_REUSE_TRIGGERED="$TMP_DIR/reuse-triggered"
export IPERF3_REUSE_TRIGGERED
: > "$EVENTS"
IPERF3_REUSE_DURING_EXE_LOOKUP=1
export IPERF3_REUSE_DURING_EXE_LOOKUP
if iperf3_signal_one 328 100 -TERM; then
    fail "PID replacement during executable lookup was accepted"
else
    action_status=$?
fi
[ "$action_status" -eq 1 ] || fail "PID-reuse race should be a replaced identity (status=$action_status)"
[ -e "$IPERF3_REUSE_TRIGGERED" ] || fail "PID-reuse injection did not run during executable lookup"
[ ! -s "$EVENTS" ] || fail "replacement process received a PID-scoped signal"
unset IPERF3_REUSE_DURING_EXE_LOOKUP
echo "iperf3 revalidates start_time after executable and argv lookup: PASS"
rm -rf "$PROC_ROOT/328"

# Recycle an early process while a later executable is inspected. The complete
# scan must fail closed without exposing the already accepted PID 330.
rm -rf "$PROC_ROOT/330" "$PROC_ROOT/331"
write_server 330
write_server 331
IPERF3_SCAN_REUSE_TRIGGERED="$TMP_DIR/full-scan-reuse-triggered"
IPERF3_SCAN_REUSE_DURING_EXE_LOOKUP=1
export IPERF3_SCAN_REUSE_TRIGGERED IPERF3_SCAN_REUSE_DURING_EXE_LOOKUP
if iperf3_scan_once; then
    scan_status=0
else
    scan_status=$?
fi
unset IPERF3_SCAN_REUSE_DURING_EXE_LOOKUP
[ -e "$IPERF3_SCAN_REUSE_TRIGGERED" ] || fail "later-PID generation-reuse injection did not run"
[ "$scan_status" -eq 2 ] || fail "full procfs scan accepted a recycled earlier PID (status=$scan_status)"
[ -z "$IPERF3_MATCHES" ] || fail "UNKNOWN scan published a partial PID snapshot: $IPERF3_MATCHES"
[ "$IPERF3_MATCH_COUNT" -eq 0 ] || fail "UNKNOWN scan published a partial PID count: $IPERF3_MATCH_COUNT"
grep -E ' 200$' "$PROC_ROOT/330/stat" >/dev/null || fail "replacement PID start_time was not written"
echo "iperf3 full procfs scan revalidates original PID generations: PASS"
rm -rf "$PROC_ROOT/330" "$PROC_ROOT/331"


# Model firmware ash builds without the optional command -v builtin.
# A verified existing server must still be recognized without launching a duplicate.
write_server 329
command() {
    return 127
}
if func_start; then
    :
else
    action_status=$?
    fail "existing server was not recognized without command -v (status=$action_status)"
fi
[ ! -s "$EVENTS" ] || fail "server was relaunched when its verified identity was already running"
echo "iperf3 lifecycle works without optional ash command -v builtin: PASS"


# The initial rollback stop sees ABSENT; a detached child appears during
# the grace window and must be stopped from a fresh identity snapshot.
rm -rf "$PROC_ROOT/329" "$PROC_ROOT/398"
: > "$EVENTS"
: > "$TMP_DIR/sleep-count"
rm -f "$IPERF3_TEST_LATE_MARKER"
IPERF3_TEST_LATE_PID=398
IPERF3_TEST_LATE_AFTER_SLEEP=4
export IPERF3_TEST_LATE_PID IPERF3_TEST_LATE_AFTER_SLEEP
if run_action start; then
    action_status=0
else
    action_status=$?
fi
[ "$action_status" -eq 1 ] || fail "late-child startup timeout returned $action_status, expected 1"
[ -e "$IPERF3_TEST_LATE_MARKER" ] || fail "late child was not injected after the initial rollback stop"
grep -Fqx 'signal:-TERM 398' "$EVENTS" || fail "late child did not receive identity-checked TERM rollback"
[ ! -d "$PROC_ROOT/398" ] || fail "late child survived the rollback grace window"
grep -Fq 'startup rollback confirmed server absence after grace window' "$IPERF3_TEST_LOGS" || fail "grace-window startup rollback was not logged"
unset IPERF3_TEST_LATE_PID IPERF3_TEST_LATE_AFTER_SLEEP
echo "iperf3 failed readiness stops a child that appears after initial ABSENT rollback scan: PASS"

# A nonzero daemonizer result still owns any child that becomes visible in its
# rollback grace window; preserve the launcher's original status after cleanup.
rm -rf "$PROC_ROOT/398" "$PROC_ROOT/399"
: > "$EVENTS"
: > "$TMP_DIR/sleep-count"
rm -f "$IPERF3_TEST_LATE_MARKER"
IPERF3_LAUNCH_STATUS=7
IPERF3_TEST_LATE_PID=399
IPERF3_TEST_LATE_AFTER_SLEEP=1
export IPERF3_LAUNCH_STATUS IPERF3_TEST_LATE_PID IPERF3_TEST_LATE_AFTER_SLEEP
if run_action start; then
    action_status=0
else
    action_status=$?
fi
[ "$action_status" -eq 7 ] || fail "launcher failure cleanup changed original status to $action_status"
[ -e "$IPERF3_TEST_LATE_MARKER" ] || fail "launcher-failure late child was not injected"
grep -Fqx 'signal:-TERM 399' "$EVENTS" || fail "launcher-failure late child did not receive identity-checked TERM"
[ ! -d "$PROC_ROOT/399" ] || fail "launcher-failure late child survived rollback"
grep -Fq 'server launcher failed (status=7)' "$IPERF3_TEST_LOGS" || fail "original launcher failure status was not logged"
unset IPERF3_LAUNCH_STATUS IPERF3_TEST_LATE_PID IPERF3_TEST_LATE_AFTER_SLEEP
echo "iperf3 launcher failure preserves status and rolls back late detached child: PASS"


# Race a stop against the interval after start-stop-daemon has forked but
# before the server child is visible. Without the shared service lock, stop
# reports ABSENT and returns before startup publishes the process.
rm -rf "$PROC_ROOT/450"
rm -f "$IPERF3_TEST_LAUNCH_ENTERED" "$IPERF3_TEST_LAUNCH_RELEASE" "$TMP_DIR/stop-finished"
: > "$EVENTS"
IPERF3_TEST_HOLD_LAUNCH=1
export IPERF3_TEST_HOLD_LAUNCH
run_action start > "$TMP_DIR/concurrent-start.log" 2>&1 &
concurrent_start_pid=$!
launch_wait=0
while [ ! -e "$IPERF3_TEST_LAUNCH_ENTERED" ]; do
    /bin/sleep 0.02
    launch_wait=$((launch_wait + 1))
    [ "$launch_wait" -lt 200 ] || {
        : > "$IPERF3_TEST_LAUNCH_RELEASE"
        wait "$concurrent_start_pid" || :
        fail "iperf3 concurrent-start fixture never entered the detached launcher"
    }
done
(
    run_action stop
    : > "$TMP_DIR/stop-finished"
) > "$TMP_DIR/concurrent-stop.log" 2>&1 &
concurrent_stop_pid=$!
/bin/sleep 0.1
[ ! -e "$TMP_DIR/stop-finished" ] || {
    : > "$IPERF3_TEST_LAUNCH_RELEASE"
    wait "$concurrent_start_pid" || :
    wait "$concurrent_stop_pid" || :
    fail "iperf3 stop bypassed the lock held by an in-progress detached start"
}
: > "$IPERF3_TEST_LAUNCH_RELEASE"
if wait "$concurrent_start_pid"; then
    :
else
    concurrent_start_status=$?
    wait "$concurrent_stop_pid" || :
    echo "iperf3 concurrent start exit status: $concurrent_start_status" >&2
    echo "--- concurrent start output ---" >&2
    cat "$TMP_DIR/concurrent-start.log" >&2
    echo "--- concurrent stop output ---" >&2
    cat "$TMP_DIR/concurrent-stop.log" >&2
    echo "--- lifecycle events ---" >&2
    cat "$EVENTS" >&2
    echo "--- logger output ---" >&2
    cat "$IPERF3_TEST_LOGS" >&2
    fail "iperf3 locked startup failed"
fi
wait "$concurrent_stop_pid" || fail "iperf3 lock waiter failed after startup"
[ -e "$TMP_DIR/stop-finished" ] || fail "iperf3 stop did not complete after lock release"
[ ! -d "$PROC_ROOT/450" ] || fail "serialized iperf3 stop left the newly started server running"
grep -Fqx 'signal:-TERM 450' "$EVENTS" || fail "serialized iperf3 stop did not signal the published server"
unset IPERF3_TEST_HOLD_LAUNCH
echo "iperf3 start/stop operations share one cross-process lifecycle lock: PASS"

# Restart must preserve the active listener when its replacement image is unavailable.
write_server 390
: > "$EVENTS"
chmod 600 "$IPERF3_BIN"
if run_action restart; then
    action_status=0
else
    action_status=$?
fi
chmod 700 "$IPERF3_BIN"
[ "$action_status" -eq 127 ] || fail "missing replacement image returned $action_status, expected 127"
[ -d "$PROC_ROOT/390" ] || fail "restart removed the active server before checking the replacement image"
[ ! -s "$EVENTS" ] || fail "restart signalled or relaunched a server with a non-executable replacement image"
rm -rf "$PROC_ROOT/390"
echo "iperf3 restart preserves a running server when the replacement image is unavailable: PASS"

# Restart can compensate a stop error only after a fresh complete ABSENT inventory.
IPERF3_RESTART_STATE=1
IPERF3_RESTART_STARTS=0
iperf3_process_state() { return "$IPERF3_RESTART_STATE"; }
func_stop() { return 23; }
func_start() { IPERF3_RESTART_STARTS=$((IPERF3_RESTART_STARTS + 1)); return 0; }
if func_restart; then action_status=0; else action_status=$?; fi
[ "$action_status" -eq 0 ] || fail "confirmed ABSENT did not permit restart after stop error"
[ "$IPERF3_RESTART_STARTS" -eq 1 ] || fail "confirmed ABSENT did not launch replacement server"
IPERF3_RESTART_STATE=0 IPERF3_RESTART_STARTS=0
if func_restart; then action_status=0; else action_status=$?; fi
[ "$action_status" -eq 23 ] || fail "RUNNING stop error changed status to $action_status"
[ "$IPERF3_RESTART_STARTS" -eq 0 ] || fail "RUNNING server inventory authorized replacement start"
IPERF3_RESTART_STATE=2 IPERF3_RESTART_STARTS=0
if func_restart; then action_status=0; else action_status=$?; fi
[ "$action_status" -eq 23 ] || fail "UNKNOWN stop error changed status to $action_status"
[ "$IPERF3_RESTART_STARTS" -eq 0 ] || fail "UNKNOWN inventory authorized replacement start"
echo "iperf3 restart compensates failed stop only after confirmed ABSENT: PASS"


echo "iperf3 exact executable/argv stop, start_time identity, UNKNOWN inventory, bounded TERM/KILL and startup readiness: PASS"

# A stop contender must not interleave between restart's stop and start phases.
RESTART_DIR="$TMP_DIR/concurrent-restart"
mkdir -m 700 "$RESTART_DIR"
export RESTART_DIR
cat > "$TMP_DIR/restart-locked.sh" <<'RESTART'
#!/bin/sh
. "$TMP_DIR/functions.sh"
log_message() { :; }
func_stop() {
    : > "$RESTART_DIR/restart-stop-entered"
    wait_count=0
    while [ ! -e "$RESTART_DIR/release-restart" ]; do
        /bin/sleep 0.02
        wait_count=$((wait_count + 1))
        [ "$wait_count" -lt 200 ] || return 2
    done
    return 0
}
func_start() {
    : > "$RESTART_DIR/restart-start-entered"
    : > "$RESTART_DIR/running"
    return 0
}
iperf3_run_locked restart
RESTART
cat > "$TMP_DIR/stop-after-restart.sh" <<'STOP'
#!/bin/sh
. "$TMP_DIR/functions.sh"
log_message() { :; }
func_stop() {
    : > "$RESTART_DIR/concurrent-stop-entered"
    rm -f "$RESTART_DIR/running"
    return 0
}
iperf3_run_locked stop
STOP
chmod 700 "$TMP_DIR/restart-locked.sh" "$TMP_DIR/stop-after-restart.sh"
"$TMP_DIR/restart-locked.sh" &
restart_pid=$!
wait_count=0
while [ ! -e "$RESTART_DIR/restart-stop-entered" ]; do
    /bin/sleep 0.02
    wait_count=$((wait_count + 1))
    [ "$wait_count" -lt 200 ] || {
        : > "$RESTART_DIR/release-restart"
        wait "$restart_pid" || :
        fail "iperf3 restart did not reach stop phase"
    }
done
"$TMP_DIR/stop-after-restart.sh" &
stop_pid=$!
/bin/sleep 0.1
[ ! -e "$RESTART_DIR/concurrent-stop-entered" ] || {
    : > "$RESTART_DIR/release-restart"
    wait "$restart_pid" || :
    wait "$stop_pid" || :
    fail "iperf3 stop interleaved with an in-progress restart"
}
: > "$RESTART_DIR/release-restart"
wait "$restart_pid" || fail "iperf3 locked restart failed"
wait "$stop_pid" || fail "iperf3 stop waiter failed after restart"
[ -e "$RESTART_DIR/restart-start-entered" ] || fail "iperf3 restart skipped replacement start"
[ -e "$RESTART_DIR/concurrent-stop-entered" ] || fail "iperf3 stop waiter did not acquire released lock"
[ ! -e "$RESTART_DIR/running" ] || fail "serialized stop after restart left server running"
echo "iperf3 restart holds one cross-process lock across stop and replacement start: PASS"
