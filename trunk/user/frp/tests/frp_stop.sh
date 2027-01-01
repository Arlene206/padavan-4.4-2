#!/bin/sh
# Host regression for FRP exact process identity and bounded stop postconditions.
set -eu
repo_root=$(CDPATH= cd -- "$(dirname "$0")/../../../.." && pwd)
test_root=$(mktemp -d /tmp/frp-stop-test.XXXXXX)
trap 'rm -rf "$test_root"' EXIT HUP INT TERM

TEST_FRPC_ENABLE=1
TEST_FRPS_ENABLE=1
TEST_HTTP_USERNAME=root
NVRAM_CALLS=0
nvram()
{
	NVRAM_CALLS=$((NVRAM_CALLS + 1))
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

FRP_TEST_FRPC="$test_root/frpc"
FRP_TEST_FRPS="$test_root/frps"
: > "$FRP_TEST_FRPC"
: > "$FRP_TEST_FRPS"
chmod 700 "$FRP_TEST_FRPC" "$FRP_TEST_FRPS"
frp_service_executable_path()
{
	case "$1" in
		frpc) printf '%s\n' "$FRP_TEST_FRPC" ;;
		frps) printf '%s\n' "$FRP_TEST_FRPS" ;;
		*) return 1 ;;
	esac
}
# The production executable matcher must distinguish an ordinary
# different binary from an unlinked process image. A deleted /proc/PID/exe
# target cannot be identified safely and must remain UNKNOWN, not ABSENT.
FRP_TEST_EXE_PROC="$test_root/exe-link-proc"
mkdir -p "$FRP_TEST_EXE_PROC/999"
ln -s /bin/sleep "$FRP_TEST_EXE_PROC/999/exe"
FRP_TEST_EXE_LINKS=0
stat()
{
	if [ "$#" -eq 4 ] && [ "$1" = "-L" ] && [ "$2" = "-c" ] &&
	   [ "$3" = "%h" ] && [ "$4" = "$FRP_TEST_EXE_PROC/999/exe" ]; then
		case "$FRP_TEST_EXE_LINKS" in
			0|1) printf '%s\n' "$FRP_TEST_EXE_LINKS"; return 0 ;;
			fail) return 1 ;;
		esac
	fi
	command stat "$@"
}
if frp_proc_executable_matches "$FRP_TEST_EXE_PROC/999/exe" "$FRP_TEST_FRPC"; then
	fail "unlinked executable image was accepted as the installed FRP binary"
else
	FRP_TEST_EXE_STATUS=$?
fi
[ "$FRP_TEST_EXE_STATUS" -eq 2 ] ||
	fail "unlinked executable image was treated as ABSENT (status=$FRP_TEST_EXE_STATUS)"
FRP_TEST_EXE_LINKS=1
if frp_proc_executable_matches "$FRP_TEST_EXE_PROC/999/exe" "$FRP_TEST_FRPC"; then
	fail "different linked executable was accepted as the FRP binary"
else
	FRP_TEST_EXE_STATUS=$?
fi
[ "$FRP_TEST_EXE_STATUS" -eq 1 ] ||
	fail "different linked executable was not a definite non-match (status=$FRP_TEST_EXE_STATUS)"
FRP_TEST_EXE_LINKS=fail
if frp_proc_executable_matches "$FRP_TEST_EXE_PROC/999/exe" "$FRP_TEST_FRPC"; then
	fail "unreadable executable metadata was accepted as the FRP binary"
else
	FRP_TEST_EXE_STATUS=$?
fi
[ "$FRP_TEST_EXE_STATUS" -eq 2 ] ||
	fail "unreadable executable metadata was not UNKNOWN (status=$FRP_TEST_EXE_STATUS)"
unset -f stat
rm -rf "$FRP_TEST_EXE_PROC"
echo "FRP unlinked executable identity remains UNKNOWN: PASS"

READLINK_CALLS=0
readlink()
{
	READLINK_CALLS=$((READLINK_CALLS + 1))
	return 127
}

FRP_CRON_ROOT="$test_root/cron"
FRP_CRONTAB_DIR="$FRP_CRON_ROOT/crontabs"
FRP_PROC_ROOT="$test_root/proc"
FRP_PROCESS_LIFECYCLE_LIB="$repo_root/trunk/user/shared/scripts/process_lifecycle.sh"
PL_PROC_ROOT="$FRP_PROC_ROOT"
export PL_PROC_ROOT
mkdir -p "$FRP_CRONTAB_DIR" "$FRP_PROC_ROOT"
http_username=root
crontab="$FRP_CRONTAB_DIR/root"
watchdog_line='*/1 * * * * /bin/sh /usr/bin/frp.sh C >/dev/null 2>&1'
SIGNAL_LOG="$test_root/signals.log"

TERM_CLIENT_STOP=1
TERM_SERVER_STOP=1
KILL_CLIENT_STOP=1
KILL_SERVER_STOP=1
SLEEP_CALLS=0
KILLALL_CALLS=0
TERM_MAKES_CMDLINE_UNKNOWN=0
SLEEP_FAIL=0
TR_FAIL=0

# Simulate an I/O failure in the procfs transformation utility.
tr()
{
	if [ "$TR_FAIL" = "1" ]; then
		return 74
	fi
	command tr "$@"
}

frp_test_write_stat()
{
	frp_test_pid="$1"
	frp_test_service="$2"
	frp_test_start="$3"
	awk -v pid="$frp_test_pid" -v comm="$frp_test_service" -v start="$frp_test_start" 'BEGIN {
		printf "%s (%s) S", pid, comm
		for (i = 0; i < 18; i++) printf " 1"
		printf " %s\n", start
	}' > "$FRP_PROC_ROOT/$frp_test_pid/stat"
}

add_process()
{
	pid="$1"
	service="$2"
	config="$3"
	frp_effective_uid=${4:-0}
	mkdir -p "$FRP_PROC_ROOT/$pid"
	printf '/usr/bin/%s\000-c\000%s\000' "$service" "$config" > "$FRP_PROC_ROOT/$pid/cmdline"
	printf 'Name:\t%s\nUid:\t0\t%s\t0\t0\n' "$service" "$frp_effective_uid" > "$FRP_PROC_ROOT/$pid/status"
	case "$service" in
		frpc) ln -sfn "$FRP_TEST_FRPC" "$FRP_PROC_ROOT/$pid/exe" ;;
		frps) ln -sfn "$FRP_TEST_FRPS" "$FRP_PROC_ROOT/$pid/exe" ;;
		*) return 2 ;;
	esac
	frp_test_write_stat "$pid" "$service" 100
}
remove_process()
{
	# A terminated PID disappears from procfs; retain cmdline-only removal
	# explicitly in tests that model an extant process with UNKNOWN metadata.
	rm -rf "$FRP_PROC_ROOT/$1"
}
FRP_MATCH_REUSE_PID=
FRP_MATCH_REUSE_CALL=0
FRP_MATCH_UNREADABLE_CALL=0
FRP_MATCH_REPLACE_EXE=0
FRP_MATCH_CALLS_FILE="$test_root/executable-match-calls"
FRP_MATCH_CALLS=0
FRP_SCAN_REUSE_ON_EXEC=0
FRP_SCAN_REUSE_EXEC_CALLS=0
FRP_SCAN_REUSE_TRIGGERED="$test_root/full-scan-reuse-triggered"
frp_proc_executable_matches()
{
	[ "$#" -eq 2 ] || return 2
	[ -L "$1" ] || return 1
	[ "$1" -ef "$2" ] || return $?
	if [ "$FRP_SCAN_REUSE_ON_EXEC" = "1" ] &&
	   [ "$1" = "$FRP_PROC_ROOT/124/exe" ]; then
		# The first executable check is the initial enumeration. Recycle PID
		# 123 only on PID 124's second check, after PID 123 entered the
		# verified-candidate set; the final generation sweep must catch it.
		FRP_SCAN_REUSE_EXEC_CALLS=$((FRP_SCAN_REUSE_EXEC_CALLS + 1))
		if [ "$FRP_SCAN_REUSE_EXEC_CALLS" -eq 2 ] &&
		   [ ! -e "$FRP_SCAN_REUSE_TRIGGERED" ]; then
			: > "$FRP_SCAN_REUSE_TRIGGERED"
			frp_test_write_stat 123 frpc 200
		fi
	fi
	if [ -n "$FRP_MATCH_REUSE_PID" ] &&
	   [ "$1" = "$FRP_PROC_ROOT/$FRP_MATCH_REUSE_PID/exe" ]; then
		FRP_MATCH_CALLS=$(cat "$FRP_MATCH_CALLS_FILE" 2>/dev/null || echo 0)
		FRP_MATCH_CALLS=$((FRP_MATCH_CALLS + 1))
		printf '%s\n' "$FRP_MATCH_CALLS" > "$FRP_MATCH_CALLS_FILE"
		if [ "$FRP_MATCH_UNREADABLE_CALL" -gt 0 ] &&
		   [ "$FRP_MATCH_CALLS" -eq "$FRP_MATCH_UNREADABLE_CALL" ]; then
			# Keep the proc directory alive but remove identity metadata.
			rm -f "$FRP_PROC_ROOT/$FRP_MATCH_REUSE_PID/status"
		elif [ "$FRP_MATCH_REUSE_CALL" -gt 0 ] &&
		     [ "$FRP_MATCH_CALLS" -eq "$FRP_MATCH_REUSE_CALL" ]; then
			# Recycle the PID only after the old executable inode was verified.
			frp_test_write_stat "$FRP_MATCH_REUSE_PID" frpc 200
			if [ "$FRP_MATCH_REPLACE_EXE" = "1" ]; then
				ln -sfn /bin/sleep "$1"
			fi
		fi
	fi
	return 0
}

process_exists()
{
	[ -r "$FRP_PROC_ROOT/$1/cmdline" ] &&
		[ -s "$FRP_PROC_ROOT/$1/cmdline" ]
}
kill()
{
	signal="$1"
	pid="$2"
	printf '%s:%s\n' "$signal" "$pid" >> "$SIGNAL_LOG"
	case "$signal:$pid" in
		-TERM:101)
			if [ "$TERM_MAKES_CMDLINE_UNKNOWN" = "1" ]; then
				rm -f "$FRP_PROC_ROOT/101/cmdline"
			else
				[ "$TERM_CLIENT_STOP" = "1" ] && remove_process 101
			fi
			;;
		-TERM:102) [ "$TERM_SERVER_STOP" = "1" ] && remove_process 102 ;;
		-KILL:101) [ "$KILL_CLIENT_STOP" = "1" ] && remove_process 101 ;;
		-KILL:102) [ "$KILL_SERVER_STOP" = "1" ] && remove_process 102 ;;
		*) return 2 ;;
	esac
	return 0
}
killall()
{
	KILLALL_CALLS=$((KILLALL_CALLS + 1))
	return 97
}
sleep()
{
	SLEEP_CALLS=$((SLEEP_CALLS + 1))
	[ "$SLEEP_FAIL" = "0" ]
}
fail() { echo "FRP stop regression: FAIL: $*" >&2; exit 1; }
setup_crontab()
{
	printf '%s\n' 'SHELL=/bin/sh' "$watchdog_line" \
		'*/5 * * * * /usr/local/sbin/operator-job' > "$crontab"
	: > "$SIGNAL_LOG"
	SLEEP_CALLS=0
	TERM_MAKES_CMDLINE_UNKNOWN=0
	SLEEP_FAIL=0
	TR_FAIL=0
}
clear_processes()
{
	rm -rf "$FRP_PROC_ROOT"
	mkdir -p "$FRP_PROC_ROOT"
}
expect_operator_cron_preserved()
{
	grep -Fqx 'SHELL=/bin/sh' "$crontab" || fail "crontab SHELL setting was lost"
	grep -Fqx '*/5 * * * * /usr/local/sbin/operator-job' "$crontab" ||
		fail "operator-owned cron entry was lost"
}
expect_watchdog_removed()
{
	if grep -Fqx "$watchdog_line" "$crontab"; then
		fail "stopped FRP watchdog entry remains scheduled"
	fi
}

# Stop must terminate exact-config daemons even while both boot flags remain enabled.
setup_crontab
add_process 101 frpc /tmp/frp/myfrpc.ini
add_process 102 frps /tmp/frp/myfrps.ini
frp_close || fail "graceful stop failed"
process_exists 101 && fail "FRPC survived stop"
process_exists 102 && fail "FRPS survived stop"
grep -Fqx -- '-TERM:101' "$SIGNAL_LOG" || fail "FRPC did not receive TERM"
grep -Fqx -- '-TERM:102' "$SIGNAL_LOG" || fail "FRPS did not receive TERM"
if grep -Fq -- '-KILL:' "$SIGNAL_LOG"; then fail "graceful stop escalated unnecessarily"; fi
[ "$SLEEP_CALLS" -eq 0 ] || fail "graceful stop waited unnecessarily"
[ "$KILLALL_CALLS" -eq 0 ] || fail "name-based killall was invoked"
expect_watchdog_removed
expect_operator_cron_preserved

# FRPS containment leaves outbound FRPC and the shared watchdog intact.
setup_crontab
clear_processes
add_process 101 frpc /tmp/frp/myfrpc.ini
add_process 102 frps /tmp/frp/myfrps.ini
mkdir -p "$test_root/shared-lock-root/server-stop-lock"
chmod 1777 "$test_root/shared-lock-root"
chmod 700 "$test_root/shared-lock-root/server-stop-lock"
frp_lifecycle_lock_path()
{
	printf '%s\n' "$test_root/shared-lock-root/server-stop-lock/frp.lock"
}
: > "$SIGNAL_LOG"
NVRAM_CALLS=0
frp_lifecycle_lock_run stop-server || fail "locked FRPS-only stop failed"
[ "$NVRAM_CALLS" -eq 0 ] || fail "FRPS-only containment read NVRAM before stopping"
process_exists 101 || fail "FRPS-only stop killed outbound FRPC"
process_exists 102 && fail "FRPS-only stop left server listener running"
[ "$(cat "$SIGNAL_LOG")" = '-TERM:102' ] || fail "FRPS-only stop signalled another role"
grep -Fqx "$watchdog_line" "$crontab" || fail "FRPS-only stop removed shared watchdog"
expect_operator_cron_preserved
echo "FRP firewall revocation stops only FRPS without NVRAM dependency: PASS"

# UNKNOWN unrelated FRPC metadata must not block the FRPS-only operation.
setup_crontab
clear_processes
add_process 101 frpc /tmp/frp/myfrpc.ini
add_process 102 frps /tmp/frp/myfrps.ini
rm -f "$FRP_PROC_ROOT/101/status"
: > "$SIGNAL_LOG"
frp_stop_server_daemon || fail "unknown FRPC metadata blocked FRPS containment"
process_exists 101 || fail "FRPS-only stop altered UNKNOWN FRPC"
process_exists 102 && fail "FRPS-only stop did not terminate server"
[ "$(cat "$SIGNAL_LOG")" = '-TERM:102' ] || fail "FRPS-only stop signalled FRPC"
echo "FRPS-only stop ignores unrelated UNKNOWN FRPC metadata: PASS"

# UNKNOWN FRPS identity must block every signal.
setup_crontab
clear_processes
add_process 101 frpc /tmp/frp/myfrpc.ini
add_process 102 frps /tmp/frp/myfrps.ini
rm -f "$FRP_PROC_ROOT/102/status"
: > "$SIGNAL_LOG"
if frp_stop_server_daemon; then fail "FRPS-only stop accepted UNKNOWN server identity"; fi
[ ! -s "$SIGNAL_LOG" ] || fail "FRPS-only stop signalled before identity verification"
process_exists 101 && process_exists 102 || fail "UNKNOWN FRPS stop altered process set"
echo "FRPS-only stop rejects UNKNOWN server identity before signalling: PASS"

# A daemon ignoring TERM is escalated to KILL after five bounded polls.
setup_crontab
clear_processes
add_process 101 frpc /tmp/frp/myfrpc.ini
add_process 102 frps /tmp/frp/myfrps.ini
TERM_CLIENT_STOP=1
TERM_SERVER_STOP=0
KILL_SERVER_STOP=1
frp_close || fail "stop did not escalate after TERM timeout"
process_exists 101 && fail "FRPC survived graceful TERM"
process_exists 102 && fail "FRPS survived KILL escalation"
grep -Fqx -- '-KILL:102' "$SIGNAL_LOG" || fail "FRPS was not escalated to KILL"
[ "$SLEEP_CALLS" -eq 5 ] || fail "TERM timeout was not bounded to five polls"
expect_watchdog_removed
expect_operator_cron_preserved

# A PID reused by an identical FRP command must not receive the old PID's signal.
setup_crontab
clear_processes
add_process 101 frpc /tmp/frp/myfrpc.ini
: > "$SIGNAL_LOG"
FRP_MATCH_REUSE_PID=101
FRP_MATCH_REUSE_CALL=4
FRP_MATCH_CALLS=0
: > "$FRP_MATCH_CALLS_FILE"
if frp_signal_all TERM; then :; else fail "PID reuse made FRP signal inventory UNKNOWN"; fi
FRP_MATCH_REUSE_PID=
[ ! -s "$SIGNAL_LOG" ] || fail "reused FRP PID received the stale snapshot's signal"
frp_process_matches 101 frpc || fail "replacement FRP fixture did not remain a valid process"
[ "$frp_match_start_time" = 200 ] || fail "PID generation change was not injected before revalidation"
echo "FRP identical-command PID reuse is rejected before signalling: PASS"

# Both roles are inventoried and revalidated before either receives a signal.
# A readable FRPC plus an uninspectable FRPS must not become a partial shutdown.
setup_crontab
clear_processes
add_process 101 frpc /tmp/frp/myfrpc.ini
add_process 102 frps /tmp/frp/myfrps.ini
rm -f "$FRP_PROC_ROOT/102/status"
: > "$SIGNAL_LOG"
if frp_signal_all TERM; then fail "cross-role UNKNOWN inventory was accepted"; fi
[ ! -s "$SIGNAL_LOG" ] || fail "FRPC was signalled before FRPS inventory became UNKNOWN"
echo "FRP cross-role UNKNOWN inventory blocks partial signalling: PASS"

# Missing identity metadata on an extant proc entry is not a definite mismatch.
setup_crontab
clear_processes
add_process 101 frpc /tmp/frp/myfrpc.ini
: > "$SIGNAL_LOG"
FRP_MATCH_REUSE_PID=101
FRP_MATCH_REUSE_CALL=0
FRP_MATCH_UNREADABLE_CALL=3
FRP_MATCH_CALLS=0
: > "$FRP_MATCH_CALLS_FILE"
if frp_signal_all TERM; then fail "live PID with missing status metadata was accepted"; fi
FRP_MATCH_REUSE_PID=
FRP_MATCH_UNREADABLE_CALL=0
[ "$(cat "$FRP_MATCH_CALLS_FILE")" -eq 3 ] || fail "unreadable status fault was not injected at revalidation"
[ ! -s "$SIGNAL_LOG" ] || fail "FRP signalled a process after identity metadata became UNKNOWN"
echo "FRP extant PID with missing revalidation metadata remains UNKNOWN: PASS"

# Reuse the PID after the old executable inode has been checked but before
# argv/UID collection completes. Without a before/after start-time bracket,
# the old executable could be combined with the replacement's matching
# command line, root UID and new stat record.
setup_crontab
clear_processes
add_process 101 frpc /tmp/frp/myfrpc.ini
: > "$SIGNAL_LOG"
FRP_MATCH_REUSE_PID=101
FRP_MATCH_REUSE_CALL=1
FRP_MATCH_REPLACE_EXE=1
FRP_MATCH_CALLS=0
: > "$FRP_MATCH_CALLS_FILE"
if frp_process_matches 101 frpc; then
	fail "mixed-generation executable and argv metadata was accepted"
else
	match_status=$?
	[ "$match_status" -eq 1 ] ||
		fail "PID generation change during metadata collection was not rejected as a mismatch"
fi
FRP_MATCH_REUSE_PID=
FRP_MATCH_REPLACE_EXE=0
[ "$FRP_PROC_ROOT/101/exe" -ef /bin/sleep ] ||
	fail "PID-reuse fixture did not replace the executable after inode capture"
[ ! -s "$SIGNAL_LOG" ] || fail "metadata-only PID reuse test unexpectedly signalled a process"
echo "FRP process metadata remains bound to one PID generation: PASS"

# Recycle a previously accepted FRPC PID while a later FRPC executable is read.
setup_crontab
clear_processes
add_process 123 frpc /tmp/frp/myfrpc.ini
add_process 124 frpc /tmp/frp/myfrpc.ini
rm -f "$FRP_SCAN_REUSE_TRIGGERED"
FRP_SCAN_REUSE_ON_EXEC=1
if frp_scan_snapshot=$(frp_service_pids frpc); then
	frp_scan_state=0
else
	frp_scan_state=$?
fi
FRP_SCAN_REUSE_ON_EXEC=0
[ -e "$FRP_SCAN_REUSE_TRIGGERED" ] || fail "later-PID process-reuse injection did not run"
[ "$frp_scan_state" -eq 2 ] || fail "full procfs scan accepted a recycled earlier PID (status=$frp_scan_state)"
[ -z "$frp_scan_snapshot" ] || fail "UNKNOWN inventory emitted a partial PID snapshot: $frp_scan_snapshot"
grep -E ' 200$' "$FRP_PROC_ROOT/123/stat" >/dev/null || fail "replacement PID start_time was not written"
echo "FRP full procfs scan final generation sweep rejects late PID reuse: PASS"

# A process surviving both TERM and KILL must make stop return failure.
setup_crontab
clear_processes
add_process 102 frps /tmp/frp/myfrps.ini
TERM_SERVER_STOP=0
KILL_SERVER_STOP=0
if frp_close; then fail "stubborn FRPS stop was reported successful"; fi
process_exists 102 || fail "stubborn process fixture unexpectedly exited"
[ "$SLEEP_CALLS" -eq 7 ] || fail "stop exceeded its five-plus-two poll bound"
expect_watchdog_removed
expect_operator_cron_preserved

# Same-name processes with another config or extra argv are not owned by FRP.
setup_crontab
clear_processes
mkdir -p "$FRP_PROC_ROOT/201" "$FRP_PROC_ROOT/202" "$FRP_PROC_ROOT/203"
printf '/usr/bin/frpc\000-c\000/tmp/frp/operator.ini\000' > "$FRP_PROC_ROOT/201/cmdline"
ln -sfn "$FRP_TEST_FRPC" "$FRP_PROC_ROOT/201/exe"
printf 'Uid:\t0\t0\t0\t0\n' > "$FRP_PROC_ROOT/201/status"
frp_test_write_stat 201 frpc 100
printf '/usr/bin/frps\000-c\000/tmp/frp/myfrps.ini\000--unexpected\000' > "$FRP_PROC_ROOT/202/cmdline"
ln -sfn "$FRP_TEST_FRPS" "$FRP_PROC_ROOT/202/exe"
printf 'Uid:\t0\t0\t0\t0\n' > "$FRP_PROC_ROOT/202/status"
frp_test_write_stat 202 frps 100
printf '/usr/bin/frpc-wrapper\000-c\000/tmp/frp/myfrpc.ini\000' > "$FRP_PROC_ROOT/203/cmdline"
ln -sfn /bin/sleep "$FRP_PROC_ROOT/203/exe"
printf 'Uid:\t0\t0\t0\t0\n' > "$FRP_PROC_ROOT/203/status"
frp_test_write_stat 203 frpc-wrapper 100
frp_close || fail "unowned same-name decoys made FRP stop fail"
[ ! -s "$SIGNAL_LOG" ] || fail "unowned process received a signal"
process_exists 201 || fail "wrong-config FRPC decoy was altered"
process_exists 202 || fail "extra-argv FRPS decoy was altered"
process_exists 203 || fail "wrong-executable FRPC decoy was altered"
 
# A trailing empty argv is still a fourth argument even though command
# substitution would strip its final newline during NUL-to-text conversion.
mkdir -p "$FRP_PROC_ROOT/205"
printf '/usr/bin/frpc\000-c\000/tmp/frp/myfrpc.ini\000\000' > "$FRP_PROC_ROOT/205/cmdline"
ln -sfn "$FRP_TEST_FRPC" "$FRP_PROC_ROOT/205/exe"
printf 'Uid:\t0\t0\t0\t0\n' > "$FRP_PROC_ROOT/205/status"
frp_test_write_stat 205 frpc 100
if frp_process_matches 205 frpc; then
	fail "trailing empty argv was accepted as an exact FRPC command"
else
	match_status=$?
	[ "$match_status" -eq 1 ] || fail "trailing empty argv was not rejected as a definite argv mismatch"
fi

# An unrelated executable can copy the exact argv tuple; it still is not FRPC.
mkdir -p "$FRP_PROC_ROOT/204"
printf '/usr/bin/frpc\000-c\000/tmp/frp/myfrpc.ini\000' > "$FRP_PROC_ROOT/204/cmdline"
ln -sfn /bin/sleep "$FRP_PROC_ROOT/204/exe"
printf 'Uid:\t0\t0\t0\t0\n' > "$FRP_PROC_ROOT/204/status"
frp_test_write_stat 204 sleep 100
process_exists 204 || fail "argv-matching impostor executable was altered"
[ "$KILLALL_CALLS" -eq 0 ] || fail "name-based killall was invoked"

# A literal LF inside argv[0] must not masquerade as a NUL argument separator.
setup_crontab
clear_processes
mkdir -p "$FRP_PROC_ROOT/206"
printf '/usr/bin/frpc\n-c\000/tmp/frp/myfrpc.ini\000' > "$FRP_PROC_ROOT/206/cmdline"
ln -sfn "$FRP_TEST_FRPC" "$FRP_PROC_ROOT/206/exe"
printf 'Uid:\t0\t0\t0\t0\n' > "$FRP_PROC_ROOT/206/status"
frp_test_write_stat 206 frpc 100
if frp_process_matches 206 frpc; then
	fail "newline-injected argv was accepted as the exact FRPC command"
else
	match_status=$?
	[ "$match_status" -eq 1 ] ||
		fail "newline-injected argv was not rejected as a definite mismatch"
fi
if frp_close; then :; else fail "stop failed on a definite newline-injected argv mismatch"; fi
[ ! -s "$SIGNAL_LOG" ] || fail "newline-injected decoy process received a signal"
process_exists 206 || fail "newline-injected decoy process was altered"

# Exact argv and executable are insufficient when effective UID is not root.
# Stop must leave an unrelated user's lookalike untouched.
setup_crontab
clear_processes
add_process 207 frpc /tmp/frp/myfrpc.ini 1000
if frp_process_matches 207 frpc; then
	fail "non-root exact-argv process was accepted as FRPC"
else
	match_status=$?
	[ "$match_status" -eq 1 ] || fail "non-root exact-argv process was not a definite identity mismatch"
fi
frp_close || fail "non-root lookalike blocked a safe FRP stop"
[ ! -s "$SIGNAL_LOG" ] || fail "non-root lookalike process received a lifecycle signal"
process_exists 207 || fail "non-root lookalike process was altered"

# An unenumerable procfs root is UNKNOWN, never confirmed absence.
setup_crontab
clear_processes
add_process 101 frpc /tmp/frp/myfrpc.ini
rm -rf "$FRP_PROC_ROOT"
printf 'not-a-proc-directory\n' > "$FRP_PROC_ROOT"
if frp_any_running; then fail "non-directory proc root was reported RUNNING"; else status=$?; fi
[ "$status" -eq 2 ] || fail "unavailable proc root was not UNKNOWN"
if frp_close; then fail "stop accepted an unavailable proc root"; fi
[ ! -s "$SIGNAL_LOG" ] || fail "stop signalled with an unavailable proc root"

# A matching executable without readable cmdline cannot be declared absent.
setup_crontab
clear_processes
add_process 101 frpc /tmp/frp/myfrpc.ini
rm -f "$FRP_PROC_ROOT/101/cmdline"
if frp_service_running frpc; then fail "missing cmdline was reported RUNNING"; else status=$?; fi
[ "$status" -eq 2 ] || fail "matching executable with missing cmdline was not UNKNOWN"
if frp_close; then fail "stop accepted missing process metadata"; fi
[ ! -s "$SIGNAL_LOG" ] || fail "stop signalled with incomplete process identity"

# A matching executable and argv without readable UID metadata is UNKNOWN.
setup_crontab
clear_processes
add_process 101 frpc /tmp/frp/myfrpc.ini
rm -f "$FRP_PROC_ROOT/101/status"
if frp_service_running frpc; then fail "missing status metadata was reported RUNNING"; else status=$?; fi
[ "$status" -eq 2 ] || fail "matching executable with missing status was not UNKNOWN"
if frp_close; then fail "stop accepted missing UID metadata"; fi
[ ! -s "$SIGNAL_LOG" ] || fail "missing status metadata allowed a process signal"

# A tr read/transform error must be UNKNOWN, not a successful ABSENT scan.
setup_crontab
clear_processes
add_process 101 frpc /tmp/frp/myfrpc.ini
TR_FAIL=1
if frp_service_running frpc; then fail "failed cmdline transformation was reported RUNNING"; else status=$?; fi
[ "$status" -eq 2 ] || fail "failed tr command was misclassified as a definite process mismatch"
if frp_close; then fail "stop accepted a failed cmdline transformation"; fi
[ ! -s "$SIGNAL_LOG" ] || fail "failed cmdline transformation allowed a process signal"
TR_FAIL=0

[ "$READLINK_CALLS" -eq 0 ] || fail "FRP stop regression invoked unavailable readlink"
echo "FRP procfs transformation errors remain UNKNOWN and block stop signals: PASS"

# A live-looking process with missing stat metadata cannot be treated as
# definitely unrelated or absent when the generation token is unavailable.
setup_crontab
clear_processes
add_process 101 frpc /tmp/frp/myfrpc.ini
rm -f "$FRP_PROC_ROOT/101/stat"
if frp_service_running frpc; then fail "missing stat metadata was reported RUNNING"; else status=$?; fi
[ "$status" -eq 2 ] || fail "missing stat metadata was not UNKNOWN"
if frp_close; then fail "stop accepted missing process-generation metadata"; fi
[ ! -s "$SIGNAL_LOG" ] || fail "missing stat metadata allowed a process signal"
echo "FRP missing process-generation metadata remains UNKNOWN: PASS"

# If metadata becomes UNKNOWN immediately after TERM, do not escalate to KILL.
setup_crontab
clear_processes
add_process 101 frpc /tmp/frp/myfrpc.ini
TERM_MAKES_CMDLINE_UNKNOWN=1
if frp_close; then fail "stop accepted UNKNOWN post-TERM inventory"; fi
[ "$(cat "$SIGNAL_LOG")" = '-TERM:101' ] ||
	fail "UNKNOWN post-TERM state triggered unsafe SIGKILL escalation"
[ -L "$FRP_PROC_ROOT/101/exe" ] || fail "unknown process fixture lost executable metadata"

# A failed wait primitive is UNKNOWN, not a verified TERM timeout.
setup_crontab
clear_processes
add_process 102 frps /tmp/frp/myfrps.ini
TERM_SERVER_STOP=0
SLEEP_FAIL=1
if frp_close; then fail "sleep failure was reported as successful stop"; fi
[ "$SLEEP_CALLS" -eq 1 ] || fail "sleep failure did not abort the first bounded wait"
[ "$(cat "$SIGNAL_LOG")" = '-TERM:102' ] ||
	fail "sleep failure triggered SIGKILL escalation"

echo "FRP tri-state process inventory fails closed on unavailable procfs: PASS"
echo "FRP UNKNOWN metadata after TERM blocks KILL escalation: PASS"
echo "FRP sleep failure blocks forced-stop escalation: PASS"

# Even if cron publication fails, attempt to stop owned daemons and report failure.
setup_crontab
clear_processes
add_process 101 frpc /tmp/frp/myfrpc.ini
TERM_CLIENT_STOP=1
mv() { return 1; }
if frp_close; then fail "failed watchdog removal was reported successful"; fi
unset -f mv
process_exists 101 && fail "cron error prevented daemon termination"
grep -Fqx "$watchdog_line" "$crontab" ||
	fail "failed cron removal unexpectedly replaced the published crontab"
expect_operator_cron_preserved

echo "FRP stop matches exact daemon argv and preserves same-name decoys: PASS"
echo "FRP stop escalates TERM to KILL within a bounded interval: PASS"
echo "FRP stop reports stubborn processes and cron cleanup failures: PASS"

# Firmware-update rollback status is an exact, lock-serialized tri-state query.
# It must not depend on enable flags or NVRAM availability.
setup_crontab
clear_processes
add_process 301 frpc /tmp/frp/myfrpc.ini
frp_lifecycle_locked_action status || fail "active FRPC was not reported RUNNING"
clear_processes
if frp_lifecycle_locked_action status; then
	fail "empty FRP inventory was not reported ABSENT"
else
	status=$?
fi
[ "$status" -eq 3 ] || fail "empty FRP inventory did not return the ABSENT code"
rm -rf "$FRP_PROC_ROOT"
printf 'unreadable-process-inventory\n' > "$FRP_PROC_ROOT"
if frp_lifecycle_locked_action status; then
	fail "unavailable FRP inventory was not reported UNKNOWN"
else
	status=$?
fi
[ "$status" -eq 4 ] || fail "unavailable FRP inventory did not return the UNKNOWN code"

# Exercise the public status action through the actual lock wrapper as well.
mkdir -p "$test_root/shared-lock-root/status-lock"
chmod 1777 "$test_root/shared-lock-root"
chmod 700 "$test_root/shared-lock-root/status-lock"
frp_lifecycle_lock_path()
{
	printf '%s\n' "$test_root/shared-lock-root/status-lock/status.lock"
}
rm -rf "$FRP_PROC_ROOT"
mkdir -p "$FRP_PROC_ROOT"
add_process 302 frps /tmp/frp/myfrps.ini
frp_lifecycle_lock_run status || fail "locked status query did not preserve RUNNING"
clear_processes
if frp_lifecycle_lock_run status; then
	fail "locked status query did not preserve ABSENT"
else
	status=$?
fi
[ "$status" -eq 3 ] || fail "locked status query mapped ABSENT incorrectly"
rm -rf "$FRP_PROC_ROOT"
printf 'not-a-proc-directory\n' > "$FRP_PROC_ROOT"
if frp_lifecycle_lock_run status; then
	fail "locked status query treated UNKNOWN as success"
else
	status=$?
fi
[ "$status" -eq 4 ] || fail "locked status query mapped UNKNOWN incorrectly"
frp_lifecycle_lock_path()
{
	return 1
}
if frp_lifecycle_lock_run status; then
	fail "lock path failure was reported as a known FRP state"
else
	status=$?
fi
[ "$status" -eq 4 ] || fail "lock path failure did not map to UNKNOWN"

echo "FRP rollback status distinguishes RUNNING, ABSENT and UNKNOWN under lifecycle lock: PASS"
