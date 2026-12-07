#!/bin/sh
# Validate Transmission and Aria start-state and exit-status propagation.
set -eu
ROOT_DIR=$(pwd)
TRANSMISSION_SRC="$ROOT_DIR/trunk/user/transmission/transmission.sh"
ARIA_SRC="$ROOT_DIR/trunk/user/aria2/aria.sh"
[ -f "$TRANSMISSION_SRC" ] && [ -f "$ARIA_SRC" ] || {
	echo "Run this test from the Padavan repository root" >&2
	exit 1
}
TMP_DIR=$(mktemp -d)
trap 'rm -rf "$TMP_DIR"' EXIT HUP INT TERM
STUB_DIR="$TMP_DIR/bin"
ARIA_START_STATUS_SOURCE="$TMP_DIR/aria-start-status-source.sh"
sed -e 's|if ! aria_require_storage_root; then|if false; then|' \
    -e 's|if ! aria_pin_start_directories; then|if ! aria_test_storage_pin; then|' \
    -e "s|/sbin/storage_tree_permissions|$STUB_DIR/storage_tree_permissions|g" \
    -e "s|/sbin/storage_file|$STUB_DIR/storage_file|g" \
    "$ARIA_SRC" > "$ARIA_START_STATUS_SOURCE"
ARIA_START_STATUS_SRC="$TMP_DIR/aria-start-status-full.sh"
{
	cat <<'ARIA_TEST_STORAGE_PIN'
# This suite tests daemon launch/readiness status, not the managed-media trust
# boundary. Use the legacy fixture paths after replacing the production pin
# call; descriptor/symlink behavior is covered by storage_path_symlink.sh.
aria_test_storage_pin()
{
	aria_test_root=$(cd -P "$DIR_LINK" && pwd -P) || return 1
	DIR_CFG="${DIR_LINK}/config"
	DIR_DL1="$(dirname "$aria_test_root")/Downloads"
	[ -d "$DIR_DL1" ] || DIR_DL1="${DIR_LINK}/downloads"
	exec 7< "$DIR_CFG" || return 1
	exec 9< "$DIR_DL1" || return 1
	DIR_CFG="/proc/self/fd/7/."
	DIR_DL1="/proc/self/fd/9/."
	return 0
}
ARIA_TEST_STORAGE_PIN
	cat "$ARIA_START_STATUS_SOURCE"
} > "$ARIA_START_STATUS_SRC"
prepare_transmission_root()
{
	transmission_link_root=$1
	transmission_media_root="${transmission_link_root}.media"
	mkdir -p "$transmission_media_root/volume/transmission"
	ln -s "$transmission_media_root/volume/transmission" "$transmission_link_root"
}
render_transmission_launcher()
{
	transmission_output=$1
	transmission_link_root=$2
	transmission_media_root="${transmission_link_root}.media"
	sed -e "s|SVC_PATH=\"/usr/bin/transmission-daemon\"|SVC_PATH=\"$STUB_DIR/transmission-daemon\"|" \
	    -e "s|DIR_LINK=\"/mnt/transmission\"|DIR_LINK=\"$transmission_link_root\"|" \
	    -e "s|/sbin/storage_tree_permissions|$STUB_DIR/storage_tree_permissions|g" \
	    -e "s|/sbin/storage_file|$STUB_DIR/storage_file|g" \
    -e "s|^    transmission_media_root=.*|    transmission_media_root=\"\${1:-$transmission_media_root}\"|" \
	    "$TRANSMISSION_SRC" > "$transmission_output"
}
mkdir -p "$STUB_DIR" "$TMP_DIR/aria/config" "$TMP_DIR/Downloads"
"${CC:-cc}" -std=gnu89 -Wall -Wextra -Werror \
    -I "$ROOT_DIR/trunk/user/rc/src" \
    "$ROOT_DIR/trunk/user/rc/src/tests/storage_file_ops_test_cli.c" \
    -o "$STUB_DIR/storage_file"
prepare_transmission_root "$TMP_DIR/transmission"
mkdir -p "$TMP_DIR/transmission/config" "$TMP_DIR/transmission/incomplete" \
	"$TMP_DIR/transmission/watch"
printf '%s\n' '{"umask": 0, "download-dir": "/existing"}' > "$TMP_DIR/transmission/config/settings.json"
: > "$TMP_DIR/aria/config/aria2.conf"
: > "$TMP_DIR/aria/config/incomplete.lst"
cat > "$STUB_DIR/pidof" <<'EOF'
#!/bin/sh
[ -z "${STORAGE_TEST_TRACE_FILE:-}" ] || printf 'pidof called=%s running=%s post=%s initial=%s\n' \
	"${STORAGE_TEST_LAUNCH_CALLED_FILE:-}" "${STORAGE_TEST_RUNNING_FILE:-}" \
	"${STORAGE_TEST_POST_PIDOF_STATUS:-}" "${STORAGE_TEST_START_PIDOF_STATUS:-}" >> "$STORAGE_TEST_TRACE_FILE"
if [ -e "${STORAGE_TEST_LAUNCH_CALLED_FILE:-/nonexistent}" ]; then
	if [ "${STORAGE_TEST_POST_PIDOF_STATUS:-auto}" = "2" ]; then
		exit 2
	fi
	if [ -e "$STORAGE_TEST_RUNNING_FILE" ]; then
		printf '%s\n' 123
		exit 0
	fi
	exit 1
fi
if [ -n "${STORAGE_TEST_START_PIDOF_OUTPUT:-}" ]; then
	printf '%s\n' "$STORAGE_TEST_START_PIDOF_OUTPUT"
fi
exit "${STORAGE_TEST_START_PIDOF_STATUS:-1}"
EOF
cat > "$STUB_DIR/nvram" <<'EOF'
#!/bin/sh
case "$2" in
	trmd_pport) echo 51413 ;;
	trmd_rport) echo 9091 ;;
	aria_pport) echo 16888 ;;
	aria_rport) echo 6800 ;;
	http_username) echo admin ;;
	http_passwd) echo unused ;;
	http_proto) echo "${STORAGE_TEST_HTTP_PROTO:-0}" ;;
	*) exit 1 ;;
esac
EOF
cat > "$STUB_DIR/hexdump" <<'EOF'
#!/bin/sh
if [ "${STORAGE_TEST_HEXDUMP_STATUS:-0}" -ne 0 ]; then
	exit "$STORAGE_TEST_HEXDUMP_STATUS"
fi
printf '%s' '0123456789abcdef0123456789abcdef'
EOF
chmod 755 "$STUB_DIR/hexdump"

cat > "$STUB_DIR/start-stop-daemon" <<'EOF'
#!/bin/sh
fd3_target=$(readlink -f /proc/self/fd/3 2>/dev/null) || exit 87
[ -f /proc/self/fd/3 ] || exit 88
[ -z "${STORAGE_TEST_TRACE_FILE:-}" ] || {
	printf 'start-stop-daemon:%s\n' "$*" >> "$STORAGE_TEST_TRACE_FILE"
	printf 'start-stop-daemon-fd3=%s\n' "$fd3_target" >> "$STORAGE_TEST_TRACE_FILE"
}
pidfile=""
after_daemon_separator=0
while [ "$#" -gt 0 ]; do
	if [ "$1" = "--" ] && [ "$after_daemon_separator" -eq 0 ]; then
		after_daemon_separator=1
		shift
		continue
	fi
	if [ "$after_daemon_separator" -eq 1 ] && [ "$1" = "-x" ]; then
		[ "$#" -ge 2 ] || exit 89
		pidfile=$2
		shift 2
		continue
	fi
	shift
done
[ -z "${STORAGE_TEST_START_MARKER:-}" ] || printf '%s\n' 123 >> "$STORAGE_TEST_START_MARKER"
: > "$STORAGE_TEST_LAUNCH_CALLED_FILE"
if [ "${STORAGE_TEST_START_STATUS:-23}" -ne 0 ]; then
	exit "$STORAGE_TEST_START_STATUS"
fi
if [ "${STORAGE_TEST_START_NO_PID:-0}" = 0 ] && [ -n "$pidfile" ]; then
	[ -d /proc/self/fd/5 ] || exit 90
	case "$pidfile" in
		/proc/self/fd/5/./transmission.pid) ;;
		*) exit 91 ;;
	esac
	fd5_target=$(readlink -f /proc/self/fd/5) || exit 92
	printf '%s\n' 123 > "$pidfile" || exit 93
	[ -z "${STORAGE_TEST_TRACE_FILE:-}" ] ||
		printf 'start-stop-daemon-fd5=%s\n' "$fd5_target" >> "$STORAGE_TEST_TRACE_FILE"
fi
if [ "${STORAGE_TEST_START_NO_PID:-0}" = 0 ]; then
	: > "$STORAGE_TEST_PENDING_FILE"
fi
exit 0
EOF
cat > "$STUB_DIR/sleep" <<'EOF'
#!/bin/sh
[ -z "${STORAGE_TEST_TRACE_FILE:-}" ] || echo "sleep: $*" >> "$STORAGE_TEST_TRACE_FILE"
printf '%s\n' "$*" >> "$STORAGE_TEST_SLEEP_LOG"
if [ -e "$STORAGE_TEST_PENDING_FILE" ]; then
	rm -f "$STORAGE_TEST_PENDING_FILE"
	: > "$STORAGE_TEST_RUNNING_FILE"
	if [ -n "${STORAGE_TEST_PROC_ROOT:-}" ]; then
		mkdir -p "$STORAGE_TEST_PROC_ROOT/123"
		ln -sf "$STORAGE_TEST_DAEMON_EXE" "$STORAGE_TEST_PROC_ROOT/123/exe"
		if [ "${STORAGE_TEST_POST_PIDOF_STATUS:-auto}" = 2 ]; then
			printf '%s\n' 'malformed process stat' > "$STORAGE_TEST_PROC_ROOT/123/stat"
		else
			printf '%s (%s) S 1 1 1 0 -1 0 0 0 0 0 0 0 0 0 0 0 1 0 2001\n' 123 "$STORAGE_TEST_DAEMON_COMM" > "$STORAGE_TEST_PROC_ROOT/123/stat"
		fi
	fi
	exit 0
fi
exec /bin/sleep "$@"
EOF
cat > "$STUB_DIR/logger" <<'EOF'
#!/bin/sh
[ -z "${STORAGE_TEST_LOGGER_TRACE_FILE:-}" ] ||
    printf 'logger:%s\n' "$*" >> "$STORAGE_TEST_LOGGER_TRACE_FILE"
exit "${STORAGE_TEST_LOGGER_STATUS:-0}"
EOF
cat > "$STUB_DIR/transmission-daemon" <<'EOF'
#!/bin/sh
if [ "${STORAGE_TEST_GENERATOR_STATUS:-0}" -ne 0 ]; then
	exit "$STORAGE_TEST_GENERATOR_STATUS"
fi
if [ "${STORAGE_TEST_GENERATOR_EMPTY:-0}" -eq 0 ]; then
	if [ "${STORAGE_TEST_GENERATOR_NO_UMASK:-0}" -eq 0 ]; then
		printf '%s\n' '{"umask": 18, "download-dir": "/generated"}' >&2
	else
		printf '%s\n' '{"download-dir": "/generated"}' >&2
	fi
fi
exit 0
EOF

cat > "$STUB_DIR/aria2c" <<'EOF'
#!/bin/sh
exit 0
EOF
cat > "$STUB_DIR/sed" <<'EOF'
#!/bin/sh
if [ "${STORAGE_TEST_SED_STATUS:-0}" -ne 0 ]; then
	exit "$STORAGE_TEST_SED_STATUS"
fi
exec /bin/sed "$@"
EOF
cat > "$STUB_DIR/cat" <<'EOF'
#!/bin/sh
if [ "${STORAGE_TEST_CAT_STATUS:-0}" -ne 0 ]; then
	exit "$STORAGE_TEST_CAT_STATUS"
fi
if [ -n "${STORAGE_TEST_CAT_BARRIER:-}" ]; then
	: > "$STORAGE_TEST_CAT_BARRIER/entered.$$"
	attempt=0
	while :; do
		entered=0
		for marker in "$STORAGE_TEST_CAT_BARRIER"/entered.*; do
			[ -f "$marker" ] && entered=$((entered + 1))
		done
		[ "$entered" -ge 2 ] && break
		attempt=$((attempt + 1))
		[ "$attempt" -lt 30 ] || exit 91
		sleep 1
	done
	staged=0
	for path in "$STORAGE_TEST_CONFIG_DIR"/aria2.conf.tmp.*; do
		[ -f "$path" ] && staged=$((staged + 1))
	done
	printf '%s\n' "$staged" >> "$STORAGE_TEST_TEMP_COUNT"
	: > "$STORAGE_TEST_CAT_BARRIER/checked.$$"
	attempt=0
	while :; do
		checked=0
		for marker in "$STORAGE_TEST_CAT_BARRIER"/checked.*; do
			[ -f "$marker" ] && checked=$((checked + 1))
		done
		[ "$checked" -ge 2 ] && break
		attempt=$((attempt + 1))
		[ "$attempt" -lt 30 ] || exit 92
		sleep 1
	done
fi
exec /bin/cat "$@"
EOF
cat > "$STUB_DIR/mv" <<'EOF'
#!/bin/sh
if [ "${STORAGE_TEST_MV_STATUS:-0}" -ne 0 ]; then
	exit "$STORAGE_TEST_MV_STATUS"
fi
exec /bin/mv "$@"
EOF
cat > "$STUB_DIR/mkdir" <<'EOF'
#!/bin/sh
if [ -n "${STORAGE_TEST_MKDIR_FAIL_PATH:-}" ]; then
	expected=$(readlink -f "$STORAGE_TEST_MKDIR_FAIL_PATH" 2>/dev/null || printf '%s' "$STORAGE_TEST_MKDIR_FAIL_PATH")
	for path in "$@"; do
		[ "$path" = -p ] && continue
		candidate=$(readlink -f "$path" 2>/dev/null || printf '%s' "$path")
		[ "$candidate" = "$expected" ] && exit 9
	done
fi
exec /bin/mkdir "$@"
EOF
cat > "$STUB_DIR/chown" <<'EOF'
#!/bin/sh
if [ -n "${STORAGE_TEST_CHOWN_FAIL_PATH:-}" ]; then
	expected=$(readlink -f "$STORAGE_TEST_CHOWN_FAIL_PATH" 2>/dev/null || printf '%s' "$STORAGE_TEST_CHOWN_FAIL_PATH")
	for path in "$@"; do
		case "$path" in -*) continue ;; esac
		candidate=$(readlink -f "$path" 2>/dev/null || printf '%s' "$path")
		[ "$candidate" = "$expected" ] && exit 9
	done
fi
exit 0
EOF
cat > "$STUB_DIR/chmod" <<'EOF'
#!/bin/sh
if [ -n "${STORAGE_TEST_CHMOD_FAIL_PATH:-}" ]; then
	last=""
	for path in "$@"; do last="$path"; done
	expected=$(readlink -f "$STORAGE_TEST_CHMOD_FAIL_PATH" 2>/dev/null || printf '%s' "$STORAGE_TEST_CHMOD_FAIL_PATH")
	candidate=$(readlink -f "$last" 2>/dev/null || printf '%s' "$last")
	[ "$candidate" = "$expected" ] && exit 9
fi
exec /bin/chmod "$@"
EOF

cat > "$STUB_DIR/storage_tree_permissions" <<'EOF'
#!/bin/sh
# Test adapter for the rc applet: check the launcher's inherited directory fd.
[ "$#" -eq 3 ] || exit 64
case "$1" in
	5|6|7|9) ;;
	*) exit 64 ;;
esac
[ -d "/proc/self/fd/$1" ] || exit 9
actual=$(readlink -f "/proc/self/fd/$1") || exit 9
case "$2" in -|nobody) ;; *) exit 64 ;; esac
case "$3" in -) ;; *[!0-7]*|'') exit 64 ;; esac
if [ "$2" != "-" ] && [ -n "${STORAGE_TEST_CHOWN_FAIL_PATH:-}" ]; then
	expected=$(readlink -f "$STORAGE_TEST_CHOWN_FAIL_PATH" 2>/dev/null || printf '%s' "$STORAGE_TEST_CHOWN_FAIL_PATH")
	[ "$actual" = "$expected" ] && exit 9
fi
if [ "$3" != "-" ] && [ -n "${STORAGE_TEST_CHMOD_FAIL_PATH:-}" ]; then
	expected=$(readlink -f "$STORAGE_TEST_CHMOD_FAIL_PATH" 2>/dev/null || printf '%s' "$STORAGE_TEST_CHMOD_FAIL_PATH")
	[ "$actual" = "$expected" ] && exit 9
fi
if [ "$2" = "-" ] && [ "$3" = "-" ] && [ -n "${STORAGE_TEST_VALIDATE_FAIL_PATH:-}" ]; then
	expected=$(readlink -f "$STORAGE_TEST_VALIDATE_FAIL_PATH" 2>/dev/null || printf '%s' "$STORAGE_TEST_VALIDATE_FAIL_PATH")
	[ "$actual" = "$expected" ] && exit 10
fi
[ -z "${STORAGE_TEST_TRACE_FILE:-}" ] ||
	printf 'storage_tree_permissions fd=%s owner=%s mode=%s path=%s\n' "$1" "$2" "$3" "$actual" >> "$STORAGE_TEST_TRACE_FILE"
exit 0
EOF
if [ -n "${BUSYBOX_BIN:-}" ]; then
	# BusyBox ash launchers prepend STUB_DIR to PATH for command stubs.
	# Put the real firmware stat applet in that first directory.
	ln -s "$BUSYBOX_BIN" "$STUB_DIR/stat"
fi
chmod 755 "$STUB_DIR/"*
if [ -n "${BUSYBOX_BIN:-}" ]; then
	# Exercise discovery and the required GNU-style identity format through
	# the same prefixed PATH inherited by each launcher.
	PATH="$STUB_DIR:$PATH" "$BUSYBOX_BIN" ash -c '
		command -v stat >/dev/null &&
		stat -L -c "%d:%i" "$1" >/dev/null
	' sh "$BUSYBOX_BIN" || {
		echo "BusyBox ash test PATH cannot resolve the stat applet" >&2
		exit 1
	}
fi
render_transmission_launcher "$TMP_DIR/transmission.sh" "$TMP_DIR/transmission"
sed \
	-e "s|SVC_PATH=\"/usr/bin/aria2c\"|SVC_PATH=\"$STUB_DIR/aria2c\"|" \
	-e "s|DIR_LINK=\"/mnt/aria\"|DIR_LINK=\"$TMP_DIR/aria\"|" \
	"$ARIA_START_STATUS_SRC" > "$TMP_DIR/aria.sh"
run_launcher()
{
	launcher=$1
	start_status=$2
	logger_status=$3
	cat_status=${4:-0}
	mv_status=${5:-0}
	start_marker=${6:-}
	cat_barrier=${7:-}
	config_dir=${8:-}
	temp_count=${9:-}
	mkdir_fail_path=${13:-}
	chmod_fail_path=${14:-}
	chown_fail_path=${15:-}
	inherited_config_tmp=${16:-}
	generator_no_umask=${17:-0}
	generator_status=${10:-0}
	sed_status=${11:-0}
	generator_empty=${12:-0}
	pidof_status=${18:-1}
	pidof_output=${19:-}
	start_no_pid=${20:-0}
	post_pidof_status=${21:-auto}
	hexdump_status=${22:-0}
	http_proto=${23:-0}
	tree_validate_fail_path=${24:-}
	launch_state_dir=$(mktemp -d "$TMP_DIR/launch-state.XXXXXX")
	launch_called_file="$launch_state_dir/called"
	pending_file="$launch_state_dir/pending"
	running_file="$launch_state_dir/running"
	sleep_log="$launch_state_dir/sleep.log"
	trace_file="$launch_state_dir/trace.log"
	output_file="$launch_state_dir/output.log"
	proc_root="$launch_state_dir/proc"
	mkdir -p "$proc_root/1"
	ln -s /bin/sleep "$proc_root/1/exe"
	printf '%s\n' '1 (init) S 1 1 1 0 -1 0 0 0 0 0 0 0 0 0 0 0 1 0 1001' > "$proc_root/1/stat"
	case "$launcher" in
		*aria*.sh) daemon_comm=aria2c; daemon_exe="$STUB_DIR/aria2c" ;;
		*) daemon_comm=transmission-daemon; daemon_exe="$STUB_DIR/transmission-daemon" ;;
	esac
	LAST_LAUNCH_STATE_DIR=$launch_state_dir
	LAST_LAUNCH_OUTPUT=$output_file
	if [ -n "${BUSYBOX_BIN:-}" ]; then
		PATH="$STUB_DIR:$PATH" STORAGE_TEST_START_STATUS="$start_status" STORAGE_TEST_LOGGER_STATUS="$logger_status" STORAGE_TEST_CAT_STATUS="$cat_status" STORAGE_TEST_MV_STATUS="$mv_status" STORAGE_TEST_START_MARKER="$start_marker" STORAGE_TEST_START_PIDOF_STATUS="$pidof_status" STORAGE_TEST_START_PIDOF_OUTPUT="$pidof_output" STORAGE_TEST_POST_PIDOF_STATUS="$post_pidof_status" STORAGE_TEST_START_NO_PID="$start_no_pid" STORAGE_TEST_LAUNCH_CALLED_FILE="$launch_called_file" STORAGE_TEST_PENDING_FILE="$pending_file" STORAGE_TEST_RUNNING_FILE="$running_file" STORAGE_TEST_SLEEP_LOG="$sleep_log" STORAGE_TEST_TRACE_FILE="$trace_file" STORAGE_TEST_LOGGER_TRACE_FILE="$trace_file.logger" STORAGE_TEST_PROC_ROOT="$proc_root" STORAGE_TEST_DAEMON_EXE="$daemon_exe" STORAGE_TEST_DAEMON_COMM="$daemon_comm" TRANSMISSION_PROC_ROOT="$proc_root" ARIA_PROC_ROOT="$proc_root" STORAGE_TEST_CAT_BARRIER="$cat_barrier" STORAGE_TEST_CONFIG_DIR="$config_dir" STORAGE_TEST_TEMP_COUNT="$temp_count" STORAGE_TEST_GENERATOR_STATUS="$generator_status" STORAGE_TEST_SED_STATUS="$sed_status" STORAGE_TEST_GENERATOR_EMPTY="$generator_empty" STORAGE_TEST_GENERATOR_NO_UMASK="$generator_no_umask" STORAGE_TEST_MKDIR_FAIL_PATH="$mkdir_fail_path" STORAGE_TEST_CHMOD_FAIL_PATH="$chmod_fail_path" STORAGE_TEST_CHOWN_FAIL_PATH="$chown_fail_path" STORAGE_TEST_HEXDUMP_STATUS="$hexdump_status" STORAGE_TEST_HTTP_PROTO="$http_proto" STORAGE_TEST_VALIDATE_FAIL_PATH="$tree_validate_fail_path" CONFIG_TMP="$inherited_config_tmp" \
"$BUSYBOX_BIN" ash -x "$launcher" start >"$output_file" 2>&1
	else
		PATH="$STUB_DIR:$PATH" STORAGE_TEST_START_STATUS="$start_status" STORAGE_TEST_LOGGER_STATUS="$logger_status" STORAGE_TEST_CAT_STATUS="$cat_status" STORAGE_TEST_MV_STATUS="$mv_status" STORAGE_TEST_START_MARKER="$start_marker" STORAGE_TEST_START_PIDOF_STATUS="$pidof_status" STORAGE_TEST_START_PIDOF_OUTPUT="$pidof_output" STORAGE_TEST_POST_PIDOF_STATUS="$post_pidof_status" STORAGE_TEST_START_NO_PID="$start_no_pid" STORAGE_TEST_LAUNCH_CALLED_FILE="$launch_called_file" STORAGE_TEST_PENDING_FILE="$pending_file" STORAGE_TEST_RUNNING_FILE="$running_file" STORAGE_TEST_SLEEP_LOG="$sleep_log" STORAGE_TEST_TRACE_FILE="$trace_file" STORAGE_TEST_LOGGER_TRACE_FILE="$trace_file.logger" STORAGE_TEST_PROC_ROOT="$proc_root" STORAGE_TEST_DAEMON_EXE="$daemon_exe" STORAGE_TEST_DAEMON_COMM="$daemon_comm" TRANSMISSION_PROC_ROOT="$proc_root" ARIA_PROC_ROOT="$proc_root" STORAGE_TEST_CAT_BARRIER="$cat_barrier" STORAGE_TEST_CONFIG_DIR="$config_dir" STORAGE_TEST_TEMP_COUNT="$temp_count" STORAGE_TEST_GENERATOR_STATUS="$generator_status" STORAGE_TEST_SED_STATUS="$sed_status" STORAGE_TEST_GENERATOR_EMPTY="$generator_empty" STORAGE_TEST_GENERATOR_NO_UMASK="$generator_no_umask" STORAGE_TEST_MKDIR_FAIL_PATH="$mkdir_fail_path" STORAGE_TEST_CHMOD_FAIL_PATH="$chmod_fail_path" STORAGE_TEST_CHOWN_FAIL_PATH="$chown_fail_path" STORAGE_TEST_HEXDUMP_STATUS="$hexdump_status" STORAGE_TEST_HTTP_PROTO="$http_proto" STORAGE_TEST_VALIDATE_FAIL_PATH="$tree_validate_fail_path" CONFIG_TMP="$inherited_config_tmp" \
sh "$launcher" start >"$output_file" 2>&1
	fi
}
assert_failure()
{
	name=$1
	launcher=$2
	if run_launcher "$launcher" 23 0; then
		echo "$name reported success after start-stop-daemon failed" >&2
		exit 1
	fi
	if run_launcher "$launcher" 23 9; then
		echo "$name reported success when both launch and logging failed" >&2
		exit 1
	fi
}
assert_success()
{
	name=$1
	launcher=$2
	if ! run_launcher "$launcher" 0 9; then
		echo "$name reported failure because logger failed after successful launch" >&2
		cat "$LAST_LAUNCH_OUTPUT" >&2 || :
		cat "$LAST_LAUNCH_STATE_DIR/trace.log" >&2 || :
		cat "$LAST_LAUNCH_STATE_DIR/trace.log.logger" >&2 || :
		exit 1
	fi
	[ -e "$LAST_LAUNCH_STATE_DIR/running" ] || {
		echo "$name returned success before its delayed daemon PID appeared" >&2
		exit 1
	}
	[ "$(wc -l < "$LAST_LAUNCH_STATE_DIR/sleep.log" | tr -d ' ')" -ge 1 ] || {
		echo "$name did not wait for its daemonized child" >&2
		exit 1
	}
	case "$name" in
		Transmission)
			for private_dir in resume torrents blocklists; do
				[ -d "$TMP_DIR/transmission.media/volume/transmission/config/$private_dir" ] || { echo "Transmission did not prepare $private_dir directory" >&2; exit 1; }
				[ "$(stat -c '%a' "$TMP_DIR/transmission.media/volume/transmission/config/$private_dir")" = 700 ] || { echo "Transmission $private_dir directory is not private" >&2; exit 1; }
			done
			grep -F 'storage_tree_permissions fd=5 owner=- mode=- path=' "$LAST_LAUNCH_STATE_DIR/trace.log" >/dev/null ||
				{ echo "Transmission did not validate the pinned config tree through fd 5" >&2; exit 1; }
			validate_line=$(grep -n -F 'storage_tree_permissions fd=5 owner=- mode=- path=' "$LAST_LAUNCH_STATE_DIR/trace.log" | head -n 1 | cut -d: -f1)
			chown_line=$(grep -n -F 'storage_tree_permissions fd=5 owner=nobody mode=- path=' "$LAST_LAUNCH_STATE_DIR/trace.log" | head -n 1 | cut -d: -f1)
			[ "$validate_line" -lt "$chown_line" ] || { echo "Transmission changed config ownership before strict validation" >&2; exit 1; }
			grep -F 'storage_tree_permissions fd=5 owner=nobody mode=- path=' "$LAST_LAUNCH_STATE_DIR/trace.log" >/dev/null ||
				{ echo "Transmission did not update config ownership through fd 5" >&2; exit 1; }
			grep -F 'storage_tree_permissions fd=7 owner=nobody mode=- path=' "$LAST_LAUNCH_STATE_DIR/trace.log" >/dev/null ||
				{ echo "Transmission did not update incomplete ownership through fd 7" >&2; exit 1; }
			grep -F 'storage_tree_permissions fd=6 owner=- mode=777 path=' "$LAST_LAUNCH_STATE_DIR/trace.log" >/dev/null ||
				{ echo "Transmission did not update downloads mode through fd 6" >&2; exit 1; }
			grep -F -- '-e /proc/self/fd/3 -x /proc/self/fd/5/./transmission.pid' "$LAST_LAUNCH_STATE_DIR/trace.log" | grep -F 'start-stop-daemon:' >/dev/null ||
				{ echo "Transmission did not pass the pinned log descriptor and config-confined pidfile to its daemon" >&2; exit 1; }
			grep -F "start-stop-daemon-fd3=$TMP_DIR/transmission.media/volume/transmission/transmission.log" "$LAST_LAUNCH_STATE_DIR/trace.log" >/dev/null ||
				{ echo "Transmission did not inherit the pinned transmission.log leaf" >&2; exit 1; }
			transmission_config_dir="$TMP_DIR/transmission.media/volume/transmission/config"
			[ -s "$transmission_config_dir/transmission.pid" ] ||
				{ echo "Transmission did not create its pidfile beneath the pinned config directory" >&2; exit 1; }
			grep -Eq '^[0-9]+
		Aria)
			grep -F 'storage_tree_permissions fd=7 owner=nobody mode=- path=' "$LAST_LAUNCH_STATE_DIR/trace.log" >/dev/null ||
				{ echo "Aria did not update config ownership through fd 7" >&2; exit 1; }
			;;
	esac
}
assert_failure Transmission "$TMP_DIR/transmission.sh"
assert_failure Aria "$TMP_DIR/aria.sh"
assert_success Transmission "$TMP_DIR/transmission.sh"
assert_success Aria "$TMP_DIR/aria.sh"

expect_start_readiness_failure()
{
	name=$1
	launcher=$2
	no_pid=$3
	post_status=$4
	marker="$TMP_DIR/$name-launch-marker"
	rm -f "$marker"
	if run_launcher "$launcher" 0 0 0 0 "$marker" "" "" "" 0 0 0 "" "" "" "" 0 1 "" "$no_pid" "$post_status"; then
		echo "$name reported success without a verified daemon" >&2
		exit 1
	fi
	[ -e "$marker" ] || {
		echo "$name did not reach the daemon launch" >&2
		exit 1
	}
	if [ "$post_status" = auto ]; then
		[ "$(wc -l < "$LAST_LAUNCH_STATE_DIR/sleep.log" | tr -d ' ')" -eq 3 ] || {
			echo "$name did not enforce the bounded readiness timeout" >&2
			exit 1
		}
	else
		expected_sleeps=0
		# The Transmission fixture creates its synthetic /proc entry on the
		# first readiness sleep; that scan then becomes UNKNOWN and must abort
		# without further retries. Aria2's pidof error is immediate.
		case "$name" in
			Transmission-unknown-after-launch|Aria-unknown-after-launch) expected_sleeps=1 ;;
		esac
		actual_sleeps=$(wc -l < "$LAST_LAUNCH_STATE_DIR/sleep.log" | tr -d ' ')
		[ "$actual_sleeps" -eq "$expected_sleeps" ] || {
			echo "$name had $actual_sleeps readiness sleeps (expected $expected_sleeps for UNKNOWN)" >&2
			exit 1
		}
	fi
}
expect_start_readiness_failure Transmission-no-child "$TMP_DIR/transmission.sh" 1 auto
expect_start_readiness_failure Aria-no-child "$TMP_DIR/aria.sh" 1 auto
expect_start_readiness_failure Transmission-unknown-after-launch "$TMP_DIR/transmission.sh" 0 2
expect_start_readiness_failure Aria-unknown-after-launch "$TMP_DIR/aria.sh" 0 2

expect_start_pidof_unknown()
{
	name=$1
	launcher=$2
	pidof_status=$3
	pidof_output=$4
	marker="$TMP_DIR/$name-start-marker"
	rm -f "$marker"
	if run_launcher "$launcher" 0 0 0 0 "$marker" "" "" "" 0 0 0 "" "" "" "" 0 "$pidof_status" "$pidof_output"; then
		echo "$name started or reported success with an unknown pidof result" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || {
		echo "$name launched a daemon after an unknown pidof result" >&2
		exit 1
	}
}
expect_start_pidof_running()
{
	name=$1
	launcher=$2
	marker="$TMP_DIR/$name-start-marker"
	rm -f "$marker"
	if ! run_launcher "$launcher" 0 0 0 0 "$marker" "" "" "" 0 0 0 "" "" "" "" 0 0 "101 202"; then
		echo "$name failed to accept a valid existing daemon snapshot" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || {
		echo "$name attempted a duplicate daemon launch" >&2
		exit 1
	}
}
# Daemon lifecycle behavior is covered by the package-specific identity tests.
run_transmission_config_failure()
{
	phase=$1
	generator_status=$2
	sed_status=$3
	mv_status=$4
	generator_empty=$5
	generator_no_umask=${6:-0}
	failure_root="$TMP_DIR/transmission-$phase"
	prepare_transmission_root "$failure_root"
	config_dir="$failure_root/config"
	mkdir -p "$config_dir" "$failure_root/incomplete" "$failure_root/watch" "$TMP_DIR/Downloads"
	render_transmission_launcher "$TMP_DIR/transmission-$phase.sh" "$failure_root"
	marker="$failure_root/start-invoked"
	if run_launcher "$TMP_DIR/transmission-$phase.sh" 0 0 0 "$mv_status" "$marker" "" "$config_dir" "" "$generator_status" "$sed_status" "$generator_empty" "" "" "" "" "$generator_no_umask"; then
		echo "Transmission started despite $phase failure while publishing default settings" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || { echo "Transmission daemon launch was attempted after $phase failure" >&2; exit 1; }
	[ ! -e "$config_dir/settings.json" ] || { echo "Transmission published settings after $phase failure" >&2; exit 1; }
	for tmp_settings in "$config_dir"/settings.json.tmp.*; do
		[ ! -e "$tmp_settings" ] || { echo "Transmission left a staging file after $phase failure" >&2; exit 1; }
	done
}
run_transmission_config_success()
{
	success_root="$TMP_DIR/transmission-config-success"
	prepare_transmission_root "$success_root"
	config_dir="$success_root/config"
	mkdir -p "$config_dir" "$success_root/incomplete" "$success_root/watch" "$TMP_DIR/Downloads"
	: > "$config_dir/settings.json"
	render_transmission_launcher "$TMP_DIR/transmission-config-success.sh" "$success_root"
	marker="$success_root/start-invoked"
	if ! run_launcher "$TMP_DIR/transmission-config-success.sh" 0 9 0 0 "$marker" "" "$config_dir" ""; then
		echo "Transmission failed despite successful default settings publication" >&2
		exit 1
	fi
	[ -s "$config_dir/settings.json" ] || { echo "Transmission did not publish nonempty settings" >&2; exit 1; }
	[ "$(stat -L -c '%a' "$config_dir")" = 700 ] || {
		echo "Transmission config directory did not retain private mode 0700" >&2
		exit 1
	}
	grep -q '"umask": 0,' "$config_dir/settings.json" || { echo "Transmission did not apply the umask transform" >&2; exit 1; }
	grep -q '"umask": 18,' "$config_dir/settings.json" && { echo "Transmission published untransformed settings" >&2; exit 1; }
	[ -f "$marker" ] || { echo "Transmission did not reach daemon launch after settings publication" >&2; exit 1; }
	for tmp_settings in "$config_dir"/settings.json.tmp.*; do
		[ ! -e "$tmp_settings" ] || { echo "Transmission left a staging file after success" >&2; exit 1; }
	done
}
run_transmission_config_failure generator 9 0 0 0
run_transmission_config_failure empty-output 0 0 0 1
run_transmission_config_failure missing-umask 0 0 0 0 1
run_transmission_config_failure transform 0 9 0 0
run_transmission_config_failure publish 0 0 9 0
run_transmission_config_success
run_transmission_log_symlink_failure()
{
	failure_root="$TMP_DIR/transmission-log-symlink"
	prepare_transmission_root "$failure_root"
	storage_root="$failure_root.media/volume/transmission"
	config_dir="$storage_root/config"
	mkdir -p "$config_dir" "$storage_root/incomplete" "$storage_root/watch" "$TMP_DIR/Downloads"
	printf '%s\n' '{"umask": 0, "download-dir": "/existing"}' > "$config_dir/settings.json"
	outside_log="$TMP_DIR/outside-transmission.log"
	printf '%s\n' 'preserve-outside-log' > "$outside_log"
	ln -s "$outside_log" "$storage_root/transmission.log"
	render_transmission_launcher "$TMP_DIR/transmission-log-symlink.sh" "$failure_root"
	marker="$failure_root/start-invoked"
	if run_launcher "$TMP_DIR/transmission-log-symlink.sh" 0 0 0 0 "$marker" "" "$config_dir" ""; then
		echo "Transmission followed a symlinked log leaf" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || { echo "Transmission launched after rejecting a symlinked log" >&2; exit 1; }
	[ -L "$storage_root/transmission.log" ] || { echo "Transmission replaced the symlinked log leaf" >&2; exit 1; }
	[ "$(cat "$outside_log")" = "preserve-outside-log" ] || { echo "Transmission modified the symlink target" >&2; exit 1; }
}
run_transmission_log_symlink_failure
run_transmission_private_directory_symlink_failure()
{
	failure_root="$TMP_DIR/transmission-private-dir-symlink"
	prepare_transmission_root "$failure_root"
	storage_root="$failure_root.media/volume/transmission"
	config_dir="$storage_root/config"
	mkdir -p "$config_dir" "$storage_root/incomplete" "$storage_root/watch" "$TMP_DIR/Downloads"
	printf '%s\n' '{"umask": 0, "download-dir": "/existing"}' > "$config_dir/settings.json"
	for private_dir in resume torrents blocklists; do
		outside_dir="$TMP_DIR/outside-$private_dir"
		mkdir -p "$outside_dir"
		ln -s "$outside_dir" "$config_dir/$private_dir"
		render_transmission_launcher "$TMP_DIR/transmission-private-$private_dir.sh" "$failure_root"
		marker="$failure_root/start-$private_dir-invoked"
		if run_launcher "$TMP_DIR/transmission-private-$private_dir.sh" 0 0 0 0 "$marker" "" "$config_dir" ""; then
			echo "Transmission followed a symlinked $private_dir directory" >&2
			exit 1
		fi
		[ ! -e "$marker" ] || { echo "Transmission launched with symlinked $private_dir directory" >&2; exit 1; }
		[ -L "$config_dir/$private_dir" ] || { echo "Transmission replaced the $private_dir symlink" >&2; exit 1; }
		[ -z "$(ls -A "$outside_dir")" ] || { echo "Transmission wrote outside through $private_dir symlink" >&2; exit 1; }
		rm "$config_dir/$private_dir"
	done
}
run_transmission_private_directory_symlink_failure

run_transmission_config_tree_validation_failure()
{
	failure_root="$TMP_DIR/transmission-config-tree-symlink"
	prepare_transmission_root "$failure_root"
	storage_root="$failure_root.media/volume/transmission"
	config_dir="$storage_root/config"
	outside_dir="$TMP_DIR/transmission-config-tree-outside"
	mkdir -p "$config_dir/resume" "$config_dir/torrents" "$config_dir/blocklists" \
		"$storage_root/incomplete" "$storage_root/watch" "$outside_dir" "$TMP_DIR/Downloads"
	printf '%s\n' '{"umask": 0, "download-dir": "/existing"}' > "$config_dir/settings.json"
	printf '%s\n' 'outside-resume-sentinel' > "$outside_dir/keep"
	ln -s "$outside_dir/keep" "$config_dir/resume/hostile.resume"
	render_transmission_launcher "$TMP_DIR/transmission-config-tree-symlink.sh" "$failure_root"
	marker="$failure_root/start-invoked"
	if run_launcher "$TMP_DIR/transmission-config-tree-symlink.sh" 0 0 0 0 "$marker" "" "$config_dir" "" \
		0 0 0 "" "" "" "" 0 1 "" 0 auto 0 0 "$config_dir"; then
		echo "Transmission launched after strict config-tree validation failed" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || { echo "Transmission launched despite an unsafe nested config leaf" >&2; exit 1; }
	[ -L "$config_dir/resume/hostile.resume" ] || { echo "Transmission changed the rejected nested symlink" >&2; exit 1; }
	[ "$(cat "$outside_dir/keep")" = "outside-resume-sentinel" ] || {
		echo "Transmission modified the nested symlink target" >&2
		exit 1
	}
}
run_transmission_config_tree_validation_failure
run_transmission_settings_symlink_failure()
{
	failure_root="$TMP_DIR/transmission-settings-symlink"
	prepare_transmission_root "$failure_root"
	storage_root="$failure_root.media/volume/transmission"
	config_dir="$storage_root/config"
	mkdir -p "$config_dir" "$storage_root/incomplete" "$storage_root/watch" "$TMP_DIR/Downloads"
	outside_settings="$TMP_DIR/outside-transmission-settings.json"
	printf '%s\n' '{"umask": 0, "download-dir": "/outside"}' > "$outside_settings"
	ln -s "$outside_settings" "$config_dir/settings.json"
	render_transmission_launcher "$TMP_DIR/transmission-settings-symlink.sh" "$failure_root"
	marker="$failure_root/start-invoked"
	if run_launcher "$TMP_DIR/transmission-settings-symlink.sh" 0 0 0 0 "$marker" "" "$config_dir"; then
		echo "Transmission accepted a symlinked settings leaf" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || { echo "Transmission launched after rejecting a symlinked settings leaf" >&2; exit 1; }
	[ -L "$config_dir/settings.json" ] || { echo "Transmission replaced a symlinked settings leaf" >&2; exit 1; }
	[ "$(cat "$outside_settings")" = '{"umask": 0, "download-dir": "/outside"}' ] || {
		echo "Transmission modified the settings symlink target" >&2
		exit 1
	}
}
run_transmission_settings_hardlink_failure()
{
	failure_root="$TMP_DIR/transmission-settings-hardlink"
	prepare_transmission_root "$failure_root"
	storage_root="$failure_root.media/volume/transmission"
	config_dir="$storage_root/config"
	mkdir -p "$config_dir" "$storage_root/incomplete" "$storage_root/watch" "$TMP_DIR/Downloads"
	outside_settings="$TMP_DIR/outside-transmission-hardlink.json"
	printf '%s\n' '{"umask": 0, "download-dir": "/outside-hardlink"}' > "$outside_settings"
	ln "$outside_settings" "$config_dir/settings.json"
	render_transmission_launcher "$TMP_DIR/transmission-settings-hardlink.sh" "$failure_root"
	marker="$failure_root/start-invoked"
	if run_launcher "$TMP_DIR/transmission-settings-hardlink.sh" 0 0 0 0 "$marker" "" "$config_dir"; then
		echo "Transmission accepted a hard-linked settings leaf" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || { echo "Transmission launched after rejecting a hard-linked settings leaf" >&2; exit 1; }
	[ "$(stat -c '%h' "$outside_settings")" -eq 2 ] || {
		echo "Transmission replaced the hard-linked settings inode" >&2
		exit 1
	}
	[ "$(cat "$outside_settings")" = '{"umask": 0, "download-dir": "/outside-hardlink"}' ] || {
		echo "Transmission modified the hard-linked settings target" >&2
		exit 1
	}
}
run_transmission_config_lock_failure()
{
	failure_root="$TMP_DIR/transmission-config-lock-failure"
	prepare_transmission_root "$failure_root"
	storage_root="$failure_root.media/volume/transmission"
	config_dir="$storage_root/config"
	mkdir -p "$config_dir" "$storage_root/incomplete" "$storage_root/watch" "$TMP_DIR/Downloads"
	printf '%s\\n' '{"umask": 0}' > "$config_dir/settings.json"
	render_transmission_launcher "$TMP_DIR/transmission-config-lock-failure.sh" "$failure_root"
	marker="$failure_root/start-invoked"
	if run_launcher "$TMP_DIR/transmission-config-lock-failure.sh" 0 0 0 0 "$marker" "" "" "" 0 0 0 "" "$config_dir"; then
		echo "Transmission continued after config directory chmod failed" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || { echo "Transmission launched with an unlocked config directory" >&2; exit 1; }
}
run_transmission_settings_symlink_failure
run_transmission_settings_hardlink_failure
run_transmission_config_lock_failure
run_transmission_staging_collision()
{
	collision_root="$TMP_DIR/transmission-stage-collision"
	prepare_transmission_root "$collision_root"
	config_dir="$collision_root/config"
	mkdir -p "$config_dir" "$collision_root/incomplete" "$collision_root/watch" "$TMP_DIR/Downloads"
	collision_file="$config_dir/settings.json.tmp.collision-test"
	printf '%s\n' 'preserve-existing-stage' > "$collision_file"
	render_transmission_launcher "$TMP_DIR/transmission-stage-collision.sh" "$collision_root"
	sed -i -e 's|tmp\.\$\$|tmp.collision-test|' "$TMP_DIR/transmission-stage-collision.sh"
	marker="$collision_root/start-invoked"
	if run_launcher "$TMP_DIR/transmission-stage-collision.sh" 0 0 0 0 "$marker" "" "$config_dir" ""; then
		echo "Transmission started despite a pre-existing settings staging collision" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || { echo "Transmission launched after a staging collision" >&2; exit 1; }
	[ ! -e "$config_dir/settings.json" ] || { echo "Transmission published settings after a staging collision" >&2; exit 1; }
	[ -f "$collision_file" ] || { echo "Transmission deleted a pre-existing staging file" >&2; exit 1; }
	[ "$(cat "$collision_file")" = "preserve-existing-stage" ] || { echo "Transmission modified a pre-existing staging file" >&2; exit 1; }
}
run_transmission_staging_collision

run_transmission_setup_failure()
{
	phase=$1
	mode=$2
	fail_path=$3
	inherited_tmp=${4:-}
	setup_root="$TMP_DIR/transmission-setup-$phase"
	link_root="$setup_root/mount"
	prepare_transmission_root "$link_root"
	if [ -n "$inherited_tmp" ]; then printf "preserve-me\n" > "$inherited_tmp"; fi
	mkdir_fail_path=""
	chmod_fail_path=""
	chown_fail_path=""
	case "$mode" in
		mkdir) mkdir_fail_path="$fail_path" ;;
		chmod) chmod_fail_path="$fail_path" ;;
		chown) chown_fail_path="$fail_path" ;;
		*) echo "Unknown setup failure mode: $mode" >&2; exit 1 ;;
	esac
	render_transmission_launcher "$TMP_DIR/transmission-setup-$phase.sh" "$link_root"
	marker="$link_root/start-invoked"
	if run_launcher "$TMP_DIR/transmission-setup-$phase.sh" 0 0 0 0 "$marker" "" "" "" 0 0 0 "$mkdir_fail_path" "$chmod_fail_path" "$chown_fail_path" "$inherited_tmp"; then
		echo "Transmission started despite $phase setup failure" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || { echo "Transmission daemon launch was attempted after $phase setup failure" >&2; exit 1; }
	if [ -n "$inherited_tmp" ]; then
		[ -s "$inherited_tmp" ] || { echo "Transmission removed an inherited CONFIG_TMP path during $phase failure" >&2; exit 1; }
	fi
	for tmp_settings in "$link_root/config"/settings.json.tmp.*; do
		[ ! -e "$tmp_settings" ] || { echo "Transmission left a staging file after $phase setup failure" >&2; exit 1; }
	done
}
run_transmission_setup_failure mkdir-config mkdir "$TMP_DIR/transmission-setup-mkdir-config/mount/config"
run_transmission_setup_failure inherited-config-tmp mkdir "$TMP_DIR/transmission-setup-inherited-config-tmp/mount/config" "$TMP_DIR/transmission-inherited-config-tmp"
run_transmission_setup_failure mkdir-downloads mkdir "$TMP_DIR/transmission-setup-mkdir-downloads/mount/downloads"
run_transmission_setup_failure mkdir-incomplete mkdir "$TMP_DIR/transmission-setup-mkdir-incomplete/mount/incomplete"
run_transmission_setup_failure mkdir-watch mkdir "$TMP_DIR/transmission-setup-mkdir-watch/mount/watch"
run_transmission_setup_failure chmod-watch chmod "$TMP_DIR/transmission-setup-chmod-watch/mount/watch"
run_transmission_setup_failure chmod-root chmod "$TMP_DIR/transmission-setup-chmod-root/mount"
run_transmission_setup_failure chown-config chown "$TMP_DIR/transmission-setup-chown-config/mount/config"
run_transmission_setup_failure chown-incomplete chown "$TMP_DIR/transmission-setup-chown-incomplete/mount/incomplete"
run_transmission_setup_failure chmod-downloads chmod "$TMP_DIR/transmission-setup-chmod-downloads/mount/downloads"
# Exercise both production stop functions against deterministic PID state.
STOP_STUB_DIR="$TMP_DIR/stop-bin"
mkdir -p "$STOP_STUB_DIR"
cat > "$STOP_STUB_DIR/pidof" <<'EOF'
#!/bin/sh
if [ "${STORAGE_TEST_STOP_PIDOF_EMPTY_SUCCESS:-0}" -eq 1 ]; then
	exit 0
fi
case "${STORAGE_TEST_STOP_PIDOF_STATUS:-0}" in
	0) ;;
	1) exit 1 ;;
	*) exit "$STORAGE_TEST_STOP_PIDOF_STATUS" ;;
esac
[ -s "$STORAGE_TEST_STOP_STATE" ] || exit 1
if { [ -e "$STORAGE_TEST_STOP_KILLALL_LOG" ] ||
     [ -e "${STORAGE_TEST_STOP_TERM_LOG:-/nonexistent}" ]; } &&
   [ -n "${STORAGE_TEST_STOP_POST_PIDOF_STATUS:-}" ]; then
	[ -z "${STORAGE_TEST_STOP_POST_PIDOF_OUTPUT:-}" ] ||
		printf '%s\n' "$STORAGE_TEST_STOP_POST_PIDOF_OUTPUT"
	exit "$STORAGE_TEST_STOP_POST_PIDOF_STATUS"
fi
# Match pidof's whitespace-separated output, not the test file's line records.
tr '\012' ' ' < "$STORAGE_TEST_STOP_STATE"
EOF
cat > "$STOP_STUB_DIR/killall" <<'EOF'
#!/bin/sh
[ -z "${STORAGE_TEST_STOP_KILLALL_LOG:-}" ] || printf '%s\n' "$*" >> "$STORAGE_TEST_STOP_KILLALL_LOG"
if [ "${STORAGE_TEST_STOP_KILLALL_CLEAR:-0}" -eq 1 ]; then
	: > "$STORAGE_TEST_STOP_STATE"
fi
exit "${STORAGE_TEST_STOP_KILLALL_STATUS:-0}"
EOF
cat > "$STOP_STUB_DIR/sleep" <<'EOF'
#!/bin/sh
exit 0
EOF
chmod 755 "$STOP_STUB_DIR/"*

create_stop_runner()
{
	source_file=$1
	output_file=$2
	{
		cat <<'EOF'
#!/bin/sh
SVC_NAME="${STORAGE_TEST_STOP_SERVICE_NAME:-StorageTest}"
kill()
{
	[ "$#" -eq 2 ] || return 64
	case "$1" in
		-TERM)
			printf '%s\n' "$2" >> "$STORAGE_TEST_STOP_TERM_LOG"
			[ "${STORAGE_TEST_STOP_KILLALL_CLEAR:-0}" -eq 1 ] || return 0
			;;
		-9)
			printf '%s\n' "$2" >> "$STORAGE_TEST_SIGNAL_LOG"
			[ "${STORAGE_TEST_KILL_STATUS:-0}" -eq 0 ] || return "$STORAGE_TEST_KILL_STATUS"
			;;
		*) return 64 ;;
	esac
	/bin/grep -vxF "$2" "$STORAGE_TEST_STOP_STATE" > "$STORAGE_TEST_STOP_STATE.tmp" || :
	/bin/mv "$STORAGE_TEST_STOP_STATE.tmp" "$STORAGE_TEST_STOP_STATE"
	return 0
}
EOF
		sed -n '/^func_stop()/,/^func_reload()/p' "$source_file" | sed '$d'
		printf '%s\n' 'func_stop'
	} > "$output_file"
	chmod 755 "$output_file"
}

run_stop_runner()
{
	runner_file=$1
	service_name=$2
	state_file=$3
	signal_log=$4
	kill_status=$5
	killall_clear=$6
	pidof_status=$7
	killall_status=$8
	pidof_empty_success=${9:-0}
	pidof_post_status=${10:-}
	pidof_post_output=${11:-}
	rm -f "$signal_log.term"
	if [ -n "${BUSYBOX_BIN:-}" ]; then
		PATH="$STOP_STUB_DIR:$STUB_DIR:$PATH" \
			STORAGE_TEST_STOP_SERVICE_NAME="$service_name" \
			STORAGE_TEST_STOP_STATE="$state_file" \
			STORAGE_TEST_SIGNAL_LOG="$signal_log" \
			STORAGE_TEST_STOP_TERM_LOG="$signal_log.term" \
			STORAGE_TEST_KILL_STATUS="$kill_status" \
			STORAGE_TEST_STOP_KILLALL_CLEAR="$killall_clear" \
			STORAGE_TEST_STOP_PIDOF_STATUS="$pidof_status" \
			STORAGE_TEST_STOP_KILLALL_STATUS="$killall_status" \
			STORAGE_TEST_STOP_KILLALL_LOG="$TMP_DIR/$service_name-killall.log" \
			STORAGE_TEST_STOP_PIDOF_EMPTY_SUCCESS="$pidof_empty_success" \
			STORAGE_TEST_STOP_POST_PIDOF_STATUS="$pidof_post_status" \
			STORAGE_TEST_STOP_POST_PIDOF_OUTPUT="$pidof_post_output" \
			"$BUSYBOX_BIN" ash "$runner_file" >/dev/null 2>&1
	else
		PATH="$STOP_STUB_DIR:$STUB_DIR:$PATH" \
			STORAGE_TEST_STOP_SERVICE_NAME="$service_name" \
			STORAGE_TEST_STOP_STATE="$state_file" \
			STORAGE_TEST_SIGNAL_LOG="$signal_log" \
			STORAGE_TEST_STOP_TERM_LOG="$signal_log.term" \
			STORAGE_TEST_KILL_STATUS="$kill_status" \
			STORAGE_TEST_STOP_KILLALL_CLEAR="$killall_clear" \
			STORAGE_TEST_STOP_PIDOF_STATUS="$pidof_status" \
			STORAGE_TEST_STOP_KILLALL_STATUS="$killall_status" \
			STORAGE_TEST_STOP_KILLALL_LOG="$TMP_DIR/$service_name-killall.log" \
			STORAGE_TEST_STOP_PIDOF_EMPTY_SUCCESS="$pidof_empty_success" \
			STORAGE_TEST_STOP_POST_PIDOF_STATUS="$pidof_post_status" \
			STORAGE_TEST_STOP_POST_PIDOF_OUTPUT="$pidof_post_output" \
			"$runner_file" >/dev/null 2>&1
	fi
}

check_stop_contracts()
{
	stop_prefix=$1
	stop_service=$2
	stop_source=$3
	stop_runner="$TMP_DIR/$stop_prefix-stop-runner.sh"
	create_stop_runner "$stop_source" "$stop_runner"

	# No daemon is a successful no-op and must not invoke killall.
	stop_state="$TMP_DIR/$stop_prefix-stop-absent-pids"
	stop_signals="$TMP_DIR/$stop_prefix-stop-absent-signals"
	stop_killall="$TMP_DIR/$stop_service-killall.log"
	: > "$stop_state"
	: > "$stop_signals"
	rm -f "$stop_killall"
	if ! run_stop_runner "$stop_runner" "$stop_service" "$stop_state" "$stop_signals" 0 0 1 0; then
		echo "$stop_service stop failed when pidof confirmed no daemon" >&2
		exit 1
	fi
	[ ! -e "$stop_killall" ] || { echo "$stop_service invoked killall with no daemon" >&2; exit 1; }
	[ ! -s "$stop_signals.term" ] || { echo "$stop_service sent SIGTERM with no daemon" >&2; exit 1; }

	# Graceful exit: validated per-PID SIGTERM or the existing Aria killall clears the snapshot.
	stop_state="$TMP_DIR/$stop_prefix-stop-graceful-pids"
	stop_signals="$TMP_DIR/$stop_prefix-stop-graceful-signals"
	printf '%s\n' 101 202 > "$stop_state"
	: > "$stop_signals"
	rm -f "$stop_killall"
	if ! run_stop_runner "$stop_runner" "$stop_service" "$stop_state" "$stop_signals" 0 1 0 0; then
		echo "$stop_service graceful stop failed" >&2
		exit 1
	fi
	[ ! -s "$stop_state" ] || { echo "$stop_service graceful stop left daemon PIDs" >&2; exit 1; }
	[ ! -s "$stop_signals" ] || { echo "$stop_service graceful stop sent an unnecessary SIGKILL" >&2; exit 1; }
	case "$stop_service" in
		Transmission)
			[ ! -e "$stop_killall" ] || {
				echo "$stop_service used process-name-wide killall after PID validation" >&2
				exit 1
			}
			[ "$(wc -l < "$stop_signals.term")" -eq 2 ] || {
				echo "$stop_service graceful stop did not signal both validated PIDs" >&2
				exit 1
			}
			[ "$(sed -n '1p' "$stop_signals.term")" = 101 ] &&
			[ "$(sed -n '2p' "$stop_signals.term")" = 202 ] || {
				echo "$stop_service graceful SIGTERM snapshot order changed" >&2
				exit 1
			}
			;;
		Aria2)
			[ ! -s "$stop_signals.term" ] || {
				echo "$stop_service unexpectedly used Transmission's SIGTERM path" >&2
				exit 1
			}
			;;
	esac

	# Forced stop sends one signal per PID; killall status is non-authoritative.
	stop_state="$TMP_DIR/$stop_prefix-stop-forced-pids"
	stop_signals="$TMP_DIR/$stop_prefix-stop-forced-signals"
	printf '%s\n' 303 404 > "$stop_state"
	: > "$stop_signals"
	if ! run_stop_runner "$stop_runner" "$stop_service" "$stop_state" "$stop_signals" 0 0 0 7; then
		echo "$stop_service forced stop failed after successful per-PID SIGKILL" >&2
		exit 1
	fi
	[ ! -s "$stop_state" ] || { echo "$stop_service forced stop left daemon PIDs" >&2; exit 1; }
	[ "$(wc -l < "$stop_signals")" -eq 2 ] || { echo "$stop_service did not signal each PID separately" >&2; exit 1; }
	[ "$(sed -n '1p' "$stop_signals")" = 303 ] && [ "$(sed -n '2p' "$stop_signals")" = 404 ] || {
		echo "$stop_service SIGKILL PID list was not processed individually" >&2
		exit 1
	}

	# Failed SIGKILL must not be reported as a successful stop.
	stop_state="$TMP_DIR/$stop_prefix-stop-failed-kill-pids"
	stop_signals="$TMP_DIR/$stop_prefix-stop-failed-kill-signals"
	printf '%s\n' 505 606 > "$stop_state"
	: > "$stop_signals"
	if run_stop_runner "$stop_runner" "$stop_service" "$stop_state" "$stop_signals" 9 0 0 0; then
		echo "$stop_service reported success while daemon PIDs survived SIGKILL failure" >&2
		exit 1
	fi
	[ -s "$stop_state" ] || { echo "$stop_service failed-kill fixture unexpectedly removed daemon PIDs" >&2; exit 1; }
	[ "$(wc -l < "$stop_signals")" -eq 2 ] || { echo "$stop_service did not attempt SIGKILL for every remaining PID" >&2; exit 1; }

	# Revalidate a fresh pidof snapshot after the graceful signal before
	# authorizing per-PID SIGKILL escalation.
	stop_state="$TMP_DIR/$stop_prefix-stop-post-invalid-pids"
	stop_signals="$TMP_DIR/$stop_prefix-stop-post-invalid-signals"
	printf '%s\n' 707 > "$stop_state"
	: > "$stop_signals"
	rm -f "$stop_killall"
	if run_stop_runner "$stop_runner" "$stop_service" "$stop_state" "$stop_signals" 0 0 0 0 0 0 0707; then
		echo "$stop_service accepted a leading-zero PID in the refreshed stop snapshot" >&2
		exit 1
	fi
	[ ! -s "$stop_signals" ] || { echo "$stop_service sent SIGKILL for an invalid refreshed snapshot" >&2; exit 1; }

	# Reject malformed and unsafe PID lists before sending any signal.
	for invalid_pids in "505 invalid" "0" "1" "0123" "   "; do
		stop_state="$TMP_DIR/$stop_prefix-stop-invalid-pids"
		stop_signals="$TMP_DIR/$stop_prefix-stop-invalid-signals"
		printf '%s\n' "$invalid_pids" > "$stop_state"
		: > "$stop_signals"
		rm -f "$stop_killall"
		if run_stop_runner "$stop_runner" "$stop_service" "$stop_state" "$stop_signals" 0 0 0 0; then
			echo "$stop_service accepted unsafe pidof output: $invalid_pids" >&2
			exit 1
		fi
		[ ! -s "$stop_signals" ] || { echo "$stop_service signaled an unsafe PID list" >&2; exit 1; }
		[ ! -e "$stop_killall" ] || { echo "$stop_service invoked killall with an invalid PID snapshot" >&2; exit 1; }
	done

	# A pidof error or a successful-but-empty response is UNKNOWN, not absent.
	stop_state="$TMP_DIR/$stop_prefix-stop-unknown-pids"
	stop_signals="$TMP_DIR/$stop_prefix-stop-unknown-signals"
	: > "$stop_state"
	: > "$stop_signals"
	rm -f "$stop_killall"
	if run_stop_runner "$stop_runner" "$stop_service" "$stop_state" "$stop_signals" 0 0 2 0; then
		echo "$stop_service treated pidof error as daemon absence" >&2
		exit 1
	fi
	[ ! -e "$stop_killall" ] || { echo "$stop_service invoked killall after pidof error" >&2; exit 1; }
	if run_stop_runner "$stop_runner" "$stop_service" "$stop_state" "$stop_signals" 0 0 0 0 1; then
		echo "$stop_service accepted an empty successful pidof response" >&2
		exit 1
	fi
	[ ! -e "$stop_killall" ] || { echo "$stop_service invoked killall after inconsistent pidof output" >&2; exit 1; }

	# Restart must not start after stop fails.
	restart_block=$(sed -n '/^restart)/,/^;;/p' "$stop_source")
	case "$restart_block" in
		*"func_stop || exit 1"*) ;;
		*) echo "$stop_service restart is not gated on successful stop" >&2; exit 1 ;;
	esac
}

# Transmission's PID/start-time stop and reload contracts are covered by
# transmission/tests/stop_pid_snapshot.sh and reload_status.sh.
# Aria2 stop/reload are covered by aria2/tests/aria2_process_identity.sh.

run_aria_config_failure()
{
	phase=$1
	cat_status=$2
	mv_status=$3
	hexdump_status=${4:-0}
	failure_root="$TMP_DIR/aria-$phase"
	mkdir -p "$failure_root/config" "$TMP_DIR/Downloads"
	: > "$failure_root/config/incomplete.lst"
	sed -e "s|SVC_PATH=\"/usr/bin/aria2c\"|SVC_PATH=\"$STUB_DIR/aria2c\"|" \
	    -e "s|DIR_LINK=\"/mnt/aria\"|DIR_LINK=\"$failure_root\"|" \
	    "$ARIA_START_STATUS_SRC" > "$TMP_DIR/aria-$phase.sh"
	marker="$failure_root/start-invoked"
	if run_launcher "$TMP_DIR/aria-$phase.sh" 0 0 "$cat_status" "$mv_status" "$marker" "" "" "" 0 0 0 "" "" "" "" 0 1 "" 0 auto "$hexdump_status"; then
		echo "Aria started despite $phase failure while publishing default config" >&2
		exit 1
	fi
	[ ! -f "$marker" ] || {
		echo "Aria daemon launch was attempted after $phase failure" >&2
		exit 1
	}
	[ ! -f "$failure_root/config/aria2.conf" ] || {
		echo "Aria published a config after $phase failure" >&2
		exit 1
	}
	case "$phase" in
		rpc-secret-generation) ;;
		*)
			grep -F 'storage_tree_permissions fd=9 owner=- mode=777 path=' "$LAST_LAUNCH_STATE_DIR/trace.log" >/dev/null ||
				{ echo "Aria did not set default downloads mode through fd 9 before $phase failure" >&2; exit 1; }
			;;
	esac
	for tmp_config in "$failure_root"/config/aria2.conf.tmp.*; do
		[ ! -e "$tmp_config" ] || {
			echo "Aria left a temporary config after $phase failure" >&2
			exit 1
		}
	done
	for storage_tmp in "$failure_root"/config/.storage-file-*.tmp; do
		[ ! -e "$storage_tmp" ] || {
			echo "Aria left a descriptor-relative storage staging file after $phase failure" >&2
			exit 1
		}
	done
}
run_aria_config_failure "config-write" 9 0
run_aria_config_failure "config-rename" 0 9
run_aria_config_failure "rpc-secret-generation" 0 0 9
assert_aria_rpc_secret()
{
	config_file=$1
	secret_file=$2
	actual_secret=$(sed -n 's/^rpc-secret=//p' "$config_file")
	case "$actual_secret" in
		''|*[!0123456789abcdef]*) echo "Aria RPC token is not lowercase hexadecimal" >&2; exit 1 ;;
	esac
	[ "${#actual_secret}" -eq 32 ] || { echo "Aria RPC token is not 128 bits" >&2; exit 1; }
	[ "$(wc -c < "$secret_file")" -eq 33 ] || { echo "Aria RPC token file length is invalid" >&2; exit 1; }
	[ "$(wc -l < "$secret_file")" -eq 1 ] || { echo "Aria RPC token file must contain exactly one line" >&2; exit 1; }
	[ "$(cat "$secret_file")" = "$actual_secret" ] || { echo "Aria config and persistent token differ" >&2; exit 1; }
	[ "$(stat -c '%a' "$secret_file")" = 600 ] || { echo "Persistent Aria RPC token is not mode 0600" >&2; exit 1; }
	[ "$(stat -c '%a' "$config_file")" = 600 ] || { echo "Aria RPC config is not mode 0600" >&2; exit 1; }
}
run_aria_config_migration()
{
	migration_root="$TMP_DIR/aria-legacy-rpc"
	migration_config_dir="$migration_root/config"
	mkdir -p "$migration_config_dir" "$migration_root/downloads" "$TMP_DIR/Downloads"
	: > "$migration_config_dir/incomplete.lst"
	printf '%s\n' 'rpc-listen-all=true' 'rpc-allow-origin-all=true' > "$migration_config_dir/aria2.conf"
	chmod 644 "$migration_config_dir/aria2.conf"
	sed -e "s|SVC_PATH=\"/usr/bin/aria2c\"|SVC_PATH=\"$STUB_DIR/aria2c\"|" \
	    -e "s|DIR_LINK=\"/mnt/aria\"|DIR_LINK=\"$migration_root\"|" \
	    "$ARIA_START_STATUS_SRC" > "$TMP_DIR/aria-legacy-rpc.sh"
	marker="$migration_root/start-invoked"
	if ! run_launcher "$TMP_DIR/aria-legacy-rpc.sh" 0 0 0 0 "$marker"; then
		echo "Aria failed to migrate an existing unauthenticated all-interface RPC config" >&2
		cat "$LAST_LAUNCH_OUTPUT" >&2 || :
		exit 1
	fi
	grep -qx 'rpc-listen-all=true' "$migration_config_dir/aria2.conf" || {
		echo "Aria legacy RPC migration changed listener compatibility" >&2
		exit 1
	}
	assert_aria_rpc_secret "$migration_config_dir/aria2.conf" "$migration_config_dir/aria2.rpc-secret"
	[ "$(stat -c '%a' "$migration_config_dir/aria2.conf")" = 600 ] || {
		echo "Migrated Aria RPC config is not mode 0600" >&2
		exit 1
	}
	for tmp_secret in "$migration_config_dir"/aria2.rpc-secret.tmp.*; do
		[ ! -e "$tmp_secret" ] || { echo "Aria left an RPC token staging file" >&2; exit 1; }
	done
	for tmp_config in "$migration_config_dir"/aria2.conf.rpc-auth.tmp.*; do
		[ ! -e "$tmp_config" ] || {
			echo "Aria left a migrated RPC staging file" >&2
			exit 1
		}
	done
	for storage_tmp in "$migration_config_dir"/.storage-file-*.tmp; do
		[ ! -e "$storage_tmp" ] || {
			echo "Aria left a descriptor-relative RPC staging file" >&2
			exit 1
		}
	done
}
run_aria_custom_log_mode()
{
	custom_root="$TMP_DIR/aria-custom-log"
	custom_config="$custom_root/config/aria2.conf"
	mkdir -p "$custom_root/config" "$custom_root/Downloads" "$TMP_DIR/Downloads"
	: > "$custom_root/config/incomplete.lst"
	printf '%s\n' 'rpc-listen-all=true' 'rpc-secret=custom-token' 'log=/var/log/aria-custom.log' > "$custom_config"
	chmod 600 "$custom_config"
sed -e "s|SVC_PATH=\"/usr/bin/aria2c\"|SVC_PATH=\"$STUB_DIR/aria2c\"|" \
	    -e "s|DIR_LINK=\"/mnt/aria\"|DIR_LINK=\"$custom_root\"|" \
	    "$ARIA_START_STATUS_SRC" > "$TMP_DIR/aria-custom-log.sh"
	marker="$custom_root/start-invoked"
	if ! run_launcher "$TMP_DIR/aria-custom-log.sh" 0 0 0 0 "$marker"; then
		echo "Aria failed to preserve a custom log setting in unprivileged mode" >&2
		cat "$LAST_LAUNCH_OUTPUT" >&2 || :
		exit 1
	fi
	grep -F 'storage-file-exec log=- owner=nobody' "$LAST_LAUNCH_STATE_DIR/trace.log" >/dev/null || {
		echo "Aria custom log did not disable the helper's aria2.log descriptor or select nobody ownership" >&2
		exit 1
	}
	grep -F 'start-stop-daemon:' "$LAST_LAUNCH_STATE_DIR/trace.log" | grep -F -- '-c nobody' >/dev/null || {
		echo "Aria custom log unprivileged mode did not retain nobody execution" >&2
		exit 1
	}
	if grep -F -- '--log=/proc/self/fd/5' "$LAST_LAUNCH_STATE_DIR/trace.log" >/dev/null; then
		echo "Aria overwrote a custom log path with the storage log descriptor" >&2
		exit 1
	fi
	grep -F 'log=/var/log/aria-custom.log' "$custom_config" >/dev/null || {
		echo "Aria modified the user's custom log setting" >&2
		exit 1
	}

	root_custom="$TMP_DIR/aria-custom-log-root"
	root_config="$root_custom/config/aria2.conf"
	mkdir -p "$root_custom/config" "$root_custom/Downloads"
	: > "$root_custom/config/incomplete.lst"
	printf '%s\n' 'rpc-listen-all=true' 'rpc-secret=root-token' 'log=/var/log/aria-root.log' > "$root_config"
	chmod 600 "$root_config"
sed -e "s|SVC_PATH=\"/usr/bin/aria2c\"|SVC_PATH=\"$STUB_DIR/aria2c\"|" \
	    -e "s|DIR_LINK=\"/mnt/aria\"|DIR_LINK=\"$root_custom\"|" \
	    "$ARIA_START_STATUS_SRC" > "$TMP_DIR/aria-custom-log-root.sh"
	marker="$root_custom/start-invoked"
	if ! run_launcher "$TMP_DIR/aria-custom-log-root.sh" 0 0 0 0 "$marker" "" "" "" 0 0 0 "" "" "" "" 0 1 "" 0 auto 0 1; then
		echo "Aria failed to start in HTTPS/root mode with a custom log" >&2
		cat "$LAST_LAUNCH_OUTPUT" >&2 || :
		exit 1
	fi
	grep -F 'storage-file-exec log=- owner=current' "$LAST_LAUNCH_STATE_DIR/trace.log" >/dev/null || {
		echo "Aria HTTPS/root mode did not preserve current file ownership" >&2
		exit 1
	}
	if grep -F -- '-c nobody' "$LAST_LAUNCH_STATE_DIR/trace.log" >/dev/null; then
		echo "Aria HTTPS/root mode unexpectedly dropped to nobody" >&2
		exit 1
	fi
	if grep -F -- '--log=/proc/self/fd/5' "$LAST_LAUNCH_STATE_DIR/trace.log" >/dev/null; then
		echo "Aria HTTPS/root mode overwrote the custom log setting" >&2
		exit 1
	fi
}

run_aria_config_concurrency()
{
	concurrency_root="$TMP_DIR/aria-concurrency"
	config_dir="$concurrency_root/config"
	barrier="$concurrency_root/barrier"
	mkdir -p "$config_dir" "$concurrency_root/Downloads" "$barrier"
	: > "$config_dir/incomplete.lst"
	sed -e "s|SVC_PATH=\"/usr/bin/aria2c\"|SVC_PATH=\"$STUB_DIR/aria2c\"|" \
	    -e "s|DIR_LINK=\"/mnt/aria\"|DIR_LINK=\"$concurrency_root\"|" \
	    "$ARIA_START_STATUS_SRC" > "$TMP_DIR/aria-concurrency.sh"
	marker="$concurrency_root/start-invoked"
	temp_count="$concurrency_root/temp-counts"
	: > "$temp_count"
	run_launcher "$TMP_DIR/aria-concurrency.sh" 0 0 0 0 "$marker" "$barrier" "$config_dir" "$temp_count" &
	first_pid=$!
	run_launcher "$TMP_DIR/aria-concurrency.sh" 0 0 0 0 "$marker" "$barrier" "$config_dir" "$temp_count" &
	second_pid=$!
	if ! wait "$first_pid"; then
		echo "First concurrent Aria start failed" >&2
		exit 1
	fi
	if ! wait "$second_pid"; then
		echo "Second concurrent Aria start failed" >&2
		exit 1
	fi
	[ "$(wc -l < "$temp_count")" -eq 2 ] || {
		echo "Concurrent Aria starts did not both observe staged configs" >&2
		exit 1
	}
	while IFS= read -r staged_count; do
		[ "$staged_count" -eq 2 ] || {
			echo "Concurrent Aria starts reused a staging filename" >&2
			exit 1
		}
	done < "$temp_count"
	[ "$(wc -l < "$marker")" -eq 2 ] || {
		echo "Both Aria starts did not reach the daemon launch" >&2
		exit 1
	}
	[ -f "$config_dir/aria2.conf" ] || {
		echo "Concurrent Aria starts did not publish a config" >&2
		exit 1
	}
	assert_aria_rpc_secret "$config_dir/aria2.conf" "$config_dir/aria2.rpc-secret"
	[ "$(stat -c '%a' "$config_dir/aria2.conf")" = 600 ] || { echo "Generated RPC config mode is not 0600" >&2; exit 1; }
	for tmp_config in "$config_dir"/aria2.conf.tmp.*; do
		[ ! -e "$tmp_config" ] || {
			echo "Concurrent Aria start left a temporary config" >&2
			exit 1
		}
	done
	for storage_tmp in "$config_dir"/.storage-file-*.tmp; do
		[ ! -e "$storage_tmp" ] || {
			echo "Concurrent Aria start left a descriptor-relative staging file" >&2
			exit 1
		}
	done
}
run_aria_config_migration
run_aria_custom_log_mode
run_aria_config_concurrency
echo "Transmission and Aria startup exit-status regression: PASS"
 "$transmission_config_dir/transmission.pid" ||
				{ echo "Transmission pidfile content is not a numeric process id" >&2; exit 1; }
			grep -F "start-stop-daemon-fd5=$transmission_config_dir" "$LAST_LAUNCH_STATE_DIR/trace.log" >/dev/null ||
				{ echo "Transmission did not inherit the pinned config directory fd for pidfile creation" >&2; exit 1; }
			;;
		Aria)
			grep -F 'storage_tree_permissions fd=7 owner=nobody mode=- path=' "$LAST_LAUNCH_STATE_DIR/trace.log" >/dev/null ||
				{ echo "Aria did not update config ownership through fd 7" >&2; exit 1; }
			;;
	esac
}
assert_failure Transmission "$TMP_DIR/transmission.sh"
assert_failure Aria "$TMP_DIR/aria.sh"
assert_success Transmission "$TMP_DIR/transmission.sh"
assert_success Aria "$TMP_DIR/aria.sh"

expect_start_readiness_failure()
{
	name=$1
	launcher=$2
	no_pid=$3
	post_status=$4
	marker="$TMP_DIR/$name-launch-marker"
	rm -f "$marker"
	if run_launcher "$launcher" 0 0 0 0 "$marker" "" "" "" 0 0 0 "" "" "" "" 0 1 "" "$no_pid" "$post_status"; then
		echo "$name reported success without a verified daemon" >&2
		exit 1
	fi
	[ -e "$marker" ] || {
		echo "$name did not reach the daemon launch" >&2
		exit 1
	}
	if [ "$post_status" = auto ]; then
		[ "$(wc -l < "$LAST_LAUNCH_STATE_DIR/sleep.log" | tr -d ' ')" -eq 3 ] || {
			echo "$name did not enforce the bounded readiness timeout" >&2
			exit 1
		}
	else
		expected_sleeps=0
		# The Transmission fixture creates its synthetic /proc entry on the
		# first readiness sleep; that scan then becomes UNKNOWN and must abort
		# without further retries. Aria2's pidof error is immediate.
		case "$name" in
			Transmission-unknown-after-launch|Aria-unknown-after-launch) expected_sleeps=1 ;;
		esac
		actual_sleeps=$(wc -l < "$LAST_LAUNCH_STATE_DIR/sleep.log" | tr -d ' ')
		[ "$actual_sleeps" -eq "$expected_sleeps" ] || {
			echo "$name had $actual_sleeps readiness sleeps (expected $expected_sleeps for UNKNOWN)" >&2
			exit 1
		}
	fi
}
expect_start_readiness_failure Transmission-no-child "$TMP_DIR/transmission.sh" 1 auto
expect_start_readiness_failure Aria-no-child "$TMP_DIR/aria.sh" 1 auto
expect_start_readiness_failure Transmission-unknown-after-launch "$TMP_DIR/transmission.sh" 0 2
expect_start_readiness_failure Aria-unknown-after-launch "$TMP_DIR/aria.sh" 0 2

expect_start_pidof_unknown()
{
	name=$1
	launcher=$2
	pidof_status=$3
	pidof_output=$4
	marker="$TMP_DIR/$name-start-marker"
	rm -f "$marker"
	if run_launcher "$launcher" 0 0 0 0 "$marker" "" "" "" 0 0 0 "" "" "" "" 0 "$pidof_status" "$pidof_output"; then
		echo "$name started or reported success with an unknown pidof result" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || {
		echo "$name launched a daemon after an unknown pidof result" >&2
		exit 1
	}
}
expect_start_pidof_running()
{
	name=$1
	launcher=$2
	marker="$TMP_DIR/$name-start-marker"
	rm -f "$marker"
	if ! run_launcher "$launcher" 0 0 0 0 "$marker" "" "" "" 0 0 0 "" "" "" "" 0 0 "101 202"; then
		echo "$name failed to accept a valid existing daemon snapshot" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || {
		echo "$name attempted a duplicate daemon launch" >&2
		exit 1
	}
}
# Daemon lifecycle behavior is covered by the package-specific identity tests.
run_transmission_config_failure()
{
	phase=$1
	generator_status=$2
	sed_status=$3
	mv_status=$4
	generator_empty=$5
	generator_no_umask=${6:-0}
	failure_root="$TMP_DIR/transmission-$phase"
	prepare_transmission_root "$failure_root"
	config_dir="$failure_root/config"
	mkdir -p "$config_dir" "$failure_root/incomplete" "$failure_root/watch" "$TMP_DIR/Downloads"
	render_transmission_launcher "$TMP_DIR/transmission-$phase.sh" "$failure_root"
	marker="$failure_root/start-invoked"
	if run_launcher "$TMP_DIR/transmission-$phase.sh" 0 0 0 "$mv_status" "$marker" "" "$config_dir" "" "$generator_status" "$sed_status" "$generator_empty" "" "" "" "" "$generator_no_umask"; then
		echo "Transmission started despite $phase failure while publishing default settings" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || { echo "Transmission daemon launch was attempted after $phase failure" >&2; exit 1; }
	[ ! -e "$config_dir/settings.json" ] || { echo "Transmission published settings after $phase failure" >&2; exit 1; }
	for tmp_settings in "$config_dir"/settings.json.tmp.*; do
		[ ! -e "$tmp_settings" ] || { echo "Transmission left a staging file after $phase failure" >&2; exit 1; }
	done
}
run_transmission_config_success()
{
	success_root="$TMP_DIR/transmission-config-success"
	prepare_transmission_root "$success_root"
	config_dir="$success_root/config"
	mkdir -p "$config_dir" "$success_root/incomplete" "$success_root/watch" "$TMP_DIR/Downloads"
	: > "$config_dir/settings.json"
	render_transmission_launcher "$TMP_DIR/transmission-config-success.sh" "$success_root"
	marker="$success_root/start-invoked"
	if ! run_launcher "$TMP_DIR/transmission-config-success.sh" 0 9 0 0 "$marker" "" "$config_dir" ""; then
		echo "Transmission failed despite successful default settings publication" >&2
		exit 1
	fi
	[ -s "$config_dir/settings.json" ] || { echo "Transmission did not publish nonempty settings" >&2; exit 1; }
	[ "$(stat -L -c '%a' "$config_dir")" = 700 ] || {
		echo "Transmission config directory did not retain private mode 0700" >&2
		exit 1
	}
	grep -q '"umask": 0,' "$config_dir/settings.json" || { echo "Transmission did not apply the umask transform" >&2; exit 1; }
	grep -q '"umask": 18,' "$config_dir/settings.json" && { echo "Transmission published untransformed settings" >&2; exit 1; }
	[ -f "$marker" ] || { echo "Transmission did not reach daemon launch after settings publication" >&2; exit 1; }
	for tmp_settings in "$config_dir"/settings.json.tmp.*; do
		[ ! -e "$tmp_settings" ] || { echo "Transmission left a staging file after success" >&2; exit 1; }
	done
}
run_transmission_config_failure generator 9 0 0 0
run_transmission_config_failure empty-output 0 0 0 1
run_transmission_config_failure missing-umask 0 0 0 0 1
run_transmission_config_failure transform 0 9 0 0
run_transmission_config_failure publish 0 0 9 0
run_transmission_config_success
run_transmission_log_symlink_failure()
{
	failure_root="$TMP_DIR/transmission-log-symlink"
	prepare_transmission_root "$failure_root"
	storage_root="$failure_root.media/volume/transmission"
	config_dir="$storage_root/config"
	mkdir -p "$config_dir" "$storage_root/incomplete" "$storage_root/watch" "$TMP_DIR/Downloads"
	printf '%s\n' '{"umask": 0, "download-dir": "/existing"}' > "$config_dir/settings.json"
	outside_log="$TMP_DIR/outside-transmission.log"
	printf '%s\n' 'preserve-outside-log' > "$outside_log"
	ln -s "$outside_log" "$storage_root/transmission.log"
	render_transmission_launcher "$TMP_DIR/transmission-log-symlink.sh" "$failure_root"
	marker="$failure_root/start-invoked"
	if run_launcher "$TMP_DIR/transmission-log-symlink.sh" 0 0 0 0 "$marker" "" "$config_dir" ""; then
		echo "Transmission followed a symlinked log leaf" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || { echo "Transmission launched after rejecting a symlinked log" >&2; exit 1; }
	[ -L "$storage_root/transmission.log" ] || { echo "Transmission replaced the symlinked log leaf" >&2; exit 1; }
	[ "$(cat "$outside_log")" = "preserve-outside-log" ] || { echo "Transmission modified the symlink target" >&2; exit 1; }
}
run_transmission_log_symlink_failure
run_transmission_private_directory_symlink_failure()
{
	failure_root="$TMP_DIR/transmission-private-dir-symlink"
	prepare_transmission_root "$failure_root"
	storage_root="$failure_root.media/volume/transmission"
	config_dir="$storage_root/config"
	mkdir -p "$config_dir" "$storage_root/incomplete" "$storage_root/watch" "$TMP_DIR/Downloads"
	printf '%s\n' '{"umask": 0, "download-dir": "/existing"}' > "$config_dir/settings.json"
	for private_dir in resume torrents blocklists; do
		outside_dir="$TMP_DIR/outside-$private_dir"
		mkdir -p "$outside_dir"
		ln -s "$outside_dir" "$config_dir/$private_dir"
		render_transmission_launcher "$TMP_DIR/transmission-private-$private_dir.sh" "$failure_root"
		marker="$failure_root/start-$private_dir-invoked"
		if run_launcher "$TMP_DIR/transmission-private-$private_dir.sh" 0 0 0 0 "$marker" "" "$config_dir" ""; then
			echo "Transmission followed a symlinked $private_dir directory" >&2
			exit 1
		fi
		[ ! -e "$marker" ] || { echo "Transmission launched with symlinked $private_dir directory" >&2; exit 1; }
		[ -L "$config_dir/$private_dir" ] || { echo "Transmission replaced the $private_dir symlink" >&2; exit 1; }
		[ -z "$(ls -A "$outside_dir")" ] || { echo "Transmission wrote outside through $private_dir symlink" >&2; exit 1; }
		rm "$config_dir/$private_dir"
	done
}
run_transmission_private_directory_symlink_failure

run_transmission_config_tree_validation_failure()
{
	failure_root="$TMP_DIR/transmission-config-tree-symlink"
	prepare_transmission_root "$failure_root"
	storage_root="$failure_root.media/volume/transmission"
	config_dir="$storage_root/config"
	outside_dir="$TMP_DIR/transmission-config-tree-outside"
	mkdir -p "$config_dir/resume" "$config_dir/torrents" "$config_dir/blocklists" \
		"$storage_root/incomplete" "$storage_root/watch" "$outside_dir" "$TMP_DIR/Downloads"
	printf '%s\n' '{"umask": 0, "download-dir": "/existing"}' > "$config_dir/settings.json"
	printf '%s\n' 'outside-resume-sentinel' > "$outside_dir/keep"
	ln -s "$outside_dir/keep" "$config_dir/resume/hostile.resume"
	render_transmission_launcher "$TMP_DIR/transmission-config-tree-symlink.sh" "$failure_root"
	marker="$failure_root/start-invoked"
	if run_launcher "$TMP_DIR/transmission-config-tree-symlink.sh" 0 0 0 0 "$marker" "" "$config_dir" "" \
		0 0 0 "" "" "" "" 0 1 "" 0 auto 0 0 "$config_dir"; then
		echo "Transmission launched after strict config-tree validation failed" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || { echo "Transmission launched despite an unsafe nested config leaf" >&2; exit 1; }
	[ -L "$config_dir/resume/hostile.resume" ] || { echo "Transmission changed the rejected nested symlink" >&2; exit 1; }
	[ "$(cat "$outside_dir/keep")" = "outside-resume-sentinel" ] || {
		echo "Transmission modified the nested symlink target" >&2
		exit 1
	}
}
run_transmission_config_tree_validation_failure
run_transmission_settings_symlink_failure()
{
	failure_root="$TMP_DIR/transmission-settings-symlink"
	prepare_transmission_root "$failure_root"
	storage_root="$failure_root.media/volume/transmission"
	config_dir="$storage_root/config"
	mkdir -p "$config_dir" "$storage_root/incomplete" "$storage_root/watch" "$TMP_DIR/Downloads"
	outside_settings="$TMP_DIR/outside-transmission-settings.json"
	printf '%s\n' '{"umask": 0, "download-dir": "/outside"}' > "$outside_settings"
	ln -s "$outside_settings" "$config_dir/settings.json"
	render_transmission_launcher "$TMP_DIR/transmission-settings-symlink.sh" "$failure_root"
	marker="$failure_root/start-invoked"
	if run_launcher "$TMP_DIR/transmission-settings-symlink.sh" 0 0 0 0 "$marker" "" "$config_dir"; then
		echo "Transmission accepted a symlinked settings leaf" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || { echo "Transmission launched after rejecting a symlinked settings leaf" >&2; exit 1; }
	[ -L "$config_dir/settings.json" ] || { echo "Transmission replaced a symlinked settings leaf" >&2; exit 1; }
	[ "$(cat "$outside_settings")" = '{"umask": 0, "download-dir": "/outside"}' ] || {
		echo "Transmission modified the settings symlink target" >&2
		exit 1
	}
}
run_transmission_settings_hardlink_failure()
{
	failure_root="$TMP_DIR/transmission-settings-hardlink"
	prepare_transmission_root "$failure_root"
	storage_root="$failure_root.media/volume/transmission"
	config_dir="$storage_root/config"
	mkdir -p "$config_dir" "$storage_root/incomplete" "$storage_root/watch" "$TMP_DIR/Downloads"
	outside_settings="$TMP_DIR/outside-transmission-hardlink.json"
	printf '%s\n' '{"umask": 0, "download-dir": "/outside-hardlink"}' > "$outside_settings"
	ln "$outside_settings" "$config_dir/settings.json"
	render_transmission_launcher "$TMP_DIR/transmission-settings-hardlink.sh" "$failure_root"
	marker="$failure_root/start-invoked"
	if run_launcher "$TMP_DIR/transmission-settings-hardlink.sh" 0 0 0 0 "$marker" "" "$config_dir"; then
		echo "Transmission accepted a hard-linked settings leaf" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || { echo "Transmission launched after rejecting a hard-linked settings leaf" >&2; exit 1; }
	[ "$(stat -c '%h' "$outside_settings")" -eq 2 ] || {
		echo "Transmission replaced the hard-linked settings inode" >&2
		exit 1
	}
	[ "$(cat "$outside_settings")" = '{"umask": 0, "download-dir": "/outside-hardlink"}' ] || {
		echo "Transmission modified the hard-linked settings target" >&2
		exit 1
	}
}
run_transmission_config_lock_failure()
{
	failure_root="$TMP_DIR/transmission-config-lock-failure"
	prepare_transmission_root "$failure_root"
	storage_root="$failure_root.media/volume/transmission"
	config_dir="$storage_root/config"
	mkdir -p "$config_dir" "$storage_root/incomplete" "$storage_root/watch" "$TMP_DIR/Downloads"
	printf '%s\\n' '{"umask": 0}' > "$config_dir/settings.json"
	render_transmission_launcher "$TMP_DIR/transmission-config-lock-failure.sh" "$failure_root"
	marker="$failure_root/start-invoked"
	if run_launcher "$TMP_DIR/transmission-config-lock-failure.sh" 0 0 0 0 "$marker" "" "" "" 0 0 0 "" "$config_dir"; then
		echo "Transmission continued after config directory chmod failed" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || { echo "Transmission launched with an unlocked config directory" >&2; exit 1; }
}
run_transmission_settings_symlink_failure
run_transmission_settings_hardlink_failure
run_transmission_config_lock_failure
run_transmission_staging_collision()
{
	collision_root="$TMP_DIR/transmission-stage-collision"
	prepare_transmission_root "$collision_root"
	config_dir="$collision_root/config"
	mkdir -p "$config_dir" "$collision_root/incomplete" "$collision_root/watch" "$TMP_DIR/Downloads"
	collision_file="$config_dir/settings.json.tmp.collision-test"
	printf '%s\n' 'preserve-existing-stage' > "$collision_file"
	render_transmission_launcher "$TMP_DIR/transmission-stage-collision.sh" "$collision_root"
	sed -i -e 's|tmp\.\$\$|tmp.collision-test|' "$TMP_DIR/transmission-stage-collision.sh"
	marker="$collision_root/start-invoked"
	if run_launcher "$TMP_DIR/transmission-stage-collision.sh" 0 0 0 0 "$marker" "" "$config_dir" ""; then
		echo "Transmission started despite a pre-existing settings staging collision" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || { echo "Transmission launched after a staging collision" >&2; exit 1; }
	[ ! -e "$config_dir/settings.json" ] || { echo "Transmission published settings after a staging collision" >&2; exit 1; }
	[ -f "$collision_file" ] || { echo "Transmission deleted a pre-existing staging file" >&2; exit 1; }
	[ "$(cat "$collision_file")" = "preserve-existing-stage" ] || { echo "Transmission modified a pre-existing staging file" >&2; exit 1; }
}
run_transmission_staging_collision

run_transmission_setup_failure()
{
	phase=$1
	mode=$2
	fail_path=$3
	inherited_tmp=${4:-}
	setup_root="$TMP_DIR/transmission-setup-$phase"
	link_root="$setup_root/mount"
	prepare_transmission_root "$link_root"
	if [ -n "$inherited_tmp" ]; then printf "preserve-me\n" > "$inherited_tmp"; fi
	mkdir_fail_path=""
	chmod_fail_path=""
	chown_fail_path=""
	case "$mode" in
		mkdir) mkdir_fail_path="$fail_path" ;;
		chmod) chmod_fail_path="$fail_path" ;;
		chown) chown_fail_path="$fail_path" ;;
		*) echo "Unknown setup failure mode: $mode" >&2; exit 1 ;;
	esac
	render_transmission_launcher "$TMP_DIR/transmission-setup-$phase.sh" "$link_root"
	marker="$link_root/start-invoked"
	if run_launcher "$TMP_DIR/transmission-setup-$phase.sh" 0 0 0 0 "$marker" "" "" "" 0 0 0 "$mkdir_fail_path" "$chmod_fail_path" "$chown_fail_path" "$inherited_tmp"; then
		echo "Transmission started despite $phase setup failure" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || { echo "Transmission daemon launch was attempted after $phase setup failure" >&2; exit 1; }
	if [ -n "$inherited_tmp" ]; then
		[ -s "$inherited_tmp" ] || { echo "Transmission removed an inherited CONFIG_TMP path during $phase failure" >&2; exit 1; }
	fi
	for tmp_settings in "$link_root/config"/settings.json.tmp.*; do
		[ ! -e "$tmp_settings" ] || { echo "Transmission left a staging file after $phase setup failure" >&2; exit 1; }
	done
}
run_transmission_setup_failure mkdir-config mkdir "$TMP_DIR/transmission-setup-mkdir-config/mount/config"
run_transmission_setup_failure inherited-config-tmp mkdir "$TMP_DIR/transmission-setup-inherited-config-tmp/mount/config" "$TMP_DIR/transmission-inherited-config-tmp"
run_transmission_setup_failure mkdir-downloads mkdir "$TMP_DIR/transmission-setup-mkdir-downloads/mount/downloads"
run_transmission_setup_failure mkdir-incomplete mkdir "$TMP_DIR/transmission-setup-mkdir-incomplete/mount/incomplete"
run_transmission_setup_failure mkdir-watch mkdir "$TMP_DIR/transmission-setup-mkdir-watch/mount/watch"
run_transmission_setup_failure chmod-watch chmod "$TMP_DIR/transmission-setup-chmod-watch/mount/watch"
run_transmission_setup_failure chmod-root chmod "$TMP_DIR/transmission-setup-chmod-root/mount"
run_transmission_setup_failure chown-config chown "$TMP_DIR/transmission-setup-chown-config/mount/config"
run_transmission_setup_failure chown-incomplete chown "$TMP_DIR/transmission-setup-chown-incomplete/mount/incomplete"
run_transmission_setup_failure chmod-downloads chmod "$TMP_DIR/transmission-setup-chmod-downloads/mount/downloads"
# Exercise both production stop functions against deterministic PID state.
STOP_STUB_DIR="$TMP_DIR/stop-bin"
mkdir -p "$STOP_STUB_DIR"
cat > "$STOP_STUB_DIR/pidof" <<'EOF'
#!/bin/sh
if [ "${STORAGE_TEST_STOP_PIDOF_EMPTY_SUCCESS:-0}" -eq 1 ]; then
	exit 0
fi
case "${STORAGE_TEST_STOP_PIDOF_STATUS:-0}" in
	0) ;;
	1) exit 1 ;;
	*) exit "$STORAGE_TEST_STOP_PIDOF_STATUS" ;;
esac
[ -s "$STORAGE_TEST_STOP_STATE" ] || exit 1
if { [ -e "$STORAGE_TEST_STOP_KILLALL_LOG" ] ||
     [ -e "${STORAGE_TEST_STOP_TERM_LOG:-/nonexistent}" ]; } &&
   [ -n "${STORAGE_TEST_STOP_POST_PIDOF_STATUS:-}" ]; then
	[ -z "${STORAGE_TEST_STOP_POST_PIDOF_OUTPUT:-}" ] ||
		printf '%s\n' "$STORAGE_TEST_STOP_POST_PIDOF_OUTPUT"
	exit "$STORAGE_TEST_STOP_POST_PIDOF_STATUS"
fi
# Match pidof's whitespace-separated output, not the test file's line records.
tr '\012' ' ' < "$STORAGE_TEST_STOP_STATE"
EOF
cat > "$STOP_STUB_DIR/killall" <<'EOF'
#!/bin/sh
[ -z "${STORAGE_TEST_STOP_KILLALL_LOG:-}" ] || printf '%s\n' "$*" >> "$STORAGE_TEST_STOP_KILLALL_LOG"
if [ "${STORAGE_TEST_STOP_KILLALL_CLEAR:-0}" -eq 1 ]; then
	: > "$STORAGE_TEST_STOP_STATE"
fi
exit "${STORAGE_TEST_STOP_KILLALL_STATUS:-0}"
EOF
cat > "$STOP_STUB_DIR/sleep" <<'EOF'
#!/bin/sh
exit 0
EOF
chmod 755 "$STOP_STUB_DIR/"*

create_stop_runner()
{
	source_file=$1
	output_file=$2
	{
		cat <<'EOF'
#!/bin/sh
SVC_NAME="${STORAGE_TEST_STOP_SERVICE_NAME:-StorageTest}"
kill()
{
	[ "$#" -eq 2 ] || return 64
	case "$1" in
		-TERM)
			printf '%s\n' "$2" >> "$STORAGE_TEST_STOP_TERM_LOG"
			[ "${STORAGE_TEST_STOP_KILLALL_CLEAR:-0}" -eq 1 ] || return 0
			;;
		-9)
			printf '%s\n' "$2" >> "$STORAGE_TEST_SIGNAL_LOG"
			[ "${STORAGE_TEST_KILL_STATUS:-0}" -eq 0 ] || return "$STORAGE_TEST_KILL_STATUS"
			;;
		*) return 64 ;;
	esac
	/bin/grep -vxF "$2" "$STORAGE_TEST_STOP_STATE" > "$STORAGE_TEST_STOP_STATE.tmp" || :
	/bin/mv "$STORAGE_TEST_STOP_STATE.tmp" "$STORAGE_TEST_STOP_STATE"
	return 0
}
EOF
		sed -n '/^func_stop()/,/^func_reload()/p' "$source_file" | sed '$d'
		printf '%s\n' 'func_stop'
	} > "$output_file"
	chmod 755 "$output_file"
}

run_stop_runner()
{
	runner_file=$1
	service_name=$2
	state_file=$3
	signal_log=$4
	kill_status=$5
	killall_clear=$6
	pidof_status=$7
	killall_status=$8
	pidof_empty_success=${9:-0}
	pidof_post_status=${10:-}
	pidof_post_output=${11:-}
	rm -f "$signal_log.term"
	if [ -n "${BUSYBOX_BIN:-}" ]; then
		PATH="$STOP_STUB_DIR:$STUB_DIR:$PATH" \
			STORAGE_TEST_STOP_SERVICE_NAME="$service_name" \
			STORAGE_TEST_STOP_STATE="$state_file" \
			STORAGE_TEST_SIGNAL_LOG="$signal_log" \
			STORAGE_TEST_STOP_TERM_LOG="$signal_log.term" \
			STORAGE_TEST_KILL_STATUS="$kill_status" \
			STORAGE_TEST_STOP_KILLALL_CLEAR="$killall_clear" \
			STORAGE_TEST_STOP_PIDOF_STATUS="$pidof_status" \
			STORAGE_TEST_STOP_KILLALL_STATUS="$killall_status" \
			STORAGE_TEST_STOP_KILLALL_LOG="$TMP_DIR/$service_name-killall.log" \
			STORAGE_TEST_STOP_PIDOF_EMPTY_SUCCESS="$pidof_empty_success" \
			STORAGE_TEST_STOP_POST_PIDOF_STATUS="$pidof_post_status" \
			STORAGE_TEST_STOP_POST_PIDOF_OUTPUT="$pidof_post_output" \
			"$BUSYBOX_BIN" ash "$runner_file" >/dev/null 2>&1
	else
		PATH="$STOP_STUB_DIR:$STUB_DIR:$PATH" \
			STORAGE_TEST_STOP_SERVICE_NAME="$service_name" \
			STORAGE_TEST_STOP_STATE="$state_file" \
			STORAGE_TEST_SIGNAL_LOG="$signal_log" \
			STORAGE_TEST_STOP_TERM_LOG="$signal_log.term" \
			STORAGE_TEST_KILL_STATUS="$kill_status" \
			STORAGE_TEST_STOP_KILLALL_CLEAR="$killall_clear" \
			STORAGE_TEST_STOP_PIDOF_STATUS="$pidof_status" \
			STORAGE_TEST_STOP_KILLALL_STATUS="$killall_status" \
			STORAGE_TEST_STOP_KILLALL_LOG="$TMP_DIR/$service_name-killall.log" \
			STORAGE_TEST_STOP_PIDOF_EMPTY_SUCCESS="$pidof_empty_success" \
			STORAGE_TEST_STOP_POST_PIDOF_STATUS="$pidof_post_status" \
			STORAGE_TEST_STOP_POST_PIDOF_OUTPUT="$pidof_post_output" \
			"$runner_file" >/dev/null 2>&1
	fi
}

check_stop_contracts()
{
	stop_prefix=$1
	stop_service=$2
	stop_source=$3
	stop_runner="$TMP_DIR/$stop_prefix-stop-runner.sh"
	create_stop_runner "$stop_source" "$stop_runner"

	# No daemon is a successful no-op and must not invoke killall.
	stop_state="$TMP_DIR/$stop_prefix-stop-absent-pids"
	stop_signals="$TMP_DIR/$stop_prefix-stop-absent-signals"
	stop_killall="$TMP_DIR/$stop_service-killall.log"
	: > "$stop_state"
	: > "$stop_signals"
	rm -f "$stop_killall"
	if ! run_stop_runner "$stop_runner" "$stop_service" "$stop_state" "$stop_signals" 0 0 1 0; then
		echo "$stop_service stop failed when pidof confirmed no daemon" >&2
		exit 1
	fi
	[ ! -e "$stop_killall" ] || { echo "$stop_service invoked killall with no daemon" >&2; exit 1; }
	[ ! -s "$stop_signals.term" ] || { echo "$stop_service sent SIGTERM with no daemon" >&2; exit 1; }

	# Graceful exit: validated per-PID SIGTERM or the existing Aria killall clears the snapshot.
	stop_state="$TMP_DIR/$stop_prefix-stop-graceful-pids"
	stop_signals="$TMP_DIR/$stop_prefix-stop-graceful-signals"
	printf '%s\n' 101 202 > "$stop_state"
	: > "$stop_signals"
	rm -f "$stop_killall"
	if ! run_stop_runner "$stop_runner" "$stop_service" "$stop_state" "$stop_signals" 0 1 0 0; then
		echo "$stop_service graceful stop failed" >&2
		exit 1
	fi
	[ ! -s "$stop_state" ] || { echo "$stop_service graceful stop left daemon PIDs" >&2; exit 1; }
	[ ! -s "$stop_signals" ] || { echo "$stop_service graceful stop sent an unnecessary SIGKILL" >&2; exit 1; }
	case "$stop_service" in
		Transmission)
			[ ! -e "$stop_killall" ] || {
				echo "$stop_service used process-name-wide killall after PID validation" >&2
				exit 1
			}
			[ "$(wc -l < "$stop_signals.term")" -eq 2 ] || {
				echo "$stop_service graceful stop did not signal both validated PIDs" >&2
				exit 1
			}
			[ "$(sed -n '1p' "$stop_signals.term")" = 101 ] &&
			[ "$(sed -n '2p' "$stop_signals.term")" = 202 ] || {
				echo "$stop_service graceful SIGTERM snapshot order changed" >&2
				exit 1
			}
			;;
		Aria2)
			[ ! -s "$stop_signals.term" ] || {
				echo "$stop_service unexpectedly used Transmission's SIGTERM path" >&2
				exit 1
			}
			;;
	esac

	# Forced stop sends one signal per PID; killall status is non-authoritative.
	stop_state="$TMP_DIR/$stop_prefix-stop-forced-pids"
	stop_signals="$TMP_DIR/$stop_prefix-stop-forced-signals"
	printf '%s\n' 303 404 > "$stop_state"
	: > "$stop_signals"
	if ! run_stop_runner "$stop_runner" "$stop_service" "$stop_state" "$stop_signals" 0 0 0 7; then
		echo "$stop_service forced stop failed after successful per-PID SIGKILL" >&2
		exit 1
	fi
	[ ! -s "$stop_state" ] || { echo "$stop_service forced stop left daemon PIDs" >&2; exit 1; }
	[ "$(wc -l < "$stop_signals")" -eq 2 ] || { echo "$stop_service did not signal each PID separately" >&2; exit 1; }
	[ "$(sed -n '1p' "$stop_signals")" = 303 ] && [ "$(sed -n '2p' "$stop_signals")" = 404 ] || {
		echo "$stop_service SIGKILL PID list was not processed individually" >&2
		exit 1
	}

	# Failed SIGKILL must not be reported as a successful stop.
	stop_state="$TMP_DIR/$stop_prefix-stop-failed-kill-pids"
	stop_signals="$TMP_DIR/$stop_prefix-stop-failed-kill-signals"
	printf '%s\n' 505 606 > "$stop_state"
	: > "$stop_signals"
	if run_stop_runner "$stop_runner" "$stop_service" "$stop_state" "$stop_signals" 9 0 0 0; then
		echo "$stop_service reported success while daemon PIDs survived SIGKILL failure" >&2
		exit 1
	fi
	[ -s "$stop_state" ] || { echo "$stop_service failed-kill fixture unexpectedly removed daemon PIDs" >&2; exit 1; }
	[ "$(wc -l < "$stop_signals")" -eq 2 ] || { echo "$stop_service did not attempt SIGKILL for every remaining PID" >&2; exit 1; }

	# Revalidate a fresh pidof snapshot after the graceful signal before
	# authorizing per-PID SIGKILL escalation.
	stop_state="$TMP_DIR/$stop_prefix-stop-post-invalid-pids"
	stop_signals="$TMP_DIR/$stop_prefix-stop-post-invalid-signals"
	printf '%s\n' 707 > "$stop_state"
	: > "$stop_signals"
	rm -f "$stop_killall"
	if run_stop_runner "$stop_runner" "$stop_service" "$stop_state" "$stop_signals" 0 0 0 0 0 0 0707; then
		echo "$stop_service accepted a leading-zero PID in the refreshed stop snapshot" >&2
		exit 1
	fi
	[ ! -s "$stop_signals" ] || { echo "$stop_service sent SIGKILL for an invalid refreshed snapshot" >&2; exit 1; }

	# Reject malformed and unsafe PID lists before sending any signal.
	for invalid_pids in "505 invalid" "0" "1" "0123" "   "; do
		stop_state="$TMP_DIR/$stop_prefix-stop-invalid-pids"
		stop_signals="$TMP_DIR/$stop_prefix-stop-invalid-signals"
		printf '%s\n' "$invalid_pids" > "$stop_state"
		: > "$stop_signals"
		rm -f "$stop_killall"
		if run_stop_runner "$stop_runner" "$stop_service" "$stop_state" "$stop_signals" 0 0 0 0; then
			echo "$stop_service accepted unsafe pidof output: $invalid_pids" >&2
			exit 1
		fi
		[ ! -s "$stop_signals" ] || { echo "$stop_service signaled an unsafe PID list" >&2; exit 1; }
		[ ! -e "$stop_killall" ] || { echo "$stop_service invoked killall with an invalid PID snapshot" >&2; exit 1; }
	done

	# A pidof error or a successful-but-empty response is UNKNOWN, not absent.
	stop_state="$TMP_DIR/$stop_prefix-stop-unknown-pids"
	stop_signals="$TMP_DIR/$stop_prefix-stop-unknown-signals"
	: > "$stop_state"
	: > "$stop_signals"
	rm -f "$stop_killall"
	if run_stop_runner "$stop_runner" "$stop_service" "$stop_state" "$stop_signals" 0 0 2 0; then
		echo "$stop_service treated pidof error as daemon absence" >&2
		exit 1
	fi
	[ ! -e "$stop_killall" ] || { echo "$stop_service invoked killall after pidof error" >&2; exit 1; }
	if run_stop_runner "$stop_runner" "$stop_service" "$stop_state" "$stop_signals" 0 0 0 0 1; then
		echo "$stop_service accepted an empty successful pidof response" >&2
		exit 1
	fi
	[ ! -e "$stop_killall" ] || { echo "$stop_service invoked killall after inconsistent pidof output" >&2; exit 1; }

	# Restart must not start after stop fails.
	restart_block=$(sed -n '/^restart)/,/^;;/p' "$stop_source")
	case "$restart_block" in
		*"func_stop || exit 1"*) ;;
		*) echo "$stop_service restart is not gated on successful stop" >&2; exit 1 ;;
	esac
}

# Transmission's PID/start-time stop and reload contracts are covered by
# transmission/tests/stop_pid_snapshot.sh and reload_status.sh.
# Aria2 stop/reload are covered by aria2/tests/aria2_process_identity.sh.

run_aria_config_failure()
{
	phase=$1
	cat_status=$2
	mv_status=$3
	hexdump_status=${4:-0}
	failure_root="$TMP_DIR/aria-$phase"
	mkdir -p "$failure_root/config" "$TMP_DIR/Downloads"
	: > "$failure_root/config/incomplete.lst"
	sed -e "s|SVC_PATH=\"/usr/bin/aria2c\"|SVC_PATH=\"$STUB_DIR/aria2c\"|" \
	    -e "s|DIR_LINK=\"/mnt/aria\"|DIR_LINK=\"$failure_root\"|" \
	    "$ARIA_START_STATUS_SRC" > "$TMP_DIR/aria-$phase.sh"
	marker="$failure_root/start-invoked"
	if run_launcher "$TMP_DIR/aria-$phase.sh" 0 0 "$cat_status" "$mv_status" "$marker" "" "" "" 0 0 0 "" "" "" "" 0 1 "" 0 auto "$hexdump_status"; then
		echo "Aria started despite $phase failure while publishing default config" >&2
		exit 1
	fi
	[ ! -f "$marker" ] || {
		echo "Aria daemon launch was attempted after $phase failure" >&2
		exit 1
	}
	[ ! -f "$failure_root/config/aria2.conf" ] || {
		echo "Aria published a config after $phase failure" >&2
		exit 1
	}
	case "$phase" in
		rpc-secret-generation) ;;
		*)
			grep -F 'storage_tree_permissions fd=9 owner=- mode=777 path=' "$LAST_LAUNCH_STATE_DIR/trace.log" >/dev/null ||
				{ echo "Aria did not set default downloads mode through fd 9 before $phase failure" >&2; exit 1; }
			;;
	esac
	for tmp_config in "$failure_root"/config/aria2.conf.tmp.*; do
		[ ! -e "$tmp_config" ] || {
			echo "Aria left a temporary config after $phase failure" >&2
			exit 1
		}
	done
	for storage_tmp in "$failure_root"/config/.storage-file-*.tmp; do
		[ ! -e "$storage_tmp" ] || {
			echo "Aria left a descriptor-relative storage staging file after $phase failure" >&2
			exit 1
		}
	done
}
run_aria_config_failure "config-write" 9 0
run_aria_config_failure "config-rename" 0 9
run_aria_config_failure "rpc-secret-generation" 0 0 9
assert_aria_rpc_secret()
{
	config_file=$1
	secret_file=$2
	actual_secret=$(sed -n 's/^rpc-secret=//p' "$config_file")
	case "$actual_secret" in
		''|*[!0123456789abcdef]*) echo "Aria RPC token is not lowercase hexadecimal" >&2; exit 1 ;;
	esac
	[ "${#actual_secret}" -eq 32 ] || { echo "Aria RPC token is not 128 bits" >&2; exit 1; }
	[ "$(wc -c < "$secret_file")" -eq 33 ] || { echo "Aria RPC token file length is invalid" >&2; exit 1; }
	[ "$(wc -l < "$secret_file")" -eq 1 ] || { echo "Aria RPC token file must contain exactly one line" >&2; exit 1; }
	[ "$(cat "$secret_file")" = "$actual_secret" ] || { echo "Aria config and persistent token differ" >&2; exit 1; }
	[ "$(stat -c '%a' "$secret_file")" = 600 ] || { echo "Persistent Aria RPC token is not mode 0600" >&2; exit 1; }
	[ "$(stat -c '%a' "$config_file")" = 600 ] || { echo "Aria RPC config is not mode 0600" >&2; exit 1; }
}
run_aria_config_migration()
{
	migration_root="$TMP_DIR/aria-legacy-rpc"
	migration_config_dir="$migration_root/config"
	mkdir -p "$migration_config_dir" "$migration_root/downloads" "$TMP_DIR/Downloads"
	: > "$migration_config_dir/incomplete.lst"
	printf '%s\n' 'rpc-listen-all=true' 'rpc-allow-origin-all=true' > "$migration_config_dir/aria2.conf"
	chmod 644 "$migration_config_dir/aria2.conf"
	sed -e "s|SVC_PATH=\"/usr/bin/aria2c\"|SVC_PATH=\"$STUB_DIR/aria2c\"|" \
	    -e "s|DIR_LINK=\"/mnt/aria\"|DIR_LINK=\"$migration_root\"|" \
	    "$ARIA_START_STATUS_SRC" > "$TMP_DIR/aria-legacy-rpc.sh"
	marker="$migration_root/start-invoked"
	if ! run_launcher "$TMP_DIR/aria-legacy-rpc.sh" 0 0 0 0 "$marker"; then
		echo "Aria failed to migrate an existing unauthenticated all-interface RPC config" >&2
		cat "$LAST_LAUNCH_OUTPUT" >&2 || :
		exit 1
	fi
	grep -qx 'rpc-listen-all=true' "$migration_config_dir/aria2.conf" || {
		echo "Aria legacy RPC migration changed listener compatibility" >&2
		exit 1
	}
	assert_aria_rpc_secret "$migration_config_dir/aria2.conf" "$migration_config_dir/aria2.rpc-secret"
	[ "$(stat -c '%a' "$migration_config_dir/aria2.conf")" = 600 ] || {
		echo "Migrated Aria RPC config is not mode 0600" >&2
		exit 1
	}
	for tmp_secret in "$migration_config_dir"/aria2.rpc-secret.tmp.*; do
		[ ! -e "$tmp_secret" ] || { echo "Aria left an RPC token staging file" >&2; exit 1; }
	done
	for tmp_config in "$migration_config_dir"/aria2.conf.rpc-auth.tmp.*; do
		[ ! -e "$tmp_config" ] || {
			echo "Aria left a migrated RPC staging file" >&2
			exit 1
		}
	done
	for storage_tmp in "$migration_config_dir"/.storage-file-*.tmp; do
		[ ! -e "$storage_tmp" ] || {
			echo "Aria left a descriptor-relative RPC staging file" >&2
			exit 1
		}
	done
}
run_aria_custom_log_mode()
{
	custom_root="$TMP_DIR/aria-custom-log"
	custom_config="$custom_root/config/aria2.conf"
	mkdir -p "$custom_root/config" "$custom_root/Downloads" "$TMP_DIR/Downloads"
	: > "$custom_root/config/incomplete.lst"
	printf '%s\n' 'rpc-listen-all=true' 'rpc-secret=custom-token' 'log=/var/log/aria-custom.log' > "$custom_config"
	chmod 600 "$custom_config"
sed -e "s|SVC_PATH=\"/usr/bin/aria2c\"|SVC_PATH=\"$STUB_DIR/aria2c\"|" \
	    -e "s|DIR_LINK=\"/mnt/aria\"|DIR_LINK=\"$custom_root\"|" \
	    "$ARIA_START_STATUS_SRC" > "$TMP_DIR/aria-custom-log.sh"
	marker="$custom_root/start-invoked"
	if ! run_launcher "$TMP_DIR/aria-custom-log.sh" 0 0 0 0 "$marker"; then
		echo "Aria failed to preserve a custom log setting in unprivileged mode" >&2
		cat "$LAST_LAUNCH_OUTPUT" >&2 || :
		exit 1
	fi
	grep -F 'storage-file-exec log=- owner=nobody' "$LAST_LAUNCH_STATE_DIR/trace.log" >/dev/null || {
		echo "Aria custom log did not disable the helper's aria2.log descriptor or select nobody ownership" >&2
		exit 1
	}
	grep -F 'start-stop-daemon:' "$LAST_LAUNCH_STATE_DIR/trace.log" | grep -F -- '-c nobody' >/dev/null || {
		echo "Aria custom log unprivileged mode did not retain nobody execution" >&2
		exit 1
	}
	if grep -F -- '--log=/proc/self/fd/5' "$LAST_LAUNCH_STATE_DIR/trace.log" >/dev/null; then
		echo "Aria overwrote a custom log path with the storage log descriptor" >&2
		exit 1
	fi
	grep -F 'log=/var/log/aria-custom.log' "$custom_config" >/dev/null || {
		echo "Aria modified the user's custom log setting" >&2
		exit 1
	}

	root_custom="$TMP_DIR/aria-custom-log-root"
	root_config="$root_custom/config/aria2.conf"
	mkdir -p "$root_custom/config" "$root_custom/Downloads"
	: > "$root_custom/config/incomplete.lst"
	printf '%s\n' 'rpc-listen-all=true' 'rpc-secret=root-token' 'log=/var/log/aria-root.log' > "$root_config"
	chmod 600 "$root_config"
sed -e "s|SVC_PATH=\"/usr/bin/aria2c\"|SVC_PATH=\"$STUB_DIR/aria2c\"|" \
	    -e "s|DIR_LINK=\"/mnt/aria\"|DIR_LINK=\"$root_custom\"|" \
	    "$ARIA_START_STATUS_SRC" > "$TMP_DIR/aria-custom-log-root.sh"
	marker="$root_custom/start-invoked"
	if ! run_launcher "$TMP_DIR/aria-custom-log-root.sh" 0 0 0 0 "$marker" "" "" "" 0 0 0 "" "" "" "" 0 1 "" 0 auto 0 1; then
		echo "Aria failed to start in HTTPS/root mode with a custom log" >&2
		cat "$LAST_LAUNCH_OUTPUT" >&2 || :
		exit 1
	fi
	grep -F 'storage-file-exec log=- owner=current' "$LAST_LAUNCH_STATE_DIR/trace.log" >/dev/null || {
		echo "Aria HTTPS/root mode did not preserve current file ownership" >&2
		exit 1
	}
	if grep -F -- '-c nobody' "$LAST_LAUNCH_STATE_DIR/trace.log" >/dev/null; then
		echo "Aria HTTPS/root mode unexpectedly dropped to nobody" >&2
		exit 1
	fi
	if grep -F -- '--log=/proc/self/fd/5' "$LAST_LAUNCH_STATE_DIR/trace.log" >/dev/null; then
		echo "Aria HTTPS/root mode overwrote the custom log setting" >&2
		exit 1
	fi
}

run_aria_config_concurrency()
{
	concurrency_root="$TMP_DIR/aria-concurrency"
	config_dir="$concurrency_root/config"
	barrier="$concurrency_root/barrier"
	mkdir -p "$config_dir" "$concurrency_root/Downloads" "$barrier"
	: > "$config_dir/incomplete.lst"
	sed -e "s|SVC_PATH=\"/usr/bin/aria2c\"|SVC_PATH=\"$STUB_DIR/aria2c\"|" \
	    -e "s|DIR_LINK=\"/mnt/aria\"|DIR_LINK=\"$concurrency_root\"|" \
	    "$ARIA_START_STATUS_SRC" > "$TMP_DIR/aria-concurrency.sh"
	marker="$concurrency_root/start-invoked"
	temp_count="$concurrency_root/temp-counts"
	: > "$temp_count"
	run_launcher "$TMP_DIR/aria-concurrency.sh" 0 0 0 0 "$marker" "$barrier" "$config_dir" "$temp_count" &
	first_pid=$!
	run_launcher "$TMP_DIR/aria-concurrency.sh" 0 0 0 0 "$marker" "$barrier" "$config_dir" "$temp_count" &
	second_pid=$!
	if ! wait "$first_pid"; then
		echo "First concurrent Aria start failed" >&2
		exit 1
	fi
	if ! wait "$second_pid"; then
		echo "Second concurrent Aria start failed" >&2
		exit 1
	fi
	[ "$(wc -l < "$temp_count")" -eq 2 ] || {
		echo "Concurrent Aria starts did not both observe staged configs" >&2
		exit 1
	}
	while IFS= read -r staged_count; do
		[ "$staged_count" -eq 2 ] || {
			echo "Concurrent Aria starts reused a staging filename" >&2
			exit 1
		}
	done < "$temp_count"
	[ "$(wc -l < "$marker")" -eq 2 ] || {
		echo "Both Aria starts did not reach the daemon launch" >&2
		exit 1
	}
	[ -f "$config_dir/aria2.conf" ] || {
		echo "Concurrent Aria starts did not publish a config" >&2
		exit 1
	}
	assert_aria_rpc_secret "$config_dir/aria2.conf" "$config_dir/aria2.rpc-secret"
	[ "$(stat -c '%a' "$config_dir/aria2.conf")" = 600 ] || { echo "Generated RPC config mode is not 0600" >&2; exit 1; }
	for tmp_config in "$config_dir"/aria2.conf.tmp.*; do
		[ ! -e "$tmp_config" ] || {
			echo "Concurrent Aria start left a temporary config" >&2
			exit 1
		}
	done
	for storage_tmp in "$config_dir"/.storage-file-*.tmp; do
		[ ! -e "$storage_tmp" ] || {
			echo "Concurrent Aria start left a descriptor-relative staging file" >&2
			exit 1
		}
	done
}
run_aria_config_migration
run_aria_custom_log_mode
run_aria_config_concurrency
echo "Transmission and Aria startup exit-status regression: PASS"
 "$transmission_config_dir/transmission.pid" ||
				{ echo "Transmission pidfile content is not a numeric process id" >&2; exit 1; }
			grep -F "start-stop-daemon-fd5=$transmission_config_dir" "$LAST_LAUNCH_STATE_DIR/trace.log" >/dev/null ||
				{ echo "Transmission did not inherit the pinned config directory fd for pidfile creation" >&2; exit 1; }
			;;
		Aria)
			grep -F 'storage_tree_permissions fd=7 owner=nobody mode=- path=' "$LAST_LAUNCH_STATE_DIR/trace.log" >/dev/null ||
				{ echo "Aria did not update config ownership through fd 7" >&2; exit 1; }
			;;
	esac
}
assert_failure Transmission "$TMP_DIR/transmission.sh"
assert_failure Aria "$TMP_DIR/aria.sh"
assert_success Transmission "$TMP_DIR/transmission.sh"
assert_success Aria "$TMP_DIR/aria.sh"

expect_start_readiness_failure()
{
	name=$1
	launcher=$2
	no_pid=$3
	post_status=$4
	marker="$TMP_DIR/$name-launch-marker"
	rm -f "$marker"
	if run_launcher "$launcher" 0 0 0 0 "$marker" "" "" "" 0 0 0 "" "" "" "" 0 1 "" "$no_pid" "$post_status"; then
		echo "$name reported success without a verified daemon" >&2
		exit 1
	fi
	[ -e "$marker" ] || {
		echo "$name did not reach the daemon launch" >&2
		exit 1
	}
	if [ "$post_status" = auto ]; then
		[ "$(wc -l < "$LAST_LAUNCH_STATE_DIR/sleep.log" | tr -d ' ')" -eq 3 ] || {
			echo "$name did not enforce the bounded readiness timeout" >&2
			exit 1
		}
	else
		expected_sleeps=0
		# The Transmission fixture creates its synthetic /proc entry on the
		# first readiness sleep; that scan then becomes UNKNOWN and must abort
		# without further retries. Aria2's pidof error is immediate.
		case "$name" in
			Transmission-unknown-after-launch|Aria-unknown-after-launch) expected_sleeps=1 ;;
		esac
		actual_sleeps=$(wc -l < "$LAST_LAUNCH_STATE_DIR/sleep.log" | tr -d ' ')
		[ "$actual_sleeps" -eq "$expected_sleeps" ] || {
			echo "$name had $actual_sleeps readiness sleeps (expected $expected_sleeps for UNKNOWN)" >&2
			exit 1
		}
	fi
}
expect_start_readiness_failure Transmission-no-child "$TMP_DIR/transmission.sh" 1 auto
expect_start_readiness_failure Aria-no-child "$TMP_DIR/aria.sh" 1 auto
expect_start_readiness_failure Transmission-unknown-after-launch "$TMP_DIR/transmission.sh" 0 2
expect_start_readiness_failure Aria-unknown-after-launch "$TMP_DIR/aria.sh" 0 2

expect_start_pidof_unknown()
{
	name=$1
	launcher=$2
	pidof_status=$3
	pidof_output=$4
	marker="$TMP_DIR/$name-start-marker"
	rm -f "$marker"
	if run_launcher "$launcher" 0 0 0 0 "$marker" "" "" "" 0 0 0 "" "" "" "" 0 "$pidof_status" "$pidof_output"; then
		echo "$name started or reported success with an unknown pidof result" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || {
		echo "$name launched a daemon after an unknown pidof result" >&2
		exit 1
	}
}
expect_start_pidof_running()
{
	name=$1
	launcher=$2
	marker="$TMP_DIR/$name-start-marker"
	rm -f "$marker"
	if ! run_launcher "$launcher" 0 0 0 0 "$marker" "" "" "" 0 0 0 "" "" "" "" 0 0 "101 202"; then
		echo "$name failed to accept a valid existing daemon snapshot" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || {
		echo "$name attempted a duplicate daemon launch" >&2
		exit 1
	}
}
# Daemon lifecycle behavior is covered by the package-specific identity tests.
run_transmission_config_failure()
{
	phase=$1
	generator_status=$2
	sed_status=$3
	mv_status=$4
	generator_empty=$5
	generator_no_umask=${6:-0}
	failure_root="$TMP_DIR/transmission-$phase"
	prepare_transmission_root "$failure_root"
	config_dir="$failure_root/config"
	mkdir -p "$config_dir" "$failure_root/incomplete" "$failure_root/watch" "$TMP_DIR/Downloads"
	render_transmission_launcher "$TMP_DIR/transmission-$phase.sh" "$failure_root"
	marker="$failure_root/start-invoked"
	if run_launcher "$TMP_DIR/transmission-$phase.sh" 0 0 0 "$mv_status" "$marker" "" "$config_dir" "" "$generator_status" "$sed_status" "$generator_empty" "" "" "" "" "$generator_no_umask"; then
		echo "Transmission started despite $phase failure while publishing default settings" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || { echo "Transmission daemon launch was attempted after $phase failure" >&2; exit 1; }
	[ ! -e "$config_dir/settings.json" ] || { echo "Transmission published settings after $phase failure" >&2; exit 1; }
	for tmp_settings in "$config_dir"/settings.json.tmp.*; do
		[ ! -e "$tmp_settings" ] || { echo "Transmission left a staging file after $phase failure" >&2; exit 1; }
	done
}
run_transmission_config_success()
{
	success_root="$TMP_DIR/transmission-config-success"
	prepare_transmission_root "$success_root"
	config_dir="$success_root/config"
	mkdir -p "$config_dir" "$success_root/incomplete" "$success_root/watch" "$TMP_DIR/Downloads"
	: > "$config_dir/settings.json"
	render_transmission_launcher "$TMP_DIR/transmission-config-success.sh" "$success_root"
	marker="$success_root/start-invoked"
	if ! run_launcher "$TMP_DIR/transmission-config-success.sh" 0 9 0 0 "$marker" "" "$config_dir" ""; then
		echo "Transmission failed despite successful default settings publication" >&2
		exit 1
	fi
	[ -s "$config_dir/settings.json" ] || { echo "Transmission did not publish nonempty settings" >&2; exit 1; }
	[ "$(stat -L -c '%a' "$config_dir")" = 700 ] || {
		echo "Transmission config directory did not retain private mode 0700" >&2
		exit 1
	}
	grep -q '"umask": 0,' "$config_dir/settings.json" || { echo "Transmission did not apply the umask transform" >&2; exit 1; }
	grep -q '"umask": 18,' "$config_dir/settings.json" && { echo "Transmission published untransformed settings" >&2; exit 1; }
	[ -f "$marker" ] || { echo "Transmission did not reach daemon launch after settings publication" >&2; exit 1; }
	for tmp_settings in "$config_dir"/settings.json.tmp.*; do
		[ ! -e "$tmp_settings" ] || { echo "Transmission left a staging file after success" >&2; exit 1; }
	done
}
run_transmission_config_failure generator 9 0 0 0
run_transmission_config_failure empty-output 0 0 0 1
run_transmission_config_failure missing-umask 0 0 0 0 1
run_transmission_config_failure transform 0 9 0 0
run_transmission_config_failure publish 0 0 9 0
run_transmission_config_success
run_transmission_log_symlink_failure()
{
	failure_root="$TMP_DIR/transmission-log-symlink"
	prepare_transmission_root "$failure_root"
	storage_root="$failure_root.media/volume/transmission"
	config_dir="$storage_root/config"
	mkdir -p "$config_dir" "$storage_root/incomplete" "$storage_root/watch" "$TMP_DIR/Downloads"
	printf '%s\n' '{"umask": 0, "download-dir": "/existing"}' > "$config_dir/settings.json"
	outside_log="$TMP_DIR/outside-transmission.log"
	printf '%s\n' 'preserve-outside-log' > "$outside_log"
	ln -s "$outside_log" "$storage_root/transmission.log"
	render_transmission_launcher "$TMP_DIR/transmission-log-symlink.sh" "$failure_root"
	marker="$failure_root/start-invoked"
	if run_launcher "$TMP_DIR/transmission-log-symlink.sh" 0 0 0 0 "$marker" "" "$config_dir" ""; then
		echo "Transmission followed a symlinked log leaf" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || { echo "Transmission launched after rejecting a symlinked log" >&2; exit 1; }
	[ -L "$storage_root/transmission.log" ] || { echo "Transmission replaced the symlinked log leaf" >&2; exit 1; }
	[ "$(cat "$outside_log")" = "preserve-outside-log" ] || { echo "Transmission modified the symlink target" >&2; exit 1; }
}
run_transmission_log_symlink_failure
run_transmission_private_directory_symlink_failure()
{
	failure_root="$TMP_DIR/transmission-private-dir-symlink"
	prepare_transmission_root "$failure_root"
	storage_root="$failure_root.media/volume/transmission"
	config_dir="$storage_root/config"
	mkdir -p "$config_dir" "$storage_root/incomplete" "$storage_root/watch" "$TMP_DIR/Downloads"
	printf '%s\n' '{"umask": 0, "download-dir": "/existing"}' > "$config_dir/settings.json"
	for private_dir in resume torrents blocklists; do
		outside_dir="$TMP_DIR/outside-$private_dir"
		mkdir -p "$outside_dir"
		ln -s "$outside_dir" "$config_dir/$private_dir"
		render_transmission_launcher "$TMP_DIR/transmission-private-$private_dir.sh" "$failure_root"
		marker="$failure_root/start-$private_dir-invoked"
		if run_launcher "$TMP_DIR/transmission-private-$private_dir.sh" 0 0 0 0 "$marker" "" "$config_dir" ""; then
			echo "Transmission followed a symlinked $private_dir directory" >&2
			exit 1
		fi
		[ ! -e "$marker" ] || { echo "Transmission launched with symlinked $private_dir directory" >&2; exit 1; }
		[ -L "$config_dir/$private_dir" ] || { echo "Transmission replaced the $private_dir symlink" >&2; exit 1; }
		[ -z "$(ls -A "$outside_dir")" ] || { echo "Transmission wrote outside through $private_dir symlink" >&2; exit 1; }
		rm "$config_dir/$private_dir"
	done
}
run_transmission_private_directory_symlink_failure

run_transmission_config_tree_validation_failure()
{
	failure_root="$TMP_DIR/transmission-config-tree-symlink"
	prepare_transmission_root "$failure_root"
	storage_root="$failure_root.media/volume/transmission"
	config_dir="$storage_root/config"
	outside_dir="$TMP_DIR/transmission-config-tree-outside"
	mkdir -p "$config_dir/resume" "$config_dir/torrents" "$config_dir/blocklists" \
		"$storage_root/incomplete" "$storage_root/watch" "$outside_dir" "$TMP_DIR/Downloads"
	printf '%s\n' '{"umask": 0, "download-dir": "/existing"}' > "$config_dir/settings.json"
	printf '%s\n' 'outside-resume-sentinel' > "$outside_dir/keep"
	ln -s "$outside_dir/keep" "$config_dir/resume/hostile.resume"
	render_transmission_launcher "$TMP_DIR/transmission-config-tree-symlink.sh" "$failure_root"
	marker="$failure_root/start-invoked"
	if run_launcher "$TMP_DIR/transmission-config-tree-symlink.sh" 0 0 0 0 "$marker" "" "$config_dir" "" \
		0 0 0 "" "" "" "" 0 1 "" 0 auto 0 0 "$config_dir"; then
		echo "Transmission launched after strict config-tree validation failed" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || { echo "Transmission launched despite an unsafe nested config leaf" >&2; exit 1; }
	[ -L "$config_dir/resume/hostile.resume" ] || { echo "Transmission changed the rejected nested symlink" >&2; exit 1; }
	[ "$(cat "$outside_dir/keep")" = "outside-resume-sentinel" ] || {
		echo "Transmission modified the nested symlink target" >&2
		exit 1
	}
}
run_transmission_config_tree_validation_failure
run_transmission_settings_symlink_failure()
{
	failure_root="$TMP_DIR/transmission-settings-symlink"
	prepare_transmission_root "$failure_root"
	storage_root="$failure_root.media/volume/transmission"
	config_dir="$storage_root/config"
	mkdir -p "$config_dir" "$storage_root/incomplete" "$storage_root/watch" "$TMP_DIR/Downloads"
	outside_settings="$TMP_DIR/outside-transmission-settings.json"
	printf '%s\n' '{"umask": 0, "download-dir": "/outside"}' > "$outside_settings"
	ln -s "$outside_settings" "$config_dir/settings.json"
	render_transmission_launcher "$TMP_DIR/transmission-settings-symlink.sh" "$failure_root"
	marker="$failure_root/start-invoked"
	if run_launcher "$TMP_DIR/transmission-settings-symlink.sh" 0 0 0 0 "$marker" "" "$config_dir"; then
		echo "Transmission accepted a symlinked settings leaf" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || { echo "Transmission launched after rejecting a symlinked settings leaf" >&2; exit 1; }
	[ -L "$config_dir/settings.json" ] || { echo "Transmission replaced a symlinked settings leaf" >&2; exit 1; }
	[ "$(cat "$outside_settings")" = '{"umask": 0, "download-dir": "/outside"}' ] || {
		echo "Transmission modified the settings symlink target" >&2
		exit 1
	}
}
run_transmission_settings_hardlink_failure()
{
	failure_root="$TMP_DIR/transmission-settings-hardlink"
	prepare_transmission_root "$failure_root"
	storage_root="$failure_root.media/volume/transmission"
	config_dir="$storage_root/config"
	mkdir -p "$config_dir" "$storage_root/incomplete" "$storage_root/watch" "$TMP_DIR/Downloads"
	outside_settings="$TMP_DIR/outside-transmission-hardlink.json"
	printf '%s\n' '{"umask": 0, "download-dir": "/outside-hardlink"}' > "$outside_settings"
	ln "$outside_settings" "$config_dir/settings.json"
	render_transmission_launcher "$TMP_DIR/transmission-settings-hardlink.sh" "$failure_root"
	marker="$failure_root/start-invoked"
	if run_launcher "$TMP_DIR/transmission-settings-hardlink.sh" 0 0 0 0 "$marker" "" "$config_dir"; then
		echo "Transmission accepted a hard-linked settings leaf" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || { echo "Transmission launched after rejecting a hard-linked settings leaf" >&2; exit 1; }
	[ "$(stat -c '%h' "$outside_settings")" -eq 2 ] || {
		echo "Transmission replaced the hard-linked settings inode" >&2
		exit 1
	}
	[ "$(cat "$outside_settings")" = '{"umask": 0, "download-dir": "/outside-hardlink"}' ] || {
		echo "Transmission modified the hard-linked settings target" >&2
		exit 1
	}
}
run_transmission_config_lock_failure()
{
	failure_root="$TMP_DIR/transmission-config-lock-failure"
	prepare_transmission_root "$failure_root"
	storage_root="$failure_root.media/volume/transmission"
	config_dir="$storage_root/config"
	mkdir -p "$config_dir" "$storage_root/incomplete" "$storage_root/watch" "$TMP_DIR/Downloads"
	printf '%s\\n' '{"umask": 0}' > "$config_dir/settings.json"
	render_transmission_launcher "$TMP_DIR/transmission-config-lock-failure.sh" "$failure_root"
	marker="$failure_root/start-invoked"
	if run_launcher "$TMP_DIR/transmission-config-lock-failure.sh" 0 0 0 0 "$marker" "" "" "" 0 0 0 "" "$config_dir"; then
		echo "Transmission continued after config directory chmod failed" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || { echo "Transmission launched with an unlocked config directory" >&2; exit 1; }
}
run_transmission_settings_symlink_failure
run_transmission_settings_hardlink_failure
run_transmission_config_lock_failure
run_transmission_staging_collision()
{
	collision_root="$TMP_DIR/transmission-stage-collision"
	prepare_transmission_root "$collision_root"
	config_dir="$collision_root/config"
	mkdir -p "$config_dir" "$collision_root/incomplete" "$collision_root/watch" "$TMP_DIR/Downloads"
	collision_file="$config_dir/settings.json.tmp.collision-test"
	printf '%s\n' 'preserve-existing-stage' > "$collision_file"
	render_transmission_launcher "$TMP_DIR/transmission-stage-collision.sh" "$collision_root"
	sed -i -e 's|tmp\.\$\$|tmp.collision-test|' "$TMP_DIR/transmission-stage-collision.sh"
	marker="$collision_root/start-invoked"
	if run_launcher "$TMP_DIR/transmission-stage-collision.sh" 0 0 0 0 "$marker" "" "$config_dir" ""; then
		echo "Transmission started despite a pre-existing settings staging collision" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || { echo "Transmission launched after a staging collision" >&2; exit 1; }
	[ ! -e "$config_dir/settings.json" ] || { echo "Transmission published settings after a staging collision" >&2; exit 1; }
	[ -f "$collision_file" ] || { echo "Transmission deleted a pre-existing staging file" >&2; exit 1; }
	[ "$(cat "$collision_file")" = "preserve-existing-stage" ] || { echo "Transmission modified a pre-existing staging file" >&2; exit 1; }
}
run_transmission_staging_collision

run_transmission_setup_failure()
{
	phase=$1
	mode=$2
	fail_path=$3
	inherited_tmp=${4:-}
	setup_root="$TMP_DIR/transmission-setup-$phase"
	link_root="$setup_root/mount"
	prepare_transmission_root "$link_root"
	if [ -n "$inherited_tmp" ]; then printf "preserve-me\n" > "$inherited_tmp"; fi
	mkdir_fail_path=""
	chmod_fail_path=""
	chown_fail_path=""
	case "$mode" in
		mkdir) mkdir_fail_path="$fail_path" ;;
		chmod) chmod_fail_path="$fail_path" ;;
		chown) chown_fail_path="$fail_path" ;;
		*) echo "Unknown setup failure mode: $mode" >&2; exit 1 ;;
	esac
	render_transmission_launcher "$TMP_DIR/transmission-setup-$phase.sh" "$link_root"
	marker="$link_root/start-invoked"
	if run_launcher "$TMP_DIR/transmission-setup-$phase.sh" 0 0 0 0 "$marker" "" "" "" 0 0 0 "$mkdir_fail_path" "$chmod_fail_path" "$chown_fail_path" "$inherited_tmp"; then
		echo "Transmission started despite $phase setup failure" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || { echo "Transmission daemon launch was attempted after $phase setup failure" >&2; exit 1; }
	if [ -n "$inherited_tmp" ]; then
		[ -s "$inherited_tmp" ] || { echo "Transmission removed an inherited CONFIG_TMP path during $phase failure" >&2; exit 1; }
	fi
	for tmp_settings in "$link_root/config"/settings.json.tmp.*; do
		[ ! -e "$tmp_settings" ] || { echo "Transmission left a staging file after $phase setup failure" >&2; exit 1; }
	done
}
run_transmission_setup_failure mkdir-config mkdir "$TMP_DIR/transmission-setup-mkdir-config/mount/config"
run_transmission_setup_failure inherited-config-tmp mkdir "$TMP_DIR/transmission-setup-inherited-config-tmp/mount/config" "$TMP_DIR/transmission-inherited-config-tmp"
run_transmission_setup_failure mkdir-downloads mkdir "$TMP_DIR/transmission-setup-mkdir-downloads/mount/downloads"
run_transmission_setup_failure mkdir-incomplete mkdir "$TMP_DIR/transmission-setup-mkdir-incomplete/mount/incomplete"
run_transmission_setup_failure mkdir-watch mkdir "$TMP_DIR/transmission-setup-mkdir-watch/mount/watch"
run_transmission_setup_failure chmod-watch chmod "$TMP_DIR/transmission-setup-chmod-watch/mount/watch"
run_transmission_setup_failure chmod-root chmod "$TMP_DIR/transmission-setup-chmod-root/mount"
run_transmission_setup_failure chown-config chown "$TMP_DIR/transmission-setup-chown-config/mount/config"
run_transmission_setup_failure chown-incomplete chown "$TMP_DIR/transmission-setup-chown-incomplete/mount/incomplete"
run_transmission_setup_failure chmod-downloads chmod "$TMP_DIR/transmission-setup-chmod-downloads/mount/downloads"
# Exercise both production stop functions against deterministic PID state.
STOP_STUB_DIR="$TMP_DIR/stop-bin"
mkdir -p "$STOP_STUB_DIR"
cat > "$STOP_STUB_DIR/pidof" <<'EOF'
#!/bin/sh
if [ "${STORAGE_TEST_STOP_PIDOF_EMPTY_SUCCESS:-0}" -eq 1 ]; then
	exit 0
fi
case "${STORAGE_TEST_STOP_PIDOF_STATUS:-0}" in
	0) ;;
	1) exit 1 ;;
	*) exit "$STORAGE_TEST_STOP_PIDOF_STATUS" ;;
esac
[ -s "$STORAGE_TEST_STOP_STATE" ] || exit 1
if { [ -e "$STORAGE_TEST_STOP_KILLALL_LOG" ] ||
     [ -e "${STORAGE_TEST_STOP_TERM_LOG:-/nonexistent}" ]; } &&
   [ -n "${STORAGE_TEST_STOP_POST_PIDOF_STATUS:-}" ]; then
	[ -z "${STORAGE_TEST_STOP_POST_PIDOF_OUTPUT:-}" ] ||
		printf '%s\n' "$STORAGE_TEST_STOP_POST_PIDOF_OUTPUT"
	exit "$STORAGE_TEST_STOP_POST_PIDOF_STATUS"
fi
# Match pidof's whitespace-separated output, not the test file's line records.
tr '\012' ' ' < "$STORAGE_TEST_STOP_STATE"
EOF
cat > "$STOP_STUB_DIR/killall" <<'EOF'
#!/bin/sh
[ -z "${STORAGE_TEST_STOP_KILLALL_LOG:-}" ] || printf '%s\n' "$*" >> "$STORAGE_TEST_STOP_KILLALL_LOG"
if [ "${STORAGE_TEST_STOP_KILLALL_CLEAR:-0}" -eq 1 ]; then
	: > "$STORAGE_TEST_STOP_STATE"
fi
exit "${STORAGE_TEST_STOP_KILLALL_STATUS:-0}"
EOF
cat > "$STOP_STUB_DIR/sleep" <<'EOF'
#!/bin/sh
exit 0
EOF
chmod 755 "$STOP_STUB_DIR/"*

create_stop_runner()
{
	source_file=$1
	output_file=$2
	{
		cat <<'EOF'
#!/bin/sh
SVC_NAME="${STORAGE_TEST_STOP_SERVICE_NAME:-StorageTest}"
kill()
{
	[ "$#" -eq 2 ] || return 64
	case "$1" in
		-TERM)
			printf '%s\n' "$2" >> "$STORAGE_TEST_STOP_TERM_LOG"
			[ "${STORAGE_TEST_STOP_KILLALL_CLEAR:-0}" -eq 1 ] || return 0
			;;
		-9)
			printf '%s\n' "$2" >> "$STORAGE_TEST_SIGNAL_LOG"
			[ "${STORAGE_TEST_KILL_STATUS:-0}" -eq 0 ] || return "$STORAGE_TEST_KILL_STATUS"
			;;
		*) return 64 ;;
	esac
	/bin/grep -vxF "$2" "$STORAGE_TEST_STOP_STATE" > "$STORAGE_TEST_STOP_STATE.tmp" || :
	/bin/mv "$STORAGE_TEST_STOP_STATE.tmp" "$STORAGE_TEST_STOP_STATE"
	return 0
}
EOF
		sed -n '/^func_stop()/,/^func_reload()/p' "$source_file" | sed '$d'
		printf '%s\n' 'func_stop'
	} > "$output_file"
	chmod 755 "$output_file"
}

run_stop_runner()
{
	runner_file=$1
	service_name=$2
	state_file=$3
	signal_log=$4
	kill_status=$5
	killall_clear=$6
	pidof_status=$7
	killall_status=$8
	pidof_empty_success=${9:-0}
	pidof_post_status=${10:-}
	pidof_post_output=${11:-}
	rm -f "$signal_log.term"
	if [ -n "${BUSYBOX_BIN:-}" ]; then
		PATH="$STOP_STUB_DIR:$STUB_DIR:$PATH" \
			STORAGE_TEST_STOP_SERVICE_NAME="$service_name" \
			STORAGE_TEST_STOP_STATE="$state_file" \
			STORAGE_TEST_SIGNAL_LOG="$signal_log" \
			STORAGE_TEST_STOP_TERM_LOG="$signal_log.term" \
			STORAGE_TEST_KILL_STATUS="$kill_status" \
			STORAGE_TEST_STOP_KILLALL_CLEAR="$killall_clear" \
			STORAGE_TEST_STOP_PIDOF_STATUS="$pidof_status" \
			STORAGE_TEST_STOP_KILLALL_STATUS="$killall_status" \
			STORAGE_TEST_STOP_KILLALL_LOG="$TMP_DIR/$service_name-killall.log" \
			STORAGE_TEST_STOP_PIDOF_EMPTY_SUCCESS="$pidof_empty_success" \
			STORAGE_TEST_STOP_POST_PIDOF_STATUS="$pidof_post_status" \
			STORAGE_TEST_STOP_POST_PIDOF_OUTPUT="$pidof_post_output" \
			"$BUSYBOX_BIN" ash "$runner_file" >/dev/null 2>&1
	else
		PATH="$STOP_STUB_DIR:$STUB_DIR:$PATH" \
			STORAGE_TEST_STOP_SERVICE_NAME="$service_name" \
			STORAGE_TEST_STOP_STATE="$state_file" \
			STORAGE_TEST_SIGNAL_LOG="$signal_log" \
			STORAGE_TEST_STOP_TERM_LOG="$signal_log.term" \
			STORAGE_TEST_KILL_STATUS="$kill_status" \
			STORAGE_TEST_STOP_KILLALL_CLEAR="$killall_clear" \
			STORAGE_TEST_STOP_PIDOF_STATUS="$pidof_status" \
			STORAGE_TEST_STOP_KILLALL_STATUS="$killall_status" \
			STORAGE_TEST_STOP_KILLALL_LOG="$TMP_DIR/$service_name-killall.log" \
			STORAGE_TEST_STOP_PIDOF_EMPTY_SUCCESS="$pidof_empty_success" \
			STORAGE_TEST_STOP_POST_PIDOF_STATUS="$pidof_post_status" \
			STORAGE_TEST_STOP_POST_PIDOF_OUTPUT="$pidof_post_output" \
			"$runner_file" >/dev/null 2>&1
	fi
}

check_stop_contracts()
{
	stop_prefix=$1
	stop_service=$2
	stop_source=$3
	stop_runner="$TMP_DIR/$stop_prefix-stop-runner.sh"
	create_stop_runner "$stop_source" "$stop_runner"

	# No daemon is a successful no-op and must not invoke killall.
	stop_state="$TMP_DIR/$stop_prefix-stop-absent-pids"
	stop_signals="$TMP_DIR/$stop_prefix-stop-absent-signals"
	stop_killall="$TMP_DIR/$stop_service-killall.log"
	: > "$stop_state"
	: > "$stop_signals"
	rm -f "$stop_killall"
	if ! run_stop_runner "$stop_runner" "$stop_service" "$stop_state" "$stop_signals" 0 0 1 0; then
		echo "$stop_service stop failed when pidof confirmed no daemon" >&2
		exit 1
	fi
	[ ! -e "$stop_killall" ] || { echo "$stop_service invoked killall with no daemon" >&2; exit 1; }
	[ ! -s "$stop_signals.term" ] || { echo "$stop_service sent SIGTERM with no daemon" >&2; exit 1; }

	# Graceful exit: validated per-PID SIGTERM or the existing Aria killall clears the snapshot.
	stop_state="$TMP_DIR/$stop_prefix-stop-graceful-pids"
	stop_signals="$TMP_DIR/$stop_prefix-stop-graceful-signals"
	printf '%s\n' 101 202 > "$stop_state"
	: > "$stop_signals"
	rm -f "$stop_killall"
	if ! run_stop_runner "$stop_runner" "$stop_service" "$stop_state" "$stop_signals" 0 1 0 0; then
		echo "$stop_service graceful stop failed" >&2
		exit 1
	fi
	[ ! -s "$stop_state" ] || { echo "$stop_service graceful stop left daemon PIDs" >&2; exit 1; }
	[ ! -s "$stop_signals" ] || { echo "$stop_service graceful stop sent an unnecessary SIGKILL" >&2; exit 1; }
	case "$stop_service" in
		Transmission)
			[ ! -e "$stop_killall" ] || {
				echo "$stop_service used process-name-wide killall after PID validation" >&2
				exit 1
			}
			[ "$(wc -l < "$stop_signals.term")" -eq 2 ] || {
				echo "$stop_service graceful stop did not signal both validated PIDs" >&2
				exit 1
			}
			[ "$(sed -n '1p' "$stop_signals.term")" = 101 ] &&
			[ "$(sed -n '2p' "$stop_signals.term")" = 202 ] || {
				echo "$stop_service graceful SIGTERM snapshot order changed" >&2
				exit 1
			}
			;;
		Aria2)
			[ ! -s "$stop_signals.term" ] || {
				echo "$stop_service unexpectedly used Transmission's SIGTERM path" >&2
				exit 1
			}
			;;
	esac

	# Forced stop sends one signal per PID; killall status is non-authoritative.
	stop_state="$TMP_DIR/$stop_prefix-stop-forced-pids"
	stop_signals="$TMP_DIR/$stop_prefix-stop-forced-signals"
	printf '%s\n' 303 404 > "$stop_state"
	: > "$stop_signals"
	if ! run_stop_runner "$stop_runner" "$stop_service" "$stop_state" "$stop_signals" 0 0 0 7; then
		echo "$stop_service forced stop failed after successful per-PID SIGKILL" >&2
		exit 1
	fi
	[ ! -s "$stop_state" ] || { echo "$stop_service forced stop left daemon PIDs" >&2; exit 1; }
	[ "$(wc -l < "$stop_signals")" -eq 2 ] || { echo "$stop_service did not signal each PID separately" >&2; exit 1; }
	[ "$(sed -n '1p' "$stop_signals")" = 303 ] && [ "$(sed -n '2p' "$stop_signals")" = 404 ] || {
		echo "$stop_service SIGKILL PID list was not processed individually" >&2
		exit 1
	}

	# Failed SIGKILL must not be reported as a successful stop.
	stop_state="$TMP_DIR/$stop_prefix-stop-failed-kill-pids"
	stop_signals="$TMP_DIR/$stop_prefix-stop-failed-kill-signals"
	printf '%s\n' 505 606 > "$stop_state"
	: > "$stop_signals"
	if run_stop_runner "$stop_runner" "$stop_service" "$stop_state" "$stop_signals" 9 0 0 0; then
		echo "$stop_service reported success while daemon PIDs survived SIGKILL failure" >&2
		exit 1
	fi
	[ -s "$stop_state" ] || { echo "$stop_service failed-kill fixture unexpectedly removed daemon PIDs" >&2; exit 1; }
	[ "$(wc -l < "$stop_signals")" -eq 2 ] || { echo "$stop_service did not attempt SIGKILL for every remaining PID" >&2; exit 1; }

	# Revalidate a fresh pidof snapshot after the graceful signal before
	# authorizing per-PID SIGKILL escalation.
	stop_state="$TMP_DIR/$stop_prefix-stop-post-invalid-pids"
	stop_signals="$TMP_DIR/$stop_prefix-stop-post-invalid-signals"
	printf '%s\n' 707 > "$stop_state"
	: > "$stop_signals"
	rm -f "$stop_killall"
	if run_stop_runner "$stop_runner" "$stop_service" "$stop_state" "$stop_signals" 0 0 0 0 0 0 0707; then
		echo "$stop_service accepted a leading-zero PID in the refreshed stop snapshot" >&2
		exit 1
	fi
	[ ! -s "$stop_signals" ] || { echo "$stop_service sent SIGKILL for an invalid refreshed snapshot" >&2; exit 1; }

	# Reject malformed and unsafe PID lists before sending any signal.
	for invalid_pids in "505 invalid" "0" "1" "0123" "   "; do
		stop_state="$TMP_DIR/$stop_prefix-stop-invalid-pids"
		stop_signals="$TMP_DIR/$stop_prefix-stop-invalid-signals"
		printf '%s\n' "$invalid_pids" > "$stop_state"
		: > "$stop_signals"
		rm -f "$stop_killall"
		if run_stop_runner "$stop_runner" "$stop_service" "$stop_state" "$stop_signals" 0 0 0 0; then
			echo "$stop_service accepted unsafe pidof output: $invalid_pids" >&2
			exit 1
		fi
		[ ! -s "$stop_signals" ] || { echo "$stop_service signaled an unsafe PID list" >&2; exit 1; }
		[ ! -e "$stop_killall" ] || { echo "$stop_service invoked killall with an invalid PID snapshot" >&2; exit 1; }
	done

	# A pidof error or a successful-but-empty response is UNKNOWN, not absent.
	stop_state="$TMP_DIR/$stop_prefix-stop-unknown-pids"
	stop_signals="$TMP_DIR/$stop_prefix-stop-unknown-signals"
	: > "$stop_state"
	: > "$stop_signals"
	rm -f "$stop_killall"
	if run_stop_runner "$stop_runner" "$stop_service" "$stop_state" "$stop_signals" 0 0 2 0; then
		echo "$stop_service treated pidof error as daemon absence" >&2
		exit 1
	fi
	[ ! -e "$stop_killall" ] || { echo "$stop_service invoked killall after pidof error" >&2; exit 1; }
	if run_stop_runner "$stop_runner" "$stop_service" "$stop_state" "$stop_signals" 0 0 0 0 1; then
		echo "$stop_service accepted an empty successful pidof response" >&2
		exit 1
	fi
	[ ! -e "$stop_killall" ] || { echo "$stop_service invoked killall after inconsistent pidof output" >&2; exit 1; }

	# Restart must not start after stop fails.
	restart_block=$(sed -n '/^restart)/,/^;;/p' "$stop_source")
	case "$restart_block" in
		*"func_stop || exit 1"*) ;;
		*) echo "$stop_service restart is not gated on successful stop" >&2; exit 1 ;;
	esac
}

# Transmission's PID/start-time stop and reload contracts are covered by
# transmission/tests/stop_pid_snapshot.sh and reload_status.sh.
# Aria2 stop/reload are covered by aria2/tests/aria2_process_identity.sh.

run_aria_config_failure()
{
	phase=$1
	cat_status=$2
	mv_status=$3
	hexdump_status=${4:-0}
	failure_root="$TMP_DIR/aria-$phase"
	mkdir -p "$failure_root/config" "$TMP_DIR/Downloads"
	: > "$failure_root/config/incomplete.lst"
	sed -e "s|SVC_PATH=\"/usr/bin/aria2c\"|SVC_PATH=\"$STUB_DIR/aria2c\"|" \
	    -e "s|DIR_LINK=\"/mnt/aria\"|DIR_LINK=\"$failure_root\"|" \
	    "$ARIA_START_STATUS_SRC" > "$TMP_DIR/aria-$phase.sh"
	marker="$failure_root/start-invoked"
	if run_launcher "$TMP_DIR/aria-$phase.sh" 0 0 "$cat_status" "$mv_status" "$marker" "" "" "" 0 0 0 "" "" "" "" 0 1 "" 0 auto "$hexdump_status"; then
		echo "Aria started despite $phase failure while publishing default config" >&2
		exit 1
	fi
	[ ! -f "$marker" ] || {
		echo "Aria daemon launch was attempted after $phase failure" >&2
		exit 1
	}
	[ ! -f "$failure_root/config/aria2.conf" ] || {
		echo "Aria published a config after $phase failure" >&2
		exit 1
	}
	case "$phase" in
		rpc-secret-generation) ;;
		*)
			grep -F 'storage_tree_permissions fd=9 owner=- mode=777 path=' "$LAST_LAUNCH_STATE_DIR/trace.log" >/dev/null ||
				{ echo "Aria did not set default downloads mode through fd 9 before $phase failure" >&2; exit 1; }
			;;
	esac
	for tmp_config in "$failure_root"/config/aria2.conf.tmp.*; do
		[ ! -e "$tmp_config" ] || {
			echo "Aria left a temporary config after $phase failure" >&2
			exit 1
		}
	done
	for storage_tmp in "$failure_root"/config/.storage-file-*.tmp; do
		[ ! -e "$storage_tmp" ] || {
			echo "Aria left a descriptor-relative storage staging file after $phase failure" >&2
			exit 1
		}
	done
}
run_aria_config_failure "config-write" 9 0
run_aria_config_failure "config-rename" 0 9
run_aria_config_failure "rpc-secret-generation" 0 0 9
assert_aria_rpc_secret()
{
	config_file=$1
	secret_file=$2
	actual_secret=$(sed -n 's/^rpc-secret=//p' "$config_file")
	case "$actual_secret" in
		''|*[!0123456789abcdef]*) echo "Aria RPC token is not lowercase hexadecimal" >&2; exit 1 ;;
	esac
	[ "${#actual_secret}" -eq 32 ] || { echo "Aria RPC token is not 128 bits" >&2; exit 1; }
	[ "$(wc -c < "$secret_file")" -eq 33 ] || { echo "Aria RPC token file length is invalid" >&2; exit 1; }
	[ "$(wc -l < "$secret_file")" -eq 1 ] || { echo "Aria RPC token file must contain exactly one line" >&2; exit 1; }
	[ "$(cat "$secret_file")" = "$actual_secret" ] || { echo "Aria config and persistent token differ" >&2; exit 1; }
	[ "$(stat -c '%a' "$secret_file")" = 600 ] || { echo "Persistent Aria RPC token is not mode 0600" >&2; exit 1; }
	[ "$(stat -c '%a' "$config_file")" = 600 ] || { echo "Aria RPC config is not mode 0600" >&2; exit 1; }
}
run_aria_config_migration()
{
	migration_root="$TMP_DIR/aria-legacy-rpc"
	migration_config_dir="$migration_root/config"
	mkdir -p "$migration_config_dir" "$migration_root/downloads" "$TMP_DIR/Downloads"
	: > "$migration_config_dir/incomplete.lst"
	printf '%s\n' 'rpc-listen-all=true' 'rpc-allow-origin-all=true' > "$migration_config_dir/aria2.conf"
	chmod 644 "$migration_config_dir/aria2.conf"
	sed -e "s|SVC_PATH=\"/usr/bin/aria2c\"|SVC_PATH=\"$STUB_DIR/aria2c\"|" \
	    -e "s|DIR_LINK=\"/mnt/aria\"|DIR_LINK=\"$migration_root\"|" \
	    "$ARIA_START_STATUS_SRC" > "$TMP_DIR/aria-legacy-rpc.sh"
	marker="$migration_root/start-invoked"
	if ! run_launcher "$TMP_DIR/aria-legacy-rpc.sh" 0 0 0 0 "$marker"; then
		echo "Aria failed to migrate an existing unauthenticated all-interface RPC config" >&2
		cat "$LAST_LAUNCH_OUTPUT" >&2 || :
		exit 1
	fi
	grep -qx 'rpc-listen-all=true' "$migration_config_dir/aria2.conf" || {
		echo "Aria legacy RPC migration changed listener compatibility" >&2
		exit 1
	}
	assert_aria_rpc_secret "$migration_config_dir/aria2.conf" "$migration_config_dir/aria2.rpc-secret"
	[ "$(stat -c '%a' "$migration_config_dir/aria2.conf")" = 600 ] || {
		echo "Migrated Aria RPC config is not mode 0600" >&2
		exit 1
	}
	for tmp_secret in "$migration_config_dir"/aria2.rpc-secret.tmp.*; do
		[ ! -e "$tmp_secret" ] || { echo "Aria left an RPC token staging file" >&2; exit 1; }
	done
	for tmp_config in "$migration_config_dir"/aria2.conf.rpc-auth.tmp.*; do
		[ ! -e "$tmp_config" ] || {
			echo "Aria left a migrated RPC staging file" >&2
			exit 1
		}
	done
	for storage_tmp in "$migration_config_dir"/.storage-file-*.tmp; do
		[ ! -e "$storage_tmp" ] || {
			echo "Aria left a descriptor-relative RPC staging file" >&2
			exit 1
		}
	done
}
run_aria_custom_log_mode()
{
	custom_root="$TMP_DIR/aria-custom-log"
	custom_config="$custom_root/config/aria2.conf"
	mkdir -p "$custom_root/config" "$custom_root/Downloads" "$TMP_DIR/Downloads"
	: > "$custom_root/config/incomplete.lst"
	printf '%s\n' 'rpc-listen-all=true' 'rpc-secret=custom-token' 'log=/var/log/aria-custom.log' > "$custom_config"
	chmod 600 "$custom_config"
sed -e "s|SVC_PATH=\"/usr/bin/aria2c\"|SVC_PATH=\"$STUB_DIR/aria2c\"|" \
	    -e "s|DIR_LINK=\"/mnt/aria\"|DIR_LINK=\"$custom_root\"|" \
	    "$ARIA_START_STATUS_SRC" > "$TMP_DIR/aria-custom-log.sh"
	marker="$custom_root/start-invoked"
	if ! run_launcher "$TMP_DIR/aria-custom-log.sh" 0 0 0 0 "$marker"; then
		echo "Aria failed to preserve a custom log setting in unprivileged mode" >&2
		cat "$LAST_LAUNCH_OUTPUT" >&2 || :
		exit 1
	fi
	grep -F 'storage-file-exec log=- owner=nobody' "$LAST_LAUNCH_STATE_DIR/trace.log" >/dev/null || {
		echo "Aria custom log did not disable the helper's aria2.log descriptor or select nobody ownership" >&2
		exit 1
	}
	grep -F 'start-stop-daemon:' "$LAST_LAUNCH_STATE_DIR/trace.log" | grep -F -- '-c nobody' >/dev/null || {
		echo "Aria custom log unprivileged mode did not retain nobody execution" >&2
		exit 1
	}
	if grep -F -- '--log=/proc/self/fd/5' "$LAST_LAUNCH_STATE_DIR/trace.log" >/dev/null; then
		echo "Aria overwrote a custom log path with the storage log descriptor" >&2
		exit 1
	fi
	grep -F 'log=/var/log/aria-custom.log' "$custom_config" >/dev/null || {
		echo "Aria modified the user's custom log setting" >&2
		exit 1
	}

	root_custom="$TMP_DIR/aria-custom-log-root"
	root_config="$root_custom/config/aria2.conf"
	mkdir -p "$root_custom/config" "$root_custom/Downloads"
	: > "$root_custom/config/incomplete.lst"
	printf '%s\n' 'rpc-listen-all=true' 'rpc-secret=root-token' 'log=/var/log/aria-root.log' > "$root_config"
	chmod 600 "$root_config"
sed -e "s|SVC_PATH=\"/usr/bin/aria2c\"|SVC_PATH=\"$STUB_DIR/aria2c\"|" \
	    -e "s|DIR_LINK=\"/mnt/aria\"|DIR_LINK=\"$root_custom\"|" \
	    "$ARIA_START_STATUS_SRC" > "$TMP_DIR/aria-custom-log-root.sh"
	marker="$root_custom/start-invoked"
	if ! run_launcher "$TMP_DIR/aria-custom-log-root.sh" 0 0 0 0 "$marker" "" "" "" 0 0 0 "" "" "" "" 0 1 "" 0 auto 0 1; then
		echo "Aria failed to start in HTTPS/root mode with a custom log" >&2
		cat "$LAST_LAUNCH_OUTPUT" >&2 || :
		exit 1
	fi
	grep -F 'storage-file-exec log=- owner=current' "$LAST_LAUNCH_STATE_DIR/trace.log" >/dev/null || {
		echo "Aria HTTPS/root mode did not preserve current file ownership" >&2
		exit 1
	}
	if grep -F -- '-c nobody' "$LAST_LAUNCH_STATE_DIR/trace.log" >/dev/null; then
		echo "Aria HTTPS/root mode unexpectedly dropped to nobody" >&2
		exit 1
	fi
	if grep -F -- '--log=/proc/self/fd/5' "$LAST_LAUNCH_STATE_DIR/trace.log" >/dev/null; then
		echo "Aria HTTPS/root mode overwrote the custom log setting" >&2
		exit 1
	fi
}

run_aria_config_concurrency()
{
	concurrency_root="$TMP_DIR/aria-concurrency"
	config_dir="$concurrency_root/config"
	barrier="$concurrency_root/barrier"
	mkdir -p "$config_dir" "$concurrency_root/Downloads" "$barrier"
	: > "$config_dir/incomplete.lst"
	sed -e "s|SVC_PATH=\"/usr/bin/aria2c\"|SVC_PATH=\"$STUB_DIR/aria2c\"|" \
	    -e "s|DIR_LINK=\"/mnt/aria\"|DIR_LINK=\"$concurrency_root\"|" \
	    "$ARIA_START_STATUS_SRC" > "$TMP_DIR/aria-concurrency.sh"
	marker="$concurrency_root/start-invoked"
	temp_count="$concurrency_root/temp-counts"
	: > "$temp_count"
	run_launcher "$TMP_DIR/aria-concurrency.sh" 0 0 0 0 "$marker" "$barrier" "$config_dir" "$temp_count" &
	first_pid=$!
	run_launcher "$TMP_DIR/aria-concurrency.sh" 0 0 0 0 "$marker" "$barrier" "$config_dir" "$temp_count" &
	second_pid=$!
	if ! wait "$first_pid"; then
		echo "First concurrent Aria start failed" >&2
		exit 1
	fi
	if ! wait "$second_pid"; then
		echo "Second concurrent Aria start failed" >&2
		exit 1
	fi
	[ "$(wc -l < "$temp_count")" -eq 2 ] || {
		echo "Concurrent Aria starts did not both observe staged configs" >&2
		exit 1
	}
	while IFS= read -r staged_count; do
		[ "$staged_count" -eq 2 ] || {
			echo "Concurrent Aria starts reused a staging filename" >&2
			exit 1
		}
	done < "$temp_count"
	[ "$(wc -l < "$marker")" -eq 2 ] || {
		echo "Both Aria starts did not reach the daemon launch" >&2
		exit 1
	}
	[ -f "$config_dir/aria2.conf" ] || {
		echo "Concurrent Aria starts did not publish a config" >&2
		exit 1
	}
	assert_aria_rpc_secret "$config_dir/aria2.conf" "$config_dir/aria2.rpc-secret"
	[ "$(stat -c '%a' "$config_dir/aria2.conf")" = 600 ] || { echo "Generated RPC config mode is not 0600" >&2; exit 1; }
	for tmp_config in "$config_dir"/aria2.conf.tmp.*; do
		[ ! -e "$tmp_config" ] || {
			echo "Concurrent Aria start left a temporary config" >&2
			exit 1
		}
	done
	for storage_tmp in "$config_dir"/.storage-file-*.tmp; do
		[ ! -e "$storage_tmp" ] || {
			echo "Concurrent Aria start left a descriptor-relative staging file" >&2
			exit 1
		}
	done
}
run_aria_config_migration
run_aria_custom_log_mode
run_aria_config_concurrency
echo "Transmission and Aria startup exit-status regression: PASS"
 "$transmission_config_dir/transmission.pid" ||
				{ echo "Transmission pidfile content is not a numeric process id" >&2; exit 1; }
			grep -F "start-stop-daemon-fd5=$transmission_config_dir" "$LAST_LAUNCH_STATE_DIR/trace.log" >/dev/null ||
				{ echo "Transmission did not inherit the pinned config directory fd for pidfile creation" >&2; exit 1; }
			;;
		Aria)
			grep -F 'storage_tree_permissions fd=7 owner=nobody mode=- path=' "$LAST_LAUNCH_STATE_DIR/trace.log" >/dev/null ||
				{ echo "Aria did not update config ownership through fd 7" >&2; exit 1; }
			;;
	esac
}
assert_failure Transmission "$TMP_DIR/transmission.sh"
assert_failure Aria "$TMP_DIR/aria.sh"
assert_success Transmission "$TMP_DIR/transmission.sh"
assert_success Aria "$TMP_DIR/aria.sh"

expect_start_readiness_failure()
{
	name=$1
	launcher=$2
	no_pid=$3
	post_status=$4
	marker="$TMP_DIR/$name-launch-marker"
	rm -f "$marker"
	if run_launcher "$launcher" 0 0 0 0 "$marker" "" "" "" 0 0 0 "" "" "" "" 0 1 "" "$no_pid" "$post_status"; then
		echo "$name reported success without a verified daemon" >&2
		exit 1
	fi
	[ -e "$marker" ] || {
		echo "$name did not reach the daemon launch" >&2
		exit 1
	}
	if [ "$post_status" = auto ]; then
		[ "$(wc -l < "$LAST_LAUNCH_STATE_DIR/sleep.log" | tr -d ' ')" -eq 3 ] || {
			echo "$name did not enforce the bounded readiness timeout" >&2
			exit 1
		}
	else
		expected_sleeps=0
		# The Transmission fixture creates its synthetic /proc entry on the
		# first readiness sleep; that scan then becomes UNKNOWN and must abort
		# without further retries. Aria2's pidof error is immediate.
		case "$name" in
			Transmission-unknown-after-launch|Aria-unknown-after-launch) expected_sleeps=1 ;;
		esac
		actual_sleeps=$(wc -l < "$LAST_LAUNCH_STATE_DIR/sleep.log" | tr -d ' ')
		[ "$actual_sleeps" -eq "$expected_sleeps" ] || {
			echo "$name had $actual_sleeps readiness sleeps (expected $expected_sleeps for UNKNOWN)" >&2
			exit 1
		}
	fi
}
expect_start_readiness_failure Transmission-no-child "$TMP_DIR/transmission.sh" 1 auto
expect_start_readiness_failure Aria-no-child "$TMP_DIR/aria.sh" 1 auto
expect_start_readiness_failure Transmission-unknown-after-launch "$TMP_DIR/transmission.sh" 0 2
expect_start_readiness_failure Aria-unknown-after-launch "$TMP_DIR/aria.sh" 0 2

expect_start_pidof_unknown()
{
	name=$1
	launcher=$2
	pidof_status=$3
	pidof_output=$4
	marker="$TMP_DIR/$name-start-marker"
	rm -f "$marker"
	if run_launcher "$launcher" 0 0 0 0 "$marker" "" "" "" 0 0 0 "" "" "" "" 0 "$pidof_status" "$pidof_output"; then
		echo "$name started or reported success with an unknown pidof result" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || {
		echo "$name launched a daemon after an unknown pidof result" >&2
		exit 1
	}
}
expect_start_pidof_running()
{
	name=$1
	launcher=$2
	marker="$TMP_DIR/$name-start-marker"
	rm -f "$marker"
	if ! run_launcher "$launcher" 0 0 0 0 "$marker" "" "" "" 0 0 0 "" "" "" "" 0 0 "101 202"; then
		echo "$name failed to accept a valid existing daemon snapshot" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || {
		echo "$name attempted a duplicate daemon launch" >&2
		exit 1
	}
}
# Daemon lifecycle behavior is covered by the package-specific identity tests.
run_transmission_config_failure()
{
	phase=$1
	generator_status=$2
	sed_status=$3
	mv_status=$4
	generator_empty=$5
	generator_no_umask=${6:-0}
	failure_root="$TMP_DIR/transmission-$phase"
	prepare_transmission_root "$failure_root"
	config_dir="$failure_root/config"
	mkdir -p "$config_dir" "$failure_root/incomplete" "$failure_root/watch" "$TMP_DIR/Downloads"
	render_transmission_launcher "$TMP_DIR/transmission-$phase.sh" "$failure_root"
	marker="$failure_root/start-invoked"
	if run_launcher "$TMP_DIR/transmission-$phase.sh" 0 0 0 "$mv_status" "$marker" "" "$config_dir" "" "$generator_status" "$sed_status" "$generator_empty" "" "" "" "" "$generator_no_umask"; then
		echo "Transmission started despite $phase failure while publishing default settings" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || { echo "Transmission daemon launch was attempted after $phase failure" >&2; exit 1; }
	[ ! -e "$config_dir/settings.json" ] || { echo "Transmission published settings after $phase failure" >&2; exit 1; }
	for tmp_settings in "$config_dir"/settings.json.tmp.*; do
		[ ! -e "$tmp_settings" ] || { echo "Transmission left a staging file after $phase failure" >&2; exit 1; }
	done
}
run_transmission_config_success()
{
	success_root="$TMP_DIR/transmission-config-success"
	prepare_transmission_root "$success_root"
	config_dir="$success_root/config"
	mkdir -p "$config_dir" "$success_root/incomplete" "$success_root/watch" "$TMP_DIR/Downloads"
	: > "$config_dir/settings.json"
	render_transmission_launcher "$TMP_DIR/transmission-config-success.sh" "$success_root"
	marker="$success_root/start-invoked"
	if ! run_launcher "$TMP_DIR/transmission-config-success.sh" 0 9 0 0 "$marker" "" "$config_dir" ""; then
		echo "Transmission failed despite successful default settings publication" >&2
		exit 1
	fi
	[ -s "$config_dir/settings.json" ] || { echo "Transmission did not publish nonempty settings" >&2; exit 1; }
	[ "$(stat -L -c '%a' "$config_dir")" = 700 ] || {
		echo "Transmission config directory did not retain private mode 0700" >&2
		exit 1
	}
	grep -q '"umask": 0,' "$config_dir/settings.json" || { echo "Transmission did not apply the umask transform" >&2; exit 1; }
	grep -q '"umask": 18,' "$config_dir/settings.json" && { echo "Transmission published untransformed settings" >&2; exit 1; }
	[ -f "$marker" ] || { echo "Transmission did not reach daemon launch after settings publication" >&2; exit 1; }
	for tmp_settings in "$config_dir"/settings.json.tmp.*; do
		[ ! -e "$tmp_settings" ] || { echo "Transmission left a staging file after success" >&2; exit 1; }
	done
}
run_transmission_config_failure generator 9 0 0 0
run_transmission_config_failure empty-output 0 0 0 1
run_transmission_config_failure missing-umask 0 0 0 0 1
run_transmission_config_failure transform 0 9 0 0
run_transmission_config_failure publish 0 0 9 0
run_transmission_config_success
run_transmission_log_symlink_failure()
{
	failure_root="$TMP_DIR/transmission-log-symlink"
	prepare_transmission_root "$failure_root"
	storage_root="$failure_root.media/volume/transmission"
	config_dir="$storage_root/config"
	mkdir -p "$config_dir" "$storage_root/incomplete" "$storage_root/watch" "$TMP_DIR/Downloads"
	printf '%s\n' '{"umask": 0, "download-dir": "/existing"}' > "$config_dir/settings.json"
	outside_log="$TMP_DIR/outside-transmission.log"
	printf '%s\n' 'preserve-outside-log' > "$outside_log"
	ln -s "$outside_log" "$storage_root/transmission.log"
	render_transmission_launcher "$TMP_DIR/transmission-log-symlink.sh" "$failure_root"
	marker="$failure_root/start-invoked"
	if run_launcher "$TMP_DIR/transmission-log-symlink.sh" 0 0 0 0 "$marker" "" "$config_dir" ""; then
		echo "Transmission followed a symlinked log leaf" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || { echo "Transmission launched after rejecting a symlinked log" >&2; exit 1; }
	[ -L "$storage_root/transmission.log" ] || { echo "Transmission replaced the symlinked log leaf" >&2; exit 1; }
	[ "$(cat "$outside_log")" = "preserve-outside-log" ] || { echo "Transmission modified the symlink target" >&2; exit 1; }
}
run_transmission_log_symlink_failure
run_transmission_private_directory_symlink_failure()
{
	failure_root="$TMP_DIR/transmission-private-dir-symlink"
	prepare_transmission_root "$failure_root"
	storage_root="$failure_root.media/volume/transmission"
	config_dir="$storage_root/config"
	mkdir -p "$config_dir" "$storage_root/incomplete" "$storage_root/watch" "$TMP_DIR/Downloads"
	printf '%s\n' '{"umask": 0, "download-dir": "/existing"}' > "$config_dir/settings.json"
	for private_dir in resume torrents blocklists; do
		outside_dir="$TMP_DIR/outside-$private_dir"
		mkdir -p "$outside_dir"
		ln -s "$outside_dir" "$config_dir/$private_dir"
		render_transmission_launcher "$TMP_DIR/transmission-private-$private_dir.sh" "$failure_root"
		marker="$failure_root/start-$private_dir-invoked"
		if run_launcher "$TMP_DIR/transmission-private-$private_dir.sh" 0 0 0 0 "$marker" "" "$config_dir" ""; then
			echo "Transmission followed a symlinked $private_dir directory" >&2
			exit 1
		fi
		[ ! -e "$marker" ] || { echo "Transmission launched with symlinked $private_dir directory" >&2; exit 1; }
		[ -L "$config_dir/$private_dir" ] || { echo "Transmission replaced the $private_dir symlink" >&2; exit 1; }
		[ -z "$(ls -A "$outside_dir")" ] || { echo "Transmission wrote outside through $private_dir symlink" >&2; exit 1; }
		rm "$config_dir/$private_dir"
	done
}
run_transmission_private_directory_symlink_failure

run_transmission_config_tree_validation_failure()
{
	failure_root="$TMP_DIR/transmission-config-tree-symlink"
	prepare_transmission_root "$failure_root"
	storage_root="$failure_root.media/volume/transmission"
	config_dir="$storage_root/config"
	outside_dir="$TMP_DIR/transmission-config-tree-outside"
	mkdir -p "$config_dir/resume" "$config_dir/torrents" "$config_dir/blocklists" \
		"$storage_root/incomplete" "$storage_root/watch" "$outside_dir" "$TMP_DIR/Downloads"
	printf '%s\n' '{"umask": 0, "download-dir": "/existing"}' > "$config_dir/settings.json"
	printf '%s\n' 'outside-resume-sentinel' > "$outside_dir/keep"
	ln -s "$outside_dir/keep" "$config_dir/resume/hostile.resume"
	render_transmission_launcher "$TMP_DIR/transmission-config-tree-symlink.sh" "$failure_root"
	marker="$failure_root/start-invoked"
	if run_launcher "$TMP_DIR/transmission-config-tree-symlink.sh" 0 0 0 0 "$marker" "" "$config_dir" "" \
		0 0 0 "" "" "" "" 0 1 "" 0 auto 0 0 "$config_dir"; then
		echo "Transmission launched after strict config-tree validation failed" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || { echo "Transmission launched despite an unsafe nested config leaf" >&2; exit 1; }
	[ -L "$config_dir/resume/hostile.resume" ] || { echo "Transmission changed the rejected nested symlink" >&2; exit 1; }
	[ "$(cat "$outside_dir/keep")" = "outside-resume-sentinel" ] || {
		echo "Transmission modified the nested symlink target" >&2
		exit 1
	}
}
run_transmission_config_tree_validation_failure
run_transmission_settings_symlink_failure()
{
	failure_root="$TMP_DIR/transmission-settings-symlink"
	prepare_transmission_root "$failure_root"
	storage_root="$failure_root.media/volume/transmission"
	config_dir="$storage_root/config"
	mkdir -p "$config_dir" "$storage_root/incomplete" "$storage_root/watch" "$TMP_DIR/Downloads"
	outside_settings="$TMP_DIR/outside-transmission-settings.json"
	printf '%s\n' '{"umask": 0, "download-dir": "/outside"}' > "$outside_settings"
	ln -s "$outside_settings" "$config_dir/settings.json"
	render_transmission_launcher "$TMP_DIR/transmission-settings-symlink.sh" "$failure_root"
	marker="$failure_root/start-invoked"
	if run_launcher "$TMP_DIR/transmission-settings-symlink.sh" 0 0 0 0 "$marker" "" "$config_dir"; then
		echo "Transmission accepted a symlinked settings leaf" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || { echo "Transmission launched after rejecting a symlinked settings leaf" >&2; exit 1; }
	[ -L "$config_dir/settings.json" ] || { echo "Transmission replaced a symlinked settings leaf" >&2; exit 1; }
	[ "$(cat "$outside_settings")" = '{"umask": 0, "download-dir": "/outside"}' ] || {
		echo "Transmission modified the settings symlink target" >&2
		exit 1
	}
}
run_transmission_settings_hardlink_failure()
{
	failure_root="$TMP_DIR/transmission-settings-hardlink"
	prepare_transmission_root "$failure_root"
	storage_root="$failure_root.media/volume/transmission"
	config_dir="$storage_root/config"
	mkdir -p "$config_dir" "$storage_root/incomplete" "$storage_root/watch" "$TMP_DIR/Downloads"
	outside_settings="$TMP_DIR/outside-transmission-hardlink.json"
	printf '%s\n' '{"umask": 0, "download-dir": "/outside-hardlink"}' > "$outside_settings"
	ln "$outside_settings" "$config_dir/settings.json"
	render_transmission_launcher "$TMP_DIR/transmission-settings-hardlink.sh" "$failure_root"
	marker="$failure_root/start-invoked"
	if run_launcher "$TMP_DIR/transmission-settings-hardlink.sh" 0 0 0 0 "$marker" "" "$config_dir"; then
		echo "Transmission accepted a hard-linked settings leaf" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || { echo "Transmission launched after rejecting a hard-linked settings leaf" >&2; exit 1; }
	[ "$(stat -c '%h' "$outside_settings")" -eq 2 ] || {
		echo "Transmission replaced the hard-linked settings inode" >&2
		exit 1
	}
	[ "$(cat "$outside_settings")" = '{"umask": 0, "download-dir": "/outside-hardlink"}' ] || {
		echo "Transmission modified the hard-linked settings target" >&2
		exit 1
	}
}
run_transmission_config_lock_failure()
{
	failure_root="$TMP_DIR/transmission-config-lock-failure"
	prepare_transmission_root "$failure_root"
	storage_root="$failure_root.media/volume/transmission"
	config_dir="$storage_root/config"
	mkdir -p "$config_dir" "$storage_root/incomplete" "$storage_root/watch" "$TMP_DIR/Downloads"
	printf '%s\\n' '{"umask": 0}' > "$config_dir/settings.json"
	render_transmission_launcher "$TMP_DIR/transmission-config-lock-failure.sh" "$failure_root"
	marker="$failure_root/start-invoked"
	if run_launcher "$TMP_DIR/transmission-config-lock-failure.sh" 0 0 0 0 "$marker" "" "" "" 0 0 0 "" "$config_dir"; then
		echo "Transmission continued after config directory chmod failed" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || { echo "Transmission launched with an unlocked config directory" >&2; exit 1; }
}
run_transmission_settings_symlink_failure
run_transmission_settings_hardlink_failure
run_transmission_config_lock_failure
run_transmission_staging_collision()
{
	collision_root="$TMP_DIR/transmission-stage-collision"
	prepare_transmission_root "$collision_root"
	config_dir="$collision_root/config"
	mkdir -p "$config_dir" "$collision_root/incomplete" "$collision_root/watch" "$TMP_DIR/Downloads"
	collision_file="$config_dir/settings.json.tmp.collision-test"
	printf '%s\n' 'preserve-existing-stage' > "$collision_file"
	render_transmission_launcher "$TMP_DIR/transmission-stage-collision.sh" "$collision_root"
	sed -i -e 's|tmp\.\$\$|tmp.collision-test|' "$TMP_DIR/transmission-stage-collision.sh"
	marker="$collision_root/start-invoked"
	if run_launcher "$TMP_DIR/transmission-stage-collision.sh" 0 0 0 0 "$marker" "" "$config_dir" ""; then
		echo "Transmission started despite a pre-existing settings staging collision" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || { echo "Transmission launched after a staging collision" >&2; exit 1; }
	[ ! -e "$config_dir/settings.json" ] || { echo "Transmission published settings after a staging collision" >&2; exit 1; }
	[ -f "$collision_file" ] || { echo "Transmission deleted a pre-existing staging file" >&2; exit 1; }
	[ "$(cat "$collision_file")" = "preserve-existing-stage" ] || { echo "Transmission modified a pre-existing staging file" >&2; exit 1; }
}
run_transmission_staging_collision

run_transmission_setup_failure()
{
	phase=$1
	mode=$2
	fail_path=$3
	inherited_tmp=${4:-}
	setup_root="$TMP_DIR/transmission-setup-$phase"
	link_root="$setup_root/mount"
	prepare_transmission_root "$link_root"
	if [ -n "$inherited_tmp" ]; then printf "preserve-me\n" > "$inherited_tmp"; fi
	mkdir_fail_path=""
	chmod_fail_path=""
	chown_fail_path=""
	case "$mode" in
		mkdir) mkdir_fail_path="$fail_path" ;;
		chmod) chmod_fail_path="$fail_path" ;;
		chown) chown_fail_path="$fail_path" ;;
		*) echo "Unknown setup failure mode: $mode" >&2; exit 1 ;;
	esac
	render_transmission_launcher "$TMP_DIR/transmission-setup-$phase.sh" "$link_root"
	marker="$link_root/start-invoked"
	if run_launcher "$TMP_DIR/transmission-setup-$phase.sh" 0 0 0 0 "$marker" "" "" "" 0 0 0 "$mkdir_fail_path" "$chmod_fail_path" "$chown_fail_path" "$inherited_tmp"; then
		echo "Transmission started despite $phase setup failure" >&2
		exit 1
	fi
	[ ! -e "$marker" ] || { echo "Transmission daemon launch was attempted after $phase setup failure" >&2; exit 1; }
	if [ -n "$inherited_tmp" ]; then
		[ -s "$inherited_tmp" ] || { echo "Transmission removed an inherited CONFIG_TMP path during $phase failure" >&2; exit 1; }
	fi
	for tmp_settings in "$link_root/config"/settings.json.tmp.*; do
		[ ! -e "$tmp_settings" ] || { echo "Transmission left a staging file after $phase setup failure" >&2; exit 1; }
	done
}
run_transmission_setup_failure mkdir-config mkdir "$TMP_DIR/transmission-setup-mkdir-config/mount/config"
run_transmission_setup_failure inherited-config-tmp mkdir "$TMP_DIR/transmission-setup-inherited-config-tmp/mount/config" "$TMP_DIR/transmission-inherited-config-tmp"
run_transmission_setup_failure mkdir-downloads mkdir "$TMP_DIR/transmission-setup-mkdir-downloads/mount/downloads"
run_transmission_setup_failure mkdir-incomplete mkdir "$TMP_DIR/transmission-setup-mkdir-incomplete/mount/incomplete"
run_transmission_setup_failure mkdir-watch mkdir "$TMP_DIR/transmission-setup-mkdir-watch/mount/watch"
run_transmission_setup_failure chmod-watch chmod "$TMP_DIR/transmission-setup-chmod-watch/mount/watch"
run_transmission_setup_failure chmod-root chmod "$TMP_DIR/transmission-setup-chmod-root/mount"
run_transmission_setup_failure chown-config chown "$TMP_DIR/transmission-setup-chown-config/mount/config"
run_transmission_setup_failure chown-incomplete chown "$TMP_DIR/transmission-setup-chown-incomplete/mount/incomplete"
run_transmission_setup_failure chmod-downloads chmod "$TMP_DIR/transmission-setup-chmod-downloads/mount/downloads"
# Exercise both production stop functions against deterministic PID state.
STOP_STUB_DIR="$TMP_DIR/stop-bin"
mkdir -p "$STOP_STUB_DIR"
cat > "$STOP_STUB_DIR/pidof" <<'EOF'
#!/bin/sh
if [ "${STORAGE_TEST_STOP_PIDOF_EMPTY_SUCCESS:-0}" -eq 1 ]; then
	exit 0
fi
case "${STORAGE_TEST_STOP_PIDOF_STATUS:-0}" in
	0) ;;
	1) exit 1 ;;
	*) exit "$STORAGE_TEST_STOP_PIDOF_STATUS" ;;
esac
[ -s "$STORAGE_TEST_STOP_STATE" ] || exit 1
if { [ -e "$STORAGE_TEST_STOP_KILLALL_LOG" ] ||
     [ -e "${STORAGE_TEST_STOP_TERM_LOG:-/nonexistent}" ]; } &&
   [ -n "${STORAGE_TEST_STOP_POST_PIDOF_STATUS:-}" ]; then
	[ -z "${STORAGE_TEST_STOP_POST_PIDOF_OUTPUT:-}" ] ||
		printf '%s\n' "$STORAGE_TEST_STOP_POST_PIDOF_OUTPUT"
	exit "$STORAGE_TEST_STOP_POST_PIDOF_STATUS"
fi
# Match pidof's whitespace-separated output, not the test file's line records.
tr '\012' ' ' < "$STORAGE_TEST_STOP_STATE"
EOF
cat > "$STOP_STUB_DIR/killall" <<'EOF'
#!/bin/sh
[ -z "${STORAGE_TEST_STOP_KILLALL_LOG:-}" ] || printf '%s\n' "$*" >> "$STORAGE_TEST_STOP_KILLALL_LOG"
if [ "${STORAGE_TEST_STOP_KILLALL_CLEAR:-0}" -eq 1 ]; then
	: > "$STORAGE_TEST_STOP_STATE"
fi
exit "${STORAGE_TEST_STOP_KILLALL_STATUS:-0}"
EOF
cat > "$STOP_STUB_DIR/sleep" <<'EOF'
#!/bin/sh
exit 0
EOF
chmod 755 "$STOP_STUB_DIR/"*

create_stop_runner()
{
	source_file=$1
	output_file=$2
	{
		cat <<'EOF'
#!/bin/sh
SVC_NAME="${STORAGE_TEST_STOP_SERVICE_NAME:-StorageTest}"
kill()
{
	[ "$#" -eq 2 ] || return 64
	case "$1" in
		-TERM)
			printf '%s\n' "$2" >> "$STORAGE_TEST_STOP_TERM_LOG"
			[ "${STORAGE_TEST_STOP_KILLALL_CLEAR:-0}" -eq 1 ] || return 0
			;;
		-9)
			printf '%s\n' "$2" >> "$STORAGE_TEST_SIGNAL_LOG"
			[ "${STORAGE_TEST_KILL_STATUS:-0}" -eq 0 ] || return "$STORAGE_TEST_KILL_STATUS"
			;;
		*) return 64 ;;
	esac
	/bin/grep -vxF "$2" "$STORAGE_TEST_STOP_STATE" > "$STORAGE_TEST_STOP_STATE.tmp" || :
	/bin/mv "$STORAGE_TEST_STOP_STATE.tmp" "$STORAGE_TEST_STOP_STATE"
	return 0
}
EOF
		sed -n '/^func_stop()/,/^func_reload()/p' "$source_file" | sed '$d'
		printf '%s\n' 'func_stop'
	} > "$output_file"
	chmod 755 "$output_file"
}

run_stop_runner()
{
	runner_file=$1
	service_name=$2
	state_file=$3
	signal_log=$4
	kill_status=$5
	killall_clear=$6
	pidof_status=$7
	killall_status=$8
	pidof_empty_success=${9:-0}
	pidof_post_status=${10:-}
	pidof_post_output=${11:-}
	rm -f "$signal_log.term"
	if [ -n "${BUSYBOX_BIN:-}" ]; then
		PATH="$STOP_STUB_DIR:$STUB_DIR:$PATH" \
			STORAGE_TEST_STOP_SERVICE_NAME="$service_name" \
			STORAGE_TEST_STOP_STATE="$state_file" \
			STORAGE_TEST_SIGNAL_LOG="$signal_log" \
			STORAGE_TEST_STOP_TERM_LOG="$signal_log.term" \
			STORAGE_TEST_KILL_STATUS="$kill_status" \
			STORAGE_TEST_STOP_KILLALL_CLEAR="$killall_clear" \
			STORAGE_TEST_STOP_PIDOF_STATUS="$pidof_status" \
			STORAGE_TEST_STOP_KILLALL_STATUS="$killall_status" \
			STORAGE_TEST_STOP_KILLALL_LOG="$TMP_DIR/$service_name-killall.log" \
			STORAGE_TEST_STOP_PIDOF_EMPTY_SUCCESS="$pidof_empty_success" \
			STORAGE_TEST_STOP_POST_PIDOF_STATUS="$pidof_post_status" \
			STORAGE_TEST_STOP_POST_PIDOF_OUTPUT="$pidof_post_output" \
			"$BUSYBOX_BIN" ash "$runner_file" >/dev/null 2>&1
	else
		PATH="$STOP_STUB_DIR:$STUB_DIR:$PATH" \
			STORAGE_TEST_STOP_SERVICE_NAME="$service_name" \
			STORAGE_TEST_STOP_STATE="$state_file" \
			STORAGE_TEST_SIGNAL_LOG="$signal_log" \
			STORAGE_TEST_STOP_TERM_LOG="$signal_log.term" \
			STORAGE_TEST_KILL_STATUS="$kill_status" \
			STORAGE_TEST_STOP_KILLALL_CLEAR="$killall_clear" \
			STORAGE_TEST_STOP_PIDOF_STATUS="$pidof_status" \
			STORAGE_TEST_STOP_KILLALL_STATUS="$killall_status" \
			STORAGE_TEST_STOP_KILLALL_LOG="$TMP_DIR/$service_name-killall.log" \
			STORAGE_TEST_STOP_PIDOF_EMPTY_SUCCESS="$pidof_empty_success" \
			STORAGE_TEST_STOP_POST_PIDOF_STATUS="$pidof_post_status" \
			STORAGE_TEST_STOP_POST_PIDOF_OUTPUT="$pidof_post_output" \
			"$runner_file" >/dev/null 2>&1
	fi
}

check_stop_contracts()
{
	stop_prefix=$1
	stop_service=$2
	stop_source=$3
	stop_runner="$TMP_DIR/$stop_prefix-stop-runner.sh"
	create_stop_runner "$stop_source" "$stop_runner"

	# No daemon is a successful no-op and must not invoke killall.
	stop_state="$TMP_DIR/$stop_prefix-stop-absent-pids"
	stop_signals="$TMP_DIR/$stop_prefix-stop-absent-signals"
	stop_killall="$TMP_DIR/$stop_service-killall.log"
	: > "$stop_state"
	: > "$stop_signals"
	rm -f "$stop_killall"
	if ! run_stop_runner "$stop_runner" "$stop_service" "$stop_state" "$stop_signals" 0 0 1 0; then
		echo "$stop_service stop failed when pidof confirmed no daemon" >&2
		exit 1
	fi
	[ ! -e "$stop_killall" ] || { echo "$stop_service invoked killall with no daemon" >&2; exit 1; }
	[ ! -s "$stop_signals.term" ] || { echo "$stop_service sent SIGTERM with no daemon" >&2; exit 1; }

	# Graceful exit: validated per-PID SIGTERM or the existing Aria killall clears the snapshot.
	stop_state="$TMP_DIR/$stop_prefix-stop-graceful-pids"
	stop_signals="$TMP_DIR/$stop_prefix-stop-graceful-signals"
	printf '%s\n' 101 202 > "$stop_state"
	: > "$stop_signals"
	rm -f "$stop_killall"
	if ! run_stop_runner "$stop_runner" "$stop_service" "$stop_state" "$stop_signals" 0 1 0 0; then
		echo "$stop_service graceful stop failed" >&2
		exit 1
	fi
	[ ! -s "$stop_state" ] || { echo "$stop_service graceful stop left daemon PIDs" >&2; exit 1; }
	[ ! -s "$stop_signals" ] || { echo "$stop_service graceful stop sent an unnecessary SIGKILL" >&2; exit 1; }
	case "$stop_service" in
		Transmission)
			[ ! -e "$stop_killall" ] || {
				echo "$stop_service used process-name-wide killall after PID validation" >&2
				exit 1
			}
			[ "$(wc -l < "$stop_signals.term")" -eq 2 ] || {
				echo "$stop_service graceful stop did not signal both validated PIDs" >&2
				exit 1
			}
			[ "$(sed -n '1p' "$stop_signals.term")" = 101 ] &&
			[ "$(sed -n '2p' "$stop_signals.term")" = 202 ] || {
				echo "$stop_service graceful SIGTERM snapshot order changed" >&2
				exit 1
			}
			;;
		Aria2)
			[ ! -s "$stop_signals.term" ] || {
				echo "$stop_service unexpectedly used Transmission's SIGTERM path" >&2
				exit 1
			}
			;;
	esac

	# Forced stop sends one signal per PID; killall status is non-authoritative.
	stop_state="$TMP_DIR/$stop_prefix-stop-forced-pids"
	stop_signals="$TMP_DIR/$stop_prefix-stop-forced-signals"
	printf '%s\n' 303 404 > "$stop_state"
	: > "$stop_signals"
	if ! run_stop_runner "$stop_runner" "$stop_service" "$stop_state" "$stop_signals" 0 0 0 7; then
		echo "$stop_service forced stop failed after successful per-PID SIGKILL" >&2
		exit 1
	fi
	[ ! -s "$stop_state" ] || { echo "$stop_service forced stop left daemon PIDs" >&2; exit 1; }
	[ "$(wc -l < "$stop_signals")" -eq 2 ] || { echo "$stop_service did not signal each PID separately" >&2; exit 1; }
	[ "$(sed -n '1p' "$stop_signals")" = 303 ] && [ "$(sed -n '2p' "$stop_signals")" = 404 ] || {
		echo "$stop_service SIGKILL PID list was not processed individually" >&2
		exit 1
	}

	# Failed SIGKILL must not be reported as a successful stop.
	stop_state="$TMP_DIR/$stop_prefix-stop-failed-kill-pids"
	stop_signals="$TMP_DIR/$stop_prefix-stop-failed-kill-signals"
	printf '%s\n' 505 606 > "$stop_state"
	: > "$stop_signals"
	if run_stop_runner "$stop_runner" "$stop_service" "$stop_state" "$stop_signals" 9 0 0 0; then
		echo "$stop_service reported success while daemon PIDs survived SIGKILL failure" >&2
		exit 1
	fi
	[ -s "$stop_state" ] || { echo "$stop_service failed-kill fixture unexpectedly removed daemon PIDs" >&2; exit 1; }
	[ "$(wc -l < "$stop_signals")" -eq 2 ] || { echo "$stop_service did not attempt SIGKILL for every remaining PID" >&2; exit 1; }

	# Revalidate a fresh pidof snapshot after the graceful signal before
	# authorizing per-PID SIGKILL escalation.
	stop_state="$TMP_DIR/$stop_prefix-stop-post-invalid-pids"
	stop_signals="$TMP_DIR/$stop_prefix-stop-post-invalid-signals"
	printf '%s\n' 707 > "$stop_state"
	: > "$stop_signals"
	rm -f "$stop_killall"
	if run_stop_runner "$stop_runner" "$stop_service" "$stop_state" "$stop_signals" 0 0 0 0 0 0 0707; then
		echo "$stop_service accepted a leading-zero PID in the refreshed stop snapshot" >&2
		exit 1
	fi
	[ ! -s "$stop_signals" ] || { echo "$stop_service sent SIGKILL for an invalid refreshed snapshot" >&2; exit 1; }

	# Reject malformed and unsafe PID lists before sending any signal.
	for invalid_pids in "505 invalid" "0" "1" "0123" "   "; do
		stop_state="$TMP_DIR/$stop_prefix-stop-invalid-pids"
		stop_signals="$TMP_DIR/$stop_prefix-stop-invalid-signals"
		printf '%s\n' "$invalid_pids" > "$stop_state"
		: > "$stop_signals"
		rm -f "$stop_killall"
		if run_stop_runner "$stop_runner" "$stop_service" "$stop_state" "$stop_signals" 0 0 0 0; then
			echo "$stop_service accepted unsafe pidof output: $invalid_pids" >&2
			exit 1
		fi
		[ ! -s "$stop_signals" ] || { echo "$stop_service signaled an unsafe PID list" >&2; exit 1; }
		[ ! -e "$stop_killall" ] || { echo "$stop_service invoked killall with an invalid PID snapshot" >&2; exit 1; }
	done

	# A pidof error or a successful-but-empty response is UNKNOWN, not absent.
	stop_state="$TMP_DIR/$stop_prefix-stop-unknown-pids"
	stop_signals="$TMP_DIR/$stop_prefix-stop-unknown-signals"
	: > "$stop_state"
	: > "$stop_signals"
	rm -f "$stop_killall"
	if run_stop_runner "$stop_runner" "$stop_service" "$stop_state" "$stop_signals" 0 0 2 0; then
		echo "$stop_service treated pidof error as daemon absence" >&2
		exit 1
	fi
	[ ! -e "$stop_killall" ] || { echo "$stop_service invoked killall after pidof error" >&2; exit 1; }
	if run_stop_runner "$stop_runner" "$stop_service" "$stop_state" "$stop_signals" 0 0 0 0 1; then
		echo "$stop_service accepted an empty successful pidof response" >&2
		exit 1
	fi
	[ ! -e "$stop_killall" ] || { echo "$stop_service invoked killall after inconsistent pidof output" >&2; exit 1; }

	# Restart must not start after stop fails.
	restart_block=$(sed -n '/^restart)/,/^;;/p' "$stop_source")
	case "$restart_block" in
		*"func_stop || exit 1"*) ;;
		*) echo "$stop_service restart is not gated on successful stop" >&2; exit 1 ;;
	esac
}

# Transmission's PID/start-time stop and reload contracts are covered by
# transmission/tests/stop_pid_snapshot.sh and reload_status.sh.
# Aria2 stop/reload are covered by aria2/tests/aria2_process_identity.sh.

run_aria_config_failure()
{
	phase=$1
	cat_status=$2
	mv_status=$3
	hexdump_status=${4:-0}
	failure_root="$TMP_DIR/aria-$phase"
	mkdir -p "$failure_root/config" "$TMP_DIR/Downloads"
	: > "$failure_root/config/incomplete.lst"
	sed -e "s|SVC_PATH=\"/usr/bin/aria2c\"|SVC_PATH=\"$STUB_DIR/aria2c\"|" \
	    -e "s|DIR_LINK=\"/mnt/aria\"|DIR_LINK=\"$failure_root\"|" \
	    "$ARIA_START_STATUS_SRC" > "$TMP_DIR/aria-$phase.sh"
	marker="$failure_root/start-invoked"
	if run_launcher "$TMP_DIR/aria-$phase.sh" 0 0 "$cat_status" "$mv_status" "$marker" "" "" "" 0 0 0 "" "" "" "" 0 1 "" 0 auto "$hexdump_status"; then
		echo "Aria started despite $phase failure while publishing default config" >&2
		exit 1
	fi
	[ ! -f "$marker" ] || {
		echo "Aria daemon launch was attempted after $phase failure" >&2
		exit 1
	}
	[ ! -f "$failure_root/config/aria2.conf" ] || {
		echo "Aria published a config after $phase failure" >&2
		exit 1
	}
	case "$phase" in
		rpc-secret-generation) ;;
		*)
			grep -F 'storage_tree_permissions fd=9 owner=- mode=777 path=' "$LAST_LAUNCH_STATE_DIR/trace.log" >/dev/null ||
				{ echo "Aria did not set default downloads mode through fd 9 before $phase failure" >&2; exit 1; }
			;;
	esac
	for tmp_config in "$failure_root"/config/aria2.conf.tmp.*; do
		[ ! -e "$tmp_config" ] || {
			echo "Aria left a temporary config after $phase failure" >&2
			exit 1
		}
	done
	for storage_tmp in "$failure_root"/config/.storage-file-*.tmp; do
		[ ! -e "$storage_tmp" ] || {
			echo "Aria left a descriptor-relative storage staging file after $phase failure" >&2
			exit 1
		}
	done
}
run_aria_config_failure "config-write" 9 0
run_aria_config_failure "config-rename" 0 9
run_aria_config_failure "rpc-secret-generation" 0 0 9
assert_aria_rpc_secret()
{
	config_file=$1
	secret_file=$2
	actual_secret=$(sed -n 's/^rpc-secret=//p' "$config_file")
	case "$actual_secret" in
		''|*[!0123456789abcdef]*) echo "Aria RPC token is not lowercase hexadecimal" >&2; exit 1 ;;
	esac
	[ "${#actual_secret}" -eq 32 ] || { echo "Aria RPC token is not 128 bits" >&2; exit 1; }
	[ "$(wc -c < "$secret_file")" -eq 33 ] || { echo "Aria RPC token file length is invalid" >&2; exit 1; }
	[ "$(wc -l < "$secret_file")" -eq 1 ] || { echo "Aria RPC token file must contain exactly one line" >&2; exit 1; }
	[ "$(cat "$secret_file")" = "$actual_secret" ] || { echo "Aria config and persistent token differ" >&2; exit 1; }
	[ "$(stat -c '%a' "$secret_file")" = 600 ] || { echo "Persistent Aria RPC token is not mode 0600" >&2; exit 1; }
	[ "$(stat -c '%a' "$config_file")" = 600 ] || { echo "Aria RPC config is not mode 0600" >&2; exit 1; }
}
run_aria_config_migration()
{
	migration_root="$TMP_DIR/aria-legacy-rpc"
	migration_config_dir="$migration_root/config"
	mkdir -p "$migration_config_dir" "$migration_root/downloads" "$TMP_DIR/Downloads"
	: > "$migration_config_dir/incomplete.lst"
	printf '%s\n' 'rpc-listen-all=true' 'rpc-allow-origin-all=true' > "$migration_config_dir/aria2.conf"
	chmod 644 "$migration_config_dir/aria2.conf"
	sed -e "s|SVC_PATH=\"/usr/bin/aria2c\"|SVC_PATH=\"$STUB_DIR/aria2c\"|" \
	    -e "s|DIR_LINK=\"/mnt/aria\"|DIR_LINK=\"$migration_root\"|" \
	    "$ARIA_START_STATUS_SRC" > "$TMP_DIR/aria-legacy-rpc.sh"
	marker="$migration_root/start-invoked"
	if ! run_launcher "$TMP_DIR/aria-legacy-rpc.sh" 0 0 0 0 "$marker"; then
		echo "Aria failed to migrate an existing unauthenticated all-interface RPC config" >&2
		cat "$LAST_LAUNCH_OUTPUT" >&2 || :
		exit 1
	fi
	grep -qx 'rpc-listen-all=true' "$migration_config_dir/aria2.conf" || {
		echo "Aria legacy RPC migration changed listener compatibility" >&2
		exit 1
	}
	assert_aria_rpc_secret "$migration_config_dir/aria2.conf" "$migration_config_dir/aria2.rpc-secret"
	[ "$(stat -c '%a' "$migration_config_dir/aria2.conf")" = 600 ] || {
		echo "Migrated Aria RPC config is not mode 0600" >&2
		exit 1
	}
	for tmp_secret in "$migration_config_dir"/aria2.rpc-secret.tmp.*; do
		[ ! -e "$tmp_secret" ] || { echo "Aria left an RPC token staging file" >&2; exit 1; }
	done
	for tmp_config in "$migration_config_dir"/aria2.conf.rpc-auth.tmp.*; do
		[ ! -e "$tmp_config" ] || {
			echo "Aria left a migrated RPC staging file" >&2
			exit 1
		}
	done
	for storage_tmp in "$migration_config_dir"/.storage-file-*.tmp; do
		[ ! -e "$storage_tmp" ] || {
			echo "Aria left a descriptor-relative RPC staging file" >&2
			exit 1
		}
	done
}
run_aria_custom_log_mode()
{
	custom_root="$TMP_DIR/aria-custom-log"
	custom_config="$custom_root/config/aria2.conf"
	mkdir -p "$custom_root/config" "$custom_root/Downloads" "$TMP_DIR/Downloads"
	: > "$custom_root/config/incomplete.lst"
	printf '%s\n' 'rpc-listen-all=true' 'rpc-secret=custom-token' 'log=/var/log/aria-custom.log' > "$custom_config"
	chmod 600 "$custom_config"
sed -e "s|SVC_PATH=\"/usr/bin/aria2c\"|SVC_PATH=\"$STUB_DIR/aria2c\"|" \
	    -e "s|DIR_LINK=\"/mnt/aria\"|DIR_LINK=\"$custom_root\"|" \
	    "$ARIA_START_STATUS_SRC" > "$TMP_DIR/aria-custom-log.sh"
	marker="$custom_root/start-invoked"
	if ! run_launcher "$TMP_DIR/aria-custom-log.sh" 0 0 0 0 "$marker"; then
		echo "Aria failed to preserve a custom log setting in unprivileged mode" >&2
		cat "$LAST_LAUNCH_OUTPUT" >&2 || :
		exit 1
	fi
	grep -F 'storage-file-exec log=- owner=nobody' "$LAST_LAUNCH_STATE_DIR/trace.log" >/dev/null || {
		echo "Aria custom log did not disable the helper's aria2.log descriptor or select nobody ownership" >&2
		exit 1
	}
	grep -F 'start-stop-daemon:' "$LAST_LAUNCH_STATE_DIR/trace.log" | grep -F -- '-c nobody' >/dev/null || {
		echo "Aria custom log unprivileged mode did not retain nobody execution" >&2
		exit 1
	}
	if grep -F -- '--log=/proc/self/fd/5' "$LAST_LAUNCH_STATE_DIR/trace.log" >/dev/null; then
		echo "Aria overwrote a custom log path with the storage log descriptor" >&2
		exit 1
	fi
	grep -F 'log=/var/log/aria-custom.log' "$custom_config" >/dev/null || {
		echo "Aria modified the user's custom log setting" >&2
		exit 1
	}

	root_custom="$TMP_DIR/aria-custom-log-root"
	root_config="$root_custom/config/aria2.conf"
	mkdir -p "$root_custom/config" "$root_custom/Downloads"
	: > "$root_custom/config/incomplete.lst"
	printf '%s\n' 'rpc-listen-all=true' 'rpc-secret=root-token' 'log=/var/log/aria-root.log' > "$root_config"
	chmod 600 "$root_config"
sed -e "s|SVC_PATH=\"/usr/bin/aria2c\"|SVC_PATH=\"$STUB_DIR/aria2c\"|" \
	    -e "s|DIR_LINK=\"/mnt/aria\"|DIR_LINK=\"$root_custom\"|" \
	    "$ARIA_START_STATUS_SRC" > "$TMP_DIR/aria-custom-log-root.sh"
	marker="$root_custom/start-invoked"
	if ! run_launcher "$TMP_DIR/aria-custom-log-root.sh" 0 0 0 0 "$marker" "" "" "" 0 0 0 "" "" "" "" 0 1 "" 0 auto 0 1; then
		echo "Aria failed to start in HTTPS/root mode with a custom log" >&2
		cat "$LAST_LAUNCH_OUTPUT" >&2 || :
		exit 1
	fi
	grep -F 'storage-file-exec log=- owner=current' "$LAST_LAUNCH_STATE_DIR/trace.log" >/dev/null || {
		echo "Aria HTTPS/root mode did not preserve current file ownership" >&2
		exit 1
	}
	if grep -F -- '-c nobody' "$LAST_LAUNCH_STATE_DIR/trace.log" >/dev/null; then
		echo "Aria HTTPS/root mode unexpectedly dropped to nobody" >&2
		exit 1
	fi
	if grep -F -- '--log=/proc/self/fd/5' "$LAST_LAUNCH_STATE_DIR/trace.log" >/dev/null; then
		echo "Aria HTTPS/root mode overwrote the custom log setting" >&2
		exit 1
	fi
}

run_aria_config_concurrency()
{
	concurrency_root="$TMP_DIR/aria-concurrency"
	config_dir="$concurrency_root/config"
	barrier="$concurrency_root/barrier"
	mkdir -p "$config_dir" "$concurrency_root/Downloads" "$barrier"
	: > "$config_dir/incomplete.lst"
	sed -e "s|SVC_PATH=\"/usr/bin/aria2c\"|SVC_PATH=\"$STUB_DIR/aria2c\"|" \
	    -e "s|DIR_LINK=\"/mnt/aria\"|DIR_LINK=\"$concurrency_root\"|" \
	    "$ARIA_START_STATUS_SRC" > "$TMP_DIR/aria-concurrency.sh"
	marker="$concurrency_root/start-invoked"
	temp_count="$concurrency_root/temp-counts"
	: > "$temp_count"
	run_launcher "$TMP_DIR/aria-concurrency.sh" 0 0 0 0 "$marker" "$barrier" "$config_dir" "$temp_count" &
	first_pid=$!
	run_launcher "$TMP_DIR/aria-concurrency.sh" 0 0 0 0 "$marker" "$barrier" "$config_dir" "$temp_count" &
	second_pid=$!
	if ! wait "$first_pid"; then
		echo "First concurrent Aria start failed" >&2
		exit 1
	fi
	if ! wait "$second_pid"; then
		echo "Second concurrent Aria start failed" >&2
		exit 1
	fi
	[ "$(wc -l < "$temp_count")" -eq 2 ] || {
		echo "Concurrent Aria starts did not both observe staged configs" >&2
		exit 1
	}
	while IFS= read -r staged_count; do
		[ "$staged_count" -eq 2 ] || {
			echo "Concurrent Aria starts reused a staging filename" >&2
			exit 1
		}
	done < "$temp_count"
	[ "$(wc -l < "$marker")" -eq 2 ] || {
		echo "Both Aria starts did not reach the daemon launch" >&2
		exit 1
	}
	[ -f "$config_dir/aria2.conf" ] || {
		echo "Concurrent Aria starts did not publish a config" >&2
		exit 1
	}
	assert_aria_rpc_secret "$config_dir/aria2.conf" "$config_dir/aria2.rpc-secret"
	[ "$(stat -c '%a' "$config_dir/aria2.conf")" = 600 ] || { echo "Generated RPC config mode is not 0600" >&2; exit 1; }
	for tmp_config in "$config_dir"/aria2.conf.tmp.*; do
		[ ! -e "$tmp_config" ] || {
			echo "Concurrent Aria start left a temporary config" >&2
			exit 1
		}
	done
	for storage_tmp in "$config_dir"/.storage-file-*.tmp; do
		[ ! -e "$storage_tmp" ] || {
			echo "Concurrent Aria start left a descriptor-relative staging file" >&2
			exit 1
		}
	done
}
run_aria_config_migration
run_aria_custom_log_mode
run_aria_config_concurrency
echo "Transmission and Aria startup exit-status regression: PASS"
