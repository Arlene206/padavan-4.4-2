#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../../../.." && pwd)
TEST_TMP=$(mktemp -d "${TMPDIR:-/tmp}/ttyd-lifecycle.XXXXXX")
BIN="$TEST_TMP/bin"; STATE="$TEST_TMP/state"; EVENTS="$TEST_TMP/events"
NVRAM_LOG="$TEST_TMP/nvram"; START_LOG="$TEST_TMP/start"; SLEEP_COUNT="$TEST_TMP/sleep-count"
PROC_ROOT="$TEST_TMP/proc"
LIB="${PROCESS_LIFECYCLE_LIB:-$ROOT/trunk/user/shared/scripts/process_lifecycle.sh}"
SCRIPT="${TTYD_SCRIPT:-$ROOT/trunk/user/ttyd/ttyd.sh}"
mkdir -p "$BIN" "$PROC_ROOT/1" "$TEST_TMP/lifecycle-locks"
chmod 700 "$TEST_TMP/lifecycle-locks"
PL_LIFECYCLE_LOCK_ROOT="$TEST_TMP/lifecycle-locks"; export PL_LIFECYCLE_LOCK_ROOT
write_proc_stat()
{
	printf '%s (%s) S 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 1000\n' "$1" "$2"
}
write_proc_stat 1 init > "$PROC_ROOT/1/stat"
trap 'rm -rf "$TEST_TMP"' EXIT HUP INT TERM
cat > "$BIN/pidof" <<'STUB'
#!/bin/sh
case "$(cat "$MOCK_STATE")" in
 running|stubborn) echo 123; exit 0 ;;
 absent) exit 1 ;;
 unknown) exit 0 ;;
 malformed) echo "123 nope"; exit 0 ;;
 inconsistent) echo 123; exit 1 ;;
 error) exit 3 ;;
 *) exit 3 ;;
esac
STUB
cat > "$BIN/sleep" <<'STUB'
#!/bin/sh
if [ "$MOCK_SLEEP_FAIL_FIRST" -eq 1 ]; then
 count=$(cat "$MOCK_SLEEP_COUNT" 2>/dev/null || echo 0)
 count=$((count + 1))
 printf '%s\n' "$count" > "$MOCK_SLEEP_COUNT"
 if [ "$count" -eq 1 ]; then exit "$MOCK_SLEEP_FIRST_STATUS"; fi
fi
exit "$MOCK_SLEEP_STATUS"
STUB
cat > "$BIN/nvram" <<'STUB'
#!/bin/sh
printf '%s\n' "$*" >> "$MOCK_NVRAM_LOG"
case "$1" in
 get_checked)
  [ "$2" = ttyd_port ] || exit 9
  if [ "$MOCK_NVRAM_FAIL_AFTER_STOP" -eq 1 ] &&
     [ "$(cat "$MOCK_STATE")" = absent ]; then
   exit 43
  fi
  [ "$MOCK_NVRAM_GET_STATUS" -eq 0 ] || exit "$MOCK_NVRAM_GET_STATUS"
  printf '%s\n' "$MOCK_TTYD_PORT"
  ;;
 set) exit "$MOCK_NVRAM_SET_STATUS" ;;
 commit) exit "$MOCK_NVRAM_COMMIT_STATUS" ;;
 *) exit 9 ;;
esac
STUB
cat > "$BIN/start-stop-daemon" <<'STUB'
#!/bin/sh
printf '%s\n' "$*" >> "$MOCK_START_LOG"
[ ! -e "/proc/self/fd/8" ] || { echo "daemon inherited lifecycle lock fd" >> "$MOCK_EVENTS"; exit 99; }
[ "$MOCK_START_STATUS" -eq 0 ] || exit "$MOCK_START_STATUS"
case "$MOCK_START_APPEARS" in
 1)
  echo running > "$MOCK_STATE"
  mkdir -p "$PL_PROC_ROOT/123"
  printf '123 (ttyd) S 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 1000\n' > "$PL_PROC_ROOT/123/stat"
  ;;
 2) echo unknown > "$MOCK_STATE" ;;
esac
exit 0
STUB
cat > "$BIN/logger" <<'STUB'
#!/bin/sh
printf '%s\n' "$*" >> "$MOCK_EVENTS"
STUB
chmod 755 "$BIN/"*
PATH="$BIN:$PATH"; export PATH
export MOCK_STATE="$STATE" MOCK_EVENTS="$EVENTS" MOCK_NVRAM_LOG="$NVRAM_LOG" MOCK_START_LOG="$START_LOG" MOCK_SLEEP_COUNT="$SLEEP_COUNT"
export MOCK_TTYD_PORT="" MOCK_START_STATUS=0 MOCK_START_APPEARS=1
export MOCK_TERM_STATE=absent MOCK_KILL_STATE=absent MOCK_TERM_STATUS=0 MOCK_KILL_STATUS=0 MOCK_SLEEP_STATUS=0
export MOCK_SLEEP_FAIL_FIRST=0 MOCK_SLEEP_FIRST_STATUS=42
export MOCK_NVRAM_GET_STATUS=0 MOCK_NVRAM_SET_STATUS=0 MOCK_NVRAM_COMMIT_STATUS=0
export MOCK_NVRAM_FAIL_AFTER_STOP=0
export MOCK_LOCK_RELEASE_STATUS=0
REAL_PROCESS_LIFECYCLE_LIB="$LIB"
export REAL_PROCESS_LIFECYCLE_LIB
PL_PROC_ROOT="$PROC_ROOT"
export PL_PROC_ROOT
cat > "$TEST_TMP/process_lifecycle.sh" <<'WRAPPER'
. "$REAL_PROCESS_LIFECYCLE_LIB" || exit 127
pl_lifecycle_lock_release()
{
	printf 'lock-release\n' >> "$MOCK_EVENTS"
	exec 8>&-
	return "$MOCK_LOCK_RELEASE_STATUS"
}
pl_signal_pid()
{
	mock_signal_name=$1
	mock_signal_pid=$2
	case "$mock_signal_name" in
		TERM) mock_signal_state=$MOCK_TERM_STATE; mock_signal_status=$MOCK_TERM_STATUS ;;
		KILL) mock_signal_state=$MOCK_KILL_STATE; mock_signal_status=$MOCK_KILL_STATUS ;;
		*) return 2 ;;
	esac
	printf 'signal:%s:%s\n' "$mock_signal_name" "$mock_signal_pid" >> "$MOCK_EVENTS"
	printf '%s\n' "$mock_signal_state" > "$MOCK_STATE"
	if [ "$mock_signal_state" = absent ]; then
		rm -rf "$PL_PROC_ROOT/$mock_signal_pid"
	fi
	return "$mock_signal_status"
}
WRAPPER
LIB="$TEST_TMP/process_lifecycle.sh"
PROCESS_LIFECYCLE_LIB="$LIB"; export PROCESS_LIFECYCLE_LIB
fail(){ echo "ttyd lifecycle regression: FAIL: $*" >&2; exit 1; }
sync_proc_fixture()
{
	case "$(cat "$STATE")" in
		running|stubborn)
			mkdir -p "$PROC_ROOT/123"
			printf '123 (ttyd) S 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 1000\n' > "$PROC_ROOT/123/stat"
			;;
		*) rm -rf "$PROC_ROOT/123" ;;
	esac
}
reset()
{
	: > "$EVENTS"; : > "$NVRAM_LOG"; : > "$START_LOG"
	printf '%s\n' 0 > "$MOCK_SLEEP_COUNT"
	sync_proc_fixture
}
run(){ /bin/sh "$SCRIPT" "$1"; }
kills(){ grep -c '^signal:' "$EVENTS" 2>/dev/null || :; }

# A successful action still reports lifecycle-lock release failure.
echo absent > "$STATE"; reset
MOCK_TTYD_PORT=4444; MOCK_START_STATUS=0; MOCK_START_APPEARS=1
MOCK_LOCK_RELEASE_STATUS=47; export MOCK_TTYD_PORT MOCK_START_STATUS MOCK_START_APPEARS MOCK_LOCK_RELEASE_STATUS
if run start; then fail "successful start hid lifecycle lock release failure"; else rc=$?; fi
[ "$rc" -eq 47 ] && [ -s "$START_LOG" ] &&
 grep -q "Cannot release ttyd lifecycle lock (status=47)" "$EVENTS" &&
 [ "$(grep -c '^lock-release$' "$EVENTS")" -eq 1 ] ||
 fail "successful start did not propagate lock release failure"
MOCK_LOCK_RELEASE_STATUS=0; export MOCK_LOCK_RELEASE_STATUS

# ABSENT is a no-op; stop does not read or commit NVRAM.
echo absent > "$STATE"; reset
run stop || fail "ABSENT stop failed"
[ "$(kills)" -eq 0 ] && [ ! -s "$NVRAM_LOG" ] || fail "ABSENT stop had side effects"

# UNKNOWN, malformed, contradictory and failed process scans all fail closed.
for state in unknown malformed inconsistent error; do
 echo "$state" > "$STATE"; reset
 if run stop; then fail "$state stop succeeded"; else rc=$?; fi
 [ "$rc" -eq 2 ] && [ "$(kills)" -eq 0 ] || fail "$state stop signalled or returned $rc"
done

# A PID-scoped TERM that reports failure is accepted only after procfs confirms ABSENT.
echo running > "$STATE"; reset
MOCK_TERM_STATE=absent; MOCK_TERM_STATUS=17; export MOCK_TERM_STATE MOCK_TERM_STATUS
run stop || fail "verified ABSENT after TERM was rejected"
[ "$(kills)" -eq 1 ] && [ "$(grep -c 'signal:KILL:123' "$EVENTS" 2>/dev/null || :)" -eq 0 ] || fail "unexpected TERM/KILL sequence"

# RUNNING after TERM permits bounded KILL escalation; verified absence completes.
echo running > "$STATE"; reset
MOCK_TERM_STATE=running; MOCK_KILL_STATE=absent; MOCK_TERM_STATUS=0; MOCK_KILL_STATUS=0
export MOCK_TERM_STATE MOCK_KILL_STATE MOCK_TERM_STATUS MOCK_KILL_STATUS
run stop || fail "verified KILL postcondition failed"
[ "$(grep -c 'signal:KILL:123' "$EVENTS")" -eq 1 ] || fail "KILL escalation missing"

# UNKNOWN after TERM and sleep errors never authorize KILL.
for mode in unknown sleepfail; do
 echo running > "$STATE"; reset
 MOCK_TERM_STATE=running; MOCK_SLEEP_STATUS=0
 [ "$mode" = unknown ] && MOCK_TERM_STATE=unknown
 [ "$mode" = sleepfail ] && MOCK_SLEEP_STATUS=42
 export MOCK_TERM_STATE MOCK_SLEEP_STATUS
 if run stop; then fail "$mode stop succeeded"; else rc=$?; fi
 [ "$rc" -eq 2 ] && [ "$(grep -c 'signal:KILL:123' "$EVENTS" 2>/dev/null || :)" -eq 0 ] || fail "$mode authorized KILL or returned $rc"
done
MOCK_SLEEP_STATUS=0; export MOCK_SLEEP_STATUS

# A process surviving both bounded stages must return timeout.
echo running > "$STATE"; reset
MOCK_TERM_STATE=running; MOCK_KILL_STATE=running; export MOCK_TERM_STATE MOCK_KILL_STATE
if run stop; then fail "stubborn process stop succeeded"; else rc=$?; fi
[ "$rc" -eq 1 ] || fail "stubborn process returned $rc"

# Duplicate/UNKNOWN starts never spawn a second ttyd.
echo running > "$STATE"; reset
run start || fail "already-running start failed"
[ ! -s "$START_LOG" ] || fail "duplicate start launched"
echo unknown > "$STATE"; reset
if run start; then fail "UNKNOWN start succeeded"; else rc=$?; fi
[ "$rc" -eq 2 ] && [ ! -s "$START_LOG" ] || fail "UNKNOWN start launched or returned $rc"

# Default port write+commit occurs only for confirmed-ABSENT startup.
echo absent > "$STATE"; reset
MOCK_TTYD_PORT=""; MOCK_START_STATUS=0; export MOCK_TTYD_PORT MOCK_START_STATUS
run start || fail "default-port start failed"
[ "$(cat "$NVRAM_LOG")" = "get_checked ttyd_port
set ttyd_port=7681
commit" ] || fail "default port setup was not scoped to start"
[ "$(cat "$START_LOG")" = "-S -b -x ttyd -- -i br0 -p 7681 -W -t disableReconnect=true -t disableLeaveAlert=true login" ] || fail "launch arguments changed"

# Leading zeroes are normalized before decimal range validation.
echo absent > "$STATE"; reset
MOCK_TTYD_PORT=00080; MOCK_START_STATUS=0; MOCK_START_APPEARS=1
export MOCK_TTYD_PORT MOCK_START_STATUS MOCK_START_APPEARS
run start || fail "zero-padded decimal port was rejected"
[ "$(cat "$START_LOG")" = "-S -b -x ttyd -- -i br0 -p 80 -W -t disableReconnect=true -t disableLeaveAlert=true login" ] || fail "zero-padded port was not normalized"

# Malformed, zero and out-of-range ports must fail before the daemonizer runs.
for invalid_port in abc 0 00000 65536 123456 -1; do
 echo absent > "$STATE"; reset
 MOCK_TTYD_PORT="$invalid_port"; export MOCK_TTYD_PORT
 if run start; then fail "invalid ttyd port '$invalid_port' was accepted"; else rc=$?; fi
 [ "$rc" -eq 2 ] && [ ! -s "$START_LOG" ] || fail "invalid ttyd port '$invalid_port' launched or returned $rc"
 [ "$(cat "$NVRAM_LOG")" = "get_checked ttyd_port" ] || fail "invalid ttyd port '$invalid_port' caused NVRAM mutation"
done

# Launcher errors propagate; the configured port is not rewritten.
echo absent > "$STATE"; reset
MOCK_TTYD_PORT=4444; MOCK_START_STATUS=37; export MOCK_TTYD_PORT MOCK_START_STATUS
if run start; then fail "launcher failure accepted"; else rc=$?; fi
[ "$rc" -eq 37 ] && [ "$(cat "$NVRAM_LOG")" = "get_checked ttyd_port" ] || fail "launcher status/port handling mismatch"
MOCK_START_STATUS=0; MOCK_START_APPEARS=0; export MOCK_START_STATUS MOCK_START_APPEARS

# A successful background launcher is not proof that the daemon became live.
echo absent > "$STATE"; reset
if run start; then fail "absent child accepted after successful daemonizer"; else rc=$?; fi
[ "$rc" -eq 1 ] || fail "missing ttyd child returned $rc"
[ -s "$START_LOG" ] || fail "readiness regression never invoked the launcher"

# Unknown process inventory and interrupted readiness waits fail closed.
echo absent > "$STATE"; reset
MOCK_START_APPEARS=2; MOCK_SLEEP_STATUS=0; export MOCK_START_APPEARS MOCK_SLEEP_STATUS
if run start; then fail "UNKNOWN child state accepted after successful daemonizer"; else rc=$?; fi
[ "$rc" -eq 2 ] || fail "UNKNOWN child state returned $rc"
echo absent > "$STATE"; reset
MOCK_START_APPEARS=0; MOCK_SLEEP_STATUS=42; export MOCK_START_APPEARS MOCK_SLEEP_STATUS
if run start; then fail "interrupted readiness wait accepted"; else rc=$?; fi
[ "$rc" -eq 2 ] || fail "interrupted readiness wait returned $rc"
MOCK_START_APPEARS=1; MOCK_SLEEP_STATUS=0; export MOCK_START_APPEARS MOCK_SLEEP_STATUS

# If readiness itself is interrupted after the launcher creates a child, startup
# failure must stop that child and preserve the primary readiness status.
echo absent > "$STATE"; reset
MOCK_START_APPEARS=1; MOCK_SLEEP_STATUS=0; MOCK_SLEEP_FAIL_FIRST=1; MOCK_TERM_STATE=absent
MOCK_KILL_STATE=absent; export MOCK_START_APPEARS MOCK_SLEEP_STATUS MOCK_TERM_STATE MOCK_KILL_STATE
if run start; then fail "interrupted readiness with a live child was accepted"; else rc=$?; fi
[ "$rc" -eq 2 ] || fail "successful startup rollback changed primary status to $rc"
[ "$(grep -c 'signal:TERM:123' "$EVENTS" 2>/dev/null || :)" -eq 1 ] || fail "startup rollback did not send TERM to the late child"
[ "$(grep -c 'signal:KILL:123' "$EVENTS" 2>/dev/null || :)" -eq 0 ] || fail "startup rollback escalated after confirmed TERM cleanup"
[ "$(cat "$STATE")" = absent ] || fail "startup rollback did not confirm child absence"
grep -q "Startup rollback confirmed daemon absence" "$EVENTS" || fail "successful startup rollback was not logged"

# A failed rollback is logged but never masks the original readiness error.
echo absent > "$STATE"; reset
MOCK_START_APPEARS=1; MOCK_SLEEP_STATUS=0; MOCK_SLEEP_FAIL_FIRST=1; MOCK_TERM_STATE=running
MOCK_KILL_STATE=running; export MOCK_START_APPEARS MOCK_SLEEP_STATUS MOCK_TERM_STATE MOCK_KILL_STATE
if run start; then fail "readiness failure with stubborn child was accepted"; else rc=$?; fi
[ "$rc" -eq 2 ] || fail "rollback failure masked primary readiness status (got $rc)"
[ "$(grep -c 'signal:TERM:123' "$EVENTS" 2>/dev/null || :)" -eq 1 ] || fail "startup rollback did not attempt TERM"
[ "$(grep -c 'signal:KILL:123' "$EVENTS" 2>/dev/null || :)" -eq 1 ] || fail "startup rollback did not perform bounded KILL escalation"
grep -q "Startup rollback could not confirm daemon absence (status=1)" "$EVENTS" || fail "incomplete startup rollback was not reported"
MOCK_START_APPEARS=1; MOCK_SLEEP_STATUS=0; MOCK_SLEEP_FAIL_FIRST=0; MOCK_TERM_STATE=absent
MOCK_KILL_STATE=absent; export MOCK_START_APPEARS MOCK_SLEEP_STATUS MOCK_TERM_STATE MOCK_KILL_STATE

# Restart cannot launch unless stop verifies ABSENT.
echo running > "$STATE"; reset
MOCK_TERM_STATE=unknown; export MOCK_TERM_STATE
if run restart; then fail "restart ignored UNKNOWN stop"; else rc=$?; fi
[ "$rc" -eq 2 ] && [ ! -s "$START_LOG" ] || fail "restart launched after failed stop"
echo running > "$STATE"; reset
MOCK_TERM_STATE=absent; MOCK_TTYD_PORT=9443; export MOCK_TERM_STATE MOCK_TTYD_PORT
run restart || fail "verified restart failed"
[ "$(cat "$START_LOG")" = "-S -b -x ttyd -- -i br0 -p 9443 -W -t disableReconnect=true -t disableLeaveAlert=true login" ] || fail "restart changed configured port"
[ "$(cat "$NVRAM_LOG")" = "get_checked ttyd_port" ] || fail "restart did not use one preflight NVRAM snapshot"

# A checked port read failure while ttyd is live must not stop the old listener.
echo running > "$STATE"; reset
MOCK_NVRAM_GET_STATUS=43; MOCK_TERM_STATE=absent
export MOCK_NVRAM_GET_STATUS MOCK_TERM_STATE
if run restart; then fail "restart accepted a checked port read failure"; else rc=$?; fi
[ "$rc" -eq 43 ] && [ "$(cat "$STATE")" = running ] &&
 [ "$(kills)" -eq 0 ] && [ ! -s "$START_LOG" ] &&
 [ "$(cat "$NVRAM_LOG")" = "get_checked ttyd_port" ] ||
 fail "NVRAM read failure stopped or relaunched the running listener"
MOCK_NVRAM_GET_STATUS=0; export MOCK_NVRAM_GET_STATUS

# UNKNOWN inventory must fail before NVRAM and lifecycle side effects.
echo unknown > "$STATE"; reset
if run restart; then fail "restart accepted UNKNOWN daemon inventory"; else rc=$?; fi
[ "$rc" -eq 2 ] && [ ! -s "$NVRAM_LOG" ] && [ "$(kills)" -eq 0 ] &&
 [ ! -s "$START_LOG" ] || fail "UNKNOWN restart performed side effects"

# A second NVRAM read after stop is forced to fail; the prepared port must be reused.
echo running > "$STATE"; reset
MOCK_TTYD_PORT=10443; MOCK_NVRAM_FAIL_AFTER_STOP=1; MOCK_TERM_STATE=absent
export MOCK_TTYD_PORT MOCK_NVRAM_FAIL_AFTER_STOP MOCK_TERM_STATE
run restart || fail "restart did not reuse the prepared ttyd port"
[ "$(cat "$STATE")" = running ] &&
[ "$(cat "$NVRAM_LOG")" = "get_checked ttyd_port" ] &&
[ "$(cat "$START_LOG")" = "-S -b -x ttyd -- -i br0 -p 10443 -W -t disableReconnect=true -t disableLeaveAlert=true login" ] ||
fail "restart did not use one pre-stop port snapshot"
MOCK_NVRAM_FAIL_AFTER_STOP=0; export MOCK_NVRAM_FAIL_AFTER_STOP

# A failed checked read is not an empty/default setting; do not mutate or launch.
echo absent > "$STATE"; reset
MOCK_TTYD_PORT=""; MOCK_NVRAM_GET_STATUS=43; MOCK_LOCK_RELEASE_STATUS=48
export MOCK_TTYD_PORT MOCK_NVRAM_GET_STATUS MOCK_LOCK_RELEASE_STATUS
if run start; then fail "NVRAM read failure was accepted as an empty port"; else rc=$?; fi
[ "$rc" -eq 43 ] && [ "$(cat "$NVRAM_LOG")" = "get_checked ttyd_port" ] &&
 [ ! -s "$START_LOG" ] &&
 grep -q "Cannot release ttyd lifecycle lock (status=48)" "$EVENTS" ||
 fail "primary NVRAM error was replaced or operation had side effects"
MOCK_NVRAM_GET_STATUS=0; MOCK_LOCK_RELEASE_STATUS=0
export MOCK_NVRAM_GET_STATUS MOCK_LOCK_RELEASE_STATUS

# NVRAM write/commit failures prevent launch.
echo absent > "$STATE"; reset
MOCK_TTYD_PORT=""; MOCK_NVRAM_SET_STATUS=41; MOCK_START_STATUS=0
export MOCK_TTYD_PORT MOCK_NVRAM_SET_STATUS MOCK_START_STATUS
if run start; then fail "NVRAM set failure accepted"; else rc=$?; fi
[ "$rc" -eq 41 ] && [ ! -s "$START_LOG" ] || fail "NVRAM set failure started ttyd"
MOCK_NVRAM_SET_STATUS=0; MOCK_NVRAM_COMMIT_STATUS=42; export MOCK_NVRAM_SET_STATUS MOCK_NVRAM_COMMIT_STATUS
if run start; then fail "NVRAM commit failure accepted"; else rc=$?; fi
[ "$rc" -eq 42 ] && [ ! -s "$START_LOG" ] || fail "NVRAM commit failure started ttyd"

echo "ttyd tri-state lifecycle, checked NVRAM, detached-child readiness, restart gate, initialization and lock-release status regression: PASS"
