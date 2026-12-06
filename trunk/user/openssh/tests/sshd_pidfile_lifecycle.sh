#!/bin/sh
set -eu

TEST_DIR=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
SCRIPT="$TEST_DIR/../sshd.sh"
TMP_DIR=$(mktemp -d "${TMPDIR:-/tmp}/openssh-pidfile.XXXXXX")
trap 'rm -rf "$TMP_DIR"' EXIT HUP INT TERM

sed -n \
	-e '/^func_storage_dir_check()/,/^}/p' \
	-e '/^func_storage_dir_prepare()/,/^}/p' \
	-e '/^func_validate_host_key()/,/^}/p' \
	-e '/^func_config_path_check()/,/^}/p' \
	-e '/^sshd_process_start_time()/,/^}/p' \
	-e '/^func_reload()/,/^}/p' \
	-e '/^func_stop()/,/^}/p' \
	"$SCRIPT" > "$TMP_DIR/functions.sh"
[ -s "$TMP_DIR/functions.sh" ] || {
	echo "could not extract OpenSSH PID-file lifecycle functions" >&2
	exit 1
}

. "$TMP_DIR/functions.sh"

# The extracted production functions do not include the script-level globals.
# Model the configured daemon executable and the /proc/PID/exe symlink.
sshd_bin="$TMP_DIR/sshd"
sshd_other_bin="$TMP_DIR/not-sshd"
: > "$sshd_bin"
: > "$sshd_other_bin"
chmod 755 "$sshd_bin" "$sshd_other_bin"
dir_storage="$TMP_DIR/hostkeys"
SSHD_STORAGE_TEST_OWNER=$(id -u)
SSHD_STORAGE_TEST_STAT_FAIL=0
stat()
{
	if [ "$1" = "-c" ] && [ "$2" = "%u:%a:%h" ] && [ "$3" = "$SSHD_STORAGE_TEST_CONFIG_PATH" ]; then
		[ "$SSHD_STORAGE_TEST_CONFIG_STAT_FAIL" = "0" ] || return 74
		if [ -n "$SSHD_STORAGE_TEST_CONFIG_METADATA" ]; then
			printf '%s\n' "$SSHD_STORAGE_TEST_CONFIG_METADATA"
		else
			actual_mode=$(/usr/bin/stat -c '%a' "$3") || return $?
			actual_links=$(/usr/bin/stat -c '%h' "$3") || return $?
			printf '%s:%s:%s\n' "$SSHD_STORAGE_TEST_CONFIG_OWNER" "$actual_mode" "$actual_links"
		fi
		return 0
	fi
	if [ "$1" = "-c" ] && [ "$2" = "%u:%h" ] && [ "$3" = "$SSHD_STORAGE_TEST_KEY_PATH" ]; then
		[ "$SSHD_STORAGE_TEST_KEY_STAT_FAIL" = "0" ] || return 73
		actual_links=$(/usr/bin/stat -c '%h' "$3") || return $?
		printf '%s:%s\n' "$SSHD_STORAGE_TEST_KEY_OWNER" "$actual_links"
		return 0
	fi
	if [ "$1" = "-c" ] && [ "$2" = "%u:%a" ] && [ "$3" = "$dir_storage" ]; then
		[ "$SSHD_STORAGE_TEST_STAT_FAIL" = "0" ] || return 72
		actual_mode=$(/usr/bin/stat -c '%a' "$3") || return $?
		printf '%s:%s\n' "$SSHD_STORAGE_TEST_OWNER" "$actual_mode"
		return 0
	fi
	command stat "$@"
}

SSHD_PROC_ROOT="$TMP_DIR/proc"
pid_file="$TMP_DIR/sshd.pid"
MOCK_SIGNAL_LOG="$TMP_DIR/signals.log"
export SSHD_PROC_ROOT MOCK_SIGNAL_LOG

kill()
{
	printf '%s\n' "$*" >> "$MOCK_SIGNAL_LOG"
	return "${MOCK_KILL_STATUS:-0}"
}

logger()
{
	:
}

make_sshd_process()
{
	process_pid="$1"
	process_start_time="$2"
	mkdir -p "$SSHD_PROC_ROOT/$process_pid"
	ln -s "$sshd_bin" "$SSHD_PROC_ROOT/$process_pid/exe"
	printf '%s\n' sshd > "$SSHD_PROC_ROOT/$process_pid/comm"
	printf 'Uid:\t0\t0\t0\t0\n' > "$SSHD_PROC_ROOT/$process_pid/status"
	printf '%s\n' \
		"$process_pid (sshd) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 $process_start_time 0 0 0" \
		> "$SSHD_PROC_ROOT/$process_pid/stat"
}

make_sshd_process 4242 123456
printf '%s\n' 4242 > "$pid_file"
: > "$MOCK_SIGNAL_LOG"
func_reload
[ "$(cat "$MOCK_SIGNAL_LOG")" = "-HUP 4242" ] || {
	echo "valid sshd PID file did not signal exactly its verified PID" >&2
	exit 1
}

# A root process can spoof comm=sshd; its executable must also match sshd_bin.
rm -f "$SSHD_PROC_ROOT/4242/exe"
ln -s "$sshd_other_bin" "$SSHD_PROC_ROOT/4242/exe"
: > "$MOCK_SIGNAL_LOG"
if func_reload; then
	echo "reload accepted a root process with comm=sshd but a different executable" >&2
	exit 1
fi
[ ! -s "$MOCK_SIGNAL_LOG" ] || {
	echo "reload signalled a process whose executable did not match sshd_bin" >&2
	exit 1
}
rm -f "$SSHD_PROC_ROOT/4242/exe"
ln -s "$sshd_bin" "$SSHD_PROC_ROOT/4242/exe"

# A stale PID which now belongs to a different process must never be signalled.
printf '%s\n' httpd > "$SSHD_PROC_ROOT/4242/comm"
: > "$MOCK_SIGNAL_LOG"
if func_reload; then
	echo "reload accepted a PID owned by a different process" >&2
	exit 1
fi
[ ! -s "$MOCK_SIGNAL_LOG" ] || {
	echo "reload signalled a PID owned by a different process" >&2
	exit 1
}
printf '%s\n' sshd > "$SSHD_PROC_ROOT/4242/comm"

# comm is caller-controlled; a reused PID with an sshd name but non-root UID
# must not be treated as the privileged daemon that owns the PID file.
printf 'Uid:\t1000\t1000\t1000\t1000\n' > "$SSHD_PROC_ROOT/4242/status"
: > "$MOCK_SIGNAL_LOG"
if func_reload; then
	echo "reload accepted a non-root process spoofing the sshd comm name" >&2
	exit 1
fi
[ ! -s "$MOCK_SIGNAL_LOG" ] || {
	echo "reload signalled an unprivileged process with a spoofed sshd name" >&2
	exit 1
}

# Missing or malformed UID records are unknown identity, not a valid root sshd.
printf 'Uid:\t0\t0\n' > "$SSHD_PROC_ROOT/4242/status"
: > "$MOCK_SIGNAL_LOG"
if func_reload; then
	echo "reload accepted a malformed process UID record" >&2
	exit 1
fi
[ ! -s "$MOCK_SIGNAL_LOG" ] || {
	echo "reload signalled a process with malformed UID identity" >&2
	exit 1
}
printf 'Uid:\t0\t0\t0\t0\n' > "$SSHD_PROC_ROOT/4242/status"

# Reject malformed, empty and privileged PID values before any signal attempt.
for invalid_pid in '' '4242 extra' '0' '1' '42x' '999999999999999999999999'; do
	printf '%s\n' "$invalid_pid" > "$pid_file"
	: > "$MOCK_SIGNAL_LOG"
	if func_reload; then
		echo "reload accepted invalid PID value '$invalid_pid'" >&2
		exit 1
	fi
	[ ! -s "$MOCK_SIGNAL_LOG" ] || {
		echo "reload signalled invalid PID value '$invalid_pid'" >&2
		exit 1
	}
done

# A symlinked PID file must not be followed.
printf '%s\n' 4242 > "$TMP_DIR/pid-target"
rm -f "$pid_file"
ln -s "$TMP_DIR/pid-target" "$pid_file"
: > "$MOCK_SIGNAL_LOG"
if func_reload; then
	echo "reload accepted a symlinked PID file" >&2
	exit 1
fi
[ ! -s "$MOCK_SIGNAL_LOG" ] || {
	echo "reload signalled through a symlinked PID file" >&2
	exit 1
}
rm -f "$pid_file"

# A missing /proc identity (including a stale PID) must fail closed.
printf '%s\n' 4242 > "$pid_file"
rm -rf "$SSHD_PROC_ROOT/4242"
: > "$MOCK_SIGNAL_LOG"
if func_reload; then
	echo "reload accepted a stale PID with no procfs identity" >&2
	exit 1
fi
[ ! -s "$MOCK_SIGNAL_LOG" ] || {
	echo "reload signalled a stale PID with no procfs identity" >&2
	exit 1
}

# A process identity change between the two /proc reads must be rejected.
sshd_process_start_time()
{
	identity_read_count=$(cat "$TMP_DIR/identity-count" 2>/dev/null || printf '0')
	identity_read_count=$((identity_read_count + 1))
	printf '%s\n' "$identity_read_count" > "$TMP_DIR/identity-count"
	if [ "$identity_read_count" -eq 1 ]; then
		printf '%s\n' 123456
	else
		printf '%s\n' 654321
	fi
}
: > "$TMP_DIR/identity-count"
: > "$MOCK_SIGNAL_LOG"
if func_reload; then
	echo "reload accepted a changed PID identity" >&2
	exit 1
fi
[ ! -s "$MOCK_SIGNAL_LOG" ] || {
	echo "reload signalled after the PID identity changed" >&2
	exit 1
}
. "$TMP_DIR/functions.sh"

# Signal errors must be returned to the caller rather than reported as success.
make_sshd_process 4242 123456
MOCK_KILL_STATUS=37
export MOCK_KILL_STATUS
if func_reload; then
	echo "reload hid a failed SIGHUP operation" >&2
	exit 1
else
	reload_status=$?
fi
[ "$reload_status" -eq 37 ] || {
	echo "reload returned $reload_status instead of signal status 37" >&2
	exit 1
}


# Direct stop must delegate to the shared tri-state stop transaction.
PROCESS_LIFECYCLE_LIB="$TMP_DIR/process_lifecycle.sh"
MOCK_STOP_LOG="$TMP_DIR/stop-helper.log"
export PROCESS_LIFECYCLE_LIB MOCK_STOP_LOG
cat > "$PROCESS_LIFECYCLE_LIB" <<'STUB'
pl_stop_named()
{
	printf '%s\n' "$*" >> "$MOCK_STOP_LOG"
	return "${MOCK_STOP_STATUS:-0}"
}
STUB
: > "$MOCK_STOP_LOG"
func_stop
[ "$(cat "$MOCK_STOP_LOG")" = "sshd 3 2" ] || {
	echo "direct stop did not invoke the bounded shared SSH lifecycle helper" >&2
	exit 1
}
(
	# Firmware ash may omit CONFIG_ASH_CMDCMD. The shared helper is a shell
	# function loaded above, so stop must invoke it without command -v.
	command() { return 127; }
	: > "$MOCK_STOP_LOG"
	func_stop || {
		no_command_status=$?
		echo "direct stop required optional command builtin (status=$no_command_status)" >&2
		exit 1
	}
	[ "$(cat "$MOCK_STOP_LOG")" = "sshd 3 2" ] || {
		echo "no-command stop did not invoke the bounded shared helper" >&2
		exit 1
	}
)

MOCK_STOP_STATUS=37
export MOCK_STOP_STATUS
: > "$MOCK_STOP_LOG"
if func_stop; then
	echo "direct stop hid a failed shared stop transaction" >&2
	exit 1
else
	stop_status=$?
fi
[ "$stop_status" -eq 37 ] || {
	echo "direct stop returned $stop_status instead of helper status 37" >&2
	exit 1
}
[ "$(cat "$MOCK_STOP_LOG")" = "sshd 3 2" ] || {
	echo "failed stop did not use the shared helper" >&2
	exit 1
}

# A missing helper is UNKNOWN: never fall back to killall.
PROCESS_LIFECYCLE_LIB="$TMP_DIR/missing-process-lifecycle.sh"
export PROCESS_LIFECYCLE_LIB
: > "$MOCK_STOP_LOG"
if func_stop; then
	echo "direct stop succeeded without its required lifecycle helper" >&2
	exit 1
else
	stop_status=$?
fi
[ "$stop_status" -eq 2 ] && [ ! -s "$MOCK_STOP_LOG" ] || {
	echo "missing helper did not fail closed" >&2
	exit 1
}

# The persistent host-key directory is a trust boundary: root sshd must never
# adopt keys from an attacker-owned or group/other-writable directory.
mkdir -m 755 "$dir_storage"
# A private key remains writable by its owner even after chmod 0600. Reject a
# foreign-owned key before changing its mode or asking ssh-keygen to load it.
ssh_keygen_bin=/bin/true
SSHD_STORAGE_TEST_KEY_PATH="$dir_storage/ownership-test-key"
SSHD_STORAGE_TEST_KEY_OWNER=$(id -u)
SSHD_STORAGE_TEST_KEY_STAT_FAIL=0
printf 'key-material\n' > "$SSHD_STORAGE_TEST_KEY_PATH"
chmod 644 "$SSHD_STORAGE_TEST_KEY_PATH"
func_validate_host_key "$SSHD_STORAGE_TEST_KEY_PATH" required || {
	echo "rejected a current-UID host key" >&2
	exit 1
}
[ "$(/usr/bin/stat -c '%a' "$SSHD_STORAGE_TEST_KEY_PATH")" = "600" ] || {
	echo "accepted host key was not restricted to mode 0600" >&2
	exit 1
}
chmod 644 "$SSHD_STORAGE_TEST_KEY_PATH"
if [ "$SSHD_STORAGE_TEST_KEY_OWNER" = "0" ]; then
	SSHD_STORAGE_TEST_FOREIGN_KEY_OWNER=1
else
	SSHD_STORAGE_TEST_FOREIGN_KEY_OWNER=0
fi
SSHD_STORAGE_TEST_KEY_OWNER=$SSHD_STORAGE_TEST_FOREIGN_KEY_OWNER
if func_validate_host_key "$SSHD_STORAGE_TEST_KEY_PATH" required; then
	echo "accepted a host key owned by a different UID" >&2
	exit 1
fi
[ "$(/usr/bin/stat -c '%a' "$SSHD_STORAGE_TEST_KEY_PATH")" = "644" ] || {
	echo "changed permissions on a foreign-owned host key" >&2
	exit 1
}
SSHD_STORAGE_TEST_KEY_OWNER=$(id -u)
SSHD_STORAGE_TEST_KEY_STAT_FAIL=1
if func_validate_host_key "$SSHD_STORAGE_TEST_KEY_PATH" required; then
	echo "accepted host-key ownership after stat failure" >&2
	exit 1
fi
SSHD_STORAGE_TEST_KEY_STAT_FAIL=0
rm -f "$SSHD_STORAGE_TEST_KEY_PATH"
func_storage_dir_check || {
	echo "rejected safe root-owned mode-0755 host-key directory" >&2
	exit 1
}
chmod 700 "$dir_storage"
func_storage_dir_check || {
	echo "rejected safe root-owned mode-0700 host-key directory" >&2
	exit 1
}
for unsafe_mode in 772 775 777 702 707 757; do
	chmod "$unsafe_mode" "$dir_storage"
	if func_storage_dir_check; then
		echo "accepted group/other-writable host-key storage mode $unsafe_mode" >&2
		exit 1
	fi
	[ "$(/usr/bin/stat -c '%a' "$dir_storage")" = "$unsafe_mode" ] || {
		echo "host-key directory rejection modified mode $unsafe_mode" >&2
		exit 1
	}
done

# A directory owned by a different effective UID is untrusted even when it is mode 0700.
chmod 700 "$dir_storage"
if [ "$SSHD_STORAGE_TEST_OWNER" = "0" ]; then SSHD_STORAGE_TEST_FOREIGN_OWNER=1; else SSHD_STORAGE_TEST_FOREIGN_OWNER=0; fi
SSHD_STORAGE_TEST_OWNER=$SSHD_STORAGE_TEST_FOREIGN_OWNER
if func_storage_dir_check; then
	echo "accepted host-key storage owned by a different UID" >&2
	exit 1
fi
SSHD_STORAGE_TEST_OWNER=$(id -u)

# Stat failure and malformed metadata are UNKNOWN, not trusted state.
SSHD_STORAGE_TEST_STAT_FAIL=1
if func_storage_dir_check; then
	echo "accepted host-key storage after a stat failure" >&2
	exit 1
fi
SSHD_STORAGE_TEST_STAT_FAIL=0
stat()
{
	if [ "$1" = "-c" ] && [ "$2" = "%u:%a" ] && [ "$3" = "$dir_storage" ]; then
		printf '%s:888\n' "$SSHD_STORAGE_TEST_OWNER"
		return 0
	fi
	command stat "$@"
}
if func_storage_dir_check; then
	echo "accepted malformed host-key storage mode metadata" >&2
	exit 1
fi

# Restore the regular stat fixture before testing directory creation.
stat()
{
	if [ "$1" = "-c" ] && [ "$2" = "%u:%a:%h" ] && [ "$3" = "$SSHD_STORAGE_TEST_CONFIG_PATH" ]; then
		[ "$SSHD_STORAGE_TEST_CONFIG_STAT_FAIL" = "0" ] || return 74
		if [ -n "$SSHD_STORAGE_TEST_CONFIG_METADATA" ]; then
			printf '%s\n' "$SSHD_STORAGE_TEST_CONFIG_METADATA"
		else
			actual_mode=$(/usr/bin/stat -c '%a' "$3") || return $?
			actual_links=$(/usr/bin/stat -c '%h' "$3") || return $?
			printf '%s:%s:%s\n' "$SSHD_STORAGE_TEST_CONFIG_OWNER" "$actual_mode" "$actual_links"
		fi
		return 0
	fi
	if [ "$1" = "-c" ] && [ "$2" = "%u:%a" ] && [ "$3" = "$dir_storage" ]; then
		actual_mode=$(/usr/bin/stat -c '%a' "$3") || return $?
		printf '%s:%s\n' "$SSHD_STORAGE_TEST_OWNER" "$actual_mode"
		return 0
	fi
	command stat "$@"
}

# A pre-planted symlink or non-directory path is never followed or modified.
rm -rf "$dir_storage"
mkdir "$TMP_DIR/hostkey-victim"
printf 'sentinel\n' > "$TMP_DIR/hostkey-victim/sentinel"
ln -s "$TMP_DIR/hostkey-victim" "$dir_storage"
if func_storage_dir_prepare; then
	echo "adopted a symlinked host-key storage directory" >&2
	exit 1
fi
[ -L "$dir_storage" ] || {
	echo "host-key storage symlink fixture was replaced" >&2
	exit 1
}
[ "$(cat "$TMP_DIR/hostkey-victim/sentinel")" = "sentinel" ] || {
	echo "host-key storage symlink victim was modified" >&2
	exit 1
}
rm -f "$dir_storage"
printf 'not-a-directory\n' > "$dir_storage"
if func_storage_dir_check; then
	echo "accepted a regular file as the host-key storage directory" >&2
	exit 1
fi
[ "$(cat "$dir_storage")" = "not-a-directory" ] || {
	echo "non-directory host-key path was modified" >&2
	exit 1
}
rm -f "$dir_storage"

# Fresh creation uses the expected mode and must pass the same post-create check.
func_storage_dir_prepare || {
	echo "could not prepare a trusted host-key storage directory" >&2
	exit 1
}
[ -d "$dir_storage" ] && [ ! -L "$dir_storage" ] || {
	echo "host-key directory preparation did not create a real directory" >&2
	exit 1
}
[ "$(/usr/bin/stat -c '%a' "$dir_storage")" = "755" ] || {
	echo "new host-key directory did not use the expected 0755 mode" >&2
	exit 1
}

# sshd_config controls authentication policy. A foreign owner, writable mode,
# or hard link lets another principal alter bytes consumed by root sshd.
sshd_config="$dir_storage/sshd_config.test"
SSHD_STORAGE_TEST_CONFIG_PATH="$sshd_config"
SSHD_STORAGE_TEST_CONFIG_OWNER=$(id -u)
SSHD_STORAGE_TEST_CONFIG_STAT_FAIL=0
SSHD_STORAGE_TEST_CONFIG_METADATA=
printf 'PermitRootLogin no\n' > "$sshd_config"
chmod 644 "$sshd_config"
func_config_path_check || {
	echo "rejected current-UID non-writable sshd configuration" >&2
	exit 1
}

chmod 666 "$sshd_config"
if func_config_path_check; then
	echo "accepted a group/other-writable sshd configuration" >&2
	exit 1
fi
[ "$(/usr/bin/stat -c '%a' "$sshd_config")" = "666" ] || {
	echo "configuration trust check modified unsafe mode" >&2
	exit 1
}
chmod 644 "$sshd_config"

if [ "$SSHD_STORAGE_TEST_CONFIG_OWNER" = "0" ]; then
	SSHD_STORAGE_TEST_FOREIGN_CONFIG_OWNER=1
else
	SSHD_STORAGE_TEST_FOREIGN_CONFIG_OWNER=0
fi
SSHD_STORAGE_TEST_CONFIG_OWNER=$SSHD_STORAGE_TEST_FOREIGN_CONFIG_OWNER
if func_config_path_check; then
	echo "accepted sshd configuration owned by a different UID" >&2
	exit 1
fi
SSHD_STORAGE_TEST_CONFIG_OWNER=$(id -u)

SSHD_STORAGE_TEST_CONFIG_METADATA="$(id -u):644:2"
if func_config_path_check; then
	echo "accepted a multiply-linked sshd configuration" >&2
	exit 1
fi
SSHD_STORAGE_TEST_CONFIG_METADATA=
ln "$sshd_config" "$TMP_DIR/sshd_config.alias"
if func_config_path_check; then
	echo "accepted an actually multiply-linked sshd configuration" >&2
	exit 1
fi
rm -f "$TMP_DIR/sshd_config.alias"

SSHD_STORAGE_TEST_CONFIG_STAT_FAIL=1
if func_config_path_check; then
	echo "accepted sshd configuration after stat failure" >&2
	exit 1
fi
SSHD_STORAGE_TEST_CONFIG_STAT_FAIL=0
SSHD_STORAGE_TEST_CONFIG_METADATA="$(id -u):888:1"
if func_config_path_check; then
	echo "accepted malformed sshd configuration mode" >&2
	exit 1
fi
SSHD_STORAGE_TEST_CONFIG_METADATA=

# Missing configuration is allowed so the start path can create it privately.
rm -f "$sshd_config"
func_config_path_check || {
	echo "rejected a missing sshd configuration path" >&2
	exit 1
}

printf '%s\n' "OpenSSH PID-file and direct-stop lifecycle regression: PASS"
