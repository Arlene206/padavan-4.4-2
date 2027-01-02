#!/bin/sh
# Mutable NVRAM state is refreshed only after the lifecycle lock is held.
frpc_enable=
frps_enable=
http_username=
FRP_CRON_ROOT="/etc/storage/cron"
FRP_CRONTAB_DIR="$FRP_CRON_ROOT/crontabs"
FRP_WATCHDOG_CRON='*/1 * * * * /bin/sh /usr/bin/frp.sh C >/dev/null 2>&1'

frp_notify_pid1()
{
	/sbin/notify_frp
}

check_frp ()
{
	check_net
	result_net=$?
	if [ "$result_net" = "1" ]; then
		need_start=0
		if [ "$frpc_enable" = "1" ] && ! frp_service_running frpc; then
			need_start=1
		fi
		if [ "$frps_enable" = "1" ] && ! frp_service_running frps; then
			need_start=1
		fi
		if [ "$need_start" = "1" ]; then
			frp_notify_pid1 || return $?
		fi
	fi
	return 0
}

check_net() 
{
	if /bin/ping -c 3 223.5.5.5 -w 5 >/dev/null 2>&1; then
		return 1
	fi
	logger -t "frp" "检测到互联网未能成功访问,稍后再尝试启动frp"
	return 2
}


# Paths are fixed in production. Tests replace FRP_PROC_ROOT after sourcing.
FRP_RUNTIME_DIR='/tmp/frp'
FRP_PROC_ROOT='/proc'
FRP_PROCESS_LIFECYCLE_LIB='/usr/lib/process_lifecycle.sh'
FRP_START_WAIT_ATTEMPTS=5

frp_create_private_stage_dir()
{
	frp_stage_parent="$1"
	frp_stage_prefix="$2"
	case "$frp_stage_prefix" in
		''|*[!A-Za-z0-9_-]*) return 1 ;;
	esac
	[ -d "$frp_stage_parent" ] && [ ! -L "$frp_stage_parent" ] || return 1

	# mkdir is an atomic exclusive allocator. The bounded PID/attempt suffix
	# avoids relying on a disabled BusyBox temporary-file applet on router firmware.
	frp_stage_attempt=0
	while [ "$frp_stage_attempt" -lt 16 ]; do
		frp_stage_candidate="$frp_stage_parent/.$frp_stage_prefix.${$}.$frp_stage_attempt"
		if (umask 077; mkdir "$frp_stage_candidate") 2>/dev/null; then
			printf '%s\n' "$frp_stage_candidate"
			return 0
		fi
		frp_stage_attempt=$((frp_stage_attempt + 1))
	done
	return 1
}

frp_service_config_path()
{
	case "$1" in
		frpc) printf '%s\n' "$FRP_RUNTIME_DIR/myfrpc.ini" ;;
		frps) printf '%s\n' "$FRP_RUNTIME_DIR/myfrps.ini" ;;
		*) return 1 ;;
	esac
}

# Match the kernel executable target and complete argv tuple. On Linux 4.4 there
# is no pidfd; callers re-read cmdline immediately before each PID signal.
# argv[0] is caller-controlled; bind each service to its installed executable.
frp_service_executable_path()
{
	case "$1" in
		frpc) printf '%s\n' '/usr/bin/frpc' ;;
		frps) printf '%s\n' '/usr/bin/frps' ;;
		*) return 1 ;;
	esac
}
# Compare the procfs executable link with the installed role-specific binary.
# Keep inspection failures distinct from a definite executable mismatch.
frp_proc_executable_matches()
{
	[ "$#" -eq 2 ] || return 2
	[ -L "$1" ] || return 1
	if [ "$1" -ef "$2" ]; then
		return 0
	else
		frp_proc_exe_status=$?
		case "$frp_proc_exe_status" in
			1)
				# /proc/PID/exe can keep referring to the old process image after
				# the installed binary is atomically replaced or removed. A zero
				# target link count means its former path cannot be proven; never
				# classify that running process as definitely absent.
				frp_proc_exe_links=$(stat -L -c '%h' "$1" 2>/dev/null) || {
					[ -d "${1%/exe}" ] && return 2
					return 1
				}
				case "$frp_proc_exe_links" in
					''|*[!0-9]*) return 2 ;;
				esac
				[ "$frp_proc_exe_links" -gt 0 ] 2>/dev/null || return 2
				return 1
				;;
			*) return 2 ;;
		esac
	fi
}

frp_process_matches()
{
	frp_match_pid="$1"
	frp_match_service="$2"
	frp_match_expected_start="${3:-}"
	[ "$#" -le 3 ] || return 2
	case "$frp_match_pid" in
		''|0|1|*[!0-9]*) return 1 ;;
	esac
	frp_match_proc_dir="$FRP_PROC_ROOT/$frp_match_pid"
	[ -d "$frp_match_proc_dir" ] || return 1
	frp_match_config=$(frp_service_config_path "$frp_match_service") || return 1
	frp_match_executable=$(frp_service_executable_path "$frp_match_service") || return 1

	# Executable, argv and UID are separate procfs reads. Bracket them with
	# start-time snapshots so PID reuse cannot combine two process generations.
	[ -r "$FRP_PROCESS_LIFECYCLE_LIB" ] || return 2
	PL_PROC_ROOT="$FRP_PROC_ROOT"
	export PL_PROC_ROOT
	. "$FRP_PROCESS_LIFECYCLE_LIB" || return 2
	if frp_match_start_before=$(pl_process_start_time "$frp_match_pid" "$frp_match_service"); then
		:
	else
		frp_match_start_status=$?
		case "$frp_match_start_status" in
			1) return 1 ;;
			*) return 2 ;;
		esac
	fi

	frp_match_exe_path="$frp_match_proc_dir/exe"
	if frp_proc_executable_matches "$frp_match_exe_path" "$frp_match_executable"; then
		:
	else
		return $?
	fi

	frp_match_cmdline="$frp_match_proc_dir/cmdline"
	if [ ! -f "$frp_match_cmdline" ] || [ ! -r "$frp_match_cmdline" ]; then
		[ -d "$frp_match_proc_dir" ] || return 1
		return 2
	fi

	# NUL is the argv separator in procfs. Reject literal LF bytes before
	# translating NUL to LF; otherwise a newline embedded in argv[0] or
	# another argument can masquerade as an additional argv boundary.
	frp_match_lf_count=$(LC_ALL=C wc -l < "$frp_match_cmdline" 2>/dev/null) || {
		[ -d "$frp_match_proc_dir" ] || return 1
		return 2
	}
	case "$frp_match_lf_count" in
		0) ;;
		''|*[!0-9]*)
			[ -d "$frp_match_proc_dir" ] || return 1
			return 2
			;;
		*) return 1 ;;
	esac

	# Avoid "tr | wc": POSIX pipeline status reports only wc's result, so a
	# failed procfs read could be mistaken for a definite argv mismatch.
	# The sentinel keeps trailing newlines intact in command substitution.
	frp_match_sentinel=$(printf '\001') || return 2
	frp_match_cmdline_frame=$(
		LC_ALL=C tr '\000' '\n' < "$frp_match_cmdline" 2>/dev/null &&
			printf '%s' "$frp_match_sentinel"
	) || {
		[ -d "$frp_match_proc_dir" ] || return 1
		return 2
	}
	frp_match_cmdline_text=${frp_match_cmdline_frame%"$frp_match_sentinel"}
	[ -n "$frp_match_cmdline_text" ] || return 2
	frp_match_newline='
'
	# Every Linux argv entry is NUL-terminated. Missing the final boundary is
	# incomplete metadata, not proof that the process is unrelated.
	case "$frp_match_cmdline_text" in
		*"$frp_match_newline") ;;
		*) return 2 ;;
	esac
	frp_match_cmdline_text=${frp_match_cmdline_text%"$frp_match_newline"}
	if printf '%s\n' "$frp_match_cmdline_text" |
		awk -v expected="$frp_match_service" -v config="$frp_match_config" '
			NR == 1 {
				executable = $0
				sub(/^.*\//, "", executable)
				if (executable != expected)
					invalid = 1
				next
			}
			NR == 2 {
				if ($0 != "-c")
					invalid = 1
				next
			}
			NR == 3 {
				if ($0 != config)
					invalid = 1
				next
			}
			{ invalid = 1 }
			END {
				if (NR == 3 && !invalid)
					exit 0
				exit 1
			}
		'; then
		:
	else
		return 1
	fi

	# FRP is launched by root. Exact executable and argv also match a
	# same-binary process owned by another user; never treat that process as
	# an FRP daemon or select it for root lifecycle signalling.
	frp_match_status="$frp_match_proc_dir/status"
	if [ ! -f "$frp_match_status" ] || [ ! -r "$frp_match_status" ]; then
		[ -d "$frp_match_proc_dir" ] || return 1
		return 2
	fi
	if frp_match_euid=$(awk '
		$1 == "Uid:" {
			if (found || NF != 5)
				exit 1
			for (i = 2; i <= 5; i++) {
				if ($i !~ /^[0-9]+$/)
					exit 1
			}
			print $3
			found = 1
		}
		END {
			if (!found)
				exit 1
		}
	' "$frp_match_status" 2>/dev/null); then
		:
	else
		[ -d "$frp_match_proc_dir" ] || return 1
		return 2
	fi
	case "$frp_match_euid" in
		''|*[!0-9]*) return 2 ;;
	esac
	[ "$frp_match_euid" = "0" ] || return 1

	# A changed start time means the PID was recycled while the metadata above
	# was being collected; never accept the mixed executable/argv/UID snapshot.
	if frp_match_start_after=$(pl_process_start_time "$frp_match_pid" "$frp_match_service"); then
		:
	else
		frp_match_start_status=$?
		case "$frp_match_start_status" in
			1) return 1 ;;
			*) return 2 ;;
		esac
	fi
	[ "$frp_match_start_before" = "$frp_match_start_after" ] || return 1
	frp_match_start_time=$frp_match_start_after
	case "$frp_match_expected_start" in
		"") ;;
		*[!0-9]*) return 2 ;;
		*) [ "$frp_match_start_time" = "$frp_match_expected_start" ] || return 1 ;;
	 esac
	return 0
}

frp_service_pids()
{
	frp_scan_service="$1"
	frp_service_config_path "$frp_scan_service" >/dev/null || return 1
	[ -d "$FRP_PROC_ROOT" ] && [ ! -L "$FRP_PROC_ROOT" ] &&
		[ -r "$FRP_PROC_ROOT" ] && [ -x "$FRP_PROC_ROOT" ] || return 2
	frp_service_candidates=
	for frp_proc_dir in "$FRP_PROC_ROOT"/[0-9]*; do
		[ -d "$frp_proc_dir" ] || continue
		frp_scan_pid=$(printf '%s\n' "$frp_proc_dir" | sed 's|.*/||')
		case "$frp_scan_pid" in ''|*[!0-9]*) continue ;; esac
		if frp_process_matches "$frp_scan_pid" "$frp_scan_service"; then
			frp_service_candidates="${frp_service_candidates}${frp_service_candidates:+ }$frp_scan_pid:$frp_match_start_time"
		else
			frp_scan_status=$?
			case "$frp_scan_status" in
				1) ;;
				*) return 2 ;;
			esac
		fi
	done

	# Complete the procfs walk before trusting any previously accepted PID.
	# A later executable/argv/UID read may overlap an earlier PID reuse.
	frp_scan_verified_pids=
	for frp_scan_candidate in $frp_service_candidates; do
		case "$frp_scan_candidate" in
			*:* )
				frp_scan_pid=${frp_scan_candidate%%:*}
				frp_scan_start=${frp_scan_candidate#*:}
				;;
			*) return 2 ;;
		esac
		case "$frp_scan_pid" in ''|0|1|*[!0-9]*) return 2 ;; esac
		case "$frp_scan_start" in ''|*[!0-9]*) return 2 ;; esac
		if frp_process_matches "$frp_scan_pid" "$frp_scan_service" "$frp_scan_start"; then
			frp_scan_verified_pids="${frp_scan_verified_pids}${frp_scan_verified_pids:+ }$frp_scan_pid:$frp_match_start_time"
		else
			frp_scan_status=$?
			case "$frp_scan_status" in
				1)
					# The original PID generation is gone or no longer matches.
					# A replacement PID must not enter the original snapshot.
					continue
					;;
				2)
					# An extant candidate with unreadable identity metadata makes
					# the snapshot UNKNOWN; a vanished procfs entry is harmless.
					[ -d "$FRP_PROC_ROOT/$frp_scan_pid" ] || continue
					return 2
					;;
				*)
					return 2
					;;
			esac
		fi
	done

	# A later candidate's executable/argv checks can recycle a PID that
	# passed the second pass earlier. Finish with a cheap, generation-only sweep
	# after every expensive identity check so no stale earlier PID is emitted.
	PL_PROC_ROOT="$FRP_PROC_ROOT"
	export PL_PROC_ROOT
	. "$FRP_PROCESS_LIFECYCLE_LIB" || return 2
	frp_scan_final_pids=
	for frp_scan_candidate in $frp_scan_verified_pids; do
		case "$frp_scan_candidate" in
			*:* )
				frp_scan_pid=${frp_scan_candidate%%:*}
				frp_scan_start=${frp_scan_candidate#*:}
				;;
			*) return 2 ;;
		esac
		case "$frp_scan_pid" in ''|0|1|*[!0-9]*) return 2 ;; esac
		case "$frp_scan_start" in ''|*[!0-9]*) return 2 ;; esac
		if frp_scan_current_start=$(pl_process_start_time "$frp_scan_pid" "$frp_scan_service"); then
			[ "$frp_scan_current_start" = "$frp_scan_start" ] || return 2
			frp_scan_final_pids="${frp_scan_final_pids}${frp_scan_final_pids:+ }$frp_scan_pid:$frp_scan_start"
		else
			frp_scan_status=$?
			case "$frp_scan_status" in
				1)
					# Only a genuinely vanished proc entry is a harmless absence.
					[ -d "$FRP_PROC_ROOT/$frp_scan_pid" ] && return 2
					;;
				*) return 2 ;;
			esac
		fi
	done

	# Emit only after the final generation sweep has covered every candidate.
	# Callers never receive a successful prefix from an incomplete inventory.
	for frp_scan_candidate in $frp_scan_final_pids; do
		case "$frp_scan_candidate" in
			*:* )
				frp_scan_pid=${frp_scan_candidate%%:*}
				frp_match_start_time=${frp_scan_candidate#*:}
				;;
			*) return 2 ;;
		esac
		printf '%s %s\n' "$frp_scan_pid" "$frp_match_start_time" || return 2
	done
	return 0
}

frp_service_running()
{
	frp_running_pids=$(frp_service_pids "$1") || return $?
	[ -n "$frp_running_pids" ]
}

frp_run_script()
{
	frp_script_path="${FRP_SCRIPT_PATH:-/etc/storage/frp_script.sh}"
	if [ -L "$frp_script_path" ] || [ ! -f "$frp_script_path" ]; then
		logger -t "frp" "拒绝执行缺失或非普通文件形式的FRP配置脚本。"
		return 1
	fi
	# Do not execute a legacy 0755 copy if boot-time permission repair failed.
	if ! chmod 700 "$frp_script_path"; then
		logger -t "frp" "无法将FRP配置脚本收紧为仅所有者可访问，拒绝执行。"
		return 1
	fi
	/bin/sh "$frp_script_path" "$@" 9>&-
}

# Add/remove only FRP's exact watchdog entry. Stage outside the crontabs scan
# directory, preserve every operator entry, and atomically replace one file.
frp_manage_watchdog_cron()
{
	(
		frp_cron_action="$1"
		case "$frp_cron_action" in
			add|remove|check) ;;
			*) logger -t "frp" "拒绝未知的crontab操作。"; exit 1 ;;
		esac

		case "$http_username" in
			''|.*|*[!A-Za-z0-9_.-]*)
				logger -t "frp" "http_username不是安全的crontab文件名，拒绝修改。"
				exit 1
				;;
		esac
		[ "${#http_username}" -le 32 ] || {
			logger -t "frp" "http_username超过crontab文件名长度上限。"
			exit 1
		}

		[ "$FRP_CRONTAB_DIR" = "$FRP_CRON_ROOT/crontabs" ] || exit 1
		frp_cron_root_parent="${FRP_CRON_ROOT%/*}"
		frp_cron_uid=$(id -u) || exit 1
		frp_validate_cron_directory()
		{
			frp_validate_dir="$1"
			[ -d "$frp_validate_dir" ] && [ ! -L "$frp_validate_dir" ] || return 1
			frp_validate_dir_info=$(stat -c '%u %a' "$frp_validate_dir") || return 1
			set -- $frp_validate_dir_info
			[ "$#" -eq 2 ] && [ "$1" = "$frp_cron_uid" ] || return 1
			case "$2" in ''|*[!0-7]*) return 1 ;; esac
			frp_validate_dir_mode=$((0$2))
			[ $((frp_validate_dir_mode & 0022)) -eq 0 ]
		}
		# A writable ancestor can redirect the cron directory or staged files.
		frp_validate_cron_directory "$frp_cron_root_parent" || exit 1
		frp_validate_cron_directory "$FRP_CRON_ROOT" || exit 1
		frp_validate_cron_directory "$FRP_CRONTAB_DIR" || exit 1
		frp_cron_root_device=$(stat -c '%d' "$FRP_CRON_ROOT") || exit 1
		frp_crontab_device=$(stat -c '%d' "$FRP_CRONTAB_DIR") || exit 1
		case "$frp_cron_root_device" in ''|*[!0-9]*) exit 1 ;; esac
		case "$frp_crontab_device" in ''|*[!0-9]*) exit 1 ;; esac
		[ "$frp_cron_root_device" = "$frp_crontab_device" ] || {
			logger -t "frp" "crontab目录与临时文件目录不在同一文件系统，拒绝非原子更新。"
			exit 1
		}
		frp_cron_file="$FRP_CRONTAB_DIR/$http_username"
		if [ -L "$frp_cron_file" ] ||
		   { [ -e "$frp_cron_file" ] && [ ! -f "$frp_cron_file" ]; }; then
			logger -t "frp" "拒绝修改非普通文件或符号链接crontab。"
			exit 1
		fi
		if [ -e "$frp_cron_file" ]; then
			frp_cron_file_info=$(stat -c '%u %a %h' "$frp_cron_file") || exit 1
			set -- $frp_cron_file_info
			[ "$#" -eq 3 ] && [ "$1" = "$frp_cron_uid" ] && [ "$3" = 1 ] || {
				logger -t "frp" "crontab所有者或硬链接数不安全，拒绝导入现有任务。"
				exit 1
			}
			case "$2" in ''|*[!0-7]*) exit 1 ;; esac
			frp_cron_file_mode=$((0$2))
			[ $((frp_cron_file_mode & 0022)) -eq 0 ] || {
				logger -t "frp" "crontab允许组或其他用户写入，拒绝导入现有任务。"
				exit 1
			}
		fi
		if [ "$frp_cron_action" = "remove" ] &&
		   [ ! -e "$frp_cron_file" ] && [ ! -L "$frp_cron_file" ]; then
			exit 0
		fi

		umask 077
		frp_cron_target_probe_dir=
		frp_cron_stage_dir=
		frp_cron_tmp=
		trap '[ -z "$frp_cron_tmp" ] || rm -f "$frp_cron_tmp"; [ -z "$frp_cron_stage_dir" ] || rmdir "$frp_cron_stage_dir" 2>/dev/null || :; [ -z "$frp_cron_target_probe_dir" ] || rmdir "$frp_cron_target_probe_dir" 2>/dev/null || :' 0
		trap 'exit 1' HUP INT TERM
		frp_cron_target_probe_dir=$(frp_create_private_stage_dir "$FRP_CRONTAB_DIR" "frp-crontab-target") || {
			logger -t "frp" "crontab目标目录不可写，拒绝启动或重启FRP。"
			exit 1
		}
		rmdir "$frp_cron_target_probe_dir" || {
			logger -t "frp" "无法清理crontab目标目录预检项。"
			exit 1
		}
		frp_cron_target_probe_dir=
		frp_cron_stage_dir=$(frp_create_private_stage_dir "$FRP_CRON_ROOT" "frp-crontab") || exit 1
		frp_cron_tmp="$frp_cron_stage_dir/entry"
		( set -C; : > "$frp_cron_tmp" ) 2>/dev/null || exit 1
		if [ -f "$frp_cron_file" ]; then
			awk -v managed="$FRP_WATCHDOG_CRON" '$0 != managed { print }' \
				"$frp_cron_file" > "$frp_cron_tmp" || exit 1
		else
			: > "$frp_cron_tmp" || exit 1
		fi
		if [ "$frp_cron_action" = "add" ] || [ "$frp_cron_action" = "check" ]; then
			printf '%s\n' "$FRP_WATCHDOG_CRON" >> "$frp_cron_tmp" || exit 1
		fi
		chmod 0600 "$frp_cron_tmp" || exit 1
		if [ "$frp_cron_action" = "check" ]; then
			# Validate the complete staged replacement without publishing it.
			exit 0
		fi
		mv -fT "$frp_cron_tmp" "$frp_cron_file" || {
			logger -t "frp" "原子更新FRP crontab失败。"
			exit 1
		}
		trap - HUP INT TERM
		exit 0
	)
}

frp_wait_started()
{
	frp_start_attempt=0
	while [ "$frp_start_attempt" -lt "$FRP_START_WAIT_ATTEMPTS" ]; do
		frp_start_ready=1
		if [ "$frpc_enable" = "1" ] && ! frp_service_running frpc; then
			frp_start_ready=0
		fi
		if [ "$frps_enable" = "1" ] && ! frp_service_running frps; then
			frp_start_ready=0
		fi
		[ "$frp_start_ready" = "1" ] && return 0
		frp_start_attempt=$((frp_start_attempt + 1))
		if [ "$frp_start_attempt" -lt "$FRP_START_WAIT_ATTEMPTS" ]; then
			if sleep 1; then
				:
			else
				frp_start_sleep_status=$?
				logger -t "frp" "等待FRP守护进程就绪时sleep失败(status=$frp_start_sleep_status)，取消启动。"
				return "$frp_start_sleep_status"
			fi
		fi
	done
	return 1
}

frp_require_service_executable()
{
	frp_executable_service="$1"
	frp_executable_path=$(frp_service_executable_path "$frp_executable_service") || return 127
	if [ -L "$frp_executable_path" ] || [ ! -f "$frp_executable_path" ] || [ ! -x "$frp_executable_path" ]; then
		logger -t "frp" "$frp_executable_service executable is missing, unsafe, or not executable; preserving the running service."
		return 127
	fi
	return 0
}

# Only firmware-enabled FRP roles are required; the package may omit the other
# binary entirely. Run this before config publication or any daemon/watchdog teardown.
frp_preflight_enabled_executables()
{
	for frp_executable_service in frpc frps; do
		case "$frp_executable_service:$frpc_enable:$frps_enable" in
			frpc:1:*|frps:*:1)
				if frp_require_service_executable "$frp_executable_service"; then
					:
				else
					frp_executable_status=$?
					return "$frp_executable_status"
				fi
				;;
		esac
	done
	return 0
}

frp_prepare_start_config()
{
	if frp_preflight_enabled_executables; then
		:
	else
		frp_executable_status=$?
		return "$frp_executable_status"
	fi
	# The cron check is read-only; finish it before prepare publishes config files.
	if frp_manage_watchdog_cron check; then
		:
	else
		frp_cron_check_status=$?
		logger -t "frp" "FRP watchdog crontab预检失败(status=$frp_cron_check_status)，保留现有配置、守护进程和watchdog。"
		return "$frp_cron_check_status"
	fi
	if frp_run_script prepare "$frpc_enable" "$frps_enable"; then
		return 0
	else
		frp_prepare_status=$?
		logger -t "frp" "FRP启动配置预检失败(status=$frp_prepare_status)，保留现有守护进程和watchdog。"
		return "$frp_prepare_status"
	fi
}

frp_launch_prepared()
{
	if frp_run_script launch "$frpc_enable" "$frps_enable"; then
		:
	else
		frp_launch_status=$?
		logger -t "frp" "FRP启动阶段失败(status=$frp_launch_status)，保留已验证配置。"
		frp_stop_daemons || logger -t "frp" "启动阶段失败后的FRP残留进程清理未完成。"
		return "$frp_launch_status"
	fi
	if frp_wait_started; then
		:
	else
		frp_start_wait_status=$?
		logger -t "frp" "FRP守护进程未在有界时间内就绪(status=$frp_start_wait_status)，拒绝报告启动成功。"
		frp_stop_daemons || logger -t "frp" "FRP启动失败后的残留进程清理未完成。"
		return "$frp_start_wait_status"
	fi
	if ! frp_manage_watchdog_cron add; then
		logger -t "frp" "FRP watchdog任务未能安全写入crontab。"
		frp_stop_daemons || logger -t "frp" "crontab失败后的FRP进程清理未完成。"
		return 1
	fi
	[ "$frpc_enable" != "1" ] || logger -t "frp" "frpc启动成功"
	[ "$frps_enable" != "1" ] || logger -t "frp" "frps启动成功"
	return 0
}

frp_start ()
{
	if [ "$frpc_enable" = "0" ] && [ "$frps_enable" = "0" ]; then
		frp_close
		return $?
	fi

	if frp_prepare_start_config; then
		:
	else
		frp_prepare_status=$?
		return "$frp_prepare_status"
	fi
	if ! frp_stop_daemons; then
		logger -t "frp" "旧FRP进程未能安全停止，拒绝启动替代实例。"
		return 1
	fi
	frp_launch_prepared
}

frp_restart ()
{
	if [ "$frpc_enable" = "0" ] && [ "$frps_enable" = "0" ]; then
		frp_close
		return $?
	fi

	# Config/NVRAM/filesystem checks must finish before removing watchdog
	# supervision or stopping either currently healthy daemon.
	if frp_prepare_start_config; then
		:
	else
		frp_prepare_status=$?
		return "$frp_prepare_status"
	fi
	if frp_close; then
		:
	else
		frp_restart_stop_status=$?
		return "$frp_restart_stop_status"
	fi
	frp_launch_prepared
}

frp_any_running()
{
	if frp_service_running frpc; then
		return 0
	else
		frp_running_status=$?
		[ "$frp_running_status" -eq 1 ] || return 2
	fi
	if frp_service_running frps; then
		return 0
	else
		frp_running_status=$?
		case "$frp_running_status" in
			1) return 1 ;;
			*) return 2 ;;
		esac
	fi
}

frp_signal_all()
{
	[ "$#" -ge 1 ] && [ "$#" -le 2 ] || return 1
	frp_signal="$1"
	case "$frp_signal" in TERM|KILL) ;; *) return 1 ;; esac
	frp_signal_only=
	if [ "$#" -eq 2 ]; then
		case "$2" in frpc|frps) frp_signal_only="$2" ;; *) return 1 ;; esac
	fi

	# Snapshot every selected role before the first signal. Without a role filter,
	# preserve all-or-nothing FRPC/FRPS preflight for normal pair shutdown.
	frp_signal_targets=
	frp_signal_newline='
'
	for frp_signal_service in frpc frps; do
		[ -z "$frp_signal_only" ] ||
			[ "$frp_signal_service" = "$frp_signal_only" ] || continue
		frp_signal_snapshot=$(frp_service_pids "$frp_signal_service") || return $?
		[ -n "$frp_signal_snapshot" ] || continue
		while IFS=' ' read -r frp_signal_pid frp_signal_start; do
			[ -n "$frp_signal_pid" ] || continue
			case "$frp_signal_pid" in ''|0|1|*[!0-9]*) return 2 ;; esac
			case "$frp_signal_start" in ''|*[!0-9]*) return 2 ;; esac
			frp_signal_targets="${frp_signal_targets}${frp_signal_targets:+$frp_signal_newline}$frp_signal_service $frp_signal_pid $frp_signal_start"
		done <<EOF
$frp_signal_snapshot
EOF
	done

	# Revalidate the complete cross-role snapshot before any side effect. A
	# vanished or changed generation can be dropped; UNKNOWN aborts the batch.
	frp_signal_ready_targets=
	while IFS=' ' read -r frp_signal_service frp_signal_pid frp_signal_start frp_signal_extra; do
		[ -n "$frp_signal_service" ] || continue
		case "$frp_signal_service" in frpc|frps) ;; *) return 2 ;; esac
		case "$frp_signal_pid" in ''|0|1|*[!0-9]*) return 2 ;; esac
		case "$frp_signal_start" in ''|*[!0-9]*) return 2 ;; esac
		[ -z "$frp_signal_extra" ] || return 2
		if frp_process_matches "$frp_signal_pid" "$frp_signal_service" "$frp_signal_start"; then
			frp_signal_ready_targets="${frp_signal_ready_targets}${frp_signal_ready_targets:+$frp_signal_newline}$frp_signal_service $frp_signal_pid $frp_signal_start"
		else
			frp_signal_match_status=$?
			case "$frp_signal_match_status" in 1) continue ;; *) return 2 ;; esac
		fi
	done <<EOF
$frp_signal_targets
EOF

	# Linux 4.4 has no pidfd; revalidate each PID generation immediately before
	# signalling even after the whole batch passed the preflight above.
	while IFS=' ' read -r frp_signal_service frp_signal_pid frp_signal_start frp_signal_extra; do
		[ -n "$frp_signal_service" ] || continue
		case "$frp_signal_service" in frpc|frps) ;; *) return 2 ;; esac
		case "$frp_signal_pid" in ''|0|1|*[!0-9]*) return 2 ;; esac
		case "$frp_signal_start" in ''|*[!0-9]*) return 2 ;; esac
		[ -z "$frp_signal_extra" ] || return 2
		if frp_process_matches "$frp_signal_pid" "$frp_signal_service" "$frp_signal_start"; then
			:
		else
			frp_signal_match_status=$?
			case "$frp_signal_match_status" in 1) continue ;; *) return 2 ;; esac
		fi
		kill "-$frp_signal" "$frp_signal_pid" >/dev/null 2>&1 || :
	done <<EOF
$frp_signal_ready_targets
EOF
	return 0
}

frp_wait_stopped()
{
	frp_wait_limit="$1"
	frp_waited=0
	while [ "$frp_waited" -lt "$frp_wait_limit" ]; do
		if frp_any_running; then
			:
		else
			frp_wait_status=$?
			case "$frp_wait_status" in
				1) return 0 ;;
				*) return 2 ;;
			esac
		fi
		if ! sleep 1; then
			logger -t "frp" "等待FRP进程退出时sleep失败，无法确认停止状态。"
			return 2
		fi
		frp_waited=$((frp_waited + 1))
	done
	if frp_any_running; then
		return 1
	else
		frp_wait_status=$?
		case "$frp_wait_status" in
			1) return 0 ;;
			*) return 2 ;;
		esac
	fi
}

frp_stop_daemons()
{
	if frp_any_running; then
		:
	else
		frp_initial_status=$?
		case "$frp_initial_status" in
			1) return 0 ;;
			*)
				logger -t "frp" "无法可靠读取FRP进程状态，拒绝发送信号。"
				return 1
				;;
		esac
	fi

	frp_signal_all TERM || {
		logger -t "frp" "TERM阶段FRP进程身份变为未知，停止升级信号。"
		return 1
	}
	if frp_wait_stopped 5; then
		return 0
	else
		frp_term_wait_status=$?
	fi
	case "$frp_term_wait_status" in
		1) ;;
		*)
			logger -t "frp" "TERM后FRP进程状态未知，拒绝升级SIGKILL。"
			return 1
			;;
	esac

	frp_signal_all KILL || {
		logger -t "frp" "SIGKILL阶段FRP进程身份变为未知。"
		return 1
	}
	if frp_wait_stopped 2; then
		return 0
	else
		frp_kill_wait_status=$?
	fi
	case "$frp_kill_wait_status" in
		1) logger -t "frp" "匹配配置的FRP进程在有界TERM/KILL后仍未退出。" ;;
		*) logger -t "frp" "SIGKILL后无法确认FRP进程状态。" ;;
	esac
	return 1
}

frp_server_running()
{
	if frp_service_running frps; then
		return 0
	else
		frp_server_status=$?
		case "$frp_server_status" in
			1) return 1 ;;
			*) return 2 ;;
		esac
	fi
}

frp_wait_server_stopped()
{
	frp_server_wait_limit="$1"
	frp_server_waited=0
	while [ "$frp_server_waited" -lt "$frp_server_wait_limit" ]; do
		if frp_server_running; then
			:
		else
			frp_server_wait_status=$?
			case "$frp_server_wait_status" in
				1) return 0 ;;
				*) return 2 ;;
			esac
		fi
		if ! sleep 1; then
			logger -t "frp" "等待FRPS退出时sleep失败，无法确认停止状态。"
			return 2
		fi
		frp_server_waited=$((frp_server_waited + 1))
	done
	if frp_server_running; then
		return 1
	else
		frp_server_wait_status=$?
		case "$frp_server_wait_status" in
			1) return 0 ;;
			*) return 2 ;;
		esac
	fi
}

frp_stop_server_daemon()
{
	if frp_server_running; then
		:
	else
		frp_server_initial_status=$?
		case "$frp_server_initial_status" in
			1) return 0 ;;
			*)
				logger -t "frp" "无法可靠读取FRPS进程状态，拒绝发送信号。"
				return 1
				;;
		esac
	fi

	frp_signal_all TERM frps || {
		logger -t "frp" "TERM阶段FRPS进程身份变为未知，停止升级信号。"
		return 1
	}
	if frp_wait_server_stopped 5; then
		return 0
	else
		frp_server_term_status=$?
	fi
	case "$frp_server_term_status" in
		1) ;;
		*)
			logger -t "frp" "TERM后FRPS进程状态未知，拒绝升级SIGKILL。"
			return 1
			;;
	esac

	frp_signal_all KILL frps || {
		logger -t "frp" "SIGKILL阶段FRPS进程身份变为未知。"
		return 1
	}
	if frp_wait_server_stopped 2; then
		return 0
	else
		frp_server_kill_status=$?
	fi
	case "$frp_server_kill_status" in
		1) logger -t "frp" "FRPS进程在有界TERM/KILL后仍未退出。" ;;
		*) logger -t "frp" "SIGKILL后无法确认FRPS进程状态。" ;;
	esac
	return 1
}

frp_close ()
{
	frp_close_status=0
	if ! frp_manage_watchdog_cron remove; then
		logger -t "frp" "无法安全移除FRP watchdog crontab任务。"
		frp_close_status=1
	fi
	frp_stop_daemons || frp_close_status=1
	return "$frp_close_status"
}

frp_base64_field_is_canonical()
{
	frp_base64_value=${1-}
	[ -n "$frp_base64_value" ] || return 1
	frp_base64_length=${#frp_base64_value}

	case "$frp_base64_value" in
		*==)
			frp_base64_payload=${frp_base64_value%==}
			[ $((frp_base64_length % 4)) -eq 0 ] || return 1
			[ $((${#frp_base64_payload} % 4)) -eq 2 ] || return 1
			;;
		*=)
			frp_base64_payload=${frp_base64_value%=}
			[ $((frp_base64_length % 4)) -eq 0 ] || return 1
			[ $((${#frp_base64_payload} % 4)) -eq 3 ] || return 1
			;;
		*[=]*)
			return 1
			;;
		*)
			frp_base64_payload=$frp_base64_value
			[ $((frp_base64_length % 4)) -eq 0 ] || return 1
			;;
	esac

	case "$frp_base64_payload" in
		''|*[!A-Za-z0-9+/]*) return 1 ;;
	esac

	case "$frp_base64_value" in
		*==)
			frp_base64_prefix=${frp_base64_payload%?}
			frp_base64_last=${frp_base64_payload#"$frp_base64_prefix"}
			case "$frp_base64_last" in A|Q|g|w) ;; *) return 1 ;; esac
			;;
		*=)
			frp_base64_prefix=${frp_base64_payload%?}
			frp_base64_last=${frp_base64_payload#"$frp_base64_prefix"}
			case "$frp_base64_last" in
				A|E|I|M|Q|U|Y|c|g|k|o|s|w|0|4|8) ;;
				*) return 1 ;;
			esac
			;;
	esac
	return 0
}

frp_refresh_nvram_state()
{
	frp_state_snapshot=$(nvram get_snapshot_checked -- frpc_enable frps_enable http_username) || return $?
	case "$frp_state_snapshot" in *:*:*) ;; *) return 1 ;; esac

	frp_state_rest=${frp_state_snapshot#*:}
	frp_state_frpc=${frp_state_snapshot%%:*}
	frp_state_frps=${frp_state_rest%%:*}
	frp_state_username=${frp_state_rest#*:}
	case "$frp_state_username" in *:*) return 1 ;; esac

	case "$frp_state_frpc" in
		MQ==) frpc_enable=1 ;;
		MA==) frpc_enable=0 ;;
		*) return 1 ;;
	esac
	case "$frp_state_frps" in
		MQ==) frps_enable=1 ;;
		MA==) frps_enable=0 ;;
		*) return 1 ;;
	esac
	case "$frp_state_username" in
		-) http_username= ;;
		*)
			frp_base64_field_is_canonical "$frp_state_username" || return 1
			http_username=$(printf '%s' "$frp_state_username" | base64 -d 2>/dev/null) || return $?
			;;
	esac
	return 0
}

frp_lifecycle_lock_path()
{
	# PID 1 reserves this root-owned private child below sticky /var/lock
	# before mdev coldplug, so no unprivileged worker can squat on the inode.
	printf '%s\n' '/var/lock/frp/lifecycle.lock'
}

# Keep one root-private inode for the entire boot. Never unlink a flock file:
# replacing it while held would allow another launcher to acquire a second lock.
frp_lifecycle_lock_prepare()
{
	frp_lock_file="$1"
	[ -n "$frp_lock_file" ] || return 1
	case "$frp_lock_file" in
		*/*) frp_lock_dir="${frp_lock_file%/*}" ;;
		*) frp_lock_dir=. ;;
	esac
	[ -n "$frp_lock_dir" ] || frp_lock_dir=/

	if [ -L "$frp_lock_dir" ] || [ ! -d "$frp_lock_dir" ]; then
		logger -t "frp" "生命周期锁目录不是普通目录。"
		return 1
	fi
	frp_lock_uid=$(id -u) || return 1

	# The parent must be the sticky, root-managed /var/lock namespace. Its
	# private child is provisioned by PID 1 before mdev can start workers.
	case "$frp_lock_dir" in
		*/*) frp_lock_parent_dir="${frp_lock_dir%/*}" ;;
		*) frp_lock_parent_dir=. ;;
	esac
	[ -n "$frp_lock_parent_dir" ] || frp_lock_parent_dir=/
	if [ -L "$frp_lock_parent_dir" ] || [ ! -d "$frp_lock_parent_dir" ]; then
		logger -t "frp" "生命周期锁父目录不是可信目录。"
		return 1
	fi
	frp_lock_parent_info=$(stat -c '%u %a' "$frp_lock_parent_dir") || return 1
	set -- $frp_lock_parent_info
	if [ "$#" -ne 2 ] || [ "$1" != "$frp_lock_uid" ] || [ "$2" != 1777 ]; then
		logger -t "frp" "生命周期锁父目录必须由当前特权用户拥有并设置sticky 1777。"
		return 1
	fi

	if [ -L "$frp_lock_dir" ] || [ ! -d "$frp_lock_dir" ]; then
		logger -t "frp" "生命周期锁目录不是预置的私有目录。"
		return 1
	fi
	frp_lock_dir_info=$(stat -c '%u %a' "$frp_lock_dir") || return 1
	set -- $frp_lock_dir_info
	if [ "$#" -ne 2 ] || [ "$1" != "$frp_lock_uid" ] || [ "$2" != 700 ]; then
		logger -t "frp" "生命周期锁目录所有者或权限不安全。"
		return 1
	fi

	if [ -L "$frp_lock_file" ]; then
		logger -t "frp" "生命周期锁文件不能是符号链接。"
		return 1
	fi
	if [ ! -e "$frp_lock_file" ]; then
		(umask 077; set -C; : > "$frp_lock_file") 2>/dev/null || :
	fi
	if [ -L "$frp_lock_file" ] || [ ! -f "$frp_lock_file" ]; then
		logger -t "frp" "生命周期锁文件不是普通文件。"
		return 1
	fi
	frp_lock_file_info=$(stat -c '%u %a %h' "$frp_lock_file") || return 1
	set -- $frp_lock_file_info
	if [ "$#" -ne 3 ] || [ "$1" != "$frp_lock_uid" ] ||
	   [ "$2" != 600 ] || [ "$3" != 1 ]; then
		logger -t "frp" "生命周期锁文件权限、所有者或链接数不安全。"
		return 1
	fi
	return 0
}

# FD 9 is reserved for this short-lived launcher. A bounded wait keeps PID 1
# responsive when a watchdog, UI restart and shutdown overlap.
frp_lifecycle_lock_execute()
{
	frp_lock_file="$1"
	frp_lock_wait_seconds="$2"
	shift 2
	case "$frp_lock_wait_seconds" in ''|*[!0-9]*) return 1 ;; esac
	[ "$#" -gt 0 ] || return 1

	if ( : <&9 ) 2>/dev/null || ( : >&9 ) 2>/dev/null; then
		logger -t "frp" "生命周期锁FD 9已被占用，拒绝运行。"
		return 1
	fi
	frp_lock_old_umask=$(umask)
	umask 077
	if ! exec 9>>"$frp_lock_file"; then
		umask "$frp_lock_old_umask"
		logger -t "frp" "无法打开生命周期锁文件。"
		return 1
	fi
	umask "$frp_lock_old_umask"

	frp_lock_attempt=0
	while :; do
		if flock -n 9; then
			break
		else
			frp_flock_status=$?
		fi
		case "$frp_flock_status" in
			1) ;; # Lock contention; continue the bounded wait.
			127)
				exec 9>&-
				logger -t "frp" "系统缺少flock，拒绝无锁执行生命周期操作。"
				return 127
				;;
			*)
				exec 9>&-
				logger -t "frp" "执行flock失败(status=$frp_flock_status)，取消本次操作。"
				return "$frp_flock_status"
				;;
		esac
		if [ "$frp_lock_attempt" -ge "$frp_lock_wait_seconds" ]; then
			exec 9>&-
			logger -t "frp" "等待生命周期锁超时，取消本次操作。"
			return 1
		fi
		frp_lock_attempt=$((frp_lock_attempt + 1))
		if sleep 1; then
			:
		else
			frp_lock_sleep_status=$?
			exec 9>&-
			logger -t "frp" "等待生命周期锁时sleep失败(status=$frp_lock_sleep_status)，取消本次操作。"
			return "$frp_lock_sleep_status"
		fi
	done

	if "$@"; then
		frp_lock_action_status=0
	else
		frp_lock_action_status=$?
	fi
	exec 9>&-
	return "$frp_lock_action_status"
}

frp_lifecycle_locked_action()
{
	# Firmware rollback needs a process-only query: NVRAM read failure is not
	# proof that both role daemons are absent.
	if [ "$1" = "status" ]; then
		if frp_any_running; then
			return 0
		else
			frp_status=$?
			case "$frp_status" in
				1) return 3 ;;
				*) return 4 ;;
			esac
		fi
	fi

	if [ "$1" = "stop-server" ]; then
		frp_stop_server_daemon
		return $?
	fi

	# A full stop is a containment action, not a configuration-dependent start.
	# Read only the account needed to remove its watchdog entry; unreadable role
	# selectors must never prevent exact-identity cleanup of owned daemons.
	if [ "$1" = "stop" ]; then
		if http_username=$(nvram get_checked http_username); then
			:
		else
			frp_stop_username_status=$?
			http_username=
			logger -t "frp" "无法读取FRP crontab用户名(status=$frp_stop_username_status)，仍将停止已识别的守护进程。"
		fi
		frp_close
		return $?
	fi

	frp_refresh_nvram_state || {
		logger -t "frp" "无法读取有效的FRP角色配置，拒绝执行生命周期操作。"
		return 1
	}
	case "$1" in
		start)
			frp_start
			;;
		stop)
			frp_close
			;;
		restart)
			frp_restart
			;;
		C)
			check_frp
			;;
		*)
			return 2
			;;
	esac
}

frp_lifecycle_lock_run()
{
	case "$1" in start|stop|restart|C|status|stop-server) ;; *) return 2 ;; esac
	if [ "$1" = "status" ]; then
		# Reserve 0=RUNNING, 3=ABSENT, 4=UNKNOWN. Every lock/setup error
		# must become UNKNOWN rather than accidentally authorizing a restore.
		frp_lock_file=$(frp_lifecycle_lock_path) || return 4
		frp_lifecycle_lock_prepare "$frp_lock_file" || {
			logger -t "frp" "生命周期锁准备失败，无法确认FRP状态。"
			return 4
		}
		frp_lifecycle_lock_execute "$frp_lock_file" 30 \
			frp_lifecycle_locked_action status
		frp_status_result=$?
		case "$frp_status_result" in
			0|3|4) return "$frp_status_result" ;;
			*) return 4 ;;
		esac
	fi
	frp_lock_file=$(frp_lifecycle_lock_path) || return 1
	frp_lifecycle_lock_prepare "$frp_lock_file" || {
		logger -t "frp" "生命周期锁准备失败，取消FRP操作。"
		return 1
	}
	frp_lifecycle_lock_execute "$frp_lock_file" 30 \
		frp_lifecycle_locked_action "$1"
}

case "${1:-}" in
start|stop|restart|C|status|stop-server)
	frp_lifecycle_lock_run "$1"
	;;
esac
