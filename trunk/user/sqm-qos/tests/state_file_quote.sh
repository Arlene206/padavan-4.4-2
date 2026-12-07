#!/bin/sh
set -eu
TEST_DIR=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
TMP_DIR=$(mktemp -d "${TMPDIR:-/tmp}/sqm-state-quote.XXXXXX")
trap 'rm -rf "$TMP_DIR"' EXIT HUP INT TERM
fail() { echo "FAIL: $*" >&2; exit 1; }
WRITER="$TMP_DIR/write-state-file.sh"
awk '
    $0 == "write_state_file() {" { capture = 1 }
    capture { print }
    capture && $0 == "}" { exit }
' "$TEST_DIR/../files/usr/lib/sqm/functions.sh" > "$WRITER"
[ -s "$WRITER" ] || fail "could not extract production state-file writer"
. "$WRITER"
STATE_FILE="$TMP_DIR/state file"
INJECTION_MARKER="$TMP_DIR/injected"
EXPECTED_IFACE="lo\"; : > \"$INJECTION_MARKER\"; #"
EXPECTED_SCRIPT="piece'of'cake.qos"
EXPECTED_OPTS='--cake-option "quoted" $(touch "'$INJECTION_MARKER'") \
second line'
EXPECTED_TRAILING=$(printf 'line one\nline two\n\nEND')
EXPECTED_TRAILING=${EXPECTED_TRAILING%END}
IFACE=$EXPECTED_IFACE
SCRIPT=$EXPECTED_SCRIPT
IQDISC_OPTS=$EXPECTED_OPTS
MULTILINE=$EXPECTED_TRAILING
COLLISION_FILE="$STATE_FILE.tmp.$$.0"
printf 'reserved\n' > "$COLLISION_FILE"
write_state_file "$STATE_FILE" IFACE SCRIPT IQDISC_OPTS MULTILINE ||
    fail "state-file writer rejected valid shell data"
[ ! -e "$INJECTION_MARKER" ] || fail "writer executed data while serializing it"
(
    . "$STATE_FILE"
    [ "$IFACE" = "$EXPECTED_IFACE" ] || exit 11
    [ "$SCRIPT" = "$EXPECTED_SCRIPT" ] || exit 12
    [ "$IQDISC_OPTS" = "$EXPECTED_OPTS" ] || exit 13
    [ "$MULTILINE" = "$EXPECTED_TRAILING" ] || exit 14
) || fail "sourced state file did not restore exact values"
[ ! -e "$INJECTION_MARKER" ] || fail "sourcing state file executed serialized data"
[ "$(stat -c %a "$STATE_FILE")" = 600 ] || fail "state snapshot mode is not 0600"
[ "$(cat "$COLLISION_FILE")" = reserved ] || fail "writer clobbered an occupied temporary path"
rm -f "$COLLISION_FILE"

# An injected serialization failure must not truncate the last-good snapshot.
printf 'last-known-good\n' > "$STATE_FILE"
sed() { return 29; }
if write_state_file "$STATE_FILE" IFACE; then
    fail "serialization failure was accepted"
fi
unset -f sed
[ "$(cat "$STATE_FILE")" = last-known-good ] || fail "failed serialization replaced the last-good snapshot"
[ "$(find "$TMP_DIR" -maxdepth 1 -name 'state file.tmp.*' | wc -l)" -eq 0 ] || fail "serialization failure left a temporary file"

# An injected rename failure must preserve the same complete snapshot.
mv() { return 31; }
if write_state_file "$STATE_FILE" IFACE; then
    fail "rename failure was accepted"
fi
unset -f mv
[ "$(cat "$STATE_FILE")" = last-known-good ] || fail "rename failure replaced the last-good snapshot"
[ "$(find "$TMP_DIR" -maxdepth 1 -name 'state file.tmp.*' | wc -l)" -eq 0 ] || fail "rename failure left a temporary file"

if write_state_file "$TMP_DIR/invalid" 'IFACE;touch'; then
    fail "invalid variable name was accepted"
fi
[ ! -e "$INJECTION_MARKER" ] || fail "invalid variable name executed data"
echo "SQM state writer safely quotes, atomically publishes and preserves last-good snapshots: PASS"
