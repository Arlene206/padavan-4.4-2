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
printf 'TC:%s\n' "$*" >> "$EVENT_LOG"
printf '%s\n' "${TC_FILTER_OUTPUT:-}"
if [ "${FAIL_TC_STATUS:-0}" -ne 0 ]; then
    exit "$FAIL_TC_STATUS"
fi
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

# A successful tc query with an existing redirect must reuse the parsed
# IFB name without creating another device.
: > "$EVENT_LOG"
if output=$(TC_FILTER_OUTPUT="filter protocol all pref 10 mirred redirect dev ifb4eth0" get_ifb_associated_with_if eth0); then actual=0; else actual=$?; fi
[ "$actual" -eq 0 ] || fail "existing IFB query status=$actual expected=0"
[ "$output" = "ifb4eth0" ] || fail "existing IFB parse returned '$output'"

: > "$EVENT_LOG"
if output=$(TC_FILTER_OUTPUT="filter protocol all pref 10 mirred redirect dev ifb4eth0" get_ifb_for_if eth0); then actual=0; else actual=$?; fi
[ "$actual" -eq 0 ] || fail "existing IFB lookup status=$actual expected=0"
[ "$output" = "ifb4eth0" ] || fail "existing IFB lookup returned '$output'"
if grep -q '^IP:' "$EVENT_LOG"; then
    fail "existing IFB lookup created a duplicate device"
fi

# A failed tc observation is not an empty filter list. Preserve the tc status
# and do not create an IFB when ingress association could not be inspected.
: > "$EVENT_LOG"
if output=$(FAIL_TC_STATUS=46 get_ifb_associated_with_if eth0); then actual=0; else actual=$?; fi
[ "$actual" -eq 46 ] || fail "tc query status=$actual expected=46"
[ -z "$output" ] || fail "failed tc query returned '$output'"

: > "$EVENT_LOG"
if output=$(FAIL_TC_STATUS=47 get_ifb_for_if eth0); then actual=0; else actual=$?; fi
[ "$actual" -eq 47 ] || fail "tc lookup status=$actual expected=47"
[ -z "$output" ] || fail "failed tc lookup returned '$output'"
if grep -q '^IP:' "$EVENT_LOG"; then
    fail "failed tc query triggered IFB creation"
fi

# An unrecognized but non-empty filter result is also UNKNOWN, not proof that
# no IFB is associated. Fail closed and leave the interface untouched.
: > "$EVENT_LOG"
if output=$(TC_FILTER_OUTPUT="filter protocol all pref 10 unknown-action" get_ifb_for_if eth0); then actual=0; else actual=$?; fi
[ "$actual" -eq 1 ] || fail "unparsed tc output status=$actual expected=1"
[ -z "$output" ] || fail "unparsed tc output returned '$output'"
if grep -q '^IP:' "$EVENT_LOG"; then
    fail "unparsed tc output triggered IFB creation"
fi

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

# sqm_stop is best-effort and idempotent. With ingress shaping disabled,
# CUR_IFB is empty; the final optional-device test must not report teardown
# failure merely because no IFB needed deleting.
TC="$BIN_DIR/tc"
IPT_MASK=0xff
IFACE=eth0
CUR_IFB=
ipt() { printf 'IPT:%s\n' "$*" >> "$EVENT_LOG"; return 0; }
: > "$EVENT_LOG"
if sqm_stop; then actual=0; else actual=$?; fi
[ "$actual" -eq 0 ] || fail "sqm_stop without IFB returned status=$actual expected=0"
grep -Fq 'TC:qdisc del dev eth0 ingress' "$EVENT_LOG" ||
    fail "sqm_stop did not remove the interface ingress qdisc"
grep -Fq 'TC:qdisc del dev eth0 root' "$EVENT_LOG" ||
    fail "sqm_stop did not remove the interface root qdisc"
if grep -Fq 'IP:link delete' "$EVENT_LOG"; then
    fail "sqm_stop attempted to delete an IFB when CUR_IFB was empty"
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
