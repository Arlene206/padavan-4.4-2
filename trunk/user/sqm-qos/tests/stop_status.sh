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
    case "${IFB_QUERY_MODE:-found}" in
        found) printf 'ifb4lo\n' ;;
        absent) return 0 ;;
        fail) return "${IFB_QUERY_STATUS:-46}" ;;
        *) return 47 ;;
    esac
}
ifb_name() {
    printf 'ifb4%s\n' "$1"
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
:
EOF_DEFAULTS

cat > "$SQM_LIB_DIR/test.qos" <<'EOF_SHAPER'
sqm_stop() {
    printf 'STOP\n' >> "$EVENT_LOG"
    printf "CUR_IFB:%s\n" "$CUR_IFB" >> "$EVENT_LOG"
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
    ifb_mode=${3:-found}
    if IFACE=lo SCRIPT=test.qos EVENT_LOG="$EVENT_LOG" \
        RM_MODE="$rm_mode" IFB_QUERY_MODE="$ifb_mode" PATH="$BIN_DIR:$PATH" \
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
grep -Fq "CUR_IFB:ifb4lo" "$EVENT_LOG" || fail "associated IFB was not passed to shaper cleanup"

# A successful empty filter snapshot means no redirect exists; only then is
# the deterministic interface-derived IFB name safe to use as a fallback.
create_state
run_stop 0 success absent
grep -Fq "CUR_IFB:ifb4lo" "$EVENT_LOG" || fail "empty IFB association did not use the safe fallback"
[ ! -e "$SQM_STATE_DIR/lo.state" ] || fail "empty-association stop retained its state marker"

# An unreadable tc snapshot must not be treated as an empty association. Do
# not source the shaper, delete an IFB, or remove the recovery marker.
create_state
run_stop 46 success fail
! grep -Fq "STOP" "$EVENT_LOG" || fail "failed IFB query still ran destructive shaper cleanup"
grep -Fq "Cannot verify IFB association for lo (status=46)" "$EVENT_LOG" || \
    fail "failed IFB query was not recorded"
[ -f "$SQM_STATE_DIR/lo.state" ] || fail "failed IFB query discarded the recovery marker"

# A failed marker removal must be visible to run.sh and firmware teardown.
create_state
run_stop 29 fail
grep -q '^STOP$' "$EVENT_LOG" || fail "shaper cleanup was not invoked before marker removal"
grep -q 'Failed to remove SQM state file on lo (status=29)' "$EVENT_LOG" || \
    fail "state marker removal failure was not recorded"
[ -f "$SQM_STATE_DIR/lo.state" ] || fail "failed removal unexpectedly removed the state marker"

echo "SQM stop state-marker cleanup status regression: PASS"

# A marker cannot select an interface path or source a shaper outside
# SQM_LIB_DIR, even when those paths exist.
mkdir -p "$TMP_DIR/net"
printf 'IFACE=lo\nSCRIPT=test.qos\n' > "$TMP_DIR/net/lo.state"
: > "$EVENT_LOG"
if IFACE=../net/lo SCRIPT=test.qos EVENT_LOG="$EVENT_LOG" /bin/sh "$TMP_DIR/stop-sqm"; then
    invalid_iface_status=0
else
    invalid_iface_status=$?
fi
[ "$invalid_iface_status" -eq 2 ] || fail "path-like stop IFACE status=$invalid_iface_status expected=2"
! grep -q '^STOP$' "$EVENT_LOG" || fail "path-like stop IFACE invoked a shaper"

STOP_INJECTION_MARKER="$TMP_DIR/invalid-stop-script-sourced"
export STOP_INJECTION_MARKER
cat > "$TMP_DIR/evil.qos" <<'EOF_EVIL'
: > "$STOP_INJECTION_MARKER"
sqm_stop() { return 0; }
EOF_EVIL
printf 'IFACE=lo\nSCRIPT=test.qos\n' > "$SQM_STATE_DIR/lo.state"
: > "$EVENT_LOG"
if IFACE=lo SCRIPT=../evil.qos EVENT_LOG="$EVENT_LOG" /bin/sh "$TMP_DIR/stop-sqm"; then
    invalid_script_status=0
else
    invalid_script_status=$?
fi
[ "$invalid_script_status" -eq 2 ] || fail "path-like stop SCRIPT status=$invalid_script_status expected=2"
[ ! -e "$STOP_INJECTION_MARKER" ] || fail "path-like stop SCRIPT sourced a file outside SQM_LIB_DIR"
! grep -q '^STOP$' "$EVENT_LOG" || fail "path-like stop SCRIPT invoked a shaper"
echo "SQM stop rejects interface and shaper-script path traversal: PASS"
