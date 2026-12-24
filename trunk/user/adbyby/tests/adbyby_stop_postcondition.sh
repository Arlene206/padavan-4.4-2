#!/bin/sh
set -eu

repo_root=$(CDPATH= cd -- "$(dirname "$0")/../../../.." && pwd)
tmp=$(mktemp -d "${TMPDIR:-/tmp}/adbyby-stop.XXXXXX")
trap 'rm -rf "$tmp"' EXIT HUP INT TERM

mkdir -p "$tmp/bin"
state_file="$tmp/state"
events_file="$tmp/events"
: > "$events_file"

cat > "$tmp/bin/pidof" <<'STUB'
#!/bin/sh
case "$(cat "$ADBYBY_TEST_STATE")" in
	absent|procfs-hidden) exit 1 ;;
	procfs-hidden-success) echo 789; exit 0 ;;
	error|unknown) exit 2 ;;
	malformed) echo "123 nope"; exit 0 ;;
	running|stubborn) echo "${ADBYBY_TEST_PID_OUTPUT:-123}"; exit 0 ;;
	*) exit 2 ;;
esac
STUB
cat > "$tmp/bin/killall" <<'STUB'
#!/bin/sh
printf 'killall:%s\n' "$*" >> "$ADBYBY_TEST_EVENTS"
exit 0
STUB

cat > "$tmp/bin/sleep" <<'STUB'
#!/bin/sh
printf 'sleep:%s\n' "$*" >> "$ADBYBY_TEST_EVENTS"
[ "${ADBYBY_TEST_SLEEP_MODE:-ok}" = ok ]
STUB
cat > "$tmp/bin/ps" <<'STUB'
#!/bin/sh
exit 0
STUB
chmod 755 "$tmp/bin/"*
PATH="$tmp/bin:$PATH"
ADBYBY_TEST_STATE="$state_file"
ADBYBY_TEST_EVENTS="$events_file"
ADBYBY_TEST_KILL_MODE=keep
ADBYBY_TEST_SLEEP_MODE=ok
export PATH ADBYBY_TEST_STATE ADBYBY_TEST_EVENTS
export ADBYBY_TEST_KILL_MODE ADBYBY_TEST_SLEEP_MODE

# Use an external signal stub: the test also overrides the shell's kill
# builtin later for the unrelated admem helper cleanup.
sed 's/kill -TERM "$adbyby_stop_pid"/fake_kill -TERM "$adbyby_stop_pid"/' \
	"$repo_root/trunk/user/adbyby/adbyby.sh" > "$tmp/adbyby.sh"
cat > "$tmp/bin/fake_kill" <<'STUB'
#!/bin/sh
printf 'kill:%s\n' "$*" >> "$ADBYBY_TEST_EVENTS"
case "$ADBYBY_TEST_KILL_MODE" in
	stop|stop-fail)
		echo absent > "$ADBYBY_TEST_STATE"
		rm -rf "$ADBYBY_PROC_ROOT/$2"
		;;
	procfs-hidden|procfs-hidden-success) [ "$1" = "-TERM" ] && rm -rf "$ADBYBY_PROC_ROOT/$2" ;;
	unknown) echo unknown > "$ADBYBY_TEST_STATE" ;;
esac
[ "${ADBYBY_TEST_KILL_STATUS:-0}" -eq 0 ] && exit 0
exit "$ADBYBY_TEST_KILL_STATUS"
STUB
chmod 755 "$tmp/bin/fake_kill"
. "$tmp/adbyby.sh"

READLINK_CALLS_FILE="$tmp/readlink-calls"
printf '0\n' > "$READLINK_CALLS_FILE"
readlink()
{
	adbyby_test_readlink_calls=$(cat "$READLINK_CALLS_FILE" 2>/dev/null) || return 127
	case "$adbyby_test_readlink_calls" in ''|*[!0-9]*) return 127 ;; esac
	adbyby_test_readlink_calls=$((adbyby_test_readlink_calls + 1))
	printf '%s\n' "$adbyby_test_readlink_calls" > "$READLINK_CALLS_FILE"
	return 127
}
ADBYBY_TEST_LINK_RACE_PID=
ADBYBY_TEST_LINK_RACE_TRIGGER=
ADBYBY_TEST_LINK_RACE_START_TIME=
ADBYBY_TEST_SCAN_REUSE_LOOKUP_PID=
ADBYBY_TEST_SCAN_REUSE_TARGET_PID=
ADBYBY_TEST_SCAN_REUSE_TRIGGER=
ADBYBY_TEST_SCAN_REUSE_START_TIME=
adbyby_read_file_identity()
{
	[ "$#" -eq 1 ] || return 2
	adbyby_test_file_identity=$(stat -L -c '%d:%i' "$1" 2>/dev/null) || return 2
	case "$adbyby_test_file_identity" in
		''|*[!0-9:]*|:*|*:|*:*:*) return 2 ;;
	esac
	if [ -n "$ADBYBY_TEST_SCAN_REUSE_LOOKUP_PID" ] &&
	   [ "$1" = "$ADBYBY_PROC_ROOT/$ADBYBY_TEST_SCAN_REUSE_LOOKUP_PID/exe" ] &&
	   [ ! -e "$ADBYBY_TEST_SCAN_REUSE_TRIGGER" ]; then
		: > "$ADBYBY_TEST_SCAN_REUSE_TRIGGER"
		printf '%s (adbyby) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 %s\n' \
			"$ADBYBY_TEST_SCAN_REUSE_TARGET_PID" "$ADBYBY_TEST_SCAN_REUSE_START_TIME" > "$ADBYBY_PROC_ROOT/$ADBYBY_TEST_SCAN_REUSE_TARGET_PID/stat"
		ln -sfn /bin/sleep "$ADBYBY_PROC_ROOT/$ADBYBY_TEST_SCAN_REUSE_TARGET_PID/exe"
	fi
	if [ -n "$ADBYBY_TEST_LINK_RACE_PID" ] &&
	   [ "$1" = "$ADBYBY_PROC_ROOT/$ADBYBY_TEST_LINK_RACE_PID/exe" ] &&
	   [ ! -e "$ADBYBY_TEST_LINK_RACE_TRIGGER" ]; then
		: > "$ADBYBY_TEST_LINK_RACE_TRIGGER"
		printf '%s (adbyby) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 %s\n' \
			"$ADBYBY_TEST_LINK_RACE_PID" "$ADBYBY_TEST_LINK_RACE_START_TIME" > "$ADBYBY_PROC_ROOT/$ADBYBY_TEST_LINK_RACE_PID/stat"
		ln -sfn /bin/sleep "$1"
	fi
	printf '%s\n' "$adbyby_test_file_identity"
}

ADBYBY_PROC_ROOT="$tmp/proc"
mkdir -p "$ADBYBY_PROC_ROOT/1"
: > "$ADBYBY_PROC_ROOT/1/cmdline"
printf '1 (init) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 100\n' > "$ADBYBY_PROC_ROOT/1/stat"
if adbyby_procfs_stat_is_adbyby 1 "$ADBYBY_PROC_ROOT/1/stat"; then
	fail "valid init procfs fixture was classified as Adbyby"
else
	adbyby_fixture_status=$?
	[ "$adbyby_fixture_status" -eq 1 ] || fail "init procfs fixture is not a complete stat record"
fi
export ADBYBY_PROC_ROOT

logger() { :; }
mem_mode=0
del_rule() { echo del_rule >> "$events_file"; }
del_cron() { echo del_cron >> "$events_file"; }
del_dns() { echo del_dns >> "$events_file"; }
adbyby_restart_dhcpd() { echo restart_dhcpd >> "$events_file"; }
addscripts() { echo addscripts >> "$events_file"; }
add_rules() { echo add_rules >> "$events_file"; return 0; }
add_dns() { echo add_dns >> "$events_file"; }
add_rule() { echo add_rule >> "$events_file"; }
hosts_ads() { echo hosts_ads >> "$events_file"; }
PROG_PATH="$tmp/adbyby"
mkdir -p "$PROG_PATH"
printf '%s\n' '#!/bin/sh' 'echo launch >> "$ADBYBY_TEST_EVENTS"' > "$PROG_PATH/adbyby"
chmod 755 "$PROG_PATH/adbyby"
adbyby_test_add_process()
{
	adbyby_test_pid="$1"
	adbyby_test_exe="$2"
	adbyby_test_start="$3"
	mkdir -p "$ADBYBY_PROC_ROOT/$adbyby_test_pid"
	ln -sfn "$adbyby_test_exe" "$ADBYBY_PROC_ROOT/$adbyby_test_pid/exe"
	: > "$ADBYBY_PROC_ROOT/$adbyby_test_pid/cmdline"
	printf '%s (adbyby) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 %s\n' \
		"$adbyby_test_pid" "$adbyby_test_start" > "$ADBYBY_PROC_ROOT/$adbyby_test_pid/stat"
}
adbyby_test_add_process 123 "$PROG_PATH/adbyby" 1000
adbyby_test_add_process 456 "$PROG_PATH/adbyby" 1001
cat > "$tmp/bin/iptables-save" <<'STUB'
#!/bin/sh
echo ADBYBY
STUB
chmod 755 "$tmp/bin/iptables-save"
# Model SIGKILL against a procfs target and record its exact PID.
kill()
{
	[ "$#" -eq 2 ] && [ "$1" = "-KILL" ] || return 1
	printf 'mem_helper_kill:%s\n' "$2" >> "$events_file"
	rm -rf "$ADBYBY_PROC_ROOT/$2"
	return 0
}

event_count()
{
	awk -v wanted="$1" '$0 == wanted { count++ } END { print count + 0 }' "$events_file"
}
fail()
{
	echo "Adbyby stop postcondition regression: FAIL: $*" >&2
	exit 1
}
assert_no_cleanup()
{
	if grep -E '^(del_rule|del_cron|del_dns|restart_dhcpd)$' "$events_file" >/dev/null; then
		fail "$1: cleanup/restart ran before confirmed daemon absence"
	fi
}

# The helper is a shell script. Require its exact argv token, a shell
# executable and a stable procfs start_time before signalling a PID.
printf '%s\n' '#!/bin/sh' 'exit 0' > "$PROG_PATH/admem.sh"
chmod 755 "$PROG_PATH/admem.sh"
adbyby_test_add_mem_process()
{
	adbyby_test_mem_pid="$1"
	adbyby_test_mem_exe="$2"
	adbyby_test_mem_arg="$3"
	adbyby_test_mem_start="$4"
	mkdir -p "$ADBYBY_PROC_ROOT/$adbyby_test_mem_pid"
	ln -sfn "$adbyby_test_mem_exe" "$ADBYBY_PROC_ROOT/$adbyby_test_mem_pid/exe"
	printf '/bin/sh\000%s\000' "$adbyby_test_mem_arg" > "$ADBYBY_PROC_ROOT/$adbyby_test_mem_pid/cmdline"
	printf '%s (sh) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 %s\n' "$adbyby_test_mem_pid" "$adbyby_test_mem_start" > "$ADBYBY_PROC_ROOT/$adbyby_test_mem_pid/stat"
	if [ "$#" -ge 5 ]; then
		ln -sfn "$5" "$ADBYBY_PROC_ROOT/$adbyby_test_mem_pid/cwd"
	fi
}

: > "$events_file"
adbyby_stop_mem_helper || fail "empty non-helper cmdline blocked memory-helper stop"
if grep -E '^mem_helper_kill:' "$events_file" >/dev/null; then
	fail "empty non-helper cmdline was signalled"
fi
echo "Adbyby memory-helper ignores empty non-candidate cmdline without exe: PASS"

adbyby_test_add_mem_process 321 /bin/sh "$PROG_PATH/admem.sh" 4000
adbyby_test_add_mem_process 322 /bin/sh /tmp/unrelated/admem.sh 4001
adbyby_test_add_mem_process 323 /bin/sleep "$PROG_PATH/admem.sh" 4002
adbyby_test_add_mem_process 324 /bin/sh admem.sh 4003 "$PROG_PATH"
: > "$events_file"
adbyby_stop_mem_helper || fail "exact memory-helper cleanup failed"
[ "$(event_count 'mem_helper_kill:321')" -eq 1 ] || fail "absolute-path memory helper was not signalled"
[ "$(event_count 'mem_helper_kill:324')" -eq 1 ] || fail "working-directory-bound relative memory helper was not signalled"
[ -d "$ADBYBY_PROC_ROOT/322" ] || fail "unrelated admem.sh path was removed"
[ -d "$ADBYBY_PROC_ROOT/323" ] || fail "non-shell argv decoy was removed"
[ "$(event_count 'mem_helper_kill:322')" -eq 0 ] || fail "unrelated script path received SIGKILL"
[ "$(event_count 'mem_helper_kill:323')" -eq 0 ] || fail "non-shell decoy received SIGKILL"
echo "Adbyby memory-helper exact argv/executable identity and decoy rejection: PASS"
# An embedded LF is part of one argv item, not an argv separator. It must
# not let an unrelated shell argument impersonate the exact admem.sh path.
adbyby_test_add_mem_process 328 /bin/sh "$PROG_PATH/admem.sh
untrusted-argument" 4040
: > "$events_file"
adbyby_stop_mem_helper || fail "newline-containing argv decoy blocked helper cleanup"
[ "$(event_count 'mem_helper_kill:328')" -eq 0 ] || fail "newline-containing argv decoy received SIGKILL"
[ -d "$ADBYBY_PROC_ROOT/328" ] || fail "newline-containing argv decoy fixture was removed"
rm -rf "$ADBYBY_PROC_ROOT/328"
echo "Adbyby memory-helper newline-containing argv cannot spoof exact path: PASS"
adbyby_test_add_mem_process 327 /bin/sh "$PROG_PATH/admem.sh" 4030
rm -f "$ADBYBY_PROC_ROOT/327/exe"
: > "$events_file"
if adbyby_stop_mem_helper; then fail "matching helper argv without executable identity was accepted"; fi
[ "$(event_count 'mem_helper_kill:327')" -eq 0 ] || fail "helper without executable identity was signalled"
rm -rf "$ADBYBY_PROC_ROOT/327"
echo "Adbyby memory-helper matching argv with missing exe metadata fails closed: PASS"


# A matching argv with malformed proc metadata is UNKNOWN and blocks signal.
adbyby_test_add_mem_process 325 /bin/sh "$PROG_PATH/admem.sh" 4010
printf 'truncated\n' > "$ADBYBY_PROC_ROOT/325/stat"
: > "$events_file"
if adbyby_stop_mem_helper; then fail "malformed memory-helper identity was accepted"; fi
[ "$(event_count 'mem_helper_kill:325')" -eq 0 ] || fail "malformed memory-helper PID received SIGKILL"
rm -rf "$ADBYBY_PROC_ROOT/325"
echo "Adbyby memory-helper malformed proc metadata fails closed: PASS"

# Recycle a candidate PID between the memory-helper start_time and exe reads.
# The mixed observations must be UNKNOWN rather than a signalable helper.
adbyby_test_add_mem_process 329 /bin/sh "$PROG_PATH/admem.sh" 4050
ADBYBY_TEST_LINK_RACE_PID=329
ADBYBY_TEST_LINK_RACE_TRIGGER="$tmp/mem-exe-race-trigger"
ADBYBY_TEST_LINK_RACE_START_TIME=4051
export ADBYBY_TEST_LINK_RACE_PID ADBYBY_TEST_LINK_RACE_TRIGGER ADBYBY_TEST_LINK_RACE_START_TIME
: > "$events_file"
if adbyby_stop_mem_helper; then fail "mixed memory-helper PID/executable observations were accepted"; fi
[ -e "$ADBYBY_TEST_LINK_RACE_TRIGGER" ] || fail "memory-helper PID-reuse injection did not run"
[ "$(event_count 'mem_helper_kill:329')" -eq 0 ] || fail "reused memory-helper PID received SIGKILL"
[ "$(stat -L -c '%d:%i' "$ADBYBY_PROC_ROOT/329/exe")" = "$(stat -L -c '%d:%i' /bin/sleep)" ] || fail "memory-helper replacement executable was not installed"
rm -rf "$ADBYBY_PROC_ROOT/329"
echo "Adbyby memory-helper revalidates PID identity across argv/exe reads: PASS"

# Replace the PID start_time after inventory but before the pre-signal check.
adbyby_test_add_mem_process 326 /bin/sh "$PROG_PATH/admem.sh" 4020
reuse_trigger="$tmp/mem-reuse-once"
: > "$reuse_trigger"
awk() {
	/usr/bin/awk "$@"
	adbyby_test_awk_status=$?
	case "$*" in
		*"$ADBYBY_PROC_ROOT/326/stat"*)
			if [ -e "$reuse_trigger" ]; then
				rm -f "$reuse_trigger"
				printf '326 (sh) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 4021\n' > "$ADBYBY_PROC_ROOT/326/stat"
			fi
			;;
	esac
	return "$adbyby_test_awk_status"
}
: > "$events_file"
if adbyby_stop_mem_helper; then fail "reused memory-helper PID was accepted as stopped"; fi
unset -f awk
[ "$(event_count 'mem_helper_kill:326')" -eq 0 ] || fail "reused memory-helper PID received SIGKILL"
rm -rf "$ADBYBY_PROC_ROOT/326"
echo "Adbyby memory-helper PID reuse blocks stale signalling: PASS"

# A matching memory-helper argv/executable with zero start_time is not
# an identity. It must block SIGKILL just like unreadable proc metadata.
adbyby_test_add_mem_process 330 /bin/sh "$PROG_PATH/admem.sh" 0
: > "$events_file"
if adbyby_stop_mem_helper; then fail "zero-generation memory helper was accepted"; fi
[ "$(event_count 'mem_helper_kill:330')" -eq 0 ] || fail "zero-generation memory helper received SIGKILL"
[ -d "$ADBYBY_PROC_ROOT/330" ] || fail "zero-generation memory helper fixture was removed"
rm -rf "$ADBYBY_PROC_ROOT/330"
echo "Adbyby memory-helper zero start-time fails closed without SIGKILL: PASS"

# A malformed unrelated task makes the whole procfs inventory UNKNOWN. The
# optional helper must not accept an apparently empty candidate set from it.
mkdir -p "$ADBYBY_PROC_ROOT/331"
: > "$ADBYBY_PROC_ROOT/331/cmdline"
printf 'truncated\\n' > "$ADBYBY_PROC_ROOT/331/stat"
: > "$events_file"
if adbyby_stop_mem_helper; then fail "malformed non-helper procfs task was accepted as ABSENT"; fi
if grep -E '^mem_helper_kill:' "$events_file" >/dev/null; then
	fail "malformed non-helper procfs task allowed helper signalling"
fi
rm -rf "$ADBYBY_PROC_ROOT/331"
echo "Adbyby memory-helper inventory rejects malformed non-candidate proc metadata: PASS"

# An empty procfs root cannot prove that no memory helper exists.
mkdir -p "$tmp/empty-proc"
ADBYBY_PROC_ROOT="$tmp/empty-proc"
export ADBYBY_PROC_ROOT
: > "$events_file"
if adbyby_stop_mem_helper; then fail "empty memory-helper procfs inventory was accepted as ABSENT"; fi
if grep -E '^mem_helper_kill:' "$events_file" >/dev/null; then
	fail "empty memory-helper procfs inventory allowed helper signalling"
fi
ADBYBY_PROC_ROOT="$tmp/proc"
export ADBYBY_PROC_ROOT
echo "Adbyby memory-helper empty procfs inventory fails closed: PASS"

# Keep the close-order fixture independent from procfs identity details.
adbyby_stop_mem_helper() { echo mem_helper_cleanup >> "$events_file"; return 0; }

# A valid-looking daemon executable with start_time zero is UNKNOWN. Do
# not signal it or tear down DNS/firewall state on the basis of that record.
echo running > "$state_file"
ADBYBY_TEST_PID_OUTPUT=335
export ADBYBY_TEST_PID_OUTPUT
adbyby_test_add_process 335 "$PROG_PATH/adbyby" 0
: > "$events_file"
ADBYBY_TEST_KILL_MODE=keep
if adbyby_close; then fail "zero-generation Adbyby daemon was accepted as stopped"; fi
[ "$(event_count 'kill:-TERM 335')" -eq 0 ] || fail "zero-generation Adbyby daemon received TERM"
[ "$(event_count 'killall:-q adbyby')" -eq 0 ] || fail "zero-generation Adbyby daemon fell back to killall"
assert_no_cleanup zero-start-time
rm -rf "$ADBYBY_PROC_ROOT/335"
adbyby_test_add_process 123 "$PROG_PATH/adbyby" 1000
ADBYBY_TEST_PID_OUTPUT=123
export ADBYBY_TEST_PID_OUTPUT
echo "Adbyby zero process start-time fails closed without signalling or cleanup: PASS"

# Initial inventory errors and malformed PID output cannot authorize a signal.
for blocked_state in error malformed; do
	echo "$blocked_state" > "$state_file"
	: > "$events_file"
	ADBYBY_TEST_KILL_MODE=keep
	if adbyby_close; then fail "initial $blocked_state inventory was accepted"; fi
	[ "$(event_count 'killall:-q adbyby')" -eq 0 ] || fail "signal sent for $blocked_state"
	assert_no_cleanup "$blocked_state"
done

# BusyBox pidof status 1 can omit a real daemon. A complete procfs scan must
# discover and stop the exact executable rather than reporting false ABSENT.
rm -rf "$ADBYBY_PROC_ROOT/123" "$ADBYBY_PROC_ROOT/456"
adbyby_test_add_process 2453 "$PROG_PATH/adbyby" 9945
echo procfs-hidden > "$state_file"
: > "$events_file"
ADBYBY_TEST_KILL_MODE=procfs-hidden
adbyby_close || fail "procfs-discovered Adbyby omitted by pidof was not stopped"
[ "$(event_count 'kill:-TERM 2453')" -eq 1 ] || fail "pidof-omitted daemon did not receive its identity-bound TERM"
[ "$(event_count del_rule)" -eq 1 ] || fail "pidof-omitted daemon stop skipped firewall cleanup"
[ "$(event_count del_dns)" -eq 1 ] || fail "pidof-omitted daemon stop skipped DNS cleanup"
echo "procfs discovers and stops a live Adbyby omitted by pidof: PASS"

# pidof can also return success with an incomplete list. A live Adbyby
# omitted from that list must still be discovered, while the returned decoy
# executable must never receive a signal.
rm -rf "$ADBYBY_PROC_ROOT/123" "$ADBYBY_PROC_ROOT/456"
adbyby_test_add_process 2455 "$PROG_PATH/adbyby" 9947
adbyby_test_add_process 789 /bin/sleep 2000
echo procfs-hidden-success > "$state_file"
: > "$events_file"
ADBYBY_TEST_KILL_MODE=procfs-hidden-success
adbyby_close || fail "procfs-discovered Adbyby omitted from successful pidof output was not stopped"
[ "$(event_count 'kill:-TERM 2455')" -eq 1 ] || fail "successful-but-incomplete pidof omitted daemon did not receive TERM"
[ "$(event_count 'kill:-TERM 789')" -eq 0 ] || fail "successful-but-incomplete pidof decoy executable received TERM"
[ "$(event_count del_rule)" -eq 1 ] || fail "successful-but-incomplete pidof stop skipped firewall cleanup"
[ "$(event_count del_dns)" -eq 1 ] || fail "successful-but-incomplete pidof stop skipped DNS cleanup"
echo "procfs discovers Adbyby omitted from successful pidof output without signalling decoys: PASS"
rm -rf "$ADBYBY_PROC_ROOT/789"
adbyby_test_add_process 123 "$PROG_PATH/adbyby" 1000
ADBYBY_TEST_PID_OUTPUT=123
export ADBYBY_TEST_PID_OUTPUT

# A readable PID 1 does not make an incomplete procfs listing safe to call
# ABSENT. An unreadable/truncated numeric task must block all stop cleanup.
mkdir -p "$ADBYBY_PROC_ROOT/2454"
printf 'truncated\n' > "$ADBYBY_PROC_ROOT/2454/stat"
echo absent > "$state_file"
: > "$events_file"
ADBYBY_TEST_KILL_MODE=keep
if adbyby_close; then fail "incomplete procfs inventory was accepted as absent"; fi
[ "$(event_count 'kill:-TERM 123')" -eq 0 ] || fail "incomplete procfs inventory signalled a daemon"
assert_no_cleanup incomplete-procfs-inventory
rm -rf "$ADBYBY_PROC_ROOT/2454"
echo "incomplete procfs inventory fails closed despite readable PID 1: PASS"

# A valid but stubborn daemon times out after five bounded polls.
echo stubborn > "$state_file"
: > "$events_file"
ADBYBY_TEST_KILL_MODE=keep
if adbyby_close; then fail "stubborn daemon was accepted as stopped"; fi
[ "$(event_count 'kill:-TERM 123')" -eq 1 ] || fail "TERM count was not one"
[ "$(event_count 'sleep:1')" -eq 5 ] || fail "stop did not make five bounded polls"
assert_no_cleanup stubborn

# UNKNOWN after TERM blocks destructive cleanup.
echo running > "$state_file"
: > "$events_file"
ADBYBY_TEST_KILL_MODE=unknown
if adbyby_close; then fail "post-signal UNKNOWN was accepted"; fi
[ "$(event_count 'kill:-TERM 123')" -eq 1 ] || fail "unexpected signal count after UNKNOWN"
[ "$(event_count 'sleep:1')" -eq 1 ] || fail "UNKNOWN did not stop at the first poll"
assert_no_cleanup post-signal-UNKNOWN

# A failed sleep/wait primitive is not evidence of process exit.
echo running > "$state_file"
: > "$events_file"
ADBYBY_TEST_KILL_MODE=keep
ADBYBY_TEST_SLEEP_MODE=fail
if adbyby_close; then fail "sleep failure was accepted as a stop"; fi
[ "$(event_count 'kill:-TERM 123')" -eq 1 ] || fail "sleep-failure path did not send TERM"
[ "$(event_count 'sleep:1')" -eq 1 ] || fail "sleep failure was not observed once"
assert_no_cleanup sleep-failure
ADBYBY_TEST_SLEEP_MODE=ok

# Multiple validated PIDs are signalled individually; killall stays unused.
# The procfs-omission scenario above intentionally removed PID 456; recreate
# its identity fixture before this independent multi-PID signal test.
adbyby_test_add_process 456 "$PROG_PATH/adbyby" 1001
echo running > "$state_file"
ADBYBY_TEST_PID_OUTPUT='123 456'
export ADBYBY_TEST_PID_OUTPUT
: > "$events_file"
ADBYBY_TEST_KILL_MODE=stop
adbyby_close || fail "multi-PID stop failed"
[ "$(event_count 'kill:-TERM 123')" -eq 1 ] || fail "first validated PID was not signalled"
[ "$(event_count 'kill:-TERM 456')" -eq 1 ] || fail "second validated PID was not signalled"
[ "$(event_count 'killall:-q adbyby')" -eq 0 ] || fail "stop rescanned process name with killall"
ADBYBY_TEST_PID_OUTPUT=
export ADBYBY_TEST_PID_OUTPUT

# A later PID's executable lookup can recycle a previously accepted PID after
# its first identity check. The full snapshot must detect the generation change
# before adbyby_close can signal either candidate or clean up service state.
echo running > "$state_file"
ADBYBY_TEST_PID_OUTPUT='123 456'
export ADBYBY_TEST_PID_OUTPUT
adbyby_test_add_process 123 "$PROG_PATH/adbyby" 5100
adbyby_test_add_process 456 "$PROG_PATH/adbyby" 5101
ADBYBY_TEST_SCAN_REUSE_LOOKUP_PID=456
ADBYBY_TEST_SCAN_REUSE_TARGET_PID=123
ADBYBY_TEST_SCAN_REUSE_TRIGGER="$tmp/full-scan-reuse-trigger"
ADBYBY_TEST_SCAN_REUSE_START_TIME=5102
export ADBYBY_TEST_SCAN_REUSE_LOOKUP_PID ADBYBY_TEST_SCAN_REUSE_TARGET_PID
export ADBYBY_TEST_SCAN_REUSE_TRIGGER ADBYBY_TEST_SCAN_REUSE_START_TIME
: > "$events_file"
ADBYBY_TEST_KILL_MODE=keep
if adbyby_close; then fail "full-scan PID reuse was accepted as a stable process snapshot"; fi
[ -e "$ADBYBY_TEST_SCAN_REUSE_TRIGGER" ] || fail "late-PID reuse injection did not run"
[ "$(awk '{print $NF}' "$ADBYBY_PROC_ROOT/123/stat")" = 5102 ] || fail "earlier PID generation was not replaced"
[ "$(stat -L -c '%d:%i' "$ADBYBY_PROC_ROOT/123/exe")" = "$(stat -L -c '%d:%i' /bin/sleep)" ] || fail "replacement executable was not installed"
[ "$(event_count 'kill:-TERM 123')" -eq 0 ] || fail "recycled first PID received TERM"
[ "$(event_count 'kill:-TERM 456')" -eq 0 ] || fail "second PID was signalled from a partial snapshot"
[ "$(event_count 'killall:-q adbyby')" -eq 0 ] || fail "full-scan UNKNOWN fell back to a name-wide signal"
assert_no_cleanup full-scan-pid-reuse
echo "Adbyby full-scan PID generation revalidation blocks partial signal snapshots: PASS"
ADBYBY_TEST_SCAN_REUSE_LOOKUP_PID=
ADBYBY_TEST_SCAN_REUSE_TARGET_PID=
ADBYBY_TEST_SCAN_REUSE_TRIGGER=
ADBYBY_TEST_SCAN_REUSE_START_TIME=
rm -f "$ADBYBY_TEST_SCAN_REUSE_TRIGGER"
rm -rf "$ADBYBY_PROC_ROOT/456"
adbyby_test_add_process 123 "$PROG_PATH/adbyby" 1000
ADBYBY_TEST_PID_OUTPUT=123
export ADBYBY_TEST_PID_OUTPUT

# A spoofed comm/pidof match with a different executable is not Adbyby.
# Earlier fixtures intentionally left a valid PID 123; remove it so this
# scenario proves the decoy alone is treated as ABSENT by the full inventory.
rm -rf "$ADBYBY_PROC_ROOT/123" "$ADBYBY_PROC_ROOT/456"
echo running > "$state_file"
ADBYBY_TEST_PID_OUTPUT=789
export ADBYBY_TEST_PID_OUTPUT
adbyby_test_add_process 789 /bin/sleep 2000
: > "$events_file"
ADBYBY_TEST_KILL_MODE=keep
adbyby_close || fail "same-name process with another executable blocked confirmed-absent cleanup"
[ "$(event_count 'kill:-TERM 789')" -eq 0 ] || fail "same-name decoy executable was signalled"
echo "same-name decoys with another executable are not signalled: PASS"
rm -rf "$ADBYBY_PROC_ROOT/789"

# A matching executable with malformed proc metadata is UNKNOWN.
echo running > "$state_file"
ADBYBY_TEST_PID_OUTPUT=790
export ADBYBY_TEST_PID_OUTPUT
adbyby_test_add_process 790 "$PROG_PATH/adbyby" 2010
printf 'truncated\n' > "$ADBYBY_PROC_ROOT/790/stat"
: > "$events_file"
if adbyby_close; then fail "malformed process metadata was accepted as absent"; fi
[ "$(event_count 'kill:-TERM 790')" -eq 0 ] || fail "unknown process identity was signalled"
assert_no_cleanup malformed-process-identity
echo "unverifiable process metadata blocks signal and cleanup: PASS"
rm -rf "$ADBYBY_PROC_ROOT/790"

# If PID reuse occurs between the initial stat sample and executable
# resolution, the mixed snapshot is UNKNOWN and must not authorize cleanup.
echo running > "$state_file"
ADBYBY_TEST_PID_OUTPUT=791
export ADBYBY_TEST_PID_OUTPUT
adbyby_test_add_process 791 "$PROG_PATH/adbyby" 6000
ADBYBY_TEST_LINK_RACE_PID=791
ADBYBY_TEST_LINK_RACE_TRIGGER="$tmp/exe-race-trigger"
ADBYBY_TEST_LINK_RACE_START_TIME=6001
export ADBYBY_TEST_LINK_RACE_PID ADBYBY_TEST_LINK_RACE_TRIGGER ADBYBY_TEST_LINK_RACE_START_TIME
: > "$events_file"
if adbyby_close; then fail "mixed PID/executable observations were accepted"; fi
[ -e "$ADBYBY_TEST_LINK_RACE_TRIGGER" ] || fail "PID-reuse injection did not run during executable lookup"
[ "$(awk '{print $NF}' "$ADBYBY_PROC_ROOT/791/stat")" = 6001 ] || fail "replacement start_time was not installed"
[ "$(stat -L -c '%d:%i' "$ADBYBY_PROC_ROOT/791/exe")" = "$(stat -L -c '%d:%i' /bin/sleep)" ] || fail "replacement executable was not installed"
[ "$(event_count 'kill:-TERM 791')" -eq 0 ] || fail "replacement PID received TERM"
assert_no_cleanup mixed-pid-executable-snapshot
ADBYBY_TEST_LINK_RACE_PID=
ADBYBY_TEST_LINK_RACE_TRIGGER=
ADBYBY_TEST_LINK_RACE_START_TIME=
rm -rf "$ADBYBY_PROC_ROOT/791"
ADBYBY_TEST_PID_OUTPUT=123
export ADBYBY_TEST_PID_OUTPUT

# A PID reused during the two-sample identity read must remain UNKNOWN.
echo running > "$state_file"
ADBYBY_TEST_PID_OUTPUT=123
export ADBYBY_TEST_PID_OUTPUT
adbyby_test_add_process 123 "$PROG_PATH/adbyby" 3000
reuse_trigger="$tmp/reuse-once"
: > "$reuse_trigger"
awk()
{
	/usr/bin/awk "$@"
	adbyby_test_awk_status=$?
	case "$*" in
		*"$ADBYBY_PROC_ROOT/123/stat"*)
			if [ -e "$reuse_trigger" ]; then
				rm -f "$reuse_trigger"
				printf '123 (adbyby) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 3001\n' > "$ADBYBY_PROC_ROOT/123/stat"
			fi
			;;
	esac
	return "$adbyby_test_awk_status"
}
: > "$events_file"
ADBYBY_TEST_KILL_MODE=keep
if adbyby_close; then fail "PID start_time replacement was accepted as stopped"; fi
unset -f awk
[ "$(event_count 'kill:-TERM 123')" -eq 0 ] || fail "reused PID received TERM"
[ "$(event_count 'sleep:1')" -eq 0 ] || fail "UNKNOWN identity should abort before stop polling"
assert_no_cleanup pid-reuse
echo "PID replacement during identity sampling remains UNKNOWN and is not signalled: PASS"

# Confirmed ABSENT is idempotent and permits cleanup without signalling.
# The procfs tree must agree with the fake pidof ABSENT result.
rm -rf "$ADBYBY_PROC_ROOT/123" "$ADBYBY_PROC_ROOT/456"
echo absent > "$state_file"
: > "$events_file"
ADBYBY_TEST_KILL_MODE=keep
adbyby_close || fail "confirmed-absent daemon did not stop idempotently"
[ "$(event_count 'killall:-q adbyby')" -eq 0 ] || fail "absent daemon was signalled"
[ "$(event_count del_rule)" -eq 1 ] || fail "firewall cleanup count was not one"
[ "$(event_count del_cron)" -eq 1 ] || fail "cron cleanup count was not one"
[ "$(event_count del_dns)" -eq 1 ] || fail "DNS cleanup count was not one"
[ "$(event_count mem_helper_cleanup)" -eq 1 ] || fail "mem helper cleanup was not reached"
[ "$(event_count restart_dhcpd)" -eq 1 ] || fail "dnsmasq restart count was not one"

# RUNNING followed by a confirmed ABSENT postcondition may safely clean up.
adbyby_test_add_process 123 "$PROG_PATH/adbyby" 1000
echo running > "$state_file"
: > "$events_file"
ADBYBY_TEST_KILL_MODE=stop
adbyby_close || fail "RUNNING-to-ABSENT stop failed"
[ "$(event_count 'kill:-TERM 123')" -eq 1 ] || fail "successful stop did not send one TERM"
[ "$(event_count 'sleep:1')" -eq 1 ] || fail "successful stop did not verify its postcondition"
[ "$(event_count del_rule)" -eq 1 ] || fail "successful firewall cleanup count was not one"
[ "$(event_count del_cron)" -eq 1 ] || fail "successful cron cleanup count was not one"
[ "$(event_count del_dns)" -eq 1 ] || fail "successful DNS cleanup count was not one"
[ "$(event_count restart_dhcpd)" -eq 1 ] || fail "successful dnsmasq restart count was not one"

# A nonzero signal result is not decisive when the fresh inventory proves ABSENT.
adbyby_test_add_process 123 "$PROG_PATH/adbyby" 1000
echo running > "$state_file"
: > "$events_file"
ADBYBY_TEST_KILL_MODE=stop-fail
ADBYBY_TEST_KILL_STATUS=29
export ADBYBY_TEST_KILL_STATUS
adbyby_close || fail "failed killall status overrode confirmed ABSENT postcondition"
[ "$(event_count 'kill:-TERM 123')" -eq 1 ] || fail "failed-signal path did not send one TERM"
[ "$(event_count del_rule)" -eq 1 ] || fail "failed-signal path did not complete firewall cleanup"
[ "$(event_count restart_dhcpd)" -eq 1 ] || fail "failed-signal path did not restart dnsmasq"

# updateadb must stop before staging rules or launching a replacement when
# the current daemon remains alive after the bounded stop window.
adbyby_test_add_process 123 "$PROG_PATH/adbyby" 1000
echo stubborn > "$state_file"
: > "$events_file"
ADBYBY_TEST_KILL_MODE=keep
if adbyby_uprules; then fail "update succeeded while the old daemon remained alive"; fi
if grep -E '^(addscripts|add_rules|launch|add_dns|add_rule|hosts_ads|restart_dhcpd)$' "$events_file" >/dev/null; then
	fail "rule update continued after Adbyby stop failure"
fi

[ "$(cat "$READLINK_CALLS_FILE")" -eq 0 ] || fail "Adbyby process identity called unavailable readlink"
echo "Adbyby stop postcondition and fail-closed cleanup regression: PASS"
