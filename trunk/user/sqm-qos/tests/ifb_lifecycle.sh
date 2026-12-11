#!/bin/sh
set -eu

TEST_DIR=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
TMP_DIR=$(mktemp -d "${TMPDIR:-/tmp}/sqm-ifb.XXXXXX")
trap 'rm -rf "$TMP_DIR"' EXIT HUP INT TERM

BIN_DIR="$TMP_DIR/bin"
EVENT_LOG="$TMP_DIR/events"
mkdir -p "$BIN_DIR"
export EVENT_LOG

cat > "$BIN_DIR/ip" <<'EOF_IP'
#!/bin/sh
printf 'IP:%s\n' "$*" >> "$EVENT_LOG"
case "${FAIL_IP_ADD:-0}" in
    ''|0) ;;
    *) exit "$FAIL_IP_ADD" ;;
esac
EOF_IP

cat > "$BIN_DIR/tc" <<'EOF_TC'
#!/bin/sh
# No ingress filter means no IFB is currently associated with this device.
exit 0
EOF_TC
chmod 755 "$BIN_DIR/ip" "$BIN_DIR/tc"

IP="$BIN_DIR/ip"
TC_BINARY="$BIN_DIR/tc"
OUTPUT_TARGET=/dev/null
. "$TEST_DIR/../files/usr/lib/sqm/functions.sh"

# Keep diagnostics out of the assertions; the test only cares about status
# and whether a false-success interface name escaped through stdout.
sqm_debug() { :; }
sqm_error() { :; }
sqm_warn() { :; }

fail() {
    echo "FAIL: $*" >&2
    exit 1
}

expect_ip_add() {
    grep -Fqx 'IP:link add name ifb4eth0 type ifb' "$EVENT_LOG" ||
        fail "IFB creation command was not executed"
}

# create_ifb must return the actual ip(8) status, not the status of a later
# shell assignment.
: > "$EVENT_LOG"
if output=$(FAIL_IP_ADD=41 create_ifb ifb4eth0); then actual=0; else actual=$?; fi
[ "$actual" -eq 41 ] || fail "create_ifb status=$actual expected=41"
[ -z "$output" ] || fail "create_ifb unexpectedly wrote output"
expect_ip_add

# A failed create must not emit a name that callers can mistake for a device.
: > "$EVENT_LOG"
if output=$(FAIL_IP_ADD=42 create_new_ifb_for_if eth0); then actual=0; else actual=$?; fi
[ "$actual" -eq 42 ] || fail "create_new_ifb_for_if status=$actual expected=42"
[ -z "$output" ] || fail "failed IFB create published '$output'"
expect_ip_add

# get_ifb_for_if must preserve the creation failure rather than returning an
# empty or fabricated interface name with status zero.
: > "$EVENT_LOG"
if output=$(FAIL_IP_ADD=43 get_ifb_for_if eth0); then actual=0; else actual=$?; fi
[ "$actual" -eq 43 ] || fail "get_ifb_for_if status=$actual expected=43"
[ -z "$output" ] || fail "failed IFB lookup published '$output'"
expect_ip_add

# The profile-facing helper also propagates the error and leaves DEV empty.
unset DEV || :
: > "$EVENT_LOG"
if FAIL_IP_ADD=44 sqm_prepare_ifb eth0; then actual=0; else actual=$?; fi
[ "$actual" -eq 44 ] || fail "sqm_prepare_ifb status=$actual expected=44"
[ -z "${DEV:-}" ] || fail "failed IFB prepare left DEV='$DEV'"
expect_ip_add

# Successful creation returns the actual IFB and publishes it to DEV.
unset DEV || :
: > "$EVENT_LOG"
sqm_prepare_ifb eth0
[ "$DEV" = "ifb4eth0" ] || fail "successful IFB prepare produced DEV='$DEV'"
expect_ip_add

# A supplied valid DEV is reused without creating another IFB.
DEV=ifb9
: > "$EVENT_LOG"
sqm_prepare_ifb eth0
[ "$DEV" = "ifb9" ] || fail "existing DEV was changed"
if grep -q '^IP:' "$EVENT_LOG"; then
    fail "existing DEV triggered an unnecessary IFB create"
fi

# Invalid supplied device names are rejected before any command execution.
DEV='../bad'
: > "$EVENT_LOG"
if sqm_prepare_ifb eth0; then actual=0; else actual=$?; fi
[ "$actual" -eq 1 ] || fail "invalid DEV status=$actual expected=1"
if grep -q '^IP:' "$EVENT_LOG"; then
    fail "invalid DEV reached the IP command"
fi

# Every shipped profile must gate IFB allocation on ingress shaping and
# propagate helper failure before configuring ingress qdiscs.
for profile in \
    layer_cake.qos piece_of_cake.qos simple.qos simplest.qos simplest_tbf.qos; do
    profile_file="$TEST_DIR/../files/usr/lib/sqm/$profile"
    grep -Fq 'sqm_prepare_ifb "$IFACE" || return $?' "$profile_file" ||
        fail "$profile is missing checked IFB preparation"
    grep -Fq 'if [ "$DOWNLINK" -ne 0 ]; then' "$profile_file" ||
        fail "$profile does not scope IFB allocation to ingress shaping"
    if grep -Fq '[ -z "$DEV" ] && DEV=$( get_ifb_for_if' "$profile_file"; then
        fail "$profile retains unchecked IFB allocation"
    fi
done

echo "SQM IFB creation status and ingress preparation regressions: PASS"
