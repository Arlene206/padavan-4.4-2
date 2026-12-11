#!/bin/sh
set -eu

TEST_DIR=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
TMP_DIR=$(mktemp -d "${TMPDIR:-/tmp}/sqm-start-status.XXXXXX")
trap 'rm -rf "$TMP_DIR"' EXIT HUP INT TERM

SQM_LIB_DIR="$TMP_DIR/lib"
SQM_STATE_DIR="$TMP_DIR/state"
EVENT_LOG="$TMP_DIR/events"
mkdir -p "$SQM_LIB_DIR" "$SQM_STATE_DIR"

cat > "$TMP_DIR/sqm.conf" <<EOF_CONF
SQM_LIB_DIR="$SQM_LIB_DIR"
SQM_STATE_DIR="$SQM_STATE_DIR"
EOF_CONF

cat > "$SQM_LIB_DIR/functions.sh" <<'EOF_FUNCTIONS'
sqm_error() {
    printf 'ERROR:%s\n' "$*" >> "$EVENT_LOG"
}
sqm_log() {
    printf 'LOG:%s\n' "$*" >> "$EVENT_LOG"
}
sqm_trace() {
    :
}
get_ifb_associated_with_if() {
    case "${IFB_ASSOCIATED_MODE:-found}" in
        found) printf 'ifb-existing\n' ;;
        missing) : ;;
        fail) return "${IFB_ASSOCIATED_STATUS:-46}" ;;
    esac
}
ifb_name() {
    printf 'IFB_NAME:%s\n' "$1" >> "$EVENT_LOG"
    printf 'ifb4%s\n' "$1"
}
write_state_file() {
    state_file=$1
    printf 'STATE_WRITE:%s\n' "$state_file" >> "$EVENT_LOG"
    case "${WRITE_STATE_MODE:-success}" in
        partial-fail)
            printf 'partial\n' > "$state_file"
            return 23
            ;;
        fail)
            return 23
            ;;
        success)
            printf 'IFACE=%s\nSCRIPT=%s\n' "$IFACE" "$SCRIPT" > "$state_file"
            ;;
        *)
            return 24
            ;;
    esac
}
EOF_FUNCTIONS

for validator in sqm_iface_name_is_valid sqm_qos_script_name_is_valid; do
    awk -v signature="$validator() {" '
        $0 == signature { capture = 1 }
        capture { print }
        capture && $0 == "}" { exit }
    ' "$TEST_DIR/../files/usr/lib/sqm/functions.sh" >> "$SQM_LIB_DIR/functions.sh"
done
cat > "$SQM_LIB_DIR/defaults.sh" <<'EOF_DEFAULTS'
ALL_SQM_VARS=IFACE
EOF_DEFAULTS

cat > "$SQM_LIB_DIR/test.qos" <<'EOF_SHAPER'
sqm_start() {
    printf 'START\n' >> "$EVENT_LOG"
    case "${SQM_START_MODE:-success}" in
        success) DEV=ifb4lo; return 0 ;;
        fail) DEV=ifb4lo; return 17 ;;
        fail-no-dev) unset DEV; return 17 ;;
        *) return 18 ;;
    esac
}
sqm_stop() {
    printf 'CLEANUP:%s\n' "${CUR_IFB:-unset}" >> "$EVENT_LOG"
    return "${SQM_CLEANUP_STATUS:-0}"
}
EOF_SHAPER

if [ ! -d /sys/class/net/lo ]; then
    echo "FAIL: test requires the Linux loopback interface" >&2
    exit 1
fi

sed "s|^\\. /etc_ro/sqm.conf$|. \"$TMP_DIR/sqm.conf\"|" \
    "$TEST_DIR/../files/usr/lib/sqm/start-sqm" > "$TMP_DIR/start-sqm"
chmod 755 "$TMP_DIR/start-sqm"

fail() {
    echo "FAIL: $*" >&2
    exit 1
}

run_start() {
    expected_status=$1
    start_mode=$2
    write_mode=$3
    cleanup_status=$4
    associated_mode=$5
    rm -f "$SQM_STATE_DIR/lo.state"
    : > "$EVENT_LOG"

    if IFACE=lo SCRIPT=test.qos EVENT_LOG="$EVENT_LOG" \
        SQM_START_MODE="$start_mode" WRITE_STATE_MODE="$write_mode" \
        SQM_CLEANUP_STATUS="$cleanup_status" IFB_ASSOCIATED_MODE="$associated_mode" \
        /bin/sh "$TMP_DIR/start-sqm"; then
        actual_status=0
    else
        actual_status=$?
    fi

    [ "$actual_status" -eq "$expected_status" ] || \
        fail "start status=$actual_status expected=$expected_status"
}

# State is durable before qdisc changes. If rollback fails, keep the snapshot
# so the next serialized stop/restart can still identify the shaper.
run_start 17 fail success 31 found
grep -q '^STATE_WRITE:' "$EVENT_LOG" || fail "recovery snapshot was not written"
grep -q '^START$' "$EVENT_LOG" || fail "shaper start was not invoked"
write_line=$(grep -n '^STATE_WRITE:' "$EVENT_LOG" | cut -d: -f1)
start_line=$(grep -n '^START$' "$EVENT_LOG" | cut -d: -f1)
[ "$write_line" -lt "$start_line" ] || fail "state snapshot was written after qdisc mutation"
grep -q '^CLEANUP:ifb4lo$' "$EVENT_LOG" || fail "cleanup lost the IFB selected by the shaper"
grep -q 'Failed to start SQM on lo (status=17)' "$EVENT_LOG" || \
    fail "original shaper failure status was not recorded"
grep -q 'retaining recovery marker' "$EVENT_LOG" || fail "cleanup failure was not reported"
[ -f "$SQM_STATE_DIR/lo.state" ] || fail "failed cleanup discarded the recovery state"
grep -q '^IFACE=lo$' "$SQM_STATE_DIR/lo.state" || fail "recovery marker lost IFACE"
grep -q '^SCRIPT=test.qos$' "$SQM_STATE_DIR/lo.state" || fail "recovery marker lost SCRIPT"

# Successful cleanup removes the pre-published snapshot.
run_start 17 fail success 0 found
grep -q '^CLEANUP:ifb4lo$' "$EVENT_LOG" || fail "successful rollback was not attempted"
[ ! -e "$SQM_STATE_DIR/lo.state" ] || fail "successful rollback retained an inactive marker"

# If the shaper failed before selecting DEV, discover an existing IFB.
run_start 17 fail-no-dev success 0 found
grep -q '^CLEANUP:ifb-existing$' "$EVENT_LOG" || fail "cleanup did not discover an existing IFB"

# If discovery finds no association, use the interface-derived IFB name.
run_start 17 fail-no-dev success 0 missing
grep -q '^CLEANUP:ifb4lo
run_start 23 success partial-fail 0 found
! grep -q '^START$' "$EVENT_LOG" || fail "state-write failure still changed qdiscs"
! grep -q '^CLEANUP:' "$EVENT_LOG" || fail "state-write failure ran unnecessary shaper rollback"
grep -q 'Failed to prepare SQM state file on lo (status=23)' "$EVENT_LOG" || \
    fail "pre-start state-file write failure was not recorded"
[ ! -e "$SQM_STATE_DIR/lo.state" ] || fail "partial state file survived failed preparation"

# A successful start has its recovery snapshot before the shaper runs.
run_start 0 success success 0 found
grep -q '^START$' "$EVENT_LOG" || fail "shaper start was not invoked"
! grep -q '^CLEANUP:' "$EVENT_LOG" || fail "successful start unexpectedly ran rollback"
[ -f "$SQM_STATE_DIR/lo.state" ] || fail "successful start did not publish state"
write_line=$(grep -n '^STATE_WRITE:' "$EVENT_LOG" | cut -d: -f1)
start_line=$(grep -n '^START$' "$EVENT_LOG" | cut -d: -f1)
[ "$write_line" -lt "$start_line" ] || fail "successful start did not pre-publish state"
grep -q 'was started on lo successfully' "$EVENT_LOG" || \
    fail "successful start message missing"

echo "SQM failed-start rollback preserves recovery state when cleanup fails: PASS"

# Interface and shaper selectors are path components, never permission to
# escape SQM_STATE_DIR or source a script outside SQM_LIB_DIR.
mkdir -p "$TMP_DIR/net"
INJECTION_MARKER="$TMP_DIR/invalid-script-sourced"
export INJECTION_MARKER
cat > "$TMP_DIR/evil.qos" <<'EOF_EVIL'
: > "$INJECTION_MARKER"
sqm_start() { return 0; }
EOF_EVIL
if IFACE=../net/lo SCRIPT=test.qos EVENT_LOG="$EVENT_LOG" /bin/sh "$TMP_DIR/start-sqm"; then
    invalid_iface_status=0
else
    invalid_iface_status=$?
fi
[ "$invalid_iface_status" -eq 2 ] || fail "path-like IFACE status=$invalid_iface_status expected=2"
[ ! -e "$TMP_DIR/net/lo.state" ] || fail "path-like IFACE wrote state outside SQM_STATE_DIR"
if IFACE=lo SCRIPT=../evil.qos EVENT_LOG="$EVENT_LOG" /bin/sh "$TMP_DIR/start-sqm"; then
    invalid_script_status=0
else
    invalid_script_status=$?
fi
[ "$invalid_script_status" -eq 2 ] || fail "path-like SCRIPT status=$invalid_script_status expected=2"
[ ! -e "$INJECTION_MARKER" ] || fail "path-like SCRIPT sourced a file outside SQM_LIB_DIR"
echo "SQM start rejects interface and shaper-script path traversal: PASS"
 "$EVENT_LOG" || fail "cleanup did not derive the fallback IFB name"

# A failed or unrecognized tc snapshot is not an empty association. Refuse
# destructive rollback rather than guessing the interface-derived IFB name.
run_start 17 fail-no-dev success 0 fail
! grep -q '^CLEANUP:' "$EVENT_LOG" || fail "failed IFB discovery still ran destructive cleanup"
! grep -q '^IFB_NAME:' "$EVENT_LOG" || fail "failed IFB discovery fell back to a guessed IFB name"
grep -q 'Cannot verify IFB association for lo during failed-start rollback (status=46)' "$EVENT_LOG" || \
    fail "failed IFB discovery was not recorded"
[ -f "$SQM_STATE_DIR/lo.state" ] || fail "failed IFB discovery discarded the recovery marker"

# Failure to prepare a state snapshot aborts before invoking the shaper.
run_start 23 success partial-fail 0 found
! grep -q '^START$' "$EVENT_LOG" || fail "state-write failure still changed qdiscs"
! grep -q '^CLEANUP:' "$EVENT_LOG" || fail "state-write failure ran unnecessary shaper rollback"
grep -q 'Failed to prepare SQM state file on lo (status=23)' "$EVENT_LOG" || \
    fail "pre-start state-file write failure was not recorded"
[ ! -e "$SQM_STATE_DIR/lo.state" ] || fail "partial state file survived failed preparation"

# A successful start has its recovery snapshot before the shaper runs.
run_start 0 success success 0 found
grep -q '^START$' "$EVENT_LOG" || fail "shaper start was not invoked"
! grep -q '^CLEANUP:' "$EVENT_LOG" || fail "successful start unexpectedly ran rollback"
[ -f "$SQM_STATE_DIR/lo.state" ] || fail "successful start did not publish state"
write_line=$(grep -n '^STATE_WRITE:' "$EVENT_LOG" | cut -d: -f1)
start_line=$(grep -n '^START$' "$EVENT_LOG" | cut -d: -f1)
[ "$write_line" -lt "$start_line" ] || fail "successful start did not pre-publish state"
grep -q 'was started on lo successfully' "$EVENT_LOG" || \
    fail "successful start message missing"

echo "SQM failed-start rollback preserves recovery state when cleanup fails: PASS"

# Interface and shaper selectors are path components, never permission to
# escape SQM_STATE_DIR or source a script outside SQM_LIB_DIR.
mkdir -p "$TMP_DIR/net"
INJECTION_MARKER="$TMP_DIR/invalid-script-sourced"
export INJECTION_MARKER
cat > "$TMP_DIR/evil.qos" <<'EOF_EVIL'
: > "$INJECTION_MARKER"
sqm_start() { return 0; }
EOF_EVIL
if IFACE=../net/lo SCRIPT=test.qos EVENT_LOG="$EVENT_LOG" /bin/sh "$TMP_DIR/start-sqm"; then
    invalid_iface_status=0
else
    invalid_iface_status=$?
fi
[ "$invalid_iface_status" -eq 2 ] || fail "path-like IFACE status=$invalid_iface_status expected=2"
[ ! -e "$TMP_DIR/net/lo.state" ] || fail "path-like IFACE wrote state outside SQM_STATE_DIR"
if IFACE=lo SCRIPT=../evil.qos EVENT_LOG="$EVENT_LOG" /bin/sh "$TMP_DIR/start-sqm"; then
    invalid_script_status=0
else
    invalid_script_status=$?
fi
[ "$invalid_script_status" -eq 2 ] || fail "path-like SCRIPT status=$invalid_script_status expected=2"
[ ! -e "$INJECTION_MARKER" ] || fail "path-like SCRIPT sourced a file outside SQM_LIB_DIR"
echo "SQM start rejects interface and shaper-script path traversal: PASS"
