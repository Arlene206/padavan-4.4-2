#!/bin/sh
set -eu

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
SOURCE="$SCRIPT_DIR/../aliddns.sh"
TEST_DIR=$(mktemp -d "/tmp/aliddns-lifecycle.XXXXXX")
FUNCTIONS="$TEST_DIR/functions.sh"
ACTION_OUTPUT="$TEST_DIR/action.out"
LOCK_DIR="$TEST_DIR/lockdir"
LOCK_FILE="$LOCK_DIR/lifecycle.lock"
READY="$TEST_DIR/holder.ready"
HOLDER_PID=""

cleanup() {
	if [ -n "$HOLDER_PID" ]; then
		kill "$HOLDER_PID" 2>/dev/null || :
		wait "$HOLDER_PID" 2>/dev/null || :
	fi
	rm -rf "$TEST_DIR"
}
trap cleanup EXIT
trap 'exit 1' HUP INT TERM

: > "$FUNCTIONS"
extract_function() {
	awk -v signature="$1" '
		$0 == signature { capture = 1 }
		capture { print }
		capture && $0 == "}" { exit }
	' "$SOURCE" >> "$FUNCTIONS"
}
extract_function "aliddns_interval_normalize() {"
extract_function "aliddns_retry_count_normalize() {"
extract_function "aliddns_action_requires_config() {"
extract_function "aliddns_nvram_read_checked() {"
extract_function "aliddns_enable_initialize() {"
extract_function "aliddns_nvram_write_checked() {"
extract_function "aliddns_restart_lock_write() {"
extract_function "aliddns_restart_lock_read() {"
extract_function "aliddns_restart_lock_remove() {"
extract_function "aliddns_restart () {"
extract_function "aliddns_get_status () {"
extract_function "aliddns_persist_config_fingerprint() {"
extract_function "aliddns_restart_cancel_requested() {"
extract_function "aliddns_lifecycle_lock_path() {"
extract_function "aliddns_lifecycle_lock_prepare() {"
extract_function "aliddns_lifecycle_lock_execute() {"
extract_function "aliddns_lifecycle_control_start() {"
extract_function "aliddns_start_keeper() {"
extract_function "aliddns_check () {"
extract_function "aliddns_keep () {"
extract_function "arDdnsUpdate() {"
extract_function "aliddns_lifecycle_locked_action() {"
extract_function "aliddns_lifecycle_lock_run() {"
extract_function "aliddns_keeper_read_start_time() {"
extract_function "aliddns_keeper_nonmatch_status() {"
extract_function "aliddns_keeper_pid_matches() {"
extract_function "aliddns_keeper_group_isolated() {"
extract_function "aliddns_keeper_group_members_snapshot() {"
extract_function "aliddns_keeper_group_has_original_member() {"
extract_function "aliddns_keeper_stop_refresh_pending() {"
extract_function "aliddns_keeper_stop_signal_pending() {"
extract_function "aliddns_keeper_collect_matches() {"
extract_function "aliddns_find_keeper_pids() {"
extract_function "aliddns_stop_keeper() {"
extract_function "aliddns_close () {"
. "$FUNCTIONS"

# A failed provider-query backoff must stop retries instead of immediately
# issuing another request and bypassing the intended rate-limit interval.
(
	UPDATE_QUERY_LOG="$TEST_DIR/update-retry-query.log"
	UPDATE_FAILURE_LOG="$TEST_DIR/update-retry-failure.log"
	: > "$UPDATE_QUERY_LOG"
	: > "$UPDATE_FAILURE_LOG"
	UPDATE_SLEEP_CALLS=0
	query_recordid() {
		printf 'query\n' >> "$UPDATE_QUERY_LOG"
		printf '%s\n' '{"Code":"InvalidAccessKeyId"}'
		return 0
	}
	aliddns_response_ok() { return 1; }
	aliddns_ipv4_valid() { return 0; }
	aliddns_update_failed() {
		printf 'failed\n' >> "$UPDATE_FAILURE_LOG"
		return 1
	}
	logger() { :; }
	sleep() {
		UPDATE_SLEEP_CALLS=$((UPDATE_SLEEP_CALLS + 1))
		return 73
	}
	IPv6=0
	hostIP=203.0.113.7
	update_status=0
	if arDdnsUpdate; then
		echo "AliDDNS query retry continued after backoff sleep failed" >&2
		exit 1
	else
		update_status=$?
	fi
	[ "$update_status" -eq 73 ] || {
		echo "AliDDNS retry sleep failure status changed to $update_status" >&2
		exit 1
	}
	[ "$(wc -l < "$UPDATE_QUERY_LOG" | tr -d ' ')" -eq 1 ] || {
		echo "AliDDNS issued another provider query after retry backoff failed" >&2
		exit 1
	}
	[ "$UPDATE_SLEEP_CALLS" -eq 1 ] || {
		echo "AliDDNS retried after a failed retry backoff sleep" >&2
		exit 1
	}
	[ "$(wc -l < "$UPDATE_FAILURE_LOG" | tr -d ' ')" -eq 1 ] || {
		echo "AliDDNS retry sleep failure did not persist the ordinary update-failure state" >&2
		exit 1
	}
)
echo "AliDDNS query retry backoff failure aborts before another provider request: PASS"

# A numeric zero is not a Linux process start_time generation. The keeper
# identity reader must preserve UNKNOWN so this record cannot reach signal gates.
ALIDDNS_ZERO_PROC_ROOT="$TEST_DIR/proc-zero-start"
mkdir -p "$ALIDDNS_ZERO_PROC_ROOT/432"
printf '%s\n' '432 (aliddns keeper) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 0' \
  > "$ALIDDNS_ZERO_PROC_ROOT/432/stat"
if aliddns_keeper_read_start_time 432 "$ALIDDNS_ZERO_PROC_ROOT" >/dev/null 2>&1; then
	echo "AliDDNS accepted a zero process start_time generation" >&2
	exit 1
else
	zero_start_status=$?
fi
[ "$zero_start_status" -eq 2 ] || {
	echo "AliDDNS zero process start_time returned $zero_start_status instead of UNKNOWN" >&2
	exit 1
}
echo "AliDDNS zero process start_time fails closed: PASS"

expect_interval() {
	interval_input="$1"
	interval_expected="$2"
	interval_actual=$(aliddns_interval_normalize "$interval_input") || {
		echo "interval normalizer failed for input: $interval_input" >&2
		exit 1
	}
	[ "$interval_actual" = "$interval_expected" ] || {
		echo "interval normalizer returned '$interval_actual' for '$interval_input', expected '$interval_expected'" >&2
		exit 1
	}
}
expect_interval "" 600
expect_interval 600 600
expect_interval 1 1
expect_interval 0 1
expect_interval 00000 1
expect_interval 00010 10
expect_interval 99999 99999
expect_interval 100000 600
expect_interval "1 2" 600
expect_interval "10seconds" 600
expect_interval "12;touch /tmp/aliddns-interval-injected" 600
expect_interval -1 600
expect_interval 1.5 600
echo "AliDDNS polling interval rejects invalid/zero values and bounds normalization: PASS"

# Checked reads distinguish an absent/default key from a transient NVRAM failure.
NVRAM_ENABLE_VALUE=1
NVRAM_READ_FAIL_KEY=
NVRAM_READ_STATUS=61
NVRAM_SET_STATUS=0
NVRAM_STATUS_VALUE=stored-fingerprint
NVRAM_RENUM_VALUE=1
NVRAM_STATUS_SET_STATUS=0
NVRAM_STATUS_WRITES="$TEST_DIR/nvram-status-writes"
: > "$NVRAM_STATUS_WRITES"
NVRAM_RENUM_WRITES="$TEST_DIR/nvram-renum-writes"
: > "$NVRAM_RENUM_WRITES"
NVRAM_RENUM_WRITE_STATUS=0
NVRAM_STATUS_WRITE_STATUS=0
NVRAM_WRITES="$TEST_DIR/nvram-writes"
NVRAM_HOSTNAME_WRITES="$TEST_DIR/nvram-hostname-writes"
NVRAM_HOSTNAME_WRITE_STATUS=0
NVRAM_LOG="$TEST_DIR/nvram-read.log"
: > "$NVRAM_WRITES"
: > "$NVRAM_HOSTNAME_WRITES"
: > "$NVRAM_LOG"
NVRAM_CALL_COUNT=0
nvram() {
	NVRAM_CALL_COUNT=$((NVRAM_CALL_COUNT + 1))
	case "${1:-} ${2:-}" in
		"get_checked aliddns_enable")
			[ "$NVRAM_READ_FAIL_KEY" != aliddns_enable ] || return "$NVRAM_READ_STATUS"
			printf '%s\n' "$NVRAM_ENABLE_VALUE"
			;;
		"get_checked aliddns_interval")
			[ "$NVRAM_READ_FAIL_KEY" != aliddns_interval ] || return "$NVRAM_READ_STATUS"
			printf '%s\n' "300"
			;;
		"get_checked aliddns_renum")
			[ "$NVRAM_READ_FAIL_KEY" != aliddns_renum ] || return "$NVRAM_READ_STATUS"
			printf '%s\n' "$NVRAM_RENUM_VALUE"
			;;
		"get_checked aliddns_status")
			[ "$NVRAM_READ_FAIL_KEY" != aliddns_status ] || return "$NVRAM_READ_STATUS"
			printf '%s\n' "$NVRAM_STATUS_VALUE"
			;;
		"set aliddns_renum="*)
			printf '%s\n' "$*" >> "$NVRAM_RENUM_WRITES"
			return "$NVRAM_RENUM_WRITE_STATUS"
			;;
		"set aliddns_status=0")
			printf '%s\n' "$*" >> "$NVRAM_STATUS_WRITES"
			return "$NVRAM_STATUS_WRITE_STATUS"
			;;
		"set aliddns_status=fixture-fingerprint")
			printf '%s\n' "$*" >> "$NVRAM_STATUS_WRITES"
			if [ -n "${CHECK_EVENT_LOG:-}" ]; then
				printf 'nvram\n' >> "$CHECK_EVENT_LOG"
			fi
			[ "$NVRAM_STATUS_SET_STATUS" -eq 0 ] || return "$NVRAM_STATUS_SET_STATUS"
			NVRAM_STATUS_VALUE=fixture-fingerprint
			;;
		"set aliddns_enable=0")
			printf '%s\n' "$*" >> "$NVRAM_WRITES"
			[ "$NVRAM_SET_STATUS" -eq 0 ] || return "$NVRAM_SET_STATUS"
			NVRAM_ENABLE_VALUE=0
			;;
		"set aliddns_name=www"|"set aliddns_name2=www"|"set aliddns_name6=www")
			printf '%s\n' "$*" >> "$NVRAM_HOSTNAME_WRITES"
			return "$NVRAM_HOSTNAME_WRITE_STATUS"
			;;
		*) return 2 ;;
	esac
}
logger() { printf '%s\n' "$*" >> "$NVRAM_LOG"; }

# The default hostname remains usable for this invocation even if its best-effort
# NVRAM persistence fails; the checked writer must still log every failed key.
NVRAM_HOSTNAME_WRITE_STATUS=0
for hostname_key in aliddns_name aliddns_name2 aliddns_name6; do
	aliddns_nvram_write_checked "$hostname_key" www || {
		echo "AliDDNS could not persist successful hostname default: $hostname_key" >&2
		exit 1
	}
done
[ "$(wc -l < "$NVRAM_HOSTNAME_WRITES" | tr -d ' ')" -eq 3 ] || {
	echo "AliDDNS successful hostname defaults were not each persisted once" >&2
	exit 1
}
NVRAM_HOSTNAME_WRITE_STATUS=65
aliddns_name=www
aliddns_nvram_write_checked aliddns_name www || :
[ "$aliddns_name" = www ] || {
	echo "failed hostname persistence erased the in-memory www default" >&2
	exit 1
}
for hostname_key in aliddns_name2 aliddns_name6; do
	if aliddns_nvram_write_checked "$hostname_key" www; then
		echo "AliDDNS accepted failed hostname persistence: $hostname_key" >&2
		exit 1
	else
		hostname_status=$?
	fi
	[ "$hostname_status" -eq 65 ] || {
		echo "hostname write status changed for $hostname_key: $hostname_status" >&2
		exit 1
	}
done
[ "$(wc -l < "$NVRAM_HOSTNAME_WRITES" | tr -d ' ')" -eq 6 ] || {
	echo "AliDDNS did not attempt all hostname persistence writes" >&2
	exit 1
}
for hostname_key in aliddns_name aliddns_name2 aliddns_name6; do
	grep -Fq "NVRAM write failed for $hostname_key" "$NVRAM_LOG" || {
		echo "failed hostname persistence was not logged: $hostname_key" >&2
		exit 1
	}
done
echo "AliDDNS hostname defaults remain usable when NVRAM persistence fails: PASS"
NVRAM_HOSTNAME_WRITE_STATUS=0

expect_retry_count() {
	retry_input="$1"
	retry_expected="$2"
	retry_actual=$(aliddns_retry_count_normalize "$retry_input") || {
		echo "retry normalizer failed for input: $retry_input" >&2
		exit 1
	}
	[ "$retry_actual" = "$retry_expected" ] || {
		echo "retry normalizer returned '$retry_actual' for '$retry_input', expected '$retry_expected'" >&2
		exit 1
	}
}
expect_retry_count "" 0
expect_retry_count 0 0
expect_retry_count 1 1
expect_retry_count 2 2
expect_retry_count 3 2
expect_retry_count 999999999999999999999999 2
expect_retry_count -1 2
expect_retry_count "1 2" 2
expect_retry_count "2;touch $TEST_DIR/retry-injected" 2
[ ! -e "$TEST_DIR/retry-injected" ] || { echo "retry counter evaluation executed injected text" >&2; exit 1; }
echo "AliDDNS retry counter rejects corrupt NVRAM and clamps to bounded cooldown: PASS"

# Every production failure path must enter the explicit bounded retry mode.
# Calling aliddns_restart without "x" skips the counter and 19-minute cooldown.
RESTART_DISPATCH_LOG="$TEST_DIR/restart-dispatch.log"
if ! (
	aliddns_get_status() { needed_restart=0; aliddns_enable=1; }
	aliddns_find_keeper_pids() { ALIDDNS_KEEPER_PIDS=; }
	aliddns_restart() {
		[ "$#" -eq 1 ] && [ "$1" = "x" ] || return 81
		printf '%s\n' "$1" > "$RESTART_DISPATCH_LOG"
	}
	aliddns_check
); then
	echo "AliDDNS missing-keeper retry dispatch failed" >&2
	exit 1
fi
[ "$(cat "$RESTART_DISPATCH_LOG")" = "x" ] || {
	echo "AliDDNS missing keeper bypassed bounded retry mode" >&2
	exit 1
}
echo "AliDDNS missing keeper dispatches bounded retry/cooldown: PASS"

KEEPER_RESTART_DISPATCH_LOG="$TEST_DIR/keeper-restart-dispatch.log"
if ! (
	aliddns_start() { :; }
	logger() { :; }
	sleep() { :; }
	which() { return 1; }
	aliddns_restart() {
		[ "$#" -eq 1 ] && [ "$1" = "x" ] || exit 82
		printf '%s\n' "$1" > "$KEEPER_RESTART_DISPATCH_LOG"
		exit 0
	}
	aliddns_interval=1
	aliddns_keep
); then
	echo "AliDDNS missing-curl retry dispatch failed" >&2
	exit 1
fi
[ "$(cat "$KEEPER_RESTART_DISPATCH_LOG")" = "x" ] || {
	echo "AliDDNS missing curl bypassed bounded retry mode" >&2
	exit 1
}
echo "AliDDNS missing curl dispatches bounded retry/cooldown: PASS"

# STOP must remain available when enable/configuration reads fail. STATUS
# remains read-only; start-like operations still require checked bootstrap.
NVRAM_READ_FAIL_KEY=aliddns_enable
NVRAM_READ_STATUS=61
NVRAM_CALL_COUNT=0
for config_free_action in stop status; do
	if aliddns_action_requires_config "$config_free_action"; then
		aliddns_enable_initialize || :
	fi
done
[ "$NVRAM_CALL_COUNT" -eq 0 ] || {
	echo "AliDDNS stop/status attempted NVRAM bootstrap" >&2
	exit 1
}
for config_required_action in start restart check keep unexpected; do
	aliddns_action_requires_config "$config_required_action" || {
		echo "AliDDNS $config_required_action incorrectly bypassed configuration bootstrap" >&2
		exit 1
	}
done
echo "AliDDNS stop/status bypass configuration NVRAM bootstrap: PASS"

# A transient read failure must never be mistaken for an uninitialized key.
aliddns_enable=1
NVRAM_READ_FAIL_KEY=aliddns_enable
if aliddns_enable_initialize; then
	echo "AliDDNS enable initialization accepted a failed NVRAM read" >&2
	exit 1
else
	nvram_status=$?
fi
[ "$nvram_status" -eq 61 ] || { echo "enable read status changed to $nvram_status" >&2; exit 1; }
[ "$aliddns_enable" = "1" ] || { echo "failed enable read overwrote the active setting" >&2; exit 1; }
[ ! -s "$NVRAM_WRITES" ] || { echo "failed enable read persisted a false disabled value" >&2; exit 1; }
grep -Fq 'NVRAM read failed for aliddns_enable' "$NVRAM_LOG" || { echo "enable read error was not logged" >&2; exit 1; }

# Only the documented binary values are valid. A corrupt non-empty value
# must not fall through to the enabled path or be treated as disabled.
NVRAM_READ_FAIL_KEY=
NVRAM_SET_STATUS=0
for invalid_enable in unexpected -1 2 '0;reboot'; do
	NVRAM_ENABLE_VALUE=$invalid_enable
	: > "$NVRAM_WRITES"
	aliddns_enable=1
	if aliddns_enable_initialize; then
		echo "AliDDNS accepted invalid enable selector '$invalid_enable'" >&2
		exit 1
	else
		nvram_status=$?
	fi
	[ "$nvram_status" -eq 22 ] || {
		echo "invalid enable selector '$invalid_enable' returned $nvram_status instead of EINVAL" >&2
		exit 1
	}
	[ "$aliddns_enable" = "1" ] || {
		echo "invalid enable selector '$invalid_enable' overwrote the active in-memory state" >&2
		exit 1
	}
	[ ! -s "$NVRAM_WRITES" ] || {
		echo "invalid enable selector '$invalid_enable' caused an NVRAM write" >&2
		exit 1
	}
done
grep -Fq 'invalid aliddns_enable selector; refusing to change keeper state' "$NVRAM_LOG" || {
	echo "invalid enable selector was not logged" >&2; exit 1;
}
echo "AliDDNS invalid enable selector preserves the current service state: PASS"

# A missing key (successful empty read) still receives the legacy default.
NVRAM_READ_FAIL_KEY=
NVRAM_ENABLE_VALUE=
aliddns_enable=1
aliddns_enable_initialize || { echo "missing enable key did not initialize safely" >&2; exit 1; }
[ "$aliddns_enable" = "0" ] || { echo "missing enable key did not default to disabled" >&2; exit 1; }
[ "$(cat "$NVRAM_WRITES")" = "set aliddns_enable=0" ] || { echo "missing enable key was not persisted exactly once" >&2; exit 1; }

# Failure to persist that default is itself fatal; do not publish a default in memory.
: > "$NVRAM_WRITES"
NVRAM_ENABLE_VALUE=
NVRAM_SET_STATUS=62
aliddns_enable=1
if aliddns_enable_initialize; then
	echo "AliDDNS accepted a failed default write" >&2
	exit 1
else
	nvram_status=$?
fi
[ "$nvram_status" -eq 62 ] || { echo "default-write status changed to $nvram_status" >&2; exit 1; }
[ "$aliddns_enable" = "1" ] || { echo "failed default write changed active enable state" >&2; exit 1; }

# An interval read error must fail before the caller normalizes it to 600
# and writes that fallback over a previously configured interval.
NVRAM_READ_FAIL_KEY=aliddns_interval
NVRAM_READ_STATUS=63
if aliddns_nvram_read_checked aliddns_interval; then
	echo "AliDDNS accepted a failed interval read" >&2
	exit 1
else
	nvram_status=$?
fi
[ "$nvram_status" -eq 63 ] || { echo "interval read status changed to $nvram_status" >&2; exit 1; }
[ "$(wc -l < "$NVRAM_WRITES" | tr -d ' ')" -eq 1 ] || { echo "interval read failure caused another NVRAM write" >&2; exit 1; }
echo "AliDDNS enable and interval NVRAM read failures do not overwrite configured values: PASS"

aliddns_config_fingerprint() { printf '%s\n' "fixture-fingerprint"; }

# Unknown persisted fingerprint state must not be mistaken for a first boot.
NVRAM_READ_FAIL_KEY=aliddns_status
NVRAM_READ_STATUS=64
NVRAM_STATUS_VALUE=stored-fingerprint
NVRAM_STATUS_SET_STATUS=0
: > "$NVRAM_STATUS_WRITES"
needed_restart=7
if aliddns_get_status; then
	echo "AliDDNS accepted a failed fingerprint NVRAM read" >&2
	exit 1
else
	nvram_status=$?
fi
[ "$nvram_status" -eq 64 ] || { echo "fingerprint read error status changed to $nvram_status" >&2; exit 1; }
[ "$needed_restart" = "7" ] || { echo "fingerprint read error changed the restart decision" >&2; exit 1; }
[ ! -s "$NVRAM_STATUS_WRITES" ] || { echo "fingerprint read error overwrote persisted state" >&2; exit 1; }

# Fingerprint comparison is read-only. Persistence is separate so a failed
# close cannot make an unapplied configuration look committed.
NVRAM_READ_FAIL_KEY=
NVRAM_STATUS_SET_STATUS=65
NVRAM_STATUS_VALUE=stored-fingerprint
needed_restart=7
aliddns_get_status || { echo "fingerprint comparison failed before persistence" >&2; exit 1; }
[ "$needed_restart" = "1" ] || { echo "changed fingerprint was not reported" >&2; exit 1; }
[ ! -s "$NVRAM_STATUS_WRITES" ] || { echo "fingerprint comparison wrote NVRAM before close" >&2; exit 1; }
if aliddns_persist_config_fingerprint; then
	echo "AliDDNS accepted a failed fingerprint NVRAM write" >&2
	exit 1
else
	nvram_status=$?
fi
[ "$nvram_status" -eq 65 ] || { echo "fingerprint persistence error changed to $nvram_status" >&2; exit 1; }
[ "$needed_restart" = "1" ] || { echo "failed fingerprint persistence cleared the restart decision" >&2; exit 1; }
[ "$(cat "$NVRAM_STATUS_WRITES")" = "set aliddns_status=fixture-fingerprint" ] || { echo "failed fingerprint write was not recorded exactly once" >&2; exit 1; }

# Matching fingerprints are a no-op; changed fingerprints are persisted only
# by the explicit helper after the caller has passed its close gate.
: > "$NVRAM_STATUS_WRITES"
NVRAM_STATUS_SET_STATUS=0
NVRAM_STATUS_VALUE=fixture-fingerprint
aliddns_get_status || { echo "matching fingerprint read failed" >&2; exit 1; }
[ "$needed_restart" = "0" ] || { echo "matching fingerprint requested a restart" >&2; exit 1; }
aliddns_persist_config_fingerprint || { echo "matching fingerprint no-op persistence failed" >&2; exit 1; }
[ ! -s "$NVRAM_STATUS_WRITES" ] || { echo "matching fingerprint performed an unnecessary NVRAM write" >&2; exit 1; }
NVRAM_STATUS_VALUE=stored-fingerprint
aliddns_get_status || { echo "changed fingerprint was not handled" >&2; exit 1; }
[ "$needed_restart" = "1" ] || { echo "changed fingerprint did not request a restart" >&2; exit 1; }
[ ! -s "$NVRAM_STATUS_WRITES" ] || { echo "changed fingerprint wrote NVRAM before close" >&2; exit 1; }
aliddns_persist_config_fingerprint || { echo "successful fingerprint persistence failed" >&2; exit 1; }
[ "$(cat "$NVRAM_STATUS_WRITES")" = "set aliddns_status=fixture-fingerprint" ] || { echo "fingerprint update was not persisted exactly once" >&2; exit 1; }
[ "$NVRAM_STATUS_VALUE" = "fixture-fingerprint" ] || { echo "successful persistence did not update stored fixture" >&2; exit 1; }
echo "AliDDNS fingerprint comparison and post-close persistence preserve last-known state: PASS"

(
# Lifecycle must preserve read/close/write status, leave the old fingerprint
# on failed close, and retry the same configuration on the next check.
CHECK_EVENT_LOG="$TEST_DIR/fingerprint-check-events"
: > "$CHECK_EVENT_LOG"
: > "$NVRAM_STATUS_WRITES"
NVRAM_STATUS_VALUE=stored-fingerprint
NVRAM_STATUS_SET_STATUS=0
NVRAM_READ_FAIL_KEY=aliddns_status
CHECK_CLOSE_STATUS=0
aliddns_enable=1
aliddns_close() {
	printf 'close\n' >> "$CHECK_EVENT_LOG"
	return "$CHECK_CLOSE_STATUS"
}
aliddns_start_keeper() {
	printf 'start\n' >> "$CHECK_EVENT_LOG"
	return 74
}
aliddns_find_keeper_pids() { ALIDDNS_KEEPER_PIDS=; return 0; }
aliddns_restart() { printf 'unexpected-restart\n' >> "$CHECK_EVENT_LOG"; return 75; }
check_status=0
aliddns_check || check_status=$?
[ "$check_status" -eq 64 ] && [ ! -s "$CHECK_EVENT_LOG" ] || {
	echo "lifecycle check masked fingerprint read failure or closed before reading" >&2; exit 1;
}

NVRAM_READ_FAIL_KEY=
CHECK_CLOSE_STATUS=73
check_status=0
aliddns_check || check_status=$?
[ "$check_status" -eq 73 ] || { echo "lifecycle check masked close failure: $check_status" >&2; exit 1; }
[ ! -s "$NVRAM_STATUS_WRITES" ] || { echo "failed close advanced the stored fingerprint" >&2; exit 1; }
[ "$(cat "$CHECK_EVENT_LOG")" = "close" ] || { echo "failed close dispatched another lifecycle action" >&2; exit 1; }

: > "$CHECK_EVENT_LOG"
CHECK_CLOSE_STATUS=0
NVRAM_STATUS_SET_STATUS=65
check_status=0
aliddns_check || check_status=$?
[ "$check_status" -eq 65 ] || { echo "lifecycle check masked fingerprint write failure: $check_status" >&2; exit 1; }
[ "$(cat "$CHECK_EVENT_LOG")" = "$(printf 'close\nnvram')" ] || {
	echo "fingerprint write did not follow close or start ran after failed persistence" >&2; exit 1;
}
[ "$NVRAM_STATUS_VALUE" = "stored-fingerprint" ] || { echo "failed write changed stored fingerprint fixture" >&2; exit 1; }

: > "$CHECK_EVENT_LOG"
NVRAM_STATUS_SET_STATUS=0
check_status=0
aliddns_check || check_status=$?
[ "$check_status" -eq 74 ] || { echo "lifecycle check hid simulated start status: $check_status" >&2; exit 1; }
[ "$(cat "$CHECK_EVENT_LOG")" = "$(printf 'close\nnvram\nstart')" ] || {
	echo "retry did not preserve close -> fingerprint write -> start ordering" >&2; exit 1;
}
[ "$NVRAM_STATUS_VALUE" = "fixture-fingerprint" ] || { echo "retry did not commit the fingerprint" >&2; exit 1; }
echo "AliDDNS failed close/write remains retryable and lifecycle order is close -> write -> start: PASS"
)


# A failed retry-counter read is not interpreted as a request to cancel the cooldown.
NVRAM_READ_FAIL_KEY=aliddns_renum
NVRAM_READ_STATUS=66
if aliddns_restart_cancel_requested; then
	echo "AliDDNS accepted a failed retry-cancellation read" >&2
	exit 1
else
	nvram_status=$?
fi
[ "$nvram_status" -eq 66 ] || { echo "retry-cancellation read status changed to $nvram_status" >&2; exit 1; }
NVRAM_READ_FAIL_KEY=
NVRAM_RENUM_VALUE=0
aliddns_restart_cancel_requested || { echo "zero retry counter did not request cancellation" >&2; exit 1; }
NVRAM_RENUM_VALUE=1
if aliddns_restart_cancel_requested; then
	echo "nonzero retry counter incorrectly requested cancellation" >&2
	exit 1
else
	nvram_status=$?
fi
[ "$nvram_status" -eq 1 ] || { echo "nonzero retry counter returned status $nvram_status" >&2; exit 1; }
echo "AliDDNS retry cancellation checks preserve state on NVRAM read errors: PASS"

# Retry counters and the pre-relaunch fingerprint reset must propagate NVRAM write failures.
NVRAM_RENUM_WRITE_STATUS=67
: > "$NVRAM_RENUM_WRITES"
if aliddns_nvram_write_checked aliddns_renum 3; then
	echo "AliDDNS accepted a failed retry-counter write" >&2
	exit 1
else
	nvram_status=$?
fi
[ "$nvram_status" -eq 67 ] || { echo "retry-counter write status changed to $nvram_status" >&2; exit 1; }
[ "$(cat "$NVRAM_RENUM_WRITES")" = "set aliddns_renum=3" ] || { echo "retry-counter write was not attempted exactly once" >&2; exit 1; }
grep -Fq 'NVRAM write failed for aliddns_renum' "$NVRAM_LOG" || { echo "retry-counter write failure was not logged" >&2; exit 1; }
NVRAM_RENUM_WRITE_STATUS=0
aliddns_nvram_write_checked aliddns_renum 0 || { echo "successful retry-counter write failed" >&2; exit 1; }
NVRAM_STATUS_WRITE_STATUS=68
if aliddns_nvram_write_checked aliddns_status 0; then
	echo "AliDDNS accepted a failed status reset write" >&2
	exit 1
else
	nvram_status=$?
fi
[ "$nvram_status" -eq 68 ] || { echo "status reset write status changed to $nvram_status" >&2; exit 1; }
grep -Fq 'NVRAM write failed for aliddns_status' "$NVRAM_LOG" || { echo "status reset write failure was not logged" >&2; exit 1; }
echo "AliDDNS retry and relaunch NVRAM writes propagate backend errors: PASS"

# Existing-lock reads must not follow attacker-planted symlinks or log their targets.
READ_LOCK_PARENT="$TEST_DIR/read-lock-parent"
mkdir "$READ_LOCK_PARENT"
chmod 1777 "$READ_LOCK_PARENT"
READ_LOCK_TARGET="$TEST_DIR/read-lock-secret"
READ_LOCK_SYMLINK="$READ_LOCK_PARENT/aliddns_restart.lock"
printf '%s\n' secret-token-must-not-be-logged > "$READ_LOCK_TARGET"
ln -s "$READ_LOCK_TARGET" "$READ_LOCK_SYMLINK"
RELOCK_READ_LOG="$TEST_DIR/relock-read.log"
: > "$RELOCK_READ_LOG"
if (
	logger() { printf '%s\n' "$*" >> "$RELOCK_READ_LOG"; }
	ALIDDNS_RELOCK_PATH="$READ_LOCK_SYMLINK"
	aliddns_restart x
); then
	echo "AliDDNS accepted a symlinked existing retry lock" >&2
	exit 1
else
	read_lock_status=$?
fi
[ "$read_lock_status" -ne 0 ] || {
	echo "symlinked retry lock returned success" >&2
	exit 1
}
grep -Fq '拒绝读取符号链接重启锁' "$RELOCK_READ_LOG" || {
	echo "symlinked retry lock was not rejected explicitly" >&2
	exit 1
}
if grep -Fq 'secret-token-must-not-be-logged' "$RELOCK_READ_LOG"; then
	echo "symlinked retry lock leaked target contents to the log" >&2
	exit 1
fi
READ_LOCK_INVALID="$READ_LOCK_PARENT/invalid.lock"
printf '%s\n' 999999 > "$READ_LOCK_INVALID"
if aliddns_restart_lock_read "$READ_LOCK_INVALID"; then
	echo "AliDDNS accepted an oversized retry-lock countdown" >&2
	exit 1
else
	read_lock_status=$?
fi
[ "$read_lock_status" -ne 0 ] || {
	echo "oversized retry lock returned success" >&2
	exit 1
}
printf '1\n2\n' > "$READ_LOCK_INVALID"
if aliddns_restart_lock_read "$READ_LOCK_INVALID"; then
	echo "AliDDNS accepted a multiline retry-lock countdown" >&2
	exit 1
else
	read_lock_status=$?
fi
[ "$read_lock_status" -ne 0 ] || {
	echo "multiline retry lock returned success" >&2
	exit 1
}
READ_LOCK_VALID="$READ_LOCK_PARENT/valid.lock"
printf '%s\n' 19 > "$READ_LOCK_VALID"
aliddns_restart_lock_read "$READ_LOCK_VALID" || {
	echo "AliDDNS rejected a valid retry-lock countdown" >&2
	exit 1
}
[ "$aliddns_restart_lock_value" = 19 ] || {
	echo "AliDDNS valid retry-lock countdown was not returned exactly" >&2
	exit 1
}
echo "AliDDNS existing retry-lock reads reject symlinks and invalid countdowns: PASS"

# The retry lock is authoritative: failed writes/removals and symlink paths
# must not be reported as a successful retry-state transition.
: > "$TEST_DIR/restart-lock-target"
ln -s "$TEST_DIR/restart-lock-target" "$TEST_DIR/restart-lock-symlink"
if aliddns_restart_lock_write "$TEST_DIR/restart-lock-symlink" 19; then
	echo "AliDDNS followed a symlink while writing the retry lock" >&2
	exit 1
else
	lock_status=$?
fi
[ "$lock_status" -ne 0 ] || { echo "symlink retry-lock write returned success" >&2; exit 1; }
[ ! -s "$TEST_DIR/restart-lock-target" ] || { echo "symlink retry-lock write modified its target" >&2; exit 1; }
if aliddns_restart_lock_write "$TEST_DIR" 19; then
	echo "AliDDNS accepted a retry-lock write to a directory" >&2
	exit 1
else
	lock_status=$?
fi
[ "$lock_status" -ne 0 ] || { echo "directory retry-lock write returned success" >&2; exit 1; }

# A FIFO must fail quickly; redirecting a writer into it can block forever.
LOCK_PARENT="$TEST_DIR/sticky-lock-dir"
mkdir "$LOCK_PARENT"
chmod 0777 "$LOCK_PARENT"
if aliddns_restart_lock_write "$LOCK_PARENT/rejected.lock" 17; then
	echo "AliDDNS accepted a retry lock in a non-sticky writable directory" >&2
	exit 1
else
	lock_status=$?
fi
[ "$lock_status" -ne 0 ] && [ ! -e "$LOCK_PARENT/rejected.lock" ] || {
	echo "non-sticky writable retry-lock directory was not rejected" >&2
	exit 1
}
chmod 1777 "$LOCK_PARENT"
aliddns_restart_lock_write "$LOCK_PARENT/sticky.lock" 17 || {
	echo "AliDDNS rejected a sticky, owner-matched retry-lock directory" >&2
	exit 1
}
[ "$(command cat "$LOCK_PARENT/sticky.lock")" = 17 ] || {
	echo "sticky retry-lock directory did not publish the countdown" >&2
	exit 1
}

# Inject an attacker-created symlink after preflight, immediately before rename.
# The publisher must replace the directory entry and never truncate its target.
RACE_TARGET="$TEST_DIR/restart-lock-race-target"
RACE_LOCK="$LOCK_PARENT/restart-lock-raced"
printf '%s\n' "protected retry-lock victim" > "$RACE_TARGET"
RACE_INJECTED=0
mv() {
	if [ "$#" -eq 4 ] && [ "$1" = "-fT" ] && [ "$2" = "--" ] && [ "$4" = "$RACE_LOCK" ]; then
		command ln -s "$RACE_TARGET" "$RACE_LOCK" || return 91
		RACE_INJECTED=1
	fi
	command mv "$@"
}
aliddns_restart_lock_write "$RACE_LOCK" 18 || {
	mv() { command mv "$@"; }
	echo "AliDDNS failed to atomically replace a raced retry-lock symlink" >&2
	exit 1
}
mv() { command mv "$@"; }
[ "$RACE_INJECTED" -eq 1 ] || {
	echo "retry-lock race fixture did not reach the atomic rename boundary" >&2
	exit 1
}
[ "$(command cat "$RACE_TARGET")" = "protected retry-lock victim" ] || {
	echo "raced retry-lock publication followed and overwrote its symlink target" >&2
	exit 1
}
[ -f "$RACE_LOCK" ] && [ ! -L "$RACE_LOCK" ] &&
	[ "$(command cat "$RACE_LOCK")" = 18 ] || {
	echo "raced retry-lock symlink was not replaced by the new countdown" >&2
	exit 1
}
[ "$(find "$LOCK_PARENT" -maxdepth 1 -type d -name '.restart-lock-raced.stage.*' | wc -l)" -eq 0 ] || {
	echo "atomic retry-lock publication left its private stage directory behind" >&2
	exit 1
}
echo "AliDDNS retry-lock writer replaces a raced symlink without following its target: PASS"

FIFO_LOCK="$LOCK_PARENT/restart-lock-fifo"
mkfifo "$FIFO_LOCK"
if aliddns_restart_lock_write "$FIFO_LOCK" 19; then
	echo "AliDDNS accepted a FIFO retry lock" >&2
	exit 1
else
	lock_status=$?
fi
[ "$lock_status" -ne 0 ] && [ -p "$FIFO_LOCK" ] || {
	echo "FIFO retry lock was not rejected without replacement" >&2
	exit 1
}

# A hard-linked file must be rejected before redirection truncates its victim.
HARDLINK_TARGET="$LOCK_PARENT/restart-lock-hardlink-target"
HARDLINK_LOCK="$LOCK_PARENT/restart-lock-hardlink"
printf '%s\n' protected > "$HARDLINK_TARGET"
ln "$HARDLINK_TARGET" "$HARDLINK_LOCK"
if aliddns_restart_lock_write "$HARDLINK_LOCK" 19; then
	echo "AliDDNS overwrote a hard-linked retry lock" >&2
	exit 1
else
	lock_status=$?
fi
HARDLINK_CONTENT=$(command cat "$HARDLINK_TARGET")
HARDLINK_LINKS=$(stat -c '%h' "$HARDLINK_TARGET")
if [ "$lock_status" -eq 0 ] || [ "$HARDLINK_CONTENT" != protected ] || [ "$HARDLINK_LINKS" != 2 ]; then
	echo "hard-link retry-lock regression failed: writer_status=$lock_status content='$HARDLINK_CONTENT' links='$HARDLINK_LINKS' owner=$(stat -c '%u' "$HARDLINK_TARGET") uid=$(id -u)" >&2
	exit 1
fi
ALIDDNS_RELOCK_PATH="$TEST_DIR/restart-lock"
printf '%s\n' 19 > "$ALIDDNS_RELOCK_PATH"
rm() { return 69; }
if aliddns_restart o; then
	echo "AliDDNS accepted a failed retry-lock removal" >&2
	exit 1
else
	lock_status=$?
fi
[ "$lock_status" -eq 69 ] || { echo "retry-lock removal status changed to $lock_status" >&2; exit 1; }
[ -f "$ALIDDNS_RELOCK_PATH" ] || { echo "failed retry-lock removal lost the lock file" >&2; exit 1; }
rm() { command rm "$@"; }
aliddns_restart_lock_remove "$ALIDDNS_RELOCK_PATH" || { echo "retry-lock removal failed unexpectedly" >&2; exit 1; }
[ ! -e "$ALIDDNS_RELOCK_PATH" ] || { echo "retry-lock removal left a stale lock file" >&2; exit 1; }

# Both cooldown branches must pass a configured lock pathname as one argument.
ALIDDNS_RELOCK_PATH="$TEST_DIR/retry lock"
printf '%s\n' 19 > "$ALIDDNS_RELOCK_PATH"
RELOCK_CAT_LOG="$TEST_DIR/relock-cat.log"
: > "$RELOCK_CAT_LOG"
cat() {
	for cat_arg do
		printf '%s\n' "$cat_arg" >> "$RELOCK_CAT_LOG"
	done
	command cat "$@"
}
nvram() { return 73; }
if (aliddns_restart x); then
	:
else
	echo "AliDDNS split an existing retry-lock path containing spaces" >&2
	exit 1
fi
[ "$(wc -l < "$RELOCK_CAT_LOG")" -eq 1 ] &&
	[ "$(sed -n '1p' "$RELOCK_CAT_LOG")" = "$ALIDDNS_RELOCK_PATH" ] || {
	echo "AliDDNS existing-lock cooldown did not pass one quoted pathname" >&2
	exit 1
}

# Also exercise the branch that creates the retry lock before reading it.
ALIDDNS_RELOCK_PATH="$TEST_DIR/retry lock created"
RELOCK_CAT_LOG="$TEST_DIR/relock-created-cat.log"
RELOCK_LOGGER_LOG="$TEST_DIR/relock-created-logger.log"
: > "$RELOCK_CAT_LOG"
: > "$RELOCK_LOGGER_LOG"
: > "$NVRAM_RENUM_WRITES"
rm -f "$ALIDDNS_RELOCK_PATH"
aliddns_renum=2
NVRAM_RENUM_WRITE_STATUS=0
nvram() {
	if [ "$1" = "set" ] && [ "$2" = "aliddns_renum=3" ]; then
		printf '%s\n' "$*" >> "$NVRAM_RENUM_WRITES"
		return "$NVRAM_RENUM_WRITE_STATUS"
	fi
	return 2
}
if (
	sleep() { :; }
	aliddns_restart_cancel_requested() { return 0; }
	logger() { printf '%s\n' "$*" >> "$RELOCK_LOGGER_LOG"; }
	aliddns_restart x
); then
	:
else
	echo "AliDDNS new-lock cooldown returned an error" >&2
	exit 1
fi
[ "$(wc -l < "$RELOCK_CAT_LOG")" -eq 0 ] || {
	echo "AliDDNS new-lock cooldown attempted to read a lock before it existed" >&2
	exit 1
}
[ "$(command cat "$ALIDDNS_RELOCK_PATH")" = "18" ] || {
	echo "AliDDNS new-lock cooldown did not publish the expected countdown" >&2
	exit 1
}

# Corrupt persistent retry state must not bypass cooldown or reach expr/arithmetic
# with attacker-controlled shell words. It is clamped to 2, then written as 3.
ALIDDNS_RELOCK_PATH="$TEST_DIR/retry lock invalid-counter"
rm -f "$ALIDDNS_RELOCK_PATH"
RELOCK_CAT_LOG="$TEST_DIR/relock-invalid-cat.log"
RELOCK_LOGGER_LOG="$TEST_DIR/relock-invalid-logger.log"
: > "$RELOCK_CAT_LOG"
: > "$RELOCK_LOGGER_LOG"
: > "$NVRAM_RENUM_WRITES"
aliddns_renum="1 2;touch $TEST_DIR/retry-flow-injected"
if (
	sleep() { :; }
	aliddns_restart_cancel_requested() { return 0; }
	logger() { printf '%s\n' "$*" >> "$RELOCK_LOGGER_LOG"; }
	aliddns_restart x
); then
	:
else
	echo "AliDDNS corrupt retry counter aborted the bounded cooldown" >&2
	exit 1
fi
[ "$(command cat "$NVRAM_RENUM_WRITES")" = "set aliddns_renum=3" ] || {
	echo "AliDDNS corrupt retry counter did not persist the cooldown threshold" >&2
	exit 1
}
[ "$(command cat "$ALIDDNS_RELOCK_PATH")" = "18" ] || {
	echo "AliDDNS corrupt retry counter did not create the cooldown lock" >&2
	exit 1
}
grep -Fq 'invalid aliddns_renum retry counter; forcing bounded cooldown' "$RELOCK_LOGGER_LOG" || {
	echo "AliDDNS corrupt retry counter was not diagnosed" >&2
	exit 1
}
[ ! -e "$TEST_DIR/retry-flow-injected" ] || {
	echo "AliDDNS corrupt retry counter executed injected shell text" >&2
	exit 1
}
echo "AliDDNS corrupt retry counter enters the authoritative cooldown: PASS"

# A failed minute-long cooldown wait must preserve the retry lock and must not
# reset the retry counter or launch a replacement keeper early.
ALIDDNS_RELOCK_PATH="$TEST_DIR/retry lock sleep failure"
rm -f "$ALIDDNS_RELOCK_PATH"
RELOCK_LOGGER_LOG="$TEST_DIR/relock-sleep-logger.log"
: > "$RELOCK_LOGGER_LOG"
: > "$NVRAM_RENUM_WRITES"
: > "$NVRAM_STATUS_WRITES"
aliddns_renum=2
NVRAM_RENUM_WRITE_STATUS=0
TEST_COOLDOWN_SLEEP_CALLS=0
nvram() {
	if [ "$1" = "set" ] && [ "$2" = "aliddns_renum=3" ]; then
		printf '%s\n' "$*" >> "$NVRAM_RENUM_WRITES"
		return "$NVRAM_RENUM_WRITE_STATUS"
	fi
	if [ "$1" = "set" ] && [ "$2" = "aliddns_renum=0" ]; then
		printf '%s\n' "$*" >> "$NVRAM_RENUM_WRITES"
		return 0
	fi
	if [ "$1" = "set" ] && [ "$2" = "aliddns_status=0" ]; then
		printf '%s\n' "$*" >> "$NVRAM_STATUS_WRITES"
		return 0
	fi
	return 2
}
if (
	sleep() {
		TEST_COOLDOWN_SLEEP_CALLS=$((TEST_COOLDOWN_SLEEP_CALLS + 1))
		return 73
	}
	aliddns_restart_cancel_requested() { return 1; }
	logger() { printf '%s\n' "$*" >> "$RELOCK_LOGGER_LOG"; }
	aliddns_restart x
); then
	echo "AliDDNS cooldown continued after sleep failure" >&2
	exit 1
else
	cooldown_sleep_status=$?
fi
[ "$cooldown_sleep_status" -eq 73 ] || {
	echo "AliDDNS cooldown sleep failure status changed to $cooldown_sleep_status" >&2
	exit 1
}
[ "$(command cat "$ALIDDNS_RELOCK_PATH")" = "18" ] || {
	echo "AliDDNS cooldown sleep failure removed or advanced the retry lock" >&2
	exit 1
}
[ "$(command cat "$NVRAM_RENUM_WRITES")" = "set aliddns_renum=3" ] || {
	echo "AliDDNS cooldown sleep failure reset or changed retry count" >&2
	exit 1
}
[ ! -s "$NVRAM_STATUS_WRITES" ] || {
	echo "AliDDNS cooldown sleep failure proceeded to launch replacement keeper" >&2
	exit 1
}
grep -Fq '重启冷却等待sleep失败(status=73)' "$RELOCK_LOGGER_LOG" || {
	echo "AliDDNS cooldown sleep failure was not diagnosed" >&2
	exit 1
}
echo "AliDDNS retry cooldown sleep failure preserves lock and blocks early restart: PASS"

cat() { command cat "$@"; }
nvram() { return 2; }
logger() { :; }
unset ALIDDNS_RELOCK_PATH
echo "AliDDNS FIFO and hard-link retry-lock paths fail closed: PASS"
echo "AliDDNS existing and newly-created retry-lock paths preserve spaces: PASS"
echo "AliDDNS retry lock writes and removals fail closed on filesystem errors: PASS"

logger() {
	:
}
mkdir -m 700 "$LOCK_DIR"
aliddns_lifecycle_lock_path() {
	printf '%s\n' "$LOCK_FILE"
}

# First creation must produce one private, root-owned, stable regular inode.
aliddns_lifecycle_lock_prepare "$LOCK_FILE"
[ -f "$LOCK_FILE" ] && [ ! -L "$LOCK_FILE" ] || {
	echo "lock file was not created as a regular file" >&2
	exit 1
}
[ "$(stat -c '%a' "$LOCK_FILE")" = 600 ] || {
	echo "lock file mode is not 0600" >&2
	exit 1
}
[ "$(stat -c '%h' "$LOCK_FILE")" = 1 ] || {
	echo "lock file link count is not one" >&2
	exit 1
}

# Firmware ash may omit CONFIG_ASH_CMDCMD. The status wrapper must use
# the actual external flock call without depending on command -v.
(
	command() { return 127; }
	aliddns_find_keeper_pids() { ALIDDNS_KEEPER_PIDS=; return 0; }
	if aliddns_lifecycle_lock_run status 0; then
		no_command_status=0
	else
		no_command_status=$?
	fi
	[ "$no_command_status" -eq 3 ] ||
		echo "AliDDNS status required the optional command builtin (got $no_command_status)" >&2
	[ "$no_command_status" -eq 3 ]
)

# Missing flock must be reported immediately, not disguised as lock contention.
(
	flock() { return 127; }
	no_op_action() { :; }
	if aliddns_lifecycle_lock_execute "$LOCK_FILE" 0 no_op_action; then
		echo "AliDDNS accepted a missing flock applet" >&2
		exit 1
	else
		missing_flock_status=$?
	fi
	[ "$missing_flock_status" -eq 127 ] ||
		{ echo "AliDDNS missing flock status changed to $missing_flock_status" >&2; exit 1; }
	if ( : >&9 ) 2>/dev/null; then
		echo "AliDDNS FD 9 leaked after missing flock" >&2
		exit 1
	fi
)

# A failed lock-contention backoff must stop immediately, preserve the
# original sleep status and release the lifecycle lock descriptor.
(
	LOCK_ACTION_OUTPUT="$TEST_DIR/lock-sleep-action.out"
	: > "$LOCK_ACTION_OUTPUT"
	TEST_LOCK_SLEEP_CALLS=0
	flock() { return 1; }
	sleep() {
		TEST_LOCK_SLEEP_CALLS=$((TEST_LOCK_SLEEP_CALLS + 1))
		return 73
	}
	lock_wait_action() {
		printf 'ran\n' >> "$LOCK_ACTION_OUTPUT"
	}
	if aliddns_lifecycle_lock_execute "$LOCK_FILE" 5 lock_wait_action; then
		echo "AliDDNS lock wait hid a failed backoff sleep" >&2
		exit 1
	else
		lock_wait_status=$?
	fi
	[ "$lock_wait_status" -eq 73 ] || {
		echo "AliDDNS lock backoff status changed to $lock_wait_status" >&2
		exit 1
	}
	[ "$TEST_LOCK_SLEEP_CALLS" -eq 1 ] || {
		echo "AliDDNS lock wait spun after its backoff failed" >&2
		exit 1
	}
	[ ! -s "$LOCK_ACTION_OUTPUT" ] || {
		echo "AliDDNS lock action ran without acquiring the lock" >&2
		exit 1
	}
	if ( : >&9 ) 2>/dev/null; then
		echo "AliDDNS FD 9 leaked after lock backoff failure" >&2
		exit 1
	fi
)
echo "AliDDNS lifecycle lock aborts failed backoff without spinning or leaking FD 9: PASS"

# Symlinks, multiply-linked files and permissive modes fail closed.
SYMLINK_FILE="$LOCK_DIR/symlink.lock"
: > "$LOCK_DIR/target"
ln -s "$LOCK_DIR/target" "$SYMLINK_FILE"
LOCK_FILE="$SYMLINK_FILE"
if aliddns_lifecycle_lock_prepare "$LOCK_FILE"; then
	echo "symlink lock file was accepted" >&2
	exit 1
fi

HARDLINK_FILE="$LOCK_DIR/hardlink.lock"
: > "$HARDLINK_FILE"
chmod 600 "$HARDLINK_FILE"
ln "$HARDLINK_FILE" "$HARDLINK_FILE.link"
LOCK_FILE="$HARDLINK_FILE"
if aliddns_lifecycle_lock_prepare "$LOCK_FILE"; then
	echo "multiply-linked lock file was accepted" >&2
	exit 1
fi

MODE_FILE="$LOCK_DIR/mode.lock"
: > "$MODE_FILE"
chmod 644 "$MODE_FILE"
LOCK_FILE="$MODE_FILE"
if aliddns_lifecycle_lock_prepare "$LOCK_FILE"; then
	echo "permissive lock file was accepted" >&2
	exit 1
fi
echo "AliDDNS lifecycle lock private inode and unsafe-file rejection: PASS"

LOCK_FILE="$LOCK_DIR/lifecycle.lock"
aliddns_lifecycle_lock_prepare "$LOCK_FILE"
action_capture() {
	printf '%s\n' "$*" > "$ACTION_OUTPUT"
}
aliddns_lifecycle_lock_execute "$LOCK_FILE" 0 action_capture acquired
[ "$(cat "$ACTION_OUTPUT")" = acquired ] || {
	echo "locked action did not execute" >&2
	exit 1
}

# Contention from a separate process must fail immediately at zero wait.
(
	exec 8>>"$LOCK_FILE"
	flock -n 8
	: > "$READY"
	sleep 2
) &
HOLDER_PID=$!
tries=0
while [ ! -f "$READY" ] && [ "$tries" -lt 50 ]; do
	sleep 0.02
	tries=$((tries + 1))
done
[ -f "$READY" ] || {
	echo "lock holder did not become ready" >&2
	exit 1
}
if aliddns_lifecycle_lock_execute "$LOCK_FILE" 0 action_capture blocked; then
	echo "contended lifecycle lock unexpectedly succeeded" >&2
	exit 1
fi
[ "$(cat "$ACTION_OUTPUT")" = acquired ] || {
	echo "contended action ran despite lock ownership" >&2
	exit 1
}
wait "$HOLDER_PID"
HOLDER_PID=""
rm -f "$READY"

action_fail() {
	return 7
}
action_status=0
aliddns_lifecycle_lock_execute "$LOCK_FILE" 0 action_fail || action_status=$?
[ "$action_status" -eq 7 ] || {
	echo "locked action failure status was not propagated" >&2
	exit 1
}
if ( : <&9 ) 2>/dev/null; then
	echo "lifecycle lock descriptor leaked after action failure" >&2
	exit 1
fi
echo "AliDDNS lifecycle lock contention, bounded failure and descriptor release: PASS"

ACTION_LOG="$TEST_DIR/actions"
: > "$ACTION_LOG"
aliddns_close() {
	echo close >> "$ACTION_LOG"
}
nvram() {
	echo "nvram $*" >> "$ACTION_LOG"
}
aliddns_check() {
	echo check >> "$ACTION_LOG"
}

aliddns_lifecycle_lock_run restart
EXPECTED="$TEST_DIR/expected"
printf 'close\nnvram set aliddns_status=0\ncheck\n' > "$EXPECTED"
cmp "$EXPECTED" "$ACTION_LOG"
: > "$ACTION_LOG"
aliddns_lifecycle_lock_run stop
printf 'close\n' > "$EXPECTED"
cmp "$EXPECTED" "$ACTION_LOG"
: > "$ACTION_LOG"
aliddns_lifecycle_lock_run check
printf 'check\n' > "$EXPECTED"
cmp "$EXPECTED" "$ACTION_LOG"
echo "AliDDNS restart close/start transaction and locked action dispatch: PASS"
# Restore the source implementation of aliddns_close after the dispatcher
# ordering stubs above, then exercise exact /proc argv matching and stop gates.
CLOSE_FUNCTION="$TEST_DIR/aliddns-close.sh"
awk -v signature='aliddns_close () {' '
	$0 == signature { capture = 1 }
	capture { print }
	capture && $0 == "}" { exit }
' "$SOURCE" > "$CLOSE_FUNCTION"
. "$CLOSE_FUNCTION"

PROC_ROOT="$TEST_DIR/proc"
KILL_LOG="$TEST_DIR/kill.log"
SLEEP_LOG="$TEST_DIR/sleep.log"
mkdir -p "$PROC_ROOT/self" "$PROC_ROOT/101" "$PROC_ROOT/102" "$PROC_ROOT/103" "$PROC_ROOT/104" "$PROC_ROOT/$"
write_proc_stat() {
	proc_stat_pid="$1"
	proc_stat_start="$2"
	proc_stat_state="${3:-S}"
	printf '%s (sh) %s 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 %s\n' \
		"$proc_stat_pid" "$proc_stat_state" "$proc_stat_start" > "$PROC_ROOT/$proc_stat_pid/stat"
}
for proc_fixture_pid in 101 102 103 104; do
	write_proc_stat "$proc_fixture_pid" "$((proc_fixture_pid * 10))"
done
: > "$PROC_ROOT/self/cmdline"
scriptfilepath="$TEST_DIR/aliddns.sh"
ALIDDNS_PROC_ROOT="$PROC_ROOT"
printf 'sh\000%s\000keep\000' "$scriptfilepath" > "$PROC_ROOT/101/cmdline"
printf 'sh\000%s\000stop\000' "$scriptfilepath" > "$PROC_ROOT/102/cmdline"
printf 'sh\000%s-extra\000keep\000' "$scriptfilepath" > "$PROC_ROOT/103/cmdline"
printf 'sh\000%s\000keep\000unexpected\000' "$scriptfilepath" > "$PROC_ROOT/104/cmdline"
printf 'sh\000%s\000keep\000' "$scriptfilepath" > "$PROC_ROOT/$/cmdline"

aliddns_find_keeper_pids
[ "$ALIDDNS_KEEPER_PIDS" = "101" ] || {
	echo "keeper discovery accepted a similar path, non-final keep argument or the current shell" >&2
	exit 1
}
echo "AliDDNS keeper process identity matches exact script/keep argv: PASS"

# An unprivileged process can copy the keeper's argv exactly. Its procfs owner
# must not enter the keeper inventory or become a privileged signal target.
mkdir -p "$PROC_ROOT/105" "$PROC_ROOT/110"
write_proc_stat 105 1050
write_proc_stat 110 1100
printf 'sh\000%s\000keep\000' "$scriptfilepath" > "$PROC_ROOT/105/cmdline"
printf 'sh\000%s\000keep\000' "$scriptfilepath" > "$PROC_ROOT/110/cmdline"
ALIDDNS_TEST_REAL_STAT="$(command -v stat)" || {
	echo "stat utility is unavailable for procfs owner fixtures" >&2
	exit 1
}
TEST_EXPECTED_UID="$(id -u)"
TEST_FOREIGN_UID=$((TEST_EXPECTED_UID + 1))
TEST_UID_MODE=foreign
TEST_UID_READS_FILE="$TEST_DIR/proc-uid-reads"
printf '0\n' > "$TEST_UID_READS_FILE"
stat() {
	if [ "$#" -eq 3 ] && [ "$1" = "-c" ] && [ "$2" = "%u" ] &&
	   [ "$3" = "$PROC_ROOT/102" ] &&
	   [ "${TEST_FULL_SCAN_REUSE_EARLY_PID:-0}" = 1 ] &&
	   [ ! -e "$TEST_FULL_SCAN_TRIGGER" ]; then
		: > "$TEST_FULL_SCAN_TRIGGER"
		write_proc_stat 101 21010
	fi
	if [ "$#" -eq 3 ] && [ "$1" = "-c" ] && [ "$2" = "%u" ]; then
		case "$3" in
			"$PROC_ROOT/105")
				printf '%s\n' "$TEST_FOREIGN_UID"
				return 0
				;;
			"$PROC_ROOT/110")
				case "$TEST_UID_MODE" in
					foreign)
						printf '%s\n' "$TEST_FOREIGN_UID"
						return 0
						;;
					change-after-first)
						test_uid_reads=$(command cat "$TEST_UID_READS_FILE") || return 1
						case "$test_uid_reads" in ''|*[!0-9]*) return 2 ;; esac
						test_uid_reads=$((test_uid_reads + 1))
						printf '%s\n' "$test_uid_reads" > "$TEST_UID_READS_FILE" || return 1
						if [ "$test_uid_reads" -eq 1 ]; then
							printf '%s\n' "$TEST_EXPECTED_UID"
						else
							printf '%s\n' "$TEST_FOREIGN_UID"
						fi
						return 0
						;;
				esac
					;;
		esac
	fi
	"$ALIDDNS_TEST_REAL_STAT" "$@"
}
foreign_uid_status=0
if aliddns_keeper_pid_matches 105 "$PROC_ROOT"; then
	echo "foreign-UID process impersonated the exact keeper argv" >&2
	exit 1
else
	foreign_uid_status=$?
fi
[ "$foreign_uid_status" -eq 1 ] || {
	echo "foreign-UID process was not classified as a stable non-match (status=$foreign_uid_status)" >&2
	exit 1
}
aliddns_find_keeper_pids
[ "$ALIDDNS_KEEPER_PIDS" = "101" ] || {
	echo "foreign-UID process entered the privileged keeper inventory: $ALIDDNS_KEEPER_PIDS" >&2
	exit 1
}
echo "AliDDNS foreign-UID process cannot impersonate keeper identity: PASS"

# A UID change while argv is sampled is not a stable non-match or a keeper.
# It must invalidate the observation as UNKNOWN.
TEST_UID_MODE=change-after-first
printf '0\n' > "$TEST_UID_READS_FILE"
owner_race_status=0
if aliddns_keeper_pid_matches 110 "$PROC_ROOT"; then
	echo "PID owner change during argv sampling was accepted as keeper" >&2
	exit 1
else
	owner_race_status=$?
fi
owner_race_reads=$(command cat "$TEST_UID_READS_FILE") || exit 1
[ "$owner_race_status" -eq 2 ] && [ "$owner_race_reads" -eq 2 ] || {
	echo "PID owner change did not remain UNKNOWN (status=$owner_race_status uid_reads=$owner_race_reads)" >&2
	exit 1
}
# Reuse an already matched keeper PID while the scanner examines a
# later /proc entry. Keep the unrelated foreign-UID fixture stable so it
# cannot short-circuit the scan before the final generation comparison.
TEST_UID_MODE=foreign
# The final inventory pass must compare against the
# original start_time rather than accepting the replacement's exact argv.
TEST_FULL_SCAN_TRIGGER="$TEST_DIR/full-scan-pid-reuse"
TEST_FULL_SCAN_REUSE_EARLY_PID=1
export TEST_FULL_SCAN_TRIGGER TEST_FULL_SCAN_REUSE_EARLY_PID
if aliddns_find_keeper_pids; then
	echo "full procfs inventory published a PID after its generation changed" >&2
	exit 1
else
	full_scan_race_status=$?
fi
[ "$full_scan_race_status" -ne 0 ] &&
[ -e "$TEST_FULL_SCAN_TRIGGER" ] &&
[ "$(awk '{print $NF}' "$PROC_ROOT/101/stat")" = 21010 ] &&
[ -z "$ALIDDNS_KEEPER_PIDS" ] || {
	echo "full-scan PID generation change did not invalidate the keeper snapshot" >&2
	exit 1
}
TEST_FULL_SCAN_REUSE_EARLY_PID=0
write_proc_stat 101 1010
echo "AliDDNS full procfs scan revalidates original keeper PID generations: PASS"

unset -f stat
rm -rf "$PROC_ROOT/105" "$PROC_ROOT/110"
echo "AliDDNS PID owner change during argv sampling remains UNKNOWN: PASS"


# Firmware status is a read-only, lock-serialized view of the exact keeper set.
: > "$ACTION_LOG"
aliddns_lifecycle_locked_action status || {
	echo "FAIL: direct status did not report the existing keeper as RUNNING" >&2
	exit 1
}
aliddns_lifecycle_lock_run status || {
	echo "FAIL: locked status did not report the existing keeper as RUNNING" >&2
	exit 1
}
[ ! -s "$ACTION_LOG" ] || {
	echo "FAIL: status unexpectedly consulted NVRAM" >&2
	exit 1
}

mv "$PROC_ROOT/101/cmdline" "$TEST_DIR/101.cmdline.saved"
if aliddns_lifecycle_locked_action status; then
	echo "FAIL: direct status treated an empty keeper inventory as RUNNING" >&2
	exit 1
else
	status_result=$?
fi
[ "$status_result" -eq 3 ] || {
	echo "FAIL: direct status did not map confirmed absence to exit 3" >&2
	exit 1
}
if aliddns_lifecycle_lock_run status; then
	echo "FAIL: locked status treated an empty keeper inventory as RUNNING" >&2
	exit 1
else
	status_result=$?
fi
[ "$status_result" -eq 3 ] || {
	echo "FAIL: locked status did not preserve confirmed absence exit 3" >&2
	exit 1
}
mv "$TEST_DIR/101.cmdline.saved" "$PROC_ROOT/101/cmdline"

mkdir -p "$TEST_DIR/unknown-proc/self"
ALIDDNS_PROC_ROOT="$TEST_DIR/unknown-proc"
if aliddns_lifecycle_locked_action status; then
	echo "FAIL: direct status treated incomplete procfs as RUNNING" >&2
	exit 1
else
	status_result=$?
fi
[ "$status_result" -eq 4 ] || {
	echo "FAIL: direct status did not map UNKNOWN to exit 4" >&2
	exit 1
}
if aliddns_lifecycle_lock_run status; then
	echo "FAIL: locked status treated UNKNOWN as RUNNING" >&2
	exit 1
else
	status_result=$?
fi
[ "$status_result" -eq 4 ] || {
	echo "FAIL: locked status did not preserve UNKNOWN exit 4" >&2
	exit 1
}
ALIDDNS_PROC_ROOT="$PROC_ROOT"

aliddns_lifecycle_lock_path() { return 1; }
if aliddns_lifecycle_lock_run status; then
	echo "FAIL: status succeeded without resolving its lifecycle lock" >&2
	exit 1
else
	status_result=$?
fi
[ "$status_result" -eq 4 ] || {
	echo "FAIL: lock-path failure did not map to UNKNOWN exit 4" >&2
	exit 1
}
aliddns_lifecycle_lock_path() { printf '%s\n' "$LOCK_FILE"; }
echo "AliDDNS status is read-only and lock-serialized with RUNNING/ABSENT/UNKNOWN: PASS"


# Malformed one-letter task states are not valid Linux procfs observations.
mkdir -p "$PROC_ROOT/109"
write_proc_stat 109 1090 Q
if aliddns_keeper_read_start_time 109 "$PROC_ROOT"; then
	echo "keeper start-time reader accepted an invalid procfs task state" >&2
	exit 1
else
	invalid_state_status=$?
fi
[ "$invalid_state_status" -eq 2 ] || {
	echo "invalid procfs task state returned $invalid_state_status instead of UNKNOWN" >&2
	exit 1
}
rm -rf "$PROC_ROOT/109"
echo "AliDDNS procfs start-time reader rejects invalid task-state bytes: PASS"

# An unreadable cmdline for a still-present PID makes the scan UNKNOWN, not ABSENT.
mkdir -p "$PROC_ROOT/105"
write_proc_stat 105 1050
printf 'sh\\000%s\\000keep\\000' "$scriptfilepath" > "$PROC_ROOT/105/cmdline"
chmod 000 "$PROC_ROOT/105/cmdline"
if aliddns_find_keeper_pids; then
	echo "keeper discovery accepted an incomplete /proc inventory" >&2
	exit 1
fi
[ -z "$ALIDDNS_KEEPER_PIDS" ] || {
	echo "failed keeper discovery retained a partial PID snapshot" >&2
	exit 1
}
chmod 600 "$PROC_ROOT/105/cmdline"
rm -rf "$PROC_ROOT/105"
echo "AliDDNS keeper discovery refuses incomplete /proc visibility: PASS"

# A readable pathname is not proof that cmdline data can be consumed. A
# directory passes the shell's -r test but tr fails while reading it; this is
# UNKNOWN for a still-present PID, not a confirmed process non-match.
mkdir -p "$PROC_ROOT/106/cmdline"
write_proc_stat 106 1060
ALIDDNS_KEEPER_PIDS=stale-partial-result
if aliddns_find_keeper_pids; then
	echo "keeper discovery accepted a cmdline read error as an absent process" >&2
	exit 1
fi
[ -z "$ALIDDNS_KEEPER_PIDS" ] || {
	echo "failed cmdline read retained a partial keeper PID snapshot" >&2
	exit 1
}
stop_status=0
if aliddns_stop_keeper; then
	echo "keeper stop reported success after a cmdline read error" >&2
	exit 1
else
	stop_status=$?
fi
[ "$stop_status" -ne 0 ] || {
	echo "keeper stop hid the cmdline read failure" >&2
	exit 1
}
rm -rf "$PROC_ROOT/106"
echo "AliDDNS cmdline read errors remain UNKNOWN and block false ABSENT stop results: PASS"

# A newline embedded in one argv item must not impersonate two NUL-separated
# arguments (script path, then the final "keep" token).
mkdir -p "$PROC_ROOT/107"
write_proc_stat 107 1070
printf 'sh\000prefix\n%s\nkeep\000' "$scriptfilepath" > "$PROC_ROOT/107/cmdline"
aliddns_find_keeper_pids
[ "$ALIDDNS_KEEPER_PIDS" = "101" ] || {
	echo "newline-containing argv spoofed the exact keeper identity" >&2
	exit 1
}
rm -rf "$PROC_ROOT/107"
echo "AliDDNS newline-containing argv cannot spoof NUL-separated keeper arguments: PASS"


# Command substitution must not erase an empty trailing argv after "keep".
# A real keeper has exactly one NUL terminating the final non-empty argument.
mkdir -p "$PROC_ROOT/111"
write_proc_stat 111 1110
printf 'sh\000%s\000keep\000\000' "$scriptfilepath" > "$PROC_ROOT/111/cmdline"
trailing_empty_status=0
if aliddns_keeper_pid_matches 111 "$PROC_ROOT"; then
	echo "keeper matcher accepted an extra empty argument after keep" >&2
	exit 1
else
	trailing_empty_status=$?
fi
[ "$trailing_empty_status" -eq 1 ] || {
	echo "extra trailing argv returned $trailing_empty_status instead of a confirmed non-match" >&2
	exit 1
}

# Empty cmdline is normal for kernel threads and must not poison the full scan.
mkdir -p "$PROC_ROOT/112"
write_proc_stat 112 1120
: > "$PROC_ROOT/112/cmdline"
empty_cmdline_status=0
if aliddns_keeper_pid_matches 112 "$PROC_ROOT"; then
	echo "empty cmdline was accepted as a keeper" >&2
	exit 1
else
	empty_cmdline_status=$?
fi
[ "$empty_cmdline_status" -eq 1 ] || {
	echo "empty cmdline returned $empty_cmdline_status instead of a definite non-match" >&2
	exit 1
}
aliddns_find_keeper_pids
[ "$ALIDDNS_KEEPER_PIDS" = "101" ] || {
	echo "empty/trailing-empty argv fixture changed the exact keeper PID set" >&2
	exit 1
}
rm -rf "$PROC_ROOT/111" "$PROC_ROOT/112"
echo "AliDDNS trailing empty argv cannot impersonate the final keep token: PASS"
echo "AliDDNS empty kernel-thread cmdline remains a definite non-match: PASS"

# PID reuse during cmdline sampling must not combine one process generation's
# argv with the replacement process's start_time.
mkdir -p "$PROC_ROOT/108"
write_proc_stat 108 1080
printf 'sh\000%s\000keep\000' "$scriptfilepath" > "$PROC_ROOT/108/cmdline"
ALIDDNS_TEST_REAL_TR="$(command -v tr)" || { echo "tr utility is unavailable" >&2; exit 1; }
ALIDDNS_RACE_TRIGGER="$TEST_DIR/aliddns-race-trigger"
rm -f "$ALIDDNS_RACE_TRIGGER"
tr() {
	if [ "$#" -eq 2 ] && [ "$1" = '\000' ] && [ "$2" = '\001' ] &&
	   [ ! -e "$ALIDDNS_RACE_TRIGGER" ]; then
		ALIDDNS_RACE_OLD_ARGS=$("$ALIDDNS_TEST_REAL_TR" "$@") || return $?
		: > "$ALIDDNS_RACE_TRIGGER"
		write_proc_stat 108 2080
		printf 'sh\000%s\000stop\000' "$scriptfilepath" > "$PROC_ROOT/108/cmdline"
		printf '%s' "$ALIDDNS_RACE_OLD_ARGS"
		return 0
	fi
	"$ALIDDNS_TEST_REAL_TR" "$@"
}
identity_race_status=0
if aliddns_keeper_pid_matches 108 "$PROC_ROOT"; then
	identity_race_status=0
else
	identity_race_status=$?
fi
[ -e "$ALIDDNS_RACE_TRIGGER" ] || { echo "PID reuse during cmdline sampling was not injected" >&2; exit 1; }
[ "$identity_race_status" -eq 2 ] || { echo "mixed procfs identity returned status $identity_race_status instead of UNKNOWN" >&2; exit 1; }
unset -f tr
rm -rf "$PROC_ROOT/108"
echo "AliDDNS PID identity rejects mixed cmdline/stat observations across PID reuse: PASS"

# Even malformed argv bytes are not a safe non-match until the original PID
# generation has been revalidated. Inject PID reuse during the SOH scan.
mkdir -p "$PROC_ROOT/113"
write_proc_stat 113 1130
printf 'sh\000%s\000keep\000\001' "$scriptfilepath" > "$PROC_ROOT/113/cmdline"
ALIDDNS_MALFORMED_RACE_TRIGGER="$TEST_DIR/aliddns-malformed-race-trigger"
rm -f "$ALIDDNS_MALFORMED_RACE_TRIGGER"
tr() {
	if [ "$#" -eq 2 ] && [ "$1" = '-cd' ] && [ "$2" = '\001' ] &&
	   [ ! -e "$ALIDDNS_MALFORMED_RACE_TRIGGER" ]; then
		ALIDDNS_MALFORMED_OLD_BYTES=$("$ALIDDNS_TEST_REAL_TR" "$@") || return $?
		: > "$ALIDDNS_MALFORMED_RACE_TRIGGER"
		write_proc_stat 113 2130
		printf 'sh\000%s\000keep\000' "$scriptfilepath" > "$PROC_ROOT/113/cmdline"
		printf '%s' "$ALIDDNS_MALFORMED_OLD_BYTES"
		return 0
	fi
	"$ALIDDNS_TEST_REAL_TR" "$@"
}
malformed_race_status=0
if aliddns_keeper_pid_matches 113 "$PROC_ROOT"; then
	echo "PID-reused malformed cmdline was accepted as a keeper" >&2
	exit 1
else
	malformed_race_status=$?
fi
[ -e "$ALIDDNS_MALFORMED_RACE_TRIGGER" ] || { echo "malformed-argv PID reuse was not injected" >&2; exit 1; }
[ "$malformed_race_status" -eq 2 ] || {
	echo "malformed cmdline after PID reuse returned $malformed_race_status instead of UNKNOWN" >&2
	exit 1
}
unset -f tr
rm -rf "$PROC_ROOT/113"
echo "AliDDNS malformed cmdline observations revalidate PID generation: PASS"

# If the TERM grace sleep fails during failed-start cleanup, do not turn the
# missing grace interval into immediate KILL authority. Return the wait error.
START_WAIT_HELPER="$TEST_DIR/aliddns-start-wait-helper.sh"
cat > "$START_WAIT_HELPER" <<'START_WAIT_HELPER'
#!/bin/sh
exec /bin/sleep 30
START_WAIT_HELPER
chmod 700 "$START_WAIT_HELPER"
START_WAIT_SIGNAL_LOG="$TEST_DIR/aliddns-start-wait-signals.log"
: > "$START_WAIT_SIGNAL_LOG"
(
	ALIDDNS_SESSION_HELPER="$START_WAIT_HELPER"
	scriptfilepath="$TEST_DIR/aliddns-test-target"
	aliddns_start_match_calls=0
	aliddns_start_sleep_calls=0
	aliddns_keeper_pid_matches() {
		aliddns_start_match_calls=$((aliddns_start_match_calls + 1))
		[ "$aliddns_start_match_calls" -ge 7 ]
	}
	aliddns_keeper_group_isolated() { return 0; }
	kill() {
		case "$1" in
			-0) return 0 ;;
			-TERM) printf '%s\n' TERM >> "$START_WAIT_SIGNAL_LOG"; return 0 ;;
			-KILL) printf '%s\n' KILL >> "$START_WAIT_SIGNAL_LOG"; return 0 ;;
			*) return 2 ;;
		esac
	}
	sleep() {
		aliddns_start_sleep_calls=$((aliddns_start_sleep_calls + 1))
		[ "$aliddns_start_sleep_calls" -le 5 ] && return 0
		return 73
	}
	if aliddns_start_keeper; then
		echo "keeper start hid failed TERM grace sleep" >&2
		exit 1
	else
		start_grace_status=$?
	fi
	[ "$start_grace_status" -eq 73 ] || {
		echo "keeper TERM grace sleep status changed to $start_grace_status" >&2
		exit 1
	}
	[ "$aliddns_start_sleep_calls" -eq 6 ] || {
		echo "keeper startup wait did not stop after failed grace sleep" >&2
		exit 1
	}
	grep -qx TERM "$START_WAIT_SIGNAL_LOG" || {
		echo "keeper startup cleanup did not request TERM" >&2
		exit 1
	}
	! grep -qx KILL "$START_WAIT_SIGNAL_LOG" || {
		echo "keeper startup cleanup sent KILL without a completed TERM grace wait" >&2
		exit 1
	}
	command kill -KILL "$aliddns_start_pid" 2>/dev/null || :
	wait "$aliddns_start_pid" 2>/dev/null || :
)
echo "AliDDNS failed keeper-start cleanup refuses KILL when TERM grace sleep fails: PASS"

# The launcher gives each keeper a private session/process group. Stop must
# terminate nested work as well as the exact keep shell; otherwise a foreground
# request can outlive stop and continue changing provider state.
cc -std=c99 -Wall -Wextra -Werror -o "$TEST_DIR/aliddns-session" "$SCRIPT_DIR/../src/aliddns-session.c"
ALIDDNS_SESSION_HELPER="$TEST_DIR/aliddns-session"
export ALIDDNS_SESSION_HELPER
ALIDDNS_PROC_ROOT="/proc"
export ALIDDNS_PROC_ROOT
KEEPER_CHILD="$TEST_DIR/keeper-child.sh"
KEEPER_MARKER="$TEST_DIR/late-provider-update"
KEEPER_READY="$TEST_DIR/keeper-ready"
cat > "$KEEPER_CHILD" <<'KEEPER_CHILD'
#!/bin/sh
trap '' TERM
printf '%s\n' "${$}" > "$KEEPER_READY"
sleep 8
printf 'late-update\n' > "$KEEPER_MARKER"
while :; do sleep 1; done
KEEPER_CHILD
chmod 700 "$KEEPER_CHILD"
export KEEPER_CHILD KEEPER_MARKER KEEPER_READY
KEEPER_LAUNCHER="$TEST_DIR/keeper-launcher.sh"
cat > "$KEEPER_LAUNCHER" <<'KEEPER_LAUNCHER'
#!/bin/sh
"$KEEPER_CHILD"
KEEPER_LAUNCHER
chmod 700 "$KEEPER_LAUNCHER"
scriptfilepath="$KEEPER_LAUNCHER"
aliddns_start_keeper || { echo "keeper launch did not confirm exact session and /proc identity" >&2; exit 1; }
[ -n "$ALIDDNS_STARTED_KEEPER_PID" ] || { echo "confirmed keeper PID was not published" >&2; exit 1; }
aliddns_keeper_pid_matches "$ALIDDNS_STARTED_KEEPER_PID" "/proc" || { echo "confirmed PID lost exact argv identity" >&2; exit 1; }
aliddns_keeper_group_isolated "$ALIDDNS_STARTED_KEEPER_PID" "/proc" || { echo "keeper was not launched in its own session/process group" >&2; exit 1; }
# Do not race the stop inventory against the launcher before it has created
# the TERM-ignoring worker whose lifetime this test is meant to protect.
keeper_ready_attempt=0
while [ ! -e "$KEEPER_READY" ] && [ "$keeper_ready_attempt" -lt 50 ]; do
	command sleep 0.1
	keeper_ready_attempt=$((keeper_ready_attempt + 1))
done
[ -s "$KEEPER_READY" ] || { echo "keeper child did not become ready before the stop inventory snapshot" >&2; exit 1; }
keeper_child_pid="$(cat "$KEEPER_READY")"
case "$keeper_child_pid" in ''|*[!0-9]*) echo "keeper child readiness marker did not contain a PID" >&2; exit 1 ;; esac
aliddns_keeper_group_members_snapshot "$ALIDDNS_STARTED_KEEPER_PID" "/proc" || {
	echo "cannot capture original keeper group members before stop" >&2
	exit 1
}
case ",$ALIDDNS_KEEPER_GROUP_MEMBER_IDS," in
	*",$keeper_child_pid."*) ;;
	*)
		echo "keeper child PID $keeper_child_pid is missing from original group snapshot: $ALIDDNS_KEEPER_GROUP_MEMBER_IDS" >&2
		exit 1
		;;
esac
aliddns_keeper_group_has_original_member "$ALIDDNS_STARTED_KEEPER_PID" "/proc" "$ALIDDNS_KEEPER_GROUP_MEMBER_IDS" || {
	echo "original keeper group member snapshot did not validate before stop" >&2
	exit 1
}
KEEPER_STOP_LOG="$TEST_DIR/keeper-stop.log"
: > "$KEEPER_STOP_LOG"
logger() { printf '%s\n' "$*" >> "$KEEPER_STOP_LOG"; }
if aliddns_stop_keeper; then
	:
else
	stop_status=$?
	echo "stop did not terminate the keeper's nested worker group (status=$stop_status)" >&2
	cat "$KEEPER_STOP_LOG" >&2
	exit 1
fi
logger() { :; }
wait "$ALIDDNS_STARTED_KEEPER_PID" 2>/dev/null || :
# A PID-only stop would return while this TERM-ignoring worker is still asleep.
sleep 9
if kill -0 "-$ALIDDNS_STARTED_KEEPER_PID" 2>/dev/null; then
	echo "keeper process group remained after a reported successful stop" >&2
	exit 1
fi
[ ! -e "$KEEPER_MARKER" ] || { echo "nested worker completed a late provider update after stop" >&2; exit 1; }
echo "AliDDNS session-group stop kills nested keeper work before returning: PASS"

# A missing executable must never be accepted as a successful background start.
scriptfilepath="$TEST_DIR/missing-keeper"
failed_launch_status=0
if aliddns_start_keeper; then
	echo "missing keeper executable was accepted" >&2
	exit 1
else
	failed_launch_status=$?
fi
[ "$failed_launch_status" -ne 0 ] || { echo "missing keeper launch returned success" >&2; exit 1; }
[ -z "$ALIDDNS_STARTED_KEEPER_PID" ] || { echo "failed launch published a keeper PID" >&2; exit 1; }

ALIDDNS_PROC_ROOT="$PROC_ROOT"
export ALIDDNS_PROC_ROOT
scriptfilepath="$TEST_DIR/aliddns.sh"

# Restore the production dispatcher after the earlier ordering test stubbed aliddns_check.
. "$FUNCTIONS"

# A failed launch must be returned to the locked caller, not hidden by exit 0.
aliddns_get_status() { needed_restart=1; }
aliddns_close() { return 0; }
aliddns_start_keeper() { return 23; }
aliddns_enable=1
start_status=0
if aliddns_check; then
	echo "aliddns_check accepted a failed keeper launch" >&2
	exit 1
else
	start_status=$?
fi
[ "$start_status" -eq 23 ] || { echo "keeper launch failure status was not propagated" >&2; exit 1; }
echo "AliDDNS keeper startup requires RUNNING identity and propagates launch failure: PASS"

. "$FUNCTIONS"

# The session helper can exit before cleanup. Simulate PID reuse: kill -0 says
# the old numeric PID is occupied, while exact argv/UID and session checks
# prove that the new occupant is not the keeper we just launched.
ALIDDNS_STARTUP_SIGNAL_LOG="$TEST_DIR/unverified-startup-signals"
: > "$ALIDDNS_STARTUP_SIGNAL_LOG"
aliddns_keeper_pid_matches() { return 1; }
aliddns_keeper_group_isolated() { return 1; }
kill() {
	case "$1" in
		-0) return 0 ;;
		-TERM|-KILL) printf '%s %s\n' "$1" "$2" >> "$ALIDDNS_STARTUP_SIGNAL_LOG"; return 0 ;;
		*) return 1 ;;
	esac
}
sleep() { :; }
scriptfilepath="$TEST_DIR/nonmatching-reused-pid-target"
startup_cleanup_status=0
if aliddns_start_keeper; then
	echo "unverified reused PID was accepted as a running keeper" >&2
	exit 1
else
	startup_cleanup_status=$?
fi
[ "$startup_cleanup_status" -ne 0 ] || {
	echo "unverified startup unexpectedly returned success" >&2; exit 1;
}
[ ! -s "$ALIDDNS_STARTUP_SIGNAL_LOG" ] || {
	echo "FAIL: startup cleanup signalled a reused/unverified PID" >&2; exit 1;
}
unset -f aliddns_keeper_pid_matches aliddns_keeper_group_isolated kill sleep
. "$FUNCTIONS"
scriptfilepath="$TEST_DIR/aliddns.sh"
echo "AliDDNS startup cleanup refuses unverified PID-reuse signals: PASS"

kill() {
	printf '%s %s\n' "$1" "$2" >> "$KILL_LOG"
	case "$MOCK_KILL_BEHAVIOR:$1" in
		graceful:-TERM|force:-KILL) rm -rf "$PROC_ROOT/$2" ;;
	esac
	return 0
}
FAIL_SLEEP_AFTER=
SLEEP_COUNT=0
sleep() {
	printf '%s\n' "$1" >> "$SLEEP_LOG"
	SLEEP_COUNT=$((SLEEP_COUNT + 1))
	if [ -n "$FAIL_SLEEP_AFTER" ] && [ "$SLEEP_COUNT" -ge "$FAIL_SLEEP_AFTER" ]; then
		return 23
	fi
	return 0
}

# A cooperative keeper exits after TERM and is never sent KILL.
: > "$KILL_LOG"
: > "$SLEEP_LOG"
MOCK_KILL_BEHAVIOR=graceful
aliddns_close
[ ! -e "$PROC_ROOT/101/cmdline" ] || {
	echo "TERM did not remove the cooperative keeper fixture" >&2
	exit 1
}
[ "$(cat "$KILL_LOG")" = "-TERM 101" ] || {
	echo "cooperative stop sent an unexpected signal or targeted a decoy" >&2
	exit 1
}

# An interrupted TERM grace must not authorize early KILL.
mkdir -p "$PROC_ROOT/101"
write_proc_stat 101 1010
printf 'sh\000%s\000keep\000' "$scriptfilepath" > "$PROC_ROOT/101/cmdline"
: > "$KILL_LOG"
: > "$SLEEP_LOG"
SLEEP_COUNT=0
FAIL_SLEEP_AFTER=1
MOCK_KILL_BEHAVIOR=stubborn
stop_status=0
aliddns_stop_keeper || stop_status=$?
[ "$stop_status" -eq 23 ] || {
	echo "TERM wait failure status was hidden: $stop_status" >&2
	exit 1
}
[ "$(cat "$KILL_LOG")" = "-TERM 101" ] || {
	echo "KILL was sent before the TERM grace wait completed" >&2
	exit 1
}
[ -s "$PROC_ROOT/101/cmdline" ] || {
	echo "keeper identity disappeared after a failed TERM wait" >&2
	exit 1
}
[ "$SLEEP_COUNT" -eq 1 ] || {
	echo "TERM wait failure performed additional sleep attempts" >&2
	exit 1
}
echo "AliDDNS interrupted TERM wait refuses premature KILL: PASS"

# An interrupted post-KILL wait remains a failed stop, not a false absence.
mkdir -p "$PROC_ROOT/101"
write_proc_stat 101 1010
printf 'sh\000%s\000keep\000' "$scriptfilepath" > "$PROC_ROOT/101/cmdline"
: > "$KILL_LOG"
: > "$SLEEP_LOG"
SLEEP_COUNT=0
FAIL_SLEEP_AFTER=6
MOCK_KILL_BEHAVIOR=stubborn
stop_status=0
aliddns_stop_keeper || stop_status=$?
[ "$stop_status" -eq 23 ] || {
	echo "post-KILL wait failure status was hidden: $stop_status" >&2
	exit 1
}
[ "$(cat "$KILL_LOG")" = "$(printf '%s\n' '-TERM 101' '-KILL 101')" ] || {
	echo "post-KILL wait failure changed signal ordering" >&2
	exit 1
}
[ -s "$PROC_ROOT/101/cmdline" ] || {
	echo "post-KILL wait failure erased the still-live keeper fixture" >&2
	exit 1
}
[ "$SLEEP_COUNT" -eq 6 ] || {
	echo "post-KILL wait failure did not stop at the failed wait" >&2
	exit 1
}
echo "AliDDNS interrupted post-KILL wait remains an incomplete stop: PASS"
FAIL_SLEEP_AFTER=

# A keeper ignoring TERM is escalated only after the five-second grace period.
mkdir -p "$PROC_ROOT/101"
write_proc_stat 101 1010
printf 'sh\000%s\000keep\000' "$scriptfilepath" > "$PROC_ROOT/101/cmdline"
: > "$KILL_LOG"
: > "$SLEEP_LOG"
MOCK_KILL_BEHAVIOR=force
aliddns_stop_keeper
[ "$(cat "$KILL_LOG")" = "$(printf '%s\n' '-TERM 101' '-KILL 101')" ] || {
	echo "TERM/KILL escalation did not remain scoped to the exact keeper" >&2
	exit 1
}
[ "$(wc -l < "$SLEEP_LOG" | tr -d ' ')" -eq 5 ] || {
	echo "TERM grace wait was not bounded to five one-second intervals" >&2
	exit 1
}
echo "AliDDNS keeper stop uses TERM grace then bounded KILL postcondition: PASS"

# An unkillable matching process must fail the close gate; restart must not
# mutate service state or dispatch a replacement keeper.
mkdir -p "$PROC_ROOT/101"
write_proc_stat 101 1010
printf 'sh\000%s\000keep\000' "$scriptfilepath" > "$PROC_ROOT/101/cmdline"
: > "$KILL_LOG"
: > "$SLEEP_LOG"
: > "$ACTION_LOG"
MOCK_KILL_BEHAVIOR=stubborn
action_status=0
aliddns_lifecycle_control_start || action_status=$?
[ "$action_status" -ne 0 ] || {
	echo "restart accepted a keeper that survived TERM and KILL" >&2
	exit 1
}
[ ! -s "$ACTION_LOG" ] || {
	echo "restart mutated NVRAM or dispatched start after failed stop" >&2
	exit 1
}
[ "$(cat "$KILL_LOG")" = "$(printf '%s\n' '-TERM 101' '-KILL 101')" ] || {
	echo "failed stop signalled a process outside the exact keeper identity" >&2
	exit 1
}
[ "$(wc -l < "$SLEEP_LOG" | tr -d ' ')" -eq 7 ] || {
	echo "failed stop did not enforce its bounded TERM and KILL windows" >&2
	exit 1
}
echo "AliDDNS restart refuses to launch when keeper remains alive: PASS"


# A process-group number is not itself a stable identity. The original leader
# may exit while a worker remains; after every original member exits, a new
# process group can reuse the number and must not receive the old KILL.
write_proc_group_stat() {
	proc_group_pid="$1"
	proc_group_start="$2"
	proc_group_pgid="$3"
	proc_group_sid="$4"
	mkdir -p "$PROC_ROOT/$proc_group_pid"
	printf '%s (sh) S 1 %s %s 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 %s\n' \
		"$proc_group_pid" "$proc_group_pgid" "$proc_group_sid" "$proc_group_start" \
		> "$PROC_ROOT/$proc_group_pid/stat"
}
write_proc_group_stat 201 2010 201 201
write_proc_group_stat 202 2020 201 201
write_proc_group_stat 203 2030 203 203
aliddns_keeper_group_isolated 201 "$PROC_ROOT" || {
	echo "private process-group identity was not recognized" >&2
	exit 1
}
aliddns_keeper_group_members_snapshot 201 "$PROC_ROOT" || {
	echo "original process-group member snapshot failed" >&2
	exit 1
}
ORIGINAL_GROUP_MEMBERS=$ALIDDNS_KEEPER_GROUP_MEMBER_IDS
[ "$ORIGINAL_GROUP_MEMBERS" = "201.2010,202.2020" ] || {
	echo "unexpected original process-group member snapshot: $ORIGINAL_GROUP_MEMBERS" >&2
	exit 1
}
echo "AliDDNS process-group snapshot extracts numeric PID from /proc stat path: PASS"
rm -rf "$PROC_ROOT/201"
aliddns_keeper_group_has_original_member 201 "$PROC_ROOT" "$ORIGINAL_GROUP_MEMBERS" || {
	echo "original worker was not retained as an identity anchor after its leader exited" >&2
	exit 1
}

# Recreate the PGID leader with a different PID generation after all original
# members have gone. kill -0 sees a live group, but no saved token belongs to it.
rm -rf "$PROC_ROOT/202"
write_proc_group_stat 201 9910 201 201
ALIDDNS_KEEPER_STOP_PROC_ROOT=$PROC_ROOT
ALIDDNS_KEEPER_STOP_GROUP_PIDS=201
ALIDDNS_KEEPER_STOP_GROUP_IDENTITIES="201:$ORIGINAL_GROUP_MEMBERS"
ALIDDNS_KEEPER_STOP_LEGACY_PIDS=""
ALIDDNS_KEEPER_STOP_PENDING_GROUPS=""
ALIDDNS_KEEPER_STOP_PENDING_PIDS=""
: > "$KILL_LOG"
kill() {
	case "$1:$2" in
		-0:-201) return 0 ;;
	esac
	printf '%s %s\n' "$1" "$2" >> "$KILL_LOG"
	return 0
}
group_refresh_status=0
aliddns_keeper_stop_refresh_pending || group_refresh_status=$?
[ "$group_refresh_status" -eq 2 ] || {
	echo "recycled PGID returned $group_refresh_status instead of UNKNOWN" >&2
	exit 1
}
[ -z "$ALIDDNS_KEEPER_STOP_PENDING_GROUPS" ] || {
	echo "recycled PGID was published as a pending original group" >&2
	exit 1
}
ALIDDNS_KEEPER_STOP_PENDING_GROUPS="201:$ORIGINAL_GROUP_MEMBERS"
group_signal_status=0
aliddns_keeper_stop_signal_pending KILL || group_signal_status=$?
[ "$group_signal_status" -eq 2 ] || {
	echo "recycled PGID signal attempt returned $group_signal_status instead of UNKNOWN" >&2
	exit 1
}
[ ! -s "$KILL_LOG" ] || {
	echo "recycled PGID received a signal: $(cat "$KILL_LOG")" >&2
	exit 1
}
unset -f kill
echo "AliDDNS process-group signal rejects recycled PGID without an original member: PASS"
