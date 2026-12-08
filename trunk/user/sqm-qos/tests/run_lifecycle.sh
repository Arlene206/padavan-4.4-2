#!/bin/sh
set -eu

TEST_DIR=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
TMP_DIR=$(mktemp -d "${TMPDIR:-/tmp}/sqm-lifecycle.XXXXXX")
trap 'rm -rf "$TMP_DIR"' EXIT HUP INT TERM

LIB_DIR="$TMP_DIR/lib"
STATE_DIR="$TMP_DIR/state"
QDISC_DIR="$TMP_DIR/qdisc"
BIN_DIR="$TMP_DIR/bin"
LOCK_FILE="$TMP_DIR/.sqm-qos.lifecycle.lock"
EVENT_LOG="$TMP_DIR/events"
mkdir -p "$LIB_DIR" "$STATE_DIR" "$BIN_DIR"
export TEST_STATE_DIR="$STATE_DIR" TEST_QDISC_DIR="$QDISC_DIR"
export EVENT_LOG

cat > "$TMP_DIR/sqm.conf" <<EOF_CONF
SQM_LIB_DIR="$LIB_DIR"
SQM_STATE_DIR="$STATE_DIR"
SQM_QDISC_STATE_DIR="$QDISC_DIR"
SQM_SYSLOG=0
EOF_CONF

cat > "$LIB_DIR/update-available-qdiscs" <<'EOF_UPDATE'
#!/bin/sh
mkdir -p "$TEST_QDISC_DIR"
printf 'UPDATE\n' >> "$EVENT_LOG"
EOF_UPDATE

cat > "$LIB_DIR/start-sqm" <<'EOF_START'
#!/bin/sh
mkdir -p "$TEST_STATE_DIR"
printf 'START:%s\n' "$IFACE" >> "$EVENT_LOG"
printf 'IFACE=%s\nSCRIPT=test.qos\nSQM_DEBUG=0\nSQM_DEBUG_LOG=/tmp/sqm-debug.log\nOUTPUT_TARGET=/dev/null\n' "$IFACE" > "$TEST_STATE_DIR/$IFACE.state"
EOF_START

cat > "$LIB_DIR/stop-sqm" <<'EOF_STOP'
#!/bin/sh
printf 'STOP:%s\n' "$IFACE" >> "$EVENT_LOG"
case "${STOP_MODE:-success}" in fail) exit 37 ;; esac
rm -f "$TEST_STATE_DIR/$IFACE.state"
EOF_STOP

cat > "$BIN_DIR/nvram" <<'EOF_NVRAM'
#!/bin/sh
case "$1" in
    get)
        printf 'NVRAM_GET:%s\n' "$2" >> "$EVENT_LOG"
        case "$2" in
            sqm_flag) echo 4 ;;
            sqm_active) echo "${SQM_ACTIVE_OVERRIDE:-lo}" ;;
            sqm_enable) echo "${SQM_ENABLED:-1}" ;;
            *) echo 0 ;;
        esac
        ;;
    set|commit)
        printf 'NVRAM:%s\n' "$*" >> "$EVENT_LOG"
        ;;
    *) exit 2 ;;
esac
EOF_NVRAM

for command in rmmod modprobe iwpriv; do
    cat > "$BIN_DIR/$command" <<'EOF_STUB'
#!/bin/sh
printf '%s:%s\n' "${0##*/}" "$*" >> "$EVENT_LOG"
EOF_STUB
done
for validator in sqm_iface_name_is_valid sqm_qos_script_name_is_valid; do
    awk -v signature="$validator() {" '
        $0 == signature { capture = 1 }
        capture { print }
        capture && $0 == "}" { exit }
    ' "$TEST_DIR/../files/usr/lib/sqm/functions.sh" >> "$LIB_DIR/functions.sh"
done
chmod 755 "$LIB_DIR/update-available-qdiscs" "$LIB_DIR/start-sqm" "$LIB_DIR/stop-sqm" "$BIN_DIR/"*

sed -e "s|^\. /etc_ro/sqm.conf$|. \"$TMP_DIR/sqm.conf\"|" \
    -e "s|SQM_LIFECYCLE_LOCK_FILE=/tmp/.sqm-qos.lifecycle.lock|SQM_LIFECYCLE_LOCK_FILE=$LOCK_FILE|" \
    -e "s|SQM_LIFECYCLE_LOCK_WAIT_SECONDS=30|SQM_LIFECYCLE_LOCK_WAIT_SECONDS=0|" \
    "$TEST_DIR/../files/usr/lib/sqm/run.sh" > "$TMP_DIR/run.sh"
chmod 755 "$TMP_DIR/run.sh"

fail() { echo "FAIL: $*" >&2; exit 1; }
run_sqm() { PATH="$BIN_DIR:$PATH" /bin/sh "$TMP_DIR/run.sh" "$@"; }
create_state() {
    printf 'IFACE=lo\nSCRIPT=test.qos\nSQM_DEBUG=0\nSQM_DEBUG_LOG=/tmp/sqm-debug.log\nOUTPUT_TARGET=/dev/null\n' > "$STATE_DIR/lo.state"
}

# Reject lock symlinks without following or modifying the target.
printf 'sentinel\n' > "$TMP_DIR/lock-victim"
ln -s "$TMP_DIR/lock-victim" "$LOCK_FILE"
: > "$EVENT_LOG"
if run_sqm start; then actual=0; else actual=$?; fi
[ "$actual" -eq 1 ] || fail "symlink lock status=$actual expected=1"
[ "$(cat "$TMP_DIR/lock-victim")" = "sentinel" ] || fail "symlink lock target was modified"
! grep -q '^START:' "$EVENT_LOG" || fail "symlink lock allowed startup"
rm -f "$LOCK_FILE"

# Normal start publishes one state marker and a private stable lock inode.
: > "$EVENT_LOG"
run_sqm start
[ -f "$STATE_DIR/lo.state" ] || fail "start did not publish the state file"
[ -f "$LOCK_FILE" ] || fail "start did not create the lock file"
[ "$(stat -c %a "$LOCK_FILE")" = 600 ] || fail "lock file mode is not 0600"
[ "$(stat -c %h "$LOCK_FILE")" = 1 ] || fail "lock file has unexpected hard links"
[ "$(grep -c '^START:lo
exec 8>>"$LOCK_FILE"
flock -n 8 || fail "could not reserve SQM lock for start contention"
: > "$EVENT_LOG"
if run_sqm start; then actual=0; else actual=$?; fi
[ "$actual" -eq 1 ] || fail "contending start status=$actual expected=1"
! grep -q '^NVRAM_GET:' "$EVENT_LOG" || fail "contending start read NVRAM before lock acquisition"
! grep -q '^START:' "$EVENT_LOG" || fail "contending start reconfigured qdiscs"
[ -f "$STATE_DIR/lo.state" ] || fail "contending start changed active state"
flock -u 8
exec 8>&-

# A contending stop leaves the active shaper and state marker untouched.
exec 8>>"$LOCK_FILE"
flock -n 8 || fail "could not reserve SQM lock for stop contention"
: > "$EVENT_LOG"
if run_sqm stop; then actual=0; else actual=$?; fi
[ "$actual" -eq 1 ] || fail "contending stop status=$actual expected=1"
! grep -q '^STOP:' "$EVENT_LOG" || fail "contending stop invoked stop-sqm"
[ -f "$STATE_DIR/lo.state" ] || fail "contending stop removed active state"
flock -u 8
exec 8>&-

# Restart holds the lock across stop and start, in that order.
: > "$EVENT_LOG"
run_sqm restart
[ "$(grep -c '^STOP:lo$' "$EVENT_LOG")" -eq 1 ] || fail "restart did not stop exactly once"
[ "$(grep -c '^START:lo$' "$EVENT_LOG")" -eq 1 ] || fail "restart did not start exactly once"
stop_line=$(grep -n '^STOP:lo$' "$EVENT_LOG" | cut -d: -f1)
start_line=$(grep -n '^START:lo$' "$EVENT_LOG" | cut -d: -f1)
[ "$stop_line" -lt "$start_line" ] || fail "restart started before stop completed"
[ -f "$STATE_DIR/lo.state" ] || fail "restart did not restore state"

# A stop error aborts restart and retains the last active state marker.
: > "$EVENT_LOG"
if STOP_MODE=fail run_sqm restart; then actual=0; else actual=$?; fi
[ "$actual" -eq 37 ] || fail "failed-stop restart status=$actual expected=37"
[ -f "$STATE_DIR/lo.state" ] || fail "failed-stop restart removed the old marker"
! grep -q '^START:' "$EVENT_LOG" || fail "failed-stop restart started another shaper"

# Read-only status remains available while another process owns the lock.
exec 8>>"$LOCK_FILE"
flock -n 8 || fail "could not reserve SQM lock for status test"
if run_sqm status; then actual=0; else actual=$?; fi
[ "$actual" -eq 0 ] || fail "status blocked on the lifecycle lock"
flock -u 8
exec 8>&-

echo "SQM serialized lifecycle and atomic restart regression: PASS"
 "$EVENT_LOG")" -eq 1 ] || fail "start did not run exactly once"

# Resolve the interface before filtering scoped requests or checking state.
: > "$EVENT_LOG"
run_sqm start
! grep -q '^START:' "$EVENT_LOG" || fail "duplicate start reconfigured the active interface"

rm -f "$STATE_DIR/lo.state"
: > "$EVENT_LOG"
run_sqm start lo
[ "$(grep -c '^START:lo
exec 8>>"$LOCK_FILE"
flock -n 8 || fail "could not reserve SQM lock for start contention"
: > "$EVENT_LOG"
if run_sqm start; then actual=0; else actual=$?; fi
[ "$actual" -eq 1 ] || fail "contending start status=$actual expected=1"
! grep -q '^NVRAM_GET:' "$EVENT_LOG" || fail "contending start read NVRAM before lock acquisition"
! grep -q '^START:' "$EVENT_LOG" || fail "contending start reconfigured qdiscs"
[ -f "$STATE_DIR/lo.state" ] || fail "contending start changed active state"
flock -u 8
exec 8>&-

# A contending stop leaves the active shaper and state marker untouched.
exec 8>>"$LOCK_FILE"
flock -n 8 || fail "could not reserve SQM lock for stop contention"
: > "$EVENT_LOG"
if run_sqm stop; then actual=0; else actual=$?; fi
[ "$actual" -eq 1 ] || fail "contending stop status=$actual expected=1"
! grep -q '^STOP:' "$EVENT_LOG" || fail "contending stop invoked stop-sqm"
[ -f "$STATE_DIR/lo.state" ] || fail "contending stop removed active state"
flock -u 8
exec 8>&-

# Restart holds the lock across stop and start, in that order.
: > "$EVENT_LOG"
run_sqm restart
[ "$(grep -c '^STOP:lo$' "$EVENT_LOG")" -eq 1 ] || fail "restart did not stop exactly once"
[ "$(grep -c '^START:lo$' "$EVENT_LOG")" -eq 1 ] || fail "restart did not start exactly once"
stop_line=$(grep -n '^STOP:lo$' "$EVENT_LOG" | cut -d: -f1)
start_line=$(grep -n '^START:lo$' "$EVENT_LOG" | cut -d: -f1)
[ "$stop_line" -lt "$start_line" ] || fail "restart started before stop completed"
[ -f "$STATE_DIR/lo.state" ] || fail "restart did not restore state"

# A stop error aborts restart and retains the last active state marker.
: > "$EVENT_LOG"
if STOP_MODE=fail run_sqm restart; then actual=0; else actual=$?; fi
[ "$actual" -eq 37 ] || fail "failed-stop restart status=$actual expected=37"
[ -f "$STATE_DIR/lo.state" ] || fail "failed-stop restart removed the old marker"
! grep -q '^START:' "$EVENT_LOG" || fail "failed-stop restart started another shaper"

# Read-only status remains available while another process owns the lock.
exec 8>>"$LOCK_FILE"
flock -n 8 || fail "could not reserve SQM lock for status test"
if run_sqm status; then actual=0; else actual=$?; fi
[ "$actual" -eq 0 ] || fail "status blocked on the lifecycle lock"
flock -u 8
exec 8>&-

echo "SQM serialized lifecycle and atomic restart regression: PASS"
 "$EVENT_LOG")" -eq 1 ] || fail "scoped start did not resolve the configured interface"
: > "$EVENT_LOG"
run_sqm start br0
! grep -q '^START:' "$EVENT_LOG" || fail "scoped start ran for a different interface"

# Path-like requested or configured interface values fail before mutation.
: > "$EVENT_LOG"
if run_sqm start ../lo; then actual=0; else actual=$?; fi
[ "$actual" -eq 2 ] || fail "path-like requested interface status=$actual expected=2"
! grep -q '^START:' "$EVENT_LOG" || fail "invalid requested interface changed qdiscs"
: > "$EVENT_LOG"
if SQM_ACTIVE_OVERRIDE='../net/lo' PATH="$BIN_DIR:$PATH" /bin/sh "$TMP_DIR/run.sh" start; then actual=0; else actual=$?; fi
[ "$actual" -eq 2 ] || fail "path-like configured interface status=$actual expected=2"
! grep -q '^START:' "$EVENT_LOG" || fail "invalid configured interface changed qdiscs"

# A contending start must fail before NVRAM reads or state/qdisc mutation.
exec 8>>"$LOCK_FILE"
flock -n 8 || fail "could not reserve SQM lock for start contention"
: > "$EVENT_LOG"
if run_sqm start; then actual=0; else actual=$?; fi
[ "$actual" -eq 1 ] || fail "contending start status=$actual expected=1"
! grep -q '^NVRAM_GET:' "$EVENT_LOG" || fail "contending start read NVRAM before lock acquisition"
! grep -q '^START:' "$EVENT_LOG" || fail "contending start reconfigured qdiscs"
[ -f "$STATE_DIR/lo.state" ] || fail "contending start changed active state"
flock -u 8
exec 8>&-

# A contending stop leaves the active shaper and state marker untouched.
exec 8>>"$LOCK_FILE"
flock -n 8 || fail "could not reserve SQM lock for stop contention"
: > "$EVENT_LOG"
if run_sqm stop; then actual=0; else actual=$?; fi
[ "$actual" -eq 1 ] || fail "contending stop status=$actual expected=1"
! grep -q '^STOP:' "$EVENT_LOG" || fail "contending stop invoked stop-sqm"
[ -f "$STATE_DIR/lo.state" ] || fail "contending stop removed active state"
flock -u 8
exec 8>&-

# Restart holds the lock across stop and start, in that order.
: > "$EVENT_LOG"
run_sqm restart
[ "$(grep -c '^STOP:lo$' "$EVENT_LOG")" -eq 1 ] || fail "restart did not stop exactly once"
[ "$(grep -c '^START:lo$' "$EVENT_LOG")" -eq 1 ] || fail "restart did not start exactly once"
stop_line=$(grep -n '^STOP:lo$' "$EVENT_LOG" | cut -d: -f1)
start_line=$(grep -n '^START:lo$' "$EVENT_LOG" | cut -d: -f1)
[ "$stop_line" -lt "$start_line" ] || fail "restart started before stop completed"
[ -f "$STATE_DIR/lo.state" ] || fail "restart did not restore state"

# A stop error aborts restart and retains the last active state marker.
: > "$EVENT_LOG"
if STOP_MODE=fail run_sqm restart; then actual=0; else actual=$?; fi
[ "$actual" -eq 37 ] || fail "failed-stop restart status=$actual expected=37"
[ -f "$STATE_DIR/lo.state" ] || fail "failed-stop restart removed the old marker"
! grep -q '^START:' "$EVENT_LOG" || fail "failed-stop restart started another shaper"

# Read-only status remains available while another process owns the lock.
exec 8>>"$LOCK_FILE"
flock -n 8 || fail "could not reserve SQM lock for status test"
if run_sqm status; then actual=0; else actual=$?; fi
[ "$actual" -eq 0 ] || fail "status blocked on the lifecycle lock"
flock -u 8
exec 8>&-

echo "SQM serialized lifecycle and atomic restart regression: PASS"
