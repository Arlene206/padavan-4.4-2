#!/bin/sh
set -eu

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$SCRIPT_DIR/../../../../" && pwd)
SCRIPT="$ROOT/trunk/user/adguardhome/adguardhome.sh"
TMP_DIR=$(mktemp -d "${TMPDIR:-/tmp}/adguardhome-identity.XXXXXX")
trap 'rm -rf "$TMP_DIR"' EXIT HUP INT TERM

ADG_PROC_ROOT="$TMP_DIR/proc"
ADG_EXECUTABLE="$TMP_DIR/bin/AdGuardHome"
ADG_CONFIG_FILE="$TMP_DIR/adg.sh"
ADG_WORKDIR="$TMP_DIR/work"
mkdir -p "$ADG_PROC_ROOT/123" "$TMP_DIR/bin" "$ADG_WORKDIR"
: > "$ADG_EXECUTABLE"
chmod 755 "$ADG_EXECUTABLE"
: > "$ADG_CONFIG_FILE"
export ADG_PROC_ROOT ADG_EXECUTABLE ADG_CONFIG_FILE ADG_WORKDIR

fail() {
  echo "AdGuardHome process identity regression: FAIL: $*" >&2
  exit 1
}

write_stat_named() {
  printf '%s (%s) %s 1 2 3 4 5 %s 7 8 9 10 11 12 13 14 15 16 17 18 %s\n' \
    "$1" "$2" "$3" "$4" "$5" > "$ADG_PROC_ROOT/$1/stat"
}

write_stat() {
  if [ "$#" -ge 2 ]; then
    write_stat_named "$1" AdGuardHome S 6 "$2"
  else
    write_stat_named "$1" AdGuardHome S 6 90
  fi
}


write_stat 123 90
ln -s "$ADG_EXECUTABLE" "$ADG_PROC_ROOT/123/exe"
printf '%s\000-c\000%s\000-w\000%s\000-v\000' \
  "${ADG_EXECUTABLE##*/}" "$ADG_CONFIG_FILE" "$ADG_WORKDIR" > "$ADG_PROC_ROOT/123/cmdline"

# Import the exact argv validator together with the identity and procfs helpers.
sed -n \
  -e '/^adg_process_cmdline_matches() {$/,/^}/p' \
  -e '/^adg_read_process_snapshot() {$/,/^}/p' \
  -e '/^adg_process_has_no_userspace_image() {$/,/^}/p' \
  -e '/^adg_confirm_no_userspace_identity() {$/,/^}/p' \
  -e '/^adg_read_process_start_time() {$/,/^}/p' \
  -e '/^adg_process_identity() {$/,/^}/p' \
  -e '/^adg_process_scan_once() {$/,/^}/p' \
  -e '/^adg_process_state() {$/,/^}/p' \
  -e '/^adg_lifecycle_lock_path() {$/,/^}/p' \
  -e '/^adg_lifecycle_lock_prepare() {$/,/^}/p' \
  -e '/^adg_lifecycle_lock_execute() {$/,/^}/p' \
  -e '/^adg_lifecycle_lock_run() {$/,/^}/p' \
  "$SCRIPT" > "$TMP_DIR/functions.sh"
[ -s "$TMP_DIR/functions.sh" ] || fail "production helper extraction returned no functions"
. "$TMP_DIR/functions.sh"

# Host-side test adapter for the target's enabled BusyBox hexdump applet.
# The minimal runner has od/tr; match the target's bytewise -e output exactly.
hexdump() {
  [ "$1" = "-v" ] && [ "$2" = "-e" ] && [ "$3" = '1/1 "%02x"' ] || return 2
  shift 3
  if [ "$#" -eq 1 ] &&
     [ "${ADG_TEST_ZERO_SIZE_CMDLINE:-0}" = 1 ] &&
     [ "$1" = "$ADG_PROC_ROOT/123/cmdline" ]; then
    # Emulate procfs: st_size is zero, but the read returns the target argv.
    printf '%s\000-c\000%s\000-w\000%s\000-v\000' \
      "${ADG_EXECUTABLE##*/}" "$ADG_CONFIG_FILE" "$ADG_WORKDIR" |
      /usr/bin/od -An -v -tx1 2>/dev/null | /usr/bin/tr -d ' \n'
  elif [ "$#" -eq 1 ]; then
    /usr/bin/od -An -v -tx1 "$1" 2>/dev/null | /usr/bin/tr -d ' \n'
  elif [ "$#" -eq 0 ]; then
    /usr/bin/od -An -v -tx1 2>/dev/null | /usr/bin/tr -d ' \n'
  else return 2; fi
}

readlink() {
  if [ "${ADG_TEST_REUSE_DURING_EXE_LOOKUP:-0}" = 1 ] &&
     [ "$1" = "$ADG_PROC_ROOT/123/exe" ] &&
     [ ! -e "$ADG_TEST_REUSE_TRIGGERED" ]; then
    : > "$ADG_TEST_REUSE_TRIGGERED"
    write_stat 123 91
  fi
  if [ "${ADG_TEST_EXEC_CHANGE_AFTER_FIRST:-0}" = 1 ] &&
     [ "$1" = "$ADG_PROC_ROOT/123/exe" ]; then
    adg_exe_lookups=$(cat "$ADG_TEST_EXE_LOOKUP_COUNT") || return 2
    adg_exe_lookups=$((adg_exe_lookups + 1))
    printf '%s\n' "$adg_exe_lookups" > "$ADG_TEST_EXE_LOOKUP_COUNT"
    if [ "$adg_exe_lookups" -gt 1 ]; then
      printf '%s\n' "$TMP_DIR/replacement/AdGuardHome"
      return 0
    fi
  fi
  /usr/bin/readlink "$@"
}

# Firmware enables hexdump and stat -c %N. The production identity path
# remains independent of readlink even though other applications use it.
grep -qx 'CONFIG_READLINK=y' "$ROOT/trunk/configs/boards/busybox.config" ||
  fail "firmware readlink applet configuration changed"
grep -qx 'CONFIG_STAT=y' "$ROOT/trunk/configs/boards/busybox.config" ||
  fail "firmware stat applet is not enabled"
grep -qx 'CONFIG_FEATURE_STAT_FORMAT=y' "$ROOT/trunk/configs/boards/busybox.config" ||
  fail "firmware stat format support is not enabled"
grep -qx 'CONFIG_HEXDUMP=y' "$ROOT/trunk/configs/boards/busybox.config" ||
  fail "firmware hexdump applet is not enabled"
grep -qx '# CONFIG_OD is not set' "$ROOT/trunk/configs/boards/busybox.config" ||
  fail "firmware od-disabled compatibility fixture changed"
identity_source=$(sed -n '/^adg_process_identity() {$/,/^}/p' "$SCRIPT")
[ "$(printf '%s\n' "$identity_source" | grep -Fc 'adg_process_cmdline_matches "$adg_identity_pid"')" -eq 2 ] ||
  fail "process identity does not revalidate exact argv on both sides of final executable check"
printf '%s\n' "$identity_source" | grep -Fq "stat -c '%N'" ||
  fail "process identity does not use BusyBox stat symlink rendering"
if printf '%s\n' "$identity_source" | grep -q readlink; then
  fail "production identity function must remain independent of readlink"
fi

# Host GNU stat formats %N differently; emulate the firmware BusyBox output.
# This test shim resolves only the fixture symlink; production must not invoke
# the disabled applet.
readlink() {
  : > "$TMP_DIR/readlink-called"
  return 127
}
stat() {
  if [ "$#" -eq 3 ] && [ "$1" = "-c" ] && [ "$2" = "%u" ] &&
     [ "$3" = "$ADG_PROC_ROOT/124" ] &&
     [ "${ADG_TEST_CHANGE_EARLY_PID_ON_LATER_UID:-0}" = 1 ] &&
     [ ! -e "$ADG_TEST_LATE_SCAN_TRIGGER" ]; then
    : > "$ADG_TEST_LATE_SCAN_TRIGGER"
    write_stat 123 98
  fi
  if [ "$#" -eq 3 ] && [ "$1" = "-c" ] && [ "$2" = "%u" ] &&
     [ "$3" = "$ADG_PROC_ROOT/124" ] &&
     [ "${ADG_TEST_REPLACE_EARLY_PID_ON_LATER_UID:-0}" = 1 ] &&
     [ ! -e "$ADG_TEST_UNRELATED_SCAN_TRIGGER" ]; then
    : > "$ADG_TEST_UNRELATED_SCAN_TRIGGER"
    ln -sfn "$TMP_DIR/replacement/AdGuardHome" "$ADG_PROC_ROOT/123/exe" || return 2
  fi
  if [ "$#" -eq 3 ] && [ "$1" = "-c" ] && [ "$2" = "%u" ] &&
     [ "$3" = "$ADG_PROC_ROOT/127" ]; then
    printf '65534\n'
    return 0
  fi
  if [ "$#" -eq 3 ] && [ "$1" = "-c" ] && [ "$2" = "%u" ]; then
    /usr/bin/stat "$@"
    return $?
  fi
  if [ "$#" -eq 3 ] && [ "$1" = "-c" ] && [ "$2" = "%N" ] &&
     [ "$3" = "$ADG_PROC_ROOT/124/exe" ]; then
    adg_exe_target=$(/usr/bin/readlink "$3") || return 2
    printf "'%s' -> '%s'\n" "$3" "$adg_exe_target"
    return 0
  fi
  if [ "$#" -eq 3 ] && [ "$1" = "-c" ] && [ "$2" = "%N" ] &&
     [ "$3" = "$ADG_PROC_ROOT/123/exe" ]; then
    adg_exe_lookups=$(cat "$ADG_TEST_EXE_LOOKUP_COUNT") || return 2
    adg_exe_lookups=$((adg_exe_lookups + 1))
    printf '%s\n' "$adg_exe_lookups" > "$ADG_TEST_EXE_LOOKUP_COUNT"
    if [ "${ADG_TEST_REUSE_DURING_EXE_LOOKUP:-0}" = 1 ] &&
       [ ! -e "$ADG_TEST_REUSE_TRIGGERED" ]; then
      : > "$ADG_TEST_REUSE_TRIGGERED"
      write_stat 123 91
    fi
    if [ "${ADG_TEST_ARGV_CHANGE_AFTER_SECOND:-0}" = 1 ] &&
       [ "$adg_exe_lookups" -eq 2 ]; then
      printf '%s\000-c\000%s\000-w\000%s\000-v\000' \
        "$ADG_EXECUTABLE" "$TMP_DIR/decoy.yml" "$ADG_WORKDIR" > "$ADG_PROC_ROOT/123/cmdline"
    fi
    if [ "${ADG_TEST_EXEC_CHANGE_AFTER_FIRST:-0}" = 1 ] &&
       [ "$adg_exe_lookups" -gt 1 ]; then
      ln -sfn "$TMP_DIR/replacement/AdGuardHome" "$ADG_PROC_ROOT/123/exe" || return 2
    fi
    adg_exe_target=$(/usr/bin/readlink "$3") || return 2
    printf "'%s' -> '%s'\n" "$3" "$adg_exe_target"
    return 0
  fi
  /usr/bin/stat "$@"
}

ADG_TEST_REUSE_TRIGGERED="$TMP_DIR/reuse-triggered"
ADG_TEST_EXE_LOOKUP_COUNT="$TMP_DIR/exe-lookup-count"
printf '0\n' > "$ADG_TEST_EXE_LOOKUP_COUNT"
mkdir -p "$TMP_DIR/replacement"
: > "$TMP_DIR/replacement/AdGuardHome"
export ADG_TEST_REUSE_TRIGGERED ADG_TEST_EXE_LOOKUP_COUNT

# Linux procfs cmdline is a readable pseudo-file whose st_size is zero.
# A size predicate must not reject it before the NUL-delimited bytes are read.
write_stat 123 90
rm -f "$ADG_PROC_ROOT/123/cmdline"
IFS=' ' read -r adg_test_self_pid _ < /proc/self/stat ||
  fail "could not read the test shell PID from procfs"
case "$adg_test_self_pid" in
  ''|*[!0-9]*) fail "test shell PID from procfs is invalid" ;;
esac
ln -s "/proc/$adg_test_self_pid/cmdline" "$ADG_PROC_ROOT/123/cmdline" ||
  fail "could not create zero-size procfs cmdline fixture"
[ -r "$ADG_PROC_ROOT/123/cmdline" ] && [ -f "$ADG_PROC_ROOT/123/cmdline" ] ||
  fail "procfs cmdline fixture is not a readable regular pseudo-file"
[ "$(/usr/bin/stat -L -c %s "$ADG_PROC_ROOT/123/cmdline")" = 0 ] ||
  fail "procfs cmdline fixture no longer reports zero st_size"
if [ -s "$ADG_PROC_ROOT/123/cmdline" ]; then
  fail "procfs cmdline fixture unexpectedly passes the invalid -s predicate"
fi
ADG_TEST_ZERO_SIZE_CMDLINE=1
export ADG_TEST_ZERO_SIZE_CMDLINE
printf '0\n' > "$ADG_TEST_EXE_LOOKUP_COUNT"
[ "$(adg_process_identity 123)" = 90 ] ||
  fail "readable zero-size procfs cmdline was rejected"
unset ADG_TEST_ZERO_SIZE_CMDLINE
rm -f "$ADG_PROC_ROOT/123/cmdline"
printf '%s\000-c\000%s\000-w\000%s\000-v\000' \
  "${ADG_EXECUTABLE##*/}" "$ADG_CONFIG_FILE" "$ADG_WORKDIR" > "$ADG_PROC_ROOT/123/cmdline"
echo "AdGuardHome accepts readable zero-size procfs cmdline pseudo-files: PASS"

[ "$(adg_process_identity 123)" = 90 ] || fail "stable process identity was not accepted"
write_stat 123 90
ADG_TEST_REUSE_DURING_EXE_LOOKUP=1
export ADG_TEST_REUSE_DURING_EXE_LOOKUP
printf '0\n' > "$ADG_TEST_EXE_LOOKUP_COUNT"
if adg_process_identity 123 >/dev/null; then
  fail "PID reuse during executable stat was accepted"
else
  status=$?
fi
[ "$status" -eq 2 ] || fail "PID reuse returned $status instead of UNKNOWN generation-change status 2"
[ -e "$ADG_TEST_REUSE_TRIGGERED" ] || fail "PID reuse injection did not run"
[ "$(awk '{print $NF}' "$ADG_PROC_ROOT/123/stat")" = 91 ] ||
  fail "PID-reuse start_time fixture was not installed"

# execve() retains PID start_time. Change the procfs symlink before its second
# stat sample and require the identity recheck to reject the replacement image.
write_stat 123 92
ADG_TEST_REUSE_DURING_EXE_LOOKUP=0
ADG_TEST_EXEC_CHANGE_AFTER_FIRST=1
export ADG_TEST_REUSE_DURING_EXE_LOOKUP ADG_TEST_EXEC_CHANGE_AFTER_FIRST
printf '0\n' > "$ADG_TEST_EXE_LOOKUP_COUNT"
if adg_process_identity 123 >/dev/null; then
  fail "execve during argv validation was accepted with unchanged start_time"
else
  status=$?
fi
[ "$status" -eq 3 ] || fail "execve race returned $status instead of definite image-mismatch status 3"
[ "$(cat "$ADG_TEST_EXE_LOOKUP_COUNT")" -eq 2 ] || fail "final executable stat recheck did not run"
[ "$(awk '{print $NF}' "$ADG_PROC_ROOT/123/stat")" = 92 ] ||
  fail "execve-race start_time fixture was not installed"
ADG_TEST_EXEC_CHANGE_AFTER_FIRST=0
# execve() may keep the same PID generation and executable inode while
# replacing only argv. Mutate cmdline at the second executable sample; the
# final argv revalidation must reject the stale invocation snapshot.
write_stat 123 93
ln -sfn "$ADG_EXECUTABLE" "$ADG_PROC_ROOT/123/exe"
printf '%s\000-c\000%s\000-w\000%s\000-v\000' \
  "${ADG_EXECUTABLE##*/}" "$ADG_CONFIG_FILE" "$ADG_WORKDIR" > "$ADG_PROC_ROOT/123/cmdline"
ADG_TEST_ARGV_CHANGE_AFTER_SECOND=1
export ADG_TEST_ARGV_CHANGE_AFTER_SECOND
printf '0\n' > "$ADG_TEST_EXE_LOOKUP_COUNT"
if adg_process_identity 123 >/dev/null; then
  fail "same-inode execve argv replacement after final executable stat was accepted"
else
  status=$?
fi
[ "$status" -eq 3 ] || fail "argv replacement returned $status instead of definite argv-mismatch status 3"
[ "$(cat "$ADG_TEST_EXE_LOOKUP_COUNT")" -eq 2 ] || fail "final executable stat did not precede argv replacement"
[ "$(/usr/bin/readlink "$ADG_PROC_ROOT/123/exe")" = "$ADG_EXECUTABLE" ] ||
  fail "same-inode argv race unexpectedly changed the executable target"
grep -Fq "$TMP_DIR/decoy.yml" "$ADG_PROC_ROOT/123/cmdline" ||
  fail "same-inode argv race did not replace the command line"
ADG_TEST_ARGV_CHANGE_AFTER_SECOND=0
export ADG_TEST_ARGV_CHANGE_AFTER_SECOND
printf '%s\000-c\000%s\000-w\000%s\000-v\000' \
  "${ADG_EXECUTABLE##*/}" "$ADG_CONFIG_FILE" "$ADG_WORKDIR" > "$ADG_PROC_ROOT/123/cmdline"
write_stat 123 93
echo "AdGuardHome same-inode execve argv replacement is rejected: PASS"

ln -sfn "$ADG_EXECUTABLE" "$ADG_PROC_ROOT/123/exe"
write_stat 123 91
export ADG_TEST_EXEC_CHANGE_AFTER_FIRST
[ ! -e "$TMP_DIR/readlink-called" ] || fail "production process identity invoked readlink"
echo "AdGuardHome process identity uses BusyBox stat %N without the disabled applet: PASS"

# The procfs PID field must agree with the directory name; do not accept a
# stale/mismatched stat record during a PID reuse race.
printf '%s (renamed worker) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 97\n' \
  > "$TMP_DIR/mismatched.stat"
mkdir -p "$ADG_PROC_ROOT/124"
cat "$TMP_DIR/mismatched.stat" > "$ADG_PROC_ROOT/124/stat"
if adg_read_process_snapshot 124 >/dev/null 2>&1; then
  fail "process snapshot accepted a stat record with a mismatched PID"
else
  snapshot_status=$?
fi
[ "$snapshot_status" -eq 2 ] || fail "mismatched stat PID returned status $snapshot_status"
write_stat_named 124 'renamed worker)' S 6 94

# A syntactically decimal but zero field-22 value is not a process generation.
# The parser must preserve UNKNOWN instead of publishing an identity token.
mkdir -p "$ADG_PROC_ROOT/129"
write_stat 129 0
if adg_read_process_snapshot 129 >/dev/null 2>&1; then
  fail "process snapshot accepted a zero start_time generation"
else
  zero_start_status=$?
fi
[ "$zero_start_status" -eq 2 ] ||
  fail "zero start_time returned status $zero_start_status instead of UNKNOWN"
rm -rf "$ADG_PROC_ROOT/129"
echo "AdGuardHome zero process start_time fails closed: PASS"

# Process inventory must work when ash omits CONFIG_ASH_CMDCMD. ls, awk and
# grep remain external applets and are validated by their real invocations.
# A daemon may change its task comm (PR_SET_NAME). It must still be
# discovered by executable identity and exact argv, while zombies/kernel
# threads are excluded only after a stable no-userspace procfs snapshot.
mkdir -p "$ADG_PROC_ROOT/124" "$ADG_PROC_ROOT/125" "$ADG_PROC_ROOT/126" "$ADG_PROC_ROOT/127"
write_stat_named 124 'renamed worker)' S 6 94
ln -s "$ADG_EXECUTABLE" "$ADG_PROC_ROOT/124/exe"
printf '%s\000-c\000%s\000-w\000%s\000-v\000' \
  "AdGuardHome" "$ADG_CONFIG_FILE" "$ADG_WORKDIR" > "$ADG_PROC_ROOT/124/cmdline"
write_stat_named 125 'kworker/0:1' S 2097152 95
write_stat_named 126 'retired service' Z 6 96
write_stat_named 127 'foreign user task' S 6 97
(
  command() { return 127; }
  if adg_process_scan_once 123; then
    :
  else
    scan_status=$?
    fail "procfs inventory failed without command builtin (status=$scan_status, pids=$adg_process_pids)"
  fi
  [ "$adg_process_pids" = "123 124" ] ||
    fail "procfs scan trusted mutable comm or failed to skip validated kernel/zombie tasks: $adg_process_pids"
)
echo "AdGuardHome procfs inventory ignores mutable comm and safely excludes no-image tasks: PASS"

# A later live procfs entry may be unreadable/malformed after earlier daemons
# have matched. UNKNOWN must not expose the verified prefix as a partial set.
mkdir -p "$ADG_PROC_ROOT/128"
printf '128 (truncated-stat) S 1 2\n' > "$ADG_PROC_ROOT/128/stat"
if adg_process_scan_once 123; then
  fail "malformed later procfs entry was accepted as a complete inventory"
else
  early_unknown_status=$?
fi
[ "$early_unknown_status" -eq 2 ] &&
[ -z "$adg_process_pids" ] &&
[ -z "$adg_process_ids" ] ||
  fail "early UNKNOWN exposed a partial AdGuardHome process snapshot (status=$early_unknown_status, pids=$adg_process_pids, ids=$adg_process_ids)"
rm -rf "$ADG_PROC_ROOT/128"

# A pidof parse/transport failure after a previous successful state must clear
# any retained process identity before returning UNKNOWN.
adg_process_pids="123 124"
adg_process_ids="123:90 124:94"
pidof() { printf '%s\n' invalid-pid; return 0; }
if adg_process_state; then
  fail "malformed pidof output was accepted"
else
  malformed_pidof_status=$?
fi
[ "$malformed_pidof_status" -eq 2 ] &&
[ -z "$adg_process_pids" ] &&
[ -z "$adg_process_ids" ] ||
  fail "UNKNOWN pidof result retained an earlier AdGuardHome process snapshot"
pidof() { return 1; }
echo "AdGuardHome UNKNOWN inventory never publishes partial or stale process snapshots: PASS"

# The first matching PID may be reused after its per-PID identity checks while
# the scanner is still validating a later directory. Do not publish that stale
# early snapshot as RUNNING; the full-inventory recheck must return UNKNOWN.
ADG_TEST_CHANGE_EARLY_PID_ON_LATER_UID=1
ADG_TEST_LATE_SCAN_TRIGGER="$TMP_DIR/later-pid-uid-read"
export ADG_TEST_CHANGE_EARLY_PID_ON_LATER_UID ADG_TEST_LATE_SCAN_TRIGGER
write_stat 123 90
write_stat_named 124 'renamed worker)' S 6 94
pidof() { return 1; }
if adg_process_state; then
  fail "procfs inventory published an early PID after it was reused during the full scan"
else
  late_scan_status=$?
fi
[ "$late_scan_status" -eq 2 ] &&
[ -e "$ADG_TEST_LATE_SCAN_TRIGGER" ] &&
[ "$(awk '{print $NF}' "$ADG_PROC_ROOT/123/stat")" = 98 ] &&
[ -z "$adg_process_pids" ] &&
[ -z "$adg_process_ids" ] ||
  fail "full-scan PID-generation revalidation did not fail closed with an unpublished process set"
echo "AdGuardHome procfs full-scan PID-generation revalidation: PASS"
ADG_TEST_CHANGE_EARLY_PID_ON_LATER_UID=0
write_stat 123 91

# A candidate may be replaced by an unrelated executable while a later PID is
# inspected. A complete, definite non-match must be skipped, not turn the
# remaining verified AdGuardHome process into UNKNOWN.
ADG_TEST_REPLACE_EARLY_PID_ON_LATER_UID=1
ADG_TEST_UNRELATED_SCAN_TRIGGER="$TMP_DIR/unrelated-pid-reuse"
export ADG_TEST_REPLACE_EARLY_PID_ON_LATER_UID ADG_TEST_UNRELATED_SCAN_TRIGGER
write_stat 123 91
ln -sfn "$ADG_EXECUTABLE" "$ADG_PROC_ROOT/123/exe"
printf '%s\000-c\000%s\000-w\000%s\000-v\000' \
  "${ADG_EXECUTABLE##*/}" "$ADG_CONFIG_FILE" "$ADG_WORKDIR" > "$ADG_PROC_ROOT/123/cmdline"
write_stat_named 124 'renamed worker)' S 6 94
if adg_process_state; then
  unrelated_scan_status=0
else
  unrelated_scan_status=$?
fi
[ "$unrelated_scan_status" -eq 0 ] &&
[ -e "$ADG_TEST_UNRELATED_SCAN_TRIGGER" ] &&
[ "$(/usr/bin/readlink "$ADG_PROC_ROOT/123/exe")" = "$TMP_DIR/replacement/AdGuardHome" ] &&
[ "$adg_process_pids" = "124" ] &&
[ "$adg_process_ids" = "124:94" ] ||
  fail "definite nonmatching PID reuse did not preserve only the remaining verified daemon"
echo "AdGuardHome full-scan skips definite unrelated PID reuse and retains other verified identities: PASS"
ADG_TEST_REPLACE_EARLY_PID_ON_LATER_UID=0
ln -sfn "$ADG_EXECUTABLE" "$ADG_PROC_ROOT/123/exe"
write_stat 123 91
printf '%s\000-c\000%s\000-w\000%s\000-v\000' \
  "${ADG_EXECUTABLE##*/}" "$ADG_CONFIG_FILE" "$ADG_WORKDIR" > "$ADG_PROC_ROOT/123/cmdline"

# The production lock must live in a boot-provisioned private namespace,
# never in sticky /tmp or the world-writable /var/run directory.
[ "$(adg_lifecycle_lock_path)" = "/var/lock/adguardhome/lifecycle.lock" ] ||
  fail "AdGuardHome lifecycle lock path is not the private /var/lock namespace"
if grep -Fq '/tmp/.adguardhome.lifecycle.lock' "$SCRIPT"; then
  fail "AdGuardHome lifecycle lock still uses squattable /tmp"
fi

# Model the root-created 0700 child directory provisioned by PID 1.
ADG_TEST_LOCK_DIR="$TMP_DIR/adguardhome-lock"
mkdir "$ADG_TEST_LOCK_DIR"
chmod 700 "$ADG_TEST_LOCK_DIR"
ADG_TEST_LOCK="$ADG_TEST_LOCK_DIR/lifecycle.lock"
adg_lifecycle_lock_path() { printf '%s\n' "$ADG_TEST_LOCK"; }
logger() { :; }
[ "$(adg_lifecycle_lock_path)" = "$ADG_TEST_LOCK" ] ||
  fail "lifecycle lock path fixture did not return the exact path"
adg_lifecycle_lock_prepare "$ADG_TEST_LOCK" ||
  fail "private root-owned lifecycle lock directory was rejected"
[ -f "$ADG_TEST_LOCK" ] && [ ! -L "$ADG_TEST_LOCK" ] ||
  fail "private lifecycle lock inode was not created as a regular file"
[ "$(stat -c '%a' "$ADG_TEST_LOCK")" = 600 ] ||
  fail "private lifecycle lock inode is not mode 0600"

# Sticky /tmp protects unlinking existing files, but not first-writer squatting.
ADG_TEST_STICKY_DIR="$TMP_DIR/adguardhome-sticky"
mkdir "$ADG_TEST_STICKY_DIR"
chmod 1777 "$ADG_TEST_STICKY_DIR"
ADG_TEST_STICKY_LOCK="$ADG_TEST_STICKY_DIR/lifecycle.lock"
if adg_lifecycle_lock_prepare "$ADG_TEST_STICKY_LOCK"; then
  fail "sticky world-writable lifecycle lock directory accepted a first-writer squat"
fi
[ ! -e "$ADG_TEST_STICKY_LOCK" ] && [ ! -L "$ADG_TEST_STICKY_LOCK" ] ||
  fail "rejected sticky-directory lock was nevertheless created"

adg_lifecycle_locked_action() { [ "$1" = start ]; }
(
  command() { return 127; }
  adg_lifecycle_lock_run start 0 || fail "lifecycle lock required the optional command builtin"
)
(
  flock() { return 127; }
  if adg_lifecycle_lock_execute "$ADG_TEST_LOCK" 0 adg_lifecycle_locked_action start; then
    fail "lifecycle lock accepted a missing flock applet"
  else
    missing_flock_status=$?
  fi
  [ "$missing_flock_status" -eq 127 ] || fail "missing flock status changed to $missing_flock_status"
  if ( : >&9 ) 2>/dev/null; then fail "FD 9 leaked after missing flock"; fi
)
[ "$(cat "$ADG_PROC_ROOT/123/stat" | awk '{print $NF}')" = 91 ] ||
  fail "restored PID-reuse start_time fixture was not preserved"

echo "AdGuardHome start_time is sampled before and after executable/argv validation: PASS"

# Restart configuration and workdir preflight must complete before any traffic
# teardown or daemon stop; the same validated snapshot is reused by the start.
(
  set -- check
  . "$SCRIPT" >/dev/null
  set --

  ADG_TEST_RESTART_BIN="$TMP_DIR/adguardhome-restart-bin"
  ADG_TEST_RESTART_MARKER="$TMP_DIR/adguardhome-restart-started"
  mkdir -p "$ADG_TEST_RESTART_BIN"
  cat > "$ADG_TEST_RESTART_BIN/AdGuardHome" <<'MOCK'
#!/bin/sh
printf '%s\n' "$*" > "$ADG_TEST_RESTART_MARKER"
MOCK
  chmod 755 "$ADG_TEST_RESTART_BIN/AdGuardHome"
  PATH="$ADG_TEST_RESTART_BIN:$PATH"
  export PATH ADG_TEST_RESTART_MARKER
  ADG_CONFIG_FILE="$TMP_DIR/restart-adg.sh"
  ADG_WORKDIR="$TMP_DIR/restart-work"
  ADG_PROC_ROOT="$TMP_DIR/restart-proc"
  ADG_EXECUTABLE="$ADG_TEST_RESTART_BIN/AdGuardHome"
  export ADG_CONFIG_FILE ADG_WORKDIR ADG_PROC_ROOT ADG_EXECUTABLE

  ADG_TEST_FAIL_STAGE=
  ADG_TEST_CONFIG_READS=0
  ADG_TEST_REDIRECT_READS=0
  ADG_TEST_WORKDIR_READS=0
  ADG_TEST_CLEAR_CALLS=0
  ADG_TEST_DEL_CALLS=0
  ADG_TEST_STOP_CALLS=0
  ADG_TEST_SET_IPTABLE_CALLS=0
  ADG_TEST_CHANGE_DNS_CALLS=0
  adg_read_enable_state() { adg_enable_value=1; return 0; }
  logger() { :; }
  getconfig() {
    ADG_TEST_CONFIG_READS=$((ADG_TEST_CONFIG_READS + 1))
    [ "$ADG_TEST_FAIL_STAGE" != config ] || return 1
    adg_file="$ADG_CONFIG_FILE"
    return 0
  }
  adg_read_redirect_mode() {
    ADG_TEST_REDIRECT_READS=$((ADG_TEST_REDIRECT_READS + 1))
    [ "$ADG_TEST_FAIL_STAGE" != redirect ] || return 22
    adg_redirect_mode=2
    return 0
  }
  adg_prepare_workdir() {
    ADG_TEST_WORKDIR_READS=$((ADG_TEST_WORKDIR_READS + 1))
    [ "$ADG_TEST_FAIL_STAGE" != workdir ] || return 1
    return 0
  }
  adg_process_state() { return 1; }
  clear_iptable() { ADG_TEST_CLEAR_CALLS=$((ADG_TEST_CLEAR_CALLS + 1)); return 0; }
  del_dns() { ADG_TEST_DEL_CALLS=$((ADG_TEST_DEL_CALLS + 1)); return 0; }
  adg_stop_daemon() { ADG_TEST_STOP_CALLS=$((ADG_TEST_STOP_CALLS + 1)); return 0; }
  set_iptable() {
    [ "$adg_start_redirect_snapshot" = 1 ] && [ "$adg_redirect_mode" = 2 ] || \
      fail "restart did not reuse its preflight redirect snapshot for firewall setup"
    ADG_TEST_SET_IPTABLE_CALLS=$((ADG_TEST_SET_IPTABLE_CALLS + 1))
    return 0
  }
  change_dns() {
    [ "$adg_start_redirect_snapshot" = 1 ] && [ "$adg_redirect_mode" = 2 ] || \
      fail "restart did not reuse its preflight redirect snapshot for resolver setup"
    ADG_TEST_CHANGE_DNS_CALLS=$((ADG_TEST_CHANGE_DNS_CALLS + 1))
    return 0
  }
  adg_wait_started() {
    [ "$adg_start_redirect_snapshot" = 1 ] && [ "$adg_redirect_mode" = 2 ] || \
      fail "daemon startup ran without the preflight redirect snapshot"
    return 0
  }

  # Executable mode is not part of procfs identity. A running daemon
  # can still match the expected inode after chmod removes execute permission,
  # so restart must reject the replacement before config or traffic teardown.
  ADG_TEST_NONEXEC_BIN="$TMP_DIR/non-executable/AdGuardHome"
  mkdir -p "$TMP_DIR/non-executable"
  : > "$ADG_TEST_NONEXEC_BIN"
  chmod 644 "$ADG_TEST_NONEXEC_BIN"
  for ADG_EXECUTABLE in "$TMP_DIR/missing/AdGuardHome" "$ADG_TEST_NONEXEC_BIN"; do
    ADG_TEST_CONFIG_READS=0
    ADG_TEST_REDIRECT_READS=0
    ADG_TEST_WORKDIR_READS=0
    ADG_TEST_CLEAR_CALLS=0
    ADG_TEST_DEL_CALLS=0
    ADG_TEST_STOP_CALLS=0
    ADG_TEST_SET_IPTABLE_CALLS=0
    ADG_TEST_CHANGE_DNS_CALLS=0
    adg_restart_preflight_ready=0
    adg_start_redirect_snapshot=0
    if adg_lifecycle_locked_action restart; then
      fail "restart accepted unavailable executable $ADG_EXECUTABLE"
    else
      ADG_TEST_FAILURE_STATUS=$?
    fi
    [ "$ADG_TEST_FAILURE_STATUS" -eq 127 ] &&
    [ "$ADG_TEST_CONFIG_READS" -eq 0 ] &&
    [ "$ADG_TEST_REDIRECT_READS" -eq 0 ] &&
    [ "$ADG_TEST_WORKDIR_READS" -eq 0 ] &&
    [ "$ADG_TEST_CLEAR_CALLS" -eq 0 ] &&
    [ "$ADG_TEST_DEL_CALLS" -eq 0 ] &&
    [ "$ADG_TEST_STOP_CALLS" -eq 0 ] &&
    [ "$ADG_TEST_SET_IPTABLE_CALLS" -eq 0 ] &&
    [ "$ADG_TEST_CHANGE_DNS_CALLS" -eq 0 ] &&
    [ "$adg_restart_preflight_ready" -eq 0 ] &&
    [ "$adg_start_redirect_snapshot" -eq 0 ] ||
      fail "restart touched config, traffic or daemon before executable preflight failure"
  done

  ADG_EXECUTABLE="$ADG_TEST_NONEXEC_BIN"
  ADG_TEST_CONFIG_READS=0
  ADG_TEST_REDIRECT_READS=0
  ADG_TEST_WORKDIR_READS=0
  ADG_TEST_CLEAR_CALLS=0
  ADG_TEST_DEL_CALLS=0
  ADG_TEST_STOP_CALLS=0
  ADG_TEST_SET_IPTABLE_CALLS=0
  ADG_TEST_CHANGE_DNS_CALLS=0
  if start_adg; then
    fail "direct start accepted a non-executable AdGuardHome binary"
  else
    ADG_TEST_FAILURE_STATUS=$?
  fi
  [ "$ADG_TEST_FAILURE_STATUS" -eq 127 ] &&
  [ "$ADG_TEST_CONFIG_READS" -eq 0 ] &&
  [ "$ADG_TEST_REDIRECT_READS" -eq 0 ] &&
  [ "$ADG_TEST_WORKDIR_READS" -eq 0 ] &&
  [ "$ADG_TEST_SET_IPTABLE_CALLS" -eq 0 ] &&
  [ "$ADG_TEST_CHANGE_DNS_CALLS" -eq 0 ] ||
    fail "direct start mutated config or traffic before executable preflight"
  ADG_EXECUTABLE="$ADG_TEST_RESTART_BIN/AdGuardHome"

  for ADG_TEST_FAIL_STAGE in config redirect workdir; do
    ADG_TEST_CONFIG_READS=0
    ADG_TEST_REDIRECT_READS=0
    ADG_TEST_WORKDIR_READS=0
    ADG_TEST_CLEAR_CALLS=0
    ADG_TEST_DEL_CALLS=0
    ADG_TEST_STOP_CALLS=0
    ADG_TEST_SET_IPTABLE_CALLS=0
    ADG_TEST_CHANGE_DNS_CALLS=0
    adg_restart_preflight_ready=0
    adg_start_redirect_snapshot=0
    if adg_lifecycle_locked_action restart; then
      fail "restart accepted a failing $ADG_TEST_FAIL_STAGE preflight"
    else
      ADG_TEST_FAILURE_STATUS=$?
    fi
    case "$ADG_TEST_FAIL_STAGE" in
      redirect) [ "$ADG_TEST_FAILURE_STATUS" -eq 22 ] || fail "redirect-preflight errno was not preserved" ;;
      *) [ "$ADG_TEST_FAILURE_STATUS" -eq 1 ] || fail "$ADG_TEST_FAIL_STAGE preflight returned the wrong status" ;;
    esac
    [ "$ADG_TEST_CLEAR_CALLS" -eq 0 ] &&
    [ "$ADG_TEST_DEL_CALLS" -eq 0 ] &&
    [ "$ADG_TEST_STOP_CALLS" -eq 0 ] &&
    [ "$ADG_TEST_SET_IPTABLE_CALLS" -eq 0 ] &&
    [ "$ADG_TEST_CHANGE_DNS_CALLS" -eq 0 ] &&
    [ "$adg_restart_preflight_ready" -eq 0 ] &&
    [ "$adg_start_redirect_snapshot" -eq 0 ] ||
      fail "restart touched traffic or the daemon after $ADG_TEST_FAIL_STAGE preflight failure"
  done

  ADG_TEST_FAIL_STAGE=
  ADG_TEST_CONFIG_READS=0
  ADG_TEST_REDIRECT_READS=0
  ADG_TEST_WORKDIR_READS=0
  ADG_TEST_CLEAR_CALLS=0
  ADG_TEST_DEL_CALLS=0
  ADG_TEST_STOP_CALLS=0
  ADG_TEST_SET_IPTABLE_CALLS=0
  ADG_TEST_CHANGE_DNS_CALLS=0
  rm -f "$ADG_TEST_RESTART_MARKER"
  adg_lifecycle_locked_action restart || fail "restart with valid preflight did not complete"
  ADG_TEST_START_PID=$!
  wait "$ADG_TEST_START_PID"
  [ "$ADG_TEST_CONFIG_READS" -eq 1 ] &&
  [ "$ADG_TEST_REDIRECT_READS" -eq 1 ] &&
  [ "$ADG_TEST_WORKDIR_READS" -eq 1 ] &&
  [ "$ADG_TEST_CLEAR_CALLS" -eq 1 ] &&
  [ "$ADG_TEST_DEL_CALLS" -eq 1 ] &&
  [ "$ADG_TEST_STOP_CALLS" -eq 1 ] &&
  [ "$ADG_TEST_SET_IPTABLE_CALLS" -eq 1 ] &&
  [ "$ADG_TEST_CHANGE_DNS_CALLS" -eq 1 ] &&
  [ "$adg_start_redirect_snapshot" -eq 0 ] &&
  [ "$adg_restart_preflight_ready" -eq 0 ] &&
  [ "$adg_stop_redirect_mode" -eq 2 ] &&
  [ -s "$ADG_TEST_RESTART_MARKER" ] ||
    fail "successful restart reread config or failed to reuse its single preflight snapshot"
)
echo "AdGuardHome restart preflight preserves the healthy daemon on config/redirect/workdir errors: PASS"

