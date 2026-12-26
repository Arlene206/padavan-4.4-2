#!/bin/sh
set -eu

ROOT=$(CDPATH= cd -- "$(dirname "$0")/../../../.." && pwd)
TEST_TMP=$(mktemp -d "${TMPDIR:-/tmp}/scut-watchcat.XXXXXX")
mkdir -p "$TEST_TMP"
TEST_BIN="$TEST_TMP/bin"
PROC_ROOT="$TEST_TMP/proc"
PIDFILE="$TEST_TMP/watchcat.pid"
LOCKFILE="${PIDFILE}.lock"
NVRAM_LOG="$TEST_TMP/nvram.log"
KILL_LOG="$TEST_TMP/kill.log"
RM_BLOCKED="$TEST_TMP/rm-blocked"
OUTSIDE="$TEST_TMP/outside.pid"
mkdir -p "$TEST_BIN" "$PROC_ROOT"
trap 'rm -rf "$TEST_TMP"' EXIT HUP INT TERM

cat > "$TEST_BIN/nvram" <<'MOCK'
#!/bin/sh
printf '%s\n' "$*" >> "$NVRAM_LOG"
if [ "${REPLACE_PIDFILE_ON_NVRAM:-0}" = "1" ]; then
	printf '%s\n' 7777 > "$SCUTCLIENT_WATCHCAT_PIDFILE"
fi
[ "$1" = "get_checked" ] && [ "$#" -eq 2 ] || exit 2
[ "${NVRAM_FAIL_KEY:-}" != "$2" ] || exit "${NVRAM_FAIL_STATUS:-75}"
case "$2" in
	scutclient_watchcat) printf '%s\n' "${WATCHCAT_ENABLED:-0}" ;;
	scutclient_enable) printf '%s\n' "${SCUTCLIENT_ENABLED:-0}" ;;
	scutclient_wdg_flag) printf '%s\n' "${WATCHCAT_FLAG_ENABLED:-0}" ;;
	scutclient_wdg_force) printf '%s\n' "${WATCHCAT_FORCE:-1}" ;;
	*) exit 2 ;;
esac
MOCK
cat > "$TEST_BIN/logger" <<'MOCK'
#!/bin/sh
printf '%s\n' "$*" >> "$LOG_LOG"
MOCK
cat > "$TEST_BIN/date" <<'MOCK'
#!/bin/sh
case "$1" in
	+%H) printf '%s\n' "${WATCHCAT_HOUR:-12}" ;;
	+%Y) printf '%s\n' "${WATCHCAT_YEAR:-2026}" ;;
	*) exit 1 ;;
esac
MOCK
cat > "$TEST_BIN/mtk_esw" <<'MOCK'
#!/bin/sh
[ "${MTK_ESW_STATUS:-0}" -eq 0 ] || exit "$MTK_ESW_STATUS"
printf '%s\n' "${WAN_LINK_STATE:-WAN ports link state: 1}"
MOCK
cat > "$TEST_BIN/ping" <<'MOCK'
#!/bin/sh
exit "${PING_STATUS:-0}"
MOCK
cat > "$TEST_BIN/scutclient.sh" <<'MOCK'
#!/bin/sh
printf '%s\n' "$*" >> "$CLIENT_LOG"
exit "${CLIENT_RESTART_STATUS:-0}"
MOCK
cat > "$TEST_BIN/kill" <<'MOCK'
#!/bin/sh
printf '%s\n' "$*" >> "$KILL_LOG"
exit 0
MOCK
cat > "$TEST_BIN/rm" <<'MOCK'
#!/bin/sh
if [ "${BLOCK_FIRST_RM:-0}" = "1" ] && [ "$#" -eq 2 ] && \
   [ "$1" = "-f" ] && [ "$2" = "$SCUTCLIENT_WATCHCAT_PIDFILE" ] && \
   [ ! -e "$RM_BLOCKED" ]; then
	: > "$RM_BLOCKED"
	sleep 1
fi
exec /bin/rm "$@"
MOCK
cat > "$TEST_BIN/tr" <<'MOCK'

#!/bin/sh
/usr/bin/tr "$@"
tr_status=$?
if [ "$tr_status" -eq 0 ] &&
   [ "${SCUTCLIENT_WATCHCAT_TEST_REUSE_PID:-0}" = "1" ]; then
	printf '53535353 (ash) S 1 1 1 0 -1 0 0 0 0 0 0 0 0 0 20 0 1 0 444\n' \
		> "$SCUTCLIENT_WATCHCAT_PROC_ROOT/53535353/stat"
fi
if [ "$tr_status" -eq 0 ] &&
   [ -n "${SCUTCLIENT_WATCHCAT_TEST_EXECVE_PID:-}" ]; then
	printf 'replacement-worker\n' \
		> "$SCUTCLIENT_WATCHCAT_PROC_ROOT/$SCUTCLIENT_WATCHCAT_TEST_EXECVE_PID/comm"
fi
exit "$tr_status"
MOCK
chmod 755 "$TEST_BIN/"*

export PATH="$TEST_BIN:$PATH"
export SCUTCLIENT_WATCHCAT_PIDFILE="$PIDFILE"
export SCUTCLIENT_WATCHCAT_PROC_ROOT="$PROC_ROOT"
LOG_LOG="$TEST_TMP/logger.log"
CLIENT_LOG="$TEST_TMP/client.log"
AUTH_FLAG="$TEST_TMP/auth.flag"
: > "$LOG_LOG"
: > "$CLIENT_LOG"
printf '1\n' > "$AUTH_FLAG"
chmod 600 "$AUTH_FLAG"
export NVRAM_LOG KILL_LOG RM_BLOCKED LOG_LOG CLIENT_LOG
export SCUTCLIENT_WATCHCAT_AUTH_FLAG="$AUTH_FLAG"
export SCUTCLIENT_WATCHCAT_PING_BIN="$TEST_BIN/ping"
export SCUTCLIENT_WATCHCAT_CLIENT_BIN="$TEST_BIN/scutclient.sh"
WATCHCAT_ENABLED=0
SCUTCLIENT_ENABLED=0
WATCHCAT_FLAG_ENABLED=0
WATCHCAT_FORCE=1
NVRAM_FAIL_KEY=
NVRAM_FAIL_STATUS=75
WATCHCAT_HOUR=12
WATCHCAT_YEAR=2026
CLIENT_RESTART_STATUS=0
PING_STATUS=0
MTK_ESW_STATUS=0
WAN_LINK_STATE="WAN ports link state: 1"
export WATCHCAT_ENABLED SCUTCLIENT_ENABLED WATCHCAT_FLAG_ENABLED WATCHCAT_FORCE
export NVRAM_FAIL_KEY NVRAM_FAIL_STATUS WATCHCAT_HOUR WATCHCAT_YEAR
export CLIENT_RESTART_STATUS PING_STATUS
export MTK_ESW_STATUS WAN_LINK_STATE

command -v flock >/dev/null 2>&1 || {
	echo "host flock utility is required for the kernel-lock regression" >&2; exit 1;
}

WATCHCAT_SOURCE="$ROOT/trunk/user/scutclient/scripts/scutclient_watchcat.sh"
! grep -Eq '^[[:space:]]*command[[:space:]]+-v([[:space:]]|$)' "$WATCHCAT_SOURCE" || {
	echo "firmware watchdog depends on optional ash command builtin" >&2; exit 1;
}

write_proc_stat()
{
	stat_pid=$1
	stat_comm=$2
	stat_start=$3
	printf '%s (%s) S 1 1 1 0 -1 0 0 0 0 0 0 0 0 0 20 0 1 0 %s\n' \
		"$stat_pid" "$stat_comm" "$stat_start" > "$PROC_ROOT/$stat_pid/stat"
	printf '%s\n' "$stat_comm" > "$PROC_ROOT/$stat_pid/comm"
	ln -sfn /bin/sh "$PROC_ROOT/$stat_pid/exe"
}

run_watchcat()
{
	expected_status=$1
	if [ "${2:-}" = no-command ]; then
		if ( set +e; command() { return 127; }; . "$WATCHCAT_SOURCE" ); then
			actual_status=0
		else
			actual_status=$?
		fi
	elif /bin/sh "$WATCHCAT_SOURCE"; then
		actual_status=0
	else
		actual_status=$?
	fi
	if [ "$actual_status" -ne "$expected_status" ]; then
		echo "watchcat returned $actual_status; expected $expected_status" >&2
		[ ! -s "$LOG_LOG" ] || { echo "watchdog logger output:" >&2; cat "$LOG_LOG" >&2; }
		[ ! -s "$NVRAM_LOG" ] || { echo "watchdog NVRAM calls:" >&2; cat "$NVRAM_LOG" >&2; }
		[ ! -e "$PIDFILE" ] || { echo "watchdog PID file:" >&2; cat "$PIDFILE" >&2; }
		exit 1
	fi
}

# A second watchdog must leave a verified instance alone and must not run
# another health check or send it a signal.
mkdir -p "$PROC_ROOT/42424242"
write_proc_stat 42424242 ash 101
printf '/bin/sh\000/usr/bin/scutclient_watchcat.sh\000' > "$PROC_ROOT/42424242/cmdline"
printf '42424242\n' > "$PIDFILE"
: > "$NVRAM_LOG"
: > "$KILL_LOG"
run_watchcat 0 no-command
[ "$(cat "$PIDFILE")" = "42424242" ] || {
	echo "active watchdog PID file was changed" >&2; exit 1;
}
[ ! -s "$NVRAM_LOG" ] && [ ! -s "$KILL_LOG" ] || {
	echo "active watchdog was signalled or a duplicate health check ran" >&2; exit 1;
}

# A recycled PID now belonging to another process is stale; never kill it.
mkdir -p "$PROC_ROOT/51515151"
write_proc_stat 51515151 other-service 202
printf '/usr/sbin/other-service\000' > "$PROC_ROOT/51515151/cmdline"
printf '51515151\n' > "$PIDFILE"
: > "$NVRAM_LOG"
: > "$KILL_LOG"
run_watchcat 0
[ ! -e "$PIDFILE" ] || {
	echo "watchdog did not clean up its own replacement PID file" >&2; exit 1;
}
[ ! -s "$KILL_LOG" ] || {
	echo "watchdog signalled a recycled PID owned by another process" >&2; exit 1;
}
# Recycle the PID after its watchdog cmdline has been read. The post-read
# start-time check must reject the new task even though its argv looked valid.
mkdir -p "$PROC_ROOT/53535353"
write_proc_stat 53535353 ash 333
printf '/bin/sh\000/usr/bin/scutclient_watchcat.sh\000' > "$PROC_ROOT/53535353/cmdline"
printf '53535353\n' > "$PIDFILE"
: > "$NVRAM_LOG"
: > "$KILL_LOG"
SCUTCLIENT_WATCHCAT_TEST_REUSE_PID=1
export SCUTCLIENT_WATCHCAT_TEST_REUSE_PID
run_watchcat 0
unset SCUTCLIENT_WATCHCAT_TEST_REUSE_PID
[ ! -e "$PIDFILE" ] && [ "$(wc -l < "$NVRAM_LOG")" -eq 1 ] || {
	echo "watchdog accepted a PID reused during cmdline inspection" >&2; exit 1;
}
[ ! -s "$KILL_LOG" ] || {
	echo "watchdog signalled a recycled PID" >&2; exit 1;
}

# execve preserves PID/start time but changes comm. Keep the sampled argv valid
# while replacing comm inside the cmdline reader to exercise that race.
mkdir -p "$PROC_ROOT/54545454"
write_proc_stat 54545454 ash 555
printf '/bin/sh\000/usr/bin/scutclient_watchcat.sh\000' > "$PROC_ROOT/54545454/cmdline"
printf '54545454\n' > "$PIDFILE"
: > "$NVRAM_LOG"
: > "$KILL_LOG"
SCUTCLIENT_WATCHCAT_TEST_EXECVE_PID=54545454
export SCUTCLIENT_WATCHCAT_TEST_EXECVE_PID
run_watchcat 0
unset SCUTCLIENT_WATCHCAT_TEST_EXECVE_PID
[ ! -e "$PIDFILE" ] && [ "$(wc -l < "$NVRAM_LOG")" -eq 1 ] || {
	echo "watchdog accepted an execve-replaced PID with unchanged cmdline" >&2; exit 1;
}
[ ! -s "$KILL_LOG" ] || {
	echo "watchdog signalled an execve-replaced PID" >&2; exit 1;
}

# comm and argv may survive a deliberately crafted execve. The executable
# inode must still match this watchdog's shell before the PID is accepted.
mkdir -p "$PROC_ROOT/56565656"
write_proc_stat 56565656 ash 606
printf '/bin/sh\000/usr/bin/scutclient_watchcat.sh\000' > "$PROC_ROOT/56565656/cmdline"
rm -f "$PROC_ROOT/56565656/exe"
ln -s /bin/cat "$PROC_ROOT/56565656/exe"
printf '56565656\n' > "$PIDFILE"
: > "$NVRAM_LOG"
: > "$KILL_LOG"
run_watchcat 0
[ ! -e "$PIDFILE" ] && [ "$(wc -l < "$NVRAM_LOG")" -eq 1 ] || {
	echo "watchdog accepted foreign executable with spoofed comm and argv" >&2; exit 1;
}
[ ! -s "$KILL_LOG" ] || {
	echo "watchdog signalled foreign executable with spoofed comm and argv" >&2; exit 1;
}

# A command whose later argument merely names the watchdog script is
# not the watchdog executable. Substring matching could pin a stale PID file.
mkdir -p "$PROC_ROOT/52525252"
write_proc_stat 52525252 other-service 303
printf '/usr/sbin/other-service\000--script\000/usr/bin/scutclient_watchcat.sh\000' > "$PROC_ROOT/52525252/cmdline"
printf '52525252\n' > "$PIDFILE"
: > "$KILL_LOG"
run_watchcat 0
[ ! -e "$PIDFILE" ] || {
	echo "later argv argument incorrectly identified the watchdog executable" >&2; exit 1;
}
[ ! -s "$KILL_LOG" ] || {
	echo "watchdog signalled a PID whose later argument mentioned its script" >&2; exit 1;
}


# Race the stale-PID equality check against unlink. The first process pauses
# inside rm after validation; a second invocation must be excluded by flock.
mkdir -p "$PROC_ROOT/81818181"
write_proc_stat 81818181 other-service 404
printf '/usr/sbin/other-service\000' > "$PROC_ROOT/81818181/cmdline"
printf '81818181\n' > "$PIDFILE"
: > "$NVRAM_LOG"
: > "$KILL_LOG"
rm -f "$RM_BLOCKED"
BLOCK_FIRST_RM=1
export BLOCK_FIRST_RM
/bin/sh "$ROOT/trunk/user/scutclient/scripts/scutclient_watchcat.sh" &
FIRST_WATCHCAT_PID=$!
i=0
while [ ! -e "$RM_BLOCKED" ]; do
	i=$((i + 1))
	if [ "$i" -gt 100 ]; then
		kill "$FIRST_WATCHCAT_PID" 2>/dev/null || :
		wait "$FIRST_WATCHCAT_PID" 2>/dev/null || :
		echo "first watchdog did not reach the locked stale-PID unlink" >&2
		exit 1
	fi
	sleep 0.02
done
run_watchcat 0
wait "$FIRST_WATCHCAT_PID"
unset BLOCK_FIRST_RM
[ ! -e "$PIDFILE" ] || {
	echo "concurrent watchdog left a stale/replaced PID file behind" >&2; exit 1;
}
nvram_calls=$(wc -l < "$NVRAM_LOG")
[ "$nvram_calls" -eq 1 ] || {
	echo "overlapping stale-PID reclaim ran $nvram_calls health checks; expected one" >&2
	exit 1
}
[ -f "$LOCKFILE" ] && [ ! -L "$LOCKFILE" ] || {
	echo "watchdog did not retain its stable regular lock inode" >&2; exit 1;
}

# Malformed and exited PIDs may be replaced without signalling anything.
printf 'not-a-pid\n' > "$PIDFILE"
run_watchcat 0
[ ! -e "$PIDFILE" ] || {
	echo "watchdog did not replace and clean up malformed PID state" >&2; exit 1;
}
[ ! -s "$KILL_LOG" ] || {
	echo "watchdog signalled a malformed PID" >&2; exit 1;
}

# A same-comm/same-executable watchdog with a zero-only start_time is not a
# valid PID generation. Preserve its PID file and skip without probing NVRAM.
mkdir -p "$PROC_ROOT/62626262"
write_proc_stat 62626262 ash 0
printf '/bin/sh\000/usr/bin/scutclient_watchcat.sh\000' > "$PROC_ROOT/62626262/cmdline"
printf '62626262\n' > "$PIDFILE"
: > "$NVRAM_LOG"
: > "$KILL_LOG"
run_watchcat 1
[ "$(cat "$PIDFILE")" = "62626262" ] || {
	echo "watchdog replaced a zero-generation process PID file" >&2; exit 1;
}
[ ! -s "$NVRAM_LOG" ] && [ ! -s "$KILL_LOG" ] || {
	echo "watchdog acted on an invalid zero-generation identity" >&2; exit 1;
}
rm -rf "$PROC_ROOT/62626262"
echo "SCUT watchdog zero process generation remains UNKNOWN: PASS"

# If a numeric PID exists but its cmdline is unreadable, identity is UNKNOWN.
# Preserve the existing lock and skip this run rather than guessing.
mkdir -p "$PROC_ROOT/61616161"
write_proc_stat 61616161 ash 505
printf '61616161\n' > "$PIDFILE"
: > "$NVRAM_LOG"
run_watchcat 1
[ "$(cat "$PIDFILE")" = "61616161" ] || {
	echo "watchdog overwrote PID state while process identity was UNKNOWN" >&2; exit 1;
}
[ ! -s "$NVRAM_LOG" ] && [ ! -s "$KILL_LOG" ] || {
	echo "watchdog acted while process identity was UNKNOWN" >&2; exit 1;
}

# Never follow a symlink supplied as the lock file.
LOCK_OUTSIDE="$TEST_TMP/lock-outside"
printf 'lock-sentinel\n' > "$LOCK_OUTSIDE"
rm -f "$LOCKFILE"
ln -s "$LOCK_OUTSIDE" "$LOCKFILE"
printf '91919191\n' > "$PIDFILE"
run_watchcat 1
[ -L "$LOCKFILE" ] && [ "$(cat "$LOCK_OUTSIDE")" = "lock-sentinel" ] && \
  [ "$(cat "$PIDFILE")" = "91919191" ] || {
	echo "watchdog followed/replaced a symlink lock file or changed the PID file" >&2; exit 1;
}
rm -f "$LOCKFILE" "$PIDFILE"

# Never follow a symlink supplied as the PID file.
rm -f "$PIDFILE"
printf '71717171\n' > "$OUTSIDE"
ln -s "$OUTSIDE" "$PIDFILE"
run_watchcat 1
[ -L "$PIDFILE" ] && [ "$(cat "$OUTSIDE")" = "71717171" ] || {
	echo "watchdog followed or replaced a symlink PID file" >&2; exit 1;
}
rm -f "$PIDFILE"

# Cleanup must remove only the PID file that this process claimed.
REPLACE_PIDFILE_ON_NVRAM=1
export REPLACE_PIDFILE_ON_NVRAM
run_watchcat 0
[ "$(cat "$PIDFILE")" = "7777" ] || {
	echo "watchdog cleanup removed a concurrently replaced PID file" >&2; exit 1;
}
unset REPLACE_PIDFILE_ON_NVRAM

reset_watchcat_case()
{
	WATCHCAT_ENABLED=0
	SCUTCLIENT_ENABLED=0
	WATCHCAT_FLAG_ENABLED=0
	WATCHCAT_FORCE=1
	NVRAM_FAIL_KEY=
	NVRAM_FAIL_STATUS=75
	WATCHCAT_HOUR=12
	WATCHCAT_YEAR=2026
	CLIENT_RESTART_STATUS=0
	PING_STATUS=0
	MTK_ESW_STATUS=0
	WAN_LINK_STATE="WAN ports link state: 1"
	unset REPLACE_PIDFILE_ON_NVRAM BLOCK_FIRST_RM
	rm -f "$PIDFILE" "$RM_BLOCKED"
	: > "$NVRAM_LOG"
	: > "$KILL_LOG"
	: > "$LOG_LOG"
	: > "$CLIENT_LOG"
}

# Each watchdog control read must distinguish an NVRAM backend fault from
# an empty/missing legacy value and abort without restarting the client.
reset_watchcat_case
WATCHCAT_ENABLED=1
SCUTCLIENT_ENABLED=1
NVRAM_FAIL_KEY=scutclient_watchcat
run_watchcat 75
[ "$(wc -l < "$NVRAM_LOG")" -eq 1 ] && [ ! -e "$PIDFILE" ] && [ ! -s "$CLIENT_LOG" ] || {
	echo "watchdog-enable NVRAM error was not propagated safely" >&2; exit 1;
}

reset_watchcat_case
WATCHCAT_ENABLED=1
SCUTCLIENT_ENABLED=1
NVRAM_FAIL_KEY=scutclient_enable
run_watchcat 75
[ "$(wc -l < "$NVRAM_LOG")" -eq 2 ] && [ ! -e "$PIDFILE" ] && [ ! -s "$CLIENT_LOG" ] || {
	echo "SCUTClient-enable NVRAM error was not propagated safely" >&2; exit 1;
}

reset_watchcat_case
WATCHCAT_ENABLED=1
SCUTCLIENT_ENABLED=1
NVRAM_FAIL_KEY=scutclient_wdg_flag
run_watchcat 75
[ "$(wc -l < "$NVRAM_LOG")" -eq 3 ] && [ ! -e "$PIDFILE" ] && [ ! -s "$CLIENT_LOG" ] || {
	echo "watchdog auth-flag NVRAM error was not propagated safely" >&2; exit 1;
}

# A failed/invalid force-policy read must never cause a speculative restart
# during the pre-06:00 path. The existing empty-value default still forces it.
reset_watchcat_case
WATCHCAT_ENABLED=1
SCUTCLIENT_ENABLED=1
WATCHCAT_FLAG_ENABLED=1
WATCHCAT_HOUR=04
NVRAM_FAIL_KEY=scutclient_wdg_force
run_watchcat 75
[ "$(wc -l < "$NVRAM_LOG")" -eq 4 ] && [ ! -s "$CLIENT_LOG" ] && [ ! -e "$PIDFILE" ] || {
	echo "force re-auth NVRAM error caused an unsafe restart" >&2; exit 1;
}

reset_watchcat_case
WATCHCAT_ENABLED=1
SCUTCLIENT_ENABLED=1
WATCHCAT_FLAG_ENABLED=1
WATCHCAT_HOUR=04
WATCHCAT_FORCE=2
run_watchcat 2
[ ! -s "$CLIENT_LOG" ] && [ ! -e "$PIDFILE" ] || {
	echo "invalid force re-auth selector caused a restart" >&2; exit 1;
}

reset_watchcat_case
WATCHCAT_ENABLED=2
run_watchcat 2
[ ! -s "$CLIENT_LOG" ] && [ ! -e "$PIDFILE" ] || {
	echo "invalid watchdog enable selector was not rejected" >&2; exit 1;
}

reset_watchcat_case
WATCHCAT_ENABLED=1
SCUTCLIENT_ENABLED=1
WATCHCAT_FLAG_ENABLED=1
WATCHCAT_HOUR=04
WATCHCAT_FORCE=
run_watchcat 0
[ "$(cat "$CLIENT_LOG")" = "restart nolog" ] || {
	echo "empty force-policy value did not preserve the legacy forced re-auth default" >&2; exit 1;
}

reset_watchcat_case
WATCHCAT_ENABLED=1
SCUTCLIENT_ENABLED=1
WATCHCAT_FLAG_ENABLED=1
WATCHCAT_HOUR=04
WATCHCAT_FORCE=0
run_watchcat 0
[ ! -s "$CLIENT_LOG" ] || {
	echo "explicitly disabled force-policy still restarted SCUTClient" >&2; exit 1;
}

# A failed switch ioctl must not be interpreted as "WAN link is up".
reset_watchcat_case
WATCHCAT_ENABLED=1
SCUTCLIENT_ENABLED=1
MTK_ESW_STATUS=74
run_watchcat 74
[ "$(wc -l < "$NVRAM_LOG")" -eq 2 ] && [ ! -s "$CLIENT_LOG" ] && [ ! -e "$PIDFILE" ] || {
	echo "WAN link-state ioctl error was not propagated safely" >&2; exit 1;
}

# A confirmed WAN-down state must continue to skip the health check.
reset_watchcat_case
WATCHCAT_ENABLED=1
SCUTCLIENT_ENABLED=1
WAN_LINK_STATE="WAN ports link state: 0"
run_watchcat 0
[ "$(wc -l < "$NVRAM_LOG")" -eq 2 ] && [ ! -s "$CLIENT_LOG" ] || {
	echo "confirmed WAN-down state did not skip SCUTClient probing" >&2; exit 1;
}

# User-controlled symlink, hard-link or writable status files must not
# spoof the privileged authentication marker.
reset_watchcat_case
WATCHCAT_ENABLED=1
SCUTCLIENT_ENABLED=1
WATCHCAT_FLAG_ENABLED=1
rm -f "$AUTH_FLAG"
printf '1\n' > "$TEST_TMP/auth-outside"
chmod 600 "$TEST_TMP/auth-outside"
ln -s "$TEST_TMP/auth-outside" "$AUTH_FLAG"
run_watchcat 0
[ ! -s "$CLIENT_LOG" ] && [ -L "$AUTH_FLAG" ] && [ "$(cat "$TEST_TMP/auth-outside")" = 1 ] || {
	echo "watchdog trusted a symlinked authentication marker" >&2; exit 1;
}

reset_watchcat_case
WATCHCAT_ENABLED=1
SCUTCLIENT_ENABLED=1
WATCHCAT_FLAG_ENABLED=1
rm -f "$AUTH_FLAG"
printf '1\n' > "$TEST_TMP/auth-hardlink"
chmod 600 "$TEST_TMP/auth-hardlink"
ln "$TEST_TMP/auth-hardlink" "$AUTH_FLAG"
run_watchcat 0
[ ! -s "$CLIENT_LOG" ] && [ "$(stat -c %h "$AUTH_FLAG")" = 2 ] || {
	echo "watchdog trusted a hard-linked authentication marker" >&2; exit 1;
}

reset_watchcat_case
WATCHCAT_ENABLED=1
SCUTCLIENT_ENABLED=1
WATCHCAT_FLAG_ENABLED=1
rm -f "$AUTH_FLAG"
printf '1\n' > "$AUTH_FLAG"
chmod 666 "$AUTH_FLAG"
run_watchcat 0
[ ! -s "$CLIENT_LOG" ] || {
	echo "watchdog trusted a group/other-writable authentication marker" >&2; exit 1;
}


# Failed client restarts must be returned to the caller, not hidden by go_exit().
reset_watchcat_case
WATCHCAT_ENABLED=1
SCUTCLIENT_ENABLED=1
PING_STATUS=1
CLIENT_RESTART_STATUS=76
export WATCHCAT_ENABLED SCUTCLIENT_ENABLED PING_STATUS CLIENT_RESTART_STATUS
run_watchcat 76
[ "$(cat "$CLIENT_LOG")" = "restart" ] && [ ! -e "$PIDFILE" ] &&
  grep -F "SCUTClient restart command failed (status=76)" "$LOG_LOG" >/dev/null || {
	echo "failed SCUTClient restart was hidden or watchdog ownership was retained" >&2; exit 1;
}

# The pre-06:00 forced re-auth path must preserve the same failure status.
reset_watchcat_case
WATCHCAT_ENABLED=1
SCUTCLIENT_ENABLED=1
WATCHCAT_FLAG_ENABLED=1
WATCHCAT_HOUR=04
printf '1\n' > "$AUTH_FLAG"
chmod 600 "$AUTH_FLAG"
CLIENT_RESTART_STATUS=76
export WATCHCAT_ENABLED SCUTCLIENT_ENABLED WATCHCAT_FLAG_ENABLED WATCHCAT_HOUR CLIENT_RESTART_STATUS
run_watchcat 76
[ "$(cat "$CLIENT_LOG")" = "restart nolog" ] && [ ! -e "$PIDFILE" ] || {
	echo "failed forced SCUTClient re-auth was hidden or watchdog ownership was retained" >&2; exit 1;
}

# Legacy pre-2019 clock fallback also uses the checked restart wrapper.
# A failed restart here must be surfaced exactly like modern re-auth paths.
reset_watchcat_case
WATCHCAT_ENABLED=1
SCUTCLIENT_ENABLED=1
WATCHCAT_HOUR=04
WATCHCAT_YEAR=2018
PING_STATUS=1
CLIENT_RESTART_STATUS=76
export WATCHCAT_ENABLED SCUTCLIENT_ENABLED WATCHCAT_HOUR WATCHCAT_YEAR PING_STATUS CLIENT_RESTART_STATUS
run_watchcat 76
[ "$(cat "$CLIENT_LOG")" = "restart nolog" ] && [ ! -e "$PIDFILE" ] || {
	echo "failed pre-2019 SCUTClient re-auth was hidden or watchdog ownership was retained" >&2; exit 1;
}

echo "SCUT watchdog PID identity, serialized stale-PID reclaim, and checked NVRAM/link-state policy regression: PASS"
