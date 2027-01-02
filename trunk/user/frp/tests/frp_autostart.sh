#!/bin/sh
# Host regression for FRPC/FRPS-only boot activation.
set -eu
repo_root=$(CDPATH= cd -- "$(dirname "$0")/../../../.." && pwd)
test_root=$(mktemp -d /tmp/frp-autostart-test.XXXXXX)
trap 'rm -rf "$test_root"' EXIT HUP INT TERM
autostart="$repo_root/trunk/user/scripts/files/usr/bin/autostart.sh"
functions="$test_root/frp-autostart-functions.sh"

# Extract only the production FRP helper functions; the full boot script
# includes network waits and unrelated services that are outside this fixture.
sed -n '/^autostart_nvram_read()$/,/^}/p; /^frp_launch()$/,/^}/p; /^frp_autostart()$/,/^}/p' "$autostart" > "$functions"
[ -s "$functions" ] || { echo "FRP autostart helper extraction failed" >&2; exit 1; }
. "$functions"

TEST_NVRAM_SNAPSHOT='MA==:MA=='
TEST_NVRAM_SNAPSHOT_FAIL=0
START_CALLS=0
LOG_CALLS=0
TEST_NVRAM_FAIL_STATUS=9
TEST_NVRAM_READ_LOG="$test_root/nvram-reads"
: > "$TEST_NVRAM_READ_LOG"
LOG_MESSAGES=
nvram()
{
	[ "${1:-}" = get_snapshot_checked ] && [ "${2:-}" = -- ] &&
		[ "$#" -eq 4 ] && [ "$3" = frpc_enable ] &&
		[ "$4" = frps_enable ] || return 2
	printf '%s %s\n' "$3" "$4" >> "$TEST_NVRAM_READ_LOG"
	[ "$TEST_NVRAM_SNAPSHOT_FAIL" = 0 ] || return "$TEST_NVRAM_FAIL_STATUS"
	printf '%s\n' "$TEST_NVRAM_SNAPSHOT"
}
logger()
{
	LOG_CALLS=$((LOG_CALLS + 1))
	LOG_MESSAGES="$LOG_MESSAGES$*\n"
}
frp_launch()
{
	START_CALLS=$((START_CALLS + 1))
	return 0
}
fail() { echo "FRP autostart regression: FAIL: $*" >&2; exit 1; }
expect_calls()
{
	label=$1
	expected=$2
	: > "$TEST_NVRAM_READ_LOG"
	frp_autostart || fail "$label: autostart returned failure"
	[ "$START_CALLS" -eq "$expected" ] ||
		fail "$label: expected $expected launch(es), got $START_CALLS"
	[ "$(cat "$TEST_NVRAM_READ_LOG")" = "frpc_enable frps_enable" ] ||
		fail "$label: FRP selectors were not read in one transaction"
}

expect_calls "both services disabled" 0
[ "$LOG_CALLS" -eq 0 ] || fail "disabled FRP unexpectedly logged a launch"

TEST_FRPC_ENABLE=1
expect_calls "client-only configuration" 1
[ "$LOG_CALLS" -eq 1 ] || fail "client-only launch log count mismatch"

TEST_FRPC_ENABLE=0
TEST_FRPS_ENABLE=1
expect_calls "server-only configuration" 2
[ "$LOG_CALLS" -eq 2 ] || fail "server-only launch log count mismatch"

TEST_FRPC_ENABLE=1
expect_calls "both services enabled" 3
[ "$LOG_CALLS" -eq 3 ] || fail "combined launch log count mismatch"

# An unreadable or malformed snapshot must never authorize a boot launch.
TEST_NVRAM_SNAPSHOT_FAIL=1
: > "$TEST_NVRAM_READ_LOG"
before_calls=$START_CALLS
if frp_autostart; then fail "snapshot read failure was treated as disabled FRP"; else read_status=$?; fi
[ "$read_status" -eq 9 ] || fail "snapshot read failure status was not preserved"
[ "$START_CALLS" -eq "$before_calls" ] || fail "FRP launched with unknown role state"
[ "$(cat "$TEST_NVRAM_READ_LOG")" = "frpc_enable frps_enable" ] ||
	fail "snapshot failure was retried as per-key reads"
case "$LOG_MESSAGES" in *"FRP enable snapshot read failed (status=9)"*) ;; *) fail "snapshot error status was not logged" ;; esac

TEST_NVRAM_SNAPSHOT_FAIL=0
TEST_NVRAM_SNAPSHOT='MQ==:-'
: > "$TEST_NVRAM_READ_LOG"
if frp_autostart; then fail "missing FRPS selector was accepted"; else read_status=$?; fi
[ "$read_status" -eq 1 ] || fail "malformed selector status was not reported"
[ "$START_CALLS" -eq "$before_calls" ] || fail "FRP launched with an invalid role selector"
[ "$(cat "$TEST_NVRAM_READ_LOG")" = "frpc_enable frps_enable" ] ||
	fail "invalid snapshot triggered additional reads"

echo "FRP boot reads both roles atomically and fails closed on snapshot errors: PASS"

echo "FRP boot starts client-only, server-only and combined configurations exactly once: PASS"
