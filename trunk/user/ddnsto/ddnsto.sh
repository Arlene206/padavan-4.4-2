#!/bin/sh

DDNSTO_BIN="/usr/bin/ddnsto"
DDNSTO_PROCESS_LIFECYCLE_LIB="/usr/lib/process_lifecycle.sh"
DDNSTO_PROC_ROOT="/proc"
DDNSTO_LOCK_WAIT_SECONDS=10
DDNSTO_START_WAIT_ATTEMPTS=5
DDNSTO_START_CONFIG_READY=0

ddnsto_clear_start_config() {
	ddnsto_enable_value=
	ddnsto_start_id=
	DDNSTO_START_CONFIG_READY=0
}

ddnsto_decode_snapshot_field() {
	ddnsto_snapshot_value=
	case "$1" in
		-) return 0 ;;
		''|*[!A-Za-z0-9+/=]*)
			return 22
			;;
	esac
	ddnsto_snapshot_value="$(printf '%s' "$1" | base64 -d 2>/dev/null)" || {
		logger -t "DDNSTO" "DDNSTO启动配置快照包含无效Base64字段"
		return 22
	}
	return 0
}

# Capture the enable selector and launch identity under one NVRAM read
# transaction. A stale selector/identity pair must never authorize a launch.
ddnsto_prepare_start_config() {
	ddnsto_clear_start_config
	if ddnsto_start_snapshot=$(nvram get_snapshot_checked -- ddnsto_enable ddnsto_id); then
		:
	else
		ddnsto_start_snapshot_status=$?
		logger -t "DDNSTO" "无法读取DDNSTO启动配置快照(status=$ddnsto_start_snapshot_status)，取消启动"
		return "$ddnsto_start_snapshot_status"
	fi

	case "$ddnsto_start_snapshot" in
		''|:*|*:|*::*|*[!A-Za-z0-9+/=:-]*)
			logger -t "DDNSTO" "DDNSTO启动配置快照格式无效，取消启动"
			return 22
			;;
	esac

	ddnsto_saved_ifs=$IFS
	IFS=:
	set -- $ddnsto_start_snapshot
	IFS=$ddnsto_saved_ifs
	if [ "$#" -ne 2 ]; then
		logger -t "DDNSTO" "DDNSTO启动配置快照必须包含两个字段"
		return 22
	fi

	if ! ddnsto_decode_snapshot_field "$1"; then
		ddnsto_clear_start_config
		return 22
	fi
	ddnsto_enable_value="$ddnsto_snapshot_value"
	case "$ddnsto_enable_value" in
		''|0|1) ;;
		*)
			logger -t "DDNSTO" "DDNSTO启用选择值无效，拒绝更改进程状态"
			ddnsto_clear_start_config
			return 22
			;;
	esac

	# Preserve the historical disabled no-op; no executable or identity is
	# needed unless the captured selector explicitly enables this service.
	[ "$ddnsto_enable_value" = "1" ] || return 0

	if [ ! -x "$DDNSTO_BIN" ]; then
		logger -t "DDNSTO" "DDNSTO可执行文件缺失或不可执行，取消启动"
		ddnsto_clear_start_config
		return 1
	fi
	if ! ddnsto_decode_snapshot_field "$2"; then
		ddnsto_clear_start_config
		return 22
	fi
	ddnsto_start_id="$ddnsto_snapshot_value"
	if [ -z "$ddnsto_start_id" ]; then
		logger -t "DDNSTO" "DDNSTO身份标识为空，取消启动"
		ddnsto_clear_start_config
		return 1
	fi

	DDNSTO_START_CONFIG_READY=1
	return 0
}

# The prepared identity is consumed once. The caller decides when any old
# process may be stopped; this routine performs only the replacement launch.
ddnsto_launch_prepared() {
	if [ "$DDNSTO_START_CONFIG_READY" != 1 ]; then
		logger -t "DDNSTO" "DDNSTO启动缺少完整的预检配置，拒绝启动"
		return 22
	fi
	# The daemon must not inherit the short-lived lifecycle lock descriptor.
	"$DDNSTO_BIN" -u "$ddnsto_start_id" >/dev/null 2>&1 9>&- &
	# A successful shell fork is not proof that the daemon remained alive.
	if ddnsto_wait_started; then
		ddnsto_clear_start_config
		return 0
	else
		ddnsto_start_wait_status=$?
	fi
	case "$ddnsto_start_wait_status" in
		1)
			logger -t "DDNSTO" "启动后在限定时间内未检测到DDNSTO进程"
			;;
		*)
			logger -t "DDNSTO" "启动后无法确认DDNSTO进程状态"
			;;
	esac
	ddnsto_clear_start_config
	return 1
}

start_zero() {
	logger -t "DDNSTO" "正在启动DDNSTO"
	ddnsto_prepare_start_config || return $?
	if [ "$ddnsto_enable_value" != "1" ]; then
		ddnsto_clear_start_config
		return 0
	fi
	if ! kill_z; then
		logger -t "DDNSTO" "停止旧进程失败，取消启动"
		ddnsto_clear_start_config
		return 1
	fi
	ddnsto_launch_prepared
}
# Procfs recheck: 0=candidate appeared (revalidate), 1=confirmed ABSENT, 2=UNKNOWN.
# A failed or malformed pidof result must never authorize a new daemon launch.
ddnsto_confirm_absent() {
	[ -r "$DDNSTO_PROCESS_LIFECYCLE_LIB" ] || return 2
	PL_PROC_ROOT="$DDNSTO_PROC_ROOT"
	export PL_PROC_ROOT
	. "$DDNSTO_PROCESS_LIFECYCLE_LIB" || return 2
	if pl_process_state ddnsto; then
		# A same-name process appeared during the procfs scan. The caller
		# must resample pidof and validate UID/executable inode before use.
		return 0
	else
		ddnsto_procfs_status=$?
	fi
	[ "$ddnsto_procfs_status" -eq 1 ] && return 1
	return 2
}

ddnsto_process_state() {
	case "${1:-0}" in
		0|1) ddnsto_process_recheck_attempt=${1:-0} ;;
		*) return 2 ;;
	esac
	ddnsto_process_pids=
	ddnsto_process_snapshot=
	[ -r "$DDNSTO_PROCESS_LIFECYCLE_LIB" ] || return 2
	PL_PROC_ROOT="$DDNSTO_PROC_ROOT"
	export PL_PROC_ROOT
	. "$DDNSTO_PROCESS_LIFECYCLE_LIB" || return 2
	if ddnsto_pid_output=$(pidof ddnsto 2>/dev/null); then
		ddnsto_pidof_status=0
	else
		ddnsto_pidof_status=$?
	fi
	case "$ddnsto_pidof_status" in
		0)
			[ -n "$ddnsto_pid_output" ] || return 2
			case "$ddnsto_pid_output" in
				*[!0123456789\ ]*) return 2 ;;
			esac
			ddnsto_expected_uid=$(id -u 2>/dev/null) || return 2
			case "$ddnsto_expected_uid" in
				''|*[!0-9]*) return 2 ;;
			esac
			ddnsto_expected_exe=$(stat -L -c '%d:%i' "$DDNSTO_BIN" 2>/dev/null) || return 2
			case "$ddnsto_expected_exe" in
				[0-9]*:[0-9]*) ;;
				*) return 2 ;;
			esac
			ddnsto_validated_pids=
			ddnsto_validated_snapshot=
			ddnsto_process_count=0
			for ddnsto_process_pid in $ddnsto_pid_output; do
				case "$ddnsto_process_pid" in
					''|0*|1|*[!0-9]*) return 2 ;;
				esac
				[ "${#ddnsto_process_pid}" -le 10 ] || return 2
				[ "$ddnsto_process_pid" -gt 1 ] 2>/dev/null || return 2
				if ddnsto_actual_start=$(pl_process_start_time "$ddnsto_process_pid" ddnsto); then
					:
				else
					ddnsto_start_status=$?
					case "$ddnsto_start_status" in
						1) continue ;;
						*) return 2 ;;
					esac
				fi
				ddnsto_actual_uid=$(stat -c %u "/proc/$ddnsto_process_pid" 2>/dev/null) || return 2
				case "$ddnsto_actual_uid" in
					''|*[!0-9]*) return 2 ;;
				esac
				[ "$ddnsto_actual_uid" = "$ddnsto_expected_uid" ] || return 2
				ddnsto_actual_exe=$(stat -L -c '%d:%i' "/proc/$ddnsto_process_pid/exe" 2>/dev/null) || return 2
				[ "$ddnsto_actual_exe" = "$ddnsto_expected_exe" ] || return 2
				# UID and executable are separate procfs reads. A PID may be
				# recycled between them, so re-read starttime before accepting it.
				if ddnsto_actual_start_after=$(pl_process_start_time "$ddnsto_process_pid" ddnsto); then
					:
				else
					ddnsto_start_status=$?
					case "$ddnsto_start_status" in
						1) continue ;;
						*) return 2 ;;
					esac
				fi
				[ "$ddnsto_actual_start_after" = "$ddnsto_actual_start" ] || continue
				ddnsto_actual_start=$ddnsto_actual_start_after
				ddnsto_validated_pids="${ddnsto_validated_pids}${ddnsto_validated_pids:+ }$ddnsto_process_pid"
				ddnsto_validated_snapshot="${ddnsto_validated_snapshot}${ddnsto_validated_snapshot:+ }$ddnsto_process_pid $ddnsto_actual_start"
				ddnsto_process_count=$((ddnsto_process_count + 1))
			done
			[ "$ddnsto_process_count" -gt 0 ] || return 2

			# The pidof list is collected one process at a time. Recheck every
			# accepted PID against its original generation after the complete list
			# is sampled, so a later candidate cannot hide reuse of an earlier PID.
			ddnsto_scan_candidate_snapshot=$ddnsto_validated_snapshot
			ddnsto_verified_pids=
			ddnsto_verified_snapshot=
			ddnsto_verified_count=0
			set -- $ddnsto_scan_candidate_snapshot
			while [ "$#" -ge 2 ]; do
				ddnsto_scan_pid=$1
				ddnsto_scan_start=$2
				shift 2
				case "$ddnsto_scan_pid" in ''|0*|1|*[!0-9]*) return 2 ;; esac
				case "$ddnsto_scan_start" in ''|*[!0-9]*) return 2 ;; esac

				if ddnsto_scan_start_before=$(pl_process_start_time "$ddnsto_scan_pid" ddnsto); then
					:
				else
					ddnsto_scan_status=$?
					case "$ddnsto_scan_status" in 1) continue ;; *) return 2 ;; esac
				fi
				[ "$ddnsto_scan_start_before" = "$ddnsto_scan_start" ] || return 2

				ddnsto_scan_uid_before=$(stat -c %u "/proc/$ddnsto_scan_pid" 2>/dev/null) || return 2
				case "$ddnsto_scan_uid_before" in ''|*[!0-9]*) return 2 ;; esac
				[ "$ddnsto_scan_uid_before" = "$ddnsto_expected_uid" ] || return 2

				ddnsto_scan_exe=$(stat -L -c '%d:%i' "/proc/$ddnsto_scan_pid/exe" 2>/dev/null) || return 2
				[ "$ddnsto_scan_exe" = "$ddnsto_expected_exe" ] || return 2

				ddnsto_scan_uid_after=$(stat -c %u "/proc/$ddnsto_scan_pid" 2>/dev/null) || return 2
				case "$ddnsto_scan_uid_after" in ''|*[!0-9]*) return 2 ;; esac
				[ "$ddnsto_scan_uid_after" = "$ddnsto_scan_uid_before" ] &&
					[ "$ddnsto_scan_uid_after" = "$ddnsto_expected_uid" ] || return 2

				# PID starttime is unchanged by execve(). Re-read the executable
				# inode after the UID bracket so an exec transition during this
				# metadata window cannot retain an earlier executable identity.
				ddnsto_scan_exe_after=$(stat -L -c '%d:%i' "/proc/$ddnsto_scan_pid/exe" 2>/dev/null) || return 2
				[ "$ddnsto_scan_exe_after" = "$ddnsto_scan_exe" ] &&
					[ "$ddnsto_scan_exe_after" = "$ddnsto_expected_exe" ] || return 2

				if ddnsto_scan_start_after=$(pl_process_start_time "$ddnsto_scan_pid" ddnsto); then
					:
				else
					ddnsto_scan_status=$?
					case "$ddnsto_scan_status" in 1) continue ;; *) return 2 ;; esac
				fi
				[ "$ddnsto_scan_start_after" = "$ddnsto_scan_start" ] || return 2

				ddnsto_verified_pids="${ddnsto_verified_pids}${ddnsto_verified_pids:+ }$ddnsto_scan_pid"
				ddnsto_verified_snapshot="${ddnsto_verified_snapshot}${ddnsto_verified_snapshot:+ }$ddnsto_scan_pid $ddnsto_scan_start"
				ddnsto_verified_count=$((ddnsto_verified_count + 1))
			done
			[ "$#" -eq 0 ] || return 2
			[ "$ddnsto_verified_count" -gt 0 ] || return 2
			ddnsto_expected_exe_after=$(stat -L -c '%d:%i' "$DDNSTO_BIN" 2>/dev/null) || return 2
			[ "$ddnsto_expected_exe_after" = "$ddnsto_expected_exe" ] || return 2
			ddnsto_process_pids=$ddnsto_verified_pids
			ddnsto_process_snapshot=$ddnsto_verified_snapshot
			return 0
			;;
		1)
			[ -z "$ddnsto_pid_output" ] || return 2
			if ddnsto_confirm_absent; then
				# The shared procfs scan saw a same-name process after
				# pidof's initial miss. Re-sample once and apply DDNSTO's
				# stricter UID/executable-inode/start-time validation.
				[ "$ddnsto_process_recheck_attempt" -eq 0 ] || return 2
				ddnsto_process_state 1
				return $?
			else
				ddnsto_procfs_status=$?
			fi
			[ "$ddnsto_procfs_status" -eq 1 ] && return 1
			return 2
			;;
		*) return 2 ;;
	esac
}

# Return 0 only for a validated RUNNING inventory. Confirmed ABSENT is retried;
# UNKNOWN process state and a failed wait primitive abort startup immediately.
ddnsto_wait_started() {
	case "$DDNSTO_START_WAIT_ATTEMPTS" in
		''|*[!0-9]*|0) return 2 ;;
	esac
	ddnsto_start_wait=0
	while [ "$ddnsto_start_wait" -lt "$DDNSTO_START_WAIT_ATTEMPTS" ]; do
		if ddnsto_process_state; then
			return 0
		else
			ddnsto_start_state=$?
		fi
		case "$ddnsto_start_state" in
			1) ;;
			*) return 2 ;;
		esac
		ddnsto_start_wait=$((ddnsto_start_wait + 1))
		if [ "$ddnsto_start_wait" -lt "$DDNSTO_START_WAIT_ATTEMPTS" ]; then
			if ! sleep 1; then
				return 2
			fi
		fi
	done
	return 1
}

# Return 0 when absent, 1 when still running after five polls, 2 when UNKNOWN.
ddnsto_wait_stopped() {
	ddnsto_wait=0
	while [ "$ddnsto_wait" -lt 5 ]; do
		if ddnsto_process_state; then
			ddnsto_wait_state=0
		else
			ddnsto_wait_state=$?
		fi
		case "$ddnsto_wait_state" in
			1) return 0 ;;
			0) ;;
			*) return 2 ;;
		esac
		if ! sleep 1; then
			return 2
		fi
		ddnsto_wait=$((ddnsto_wait + 1))
	done
	if ddnsto_process_state; then
		return 1
	else
		ddnsto_wait_state=$?
	fi
	case "$ddnsto_wait_state" in
		1) return 0 ;;
		2) return 2 ;;
		*) return 1 ;;
	esac
}

ddnsto_signal_validated_processes() {
	case "$1" in
		TERM|KILL) ddnsto_signal=$1 ;;
		*) return 1 ;;
	esac
	if ddnsto_process_state; then
		ddnsto_state=0
	else
		ddnsto_state=$?
	fi
	case "$ddnsto_state" in
		1) return 0 ;;
		0) ;;
		*) return 1 ;;
	esac
	# Keep immutable PID/start-time pairs; a recycled PID is a different target.
	ddnsto_signal_targets=$ddnsto_process_snapshot
	set -- $ddnsto_signal_targets
	while [ "$#" -ge 2 ]; do
		ddnsto_signal_pid=$1
		ddnsto_signal_start=$2
		shift 2
		case "$ddnsto_signal_pid" in ''|0*|*[!0-9]*) return 1 ;; esac
		case "$ddnsto_signal_start" in ''|*[!0-9]*) return 1 ;; esac
		if ddnsto_process_state; then
			ddnsto_state=0
		else
			ddnsto_state=$?
		fi
		case "$ddnsto_state" in
			1) return 0 ;;
			0) ;;
			*) return 1 ;;
		esac
		case " $ddnsto_process_pids " in
			*" $ddnsto_signal_pid "*) ;;
			*) continue ;;
		esac
		case " $ddnsto_process_snapshot " in
			*" $ddnsto_signal_pid $ddnsto_signal_start "*) ;;
			*) continue ;;
		esac
		if ! kill "-$ddnsto_signal" "$ddnsto_signal_pid" >/dev/null 2>&1; then
			if ddnsto_process_state; then
				ddnsto_state=0
			else
				ddnsto_state=$?
			fi
			[ "$ddnsto_state" -eq 1 ] && return 0
			return 1
		fi
	done
	[ "$#" -eq 0 ] || return 1
	return 0
}

kill_z() {
	if ddnsto_process_state; then
		ddnsto_stop_state=0
	else
		ddnsto_stop_state=$?
	fi
	case "$ddnsto_stop_state" in
		1) return 0 ;;
		0) ;;
		*)
			logger -t "DDNSTO" "无法读取或验证DDNSTO进程身份，拒绝发送信号"
			return 1
			;;
	esac

	logger -t "DDNSTO" "关闭进程..."
	if ! ddnsto_signal_validated_processes TERM; then
		logger -t "DDNSTO" "TERM前进程身份未知或精确PID信号失败"
	fi
	if ddnsto_wait_stopped; then
		return 0
	else
		ddnsto_wait_status=$?
	fi
	case "$ddnsto_wait_status" in
		1) ;;
		*)
			logger -t "DDNSTO" "TERM后进程状态未知，拒绝升级信号"
			return 1
			;;
	esac

	logger -t "DDNSTO" "正常停止超时，强制结束进程..."
	if ! ddnsto_signal_validated_processes KILL; then
		logger -t "DDNSTO" "SIGKILL前进程身份未知或精确PID信号失败"
	fi
	if ddnsto_wait_stopped; then
		return 0
	else
		ddnsto_wait_status=$?
	fi
	case "$ddnsto_wait_status" in
		1) logger -t "DDNSTO" "SIGKILL后DDNSTO仍在运行" ;;
		*) logger -t "DDNSTO" "SIGKILL后无法确认DDNSTO进程状态" ;;
	esac
	return 1
}

stop_zero() {
	kill_z
}

ddnsto_lifecycle_lock_path() {
	printf '%s\n' '/tmp/.ddnsto.lifecycle.lock'
}

# Keep one private inode for the entire boot. Never unlink a flock file:
# replacing it while held would allow concurrent launchers to lock different inodes.
ddnsto_lifecycle_lock_prepare() {
	ddnsto_lock_file="$1"
	[ -n "$ddnsto_lock_file" ] || return 1
	case "$ddnsto_lock_file" in
		*/*) ddnsto_lock_dir="${ddnsto_lock_file%/*}" ;;
		*) ddnsto_lock_dir=. ;;
	esac
	[ -n "$ddnsto_lock_dir" ] || ddnsto_lock_dir=/

	if [ -L "$ddnsto_lock_dir" ] || [ ! -d "$ddnsto_lock_dir" ]; then
		logger -t "DDNSTO" "生命周期锁目录不是普通目录"
		return 1
	fi
	ddnsto_lock_uid=$(id -u) || return 1
	ddnsto_dir_info=$(stat -c '%u %a' "$ddnsto_lock_dir") || return 1
	set -- $ddnsto_dir_info
	if [ "$#" -ne 2 ] || [ "$1" != "$ddnsto_lock_uid" ]; then
		logger -t "DDNSTO" "生命周期锁目录所有者不安全"
		return 1
	fi
	ddnsto_dir_mode=$((0$2))
	if [ $((ddnsto_dir_mode & 0022)) -ne 0 ] &&
	   [ $((ddnsto_dir_mode & 01000)) -eq 0 ]; then
		logger -t "DDNSTO" "生命周期锁目录可被其他用户写入且没有sticky保护"
		return 1
	fi

	if [ -L "$ddnsto_lock_file" ]; then
		logger -t "DDNSTO" "生命周期锁文件不能是符号链接"
		return 1
	fi
	if [ ! -e "$ddnsto_lock_file" ]; then
		(umask 077; set -C; : > "$ddnsto_lock_file") 2>/dev/null || :
	fi
	if [ -L "$ddnsto_lock_file" ] || [ ! -f "$ddnsto_lock_file" ]; then
		logger -t "DDNSTO" "生命周期锁文件不是普通文件"
		return 1
	fi
	ddnsto_file_info=$(stat -c '%u %a %h' "$ddnsto_lock_file") || return 1
	set -- $ddnsto_file_info
	if [ "$#" -ne 3 ] || [ "$1" != "$ddnsto_lock_uid" ] ||
	   [ "$2" != 600 ] || [ "$3" != 1 ]; then
		logger -t "DDNSTO" "生命周期锁文件权限、所有者或链接数不安全"
		return 1
	fi
	return 0
}

# FD 9 belongs to this short-lived launcher; bounded contention keeps PID 1 responsive.
ddnsto_lifecycle_lock_execute() {
	ddnsto_lock_file="$1"
	ddnsto_wait_seconds="$2"
	shift 2
	case "$ddnsto_wait_seconds" in
		''|*[!0-9]*) return 1 ;;
	esac
	[ "$#" -gt 0 ] || return 1

	if ( : <&9 ) 2>/dev/null || ( : >&9 ) 2>/dev/null; then
		logger -t "DDNSTO" "生命周期锁FD 9已被占用，拒绝运行"
		return 1
	fi

	ddnsto_old_umask=$(umask)
	umask 077
	if ! exec 9>>"$ddnsto_lock_file"; then
		umask "$ddnsto_old_umask"
		logger -t "DDNSTO" "无法打开生命周期锁文件"
		return 1
	fi
	umask "$ddnsto_old_umask"

	ddnsto_lock_attempt=0
	while :; do
		if flock -n 9; then
			break
		else
			ddnsto_flock_status=$?
		fi
		case "$ddnsto_flock_status" in
			1) ;; # Lock contention; continue the bounded wait.
			127)
				exec 9>&-
				logger -t "DDNSTO" "系统缺少flock，拒绝无锁执行生命周期操作"
				return 127
				;;
			*)
				exec 9>&-
				logger -t "DDNSTO" "执行flock失败(status=$ddnsto_flock_status)"
				return "$ddnsto_flock_status"
				;;
		esac
		if [ "$ddnsto_lock_attempt" -ge "$ddnsto_wait_seconds" ]; then
			exec 9>&-
			logger -t "DDNSTO" "等待生命周期锁超时"
			return 1
		fi
		ddnsto_lock_attempt=$((ddnsto_lock_attempt + 1))
		sleep 1
	done

	if "$@"; then
		ddnsto_action_status=0
	else
		ddnsto_action_status=$?
	fi
	exec 9>&-
	return "$ddnsto_action_status"
}

ddnsto_lifecycle_locked_action() {
	case "$1" in
		# Process-only query: NVRAM failure is irrelevant to exact presence.
		status)
			if ddnsto_process_state; then
				return 0
			else
				ddnsto_status_result=$?
			fi
			case "$ddnsto_status_result" in
				1) return 3 ;; # Confirmed ABSENT
				*) return 4 ;; # UNKNOWN
			esac
			;;
		start)
			start_zero
			;;
		stop)
			stop_zero
			;;
		restart)
			ddnsto_prepare_start_config || return $?
			if stop_zero; then
				:
			else
				ddnsto_restart_stop_status=$?
				ddnsto_clear_start_config
				return "$ddnsto_restart_stop_status"
			fi
			if [ "$ddnsto_enable_value" = "1" ]; then
				ddnsto_launch_prepared
			fi
			ddnsto_clear_start_config
			return 0
			;;
		*)
			return 2
			;;
	esac
}

ddnsto_lifecycle_lock_run() {
	ddnsto_action="$1"
	case "$ddnsto_action" in
		start|stop|restart|status) ;;
		*) return 2 ;;
	esac

	if [ "$ddnsto_action" = "status" ]; then
		# Status is fail-closed: lock/setup/timeout errors are UNKNOWN (4).
		ddnsto_lock_file=$(ddnsto_lifecycle_lock_path) || return 4
		if ! ddnsto_lifecycle_lock_prepare "$ddnsto_lock_file"; then
			logger -t "DDNSTO" "生命周期锁准备失败，无法确认进程状态"
			return 4
		fi
		if ddnsto_lifecycle_lock_execute "$ddnsto_lock_file" "$DDNSTO_LOCK_WAIT_SECONDS" \
			ddnsto_lifecycle_locked_action status; then
			ddnsto_status_result=0
		else
			ddnsto_status_result=$?
		fi
		case "$ddnsto_status_result" in
			0|3|4) return "$ddnsto_status_result" ;;
			*) return 4 ;;
		esac
	fi

	ddnsto_lock_file=$(ddnsto_lifecycle_lock_path) || return 1
	if ! ddnsto_lifecycle_lock_prepare "$ddnsto_lock_file"; then
		logger -t "DDNSTO" "生命周期锁准备失败，取消服务操作"
		return 1
	fi
	ddnsto_lifecycle_lock_execute "$ddnsto_lock_file" "$DDNSTO_LOCK_WAIT_SECONDS" \
		ddnsto_lifecycle_locked_action "$ddnsto_action"
}

case "${1:-}" in
start|stop|restart|status)
	ddnsto_lifecycle_lock_run "$1"
	;;
*)
	echo "check"
	;;
esac
