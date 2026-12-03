#!/bin/sh
set -eu

TEST_DIR=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
TMP_DIR=$(mktemp -d "${TMPDIR:-/tmp}/sqm-stop-status.XXXXXX")
trap 'rm -rf "$TMP_DIR"' EXIT HUP INT TERM

SQM_LIB_DIR="$TMP_DIR/lib"
SQM_STATE_DIR="$TMP_DIR/state"
BIN_DIR="$TMP_DIR/bin"
EVENT_LOG="$TMP_DIR/events"
mkdir -p "$SQM_LIB_DIR" "$SQM_STATE_DIR" "$BIN_DIR"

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
    printf 'ifb4lo\n'
}
ifb_name() {
    printf 'ifb4%s\n' "$1"
}
EOF_FUNCTIONS

cat > "$SQM_LIB_DIR/defaults.sh" <<'EOF_DEFAULTS'
:
EOF_DEFAULTS

cat > "$SQM_LIB_DIR/test.qos" <<'EOF_SHAPER'
sqm_stop() {
    printf 'STOP\n' >> "$EVENT_LOG"
    return 0
}
EOF_SHAPER

cat > "$BIN_DIR/rm" <<'EOF_RM'
#!/bin/sh
case "${RM_MODE:-success}" in
    fail)
        printf 'RM-FAILED\n' >> "$EVENT_LOG"
        exit 29
        ;;
    *)
        exec /bin/rm "$@"
        ;;
esac
EOF_RM
chmod 755 "$BIN_DIR/rm"

sed "s|^\\. /etc_ro/sqm.conf$|. \"$TMP_DIR/sqm.conf\"|" \
    "$TEST_DIR/../files/usr/lib/sqm/stop-sqm" > "$TMP_DIR/stop-sqm"
chmod 755 "$TMP_DIR/stop-sqm"

fail() {
    echo "FAIL: $*" >&2
    exit 1
}

create_state() {
    printf 'IFACE=lo\nSCRIPT=test.qos\n' > "$SQM_STATE_DIR/lo.state"
    : > "$EVENT_LOG"
}

run_stop() {
    expected_status=$1
    rm_mode=$2
    if IFACE=lo SCRIPT=test.qos EVENT_LOG="$EVENT_LOG" \
        RM_MODE="$rm_mode" PATH="$BIN_DIR:$PATH" \
        /bin/sh "$TMP_DIR/stop-sqm"; then
        actual_status=0
    else
        actual_status=$?
    fi
    [ "$actual_status" -eq "$expected_status" ] || \
        fail "stop status=$actual_status expected=$expected_status"
}

# Successful marker removal preserves the existing stop behavior.
create_state
run_stop 0 success
grep -q '^STOP$' "$EVENT_LOG" || fail "shaper cleanup was not invoked"
[ ! -e "$SQM_STATE_DIR/lo.state" ] || fail "successful stop retained its state marker"

# A failed marker removal must be visible to run.sh and firmware teardown.
create_state
run_stop 29 fail
grep -q '^STOP$' "$EVENT_LOG" || fail "shaper cleanup was not invoked before marker removal"
grep -q 'Failed to remove SQM state file on lo (status=29)' "$EVENT_LOG" || \
    fail "state marker removal failure was not recorded"
[ -f "$SQM_STATE_DIR/lo.state" ] || fail "failed removal unexpectedly removed the state marker"

echo "SQM stop state-marker cleanup status regression: PASS"
