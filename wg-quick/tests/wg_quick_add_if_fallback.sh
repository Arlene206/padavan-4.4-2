#!/usr/bin/env bash
set -euo pipefail
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../../../.." && pwd)
SOURCE="$ROOT/trunk/user/wg-quick/src/wg-quick.sh"
TEST_DIR=$(mktemp -d "${TMPDIR:-/tmp}/wg-quick-add-if.XXXXXX")
EXTRACTED="$TEST_DIR/add-if-functions.sh"
EMPTY_PATH="$TEST_DIR/empty-bin"
FALLBACK_PATH="$TEST_DIR/fallback-bin"
EVENTS="$TEST_DIR/events"
trap 'rm -rf "$TEST_DIR"' EXIT HUP INT TERM
mkdir -p "$EMPTY_PATH" "$FALLBACK_PATH"
printf '#!/bin/sh\nexit 0\n' > "$FALLBACK_PATH/wireguard-go"
chmod 755 "$FALLBACK_PATH/wireguard-go"

fail() { echo "WireGuard userspace fallback regression: FAIL: $*" >&2; exit 1; }
if sed '/^[[:space:]]*#/d' "$SOURCE" | grep -Eq '(^|[[:space:]])command[[:space:]]+-v([[:space:]]|$)'; then
  fail "runtime still probes through optional ash command builtin"
fi
grep -Fq 'wg_quick_command_available()' "$SOURCE" || fail "PATH lookup helper missing"
{
  sed -n '/^wg_quick_command_available() {$/,/^}/p' "$SOURCE"
  sed -n '/^wg_quick_kernel_module_available() {$/,/^}/p' "$SOURCE"
  sed -n '/^add_if() {$/,/^}/p' "$SOURCE"
} > "$EXTRACTED"
[ -s "$EXTRACTED" ] || fail "could not extract production helpers"
bash -n "$EXTRACTED" || fail "extracted fallback functions have invalid syntax"

# Fail any attempt to use the optional shell command builtin.
command() { return 127; }
INTERFACE=wg0
cmd() {
  printf '%s\n' "$1" >> "$EVENTS"
  case "$1" in
    "ip link add wg0 type wireguard") return "${WG_TEST_IP_STATUS:-0}" ;;
    "wireguard-go wg0") return "${WG_TEST_USERSPACE_STATUS:-0}" ;;
    *) fail "unexpected command wrapper request: $1" ;;
  esac
}
. "$EXTRACTED"
# Override only the read-only /sys probe for deterministic tests.
wg_quick_kernel_module_available() { [ "${WG_TEST_MODULE_PRESENT:-0}" -eq 1 ]; }

run_case() {
  local label=$1 expected_status=$2 expected_events=$3
  local module_present=$4 ip_status=$5 userspace_status=$6 search_path=$7 actual_status
  : > "$EVENTS"
  if (
    WG_TEST_MODULE_PRESENT="$module_present"
    WG_TEST_IP_STATUS="$ip_status"
    WG_TEST_USERSPACE_STATUS="$userspace_status"
    PATH="$search_path"
    add_if
  ); then actual_status=0; else actual_status=$?; fi
  [ "$actual_status" -eq "$expected_status" ] || fail "$label status $actual_status, expected $expected_status"
  [ "$(<"$EVENTS")" = "$expected_events" ] || fail "$label executed unexpected calls: $(<"$EVENTS")"
}
run_case "kernel interface creation" 0 "ip link add wg0 type wireguard" 0 0 0 "$EMPTY_PATH"
run_case "kernel module already loaded" 47 "ip link add wg0 type wireguard" 1 47 0 "$FALLBACK_PATH"
run_case "userspace implementation missing" 49 "ip link add wg0 type wireguard" 0 49 0 "$EMPTY_PATH"
run_case "userspace fallback without command builtin" 0 "$(printf 'ip link add wg0 type wireguard\nwireguard-go wg0')" 0 51 0 "$FALLBACK_PATH"
run_case "userspace fallback failure propagation" 53 "$(printf 'ip link add wg0 type wireguard\nwireguard-go wg0')" 0 41 53 "$FALLBACK_PATH"
echo "WireGuard userspace fallback, exact status and no-command regression: PASS"
