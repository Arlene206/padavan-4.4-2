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
IFACE=$EXPECTED_IFACE
SCRIPT=$EXPECTED_SCRIPT
IQDISC_OPTS=$EXPECTED_OPTS
write_state_file "$STATE_FILE" IFACE SCRIPT IQDISC_OPTS ||
    fail "state-file writer rejected valid shell data"
[ ! -e "$INJECTION_MARKER" ] || fail "writer executed data while serializing it"
(
    . "$STATE_FILE"
    [ "$IFACE" = "$EXPECTED_IFACE" ] || exit 11
    [ "$SCRIPT" = "$EXPECTED_SCRIPT" ] || exit 12
    [ "$IQDISC_OPTS" = "$EXPECTED_OPTS" ] || exit 13
) || fail "sourced state file did not restore exact values"
[ ! -e "$INJECTION_MARKER" ] || fail "sourcing state file executed serialized data"
if write_state_file "$TMP_DIR/invalid" 'IFACE;touch'; then
    fail "invalid variable name was accepted"
fi
[ ! -e "$INJECTION_MARKER" ] || fail "invalid variable name executed data"
echo "SQM state writer safely quotes untrusted shell values: PASS"
