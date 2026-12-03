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
    esac
}
ifb_name() {
    printf 'ifb4%s\n' "$1"
}
write_state_file() {
    state_file=$1
    case "${WRITE_STATE_MODE:-success}" in
        partial-fail)
            printf 'partial\n' > "$state_file"
            return 23
            ;;
        fail)
            return 23
            ;;
        success)
            printf 'IFACE=%s\n' "$IFACE" > "$state_file"
            ;;
        *)
            return 24
            ;;
    esac
}
EOF_FUNCTIONS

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

# A failed shaper startup must not be converted into a successful start.
run_start 17 fail success 31 found
grep -q '^START
grep -q 'Failed to write SQM state file on lo (status=23)' "$EVENT_LOG" || \
    fail "state-file write failure was not recorded"
[ ! -e "$SQM_STATE_DIR/lo.state" ] || fail "partial state file survived rollback"

# A successful start still publishes its state and does not run rollback.
run_start 0 success success 0
grep -q '^START$' "$EVENT_LOG" || fail "successful shaper start was not invoked"
! grep -q '^CLEANUP:' "$EVENT_LOG" || fail "successful start unexpectedly ran rollback"
[ -f "$SQM_STATE_DIR/lo.state" ] || fail "successful start did not publish state"
grep -q 'was started on lo successfully' "$EVENT_LOG" || \
    fail "successful start message missing"

echo "SQM start failure and partial-state rollback regression: PASS"
 "$EVENT_LOG" || fail "shaper start was not invoked"
grep -q '^CLEANUP:ifb4lo
grep -q 'Failed to write SQM state file on lo (status=23)' "$EVENT_LOG" || \
    fail "state-file write failure was not recorded"
[ ! -e "$SQM_STATE_DIR/lo.state" ] || fail "partial state file survived rollback"

# A successful start still publishes its state and does not run rollback.
run_start 0 success success 0
grep -q '^START$' "$EVENT_LOG" || fail "successful shaper start was not invoked"
! grep -q '^CLEANUP$' "$EVENT_LOG" || fail "successful start unexpectedly ran rollback"
[ -f "$SQM_STATE_DIR/lo.state" ] || fail "successful start did not publish state"
grep -q 'was started on lo successfully' "$EVENT_LOG" || \
    fail "successful start message missing"

echo "SQM start failure and partial-state rollback regression: PASS"
 "$EVENT_LOG" || fail "cleanup lost the IFB selected by the shaper"
grep -q 'Failed to start SQM on lo (status=17)' "$EVENT_LOG" || \
    fail "original shaper failure status was not recorded"
[ ! -e "$SQM_STATE_DIR/lo.state" ] || fail "failed start published a state file"

# If the shaper failed before selecting DEV, discover an existing IFB.
run_start 17 fail-no-dev success 0 found
grep -q '^CLEANUP:ifb-existing
grep -q 'Failed to write SQM state file on lo (status=23)' "$EVENT_LOG" || \
    fail "state-file write failure was not recorded"
[ ! -e "$SQM_STATE_DIR/lo.state" ] || fail "partial state file survived rollback"

# A successful start still publishes its state and does not run rollback.
run_start 0 success success 0
grep -q '^START$' "$EVENT_LOG" || fail "successful shaper start was not invoked"
! grep -q '^CLEANUP$' "$EVENT_LOG" || fail "successful start unexpectedly ran rollback"
[ -f "$SQM_STATE_DIR/lo.state" ] || fail "successful start did not publish state"
grep -q 'was started on lo successfully' "$EVENT_LOG" || \
    fail "successful start message missing"

echo "SQM start failure and partial-state rollback regression: PASS"
 "$EVENT_LOG" || fail "cleanup did not discover an existing IFB"

# If discovery finds no association, use the interface-derived IFB name.
run_start 17 fail-no-dev success 0 missing
grep -q '^CLEANUP:ifb4lo
grep -q 'Failed to write SQM state file on lo (status=23)' "$EVENT_LOG" || \
    fail "state-file write failure was not recorded"
[ ! -e "$SQM_STATE_DIR/lo.state" ] || fail "partial state file survived rollback"

# A successful start still publishes its state and does not run rollback.
run_start 0 success success 0
grep -q '^START$' "$EVENT_LOG" || fail "successful shaper start was not invoked"
! grep -q '^CLEANUP$' "$EVENT_LOG" || fail "successful start unexpectedly ran rollback"
[ -f "$SQM_STATE_DIR/lo.state" ] || fail "successful start did not publish state"
grep -q 'was started on lo successfully' "$EVENT_LOG" || \
    fail "successful start message missing"

echo "SQM start failure and partial-state rollback regression: PASS"
 "$EVENT_LOG" || fail "cleanup did not derive the fallback IFB name"

# A failed state-file write also rolls back the already-started shaper.
run_start 23 success partial-fail 0 found
grep -q '^START
grep -q 'Failed to write SQM state file on lo (status=23)' "$EVENT_LOG" || \
    fail "state-file write failure was not recorded"
[ ! -e "$SQM_STATE_DIR/lo.state" ] || fail "partial state file survived rollback"

# A successful start still publishes its state and does not run rollback.
run_start 0 success success 0
grep -q '^START$' "$EVENT_LOG" || fail "successful shaper start was not invoked"
! grep -q '^CLEANUP$' "$EVENT_LOG" || fail "successful start unexpectedly ran rollback"
[ -f "$SQM_STATE_DIR/lo.state" ] || fail "successful start did not publish state"
grep -q 'was started on lo successfully' "$EVENT_LOG" || \
    fail "successful start message missing"

echo "SQM start failure and partial-state rollback regression: PASS"
 "$EVENT_LOG" || fail "shaper start was not invoked before state write"
grep -q '^CLEANUP:ifb4lo
grep -q 'Failed to write SQM state file on lo (status=23)' "$EVENT_LOG" || \
    fail "state-file write failure was not recorded"
[ ! -e "$SQM_STATE_DIR/lo.state" ] || fail "partial state file survived rollback"

# A successful start still publishes its state and does not run rollback.
run_start 0 success success 0
grep -q '^START$' "$EVENT_LOG" || fail "successful shaper start was not invoked"
! grep -q '^CLEANUP$' "$EVENT_LOG" || fail "successful start unexpectedly ran rollback"
[ -f "$SQM_STATE_DIR/lo.state" ] || fail "successful start did not publish state"
grep -q 'was started on lo successfully' "$EVENT_LOG" || \
    fail "successful start message missing"

echo "SQM start failure and partial-state rollback regression: PASS"
 "$EVENT_LOG" || fail "state-write failure lost the shaper-selected IFB"
grep -q 'Failed to write SQM state file on lo (status=23)' "$EVENT_LOG" || \
    fail "state-file write failure was not recorded"
[ ! -e "$SQM_STATE_DIR/lo.state" ] || fail "partial state file survived rollback"

# A successful start still publishes its state and does not run rollback.
run_start 0 success success 0
grep -q '^START$' "$EVENT_LOG" || fail "successful shaper start was not invoked"
! grep -q '^CLEANUP$' "$EVENT_LOG" || fail "successful start unexpectedly ran rollback"
[ -f "$SQM_STATE_DIR/lo.state" ] || fail "successful start did not publish state"
grep -q 'was started on lo successfully' "$EVENT_LOG" || \
    fail "successful start message missing"

echo "SQM start failure and partial-state rollback regression: PASS"
