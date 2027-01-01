#!/bin/bash
set -euo pipefail
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../../../.." && pwd)
TEST_TMP=$(mktemp -d "${TMPDIR:-/tmp}/redsocks-restart.XXXXXX")
trap 'rm -rf "$TEST_TMP"' EXIT HUP INT TERM
set -- "" "" ""
RED_SOCKS_TEST_MODE=1
. "$ROOT/trunk/user/redsocks/redsocks.sh"
REDSOCKS_DIR="$TEST_TMP/config"
REDSOCKS_CONF="$REDSOCKS_DIR/redsocks.conf"
BINARY_PATH="$TEST_TMP/redsocks"
mkdir -p "$REDSOCKS_DIR"
: > "$BINARY_PATH"
chmod 755 "$BINARY_PATH"
mock_process_state=running
mock_stop_count=0
mock_launch_count=0
redsocks_process_state()
{
	redsocks_pids=()
	redsocks_identity_start=()
	case "$mock_process_state" in
		running) redsocks_pids=(4242); redsocks_identity_start[4242]=123; return 0 ;;
		absent) return 1 ;;
		*) return 2 ;;
	esac
}
func_stop()
{
	mock_stop_count=$((mock_stop_count + 1))
	mock_process_state=absent
	return 0
}
func_redsocks()
{
	mock_launch_count=$((mock_launch_count + 1))
	mock_process_state=running
	return 0
}
redsocks_wait_started() { [ "$mock_process_state" = running ]; }
fail() { echo "FAIL: $*" >&2; exit 1; }

# Missing config with no replacement endpoint must not stop a live daemon.
rm -f "$REDSOCKS_CONF"
mock_process_state=running; mock_stop_count=0; mock_launch_count=0
ARG2=; ARG3=
if func_restart; then fail "restart accepted missing config"; else status=$?; fi
[ "$status" -eq 1 ] && [ "$mock_process_state" = running ] &&
[ "$mock_stop_count" -eq 0 ] && [ "$mock_launch_count" -eq 0 ] ||
fail "missing-config restart stopped or relaunched the live daemon"

# A symlink config is rejected before func_start's internal stop/start.
external_config="$TEST_TMP/external.conf"
printf 'existing config\n' > "$external_config"
ln -s "$external_config" "$REDSOCKS_CONF"
mock_process_state=running; mock_stop_count=0; mock_launch_count=0
if func_restart; then fail "restart accepted symlink config"; else status=$?; fi
[ "$status" -ne 0 ] && [ "$mock_process_state" = running ] &&
[ "$mock_stop_count" -eq 0 ] && [ "$mock_launch_count" -eq 0 ] ||
fail "unsafe config path caused teardown or launch"

# Invalid replacement arguments must fail before func_start stops the daemon.
rm -f "$REDSOCKS_CONF"
ARG2=999.1.1.1; ARG3=1080
mock_process_state=running; mock_stop_count=0; mock_launch_count=0
if func_restart; then fail "restart accepted invalid replacement IPv4"; else status=$?; fi
[ "$status" -eq 2 ] && [ "$mock_process_state" = running ] &&
[ "$mock_stop_count" -eq 0 ] && [ "$mock_launch_count" -eq 0 ] ||
fail "invalid replacement settings stopped or relaunched the live daemon"

# Invalid replacement port is also rejected before touching a live daemon.
ARG2=192.0.2.1; ARG3=65536
mock_process_state=running; mock_stop_count=0; mock_launch_count=0
if func_restart; then fail "restart accepted an out-of-range replacement port"; else status=$?; fi
[ "$status" -eq 2 ] && [ "$mock_process_state" = running ] &&
[ "$mock_stop_count" -eq 0 ] && [ "$mock_launch_count" -eq 0 ] ||
fail "invalid replacement port stopped or relaunched the live daemon"

# Missing or non-executable replacement binaries must be rejected before
# stopping a healthy daemon, even when a valid config already exists.
ARG2=; ARG3=
printf 'valid config\\n' > "$REDSOCKS_CONF"
valid_binary="$BINARY_PATH"
BINARY_PATH="$TEST_TMP/missing/redsocks"
mock_process_state=running; mock_stop_count=0; mock_launch_count=0
if func_restart; then fail "restart accepted missing executable"; else status=$?; fi
[ "$status" -eq 127 ] && [ "$mock_process_state" = running ] &&
[ "$mock_stop_count" -eq 0 ] && [ "$mock_launch_count" -eq 0 ] ||
fail "missing executable stopped or relaunched the live daemon"

BINARY_PATH="$TEST_TMP/non-executable/redsocks"
mkdir -p "$TEST_TMP/non-executable"
: > "$BINARY_PATH"
chmod 644 "$BINARY_PATH"
mock_process_state=running; mock_stop_count=0; mock_launch_count=0
if func_restart; then fail "restart accepted non-executable binary"; else status=$?; fi
[ "$status" -eq 127 ] && [ "$mock_process_state" = running ] &&
[ "$mock_stop_count" -eq 0 ] && [ "$mock_launch_count" -eq 0 ] ||
fail "non-executable binary stopped or relaunched the live daemon"
BINARY_PATH="$valid_binary"

# UNKNOWN process inventory must fail closed before teardown or launch.
ARG2=; ARG3=
printf 'valid config\\n' > "$REDSOCKS_CONF"
mock_process_state=unknown; mock_stop_count=0; mock_launch_count=0
if func_restart; then fail "restart accepted UNKNOWN process inventory"; else status=$?; fi
[ "$status" -ne 0 ] && [ "$mock_process_state" = unknown ] &&
[ "$mock_stop_count" -eq 0 ] && [ "$mock_launch_count" -eq 0 ] ||
fail "UNKNOWN inventory allowed stop or launch"

# Valid existing config still performs exactly one stop and one launch.
ARG2=; ARG3=
printf 'valid config\n' > "$REDSOCKS_CONF"
mock_process_state=running; mock_stop_count=0; mock_launch_count=0
func_restart || fail "valid config restart failed"
[ "$mock_process_state" = running ] && [ "$mock_stop_count" -eq 1 ] &&
[ "$mock_launch_count" -eq 1 ] ||
fail "valid restart did not stop and relaunch exactly once"
echo "Redsocks restart rejects missing/unsafe config before teardown and preserves normal restart: PASS"
