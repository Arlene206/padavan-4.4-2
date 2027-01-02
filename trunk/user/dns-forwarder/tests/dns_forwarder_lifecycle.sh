#!/bin/sh
set -eu

script_dir=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
source_script="$script_dir/../dns-forwarder.sh"
tmp=$(mktemp -d "${TMPDIR:-/tmp}/dns-forwarder-lifecycle.XXXXXX")
trap 'rm -rf "$tmp"' 0 HUP INT TERM
export PROCESS_LIFECYCLE_LIB="$script_dir/../../shared/scripts/process_lifecycle.sh"
export PL_PROC_ROOT="$tmp/proc"

mkdir -m 700 "$tmp/lock" "$tmp/bin" "$tmp/proc"
write_fake_stat() {
  fake_pid="$1"
  fake_comm="$2"
  fake_start="$3"
  fake_stat="$PL_PROC_ROOT/$fake_pid/stat"
  mkdir -p "$PL_PROC_ROOT/$fake_pid"
  printf '%s (%s) S' "$fake_pid" "$fake_comm" > "$fake_stat"
  fake_index=0
  while [ "$fake_index" -lt 18 ]; do
    printf ' 0' >> "$fake_stat"
    fake_index=$((fake_index + 1))
  done
  printf ' %s\n' "$fake_start" >> "$fake_stat"
}
# Exercise the exact production procfs reader independently of the larger
# wrapper harness. A numeric but zero field-22 value must remain UNKNOWN.
awk '/^dns_forwarder_read_proc_start_time\(\) \{$/,/^}/ { print }' "$source_script" > "$tmp/proc-start-reader.sh"
[ -s "$tmp/proc-start-reader.sh" ] || {
  echo "FAIL: could not extract DNS Forwarder procfs start_time reader" >&2
  exit 1
}
. "$tmp/proc-start-reader.sh"
write_fake_stat 432 dns-forwarder 0
if dns_forwarder_read_proc_start_time 432; then
  echo "FAIL: DNS Forwarder accepted zero process start_time" >&2
  exit 1
else
  zero_start_status=$?
fi
[ "$zero_start_status" -eq 2 ] || {
  echo "FAIL: zero DNS Forwarder start_time returned $zero_start_status instead of UNKNOWN" >&2
  exit 1
}
rm -rf "$PL_PROC_ROOT/432"
echo "DNS Forwarder zero process start_time fails closed: PASS"

write_fake_stat 1 init 1
: > "$tmp/bin/dns-forwarder"
: > "$tmp/bin/unrelated"
chmod 700 "$tmp/bin/dns-forwarder" "$tmp/bin/unrelated"
export DNS_FORWARDER_BIN="$tmp/bin/dns-forwarder"
export DNS_FORWARDER_UNRELATED_BIN="$tmp/bin/unrelated"
sed -e '2i\
command() { return 127; }' \
  -e "s@/tmp/.dns-forwarder.lifecycle.lock@$tmp/lock/.lock@" \
  -e "s@PROCESS_LIFECYCLE_LIB=\"/usr/lib/process_lifecycle.sh\"@PROCESS_LIFECYCLE_LIB=\"$PROCESS_LIFECYCLE_LIB\"@" \
  -e "s@dns_forwarder_bin=\"/usr/bin/dns-forwarder\"@dns_forwarder_bin=\"$DNS_FORWARDER_BIN\"@" \
  -e 's@kill -TERM "$dns_forwarder_signal_pid"@fake_kill -TERM "$dns_forwarder_signal_pid"@' \
  -e '/dns_forwarder_executable_matches() {/a\
  if [ "${FAKE_PID_REUSE_DURING_EXE_CHECK:-0}" = 1 ] && [ "$1" = "$PL_PROC_ROOT/123/exe" ]; then\
    printf "%s (dns-forwarder) S" 123 > "$PL_PROC_ROOT/123/stat"\
    fake_index=0\
    while [ "$fake_index" -lt 18 ]; do\
      printf " 0" >> "$PL_PROC_ROOT/123/stat"\
      fake_index=$((fake_index + 1))\
    done\
    printf " 2000\n" >> "$PL_PROC_ROOT/123/stat"\
  fi' \
  -e '/dns_forwarder_executable_matches() {/a\
  if [ "${FAKE_FULL_SCAN_PID_REUSE:-0}" = 1 ] && [ "$1" = "$PL_PROC_ROOT/456/exe" ]; then\
    printf "%s (dns-forwarder) S" 123 > "$PL_PROC_ROOT/123/stat"\
    fake_index=0\
    while [ "$fake_index" -lt 18 ]; do\
      printf " 0" >> "$PL_PROC_ROOT/123/stat"\
      fake_index=$((fake_index + 1))\
    done\
    printf " 2000\\n" >> "$PL_PROC_ROOT/123/stat"\
  fi' \
  -e '/dns_forwarder_executable_matches() {/a\
  if [ "${FAKE_FULL_SCAN_UNRELATED_REUSE:-0}" = 1 ] && [ "$1" = "$PL_PROC_ROOT/456/exe" ]; then\
    ln -sfn "$DNS_FORWARDER_UNRELATED_BIN" "$PL_PROC_ROOT/123/exe"\
  fi' \
  -e '/dns_forwarder_signal_start="$2"/a\
  if [ "${FAKE_PID_REUSE_BEFORE_SIGNAL:-0}" = 1 ] && [ "$dns_forwarder_signal_pid" = 123 ]; then\
    printf "%s (dns-forwarder) S" "$dns_forwarder_signal_pid" > "$PL_PROC_ROOT/$dns_forwarder_signal_pid/stat"\
    fake_index=0\
    while [ "$fake_index" -lt 18 ]; do\
      printf " 0" >> "$PL_PROC_ROOT/$dns_forwarder_signal_pid/stat"\
      fake_index=$((fake_index + 1))\
    done\
    printf " 2000\\n" >> "$PL_PROC_ROOT/$dns_forwarder_signal_pid/stat"\
  fi' \
  "$source_script" > "$tmp/dns-forwarder.sh"
chmod 700 "$tmp/dns-forwarder.sh"

# Expose the production procfs scanner through a test-only entry point.
if ! awk '
  { lines[NR] = $0; if ($0 ~ /^case "\$1" in$/) insertion = NR }
  END {
    if (!insertion) exit 1
    for (i = 1; i <= NR; i++) {
      if (i == insertion) {
        print "if [ \"${1:-}\" = \"full-scan-race-test\" ]; then"
        print "  if dns_forwarder_scan_executable_pids; then exit 47; else scan_status=$?; fi"
        print "  [ \"$scan_status\" -eq 2 ] || exit 48"
        print "  [ -z \"$DNS_FORWARDER_SCAN_TOKENS\" ] || exit 49"
        print "  grep -F \" 2000\" \"$PL_PROC_ROOT/123/stat\" >/dev/null || exit 50"
        print "  exit 0"
        print "fi"
        print "if [ \"${1:-}\" = \"full-scan-unrelated-reuse-test\" ]; then"
        print "  dns_forwarder_scan_executable_pids || exit 51"
        print "  [ \"$DNS_FORWARDER_SCAN_TOKENS\" = \"456:1200\" ] || exit 52"
        print "  [ \"$PL_PROC_ROOT/123/exe\" -ef \"$DNS_FORWARDER_UNRELATED_BIN\" ] || exit 53"
        print "  exit 0"
        print "fi"
        print "if [ \"${1:-}\" = \"pidof-postscan-race-test\" ]; then"
        print "  if dns_forwarder_process_state; then exit 54; else state_status=$?; fi"
        print "  [ \"$state_status\" -eq 2 ] || exit 55"
        print "  [ -z \"$dns_forwarder_snapshot\" ] || exit 56"
        print "  exit 0"
        print "fi"
        print "if [ \"${1:-}\" = \"pidof-early-unknown-snapshot-test\" ]; then"
        print "  if dns_forwarder_process_state; then exit 57; else state_status=$?; fi"
        print "  [ \"$state_status\" -eq 2 ] || exit 58"
        print "  [ -z \"$dns_forwarder_snapshot\" ] || exit 59"
        print "  exit 0"
        print "fi"
        print "if [ \"${1:-}\" = \"glob-state-test\" ]; then"
        print "  set -f"
        print "  dns_forwarder_scan_executable_pids || exit 2"
        print "  case \"$-\" in *f*) exit 0 ;; *) exit 47 ;; esac"
        print "fi"
      }
      print lines[i]
    }
  }
' "$tmp/dns-forwarder.sh" > "$tmp/dns-forwarder-glob-test.sh"; then
  echo "FAIL: could not prepare procfs glob-state test entry point" >&2
  exit 1
fi
chmod 700 "$tmp/dns-forwarder-glob-test.sh"

cat > "$tmp/bin/nvram" <<'STUB'
#!/bin/sh
[ "$1" = get_snapshot_checked ] && [ "$2" = -- ] && [ "$#" -eq 6 ] || exit 2
[ "$3" = dns_forwarder_enable ] &&
[ "$4" = dns_forwarder_bind ] &&
[ "$5" = dns_forwarder_port ] &&
[ "$6" = dns_forwarder_server ] || exit 2
printf '%s\n' "$*" >> "$FAKE_NVRAM_CALL_LOG"
printf '%s\n' "$3" "$4" "$5" "$6" >> "$FAKE_NVRAM_LOG"
for requested_key in "$3" "$4" "$5" "$6"; do
  [ "${FAKE_NVRAM_FAIL_KEY:-}" != "$requested_key" ] ||
    exit "${FAKE_NVRAM_FAIL_STATUS:-73}"
done
if [ "${FAKE_NVRAM_BAD_SNAPSHOT:-0}" = 1 ]; then
  printf '%s\n' '%%%:invalid'
  exit 0
fi
encode_snapshot_field() {
  if [ -z "$1" ]; then
    printf '%s' '-'
  else
    printf '%s' "$1" | base64 | tr -d '\n'
  fi
}
printf '%s:%s:%s:%s\n' \
  "$(encode_snapshot_field "${FAKE_ENABLED-1}")" \
  "$(encode_snapshot_field "${FAKE_BIND-127.0.0.1}")" \
  "$(encode_snapshot_field "${FAKE_PORT-5353}")" \
  "$(encode_snapshot_field "${FAKE_SERVER-8.8.8.8}")"
STUB
cat > "$tmp/bin/pidof" <<'STUB'
#!/bin/sh
[ "$1" = dns-forwarder ] || exit 2
if [ "${FAKE_PIDOF_POSTSCAN_REUSE:-0}" = 1 ]; then
  if [ ! -e "$FAKE_PIDOF_CALLS_FILE" ]; then
    printf '%s\n' 1 > "$FAKE_PIDOF_CALLS_FILE"
    printf '%s\n' 789
    exit 0
  fi
  printf '%s\n' 2 > "$FAKE_PIDOF_CALLS_FILE"
  printf '%s (replacement-worker) S' 789 > "$PL_PROC_ROOT/789/stat"
  fake_index=0
  while [ "$fake_index" -lt 18 ]; do
    printf ' 0' >> "$PL_PROC_ROOT/789/stat"
    fake_index=$((fake_index + 1))
  done
  printf ' 2000\n' >> "$PL_PROC_ROOT/789/stat"
  ln -sfn "$DNS_FORWARDER_UNRELATED_BIN" "$PL_PROC_ROOT/789/exe"
  exit 1
fi
if [ "${FAKE_PIDOF_OVERRIDE:-0}" = 1 ]; then
  [ -z "${FAKE_PIDOF_OUTPUT:-}" ] || printf '%s\n' "$FAKE_PIDOF_OUTPUT"
  exit "${FAKE_PIDOF_STATUS:-0}"
fi
if [ "${FAKE_PIDOF_PARTIAL:-0}" = 1 ]; then
  [ -s "$FAKE_RUNNING_FILE" ] || exit 1
  printf '%s\n' 123
  exit 0
fi
[ -s "$FAKE_RUNNING_FILE" ] || exit 1
for fake_pid in $(cat "$FAKE_RUNNING_FILE"); do
  case "$fake_pid" in ''|0*|*[!0-9]*) exit 2 ;; esac
  fake_proc_dir="$PL_PROC_ROOT/$fake_pid"
  if [ ! -e "$fake_proc_dir/stat" ]; then
    mkdir -p "$fake_proc_dir"
    printf '%s (dns-forwarder) S' "$fake_pid" > "$fake_proc_dir/stat"
    fake_index=0
    while [ "$fake_index" -lt 18 ]; do
      printf ' 0' >> "$fake_proc_dir/stat"
      fake_index=$((fake_index + 1))
    done
    printf ' %s\n' "${FAKE_START_TIME:-1000}" >> "$fake_proc_dir/stat"
    ln -s "$DNS_FORWARDER_BIN" "$fake_proc_dir/exe"
  fi
done
cat "$FAKE_RUNNING_FILE"
STUB
cat > "$tmp/bin/killall" <<'STUB'
#!/bin/sh
printf '%s\n' "$*" >> "$FAKE_STOP_LOG"
exit 0
STUB
cat > "$tmp/bin/start-stop-daemon" <<'STUB'
#!/bin/sh
printf '%s\n' "$*" >> "$FAKE_LAUNCH_LOG"
( : >&9 ) 2>/dev/null && exit 97
[ "${FAKE_START_FAIL:-0}" = 0 ] || exit 23
[ "${FAKE_START_NO_PID:-0}" = 1 ] || printf '%s\n' 123 > "$FAKE_RUNNING_FILE"
exit 0
STUB
cat > "$tmp/bin/fake_kill" <<'STUB'
#!/bin/sh
printf '%s %s\n' "$1" "$2" >> "$FAKE_SIGNAL_LOG"
[ "${FAKE_KILL_FAIL:-0}" = 0 ] || exit 1
if [ "${FAKE_KILL_KEEP:-0}" != 1 ]; then
  awk -v target="$2" '{ out=""; for (i = 1; i <= NF; i++) if ($i != target) out = out (out ? " " : "") $i; if (out != "") print out }' "$FAKE_RUNNING_FILE" > "$FAKE_RUNNING_FILE.tmp"
  if [ -s "$FAKE_RUNNING_FILE.tmp" ]; then
    mv "$FAKE_RUNNING_FILE.tmp" "$FAKE_RUNNING_FILE"
  else
    rm -f "$FAKE_RUNNING_FILE.tmp" "$FAKE_RUNNING_FILE"
  fi
  rm -rf "$PL_PROC_ROOT/$2"
fi
exit 0
STUB
cat > "$tmp/bin/sleep" <<'STUB'
#!/bin/sh
if [ "${FAKE_ROLLBACK_UNKNOWN_ONCE:-0}" = 1 ] &&
   [ -e "${FAKE_ROLLBACK_GRACE_ACTIVE_FILE:-/nonexistent}" ]; then
  if [ -e "$FAKE_ROLLBACK_WAIT_COUNT_FILE" ]; then
    rollback_wait_count=$(cat "$FAKE_ROLLBACK_WAIT_COUNT_FILE")
  else
    rollback_wait_count=0
  fi
  rollback_wait_count=$((rollback_wait_count + 1))
  printf '%s\n' "$rollback_wait_count" > "$FAKE_ROLLBACK_WAIT_COUNT_FILE"
  if [ "$rollback_wait_count" -ge 2 ]; then
    rm -rf "$PL_PROC_ROOT/456"
  fi
fi
exit 0
STUB
cat > "$tmp/bin/logger" <<'STUB'
#!/bin/sh
printf '%s\n' "$*" >> "$FAKE_LOG_FILE"
case "$*" in
  *"launcher returned success but no daemon appeared"*)
    if [ "${FAKE_START_LATE_PID:-0}" = 1 ]; then
      printf '%s\n' 123 > "$FAKE_RUNNING_FILE"
      mkdir -p "$PL_PROC_ROOT/123"
      printf '%s (dns-forwarder) S' 123 > "$PL_PROC_ROOT/123/stat"
      fake_index=0
      while [ "$fake_index" -lt 18 ]; do
        printf ' 0' >> "$PL_PROC_ROOT/123/stat"
        fake_index=$((fake_index + 1))
      done
      printf ' 1400\n' >> "$PL_PROC_ROOT/123/stat"
      ln -s "$DNS_FORWARDER_BIN" "$PL_PROC_ROOT/123/exe"
    fi
    ;;
  *"startup rollback initial stop completed"*)
    : > "$FAKE_ROLLBACK_GRACE_ACTIVE_FILE"
    if [ "${FAKE_ROLLBACK_LATE_PID:-0}" = 1 ]; then
      printf '%s\n' 123 > "$FAKE_RUNNING_FILE"
      mkdir -p "$PL_PROC_ROOT/123"
      printf '%s (dns-forwarder) S' 123 > "$PL_PROC_ROOT/123/stat"
      fake_index=0
      while [ "$fake_index" -lt 18 ]; do
        printf ' 0' >> "$PL_PROC_ROOT/123/stat"
        fake_index=$((fake_index + 1))
      done
      printf ' 1500\n' >> "$PL_PROC_ROOT/123/stat"
      ln -s "$DNS_FORWARDER_BIN" "$PL_PROC_ROOT/123/exe"
    elif [ "${FAKE_ROLLBACK_UNKNOWN_ONCE:-0}" = 1 ]; then
      mkdir -p "$PL_PROC_ROOT/456"
      printf 'malformed proc stat\n' > "$PL_PROC_ROOT/456/stat"
    fi
    ;;
esac
exit 0
STUB
chmod 700 "$tmp/bin/"*

export FAKE_RUNNING_FILE="$tmp/running"
export FAKE_NVRAM_LOG="$tmp/nvram.log"
export FAKE_NVRAM_CALL_LOG="$tmp/nvram-calls.log"
export FAKE_LAUNCH_LOG="$tmp/launch.log"
export FAKE_STOP_LOG="$tmp/stop.log"
export FAKE_SIGNAL_LOG="$tmp/signal.log"
export FAKE_PIDOF_CALLS_FILE="$tmp/pidof-calls"
export FAKE_LOG_FILE="$tmp/logger.log"
export FAKE_ROLLBACK_GRACE_ACTIVE_FILE="$tmp/rollback-grace-active"
export FAKE_ROLLBACK_WAIT_COUNT_FILE="$tmp/rollback-grace-waits"
: > "$FAKE_STOP_LOG"
: > "$FAKE_SIGNAL_LOG"
: > "$FAKE_LOG_FILE"
: > "$FAKE_NVRAM_CALL_LOG"
export FAKE_ENABLED=1 FAKE_KILL_FAIL=0 FAKE_KILL_KEEP=0
export FAKE_START_FAIL=0 FAKE_START_NO_PID=0
PATH="$tmp/bin:/usr/bin:/bin"
export PATH
: > "$FAKE_LAUNCH_LOG"

# The real launcher works with ash's optional command builtin unavailable.
# Its flock and pidof dependencies are called directly as external applets.
sed '2a\
flock() { return 127; }' "$tmp/dns-forwarder.sh" > "$tmp/dns-forwarder-no-flock.sh"
chmod 700 "$tmp/dns-forwarder-no-flock.sh"
if "$tmp/dns-forwarder-no-flock.sh" start >/dev/null 2>&1; then
  echo "DNS Forwarder accepted a missing flock applet" >&2
  exit 1
else
  missing_flock_status=$?
fi
[ "$missing_flock_status" -eq 127 ] || {
  echo "missing flock status changed to $missing_flock_status" >&2
  exit 1
}

run_status() {
  expected="$1"
  shift
  if "$tmp/dns-forwarder.sh" "$@" >/dev/null 2>&1; then
    actual=0
  else
    actual=$?
  fi
  [ "$actual" -eq "$expected" ] || {
    echo "expected status $expected, got $actual for $*" >&2
    echo "DNS Forwarder fake NVRAM invocation log:" >&2
    cat "$FAKE_NVRAM_CALL_LOG" >&2 || :
    echo "DNS Forwarder fake NVRAM requested keys:" >&2
    cat "$FAKE_NVRAM_LOG" >&2 || :
    echo "DNS Forwarder fake logger output:" >&2
    cat "$FAKE_LOG_FILE" >&2 || :
    exit 1
  }
}
launch_count() {
  wc -l < "$FAKE_LAUNCH_LOG" | tr -d ' '
}

# Initial start creates one process; repeated start must be idempotent.
run_status 0 start
[ -s "$FAKE_RUNNING_FILE" ]
[ "$(launch_count)" = 1 ]
grep -F "$DNS_FORWARDER_BIN" "$FAKE_LAUNCH_LOG" >/dev/null
run_status 0 start
[ "$(launch_count)" = 1 ]

# An incomplete or inconsistent pidof snapshot is UNKNOWN, not ABSENT.
printf '%s\n' 123 > "$FAKE_RUNNING_FILE"
FAKE_PIDOF_OVERRIDE=1 FAKE_PIDOF_STATUS=2 FAKE_PIDOF_OUTPUT=
export FAKE_PIDOF_OVERRIDE FAKE_PIDOF_STATUS FAKE_PIDOF_OUTPUT
launches_before=$(launch_count)
stops_before=$(wc -l < "$FAKE_STOP_LOG" | tr -d ' ')
run_status 2 start
run_status 2 stop
[ "$(launch_count)" = "$launches_before" ]
[ "$(wc -l < "$FAKE_STOP_LOG" | tr -d ' ')" = "$stops_before" ]
[ -s "$FAKE_RUNNING_FILE" ]

# pidof status 1 with empty output can hide a daemon when procfs is incomplete.
mkdir -p "$tmp/proc/4242"
printf '%s\n' '4242 (dns-forwarder) S 0 0 0' > "$tmp/proc/4242/stat"
FAKE_PIDOF_STATUS=1 FAKE_PIDOF_OUTPUT=
export FAKE_PIDOF_STATUS FAKE_PIDOF_OUTPUT
run_status 2 start
run_status 2 stop
[ "$(launch_count)" = "$launches_before" ]
[ "$(wc -l < "$FAKE_STOP_LOG" | tr -d ' ')" = "$stops_before" ]
rm -rf "$tmp/proc/4242"
PL_PROC_ROOT="$tmp/missing-proc"
export PL_PROC_ROOT
run_status 2 start
run_status 2 stop
[ "$(launch_count)" = "$launches_before" ]
[ "$(wc -l < "$FAKE_STOP_LOG" | tr -d ' ')" = "$stops_before" ]
PL_PROC_ROOT="$tmp/proc"
export PL_PROC_ROOT

FAKE_PIDOF_STATUS=0 FAKE_PIDOF_OUTPUT=
export FAKE_PIDOF_STATUS FAKE_PIDOF_OUTPUT
run_status 2 start
run_status 2 stop
FAKE_PIDOF_STATUS=1 FAKE_PIDOF_OUTPUT=123
export FAKE_PIDOF_STATUS FAKE_PIDOF_OUTPUT
run_status 2 start
run_status 2 stop
unset FAKE_PIDOF_OVERRIDE FAKE_PIDOF_STATUS FAKE_PIDOF_OUTPUT
rm -f "$FAKE_RUNNING_FILE"
rm -rf "$PL_PROC_ROOT/123"

# A pidof candidate can be recycled after the procfs scan but before
# the independent comm inventory completes. Never publish its stale identity.
rm -rf "$PL_PROC_ROOT/789"
write_fake_stat 789 dns-forwarder 1500
ln -s "$DNS_FORWARDER_BIN" "$PL_PROC_ROOT/789/exe"
rm -f "$FAKE_PIDOF_CALLS_FILE"
FAKE_PIDOF_POSTSCAN_REUSE=1
export FAKE_PIDOF_POSTSCAN_REUSE
if "$tmp/dns-forwarder-glob-test.sh" pidof-postscan-race-test >/dev/null 2>&1; then
  :
else
  pidof_postscan_status=$?
  echo "FAIL: DNS Forwarder pidof snapshot post-scan generation revalidation (status=$pidof_postscan_status)" >&2
  exit 1
fi
[ "$(cat "$FAKE_PIDOF_CALLS_FILE")" = 2 ]
grep -F ' 2000' "$PL_PROC_ROOT/789/stat" >/dev/null
unset FAKE_PIDOF_POSTSCAN_REUSE
rm -f "$FAKE_PIDOF_CALLS_FILE"
rm -rf "$PL_PROC_ROOT/789"
echo "DNS Forwarder pidof snapshot post-scan generation revalidation: PASS"

# A valid first pidof candidate must not leak into the public snapshot when a
# later live candidate has an executable identity that cannot be trusted.
printf '%s\n' "123 456" > "$FAKE_RUNNING_FILE"
rm -rf "$PL_PROC_ROOT/123" "$PL_PROC_ROOT/456"
write_fake_stat 123 dns-forwarder 1100
write_fake_stat 456 dns-forwarder 1300
ln -s "$DNS_FORWARDER_BIN" "$PL_PROC_ROOT/123/exe"
ln -s "$DNS_FORWARDER_UNRELATED_BIN" "$PL_PROC_ROOT/456/exe"
FAKE_PIDOF_OVERRIDE=1
FAKE_PIDOF_STATUS=0
FAKE_PIDOF_OUTPUT="123 456"
export FAKE_PIDOF_OVERRIDE FAKE_PIDOF_STATUS FAKE_PIDOF_OUTPUT
if "$tmp/dns-forwarder-glob-test.sh" pidof-early-unknown-snapshot-test >/dev/null 2>&1; then
  :
else
  early_unknown_status=$?
  echo "FAIL: DNS Forwarder UNKNOWN leaked a partial pidof snapshot (status=$early_unknown_status)" >&2
  exit 1
fi
unset FAKE_PIDOF_OVERRIDE FAKE_PIDOF_STATUS FAKE_PIDOF_OUTPUT
rm -f "$FAKE_RUNNING_FILE"
rm -rf "$PL_PROC_ROOT/123" "$PL_PROC_ROOT/456"
echo "DNS Forwarder UNKNOWN never publishes a partial pidof snapshot: PASS"

# Stop is idempotent and waits until the process is actually gone.
run_status 0 stop
[ ! -e "$FAKE_RUNNING_FILE" ]
run_status 0 stop

# Stop sends SIGTERM to every PID in its validated snapshot, not a new
# process-name-wide search which could catch an unrelated replacement daemon.
printf '%s\n' '123 456' > "$FAKE_RUNNING_FILE"
: > "$FAKE_SIGNAL_LOG"
: > "$FAKE_STOP_LOG"
FAKE_KILL_FAIL=0 FAKE_KILL_KEEP=0
export FAKE_KILL_FAIL FAKE_KILL_KEEP
run_status 0 stop
[ "$(wc -l < "$FAKE_SIGNAL_LOG" | tr -d ' ')" = 2 ]
[ "$(sed -n '1p' "$FAKE_SIGNAL_LOG")" = '-TERM 123' ]
[ "$(sed -n '2p' "$FAKE_SIGNAL_LOG")" = '-TERM 456' ]
[ ! -s "$FAKE_STOP_LOG" ]
[ ! -e "$FAKE_RUNNING_FILE" ]

# pidof only indexes comm. Stop must also find a second process with the same
# hidden same executable after that process changes its comm name.
printf '%s\n' "123 456" > "$FAKE_RUNNING_FILE"
rm -rf "$PL_PROC_ROOT/123" "$PL_PROC_ROOT/456"
write_fake_stat 123 dns-forwarder 1100
write_fake_stat 456 renamed-worker 1200
ln -s "$DNS_FORWARDER_BIN" "$PL_PROC_ROOT/123/exe"
ln -s "$DNS_FORWARDER_BIN" "$PL_PROC_ROOT/456/exe"

# PID 123 is accepted first, then recycled while later PID 456 is inspected.
# The completed scan must reject its original generation and publish no prefix.
if FAKE_FULL_SCAN_PID_REUSE=1 "$tmp/dns-forwarder-glob-test.sh" full-scan-race-test >/dev/null 2>&1; then
  :
else
  full_scan_race_status=$?
  echo "FAIL: DNS Forwarder full-scan PID generation revalidation (status=$full_scan_race_status)" >&2
  exit 1
fi
write_fake_stat 123 dns-forwarder 1100
echo "DNS Forwarder full procfs scan revalidates original PID generations: PASS"

# A later candidate can cause an earlier same-generation PID to exec an
# unrelated image. Drop only that verified non-daemon; retain PID 456.
write_fake_stat 123 dns-forwarder 1100
write_fake_stat 456 renamed-worker 1200
ln -sfn "$DNS_FORWARDER_BIN" "$PL_PROC_ROOT/123/exe"
ln -sfn "$DNS_FORWARDER_BIN" "$PL_PROC_ROOT/456/exe"
if FAKE_FULL_SCAN_UNRELATED_REUSE=1 "$tmp/dns-forwarder-glob-test.sh" full-scan-unrelated-reuse-test >/dev/null 2>&1; then
  :
else
  unrelated_reuse_status=$?
  echo "FAIL: DNS Forwarder late unrelated-executable reuse (status=$unrelated_reuse_status)" >&2
  exit 1
fi
[ "$PL_PROC_ROOT/123/exe" -ef "$tmp/bin/unrelated" ]
ln -sfn "$DNS_FORWARDER_BIN" "$PL_PROC_ROOT/123/exe"
echo "DNS Forwarder late unrelated executable is skipped without losing remaining verified daemon: PASS"

# The procfs scan temporarily enables globbing to enumerate numeric PIDs.
# It must restore set -f when its caller entered with pathname expansion off.
if "$tmp/dns-forwarder-glob-test.sh" glob-state-test >/dev/null 2>&1; then
  :
else
  glob_test_status=$?
  echo "FAIL: procfs scanner did not preserve the caller set -f option (status=$glob_test_status)" >&2
  exit 1
fi

FAKE_PIDOF_PARTIAL=1
export FAKE_PIDOF_PARTIAL
: > "$FAKE_SIGNAL_LOG"
run_status 0 stop
[ "$(wc -l < "$FAKE_SIGNAL_LOG" | tr -d ' ')" = 2 ]
[ "$(sed -n '1p' "$FAKE_SIGNAL_LOG")" = '-TERM 123' ]
[ "$(sed -n '2p' "$FAKE_SIGNAL_LOG")" = '-TERM 456' ]
[ ! -e "$FAKE_RUNNING_FILE" ]
[ ! -d "$PL_PROC_ROOT/123" ] && [ ! -d "$PL_PROC_ROOT/456" ]
unset FAKE_PIDOF_PARTIAL

# A partial successful pidof result must not conceal a same-name process with
# an untrusted executable. It blocks both start and stop without a signal.
printf '%s\n' "123 456" > "$FAKE_RUNNING_FILE"
rm -rf "$PL_PROC_ROOT/123" "$PL_PROC_ROOT/456"
write_fake_stat 123 dns-forwarder 1100
write_fake_stat 456 dns-forwarder 1300
ln -s "$DNS_FORWARDER_BIN" "$PL_PROC_ROOT/123/exe"
ln -s "$tmp/bin/unrelated" "$PL_PROC_ROOT/456/exe"
FAKE_PIDOF_PARTIAL=1
export FAKE_PIDOF_PARTIAL
: > "$FAKE_SIGNAL_LOG"
run_status 2 start
run_status 2 stop
[ ! -s "$FAKE_SIGNAL_LOG" ]
[ "$(cat "$FAKE_RUNNING_FILE")" = "123 456" ]
unset FAKE_PIDOF_PARTIAL
rm -f "$FAKE_RUNNING_FILE"
rm -rf "$PL_PROC_ROOT/123" "$PL_PROC_ROOT/456"

# A failed signal must abort restart rather than launching a second daemon.
printf '%s\n' 123 > "$FAKE_RUNNING_FILE"
FAKE_KILL_FAIL=1
export FAKE_KILL_FAIL
run_status 1 restart
[ -s "$FAKE_RUNNING_FILE" ]
[ "$(launch_count)" = 1 ]

# Restart must preserve the UNKNOWN result from its stop precondition.
# A backend/process inventory error is distinct from a confirmed stop timeout.
: > "$FAKE_SIGNAL_LOG"
FAKE_PIDOF_OVERRIDE=1 FAKE_PIDOF_STATUS=2 FAKE_PIDOF_OUTPUT=
export FAKE_PIDOF_OVERRIDE FAKE_PIDOF_STATUS FAKE_PIDOF_OUTPUT
launches_before=$(launch_count)
run_status 2 restart
[ -s "$FAKE_RUNNING_FILE" ]
[ ! -s "$FAKE_SIGNAL_LOG" ]
[ "$(launch_count)" = "$launches_before" ]
unset FAKE_PIDOF_OVERRIDE FAKE_PIDOF_STATUS FAKE_PIDOF_OUTPUT
# Keep the original live fixture for the following timeout/rollback cases.

# A successful signal is not enough if the daemon survives the stop wait.
FAKE_KILL_FAIL=0 FAKE_KILL_KEEP=1
export FAKE_KILL_FAIL FAKE_KILL_KEEP
run_status 1 restart
[ -s "$FAKE_RUNNING_FILE" ]
[ "$(launch_count)" = 1 ]

# A completed stop allows exactly one replacement under the same lock.
# All four settings are captured by one transaction and passed as one tuple.
FAKE_KILL_KEEP=0
FAKE_BIND=192.0.2.10
FAKE_PORT=5354
FAKE_SERVER=1.1.1.1
export FAKE_KILL_KEEP FAKE_BIND FAKE_PORT FAKE_SERVER
: > "$FAKE_NVRAM_LOG"
: > "$FAKE_NVRAM_CALL_LOG"
run_status 0 restart
[ -s "$FAKE_RUNNING_FILE" ]
[ "$(launch_count)" = 2 ]
[ "$(cat "$FAKE_NVRAM_CALL_LOG")" = "get_snapshot_checked -- dns_forwarder_enable dns_forwarder_bind dns_forwarder_port dns_forwarder_server" ] || {
  echo "successful restart did not use exactly one complete NVRAM snapshot transaction" >&2
  exit 1
}
grep -F -- "-b 192.0.2.10 -p 5354 -s 1.1.1.1" "$FAKE_LAUNCH_LOG" >/dev/null || {
  echo "restart mixed launch arguments instead of using one captured configuration tuple" >&2
  exit 1
}
unset FAKE_BIND FAKE_PORT FAKE_SERVER
for key in dns_forwarder_enable dns_forwarder_bind dns_forwarder_port dns_forwarder_server; do
  [ "$(grep -Fxc "$key" "$FAKE_NVRAM_LOG" || :)" = 1 ] || {
    echo "successful restart did not reuse one checked snapshot for $key" >&2
    exit 1
  }
done

# Disabled restart stops the old process but does not start a new one.
printf '%s\n' 123 > "$FAKE_RUNNING_FILE"
FAKE_ENABLED=0
export FAKE_ENABLED
run_status 0 restart
[ ! -e "$FAKE_RUNNING_FILE" ]
[ "$(launch_count)" = 2 ]

# Restore the enabled state after the preceding disabled-restart scenario.
FAKE_ENABLED=1
export FAKE_ENABLED

# An empty legacy selector remains disabled; malformed non-empty values
# must be reported as invalid instead of silently disabling the service.
FAKE_ENABLED=
export FAKE_ENABLED
launches_before=$(launch_count)
run_status 0 start
[ "$(launch_count)" = "$launches_before" ]

for invalid_enable in 2 invalid; do
  FAKE_ENABLED="$invalid_enable"
  export FAKE_ENABLED
  run_status 22 start
  [ "$(launch_count)" = "$launches_before" ] || {
    echo "invalid enable selector launched DNS Forwarder: $invalid_enable" >&2
    exit 1
  }
done

# restart must validate the selector before stopping a healthy daemon.
printf '%s\n' 123 > "$FAKE_RUNNING_FILE"
: > "$FAKE_SIGNAL_LOG"
FAKE_ENABLED=2
export FAKE_ENABLED
run_status 22 restart
[ -s "$FAKE_RUNNING_FILE" ]
[ ! -s "$FAKE_SIGNAL_LOG" ]
[ "$(launch_count)" = "$launches_before" ]
run_status 0 stop
[ ! -e "$FAKE_RUNNING_FILE" ]
FAKE_ENABLED=1
export FAKE_ENABLED

# Malformed or truncated snapshot output must fail closed before stop.
printf '%s\n' 123 > "$FAKE_RUNNING_FILE"
write_fake_stat 123 dns-forwarder 1550
ln -s "$DNS_FORWARDER_BIN" "$PL_PROC_ROOT/123/exe"
: > "$FAKE_SIGNAL_LOG"
FAKE_NVRAM_BAD_SNAPSHOT=1
export FAKE_NVRAM_BAD_SNAPSHOT
run_status 22 restart
[ -s "$FAKE_RUNNING_FILE" ] || {
  echo "malformed startup snapshot stopped the active daemon" >&2
  exit 1
}
[ ! -s "$FAKE_SIGNAL_LOG" ] || {
  echo "malformed startup snapshot signalled the active daemon" >&2
  exit 1
}
unset FAKE_NVRAM_BAD_SNAPSHOT
run_status 0 stop
rm -rf "$PL_PROC_ROOT/123"

# Every startup selector must preserve NVRAM backend errors instead of
# treating an empty read as a missing key (especially the enable flag).
for key in dns_forwarder_enable dns_forwarder_bind dns_forwarder_port dns_forwarder_server; do
  FAKE_NVRAM_FAIL_KEY="$key"
  FAKE_NVRAM_FAIL_STATUS=73
  export FAKE_NVRAM_FAIL_KEY FAKE_NVRAM_FAIL_STATUS
  launches_before=$(launch_count)
  run_status 73 start
  [ "$(launch_count)" = "$launches_before" ] || {
    echo "NVRAM read failure for $key launched a daemon" >&2
    exit 1
  }
done
unset FAKE_NVRAM_FAIL_KEY FAKE_NVRAM_FAIL_STATUS

# Restart must preserve a healthy daemon when any replacement setting is unreadable.
for key in dns_forwarder_enable dns_forwarder_bind dns_forwarder_port dns_forwarder_server; do
  rm -rf "$PL_PROC_ROOT/123"
  write_fake_stat 123 dns-forwarder 1600
  ln -s "$DNS_FORWARDER_BIN" "$PL_PROC_ROOT/123/exe"
  printf '%s\n' 123 > "$FAKE_RUNNING_FILE"
  : > "$FAKE_SIGNAL_LOG"
  : > "$FAKE_NVRAM_LOG"
  launches_before=$(launch_count)
  FAKE_NVRAM_FAIL_KEY="$key"
  FAKE_NVRAM_FAIL_STATUS=73
  export FAKE_NVRAM_FAIL_KEY FAKE_NVRAM_FAIL_STATUS
  run_status 73 restart
  [ "$(cat "$FAKE_RUNNING_FILE")" = 123 ] || {
    echo "restart stopped the active daemon before preflighting $key" >&2
    exit 1
  }
  [ ! -s "$FAKE_SIGNAL_LOG" ] || {
    echo "restart signalled the active daemon before preflighting $key" >&2
    exit 1
  }
  [ "$(launch_count)" = "$launches_before" ] || {
    echo "restart launched a replacement despite failed preflight for $key" >&2
    exit 1
  }
  [ "$(grep -Fxc "$key" "$FAKE_NVRAM_LOG" || :)" = 1 ] || {
    echo "restart did not read $key exactly once before failure" >&2
    exit 1
  }
  unset FAKE_NVRAM_FAIL_KEY FAKE_NVRAM_FAIL_STATUS
  rm -f "$FAKE_RUNNING_FILE"
  rm -rf "$PL_PROC_ROOT/123"
done

# A restart must preserve the old daemon if its replacement executable is unavailable.
rm -rf "$PL_PROC_ROOT/123"
write_fake_stat 123 dns-forwarder 1700
ln -s "$DNS_FORWARDER_BIN" "$PL_PROC_ROOT/123/exe"
printf '%s\n' 123 > "$FAKE_RUNNING_FILE"
: > "$FAKE_SIGNAL_LOG"
: > "$FAKE_NVRAM_LOG"
launches_before=$(launch_count)
chmod 600 "$DNS_FORWARDER_BIN"
run_status 127 restart
chmod 700 "$DNS_FORWARDER_BIN"
[ "$(cat "$FAKE_RUNNING_FILE")" = 123 ] || {
  echo "restart stopped the active daemon before checking its replacement executable" >&2
  exit 1
}
[ ! -s "$FAKE_SIGNAL_LOG" ] || {
  echo "restart signalled the active daemon although its replacement executable was unavailable" >&2
  exit 1
}
[ "$(launch_count)" = "$launches_before" ] || {
  echo "restart launched without an executable replacement image" >&2
  exit 1
}
echo "DNS Forwarder restart preserves active daemon when replacement executable is unavailable: PASS"
rm -f "$FAKE_RUNNING_FILE"
rm -rf "$PL_PROC_ROOT/123"

# Report both launch errors and a launcher which exits zero without a daemon.
FAKE_ENABLED=1 FAKE_START_FAIL=1
export FAKE_ENABLED FAKE_START_FAIL
run_status 23 start
[ ! -e "$FAKE_RUNNING_FILE" ]
FAKE_START_FAIL=0 FAKE_START_NO_PID=1 FAKE_START_LATE_PID=1
export FAKE_START_FAIL FAKE_START_NO_PID FAKE_START_LATE_PID
: > "$FAKE_SIGNAL_LOG"
run_status 1 start
[ ! -e "$FAKE_RUNNING_FILE" ] || {
  echo "late DNS Forwarder child survived failed readiness rollback" >&2
  exit 1
}
[ ! -d "$PL_PROC_ROOT/123" ] || {
  echo "late DNS Forwarder procfs entry survived failed readiness rollback" >&2
  exit 1
}
[ "$(cat "$FAKE_SIGNAL_LOG")" = "-TERM 123" ] || {
  echo "failed readiness rollback did not signal the late child by verified PID: $(cat "$FAKE_SIGNAL_LOG")" >&2
  exit 1
}
FAKE_START_NO_PID=0 FAKE_START_LATE_PID=0
export FAKE_START_NO_PID FAKE_START_LATE_PID



# A daemon may appear only after the initial stop has conclusively observed
# ABSENT. The rollback grace window must catch and signal that late generation.
FAKE_START_NO_PID=1 FAKE_START_LATE_PID=0 FAKE_ROLLBACK_LATE_PID=1
export FAKE_START_NO_PID FAKE_START_LATE_PID FAKE_ROLLBACK_LATE_PID
: > "$FAKE_SIGNAL_LOG"
rm -f "$FAKE_ROLLBACK_GRACE_ACTIVE_FILE"
run_status 1 start
[ ! -e "$FAKE_RUNNING_FILE" ] && [ ! -d "$PL_PROC_ROOT/123" ] || {
  echo "DNS Forwarder rollback grace window left a late child running" >&2
  exit 1
}
[ "$(cat "$FAKE_SIGNAL_LOG")" = "-TERM 123" ] || {
  echo "DNS Forwarder rollback grace window did not stop the late child by identity" >&2
  exit 1
}
grep -F "startup rollback found a late child" "$FAKE_LOG_FILE" >/dev/null || {
  echo "DNS Forwarder rollback did not report the late-child observation" >&2
  exit 1
}
unset FAKE_ROLLBACK_LATE_PID

# An UNKNOWN grace-window sample must remain latched even if later procfs
# scans recover and report ABSENT.
FAKE_ROLLBACK_UNKNOWN_ONCE=1
export FAKE_ROLLBACK_UNKNOWN_ONCE
: > "$FAKE_LOG_FILE"
: > "$FAKE_ROLLBACK_WAIT_COUNT_FILE"
rm -f "$FAKE_ROLLBACK_GRACE_ACTIVE_FILE"
run_status 1 start
[ ! -d "$PL_PROC_ROOT/456" ] || {
  echo "DNS Forwarder UNKNOWN procfs fixture did not recover" >&2
  exit 1
}
grep -F "startup rollback could not confirm daemon absence after grace window" "$FAKE_LOG_FILE" >/dev/null || {
  echo "DNS Forwarder rollback incorrectly cleared an earlier UNKNOWN sample" >&2
  exit 1
}
unset FAKE_ROLLBACK_UNKNOWN_ONCE
FAKE_START_NO_PID=0 FAKE_START_LATE_PID=0
export FAKE_START_NO_PID FAKE_START_LATE_PID
rm -f "$FAKE_ROLLBACK_GRACE_ACTIVE_FILE"

# A same-name process with a different executable is UNKNOWN and must never
# be stopped or treated as an absent daemon eligible for duplicate launch.
printf '%s\n' 789 > "$FAKE_RUNNING_FILE"
mkdir -p "$PL_PROC_ROOT/789"
printf '%s (dns-forwarder) S' 789 > "$PL_PROC_ROOT/789/stat"
fake_index=0
while [ "$fake_index" -lt 18 ]; do
  printf ' 0' >> "$PL_PROC_ROOT/789/stat"
  fake_index=$((fake_index + 1))
done
printf ' 3000\n' >> "$PL_PROC_ROOT/789/stat"
ln -s "$tmp/bin/unrelated" "$PL_PROC_ROOT/789/exe"
: > "$FAKE_SIGNAL_LOG"
launches_before=$(launch_count)
run_status 2 start
run_status 2 stop
[ "$(launch_count)" = "$launches_before" ]
[ ! -s "$FAKE_SIGNAL_LOG" ]
rm -f "$FAKE_RUNNING_FILE"
rm -rf "$PL_PROC_ROOT/789"

# Simulate PID reuse after the stop snapshot but immediately before
# identity revalidation.  The replacement has the same executable and comm,
# but a different kernel start_time; it must never receive the signal.
printf '%s\n' 123 > "$FAKE_RUNNING_FILE"
rm -rf "$PL_PROC_ROOT/123"
: > "$FAKE_SIGNAL_LOG"
FAKE_PID_REUSE_BEFORE_SIGNAL=1
export FAKE_PID_REUSE_BEFORE_SIGNAL
# A live replacement generation is UNKNOWN; stop must refuse to signal it.
run_status 2 stop
[ ! -s "$FAKE_SIGNAL_LOG" ]
[ "$(cat "$FAKE_RUNNING_FILE")" = 123 ]
unset FAKE_PID_REUSE_BEFORE_SIGNAL
rm -f "$FAKE_RUNNING_FILE"
rm -rf "$PL_PROC_ROOT/123"

# Recycle the PID while the executable symlink is being checked. The stat
# sample after -ef must reject the mixed observations before signalling.
printf '%s\n' 123 > "$FAKE_RUNNING_FILE"
rm -rf "$PL_PROC_ROOT/123"
: > "$FAKE_SIGNAL_LOG"
FAKE_PID_REUSE_DURING_EXE_CHECK=1
export FAKE_PID_REUSE_DURING_EXE_CHECK
run_status 2 stop
[ ! -s "$FAKE_SIGNAL_LOG" ]
[ "$(cat "$FAKE_RUNNING_FILE")" = 123 ]
unset FAKE_PID_REUSE_DURING_EXE_CHECK
rm -f "$FAKE_RUNNING_FILE"
rm -rf "$PL_PROC_ROOT/123"

# A competing holder of the stable lock must prevent service changes.
lock_file="$tmp/lock/.lock"
exec 8>>"$lock_file"
flock -n 8
run_status 1 start
exec 8>&-
[ ! -e "$FAKE_RUNNING_FILE" ]

# Reject symlink, multiply-linked and unsafe-directory lock paths.
rm -f "$lock_file"
: > "$tmp/outside"
ln -s "$tmp/outside" "$lock_file"
run_status 1 stop
rm -f "$lock_file"
: > "$lock_file"
chmod 600 "$lock_file"
ln "$lock_file" "$tmp/lock/extra-link"
run_status 1 stop
rm -f "$tmp/lock/extra-link"
chmod 777 "$tmp/lock"
run_status 1 stop
chmod 700 "$tmp/lock"

echo "DNS Forwarder lifecycle locking, stop gating, late-child rollback grace and start postconditions: PASS"
