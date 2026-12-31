#!/bin/sh
set -u
SMARTDNS_TEST_DIR=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
SMARTDNS_SHARED_PROCESS_LIFECYCLE_LIB="$SMARTDNS_TEST_DIR/../../shared/scripts/process_lifecycle.sh"
export SMARTDNS_SHARED_PROCESS_LIFECYCLE_LIB
. "$SMARTDNS_TEST_DIR/../smartdns_process_lifecycle.sh"
fail() { echo "FAIL: $*" >&2; exit 1; }
pass() { echo "PASS: $*"; }
tmpdir=$(mktemp -d "${TMPDIR:-/tmp}/smartdns-process-lifecycle.XXXXXX") || fail "temporary directory creation failed"
trap 'rm -rf "$tmpdir"' 0
trap 'exit 1' HUP INT TERM
PIDOF_STATUS=1
PIDOF_OUTPUT=
KILLALL_CALLS=0
KILLALL_GRACEFUL_BEHAVIOR=clear
KILLALL_FORCE_BEHAVIOR=clear
PIDOF_EXPECTED_NAME=smartdns
pidof() {
    [ "$1" = "$PIDOF_EXPECTED_NAME" ] || return 2
    printf '%s' "$PIDOF_OUTPUT"
    return "$PIDOF_STATUS"
}
killall() {
    KILLALL_CALLS=$((KILLALL_CALLS + 1))
    case " $* " in
        *" -9 "*)
            [ "$KILLALL_FORCE_BEHAVIOR" = clear ] && { PIDOF_STATUS=1; PIDOF_OUTPUT=; }
            [ "$KILLALL_FORCE_BEHAVIOR" = unknown ] && { PIDOF_STATUS=2; PIDOF_OUTPUT=; }
            ;;
        *)
            [ "$KILLALL_GRACEFUL_BEHAVIOR" = clear ] && { PIDOF_STATUS=1; PIDOF_OUTPUT=; }
            [ "$KILLALL_GRACEFUL_BEHAVIOR" = unknown ] && { PIDOF_STATUS=2; PIDOF_OUTPUT=; }
            ;;
    esac
    return 1
}
sleep() { :; }
# SmartDNS identity must not depend on readlink even when another firmware
# lifecycle helper enables that BusyBox applet.
READLINK_CALLS=0
readlink() { READLINK_CALLS=$((READLINK_CALLS + 1)); return 127; }
expect_state() {
    expected=$1; label=$2
    smartdns_named_process_state "$PIDOF_EXPECTED_NAME"; actual=$?
    [ "$actual" -eq "$expected" ] || fail "$label state=$actual expected=$expected"
    pass "$label"
}
expect_stop() {
    expected=$1; label=$2
    smartdns_stop_process; actual=$?
    [ "$actual" -eq "$expected" ] || fail "$label status=$actual expected=$expected"
    pass "$label"
}
PIDOF_STATUS=1; PIDOF_OUTPUT=
expect_state 1 "status 1 plus empty output means absent"
PIDOF_STATUS=0; PIDOF_OUTPUT="123 456"
expect_state 0 "valid multiple PIDs mean running"
PIDOF_STATUS=0; PIDOF_OUTPUT=
expect_state 2 "status 0 plus empty output is unknown"
PIDOF_STATUS=1; PIDOF_OUTPUT=123
expect_state 2 "status 1 plus output is inconsistent"
PIDOF_STATUS=2; PIDOF_OUTPUT=
expect_state 2 "pidof error is unknown"
PIDOF_STATUS=0; PIDOF_OUTPUT="123 bad"
expect_state 2 "malformed PID list is unknown"
PIDOF_STATUS=0; PIDOF_OUTPUT=0
expect_state 2 "PID zero is rejected"
PIDOF_STATUS=0; PIDOF_OUTPUT=0123
expect_state 2 "noncanonical leading-zero PID is rejected"
PIDOF_STATUS=0; PIDOF_OUTPUT="123\t456"
expect_state 2 "unexpected PID delimiter is rejected"
PIDOF_STATUS=1; PIDOF_OUTPUT=
expect_state 1 "status 1 plus empty output means absent"
PIDOF_STATUS=0; PIDOF_OUTPUT="123 456"
expect_state 0 "valid multiple PIDs mean running"
PIDOF_STATUS=0; PIDOF_OUTPUT=
expect_state 2 "status 0 plus empty output is unknown"
PIDOF_STATUS=1; PIDOF_OUTPUT=123
expect_state 2 "status 1 plus output is inconsistent"
PIDOF_STATUS=2; PIDOF_OUTPUT=
expect_state 2 "pidof error is unknown"
PIDOF_STATUS=0; PIDOF_OUTPUT="123 bad"
expect_state 2 "malformed PID list is unknown"
PIDOF_STATUS=0; PIDOF_OUTPUT=0
expect_state 2 "PID zero is rejected"
PIDOF_STATUS=0; PIDOF_OUTPUT=0123
expect_state 2 "noncanonical leading-zero PID is rejected"
PIDOF_OUTPUT="$(printf '123\t456')"
expect_state 2 "unexpected PID delimiter is rejected"

# A confirmed-absent lookup must not depend on a prior PID identity probe.
# The test runs with set -u, so the production default must be nounset-safe.
unset SMARTDNS_PROC_ROOT
PIDOF_STATUS=1; PIDOF_OUTPUT=
if smartdns_process_state; then proc_root_state=0; else proc_root_state=$?; fi
[ "$proc_root_state" -eq 1 ] || fail "unset procfs override returned state $proc_root_state"
pass "confirmed-absent process lookup uses default /proc with an unset override"

SMARTDNS_PROC_ROOT="$tmpdir/proc"
smartdns_Bin="$tmpdir/smartdns"
smartdns_Conf="$tmpdir/smartdns.conf"
SMARTDNS_IMPOSTOR="$tmpdir/not-smartdns"
write_proc_stat()
{
    proc_pid=$1
    proc_comm=$2
    proc_start=$3
    proc_state=${4:-S}
    proc_dir="$SMARTDNS_PROC_ROOT/$proc_pid"
    mkdir -p "$proc_dir"
    printf '%s (%s) %s 1' "$proc_pid" "$proc_comm" "$proc_state" > "$proc_dir/stat"
    stat_field=5
    while [ "$stat_field" -le 21 ]; do
        printf ' 0' >> "$proc_dir/stat"
        stat_field=$((stat_field + 1))
    done
    printf ' %s\n' "$proc_start" >> "$proc_dir/stat"
}
mkdir -p "$SMARTDNS_PROC_ROOT/1"
write_proc_stat 1 init 1
: > "$smartdns_Bin"
chmod +x "$smartdns_Bin"
: > "$smartdns_Conf"
: > "$SMARTDNS_IMPOSTOR"
PIDOF_EXPECTED_NAME=smartdns
create_smartdns_proc() {
    proc_pid=$1
    proc_exe=$2
    proc_config=$3
    proc_optional=$4
    proc_start=$5
    proc_dir="$SMARTDNS_PROC_ROOT/$proc_pid"
    rm -rf "$proc_dir"
    mkdir -p "$proc_dir"
    ln -s "$proc_exe" "$proc_dir/exe"
    write_proc_stat "$proc_pid" smartdns "$proc_start"
    printf 'Name:\tsmartdns\nUid:\t0\t0\t0\t0\n' > "$proc_dir/status"
    printf '%s\000%s\000%s\000%s\000%s\000' \
        "$proc_exe" "-f" "-c" "$proc_config" "$proc_optional" > "$proc_dir/cmdline"
}
expect_smartdns_state() {
    expected=$1
    label=$2
    if smartdns_process_state; then actual=0; else actual=$?; fi
    [ "$actual" -eq "$expected" ] || fail "$label state=$actual expected=$expected"
    pass "$label"
}

create_smartdns_proc 2345 "$smartdns_Bin" "$smartdns_Conf" "" 12345
create_smartdns_proc 2346 "$SMARTDNS_IMPOSTOR" "$smartdns_Conf" "" 12346
PIDOF_STATUS=0; PIDOF_OUTPUT="2345 2346"
expect_smartdns_state 0 "exact executable and argv exclude same-name impostors"
[ "$smartdns_process_ids" = "2345:12345" ] || fail "inventory included a same-name impostor"
[ "$READLINK_CALLS" -eq 0 ] || fail "process identity called unavailable readlink"
pass "process identity works without BusyBox readlink"
rm -rf "$SMARTDNS_PROC_ROOT/2345"
PIDOF_OUTPUT=2346
expect_smartdns_state 1 "wrong executable is confirmed non-SmartDNS"
create_smartdns_proc 2347 "$smartdns_Bin" "$tmpdir/other.conf" "" 12347
PIDOF_OUTPUT=2347
expect_smartdns_state 1 "wrong config argv is confirmed non-SmartDNS"
# A newline inside the config argument used to become a second line after
# tr NUL-to-LF conversion. With no optional argv[4], that empty line was
# mistaken for the permitted empty optional argument and identity was spoofed.
create_smartdns_proc 2349 "$smartdns_Bin" "$smartdns_Conf" "" 12349
printf '%s\000%s\000%s\000%s\000' "$smartdns_Bin" "-f" "-c" "$smartdns_Conf
" > "$SMARTDNS_PROC_ROOT/2349/cmdline"
PIDOF_OUTPUT=2349
expect_smartdns_state 1 "newline-containing config argv cannot spoof empty optional argument"
create_smartdns_proc 2348 "$smartdns_Bin" "$smartdns_Conf" "" 12348
rm -f "$SMARTDNS_PROC_ROOT/2348/stat"
PIDOF_OUTPUT=2348
expect_smartdns_state 2 "incomplete proc metadata is unknown"
create_smartdns_proc 2354 "$smartdns_Bin" "$smartdns_Conf" "" 12354
write_proc_stat 2354 smartdns 12354 Q
PIDOF_OUTPUT=2354
expect_smartdns_state 2 "invalid procfs task state is UNKNOWN"
rm -rf "$SMARTDNS_PROC_ROOT/2354"
PIDOF_STATUS=2; PIDOF_OUTPUT=
expect_smartdns_state 2 "pidof failure cannot prove SmartDNS absence"

# pidof status 1 with empty output is not proof of absence: the shared
# procfs scanner detects a live SmartDNS task that pidof omitted.
rm -rf "$SMARTDNS_PROC_ROOT/2345" "$SMARTDNS_PROC_ROOT/2346" \
    "$SMARTDNS_PROC_ROOT/2347" "$SMARTDNS_PROC_ROOT/2348" \
    "$SMARTDNS_PROC_ROOT/2349"
create_smartdns_proc 2350 "$smartdns_Bin" "$smartdns_Conf" "" 12350
PIDOF_STATUS=1; PIDOF_OUTPUT=
expect_smartdns_state 2 "procfs finds SmartDNS omitted by pidof"
rm -rf "$SMARTDNS_PROC_ROOT/2350"

# pidof may report only a same-name impostor while omitting the actual daemon.
# A complete procfs scan must find the real executable and preserve its
# PID/start-time identity for subsequent PID-scoped signaling.
create_smartdns_proc 2352 "$smartdns_Bin" "$smartdns_Conf" "" 12352
create_smartdns_proc 2353 "$SMARTDNS_IMPOSTOR" "$smartdns_Conf" "" 12353
PIDOF_STATUS=0; PIDOF_OUTPUT=2353
expect_smartdns_state 0 "procfs finds exact SmartDNS omitted beside a pidof impostor"
[ "$smartdns_process_ids" = "2352:12352" ] || fail "procfs inventory omitted the exact SmartDNS PID"
rm -rf "$SMARTDNS_PROC_ROOT/2352" "$SMARTDNS_PROC_ROOT/2353"

# Inspecting a later SmartDNS PID can overlap reuse of an earlier candidate.
# A definite executable/argv mismatch must discard only that stale PID
# generation, keeping the other original, still-verified daemon identity.
create_smartdns_proc 2355 "$smartdns_Bin" "$smartdns_Conf" "" 12355
create_smartdns_proc 2356 "$smartdns_Bin" "$smartdns_Conf" "" 12356
PIDOF_STATUS=0; PIDOF_OUTPUT="2355 2356"
SMARTDNS_FULL_SCAN_REUSE_TRIGGER="$tmpdir/smartdns-full-scan-reuse-trigger"
smartdns_process_executable_matches()
{
    [ "$#" -eq 2 ] || return 2
    if [ "$1" -ef "$2" ]; then
        if [ "$1" = "$SMARTDNS_PROC_ROOT/2356/exe" ] &&
           [ ! -e "$SMARTDNS_FULL_SCAN_REUSE_TRIGGER" ]; then
            : > "$SMARTDNS_FULL_SCAN_REUSE_TRIGGER"
            write_proc_stat 2355 sh 22355
            rm -f "$SMARTDNS_PROC_ROOT/2355/exe"
            ln -s "$SMARTDNS_IMPOSTOR" "$SMARTDNS_PROC_ROOT/2355/exe"
            printf '%s\000' "$SMARTDNS_IMPOSTOR" > "$SMARTDNS_PROC_ROOT/2355/cmdline"
        fi
        return 0
    fi
    return 1
}
expect_smartdns_state 0 "late nonmatching PID reuse preserves remaining verified daemon"
[ -e "$SMARTDNS_FULL_SCAN_REUSE_TRIGGER" ] || fail "late candidate PID reuse was not injected"
[ "$(smartdns_read_process_start_time 2355)" = 22355 ] || fail "earlier SmartDNS PID generation was not replaced"
[ "$SMARTDNS_PROC_ROOT/2355/exe" -ef "$SMARTDNS_IMPOSTOR" ] || fail "earlier SmartDNS PID executable was not replaced"
[ "$smartdns_process_ids" = "2356:12356" ] || fail "scan did not discard only the reused PID: $smartdns_process_ids"
[ "$smartdns_process_pids" = "2356" ] || fail "scan exposed the recycled PID: $smartdns_process_pids"
SMARTDNS_LATE_SCAN_SIGNAL_LOG="$tmpdir/smartdns-late-scan-signals"
: > "$SMARTDNS_LATE_SCAN_SIGNAL_LOG"
kill()
{
    printf '%s %s\n' "$1" "$2" >> "$SMARTDNS_LATE_SCAN_SIGNAL_LOG"
    return 0
}
smartdns_signal_process_ids TERM "$smartdns_process_ids" ||
    fail "remaining verified SmartDNS process could not be signalled"
[ "$(cat "$SMARTDNS_LATE_SCAN_SIGNAL_LOG")" = "-TERM 2356" ] ||
    fail "late scan signalled a recycled PID or missed the remaining daemon"
unset -f smartdns_process_executable_matches kill
. "$SMARTDNS_TEST_DIR/../smartdns_process_lifecycle.sh"
rm -rf "$SMARTDNS_PROC_ROOT/2355" "$SMARTDNS_PROC_ROOT/2356"
pass "SmartDNS late unrelated PID reuse is skipped without losing other verified identities"

# An incomplete numeric proc entry makes the inventory UNKNOWN, never ABSENT.
mkdir -p "$SMARTDNS_PROC_ROOT/2351"
: > "$SMARTDNS_PROC_ROOT/2351/stat"
expect_smartdns_state 2 "incomplete procfs stat cannot prove absence"
rm -rf "$SMARTDNS_PROC_ROOT/2351"
PIDOF_STATUS=1; PIDOF_OUTPUT=
expect_smartdns_state 1 "complete procfs inventory confirms SmartDNS absence"
pass "unknown daemon state fails closed"

# Firmware ash may omit CONFIG_ASH_CMDCMD. Shadow the optional command
# builtin and exercise all production fallback paths without weakening the
# direct ls operation or shared-process-library loading.
if grep -Eq '^[[:space:]]*command[[:space:]]+-v([[:space:]]|$)' "$SMARTDNS_TEST_DIR/../smartdns_process_lifecycle.sh"; then
    fail "SmartDNS process lifecycle helper depends on optional ash command builtin"
fi
(
    command() { return 127; }
    if smartdns_process_scan_procfs; then scan_status=0; else scan_status=$?; fi
    [ "$scan_status" -eq 1 ] || {
        echo "procfs scan without command builtin returned $scan_status" >&2
        exit 1
    }
) || fail "SmartDNS procfs inventory depended on optional command builtin"
pass "procfs inventory uses direct ls without optional command builtin"

(
    command() { return 127; }
    unset -f pl_process_state
    PIDOF_STATUS=1
    PIDOF_OUTPUT=
    if smartdns_named_process_state smartdns; then named_status=0; else named_status=$?; fi
    [ "$named_status" -eq 1 ] || {
        echo "named-process fallback without command builtin returned $named_status" >&2
        exit 1
    }
) || fail "SmartDNS named process fallback could not load the shared lifecycle library"
pass "named process fallback loads shared helper without optional command builtin"

(
    command() { return 127; }
    unset -f pl_process_state
    if smartdns_process_confirm_absent; then absent_status=0; else absent_status=$?; fi
    [ "$absent_status" -eq 1 ] || {
        echo "confirmed-absent fallback without command builtin returned $absent_status" >&2
        exit 1
    }
) || fail "SmartDNS confirmed-absent fallback could not load the shared lifecycle library"
pass "confirmed-absent fallback loads shared helper without optional command builtin"


KILL_LOG="$tmpdir/signals.log"
: > "$KILL_LOG"
KILL_MODE=term-exit
kill() {
    printf '%s %s\n' "$1" "$2" >> "$KILL_LOG"
    case "$KILL_MODE:$1" in
        term-exit:-TERM)
            rm -rf "$SMARTDNS_PROC_ROOT/$2"
            PIDOF_STATUS=1; PIDOF_OUTPUT=
            ;;
        force:-KILL)
            rm -rf "$SMARTDNS_PROC_ROOT/$2"
            PIDOF_STATUS=1; PIDOF_OUTPUT=
            ;;
        unknown:-TERM)
            PIDOF_STATUS=2
            ;;
        still-running:-TERM|still-running:-KILL)
            : # Simulate a daemon which ignores both bounded stop signals.
            ;;
    esac
    return 0
}

# The genuine binary and exact service argv are insufficient without root
# ownership: a local user can launch the same image/configuration.
: > "$KILL_LOG"
create_smartdns_proc 2360 "$smartdns_Bin" "$smartdns_Conf" "" 23600
printf 'Name:\tsmartdns\nUid:\t1000\t1000\t1000\t1000\n' > "$SMARTDNS_PROC_ROOT/2360/status"
PIDOF_STATUS=0; PIDOF_OUTPUT=2360
if smartdns_process_state; then nonroot_state=0; else nonroot_state=$?; fi
[ "$nonroot_state" -eq 1 ] || fail "non-root SmartDNS lookalike state=$nonroot_state"
[ -z "$smartdns_process_ids" ] || fail "non-root SmartDNS lookalike entered the signal snapshot"
smartdns_stop_process || fail "non-root SmartDNS lookalike blocked an absent-service stop"
[ ! -s "$KILL_LOG" ] || fail "non-root SmartDNS lookalike received a signal"
pass "non-root exact-binary SmartDNS lookalike is excluded from stop authority"
rm -rf "$SMARTDNS_PROC_ROOT/2360"

# An unreadable or malformed UID record is UNKNOWN, never evidence of a
# managed daemon and never permission to signal the PID.
: > "$KILL_LOG"
create_smartdns_proc 2361 "$smartdns_Bin" "$smartdns_Conf" "" 23610
printf 'Name:\tsmartdns\nUid:\t0\tinvalid\t0\t0\n' > "$SMARTDNS_PROC_ROOT/2361/status"
PIDOF_STATUS=0; PIDOF_OUTPUT=2361
if smartdns_process_state; then malformed_uid_state=0; else malformed_uid_state=$?; fi
[ "$malformed_uid_state" -eq 2 ] || fail "malformed SmartDNS UID state=$malformed_uid_state"
if smartdns_stop_process; then malformed_uid_stop=0; else malformed_uid_stop=$?; fi
[ "$malformed_uid_stop" -eq 2 ] || fail "malformed SmartDNS UID stop=$malformed_uid_stop"
[ ! -s "$KILL_LOG" ] || fail "malformed SmartDNS UID record authorized a signal"
pass "malformed SmartDNS UID status fails closed without signalling"
rm -rf "$SMARTDNS_PROC_ROOT/2361"

# A zero start-time token cannot identify a SmartDNS process generation.
: > "$KILL_LOG"
create_smartdns_proc 2345 "$smartdns_Bin" "$smartdns_Conf" "" 0
PIDOF_STATUS=0; PIDOF_OUTPUT=2345
if smartdns_read_process_start_time 2345; then
    fail "zero SmartDNS start-time token was accepted"
else
    zero_start_status=$?
fi
[ "$zero_start_status" -eq 2 ] || fail "zero SmartDNS start-time read returned $zero_start_status"
if smartdns_process_state; then
    zero_state_status=0
else
    zero_state_status=$?
fi
[ "$zero_state_status" -eq 2 ] || fail "zero SmartDNS process identity returned $zero_state_status"
if smartdns_stop_process; then
    zero_stop_status=0
else
    zero_stop_status=$?
fi
[ "$zero_stop_status" -eq 2 ] || fail "zero SmartDNS process stop returned $zero_stop_status"
[ ! -s "$KILL_LOG" ] || fail "zero SmartDNS process identity authorized a signal"
pass "zero process start-time is UNKNOWN and never signalled"

create_smartdns_proc 2345 "$smartdns_Bin" "$smartdns_Conf" "" 22345
PIDOF_STATUS=0; PIDOF_OUTPUT=2345
smartdns_stop_process || fail "verified graceful stop failed"
grep -Fqx -- '-TERM 2345' "$KILL_LOG" || fail "stop did not target the validated PID"
[ "$(wc -l < "$KILL_LOG")" -eq 1 ] || fail "graceful stop unexpectedly escalated"
[ "$KILLALL_CALLS" -eq 0 ] || fail "graceful stop used name-wide killall"
pass "graceful signal is verified by fresh absent snapshot"

: > "$KILL_LOG"
create_smartdns_proc 2345 "$smartdns_Bin" "$smartdns_Conf" "" 32345
PIDOF_STATUS=0; PIDOF_OUTPUT=2345
KILL_MODE=force
smartdns_stop_process || fail "SIGKILL did not stop the same verified daemon"
grep -Fqx -- '-TERM 2345' "$KILL_LOG" || fail "force stop skipped TERM"
grep -Fqx -- '-KILL 2345' "$KILL_LOG" || fail "force stop did not target the validated PID"
[ "$(wc -l < "$KILL_LOG")" -eq 2 ] || fail "force stop used an unexpected signal sequence"
expected_force_signals=$(printf '%s\n' '-TERM 2345' '-KILL 2345')
[ "$(cat "$KILL_LOG")" = "$expected_force_signals" ] || fail "force stop signal order was not TERM then KILL"
[ "$KILLALL_CALLS" -eq 0 ] || fail "force stop used name-wide killall"
pass "force escalation occurs only after graceful timeout"

: > "$KILL_LOG"
create_smartdns_proc 2345 "$smartdns_Bin" "$smartdns_Conf" "" 37345
PIDOF_STATUS=0; PIDOF_OUTPUT=2345
KILL_MODE=still-running
if smartdns_stop_process; then
    fail "daemon still running after force escalation was accepted as stopped"
else
    stop_status=$?
fi
[ "$stop_status" -eq 1 ] || fail "daemon still running after force escalation returned $stop_status"
expected_stuck_signals=$(printf '%s\n' '-TERM 2345' '-KILL 2345')
[ "$(cat "$KILL_LOG")" = "$expected_stuck_signals" ] || fail "stuck daemon did not receive exactly TERM then KILL"
[ "$KILLALL_CALLS" -eq 0 ] || fail "stuck daemon stop used name-wide killall"
pass "daemon still running after force escalation is reported"

: > "$KILL_LOG"
create_smartdns_proc 2345 "$smartdns_Bin" "$smartdns_Conf" "" 42345
PIDOF_STATUS=0; PIDOF_OUTPUT=2345
KILL_MODE=unknown
if smartdns_stop_process; then fail "unknown post-TERM process inventory was accepted"; else stop_status=$?; fi
[ "$stop_status" -eq 2 ] || fail "unknown post-TERM state returned $stop_status"
[ "$(wc -l < "$KILL_LOG")" -eq 1 ] || fail "unknown inventory must prevent SIGKILL escalation"
[ "$KILLALL_CALLS" -eq 0 ] || fail "PID-scoped stop never calls name-wide killall"
pass "unknown post-signal state prevents force escalation"

# A PID reused for another executable between inventory and signal must not
# let the replacement process receive a signal.
: > "$KILL_LOG"
create_smartdns_proc 2345 "$smartdns_Bin" "$smartdns_Conf" "" 52345
snapshot_start=$(smartdns_process_identity 2345) || fail "could not snapshot a valid SmartDNS identity"
rm -f "$SMARTDNS_PROC_ROOT/2345/exe"
ln -s "$SMARTDNS_IMPOSTOR" "$SMARTDNS_PROC_ROOT/2345/exe"
smartdns_signal_process_ids TERM "2345:$snapshot_start" || fail "replacement process identity was not safely skipped"
[ ! -s "$KILL_LOG" ] || fail "replacement process received a signal"
pass "PID-scoped stop revalidates executable and start_time before signalling"

# PID reuse while procfs fields are being sampled must not combine the old
# executable link with the replacement process's stat/cmdline into one identity.
: > "$KILL_LOG"
create_smartdns_proc 2345 "$smartdns_Bin" "$smartdns_Conf" "" 62345
SMARTDNS_RACE_TRIGGER="$tmpdir/smartdns-race-trigger"
rm -f "$SMARTDNS_RACE_TRIGGER"
smartdns_process_executable_matches()
{
    [ "$#" -eq 2 ] || return 2
    [ "$1" -ef "$2" ] || return $?
    if [ "$1" = "$SMARTDNS_PROC_ROOT/2345/exe" ] &&
       [ ! -e "$SMARTDNS_RACE_TRIGGER" ]; then
        : > "$SMARTDNS_RACE_TRIGGER"
        # Recycle the PID immediately after the executable inode is checked.
        write_proc_stat 2345 smartdns 72345
        rm -f "$SMARTDNS_PROC_ROOT/2345/exe"
        ln -s "$SMARTDNS_IMPOSTOR" "$SMARTDNS_PROC_ROOT/2345/exe"
        printf '%s\000%s\000%s\000%s\000%s\000' \
            "$smartdns_Bin" "-f" "-c" "$smartdns_Conf" "" > "$SMARTDNS_PROC_ROOT/2345/cmdline"
    fi
    return 0
}
if smartdns_process_identity 2345; then
    fail "mixed old executable and replacement PID metadata were accepted"
else
    identity_race_status=$?
fi
[ -e "$SMARTDNS_RACE_TRIGGER" ] || fail "PID reuse during procfs sampling was not injected"
[ "$identity_race_status" -eq 2 ] || fail "mixed procfs identity returned status $identity_race_status instead of UNKNOWN"
[ ! -s "$KILL_LOG" ] || fail "mixed procfs identity caused a process signal"
unset -f smartdns_process_executable_matches
. "$SMARTDNS_TEST_DIR/../smartdns_process_lifecycle.sh"
rm -rf "$SMARTDNS_PROC_ROOT/2345"
pass "PID identity rejects mixed procfs reads across start_time change"


# Verify the downloaded Adblock Plus list is converted to SmartDNS syntax.
SMARTDNS_TEST_DIR=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
. "$SMARTDNS_TEST_DIR/../smartdns_config_file.sh"
sed -n '/^smartdns_prepare_adblock_filter()/,/^}/p' "$SMARTDNS_TEST_DIR/../smartdns.sh" > "$tmpdir/adblock-function.sh"
[ -s "$tmpdir/adblock-function.sh" ] || fail "adblock filter helper missing"
. "$tmpdir/adblock-function.sh"
mkdir -p "$tmpdir/adblock"

cat > "$tmpdir/adblock/adblock-plus.txt" <<'RULES'
! Example filter list
||ads.example^
||tracker.example^
@@||allowed.example^
||wildcard.*.example^
||-invalid.example^
||bad..example^
||ads.example^$important
RULES
cat > "$tmpdir/adblock/adblock-plus.expected" <<'RULES'
address=/ads.example/0.0.0.0
address=/tracker.example/0.0.0.0
RULES
smartdns_prepare_adblock_filter "$tmpdir/adblock/adblock-plus.txt" "$tmpdir/adblock/converted.conf" || fail "Adblock Plus conversion failed"
cmp "$tmpdir/adblock/adblock-plus.expected" "$tmpdir/adblock/converted.conf" || fail "Adblock Plus rules were not converted precisely"
pass "Adblock Plus rules convert to SmartDNS address directives"

cat > "$tmpdir/adblock/native-smartdns.conf" <<'RULES'
# Native SmartDNS address rules
address=/ads.example/0.0.0.0
address=/tracker.example/0.0.0.0
RULES
smartdns_prepare_adblock_filter "$tmpdir/adblock/native-smartdns.conf" "$tmpdir/adblock/native-output.conf" || fail "native SmartDNS filter copy failed"
cmp "$tmpdir/adblock/native-smartdns.conf" "$tmpdir/adblock/native-output.conf" || fail "native SmartDNS address directives were altered"
pass "native SmartDNS address rules remain unchanged"

printf 'preserve-on-error\n' > "$tmpdir/adblock/preserved.conf"
cat > "$tmpdir/adblock/mixed-native.conf" <<'RULES'
# Valid address rule mixed with unrelated daemon configuration.
address=/ads.example/0.0.0.0
server 1.1.1.1
bind :53
conf-file /etc/passwd
RULES
if smartdns_prepare_adblock_filter "$tmpdir/adblock/mixed-native.conf" "$tmpdir/adblock/preserved.conf"; then
    fail "native SmartDNS filter accepted unrelated daemon directives"
fi
grep -Fxq 'preserve-on-error' "$tmpdir/adblock/preserved.conf" || fail "rejected native filter replaced the previous output"
pass "native SmartDNS filter rejects unrelated directives and preserves the previous output"

printf 'no supported filter rules\n' > "$tmpdir/adblock/invalid.txt"
if smartdns_prepare_adblock_filter "$tmpdir/adblock/invalid.txt" "$tmpdir/adblock/preserved.conf"; then
    fail "unsupported adblock input was accepted"
fi
grep -Fxq 'preserve-on-error' "$tmpdir/adblock/preserved.conf" || fail "failed conversion replaced the previous output"
if smartdns_prepare_adblock_filter "$tmpdir/adblock/missing.txt" "$tmpdir/adblock/preserved.conf"; then
    fail "missing adblock input was accepted"
fi
grep -Fxq 'preserve-on-error' "$tmpdir/adblock/preserved.conf" || fail "missing input replaced the previous output"
pass "failed adblock conversion preserves the previous output"

# Adbyby shares the strict tri-state parser: a failed lookup must not
# masquerade as "not running" and silently skip a DNS ownership update.
SMARTDNS_TEST_DIR=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
. "$SMARTDNS_TEST_DIR/../smartdns_config_file.sh"
sed -n '/^Change_adbyby () {$/,/^}/p' "$SMARTDNS_TEST_DIR/../smartdns.sh" > "$tmpdir/change-adbyby.sh"
[ -s "$tmpdir/change-adbyby.sh" ] || fail "Change_adbyby helper missing"
. "$tmpdir/change-adbyby.sh"
smartdns_nvram_read_checked() {
    ADDBYBY_NVRAM_READS=$((ADDBYBY_NVRAM_READS + 1))
    case "$1" in
        adbyby_enable|adbyby_add) smartdns_nvram_value=1; return 0 ;;
        *) return 2 ;;
    esac
}
nvram() {
    ADDBYBY_NVRAM_WRITES=$((ADDBYBY_NVRAM_WRITES + 1))
    return 0
}
logger() { :; }
PIDOF_EXPECTED_NAME=adbyby
ADDBYBY_NVRAM_READS=0
ADDBYBY_NVRAM_WRITES=0
sdns_enable=0
hosts_type=SmartDNS
action=start

# BusyBox pidof can miss a live process when procfs enumeration is incomplete.
# The shared scanner must find Adbyby by its /proc/PID/stat comm before the
# caller decides whether DNS ownership needs to move.
write_proc_stat 2450 adbyby 24500
PIDOF_STATUS=1; PIDOF_OUTPUT=
Change_adbyby || fail "procfs-discovered Adbyby did not permit its DNS ownership transition"
[ "$ADDBYBY_NVRAM_READS" -eq 2 ] || fail "procfs-discovered Adbyby did not read both owner settings"
[ "$ADDBYBY_NVRAM_WRITES" -eq 1 ] || fail "procfs-discovered Adbyby did not persist the DNS owner"
[ "$hosts_type" = dnsmasq ] || fail "procfs-discovered Adbyby left DNS ownership on SmartDNS"
pass "procfs discovers live Adbyby omitted by pidof"
rm -rf "$SMARTDNS_PROC_ROOT/2450"

ADDBYBY_NVRAM_READS=0
ADDBYBY_NVRAM_WRITES=0
hosts_type=SmartDNS
PIDOF_STATUS=1; PIDOF_OUTPUT=
Change_adbyby || fail "confirmed-absent Adbyby was not a safe no-op"
[ "$ADDBYBY_NVRAM_READS" -eq 0 ] || fail "absent Adbyby triggered NVRAM reads"

# An incomplete procfs entry makes absence UNKNOWN and must not change DNS.
mkdir -p "$SMARTDNS_PROC_ROOT/2451"
: > "$SMARTDNS_PROC_ROOT/2451/stat"
if Change_adbyby; then
    fail "incomplete Adbyby procfs inventory was accepted as absent"
else
    adbyby_status=$?
fi
[ "$adbyby_status" -eq 2 ] || fail "incomplete Adbyby procfs inventory returned $adbyby_status"
[ "$ADDBYBY_NVRAM_READS" -eq 0 ] || fail "unknown Adbyby procfs state read DNS settings"
[ "$ADDBYBY_NVRAM_WRITES" -eq 0 ] || fail "unknown Adbyby procfs state wrote NVRAM"
rm -rf "$SMARTDNS_PROC_ROOT/2451"
pass "incomplete Adbyby procfs inventory fails closed"

for mode in unknown empty_success inconsistent malformed; do
    case "$mode" in
        unknown) PIDOF_STATUS=2; PIDOF_OUTPUT= ;;
        empty_success) PIDOF_STATUS=0; PIDOF_OUTPUT= ;;
        inconsistent) PIDOF_STATUS=1; PIDOF_OUTPUT=123 ;;
        malformed) PIDOF_STATUS=0; PIDOF_OUTPUT="123 bad" ;;
    esac
    if Change_adbyby; then
        fail "Adbyby process state $mode was accepted"
    else
        adbyby_status=$?
    fi
    [ "$adbyby_status" -eq 2 ] || fail "Adbyby process state $mode returned $adbyby_status"
    [ "$ADDBYBY_NVRAM_READS" -eq 0 ] || fail "unknown Adbyby state $mode changed DNS policy"
    [ "$ADDBYBY_NVRAM_WRITES" -eq 0 ] || fail "unknown Adbyby state $mode wrote NVRAM"
done
PIDOF_STATUS=0; PIDOF_OUTPUT=123
Change_adbyby || fail "running Adbyby process did not permit the configured transition"
[ "$ADDBYBY_NVRAM_READS" -eq 2 ] || fail "running Adbyby did not read both owner settings"
[ "$ADDBYBY_NVRAM_WRITES" -eq 1 ] || fail "running Adbyby did not apply its single owner update"
[ "$hosts_type" = dnsmasq ] || fail "running Adbyby transition did not update the DNS owner"
pass "Adbyby process inventory errors preserve DNS ownership"

echo "SmartDNS process lifecycle regression: PASS"
