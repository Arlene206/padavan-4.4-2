#!/bin/sh
set -eu
TEST_ROOT=$(mktemp -d /tmp/dropbear-lifecycle.XXXXXX)
trap 'rm -rf "$TEST_ROOT"' EXIT HUP INT TERM
TEST_PROC_ROOT="$TEST_ROOT/proc"
TEST_BIN="$TEST_ROOT/dropbear"
TEST_FUNCTIONS="$TEST_ROOT/functions.sh"
TEST_SIGNALS="$TEST_ROOT/signals"
mkdir -p "$TEST_PROC_ROOT"
: > "$TEST_BIN"; chmod 755 "$TEST_BIN"; : > "$TEST_SIGNALS"
DROPBEAR_PROC_ROOT="$TEST_PROC_ROOT"
DROPBEAR_BIN="$TEST_BIN"
DROPBEAR_STORAGE_DIR="$TEST_ROOT/storage"
DROPBEAR_KEYGEN_BIN="$TEST_ROOT/dropbearkey"
TEST_KEYGEN_LOG="$TEST_ROOT/keygen.log"
TEST_KEY_PARSE_LOG="$TEST_ROOT/key-parse.log"
TEST_KEYGEN_FAIL_TYPE=""
export DROPBEAR_PROC_ROOT DROPBEAR_BIN DROPBEAR_STORAGE_DIR DROPBEAR_KEYGEN_BIN TEST_KEYGEN_LOG TEST_KEY_PARSE_LOG TEST_KEYGEN_FAIL_TYPE
cat > "$DROPBEAR_KEYGEN_BIN" <<'EOF'
#!/bin/sh
case "$1" in
	-t)
		[ "$#" -eq 4 ] && [ "$3" = "-f" ] || exit 64
		printf '%s %s\n' "$2" "$4" >> "$TEST_KEYGEN_LOG" || exit 1
		if [ "${TEST_KEYGEN_FAIL_TYPE:-}" = "$2" ]; then
			printf 'partial:%s\n' "$2" > "$4" || exit 1
			exit 73
		fi
		printf 'generated:%s\n' "$2" > "$4" || exit 1
		;;
	-y)
		[ "$#" -eq 3 ] && [ "$2" = "-f" ] || exit 64
		printf '%s\n' "$3" >> "$TEST_KEY_PARSE_LOG" || exit 1
		[ -s "$3" ] || exit 1
		IFS= read -r key_data < "$3" || exit 1
		case "$key_data" in original-*|generated:*) exit 0 ;; *) exit 1 ;; esac
		;;
	*) exit 64 ;;
esac
EOF
chmod 755 "$DROPBEAR_KEYGEN_BIN"
SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
SOURCE="$SCRIPT_DIR/../sshd.sh"
sed '/^action_status=0$/,$d' "$SOURCE" > "$TEST_FUNCTIONS"
. "$TEST_FUNCTIONS"
logger() { :; }
func_log() { :; }
DROPBEAR_TEST_SLEEP_COUNT="$TEST_ROOT/sleep-count"
DROPBEAR_TEST_LATE_MARKER="$TEST_ROOT/late-child-created"
sleep()
{
	if [ -n "${DROPBEAR_TEST_LATE_AFTER_SLEEP:-}" ]; then
		dropbear_test_sleep_count=$(cat "$DROPBEAR_TEST_SLEEP_COUNT") || return 1
		dropbear_test_sleep_count=$((dropbear_test_sleep_count + 1))
		printf '%s\n' "$dropbear_test_sleep_count" > "$DROPBEAR_TEST_SLEEP_COUNT" || return 1
		if [ "$dropbear_test_sleep_count" -eq "$DROPBEAR_TEST_LATE_AFTER_SLEEP" ] &&
		   [ ! -e "$DROPBEAR_TEST_LATE_MARKER" ]; then
			make_proc "$DROPBEAR_TEST_LATE_PID" dropbear "$TEST_BIN" "$DROPBEAR_TEST_LATE_START"
			: > "$DROPBEAR_TEST_LATE_MARKER" || return 1
		fi
	fi
	return 0
}
TEST_TERM_STUCK=0; TEST_SIGNAL_FAILURE=0; TEST_KILLALL_CALLS=0
killall() { TEST_KILLALL_CALLS=$((TEST_KILLALL_CALLS + 1)); return 99; }
: > "$TEST_KEYGEN_LOG"
kill() {
  [ "$#" -eq 2 ] || return 1
  printf '%s %s\n' "$1" "$2" >> "$TEST_SIGNALS"
  case "$1" in
    -TERM)
      [ "$TEST_SIGNAL_FAILURE" -eq 0 ] || return 77
      if [ "$TEST_TERM_STUCK" -eq 0 ]; then rm -rf "$TEST_PROC_ROOT/$2"; fi
      ;;
    -KILL) rm -rf "$TEST_PROC_ROOT/$2" ;;
    *) return 1 ;;
  esac
  return 0
}
fail() { echo "FAIL: $*" >&2; exit 1; }

# The procfs inventory can stat a regular file after its execute bit is
# removed, report ABSENT, and otherwise proceed into storage/key mutation.
# Reject that unusable daemon image before preparing persistent host keys.
DROPBEAR_TEST_NONEXEC_BIN="$TEST_ROOT/non-executable-dropbear"
: > "$DROPBEAR_TEST_NONEXEC_BIN"
chmod 644 "$DROPBEAR_TEST_NONEXEC_BIN"
dropbear_bin="$DROPBEAR_TEST_NONEXEC_BIN"
: > "$TEST_KEYGEN_LOG"
if func_start >/dev/null 2>&1; then
	fail "start accepted a non-executable Dropbear image"
else
	dropbear_start_status=$?
fi
[ "$dropbear_start_status" -eq 127 ] || fail "non-executable Dropbear returned status $dropbear_start_status instead of 127"
[ ! -e "$DROPBEAR_STORAGE_DIR" ] || fail "non-executable Dropbear created persistent storage"
[ ! -s "$TEST_KEYGEN_LOG" ] || fail "non-executable Dropbear generated host keys"
dropbear_bin="$TEST_BIN"

# Owner and hard-link metadata must be checked before a private key is parsed
# or chmodded: a foreign owner can rewrite its own mode-0600 file.
DROPBEAR_TEST_KEY_DIR="$TEST_ROOT/key-owner"
mkdir -p "$DROPBEAR_TEST_KEY_DIR"
DROPBEAR_TEST_KEY_PATH="$DROPBEAR_TEST_KEY_DIR/host_key"
DROPBEAR_TEST_KEY_OWNER=$(id -u)
DROPBEAR_TEST_KEY_STAT_FAIL=0
DROPBEAR_TEST_KEY_METADATA=
DROPBEAR_TEST_REUSE_PID=
DROPBEAR_TEST_REUSE_CALL=0
DROPBEAR_TEST_REUSE_COUNT_FILE="$TEST_ROOT/dropbear-reuse-count"
DROPBEAR_TEST_DELETED_PID=
DROPBEAR_TEST_DELETED_PATH=
DROPBEAR_TEST_DELETED_PATH_SWITCH=0
DROPBEAR_TEST_DELETED_PATH_LOOKUPS_FILE="$TEST_ROOT/dropbear-deleted-path-lookups"
printf '0\n' > "$DROPBEAR_TEST_DELETED_PATH_LOOKUPS_FILE"
DROPBEAR_TEST_REUSE_START=
DROPBEAR_TEST_REUSE_FINAL_START=
DROPBEAR_TEST_SCAN_ON_EXEC=0
DROPBEAR_TEST_SCAN_TRIGGERED="$TEST_ROOT/dropbear-scan-reuse-triggered"
TEST_REAL_STAT=$(command -v stat) || {
	echo "host stat utility is required for the Dropbear fixture" >&2
	exit 1
}
TEST_REAL_READLINK=$(command -v readlink) || {
	echo "host readlink utility is required for the Dropbear fixture" >&2
	exit 1
}
readlink()
{
	if [ "${1:-}" = "-f" ]; then
		"$TEST_REAL_READLINK" "$@"
		return $?
	fi
	if [ -n "$DROPBEAR_TEST_DELETED_PID" ] &&
	   [ "$1" = "$TEST_PROC_ROOT/$DROPBEAR_TEST_DELETED_PID/exe" ]; then
		if [ "$DROPBEAR_TEST_DELETED_PATH_SWITCH" -eq 1 ]; then
			dropbear_test_link_lookups=$(cat "$DROPBEAR_TEST_DELETED_PATH_LOOKUPS_FILE") || return 1
			dropbear_test_link_lookups=$((dropbear_test_link_lookups + 1))
			printf '%s\n' "$dropbear_test_link_lookups" > "$DROPBEAR_TEST_DELETED_PATH_LOOKUPS_FILE" || return 1
			if [ "$dropbear_test_link_lookups" -gt 1 ]; then
				printf '%s\n' "$TEST_ROOT/unrelated-executable (deleted)"
			else
				printf '%s\n' "$DROPBEAR_TEST_DELETED_PATH"
			fi
		else
			printf '%s\n' "$DROPBEAR_TEST_DELETED_PATH"
		fi
		return 0
	fi
	"$TEST_REAL_READLINK" "$@"
}
stat()
{
	if [ "$1" = "-L" ] && [ "$2" = "-c" ] && [ "$3" = "%d:%i" ] &&
	   [ "${DROPBEAR_TEST_SCAN_ON_EXEC:-0}" = 1 ] &&
	   [ "$4" = "$TEST_PROC_ROOT/124/exe" ] &&
	   [ ! -e "$DROPBEAR_TEST_SCAN_TRIGGERED" ]; then
		: > "$DROPBEAR_TEST_SCAN_TRIGGERED"
		printf '%s (dropbear) S 1 1 1 0 -1 0 0 0 0 0 0 0 0 0 0 0 1 0 %s\n' 123 13003 > "$TEST_PROC_ROOT/123/stat"
	fi
	if [ "$1" = "-c" ] && [ "$2" = "%u:%h" ] && [ "$3" = "$DROPBEAR_TEST_KEY_PATH" ]; then
		[ "$DROPBEAR_TEST_KEY_STAT_FAIL" -eq 0 ] || return 74
		if [ -n "$DROPBEAR_TEST_KEY_METADATA" ]; then
			printf '%s\n' "$DROPBEAR_TEST_KEY_METADATA"
		else
			actual_links=$("$TEST_REAL_STAT" -c '%h' "$3") || return $?
			printf '%s:%s\n' "$DROPBEAR_TEST_KEY_OWNER" "$actual_links"
		fi
		return 0
	fi
	if [ "$1" = "-L" ] && [ "$2" = "-c" ] && [ "$3" = "%d:%i" ] &&
	   [ -n "$DROPBEAR_TEST_REUSE_PID" ] &&
	   [ "$4" = "$TEST_PROC_ROOT/$DROPBEAR_TEST_REUSE_PID/exe" ]; then
		DROPBEAR_TEST_REUSE_COUNT=$(cat "$DROPBEAR_TEST_REUSE_COUNT_FILE" 2>/dev/null || echo 0)
		DROPBEAR_TEST_REUSE_COUNT=$((DROPBEAR_TEST_REUSE_COUNT + 1))
		printf '%s\n' "$DROPBEAR_TEST_REUSE_COUNT" > "$DROPBEAR_TEST_REUSE_COUNT_FILE"
		if [ "$DROPBEAR_TEST_REUSE_COUNT" -eq "$DROPBEAR_TEST_REUSE_CALL" ]; then
			# Swap to a same-binary Dropbear generation while stat resolves
			# /proc/PID/exe, then publish unrelated comm before the after-read.
			printf '%s (dropbear) S 1 1 1 0 -1 0 0 0 0 0 0 0 0 0 0 0 1 0 %s\n' \
				"$DROPBEAR_TEST_REUSE_PID" "$DROPBEAR_TEST_REUSE_START" \
				> "$TEST_PROC_ROOT/$DROPBEAR_TEST_REUSE_PID/stat"
			ln -sfn "$TEST_BIN" "$TEST_PROC_ROOT/$DROPBEAR_TEST_REUSE_PID/exe"
			DROPBEAR_TEST_REUSE_EXE=$("$TEST_REAL_STAT" "$@") || return $?
			printf '%s (unrelated) S 1 1 1 0 -1 0 0 0 0 0 0 0 0 0 0 0 1 0 %s\n' \
				"$DROPBEAR_TEST_REUSE_PID" "$DROPBEAR_TEST_REUSE_FINAL_START" \
				> "$TEST_PROC_ROOT/$DROPBEAR_TEST_REUSE_PID/stat"
			printf '%s\n' "$DROPBEAR_TEST_REUSE_EXE"
			return 0
		fi
	fi
	"$TEST_REAL_STAT" "$@"
}
printf 'original-owner-fixture\n' > "$DROPBEAR_TEST_KEY_PATH"
chmod 644 "$DROPBEAR_TEST_KEY_PATH"
func_key_owner_check "$DROPBEAR_TEST_KEY_PATH" ||
	fail "rejected a host key owned by the current effective UID"

: > "$TEST_KEY_PARSE_LOG"
func_validate_key owner-test "$DROPBEAR_TEST_KEY_PATH" ||
	fail "func_validate_key rejected a current-UID host key"
[ "$(cat "$TEST_KEY_PARSE_LOG")" = "$DROPBEAR_TEST_KEY_PATH" ] ||
	fail "func_validate_key did not invoke the key parser for a trusted key"

: > "$TEST_KEY_PARSE_LOG"
func_ensure_key owner-test "$DROPBEAR_TEST_KEY_PATH" ||
	fail "func_ensure_key rejected a current-UID host key"
[ "$("$TEST_REAL_STAT" -c '%a' "$DROPBEAR_TEST_KEY_PATH")" = "600" ] ||
	fail "func_ensure_key did not restrict a trusted host key"
[ "$(cat "$TEST_KEY_PARSE_LOG")" = "$DROPBEAR_TEST_KEY_PATH" ] ||
	fail "func_ensure_key did not validate the trusted key"

chmod 644 "$DROPBEAR_TEST_KEY_PATH"
: > "$TEST_KEY_PARSE_LOG"
if [ "$DROPBEAR_TEST_KEY_OWNER" = "0" ]; then
	DROPBEAR_TEST_FOREIGN_KEY_OWNER=1
else
	DROPBEAR_TEST_FOREIGN_KEY_OWNER=0
fi
DROPBEAR_TEST_KEY_OWNER=$DROPBEAR_TEST_FOREIGN_KEY_OWNER
if func_key_owner_check "$DROPBEAR_TEST_KEY_PATH"; then
	fail "accepted a host key owned by a different UID"
fi
if func_validate_key owner-test "$DROPBEAR_TEST_KEY_PATH"; then
	fail "func_validate_key accepted a foreign-owned host key"
fi
if func_ensure_key owner-test "$DROPBEAR_TEST_KEY_PATH"; then
	fail "func_ensure_key accepted a foreign-owned host key"
fi
[ "$("$TEST_REAL_STAT" -c '%a' "$DROPBEAR_TEST_KEY_PATH")" = "644" ] ||
	fail "foreign-owner rejection changed host-key permissions"
[ ! -s "$TEST_KEY_PARSE_LOG" ] ||
	fail "foreign-owned host key reached the key parser"
DROPBEAR_TEST_KEY_OWNER=$(id -u)

ln "$DROPBEAR_TEST_KEY_PATH" "$DROPBEAR_TEST_KEY_DIR/host_key.alias"
if func_key_owner_check "$DROPBEAR_TEST_KEY_PATH"; then
	fail "accepted a multiply-linked Dropbear host key"
fi
rm -f "$DROPBEAR_TEST_KEY_DIR/host_key.alias"

DROPBEAR_TEST_KEY_STAT_FAIL=1
if func_key_owner_check "$DROPBEAR_TEST_KEY_PATH"; then
	fail "accepted host-key owner metadata after stat failure"
fi
DROPBEAR_TEST_KEY_STAT_FAIL=0
DROPBEAR_TEST_KEY_METADATA="$(id -u):bad"
if func_key_owner_check "$DROPBEAR_TEST_KEY_PATH"; then
	fail "accepted malformed Dropbear host-key link metadata"
fi
DROPBEAR_TEST_KEY_METADATA=

grep -F 'func_key_owner_check "$key_file" || return $?' "$SOURCE" >/dev/null ||
	fail "key validation does not enforce owner checks"
grep -F 'func_key_owner_check "$ensure_key_path" || return $?' "$SOURCE" >/dev/null ||
	fail "key creation does not enforce owner checks"

TEST_MV_FAIL_TARGET=""
mv() {
  case "$1" in
    "$DROPBEAR_STORAGE_DIR"/.newkeys.*/new_dss_host_key)
      if [ "${TEST_MV_FAIL_TARGET:-}" = dss ] && [ "$2" = "$dss_key" ]; then
        return 79
      fi
      ;;
  esac
  command mv "$@"
}

assert_no_key_rotation_stage() {
  for key_stage_path in "$DROPBEAR_STORAGE_DIR"/.newkeys.*; do
    [ ! -e "$key_stage_path" ] && [ ! -L "$key_stage_path" ] ||
      fail "host-key rotation staging data was not cleaned: $key_stage_path"
  done
}

# Persistent SSH state is private, and the argument file must be a private,
# singly-linked regular file owned by the daemon launcher.
reset_args_store() {
  rm -rf "$DROPBEAR_STORAGE_DIR"
  mkdir -m 755 "$DROPBEAR_STORAGE_DIR"
}
reset_args_store
if default_args=$(func_get_extra_args); then :; else
  args_status=$?
  fail "default daemon arguments could not be created (status=$args_status)"
fi
[ "$default_args" = "-p 22" ] || fail "unexpected default daemon arguments: $default_args"
[ "$(stat -c '%a' "$DROPBEAR_STORAGE_DIR")" = 700 ] || fail "host-key storage directory is not private"
[ "$(stat -c '%a' "$extra_args")" = 600 ] || fail "new daemon-argument file is not private"
printf '%s\n' "-p 2222" > "$extra_args"
chmod 666 "$extra_args"
if configured_args=$(func_get_extra_args); then :; else fail "valid daemon-argument file was rejected"; fi
[ "$configured_args" = "-p 2222" ] || fail "valid daemon arguments changed"
[ "$(stat -c '%a' "$extra_args")" = 600 ] || fail "existing daemon-argument permissions were not restricted"
echo "Dropbear private storage and daemon-argument permissions: PASS"

# Symlinks, dangling links, FIFOs and hard links must not redirect privileged
# reads or writes away from the dedicated persistent configuration file.
reset_args_store
printf '%s\n' "outside-arguments-sentinel" > "$TEST_ROOT/outside-args"
ln -s "$TEST_ROOT/outside-args" "$extra_args"
if func_get_extra_args > "$TEST_ROOT/args-output" 2>/dev/null; then fail "symlinked daemon arguments were accepted"; fi
[ -L "$extra_args" ] || fail "unsafe daemon-argument symlink was replaced"
[ "$(cat "$TEST_ROOT/outside-args")" = "outside-arguments-sentinel" ] || fail "symlink target was modified"
[ ! -s "$TEST_ROOT/args-output" ] || fail "symlinked daemon arguments were read"
reset_args_store
ln -s "$TEST_ROOT/missing-args" "$extra_args"
if func_get_extra_args > "$TEST_ROOT/args-output" 2>/dev/null; then fail "dangling daemon-argument symlink was accepted"; fi
[ -L "$extra_args" ] || fail "dangling daemon-argument symlink was replaced"
[ ! -e "$TEST_ROOT/missing-args" ] || fail "dangling symlink target was created"
reset_args_store
mkfifo "$extra_args"
if func_get_extra_args > "$TEST_ROOT/args-output" 2>/dev/null; then fail "FIFO daemon arguments were accepted"; fi
[ -p "$extra_args" ] || fail "unsafe FIFO path was replaced"
reset_args_store
printf '%s\n' "-p 2222" > "$TEST_ROOT/hardlinked-args"
chmod 644 "$TEST_ROOT/hardlinked-args"
ln "$TEST_ROOT/hardlinked-args" "$extra_args"
if func_get_extra_args > "$TEST_ROOT/args-output" 2>/dev/null; then fail "multiply-linked daemon arguments were accepted"; fi
[ "$(stat -c '%h' "$extra_args")" = 2 ] || fail "hard-linked argument file link count changed"
[ "$(stat -c '%a' "$TEST_ROOT/hardlinked-args")" = 644 ] || fail "external hard-link permissions were modified"
[ "$(cat "$TEST_ROOT/hardlinked-args")" = "-p 2222" ] || fail "external hard-link contents were modified"
echo "Dropbear daemon-argument symlink/special/hard-link rejection: PASS"

make_proc() {
  pid=$1; comm=$2; exe=$3; start=$4
  mkdir -p "$TEST_PROC_ROOT/$pid"
  ln -sfn "$exe" "$TEST_PROC_ROOT/$pid/exe"
  # Linux /proc/PID/stat fields 3..22: state through starttime (20 tokens).
  printf '%s (%s) S 1 1 1 0 -1 0 0 0 0 0 0 0 0 0 0 0 1 0 %s\n' "$pid" "$comm" "$start" > "$TEST_PROC_ROOT/$pid/stat"
}
reset_state() {
  rm -rf "$TEST_PROC_ROOT"/*
  : > "$TEST_SIGNALS"
  : > "$DROPBEAR_TEST_SLEEP_COUNT"
  rm -f "$DROPBEAR_TEST_SCAN_TRIGGERED" "$DROPBEAR_TEST_LATE_MARKER"
  DROPBEAR_TEST_SCAN_ON_EXEC=0
  DROPBEAR_TEST_LATE_AFTER_SLEEP=
  DROPBEAR_TEST_LATE_PID=
  DROPBEAR_TEST_LATE_START=
  TEST_TERM_STUCK=0
  TEST_SIGNAL_FAILURE=0
}

make_proc 101 dropbear "$TEST_BIN" 5001
make_proc 102 dropbear /bin/sleep 5002
if dropbear_process_state; then state=0; else state=$?; fi
[ "$state" -eq 0 ] || fail "verified daemon was not found (state=$state)"
[ "$dropbear_process_pids" = "101:5001" ] || fail "spoofed comm entered snapshot: $dropbear_process_pids"
(
	# BusyBox ash may omit CONFIG_ASH_CMDCMD; the direct stat invocation must
	# still validate the exact Dropbear executable/process identity.
	command() { return 127; }
	if dropbear_process_state; then no_command_status=0; else no_command_status=$?; fi
	[ "$no_command_status" -eq 0 ] || fail "process inventory required optional command builtin ($no_command_status)"
	[ "$dropbear_process_pids" = "101:5001" ] || fail "Dropbear identity changed without command builtin"
)
if dropbear_process_identity_matches 101 4999; then fail "PID reuse was accepted"; else status=$?; fi
[ "$status" -eq 1 ] || fail "PID reuse should be an identity mismatch"
func_stop || fail "verified Dropbear did not stop"
[ "$(cat "$TEST_SIGNALS")" = "-TERM 101" ] || fail "unexpected targeted signals: $(cat "$TEST_SIGNALS")"
[ -d "$TEST_PROC_ROOT/102" ] || fail "comm-spoofed process was removed"
[ "$TEST_KILLALL_CALLS" -eq 0 ] || fail "comm-only killall was called"
echo "Dropbear executable identity and targeted TERM stop: PASS"

# Snapshot an old Dropbear identity, then recycle its PID just before the
# executable lookup during func_stop() validation. The new process has the
# same executable inode but a different comm, so stale stat + new exe must fail.
reset_state
make_proc 701 dropbear "$TEST_BIN" 10001
DROPBEAR_TEST_REUSE_PID=701
DROPBEAR_TEST_REUSE_CALL=2
: > "$DROPBEAR_TEST_REUSE_COUNT_FILE"
DROPBEAR_TEST_REUSE_START=10002
DROPBEAR_TEST_REUSE_FINAL_START=10003
func_stop || fail "stop did not complete after definite PID-generation mismatch"
[ "$(cat "$DROPBEAR_TEST_REUSE_COUNT_FILE")" = 2 ] || fail "PID-reuse injection missed saved-identity revalidation (count=$(cat "$DROPBEAR_TEST_REUSE_COUNT_FILE"))"
[ ! -s "$TEST_SIGNALS" ] || fail "TERM/KILL was sent to the replacement process"
case "$(cat "$TEST_PROC_ROOT/701/stat")" in
  "701 (unrelated) "*) ;;
  *) fail "PID-reuse fixture did not publish the replacement generation" ;;
esac
DROPBEAR_TEST_REUSE_PID=
echo "Dropbear process metadata remains bound to one PID generation: PASS"

# Recycle an earlier accepted PID while a later process executable is read.
# The completed inventory must reject the mixed-generation snapshot entirely.
reset_state
make_proc 123 dropbear "$TEST_BIN" 12001
make_proc 124 dropbear "$TEST_BIN" 12002
DROPBEAR_TEST_SCAN_ON_EXEC=1
if dropbear_process_state; then
	state=0
else
	state=$?
fi
[ -e "$DROPBEAR_TEST_SCAN_TRIGGERED" ] || fail "later-PID reuse injection did not run"
[ "$state" -eq 2 ] || fail "full procfs scan accepted an earlier recycled PID (state=$state)"
grep -F '123 (dropbear)' "$TEST_PROC_ROOT/123/stat" >/dev/null || fail "replacement process stat was not written"
grep -E ' 13003$' "$TEST_PROC_ROOT/123/stat" >/dev/null || fail "replacement start_time was not written"
[ -z "$dropbear_process_pids" ] || fail "UNKNOWN inventory published a partial PID list: $dropbear_process_pids"
[ ! -s "$TEST_SIGNALS" ] || fail "process signal occurred while building an UNKNOWN snapshot"
echo "Dropbear full procfs scan revalidates original PID generations: PASS"

# An upgraded binary can replace dropbearmulti while the old daemon still
# holds its unlinked executable inode. Procfs reports the configured path with
# " (deleted)"; retain enough identity to stop only that old daemon generation.
reset_state
mv "$TEST_BIN" "$TEST_ROOT/dropbear.previous"
printf 'replacement-binary\n' > "$TEST_BIN"
chmod 755 "$TEST_BIN"
make_proc 702 dropbear "$TEST_ROOT/dropbear.previous" 11001
DROPBEAR_TEST_DELETED_PID=702
DROPBEAR_TEST_DELETED_PATH="$("$TEST_REAL_READLINK" -f "$TEST_BIN") (deleted)"
if dropbear_process_state; then state=0; else state=$?; fi
[ "$state" -eq 0 ] || fail "deleted configured executable was not recognized (state=$state)"
[ "$dropbear_process_pids" = "702:11001" ] || fail "unexpected deleted-executable snapshot: $dropbear_process_pids"
func_stop || fail "old daemon did not stop after executable replacement"
[ "$(cat "$TEST_SIGNALS")" = "-TERM 702" ] || fail "unexpected signal for deleted executable: $(cat "$TEST_SIGNALS")"
[ ! -d "$TEST_PROC_ROOT/702" ] || fail "deleted executable daemon remains after stop"
DROPBEAR_TEST_DELETED_PID=
DROPBEAR_TEST_DELETED_PATH=
echo "Dropbear deleted executable identity remains stoppable after upgrade: PASS"

# Keep PID/starttime fixed but change the deleted executable path between the
# first and final observations. The process must become ABSENT and unsignaled.
reset_state
mv "$TEST_BIN" "$TEST_ROOT/dropbear.previous"
printf 'replacement-binary\n' > "$TEST_BIN"
chmod 755 "$TEST_BIN"
make_proc 704 dropbear "$TEST_ROOT/dropbear.previous" 11003
DROPBEAR_TEST_DELETED_PID=704
DROPBEAR_TEST_DELETED_PATH="$("$TEST_REAL_READLINK" -f "$TEST_BIN") (deleted)"
DROPBEAR_TEST_DELETED_PATH_SWITCH=1
printf '0\n' > "$DROPBEAR_TEST_DELETED_PATH_LOOKUPS_FILE"
if dropbear_process_state; then state=0; else state=$?; fi
[ "$state" -eq 1 ] || fail "execve path change was not rejected as ABSENT (state=$state)"
[ "$(cat "$DROPBEAR_TEST_DELETED_PATH_LOOKUPS_FILE")" -eq 2 ] ||
	fail "final deleted-executable path observation did not run"
func_stop || fail "stop failed when the verified executable identity changed"
[ ! -s "$TEST_SIGNALS" ] || fail "signal sent after executable identity changed during validation"
DROPBEAR_TEST_DELETED_PID=
DROPBEAR_TEST_DELETED_PATH=
DROPBEAR_TEST_DELETED_PATH_SWITCH=0
echo "Dropbear revalidates deleted executable path across execve: PASS"

# A same-comm process with a different deleted executable path must remain
# unowned: the fallback is path-specific rather than a comm-only exception.
reset_state
make_proc 703 dropbear /bin/sleep 11002
DROPBEAR_TEST_DELETED_PID=703
DROPBEAR_TEST_DELETED_PATH="$TEST_ROOT/not-dropbear (deleted)"
if dropbear_process_state; then state=0; else state=$?; fi
[ "$state" -eq 1 ] || fail "unrelated deleted executable was not rejected (state=$state)"
func_stop || fail "stop should succeed when only an unrelated deleted executable exists"
[ ! -s "$TEST_SIGNALS" ] || fail "signal sent to unrelated deleted executable"
DROPBEAR_TEST_DELETED_PID=
DROPBEAR_TEST_DELETED_PATH=
echo "Dropbear deleted executable path mismatch rejection: PASS"

reset_state
make_proc 201 dropbear /bin/sleep 6001
if dropbear_process_state; then state=0; else state=$?; fi
[ "$state" -eq 1 ] || fail "spoof-only state should be ABSENT, got $state"
func_stop || fail "stop should succeed with only spoof process"
[ ! -s "$TEST_SIGNALS" ] || fail "signal sent to spoof process"
echo "Dropbear comm spoof rejection: PASS"

reset_state
make_proc 301 dropbear "$TEST_BIN" 7001
TEST_TERM_STUCK=1
func_stop || fail "verified stuck daemon did not stop after KILL escalation"
[ "$(cat "$TEST_SIGNALS")" = "-TERM 301
-KILL 301" ] || fail "unexpected TERM/KILL sequence"
echo "Dropbear bounded TERM/KILL escalation: PASS"

reset_state
make_proc 401 dropbear "$TEST_BIN" 8001
TEST_SIGNAL_FAILURE=1
if func_stop; then fail "failed TERM was reported as success"; else status=$?; fi
[ "$status" -eq 77 ] || fail "TERM failure status not propagated ($status)"
[ -d "$TEST_PROC_ROOT/401" ] || fail "fixture unexpectedly removed after failed TERM"
[ "$(cat "$TEST_SIGNALS")" = "-TERM 401" ] || fail "unexpected signal after TERM failure"
echo "Dropbear signal failure propagation: PASS"

reset_state
DROPBEAR_PROC_ROOT="$TEST_ROOT/missing"
if dropbear_process_state; then state=0; else state=$?; fi
[ "$state" -eq 2 ] || fail "missing procfs should be UNKNOWN, got $state"
if func_stop; then fail "stop succeeded with missing procfs"; else status=$?; fi
[ "$status" -eq 2 ] || fail "stop should fail closed with missing procfs ($status)"
[ ! -s "$TEST_SIGNALS" ] || fail "signal sent with missing procfs"

DROPBEAR_PROC_ROOT="$TEST_PROC_ROOT"

# Decimal zero is not a usable process generation. A same-executable,
# same-comm process with field 22 set to zero must remain UNKNOWN and must
# never receive TERM/KILL through the service stop path.
reset_state
make_proc 503 dropbear "$TEST_BIN" 0
if dropbear_process_state; then state=0; else state=$?; fi
[ "$state" -eq 2 ] || fail "zero start_time must be UNKNOWN, got $state"
if func_stop; then fail "stop accepted a zero-generation Dropbear process"; else status=$?; fi
[ "$status" -eq 2 ] || fail "stop should fail closed for zero start_time ($status)"
[ ! -s "$TEST_SIGNALS" ] || fail "zero-generation Dropbear process received a signal"
echo "Dropbear zero process generation fails closed without signalling: PASS"

mkdir -p "$TEST_PROC_ROOT/501"
printf 'malformed process stat\n' > "$TEST_PROC_ROOT/501/stat"
if dropbear_process_state; then state=0; else state=$?; fi
[ "$state" -eq 2 ] || fail "malformed stat should be UNKNOWN, got $state"
if func_stop; then fail "stop succeeded with malformed stat"; else status=$?; fi
[ "$status" -eq 2 ] || fail "stop should fail closed with malformed stat ($status)"
[ ! -s "$TEST_SIGNALS" ] || fail "signal sent with malformed stat"

reset_state
make_proc 601 dropbear "$TEST_BIN" 9001
rm -f "$TEST_PROC_ROOT/601/exe"
ln -s "$TEST_ROOT/nonexistent-executable" "$TEST_PROC_ROOT/601/exe"
if dropbear_process_state; then state=0; else state=$?; fi
[ "$state" -eq 2 ] || fail "missing executable identity should be UNKNOWN, got $state"
if func_stop; then fail "stop succeeded with unknown executable identity"; else status=$?; fi
[ "$status" -eq 2 ] || fail "stop should fail closed with unknown exe ($status)"
[ ! -s "$TEST_SIGNALS" ] || fail "signal sent with unknown executable identity"
echo "Dropbear incomplete process inventory fails closed: PASS"

if grep -F 'pidof dropbear' "$SOURCE" >/dev/null 2>&1; then fail "pidof dropbear remains"; fi
if grep -F 'killall -q dropbear' "$SOURCE" >/dev/null 2>&1; then fail "comm-only killall remains"; fi
echo "Dropbear process-name-only control removed: PASS"

# A child can appear after func_stop's first inventory has already reported
# ABSENT. Startup rollback must keep probing and stop that late generation.
reset_state
make_proc 1 init /bin/sh 1000
cat > "$TEST_BIN" <<'EOF'
#!/bin/sh
exit "${DROPBEAR_TEST_LAUNCH_STATUS:-0}"
EOF
chmod 755 "$TEST_BIN"
rm -rf "$DROPBEAR_STORAGE_DIR"
DROPBEAR_TEST_LATE_PID=811
DROPBEAR_TEST_LATE_START=18011
DROPBEAR_TEST_LATE_AFTER_SLEEP=4
export DROPBEAR_TEST_LATE_PID DROPBEAR_TEST_LATE_START DROPBEAR_TEST_LATE_AFTER_SLEEP
if func_start ""; then start_status=0; else start_status=$?; fi
[ "$start_status" -eq 1 ] || fail "late-child readiness timeout changed status to $start_status"
[ -e "$DROPBEAR_TEST_LATE_MARKER" ] || fail "late child was not injected after initial rollback ABSENT scan"
case "$-" in *f*) fail "func_start leaked pathname-expansion suppression into its caller" ;; esac
[ "$(cat "$TEST_SIGNALS")" = "-TERM 811" ] || fail "late child did not receive one identity-checked TERM"
[ ! -d "$TEST_PROC_ROOT/811" ] || fail "late Dropbear child survived the rollback grace window"
unset DROPBEAR_TEST_LATE_PID DROPBEAR_TEST_LATE_START DROPBEAR_TEST_LATE_AFTER_SLEEP
echo "Dropbear startup rollback stops a child that appears after the initial ABSENT scan: PASS"

# A failed daemonizer result can still race with child visibility. Cleanup must
# run and preserve the launcher status rather than returning the first error.
reset_state
make_proc 1 init /bin/sh 1000
rm -rf "$DROPBEAR_STORAGE_DIR"
DROPBEAR_TEST_LAUNCH_STATUS=23
DROPBEAR_TEST_LATE_PID=812
DROPBEAR_TEST_LATE_START=18012
DROPBEAR_TEST_LATE_AFTER_SLEEP=1
export DROPBEAR_TEST_LAUNCH_STATUS DROPBEAR_TEST_LATE_PID DROPBEAR_TEST_LATE_START DROPBEAR_TEST_LATE_AFTER_SLEEP
if func_start ""; then start_status=0; else start_status=$?; fi
[ "$start_status" -eq 23 ] || fail "launcher failure rollback changed original status to $start_status"
case "$-" in *f*) fail "launch-failure func_start leaked pathname-expansion suppression" ;; esac
[ -e "$DROPBEAR_TEST_LATE_MARKER" ] || fail "launcher-failure late child was not injected"
[ "$(cat "$TEST_SIGNALS")" = "-TERM 812" ] || fail "launcher-failure child did not receive identity-checked TERM"
[ ! -d "$TEST_PROC_ROOT/812" ] || fail "launcher-failure late child survived rollback"
unset DROPBEAR_TEST_LAUNCH_STATUS DROPBEAR_TEST_LATE_PID DROPBEAR_TEST_LATE_START DROPBEAR_TEST_LATE_AFTER_SLEEP
echo "Dropbear launcher failure preserves status and rolls back a late child: PASS"

# Missing one algorithm must not regenerate unrelated persistent host keys.
reset_keys() {
  rm -rf "$DROPBEAR_STORAGE_DIR"
  mkdir -p "$DROPBEAR_STORAGE_DIR"
  : > "$TEST_KEYGEN_LOG"
}
reset_keys
printf 'original-rsa\n' > "$rsa_key"
printf 'original-dss\n' > "$dss_key"
printf 'original-ecdsa\n' > "$ecdsa_key"
chmod 644 "$rsa_key" "$dss_key" "$ecdsa_key"
func_ensurekeys || fail "could not complete one missing host key"
[ "$(cat "$rsa_key")" = "original-rsa" ] || fail "RSA identity was overwritten while creating Ed25519"
[ "$(cat "$dss_key")" = "original-dss" ] || fail "DSS identity was overwritten while creating Ed25519"
[ "$(cat "$ecdsa_key")" = "original-ecdsa" ] || fail "ECDSA identity was overwritten while creating Ed25519"
[ "$(cat "$ed25519_key")" = "generated:ed25519" ] || fail "missing Ed25519 key was not generated"
[ "$(cat "$TEST_KEYGEN_LOG")" = "ed25519 $ed25519_key" ] || fail "unexpected key generation set: $(cat "$TEST_KEYGEN_LOG")"
for key_file in "$rsa_key" "$dss_key" "$ecdsa_key" "$ed25519_key"; do
  [ "$(stat -c '%a' "$key_file")" = 600 ] || fail "host key permissions were not restricted: $key_file"
done
echo "Dropbear single-key repair preserves existing host identities: PASS"

# The same preservation rule applies when the missing member is RSA.
reset_keys
printf 'original-dss\n' > "$dss_key"
printf 'original-ecdsa\n' > "$ecdsa_key"
printf 'original-ed25519\n' > "$ed25519_key"
func_ensurekeys || fail "could not regenerate missing RSA key"
[ "$(cat "$rsa_key")" = "generated:rsa" ] || fail "missing RSA key was not generated"
[ "$(cat "$dss_key")" = "original-dss" ] || fail "DSS identity was overwritten while creating RSA"
[ "$(cat "$ecdsa_key")" = "original-ecdsa" ] || fail "ECDSA identity was overwritten while creating RSA"
[ "$(cat "$ed25519_key")" = "original-ed25519" ] || fail "Ed25519 identity was overwritten while creating RSA"
[ "$(cat "$TEST_KEYGEN_LOG")" = "rsa $rsa_key" ] || fail "RSA repair generated unrelated key types"
echo "Dropbear RSA key repair preserves other algorithms: PASS"

# An empty existing file is not a usable private key and must not be accepted.
reset_keys
printf 'original-rsa\n' > "$rsa_key"
: > "$dss_key"
if func_ensurekeys; then fail "empty existing host key was accepted"; else key_status=$?; fi
[ "$key_status" -ne 0 ] || fail "empty key validation lost its failure status"
[ ! -s "$dss_key" ] || fail "empty host key was unexpectedly replaced"
[ ! -s "$TEST_KEYGEN_LOG" ] || fail "key generation continued after an empty existing key"
[ "$(stat -c '%a' "$dss_key")" = 600 ] || fail "empty key permissions were not restricted"
echo "Dropbear empty host-key rejection: PASS"

# Non-empty but unparsable key data must not be silently trusted or overwritten.
reset_keys
printf 'original-rsa\n' > "$rsa_key"
printf 'truncated-private-key\n' > "$dss_key"
if func_ensurekeys; then fail "malformed existing host key was accepted"; else key_status=$?; fi
[ "$key_status" -ne 0 ] || fail "malformed key validation lost its failure status"
[ "$(cat "$dss_key")" = "truncated-private-key" ] || fail "malformed key was unexpectedly replaced"
[ ! -s "$TEST_KEYGEN_LOG" ] || fail "key generation continued after a malformed existing key"
echo "Dropbear malformed host-key rejection: PASS"

# Do not chmod a key through a hard link that exposes the same inode elsewhere.
reset_keys
printf 'original-rsa\n' > "$rsa_key"
printf 'original-dss\n' > "$dss_key"
chmod 644 "$dss_key"
ln "$dss_key" "$TEST_ROOT/external-dss-key"
if func_ensurekeys; then fail "multiply-linked existing host key was accepted"; else key_status=$?; fi
[ "$key_status" -ne 0 ] || fail "hard-link rejection lost its failure status"
[ "$(stat -c '%h' "$dss_key")" = 2 ] || fail "hard-linked host key link count changed"
[ "$(stat -c '%a' "$dss_key")" = 644 ] || fail "hard-linked host key permissions were changed"
[ "$(stat -c '%a' "$TEST_ROOT/external-dss-key")" = 644 ] || fail "external hard-link permissions were changed"
[ "$(cat "$dss_key")" = "original-dss" ] || fail "hard-linked host key data was changed"
[ ! -s "$TEST_KEYGEN_LOG" ] || fail "key generation continued after hard-link rejection"
echo "Dropbear multiply-linked host-key rejection: PASS"

# A conflicting symlink is not followed or replaced during key completion.
reset_keys
printf 'preserve-rsa\n' > "$rsa_key"
printf 'outside-private-key\n' > "$TEST_ROOT/outside-key"
ln -s "$TEST_ROOT/outside-key" "$dss_key"
if func_ensurekeys; then fail "symlinked host key was accepted"; else key_status=$?; fi
[ "$key_status" -ne 0 ] || fail "symlink key rejection lost its failure status"
[ "$(cat "$rsa_key")" = "preserve-rsa" ] || fail "existing RSA key was changed before symlink rejection"
[ "$(cat "$TEST_ROOT/outside-key")" = "outside-private-key" ] || fail "symlink target was modified"
[ -L "$dss_key" ] || fail "unsafe host-key symlink was replaced"
[ ! -s "$TEST_KEYGEN_LOG" ] || fail "keygen ran after an unsafe symlink was found"
echo "Dropbear host-key symlink rejection: PASS"

reset_keys
func_ensurekeys || fail "fresh key storage could not initialize all host keys"
[ "$(wc -l < "$TEST_KEYGEN_LOG" | tr -d ' ')" = 4 ] || fail "fresh storage did not generate exactly four key types"
for key_file in "$rsa_key" "$dss_key" "$ecdsa_key" "$ed25519_key"; do
  [ -f "$key_file" ] && [ ! -L "$key_file" ] || fail "fresh host-key file missing or unsafe: $key_file"
done
echo "Dropbear empty host-key store initialization: PASS"

# Replacement keys are staged and validated before existing identities move.
reset_keys
printf 'original-rsa\n' > "$rsa_key"
printf 'original-dss\n' > "$dss_key"
printf 'original-ecdsa\n' > "$ecdsa_key"
printf 'original-ed25519\n' > "$ed25519_key"
chmod 600 "$rsa_key" "$dss_key" "$ecdsa_key" "$ed25519_key"
TEST_KEYGEN_FAIL_TYPE=dss
if func_createkeys; then fail "injected key-generation failure was reported as success"; else key_rotation_status=$?; fi
[ "$key_rotation_status" -eq 73 ] || fail "key-generation failure status was not preserved ($key_rotation_status)"
[ "$(cat "$rsa_key")" = "original-rsa" ] || fail "RSA key changed after staged generation failed"
[ "$(cat "$dss_key")" = "original-dss" ] || fail "DSS key changed after staged generation failed"
[ "$(cat "$ecdsa_key")" = "original-ecdsa" ] || fail "ECDSA key changed after staged generation failed"
[ "$(cat "$ed25519_key")" = "original-ed25519" ] || fail "Ed25519 key changed after staged generation failed"
assert_no_key_rotation_stage
TEST_KEYGEN_FAIL_TYPE=""
echo "Dropbear failed host-key rotation preserves previous identities: PASS"

# Fail the second publish after RSA moved; rollback restores old keys and
# removes the new keys whose destination names were originally absent.
reset_keys
printf 'original-rsa\n' > "$rsa_key"
printf 'original-dss\n' > "$dss_key"
chmod 600 "$rsa_key" "$dss_key"
TEST_MV_FAIL_TARGET=dss
if func_createkeys; then fail "injected key publication failure was reported as success"; else key_rotation_status=$?; fi
[ "$key_rotation_status" -eq 79 ] || fail "key publication failure status was not preserved ($key_rotation_status)"
[ "$(cat "$rsa_key")" = "original-rsa" ] || fail "published RSA key was not rolled back"
[ "$(cat "$dss_key")" = "original-dss" ] || fail "DSS backup was not restored"
[ ! -e "$ecdsa_key" ] || fail "new ECDSA key survived failed rotation"
[ ! -e "$ed25519_key" ] || fail "new Ed25519 key survived failed rotation"
assert_no_key_rotation_stage
TEST_MV_FAIL_TARGET=""
echo "Dropbear partial host-key publication rolls back: PASS"

# Successful rotation publishes all four validated private keys.
reset_keys
printf 'original-rsa\n' > "$rsa_key"
printf 'original-dss\n' > "$dss_key"
printf 'original-ecdsa\n' > "$ecdsa_key"
printf 'original-ed25519\n' > "$ed25519_key"
chmod 600 "$rsa_key" "$dss_key" "$ecdsa_key" "$ed25519_key"
func_createkeys || fail "complete host-key rotation failed"
[ "$(cat "$rsa_key")" = "generated:rsa" ] || fail "RSA key was not rotated"
[ "$(cat "$dss_key")" = "generated:dss" ] || fail "DSS key was not rotated"
[ "$(cat "$ecdsa_key")" = "generated:ecdsa" ] || fail "ECDSA key was not rotated"
[ "$(cat "$ed25519_key")" = "generated:ed25519" ] || fail "Ed25519 key was not rotated"
for key_file in "$rsa_key" "$dss_key" "$ecdsa_key" "$ed25519_key"; do
  [ "$(stat -c '%a' "$key_file")" = 600 ] || fail "rotated host key is not mode 0600: $key_file"
done
assert_no_key_rotation_stage
echo "Dropbear complete host-key rotation publishes all validated keys: PASS"

# Startup recovers an interrupted rename transaction before validating keys.
reset_keys
printf 'original-rsa\n' > "$rsa_key"
printf 'original-dss\n' > "$dss_key"
chmod 600 "$rsa_key" "$dss_key"
recovery_stage="$DROPBEAR_STORAGE_DIR/.newkeys.interrupted"
mkdir -m 700 "$recovery_stage"
command mv "$rsa_key" "$recovery_stage/old_rsa_host_key"
command mv "$dss_key" "$recovery_stage/old_dss_host_key"
: > "$recovery_stage/had_rsa_host_key"
: > "$recovery_stage/had_dss_host_key"
: > "$recovery_stage/rotation_started"
printf 'generated:rsa\n' > "$rsa_key"
func_ensurekeys || fail "startup did not recover interrupted host-key rotation"
[ "$(cat "$rsa_key")" = "original-rsa" ] || fail "startup kept partially-published RSA key"
[ "$(cat "$dss_key")" = "original-dss" ] || fail "startup did not restore DSS backup"
[ "$(cat "$ecdsa_key")" = "generated:ecdsa" ] || fail "startup did not complete missing ECDSA key"
[ "$(cat "$ed25519_key")" = "generated:ed25519" ] || fail "startup did not complete missing Ed25519 key"
assert_no_key_rotation_stage
echo "Dropbear startup restores interrupted host-key rotation: PASS"

# A completed transaction marker means new keys won; only stale backups are
# discarded during startup recovery.
reset_keys
printf 'generated:rsa\n' > "$rsa_key"
printf 'generated:dss\n' > "$dss_key"
printf 'generated:ecdsa\n' > "$ecdsa_key"
printf 'generated:ed25519\n' > "$ed25519_key"
recovery_stage="$DROPBEAR_STORAGE_DIR/.newkeys.committed"
mkdir -m 700 "$recovery_stage"
printf 'old-rsa\n' > "$recovery_stage/old_rsa_host_key"
: > "$recovery_stage/had_rsa_host_key"
: > "$recovery_stage/rotation_committed"
func_ensurekeys || fail "startup could not finalize committed host-key rotation"
[ "$(cat "$rsa_key")" = "generated:rsa" ] || fail "committed RSA key was rolled back"
assert_no_key_rotation_stage
echo "Dropbear startup finalizes committed host-key rotation: PASS"

# A symlinked key-storage directory redirects privileged key operations.
reset_keys
EXTERNAL_STORAGE="$TEST_ROOT/external-storage"
mkdir -p "$EXTERNAL_STORAGE"
for key_file in rsa_host_key dss_host_key ecdsa_host_key ed25519_host_key; do
  printf 'preserve-%s\n' "$key_file" > "$EXTERNAL_STORAGE/$key_file"
  chmod 644 "$EXTERNAL_STORAGE/$key_file"
done
printf '%s\n' '-p 2222' > "$EXTERNAL_STORAGE/extra_args"
rm -rf "$DROPBEAR_STORAGE_DIR"
ln -s "$EXTERNAL_STORAGE" "$DROPBEAR_STORAGE_DIR"
: > "$TEST_KEYGEN_LOG"
if func_ensurekeys; then fail "key validation accepted a symlinked storage directory"; fi
if func_createkeys; then fail "newkeys accepted a symlinked storage directory"; fi
if func_get_extra_args >/dev/null 2>&1; then fail "argument reader accepted a symlinked storage directory"; fi
rm -rf "$TEST_PROC_ROOT"
mkdir -p "$TEST_PROC_ROOT"
if func_start; then fail "daemon startup accepted a symlinked storage directory"; fi
for key_file in rsa_host_key dss_host_key ecdsa_host_key ed25519_host_key; do
  [ "$(cat "$EXTERNAL_STORAGE/$key_file")" = "preserve-$key_file" ] ||
    fail "symlinked storage operation changed $key_file"
  [ "$(stat -c '%a' "$EXTERNAL_STORAGE/$key_file")" = 644 ] ||
    fail "symlinked storage operation changed $key_file permissions"
done
[ "$(cat "$EXTERNAL_STORAGE/extra_args")" = "-p 2222" ] ||
  fail "symlinked storage operation changed extra_args"
[ ! -s "$TEST_KEYGEN_LOG" ] || fail "key generation ran through a symlinked storage directory"
[ -L "$DROPBEAR_STORAGE_DIR" ] || fail "unsafe storage symlink was replaced"
echo "Dropbear symlinked host-key storage directory rejection: PASS"

# Dangling symlinks and non-directory storage paths are not valid stores.
rm -f "$DROPBEAR_STORAGE_DIR"
ln -s "$TEST_ROOT/missing-storage" "$DROPBEAR_STORAGE_DIR"
if func_createkeys; then fail "dangling storage symlink was accepted"; fi
[ -L "$DROPBEAR_STORAGE_DIR" ] || fail "dangling storage symlink was replaced"
rm -f "$DROPBEAR_STORAGE_DIR"
printf '%s\n' 'not-a-directory' > "$DROPBEAR_STORAGE_DIR"
if func_ensurekeys; then fail "regular file was accepted as storage directory"; fi
[ "$(cat "$DROPBEAR_STORAGE_DIR")" = "not-a-directory" ] ||
  fail "non-directory storage path was modified"
echo "Dropbear dangling and non-directory storage path rejection: PASS"
# Dropbear 2025.87 enables available hardening features by default; do not
# explicitly disable its configure-time PIE/stack-protector/RELRO probes.
DROPBEAR_MAKEFILE="$SCRIPT_DIR/../Makefile"
[ -f "$DROPBEAR_MAKEFILE" ] || fail "Dropbear package Makefile is missing"
if grep -Fq -- '--disable-harden' "$DROPBEAR_MAKEFILE"; then
  fail "Dropbear package explicitly disables upstream compiler hardening"
fi
echo "Dropbear compiler hardening remains enabled by upstream configure default: PASS"
