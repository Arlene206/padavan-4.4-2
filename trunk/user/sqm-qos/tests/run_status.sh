#!/bin/sh
set -eu
TEST_DIR=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
TMP_DIR=$(mktemp -d "${TMPDIR:-/tmp}/sqm-run-status.XXXXXX")
trap 'rm -rf "$TMP_DIR"' EXIT HUP INT TERM
mkdir -p "$TMP_DIR/lib"
: > "$TMP_DIR/lib/functions.sh"
for validator in sqm_iface_name_is_valid sqm_qos_script_name_is_valid; do
    awk -v signature="$validator() {" '
        $0 == signature { capture = 1 }
        capture { print }
        capture && $0 == "}" { exit }
    ' "$TEST_DIR/../files/usr/lib/sqm/functions.sh" >> "$TMP_DIR/lib/functions.sh"
done
STATE_DIR="$TMP_DIR/state"
QDISC_DIR="$TMP_DIR/qdisc-state"
STOP_LOG="$TMP_DIR/stop.log"
UPDATE_MARKER="$TMP_DIR/update-called"
export TEST_STATE_DIR="$STATE_DIR" STOP_LOG UPDATE_MARKER
cat > "$TMP_DIR/sqm.conf" <<EOF_CONF
SQM_LIB_DIR="$TMP_DIR/lib"
SQM_STATE_DIR="$STATE_DIR"
SQM_QDISC_STATE_DIR="$QDISC_DIR"
SQM_SYSLOG=0
EOF_CONF
cat > "$TMP_DIR/lib/update-available-qdiscs" <<'EOF_UPDATE'
#!/bin/sh
: > "$UPDATE_MARKER"
EOF_UPDATE
cat > "$TMP_DIR/lib/stop-sqm" <<'EOF_STOP'
#!/bin/sh
printf '%s\n' "$IFACE" >> "$STOP_LOG"
case "$IFACE" in bad) exit 7 ;; esac
rm -f "$TEST_STATE_DIR/$IFACE.state"
exit 0
EOF_STOP
chmod 755 "$TMP_DIR/lib/update-available-qdiscs" "$TMP_DIR/lib/stop-sqm"
sed "s|^\. /etc_ro/sqm.conf$|. \"$TMP_DIR/sqm.conf\"|" \
    "$TEST_DIR/../files/usr/lib/sqm/run.sh" > "$TMP_DIR/run.sh"
chmod 755 "$TMP_DIR/run.sh"
fail() { echo "FAIL: $*" >&2; exit 1; }
expect_status() {
    expected=$1 label=$2; shift 2
    if "$@"; then actual=0; else actual=$?; fi
    [ "$actual" -eq "$expected" ] || fail "$label status=$actual expected=$expected"
}
run_sqm() { /bin/sh "$TMP_DIR/run.sh" "$@"; }

expect_status 3 "missing state directory" run_sqm status
[ ! -e "$UPDATE_MARKER" ] || fail "status initialized qdisc metadata"
mkdir -p "$STATE_DIR"
expect_status 3 "empty state directory" run_sqm status
[ ! -e "$UPDATE_MARKER" ] || fail "status initialized qdisc metadata"
for iface in eth0 br0; do
    cat > "$STATE_DIR/$iface.state" <<EOF_STATE
IFACE=$iface
SCRIPT=simple.qos
SQM_DEBUG=0
SQM_DEBUG_LOG=/tmp/sqm-debug.log
OUTPUT_TARGET=/dev/null
EOF_STATE
    expect_status 0 "active state $iface" run_sqm status
done
[ ! -e "$UPDATE_MARKER" ] || fail "status initialized qdisc metadata"

rm -f "$STATE_DIR/eth0.state" "$STATE_DIR/br0.state"
: > "$TMP_DIR/target.state"
ln -s "$TMP_DIR/target.state" "$STATE_DIR/linked.state"
expect_status 4 "symlink state file" run_sqm status
rm -f "$STATE_DIR/linked.state"
mkdir "$STATE_DIR/invalid.state"
expect_status 4 "non-regular state entry" run_sqm status
rmdir "$STATE_DIR/invalid.state"
rmdir "$STATE_DIR"
ln -s "$TMP_DIR" "$STATE_DIR"
expect_status 4 "symlink state directory" run_sqm status
rm "$STATE_DIR"; mkdir "$STATE_DIR"

expect_status 0 "inactive stop all" run_sqm stop
expect_status 0 "inactive stop specific interface" run_sqm stop eth9
[ ! -s "$STOP_LOG" ] || fail "inactive stop invoked stop-sqm"
[ ! -e "$UPDATE_MARKER" ] || fail "stop initialized qdisc metadata"

for iface in bad good; do
    cat > "$STATE_DIR/$iface.state" <<EOF_STATE
IFACE=$iface
SCRIPT=simple.qos
SQM_DEBUG=0
SQM_DEBUG_LOG=/tmp/sqm-debug.log
OUTPUT_TARGET=/dev/null
EOF_STATE
done
expect_status 7 "preserve first stop failure" run_sqm stop
[ "$(cat "$STOP_LOG")" = "$(printf 'bad\ngood')" ] || fail "did not attempt all active interfaces"
[ -f "$STATE_DIR/bad.state" ] || fail "failed statefile removed"
[ ! -e "$STATE_DIR/good.state" ] || fail "successful statefile retained"
echo "SQM state snapshot status and idempotent stop regression: PASS"
