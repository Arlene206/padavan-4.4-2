#!/bin/sh
set -eu

ROOT=$(CDPATH= cd -- "$(dirname "$0")/../../../.." && pwd)
SCRIPT="$ROOT/trunk/user/ddnsto/ddnsto.sh"
TEST_TMP=$(mktemp -d "${TMPDIR:-/tmp}/ddnsto-lifecycle.XXXXXX")
TEST_BIN="$TEST_TMP/bin"
TEST_STATE="$TEST_TMP/state"
TEST_LOG="$TEST_TMP/signals.log"
TEST_SLEEP_LOG="$TEST_TMP/sleep.log"
TEST_NVRAM_LOG="$TEST_TMP/nvram.log"
TEST_OPS="$TEST_TMP/operations.log"
TEST_DAEMON_PID="$TEST_TMP/daemon.pid"
TEST_PIDOF_CALLS="$TEST_TMP/pidof.calls"
TEST_ENABLE_FILE="$TEST_TMP/enable"
TEST_PROC_EXE_ID="8:128"
TEST_PROC_UID="$(id -u)"
TEST_PROC_STAT_FAIL=0
TEST_PROC_PIDS_FILE="$TEST_TMP/proc-pids"
TEST_PROC_START_TIME_FILE="$TEST_TMP/proc-start-time"
TEST_REUSE_EXE_LOOKUPS_FILE="$TEST_TMP/reuse-exe-lookups"
TEST_EXEC_EXE_LOOKUPS_FILE="$TEST_TMP/exec-exe-lookups"
TEST_PROC_EXE_ID_OVERRIDE_FILE="$TEST_TMP/proc-exe-id-override"
TEST_EXEC_CHANGE_AFTER_LOOKUP=0
TEST_REUSE_DURING_EXE_LOOKUP_CALL=0
TEST_EXTRA_PID=
TEST_SCAN_REUSE_TRIGGER="$TEST_TMP/full-scan-pid-reuse"
TEST_REUSE_EARLY_PID_ON_LATER_EXE=0
DDNSTO_PROCESS_LIFECYCLE_LIB="$ROOT/trunk/user/shared/scripts/process_lifecycle.sh"
DDNSTO_PROC_ROOT="$TEST_TMP/proc"
TEST_HELPERS="$TEST_TMP/helpers.sh"
LOCK_FILE="$TEST_TMP/.ddnsto.lifecycle.lock"
export TEST_TMP TEST_STATE TEST_LOG TEST_SLEEP_LOG TEST_NVRAM_LOG TEST_OPS TEST_DAEMON_PID TEST_PIDOF_CALLS TEST_ENABLE_FILE TEST_PROC_EXE_ID TEST_PROC_UID TEST_PROC_STAT_FAIL TEST_PROC_PIDS_FILE TEST_PROC_START_TIME_FILE TEST_REUSE_EXE_LOOKUPS_FILE TEST_EXEC_EXE_LOOKUPS_FILE TEST_PROC_EXE_ID_OVERRIDE_FILE TEST_EXEC_CHANGE_AFTER_LOOKUP TEST_REUSE_DURING_EXE_LOOKUP_CALL TEST_EXTRA_PID TEST_SCAN_REUSE_TRIGGER TEST_REUSE_EARLY_PID_ON_LATER_EXE DDNSTO_PROCESS_LIFECYCLE_LIB DDNSTO_PROC_ROOT

mkdir -p "$TEST_BIN" "$DDNSTO_PROC_ROOT/1"
printf '%s\n' '1 (init) S 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 1' > "$DDNSTO_PROC_ROOT/1/stat"
: > "$TEST_PROC_PIDS_FILE"
printf '100\n' > "$TEST_PROC_START_TIME_FILE"
trap 'if [ -s "$TEST_DAEMON_PID" ]; then /bin/kill -9 "$(cat "$TEST_DAEMON_PID")" 2>/dev/null || :; fi; rm -rf "$TEST_TMP"' EXIT HUP INT TERM

fail() {
	echo "DDNSTO lifecycle regression: FAIL: $*" >&2
	exit 1
}

# Import the exact production helpers without executing the installed command dispatcher.
sed -n \
	-e '/^ddnsto_clear_start_config() {$/,/^}/p' \
	-e '/^ddnsto_decode_snapshot_field() {$/,/^}/p' \
	-e '/^ddnsto_prepare_start_config() {$/,/^}/p' \
	-e '/^ddnsto_launch_prepared() {$/,/^}/p' \
	-e '/^start_zero() {$/,/^}/p' \
	-e '/^ddnsto_confirm_absent() {$/,/^}/p' \
	-e '/^ddnsto_process_state() {$/,/^}/p' \
	-e '/^ddnsto_wait_started() {$/,/^}/p' \
	-e '/^ddnsto_wait_stopped() {$/,/^}/p' \
	-e '/^ddnsto_signal_validated_processes() {$/,/^}/p' \
	-e '/^kill_z() {$/,/^}/p' \
	-e '/^stop_zero() {$/,/^}/p' \
	-e '/^ddnsto_lifecycle_lock_path() {$/,/^}/p' \
	-e '/^ddnsto_lifecycle_lock_prepare() {$/,/^}/p' \
	-e '/^ddnsto_lifecycle_lock_execute() {$/,/^}/p' \
	-e '/^ddnsto_lifecycle_locked_action() {$/,/^}/p' \
	-e '/^ddnsto_lifecycle_lock_run() {$/,/^}/p' \
	"$SCRIPT" > "$TEST_HELPERS"
[ -s "$TEST_HELPERS" ] || fail "production helper extraction failed"
. "$TEST_HELPERS"

# All filesystem/command substitutions stay inside this temporary host fixture.
ddnsto_lifecycle_lock_path() { printf '%s\n' "$LOCK_FILE"; }
DDNSTO_BIN="$TEST_BIN/ddnsto"
DDNSTO_LOCK_WAIT_SECONDS=5
DDNSTO_START_WAIT_ATTEMPTS=5
DDNSTO_START_CONFIG_READY=0
echo 1 > "$TEST_ENABLE_FILE"
export DDNSTO_BIN DDNSTO_LOCK_WAIT_SECONDS

cat > "$TEST_BIN/pidof" <<'MOCK'
#!/bin/sh
[ "$1" = ddnsto ] || exit 1
[ "${TEST_TRACE_PIDOF:-0}" = 1 ] && set -x
ddnsto_test_clear_proc_stats() {
	if [ -f "$TEST_PROC_PIDS_FILE" ]; then
		while IFS= read -r pid; do
			[ -n "$pid" ] && rm -rf "$DDNSTO_PROC_ROOT/$pid"
		done < "$TEST_PROC_PIDS_FILE"
	fi
	: > "$TEST_PROC_PIDS_FILE"
}
ddnsto_test_write_proc_stat() {
	pid="$1"
	if [ -f "$TEST_PROC_START_TIME_FILE.$pid" ]; then
		start_time=$(cat "$TEST_PROC_START_TIME_FILE.$pid") || exit 2
	else
		start_time=$(cat "$TEST_PROC_START_TIME_FILE") || exit 2
	fi
	mkdir -p "$DDNSTO_PROC_ROOT/$pid"
	awk -v pid="$pid" -v start_time="$start_time" 'BEGIN {
		printf "%s (ddnsto) S", pid
		for (i = 0; i < 18; i++) printf " 1"
		printf " %s\n", start_time
	}' > "$DDNSTO_PROC_ROOT/$pid/stat" || exit 2
	if ! grep -Fqx "$pid" "$TEST_PROC_PIDS_FILE"; then
		printf '%s\n' "$pid" >> "$TEST_PROC_PIDS_FILE"
	fi
}
# PID reuse is injected between the signal snapshot and its fresh identity read.
if [ "${TEST_REUSE_PID_ON_CALL:-0}" -gt 0 ]; then
	pidof_call_count=$(cat "$TEST_PIDOF_CALLS" 2>/dev/null || echo 0)
	pidof_call_count=$((pidof_call_count + 1))
	printf '%s\n' "$pidof_call_count" > "$TEST_PIDOF_CALLS"
	if [ "$pidof_call_count" -eq "$TEST_REUSE_PID_ON_CALL" ]; then
		printf '200\n' > "$TEST_PROC_START_TIME_FILE.12345"
	fi
fi
# The pre-launch process check uses pidof directly, then the shared helper
# performs its initial lookup and post-scan recheck. Fail the next lookup so the
# UNKNOWN state is injected only after the daemon launch, independent of timing.
if [ "${TEST_UNKNOWN_AFTER_LAUNCH:-0}" = 1 ]; then
	pidof_call_count=$(cat "$TEST_PIDOF_CALLS" 2>/dev/null || echo 0)
	pidof_call_count=$((pidof_call_count + 1))
	printf '%s\n' "$pidof_call_count" > "$TEST_PIDOF_CALLS"
	[ "$pidof_call_count" -lt 4 ] || exit 2
fi
if [ "${TEST_APPEAR_ON_PIDOF_CALL:-0}" -gt 0 ]; then
	pidof_call_count=$(cat "$TEST_PIDOF_CALLS" 2>/dev/null || echo 0)
	pidof_call_count=$((pidof_call_count + 1))
	printf '%s\n' "$pidof_call_count" > "$TEST_PIDOF_CALLS"
	if [ "$pidof_call_count" -eq "$TEST_APPEAR_ON_PIDOF_CALL" ]; then
		echo 12345 > "$TEST_DAEMON_PID"
		echo running > "$TEST_STATE"
		ddnsto_test_write_proc_stat 12345
	fi
fi
case "$(cat "$TEST_STATE")" in
	running)
		if [ -s "$TEST_DAEMON_PID" ]; then
			ddnsto_mock_pid=$(cat "$TEST_DAEMON_PID")
		else
			ddnsto_mock_pid=12345
		fi
		ddnsto_test_write_proc_stat "$ddnsto_mock_pid"
		if [ -n "${TEST_EXTRA_PID:-}" ]; then
			ddnsto_test_write_proc_stat "$TEST_EXTRA_PID"
			printf '%s %s\n' "$ddnsto_mock_pid" "$TEST_EXTRA_PID"
		else
			printf '%s\n' "$ddnsto_mock_pid"
		fi
		exit 0
		;;
	error|unknown) exit 2 ;;
	malformed) echo "12345 invalid"; exit 0 ;;
	empty-success) exit 0 ;;
	inconsistent) echo 12345; exit 1 ;;
	stopped) ddnsto_test_clear_proc_stats; exit 1 ;;
	*) exit 1 ;;
esac
MOCK

cat > "$TEST_BIN/stat" <<'MOCK'
#!/bin/sh
if [ "$1" = "-L" ] && [ "$2" = "-c" ] && [ "$3" = "%d:%i" ]; then
	case "$4" in
		"$DDNSTO_BIN") echo 8:128; exit 0 ;;
		/proc/*/exe)
			[ "$TEST_PROC_STAT_FAIL" = 0 ] || exit 1
			if [ "${TEST_REUSE_EARLY_PID_ON_LATER_EXE:-0}" = 1 ] &&
			   [ "$4" = "/proc/12346/exe" ] &&
			   [ ! -e "$TEST_SCAN_REUSE_TRIGGER" ]; then
				: > "$TEST_SCAN_REUSE_TRIGGER"
				printf '200\n' > "$TEST_PROC_START_TIME_FILE.12345"
				awk -v pid=12345 -v start_time=200 'BEGIN {
					printf "%s (ddnsto) S", pid
					for (i = 0; i < 18; i++) printf " 1"
					printf " %s\n", start_time
				}' > "$DDNSTO_PROC_ROOT/12345/stat"
			fi
			if [ "${TEST_REUSE_DURING_EXE_LOOKUP_CALL:-0}" -gt 0 ] &&
			   [ "$4" = "/proc/12345/exe" ]; then
				lookup_count=$(cat "$TEST_REUSE_EXE_LOOKUPS_FILE" 2>/dev/null || echo 0)
				lookup_count=$((lookup_count + 1))
				printf '%s\n' "$lookup_count" > "$TEST_REUSE_EXE_LOOKUPS_FILE"
				if [ "$lookup_count" -eq "$TEST_REUSE_DURING_EXE_LOOKUP_CALL" ]; then
					# Keep UID and executable inode unchanged while replacing
					# the proc generation after the caller's before-snapshot.
					printf '200\n' > "$TEST_PROC_START_TIME_FILE.12345"
					awk -v pid=12345 -v start_time=200 'BEGIN {
						printf "%s (ddnsto) S", pid
						for (i = 0; i < 18; i++) printf " 1"
						printf " %s\n", start_time
					}' > "$DDNSTO_PROC_ROOT/12345/stat"
				fi
			fi
			if [ "${TEST_EXEC_CHANGE_AFTER_LOOKUP:-0}" -gt 0 ]; then
				exec_lookup_count=$(cat "$TEST_EXEC_EXE_LOOKUPS_FILE" 2>/dev/null || echo 0)
				exec_lookup_count=$((exec_lookup_count + 1))
				printf '%s\n' "$exec_lookup_count" > "$TEST_EXEC_EXE_LOOKUPS_FILE"
				if [ -f "$TEST_PROC_EXE_ID_OVERRIDE_FILE" ]; then
					exec_lookup_id=$(cat "$TEST_PROC_EXE_ID_OVERRIDE_FILE")
				else
					exec_lookup_id=$TEST_PROC_EXE_ID
				fi
				if [ "$exec_lookup_count" -eq "$TEST_EXEC_CHANGE_AFTER_LOOKUP" ]; then
					printf '8:129\n' > "$TEST_PROC_EXE_ID_OVERRIDE_FILE"
				fi
				echo "$exec_lookup_id"
				exit 0
			fi
			echo "$TEST_PROC_EXE_ID"
			exit 0
			;;
	esac
fi
if [ "$1" = "-c" ] && [ "$2" = "%u" ]; then
	case "$3" in /proc/*) echo "$TEST_PROC_UID"; exit 0 ;; esac
fi
exec /usr/bin/stat "$@"
MOCK
chmod +x "$TEST_BIN/stat"

ddnsto_test_real_signal() {
	ddnsto_real_signal="$1"
	ddnsto_real_pid="$2"
	if [ -s "$TEST_DAEMON_PID" ] &&
	   [ "$(cat "$TEST_DAEMON_PID")" = "$ddnsto_real_pid" ]; then
		/bin/kill "-$ddnsto_real_signal" "$ddnsto_real_pid" >/dev/null 2>&1 || :
	fi
}

# Intercept process-helper signals in this fixture and log exact PID arguments.
kill() {
	printf '%s\n' "$*" >> "$TEST_LOG"
	ddnsto_test_signal_name="${1#-}"
	ddnsto_test_signal_pid="$2"
	case "${TEST_MODE:-unused}:$ddnsto_test_signal_name" in
		graceful:TERM|nonzero-graceful:TERM)
			ddnsto_test_real_signal TERM "$ddnsto_test_signal_pid"
			echo stopped > "$TEST_STATE"
			;;
		force:TERM|stuck:TERM|stuck:KILL)
			: # Simulate a daemon which ignores these signals.
			;;
		force:KILL)
			ddnsto_test_real_signal KILL "$ddnsto_test_signal_pid"
			echo stopped > "$TEST_STATE"
			;;
		unknown-after-term:TERM)
			echo error > "$TEST_STATE"
			;;
		slow:TERM)
			echo TERM-BEGIN >> "$TEST_OPS"
			/bin/sleep 0.1
			ddnsto_test_real_signal TERM "$ddnsto_test_signal_pid"
			echo stopped > "$TEST_STATE"
			echo TERM-END >> "$TEST_OPS"
			;;
		*) ddnsto_test_real_signal "$ddnsto_test_signal_name" "$ddnsto_test_signal_pid" ;;
	esac
	[ "${TEST_MODE:-unused}" != nonzero-graceful ] || return 29
	return 0
}

cat > "$TEST_BIN/sleep" <<'MOCK'
#!/bin/sh
printf '%s\n' "$*" >> "$TEST_SLEEP_LOG"
[ "${TEST_SLEEP_FAIL:-0}" = 0 ] || exit 7
exec /bin/sleep 0.05
MOCK

cat > "$TEST_BIN/logger" <<'MOCK'
#!/bin/sh
exit 0
MOCK

cat > "$TEST_BIN/nvram" <<'MOCK'
#!/bin/sh
printf '%s\n' "$*" >> "$TEST_NVRAM_LOG"
[ "$1" = get_snapshot_checked ] &&
[ "$2" = -- ] &&
[ "$3" = ddnsto_enable ] &&
[ "$4" = ddnsto_id ] &&
[ "$#" -eq 4 ] || exit 1
[ "${TEST_NVRAM_ENABLE_FAIL:-0}" = 0 ] || exit 9
[ "${TEST_NVRAM_ID_FAIL:-0}" = 0 ] || exit 9
test_enable=$(cat "$TEST_ENABLE_FILE") || exit 9
if [ "${TEST_NVRAM_ID_SET:-0}" = 1 ]; then
	test_id=$TEST_NVRAM_ID
else
	test_id=regression-id
fi
encode_snapshot_field() {
	if [ -z "$1" ]; then
		printf '%s' '-'
	else
		printf '%s' "$1" | base64 | tr -d '\n'
	fi
}
printf '%s:%s\n' \
	"$(encode_snapshot_field "$test_enable")" \
	"$(encode_snapshot_field "$test_id")"
MOCK

cat > "$TEST_BIN/ddnsto" <<'MOCK'
#!/bin/sh
[ "$1" = -u ] && [ "$2" = regression-id ] || exit 2
case "${TEST_DAEMON_MODE:-normal}" in
	fail)
		echo LAUNCH-FAIL >> "$TEST_OPS"
		exit 42
		;;
	unknown)
		echo LAUNCH-UNKNOWN >> "$TEST_OPS"
		echo error > "$TEST_STATE"
		exit 0
		;;
	delayed)
		echo START >> "$TEST_OPS"
		/bin/sleep 0.05
		echo running > "$TEST_STATE"
		echo $$ > "$TEST_DAEMON_PID"
		exec /bin/sleep 30
		;;
	normal)
		echo START >> "$TEST_OPS"
		echo running > "$TEST_STATE"
		echo $$ > "$TEST_DAEMON_PID"
		exec /bin/sleep 30
		;;
	*) exit 2 ;;
esac
MOCK
chmod +x "$TEST_BIN"/*

PATH="$TEST_BIN:$PATH"
export PATH

run_action() {
	(
		TEST_MODE="$1"
		export TEST_MODE
		ddnsto_lifecycle_lock_run "$2"
	)
}

: > "$TEST_LOG"
: > "$TEST_SLEEP_LOG"
: > "$TEST_NVRAM_LOG"
: > "$TEST_OPS"
echo stopped > "$TEST_STATE"
run_action unused stop || fail "no-process stop returned failure"
[ ! -s "$TEST_LOG" ] || fail "stop signalled a process when pidof found none"

# The lock is a persistent root/user-private inode, never recreated between operations.
ddnsto_lifecycle_lock_prepare "$LOCK_FILE" || fail "private lifecycle lock was rejected"
[ -f "$LOCK_FILE" ] && [ ! -L "$LOCK_FILE" ] || fail "lock file is not a regular file"
[ "$(stat -c '%a' "$LOCK_FILE")" = 600 ] || fail "lock file mode is not 0600"
[ "$(stat -c '%h' "$LOCK_FILE")" = 1 ] || fail "lock file link count is not one"
first_inode=$(stat -c '%i' "$LOCK_FILE")
ddnsto_lifecycle_lock_prepare "$LOCK_FILE" || fail "existing lifecycle lock was rejected"
[ "$(stat -c '%i' "$LOCK_FILE")" = "$first_inode" ] || fail "lock preparation replaced its inode"

# Reject symbolic-link, hard-link and permissive lock-file substitutions.
printf untouched > "$TEST_TMP/referent"
ln -s "$TEST_TMP/referent" "$TEST_TMP/symlink.lock"
if ddnsto_lifecycle_lock_prepare "$TEST_TMP/symlink.lock"; then fail "symlink lock file was accepted"; fi
[ "$(cat "$TEST_TMP/referent")" = untouched ] || fail "symlink referent was modified"
printf lock > "$TEST_TMP/hardlink.lock"
chmod 600 "$TEST_TMP/hardlink.lock"
ln "$TEST_TMP/hardlink.lock" "$TEST_TMP/hardlink-peer"
if ddnsto_lifecycle_lock_prepare "$TEST_TMP/hardlink.lock"; then fail "hard-linked lock file was accepted"; fi
printf lock > "$TEST_TMP/mode.lock"
chmod 644 "$TEST_TMP/mode.lock"
if ddnsto_lifecycle_lock_prepare "$TEST_TMP/mode.lock"; then fail "permissive lock file was accepted"; fi
echo "DDNSTO lifecycle lock keeps a stable private inode and rejects unsafe paths: PASS"

# Lock action failures and an inherited reserved descriptor must fail closed.
action_fail() { return 7; }
if ddnsto_lifecycle_lock_execute "$LOCK_FILE" 0 action_fail; then
	fail "locked action failure was swallowed"
else
	action_status=$?
fi
[ "$action_status" -eq 7 ] || fail "locked action status was not propagated"
if ( exec 9>&1; ddnsto_lifecycle_lock_execute "$LOCK_FILE" 0 action_fail ); then
	fail "inherited FD 9 was accepted"
fi
if ( : <&9 ) 2>/dev/null || ( : >&9 ) 2>/dev/null; then
	fail "lock descriptor leaked after action completion"
fi

# A separate holder forces a zero-wait caller to fail without running its action.
READY="$TEST_TMP/holder.ready"
(
	exec 8>>"$LOCK_FILE"
	flock -n 8 || exit 1
	: > "$READY"
	/bin/sleep 2
) &
holder_pid=$!
ready_attempt=0
while [ ! -f "$READY" ] && [ "$ready_attempt" -lt 100 ]; do
	/bin/sleep 0.02
	ready_attempt=$((ready_attempt + 1))
done
[ -f "$READY" ] || fail "competing lock holder did not acquire the lock"
DDNSTO_LOCK_WAIT_SECONDS=0
if run_action unused start; then fail "contended zero-wait start unexpectedly succeeded"; fi
[ ! -s "$TEST_NVRAM_LOG" ] || fail "contended start reached daemon launch"
wait "$holder_pid" || fail "competing lock holder failed"
DDNSTO_LOCK_WAIT_SECONDS=5
echo "DDNSTO lifecycle lock propagates failures and bounds lock contention: PASS"

# A same-name PID is UNKNOWN unless executable inode and UID match the installed daemon.
: > "$TEST_LOG"
: > "$TEST_SLEEP_LOG"
echo running > "$TEST_STATE"
TEST_PROC_EXE_ID=8:129
export TEST_PROC_EXE_ID
if run_action unused stop; then fail "stop accepted a same-name process with another executable"; fi
[ ! -s "$TEST_LOG" ] && [ ! -s "$TEST_SLEEP_LOG" ] || fail "spoofed executable was signalled"
TEST_PROC_EXE_ID=8:128
TEST_PROC_UID=65534
export TEST_PROC_UID
if run_action unused stop; then fail "stop accepted a DDNSTO PID owned by another UID"; fi
[ ! -s "$TEST_LOG" ] && [ ! -s "$TEST_SLEEP_LOG" ] || fail "foreign-UID process was signalled"
TEST_PROC_UID="$(id -u)"
TEST_PROC_STAT_FAIL=1
export TEST_PROC_UID TEST_PROC_STAT_FAIL
if run_action unused stop; then fail "stop accepted unreadable executable metadata"; fi
[ ! -s "$TEST_LOG" ] && [ ! -s "$TEST_SLEEP_LOG" ] || fail "unknown executable metadata was signalled"
TEST_PROC_STAT_FAIL=0
export TEST_PROC_STAT_FAIL
echo "DDNSTO stop rejects spoofed executable, foreign UID and unreadable process identity: PASS"

# A pidof miss is ABSENT only after the shared procfs inventory confirms absence.
echo stopped > "$TEST_STATE"
if ddnsto_process_state; then fail "empty pidof result with empty procfs was reported RUNNING"; else
	absence_status=$?
fi
[ "$absence_status" -eq 1 ] || fail "empty procfs did not confirm process absence"
mkdir -p "$DDNSTO_PROC_ROOT/23456"
printf '23456 (ddnsto) S 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1\n' > "$DDNSTO_PROC_ROOT/23456/stat"
if ddnsto_process_state; then fail "pidof miss hid a visible same-name process"; else
	absence_status=$?
fi
[ "$absence_status" -eq 2 ] || fail "pidof/procfs disagreement was not UNKNOWN"
rm -rf "$DDNSTO_PROC_ROOT/23456"
saved_proc_root="$DDNSTO_PROC_ROOT"
DDNSTO_PROC_ROOT="$TEST_TMP/missing-proc"
export DDNSTO_PROC_ROOT
if ddnsto_process_state; then fail "unreadable procfs was treated as ABSENT"; else
	absence_status=$?
fi
[ "$absence_status" -eq 2 ] || fail "unreadable procfs did not produce UNKNOWN"
DDNSTO_PROC_ROOT="$saved_proc_root"
export DDNSTO_PROC_ROOT
echo "DDNSTO pidof absence is verified against procfs; ambiguous and unreadable scans fail closed: PASS"

# A process appearing during the shared procfs post-scan must be re-sampled
# and then pass DDNSTO's stricter UID/executable-inode identity checks.
: > "$TEST_PIDOF_CALLS"
: > "$TEST_DAEMON_PID"
echo stopped > "$TEST_STATE"
TEST_APPEAR_ON_PIDOF_CALL=3
export TEST_APPEAR_ON_PIDOF_CALL
if ddnsto_process_state; then
	race_status=0
else
	race_status=$?
fi
unset TEST_APPEAR_ON_PIDOF_CALL
[ "$race_status" -eq 0 ] ||
	fail "same-name process appearing during procfs post-scan was not revalidated (status=$race_status)"
[ "$ddnsto_process_pids" = 12345 ] ||
	fail "procfs race recheck did not publish the identity-validated PID"
echo stopped > "$TEST_STATE"
: > "$TEST_DAEMON_PID"
echo "DDNSTO procfs start race is re-sampled and identity-validated: PASS"
# A reused PID with the same executable inode/UID but a new start time is not the same process.
: > "$TEST_LOG"
: > "$TEST_PIDOF_CALLS"
: > "$TEST_DAEMON_PID"
: > "$TEST_PROC_PIDS_FILE"
printf '100\n' > "$TEST_PROC_START_TIME_FILE"
echo running > "$TEST_STATE"
TEST_REUSE_PID_ON_CALL=2
export TEST_REUSE_PID_ON_CALL
if ddnsto_signal_validated_processes TERM; then
	reuse_signal_status=0
else
	reuse_signal_status=$?
fi
unset TEST_REUSE_PID_ON_CALL
[ "$reuse_signal_status" -eq 0 ] || fail "PID reuse made the signal snapshot fail closed"
[ ! -s "$TEST_LOG" ] || fail "same PID with a different kernel start time was signalled"
[ "$(cat "$TEST_PROC_START_TIME_FILE.12345")" = 200 ] || fail "PID reuse injection did not run"
rm -f "$TEST_PROC_START_TIME_FILE.12345"
echo "DDNSTO PID reuse between process snapshots is not signalled: PASS"

# Recycle PID 12345 during the second identity scan, after its before-starttime
# read but before UID/executable validation completes. Keep replacement UID,
# comm and executable inode identical so only the after-starttime check detects it.
: > "$TEST_LOG"
: > "$TEST_PIDOF_CALLS"
: > "$TEST_PROC_PIDS_FILE"
: > "$TEST_REUSE_EXE_LOOKUPS_FILE"
printf '100\n' > "$TEST_PROC_START_TIME_FILE"
printf '100\n' > "$TEST_PROC_START_TIME_FILE.12345"
echo running > "$TEST_STATE"
TEST_REUSE_DURING_EXE_LOOKUP_CALL=2
export TEST_REUSE_DURING_EXE_LOOKUP_CALL
if ddnsto_signal_validated_processes TERM; then
	reuse_during_lookup_status=0
else
	reuse_during_lookup_status=$?
fi
unset TEST_REUSE_DURING_EXE_LOOKUP_CALL
[ "$reuse_during_lookup_status" -ne 0 ] ||
	fail "PID replacement during executable lookup was accepted for signalling"
[ "$(cat "$TEST_REUSE_EXE_LOOKUPS_FILE")" = 3 ] ||
	fail "PID-reuse injection did not run during signal-snapshot revalidation (including the post-UID executable recheck)"
[ "$(cat "$TEST_PROC_START_TIME_FILE.12345")" = 200 ] ||
	fail "replacement process generation was not installed"
[ ! -s "$TEST_LOG" ] ||
	fail "TERM was sent to a PID recycled during procfs metadata collection"
rm -f "$TEST_PROC_START_TIME_FILE.12345"
echo "DDNSTO PID reuse during procfs metadata collection is not signalled: PASS"


# Keep PID, starttime and UID stable while the executable inode changes during
# the last fresh process-state scan. A second /proc/PID/exe read must catch it.
: > "$TEST_LOG"
: > "$TEST_PIDOF_CALLS"
: > "$TEST_PROC_PIDS_FILE"
: > "$TEST_EXEC_EXE_LOOKUPS_FILE"
rm -f "$TEST_PROC_EXE_ID_OVERRIDE_FILE"
printf '100\n' > "$TEST_PROC_START_TIME_FILE"
printf '100\n' > "$TEST_PROC_START_TIME_FILE.12345"
echo running > "$TEST_STATE"
TEST_EXEC_CHANGE_AFTER_LOOKUP=5
export TEST_EXEC_CHANGE_AFTER_LOOKUP
if ddnsto_signal_validated_processes TERM; then
	exec_change_status=0
else
	exec_change_status=$?
fi
unset TEST_EXEC_CHANGE_AFTER_LOOKUP
[ "$exec_change_status" -ne 0 ] ||
	fail "execve changed the target executable inode during final revalidation but the PID was accepted"
[ "$(cat "$TEST_EXEC_EXE_LOOKUPS_FILE")" = 6 ] ||
	fail "executable-inode switch was not observed by the second identity read"
[ "$(cat "$TEST_PROC_EXE_ID_OVERRIDE_FILE")" = 8:129 ] ||
	fail "executable-inode switch injection did not install the replacement inode"
[ ! -s "$TEST_LOG" ] ||
	fail "TERM was sent after the target executable changed during final procfs revalidation"
rm -f "$TEST_PROC_EXE_ID_OVERRIDE_FILE"
echo "DDNSTO exec identity change during final procfs revalidation is not signalled: PASS"

# Recycle the first accepted PID while a later pidof candidate is inspected.
# Final inventory publication must remain atomic and return UNKNOWN.
: > "$TEST_LOG"
: > "$TEST_PIDOF_CALLS"
: > "$TEST_PROC_PIDS_FILE"
rm -rf "$DDNSTO_PROC_ROOT/12345" "$DDNSTO_PROC_ROOT/12346"
printf '100\n' > "$TEST_PROC_START_TIME_FILE.12345"
printf '300\n' > "$TEST_PROC_START_TIME_FILE.12346"
: > "$TEST_DAEMON_PID"
echo running > "$TEST_STATE"
TEST_EXTRA_PID=12346
TEST_REUSE_EARLY_PID_ON_LATER_EXE=1
export TEST_EXTRA_PID TEST_REUSE_EARLY_PID_ON_LATER_EXE
if ddnsto_process_state; then
	full_scan_reuse_status=0
else
	full_scan_reuse_status=$?
fi
unset TEST_EXTRA_PID TEST_REUSE_EARLY_PID_ON_LATER_EXE
[ "$full_scan_reuse_status" -eq 2 ] &&
[ -e "$TEST_SCAN_REUSE_TRIGGER" ] &&
[ "$(cat "$TEST_PROC_START_TIME_FILE.12345")" = 200 ] &&
[ -z "$ddnsto_process_pids" ] &&
[ -z "$ddnsto_process_snapshot" ] ||
	fail "post-enumeration PID reuse published a stale or partial DDNSTO process snapshot"
rm -f "$TEST_PROC_START_TIME_FILE.12345" "$TEST_PROC_START_TIME_FILE.12346"
rm -rf "$DDNSTO_PROC_ROOT/12345" "$DDNSTO_PROC_ROOT/12346"
echo "DDNSTO full pidof inventory revalidates original PID generations: PASS"

# Signal snapshot parsing must preserve every PID/start-time pair.
: > "$TEST_LOG"
if (
	ddnsto_process_state() {
		ddnsto_process_pids='12345 12346'
		ddnsto_process_snapshot='12345 100 12346 200'
		return 0
	}
	ddnsto_signal_validated_processes TERM
); then :; else fail "multi-PID snapshot was rejected"; fi
[ "$(cat "$TEST_LOG")" = "$(printf '%s\n' '-TERM 12345' '-TERM 12346')" ] ||
	fail "multi-PID signal snapshot did not preserve both PID/start-time pairs"
echo "DDNSTO multi-PID snapshot parsing preserves both targets: PASS"
# Process inventory errors and malformed PID lists are UNKNOWN, never ABSENT.
for unknown_state in error malformed empty-success inconsistent; do
	: > "$TEST_LOG"
	: > "$TEST_SLEEP_LOG"
	echo "$unknown_state" > "$TEST_STATE"
	if run_action unused stop; then fail "stop accepted UNKNOWN process inventory: $unknown_state"; fi
	[ ! -s "$TEST_LOG" ] || fail "stop signalled with UNKNOWN process inventory: $unknown_state"
	[ ! -s "$TEST_SLEEP_LOG" ] || fail "stop waited with UNKNOWN initial inventory: $unknown_state"
done

# start_zero must not launch a replacement when the old process cannot be inventoried.
: > "$TEST_LOG"
: > "$TEST_SLEEP_LOG"
: > "$TEST_NVRAM_LOG"
: > "$TEST_OPS"
echo error > "$TEST_STATE"
if run_action normal start; then fail "start accepted UNKNOWN process inventory"; fi
[ ! -s "$TEST_LOG" ] && [ ! -s "$TEST_OPS" ] ||
	fail "UNKNOWN start signalled or launched a duplicate"
grep -Fqx 'get_snapshot_checked -- ddnsto_enable ddnsto_id' "$TEST_NVRAM_LOG" ||
	fail "start did not capture enable and identity in one NVRAM transaction"

# A failed launch prerequisite must not stop a previously running DDNSTO.
: > "$TEST_LOG"
: > "$TEST_OPS"
echo running > "$TEST_STATE"
saved_ddnsto_bin="$DDNSTO_BIN"
DDNSTO_BIN="$TEST_TMP/missing-ddnsto"
export DDNSTO_BIN
if run_action normal start; then fail "start accepted a missing DDNSTO executable"; fi
[ ! -s "$TEST_LOG" ] && [ ! -s "$TEST_OPS" ] ||
	fail "missing executable disrupted the existing daemon"
: > "$TEST_LOG"
: > "$TEST_OPS"
: > "$TEST_NVRAM_LOG"
echo running > "$TEST_STATE"
if run_action normal restart; then fail "restart accepted a missing DDNSTO executable"; fi
[ "$(cat "$TEST_STATE")" = running ] || fail "restart stopped the daemon before checking its executable"
[ ! -s "$TEST_LOG" ] && [ ! -s "$TEST_OPS" ] || fail "restart signalled or launched when the executable was missing"
grep -Fqx 'get_snapshot_checked -- ddnsto_enable ddnsto_id' "$TEST_NVRAM_LOG" || fail "restart did not capture the complete configuration before executable preflight"
DDNSTO_BIN="$saved_ddnsto_bin"
export DDNSTO_BIN

: > "$TEST_NVRAM_LOG"
TEST_NVRAM_ID_FAIL=1
export TEST_NVRAM_ID_FAIL
if run_action normal start; then
	fail "start accepted an NVRAM identity read failure"
else
	identity_status=$?
fi
[ "$identity_status" -eq 9 ] ||
	fail "start did not preserve the NVRAM identity read status"
[ "$(grep -Fxc 'get_snapshot_checked -- ddnsto_enable ddnsto_id' "$TEST_NVRAM_LOG" || :)" = 1 ] ||
	fail "start did not perform exactly one checked configuration snapshot"
[ ! -s "$TEST_LOG" ] && [ ! -s "$TEST_OPS" ] ||
	fail "NVRAM read failure disrupted the existing daemon"

# Restart must validate the replacement identity before stopping a healthy daemon.
: > "$TEST_LOG"
: > "$TEST_OPS"
: > "$TEST_NVRAM_LOG"
: > "$TEST_SLEEP_LOG"
echo running > "$TEST_STATE"
if run_action normal restart; then
	fail "restart accepted an NVRAM identity read failure"
else
	restart_identity_status=$?
fi
[ "$restart_identity_status" -eq 9 ] || fail "restart did not preserve the checked identity failure status"
[ "$(cat "$TEST_STATE")" = running ] || fail "restart stopped the healthy daemon before validating its replacement identity"
[ ! -s "$TEST_LOG" ] && [ ! -s "$TEST_OPS" ] || fail "restart signalled or launched after identity preflight failed"
[ "$(grep -Fxc 'get_snapshot_checked -- ddnsto_enable ddnsto_id' "$TEST_NVRAM_LOG" || :)" = 1 ] || fail "restart did not read enable and identity in exactly one NVRAM transaction"
echo "DDNSTO restart preflight preserves running daemon on ID read failure: PASS"
TEST_NVRAM_ID_FAIL=0

TEST_NVRAM_ID_SET=1
TEST_NVRAM_ID=""
export TEST_NVRAM_ID_FAIL TEST_NVRAM_ID_SET TEST_NVRAM_ID
if run_action normal start; then fail "start accepted an empty DDNSTO identity"; fi
[ ! -s "$TEST_LOG" ] && [ ! -s "$TEST_OPS" ] ||
	fail "empty identity disrupted the existing daemon"
unset TEST_NVRAM_ID_SET TEST_NVRAM_ID
TEST_NVRAM_ID_FAIL=0
export TEST_NVRAM_ID_FAIL

# Enable-state read errors must abort start/restart before disturbing a live daemon.
TEST_NVRAM_ENABLE_FAIL=1
export TEST_NVRAM_ENABLE_FAIL
for enable_action in start restart; do
	: > "$TEST_LOG"
	: > "$TEST_OPS"
	: > "$TEST_NVRAM_LOG"
	echo running > "$TEST_STATE"
	if run_action graceful "$enable_action"; then
		fail "$enable_action accepted an NVRAM enable-state read failure"
	else
		enable_status=$?
	fi
	[ "$enable_status" -eq 9 ] ||
		fail "$enable_action did not preserve the original NVRAM error status"
	[ "$(cat "$TEST_STATE")" = running ] ||
		fail "$enable_action disrupted the existing daemon after an NVRAM read failure"
	[ ! -s "$TEST_LOG" ] && [ ! -s "$TEST_OPS" ] ||
		fail "$enable_action sent signals or launched after an NVRAM read failure"
	[ "$(grep -Fxc 'get_snapshot_checked -- ddnsto_enable ddnsto_id' "$TEST_NVRAM_LOG" || :)" = 1 ] ||
		fail "$enable_action did not perform exactly one complete configuration snapshot"
done
TEST_NVRAM_ENABLE_FAIL=0
export TEST_NVRAM_ENABLE_FAIL

# Restart must not stop a healthy daemon for a corrupt enable selector.
# Empty remains the historical disabled default; only 0/1 are non-empty
# selector values accepted from the binary web UI.
for invalid_enable in unexpected -1 2 '1;reboot'; do
	echo "$invalid_enable" > "$TEST_ENABLE_FILE"
	for enable_action in start restart; do
		: > "$TEST_LOG"
		: > "$TEST_OPS"
		: > "$TEST_NVRAM_LOG"
		echo running > "$TEST_STATE"
		if run_action graceful "$enable_action"; then
			fail "$enable_action accepted invalid DDNSTO enable selector '$invalid_enable'"
		else
			invalid_status=$?
		fi
		[ "$invalid_status" -eq 22 ] ||
			fail "$enable_action returned $invalid_status instead of EINVAL for invalid selector '$invalid_enable'"
		[ "$(cat "$TEST_STATE")" = running ] ||
			fail "$enable_action stopped the daemon for invalid selector '$invalid_enable'"
		[ ! -s "$TEST_LOG" ] && [ ! -s "$TEST_OPS" ] ||
			fail "$enable_action sent signals or launched after invalid selector '$invalid_enable'"
		[ "$(grep -Fxc 'get_snapshot_checked -- ddnsto_enable ddnsto_id' "$TEST_NVRAM_LOG" || :)" = 1 ] ||
			fail "$enable_action did not read the enable selector and identity in one snapshot"
	done
done
# Restore the enabled fixture expected by the following launch tests.
echo 1 > "$TEST_ENABLE_FILE"
echo "DDNSTO invalid enable selectors cannot stop or launch a daemon: PASS"

# Background fork success is insufficient: wait for validated daemon presence.
: > "$TEST_LOG"
: > "$TEST_SLEEP_LOG"
: > "$TEST_OPS"
echo stopped > "$TEST_STATE"
TEST_DAEMON_MODE=fail
export TEST_DAEMON_MODE
if run_action normal start; then fail "start reported success after the daemon exited immediately"; fi
unset TEST_DAEMON_MODE
[ "$(cat "$TEST_OPS")" = LAUNCH-FAIL ] || fail "immediate-exit daemon fixture did not execute"
[ "$(cat "$TEST_STATE")" = stopped ] || fail "immediate-exit daemon changed process state"
[ "$(wc -l < "$TEST_SLEEP_LOG" | tr -d ' ')" = 4 ] ||
	fail "confirmed-ABSENT startup did not use exactly five bounded polls"

: > "$TEST_SLEEP_LOG"
: > "$TEST_OPS"
echo stopped > "$TEST_STATE"
: > "$TEST_PIDOF_CALLS"
TEST_UNKNOWN_AFTER_LAUNCH=1
TEST_DAEMON_MODE=unknown
export TEST_UNKNOWN_AFTER_LAUNCH TEST_DAEMON_MODE
if run_action normal start; then fail "start accepted UNKNOWN post-launch process inventory"; fi
unset TEST_UNKNOWN_AFTER_LAUNCH TEST_DAEMON_MODE
unknown_attempt=0
while [ "$(cat "$TEST_STATE")" != error ] && [ "$unknown_attempt" -lt 100 ]; do
	/bin/sleep 0.02
	unknown_attempt=$((unknown_attempt + 1))
done
[ "$(cat "$TEST_STATE")" = error ] || fail "UNKNOWN-start fixture did not publish UNKNOWN"
[ ! -s "$TEST_SLEEP_LOG" ] || fail "UNKNOWN startup inventory was incorrectly retried"

: > "$TEST_SLEEP_LOG"
: > "$TEST_OPS"
echo stopped > "$TEST_STATE"
TEST_DAEMON_MODE=fail
TEST_SLEEP_FAIL=1
export TEST_DAEMON_MODE TEST_SLEEP_FAIL
if run_action normal start; then fail "start accepted a failed startup wait primitive"; fi
unset TEST_DAEMON_MODE
TEST_SLEEP_FAIL=0
export TEST_SLEEP_FAIL
[ "$(wc -l < "$TEST_SLEEP_LOG" | tr -d ' ')" = 1 ] ||
	fail "startup sleep failure was not observed exactly once"
[ "$(cat "$TEST_OPS")" = LAUNCH-FAIL ] || fail "startup wait-failure daemon fixture did not execute"

# ABSENT is retried: a daemon that becomes visible satisfies startup within the bound.
: > "$TEST_SLEEP_LOG"
: > "$TEST_OPS"
: > "$TEST_DAEMON_PID"
echo stopped > "$TEST_STATE"
TEST_DAEMON_MODE=delayed
export TEST_DAEMON_MODE
run_action normal start || fail "start did not accept a delayed but confirmed daemon"
unset TEST_DAEMON_MODE
[ "$(cat "$TEST_STATE")" = running ] && [ -s "$TEST_DAEMON_PID" ] ||
	fail "delayed daemon did not satisfy the RUNNING postcondition"
[ "$(grep -Fxc START "$TEST_OPS" || :)" = 1 ] || fail "delayed startup launched more than once"
[ "$(wc -l < "$TEST_SLEEP_LOG" | tr -d ' ')" -ge 1 ] ||
	fail "delayed startup returned without retrying confirmed ABSENT"
run_action graceful stop || fail "delayed-start cleanup failed"
echo stopped > "$TEST_STATE"
: > "$TEST_DAEMON_PID"

# UNKNOWN after TERM blocks exact-PID SIGKILL escalation.
: > "$TEST_LOG"
: > "$TEST_SLEEP_LOG"
echo running > "$TEST_STATE"
if run_action unknown-after-term stop; then fail "stop accepted UNKNOWN state after TERM"; fi
[ "$(cat "$TEST_LOG")" = "-TERM 12345" ] || fail "UNKNOWN after TERM triggered SIGKILL"
[ ! -s "$TEST_SLEEP_LOG" ] || fail "UNKNOWN after TERM did not abort immediately"

# Sleep failure is UNKNOWN and cannot trigger force-kill escalation.
: > "$TEST_LOG"
: > "$TEST_SLEEP_LOG"
echo running > "$TEST_STATE"
TEST_SLEEP_FAIL=1
export TEST_SLEEP_FAIL
if run_action unused stop; then fail "stop accepted a failed wait primitive"; fi
[ "$(cat "$TEST_LOG")" = "-TERM 12345" ] || fail "sleep failure triggered SIGKILL"
[ "$(wc -l < "$TEST_SLEEP_LOG" | tr -d ' ')" = 1 ] || fail "sleep failure was not observed once"
TEST_SLEEP_FAIL=0
export TEST_SLEEP_FAIL

# A failed TERM command is harmless when a fresh process inventory confirms ABSENT.
: > "$TEST_LOG"
: > "$TEST_SLEEP_LOG"
echo running > "$TEST_STATE"
if run_action nonzero-graceful stop; then :; else fail "nonzero TERM result overrode confirmed ABSENT"; fi
[ "$(cat "$TEST_LOG")" = "-TERM 12345" ] || fail "failed TERM path used unexpected signals"
[ ! -s "$TEST_SLEEP_LOG" ] || fail "failed TERM path waited after confirmed ABSENT"

# Existing stop postconditions remain intact under the lifecycle dispatcher.
: > "$TEST_LOG"
: > "$TEST_SLEEP_LOG"
echo running > "$TEST_STATE"
run_action graceful stop || fail "graceful stop returned failure"
[ "$(cat "$TEST_LOG")" = "-TERM 12345" ] || fail "graceful stop did not send exact-PID TERM exactly once"
[ ! -s "$TEST_SLEEP_LOG" ] || fail "graceful exit was not observed immediately"
[ "$(cat "$TEST_STATE")" = stopped ] || fail "graceful stop postcondition missing"

: > "$TEST_LOG"
: > "$TEST_SLEEP_LOG"
echo running > "$TEST_STATE"
run_action force stop || fail "TERM-resistant daemon did not stop after escalation"
[ "$(cat "$TEST_LOG")" = "$(printf '%s\n' '-TERM 12345' '-KILL 12345')" ] || fail "force stop did not revalidate exact PID after TERM wait"
[ "$(wc -l < "$TEST_SLEEP_LOG" | tr -d ' ')" = 5 ] || fail "TERM grace period was not bounded to five polls"
[ "$(cat "$TEST_STATE")" = stopped ] || fail "force-stop postcondition missing"

: > "$TEST_LOG"
: > "$TEST_SLEEP_LOG"
echo running > "$TEST_STATE"
if run_action stuck stop; then fail "stop reported success while daemon remained alive after SIGKILL"; fi
[ "$(cat "$TEST_LOG")" = "$(printf '%s\n' '-TERM 12345' '-KILL 12345')" ] || fail "stuck daemon did not receive exact-PID TERM then KILL"
[ "$(wc -l < "$TEST_SLEEP_LOG" | tr -d ' ')" = 10 ] || fail "TERM/KILL waits were not bounded to five polls each"
[ "$(grep -Ec '^-(TERM|KILL) [1-9][0-9]*$' "$TEST_LOG" || :)" = 2 ] ||
	fail "force-stop signal records did not carry positive numeric PIDs"
echo "DDNSTO stop retains bounded TERM/KILL and fail-closed postconditions: PASS"

# A stop and a concurrent start serialize: start cannot launch until stop has completed.
: > "$TEST_LOG"
: > "$TEST_SLEEP_LOG"
: > "$TEST_OPS"
echo stopped > "$TEST_STATE"
run_action normal start || fail "initial start did not confirm daemon presence"
# The start call now returns only after pidof confirms the detached daemon.
start_attempt=0
while { [ "$(cat "$TEST_STATE")" != running ] || [ ! -s "$TEST_DAEMON_PID" ]; } &&
      [ "$start_attempt" -lt 100 ]; do
	/bin/sleep 0.02
	start_attempt=$((start_attempt + 1))
done
[ "$(cat "$TEST_STATE")" = running ] && [ -s "$TEST_DAEMON_PID" ] ||
	fail "mock daemon did not start within the bounded observation window"
# The detached child must not retain FD 9 and keep the launcher lock held.
(
	exec 8>>"$LOCK_FILE"
	flock -n 8
) || fail "background DDNSTO child retained the lifecycle lock descriptor"

# The mock sleep compresses one lock-wait second to 50 ms. Give the
# competing start enough bounded retries for slower CI runners to finish the
# deliberately expensive procfs identity checks in the stop holder.
DDNSTO_LOCK_WAIT_SECONDS=120
TEST_MODE=slow run_action slow stop &
stop_pid=$!
ready_attempt=0
while ! grep -Fqx TERM-BEGIN "$TEST_OPS" 2>/dev/null && [ "$ready_attempt" -lt 100 ]; do
	/bin/sleep 0.02
	ready_attempt=$((ready_attempt + 1))
done
grep -Fqx TERM-BEGIN "$TEST_OPS" || fail "slow stop did not enter its critical section"
if run_action normal start; then
	:
else
	start_status=$?
	echo "DDNSTO serialized-start diagnostics: status=$start_status state=$(cat "$TEST_STATE") ops=$(tr '\n' ',' < "$TEST_OPS") lock_waits=$(wc -l < "$TEST_SLEEP_LOG" | tr -d ' ')" >&2
	fail "start did not proceed after the serialized stop released the lock"
fi
wait "$stop_pid" || fail "serialized stop failed"
DDNSTO_LOCK_WAIT_SECONDS=5
# The launcher has already waited for validated process presence; observe the
# detached child's START marker before asserting the serialized event ordering.
start_after_stop_attempt=0
while { [ "$(grep -Fxc START "$TEST_OPS" || :)" -lt 2 ] ||
        [ "$(cat "$TEST_STATE")" != running ]; } &&
      [ "$start_after_stop_attempt" -lt 100 ]; do
	/bin/sleep 0.02
	start_after_stop_attempt=$((start_after_stop_attempt + 1))
done
[ "$(grep -Fxc START "$TEST_OPS" || :)" -ge 2 ] &&
[ "$(cat "$TEST_STATE")" = running ] || fail "serialized replacement start was not observed"
awk '/TERM-END/ { stop_end = NR } /^START$/ && stop_end && NR > stop_end { started_after_stop = 1 } END { exit !started_after_stop }' "$TEST_OPS" ||
	fail "concurrent start overlapped the in-progress stop"
echo "DDNSTO start/stop operations serialize and detached daemons do not retain FD 9: PASS"

# RC restart is one stop/start transaction; disabling DDNSTO still performs stop only.
: > "$TEST_LOG"
: > "$TEST_OPS"
: > "$TEST_NVRAM_LOG"
echo running > "$TEST_STATE"
run_action graceful restart || fail "serialized restart failed"
# The replacement daemon is detached; wait for its marker with a hard bound.
restart_attempt=0
while { [ "$(grep -Fxc START "$TEST_OPS" || :)" -ne 1 ] ||
        [ "$(cat "$TEST_STATE")" != running ]; } &&
      [ "$restart_attempt" -lt 100 ]; do
	/bin/sleep 0.02
	restart_attempt=$((restart_attempt + 1))
done
restart_starts=$(grep -Fxc START "$TEST_OPS" || :)
if [ "$restart_starts" -ne 1 ]; then
	echo "restart diagnostics: enable_file=$(cat "$TEST_ENABLE_FILE") state=$(cat "$TEST_STATE") nvram=$(cat "$TEST_NVRAM_LOG") kill=$(cat "$TEST_LOG") ops=$(cat "$TEST_OPS")" >&2
	fail "restart did not launch exactly one replacement"
fi
[ "$(cat "$TEST_STATE")" = running ] || fail "restart replacement was not launched"
[ "$(grep -Fxc 'get_snapshot_checked -- ddnsto_enable ddnsto_id' "$TEST_NVRAM_LOG" || :)" = 1 ] || fail "restart did not reuse its one complete NVRAM snapshot"
echo 0 > "$TEST_ENABLE_FILE"
: > "$TEST_OPS"
run_action graceful restart || fail "disabled restart failed to stop existing daemon"
[ ! -s "$TEST_OPS" ] || fail "disabled restart launched a replacement"
[ "$(cat "$TEST_STATE")" = stopped ] || fail "disabled restart left the daemon running"

: > "$TEST_OPS"
echo stopped > "$TEST_STATE"
run_action normal start || fail "disabled direct start failed"
[ ! -s "$TEST_OPS" ] || fail "disabled direct start launched DDNSTO"
[ "$(cat "$TEST_STATE")" = stopped ] || fail "disabled direct start changed process state"

echo "DDNSTO restart preflight validates binary and identity before stop: PASS"
echo "DDNSTO restart is one serialized stop/start action and honors the disabled state: PASS"


# Public status maps exact DDNSTO process inventory to RUNNING/ABSENT/UNKNOWN.
# This query must not read NVRAM, and must use the same lifecycle lock as start/stop.
: > "$TEST_NVRAM_LOG"
echo running > "$TEST_STATE"
ddnsto_lifecycle_locked_action status || fail "direct status did not report RUNNING"
run_action unused status || fail "locked status did not preserve RUNNING"
[ ! -s "$TEST_NVRAM_LOG" ] || fail "status unexpectedly read NVRAM while checking RUNNING"

echo stopped > "$TEST_STATE"
if ddnsto_lifecycle_locked_action status; then
	fail "direct status treated ABSENT as RUNNING"
else
	status_result=$?
fi
[ "$status_result" -eq 3 ] || fail "direct status did not map confirmed ABSENT to exit 3"
if run_action unused status; then
	fail "locked status treated ABSENT as RUNNING"
else
	status_result=$?
fi
[ "$status_result" -eq 3 ] || fail "locked status did not preserve ABSENT exit 3"

echo error > "$TEST_STATE"
if ddnsto_lifecycle_locked_action status; then
	fail "direct status treated UNKNOWN as RUNNING"
else
	status_result=$?
fi
[ "$status_result" -eq 4 ] || fail "direct status did not map UNKNOWN to exit 4"
if run_action unused status; then
	fail "locked status treated UNKNOWN as RUNNING"
else
	status_result=$?
fi
[ "$status_result" -eq 4 ] || fail "locked status did not preserve UNKNOWN exit 4"

# A missing lock path is not evidence that the daemon is absent.
ddnsto_lifecycle_lock_path() { return 1; }
if ddnsto_lifecycle_lock_run status; then
	fail "status succeeded when lifecycle lock-path resolution failed"
else
	status_result=$?
fi
[ "$status_result" -eq 4 ] || fail "lock-path failure did not map to UNKNOWN exit 4"
ddnsto_lifecycle_lock_path() { printf '%s\n' "$LOCK_FILE"; }

: > "$TEST_NVRAM_LOG"
# Firmware ash may omit CONFIG_ASH_CMDCMD. A command() shadow that always
# returns 127 must not prevent the real external flock applet from serving
# the lock-serialized process-only status query.
(
	command() { return 127; }
	ddnsto_lifecycle_lock_prepare() { :; }
	ddnsto_lifecycle_lock_execute() { shift 2; "$@"; }
	ddnsto_lifecycle_locked_action() {
		[ "$1" = status ] || return 2
		return 3
	}
	if ddnsto_lifecycle_lock_run status; then
		no_command_status=0
	else
		no_command_status=$?
	fi
	[ "$no_command_status" -eq 3 ] ||
		fail "status required the optional command builtin (got $no_command_status)"
)

# Distinguish a genuinely missing flock applet from ordinary lock contention.
(
	flock() { return 127; }
	if ddnsto_lifecycle_lock_execute "$LOCK_FILE" 0 action_fail; then
		fail "lock execution accepted a missing flock applet"
	else
		missing_flock_status=$?
	fi
	[ "$missing_flock_status" -eq 127 ] ||
		fail "missing flock status changed to $missing_flock_status"
	if ( : >&9 ) 2>/dev/null; then
		fail "FD 9 leaked after missing flock"
	fi
)

echo "DDNSTO status is lock-serialized, NVRAM-independent and distinguishes RUNNING/ABSENT/UNKNOWN: PASS"

echo "DDNSTO lifecycle regression: PASS"
