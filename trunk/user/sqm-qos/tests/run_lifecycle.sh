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
case "${STOP_MODE:-success}" in
    fail) exit 37 ;;
esac
rm -f "$TEST_STATE_DIR/$IFACE.state"
EOF_STOP

cat > "$BIN_DIR/nvram" <<'EOF_NVRAM'
#!/bin/sh
case "$1" in
    get)
        printf 'NVRAM_GET:%s\n' "$2" >> "$EVENT_LOG"
        if [ "${FAIL_NVRAM_KEY:-}" = "$2" ]; then
            exit "${FAIL_NVRAM_STATUS:-73}"
        fi
        case "$2" in
            sqm_flag) echo "${SQM_FLAG_OVERRIDE:-4}" ;;
            sqm_active) echo "${SQM_ACTIVE_OVERRIDE:-lo}" ;;
            sqm_enable) echo "${SQM_ENABLED:-1}" ;;
            vlan_filter) echo "${VLAN_FILTER_OVERRIDE-0}" ;;
            vlan_vid_cpu) echo "${VLAN_VID_CPU_OVERRIDE-1}" ;;
            *) echo 0 ;;
        esac
        ;;
    set|commit)
        printf 'NVRAM:%s\n' "$*" >> "$EVENT_LOG"
        if [ "${FAIL_NVRAM_OPERATION:-}" = "$1" ]; then
            exit "${FAIL_NVRAM_STATUS:-74}"
        fi
        ;;
    *) exit 2 ;;
esac
EOF_NVRAM

for command in rmmod modprobe iwpriv; do
    cat > "$BIN_DIR/$command" <<'EOF_STUB'
#!/bin/sh
stub_name=${0##*/}
printf '%s:%s\n' "$stub_name" "$*" >> "$EVENT_LOG"
if [ "${FAIL_COMMAND:-}" = "$stub_name" ] ||
   [ "${FAIL_COMMAND:-}" = "$stub_name:$1" ]; then
    exit "${FAIL_COMMAND_STATUS:-75}"
fi
EOF_STUB
done

for validator in sqm_iface_name_is_valid sqm_qos_script_name_is_valid; do
    awk -v signature="$validator() {" '
        $0 == signature { capture = 1 }
        capture { print }
        capture && $0 == "}" { exit }
    ' "$TEST_DIR/../files/usr/lib/sqm/functions.sh" >> "$LIB_DIR/functions.sh"
done
chmod 755 "$LIB_DIR/update-available-qdiscs" "$LIB_DIR/start-sqm" \
    "$LIB_DIR/stop-sqm" "$BIN_DIR/"*

sed -e "s|^\. /etc_ro/sqm.conf$|. \"$TMP_DIR/sqm.conf\"|" \
    -e "s|SQM_LIFECYCLE_LOCK_FILE=/tmp/.sqm-qos.lifecycle.lock|SQM_LIFECYCLE_LOCK_FILE=$LOCK_FILE|" \
    -e "s|SQM_LIFECYCLE_LOCK_WAIT_SECONDS=30|SQM_LIFECYCLE_LOCK_WAIT_SECONDS=0|" \
    "$TEST_DIR/../files/usr/lib/sqm/run.sh" > "$TMP_DIR/run.sh"
chmod 755 "$TMP_DIR/run.sh"

fail() {
    echo "FAIL: $*" >&2
    exit 1
}

run_sqm() {
    PATH="$BIN_DIR:$PATH" /bin/sh "$TMP_DIR/run.sh" "$@"
}

count_event() {
    awk -v wanted="$1" '$0 == wanted { count++ } END { print count + 0 }' "$EVENT_LOG"
}

event_line() {
    awk -v wanted="$1" '$0 == wanted { print NR; exit }' "$EVENT_LOG"
}

expect_count() {
    expected=$1
    event=$2
    actual=$(count_event "$event")
    [ "$actual" -eq "$expected" ] || \
        fail "event '$event' count=$actual expected=$expected"
}

# Reject lock symlinks without following or modifying the target.
printf 'sentinel\n' > "$TMP_DIR/lock-victim"
ln -s "$TMP_DIR/lock-victim" "$LOCK_FILE"
: > "$EVENT_LOG"
if run_sqm start; then actual=0; else actual=$?; fi
[ "$actual" -eq 1 ] || fail "symlink lock status=$actual expected=1"
[ "$(cat "$TMP_DIR/lock-victim")" = "sentinel" ] || \
    fail "symlink lock target was modified"
expect_count 0 START:lo
rm -f "$LOCK_FILE"

# Reject state-marker symlinks before treating the interface as already active.
printf 'sentinel\n' > "$TMP_DIR/state-victim"
ln -s "$TMP_DIR/state-victim" "$STATE_DIR/lo.state"
: > "$EVENT_LOG"
if run_sqm start; then actual=0; else actual=$?; fi
[ "$actual" -eq 1 ] || fail "symlink state-file status=$actual expected=1"
[ -L "$STATE_DIR/lo.state" ] || fail "state-file symlink was removed"
[ "$(cat "$TMP_DIR/state-victim")" = "sentinel" ] || \
    fail "state-file symlink target was modified"
expect_count 0 START:lo
expect_count 0 rmmod:hw_nat
! grep -q '^NVRAM:set ' "$EVENT_LOG" || \
    fail "state-file symlink reached persistent SQM mode changes"
rm -f "$STATE_DIR/lo.state"

# Reject directories and other non-regular objects at the state-file path too.
mkdir "$STATE_DIR/lo.state"
: > "$EVENT_LOG"
if run_sqm start; then actual=0; else actual=$?; fi
[ "$actual" -eq 1 ] || fail "non-regular state-file status=$actual expected=1"
[ -d "$STATE_DIR/lo.state" ] || fail "non-regular state path was removed"
expect_count 0 START:lo
expect_count 0 rmmod:hw_nat
! grep -q '^NVRAM:set ' "$EVENT_LOG" || \
    fail "non-regular state path reached persistent SQM mode changes"
rmdir "$STATE_DIR/lo.state"

# Normal start publishes one state marker and a private stable lock inode.
: > "$EVENT_LOG"
run_sqm start
[ -f "$STATE_DIR/lo.state" ] || fail "start did not publish the state file"
[ -f "$LOCK_FILE" ] || fail "start did not create the lock file"
[ "$(stat -c %a "$LOCK_FILE")" = 600 ] || \
    fail "lock file mode is not 0600"
[ "$(stat -c %h "$LOCK_FILE")" = 1 ] || \
    fail "lock file has unexpected hard links"
expect_count 1 START:lo

# Duplicate start is idempotent while the saved state marker exists.
: > "$EVENT_LOG"
run_sqm start
expect_count 0 START:lo
[ -f "$STATE_DIR/lo.state" ] || fail "duplicate start removed active state"

# Resolve the configured interface before filtering scoped requests.
rm -f "$STATE_DIR/lo.state"
: > "$EVENT_LOG"
run_sqm start lo
expect_count 1 START:lo
[ -f "$STATE_DIR/lo.state" ] || fail "scoped start did not publish state"

: > "$EVENT_LOG"
run_sqm start br0
expect_count 0 START:lo
expect_count 0 START:br0

# Path-like requested and configured interface values fail before mutation.
: > "$EVENT_LOG"
if run_sqm start ../lo; then actual=0; else actual=$?; fi
[ "$actual" -eq 2 ] || fail "path-like requested interface status=$actual expected=2"
expect_count 0 START:lo
: > "$EVENT_LOG"
if SQM_ACTIVE_OVERRIDE='../net/lo' PATH="$BIN_DIR:$PATH" \
    /bin/sh "$TMP_DIR/run.sh" start; then actual=0; else actual=$?; fi
[ "$actual" -eq 2 ] || fail "path-like configured interface status=$actual expected=2"
expect_count 0 START:lo

# Backend read errors must not become disabled/default configuration.
run_nvram_read_failure() {
    failed_key=$1
    rm -f "$STATE_DIR/lo.state"
    : > "$EVENT_LOG"
    if FAIL_NVRAM_KEY="$failed_key" FAIL_NVRAM_STATUS=73 run_sqm start; then
        actual=0
    else
        actual=$?
    fi
    [ "$actual" -eq 73 ] || fail "NVRAM read $failed_key status=$actual expected=73"
    expect_count 0 START:lo
    expect_count 0 rmmod:hw_nat
    [ ! -e "$STATE_DIR/lo.state" ] || fail "NVRAM read $failed_key failure published an SQM state marker"
}
run_nvram_read_failure sqm_flag
run_nvram_read_failure sqm_active
run_nvram_read_failure sqm_enable
run_nvram_read_failure sqm_up_speed

# Mode-2 VLAN selectors must be checked before persisted or hardware changes.
run_nvram_mode2_read_failure() {
    failed_key=$1
    rm -f "$STATE_DIR/br0.state"
    : > "$EVENT_LOG"
    if SQM_FLAG_OVERRIDE=2 VLAN_FILTER_OVERRIDE=1 FAIL_NVRAM_KEY="$failed_key" FAIL_NVRAM_STATUS=73 run_sqm start; then
        actual=0
    else
        actual=$?
    fi
    [ "$actual" -eq 73 ] || fail "NVRAM read $failed_key status=$actual expected=73"
    expect_count 0 START:br0
    expect_count 0 rmmod:hw_nat
    ! grep -q '^NVRAM:set ' "$EVENT_LOG" || fail "VLAN read failure changed persisted HW-NAT mode"
    [ ! -e "$STATE_DIR/br0.state" ] || fail "VLAN read failure published an SQM state marker"
}
# An absent legacy VLAN selector remains the disabled/default mode.
rm -f "$STATE_DIR/br0.state"
: > "$EVENT_LOG"
if SQM_FLAG_OVERRIDE=2 VLAN_FILTER_OVERRIDE='' run_sqm start; then
    :
else
    actual=$?
    fail "empty vlan_filter status=$actual expected=0"
fi
expect_count 1 modprobe:hw_nat
[ -f "$STATE_DIR/br0.state" ] || fail "empty vlan_filter did not preserve the legacy disabled-VLAN start"

run_nvram_mode2_read_failure vlan_filter
run_nvram_mode2_read_failure vlan_vid_cpu

# Hardware-NAT selector operations are prerequisites to publishing SQM state.
# Every failed NVRAM/module/driver mutation must stop the mode transition and
# preserve the command's original status instead of reaching start-sqm.
run_hw_nat_failure() {
    mode=$1
    failure_kind=$2
    failure_target=$3
    failure_status=$4
    case "$mode" in
        1) expected_iface=eth2 ;;
        2|3) expected_iface=br0 ;;
        *) expected_iface=lo ;;
    esac
    rm -f "$STATE_DIR/"*.state
    : > "$EVENT_LOG"
    if [ "$failure_kind" = nvram ]; then
        if SQM_FLAG_OVERRIDE="$mode" FAIL_NVRAM_OPERATION="$failure_target" FAIL_NVRAM_STATUS="$failure_status" run_sqm start; then
            actual=0
        else
            actual=$?
        fi
    else
        if SQM_FLAG_OVERRIDE="$mode" FAIL_COMMAND="$failure_target" FAIL_COMMAND_STATUS="$failure_status" run_sqm start; then
            actual=0
        else
            actual=$?
        fi
    fi
    [ "$actual" -eq "$failure_status" ] || \
        fail "HW-NAT mode $mode $failure_target status=$actual expected=$failure_status"
    expect_count 0 "START:$expected_iface"
    [ ! -e "$STATE_DIR/$expected_iface.state" ] || \
        fail "HW-NAT mode $mode failure published an SQM state marker"
    case "$failure_target" in
        set)
            expect_count 0 NVRAM:commit
            expect_count 0 rmmod:hw_nat
            ;;
        commit)
            expect_count 0 rmmod:hw_nat
            ;;
        rmmod)
            expect_count 0 modprobe:hw_nat
            ;;
        modprobe:hw_nat)
            expect_count 0 iwpriv:ra0\ set\ hw_nat_register=0
            ;;
        iwpriv:ra0)
            expect_count 0 iwpriv:rai0\ set\ hw_nat_register=0
            expect_count 0 iwpriv:rax0\ set\ hw_nat_register=0
            ;;
    esac
}
run_hw_nat_failure 1 nvram set 71
run_hw_nat_failure 2 nvram commit 72
run_hw_nat_failure 3 command rmmod 73
run_hw_nat_failure 4 command modprobe:hw_nat 74
run_hw_nat_failure 2 command iwpriv:ra0 75

: > "$EVENT_LOG"
if SQM_ENABLED=invalid run_sqm start; then actual=0; else actual=$?; fi
[ "$actual" -eq 2 ] || fail "invalid sqm_enable status=$actual expected=2"
expect_count 0 START:lo

# The failure probes deliberately removed the original active marker and the
# mode-2 default check created a different interface marker. Restore the
# canonical lo fixture so the lock-contention assertions start from live state.
rm -f "$STATE_DIR/br0.state" "$STATE_DIR/lo.state"
: > "$EVENT_LOG"
run_sqm start
[ -f "$STATE_DIR/lo.state" ] || fail "post-error recovery did not restore the active lo marker"

# A contending start must fail before NVRAM reads or qdisc mutation.
exec 8>>"$LOCK_FILE"
flock -n 8 || fail "could not reserve SQM lock for start contention"
: > "$EVENT_LOG"
if run_sqm start; then actual=0; else actual=$?; fi
[ "$actual" -eq 1 ] || fail "contending start status=$actual expected=1"
expect_count 0 NVRAM_GET:sqm_flag
expect_count 0 START:lo
[ -f "$STATE_DIR/lo.state" ] || fail "contending start changed active state"
flock -u 8
exec 8>&-

# A contending stop leaves the active shaper and state marker untouched.
exec 8>>"$LOCK_FILE"
flock -n 8 || fail "could not reserve SQM lock for stop contention"
: > "$EVENT_LOG"
if run_sqm stop; then actual=0; else actual=$?; fi
[ "$actual" -eq 1 ] || fail "contending stop status=$actual expected=1"
expect_count 0 STOP:lo
[ -f "$STATE_DIR/lo.state" ] || fail "contending stop removed active state"
flock -u 8
exec 8>&-

# Restart holds the lock across stop and start, in that order.
: > "$EVENT_LOG"
run_sqm restart
expect_count 1 STOP:lo
expect_count 1 START:lo
stop_line=$(event_line STOP:lo)
start_line=$(event_line START:lo)
[ "$stop_line" -lt "$start_line" ] || \
    fail "restart started before stop completed"
[ -f "$STATE_DIR/lo.state" ] || fail "restart did not restore state"

# A stop error aborts restart and retains the last active state marker.
: > "$EVENT_LOG"
if STOP_MODE=fail run_sqm restart; then actual=0; else actual=$?; fi
[ "$actual" -eq 37 ] || fail "failed-stop restart status=$actual expected=37"
expect_count 1 STOP:lo
expect_count 0 START:lo
[ -f "$STATE_DIR/lo.state" ] || fail "failed-stop restart removed the old marker"

# Read-only status remains available while another process owns the lock.
exec 8>>"$LOCK_FILE"
flock -n 8 || fail "could not reserve SQM lock for status test"
: > "$EVENT_LOG"
if run_sqm status; then actual=0; else actual=$?; fi
[ "$actual" -eq 0 ] || fail "status blocked on the lifecycle lock"
[ ! -s "$EVENT_LOG" ] || fail "read-only status emitted lifecycle side effects"
flock -u 8
exec 8>&-

echo "SQM serialized lifecycle and atomic restart regression: PASS"
