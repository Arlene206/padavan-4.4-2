#!/bin/sh
set -eu
TEST_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
SCRIPT="$TEST_DIR/../aria.sh"
TMP_DIR=$(mktemp -d "${TMPDIR:-/tmp}/aria2-process-identity.XXXXXX")
trap 'rm -rf "$TMP_DIR"' 0
trap 'exit 1' HUP INT TERM
fail() { echo "Aria2 process-identity regression: FAIL: $*" >&2; exit 1; }
sed '/^[[:space:]]*case "\${1:-}" in/,$d' "$SCRIPT" > "$TMP_DIR/functions.sh"
[ -s "$TMP_DIR/functions.sh" ] || fail "could not extract production lifecycle functions"
if grep -F 'case "${1:-}" in' "$TMP_DIR/functions.sh" >/dev/null; then
    fail "lifecycle argument validation must not be sourced by the regression"
fi
. "$TMP_DIR/functions.sh"
TEST_PROC_ROOT="$TMP_DIR/proc"
TEST_BIN="$TMP_DIR/bin/aria2c"
TEST_SPOOF_BIN="/bin/sleep"
TEST_CONFIG_DIR="$TMP_DIR/storage/config"
TEST_OTHER_CONFIG_DIR="$TMP_DIR/storage/manual-config"
TEST_DOWNLOAD_DIR="$TMP_DIR/storage/downloads"
TEST_OTHER_DOWNLOAD_DIR="$TMP_DIR/storage/manual-downloads"
TEST_MEDIA_ROOT="$TMP_DIR/media"
ARIA_MEDIA_ROOT="$TMP_DIR/media"
DIR_LINK="$TMP_DIR/storage"
SVC_PATH="$TEST_BIN"
ARIA_PROC_ROOT="$TEST_PROC_ROOT"
export DIR_LINK SVC_PATH ARIA_PROC_ROOT TEST_PROC_ROOT TEST_BIN TEST_SPOOF_BIN ARIA_MEDIA_ROOT TEST_OTHER_DOWNLOAD_DIR
mkdir -p "$TEST_PROC_ROOT" "$TMP_DIR/bin" "$TEST_CONFIG_DIR" "$TEST_OTHER_CONFIG_DIR" "$TEST_DOWNLOAD_DIR" "$TEST_OTHER_DOWNLOAD_DIR"
: > "$TEST_BIN"
chmod 755 "$TEST_BIN"
EVENTS="$TMP_DIR/events"
TEST_START_LOG="$TMP_DIR/start.log"
TEST_HEXDUMP_CALLS="$TMP_DIR/hexdump-calls"
: > "$TEST_HEXDUMP_CALLS"
TEST_EXE_REUSE_TRIGGERED="$TMP_DIR/exe-reuse-triggered"
TEST_FULL_SCAN_REUSE_TRIGGERED="$TMP_DIR/full-scan-reuse-triggered"
TEST_FULL_SCAN_NONMATCH_TRIGGERED="$TMP_DIR/full-scan-nonmatch-triggered"
TEST_DOWNLOAD_FD_CHANGE_TRIGGERED="$TMP_DIR/download-fd-change-triggered"
export TEST_EXE_REUSE_TRIGGERED TEST_FULL_SCAN_REUSE_TRIGGERED TEST_FULL_SCAN_NONMATCH_TRIGGERED TEST_DOWNLOAD_FD_CHANGE_TRIGGERED
: > "$EVENTS"; : > "$TEST_START_LOG"
cat > "$TMP_DIR/bin/start-stop-daemon" <<'EOF'
#!/bin/sh
printf '%s\n' launch >> "$TEST_START_LOG"
exit 0
EOF
cat > "$TMP_DIR/bin/stat" <<'EOF'
#!/bin/sh
if [ "${TEST_DOWNLOAD_FD_CHANGE_ON_STAT:-0}" = 1 ] &&
   [ "${4:-}" = "$TEST_PROC_ROOT/123/fd/9" ] &&
   [ ! -e "$TEST_DOWNLOAD_FD_CHANGE_TRIGGERED" ]; then
  : > "$TEST_DOWNLOAD_FD_CHANGE_TRIGGERED"
  /usr/bin/stat "$@"
  test_download_fd_stat_status=$?
  if [ "$test_download_fd_stat_status" -eq 0 ]; then
    if ! rm -f "$TEST_PROC_ROOT/123/fd/9"; then
      exit 1
    fi
    if ! ln -s "$TEST_OTHER_DOWNLOAD_DIR" "$TEST_PROC_ROOT/123/fd/9"; then
      exit 1
    fi
  fi
  exit "$test_download_fd_stat_status"
fi
if [ "${TEST_FULL_SCAN_REUSE_ON_STAT:-0}" = 1 ] &&
   [ "${4:-}" = "$TEST_PROC_ROOT/124/exe" ] &&
   [ ! -e "$TEST_FULL_SCAN_REUSE_TRIGGERED" ]; then
  : > "$TEST_FULL_SCAN_REUSE_TRIGGERED"
  printf '%s (%s) S 1 1 1 0 -1 0 0 0 0 0 0 0 0 0 0 0 1 0 %s\n' \
    123 aria2c 9201 > "$TEST_PROC_ROOT/123/stat"
fi
if [ "${TEST_FULL_SCAN_NONMATCH_ON_STAT:-0}" = 1 ] &&
   [ "${4:-}" = "$TEST_PROC_ROOT/124/exe" ] &&
   [ ! -e "$TEST_FULL_SCAN_NONMATCH_TRIGGERED" ]; then
  : > "$TEST_FULL_SCAN_NONMATCH_TRIGGERED"
  ln -sfn "$TEST_SPOOF_BIN" "$TEST_PROC_ROOT/123/exe"
fi
if [ "${TEST_EXE_REUSE_ON_STAT:-0}" = 1 ] &&
   [ "${4:-}" = "$TEST_PROC_ROOT/123/exe" ] &&
   [ ! -e "$TEST_EXE_REUSE_TRIGGERED" ]; then
  : > "$TEST_EXE_REUSE_TRIGGERED"
  printf '%s (%s) S 1 1 1 0 -1 0 0 0 0 0 0 0 0 0 0 0 1 0 %s\n' \
    123 aria2c 9102 > "$TEST_PROC_ROOT/123/stat"
fi
if [ "${4:-}" = "$TEST_PROC_ROOT/123/exe" ]; then
  case "${TEST_EXE_IDENTITY_MODE:-live}" in
    deleted|other-deleted)
      printf '%s\n' '999999:999999'
      exit 0
      ;;
    changed-after-first)
      test_exe_stat_reads=$(cat "$TEST_EXE_STAT_READS") || exit 1
      test_exe_stat_reads=$((test_exe_stat_reads + 1))
      printf '%s\n' "$test_exe_stat_reads" > "$TEST_EXE_STAT_READS"
      if [ "$test_exe_stat_reads" -gt 1 ]; then
        printf '%s\n' '999999:999999'
        exit 0
      fi
      ;;
  esac
fi
exec /usr/bin/stat "$@"
EOF
cat > "$TMP_DIR/bin/readlink" <<'EOF'
#!/bin/sh
if [ "$#" -eq 1 ] && [ "$1" = "$TEST_PROC_ROOT/123/exe" ]; then
  case "${TEST_EXE_LINK_MODE:-live}" in
    deleted) printf '%s\n' "$TEST_BIN (deleted)"; exit 0 ;;
    other-deleted) printf '%s\n' "$TEST_SPOOF_BIN (deleted)"; exit 0 ;;
  esac
fi
exec /usr/bin/readlink "$@"
EOF
chmod 755 "$TMP_DIR/bin/start-stop-daemon" "$TMP_DIR/bin/stat" "$TMP_DIR/bin/readlink"
TEST_EXE_STAT_READS="$TMP_DIR/exe-stat-reads"
: > "$TEST_EXE_STAT_READS"
TEST_EXE_IDENTITY_MODE=live
TEST_EXE_LINK_MODE=live
export TEST_EXE_STAT_READS TEST_EXE_IDENTITY_MODE TEST_EXE_LINK_MODE
PATH="$TMP_DIR/bin:$PATH"
export PATH TEST_START_LOG
TEST_TERM_STUCK=0
TEST_SIGNAL_STATUS=0
logger() { :; }
sleep() { :; }

# The target BusyBox config provides hexdump but not od. Use the host od only
# behind this test double to emit the same byte stream while recording the
# exact applet/format argv used by the production shell function.
hexdump() {
  [ "$#" -eq 4 ] || fail "hexdump received an unexpected argument count ($#)"
  [ "$1" = "-v" ] && [ "$2" = "-e" ] &&
    [ "$3" = '1/1 "%02x"' ] || fail "hexdump format differs from the firmware-compatible byte format"
  case "$4" in "$TEST_PROC_ROOT"/*/cmdline) ;; *) fail "hexdump received an unexpected procfs path: $4" ;; esac
  printf '%s %s %s %s\n' "$1" "$2" "$3" "$4" >> "$TEST_HEXDUMP_CALLS"
  /usr/bin/od -A n -v -t x1 "$4"
}

make_proc() {
  pid=$1; comm=$2; exe=$3; start=$4; config_dir=${5:-$TEST_CONFIG_DIR}; download_dir=${6:-$TEST_DOWNLOAD_DIR}
  mkdir -p "$TEST_PROC_ROOT/$pid/fd"
  ln -s "$exe" "$TEST_PROC_ROOT/$pid/exe"
  ln -s "$config_dir" "$TEST_PROC_ROOT/$pid/fd/7"
  ln -s "$download_dir" "$TEST_PROC_ROOT/$pid/fd/9"
  printf '%s (%s) S 1 1 1 0 -1 0 0 0 0 0 0 0 0 0 0 0 1 0 %s\n' "$pid" "$comm" "$start" > "$TEST_PROC_ROOT/$pid/stat"
  printf '%s\000' "$TEST_BIN" "-D" "--enable-rpc=true" \
    "--conf-path=/proc/self/fd/3" "--dir=/proc/self/fd/9/." \
    "--input-file=/proc/self/fd/4" \
    "--save-session=/proc/self/fd/7/incomplete.lst" \
    "--dht-file-path=/proc/self/fd/7/./.cache/aria2/dht.dat" \
    "--dht-file-path6=/proc/self/fd/7/./.cache/aria2/dht6.dat" > "$TEST_PROC_ROOT/$pid/cmdline"
}
reset_state() {
  rm -rf "$TEST_PROC_ROOT"; mkdir -p "$TEST_PROC_ROOT"
  : > "$EVENTS"; : > "$TEST_START_LOG"
  rm -f "$TEST_EXE_REUSE_TRIGGERED" "$TEST_FULL_SCAN_REUSE_TRIGGERED" "$TEST_FULL_SCAN_NONMATCH_TRIGGERED" "$TEST_DOWNLOAD_FD_CHANGE_TRIGGERED"
  TEST_EXE_REUSE_ON_STAT=0
  TEST_FULL_SCAN_REUSE_ON_STAT=0
  TEST_FULL_SCAN_NONMATCH_ON_STAT=0
  TEST_DOWNLOAD_FD_CHANGE_ON_STAT=0
  TEST_EXE_IDENTITY_MODE=live
  TEST_EXE_LINK_MODE=live
  : > "$TEST_EXE_STAT_READS"
  export TEST_EXE_REUSE_ON_STAT TEST_FULL_SCAN_REUSE_ON_STAT TEST_FULL_SCAN_NONMATCH_ON_STAT TEST_DOWNLOAD_FD_CHANGE_ON_STAT TEST_EXE_IDENTITY_MODE TEST_EXE_LINK_MODE
  TEST_TERM_STUCK=0; TEST_SIGNAL_STATUS=0
  make_proc 1 init "$TEST_SPOOF_BIN" 1001
}
kill() {
  [ "$#" -eq 2 ] || return 1
  printf '%s %s\n' "$1" "$2" >> "$EVENTS"
  [ "$TEST_SIGNAL_STATUS" -eq 0 ] || return "$TEST_SIGNAL_STATUS"
  case "$1" in
    -TERM) [ "$TEST_TERM_STUCK" -eq 1 ] || rm -rf "$TEST_PROC_ROOT/$2" ;;
    -9) rm -rf "$TEST_PROC_ROOT/$2" ;;
    -HUP) ;;
    *) return 1 ;;
  esac
  return 0
}
reset_state
if aria_status; then status=0; else status=$?; fi
[ "$status" -eq 1 ] || fail "status did not report an empty inventory as ABSENT ($status)"
saved_dir_link="$DIR_LINK"
DIR_LINK="$TMP_DIR/not-yet-published-storage"
if aria_status; then status=0; else status=$?; fi
[ "$status" -eq 1 ] || fail "status required a config tree when no aria2c candidate existed ($status)"
DIR_LINK="$saved_dir_link"
echo "Aria2 status proves absence before managed storage publication: PASS"

# A zero start_time cannot identify an Aria2 process generation or authorize
# a PID-scoped stop signal.
reset_state
make_proc 123 aria2c "$TEST_BIN" 0
if aria_proc_stat 123; then zero_parse_status=0; else zero_parse_status=$?; fi
[ "$zero_parse_status" -eq 2 ] || fail "zero start_time was not classified as UNKNOWN ($zero_parse_status)"
if aria_process_state; then zero_state_status=0; else zero_state_status=$?; fi
[ "$zero_state_status" -eq 2 ] || fail "zero-generation Aria2 candidate was not UNKNOWN ($zero_state_status)"
if aria_status; then zero_status=0; else zero_status=$?; fi
[ "$zero_status" -eq 2 ] || fail "status did not preserve UNKNOWN for zero start_time ($zero_status)"
if func_stop > "$TMP_DIR/zero-start-stop.out"; then
	fail "stop accepted zero-generation process identity"
else
	zero_stop_status=$?
fi
[ "$zero_stop_status" -eq 2 ] || fail "stop did not fail closed on zero start_time ($zero_stop_status)"
[ ! -s "$EVENTS" ] || fail "zero-generation Aria2 process received a signal"
echo "Aria2 zero process start-time fails closed without signalling: PASS"
reset_state

make_proc 123 aria2c "$TEST_BIN" 2001
make_proc 456 aria2c "$TEST_SPOOF_BIN" 2002
if aria_process_state; then state=0; else state=$?; fi
[ "$state" -eq 0 ] || fail "installed aria2c executable was not inventoried ($state)"
[ "$aria_process_pids" = "123:2001" ] || fail "spoofed executable entered snapshot: $aria_process_pids"
aria_cmdline_count_option_prefix "2d2d6468742d66696c652d70617468"
[ "$aria_cmdline_option_count" -eq 2 ] ||
  fail "combined DHT argv prefix was not counted twice ($aria_cmdline_option_count)"
aria_cmdline_count_option_prefix "2d2d6468742d66696c652d7061746836"
[ "$aria_cmdline_option_count" -eq 1 ] ||
  fail "IPv6 DHT argv prefix was not counted exactly once ($aria_cmdline_option_count)"
echo "Aria2 byte-aligned option counter counts both DHT argv entries: PASS"
[ -s "$TEST_HEXDUMP_CALLS" ] || fail "cmdline identity did not invoke the firmware-enabled hexdump applet"
grep -F -- '-v -e 1/1 "%02x"' "$TEST_HEXDUMP_CALLS" >/dev/null ||
  fail "cmdline identity did not request NUL-safe two-digit byte output"
echo "Aria2 process identity uses firmware-enabled hexdump applet: PASS"
if aria_status; then status=0; else status=$?; fi
[ "$status" -eq 0 ] || fail "status did not report the exact managed daemon as RUNNING ($status)"
(
	# Firmware ash may omit CONFIG_ASH_CMDCMD; direct stat invocation below
	# must still build the checked process snapshot.
	command() { return 127; }
	if aria_process_state; then no_command_status=0; else no_command_status=$?; fi
	[ "$no_command_status" -eq 0 ] || fail "process inventory required optional command builtin ($no_command_status)"
	[ "$aria_process_pids" = "123:2001" ] || fail "process identity changed without command builtin"
)
func_start > "$TMP_DIR/already-running.out" || fail "start did not recognize existing daemon"
[ ! -s "$TEST_START_LOG" ] || fail "start launched a duplicate daemon"
[ ! -s "$EVENTS" ] || fail "start signalled an existing daemon"
echo "Aria2 start accepts exact executable and avoids duplicate launch: PASS"

# A manual aria2c process with the same executable but a different config
# tree is not the managed daemon and must never receive stop signals.
reset_state
make_proc 123 aria2c "$TEST_BIN" 2051 "$TEST_OTHER_CONFIG_DIR"
if aria_process_state; then state=0; else state=$?; fi
[ "$state" -eq 1 ] || fail "same-binary process with another config directory was accepted ($state)"
if aria_status; then status=0; else status=$?; fi
[ "$status" -eq 1 ] || fail "status counted an unmanaged same-binary instance ($status)"
func_stop > "$TMP_DIR/other-config-stop.out" || fail "other-config instance should be a no-op stop"
[ ! -s "$EVENTS" ] || fail "same-binary instance on another config tree received a signal"
[ -d "$TEST_PROC_ROOT/123" ] || fail "unmanaged same-binary process was removed"
echo "Aria2 excludes same-binary instances on another config directory: PASS"

# A live matching executable with an unreadable inherited config fd is UNKNOWN.
reset_state
make_proc 123 aria2c "$TEST_BIN" 2052
rm "$TEST_PROC_ROOT/123/fd/7"
ln -s "$TMP_DIR/missing-config" "$TEST_PROC_ROOT/123/fd/7"
if aria_process_state; then state=0; else state=$?; fi
[ "$state" -eq 2 ] || fail "unreadable config fd should make identity UNKNOWN ($state)"
if aria_status; then status=0; else status=$?; fi
[ "$status" -eq 2 ] || fail "status did not preserve UNKNOWN for an unreadable config fd ($status)"
if func_stop > "$TMP_DIR/unreadable-config-stop.out"; then fail "stop accepted an unreadable config fd"; else state=$?; fi
[ "$state" -eq 2 ] || fail "stop should fail closed on unreadable config fd ($state)"
[ ! -s "$EVENTS" ] || fail "process with unreadable config fd received a signal"
echo "Aria2 unreadable config fd fails closed: PASS"

# A matching config tree and argv do not authenticate a daemon whose fd 9
# points at another download directory.
reset_state
make_proc 123 aria2c "$TEST_BIN" 2057 "$TEST_CONFIG_DIR" "$TEST_OTHER_DOWNLOAD_DIR"
if aria_process_state; then state=0; else state=$?; fi
[ "$state" -eq 1 ] || fail "same-binary process with another download directory was accepted ($state)"
func_stop > "$TMP_DIR/other-download-stop.out" || fail "other-download instance should be a no-op stop"
[ ! -s "$EVENTS" ] || fail "same-binary instance on another download directory received a signal"
[ -d "$TEST_PROC_ROOT/123" ] || fail "unmanaged download-root instance was removed"
echo "Aria2 excludes same-binary instance on another download directory: PASS"

# A live candidate with an unreadable fd 9 is UNKNOWN and must not be signalled.
reset_state
make_proc 123 aria2c "$TEST_BIN" 2058
rm "$TEST_PROC_ROOT/123/fd/9"
ln -s "$TMP_DIR/missing-downloads" "$TEST_PROC_ROOT/123/fd/9"
if aria_process_state; then state=0; else state=$?; fi
[ "$state" -eq 2 ] || fail "unreadable download fd should make identity UNKNOWN ($state)"
if aria_status; then status=0; else status=$?; fi
[ "$status" -eq 2 ] || fail "status did not preserve UNKNOWN for an unreadable download fd ($status)"
if func_stop > "$TMP_DIR/unreadable-download-stop.out"; then fail "stop accepted an unreadable download fd"; else state=$?; fi
[ "$state" -eq 2 ] || fail "stop should fail closed on unreadable download fd ($state)"
[ ! -s "$EVENTS" ] || fail "process with unreadable download fd received a signal"
echo "Aria2 unreadable download fd fails closed: PASS"

# Reassigning fd 9 during inspection must invalidate the mixed observation.
reset_state
make_proc 123 aria2c "$TEST_BIN" 2059
TEST_DOWNLOAD_FD_CHANGE_ON_STAT=1
export TEST_DOWNLOAD_FD_CHANGE_ON_STAT
if aria_process_state; then state=0; else state=$?; fi
[ "$state" -eq 2 ] || fail "download fd reassignment during status must remain UNKNOWN ($state)"
[ -e "$TEST_DOWNLOAD_FD_CHANGE_TRIGGERED" ] || fail "download fd reassignment injection did not run for status"
[ "$(readlink "$TEST_PROC_ROOT/123/fd/9")" = "$TEST_OTHER_DOWNLOAD_DIR" ] ||
  fail "status fd reassignment fixture did not replace the inherited directory"
[ ! -s "$EVENTS" ] || fail "status signalled a process with unstable download fd"
[ -d "$TEST_PROC_ROOT/123" ] || fail "status removed a process with unstable download fd"
echo "Aria2 process status preserves UNKNOWN after download-fd reassignment: PASS"

# A stop whose own snapshot observes the fd reassignment must fail closed.
reset_state
make_proc 123 aria2c "$TEST_BIN" 2060
TEST_DOWNLOAD_FD_CHANGE_ON_STAT=1
export TEST_DOWNLOAD_FD_CHANGE_ON_STAT
if func_stop > "$TMP_DIR/reassigned-download-stop.out"; then
  fail "stop accepted an unstable download fd observation (fd9=$(readlink "$TEST_PROC_ROOT/123/fd/9"), events=$(cat "$EVENTS"))"
else
  state=$?
fi
[ "$state" -eq 2 ] ||
  fail "stop did not fail closed on reassigned download fd (status=$state, fd9=$(readlink "$TEST_PROC_ROOT/123/fd/9"), events=$(cat "$EVENTS"))"
[ -e "$TEST_DOWNLOAD_FD_CHANGE_TRIGGERED" ] || fail "download fd reassignment injection did not run for stop"
[ "$(readlink "$TEST_PROC_ROOT/123/fd/9")" = "$TEST_OTHER_DOWNLOAD_DIR" ] ||
  fail "stop fd reassignment fixture did not replace the inherited directory"
[ ! -s "$EVENTS" ] || fail "stop signalled a process with unstable download fd"
[ -d "$TEST_PROC_ROOT/123" ] || fail "stop removed a process with unstable download fd"
echo "Aria2 stop fails closed on download-fd reassignment without signalling: PASS"

# Status derives the same removable-volume Downloads sibling selected at startup.
mkdir -p "$TEST_MEDIA_ROOT/disk/aria/config" "$TEST_MEDIA_ROOT/disk/aria/downloads" "$TEST_MEDIA_ROOT/disk/Downloads"
ln -s "$TEST_MEDIA_ROOT/disk/aria" "$TMP_DIR/managed-aria"
DIR_LINK="$TMP_DIR/managed-aria"
export DIR_LINK
reset_state
unset aria_download_expected
make_proc 123 aria2c "$TEST_BIN" 2060 "$TEST_MEDIA_ROOT/disk/aria/config" "$TEST_MEDIA_ROOT/disk/Downloads"
if aria_process_state; then state=0; else state=$?; fi
[ "$state" -eq 0 ] || fail "status did not recognize the selected removable-volume Downloads descriptor ($state)"
echo "Aria2 status identity derives the preferred removable-volume Downloads directory: PASS"

# Matching argv with fd 9 pointing at the in-tree fallback must not be considered managed.
reset_state
unset aria_download_expected
make_proc 123 aria2c "$TEST_BIN" 2061 "$TEST_MEDIA_ROOT/disk/aria/config" "$TEST_MEDIA_ROOT/disk/aria/downloads"
if aria_process_state; then state=0; else state=$?; fi
[ "$state" -eq 1 ] || fail "status accepted in-tree downloads instead of the selected removable-volume Downloads directory ($state)"
func_stop > "$TMP_DIR/wrong-volume-download-stop.out" || fail "wrong volume download root should be a no-op stop"
[ ! -s "$EVENTS" ] || fail "daemon with the wrong volume download root received a signal"
echo "Aria2 status rejects a non-selected removable-volume download directory: PASS"

DIR_LINK="$TMP_DIR/storage"
export DIR_LINK
unset ARIA_MEDIA_ROOT


# Matching executable and config inode are insufficient when the daemon was
# launched with another config/session descriptor contract.
reset_state
make_proc 123 aria2c "$TEST_BIN" 2053
printf '%s\000' "$TEST_BIN" "--conf-path=/tmp/manual.conf" "--input-file=/tmp/manual.list" > "$TEST_PROC_ROOT/123/cmdline"
if aria_process_state; then state=0; else state=$?; fi
[ "$state" -eq 1 ] || fail "same-binary/config process with different launch arguments was accepted ($state)"
func_stop > "$TMP_DIR/other-argv-stop.out" || fail "different-argv process should be a no-op stop"
[ ! -s "$EVENTS" ] || fail "same-binary/config process with different launch arguments received a signal"
echo "Aria2 excludes same-binary/config instances with different launch arguments: PASS"

# aria2 uses the last repeated CLI value. The presence of the pinned --dir
# must not authenticate a process that appends a second --dir or its -d alias.
for extra_kind in long-dir short-dir config-path; do
  reset_state
  make_proc 123 aria2c "$TEST_BIN" 2055
  case "$extra_kind" in
    long-dir) printf '%s\\000' '--dir=/tmp/unmanaged-downloads' >> "$TEST_PROC_ROOT/123/cmdline" ;;
    short-dir) printf '%s\\000' '-d' '/tmp/unmanaged-downloads' >> "$TEST_PROC_ROOT/123/cmdline" ;;
    config-path) printf '%s\\000' '--conf-path=/tmp/unmanaged.conf' >> "$TEST_PROC_ROOT/123/cmdline" ;;
  esac
  if aria_process_state; then
    fail "duplicate $extra_kind override was accepted as the managed daemon"
  else
    duplicate_state=$?
  fi
  [ "$duplicate_state" -eq 1 ] || fail "duplicate $extra_kind override should be a definite non-match ($duplicate_state)"
  func_stop > "$TMP_DIR/duplicate-$extra_kind-stop.out" || fail "duplicate $extra_kind process should not block a no-op stop"
  [ ! -s "$EVENTS" ] || fail "duplicate $extra_kind process received a lifecycle signal"
done
echo "Aria2 rejects duplicate path/config command-line overrides: PASS"

# Both DHT state files are confined below the fd-7-pinned config directory.
for extra_kind in dht-path dht-path6 missing-dht-path6; do
  reset_state
  make_proc 123 aria2c "$TEST_BIN" 2056
  case "$extra_kind" in
    dht-path)
      printf '%s\000' '--dht-file-path=/tmp/unmanaged-dht.dat' >> "$TEST_PROC_ROOT/123/cmdline"
      ;;
    dht-path6)
      printf '%s\000' '--dht-file-path6=/tmp/unmanaged-dht6.dat' >> "$TEST_PROC_ROOT/123/cmdline"
      ;;
    missing-dht-path6)
      printf '%s\000' "$TEST_BIN" "-D" "--enable-rpc=true" \
        "--conf-path=/proc/self/fd/3" "--dir=/proc/self/fd/9/." \
        "--input-file=/proc/self/fd/4" \
        "--save-session=/proc/self/fd/7/incomplete.lst" \
        "--dht-file-path=/proc/self/fd/7/./.cache/aria2/dht.dat" > "$TEST_PROC_ROOT/123/cmdline"
      ;;
  esac
  if aria_process_state; then
    fail "$extra_kind DHT state argv was accepted as the managed daemon"
  else
    dht_state_status=$?
  fi
  [ "$dht_state_status" -eq 1 ] || fail "$extra_kind DHT state argv should be a definite non-match ($dht_state_status)"
  func_stop > "$TMP_DIR/$extra_kind-stop.out" || fail "$extra_kind DHT state process should be a no-op stop"
  [ ! -s "$EVENTS" ] || fail "$extra_kind DHT state process received a lifecycle signal"
done
echo "Aria2 rejects missing or redirected DHT state path arguments: PASS"

# A live matching executable whose cmdline cannot be read is UNKNOWN.
reset_state
make_proc 123 aria2c "$TEST_BIN" 2054
rm "$TEST_PROC_ROOT/123/cmdline"
if aria_process_state; then state=0; else state=$?; fi
[ "$state" -eq 2 ] || fail "unreadable cmdline should make identity UNKNOWN ($state)"
if func_stop > "$TMP_DIR/unreadable-cmdline-stop.out"; then fail "stop accepted an unreadable cmdline"; else state=$?; fi
[ "$state" -eq 2 ] || fail "stop should fail closed on unreadable cmdline ($state)"
[ ! -s "$EVENTS" ] || fail "process with unreadable cmdline received a signal"
echo "Aria2 unreadable cmdline fails closed: PASS"

# PID 123 passes its own identity checks first. Inspecting later PID 124 then
# recycles 123; the post-enumeration pass must reject the mixed generation set.
reset_state
make_proc 123 aria2c "$TEST_BIN" 9101
make_proc 124 aria2c "$TEST_BIN" 9102
TEST_FULL_SCAN_REUSE_ON_STAT=1
export TEST_FULL_SCAN_REUSE_ON_STAT
if aria_process_state_once; then
  full_scan_state=0
else
  full_scan_state=$?
fi
[ "$full_scan_state" -eq 2 ] &&
[ -e "$TEST_FULL_SCAN_REUSE_TRIGGERED" ] &&
aria_proc_stat 123 &&
[ "$aria_stat_start_time" = 9201 ] &&
[ -z "$aria_process_pids" ] || fail "post-enumeration PID reuse published a stale or partial process inventory"
echo "Aria2 full procfs scan revalidates original PID generations: PASS"
reset_state
make_proc 123 aria2c "$TEST_BIN" 9301
make_proc 124 aria2c "$TEST_BIN" 9302
TEST_FULL_SCAN_NONMATCH_ON_STAT=1
if aria_process_state_once; then
  nonmatch_scan_state=0
else
  nonmatch_scan_state=$?
fi
[ -e "$TEST_FULL_SCAN_NONMATCH_TRIGGERED" ] || fail "late unrelated-image injection did not run"
[ "$nonmatch_scan_state" -eq 0 ] || fail "definite unrelated PID reuse poisoned the complete inventory ($nonmatch_scan_state)"
[ "$aria_process_pids" = "124:9302" ] || fail "scan did not retain only the remaining verified daemon: $aria_process_pids"
[ "$TEST_PROC_ROOT/123/exe" -ef "$TEST_SPOOF_BIN" ] || fail "unrelated executable was not installed on the stale PID"
aria_signal_snapshot TERM "$aria_process_pids" || fail "remaining verified aria2 daemon could not be signalled"
[ "$(cat "$EVENTS")" = "-TERM 124" ] || fail "late scan signalled a recycled PID or missed the valid daemon: $(cat "$EVENTS")"
echo "Aria2 late unrelated PID reuse is skipped while remaining verified daemon is signalled: PASS"
reset_state
make_proc 123 aria2c "$TEST_BIN" 2101
TEST_EXE_IDENTITY_MODE=deleted
TEST_EXE_LINK_MODE=deleted
if aria_process_state; then state=0; else state=$?; fi
[ "$state" -eq 0 ] && [ "$aria_process_pids" = "123:2101" ] ||
  fail "exact deleted configured executable was not recognized ($state, $aria_process_pids)"
func_start > "$TMP_DIR/deleted-start.out" || fail "start rejected the daemon holding the deleted configured executable"
[ ! -s "$TEST_START_LOG" ] || fail "start launched a duplicate while the replaced daemon was still live"
func_stop > "$TMP_DIR/deleted-stop.out" || fail "stop could not target the old configured executable"
[ "$(cat "$EVENTS")" = "-TERM 123" ] || fail "deleted executable stop did not signal the exact old PID"
echo "Aria2 exact deleted-executable identity prevents duplicate start and permits targeted stop: PASS"
reset_state
make_proc 123 aria2c "$TEST_BIN" 2201
TEST_EXE_IDENTITY_MODE=deleted
TEST_EXE_LINK_MODE=other-deleted
if aria_process_state; then state=0; else state=$?; fi
[ "$state" -eq 1 ] || fail "unrelated deleted executable path was not ABSENT ($state)"
func_stop > "$TMP_DIR/unrelated-deleted-stop.out" || fail "unrelated deleted executable should be a no-op stop"
[ ! -s "$EVENTS" ] || fail "unrelated deleted executable path received a signal"
echo "Aria2 rejects unrelated deleted executable paths without signalling: PASS"
reset_state
make_proc 123 aria2c "$TEST_BIN" 2301
TEST_EXE_IDENTITY_MODE=changed-after-first
: > "$TEST_EXE_STAT_READS"
aria_signal_identity HUP 123 2301 || fail "execve replacement should be skipped without an unsafe signal"
[ "$(cat "$TEST_EXE_STAT_READS")" -eq 2 ] || fail "execve race did not reach the final executable observation"
[ ! -s "$EVENTS" ] || fail "replacement executable received HUP after mixed procfs observations"
echo "Aria2 revalidates executable inode after start-time check to reject execve races: PASS"
TEST_EXE_IDENTITY_MODE=live
TEST_EXE_LINK_MODE=live
reset_state
make_proc 456 aria2c "$TEST_SPOOF_BIN" 3001
if aria_process_state; then state=0; else state=$?; fi
[ "$state" -eq 1 ] || fail "comm-name spoof should be ABSENT ($state)"
func_stop > "$TMP_DIR/spoof-stop.out" || fail "spoof-only stop should be a no-op"
[ ! -s "$EVENTS" ] || fail "spoofed executable received a signal"
echo "Aria2 rejects process-name-only spoofing: PASS"
reset_state
make_proc 123 aria2c "$TEST_BIN" 4001
if aria_process_identity_matches 123 3999; then fail "stale start time was accepted"; else status=$?; fi
[ "$status" -eq 2 ] || fail "PID generation change should be UNKNOWN, not a definite non-match"
if aria_signal_identity HUP 123 3999; then
  fail "stale generation was treated as a verified signal target"
else
  stale_signal_status=$?
fi
[ "$stale_signal_status" -eq 2 ] || fail "stale generation did not fail closed at the signal boundary ($stale_signal_status)"
[ ! -s "$EVENTS" ] || fail "stale snapshot signalled replacement process"
echo "Aria2 PID reuse/start-time fencing: PASS"
reset_state
make_proc 123 aria2c "$TEST_BIN" 9101
TEST_EXE_REUSE_ON_STAT=1
export TEST_EXE_REUSE_ON_STAT
if aria_signal_identity HUP 123 9101; then
  fail "a PID generation changed during executable lookup but was accepted for signalling"
else
  execve_race_status=$?
fi
[ "$execve_race_status" -eq 2 ] || fail "exec-time PID generation change did not fail closed ($execve_race_status)"
[ -e "$TEST_EXE_REUSE_TRIGGERED" ] || fail "PID-reuse injection did not run during executable lookup"
[ ! -s "$EVENTS" ] || fail "replacement process received a signal after mixed procfs reads"
aria_proc_stat 123 || fail "replacement process stat fixture is unreadable"
[ "$aria_stat_start_time" = 9102 ] || fail "PID-reuse fixture did not install the replacement start_time"
echo "Aria2 revalidates start_time after executable lookup before PID-scoped signals: PASS"
reset_state
make_proc 123 aria2c "$TEST_BIN" 5001
func_stop > "$TMP_DIR/graceful.out" || fail "graceful stop failed"
[ "$(cat "$EVENTS")" = "-TERM 123" ] || fail "unexpected graceful-stop signals"
[ ! -d "$TEST_PROC_ROOT/123" ] || fail "graceful stop left daemon"
echo "Aria2 graceful stop signals exact process snapshot: PASS"
reset_state
make_proc 123 aria2c "$TEST_BIN" 6001
TEST_TERM_STUCK=1
func_stop > "$TMP_DIR/forced.out" || fail "SIGKILL fallback failed"
[ "$(cat "$EVENTS")" = "$(printf '%s\n' '-TERM 123' '-9 123')" ] || fail "unexpected TERM/KILL sequence"
echo "Aria2 bounded TERM/KILL escalation revalidates identity: PASS"
reset_state
make_proc 123 aria2c "$TEST_BIN" 7001
TEST_SIGNAL_STATUS=77
if func_stop > "$TMP_DIR/signal-failure.out"; then fail "failed TERM was reported as success"; else status=$?; fi
[ "$status" -eq 77 ] || fail "TERM failure status not propagated"
[ -d "$TEST_PROC_ROOT/123" ] || fail "daemon disappeared after failed TERM"
echo "Aria2 stop propagates signal failures: PASS"
reset_state
make_proc 123 aria2c "$TEST_BIN" 8001
make_proc 124 aria2c "$TEST_BIN" 8002
func_reload > "$TMP_DIR/reload.out" || fail "successful reload failed"
[ "$(cat "$EVENTS")" = "$(printf '%s\n' '-HUP 123' '-HUP 124')" ] || fail "reload signal snapshot mismatch"
echo "Aria2 reload signals exact executable/start-time identities: PASS"
reset_state
if func_reload > "$TMP_DIR/reload-absent.out"; then fail "reload reported success when daemon was absent"; else status=$?; fi
[ "$status" -eq 1 ] || fail "absent reload should preserve status 1 ($status)"
[ ! -s "$EVENTS" ] || fail "reload signalled with no daemon"
echo "Aria2 reload reports an absent daemon without signalling: PASS"
reset_state
make_proc 123 aria2c "$TEST_BIN" 9001
TEST_SIGNAL_STATUS=29
if func_reload > "$TMP_DIR/reload-failure.out"; then fail "reload hid SIGHUP failure"; else status=$?; fi
[ "$status" -eq 29 ] || fail "reload did not preserve SIGHUP status"
echo "Aria2 reload propagates signal failures: PASS"
reset_state
if aria_process_state; then state=0; else state=$?; fi
[ "$state" -eq 1 ] || fail "empty process inventory should be ABSENT ($state)"
ARIA_PROC_ROOT="$TMP_DIR/missing-proc"; export ARIA_PROC_ROOT
if func_stop > "$TMP_DIR/missing-proc.out"; then fail "stop succeeded with missing procfs"; else status=$?; fi
[ "$status" -eq 2 ] || fail "missing procfs should fail closed ($status)"
if aria_status; then status=0; else status=$?; fi
[ "$status" -eq 2 ] || fail "status did not report missing procfs as UNKNOWN ($status)"
[ ! -s "$EVENTS" ] || fail "signal sent with missing procfs"
ARIA_PROC_ROOT="$TEST_PROC_ROOT"; export ARIA_PROC_ROOT
echo "Aria2 missing procfs fails closed: PASS"
reset_state
mkdir -p "$TEST_PROC_ROOT/702"
ln -s "$TMP_DIR/no-such-aria2-binary" "$TEST_PROC_ROOT/702/exe"
printf '%s (%s) S 1 1 1 0 -1 0 0 0 0 0 0 0 0 0 0 0 1 0 7021\n' 702 aria2c > "$TEST_PROC_ROOT/702/stat"
if aria_process_state; then state=0; else state=$?; fi
[ "$state" -eq 2 ] || fail "unreadable matching executable should be UNKNOWN ($state)"
if func_stop > "$TMP_DIR/missing-exe-stop.out"; then fail "stop accepted an incomplete executable identity"; else status=$?; fi
[ "$status" -eq 2 ] || fail "incomplete executable identity should fail closed ($status)"
[ ! -s "$EVENTS" ] || fail "signal sent with incomplete executable identity"
echo "Aria2 incomplete executable identity fails closed: PASS"
reset_state
mkdir -p "$TEST_PROC_ROOT/701"
printf '%s\n' 'malformed process stat' > "$TEST_PROC_ROOT/701/stat"
if aria_process_state; then state=0; else state=$?; fi
[ "$state" -eq 2 ] || fail "malformed procfs entry should be UNKNOWN ($state)"
if func_start > "$TMP_DIR/malformed-start.out"; then fail "start accepted UNKNOWN process inventory"; else status=$?; fi
[ "$status" -eq 2 ] || fail "start should fail closed ($status)"
if func_stop > "$TMP_DIR/malformed-stop.out"; then fail "stop accepted UNKNOWN process inventory"; else status=$?; fi
[ "$status" -eq 2 ] || fail "stop should fail closed ($status)"
if func_reload > "$TMP_DIR/malformed-reload.out"; then fail "reload accepted UNKNOWN process inventory"; else status=$?; fi
[ "$status" -eq 2 ] || fail "reload should fail closed ($status)"
[ ! -s "$EVENTS" ] || fail "signal occurred with malformed procfs"
[ ! -s "$TEST_START_LOG" ] || fail "start launched with malformed procfs"
echo "Aria2 malformed procfs fails closed for all lifecycle operations: PASS"
if grep -F 'pidof aria2c' "$SCRIPT" >/dev/null 2>&1; then fail "pidof process-name lookup remains"; fi
if grep -F 'killall -q aria2c' "$SCRIPT" >/dev/null 2>&1; then fail "process-name-wide signaling remains"; fi
echo "Aria2 process-name-only lifecycle control removed: PASS"
if grep -F 'check-certificate=false' "$SCRIPT" >/dev/null 2>&1; then fail "default config disables HTTPS certificate verification"; fi
grep -F 'check-certificate=true' "$SCRIPT" >/dev/null 2>&1 || fail "default config does not enable HTTPS certificate verification"
echo "Aria2 default HTTPS certificate verification is enabled: PASS"

# Exercise the detached-child race: a child can become visible just after
# the launcher's one-shot stop observed ABSENT.
ROLLBACK_LOG="$TMP_DIR/start-rollback.log"
: > "$ROLLBACK_LOG"
logger() { printf '%s\n' "$*" >> "$ROLLBACK_LOG"; }
TEST_ROLLBACK_CALLS=0
TEST_ROLLBACK_STOP_STATUS=0
TEST_ROLLBACK_SCAN_CALLS=0
TEST_ROLLBACK_SLEEP_CALLS=0
TEST_ROLLBACK_SCENARIO=late_child
func_stop()
{
	TEST_ROLLBACK_CALLS=$((TEST_ROLLBACK_CALLS + 1))
	return "$TEST_ROLLBACK_STOP_STATUS"
}
aria_process_state()
{
	TEST_ROLLBACK_SCAN_CALLS=$((TEST_ROLLBACK_SCAN_CALLS + 1))
	case "$TEST_ROLLBACK_SCENARIO:$TEST_ROLLBACK_SCAN_CALLS" in
		late_child:1) return 0 ;;
		unknown:1) return 2 ;;
		stubborn:*) return 0 ;;
		*) return 1 ;;
	esac
}
sleep()
{
	TEST_ROLLBACK_SLEEP_CALLS=$((TEST_ROLLBACK_SLEEP_CALLS + 1))
	return 0
}
if aria_start_rollback 2; then rollback_status=0; else rollback_status=$?; fi
[ "$rollback_status" -eq 2 ] && [ "$TEST_ROLLBACK_CALLS" -eq 2 ] &&
[ "$TEST_ROLLBACK_SCAN_CALLS" -eq 4 ] && [ "$TEST_ROLLBACK_SLEEP_CALLS" -eq 3 ] ||
	fail "late child was not stopped through all three grace probes"
grep -F "Startup rollback confirmed daemon absence after grace window" "$ROLLBACK_LOG" >/dev/null ||
	fail "late-child rollback did not confirm stable absence"

# UNKNOWN remains sticky even if the remaining grace scans report ABSENT.
TEST_ROLLBACK_SCENARIO=unknown
TEST_ROLLBACK_CALLS=0
TEST_ROLLBACK_SCAN_CALLS=0
TEST_ROLLBACK_SLEEP_CALLS=0
TEST_ROLLBACK_STOP_STATUS=23
if aria_start_rollback 1; then rollback_status=0; else rollback_status=$?; fi
[ "$rollback_status" -eq 1 ] && [ "$TEST_ROLLBACK_CALLS" -eq 1 ] &&
[ "$TEST_ROLLBACK_SCAN_CALLS" -eq 3 ] && [ "$TEST_ROLLBACK_SLEEP_CALLS" -eq 3 ] ||
	fail "UNKNOWN rollback scan did not retain the primary error and complete grace probes"
grep -F "Startup rollback could not confirm daemon absence (status=23 state=1 unknown=1)" "$ROLLBACK_LOG" >/dev/null ||
	fail "later ABSENT samples incorrectly erased an UNKNOWN grace sample"

# A child that survives each stop remains explicitly unconfirmed.
TEST_ROLLBACK_SCENARIO=stubborn
TEST_ROLLBACK_CALLS=0
TEST_ROLLBACK_SCAN_CALLS=0
TEST_ROLLBACK_SLEEP_CALLS=0
if aria_start_rollback 2; then rollback_status=0; else rollback_status=$?; fi
[ "$rollback_status" -eq 2 ] && [ "$TEST_ROLLBACK_CALLS" -eq 4 ] &&
[ "$TEST_ROLLBACK_SCAN_CALLS" -eq 6 ] && [ "$TEST_ROLLBACK_SLEEP_CALLS" -eq 3 ] ||
	fail "persistent late child did not receive bounded repeated cleanup"
grep -F "Startup rollback could not confirm daemon absence (status=23 state=0 unknown=0)" "$ROLLBACK_LOG" >/dev/null ||
	fail "persistent late child was incorrectly reported absent"
logger() { :; }
echo "Aria2 detached-start rollback stops late children and fails closed on unknown inventory: PASS"
