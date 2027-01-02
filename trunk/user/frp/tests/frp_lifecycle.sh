#!/bin/sh
# Host regression for FRP exact process state and asynchronous start readiness.
set -eu
repo_root=$(CDPATH= cd -- "$(dirname "$0")/../../../.." && pwd)
test_root=$(mktemp -d /tmp/frp-lifecycle-test.XXXXXX)
trap 'rm -rf "$test_root"' EXIT HUP INT TERM

fail() { echo "FRP lifecycle regression: FAIL: $*" >&2; exit 1; }

TEST_HTTP_USERNAME=root
TEST_NVRAM_FAIL_KEY=
TEST_NVRAM_SNAPSHOT_FAIL=0
TEST_NVRAM_SNAPSHOT='MQ==:MQ==:cm9vdA=='
TEST_NVRAM_FAIL_STATUS=73
TEST_SLEEP_FAIL_AT=0
TEST_SLEEP_FAIL_STATUS=73
TEST_NVRAM_READ_LOG="$test_root/nvram-reads"
: > "$TEST_NVRAM_READ_LOG"
nvram()
{
	case "${1:-}" in
		get_snapshot_checked)
			[ "$#" -eq 5 ] && [ "$2" = -- ] &&
				[ "$3" = frpc_enable ] && [ "$4" = frps_enable ] &&
				[ "$5" = http_username ] || return 2
			printf 'snapshot %s %s %s\n' "$3" "$4" "$5" >> "$TEST_NVRAM_READ_LOG"
			[ "$TEST_NVRAM_SNAPSHOT_FAIL" = 0 ] || return "$TEST_NVRAM_FAIL_STATUS"
			printf '%s\n' "$TEST_NVRAM_SNAPSHOT"
			;;
		get_checked)
			[ "$#" -eq 2 ] || return 2
			printf '%s\n' "$2" >> "$TEST_NVRAM_READ_LOG"
			[ "$2" != "$TEST_NVRAM_FAIL_KEY" ] || return "$TEST_NVRAM_FAIL_STATUS"
			case "$2" in
				http_username) printf '%s\n' "$TEST_HTTP_USERNAME" ;;
				*) return 2 ;;
			esac
			;;
		*) return 2 ;;
	esac
}
logger() { :; }
set -- __test_source__
. "$repo_root/trunk/user/frp/frp.sh" __test_source__

for canonical_base64 in 'MQ==' 'MA==' 'YQ==' 'YWI=' 'YWJj' 'cm9vdA=='; do
	frp_base64_field_is_canonical "$canonical_base64" ||
		fail "canonical Base64 field was rejected: $canonical_base64"
done
for malformed_base64 in '' 'YQ=' 'YQ===' 'YQ==junk' 'Y=Q=' \
	'YR==' 'YWJ=' 'cm9vdB==' 'AAE='; do
	case "$malformed_base64" in
		AAE=) ;; # Valid two-byte payload with canonical low padding bits.
		*)
			if frp_base64_field_is_canonical "$malformed_base64"; then
				fail "noncanonical Base64 field was accepted: $malformed_base64"
			fi
			;;
	esac
done

# Use private executable fixtures so test -ef exercises the same exact-binary
# check without depending on router-installed /usr/bin/frpc and /usr/bin/frps.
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
READLINK_CALLS=0
readlink()
{
	READLINK_CALLS=$((READLINK_CALLS + 1))
	return 127
}

# Read all three mutable lifecycle fields inside one NVRAM transaction.
TEST_NVRAM_SNAPSHOT_FAIL=1
: > "$TEST_NVRAM_READ_LOG"
if frp_refresh_nvram_state; then
	fail "NVRAM transaction failure was accepted"
else
	read_status=$?
fi
[ "$read_status" -eq 73 ] || fail "atomic snapshot failure status was not preserved"
[ "$(cat "$TEST_NVRAM_READ_LOG")" = "snapshot frpc_enable frps_enable http_username" ] ||
	fail "lifecycle controller fell back to separate reads after snapshot failure"

TEST_NVRAM_SNAPSHOT_FAIL=0
: > "$TEST_NVRAM_READ_LOG"
frp_refresh_nvram_state || fail "valid NVRAM state snapshot was rejected"
[ "$frpc_enable" = 1 ] && [ "$frps_enable" = 1 ] && [ "$http_username" = root ] ||
	fail "valid NVRAM values were not decoded from the transaction"
[ "$(cat "$TEST_NVRAM_READ_LOG")" = "snapshot frpc_enable frps_enable http_username" ] ||
	fail "FRP lifecycle state was not fetched as one atomic snapshot"

TEST_NVRAM_SNAPSHOT='MQ==:MQ==:YQ=='
frp_refresh_nvram_state || fail "canonical one-byte Base64 username was rejected"
[ "$http_username" = a ] || fail "one-byte Base64 username decoded incorrectly"
TEST_NVRAM_SNAPSHOT='MQ==:MQ==:YWI='
frp_refresh_nvram_state || fail "canonical two-byte Base64 username was rejected"
[ "$http_username" = ab ] || fail "two-byte Base64 username decoded incorrectly"
TEST_NVRAM_SNAPSHOT='MQ==:MQ==:YWJj'
frp_refresh_nvram_state || fail "canonical unpadded Base64 username was rejected"
[ "$http_username" = abc ] || fail "unpadded Base64 username decoded incorrectly"

for invalid_snapshot in 'MQ==:-:cm9vdA==' 'MQ==:MQ==:invalid!' \
	'MQ==:MQ==:cm9vdA=' 'MQ==:MQ==:cm9vdA===' \
	'MQ==:MQ==:cm9=vA==' 'MQ==:MQ==:cm9vdB==' \
	'MQ==:MQ==:cm9vdA==junk' 'MQ==:MQ==:cm9vdA==:extra'; do
	TEST_NVRAM_SNAPSHOT=$invalid_snapshot
	: > "$TEST_NVRAM_READ_LOG"
	if frp_refresh_nvram_state; then
		fail "invalid FRP state snapshot was accepted: $invalid_snapshot"
	else
		read_status=$?
	fi
	[ "$read_status" -eq 1 ] || fail "invalid FRP state snapshot returned unexpected status"
	[ "$(cat "$TEST_NVRAM_READ_LOG")" = "snapshot frpc_enable frps_enable http_username" ] ||
		fail "malformed FRP snapshot triggered separate reads"
done
TEST_NVRAM_SNAPSHOT='MQ==:MQ==:cm9vdA=='
: > "$TEST_NVRAM_READ_LOG"

FRP_PROC_ROOT="$test_root/proc"
FRP_PROCESS_LIFECYCLE_LIB="$repo_root/trunk/user/shared/scripts/process_lifecycle.sh"
PL_PROC_ROOT="$FRP_PROC_ROOT"
export PL_PROC_ROOT
mkdir -p "$FRP_PROC_ROOT"
NETWORK_RESULT=1
check_net() { return "$NETWORK_RESULT"; }
LAUNCH_CALLS=0
NOTIFY_CALLS=0
NOTIFY_STATUS=0
WATCHDOG_ADDS=0
WATCHDOG_REMOVES=0
WATCHDOG_CHECKS=0
WATCHDOG_CHECK_STATUS=0
SLEEP_CALLS=0
TEST_LAUNCH_MODE=immediate
CLIENT_TERM=1
SERVER_TERM=1

frp_notify_pid1()
{
	NOTIFY_CALLS=$((NOTIFY_CALLS + 1))
	return "$NOTIFY_STATUS"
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
clear_processes()
{
	rm -rf "$FRP_PROC_ROOT"
	mkdir -p "$FRP_PROC_ROOT"
}
kill()
{
	signal="$1"
	pid="$2"
	printf '%s:%s\n' "$signal" "$pid" >> "$ACTION_LOG"
	case "$signal:$pid" in
		-TERM:301) [ "$CLIENT_TERM" = "1" ] && remove_process 301 ;;
		-TERM:302) [ "$SERVER_TERM" = "1" ] && remove_process 302 ;;
		-KILL:301) remove_process 301 ;;
		-KILL:302) remove_process 302 ;;
		*) return 2 ;;
	esac
	return 0
}
sleep()
{
	SLEEP_CALLS=$((SLEEP_CALLS + 1))
	if [ "$TEST_SLEEP_FAIL_AT" -gt 0 ] &&
	   [ "$SLEEP_CALLS" -eq "$TEST_SLEEP_FAIL_AT" ]; then
		return "$TEST_SLEEP_FAIL_STATUS"
	fi
	if [ "$TEST_LAUNCH_MODE" = delayed ] && [ "$SLEEP_CALLS" -eq 2 ]; then
		add_process 301 frpc /tmp/frp/myfrpc.ini
		add_process 302 frps /tmp/frp/myfrps.ini
	fi
	return 0
}
PREPARE_CALLS=0
TEST_PREPARE_STATUS=0
TEST_REQUIRE_OLD_PROCESSES_STOPPED=0
ACTION_LOG="$test_root/lifecycle-actions"
: > "$ACTION_LOG"
frp_run_script()
{
	case "$1" in
		prepare)
			PREPARE_CALLS=$((PREPARE_CALLS + 1))
			[ "$#" -eq 3 ] || return 2
			[ "$2" = "$frpc_enable" ] && [ "$3" = "$frps_enable" ] || return 2
			printf 'prepare\n' >> "$ACTION_LOG"
			return "$TEST_PREPARE_STATUS"
			;;
		launch)
			LAUNCH_CALLS=$((LAUNCH_CALLS + 1))
			[ "$#" -eq 3 ] || return 2
			[ "$2" = "$frpc_enable" ] && [ "$3" = "$frps_enable" ] || return 2
			printf 'launch\n' >> "$ACTION_LOG"
			if [ "$TEST_REQUIRE_OLD_PROCESSES_STOPPED" = "1" ] &&
			   { [ -d "$FRP_PROC_ROOT/301" ] || [ -d "$FRP_PROC_ROOT/302" ]; }; then
				return 61
			fi
			case "$TEST_LAUNCH_MODE" in
				immediate)
					[ "$frpc_enable" != "1" ] || add_process 301 frpc /tmp/frp/myfrpc.ini
					[ "$frps_enable" != "1" ] || add_process 302 frps /tmp/frp/myfrps.ini
					;;
				delayed) : ;;
				partial)
					[ "$frpc_enable" != "1" ] || add_process 301 frpc /tmp/frp/myfrpc.ini
					;;
				partial-fail)
					[ "$frpc_enable" != "1" ] || add_process 301 frpc /tmp/frp/myfrpc.ini
					return 23
					;;
				*) return 2 ;;
			esac
			return 0
			;;
		*) return 2 ;;
	esac
}
frp_manage_watchdog_cron()
{
	case "$1" in
		check)
			WATCHDOG_CHECKS=$((WATCHDOG_CHECKS + 1))
			printf 'watchdog-check\n' >> "$ACTION_LOG"
			return "$WATCHDOG_CHECK_STATUS"
			;;
		add)
			WATCHDOG_ADDS=$((WATCHDOG_ADDS + 1))
			printf 'watchdog-add\n' >> "$ACTION_LOG"
			;;
		remove)
			WATCHDOG_REMOVES=$((WATCHDOG_REMOVES + 1))
			printf 'watchdog-remove\n' >> "$ACTION_LOG"
			[ -n "$http_username" ] || return 1
			;;
		*) return 2 ;;
	esac
	return 0
}
expect_check_notify()
{
	label="$1"
	expected="$2"
	NOTIFY_CALLS=0
	check_frp || fail "$label: check_frp propagated a notification failure"
	[ "$NOTIFY_CALLS" -eq "$expected" ] ||
		fail "$label: expected $expected PID1 notification(s), got $NOTIFY_CALLS"
	[ "$LAUNCH_CALLS" -eq 0 ] && [ "$PREPARE_CALLS" -eq 0 ] ||
		fail "$label: watchdog launched or prepared FRP without passing through PID1"
}

clear_processes
TEST_LAUNCH_MODE=immediate
LAUNCH_CALLS=0
WATCHDOG_ADDS=0
SLEEP_CALLS=0
frpc_enable=1
frps_enable=1
expect_check_notify "both enabled services missing" 1
[ "$WATCHDOG_ADDS" -eq 0 ] || fail "watchdog bypassed PID1 and published its own restart"

# Either missing role triggers one replacement, stopping the prior exact peer first.
clear_processes
add_process 302 frps /tmp/frp/myfrps.ini
TEST_LAUNCH_MODE=immediate
LAUNCH_CALLS=0
expect_check_notify "client missing" 1
frp_service_running frps || fail "notification changed existing FRPS"

clear_processes
add_process 301 frpc /tmp/frp/myfrpc.ini
TEST_LAUNCH_MODE=immediate
LAUNCH_CALLS=0
expect_check_notify "server missing" 1
frp_service_running frpc || fail "notification changed existing FRPC"

# Exact-argv live processes suppress restart; unrelated same-name argv does not.
clear_processes
add_process 301 frpc /tmp/frp/myfrpc.ini
add_process 302 frps /tmp/frp/myfrps.ini
TEST_LAUNCH_MODE=immediate
LAUNCH_CALLS=0
expect_check_notify "both services alive" 0
[ "$READLINK_CALLS" -eq 0 ] || fail "FRP process matching invoked unavailable readlink"
clear_processes
mkdir -p "$FRP_PROC_ROOT/401"
printf '/usr/bin/frpc\000-c\000/tmp/frp/other.ini\000' > "$FRP_PROC_ROOT/401/cmdline"
ln -sfn "$FRP_TEST_FRPC" "$FRP_PROC_ROOT/401/exe"
printf 'Uid:\t0\t0\t0\t0\n' > "$FRP_PROC_ROOT/401/status"
frp_test_write_stat 401 frpc 100
LAUNCH_CALLS=0
expect_check_notify "wrong-config process is not alive FRPC" 1
 
# argv[0] can be forged by an unrelated executable; it must not count as FRPC.
clear_processes
mkdir -p "$FRP_PROC_ROOT/402"
printf '/usr/bin/frpc\000-c\000/tmp/frp/myfrpc.ini\000' > "$FRP_PROC_ROOT/402/cmdline"
ln -sfn /bin/sleep "$FRP_PROC_ROOT/402/exe"
printf 'Uid:\t0\t0\t0\t0\n' > "$FRP_PROC_ROOT/402/status"
frp_test_write_stat 402 sleep 100
LAUNCH_CALLS=0
expect_check_notify "argv-matching impostor executable is not FRPC" 1
[ -s "$FRP_PROC_ROOT/402/cmdline" ] || fail "impostor process fixture was unexpectedly removed"

# A matching binary and argv tuple owned by another UID is not an FRP daemon.
# The watchdog must restart the root-owned service without signaling that process.
clear_processes
add_process 403 frpc /tmp/frp/myfrpc.ini 1000
if frp_process_matches 403 frpc; then
	fail "non-root exact-argv process was accepted as FRPC"
else
	match_status=$?
	[ "$match_status" -eq 1 ] || fail "non-root exact-argv process was not a definite identity mismatch"
fi
LAUNCH_CALLS=0
expect_check_notify "non-root exact-argv process is not FRPC" 1
[ -d "$FRP_PROC_ROOT/403" ] || fail "non-root exact-argv process was signalled or altered"

clear_processes
frpc_enable=0
frps_enable=0
LAUNCH_CALLS=0
expect_check_notify "all services disabled" 0
frpc_enable=0
frps_enable=1
add_process 302 frps /tmp/frp/myfrps.ini
LAUNCH_CALLS=0
expect_check_notify "disabled client is not required" 0
frpc_enable=1
frps_enable=1
clear_processes
NETWORK_RESULT=2
LAUNCH_CALLS=0
expect_check_notify "WAN unavailable" 0
NETWORK_RESULT=1
clear_processes
frpc_enable=1
frps_enable=1
NOTIFY_STATUS=73
if check_frp; then
	fail "watchdog ignored PID1 notification failure"
else
	notify_status=$?
fi
[ "$notify_status" -eq 73 ] || fail "watchdog did not preserve PID1 notification status"
NOTIFY_STATUS=0

# Startup accepts a delayed background daemon, but only after bounded polling.
clear_processes
TEST_LAUNCH_MODE=delayed
frpc_enable=1
frps_enable=1
LAUNCH_CALLS=0
WATCHDOG_ADDS=0
SLEEP_CALLS=0
frp_start || fail "delayed daemons did not satisfy readiness"
[ "$SLEEP_CALLS" -eq 2 ] || fail "readiness did not tolerate delayed PID publication"
[ "$WATCHDOG_ADDS" -eq 1 ] || fail "watchdog was not added after delayed readiness"

# The launcher can start one role and then fail while starting the other.
# Roll back any process it created, preserve its original exit status, and
# never enter readiness polling or publish the watchdog.
clear_processes
TEST_LAUNCH_MODE=partial-fail
frpc_enable=1
frps_enable=1
LAUNCH_CALLS=0
WATCHDOG_ADDS=0
SLEEP_CALLS=0
if frp_start; then
	fail "partially failed launch was incorrectly reported as successful"
else
	launch_status=$?
fi
[ "$launch_status" -eq 23 ] || fail "partial launch failure status changed to $launch_status"
frp_service_running frpc && fail "partial launch failure left frpc running"
[ "$SLEEP_CALLS" -eq 0 ] || fail "partial launch failure entered readiness polling"
[ "$WATCHDOG_ADDS" -eq 0 ] || fail "watchdog was published after partial launch failure"
echo "FRP launcher failure rolls back partially started roles and preserves exit status: PASS"

# Partial startup times out, stops the surviving daemon and never publishes watchdog.
clear_processes
TEST_LAUNCH_MODE=partial
frpc_enable=1
frps_enable=1
LAUNCH_CALLS=0
WATCHDOG_ADDS=0
SLEEP_CALLS=0
if frp_start; then fail "partial startup was incorrectly reported as successful"; fi
[ "$SLEEP_CALLS" -eq 4 ] || fail "readiness timeout was not bounded to four retry sleeps"
frp_service_running frpc && fail "partial FRPC daemon was not cleaned up"
[ "$WATCHDOG_ADDS" -eq 0 ] || fail "watchdog was added after failed readiness"

# A broken sleep primitive must abort the bounded readiness wait immediately.
# Preserve its status, roll back the partially launched role and never publish
# watchdog supervision after the wait could not provide its retry interval.
clear_processes
TEST_LAUNCH_MODE=partial
frpc_enable=1
frps_enable=1
LAUNCH_CALLS=0
WATCHDOG_ADDS=0
SLEEP_CALLS=0
TEST_SLEEP_FAIL_AT=1
TEST_SLEEP_FAIL_STATUS=73
if frp_start; then
	fail "readiness sleep failure was reported as a successful launch"
else
	start_wait_status=$?
fi
TEST_SLEEP_FAIL_AT=0
[ "$start_wait_status" -eq "$TEST_SLEEP_FAIL_STATUS" ] ||
	fail "readiness sleep failure status changed to $start_wait_status"
[ "$SLEEP_CALLS" -eq 1 ] || fail "readiness sleep failure caused a busy retry loop"
frp_service_running frpc && fail "readiness sleep failure left the partial FRPC daemon running"
[ "$WATCHDOG_ADDS" -eq 0 ] || fail "watchdog was published after readiness sleep failure"
echo "FRP readiness backoff failure propagates status and cleans partial launch: PASS"

clear_processes
TEST_LAUNCH_MODE=immediate
frpc_enable=1
frps_enable=0
WATCHDOG_ADDS=0
frp_start || fail "client-only readiness failed"
frp_service_running frpc || fail "client-only daemon is absent"
frp_service_running frps && fail "disabled server was unexpectedly started"
clear_processes
frpc_enable=0
frps_enable=1
WATCHDOG_ADDS=0
frp_start || fail "server-only readiness failed"
frp_service_running frps || fail "server-only daemon is absent"
frp_service_running frpc && fail "disabled client was unexpectedly started"

# An unavailable enabled-role executable must be rejected before config publication,
# watchdog removal, or signalling. PID/executable identity remains verifiable even
# when the installed inode loses execute permission.
TEST_PREPARE_STATUS=0
TEST_REQUIRE_OLD_PROCESSES_STOPPED=0
TEST_NVRAM_FAIL_KEY=
for unavailable_role in frpc frps; do
	for unavailable_action in start restart; do
		clear_processes
		add_process 301 frpc /tmp/frp/myfrpc.ini
		add_process 302 frps /tmp/frp/myfrps.ini
		TEST_FRPC_ENABLE=1
		TEST_FRPS_ENABLE=1
		frpc_enable=1
		frps_enable=1
		case "$unavailable_role" in
			frpc) chmod 600 "$FRP_TEST_FRPC" ;;
			frps) chmod 600 "$FRP_TEST_FRPS" ;;
		esac
		PREPARE_CALLS=0
		LAUNCH_CALLS=0
		WATCHDOG_REMOVES=0
		WATCHDOG_ADDS=0
		: > "$ACTION_LOG"
		if [ "$unavailable_action" = "restart" ]; then
			if frp_lifecycle_locked_action restart; then
				chmod 700 "$FRP_TEST_FRPC" "$FRP_TEST_FRPS"
				fail "restart accepted non-executable enabled $unavailable_role"
			else
				unavailable_status=$?
			fi
		else
			if frp_start; then
				chmod 700 "$FRP_TEST_FRPC" "$FRP_TEST_FRPS"
				fail "start accepted non-executable enabled $unavailable_role"
			else
				unavailable_status=$?
			fi
		fi
		chmod 700 "$FRP_TEST_FRPC" "$FRP_TEST_FRPS"
		[ "$unavailable_status" -eq 127 ] ||
			fail "$unavailable_action did not preserve unavailable $unavailable_role status"
		[ "$PREPARE_CALLS" -eq 0 ] && [ "$LAUNCH_CALLS" -eq 0 ] ||
			fail "$unavailable_action reached config publication or launch with unavailable $unavailable_role"
		[ "$WATCHDOG_REMOVES" -eq 0 ] && [ "$WATCHDOG_ADDS" -eq 0 ] ||
			fail "$unavailable_action changed watchdog supervision with unavailable $unavailable_role"
		[ -d "$FRP_PROC_ROOT/301" ] && [ -d "$FRP_PROC_ROOT/302" ] ||
			fail "$unavailable_action stopped a healthy daemon when $unavailable_role was not executable"
		[ ! -s "$ACTION_LOG" ] ||
			fail "$unavailable_action performed teardown/launch actions with unavailable $unavailable_role"
	done
done

# A disabled role may be absent from the firmware image. Its missing execute
# permission must not block the enabled peer from starting or restarting.
for enabled_role in frpc frps; do
	clear_processes
	TEST_FRPC_ENABLE=0
	TEST_FRPS_ENABLE=0
	frpc_enable=0
	frps_enable=0
	case "$enabled_role" in
		frpc)
			TEST_NVRAM_SNAPSHOT='MQ==:MA==:cm9vdA=='
			frpc_enable=1
			add_process 301 frpc /tmp/frp/myfrpc.ini
			chmod 600 "$FRP_TEST_FRPS"
			;;
		frps)
			TEST_NVRAM_SNAPSHOT='MA==:MQ==:cm9vdA=='
			frps_enable=1
			add_process 302 frps /tmp/frp/myfrps.ini
			chmod 600 "$FRP_TEST_FRPC"
			;;
	esac
	PREPARE_CALLS=0
	LAUNCH_CALLS=0
	WATCHDOG_REMOVES=0
	WATCHDOG_ADDS=0
	: > "$ACTION_LOG"
	if frp_lifecycle_locked_action restart; then
		:
	else
		disabled_peer_status=$?
		chmod 700 "$FRP_TEST_FRPC" "$FRP_TEST_FRPS"
		fail "disabled non-executable peer blocked $enabled_role restart (status=$disabled_peer_status)"
	fi
	chmod 700 "$FRP_TEST_FRPC" "$FRP_TEST_FRPS"
	[ "$PREPARE_CALLS" -eq 1 ] && [ "$LAUNCH_CALLS" -eq 1 ] ||
		fail "enabled $enabled_role did not complete exactly one prepare/launch with disabled peer unavailable"
	[ "$WATCHDOG_REMOVES" -eq 1 ] && [ "$WATCHDOG_ADDS" -eq 1 ] ||
		fail "enabled $enabled_role restart did not replace watchdog exactly once"
	case "$enabled_role" in
		frpc)
			frp_service_running frpc || fail "FRPC did not restart when disabled FRPS binary was unavailable"
			if frp_service_running frps; then fail "disabled FRPS was unexpectedly launched"; else disabled_state=$?; fi
			[ "$disabled_state" -eq 1 ] || fail "disabled FRPS inventory was not confirmed absent"
			;;
		frps)
			frp_service_running frps || fail "FRPS did not restart when disabled FRPC binary was unavailable"
			if frp_service_running frpc; then fail "disabled FRPC was unexpectedly launched"; else disabled_state=$?; fi
			[ "$disabled_state" -eq 1 ] || fail "disabled FRPC inventory was not confirmed absent"
			;;
	esac
done
echo "FRP enabled-role executable preflight preserves live daemons and ignores disabled peers: PASS"

# Restore the full-role NVRAM snapshot for the existing restart regression below.
TEST_NVRAM_SNAPSHOT='MQ==:MQ==:cm9vdA=='
frpc_enable=1
frps_enable=1

# Restart must finish config/NVRAM/filesystem preflight before watchdog or daemon teardown.
clear_processes
add_process 301 frpc /tmp/frp/myfrpc.ini
add_process 302 frps /tmp/frp/myfrps.ini
frpc_enable=1
frps_enable=1
TEST_LAUNCH_MODE=immediate
TEST_PREPARE_STATUS=73
TEST_REQUIRE_OLD_PROCESSES_STOPPED=0
PREPARE_CALLS=0
LAUNCH_CALLS=0
WATCHDOG_CHECKS=0
WATCHDOG_REMOVES=0
WATCHDOG_ADDS=0
: > "$ACTION_LOG"
if frp_lifecycle_locked_action restart; then
	fail "restart ignored a failed config preflight"
else
	restart_status=$?
fi
[ "$restart_status" -eq 73 ] || fail "restart did not preserve the config preflight status"
[ "$PREPARE_CALLS" -eq 1 ] && [ "$LAUNCH_CALLS" -eq 0 ] || fail "restart launched without a successful preflight"
[ "$WATCHDOG_CHECKS" -eq 1 ] && [ "$WATCHDOG_REMOVES" -eq 0 ] && [ "$WATCHDOG_ADDS" -eq 0 ] || fail "failed restart preflight changed watchdog supervision"
[ -d "$FRP_PROC_ROOT/301" ] && [ -d "$FRP_PROC_ROOT/302" ] || fail "failed restart preflight stopped a healthy FRP role"
[ "$(cat "$ACTION_LOG")" = "$(printf 'watchdog-check\nprepare')" ] || fail "config publication did not follow the successful watchdog preflight"

# Check watchdog account, existing target and the actual private staging write
# before a restart removes supervision or stops either healthy daemon.
TEST_PREPARE_STATUS=0
WATCHDOG_CHECK_STATUS=73
clear_processes
add_process 301 frpc /tmp/frp/myfrpc.ini
add_process 302 frps /tmp/frp/myfrps.ini
PREPARE_CALLS=0
LAUNCH_CALLS=0
WATCHDOG_CHECKS=0
WATCHDOG_REMOVES=0
WATCHDOG_ADDS=0
: > "$ACTION_LOG"
if frp_lifecycle_locked_action restart; then
	fail "restart ignored a failed watchdog crontab preflight"
else
	restart_status=$?
fi
[ "$restart_status" -eq 73 ] || fail "restart changed watchdog preflight status"
[ "$PREPARE_CALLS" -eq 0 ] && [ "$LAUNCH_CALLS" -eq 0 ] ||
	fail "restart published config or reached launch after watchdog preflight failure"
[ "$WATCHDOG_CHECKS" -eq 1 ] && [ "$WATCHDOG_REMOVES" -eq 0 ] &&
	[ "$WATCHDOG_ADDS" -eq 0 ] ||
	fail "restart mutated watchdog supervision after failed preflight"
[ -d "$FRP_PROC_ROOT/301" ] && [ -d "$FRP_PROC_ROOT/302" ] ||
	fail "restart stopped healthy roles after watchdog preflight failure"
[ "$(cat "$ACTION_LOG")" = "watchdog-check" ] ||
	fail "restart published config before completing watchdog preflight"

WATCHDOG_CHECK_STATUS=0
TEST_PREPARE_STATUS=0
TEST_REQUIRE_OLD_PROCESSES_STOPPED=1
PREPARE_CALLS=0
LAUNCH_CALLS=0
WATCHDOG_REMOVES=0
WATCHDOG_ADDS=0
WATCHDOG_CHECKS=0
: > "$ACTION_LOG"
frp_lifecycle_locked_action restart || fail "restart with valid preflight did not complete"
[ "$PREPARE_CALLS" -eq 1 ] && [ "$LAUNCH_CALLS" -eq 1 ] || fail "valid restart did not use exactly one prepare and launch phase"
[ "$WATCHDOG_CHECKS" -eq 1 ] && [ "$WATCHDOG_REMOVES" -eq 1 ] &&
	[ "$WATCHDOG_ADDS" -eq 1 ] || fail "valid restart did not preflight and replace watchdog supervision once"
frp_service_running frpc || fail "valid restart did not relaunch FRPC"
frp_service_running frps || fail "valid restart did not relaunch FRPS"
[ "$(sed -n '1p' "$ACTION_LOG")" = watchdog-check ] || fail "restart did not validate watchdog before config publication"
[ "$(sed -n '2p' "$ACTION_LOG")" = prepare ] || fail "restart did not publish config after watchdog preflight"
	awk '$0 == "watchdog-check" { checked = NR } $0 == "prepare" { prepared = NR } $0 == "watchdog-remove" { removed = NR } $0 == "launch" { launched = NR } END { exit !(checked && prepared && removed && launched && checked < prepared && prepared < removed && removed < launched) }' "$ACTION_LOG" || fail "restart lifecycle phases ran out of preflight/teardown order"
	awk '$0 ~ /^-TERM:/ { stopped = NR } $0 == "launch" { launched = NR } END { exit !(stopped && launched && stopped < launched) }' "$ACTION_LOG" || fail "restart launched before stopping old daemons"
grep -Eq '^-TERM:' "$ACTION_LOG" || fail "restart launch occurred without stopping old daemon generations"

# A full stop must not be blocked by unreadable enable selectors.
# fail when the crontab username is unavailable, but exact owned daemon cleanup
# must still complete in that case.
for key in frpc_enable frps_enable; do
	clear_processes
	add_process 301 frpc /tmp/frp/myfrpc.ini
	add_process 302 frps /tmp/frp/myfrps.ini
	TEST_NVRAM_FAIL_KEY="$key"
	: > "$TEST_NVRAM_READ_LOG"
	: > "$ACTION_LOG"
	WATCHDOG_REMOVES=0
	frp_lifecycle_locked_action stop || fail "full stop was blocked by unreadable $key"
	[ ! -d "$FRP_PROC_ROOT/301" ] && [ ! -d "$FRP_PROC_ROOT/302" ] ||
		fail "full stop left owned daemons running after unreadable $key"
	[ "$(cat "$TEST_NVRAM_READ_LOG")" = http_username ] ||
		fail "full stop read role selectors despite not needing them"
	[ "$WATCHDOG_REMOVES" -eq 1 ] || fail "full stop skipped watchdog cleanup with readable username"
	grep -Eq '^-TERM:(301|302)$' "$ACTION_LOG" ||
		fail "full stop did not signal the exact owned daemon generation"
done

clear_processes
add_process 301 frpc /tmp/frp/myfrpc.ini
add_process 302 frps /tmp/frp/myfrps.ini
TEST_NVRAM_FAIL_KEY=http_username
: > "$TEST_NVRAM_READ_LOG"
: > "$ACTION_LOG"
WATCHDOG_REMOVES=0
if frp_lifecycle_locked_action stop; then
	fail "full stop hid the failed watchdog-account lookup"
else
	stop_status=$?
fi
[ "$stop_status" -eq 1 ] || fail "full stop changed the partial-cleanup status"
[ ! -d "$FRP_PROC_ROOT/301" ] && [ ! -d "$FRP_PROC_ROOT/302" ] ||
	fail "unreadable crontab username prevented exact daemon cleanup"
[ "$WATCHDOG_REMOVES" -eq 1 ] || fail "failed username read did not report the watchdog removal attempt"
grep -Eq '^-TERM:(301|302)$' "$ACTION_LOG" ||
	fail "unreadable username prevented daemon stop"

TEST_NVRAM_FAIL_KEY=
echo "FRP explicit stop cleans owned daemons despite unreadable NVRAM selectors: PASS"
echo "FRP restart preflight preserves healthy daemons on config and watchdog failures: PASS"
echo "FRP watchdog detects missing roles and queues one PID1 notification: PASS"
echo "FRP asynchronous daemon startup uses bounded readiness and fail-closed cleanup: PASS"
