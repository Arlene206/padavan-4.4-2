#!/bin/sh
set -eu
repo_root=$(CDPATH= cd -- "$(dirname "$0")/../../../.." && pwd)
lib="${PROCESS_LIFECYCLE_LIB:-$repo_root/trunk/user/shared/scripts/process_lifecycle.sh}"
tmp=$(mktemp -d "${TMPDIR:-/tmp}/process-lifecycle.XXXXXX")
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
mkdir -p "$tmp/bin" "$tmp/proc"
state_file="$tmp/state"; events_file="$tmp/events"
PL_PROC_ROOT="$tmp/proc"
export PL_PROC_ROOT
cat > "$tmp/bin/pidof" <<'STUB'
#!/bin/sh
case "$(cat "$PL_TEST_STATE")" in
 running|stubborn|pid-reused|long-name|long-script|long-script-race|long-script-exec-race) echo 123; exit 0 ;;
 long-name-fallback|snapshot-fallback|snapshot-fallback-unknown|snapshot-race) exit 1 ;;
 foreign) exit 1 ;;
 multiple|multi-process) echo "123 456"; exit 0 ;;
 replacement) echo 456; exit 0 ;;
 absent) exit 1 ;;
 unknown) exit 2 ;;
 empty-success) exit 0 ;;
 malformed) echo "123 nope"; exit 0 ;;
 inconsistent) echo 123; exit 1 ;;
 late)
     if [ ! -e "$PL_TEST_LATE_PIDOF_FILE" ]; then
         : > "$PL_TEST_LATE_PIDOF_FILE"
         exit 1
     fi
     echo 654; exit 0 ;;
 late-stale)
     if [ ! -e "$PL_TEST_LATE_PIDOF_FILE" ]; then
         : > "$PL_TEST_LATE_PIDOF_FILE"
         exit 1
     fi
     echo 654; exit 0 ;;
 *) exit 2 ;;
esac
STUB
cat > "$tmp/bin/ls" <<'STUB'
#!/bin/sh
/bin/ls "$@"
pl_ls_status=$?
case "$(cat "$PL_TEST_STATE")" in late|snapshot-race)
    if [ ! -e "$PL_TEST_LATE_LS_FILE" ]; then
    : > "$PL_TEST_LATE_LS_FILE"
    mkdir -p "$PL_PROC_ROOT/654"
    printf '%s\n' '654 (test-daemon) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19' > "$PL_PROC_ROOT/654/stat"
    fi ;;
esac
exit "$pl_ls_status"
STUB
cat > "$tmp/bin/killall" <<'STUB'
#!/bin/sh
printf 'UNEXPECTED_KILLALL:%s\n' "$*" >> "$PL_UNEXPECTED_KILLALL_FILE"
exit 0
STUB
cat > "$tmp/bin/hexdump" <<'STUB'
#!/bin/sh
[ "$#" -ge 3 ] && [ "$1" = "-v" ] && [ "$2" = "-e" ] &&
    [ "$3" = '1/1 "%02x"' ] || exit 2
if [ "$#" -eq 4 ]; then
    pl_hex_source=$4
elif [ "$#" -eq 3 ]; then
    pl_hex_source=-
else
    exit 2
fi
pl_hex_output=$(/usr/bin/od -A n -v -t x1 "$pl_hex_source" |
    /usr/bin/awk '{ for (i = 1; i <= NF; i++) printf "%s", $i }') || exit $?
if [ "$pl_hex_source" = "$PL_PROC_ROOT/123/cmdline" ] &&
   [ "$(cat "$PL_TEST_STATE")" = long-script-race ] &&
   [ ! -e "$PL_TEST_IDENTITY_RACE_FILE" ]; then
    : > "$PL_TEST_IDENTITY_RACE_FILE"
    printf '%s\n' '123 (transmission-da) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 504' > "$PL_PROC_ROOT/123/stat"
fi
if [ "$pl_hex_source" = "$PL_PROC_ROOT/123/cmdline" ] &&
   [ "$(cat "$PL_TEST_STATE")" = long-script-exec-race ] &&
   [ ! -e "$PL_TEST_IDENTITY_RACE_FILE" ]; then
    : > "$PL_TEST_IDENTITY_RACE_FILE"
    printf '/bin/sh\000/etc/init.d/not-transmission-daemon\000--foreground\000' > "$PL_PROC_ROOT/123/cmdline"
fi
printf '%s' "$pl_hex_output"
STUB
cat > "$tmp/bin/pgrep" <<'STUB'
#!/bin/sh
[ "$1" = "-f" ] && [ "$2" = "$PL_TEST_PATTERN" ] || exit 2
case "$(cat "$PL_PATTERN_STATE_FILE")" in
    running) printf '%s\n' 456; exit 0 ;;
    multiple) printf '%s\n' 456 457; exit 0 ;;
    absent) exit 1 ;;
    late)
        if [ -e "$PL_PATTERN_LATE_FILE" ]; then printf '%s\n' 459; exit 0; fi
        : > "$PL_PATTERN_LATE_FILE"
        exit 1 ;;
    self)
        if [ -e "$PL_PATTERN_SELF_FILE" ]; then
            printf '%s\n' "$PL_TEST_CALLER_PID"
            exit 0
        fi
        : > "$PL_PATTERN_SELF_FILE"
        exit 1 ;;
    unknown) exit 2 ;;
    empty-success) exit 0 ;;
    malformed) printf '%s\n' '456 nope'; exit 0 ;;
    pid1) printf '%s\n' 1; exit 0 ;;
    *) exit 2 ;;
esac
STUB
cat > "$tmp/bin/sleep" <<'STUB'
#!/bin/sh
echo sleep >> "$PL_TEST_EVENTS"
if [ -n "$PL_TEST_SLEEP_COUNT" ]; then
    pl_sleep_count=0
    [ -r "$PL_TEST_SLEEP_COUNT" ] && pl_sleep_count=$(cat "$PL_TEST_SLEEP_COUNT")
    pl_sleep_count=$((pl_sleep_count + 1))
    echo "$pl_sleep_count" > "$PL_TEST_SLEEP_COUNT"
    if [ "$PL_TEST_SLEEP_AFTER" -gt 0 ] && [ "$pl_sleep_count" -ge "$PL_TEST_SLEEP_AFTER" ]; then
        echo "$PL_TEST_SLEEP_STATE" > "$PL_TEST_STATE"
        if [ "$PL_TEST_SLEEP_STATE" = running ]; then
            mkdir -p "$PL_PROC_ROOT/123"
            printf '%s\n' '123 (test-daemon) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 100' > "$PL_PROC_ROOT/123/stat"
        fi
    fi
fi
exit "$PL_SLEEP_STATUS"
STUB
chmod 755 "$tmp/bin/"*
PATH="$tmp/bin:$PATH"
PL_TEST_STATE="$state_file"; PL_TEST_EVENTS="$events_file"
PL_UNEXPECTED_KILLALL_FILE="$tmp/unexpected-killall"
PL_TEST_LATE_PIDOF_FILE="$tmp/late-pidof-once"
PL_TEST_LATE_LS_FILE="$tmp/late-ls-once"
PL_TEST_IDENTITY_RACE_FILE="$tmp/identity-race-once"
PL_PATTERN_STATE_FILE="$tmp/pattern-state"
PL_PATTERN_LATE_FILE="$tmp/pattern-late-once"
PL_PATTERN_SELF_FILE="$tmp/pattern-self-once"
PL_TEST_CALLER_PID=$$
PL_TEST_PATTERN='(^|[[:space:]])/usr/bin/ipkg[.]sh([[:space:]]|$)'
echo absent > "$PL_PATTERN_STATE_FILE"
export PL_PATTERN_STATE_FILE PL_PATTERN_LATE_FILE PL_PATTERN_SELF_FILE PL_TEST_CALLER_PID PL_TEST_PATTERN
PL_TEST_SLEEP_COUNT="$tmp/sleep-count"; PL_TEST_SLEEP_AFTER=0; PL_TEST_SLEEP_STATE=running
PL_TERM_STATE=absent; PL_KILL_STATE=absent
PL_TERM_STATUS=0; PL_KILL_STATUS=0; PL_SLEEP_STATUS=0
PL_HUP_BEHAVIOR=delivered
export PL_TEST_IDENTITY_RACE_FILE
export PATH PL_TEST_STATE PL_TEST_EVENTS PL_TEST_SLEEP_COUNT PL_TEST_SLEEP_AFTER PL_TEST_SLEEP_STATE PL_TEST_LATE_PIDOF_FILE PL_TEST_LATE_LS_FILE PL_UNEXPECTED_KILLALL_FILE
export PL_TERM_STATE PL_KILL_STATE PL_TERM_STATUS PL_KILL_STATUS PL_SLEEP_STATUS PL_HUP_BEHAVIOR
. "$lib"
# A complete fake procfs namespace must contain a numeric PID entry even when
# the target daemon is absent. Keep init present for the baseline ABSENT tests.
mkdir -p "$PL_PROC_ROOT/1"
printf '%s\n' '1 (init) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 100' > "$PL_PROC_ROOT/1/stat"
pl_test_write_process_stat() {
    pl_test_stat_pid="$1"; pl_test_stat_comm="$2"; pl_test_stat_start="$3"
    mkdir -p "$PL_PROC_ROOT/$pl_test_stat_pid"
    printf '%s (%s) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 %s\n' "$pl_test_stat_pid" "$pl_test_stat_comm" "$pl_test_stat_start" > "$PL_PROC_ROOT/$pl_test_stat_pid/stat"
}
pl_test_prepare_target() {
    rm -rf "$PL_PROC_ROOT/123" "$PL_PROC_ROOT/456"
    pl_test_write_process_stat 123 test-daemon 100
}
pl_signal_pid() {
    PL_TEST_SIGNAL_NAME="$1"; PL_TEST_SIGNAL_PID="$2"
    printf '%s:%s\n' "$PL_TEST_SIGNAL_NAME" "$PL_TEST_SIGNAL_PID" >> "$PL_TEST_EVENTS"
    case "$PL_TEST_SIGNAL_NAME" in
        HUP)
            case "$PL_HUP_BEHAVIOR" in
                delivered) return 0 ;;
                gone)
                    rm -rf "$PL_PROC_ROOT/$PL_TEST_SIGNAL_PID"
                    return 1 ;;
                reused)
                    pl_test_write_process_stat "$PL_TEST_SIGNAL_PID" test-daemon 200
                    return 1 ;;
                fail-live) return 1 ;;
                partial)
                    if [ "$PL_TEST_SIGNAL_PID" = 123 ]; then
                        return 0
                    fi
                    rm -rf "$PL_PROC_ROOT/$PL_TEST_SIGNAL_PID"
                    return 1 ;;
                *) return 2 ;;
            esac ;;
        TERM)
            echo "$PL_TERM_STATE" > "$PL_TEST_STATE"
            case "$PL_TERM_STATE" in
                absent) rm -rf "$PL_PROC_ROOT/$PL_TEST_SIGNAL_PID" ;;
                replacement)
                    rm -rf "$PL_PROC_ROOT/$PL_TEST_SIGNAL_PID"
                    pl_test_write_process_stat 456 test-daemon 300 ;;
                pid-reused) pl_test_write_process_stat "$PL_TEST_SIGNAL_PID" test-daemon 200 ;;
                foreign) pl_test_write_process_stat "$PL_TEST_SIGNAL_PID" foreign-daemon 100 ;;
            esac
            return "$PL_TERM_STATUS" ;;
        KILL)
            echo "$PL_KILL_STATE" > "$PL_TEST_STATE"
            [ "$PL_KILL_STATE" = absent ] && rm -rf "$PL_PROC_ROOT/$PL_TEST_SIGNAL_PID"
            return "$PL_KILL_STATUS" ;;
        *) return 2 ;;
    esac
}
count_event() { awk -v wanted="$1" '$0 == wanted { n++ } END { print n + 0 }' "$events_file"; }
fail() { echo "shared process lifecycle regression: FAIL: $*" >&2; exit 1; }

# The pidof success path must validate a real procfs identity, not only
# trust a syntactically valid PID token returned by an earlier snapshot.
pl_test_write_process_stat 123 test-daemon 100
echo running > "$state_file"
if pl_process_state test-daemon; then actual=0; else actual=$?; fi
[ "$actual" -eq 0 ] || fail "live pidof candidate classified as $actual"
rm -rf "$PL_PROC_ROOT/123"
for item in "absent:1" "unknown:2" "empty-success:2" "malformed:2" "inconsistent:2"; do
 state="${item%%:*}"; expected="${item#*:}"; echo "$state" > "$state_file"
 if pl_process_state test-daemon; then actual=0; else actual=$?; fi
 [ "$actual" -eq "$expected" ] || fail "$state classified as $actual, expected $expected"
done
echo running > "$state_file"
if pl_process_state test-daemon; then actual=0; else actual=$?; fi
[ "$actual" -eq 2 ] || fail "stale pidof PID was classified as $actual instead of UNKNOWN"
pl_test_write_process_stat 123 foreign-daemon 100
if pl_process_state test-daemon; then actual=0; else actual=$?; fi
[ "$actual" -eq 2 ] || fail "recycled pidof PID was classified as $actual instead of UNKNOWN"
rm -rf "$PL_PROC_ROOT/123"
pl_test_write_process_stat 456 test-daemon 200
echo multiple > "$state_file"
if pl_process_state test-daemon; then actual=0; else actual=$?; fi
[ "$actual" -eq 0 ] || fail "valid second PID in whitespace-separated pidof output returned $actual"
rm -rf "$PL_PROC_ROOT/456"
echo "pidof candidates require a live matching procfs identity: PASS"

# pidof's whitespace-separated multi-PID output must be normalized before
# validating each process. Every live instance must remain in the stop snapshot.
pl_test_write_process_stat 123 test-daemon 100
pl_test_write_process_stat 456 test-daemon 200
echo multi-process > "$state_file"
pl_multi_snapshot=$(pl_process_snapshot test-daemon) ||
    fail "multi-PID process snapshot was rejected"
pl_multi_expected=$(printf '123 100\n456 200')
[ "$pl_multi_snapshot" = "$pl_multi_expected" ] ||
    fail "multi-PID process snapshot lost or merged candidates: [$pl_multi_snapshot]"
: > "$events_file"
PL_TERM_STATE=absent; PL_TERM_STATUS=0
pl_stop_named test-daemon 2 1 ||
    fail "multi-PID process stop failed"
[ "$(count_event 'TERM:123')" -eq 1 ] ||
    fail "multi-PID stop omitted first process"
[ "$(count_event 'TERM:456')" -eq 1 ] ||
    fail "multi-PID stop omitted second process"
echo "multi-PID procfs snapshots preserve and stop every PID: PASS"

# When pidof reports no complete list, procfs fallback must collect every
# matching PID/start-time pair twice before allowing PID-scoped signals.
pl_test_write_process_stat 123 test-daemon 100
pl_test_write_process_stat 456 test-daemon 200
echo snapshot-fallback > "$state_file"
pl_fallback_snapshot=$(pl_process_snapshot test-daemon) ||
    fail "stable procfs fallback snapshot was rejected"
pl_fallback_expected=$(printf '123 100\n456 200')
[ "$pl_fallback_snapshot" = "$pl_fallback_expected" ] ||
    fail "procfs fallback snapshot lost a process: [$pl_fallback_snapshot]"
: > "$events_file"
PL_TERM_STATE=absent; PL_TERM_STATUS=0
pl_stop_named test-daemon 2 1 ||
    fail "procfs fallback process stop failed"
[ "$(count_event 'TERM:123')" -eq 1 ] ||
    fail "procfs fallback stop omitted first process"
[ "$(count_event 'TERM:456')" -eq 1 ] ||
    fail "procfs fallback stop omitted second process"
rm -rf "$PL_PROC_ROOT/123" "$PL_PROC_ROOT/456"
echo absent > "$state_file"
echo "procfs fallback builds a complete stable multi-PID stop snapshot: PASS"

# An unreadable unrelated PID invalidates a fallback snapshot. A partial list
# must never be used to signal only the subset that happened to be readable.
pl_test_write_process_stat 123 test-daemon 300
mkdir -p "$PL_PROC_ROOT/457/stat"
echo snapshot-fallback-unknown > "$state_file"
if pl_process_snapshot test-daemon >/dev/null; then
    fail "incomplete procfs fallback snapshot was accepted"
else
    pl_fallback_status=$?
fi
[ "$pl_fallback_status" -eq 2 ] ||
    fail "incomplete procfs fallback returned $pl_fallback_status instead of UNKNOWN"
: > "$events_file"
if pl_stop_named test-daemon 1 1; then
    fail "incomplete procfs fallback authorized a stop"
else
    pl_fallback_status=$?
fi
[ "$pl_fallback_status" -eq 2 ] ||
    fail "incomplete procfs fallback stop returned $pl_fallback_status"
[ ! -s "$events_file" ] ||
    fail "incomplete procfs fallback sent a signal"
rm -rf "$PL_PROC_ROOT/123" "$PL_PROC_ROOT/457"
echo absent > "$state_file"
echo "incomplete procfs snapshots remain UNKNOWN and cannot signal: PASS"

# The procfs inventory must be stable across both full passes. Simulate a
# matching daemon arriving after the first directory listing: neither a
# partial snapshot nor a later retry may authorize a signal.
pl_test_write_process_stat 123 test-daemon 400
echo snapshot-race > "$state_file"
rm -f "$PL_TEST_LATE_LS_FILE"
if pl_process_snapshot test-daemon >/dev/null; then
    fail "changing procfs inventory was accepted as a complete snapshot"
else
    pl_race_status=$?
fi
[ "$pl_race_status" -eq 2 ] ||
    fail "changing procfs inventory returned $pl_race_status instead of UNKNOWN"
[ -d "$PL_PROC_ROOT/654" ] ||
    fail "snapshot race did not insert the late process fixture"
rm -rf "$PL_PROC_ROOT/654"
rm -f "$PL_TEST_LATE_LS_FILE"
: > "$events_file"
if pl_stop_named test-daemon 1 1; then
    fail "stop accepted a procfs inventory that changed between passes"
else
    pl_race_status=$?
fi
[ "$pl_race_status" -eq 2 ] ||
    fail "raced procfs stop returned $pl_race_status instead of UNKNOWN"
[ ! -s "$events_file" ] ||
    fail "raced procfs stop sent a signal from an incomplete snapshot"
rm -rf "$PL_PROC_ROOT/123" "$PL_PROC_ROOT/654"
echo absent > "$state_file"
echo "changing procfs inventory remains UNKNOWN and cannot signal: PASS"

# transmission-daemon exceeds Linux TASK_COMM_LEN. pidof returns its PID by
# argv[0], while /proc/PID/stat exposes only the truncated comm field.
pl_test_write_process_stat 123 transmission-da 500
printf '%s\000%s\000' /opt/bin/transmission-daemon --foreground > "$PL_PROC_ROOT/123/cmdline"
echo long-name > "$state_file"
if pl_process_state transmission-daemon; then actual=0; else actual=$?; fi
[ "$actual" -eq 0 ] || fail "long executable name with truncated comm classified as $actual"
pl_long_snapshot=$(pl_process_snapshot transmission-daemon) ||
    fail "long executable name snapshot was rejected"
[ "$pl_long_snapshot" = "123 500" ] ||
    fail "long executable identity snapshot mismatch: [$pl_long_snapshot]"
: > "$events_file"
PL_TERM_STATE=absent; PL_TERM_STATUS=0
pl_stop_named transmission-daemon 1 1 ||
    fail "long executable name stop failed"
[ "$(count_event 'TERM:123')" -eq 1 ] ||
    fail "long executable name was not signalled by its captured PID"

# Long scripts expose the interpreter in argv[0] and their own path in argv[1].
# The truncated comm prefix still corroborates the requested daemon name.
pl_test_write_process_stat 123 transmission-da 504
printf '/bin/sh\000/etc/init.d/transmission-daemon\000--foreground\000' > "$PL_PROC_ROOT/123/cmdline"
echo long-script > "$state_file"
if pl_process_state transmission-daemon; then actual=0; else actual=$?; fi
[ "$actual" -eq 0 ] ||
    fail "long script with matching argv[1] was classified as $actual"
pl_script_snapshot=$(pl_process_snapshot transmission-daemon) ||
    fail "long script process snapshot was rejected"
[ "$pl_script_snapshot" = "123 504" ] ||
    fail "long script process snapshot mismatch: [$pl_script_snapshot]"
: > "$events_file"
PL_TERM_STATE=absent; PL_TERM_STATUS=0
pl_stop_named transmission-daemon 1 1 ||
    fail "long script process stop failed"
[ "$(count_event 'TERM:123')" -eq 1 ] ||
    fail "long script process was not signalled by its captured PID"
rm -rf "$PL_PROC_ROOT/123"
echo absent > "$state_file"
echo "long script argv[1] identity remains fenced by truncated comm: PASS"

# A PID may be recycled after the first stat read but before cmdline is read.
# Same truncated comm plus matching argv[1] must not combine identities from
# two process generations or authorize a signal against the replacement.
pl_test_write_process_stat 123 transmission-da 503
printf '/bin/sh\000/etc/init.d/transmission-daemon\000--foreground\000' > "$PL_PROC_ROOT/123/cmdline"
echo long-script-race > "$state_file"
rm -f "$PL_TEST_IDENTITY_RACE_FILE"
if pl_process_snapshot transmission-daemon >/dev/null; then
    fail "PID reuse during cmdline sampling produced a process snapshot"
else
    pl_identity_race_status=$?
fi
[ "$pl_identity_race_status" -eq 2 ] ||
    fail "PID reuse during cmdline sampling returned $pl_identity_race_status instead of UNKNOWN"
[ -e "$PL_TEST_IDENTITY_RACE_FILE" ] ||
    fail "procfs identity race fixture did not replace the PID generation"
pl_test_write_process_stat 123 transmission-da 505
rm -f "$PL_TEST_IDENTITY_RACE_FILE"
: > "$events_file"
if pl_stop_named transmission-daemon 1 1; then
    fail "stop accepted PID reuse during cmdline sampling"
else
    pl_identity_race_status=$?
fi
[ "$pl_identity_race_status" -eq 2 ] ||
    fail "raced stop returned $pl_identity_race_status instead of UNKNOWN"
[ ! -s "$events_file" ] ||
    fail "raced stop signalled a PID whose stat/cmdline came from different generations"
rm -rf "$PL_PROC_ROOT/123"
echo absent > "$state_file"
echo "PID reuse during cmdline sampling remains UNKNOWN and cannot signal: PASS"

# execve() can replace argv[1] without changing PID, start_time or the
# truncated 15-byte comm. The second byte-for-byte cmdline sample must detect
# the change before a stop can signal the captured PID.
pl_test_write_process_stat 123 transmission-da 506
printf '/bin/sh\\000/etc/init.d/transmission-daemon\\000--foreground\\000' > "$PL_PROC_ROOT/123/cmdline"
echo long-script-exec-race > "$state_file"
rm -f "$PL_TEST_IDENTITY_RACE_FILE"
: > "$events_file"
if pl_stop_named transmission-daemon 1 1; then
    fail "execve during cmdline sampling authorized a process stop"
else
    pl_exec_race_status=$?
fi
[ "$pl_exec_race_status" -eq 2 ] ||
    fail "execve during cmdline sampling returned $pl_exec_race_status instead of UNKNOWN"
[ -e "$PL_TEST_IDENTITY_RACE_FILE" ] ||
    fail "execve identity race fixture did not replace argv[1]"
[ ! -s "$events_file" ] ||
    fail "execve during cmdline sampling signalled the replacement command"
rm -rf "$PL_PROC_ROOT/123"
rm -f "$PL_TEST_IDENTITY_RACE_FILE"
echo absent > "$state_file"
echo "execve during cmdline sampling remains UNKNOWN and cannot signal: PASS"

# A pidof status-1 fallback must retain the argv[0]-verified generation so
# shutdown can still target the exact long-name process safely.
pl_test_write_process_stat 123 transmission-da 501
printf '%s\000%s\000' /opt/bin/transmission-daemon --foreground > "$PL_PROC_ROOT/123/cmdline"
echo long-name-fallback > "$state_file"
pl_long_fallback_snapshot=$(pl_process_snapshot transmission-daemon) ||
    fail "long-name procfs fallback snapshot was rejected"
[ "$pl_long_fallback_snapshot" = "123 501" ] ||
    fail "long-name procfs fallback snapshot mismatch: [$pl_long_fallback_snapshot]"
: > "$events_file"
PL_TERM_STATE=absent; PL_TERM_STATUS=0
pl_stop_named transmission-daemon 1 1 ||
    fail "long-name procfs fallback stop failed"
[ "$(count_event 'TERM:123')" -eq 1 ] ||
    fail "long-name procfs fallback did not signal the captured PID"
rm -rf "$PL_PROC_ROOT/123"
echo absent > "$state_file"
echo "long-name procfs fallback preserves argv0 identity through shutdown: PASS"

# A matching truncated comm must not override a different executable argv[0].
pl_test_write_process_stat 123 transmission-da 501
printf '%s\000' /opt/bin/not-transmission-daemon > "$PL_PROC_ROOT/123/cmdline"
echo long-name > "$state_file"
if pl_process_state transmission-daemon; then actual=0; else actual=$?; fi
[ "$actual" -eq 2 ] ||
    fail "truncated comm without matching argv[0] returned $actual instead of UNKNOWN"
rm -rf "$PL_PROC_ROOT/123"
echo absent > "$state_file"
echo "long executable names require matching argv[0] when comm is truncated: PASS"

# argv[0] can contain newlines before its first NUL. A line-oriented parser
# would accept this unrelated process because its first line looks correct.
pl_test_write_process_stat 123 transmission-da 502
printf '/opt/bin/transmission-daemon\nnot-the-real-argv0\000' > "$PL_PROC_ROOT/123/cmdline"
echo long-name > "$state_file"
if pl_process_state transmission-daemon; then actual=0; else actual=$?; fi
[ "$actual" -eq 2 ] ||
    fail "newline-suffixed argv[0] was accepted as the daemon (state=$actual)"
: > "$events_file"
if pl_stop_named transmission-daemon 1 1; then
    fail "newline-suffixed argv[0] was signalled as the daemon"
else
    status=$?
fi
[ "$status" -eq 2 ] || fail "newline-suffixed argv[0] stop returned $status"
[ ! -s "$events_file" ] || fail "newline-suffixed argv[0] received a lifecycle signal"
rm -rf "$PL_PROC_ROOT/123"
echo absent > "$state_file"
echo "long executable names require exact NUL-delimited argv[0] identity: PASS"

# A procfs record with a matching truncated comm but an empty argv[0] is
# incomplete identity, not proof that the process is a different executable.
pl_test_write_process_stat 123 transmission-da 503
printf '\000\000' > "$PL_PROC_ROOT/123/cmdline"
if pl_process_start_time 123 transmission-daemon >/dev/null 2>&1; then
    fail "all-NUL argv[0] was accepted as a verified daemon identity"
else
    status=$?
fi
[ "$status" -eq 2 ] || fail "all-NUL argv[0] returned $status instead of UNKNOWN"
echo long-name > "$state_file"
if pl_process_state transmission-daemon; then actual=0; else actual=$?; fi
[ "$actual" -eq 2 ] || fail "all-NUL argv[0] process state was $actual instead of UNKNOWN"
: > "$events_file"
if pl_stop_named transmission-daemon 1 1; then
    fail "all-NUL argv[0] process was accepted for signalling"
else
    status=$?
fi
[ "$status" -eq 2 ] || fail "all-NUL argv[0] stop returned $status instead of UNKNOWN"
[ ! -s "$events_file" ] || fail "all-NUL argv[0] process received a lifecycle signal"
rm -rf "$PL_PROC_ROOT/123"
echo absent > "$state_file"
echo "all-NUL argv[0] remains UNKNOWN and cannot be signalled: PASS"

# pidof status 1 with empty output is not sufficient to prove absence:
# discover a matching task directly from the complete procfs inventory.
# A daemon appearing after the procfs name snapshot must not be lost.
echo late > "$state_file"
rm -f "$PL_TEST_LATE_PIDOF_FILE" "$PL_TEST_LATE_LS_FILE"
if pl_process_state test-daemon; then actual=0; else actual=$?; fi
[ "$actual" -eq 0 ] || fail "process appearing after procfs snapshot was classified as $actual"
[ -s "$PL_PROC_ROOT/654/stat" ] || fail "late process fixture was not created after procfs listing"
rm -rf "$PL_PROC_ROOT/654"
rm -f "$PL_TEST_LATE_PIDOF_FILE" "$PL_TEST_LATE_LS_FILE"
echo late-stale > "$state_file"
if pl_process_state test-daemon; then actual=0; else actual=$?; fi
[ "$actual" -eq 2 ] || fail "stale post-scan pidof candidate was classified as $actual instead of UNKNOWN"
rm -f "$PL_TEST_LATE_PIDOF_FILE" "$PL_TEST_LATE_LS_FILE"
echo absent > "$state_file"
echo "post-scan pidof candidates are revalidated against procfs: PASS"

echo absent > "$state_file"
mkdir -p "$PL_PROC_ROOT/321"
printf '%s\n' '321 (test-daemon) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19' > "$PL_PROC_ROOT/321/stat"
if pl_process_state test-daemon; then actual=0; else actual=$?; fi
[ "$actual" -eq 0 ] || fail "procfs fallback missed a live daemon"
rm -rf "$PL_PROC_ROOT/321"

# An unreadable stat entry means the snapshot is incomplete, not ABSENT.
mkdir -p "$PL_PROC_ROOT/322/stat"
if pl_process_state test-daemon; then actual=0; else actual=$?; fi
[ "$actual" -eq 2 ] || fail "unreadable proc stat was classified as $actual"
rm -rf "$PL_PROC_ROOT/322"

# Malformed records are UNKNOWN; zombies/dead tasks are not live instances.
mkdir -p "$PL_PROC_ROOT/323"
printf '%s\n' 'not a proc stat record' > "$PL_PROC_ROOT/323/stat"
if pl_process_state test-daemon; then actual=0; else actual=$?; fi
[ "$actual" -eq 2 ] || fail "malformed proc stat was classified as $actual"
printf '%s\n' '323 (test-daemon) BROKEN 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19' > "$PL_PROC_ROOT/323/stat"
if pl_process_state test-daemon; then actual=0; else actual=$?; fi
[ "$actual" -eq 2 ] || fail "invalid proc task state was classified as $actual"
printf '%s\n' '323 (test-daemon) S 1 2 3' > "$PL_PROC_ROOT/323/stat"
if pl_process_state test-daemon; then actual=0; else actual=$?; fi
[ "$actual" -eq 2 ] || fail "truncated proc stat was classified as $actual"
printf '%s\n' '323 (test-daemon) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 bad' > "$PL_PROC_ROOT/323/stat"
if pl_process_state test-daemon; then actual=0; else actual=$?; fi
[ "$actual" -eq 2 ] || fail "invalid proc start time was classified as $actual"
printf '%s\n' '323 (test-daemon) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 0' > "$PL_PROC_ROOT/323/stat"
if pl_process_state test-daemon; then actual=0; else actual=$?; fi
[ "$actual" -eq 2 ] || fail "zero proc start time was classified as $actual"
printf '%s\n' '999 (test-daemon) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19' > "$PL_PROC_ROOT/323/stat"
if pl_process_state test-daemon; then actual=0; else actual=$?; fi
[ "$actual" -eq 2 ] || fail "mismatched proc PID was classified as $actual"
printf '%s\n' '323 (test-daemon) Z 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19' > "$PL_PROC_ROOT/323/stat"
if pl_process_state test-daemon; then actual=0; else actual=$?; fi
[ "$actual" -eq 1 ] || fail "zombie daemon was classified as $actual"

# The library is sourced by long-lived router shell scripts: procfs field
# parsing must split newline-delimited PID entries independently of caller IFS,
# and must not leak temporary IFS or pathname-expansion changes.
echo absent > "$state_file"
mkdir -p "$PL_PROC_ROOT/324"
printf '%s\n' '324 (test-daemon) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19' > "$PL_PROC_ROOT/324/stat"
pl_test_saved_ifs=$IFS
IFS=:
if pl_process_state test-daemon; then actual=0; else actual=$?; fi
[ "$actual" -eq 0 ] || fail "custom-IFS multi-PID procfs scan returned $actual"
[ "$IFS" = ":" ] || fail "procfs scan changed the caller's IFS"
unset IFS
if pl_process_state test-daemon; then actual=0; else actual=$?; fi
[ "$actual" -eq 0 ] || fail "unset-IFS multi-PID procfs scan returned $actual"
[ "${IFS+x}" != x ] || fail "procfs scan changed unset IFS into a set value"
set -- one two
[ "$#" -eq 2 ] || fail "procfs scan changed default field splitting after unset IFS"
IFS=$pl_test_saved_ifs

# Executable start-time parsing and process snapshots must not rely on the
# caller's IFS. pidof's result is a PID list; the stat parser's result is a
# separate "start_time match_mode" record with a fixed delimiter.
pl_test_write_process_stat 123 test-daemon 800
echo running > "$state_file"
IFS=:
pl_custom_ifs_start=$(pl_process_start_time 123 test-daemon) ||
    fail "start-time lookup failed with custom IFS"
[ "$pl_custom_ifs_start" = 800 ] ||
    fail "start-time lookup parsed the stat result using caller IFS"
[ "$IFS" = ":" ] || fail "start-time lookup changed caller IFS"
pl_custom_ifs_snapshot=$(pl_process_snapshot test-daemon) ||
    fail "process snapshot failed with custom IFS"
[ "$pl_custom_ifs_snapshot" = "123 800" ] ||
    fail "process snapshot lost identity under custom IFS"
[ "$IFS" = ":" ] || fail "process snapshot changed caller IFS"

unset IFS
pl_unset_ifs_start=$(pl_process_start_time 123 test-daemon) ||
    fail "start-time lookup failed with unset IFS"
[ "$pl_unset_ifs_start" = 800 ] ||
    fail "start-time lookup changed result with unset IFS"
[ "${IFS+x}" != x ] || fail "start-time lookup set caller IFS"
pl_unset_ifs_snapshot=$(pl_process_snapshot test-daemon) ||
    fail "process snapshot failed with unset IFS"
[ "$pl_unset_ifs_snapshot" = "123 800" ] ||
    fail "process snapshot changed result with unset IFS"
[ "${IFS+x}" != x ] || fail "process snapshot set caller IFS"
IFS=$pl_test_saved_ifs
rm -rf "$PL_PROC_ROOT/123"
echo absent > "$state_file"
echo "process identity snapshots are independent of caller IFS: PASS"

case "$-" in *f*) fail "test expected pathname expansion to be enabled" ;; esac
set -f
if pl_process_state test-daemon; then actual=0; else actual=$?; fi
[ "$actual" -eq 0 ] || fail "glob-disabled multi-PID procfs scan returned $actual"
case "$-" in *f*) ;; *) fail "procfs scan enabled pathname expansion for caller" ;; esac
set +f
rm -rf "$PL_PROC_ROOT/323" "$PL_PROC_ROOT/324"

# BusyBox pidof may miss a long executable after Linux truncates comm to
# TASK_COMM_LEN-1 bytes. The complete procfs fallback must verify argv[0]
# rather than incorrectly report the daemon ABSENT.
mkdir -p "$PL_PROC_ROOT/325"
printf '%s\n' '325 (long-daemon-nam) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 900' > "$PL_PROC_ROOT/325/stat"
printf '/usr/sbin/long-daemon-name\000--fixture\000' > "$PL_PROC_ROOT/325/cmdline"
echo long-name-fallback > "$state_file"
if pl_process_state long-daemon-name; then actual=0; else actual=$?; fi
[ "$actual" -eq 0 ] || fail "procfs fallback missed long executable with truncated comm (status=$actual)"
rm -rf "$PL_PROC_ROOT/325"
echo absent > "$state_file"
echo "procfs fallback recognizes truncated comm using argv0: PASS"

# An unavailable procfs root cannot be treated as a complete empty snapshot.
PL_PROC_ROOT="$tmp/missing-proc"
if pl_process_state test-daemon; then actual=0; else actual=$?; fi
[ "$actual" -eq 2 ] || fail "missing procfs root was classified as $actual"
PL_PROC_ROOT="$tmp/proc"
export PL_PROC_ROOT


# Detached startup requires a confirmed RUNNING inventory.
pl_test_prepare_target
echo running > "$state_file"; echo 0 > "$PL_TEST_SLEEP_COUNT"; PL_TEST_SLEEP_AFTER=0
pl_wait_started test-daemon 1 4 1 || fail "RUNNING start rejected"
[ "$(cat "$PL_TEST_SLEEP_COUNT")" -eq 1 ] || fail "initial start delay mismatch"
rm -rf "$PL_PROC_ROOT/123"
echo absent > "$state_file"; echo 0 > "$PL_TEST_SLEEP_COUNT"; PL_TEST_SLEEP_AFTER=2
pl_wait_started test-daemon 1 4 1 || fail "delayed RUNNING start rejected"
[ "$(cat "$PL_TEST_SLEEP_COUNT")" -eq 2 ] || fail "delayed child count mismatch"
rm -rf "$PL_PROC_ROOT/123"
echo absent > "$state_file"; echo 0 > "$PL_TEST_SLEEP_COUNT"; PL_TEST_SLEEP_AFTER=0
if pl_wait_started test-daemon 1 4 1; then fail "ABSENT startup timeout accepted"; else status=$?; fi
[ "$status" -eq 1 ] && [ "$(cat "$PL_TEST_SLEEP_COUNT")" -eq 4 ] || fail "ABSENT timeout bounds/status mismatch"
echo unknown > "$state_file"; echo 0 > "$PL_TEST_SLEEP_COUNT"
if pl_wait_started test-daemon 1 4 1; then fail "UNKNOWN inventory accepted"; else status=$?; fi
[ "$status" -eq 2 ] && [ "$(cat "$PL_TEST_SLEEP_COUNT")" -eq 1 ] || fail "UNKNOWN inventory result mismatch"
echo absent > "$state_file"; PL_SLEEP_STATUS=42; echo 0 > "$PL_TEST_SLEEP_COUNT"
if pl_wait_started test-daemon 1 4 1; then fail "interrupted startup wait accepted"; else status=$?; fi
[ "$status" -eq 2 ] || fail "interrupted wait returned $status"
PL_SLEEP_STATUS=0
if pl_wait_started "" 1 4 1; then fail "empty startup name accepted"; else status=$?; fi
[ "$status" -eq 2 ] || fail "empty startup name returned $status"
if pl_wait_started test-daemon 1 0 1; then fail "zero probe count accepted"; else status=$?; fi
[ "$status" -eq 2 ] || fail "zero probe count returned $status"
# Reload reports success only when an original, generation-matched PID accepted HUP.
echo absent > "$state_file"; rm -rf "$PL_PROC_ROOT/123" "$PL_PROC_ROOT/456"; : > "$events_file"
if pl_reload_named test-daemon; then fail "ABSENT reload succeeded"; else status=$?; fi
[ "$status" -eq 1 ] && [ ! -s "$events_file" ] || fail "ABSENT reload status/signal mismatch"

echo unknown > "$state_file"; : > "$events_file"
if pl_reload_named test-daemon; then fail "UNKNOWN reload succeeded"; else status=$?; fi
[ "$status" -eq 2 ] && [ ! -s "$events_file" ] || fail "UNKNOWN reload status/signal mismatch"

echo running > "$state_file"; pl_test_prepare_target; : > "$events_file"
PL_HUP_BEHAVIOR=delivered
pl_reload_named test-daemon || fail "accepted HUP was not reported as a successful reload"
[ "$(count_event 'HUP:123')" -eq 1 ] || fail "reload omitted captured PID"
[ "$pl_signal_delivered" -eq 1 ] || fail "reload delivery count was not retained"
echo "identity-bound reload counts accepted HUP delivery: PASS"

# A candidate disappearing between the snapshot and a failed signal is not a
# successful reload. The PID-scoped signal result is revalidated afterwards.
echo running > "$state_file"; pl_test_prepare_target; : > "$events_file"
PL_HUP_BEHAVIOR=gone
if pl_reload_named test-daemon; then fail "vanished reload target was reported successful"; else status=$?; fi
[ "$status" -eq 1 ] && [ "$(count_event 'HUP:123')" -eq 1 ] || fail "vanished reload target status mismatch"

# A signal error against the still-live original PID/start-time is UNKNOWN.
echo running > "$state_file"; pl_test_prepare_target; : > "$events_file"
PL_HUP_BEHAVIOR=fail-live
if pl_reload_named test-daemon; then fail "live HUP delivery failure was accepted"; else status=$?; fi
[ "$status" -eq 2 ] && [ "$(count_event 'HUP:123')" -eq 1 ] || fail "live HUP failure did not remain UNKNOWN"

# A recycled PID is never credited with a reload delivery.
echo running > "$state_file"; pl_test_prepare_target; : > "$events_file"
PL_HUP_BEHAVIOR=reused
if pl_reload_named test-daemon; then fail "reused PID was credited with a reload"; else status=$?; fi
[ "$status" -eq 1 ] && [ "$(count_event 'HUP:123')" -eq 1 ] || fail "reused PID reload status mismatch"

# One accepted delivery suffices for a multi-instance daemon even when another
# captured member disappears before its HUP can be accepted.
echo multi-process > "$state_file"
pl_test_write_process_stat 123 test-daemon 100
pl_test_write_process_stat 456 test-daemon 200
: > "$events_file"; PL_HUP_BEHAVIOR=partial
pl_reload_named test-daemon || fail "partial multi-instance HUP delivery was not recognized"
[ "$(count_event 'HUP:123')" -eq 1 ] && [ "$(count_event 'HUP:456')" -eq 1 ] ||
    fail "multi-instance reload did not visit every captured PID"
[ "$pl_signal_delivered" -eq 1 ] || fail "partial reload reported an incorrect delivery count"
echo "multi-instance reload requires at least one accepted original PID: PASS"

echo absent > "$state_file"; rm -rf "$PL_PROC_ROOT/123" "$PL_PROC_ROOT/456"
PL_HUP_BEHAVIOR=delivered

echo unknown > "$state_file"; : > "$events_file"
if pl_stop_named test-daemon 2 1; then fail "UNKNOWN stop succeeded"; else status=$?; fi
[ "$status" -eq 2 ] && [ ! -s "$events_file" ] || fail "UNKNOWN authorized a signal"

echo absent > "$state_file"; : > "$events_file"
pl_stop_named test-daemon 2 1 || fail "ABSENT stop failed"
[ ! -s "$events_file" ] || fail "ABSENT stop sent signal"

echo running > "$state_file"; : > "$events_file"; pl_test_prepare_target
PL_TERM_STATE=absent; PL_TERM_STATUS=17
pl_stop_named test-daemon 2 1 || fail "verified ABSENT did not override TERM status"
[ "$(count_event 'TERM:123')" -eq 1 ] || fail "TERM PID snapshot mismatch"
[ "$(count_event 'KILL:123')" -eq 0 ] || fail "KILL after verified TERM"

echo running > "$state_file"; : > "$events_file"; pl_test_prepare_target
PL_TERM_STATE=running; PL_TERM_STATUS=0; PL_KILL_STATE=absent
pl_stop_named test-daemon 1 1 || fail "verified KILL exit not accepted"
[ "$(count_event 'TERM:123')" -eq 1 ] || fail "TERM PID snapshot mismatch"
[ "$(count_event 'KILL:123')" -eq 1 ] || fail "KILL PID snapshot mismatch"

echo running > "$state_file"; : > "$events_file"; pl_test_prepare_target; PL_TERM_STATE=unknown
if pl_stop_named test-daemon 2 1; then fail "post-TERM UNKNOWN accepted"; else status=$?; fi
[ "$status" -eq 2 ] || fail "post-TERM UNKNOWN returned $status"
[ "$(count_event 'KILL:123')" -eq 0 ] || fail "UNKNOWN authorized KILL"

echo running > "$state_file"; : > "$events_file"; pl_test_prepare_target; PL_TERM_STATE=running; PL_SLEEP_STATUS=42
if pl_stop_named test-daemon 2 1; then fail "sleep failure accepted"; else status=$?; fi
[ "$status" -eq 2 ] || fail "sleep failure returned $status"
[ "$(count_event 'KILL:123')" -eq 0 ] || fail "sleep failure authorized KILL"
PL_SLEEP_STATUS=0

echo running > "$state_file"; : > "$events_file"; pl_test_prepare_target; PL_TERM_STATE=running; PL_KILL_STATE=running
if pl_stop_named test-daemon 1 1; then fail "stubborn daemon accepted"; else status=$?; fi
[ "$status" -eq 1 ] || fail "stubborn stop returned $status"
[ "$(count_event 'KILL:123')" -eq 1 ] || fail "stubborn original PID not escalated"

# A replacement with the same comm appearing after TERM is not escalated.
echo running > "$state_file"; : > "$events_file"; pl_test_prepare_target
PL_TERM_STATE=replacement; PL_TERM_STATUS=0; PL_KILL_STATE=absent
if pl_stop_named test-daemon 1 1; then fail "replacement was mistaken for original target"; else status=$?; fi
[ "$status" -eq 1 ] || fail "replacement race returned $status"
[ "$(count_event 'TERM:123')" -eq 1 ] || fail "replacement TERM target mismatch"
[ "$(count_event 'KILL:456')" -eq 0 ] || fail "replacement PID received KILL"
[ -r "$PL_PROC_ROOT/456/stat" ] || fail "replacement fixture disappeared"

# A reused PID with a different start time cannot receive the old SIGKILL.
echo running > "$state_file"; : > "$events_file"; pl_test_prepare_target
PL_TERM_STATE=pid-reused; PL_TERM_STATUS=0; PL_KILL_STATE=absent
if pl_stop_named test-daemon 1 1; then fail "reused PID was mistaken for original target"; else status=$?; fi
[ "$status" -eq 1 ] || fail "PID reuse race returned $status"
[ "$(count_event 'TERM:123')" -eq 1 ] || fail "PID reuse TERM target mismatch"
[ "$(count_event 'KILL:123')" -eq 0 ] || fail "reused PID received KILL"

# A changed comm identity cannot receive SIGKILL from the original snapshot.
echo running > "$state_file"; : > "$events_file"; pl_test_prepare_target
PL_TERM_STATE=foreign; PL_TERM_STATUS=0; PL_KILL_STATE=absent
pl_stop_named test-daemon 1 1 ||
    fail "foreign replacement kept the original daemon marked RUNNING"
[ "$(count_event 'TERM:123')" -eq 1 ] || fail "foreign comm TERM target mismatch"
[ "$(count_event 'KILL:123')" -eq 0 ] || fail "foreign comm received KILL"

[ ! -s "$PL_UNEXPECTED_KILLALL_FILE" ] || fail "name-wide killall was invoked"

# Full-command-line lookup must distinguish running scripts from verified absence.
expect_pattern_state()
{
    pattern_expected="$2"
    if pl_process_pattern_state "$1"; then pattern_actual=0; else pattern_actual=$?; fi
    [ "$pattern_actual" -eq "$pattern_expected" ] ||
        fail "pgrep pattern state returned $pattern_actual, expected $pattern_expected"
}

# An ABSENT result requires at least one numeric PID directory to be observed.
# Empty or non-PID-only procfs snapshots cannot prove process absence.
for no_pid_case in empty nonpid; do
    PL_PROC_ROOT="$tmp/proc-$no_pid_case"
    mkdir -p "$PL_PROC_ROOT"
    if [ "$no_pid_case" = nonpid ]; then
        mkdir -p "$PL_PROC_ROOT/sys"
    fi
    echo absent > "$state_file"
    if pl_process_state test-daemon; then actual=0; else actual=$?; fi
    [ "$actual" -eq 2 ] || fail "$no_pid_case procfs inventory classified process absence as $actual"
    echo absent > "$PL_PATTERN_STATE_FILE"
    if pl_process_pattern_state "$PL_TEST_PATTERN"; then actual=0; else actual=$?; fi
    [ "$actual" -eq 2 ] || fail "$no_pid_case procfs inventory classified package-client absence as $actual"
done
PL_PROC_ROOT="$tmp/proc"
export PL_PROC_ROOT

# Start the command-line fallback tests from an isolated, complete procfs
# fixture; earlier stop tests intentionally leave stat-only PID directories.
rm -rf "$PL_PROC_ROOT/123" "$PL_PROC_ROOT/456" "$PL_PROC_ROOT/654"

# Model a complete /proc root, including init with an empty cmdline.
mkdir -p "$PL_PROC_ROOT/1"
: > "$PL_PROC_ROOT/1/cmdline"
printf '%s\n' '1 (init) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 100' > "$PL_PROC_ROOT/1/stat"

# A zero start-time token is not a usable process generation. The pgrep
# fallback must return UNKNOWN even when the command line itself matches.
mkdir -p "$PL_PROC_ROOT/462"
printf '%s\n' '462 (sh) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 0' > "$PL_PROC_ROOT/462/stat"
printf '/bin/sh\000/usr/bin/ipkg.sh\000install\000' > "$PL_PROC_ROOT/462/cmdline"
echo absent > "$PL_PATTERN_STATE_FILE"
expect_pattern_state "$PL_TEST_PATTERN" 2
rm -rf "$PL_PROC_ROOT/462"
echo "pgrep fallback rejects zero procfs start-time generation: PASS"

# pgrep status 1 alone can be a false negative. The procfs fallback must find
# the package-manager shell and prevent Optware from detaching its filesystem.
mkdir -p "$PL_PROC_ROOT/457"
printf '%s\n' '457 (sh) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 4001' > "$PL_PROC_ROOT/457/stat"
printf '/bin/sh\000/usr/bin/ipkg.sh\000install\000' > "$PL_PROC_ROOT/457/cmdline"
echo absent > "$PL_PATTERN_STATE_FILE"
expect_pattern_state "$PL_TEST_PATTERN" 0
rm -rf "$PL_PROC_ROOT/457"
echo "pgrep false-negative is caught by complete procfs command-line scan: PASS"

# The procfs fallback must exclude the caller just as pgrep does. Model the
# current shell's command line as a package client: it is not an independent
# package-manager process and must not keep the lifecycle check stuck RUNNING.
mkdir -p "$PL_PROC_ROOT/$PL_TEST_CALLER_PID"
printf '%s\n' "$PL_TEST_CALLER_PID (sh) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 4003" > "$PL_PROC_ROOT/$PL_TEST_CALLER_PID/stat"
printf '/bin/sh\000/usr/bin/ipkg.sh\000' > "$PL_PROC_ROOT/$PL_TEST_CALLER_PID/cmdline"
echo absent > "$PL_PATTERN_STATE_FILE"
expect_pattern_state "$PL_TEST_PATTERN" 1
rm -rf "$PL_PROC_ROOT/$PL_TEST_CALLER_PID"
if [ "$PL_TEST_CALLER_PID" = 1 ]; then
    mkdir -p "$PL_PROC_ROOT/1"
    : > "$PL_PROC_ROOT/1/cmdline"
    printf '%s\n' '1 (init) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 100' > "$PL_PROC_ROOT/1/stat"
fi
echo "procfs fallback excludes its own caller PID: PASS"

# A package client appearing after the procfs snapshot is caught by fresh pgrep.
rm -f "$PL_PATTERN_LATE_FILE"
echo late > "$PL_PATTERN_STATE_FILE"
expect_pattern_state "$PL_TEST_PATTERN" 0
echo "package client appearing during absence scan is caught by recheck: PASS"

# An active PID with missing or unreadable cmdline cannot authorize ABSENT.
mkdir -p "$PL_PROC_ROOT/458" "$PL_PROC_ROOT/458/cmdline"
printf '%s\n' '458 (sh) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 4002' > "$PL_PROC_ROOT/458/stat"
echo absent > "$PL_PATTERN_STATE_FILE"
expect_pattern_state "$PL_TEST_PATTERN" 2
rm -rf "$PL_PROC_ROOT/458"
echo "incomplete procfs command-line inventory remains UNKNOWN: PASS"

# The command-line fallback must fence its read against PID reuse. The
# replacement keeps identical cmdline bytes, so only start_time revalidation
# can detect that the procfs observations belong to different generations.
pl_test_write_process_stat 460 sh 4060
printf '/bin/sh\000/usr/bin/ipkg.sh\000install\000' > "$PL_PROC_ROOT/460/cmdline"
PL_PATTERN_TEST_REAL_TR=$(command -v tr) || fail "tr utility is unavailable"
PL_PATTERN_REUSE_MARKER="$tmp/pattern-pid-reuse"
rm -f "$PL_PATTERN_REUSE_MARKER"
tr() {
    "$PL_PATTERN_TEST_REAL_TR" "$@"
    pl_pattern_tr_status=$?
    if [ "${pl_pattern_scan_pid:-}" = 460 ] &&
       [ ! -e "$PL_PATTERN_REUSE_MARKER" ]; then
        : > "$PL_PATTERN_REUSE_MARKER"
        pl_test_write_process_stat 460 sh 5060
    fi
    return "$pl_pattern_tr_status"
}
echo absent > "$PL_PATTERN_STATE_FILE"
expect_pattern_state "$PL_TEST_PATTERN" 2
[ -e "$PL_PATTERN_REUSE_MARKER" ] || fail "PID reuse during package cmdline read was not injected"
grep -Fq '18 5060' "$PL_PROC_ROOT/460/stat" || fail "package-client PID generation was not replaced"
unset -f tr
rm -rf "$PL_PROC_ROOT/460"
echo "package-client procfs scan rejects PID reuse during cmdline read: PASS"

# execve can change argv without changing PID or start_time. Two cmdline reads
# must agree before the fallback can classify an otherwise matching snapshot.
pl_test_write_process_stat 461 sh 4061
printf '/bin/sh\000/usr/bin/unrelated.sh\000' > "$PL_PROC_ROOT/461/cmdline"
PL_PATTERN_EXEC_MARKER="$tmp/pattern-exec-race"
rm -f "$PL_PATTERN_EXEC_MARKER"
tr() {
    "$PL_PATTERN_TEST_REAL_TR" "$@"
    pl_pattern_tr_status=$?
    if [ "${pl_pattern_scan_pid:-}" = 461 ] &&
       [ ! -e "$PL_PATTERN_EXEC_MARKER" ]; then
        : > "$PL_PATTERN_EXEC_MARKER"
        printf '/bin/sh\000/usr/bin/ipkg.sh\000install\000' > "$PL_PROC_ROOT/461/cmdline"
    fi
    return "$pl_pattern_tr_status"
}
echo absent > "$PL_PATTERN_STATE_FILE"
expect_pattern_state "$PL_TEST_PATTERN" 2
[ -e "$PL_PATTERN_EXEC_MARKER" ] || fail "same-PID exec race was not injected"
grep -Fq '18 4061' "$PL_PROC_ROOT/461/stat" || fail "exec race unexpectedly changed process generation"
unset -f tr
rm -rf "$PL_PROC_ROOT/461"
echo "package-client procfs scan rejects torn cmdline across execve: PASS"

echo running > "$PL_PATTERN_STATE_FILE"
expect_pattern_state "$PL_TEST_PATTERN" 0
echo multiple > "$PL_PATTERN_STATE_FILE"
expect_pattern_state "$PL_TEST_PATTERN" 0
echo absent > "$PL_PATTERN_STATE_FILE"
expect_pattern_state "$PL_TEST_PATTERN" 1
echo unknown > "$PL_PATTERN_STATE_FILE"
expect_pattern_state "$PL_TEST_PATTERN" 2
echo empty-success > "$PL_PATTERN_STATE_FILE"
expect_pattern_state "$PL_TEST_PATTERN" 2
echo malformed > "$PL_PATTERN_STATE_FILE"
expect_pattern_state "$PL_TEST_PATTERN" 2
echo pid1 > "$PL_PATTERN_STATE_FILE"
expect_pattern_state "$PL_TEST_PATTERN" 2
expect_pattern_state "" 2
# Force the final pgrep recheck: its first call reports ABSENT, then a
# complete procfs scan also finds no package client. The second pgrep call
# returns this shell's PID, which must be rejected as a self-match.
rm -f "$PL_PATTERN_SELF_FILE"
echo self > "$PL_PATTERN_STATE_FILE"
if pl_process_pattern_state "$PL_TEST_PATTERN"; then pattern_actual=0; else pattern_actual=$?; fi
[ "$pattern_actual" -eq 2 ] ||
    fail "final pgrep recheck accepted caller PID as RUNNING (status=$pattern_actual)"
echo "process lifecycle final pgrep recheck rejects caller PID: PASS"

# Lifecycle lock inode integrity and cross-process serialization.
PL_LIFECYCLE_LOCK_ROOT="$tmp/lifecycle-locks"
mkdir -m 700 "$PL_LIFECYCLE_LOCK_ROOT"
export PL_LIFECYCLE_LOCK_ROOT
pl_lifecycle_lock_acquire test-service || fail "private lifecycle lock acquisition failed"
lock_file="$PL_LIFECYCLE_LOCK_ROOT/.test-service.lifecycle.lock"
[ "$(stat -c %a "$lock_file")" = 600 ] || fail "lifecycle lock was not created mode 0600"
lock_inode_before=$(stat -c '%d:%i' "$lock_file")
pl_lifecycle_lock_release
pl_lifecycle_lock_acquire test-service || fail "reacquiring stable lifecycle lock failed"
lock_inode_after=$(stat -c '%d:%i' "$lock_file")
[ "$lock_inode_before" = "$lock_inode_after" ] || fail "lifecycle lock inode changed between acquisitions"
pl_lifecycle_lock_release

lock_target="$PL_LIFECYCLE_LOCK_ROOT/target"
printf '%s\n' sentinel > "$lock_target"
ln -s "$lock_target" "$PL_LIFECYCLE_LOCK_ROOT/.symlink.lifecycle.lock"
if pl_lifecycle_lock_acquire symlink; then fail "lifecycle lock followed a symlink"; fi
grep -Fqx sentinel "$lock_target"
(umask 077; : > "$PL_LIFECYCLE_LOCK_ROOT/.hardlink.lifecycle.lock")
ln "$PL_LIFECYCLE_LOCK_ROOT/.hardlink.lifecycle.lock" "$PL_LIFECYCLE_LOCK_ROOT/hardlink-alias"
if pl_lifecycle_lock_acquire hardlink; then fail "lifecycle lock accepted a hard-linked inode"; fi
rm -f "$PL_LIFECYCLE_LOCK_ROOT/hardlink-alias"
(umask 077; : > "$PL_LIFECYCLE_LOCK_ROOT/.weakmode.lifecycle.lock")
chmod 644 "$PL_LIFECYCLE_LOCK_ROOT/.weakmode.lifecycle.lock"
if pl_lifecycle_lock_acquire weakmode; then fail "lifecycle lock accepted a non-private mode"; fi
chmod 600 "$PL_LIFECYCLE_LOCK_ROOT/.weakmode.lifecycle.lock"

unsafe_lock_root="$tmp/unsafe-lock-root"
mkdir "$unsafe_lock_root"
chmod 777 "$unsafe_lock_root"
PL_LIFECYCLE_LOCK_ROOT="$unsafe_lock_root"
if pl_lifecycle_lock_acquire unsafe; then fail "lifecycle lock accepted a writable non-sticky directory"; fi
PL_LIFECYCLE_LOCK_ROOT="$tmp/lifecycle-locks"
export PL_LIFECYCLE_LOCK_ROOT

pl_lifecycle_lock_acquire cross-process || fail "could not acquire cross-process lock fixture"
(
    exec 8>&-
    . "$lib" || exit 127
    : > "$PL_LIFECYCLE_LOCK_ROOT/child-attempted"
    pl_lifecycle_lock_acquire cross-process || exit 3
    : > "$PL_LIFECYCLE_LOCK_ROOT/child-acquired"
    pl_lifecycle_lock_release
) &
lock_child_pid=$!
lock_attempt=0
while [ ! -f "$PL_LIFECYCLE_LOCK_ROOT/child-attempted" ]; do
    lock_attempt=$((lock_attempt + 1))
    [ "$lock_attempt" -lt 30 ] || fail "cross-process lock child did not start"
    /bin/sleep 0.02
done
/bin/sleep 0.1
[ ! -e "$PL_LIFECYCLE_LOCK_ROOT/child-acquired" ] || fail "second process bypassed held lifecycle lock"
pl_lifecycle_lock_release
wait "$lock_child_pid" || fail "cross-process lock waiter failed after release"
[ -f "$PL_LIFECYCLE_LOCK_ROOT/child-acquired" ] || fail "cross-process lock waiter never acquired released lock"

echo "shared process lifecycle regression: PASS"

