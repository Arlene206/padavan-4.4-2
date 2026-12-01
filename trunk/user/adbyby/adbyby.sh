#!/bin/sh
#2019/08/30 by bkye
ipt_n="iptables -t nat"
#adbyby_dir="/tmp/adbyby"
PROG_PATH="/tmp/adbyby"
DATA_PATH="$PROG_PATH/data"
ADBYBY_CA_BUNDLE="/etc/ssl/certs/ca-certificates.crt"
ADBYBY_DNSMASQ_AD_DIR="/etc/storage/dnsmasq-adbyby.d"
ADBYBY_ANTI_AD_FILE="$ADBYBY_DNSMASQ_AD_DIR/anti-ad-for-dnsmasq.conf"
WAN_FILE="$ADBYBY_DNSMASQ_AD_DIR/03-adbyby-ipset.conf"
ADBYBY_HOST_LIST_FILE="/etc/storage/adbyby_host.sh"
ADBYBY_HOSTS_CONFIG_FILE="/etc/storage/dnsmasq/dnsmasq.conf"
ADBYBY_HOST_SOURCE_MAX_BYTES=4194304
ADBYBY_HOST_TOTAL_MAX_BYTES=16777216
ADBYBY_HOST_MAX_CONFIG_BYTES=314571
ADBYBY_HOST_MAX_SOURCES=16
ADBYBY_START_WAIT_ATTEMPTS=5
# The Adbyby page exposes at most 64 per-client IPv4 policy entries.
ADBYBY_MAX_STATIC_IP_RULES=64
ADBYBY_PROC_ROOT='/proc'

# Read mutable settings only after the lifecycle lock is held.
adbyby_refresh_nvram_state()
{
	adbyby_enable=$(nvram get adbyby_enable) || return $?
	case "$adbyby_enable" in
		''|0|1) ;;
		*)
			logger -t "adbyby" "Invalid adbyby_enable selector; refusing to change service state."
			return 22
			;;
	esac
	adbyby_ip_x=$(nvram get adbyby_ip_x) || return $?
	adbyby_rules_x=$(nvram get adbyby_rules_x) || return $?
	adbyby_set=$(nvram get adbyby_set) || return $?
	http_username=$(nvram get http_username) || return $?
	adbyby_update=$(nvram get adbyby_update) || return $?
	adbyby_update_hour=$(nvram get adbyby_update_hour) || return $?
	adbyby_update_min=$(nvram get adbyby_update_min) || return $?
	wan_mode="$adbyby_set"
}
adbyby_restart_dhcpd()
{
	# The helper may detach dnsmasq; it must not retain the lifecycle lock FD.
	/sbin/restart_dhcpd 9>&-
}
adbyby_start()
{
	addscripts
	if [ ! -f "$PROG_PATH/adbyby" ]; then
	logger -t "adbyby" "adbyby程序文件不存在，正在解压..."
	tar -xzvf "/etc_ro/adbyby.tar.gz" -C "/tmp"
	logger -t "adbyby" "成功解压至：$PROG_PATH"
	fi
	#if [ $abp_mode -eq 1 ]; then
	#/tmp/adbyby/adblock.sh &
	#fi
	#/tmp/adbyby/adupdate.sh &
	if ! add_rules; then
		logger -t "adbyby" "规则准备失败，拒绝启动Adbyby。"
		return 1
	fi
	adbyby_launch_daemon || return $?
	if adbyby_publish_started_service 1; then
		logger -t "adbyby" "Adbyby启动完成。"
		return 0
	else
		adbyby_start_status=$?
	fi
	adbyby_rollback_failed_start "$adbyby_publish_failure_stage" "$adbyby_start_status" || :
	return "$adbyby_start_status"
}

# Use procfs executable identity and start_time, not the spoofable comm
# name returned by pidof. The stat parser handles ')' inside comm correctly.
adbyby_process_identity()
{
	adbyby_identity_pid="$1"
	case "$adbyby_identity_pid" in
		''|0|1|0*|*[!0-9]*) return 1 ;;
	esac
	adbyby_identity_dir="$ADBYBY_PROC_ROOT/$adbyby_identity_pid"
	[ -d "$adbyby_identity_dir" ] || return 1
	[ -L "$adbyby_identity_dir/exe" ] || return 2
	adbyby_identity_exe=$(readlink "$adbyby_identity_dir/exe" 2>/dev/null) || return 2
	case "$adbyby_identity_exe" in
		"$PROG_PATH/adbyby"|"$PROG_PATH/adbyby (deleted)") ;;
		*) return 1 ;;
	esac
	[ -r "$adbyby_identity_dir/stat" ] && [ -f "$adbyby_identity_dir/stat" ] || return 2
	adbyby_identity_start=$(awk '
		NR != 1 { invalid = 1 }
		NR == 1 {
			sub(/^.*\) /, "")
			if (NF < 20 || $1 !~ /^[A-Za-z]$/ ||
			    $20 !~ /^[0-9]+$/ ||
			    $1 == "Z" || $1 == "X" || $1 == "x")
				invalid = 1
			else
				start_time = $20
		}
		END {
			if (invalid || NR != 1)
				exit 1
			print start_time
		}
	' "$adbyby_identity_dir/stat" 2>/dev/null) || return 2
	case "$adbyby_identity_start" in
		''|*[!0-9]*) return 2 ;;
	esac
	printf '%s\n' "$adbyby_identity_start"
}

# pidof only enumerates candidates; only verified executable identities count.
adbyby_process_snapshot()
{
	adbyby_pids=
	adbyby_process_ids=
	if adbyby_pid_output=$(pidof adbyby 2>/dev/null); then
		adbyby_pid_status=0
	else
		adbyby_pid_status=$?
	fi
	case "$adbyby_pid_status" in
		0)
			if [ -z "$adbyby_pid_output" ] ||
			   ! printf '%s\n' "$adbyby_pid_output" | awk '
				NF == 0 { invalid = 1 }
				{
					for (i = 1; i <= NF; i++) {
						if ($i !~ /^[1-9][0-9]*$/)
							invalid = 1
					}
				}
				END { if (invalid) exit 1 }
			   '; then
				return 2
			fi
			for adbyby_candidate_pid in $adbyby_pid_output; do
				if adbyby_candidate_start=$(adbyby_process_identity "$adbyby_candidate_pid"); then
					if [ -n "$adbyby_pids" ]; then
						adbyby_pids="$adbyby_pids $adbyby_candidate_pid"
						adbyby_process_ids="$adbyby_process_ids $adbyby_candidate_pid:$adbyby_candidate_start"
					else
						adbyby_pids="$adbyby_candidate_pid"
						adbyby_process_ids="$adbyby_candidate_pid:$adbyby_candidate_start"
					fi
				else
					adbyby_candidate_status=$?
					case "$adbyby_candidate_status" in
						1) ;; # vanished or same-name process with another executable
						*) return 2 ;; # procfs could not prove process identity
					esac
				fi
			done
			[ -n "$adbyby_pids" ] && return 0
			return 1
			;;
		1)
			[ -z "$adbyby_pid_output" ] || return 2
			# Empty pidof output is ABSENT only if procfs itself is readable.
			[ -f "$ADBYBY_PROC_ROOT/1/stat" ] &&
				[ -r "$ADBYBY_PROC_ROOT/1/stat" ] && return 1
			return 2
			;;
		*) return 2 ;;
	esac
}

# Preserve the existing textual RUNNING/ABSENT/UNKNOWN contract for callers.
adbyby_process_state()
{
	if adbyby_process_snapshot; then
		printf '%s\n' RUNNING
	else
		adbyby_state_status=$?
		case "$adbyby_state_status" in
			1) printf '%s\n' ABSENT ;;
			*) printf '%s\n' UNKNOWN ;;
		esac
	fi
}

# Confirm the detached Adbyby process before publishing DNS or redirect rules.
# Only RUNNING satisfies startup; UNKNOWN fails closed and ABSENT is retried boundedly.
adbyby_wait_started()
{
	case "$ADBYBY_START_WAIT_ATTEMPTS" in
		''|*[!0123456789]*|0)
			logger -t "adbyby" "Adbyby启动检查次数配置无效。"
			return 1
			;;
	esac

	adbyby_start_attempt=0
	while [ "$adbyby_start_attempt" -lt "$ADBYBY_START_WAIT_ATTEMPTS" ]; do
		adbyby_start_state=$(adbyby_process_state) || adbyby_start_state=UNKNOWN
		case "$adbyby_start_state" in
			RUNNING)
				return 0
				;;
			ABSENT)
				;;
			*)
				logger -t "adbyby" "无法确认Adbyby启动状态，拒绝发布DNS或防火墙规则。"
				return 1
				;;
		esac

		adbyby_start_attempt=$((adbyby_start_attempt + 1))
		if [ "$adbyby_start_attempt" -lt "$ADBYBY_START_WAIT_ATTEMPTS" ]; then
			sleep 1 || {
				logger -t "adbyby" "等待Adbyby启动时sleep失败。"
				return 1
			}
		fi
	done

	logger -t "adbyby" "Adbyby启动后在有界等待内未出现运行进程。"
	return 1
}

adbyby_launch_daemon()
{
	"$PROG_PATH/adbyby" 9>&- >/dev/null 2>&1 &
	if adbyby_wait_started; then
		return 0
	else
		adbyby_launch_status=$?
	fi
	logger -t "adbyby" "Adbyby后台启动未通过进程就绪检查。"
	return "$adbyby_launch_status"
}

# Return 0 when an Adbyby rule exists, 1 when absent, and 2 when the
# authoritative firewall snapshot cannot be read or searched. Do not infer
# absence from a failed iptables-save pipeline.
adbyby_firewall_rules_present()
{
	if adbyby_firewall_snapshot=$(iptables-save); then
		:
	else
		adbyby_firewall_read_status=$?
		logger -t "adbyby" "无法读取防火墙状态 (status=$adbyby_firewall_read_status)。"
		return 2
	fi

	if printf '%s\n' "$adbyby_firewall_snapshot" | grep ADBYBY >/dev/null; then
		return 0
	else
		adbyby_firewall_match_status=$?
		[ "$adbyby_firewall_match_status" -eq 1 ] && return 1
		return 2
	fi
}

# Publish runtime dependencies only after the detached daemon is RUNNING.
# Preserve the first failed command so the start/update caller can report it.
adbyby_publish_started_service()
{
	adbyby_publish_with_cron="$1"
	case "$adbyby_publish_with_cron" in
		0|1) ;;
		*) return 2 ;;
	esac

	adbyby_publish_failure_stage="DNS configuration"
	if add_dns; then :; else
		adbyby_publish_failure_status=$?
		return "$adbyby_publish_failure_status"
	fi

	adbyby_publish_failure_stage="firewall rules"
	if adbyby_firewall_rules_present; then
		:
	else
		adbyby_publish_firewall_status=$?
		case "$adbyby_publish_firewall_status" in
			1)
				if add_rule; then :; else
					adbyby_publish_failure_status=$?
					return "$adbyby_publish_failure_status"
				fi
				;;
			*)
				adbyby_publish_failure_status=$adbyby_publish_firewall_status
				return "$adbyby_publish_failure_status"
				;;
		esac
	fi

	adbyby_publish_failure_stage="hosts configuration"
	if hosts_ads; then :; else
		adbyby_publish_failure_status=$?
		return "$adbyby_publish_failure_status"
	fi

	adbyby_publish_failure_stage="dnsmasq restart"
	if adbyby_restart_dhcpd; then :; else
		adbyby_publish_failure_status=$?
		return "$adbyby_publish_failure_status"
	fi

	if [ "$adbyby_publish_with_cron" = "1" ]; then
		adbyby_publish_failure_stage="cron schedule"
		if add_cron; then :; else
			adbyby_publish_failure_status=$?
			return "$adbyby_publish_failure_status"
		fi
	fi

	adbyby_publish_failure_stage=""
	return 0
}

# Undo a partially published start while retaining the original stage status.
adbyby_rollback_failed_start()
{
	adbyby_rollback_stage="$1"
	adbyby_rollback_status="$2"
	case "$adbyby_rollback_status" in
		''|*[!0123456789]*|0) adbyby_rollback_status=1 ;;
	esac
	logger -t "adbyby" "启动阶段失败（$adbyby_rollback_stage，status=$adbyby_rollback_status），正在回滚。"
	if adbyby_close; then
		logger -t "adbyby" "启动失败后的服务回滚完成。"
	else
		logger -t "adbyby" "启动失败后的服务回滚未完全成功；保留原始错误状态。"
	fi
	return "$adbyby_rollback_status"
}

adbyby_stop_daemon()
{
	if adbyby_process_snapshot; then
		adbyby_stop_pids="$adbyby_pids"
		adbyby_stop_process_ids="$adbyby_process_ids"
	else
		adbyby_stop_state_status=$?
		case "$adbyby_stop_state_status" in
			1) return 0 ;;
			*)
				logger -t "adbyby" "无法确认Adbyby进程状态，拒绝清理服务状态。"
				return 1
				;;
		esac
	fi

	# Linux 4.4 has no pidfd. Recheck executable and start_time immediately
	# before each signal to reject PID reuse or a same-name decoy.
	adbyby_kill_status=0
	for adbyby_stop_identity in $adbyby_stop_process_ids; do
		case "$adbyby_stop_identity" in *:*) ;; *) return 1 ;; esac
		adbyby_stop_pid="${adbyby_stop_identity%%:*}"
		adbyby_stop_start="${adbyby_stop_identity#*:}"
		if adbyby_current_start=$(adbyby_process_identity "$adbyby_stop_pid"); then
			[ "$adbyby_current_start" = "$adbyby_stop_start" ] || continue
		else
			adbyby_identity_status=$?
			case "$adbyby_identity_status" in
				1) continue ;;
				*) return 1 ;;
			esac
		fi
		if kill -TERM "$adbyby_stop_pid" >/dev/null 2>&1; then
			:
		else
			adbyby_signal_status=$?
			[ "$adbyby_kill_status" -ne 0 ] || adbyby_kill_status=$adbyby_signal_status
		fi
	done
	if [ "$adbyby_kill_status" -ne 0 ]; then
		logger -t "adbyby" "Adbyby停止信号返回错误(status=$adbyby_kill_status)，继续验证进程状态。"
	fi
	adbyby_stop_attempt=0
	while [ "$adbyby_stop_attempt" -lt 5 ]; do
		sleep 1 || {
			logger -t "adbyby" "等待Adbyby退出时sleep失败，拒绝清理服务状态。"
			return 1
		}
		adbyby_state=$(adbyby_process_state) || adbyby_state=UNKNOWN
		case "$adbyby_state" in
			ABSENT) return 0 ;;
			RUNNING) ;;
			*)
				logger -t "adbyby" "无法确认Adbyby退出状态，拒绝清理服务状态。"
				return 1
				;;
		esac
		adbyby_stop_attempt=$((adbyby_stop_attempt + 1))
	done
	logger -t "adbyby" "Adbyby在有界等待后仍运行，拒绝清理服务状态。"
	return 1
}
# Identify only the optional Adbyby memory script, not arbitrary processes whose
# ps command line happens to contain the same basename. Pin argv, shell exe and
# procfs start_time, then revalidate the identity immediately before SIGKILL.
adbyby_mem_process_identity()
{
	adbyby_mem_pid="$1"
	case "$adbyby_mem_pid" in
		''|0|1|0*|*[!0-9]*) return 1 ;;
	esac
	adbyby_mem_identity_dir="$ADBYBY_PROC_ROOT/$adbyby_mem_pid"
	[ -d "$adbyby_mem_identity_dir" ] || return 1
	# Inspect argv before exe/cwd: ordinary kernel threads have an empty
	# cmdline and no exe symlink, and are not candidates for this helper.
	[ -f "$adbyby_mem_identity_dir/cmdline" ] &&
		[ -r "$adbyby_mem_identity_dir/cmdline" ] || return 2
	# NUL is the argv delimiter in procfs. Converting it to LF is lossy if an
	# argument itself contains LF, so reject ambiguous command lines first.
	adbyby_mem_newline_count=$(LC_ALL=C wc -l < "$adbyby_mem_identity_dir/cmdline" 2>/dev/null) || return 2
	adbyby_mem_newline_count=$(printf '%s' "$adbyby_mem_newline_count" | tr -d '[:space:]') || return 2
	case "$adbyby_mem_newline_count" in
		0) ;;
		''|*[!0-9]*) return 2 ;;
		*) return 1 ;;
	esac
	adbyby_mem_arguments=$(tr '\000' '\n' < "$adbyby_mem_identity_dir/cmdline" 2>/dev/null) || return 2
	if printf '%s\n' "$adbyby_mem_arguments" | grep -Fqx "$PROG_PATH/admem.sh"; then
		adbyby_mem_relative=0
	elif printf '%s\n' "$adbyby_mem_arguments" | grep -Fqx './admem.sh' ||
	     printf '%s\n' "$adbyby_mem_arguments" | grep -Fqx 'admem.sh'; then
		adbyby_mem_relative=1
	else
		return 1
	fi
	# Only a matching argv candidate needs executable and cwd validation.
	[ -L "$adbyby_mem_identity_dir/exe" ] || return 2
	adbyby_mem_exe=$(readlink "$adbyby_mem_identity_dir/exe" 2>/dev/null) || return 2
	case "$adbyby_mem_exe" in
		*/sh|*/ash|*/bash|*/dash|*/busybox|*/sh\ \(deleted\)|*/ash\ \(deleted\)|*/bash\ \(deleted\)|*/dash\ \(deleted\)|*/busybox\ \(deleted\)) ;;
		*) return 1 ;;
	esac
	if [ "$adbyby_mem_relative" -eq 1 ]; then
		[ -L "$adbyby_mem_identity_dir/cwd" ] || return 2
		adbyby_mem_cwd=$(readlink "$adbyby_mem_identity_dir/cwd" 2>/dev/null) || return 2
		[ "$adbyby_mem_cwd" = "$PROG_PATH" ] || return 1
	fi
	[ -f "$adbyby_mem_identity_dir/stat" ] &&
		[ -r "$adbyby_mem_identity_dir/stat" ] || return 2
	adbyby_mem_stat_record=$(awk '
		NR != 1 { invalid = 1 }
		NR == 1 {
			sub(/^.*\) /, "")
			if (NF < 20 || $1 !~ /^[A-Za-z]$/ ||
			    $20 !~ /^[0-9]+$/)
				invalid = 1
			else
				printf "%s %s\n", $1, $20
		}
		END { if (invalid || NR != 1) exit 1 }
	' "$adbyby_mem_identity_dir/stat" 2>/dev/null) || return 2
	set -- $adbyby_mem_stat_record
	[ "$#" -eq 2 ] || return 2
	case "$1" in Z|X|x) return 1 ;; esac
	printf '%s\n' "$2"
}

adbyby_mem_process_snapshot()
{
	adbyby_mem_process_ids=
	[ -d "$ADBYBY_PROC_ROOT" ] && [ -r "$ADBYBY_PROC_ROOT" ] || return 2
	for adbyby_mem_dir in "$ADBYBY_PROC_ROOT"/[0-9]*; do
		[ -d "$adbyby_mem_dir" ] || continue
		adbyby_mem_candidate_pid=$(basename "$adbyby_mem_dir") || return 2
		if adbyby_mem_candidate_start=$(adbyby_mem_process_identity "$adbyby_mem_candidate_pid"); then
			if [ -n "$adbyby_mem_process_ids" ]; then
				adbyby_mem_process_ids="$adbyby_mem_process_ids $adbyby_mem_candidate_pid:$adbyby_mem_candidate_start"
			else
				adbyby_mem_process_ids="$adbyby_mem_candidate_pid:$adbyby_mem_candidate_start"
			fi
		else
			adbyby_mem_identity_status=$?
			case "$adbyby_mem_identity_status" in
				1) ;;
				*) return 2 ;;
			esac
		fi
	done
	[ -n "$adbyby_mem_process_ids" ] && return 0
	return 1
}

adbyby_stop_mem_helper()
{
	if adbyby_mem_process_snapshot; then
		adbyby_mem_stop_ids="$adbyby_mem_process_ids"
	else
		adbyby_mem_stop_status=$?
		case "$adbyby_mem_stop_status" in
			1) return 0 ;;
			*)
				logger -t "adbyby" "无法确认Adbyby内存辅助脚本状态，拒绝按进程名发送信号。"
				return 1
				;;
		esac
	fi

	for adbyby_mem_identity in $adbyby_mem_stop_ids; do
		case "$adbyby_mem_identity" in *:*) ;; *) return 1 ;; esac
		adbyby_mem_pid=$(printf '%s\n' "$adbyby_mem_identity" | cut -d: -f1) || return 1
		adbyby_mem_expected_start=$(printf '%s\n' "$adbyby_mem_identity" | cut -d: -f2) || return 1
		if adbyby_mem_current_start=$(adbyby_mem_process_identity "$adbyby_mem_pid"); then
			[ "$adbyby_mem_current_start" = "$adbyby_mem_expected_start" ] || continue
		else
			adbyby_mem_identity_status=$?
			case "$adbyby_mem_identity_status" in
				1) continue ;;
				*)
					logger -t "adbyby" "无法重新验证Adbyby内存辅助脚本身份，拒绝发送信号。"
					return 1
					;;
			esac
		fi
		if ! kill -KILL "$adbyby_mem_pid" >/dev/null 2>&1; then
			logger -t "adbyby" "Adbyby内存辅助脚本SIGKILL返回失败，继续检查进程后置状态。"
		fi
	done

	if adbyby_mem_process_snapshot; then
		logger -t "adbyby" "Adbyby内存辅助脚本SIGKILL后仍在运行。"
		return 1
	else
		adbyby_mem_stop_status=$?
		case "$adbyby_mem_stop_status" in
			1) return 0 ;;
			*)
				logger -t "adbyby" "无法确认Adbyby内存辅助脚本清理后的进程状态。"
				return 1
				;;
		esac
	fi
}

adbyby_close()
{
	# Keep firewall/DNS state intact unless daemon absence is confirmed.
	if ! adbyby_stop_daemon; then
		return 1
	fi

	# The daemon is confirmed absent: attempt all independent cleanup stages,
	# preserve the first error, and avoid reloading dnsmasq with stale rules.
	adbyby_close_status=0
	adbyby_close_dns_status=0
	if del_rule; then
		:
	else
		adbyby_close_step_status=$?
		adbyby_close_status=$adbyby_close_step_status
		logger -t "adbyby" "Adbyby firewall cleanup failed (status=$adbyby_close_step_status); continuing DNS and cron cleanup."
	fi
	if del_cron; then
		:
	else
		adbyby_close_step_status=$?
		[ "$adbyby_close_status" -ne 0 ] || adbyby_close_status=$adbyby_close_step_status
		logger -t "adbyby" "Adbyby cron cleanup failed (status=$adbyby_close_step_status); continuing DNS cleanup."
	fi
	if del_dns; then
		:
	else
		adbyby_close_step_status=$?
		adbyby_close_dns_status=$adbyby_close_step_status
		[ "$adbyby_close_status" -ne 0 ] || adbyby_close_status=$adbyby_close_step_status
		logger -t "adbyby" "Adbyby DNS cleanup failed (status=$adbyby_close_step_status)."
	fi

	if [ "${mem_mode:-0}" -eq 1 ]; then
		echo "stop mem mode"
	fi
	if adbyby_stop_mem_helper; then
		:
	else
		adbyby_close_step_status=$?
		[ "$adbyby_close_status" -ne 0 ] || adbyby_close_status=$adbyby_close_step_status
		logger -t "adbyby" "Adbyby内存辅助脚本清理失败 (status=$adbyby_close_step_status)。"
	fi
	if [ "$adbyby_close_dns_status" -eq 0 ]; then
		if adbyby_restart_dhcpd; then
			:
		else
			adbyby_close_step_status=$?
			[ "$adbyby_close_status" -ne 0 ] || adbyby_close_status=$adbyby_close_step_status
			logger -t "adbyby" "Adbyby DHCP service restart failed (status=$adbyby_close_step_status)."
		fi
	else
		logger -t "adbyby" "Skipping DHCP service restart because Adbyby DNS cleanup was incomplete."
	fi

	if [ "$adbyby_close_status" -ne 0 ]; then
		logger -t "adbyby" "Adbyby关闭清理不完整 (first status=$adbyby_close_status)。"
		return "$adbyby_close_status"
	fi
	logger -t "adbyby" "Adbyby已关闭。"
	return 0
}

adbyby_valid_md5()
{
	case "$1" in
		''|*[!0123456789abcdefABCDEF]*) return 1 ;;
	esac
	[ "${#1}" -eq 32 ]
}

adbyby_md5_file()
{
	[ -f "$1" ] && [ ! -L "$1" ] && [ -s "$1" ] || return 1
	adbyby_md5_output=$(md5sum "$1" 2>/dev/null) || return 1
	adbyby_md5_value=${adbyby_md5_output%% *}
	adbyby_valid_md5 "$adbyby_md5_value" || return 1
	printf '%s\n' "$adbyby_md5_value" | tr 'A-F' 'a-f'
}

adbyby_manifest_digest()
{
	adbyby_manifest_key="$1"
	adbyby_manifest_file="$2"
	sed -n "s/.*\"$adbyby_manifest_key\"[[:space:]]*:[[:space:]]*\"\\([[:xdigit:]]\\{32\\}\\)\".*/\\1/p" "$adbyby_manifest_file" |
		tr 'A-F' 'a-f'
}

adbyby_valid_https_url()
{
	adbyby_url="$1"
	[ -n "$adbyby_url" ] && [ "${#adbyby_url}" -le 2048 ] || return 1
	adbyby_url_lf='
'
	adbyby_url_cr=$(printf '\r')
	case "$adbyby_url" in
		https://*) ;;
		*) return 1 ;;
	esac
	case "$adbyby_url" in
		*' '*|*"$adbyby_url_lf"*|*"$adbyby_url_cr"*) return 1 ;;
	esac
	printf '%s\n' "$adbyby_url" | LC_ALL=C grep -Eq \
		'^https://([A-Za-z0-9]([A-Za-z0-9.-]*[A-Za-z0-9])?|\[[0-9A-Fa-f:]+\])(:[0-9]{1,5})?([/?#][!-~]*)?$' || return 1
	adbyby_url_authority="${adbyby_url#https://}"
	adbyby_url_authority="${adbyby_url_authority%%[/?#]*}"
	case "$adbyby_url_authority" in
		*..*|*.-*|*-.|.*|*.) return 1 ;;
	esac
}

adbyby_download_https_200()
{
	adbyby_download_url="$1"
	adbyby_download_file="$2"
	adbyby_download_max_bytes="${3:-16777216}"
	adbyby_valid_https_url "$adbyby_download_url" || return 1
	case "$adbyby_download_max_bytes" in
		''|*[!0123456789]*) return 1 ;;
	esac
	[ "$adbyby_download_max_bytes" -gt 0 ] &&
	[ "$adbyby_download_max_bytes" -le 16777216 ] || return 1
	[ -r "$ADBYBY_CA_BUNDLE" ] && [ -s "$ADBYBY_CA_BUNDLE" ] || return 1
	adbyby_download_status=$(curl --cacert "$ADBYBY_CA_BUNDLE" --proto '=https' \
		--fail --silent --show-error --connect-timeout 5 --max-time 30 \
		--retry 3 --limit-rate 512k --max-filesize "$adbyby_download_max_bytes" \
		--output "$adbyby_download_file" --write-out '%{http_code}' \
		"$adbyby_download_url") || return 1
	[ "$adbyby_download_status" = 200 ] || return 1
	adbyby_download_size=$(wc -c < "$adbyby_download_file" | awk '{print $1}') || return 1
	case "$adbyby_download_size" in ''|*[!0123456789]*) return 1 ;; esac
	[ "$adbyby_download_size" -le "$adbyby_download_max_bytes" ] &&
	[ -s "$adbyby_download_file" ]
}

adbyby_rules_cache_is_usable()
{
	[ -d "$PROG_PATH" ] && [ ! -L "$PROG_PATH" ] &&
	[ -d "$DATA_PATH" ] && [ ! -L "$DATA_PATH" ] &&
	[ -f "$DATA_PATH/lazy.txt" ] && [ ! -L "$DATA_PATH/lazy.txt" ] && [ -s "$DATA_PATH/lazy.txt" ] &&
	[ -f "$DATA_PATH/video.txt" ] && [ ! -L "$DATA_PATH/video.txt" ] && [ -s "$DATA_PATH/video.txt" ]
}

# Restore both rule files after an interrupted two-file publication.
# Allocate private staging directories with exclusive mkdir. The target
# BusyBox build deliberately omits optional temporary-file applets, so runtime
# staging must depend only on the base shell and filesystem primitives.
adbyby_create_private_stage_dir()
{
	adbyby_stage_parent="$1"
	adbyby_stage_prefix="$2"
	ADBYBY_PRIVATE_STAGE_DIR=""
	[ -n "$adbyby_stage_parent" ] && [ -n "$adbyby_stage_prefix" ] || return 1
	case "$adbyby_stage_prefix" in
		.|..|*/*|*[!a-zA-Z0-9._-]*) return 1 ;;
	esac
	[ -d "$adbyby_stage_parent" ] && [ ! -L "$adbyby_stage_parent" ] || return 1
	adbyby_stage_saved_umask=$(umask) || return 1
	umask 077 || return 1
	adbyby_stage_attempt=0
	while [ "$adbyby_stage_attempt" -lt 32 ]; do
		adbyby_stage_candidate="$adbyby_stage_parent/$adbyby_stage_prefix.$$.$adbyby_stage_attempt"
		if mkdir "$adbyby_stage_candidate" 2>/dev/null; then
			if chmod 0700 "$adbyby_stage_candidate"; then
				ADBYBY_PRIVATE_STAGE_DIR="$adbyby_stage_candidate"
				if umask "$adbyby_stage_saved_umask"; then return 0; fi
				rmdir "$adbyby_stage_candidate" 2>/dev/null || :
				ADBYBY_PRIVATE_STAGE_DIR=""
				return 1
			fi
			rmdir "$adbyby_stage_candidate" 2>/dev/null || :
			umask "$adbyby_stage_saved_umask" || return 1
			return 1
		fi
		if [ -e "$adbyby_stage_candidate" ] || [ -L "$adbyby_stage_candidate" ]; then
			adbyby_stage_attempt=$((adbyby_stage_attempt + 1))
			continue
		fi
		umask "$adbyby_stage_saved_umask" || return 1
		return 1
	done
	umask "$adbyby_stage_saved_umask" || return 1
	return 1
}

adbyby_discard_private_stage_dir()
{
	[ -n "$1" ] || return 0
	rm -rf "$1" || return $?
	if [ "$ADBYBY_PRIVATE_STAGE_DIR" = "$1" ]; then
		ADBYBY_PRIVATE_STAGE_DIR=""
	fi
}

adbyby_restore_managed_rule_file()
{
	local adbyby_restore_name="$1"
	local adbyby_restore_state="$2"
	local adbyby_restore_stage="$3"
	local adbyby_restore_target=""
	local adbyby_restore_backup=""
	local adbyby_restore_tmp=""
	local adbyby_restore_stage_dir=""

	case "$adbyby_restore_name" in
		lazy|video) ;;
		*) return 2 ;;
	esac
	case "$adbyby_restore_state" in
		present|absent) ;;
		*) return 1 ;;
	esac
	adbyby_restore_target="$DATA_PATH/$adbyby_restore_name.txt"
	if [ "$adbyby_restore_state" = "present" ]; then
		adbyby_restore_backup="$adbyby_restore_stage/$adbyby_restore_name.previous"
		[ -f "$adbyby_restore_backup" ] && [ ! -L "$adbyby_restore_backup" ] || return 1
		if [ -e "$adbyby_restore_target" ] || [ -L "$adbyby_restore_target" ]; then
			[ -f "$adbyby_restore_target" ] && [ ! -L "$adbyby_restore_target" ] || return 1
		fi
		adbyby_create_private_stage_dir "$DATA_PATH" ".$adbyby_restore_name.restore" || return 1
		adbyby_restore_stage_dir="$ADBYBY_PRIVATE_STAGE_DIR"
		adbyby_restore_tmp="$adbyby_restore_stage_dir/restore"
		: > "$adbyby_restore_tmp" || {
			adbyby_discard_private_stage_dir "$adbyby_restore_stage_dir" || :
			return 1
		}
		if ! cp -p "$adbyby_restore_backup" "$adbyby_restore_tmp"; then
			adbyby_discard_private_stage_dir "$adbyby_restore_stage_dir" || :
			return 1
		fi
		if ! mv -f "$adbyby_restore_tmp" "$adbyby_restore_target"; then
			adbyby_discard_private_stage_dir "$adbyby_restore_stage_dir" || :
			return 1
		fi
		adbyby_discard_private_stage_dir "$adbyby_restore_stage_dir" || return 1
	else
		if [ -e "$adbyby_restore_target" ] || [ -L "$adbyby_restore_target" ]; then
			[ -f "$adbyby_restore_target" ] && [ ! -L "$adbyby_restore_target" ] || return 1
			rm -f "$adbyby_restore_target" || return 1
		fi
	fi
	return 0
}

# The marker is published only after both previous files have been backed up.
# Recovery is idempotent: backups are copied (never consumed) until both files
# are restored and the marker can be removed.
adbyby_recover_managed_rules()
{
	local adbyby_recovery_marker="$DATA_PATH/.rules-transaction"
	local adbyby_recovery_stage=""
	local adbyby_recovery_name=""
	local adbyby_recovery_state=""
	local adbyby_recovery_uid=""
	local adbyby_recovery_info=""
	local adbyby_recovery_suffix=""
	local adbyby_recovery_pid=""
	local adbyby_recovery_attempt=""

	[ -d "$PROG_PATH" ] && [ ! -L "$PROG_PATH" ] &&
	[ -d "$DATA_PATH" ] && [ ! -L "$DATA_PATH" ] || return 1
	if [ ! -e "$adbyby_recovery_marker" ] && [ ! -L "$adbyby_recovery_marker" ]; then
		return 0
	fi
	[ -f "$adbyby_recovery_marker" ] && [ ! -L "$adbyby_recovery_marker" ] && [ -r "$adbyby_recovery_marker" ] || return 1
	adbyby_recovery_uid=$(id -u) || return 1
	adbyby_recovery_info=$(stat -c '%u %a %h' "$adbyby_recovery_marker") || return 1
	set -- $adbyby_recovery_info
	[ "$#" -eq 3 ] && [ "$1" = "$adbyby_recovery_uid" ] &&
	[ "$2" = 600 ] && [ "$3" = 1 ] || return 1

	adbyby_recovery_stage=$(cat "$adbyby_recovery_marker") || return 1
	adbyby_recovery_suffix=${adbyby_recovery_stage#/tmp/adbyby-rules.}
	[ "$adbyby_recovery_suffix" != "$adbyby_recovery_stage" ] || return 1
	adbyby_recovery_pid=${adbyby_recovery_suffix%%.*}
	adbyby_recovery_attempt=${adbyby_recovery_suffix#*.}
	case "$adbyby_recovery_pid" in
		''|0*|*[!0123456789]*) return 1 ;;
	esac
	case "$adbyby_recovery_attempt" in
		0|[1-9]|[12][0-9]|3[01]) ;;
		*) return 1 ;;
	esac
	[ "$adbyby_recovery_stage" = "/tmp/adbyby-rules.$adbyby_recovery_pid.$adbyby_recovery_attempt" ] || return 1
	[ -d "$adbyby_recovery_stage" ] && [ ! -L "$adbyby_recovery_stage" ] || return 1
	adbyby_recovery_info=$(stat -c '%u %a' "$adbyby_recovery_stage") || return 1
	set -- $adbyby_recovery_info
	[ "$#" -eq 2 ] && [ "$1" = "$adbyby_recovery_uid" ] && [ "$2" = 700 ] || return 1

	for adbyby_recovery_name in lazy video; do
		[ -f "$adbyby_recovery_stage/$adbyby_recovery_name.state" ] &&
		[ ! -L "$adbyby_recovery_stage/$adbyby_recovery_name.state" ] || return 1
		adbyby_recovery_state=$(cat "$adbyby_recovery_stage/$adbyby_recovery_name.state") || return 1
		adbyby_restore_managed_rule_file "$adbyby_recovery_name" "$adbyby_recovery_state" "$adbyby_recovery_stage" || return 1
	done

	rm -f "$adbyby_recovery_marker" || return 1
	rm -rf "$adbyby_recovery_stage" || return 1
	if [ "$ADBYBY_PRIVATE_STAGE_DIR" = "$adbyby_recovery_stage" ]; then
		ADBYBY_PRIVATE_STAGE_DIR=""
	fi
	return 0
}

# Stage and verify both upstream lists privately. Each published file uses an
# atomic same-filesystem rename; a failed second rename rolls back the first.
adbyby_refresh_managed_rules()
(
	umask 077
	[ -d "$PROG_PATH" ] && [ ! -L "$PROG_PATH" ] &&
	[ -d "$DATA_PATH" ] && [ ! -L "$DATA_PATH" ] || return 1
	adbyby_recover_managed_rules || {
		logger -t "adbyby" "发现未完成的规则发布事务，但无法安全恢复；拒绝继续。"
		return 1
	}
	for adbyby_target in "$DATA_PATH/lazy.txt" "$DATA_PATH/video.txt"; do
		if [ -e "$adbyby_target" ] || [ -L "$adbyby_target" ]; then
			[ -f "$adbyby_target" ] && [ ! -L "$adbyby_target" ] || return 1
		fi
	done

	adbyby_create_private_stage_dir /tmp adbyby-rules || return 1
	adbyby_stage_dir="$ADBYBY_PRIVATE_STAGE_DIR"
	adbyby_keep_stage=0
	trap '
		if [ -e "$DATA_PATH/.rules-transaction" ] || [ -L "$DATA_PATH/.rules-transaction" ]; then
			if ! adbyby_recover_managed_rules; then
				adbyby_keep_stage=1
				logger -t "adbyby" "规则事务恢复失败，保留日志和恢复文件。"
			fi
		fi
		if [ "$adbyby_keep_stage" -eq 0 ]; then rm -rf "$adbyby_stage_dir"; fi
	' 0
	trap 'exit 1' HUP INT TERM

	adbyby_lazy_local=$(adbyby_md5_file "$DATA_PATH/lazy.txt" 2>/dev/null) || adbyby_lazy_local=""
	adbyby_video_local=$(adbyby_md5_file "$DATA_PATH/video.txt" 2>/dev/null) || adbyby_video_local=""
	adbyby_cache_ok=0
	if adbyby_rules_cache_is_usable &&
	   adbyby_valid_md5 "$adbyby_lazy_local" && adbyby_valid_md5 "$adbyby_video_local"; then
		adbyby_cache_ok=1
	fi

	if ! adbyby_download_https_200 \
		"https://adbyby.coding.net/p/xwhyc-rules/d/xwhyc-rules/git/raw/master/md5.json" \
		"$adbyby_stage_dir/md5.json"; then
		if [ "$adbyby_cache_ok" -eq 1 ]; then
			logger -t "adbyby" "规则清单下载或HTTPS校验失败，保留现有规则。"
			return 0
		fi
		logger -t "adbyby" "规则清单不可用且本地规则不完整，拒绝继续。"
		return 1
	fi

	adbyby_lazy_online=$(adbyby_manifest_digest lazy "$adbyby_stage_dir/md5.json")
	adbyby_video_online=$(adbyby_manifest_digest video "$adbyby_stage_dir/md5.json")
	if ! adbyby_valid_md5 "$adbyby_lazy_online" ||
	   ! adbyby_valid_md5 "$adbyby_video_online"; then
		if [ "$adbyby_cache_ok" -eq 1 ]; then
			logger -t "adbyby" "规则清单格式或摘要无效，保留现有规则。"
			return 0
		fi
		logger -t "adbyby" "规则清单格式无效且本地规则不完整，拒绝继续。"
		return 1
	fi

	if [ "$adbyby_lazy_online" = "$adbyby_lazy_local" ] &&
	   [ "$adbyby_video_online" = "$adbyby_video_local" ]; then
		logger -t "adbyby" "规则摘要一致，无需下载。"
		return 0
	fi

	if ! adbyby_download_https_200 \
		"https://adbyby.coding.net/p/xwhyc-rules/d/xwhyc-rules/git/raw/master/lazy.txt" \
		"$adbyby_stage_dir/lazy.next" ||
	   ! adbyby_download_https_200 \
		"https://adbyby.coding.net/p/xwhyc-rules/d/xwhyc-rules/git/raw/master/video.txt" \
		"$adbyby_stage_dir/video.next"; then
		if [ "$adbyby_cache_ok" -eq 1 ]; then
			logger -t "adbyby" "规则文件下载失败，保留现有规则。"
			return 0
		fi
		logger -t "adbyby" "规则文件下载失败且本地规则不完整，拒绝继续。"
		return 1
	fi

	adbyby_lazy_downloaded=$(adbyby_md5_file "$adbyby_stage_dir/lazy.next" 2>/dev/null) || adbyby_lazy_downloaded=""
	adbyby_video_downloaded=$(adbyby_md5_file "$adbyby_stage_dir/video.next" 2>/dev/null) || adbyby_video_downloaded=""
	if [ "$adbyby_lazy_downloaded" != "$adbyby_lazy_online" ] ||
	   [ "$adbyby_video_downloaded" != "$adbyby_video_online" ]; then
		if [ "$adbyby_cache_ok" -eq 1 ]; then
			logger -t "adbyby" "规则下载摘要不匹配，拒绝发布并保留旧规则。"
			return 0
		fi
		logger -t "adbyby" "规则下载摘要不匹配且无可用旧规则，拒绝继续。"
		return 1
	fi

	# Back up the full pair and publish a recovery marker before the first rename.
	[ ! -e "$DATA_PATH/.rules-transaction" ] && [ ! -L "$DATA_PATH/.rules-transaction" ] || return 1
	for adbyby_rule_name in lazy video; do
		if [ -e "$DATA_PATH/$adbyby_rule_name.txt" ] || [ -L "$DATA_PATH/$adbyby_rule_name.txt" ]; then
			[ -f "$DATA_PATH/$adbyby_rule_name.txt" ] && [ ! -L "$DATA_PATH/$adbyby_rule_name.txt" ] || return 1
			cp -p "$DATA_PATH/$adbyby_rule_name.txt" "$adbyby_stage_dir/$adbyby_rule_name.previous" || return 1
			printf 'present\n' > "$adbyby_stage_dir/$adbyby_rule_name.state" || return 1
		else
			printf 'absent\n' > "$adbyby_stage_dir/$adbyby_rule_name.state" || return 1
		fi
	done
	printf '%s\n' "$adbyby_stage_dir" > "$adbyby_stage_dir/transaction.next" || return 1
	chmod 0600 "$adbyby_stage_dir/transaction.next" || return 1
	mv -f "$adbyby_stage_dir/transaction.next" "$DATA_PATH/.rules-transaction" || return 1

	if ! mv -f "$adbyby_stage_dir/lazy.next" "$DATA_PATH/lazy.txt"; then
		logger -t "adbyby" "lazy规则原子发布失败，将通过恢复日志还原规则对。"
		return 1
	fi
	if ! mv -f "$adbyby_stage_dir/video.next" "$DATA_PATH/video.txt"; then
		logger -t "adbyby" "video规则原子发布失败，将通过恢复日志还原规则对。"
		return 1
	fi
	# The marker is the commit point; a failed removal triggers pair restoration.
	rm -f "$DATA_PATH/.rules-transaction" || return 1

	if ! printf '%s\n' "$(date '+%Y-%m-%d %H:%M:%S')" > "$PROG_PATH/adbyby.updated"; then
		logger -t "adbyby" "规则已发布，但更新时间文件写入失败。"
	fi
	logger -t "adbyby" "规则文件已通过HTTPS和MD5校验并发布。"
	return 0
)

adbyby_user_rules_cache_is_usable()
{
	[ -d "$PROG_PATH" ] && [ ! -L "$PROG_PATH" ] &&
	[ -d "$DATA_PATH" ] && [ ! -L "$DATA_PATH" ] &&
	[ -f "$DATA_PATH/user.txt" ] && [ ! -L "$DATA_PATH/user.txt" ] &&
	[ -s "$DATA_PATH/user.txt" ]
}

adbyby_prepare_user_rules()
{
	(
		umask 077
		adbyby_prepare_user_rules_transaction
	)
}

adbyby_prepare_user_rules_transaction()
{
	[ -d "$PROG_PATH" ] && [ ! -L "$PROG_PATH" ] &&
	[ -d "$DATA_PATH" ] && [ ! -L "$DATA_PATH" ] || return 1
	if [ -e "$DATA_PATH/user.txt" ] || [ -L "$DATA_PATH/user.txt" ]; then
		[ -f "$DATA_PATH/user.txt" ] && [ ! -L "$DATA_PATH/user.txt" ] || return 1
	fi

	adbyby_create_private_stage_dir /tmp adbyby-user-rules || return 1
	adbyby_user_stage_dir="$ADBYBY_PRIVATE_STAGE_DIR"
	trap 'rm -rf "$adbyby_user_stage_dir"' 0
	trap 'exit 1' HUP INT TERM
	: > "$adbyby_user_stage_dir/user.next" || return 1

	if [ "$adbyby_rules_x" = "1" ]; then
		adbyby_user_rules_count=$(nvram get adbybyrules_staticnum_x 2>/dev/null) || return $?
		case "$adbyby_user_rules_count" in
			'') adbyby_user_rules_count=0 ;;
			*[!0123456789]*)
				logger -t "adbyby" "第三方规则数量无效，拒绝覆盖现有规则。"
				if adbyby_user_rules_cache_is_usable; then return 0; else return 1; fi
				;;
		esac
		# Strip leading zeroes before numeric comparison. A long decimal NVRAM
		# value must never make test(1) overflow and fall through as "not > 32".
		while [ "${adbyby_user_rules_count#0}" != "$adbyby_user_rules_count" ]; do
			adbyby_user_rules_count=${adbyby_user_rules_count#0}
		done
		[ -n "$adbyby_user_rules_count" ] || adbyby_user_rules_count=0
		if [ "${#adbyby_user_rules_count}" -gt 2 ] ||
		   [ "$adbyby_user_rules_count" -gt 32 ]; then
			logger -t "adbyby" "第三方规则数量超过安全上限，拒绝覆盖现有规则。"
			if adbyby_user_rules_cache_is_usable; then return 0; else return 1; fi
		fi

		adbyby_user_rule_index=0
		while [ "$adbyby_user_rule_index" -lt "$adbyby_user_rules_count" ]; do
			adbyby_user_rule_url=$(nvram get "adbybyrules_x$adbyby_user_rule_index" 2>/dev/null) || return $?
			adbyby_user_rule_enabled=$(nvram get "adbybyrules_road_x$adbyby_user_rule_index" 2>/dev/null) || return $?
			case "$adbyby_user_rule_enabled" in
				''|0) ;;
				*)
					adbyby_user_rule_raw="$adbyby_user_stage_dir/rule-$adbyby_user_rule_index.raw"
					adbyby_user_rule_uncommented="$adbyby_user_stage_dir/rule-$adbyby_user_rule_index.uncommented"
					adbyby_user_rule_filtered="$adbyby_user_stage_dir/rule-$adbyby_user_rule_index.filtered"
					adbyby_user_rule_sorted="$adbyby_user_stage_dir/rule-$adbyby_user_rule_index.sorted"
					if ! adbyby_download_https_200 "$adbyby_user_rule_url" "$adbyby_user_rule_raw" 1048576; then
						logger -t "adbyby" "第三方规则下载或校验失败，保留上一次完整规则。"
						if adbyby_user_rules_cache_is_usable; then return 0; else return 1; fi
					fi
					# Do not let a later successful command hide a partial read/filter failure.
					if grep -v '^!' "$adbyby_user_rule_raw" > "$adbyby_user_rule_uncommented"; then :; else
						logger -t "adbyby" "第三方规则读取或注释过滤失败，保留上一次完整规则。"
						if adbyby_user_rules_cache_is_usable; then return 0; else return 1; fi
					fi
					if grep -E '^(@@\\||\\||[[:alnum:]])' "$adbyby_user_rule_uncommented" > "$adbyby_user_rule_filtered"; then :; else
						logger -t "adbyby" "第三方规则格式过滤失败，保留上一次完整规则。"
						if adbyby_user_rules_cache_is_usable; then return 0; else return 1; fi
					fi
					if sort -u "$adbyby_user_rule_filtered" > "$adbyby_user_rule_sorted"; then :; else
						logger -t "adbyby" "第三方规则排序失败，保留上一次完整规则。"
						if adbyby_user_rules_cache_is_usable; then return 0; else return 1; fi
					fi
					if [ ! -s "$adbyby_user_rule_sorted" ]; then
						logger -t "adbyby" "第三方规则内容为空或格式不受支持，保留上一次完整规则。"
						if adbyby_user_rules_cache_is_usable; then return 0; else return 1; fi
					fi
					cat "$adbyby_user_rule_sorted" >> "$adbyby_user_stage_dir/user.next" || return 1
					;;
			esac
			adbyby_user_rule_index=$((adbyby_user_rule_index + 1))
		done
	fi

	if [ -f "$PROG_PATH/rules.txt" ] && [ ! -L "$PROG_PATH/rules.txt" ]; then
		adbyby_base_rules_uncommented="$adbyby_user_stage_dir/base.uncommented"
		adbyby_base_rules_filtered="$adbyby_user_stage_dir/base.filtered"
		if grep -v '^!' "$PROG_PATH/rules.txt" > "$adbyby_base_rules_uncommented"; then :; else
			adbyby_filter_status=$?
			[ "$adbyby_filter_status" -eq 1 ] || return "$adbyby_filter_status"
		fi
		if grep -v '^
	chmod 0644 "$adbyby_user_stage_dir/user.next" || return 1
	if ! mv -f "$adbyby_user_stage_dir/user.next" "$DATA_PATH/user.txt"; then
		logger -t "adbyby" "第三方规则发布失败，保留上一次完整规则。"
		return 1
	fi
	rm -f "$DATA_PATH/user.bin"
	return 0
}

add_rules()
{
	logger -t "adbyby" "正在检查规则是否需要更新!"
	rm -f /tmp/adbyby/data/*.bak

	if ! adbyby_refresh_managed_rules; then
		logger -t "adbyby" "规则校验或发布失败，停止规则处理。"
		return 1
	fi
	logger -t "adbyby" "Adbyby规则更新检查完成"
	nvram set adbyby_ltime=$(head -1 "$DATA_PATH/lazy.txt" | awk -F' ' '{print $3,$4}')
	nvram set adbyby_vtime=$(head -1 "$DATA_PATH/video.txt" | awk -F' ' '{print $3,$4}')

	#nvram set adbyby_rules=`grep -v '^!' /tmp/adbyby/data/rules.txt | wc -l`

	#nvram set adbyby_utime=`cat /tmp/adbyby.updated 2>/dev/null`
	grep -v '^!' /etc/storage/adbyby_rules.sh | grep -v "^$" > $PROG_PATH/rules.txt
	grep -v '^!' /etc/storage/adbyby_blockip.sh | grep -v "^$" > $PROG_PATH/blockip.conf
	grep -v '^!' /etc/storage/adbyby_adblack.sh | grep -v "^$" > $PROG_PATH/adblack.conf
	grep -v '^!' /etc/storage/adbyby_adesc.sh | grep -v "^$" > $PROG_PATH/adesc.conf
	grep -v '^!' /etc/storage/adbyby_adhost.sh | grep -v "^$" > $PROG_PATH/adhost.conf
	logger -t "adbyby" "正在处理规则..."
	if ! adbyby_prepare_user_rules; then
		logger -t "adbyby" "第三方规则无法安全更新且没有可用缓存，停止规则处理。"
		return 1
	fi
	nvram set adbyby_user="$(wc -l < "$DATA_PATH/user.txt")"
}


add_cron()
{
	case "$http_username" in
		''|.|..|*/*)
			logger -t "adbyby" "Adbyby cron用户名无效。"
			return 1
			;;
	esac
	adbyby_cron_dir="/etc/storage/cron/crontabs"
	mkdir -p "$adbyby_cron_dir" || return 1
	[ -d "$adbyby_cron_dir" ] && [ ! -L "$adbyby_cron_dir" ] || return 1
	adbyby_cron_file="$adbyby_cron_dir/$http_username"
	[ ! -L "$adbyby_cron_file" ] || return 1
	if [ ! -e "$adbyby_cron_file" ]; then
		( umask 077; : > "$adbyby_cron_file" ) || return 1
	fi
	[ -f "$adbyby_cron_file" ] || return 1

	case "$adbyby_update" in
		0)
			case "$adbyby_update_hour" in ''|*[!0123456789]*) return 1 ;; esac
			case "$adbyby_update_min" in ''|*[!0123456789]*) return 1 ;; esac
			[ "$adbyby_update_hour" -le 23 ] && [ "$adbyby_update_min" -le 59 ] || return 1
			sed -i '/adbyby/d' "$adbyby_cron_file" || return 1
			printf '%s\n' "$adbyby_update_min $adbyby_update_hour * * * /bin/sh /usr/bin/adbyby.sh G >/dev/null 2>&1" >> "$adbyby_cron_file" || return 1
			logger -t "adbyby" "设置每天$adbyby_update_hour时$adbyby_update_min分，自动更新规则！"
			;;
		1)
			case "$adbyby_update_hour" in ''|*[!0123456789]*) return 1 ;; esac
			case "$adbyby_update_min" in ''|*[!0123456789]*) return 1 ;; esac
			[ "$adbyby_update_hour" -ge 1 ] && [ "$adbyby_update_hour" -le 23 ] &&
			[ "$adbyby_update_min" -ge 1 ] && [ "$adbyby_update_min" -le 59 ] || return 1
			sed -i '/adbyby/d' "$adbyby_cron_file" || return 1
			printf '%s\n' "*/$adbyby_update_min */$adbyby_update_hour * * * /bin/sh /usr/bin/adbyby.sh G >/dev/null 2>&1" >> "$adbyby_cron_file" || return 1
			logger -t "adbyby" "设置每隔$adbyby_update_hour时$adbyby_update_min分，自动更新规则！"
			;;
		2)
			sed -i '/adbyby/d' "$adbyby_cron_file" || return 1
			;;
		*)
			logger -t "adbyby" "Adbyby cron更新模式无效。"
			return 1
			;;
	esac
	return 0
}

del_cron()
{
	sed -i '/adbyby/d' /etc/storage/cron/crontabs/$http_username
}

adbyby_cleanup_blockip_stage()
{
	adbyby_blockip_cleanup_status=0
	if [ -n "$adbyby_blockip_file" ]; then
		if rm -f "$adbyby_blockip_file"; then
			adbyby_blockip_file=""
		else
			adbyby_blockip_cleanup_status=$?
		fi
	fi
	if [ -n "$adbyby_blockip_set" ]; then
		if ipset -! destroy "$adbyby_blockip_set" >/dev/null 2>&1; then
			adbyby_blockip_set=""
		else
			adbyby_blockip_cleanup_step_status=$?
			[ "$adbyby_blockip_cleanup_status" -ne 0 ] || adbyby_blockip_cleanup_status=$adbyby_blockip_cleanup_step_status
		fi
	fi
	if [ -n "$adbyby_blockip_stage_dir" ] && [ -z "$adbyby_blockip_set" ]; then
		if rm -rf "$adbyby_blockip_stage_dir"; then
			if [ "$ADBYBY_PRIVATE_STAGE_DIR" = "$adbyby_blockip_stage_dir" ]; then ADBYBY_PRIVATE_STAGE_DIR=""; fi
			adbyby_blockip_stage_dir=""
		else
			adbyby_blockip_cleanup_step_status=$?
			[ "$adbyby_blockip_cleanup_status" -ne 0 ] || adbyby_blockip_cleanup_status=$adbyby_blockip_cleanup_step_status
		fi
	fi
	return "$adbyby_blockip_cleanup_status"
}

# Build a complete replacement off-line, then atomically exchange the set
# referenced by the live iptables rules. A failed parse/restore never mutates
# the current blockip inventory.
adbyby_refresh_blockip_set()
{
	adbyby_blockip_set=""
	adbyby_blockip_file=""
	adbyby_blockip_stage_dir=""
	adbyby_create_private_stage_dir /tmp adbyby-blockip || return 1
	adbyby_blockip_stage_dir="$ADBYBY_PRIVATE_STAGE_DIR"
	adbyby_blockip_file="$adbyby_blockip_stage_dir/blockip.restore"
	: > "$adbyby_blockip_file" || {
		adbyby_cleanup_blockip_stage || :
		return 1
	}
	adbyby_blockip_set=$(basename "$adbyby_blockip_stage_dir" | sed 's/-/_/g; s/\./_/g') || {
		adbyby_cleanup_blockip_stage || :
		return 1
	}
	[ -n "$adbyby_blockip_set" ] || {
		adbyby_cleanup_blockip_stage || :
		return 1
	}
	if ! chmod 600 "$adbyby_blockip_file" ||
	   ! awk -v set="$adbyby_blockip_set" '!/^$/&&!/^#/{printf("add %s %s\n",set,$0)}' "$PROG_PATH/blockip.conf" > "$adbyby_blockip_file"; then
		adbyby_cleanup_blockip_stage
		return 1
	fi
	if ! ipset -! destroy "$adbyby_blockip_set" >/dev/null 2>&1 ||
	   ! ipset create "$adbyby_blockip_set" hash:net family inet hashsize 1024 maxelem 65536; then
		adbyby_cleanup_blockip_stage
		return 1
	fi
	if ! ipset -! restore < "$adbyby_blockip_file" 2>/dev/null; then
		adbyby_cleanup_blockip_stage
		return 1
	fi
	if ! rm -f "$adbyby_blockip_file"; then
		adbyby_cleanup_blockip_stage
		return 1
	fi
	adbyby_blockip_file=""

	if ipset list blockip >/dev/null 2>&1; then
		# ipset swap preserves existing kernel references to the stable name.
		if ! ipset swap "$adbyby_blockip_set" blockip; then
			adbyby_cleanup_blockip_stage
			return 1
		fi
		# The staging name now owns the old, unreferenced set.
		if ! ipset destroy "$adbyby_blockip_set"; then
			logger -t "adbyby" "blockip已刷新，但旧集合清理失败：$adbyby_blockip_set"
			# Keep the private stage directory so a later refresh cannot reuse
			# an ipset name whose previous destroy failed.
			adbyby_blockip_stage_dir=""
			return 0
		fi
		adbyby_blockip_set=""
	else
		# Cold boot: no stable set exists yet, so publish the complete staged set.
		if ! ipset rename "$adbyby_blockip_set" blockip; then
			adbyby_cleanup_blockip_stage
			return 1
		fi
		adbyby_blockip_set=""
	fi
	if ! adbyby_discard_private_stage_dir "$adbyby_blockip_stage_dir"; then
		logger -t "adbyby" "blockip私有暂存目录清理失败。"
		return 1
	fi
	adbyby_blockip_stage_dir=""
	return 0
}

# Snapshot and validate the per-client rule count before changing firewall state.
# An empty NVRAM key is the legacy zero-entry default; backend errors and
# out-of-range/malformed values must not silently disable configured policy.
adbyby_read_static_ip_rules_count()
{
	adbyby_static_ip_rules_count=0
	case "$adbyby_ip_x" in
		1) ;;
		''|0) return 0 ;;
		*)
			logger -t "adbyby" "内网IP过滤开关值无效，拒绝修改防火墙。"
			return 22
			;;
	esac

	if adbyby_static_ip_rules_count=$(nvram get adbybyip_staticnum_x); then
		:
	else
		adbyby_static_ip_read_status=$?
		logger -t "adbyby" "无法读取内网IP规则数量 (status=$adbyby_static_ip_read_status)。"
		return "$adbyby_static_ip_read_status"
	fi

	case "$adbyby_static_ip_rules_count" in
		'') adbyby_static_ip_rules_count=0 ;;
		*[!0123456789]*)
			logger -t "adbyby" "内网IP规则数量无效，拒绝修改防火墙。"
			return 22
			;;
	esac
	while [ "${adbyby_static_ip_rules_count#0}" != "$adbyby_static_ip_rules_count" ]; do
		adbyby_static_ip_rules_count=${adbyby_static_ip_rules_count#0}
	done
	[ -n "$adbyby_static_ip_rules_count" ] || adbyby_static_ip_rules_count=0
	if [ "${#adbyby_static_ip_rules_count}" -gt 2 ] ||
	   [ "$adbyby_static_ip_rules_count" -gt "$ADBYBY_MAX_STATIC_IP_RULES" ]; then
		logger -t "adbyby" "内网IP规则数量超过安全上限$ADBYBY_MAX_STATIC_IP_RULES，拒绝修改防火墙。"
		return 22
	fi
	return 0
}

ip_rule()
{
	# add_rule() snapshots and validates the count before creating the chain.
	num="$adbyby_static_ip_rules_count"
	ipset -! -N adbyby_esc hash:ip || return 1
	$ipt_n -A ADBYBY -m set --match-set adbyby_esc dst -j RETURN || return 1
	if [ "$num" -gt 0 ]; then
		logger -t "adbyby" "设置内网IP过滤控制"
		i=1
		while [ "$i" -le "$num" ]; do
			j=$((i - 1))
			ip=$(nvram get "adbybyip_ip_x$j") || return $?
			mode=$(nvram get "adbybyip_ip_road_x$j") || return $?
			[ -n "$ip" ] || return 1
			case "$mode" in
				0)
					$ipt_n -A ADBYBY -s "$ip" -j RETURN || return 1
					logger -t "adbyby" "忽略$ip走AD过滤。"
					;;
				1)
					$ipt_n -A ADBYBY -s "$ip" -p tcp -j REDIRECT --to-ports 8118 || return 1
					$ipt_n -A ADBYBY -s "$ip" -j RETURN || return 1
					logger -t "adbyby" "设置$ip走全局过滤。"
					;;
				2)
					ipset -! -N adbyby_wan hash:ip || return 1
					$ipt_n -A ADBYBY -m set --match-set adbyby_wan dst -s "$ip" -p tcp -j REDIRECT --to-ports 8118 || return 1
					adbyby_publish_wan_dnsmasq_fragment || return 1
					logger -t "adbyby" "设置$ip走Plus+过滤。"
					;;
				*)
					return 1
					;;
			esac
			i=$((i + 1))
		done
	fi

	case "$wan_mode" in
	0)
		$ipt_n -A ADBYBY -p tcp -j REDIRECT --to-ports 8118 || return 1
		;;
	1)
		ipset -! -N adbyby_wan hash:ip || return 1
		$ipt_n -A ADBYBY -m set --match-set adbyby_wan dst -p tcp -j REDIRECT --to-ports 8118 || return 1
		;;
	2)
		$ipt_n -A ADBYBY -d 0.0.0.0/24 -j RETURN || return 1
		;;
	*)
		return 1
		;;
	esac

	# Refresh the stable set through an off-line replacement so removed
	# entries do not survive a firewall rebuild.
	adbyby_refresh_blockip_set || return 1
	iptables -I FORWARD -m set --match-set blockip dst -j DROP || return 1
	iptables -I OUTPUT -m set --match-set blockip dst -j DROP || return 1
}

# Root writes must never follow a managed-fragment symlink or write through a
# hard link. Validate the existing leaf, then atomically replace it from a
# private stage on the same filesystem.
adbyby_dnsmasq_output_is_replaceable()
{
	adbyby_dnsmasq_output_path="$1"
	[ -n "$adbyby_dnsmasq_output_path" ] || return 1
	[ ! -L "$adbyby_dnsmasq_output_path" ] || return 1
	[ ! -e "$adbyby_dnsmasq_output_path" ] || [ -f "$adbyby_dnsmasq_output_path" ]
}

adbyby_publish_dnsmasq_stage()
{
	adbyby_dnsmasq_stage_file="$1"
	adbyby_dnsmasq_target_file="$2"
	[ -n "$adbyby_dnsmasq_stage_file" ] && [ -n "$adbyby_dnsmasq_target_file" ] || return 1
	[ -f "$adbyby_dnsmasq_stage_file" ] && [ ! -L "$adbyby_dnsmasq_stage_file" ] || return 1
	adbyby_dnsmasq_output_is_replaceable "$adbyby_dnsmasq_target_file" || return 1
	chmod 0644 "$adbyby_dnsmasq_stage_file" || return 1
	mv -f "$adbyby_dnsmasq_stage_file" "$adbyby_dnsmasq_target_file" || return 1
}

adbyby_discard_dnsmasq_stage()
{
	[ -n "$1" ] || return 0
	rm -rf "$1" || return $?
	if [ "$ADBYBY_PRIVATE_STAGE_DIR" = "$1" ]; then ADBYBY_PRIVATE_STAGE_DIR=""; fi
}

# Per-client Plus+ routing needs the WAN ipset fragment even when global
# routing mode is not Plus+. Never redirect into the persistent final path.
adbyby_publish_wan_dnsmasq_fragment()
{
	mkdir -p "$ADBYBY_DNSMASQ_AD_DIR" || return 1
	[ -d "$ADBYBY_DNSMASQ_AD_DIR" ] && [ ! -L "$ADBYBY_DNSMASQ_AD_DIR" ] || return 1
	[ -f "$PROG_PATH/adhost.conf" ] && [ ! -L "$PROG_PATH/adhost.conf" ] || return 1
	adbyby_dnsmasq_output_is_replaceable "$WAN_FILE" || return 1
	adbyby_create_private_stage_dir "$ADBYBY_DNSMASQ_AD_DIR" .adbyby-config || return 1
	adbyby_wan_stage_dir="$ADBYBY_PRIVATE_STAGE_DIR"
if ! awk '!/^$/&&!/^#/{printf("ipset=/%s/'"adbyby_wan"'\n",$0)}' "$PROG_PATH/adhost.conf" > "$adbyby_wan_stage_dir/03-adbyby-ipset.conf"; then
		adbyby_discard_dnsmasq_stage "$adbyby_wan_stage_dir" || logger -t "adbyby" "无法清理WAN规则暂存目录。"
		return 1
	fi
	if ! adbyby_publish_dnsmasq_stage "$adbyby_wan_stage_dir/03-adbyby-ipset.conf" "$WAN_FILE"; then
		adbyby_discard_dnsmasq_stage "$adbyby_wan_stage_dir" || logger -t "adbyby" "无法清理WAN规则暂存目录。"
		return 1
	fi
	adbyby_discard_dnsmasq_stage "$adbyby_wan_stage_dir"
}

add_dns()
{
	mkdir -p "$ADBYBY_DNSMASQ_AD_DIR" || return 1
	[ -d "$ADBYBY_DNSMASQ_AD_DIR" ] && [ ! -L "$ADBYBY_DNSMASQ_AD_DIR" ] || {
		logger -t "adbyby" "Adbyby dnsmasq配置目录不安全。"
		return 1
	}
	mkdir -p /tmp/dnsmasq.d || return 1
	if ! anti_ad; then
		# Optional download/validation failures are harmless only after the
		# persistent include path is absent. Never reload dnsmasq with an
		# untrusted file, symlink or unexpected directory still in that path.
		if [ -e "$ADBYBY_ANTI_AD_FILE" ] || [ -L "$ADBYBY_ANTI_AD_FILE" ]; then
			logger -t "adbyby" "无法安全清理anti_AD规则目标，取消dnsmasq配置更新。"
			return 1
		fi
		logger -t "adbyby" "anti_AD不可用，继续处理其他dnsmasq规则。"
	fi
	block_ios=$(nvram get block_ios) || return 1
	block_douyin=$(nvram get block_douyin) || return 1

	adbyby_dnsmasq_esc_target="$ADBYBY_DNSMASQ_AD_DIR/06-dnsmasq.esc"
	adbyby_dnsmasq_black_target="$ADBYBY_DNSMASQ_AD_DIR/07-dnsmasq.black"
	adbyby_dnsmasq_douyin_target="$ADBYBY_DNSMASQ_AD_DIR/08-dnsmasq.douyin"
	adbyby_dnsmasq_output_is_replaceable "$adbyby_dnsmasq_esc_target" &&
		adbyby_dnsmasq_output_is_replaceable "$adbyby_dnsmasq_black_target" || {
		logger -t "adbyby" "Adbyby dnsmasq规则目标不是安全的普通文件。"
		return 1
	}
	if [ "$block_douyin" = "1" ]; then
		adbyby_dnsmasq_output_is_replaceable "$adbyby_dnsmasq_douyin_target" || {
			logger -t "adbyby" "Douyin dnsmasq规则目标不是安全的普通文件。"
			return 1
		}
	fi
	if [ "$wan_mode" = "1" ]; then
		adbyby_dnsmasq_output_is_replaceable "$WAN_FILE" || {
			logger -t "adbyby" "WAN dnsmasq规则目标不是安全的普通文件。"
			return 1
		}
	fi
	[ ! -L "$ADBYBY_HOSTS_CONFIG_FILE" ] && [ -f "$ADBYBY_HOSTS_CONFIG_FILE" ] || {
		logger -t "adbyby" "Adbyby dnsmasq主配置不是安全的普通文件。"
		return 1
	}

	adbyby_create_private_stage_dir "$ADBYBY_DNSMASQ_AD_DIR" .adbyby-config || return 1
	adbyby_dnsmasq_stage_dir="$ADBYBY_PRIVATE_STAGE_DIR"
	if ! awk '!/^$/&&!/^#/{printf("ipset=/%s/'"adbyby_esc"'\n",$0)}' "$PROG_PATH/adesc.conf" > "$adbyby_dnsmasq_stage_dir/06-dnsmasq.esc"; then
		adbyby_discard_dnsmasq_stage "$adbyby_dnsmasq_stage_dir" || logger -t "adbyby" "无法清理dnsmasq规则暂存目录。"
		return 1
	fi
	if ! awk '!/^$/&&!/^#/{printf("address=/%s/'"0.0.0.0"'\n",$0)}' "$PROG_PATH/adblack.conf" > "$adbyby_dnsmasq_stage_dir/07-dnsmasq.black"; then
		adbyby_discard_dnsmasq_stage "$adbyby_dnsmasq_stage_dir" || logger -t "adbyby" "无法清理dnsmasq规则暂存目录。"
		return 1
	fi
	if [ "$block_ios" = "1" ]; then
		printf '%s\n' 'address=/mesu.apple.com/0.0.0.0' >> "$adbyby_dnsmasq_stage_dir/07-dnsmasq.black" || {
			adbyby_discard_dnsmasq_stage "$adbyby_dnsmasq_stage_dir" || logger -t "adbyby" "无法清理dnsmasq规则暂存目录。"
			return 1
		}
	fi
	if [ "$block_douyin" = "1" ]; then
		printf '%s\n' \
			'address=/api.amemv.com/0.0.0.0' \
			'address=/.snssdk.com/0.0.0.0' \
			'address=/.douyin.com/0.0.0.0' > "$adbyby_dnsmasq_stage_dir/08-dnsmasq.douyin" || {
			adbyby_discard_dnsmasq_stage "$adbyby_dnsmasq_stage_dir" || logger -t "adbyby" "无法清理dnsmasq规则暂存目录。"
			return 1
		}
	fi
	if [ "$wan_mode" = "1" ]; then
		if ! awk '!/^$/&&!/^#/{printf("ipset=/%s/'"adbyby_wan"'\n",$0)}' "$PROG_PATH/adhost.conf" > "$adbyby_dnsmasq_stage_dir/03-adbyby-ipset.conf"; then
			adbyby_discard_dnsmasq_stage "$adbyby_dnsmasq_stage_dir" || logger -t "adbyby" "无法清理dnsmasq规则暂存目录。"
			return 1
		fi
	fi

	adbyby_publish_dnsmasq_stage "$adbyby_dnsmasq_stage_dir/06-dnsmasq.esc" "$adbyby_dnsmasq_esc_target" || {
		adbyby_discard_dnsmasq_stage "$adbyby_dnsmasq_stage_dir" || logger -t "adbyby" "无法清理dnsmasq规则暂存目录。"
		logger -t "adbyby" "发布Adbyby转义规则失败。"
		return 1
	}
	adbyby_publish_dnsmasq_stage "$adbyby_dnsmasq_stage_dir/07-dnsmasq.black" "$adbyby_dnsmasq_black_target" || {
		adbyby_discard_dnsmasq_stage "$adbyby_dnsmasq_stage_dir" || logger -t "adbyby" "无法清理dnsmasq规则暂存目录。"
		logger -t "adbyby" "发布Adbyby黑名单规则失败。"
		return 1
	}
	if [ "$block_douyin" = "1" ]; then
		adbyby_publish_dnsmasq_stage "$adbyby_dnsmasq_stage_dir/08-dnsmasq.douyin" "$adbyby_dnsmasq_douyin_target" || {
			adbyby_discard_dnsmasq_stage "$adbyby_dnsmasq_stage_dir" || logger -t "adbyby" "无法清理dnsmasq规则暂存目录。"
			logger -t "adbyby" "发布Douyin规则失败。"
			return 1
		}
	else
		rm -f "$adbyby_dnsmasq_douyin_target" || {
			adbyby_discard_dnsmasq_stage "$adbyby_dnsmasq_stage_dir" || logger -t "adbyby" "无法清理dnsmasq规则暂存目录。"
			return 1
		}
	fi
	if [ "$wan_mode" = "1" ]; then
		adbyby_publish_dnsmasq_stage "$adbyby_dnsmasq_stage_dir/03-adbyby-ipset.conf" "$WAN_FILE" || {
			adbyby_discard_dnsmasq_stage "$adbyby_dnsmasq_stage_dir" || logger -t "adbyby" "无法清理dnsmasq规则暂存目录。"
			logger -t "adbyby" "发布WAN dnsmasq规则失败。"
			return 1
		}
	fi

	# Replace, don't append through, the root-managed top-level DNSMasq
	# configuration. Create its stage beside it so rename remains atomic.
	adbyby_dnsmasq_hosts_dir=${ADBYBY_HOSTS_CONFIG_FILE%/*}
	[ -d "$adbyby_dnsmasq_hosts_dir" ] && [ ! -L "$adbyby_dnsmasq_hosts_dir" ] || {
		adbyby_discard_dnsmasq_stage "$adbyby_dnsmasq_stage_dir" || logger -t "adbyby" "无法清理dnsmasq规则暂存目录。"
		return 1
	}
	adbyby_create_private_stage_dir "$adbyby_dnsmasq_hosts_dir" .adbyby-dnsmasq || {
		adbyby_discard_dnsmasq_stage "$adbyby_dnsmasq_stage_dir" || logger -t "adbyby" "无法清理dnsmasq规则暂存目录。"
		return 1
	}
	adbyby_dnsmasq_hosts_stage_dir="$ADBYBY_PRIVATE_STAGE_DIR"
	adbyby_dnsmasq_hosts_stage="$adbyby_dnsmasq_hosts_stage_dir/dnsmasq.conf"
	: > "$adbyby_dnsmasq_hosts_stage" || {
		adbyby_discard_private_stage_dir "$adbyby_dnsmasq_hosts_stage_dir" || :
		adbyby_discard_dnsmasq_stage "$adbyby_dnsmasq_stage_dir" || logger -t "adbyby" "无法清理dnsmasq规则暂存目录。"
		return 1
	}
	if ! sed '/dnsmasq-adbyby/d' "$ADBYBY_HOSTS_CONFIG_FILE" > "$adbyby_dnsmasq_hosts_stage" ||
	   ! printf '%s\n' "conf-dir=$ADBYBY_DNSMASQ_AD_DIR" >> "$adbyby_dnsmasq_hosts_stage" ||
	   ! adbyby_publish_dnsmasq_stage "$adbyby_dnsmasq_hosts_stage" "$ADBYBY_HOSTS_CONFIG_FILE"; then
		adbyby_discard_private_stage_dir "$adbyby_dnsmasq_hosts_stage_dir" || logger -t "adbyby" "无法清理dnsmasq主配置暂存目录。"
		adbyby_discard_dnsmasq_stage "$adbyby_dnsmasq_stage_dir" || logger -t "adbyby" "无法清理dnsmasq规则暂存目录。"
		logger -t "adbyby" "发布Adbyby dnsmasq入口失败。"
		return 1
	fi
	adbyby_discard_private_stage_dir "$adbyby_dnsmasq_hosts_stage_dir" || {
		logger -t "adbyby" "无法清理dnsmasq主配置暂存目录。"
		return 1
	}
	adbyby_discard_dnsmasq_stage "$adbyby_dnsmasq_stage_dir" || {
		logger -t "adbyby" "无法清理dnsmasq规则暂存目录。"
		return 1
	}
	return 0
}
del_dns()
{
	adbyby_del_dns_status=0

	if sed -i '/dnsmasq-adbyby/d' /etc/storage/dnsmasq/dnsmasq.conf; then
		:
	else
		adbyby_del_dns_status=$?
		logger -t "adbyby" "移除Adbyby dnsmasq入口失败 (status=$adbyby_del_dns_status)。"
	fi
	#sed -i '/tvhosts/d' /etc/storage/dnsmasq/dnsmasq.conf
	if adbyby_remove_generated_hosts_config; then
		:
	else
		adbyby_del_dns_step_status=$?
		[ "$adbyby_del_dns_status" -ne 0 ] || adbyby_del_dns_status=$adbyby_del_dns_step_status
		logger -t "adbyby" "移除Adbyby hosts配置失败 (status=$adbyby_del_dns_step_status)。"
	fi
	if rm -f /tmp/dnsmasq.d/dnsmasq-adbyby.conf; then
		:
	else
		adbyby_del_dns_step_status=$?
		[ "$adbyby_del_dns_status" -ne 0 ] || adbyby_del_dns_status=$adbyby_del_dns_step_status
		logger -t "adbyby" "移除临时Adbyby dnsmasq配置失败 (status=$adbyby_del_dns_step_status)。"
	fi
	if adbyby_cleanup_dnsmasq_ad_dir "$ADBYBY_DNSMASQ_AD_DIR"; then
		:
	else
		adbyby_del_dns_step_status=$?
		[ "$adbyby_del_dns_status" -ne 0 ] || adbyby_del_dns_status=$adbyby_del_dns_step_status
		logger -t "adbyby" "清理Adbyby dnsmasq规则失败 (status=$adbyby_del_dns_step_status)。"
	fi
	if rm -f /tmp/adbyby_host.conf; then
		:
	else
		adbyby_del_dns_step_status=$?
		[ "$adbyby_del_dns_status" -ne 0 ] || adbyby_del_dns_status=$adbyby_del_dns_step_status
		logger -t "adbyby" "移除临时Adbyby hosts文件失败 (status=$adbyby_del_dns_step_status)。"
	fi
	return "$adbyby_del_dns_status"
}

save_adbyby_rule_snapshot()
(
	# /home/root is a 0700 tmpfs directory created by dev_init.sh.
	save_dir="${1:-/home/root}"
	[ -d "$save_dir" ] && [ ! -L "$save_dir" ] || return 1
	umask 077
	raw_file="$save_dir/.adbyby-save.raw.$$"
	next_file="$save_dir/.adbyby-save.next.$$"
	final_file="$save_dir/.adbyby.save"
	( set -C; : > "$raw_file" ) 2>/dev/null || return 1
	if ! iptables-save > "$raw_file"; then
		rm -f "$raw_file" "$next_file"; return 1
	fi
	if ! grep -E "ADBYBY|--match-set blockip|^\\*|^COMMIT" "$raw_file" >/dev/null; then
		rm -f "$raw_file" "$next_file"; return 1
	fi
	( set -C; : > "$next_file" ) 2>/dev/null || { rm -f "$raw_file"; return 1; }
	if ! grep -E "ADBYBY|--match-set blockip|^\\*|^COMMIT" "$raw_file" | sed -e "s/^-A \\(FORWARD\\|OUTPUT\\|PREROUTING\\)/-I \\1 1/" > "$next_file"; then
		rm -f "$raw_file" "$next_file"; return 1
	fi
	if [ ! -s "$next_file" ] || ! chmod 600 "$next_file" ||
	   ! mv -f "$next_file" "$final_file"; then
		rm -f "$raw_file" "$next_file"; return 1
	fi
	rm -f "$raw_file"
)

adbyby_remove_rule_snapshot()
(
	# A deleted add-on must not leave a stale privileged iptables-restore input.
	# Do not follow a path that redirects cleanup outside the private directory.
	save_dir="${1:-/home/root}"
	[ ! -L "$save_dir" ] || return 1
	if [ ! -e "$save_dir" ]; then
		return 0
	fi
	[ -d "$save_dir" ] || return 1
	rm -f "$save_dir/.adbyby.save" "$save_dir"/.adbyby-save.raw.* "$save_dir"/.adbyby-save.next.*
)

adbyby_abort_rule_setup()
{
	reason="$1"
	# Best-effort cleanup: PREROUTING is added only after every prerequisite succeeds.
	del_rule >/dev/null 2>&1
	logger -t "adbyby" "防火墙规则安装失败（$reason），已尝试清理部分规则。"
}

add_rule()
{
	adbyby_read_static_ip_rules_count || return $?
	if ! $ipt_n -N ADBYBY; then
		logger -t "adbyby" "防火墙规则安装失败：无法创建 ADBYBY 链。"
		return 1
	fi
	if ! $ipt_n -A ADBYBY -d 0.0.0.0/8 -j RETURN ||
	   ! $ipt_n -A ADBYBY -d 10.0.0.0/8 -j RETURN ||
	   ! $ipt_n -A ADBYBY -d 127.0.0.0/8 -j RETURN ||
	   ! $ipt_n -A ADBYBY -d 169.254.0.0/16 -j RETURN ||
	   ! $ipt_n -A ADBYBY -d 172.16.0.0/12 -j RETURN ||
	   ! $ipt_n -A ADBYBY -d 192.168.0.0/16 -j RETURN ||
	   ! $ipt_n -A ADBYBY -d 224.0.0.0/4 -j RETURN ||
	   ! $ipt_n -A ADBYBY -d 240.0.0.0/4 -j RETURN; then
		adbyby_abort_rule_setup "NAT chain base rules"
		return 1
	fi
	if ! ip_rule; then
		adbyby_abort_rule_setup "ipset or filter rules"
		return 1
	fi
	logger -t "adbyby" "添加8118透明代理端口。"
	if ! $ipt_n -I PREROUTING -p tcp --dport 80 -j ADBYBY; then
		adbyby_abort_rule_setup "PREROUTING redirect"
		return 1
	fi
	if save_adbyby_rule_snapshot; then
		logger -t "adbyby" "保存adbyby防火墙规则成功！"
	else
		# Runtime rules are already active; retain existing behavior but report
		# that the startup snapshot could not be refreshed.
		logger -t "adbyby" "保存adbyby防火墙规则失败！可能会造成重启后过滤广告失效，需要手动关闭再打开ADBYBY！"
	fi
	return 0
}

# Kernel command exit codes alone cannot distinguish an already-absent
# rule/set from a failed delete. Verify the authoritative post-state instead.
adbyby_verify_rule_cleanup()
{
	if adbyby_cleanup_fw_after=$(iptables-save); then
		:
	else
		adbyby_cleanup_status=$?
		logger -t "adbyby" "无法读取清理后的iptables状态 (status=$adbyby_cleanup_status)。"
		return "$adbyby_cleanup_status"
	fi
	if printf '%s\n' "$adbyby_cleanup_fw_after" |
	   grep -E '(^:ADBYBY([[:space:]]|$)|^-A [^ ]+ -j ADBYBY([[:space:]]|$)|^-A [^ ]+ .* -j ADBYBY([[:space:]]|$)|^-A [^ ]+ .*--match-set (adbyby_esc|adbyby_wan|blockip)([[:space:]]|$))' >/dev/null; then
		logger -t "adbyby" "iptables中仍残留Adbyby链、跳转或ipset引用。"
		return 1
	else
		adbyby_cleanup_match_status=$?
		[ "$adbyby_cleanup_match_status" -eq 1 ] || return "$adbyby_cleanup_match_status"
	fi

	if adbyby_cleanup_ipsets_after=$(ipset list -name); then
		:
	else
		adbyby_cleanup_status=$?
		logger -t "adbyby" "无法读取清理后的ipset状态 (status=$adbyby_cleanup_status)。"
		return "$adbyby_cleanup_status"
	fi
	for adbyby_cleanup_set in adbyby_esc adbyby_wan blockip; do
		if printf '%s\n' "$adbyby_cleanup_ipsets_after" | grep -Fqx "$adbyby_cleanup_set"; then
			logger -t "adbyby" "ipset中仍残留Adbyby集合：$adbyby_cleanup_set"
			return 1
		else
			adbyby_cleanup_match_status=$?
			[ "$adbyby_cleanup_match_status" -eq 1 ] || return "$adbyby_cleanup_match_status"
		fi
	done
	return 0
}

del_rule()
{
	adbyby_del_rule_status=0
	if adbyby_remove_rule_snapshot; then
		:
	else
		adbyby_del_rule_status=$?
		logger -t "adbyby" "清理防火墙规则快照失败；后续防火墙重建可能仍尝试恢复旧规则。"
	fi
	# Deletions remain idempotent. Verified absence, not an expected delete
	# exit code, determines success when an object was already missing.
	$ipt_n -D PREROUTING -p tcp --dport 80 -j ADBYBY 2>/dev/null || :
	$ipt_n -F ADBYBY 2>/dev/null || :
	$ipt_n -X ADBYBY 2>/dev/null || :
	iptables -D FORWARD -m set --match-set blockip dst -j DROP 2>/dev/null || :
	iptables -D OUTPUT -m set --match-set blockip dst -j DROP 2>/dev/null || :
	ipset -F adbyby_esc 2>/dev/null || :
	ipset -X adbyby_esc 2>/dev/null || :
	ipset -F adbyby_wan 2>/dev/null || :
	ipset -X adbyby_wan 2>/dev/null || :
	ipset -F blockip 2>/dev/null || :
	ipset -X blockip 2>/dev/null || :
	if adbyby_verify_rule_cleanup; then
		:
	else
		adbyby_del_cleanup_status=$?
		[ "$adbyby_del_rule_status" -ne 0 ] || adbyby_del_rule_status=$adbyby_del_cleanup_status
		logger -t "adbyby" "内核防火墙/ipset清理后置条件未满足 (status=$adbyby_del_cleanup_status)。"
	fi
	if [ "$adbyby_del_rule_status" -ne 0 ]; then
		logger -t "adbyby" "防火墙规则清理不完整，拒绝报告关闭成功 (status=$adbyby_del_rule_status)。"
		return "$adbyby_del_rule_status"
	fi
	logger -t "adbyby" "已关闭全部8118透明代理端口。"
	return 0
}
reload_rule()
{
	config_load adbyby
	config_foreach get_config adbyby
	del_rule || return $?
	if adbyby_firewall_rules_present; then
		return 0
	else
		adbyby_reload_firewall_status=$?
	fi
	case "$adbyby_reload_firewall_status" in
		1) add_rule ;;
		*) return "$adbyby_reload_firewall_status" ;;
	esac
}

adbyby_uprules()
{
	adbyby_close || {
		logger -t "adbyby" "规则更新因Adbyby停止验证失败而取消。"
		return 1
	}
	addscripts
	if [ ! -f "$PROG_PATH/adbyby" ]; then
	logger -t "adbyby" "adbyby程序文件不存在，正在解压..."
	tar -xzvf "/etc_ro/adbyby.tar.gz" -C "/tmp"
	logger -t "adbyby" "成功解压至：$PROG_PATH"
	fi
	#if [ $abp_mode -eq 1 ]; then
	#/tmp/adbyby/adblock.sh &
	#fi
	#/tmp/adbyby/adupdate.sh &
	if ! add_rules; then
		logger -t "adbyby" "规则准备失败，保持Adbyby关闭。"
		return 1
	fi
	adbyby_launch_daemon || return $?
	if adbyby_publish_started_service 0; then
		return 0
	else
		adbyby_update_status=$?
	fi
	adbyby_rollback_failed_start "$adbyby_publish_failure_stage" "$adbyby_update_status" || :
	return "$adbyby_update_status"
}

#updateadb()
#{
#	/tmp/adbyby/adblock.sh &
#}
adbyby_validate_dnsmasq_fragment()
{
	adbyby_fragment_file="$1"
	[ -f "$adbyby_fragment_file" ] && [ ! -L "$adbyby_fragment_file" ] &&
	[ -s "$adbyby_fragment_file" ] || return 1
	adbyby_fragment_bytes=$(wc -c < "$adbyby_fragment_file" | awk '{print $1}') || return 1
	case "$adbyby_fragment_bytes" in ''|*[!0123456789]*) return 1 ;; esac
	[ "$adbyby_fragment_bytes" -le 16777216 ] || return 1
	awk '
		length($0) > 512 { invalid = 1; next }
		/^#/ { next }
		/^$/ { next }
		{
			if ($0 !~ /^address=\/[A-Za-z0-9_-]+(\.[A-Za-z0-9_-]+)*\/$/) {
				invalid = 1
				next
			}
			domain = substr($0, 10, length($0) - 10)
			if (length(domain) > 253 || domain ~ /\.\./ ||
			    domain ~ /(^|\.)-/ || domain ~ /-(\.|$)/ || domain ~ /\.$/) {
				invalid = 1
				next
			}
			label_count = split(domain, labels, /\./)
			for (i = 1; i <= label_count; i++) {
				if (length(labels[i]) > 63) {
					invalid = 1
				}
			}
			count++
		}
		END {
			if (invalid || count < 1) exit 1
			print count
		}
	' "$adbyby_fragment_file"
}

adbyby_anti_ad_cache_is_usable()
{
	adbyby_cache_file="$1"
	[ -f "$adbyby_cache_file" ] && [ ! -L "$adbyby_cache_file" ] &&
	[ -s "$adbyby_cache_file" ] || return 1
	adbyby_validate_dnsmasq_fragment "$adbyby_cache_file" >/dev/null
}

adbyby_prepare_anti_ad()
{
	(
		umask 077
		adbyby_prepare_anti_ad_transaction "$1" "${2:-$ADBYBY_ANTI_AD_FILE}"
	)
}

adbyby_prepare_anti_ad_transaction()
{
	adbyby_anti_ad_url="$1"
	adbyby_anti_ad_file="${2:-$ADBYBY_ANTI_AD_FILE}"
	adbyby_anti_ad_dir="${adbyby_anti_ad_file%/*}"
	adbyby_valid_https_url "$adbyby_anti_ad_url" || return 1
	[ -d "$adbyby_anti_ad_dir" ] && [ ! -L "$adbyby_anti_ad_dir" ] || return 1
	if [ -e "$adbyby_anti_ad_file" ] || [ -L "$adbyby_anti_ad_file" ]; then
		[ -f "$adbyby_anti_ad_file" ] && [ ! -L "$adbyby_anti_ad_file" ] || return 1
	fi
	# Stage on the same filesystem as the persistent conf-dir target.
	adbyby_create_private_stage_dir "$adbyby_anti_ad_dir" .anti-ad || return 1
	adbyby_anti_ad_stage_dir="$ADBYBY_PRIVATE_STAGE_DIR"
	trap 'rm -rf "$adbyby_anti_ad_stage_dir"' 0
	trap 'exit 1' HUP INT TERM
	adbyby_anti_ad_download="$adbyby_anti_ad_stage_dir/anti-ad.raw"
	adbyby_download_https_200 "$adbyby_anti_ad_url" "$adbyby_anti_ad_download" 16777216 || return 1
	adbyby_anti_ad_count=$(adbyby_validate_dnsmasq_fragment "$adbyby_anti_ad_download") || return 1
	chmod 0644 "$adbyby_anti_ad_download" || return 1
	[ -d "$adbyby_anti_ad_dir" ] && [ ! -L "$adbyby_anti_ad_dir" ] || return 1
	if [ -e "$adbyby_anti_ad_file" ] || [ -L "$adbyby_anti_ad_file" ]; then
		[ -f "$adbyby_anti_ad_file" ] && [ ! -L "$adbyby_anti_ad_file" ] || return 1
	fi
	mv -f "$adbyby_anti_ad_download" "$adbyby_anti_ad_file" || return 1
	printf '%s\n' "$adbyby_anti_ad_count"
}

anti_ad()
{
	adbyby_anti_ad_enabled=$(nvram get anti_ad 2>/dev/null) || return $?
	if [ "$adbyby_anti_ad_enabled" != "1" ]; then
		if ! adbyby_remove_anti_ad_fragment "$ADBYBY_ANTI_AD_FILE"; then
			logger -t "adbyby" "anti_AD已关闭，但无法安全移除旧规则文件。"
			return 1
		fi
		nvram set anti_ad_count=0 || return 1
		return 0
	fi
	adbyby_anti_ad_url=$(nvram get anti_ad_link 2>/dev/null) || return $?
	if adbyby_anti_ad_count=$(adbyby_prepare_anti_ad "$adbyby_anti_ad_url" "$ADBYBY_ANTI_AD_FILE"); then
		logger -t "adbyby" "anti_AD下载成功，已安全发布规则。"
	else
		if adbyby_anti_ad_cache_is_usable "$ADBYBY_ANTI_AD_FILE"; then
			adbyby_anti_ad_count=$(adbyby_validate_dnsmasq_fragment "$ADBYBY_ANTI_AD_FILE") || return 1
			logger -t "adbyby" "anti_AD更新失败，保留上一次有效规则。"
		else
			adbyby_anti_ad_count=0
			if ! adbyby_remove_anti_ad_fragment "$ADBYBY_ANTI_AD_FILE"; then
				logger -t "adbyby" "无法移除不可信的anti_AD规则目标。"
				return 1
			fi
			logger -t "adbyby" "anti_AD下载或格式校验失败，未启用无效规则。"
		fi
	fi
	nvram set anti_ad_count="$adbyby_anti_ad_count"
}

adbyby_remove_anti_ad_fragment()
{
	adbyby_remove_file="$1"
	[ -n "$adbyby_remove_file" ] || return 1
	if [ -L "$adbyby_remove_file" ]; then
		# unlink the link itself; never follow its referent.
		rm -f "$adbyby_remove_file"
		return $?
	fi
	[ -e "$adbyby_remove_file" ] || return 0
	[ ! -d "$adbyby_remove_file" ] || return 1
	rm -f "$adbyby_remove_file"
}

adbyby_cleanup_dnsmasq_ad_dir()
{
	adbyby_cleanup_dir="$1"
	[ -n "$adbyby_cleanup_dir" ] || return 1
	[ ! -L "$adbyby_cleanup_dir" ] || return 1
	[ -d "$adbyby_cleanup_dir" ] || {
		[ ! -e "$adbyby_cleanup_dir" ] && return 0
		return 1
	}

	adbyby_cleanup_enabled=$(nvram get anti_ad 2>/dev/null) || return $?
	adbyby_keep_anti_ad=0
	if [ "$adbyby_cleanup_enabled" = "1" ] &&
	   adbyby_anti_ad_cache_is_usable "$ADBYBY_ANTI_AD_FILE"; then
		adbyby_cleanup_count=$(adbyby_validate_dnsmasq_fragment "$ADBYBY_ANTI_AD_FILE") || return 1
		nvram set anti_ad_count="$adbyby_cleanup_count" || return 1
		adbyby_keep_anti_ad=1
	else
		if ! adbyby_remove_anti_ad_fragment "$ADBYBY_ANTI_AD_FILE"; then
			logger -t "adbyby" "无法安全移除不可用的anti_AD缓存。"
			return 1
		fi
		nvram set anti_ad_count=0 || return 1
	fi

	for adbyby_cleanup_entry in "$adbyby_cleanup_dir"/*; do
		[ -e "$adbyby_cleanup_entry" ] || [ -L "$adbyby_cleanup_entry" ] || continue
		if [ "$adbyby_cleanup_entry" = "$ADBYBY_ANTI_AD_FILE" ] &&
		   [ "$adbyby_keep_anti_ad" = "1" ]; then
			continue
		fi
		rm -f "$adbyby_cleanup_entry" || return 1
	done
	# Remove abandoned private staging areas left by an unclean process exit.
	for adbyby_cleanup_stage in "$adbyby_cleanup_dir"/.anti-ad.*; do
		[ -e "$adbyby_cleanup_stage" ] || [ -L "$adbyby_cleanup_stage" ] || continue
		if [ -L "$adbyby_cleanup_stage" ]; then
			rm -f "$adbyby_cleanup_stage" || return 1
		elif [ -d "$adbyby_cleanup_stage" ]; then
			rm -rf "$adbyby_cleanup_stage" || return 1
		else
			rm -f "$adbyby_cleanup_stage" || return 1
		fi
	done
	return 0
}


adbyby_remove_generated_hosts_config()
{
	adbyby_hosts_config_file="${1:-/etc/storage/dnsmasq/dnsmasq.conf}"
	adbyby_hosts_file="${2:-$PROG_PATH/hosts}"
	[ -f "$adbyby_hosts_config_file" ] || return 0
	adbyby_hosts_entry="addn-hosts=$adbyby_hosts_file"
	adbyby_escaped_hosts_entry=$(printf '%s\n' "$adbyby_hosts_entry" | sed 's/[][\\/.^$*]/\\&/g') || return 1
	sed -i "/^$adbyby_escaped_hosts_entry\$/d" "$adbyby_hosts_config_file"
}

adbyby_validate_hosts_file()
{
	adbyby_hosts_input="$1"
	adbyby_hosts_output="$2"
	adbyby_hosts_max_bytes="$3"
	[ -f "$adbyby_hosts_input" ] && [ ! -L "$adbyby_hosts_input" ] && [ -s "$adbyby_hosts_input" ] || return 1
	case "$adbyby_hosts_max_bytes" in ''|*[!0123456789]*) return 1 ;; esac
	[ "$adbyby_hosts_max_bytes" -gt 0 ] && [ "$adbyby_hosts_max_bytes" -le 16777216 ] || return 1
	adbyby_hosts_input_bytes=$(wc -c < "$adbyby_hosts_input" | awk '{print $1}') || return 1
	case "$adbyby_hosts_input_bytes" in ''|*[!0123456789]*) return 1 ;; esac
	[ "$adbyby_hosts_input_bytes" -le "$adbyby_hosts_max_bytes" ] || return 1
	if [ -n "$adbyby_hosts_output" ]; then
		[ "$adbyby_hosts_output" != "$adbyby_hosts_input" ] || return 1
		( set -C; : > "$adbyby_hosts_output" ) 2>/dev/null || return 1
	else
		adbyby_hosts_output="/dev/null"
	fi
	awk -v output="$adbyby_hosts_output" '
		function valid_ipv4(address, octets, count, i, value) {
			if (address !~ /^[0-9][0-9.]*$/) return 0
			count = split(address, octets, /\./)
			if (count != 4) return 0
			for (i = 1; i <= 4; i++) {
				if (octets[i] !~ /^[0-9]+$/ || length(octets[i]) > 3) return 0
				if (length(octets[i]) > 1 && substr(octets[i], 1, 1) == "0") return 0
				value = octets[i] + 0
				if (value > 255) return 0
			}
			return 1
		}
		function valid_ipv6(address, parts, count, i, compressed, groups, normalized) {
			if (address !~ /^[0-9A-Fa-f:]+$/ || index(address, ":") == 0 || address ~ /:::/) return 0
			compressed = (index(address, "::") > 0)
			normalized = address
			if (compressed) {
				sub(/::/, "X", normalized)
				if (index(normalized, "::") > 0) return 0
			} else if (substr(address, 1, 1) == ":" || substr(address, length(address), 1) == ":") return 0
			count = split(address, parts, /:/)
			groups = 0
			for (i = 1; i <= count; i++) {
				if (parts[i] == "") continue
				if (length(parts[i]) > 4 || parts[i] !~ /^[0-9A-Fa-f]+$/) return 0
				groups++
			}
			if (compressed) return groups < 8
			return groups == 8
		}
		function valid_address(address) {
			if (index(address, ":") > 0) return valid_ipv6(address)
			return valid_ipv4(address)
		}
		function valid_hostname(name, labels, count, i, label) {
			if (length(name) > 254 || name !~ /^[A-Za-z0-9_.-]+$/) return 0
			if (substr(name, length(name), 1) == ".") name = substr(name, 1, length(name) - 1)
			if (name == "" || length(name) > 253) return 0
			count = split(name, labels, /\./)
			for (i = 1; i <= count; i++) {
				label = labels[i]
				if (length(label) < 1 || length(label) > 63) return 0
				if (length(label) == 1) {
					if (label !~ /^[A-Za-z0-9_]$/) return 0
				} else if (label !~ /^[A-Za-z0-9_][A-Za-z0-9_-]*[A-Za-z0-9_]$/) return 0
			}
			return 1
		}
		{
			line = $0
			sub(/\r$/, "", line)
			if (length(line) > 1024) { invalid = 1; next }
			sub(/^[ \t]+/, "", line)
			sub(/[ \t]+$/, "", line)
			if (line == "" || line ~ /^#/) next
			fields_count = split(line, fields, /[ \t]+/)
			if (fields_count < 2 || !valid_address(fields[1])) { invalid = 1; next }
			normalized = fields[1]
			names = 0
			record_invalid = 0
			for (i = 2; i <= fields_count; i++) {
				if (substr(fields[i], 1, 1) == "#") break
				if (!valid_hostname(fields[i])) { invalid = 1; record_invalid = 1; break }
				normalized = normalized " " fields[i]
				names++
			}
			if (names < 1) { invalid = 1; record_invalid = 1 }
			if (!record_invalid) { print normalized >> output; records++ }
		}
		END { close(output); if (invalid || records == 0) exit 1 }
	' "$adbyby_hosts_input"
}

adbyby_prepare_hosts_transaction()
(
	umask 077
	adbyby_hosts_destination="$PROG_PATH/hosts"
	[ -d "$PROG_PATH" ] && [ ! -L "$PROG_PATH" ] || return 1
	if [ -e "$adbyby_hosts_destination" ] || [ -L "$adbyby_hosts_destination" ]; then
		[ -f "$adbyby_hosts_destination" ] && [ ! -L "$adbyby_hosts_destination" ] || return 1
	fi
	[ -f "$ADBYBY_HOST_LIST_FILE" ] && [ ! -L "$ADBYBY_HOST_LIST_FILE" ] && [ -r "$ADBYBY_HOST_LIST_FILE" ] || return 1
	adbyby_hosts_config_bytes=$(wc -c < "$ADBYBY_HOST_LIST_FILE" | awk '{print $1}') || return 1
	case "$adbyby_hosts_config_bytes" in ''|*[!0123456789]*) return 1 ;; esac
	[ "$adbyby_hosts_config_bytes" -le "$ADBYBY_HOST_MAX_CONFIG_BYTES" ] || return 1
	adbyby_create_private_stage_dir "$PROG_PATH" .adbyby-hosts || return 1
	adbyby_hosts_stage="$ADBYBY_PRIVATE_STAGE_DIR"
	trap 'rm -rf "$adbyby_hosts_stage"' 0
	trap 'exit 1' HUP INT TERM
	adbyby_hosts_aggregate="$adbyby_hosts_stage/all.hosts"
	( set -C; : > "$adbyby_hosts_aggregate" ) 2>/dev/null || return 1
	adbyby_hosts_source_count=0
	while IFS= read -r adbyby_hosts_url || [ -n "$adbyby_hosts_url" ]; do
		case "$adbyby_hosts_url" in ''|'#'*) continue ;; esac
		adbyby_hosts_source_count=$((adbyby_hosts_source_count + 1))
		[ "$adbyby_hosts_source_count" -le "$ADBYBY_HOST_MAX_SOURCES" ] || return 1
		adbyby_hosts_source="$adbyby_hosts_stage/source.$adbyby_hosts_source_count"
		adbyby_hosts_validated="$adbyby_hosts_stage/validated.$adbyby_hosts_source_count"
		if ! adbyby_download_https_200 "$adbyby_hosts_url" "$adbyby_hosts_source" "$ADBYBY_HOST_SOURCE_MAX_BYTES"; then
			logger -t "adbyby" "Hosts列表第 $adbyby_hosts_source_count 个来源下载或HTTPS校验失败。"
			return 1
		fi
		if ! adbyby_validate_hosts_file "$adbyby_hosts_source" "$adbyby_hosts_validated" "$ADBYBY_HOST_SOURCE_MAX_BYTES"; then
			logger -t "adbyby" "Hosts列表第 $adbyby_hosts_source_count 个来源格式无效。"
			return 1
		fi
		adbyby_hosts_source_bytes=$(wc -c < "$adbyby_hosts_validated" | awk '{print $1}') || return 1
		adbyby_hosts_aggregate_bytes=$(wc -c < "$adbyby_hosts_aggregate" | awk '{print $1}') || return 1
		case "$adbyby_hosts_source_bytes:$adbyby_hosts_aggregate_bytes" in *[!0123456789:]*) return 1 ;; esac
		[ $((adbyby_hosts_source_bytes + adbyby_hosts_aggregate_bytes)) -le "$ADBYBY_HOST_TOTAL_MAX_BYTES" ] || return 1
		cat "$adbyby_hosts_validated" >> "$adbyby_hosts_aggregate" || return 1
	done < "$ADBYBY_HOST_LIST_FILE"
	[ "$adbyby_hosts_source_count" -gt 0 ] && [ -s "$adbyby_hosts_aggregate" ] || return 1
	LC_ALL=C sort "$adbyby_hosts_aggregate" > "$adbyby_hosts_stage/hosts.sorted" || return 1
	uniq "$adbyby_hosts_stage/hosts.sorted" > "$adbyby_hosts_stage/hosts.next" || return 1
	[ -s "$adbyby_hosts_stage/hosts.next" ] || return 1
	adbyby_hosts_final_bytes=$(wc -c < "$adbyby_hosts_stage/hosts.next" | awk '{print $1}') || return 1
	case "$adbyby_hosts_final_bytes" in ''|*[!0123456789]*) return 1 ;; esac
	[ "$adbyby_hosts_final_bytes" -le "$ADBYBY_HOST_TOTAL_MAX_BYTES" ] || return 1
	adbyby_validate_hosts_file "$adbyby_hosts_stage/hosts.next" "" "$ADBYBY_HOST_TOTAL_MAX_BYTES" || return 1
	if [ -e "$adbyby_hosts_destination" ] || [ -L "$adbyby_hosts_destination" ]; then
		[ -f "$adbyby_hosts_destination" ] && [ ! -L "$adbyby_hosts_destination" ] || return 1
	fi
	chmod 0644 "$adbyby_hosts_stage/hosts.next" || return 1
	mv -f "$adbyby_hosts_stage/hosts.next" "$adbyby_hosts_destination" || return 1
)

adbyby_hosts_cache_is_usable()
{
	[ -d "$PROG_PATH" ] && [ ! -L "$PROG_PATH" ] &&
		[ -f "$PROG_PATH/hosts" ] && [ ! -L "$PROG_PATH/hosts" ] &&
		[ -s "$PROG_PATH/hosts" ] &&
		adbyby_validate_hosts_file "$PROG_PATH/hosts" "" "$ADBYBY_HOST_TOTAL_MAX_BYTES"
}

hosts_ads()
{
	adbyby_hosts_enabled=$(nvram get hosts_ad) || return 1
	if [ "$adbyby_hosts_enabled" != "1" ]; then
		nvram set adbyby_hostsad=0 || return 1
		return 0
	fi
	if ! adbyby_prepare_hosts_transaction; then
		if ! adbyby_hosts_cache_is_usable; then
			logger -t "adbyby" "Hosts列表更新失败且不存在有效的上一次完整列表，拒绝发布。"
			nvram set adbyby_hostsad=0 || return 1
			if ! adbyby_remove_generated_hosts_config "$ADBYBY_HOSTS_CONFIG_FILE" "$PROG_PATH/hosts"; then
				logger -t "adbyby" "移除无效Hosts配置失败。"
				return 1
			fi
			return 1
		fi
		logger -t "adbyby" "Hosts列表更新失败，保留并继续使用上一次完整列表。"
	fi
	if ! adbyby_remove_generated_hosts_config "$ADBYBY_HOSTS_CONFIG_FILE" "$PROG_PATH/hosts"; then
		logger -t "adbyby" "移除Adbyby Hosts配置失败，未追加新的Hosts配置。"
		return 1
	fi
	if ! printf 'addn-hosts=%s\n' "$PROG_PATH/hosts" >> "$ADBYBY_HOSTS_CONFIG_FILE"; then
		logger -t "adbyby" "写入Adbyby Hosts配置失败。"
		return 1
	fi
	adbyby_hosts_count=$(wc -l < "$PROG_PATH/hosts" | awk '{print $1}') || return 1
	case "$adbyby_hosts_count" in ''|*[!0123456789]*) return 1 ;; esac
	nvram set adbyby_hostsad="$adbyby_hosts_count"
}


addscripts()
{

	adbyby_rules="/etc/storage/adbyby_rules.sh"
	if [ ! -f "$adbyby_rules" ] || [ ! -s "$adbyby_rules" ] ; then
	cat > "$adbyby_rules" <<-\EEE
!  ------------------------------ ADByby 自定义过滤语法简表---------------------------------
!  --------------  规则基于abp规则，并进行了字符替换部分的扩展-----------------------------
!  ABP规则请参考https://adblockplus.org/zh_CN/filters，下面为大致摘要
!  "!" 为行注释符，注释行以该符号起始作为一行注释语义，用于规则描述
!  "*" 为字符通配符，能够匹配0长度或任意长度的字符串，该通配符不能与正则语法混用。
!  "^" 为分隔符，可以是除了字母、数字或者 _ - . % 之外的任何字符。
!  "|" 为管线符号，来表示地址的最前端或最末端
!  "||" 为子域通配符，方便匹配主域名下的所有子域。
!  "~" 为排除标识符，通配符能过滤大多数广告，但同时存在误杀, 可以通过排除标识符修正误杀链接。
!  "##" 为元素选择器标识符，后面跟需要隐藏元素的CSS样式例如 #ad_id  .ad_class
!!  元素隐藏暂不支持全局规则和排除规则
!! 字符替换扩展
!  文本替换选择器标识符，后面跟需要替换的文本数据，格式：$s@模式字符串@替换后的文本@
!  支持通配符*和？
!  -------------------------------------------------------------------------------------------

EEE
	chmod 755 "$adbyby_rules"
	fi

	adbyby_blockip="/etc/storage/adbyby_blockip.sh"
	if [ ! -f "$adbyby_blockip" ] || [ ! -s "$adbyby_blockip" ] ; then
	cat > "$adbyby_blockip" <<-\EEE
2.2.2.2

EEE
	chmod 755 "$adbyby_blockip"
	fi

	adbyby_adblack="/etc/storage/adbyby_adblack.sh"
	if [ ! -f "$adbyby_adblack" ] || [ ! -s "$adbyby_adblack" ] ; then
	cat > "$adbyby_adblack" <<-\EEE
gvod.aiseejapp.atianqi.com
stat.pandora.xiaomi.com
upgrade.mishop.pandora.xiaomi.com
logonext.tv.kuyun.com
config.kuyun.com
mishop.pandora.xiaomi.com
dvb.pandora.xiaomi.com
api.ad.xiaomi.com
de.pandora.xiaomi.com
data.mistat.xiaomi.com
jellyfish.pandora.xiaomi.com
gallery.pandora.xiaomi.com
o2o.api.xiaomi.com
bss.pandora.xiaomi.com

EEE
	chmod 755 "$adbyby_adblack"
	fi

	adbyby_adesc="/etc/storage/adbyby_adesc.sh"
	if [ ! -f "$adbyby_adesc" ] || [ ! -s "$adbyby_adesc" ] ; then
	cat > "$adbyby_adesc" <<-\EEE
weixin.qq.com
qpic.cn
imtt.qq.com

EEE
	chmod 755 "$adbyby_adesc"
	fi

	adbyby_adhost="/etc/storage/adbyby_adhost.sh"
	if [ ! -f "$adbyby_adhost" ] || [ ! -s "$adbyby_adhost" ] ; then
	cat > "$adbyby_adhost" <<-\EEE
cbjs.baidu.com
list.video.baidu.com
nsclick.baidu.com
play.baidu.com
sclick.baidu.com
tieba.baidu.com
baidustatic.com
bdimg.com
bdstatic.com
share.baidu.com
hm.baidu.com
v.baidu.com
cpro.baidu.com
1000fr.net
atianqi.com
56.com
v-56.com
acfun.com
acfun.tv
baofeng.com
baofeng.net
cntv.cn
hoopchina.com.cn
funshion.com
fun.tv
hitvs.cn
hljtv.com
iqiyi.com
qiyi.com
agn.aty.sohu.com
itc.cn
kankan.com
ku6.com
letv.com
letvcloud.com
letvimg.com
pplive.cn
pps.tv
ppsimg.com
pptv.com
www.qq.com
l.qq.com
v.qq.com
video.sina.com.cn
tudou.com
wasu.cn
analytics-union.xunlei.com
kankan.xunlei.com
youku.com
hunantv.com
ifeng.com
renren.com
mediav.com
cnbeta.com
mydrivers.com
168f.info
doubleclick.net
126.net
sohu.com
right.com.cn
50bang.org
you85.cn
jiuzhilan.com
googles.com
cnbetacdn.com
ptqy.gitv.tv
admaster.com.cn
serving-sys.com

EEE
	chmod 755 "$adbyby_adhost"
	fi
}

adbyby_lifecycle_lock_path() {
	printf '%s\n' '/tmp/.adbyby.lifecycle.lock'
}

# Keep a stable inode; unlinking a flock file can split active locks.
adbyby_lifecycle_lock_prepare() {
	adbyby_lock_file="$1"
	[ -n "$adbyby_lock_file" ] || return 1
	adbyby_lock_dir=$(dirname "$adbyby_lock_file") || return 1
	[ -n "$adbyby_lock_dir" ] || adbyby_lock_dir=/
	if [ -L "$adbyby_lock_dir" ] || [ ! -d "$adbyby_lock_dir" ]; then
		logger -t "adbyby" "生命周期锁目录不是普通目录"
		return 1
	fi
	adbyby_lock_uid=$(id -u) || return 1
	adbyby_dir_info=$(stat -c '%u %a' "$adbyby_lock_dir") || return 1
	set -- $adbyby_dir_info
	if [ "$#" -ne 2 ] || [ "$1" != "$adbyby_lock_uid" ]; then
		logger -t "adbyby" "生命周期锁目录所有者不安全"
		return 1
	fi
	adbyby_dir_mode=$((0$2))
	if [ $((adbyby_dir_mode & 0022)) -ne 0 ] && [ $((adbyby_dir_mode & 01000)) -eq 0 ]; then
		logger -t "adbyby" "生命周期锁目录可被其他用户写入且没有sticky保护"
		return 1
	fi
	if [ -L "$adbyby_lock_file" ]; then
		logger -t "adbyby" "生命周期锁文件不能是符号链接"
		return 1
	fi
	if [ ! -e "$adbyby_lock_file" ]; then
		(umask 077; set -C; : > "$adbyby_lock_file") 2>/dev/null || :
	fi
	if [ -L "$adbyby_lock_file" ] || [ ! -f "$adbyby_lock_file" ]; then
		logger -t "adbyby" "生命周期锁文件不是普通文件"
		return 1
	fi
	adbyby_file_info=$(stat -c '%u %a %h' "$adbyby_lock_file") || return 1
	set -- $adbyby_file_info
	if [ "$#" -ne 3 ] || [ "$1" != "$adbyby_lock_uid" ] || [ "$2" != 600 ] || [ "$3" != 1 ]; then
		logger -t "adbyby" "生命周期锁文件权限、所有者或链接数不安全"
		return 1
	fi
	return 0
}

adbyby_lifecycle_lock_execute() {
	adbyby_lock_file="$1"
	adbyby_wait_seconds="$2"
	shift 2
	case "$adbyby_wait_seconds" in ''|*[!0-9]*) return 1 ;; esac
	[ "$#" -gt 0 ] || return 1
	if ( : <&9 ) 2>/dev/null || ( : >&9 ) 2>/dev/null; then
		logger -t "adbyby" "生命周期锁FD 9已被占用，拒绝运行"
		return 1
	fi
	adbyby_old_umask=$(umask)
	umask 077
	if ! exec 9>>"$adbyby_lock_file"; then
		umask "$adbyby_old_umask"
		logger -t "adbyby" "无法打开生命周期锁文件"
		return 1
	fi
	umask "$adbyby_old_umask"
	adbyby_lock_attempt=0
	while ! flock -n 9; do
		if [ "$adbyby_lock_attempt" -ge "$adbyby_wait_seconds" ]; then
			exec 9>&-
			logger -t "adbyby" "等待生命周期锁超时"
			return 1
		fi
		adbyby_lock_attempt=$((adbyby_lock_attempt + 1))
		sleep 1
	done
	if "$@"; then adbyby_action_status=0; else adbyby_action_status=$?; fi
	exec 9>&-
	return "$adbyby_action_status"
}

adbyby_reset_transient_nvram_state() {
	for adbyby_reset_entry in \
		'adbyby_adb=0' \
		'adbybyip_mac_x_0=' \
		'adbybyip_ip_x_0=' \
		'adbybyip_name_x_0=' \
		'adbybyip_ip_road_x_0=' \
		'adbybyrules_x_0=' \
		'adbybyrules_road_x_0='; do
		if nvram set "$adbyby_reset_entry"; then
			:
		else
			adbyby_reset_status=$?
			logger -t "adbyby" "无法清理临时NVRAM状态[$adbyby_reset_entry](status=$adbyby_reset_status)。"
			return "$adbyby_reset_status"
		fi
	done
	return 0
}

adbyby_lifecycle_locked_action() {
	adbyby_action="$1"
	# Shutdown is safety cleanup; stale NVRAM must not block daemon teardown.
	if [ "$adbyby_action" = "stop" ]; then
		adbyby_stop_prepare_status=0
		if adbyby_refresh_nvram_state; then
			adbyby_reset_transient_nvram_state || adbyby_stop_prepare_status=$?
		else
			adbyby_stop_prepare_status=$?
		fi
		if adbyby_close; then
			adbyby_stop_action_status=0
		else
			adbyby_stop_action_status=$?
			if [ "$adbyby_stop_prepare_status" -ne 0 ]; then
				logger -t "adbyby" "服务清理同时发生NVRAM准备错误(status=$adbyby_stop_prepare_status)和关闭错误(status=$adbyby_stop_action_status)。"
			fi
		fi
		if [ "$adbyby_stop_prepare_status" -ne 0 ]; then
			return "$adbyby_stop_prepare_status"
		fi
		return "$adbyby_stop_action_status"
	fi
	if [ "$adbyby_action" != "B" ]; then
		adbyby_refresh_nvram_state || return $?
		adbyby_reset_transient_nvram_state || return $?
	fi
	case "$adbyby_action" in
		B) adbyby_refresh_blockip_set ;;
		start) adbyby_start ;;
		restart)
			adbyby_close || return 1
			if [ "$adbyby_enable" = "1" ]; then
				adbyby_start || return $?
			fi
			return 0
			;;
		A) add_rules ;;
		C) add_rule ;;
		D) add_dns ;;
		E) addscripts ;;
		F) hosts_ads ;;
		G|updateadb) adbyby_uprules ;;
		*) return 2 ;;
	esac
}

adbyby_lifecycle_lock_run() {
	adbyby_action="$1"
	adbyby_wait_seconds="${2:-30}"
	case "$adbyby_action" in B|start|stop|restart|A|C|D|E|F|G|updateadb) ;; *) return 2 ;; esac
	adbyby_lock_file=$(adbyby_lifecycle_lock_path) || return 1
	if ! adbyby_lifecycle_lock_prepare "$adbyby_lock_file"; then
		logger -t "adbyby" "生命周期锁准备失败，取消服务操作"
		return 1
	fi
	if ! command -v flock >/dev/null 2>&1; then
		logger -t "adbyby" "系统缺少flock，拒绝无锁执行生命周期操作"
		return 1
	fi
	adbyby_lifecycle_lock_execute "$adbyby_lock_file" "$adbyby_wait_seconds" \
		adbyby_lifecycle_locked_action "$adbyby_action"
}

case "${1:-}" in
	B|start|stop|restart|A|C|D|E|F|G|updateadb) adbyby_lifecycle_lock_run "$1" ;;
	*) echo "check" ;;
esac
 "$adbyby_base_rules_uncommented" > "$adbyby_base_rules_filtered"; then :; else
			adbyby_filter_status=$?
			[ "$adbyby_filter_status" -eq 1 ] || return "$adbyby_filter_status"
		fi
		cat "$adbyby_base_rules_filtered" >> "$adbyby_user_stage_dir/user.next" || return 1
	fi
	chmod 0644 "$adbyby_user_stage_dir/user.next" || return 1
	if ! mv -f "$adbyby_user_stage_dir/user.next" "$DATA_PATH/user.txt"; then
		logger -t "adbyby" "第三方规则发布失败，保留上一次完整规则。"
		return 1
	fi
	rm -f "$DATA_PATH/user.bin"
	return 0
}

add_rules()
{
	logger -t "adbyby" "正在检查规则是否需要更新!"
	rm -f /tmp/adbyby/data/*.bak

	if ! adbyby_refresh_managed_rules; then
		logger -t "adbyby" "规则校验或发布失败，停止规则处理。"
		return 1
	fi
	logger -t "adbyby" "Adbyby规则更新检查完成"
	nvram set adbyby_ltime=$(head -1 "$DATA_PATH/lazy.txt" | awk -F' ' '{print $3,$4}')
	nvram set adbyby_vtime=$(head -1 "$DATA_PATH/video.txt" | awk -F' ' '{print $3,$4}')

	#nvram set adbyby_rules=`grep -v '^!' /tmp/adbyby/data/rules.txt | wc -l`

	#nvram set adbyby_utime=`cat /tmp/adbyby.updated 2>/dev/null`
	grep -v '^!' /etc/storage/adbyby_rules.sh | grep -v "^$" > $PROG_PATH/rules.txt
	grep -v '^!' /etc/storage/adbyby_blockip.sh | grep -v "^$" > $PROG_PATH/blockip.conf
	grep -v '^!' /etc/storage/adbyby_adblack.sh | grep -v "^$" > $PROG_PATH/adblack.conf
	grep -v '^!' /etc/storage/adbyby_adesc.sh | grep -v "^$" > $PROG_PATH/adesc.conf
	grep -v '^!' /etc/storage/adbyby_adhost.sh | grep -v "^$" > $PROG_PATH/adhost.conf
	logger -t "adbyby" "正在处理规则..."
	if ! adbyby_prepare_user_rules; then
		logger -t "adbyby" "第三方规则无法安全更新且没有可用缓存，停止规则处理。"
		return 1
	fi
	nvram set adbyby_user="$(wc -l < "$DATA_PATH/user.txt")"
}


add_cron()
{
	case "$http_username" in
		''|.|..|*/*)
			logger -t "adbyby" "Adbyby cron用户名无效。"
			return 1
			;;
	esac
	adbyby_cron_dir="/etc/storage/cron/crontabs"
	mkdir -p "$adbyby_cron_dir" || return 1
	[ -d "$adbyby_cron_dir" ] && [ ! -L "$adbyby_cron_dir" ] || return 1
	adbyby_cron_file="$adbyby_cron_dir/$http_username"
	[ ! -L "$adbyby_cron_file" ] || return 1
	if [ ! -e "$adbyby_cron_file" ]; then
		( umask 077; : > "$adbyby_cron_file" ) || return 1
	fi
	[ -f "$adbyby_cron_file" ] || return 1

	case "$adbyby_update" in
		0)
			case "$adbyby_update_hour" in ''|*[!0123456789]*) return 1 ;; esac
			case "$adbyby_update_min" in ''|*[!0123456789]*) return 1 ;; esac
			[ "$adbyby_update_hour" -le 23 ] && [ "$adbyby_update_min" -le 59 ] || return 1
			sed -i '/adbyby/d' "$adbyby_cron_file" || return 1
			printf '%s\n' "$adbyby_update_min $adbyby_update_hour * * * /bin/sh /usr/bin/adbyby.sh G >/dev/null 2>&1" >> "$adbyby_cron_file" || return 1
			logger -t "adbyby" "设置每天$adbyby_update_hour时$adbyby_update_min分，自动更新规则！"
			;;
		1)
			case "$adbyby_update_hour" in ''|*[!0123456789]*) return 1 ;; esac
			case "$adbyby_update_min" in ''|*[!0123456789]*) return 1 ;; esac
			[ "$adbyby_update_hour" -ge 1 ] && [ "$adbyby_update_hour" -le 23 ] &&
			[ "$adbyby_update_min" -ge 1 ] && [ "$adbyby_update_min" -le 59 ] || return 1
			sed -i '/adbyby/d' "$adbyby_cron_file" || return 1
			printf '%s\n' "*/$adbyby_update_min */$adbyby_update_hour * * * /bin/sh /usr/bin/adbyby.sh G >/dev/null 2>&1" >> "$adbyby_cron_file" || return 1
			logger -t "adbyby" "设置每隔$adbyby_update_hour时$adbyby_update_min分，自动更新规则！"
			;;
		2)
			sed -i '/adbyby/d' "$adbyby_cron_file" || return 1
			;;
		*)
			logger -t "adbyby" "Adbyby cron更新模式无效。"
			return 1
			;;
	esac
	return 0
}

del_cron()
{
	sed -i '/adbyby/d' /etc/storage/cron/crontabs/$http_username
}

adbyby_cleanup_blockip_stage()
{
	adbyby_blockip_cleanup_status=0
	if [ -n "$adbyby_blockip_file" ]; then
		if rm -f "$adbyby_blockip_file"; then
			adbyby_blockip_file=""
		else
			adbyby_blockip_cleanup_status=$?
		fi
	fi
	if [ -n "$adbyby_blockip_set" ]; then
		if ipset -! destroy "$adbyby_blockip_set" >/dev/null 2>&1; then
			adbyby_blockip_set=""
		else
			adbyby_blockip_cleanup_step_status=$?
			[ "$adbyby_blockip_cleanup_status" -ne 0 ] || adbyby_blockip_cleanup_status=$adbyby_blockip_cleanup_step_status
		fi
	fi
	if [ -n "$adbyby_blockip_stage_dir" ] && [ -z "$adbyby_blockip_set" ]; then
		if rm -rf "$adbyby_blockip_stage_dir"; then
			if [ "$ADBYBY_PRIVATE_STAGE_DIR" = "$adbyby_blockip_stage_dir" ]; then ADBYBY_PRIVATE_STAGE_DIR=""; fi
			adbyby_blockip_stage_dir=""
		else
			adbyby_blockip_cleanup_step_status=$?
			[ "$adbyby_blockip_cleanup_status" -ne 0 ] || adbyby_blockip_cleanup_status=$adbyby_blockip_cleanup_step_status
		fi
	fi
	return "$adbyby_blockip_cleanup_status"
}

# Build a complete replacement off-line, then atomically exchange the set
# referenced by the live iptables rules. A failed parse/restore never mutates
# the current blockip inventory.
adbyby_refresh_blockip_set()
{
	adbyby_blockip_set=""
	adbyby_blockip_file=""
	adbyby_blockip_stage_dir=""
	adbyby_create_private_stage_dir /tmp adbyby-blockip || return 1
	adbyby_blockip_stage_dir="$ADBYBY_PRIVATE_STAGE_DIR"
	adbyby_blockip_file="$adbyby_blockip_stage_dir/blockip.restore"
	: > "$adbyby_blockip_file" || {
		adbyby_cleanup_blockip_stage || :
		return 1
	}
	adbyby_blockip_set=$(basename "$adbyby_blockip_stage_dir" | sed 's/-/_/g; s/\./_/g') || {
		adbyby_cleanup_blockip_stage || :
		return 1
	}
	[ -n "$adbyby_blockip_set" ] || {
		adbyby_cleanup_blockip_stage || :
		return 1
	}
	if ! chmod 600 "$adbyby_blockip_file" ||
	   ! awk -v set="$adbyby_blockip_set" '!/^$/&&!/^#/{printf("add %s %s\n",set,$0)}' "$PROG_PATH/blockip.conf" > "$adbyby_blockip_file"; then
		adbyby_cleanup_blockip_stage
		return 1
	fi
	if ! ipset -! destroy "$adbyby_blockip_set" >/dev/null 2>&1 ||
	   ! ipset create "$adbyby_blockip_set" hash:net family inet hashsize 1024 maxelem 65536; then
		adbyby_cleanup_blockip_stage
		return 1
	fi
	if ! ipset -! restore < "$adbyby_blockip_file" 2>/dev/null; then
		adbyby_cleanup_blockip_stage
		return 1
	fi
	if ! rm -f "$adbyby_blockip_file"; then
		adbyby_cleanup_blockip_stage
		return 1
	fi
	adbyby_blockip_file=""

	if ipset list blockip >/dev/null 2>&1; then
		# ipset swap preserves existing kernel references to the stable name.
		if ! ipset swap "$adbyby_blockip_set" blockip; then
			adbyby_cleanup_blockip_stage
			return 1
		fi
		# The staging name now owns the old, unreferenced set.
		if ! ipset destroy "$adbyby_blockip_set"; then
			logger -t "adbyby" "blockip已刷新，但旧集合清理失败：$adbyby_blockip_set"
			# Keep the private stage directory so a later refresh cannot reuse
			# an ipset name whose previous destroy failed.
			adbyby_blockip_stage_dir=""
			return 0
		fi
		adbyby_blockip_set=""
	else
		# Cold boot: no stable set exists yet, so publish the complete staged set.
		if ! ipset rename "$adbyby_blockip_set" blockip; then
			adbyby_cleanup_blockip_stage
			return 1
		fi
		adbyby_blockip_set=""
	fi
	if ! adbyby_discard_private_stage_dir "$adbyby_blockip_stage_dir"; then
		logger -t "adbyby" "blockip私有暂存目录清理失败。"
		return 1
	fi
	adbyby_blockip_stage_dir=""
	return 0
}

# Snapshot and validate the per-client rule count before changing firewall state.
# An empty NVRAM key is the legacy zero-entry default; backend errors and
# out-of-range/malformed values must not silently disable configured policy.
adbyby_read_static_ip_rules_count()
{
	adbyby_static_ip_rules_count=0
	case "$adbyby_ip_x" in
		1) ;;
		''|0) return 0 ;;
		*)
			logger -t "adbyby" "内网IP过滤开关值无效，拒绝修改防火墙。"
			return 22
			;;
	esac

	if adbyby_static_ip_rules_count=$(nvram get adbybyip_staticnum_x); then
		:
	else
		adbyby_static_ip_read_status=$?
		logger -t "adbyby" "无法读取内网IP规则数量 (status=$adbyby_static_ip_read_status)。"
		return "$adbyby_static_ip_read_status"
	fi

	case "$adbyby_static_ip_rules_count" in
		'') adbyby_static_ip_rules_count=0 ;;
		*[!0123456789]*)
			logger -t "adbyby" "内网IP规则数量无效，拒绝修改防火墙。"
			return 22
			;;
	esac
	while [ "${adbyby_static_ip_rules_count#0}" != "$adbyby_static_ip_rules_count" ]; do
		adbyby_static_ip_rules_count=${adbyby_static_ip_rules_count#0}
	done
	[ -n "$adbyby_static_ip_rules_count" ] || adbyby_static_ip_rules_count=0
	if [ "${#adbyby_static_ip_rules_count}" -gt 2 ] ||
	   [ "$adbyby_static_ip_rules_count" -gt "$ADBYBY_MAX_STATIC_IP_RULES" ]; then
		logger -t "adbyby" "内网IP规则数量超过安全上限$ADBYBY_MAX_STATIC_IP_RULES，拒绝修改防火墙。"
		return 22
	fi
	return 0
}

ip_rule()
{
	# add_rule() snapshots and validates the count before creating the chain.
	num="$adbyby_static_ip_rules_count"
	ipset -! -N adbyby_esc hash:ip || return 1
	$ipt_n -A ADBYBY -m set --match-set adbyby_esc dst -j RETURN || return 1
	if [ "$num" -gt 0 ]; then
		logger -t "adbyby" "设置内网IP过滤控制"
		i=1
		while [ "$i" -le "$num" ]; do
			j=$((i - 1))
			ip=$(nvram get "adbybyip_ip_x$j") || return $?
			mode=$(nvram get "adbybyip_ip_road_x$j") || return $?
			[ -n "$ip" ] || return 1
			case "$mode" in
				0)
					$ipt_n -A ADBYBY -s "$ip" -j RETURN || return 1
					logger -t "adbyby" "忽略$ip走AD过滤。"
					;;
				1)
					$ipt_n -A ADBYBY -s "$ip" -p tcp -j REDIRECT --to-ports 8118 || return 1
					$ipt_n -A ADBYBY -s "$ip" -j RETURN || return 1
					logger -t "adbyby" "设置$ip走全局过滤。"
					;;
				2)
					ipset -! -N adbyby_wan hash:ip || return 1
					$ipt_n -A ADBYBY -m set --match-set adbyby_wan dst -s "$ip" -p tcp -j REDIRECT --to-ports 8118 || return 1
					adbyby_publish_wan_dnsmasq_fragment || return 1
					logger -t "adbyby" "设置$ip走Plus+过滤。"
					;;
				*)
					return 1
					;;
			esac
			i=$((i + 1))
		done
	fi

	case "$wan_mode" in
	0)
		$ipt_n -A ADBYBY -p tcp -j REDIRECT --to-ports 8118 || return 1
		;;
	1)
		ipset -! -N adbyby_wan hash:ip || return 1
		$ipt_n -A ADBYBY -m set --match-set adbyby_wan dst -p tcp -j REDIRECT --to-ports 8118 || return 1
		;;
	2)
		$ipt_n -A ADBYBY -d 0.0.0.0/24 -j RETURN || return 1
		;;
	*)
		return 1
		;;
	esac

	# Refresh the stable set through an off-line replacement so removed
	# entries do not survive a firewall rebuild.
	adbyby_refresh_blockip_set || return 1
	iptables -I FORWARD -m set --match-set blockip dst -j DROP || return 1
	iptables -I OUTPUT -m set --match-set blockip dst -j DROP || return 1
}

# Root writes must never follow a managed-fragment symlink or write through a
# hard link. Validate the existing leaf, then atomically replace it from a
# private stage on the same filesystem.
adbyby_dnsmasq_output_is_replaceable()
{
	adbyby_dnsmasq_output_path="$1"
	[ -n "$adbyby_dnsmasq_output_path" ] || return 1
	[ ! -L "$adbyby_dnsmasq_output_path" ] || return 1
	[ ! -e "$adbyby_dnsmasq_output_path" ] || [ -f "$adbyby_dnsmasq_output_path" ]
}

adbyby_publish_dnsmasq_stage()
{
	adbyby_dnsmasq_stage_file="$1"
	adbyby_dnsmasq_target_file="$2"
	[ -n "$adbyby_dnsmasq_stage_file" ] && [ -n "$adbyby_dnsmasq_target_file" ] || return 1
	[ -f "$adbyby_dnsmasq_stage_file" ] && [ ! -L "$adbyby_dnsmasq_stage_file" ] || return 1
	adbyby_dnsmasq_output_is_replaceable "$adbyby_dnsmasq_target_file" || return 1
	chmod 0644 "$adbyby_dnsmasq_stage_file" || return 1
	mv -f "$adbyby_dnsmasq_stage_file" "$adbyby_dnsmasq_target_file" || return 1
}

adbyby_discard_dnsmasq_stage()
{
	[ -n "$1" ] || return 0
	rm -rf "$1" || return $?
	if [ "$ADBYBY_PRIVATE_STAGE_DIR" = "$1" ]; then ADBYBY_PRIVATE_STAGE_DIR=""; fi
}

# Per-client Plus+ routing needs the WAN ipset fragment even when global
# routing mode is not Plus+. Never redirect into the persistent final path.
adbyby_publish_wan_dnsmasq_fragment()
{
	mkdir -p "$ADBYBY_DNSMASQ_AD_DIR" || return 1
	[ -d "$ADBYBY_DNSMASQ_AD_DIR" ] && [ ! -L "$ADBYBY_DNSMASQ_AD_DIR" ] || return 1
	[ -f "$PROG_PATH/adhost.conf" ] && [ ! -L "$PROG_PATH/adhost.conf" ] || return 1
	adbyby_dnsmasq_output_is_replaceable "$WAN_FILE" || return 1
	adbyby_create_private_stage_dir "$ADBYBY_DNSMASQ_AD_DIR" .adbyby-config || return 1
	adbyby_wan_stage_dir="$ADBYBY_PRIVATE_STAGE_DIR"
if ! awk '!/^$/&&!/^#/{printf("ipset=/%s/'"adbyby_wan"'\n",$0)}' "$PROG_PATH/adhost.conf" > "$adbyby_wan_stage_dir/03-adbyby-ipset.conf"; then
		adbyby_discard_dnsmasq_stage "$adbyby_wan_stage_dir" || logger -t "adbyby" "无法清理WAN规则暂存目录。"
		return 1
	fi
	if ! adbyby_publish_dnsmasq_stage "$adbyby_wan_stage_dir/03-adbyby-ipset.conf" "$WAN_FILE"; then
		adbyby_discard_dnsmasq_stage "$adbyby_wan_stage_dir" || logger -t "adbyby" "无法清理WAN规则暂存目录。"
		return 1
	fi
	adbyby_discard_dnsmasq_stage "$adbyby_wan_stage_dir"
}

add_dns()
{
	mkdir -p "$ADBYBY_DNSMASQ_AD_DIR" || return 1
	[ -d "$ADBYBY_DNSMASQ_AD_DIR" ] && [ ! -L "$ADBYBY_DNSMASQ_AD_DIR" ] || {
		logger -t "adbyby" "Adbyby dnsmasq配置目录不安全。"
		return 1
	}
	mkdir -p /tmp/dnsmasq.d || return 1
	if ! anti_ad; then
		# Optional download/validation failures are harmless only after the
		# persistent include path is absent. Never reload dnsmasq with an
		# untrusted file, symlink or unexpected directory still in that path.
		if [ -e "$ADBYBY_ANTI_AD_FILE" ] || [ -L "$ADBYBY_ANTI_AD_FILE" ]; then
			logger -t "adbyby" "无法安全清理anti_AD规则目标，取消dnsmasq配置更新。"
			return 1
		fi
		logger -t "adbyby" "anti_AD不可用，继续处理其他dnsmasq规则。"
	fi
	block_ios=$(nvram get block_ios) || return 1
	block_douyin=$(nvram get block_douyin) || return 1

	adbyby_dnsmasq_esc_target="$ADBYBY_DNSMASQ_AD_DIR/06-dnsmasq.esc"
	adbyby_dnsmasq_black_target="$ADBYBY_DNSMASQ_AD_DIR/07-dnsmasq.black"
	adbyby_dnsmasq_douyin_target="$ADBYBY_DNSMASQ_AD_DIR/08-dnsmasq.douyin"
	adbyby_dnsmasq_output_is_replaceable "$adbyby_dnsmasq_esc_target" &&
		adbyby_dnsmasq_output_is_replaceable "$adbyby_dnsmasq_black_target" || {
		logger -t "adbyby" "Adbyby dnsmasq规则目标不是安全的普通文件。"
		return 1
	}
	if [ "$block_douyin" = "1" ]; then
		adbyby_dnsmasq_output_is_replaceable "$adbyby_dnsmasq_douyin_target" || {
			logger -t "adbyby" "Douyin dnsmasq规则目标不是安全的普通文件。"
			return 1
		}
	fi
	if [ "$wan_mode" = "1" ]; then
		adbyby_dnsmasq_output_is_replaceable "$WAN_FILE" || {
			logger -t "adbyby" "WAN dnsmasq规则目标不是安全的普通文件。"
			return 1
		}
	fi
	[ ! -L "$ADBYBY_HOSTS_CONFIG_FILE" ] && [ -f "$ADBYBY_HOSTS_CONFIG_FILE" ] || {
		logger -t "adbyby" "Adbyby dnsmasq主配置不是安全的普通文件。"
		return 1
	}

	adbyby_create_private_stage_dir "$ADBYBY_DNSMASQ_AD_DIR" .adbyby-config || return 1
	adbyby_dnsmasq_stage_dir="$ADBYBY_PRIVATE_STAGE_DIR"
	if ! awk '!/^$/&&!/^#/{printf("ipset=/%s/'"adbyby_esc"'\n",$0)}' "$PROG_PATH/adesc.conf" > "$adbyby_dnsmasq_stage_dir/06-dnsmasq.esc"; then
		adbyby_discard_dnsmasq_stage "$adbyby_dnsmasq_stage_dir" || logger -t "adbyby" "无法清理dnsmasq规则暂存目录。"
		return 1
	fi
	if ! awk '!/^$/&&!/^#/{printf("address=/%s/'"0.0.0.0"'\n",$0)}' "$PROG_PATH/adblack.conf" > "$adbyby_dnsmasq_stage_dir/07-dnsmasq.black"; then
		adbyby_discard_dnsmasq_stage "$adbyby_dnsmasq_stage_dir" || logger -t "adbyby" "无法清理dnsmasq规则暂存目录。"
		return 1
	fi
	if [ "$block_ios" = "1" ]; then
		printf '%s\n' 'address=/mesu.apple.com/0.0.0.0' >> "$adbyby_dnsmasq_stage_dir/07-dnsmasq.black" || {
			adbyby_discard_dnsmasq_stage "$adbyby_dnsmasq_stage_dir" || logger -t "adbyby" "无法清理dnsmasq规则暂存目录。"
			return 1
		}
	fi
	if [ "$block_douyin" = "1" ]; then
		printf '%s\n' \
			'address=/api.amemv.com/0.0.0.0' \
			'address=/.snssdk.com/0.0.0.0' \
			'address=/.douyin.com/0.0.0.0' > "$adbyby_dnsmasq_stage_dir/08-dnsmasq.douyin" || {
			adbyby_discard_dnsmasq_stage "$adbyby_dnsmasq_stage_dir" || logger -t "adbyby" "无法清理dnsmasq规则暂存目录。"
			return 1
		}
	fi
	if [ "$wan_mode" = "1" ]; then
		if ! awk '!/^$/&&!/^#/{printf("ipset=/%s/'"adbyby_wan"'\n",$0)}' "$PROG_PATH/adhost.conf" > "$adbyby_dnsmasq_stage_dir/03-adbyby-ipset.conf"; then
			adbyby_discard_dnsmasq_stage "$adbyby_dnsmasq_stage_dir" || logger -t "adbyby" "无法清理dnsmasq规则暂存目录。"
			return 1
		fi
	fi

	adbyby_publish_dnsmasq_stage "$adbyby_dnsmasq_stage_dir/06-dnsmasq.esc" "$adbyby_dnsmasq_esc_target" || {
		adbyby_discard_dnsmasq_stage "$adbyby_dnsmasq_stage_dir" || logger -t "adbyby" "无法清理dnsmasq规则暂存目录。"
		logger -t "adbyby" "发布Adbyby转义规则失败。"
		return 1
	}
	adbyby_publish_dnsmasq_stage "$adbyby_dnsmasq_stage_dir/07-dnsmasq.black" "$adbyby_dnsmasq_black_target" || {
		adbyby_discard_dnsmasq_stage "$adbyby_dnsmasq_stage_dir" || logger -t "adbyby" "无法清理dnsmasq规则暂存目录。"
		logger -t "adbyby" "发布Adbyby黑名单规则失败。"
		return 1
	}
	if [ "$block_douyin" = "1" ]; then
		adbyby_publish_dnsmasq_stage "$adbyby_dnsmasq_stage_dir/08-dnsmasq.douyin" "$adbyby_dnsmasq_douyin_target" || {
			adbyby_discard_dnsmasq_stage "$adbyby_dnsmasq_stage_dir" || logger -t "adbyby" "无法清理dnsmasq规则暂存目录。"
			logger -t "adbyby" "发布Douyin规则失败。"
			return 1
		}
	else
		rm -f "$adbyby_dnsmasq_douyin_target" || {
			adbyby_discard_dnsmasq_stage "$adbyby_dnsmasq_stage_dir" || logger -t "adbyby" "无法清理dnsmasq规则暂存目录。"
			return 1
		}
	fi
	if [ "$wan_mode" = "1" ]; then
		adbyby_publish_dnsmasq_stage "$adbyby_dnsmasq_stage_dir/03-adbyby-ipset.conf" "$WAN_FILE" || {
			adbyby_discard_dnsmasq_stage "$adbyby_dnsmasq_stage_dir" || logger -t "adbyby" "无法清理dnsmasq规则暂存目录。"
			logger -t "adbyby" "发布WAN dnsmasq规则失败。"
			return 1
		}
	fi

	# Replace, don't append through, the root-managed top-level DNSMasq
	# configuration. Create its stage beside it so rename remains atomic.
	adbyby_dnsmasq_hosts_dir=${ADBYBY_HOSTS_CONFIG_FILE%/*}
	[ -d "$adbyby_dnsmasq_hosts_dir" ] && [ ! -L "$adbyby_dnsmasq_hosts_dir" ] || {
		adbyby_discard_dnsmasq_stage "$adbyby_dnsmasq_stage_dir" || logger -t "adbyby" "无法清理dnsmasq规则暂存目录。"
		return 1
	}
	adbyby_create_private_stage_dir "$adbyby_dnsmasq_hosts_dir" .adbyby-dnsmasq || {
		adbyby_discard_dnsmasq_stage "$adbyby_dnsmasq_stage_dir" || logger -t "adbyby" "无法清理dnsmasq规则暂存目录。"
		return 1
	}
	adbyby_dnsmasq_hosts_stage_dir="$ADBYBY_PRIVATE_STAGE_DIR"
	adbyby_dnsmasq_hosts_stage="$adbyby_dnsmasq_hosts_stage_dir/dnsmasq.conf"
	: > "$adbyby_dnsmasq_hosts_stage" || {
		adbyby_discard_private_stage_dir "$adbyby_dnsmasq_hosts_stage_dir" || :
		adbyby_discard_dnsmasq_stage "$adbyby_dnsmasq_stage_dir" || logger -t "adbyby" "无法清理dnsmasq规则暂存目录。"
		return 1
	}
	if ! sed '/dnsmasq-adbyby/d' "$ADBYBY_HOSTS_CONFIG_FILE" > "$adbyby_dnsmasq_hosts_stage" ||
	   ! printf '%s\n' "conf-dir=$ADBYBY_DNSMASQ_AD_DIR" >> "$adbyby_dnsmasq_hosts_stage" ||
	   ! adbyby_publish_dnsmasq_stage "$adbyby_dnsmasq_hosts_stage" "$ADBYBY_HOSTS_CONFIG_FILE"; then
		adbyby_discard_private_stage_dir "$adbyby_dnsmasq_hosts_stage_dir" || logger -t "adbyby" "无法清理dnsmasq主配置暂存目录。"
		adbyby_discard_dnsmasq_stage "$adbyby_dnsmasq_stage_dir" || logger -t "adbyby" "无法清理dnsmasq规则暂存目录。"
		logger -t "adbyby" "发布Adbyby dnsmasq入口失败。"
		return 1
	fi
	adbyby_discard_private_stage_dir "$adbyby_dnsmasq_hosts_stage_dir" || {
		logger -t "adbyby" "无法清理dnsmasq主配置暂存目录。"
		return 1
	}
	adbyby_discard_dnsmasq_stage "$adbyby_dnsmasq_stage_dir" || {
		logger -t "adbyby" "无法清理dnsmasq规则暂存目录。"
		return 1
	}
	return 0
}
del_dns()
{
	adbyby_del_dns_status=0

	if sed -i '/dnsmasq-adbyby/d' /etc/storage/dnsmasq/dnsmasq.conf; then
		:
	else
		adbyby_del_dns_status=$?
		logger -t "adbyby" "移除Adbyby dnsmasq入口失败 (status=$adbyby_del_dns_status)。"
	fi
	#sed -i '/tvhosts/d' /etc/storage/dnsmasq/dnsmasq.conf
	if adbyby_remove_generated_hosts_config; then
		:
	else
		adbyby_del_dns_step_status=$?
		[ "$adbyby_del_dns_status" -ne 0 ] || adbyby_del_dns_status=$adbyby_del_dns_step_status
		logger -t "adbyby" "移除Adbyby hosts配置失败 (status=$adbyby_del_dns_step_status)。"
	fi
	if rm -f /tmp/dnsmasq.d/dnsmasq-adbyby.conf; then
		:
	else
		adbyby_del_dns_step_status=$?
		[ "$adbyby_del_dns_status" -ne 0 ] || adbyby_del_dns_status=$adbyby_del_dns_step_status
		logger -t "adbyby" "移除临时Adbyby dnsmasq配置失败 (status=$adbyby_del_dns_step_status)。"
	fi
	if adbyby_cleanup_dnsmasq_ad_dir "$ADBYBY_DNSMASQ_AD_DIR"; then
		:
	else
		adbyby_del_dns_step_status=$?
		[ "$adbyby_del_dns_status" -ne 0 ] || adbyby_del_dns_status=$adbyby_del_dns_step_status
		logger -t "adbyby" "清理Adbyby dnsmasq规则失败 (status=$adbyby_del_dns_step_status)。"
	fi
	if rm -f /tmp/adbyby_host.conf; then
		:
	else
		adbyby_del_dns_step_status=$?
		[ "$adbyby_del_dns_status" -ne 0 ] || adbyby_del_dns_status=$adbyby_del_dns_step_status
		logger -t "adbyby" "移除临时Adbyby hosts文件失败 (status=$adbyby_del_dns_step_status)。"
	fi
	return "$adbyby_del_dns_status"
}

save_adbyby_rule_snapshot()
(
	# /home/root is a 0700 tmpfs directory created by dev_init.sh.
	save_dir="${1:-/home/root}"
	[ -d "$save_dir" ] && [ ! -L "$save_dir" ] || return 1
	umask 077
	raw_file="$save_dir/.adbyby-save.raw.$$"
	next_file="$save_dir/.adbyby-save.next.$$"
	final_file="$save_dir/.adbyby.save"
	( set -C; : > "$raw_file" ) 2>/dev/null || return 1
	if ! iptables-save > "$raw_file"; then
		rm -f "$raw_file" "$next_file"; return 1
	fi
	if ! grep -E "ADBYBY|--match-set blockip|^\\*|^COMMIT" "$raw_file" >/dev/null; then
		rm -f "$raw_file" "$next_file"; return 1
	fi
	( set -C; : > "$next_file" ) 2>/dev/null || { rm -f "$raw_file"; return 1; }
	if ! grep -E "ADBYBY|--match-set blockip|^\\*|^COMMIT" "$raw_file" | sed -e "s/^-A \\(FORWARD\\|OUTPUT\\|PREROUTING\\)/-I \\1 1/" > "$next_file"; then
		rm -f "$raw_file" "$next_file"; return 1
	fi
	if [ ! -s "$next_file" ] || ! chmod 600 "$next_file" ||
	   ! mv -f "$next_file" "$final_file"; then
		rm -f "$raw_file" "$next_file"; return 1
	fi
	rm -f "$raw_file"
)

adbyby_remove_rule_snapshot()
(
	# A deleted add-on must not leave a stale privileged iptables-restore input.
	# Do not follow a path that redirects cleanup outside the private directory.
	save_dir="${1:-/home/root}"
	[ ! -L "$save_dir" ] || return 1
	if [ ! -e "$save_dir" ]; then
		return 0
	fi
	[ -d "$save_dir" ] || return 1
	rm -f "$save_dir/.adbyby.save" "$save_dir"/.adbyby-save.raw.* "$save_dir"/.adbyby-save.next.*
)

adbyby_abort_rule_setup()
{
	reason="$1"
	# Best-effort cleanup: PREROUTING is added only after every prerequisite succeeds.
	del_rule >/dev/null 2>&1
	logger -t "adbyby" "防火墙规则安装失败（$reason），已尝试清理部分规则。"
}

add_rule()
{
	adbyby_read_static_ip_rules_count || return $?
	if ! $ipt_n -N ADBYBY; then
		logger -t "adbyby" "防火墙规则安装失败：无法创建 ADBYBY 链。"
		return 1
	fi
	if ! $ipt_n -A ADBYBY -d 0.0.0.0/8 -j RETURN ||
	   ! $ipt_n -A ADBYBY -d 10.0.0.0/8 -j RETURN ||
	   ! $ipt_n -A ADBYBY -d 127.0.0.0/8 -j RETURN ||
	   ! $ipt_n -A ADBYBY -d 169.254.0.0/16 -j RETURN ||
	   ! $ipt_n -A ADBYBY -d 172.16.0.0/12 -j RETURN ||
	   ! $ipt_n -A ADBYBY -d 192.168.0.0/16 -j RETURN ||
	   ! $ipt_n -A ADBYBY -d 224.0.0.0/4 -j RETURN ||
	   ! $ipt_n -A ADBYBY -d 240.0.0.0/4 -j RETURN; then
		adbyby_abort_rule_setup "NAT chain base rules"
		return 1
	fi
	if ! ip_rule; then
		adbyby_abort_rule_setup "ipset or filter rules"
		return 1
	fi
	logger -t "adbyby" "添加8118透明代理端口。"
	if ! $ipt_n -I PREROUTING -p tcp --dport 80 -j ADBYBY; then
		adbyby_abort_rule_setup "PREROUTING redirect"
		return 1
	fi
	if save_adbyby_rule_snapshot; then
		logger -t "adbyby" "保存adbyby防火墙规则成功！"
	else
		# Runtime rules are already active; retain existing behavior but report
		# that the startup snapshot could not be refreshed.
		logger -t "adbyby" "保存adbyby防火墙规则失败！可能会造成重启后过滤广告失效，需要手动关闭再打开ADBYBY！"
	fi
	return 0
}

# Kernel command exit codes alone cannot distinguish an already-absent
# rule/set from a failed delete. Verify the authoritative post-state instead.
adbyby_verify_rule_cleanup()
{
	if adbyby_cleanup_fw_after=$(iptables-save); then
		:
	else
		adbyby_cleanup_status=$?
		logger -t "adbyby" "无法读取清理后的iptables状态 (status=$adbyby_cleanup_status)。"
		return "$adbyby_cleanup_status"
	fi
	if printf '%s\n' "$adbyby_cleanup_fw_after" |
	   grep -E '(^:ADBYBY([[:space:]]|$)|^-A [^ ]+ -j ADBYBY([[:space:]]|$)|^-A [^ ]+ .* -j ADBYBY([[:space:]]|$)|^-A [^ ]+ .*--match-set (adbyby_esc|adbyby_wan|blockip)([[:space:]]|$))' >/dev/null; then
		logger -t "adbyby" "iptables中仍残留Adbyby链、跳转或ipset引用。"
		return 1
	else
		adbyby_cleanup_match_status=$?
		[ "$adbyby_cleanup_match_status" -eq 1 ] || return "$adbyby_cleanup_match_status"
	fi

	if adbyby_cleanup_ipsets_after=$(ipset list -name); then
		:
	else
		adbyby_cleanup_status=$?
		logger -t "adbyby" "无法读取清理后的ipset状态 (status=$adbyby_cleanup_status)。"
		return "$adbyby_cleanup_status"
	fi
	for adbyby_cleanup_set in adbyby_esc adbyby_wan blockip; do
		if printf '%s\n' "$adbyby_cleanup_ipsets_after" | grep -Fqx "$adbyby_cleanup_set"; then
			logger -t "adbyby" "ipset中仍残留Adbyby集合：$adbyby_cleanup_set"
			return 1
		else
			adbyby_cleanup_match_status=$?
			[ "$adbyby_cleanup_match_status" -eq 1 ] || return "$adbyby_cleanup_match_status"
		fi
	done
	return 0
}

del_rule()
{
	adbyby_del_rule_status=0
	if adbyby_remove_rule_snapshot; then
		:
	else
		adbyby_del_rule_status=$?
		logger -t "adbyby" "清理防火墙规则快照失败；后续防火墙重建可能仍尝试恢复旧规则。"
	fi
	# Deletions remain idempotent. Verified absence, not an expected delete
	# exit code, determines success when an object was already missing.
	$ipt_n -D PREROUTING -p tcp --dport 80 -j ADBYBY 2>/dev/null || :
	$ipt_n -F ADBYBY 2>/dev/null || :
	$ipt_n -X ADBYBY 2>/dev/null || :
	iptables -D FORWARD -m set --match-set blockip dst -j DROP 2>/dev/null || :
	iptables -D OUTPUT -m set --match-set blockip dst -j DROP 2>/dev/null || :
	ipset -F adbyby_esc 2>/dev/null || :
	ipset -X adbyby_esc 2>/dev/null || :
	ipset -F adbyby_wan 2>/dev/null || :
	ipset -X adbyby_wan 2>/dev/null || :
	ipset -F blockip 2>/dev/null || :
	ipset -X blockip 2>/dev/null || :
	if adbyby_verify_rule_cleanup; then
		:
	else
		adbyby_del_cleanup_status=$?
		[ "$adbyby_del_rule_status" -ne 0 ] || adbyby_del_rule_status=$adbyby_del_cleanup_status
		logger -t "adbyby" "内核防火墙/ipset清理后置条件未满足 (status=$adbyby_del_cleanup_status)。"
	fi
	if [ "$adbyby_del_rule_status" -ne 0 ]; then
		logger -t "adbyby" "防火墙规则清理不完整，拒绝报告关闭成功 (status=$adbyby_del_rule_status)。"
		return "$adbyby_del_rule_status"
	fi
	logger -t "adbyby" "已关闭全部8118透明代理端口。"
	return 0
}
reload_rule()
{
	config_load adbyby
	config_foreach get_config adbyby
	del_rule || return $?
	if adbyby_firewall_rules_present; then
		return 0
	else
		adbyby_reload_firewall_status=$?
	fi
	case "$adbyby_reload_firewall_status" in
		1) add_rule ;;
		*) return "$adbyby_reload_firewall_status" ;;
	esac
}

adbyby_uprules()
{
	adbyby_close || {
		logger -t "adbyby" "规则更新因Adbyby停止验证失败而取消。"
		return 1
	}
	addscripts
	if [ ! -f "$PROG_PATH/adbyby" ]; then
	logger -t "adbyby" "adbyby程序文件不存在，正在解压..."
	tar -xzvf "/etc_ro/adbyby.tar.gz" -C "/tmp"
	logger -t "adbyby" "成功解压至：$PROG_PATH"
	fi
	#if [ $abp_mode -eq 1 ]; then
	#/tmp/adbyby/adblock.sh &
	#fi
	#/tmp/adbyby/adupdate.sh &
	if ! add_rules; then
		logger -t "adbyby" "规则准备失败，保持Adbyby关闭。"
		return 1
	fi
	adbyby_launch_daemon || return $?
	if adbyby_publish_started_service 0; then
		return 0
	else
		adbyby_update_status=$?
	fi
	adbyby_rollback_failed_start "$adbyby_publish_failure_stage" "$adbyby_update_status" || :
	return "$adbyby_update_status"
}

#updateadb()
#{
#	/tmp/adbyby/adblock.sh &
#}
adbyby_validate_dnsmasq_fragment()
{
	adbyby_fragment_file="$1"
	[ -f "$adbyby_fragment_file" ] && [ ! -L "$adbyby_fragment_file" ] &&
	[ -s "$adbyby_fragment_file" ] || return 1
	adbyby_fragment_bytes=$(wc -c < "$adbyby_fragment_file" | awk '{print $1}') || return 1
	case "$adbyby_fragment_bytes" in ''|*[!0123456789]*) return 1 ;; esac
	[ "$adbyby_fragment_bytes" -le 16777216 ] || return 1
	awk '
		length($0) > 512 { invalid = 1; next }
		/^#/ { next }
		/^$/ { next }
		{
			if ($0 !~ /^address=\/[A-Za-z0-9_-]+(\.[A-Za-z0-9_-]+)*\/$/) {
				invalid = 1
				next
			}
			domain = substr($0, 10, length($0) - 10)
			if (length(domain) > 253 || domain ~ /\.\./ ||
			    domain ~ /(^|\.)-/ || domain ~ /-(\.|$)/ || domain ~ /\.$/) {
				invalid = 1
				next
			}
			label_count = split(domain, labels, /\./)
			for (i = 1; i <= label_count; i++) {
				if (length(labels[i]) > 63) {
					invalid = 1
				}
			}
			count++
		}
		END {
			if (invalid || count < 1) exit 1
			print count
		}
	' "$adbyby_fragment_file"
}

adbyby_anti_ad_cache_is_usable()
{
	adbyby_cache_file="$1"
	[ -f "$adbyby_cache_file" ] && [ ! -L "$adbyby_cache_file" ] &&
	[ -s "$adbyby_cache_file" ] || return 1
	adbyby_validate_dnsmasq_fragment "$adbyby_cache_file" >/dev/null
}

adbyby_prepare_anti_ad()
{
	(
		umask 077
		adbyby_prepare_anti_ad_transaction "$1" "${2:-$ADBYBY_ANTI_AD_FILE}"
	)
}

adbyby_prepare_anti_ad_transaction()
{
	adbyby_anti_ad_url="$1"
	adbyby_anti_ad_file="${2:-$ADBYBY_ANTI_AD_FILE}"
	adbyby_anti_ad_dir="${adbyby_anti_ad_file%/*}"
	adbyby_valid_https_url "$adbyby_anti_ad_url" || return 1
	[ -d "$adbyby_anti_ad_dir" ] && [ ! -L "$adbyby_anti_ad_dir" ] || return 1
	if [ -e "$adbyby_anti_ad_file" ] || [ -L "$adbyby_anti_ad_file" ]; then
		[ -f "$adbyby_anti_ad_file" ] && [ ! -L "$adbyby_anti_ad_file" ] || return 1
	fi
	# Stage on the same filesystem as the persistent conf-dir target.
	adbyby_create_private_stage_dir "$adbyby_anti_ad_dir" .anti-ad || return 1
	adbyby_anti_ad_stage_dir="$ADBYBY_PRIVATE_STAGE_DIR"
	trap 'rm -rf "$adbyby_anti_ad_stage_dir"' 0
	trap 'exit 1' HUP INT TERM
	adbyby_anti_ad_download="$adbyby_anti_ad_stage_dir/anti-ad.raw"
	adbyby_download_https_200 "$adbyby_anti_ad_url" "$adbyby_anti_ad_download" 16777216 || return 1
	adbyby_anti_ad_count=$(adbyby_validate_dnsmasq_fragment "$adbyby_anti_ad_download") || return 1
	chmod 0644 "$adbyby_anti_ad_download" || return 1
	[ -d "$adbyby_anti_ad_dir" ] && [ ! -L "$adbyby_anti_ad_dir" ] || return 1
	if [ -e "$adbyby_anti_ad_file" ] || [ -L "$adbyby_anti_ad_file" ]; then
		[ -f "$adbyby_anti_ad_file" ] && [ ! -L "$adbyby_anti_ad_file" ] || return 1
	fi
	mv -f "$adbyby_anti_ad_download" "$adbyby_anti_ad_file" || return 1
	printf '%s\n' "$adbyby_anti_ad_count"
}

anti_ad()
{
	adbyby_anti_ad_enabled=$(nvram get anti_ad 2>/dev/null) || return $?
	if [ "$adbyby_anti_ad_enabled" != "1" ]; then
		if ! adbyby_remove_anti_ad_fragment "$ADBYBY_ANTI_AD_FILE"; then
			logger -t "adbyby" "anti_AD已关闭，但无法安全移除旧规则文件。"
			return 1
		fi
		nvram set anti_ad_count=0 || return 1
		return 0
	fi
	adbyby_anti_ad_url=$(nvram get anti_ad_link 2>/dev/null) || return $?
	if adbyby_anti_ad_count=$(adbyby_prepare_anti_ad "$adbyby_anti_ad_url" "$ADBYBY_ANTI_AD_FILE"); then
		logger -t "adbyby" "anti_AD下载成功，已安全发布规则。"
	else
		if adbyby_anti_ad_cache_is_usable "$ADBYBY_ANTI_AD_FILE"; then
			adbyby_anti_ad_count=$(adbyby_validate_dnsmasq_fragment "$ADBYBY_ANTI_AD_FILE") || return 1
			logger -t "adbyby" "anti_AD更新失败，保留上一次有效规则。"
		else
			adbyby_anti_ad_count=0
			if ! adbyby_remove_anti_ad_fragment "$ADBYBY_ANTI_AD_FILE"; then
				logger -t "adbyby" "无法移除不可信的anti_AD规则目标。"
				return 1
			fi
			logger -t "adbyby" "anti_AD下载或格式校验失败，未启用无效规则。"
		fi
	fi
	nvram set anti_ad_count="$adbyby_anti_ad_count"
}

adbyby_remove_anti_ad_fragment()
{
	adbyby_remove_file="$1"
	[ -n "$adbyby_remove_file" ] || return 1
	if [ -L "$adbyby_remove_file" ]; then
		# unlink the link itself; never follow its referent.
		rm -f "$adbyby_remove_file"
		return $?
	fi
	[ -e "$adbyby_remove_file" ] || return 0
	[ ! -d "$adbyby_remove_file" ] || return 1
	rm -f "$adbyby_remove_file"
}

adbyby_cleanup_dnsmasq_ad_dir()
{
	adbyby_cleanup_dir="$1"
	[ -n "$adbyby_cleanup_dir" ] || return 1
	[ ! -L "$adbyby_cleanup_dir" ] || return 1
	[ -d "$adbyby_cleanup_dir" ] || {
		[ ! -e "$adbyby_cleanup_dir" ] && return 0
		return 1
	}

	adbyby_cleanup_enabled=$(nvram get anti_ad 2>/dev/null) || return $?
	adbyby_keep_anti_ad=0
	if [ "$adbyby_cleanup_enabled" = "1" ] &&
	   adbyby_anti_ad_cache_is_usable "$ADBYBY_ANTI_AD_FILE"; then
		adbyby_cleanup_count=$(adbyby_validate_dnsmasq_fragment "$ADBYBY_ANTI_AD_FILE") || return 1
		nvram set anti_ad_count="$adbyby_cleanup_count" || return 1
		adbyby_keep_anti_ad=1
	else
		if ! adbyby_remove_anti_ad_fragment "$ADBYBY_ANTI_AD_FILE"; then
			logger -t "adbyby" "无法安全移除不可用的anti_AD缓存。"
			return 1
		fi
		nvram set anti_ad_count=0 || return 1
	fi

	for adbyby_cleanup_entry in "$adbyby_cleanup_dir"/*; do
		[ -e "$adbyby_cleanup_entry" ] || [ -L "$adbyby_cleanup_entry" ] || continue
		if [ "$adbyby_cleanup_entry" = "$ADBYBY_ANTI_AD_FILE" ] &&
		   [ "$adbyby_keep_anti_ad" = "1" ]; then
			continue
		fi
		rm -f "$adbyby_cleanup_entry" || return 1
	done
	# Remove abandoned private staging areas left by an unclean process exit.
	for adbyby_cleanup_stage in "$adbyby_cleanup_dir"/.anti-ad.*; do
		[ -e "$adbyby_cleanup_stage" ] || [ -L "$adbyby_cleanup_stage" ] || continue
		if [ -L "$adbyby_cleanup_stage" ]; then
			rm -f "$adbyby_cleanup_stage" || return 1
		elif [ -d "$adbyby_cleanup_stage" ]; then
			rm -rf "$adbyby_cleanup_stage" || return 1
		else
			rm -f "$adbyby_cleanup_stage" || return 1
		fi
	done
	return 0
}


adbyby_remove_generated_hosts_config()
{
	adbyby_hosts_config_file="${1:-/etc/storage/dnsmasq/dnsmasq.conf}"
	adbyby_hosts_file="${2:-$PROG_PATH/hosts}"
	[ -f "$adbyby_hosts_config_file" ] || return 0
	adbyby_hosts_entry="addn-hosts=$adbyby_hosts_file"
	adbyby_escaped_hosts_entry=$(printf '%s\n' "$adbyby_hosts_entry" | sed 's/[][\\/.^$*]/\\&/g') || return 1
	sed -i "/^$adbyby_escaped_hosts_entry\$/d" "$adbyby_hosts_config_file"
}

adbyby_validate_hosts_file()
{
	adbyby_hosts_input="$1"
	adbyby_hosts_output="$2"
	adbyby_hosts_max_bytes="$3"
	[ -f "$adbyby_hosts_input" ] && [ ! -L "$adbyby_hosts_input" ] && [ -s "$adbyby_hosts_input" ] || return 1
	case "$adbyby_hosts_max_bytes" in ''|*[!0123456789]*) return 1 ;; esac
	[ "$adbyby_hosts_max_bytes" -gt 0 ] && [ "$adbyby_hosts_max_bytes" -le 16777216 ] || return 1
	adbyby_hosts_input_bytes=$(wc -c < "$adbyby_hosts_input" | awk '{print $1}') || return 1
	case "$adbyby_hosts_input_bytes" in ''|*[!0123456789]*) return 1 ;; esac
	[ "$adbyby_hosts_input_bytes" -le "$adbyby_hosts_max_bytes" ] || return 1
	if [ -n "$adbyby_hosts_output" ]; then
		[ "$adbyby_hosts_output" != "$adbyby_hosts_input" ] || return 1
		( set -C; : > "$adbyby_hosts_output" ) 2>/dev/null || return 1
	else
		adbyby_hosts_output="/dev/null"
	fi
	awk -v output="$adbyby_hosts_output" '
		function valid_ipv4(address, octets, count, i, value) {
			if (address !~ /^[0-9][0-9.]*$/) return 0
			count = split(address, octets, /\./)
			if (count != 4) return 0
			for (i = 1; i <= 4; i++) {
				if (octets[i] !~ /^[0-9]+$/ || length(octets[i]) > 3) return 0
				if (length(octets[i]) > 1 && substr(octets[i], 1, 1) == "0") return 0
				value = octets[i] + 0
				if (value > 255) return 0
			}
			return 1
		}
		function valid_ipv6(address, parts, count, i, compressed, groups, normalized) {
			if (address !~ /^[0-9A-Fa-f:]+$/ || index(address, ":") == 0 || address ~ /:::/) return 0
			compressed = (index(address, "::") > 0)
			normalized = address
			if (compressed) {
				sub(/::/, "X", normalized)
				if (index(normalized, "::") > 0) return 0
			} else if (substr(address, 1, 1) == ":" || substr(address, length(address), 1) == ":") return 0
			count = split(address, parts, /:/)
			groups = 0
			for (i = 1; i <= count; i++) {
				if (parts[i] == "") continue
				if (length(parts[i]) > 4 || parts[i] !~ /^[0-9A-Fa-f]+$/) return 0
				groups++
			}
			if (compressed) return groups < 8
			return groups == 8
		}
		function valid_address(address) {
			if (index(address, ":") > 0) return valid_ipv6(address)
			return valid_ipv4(address)
		}
		function valid_hostname(name, labels, count, i, label) {
			if (length(name) > 254 || name !~ /^[A-Za-z0-9_.-]+$/) return 0
			if (substr(name, length(name), 1) == ".") name = substr(name, 1, length(name) - 1)
			if (name == "" || length(name) > 253) return 0
			count = split(name, labels, /\./)
			for (i = 1; i <= count; i++) {
				label = labels[i]
				if (length(label) < 1 || length(label) > 63) return 0
				if (length(label) == 1) {
					if (label !~ /^[A-Za-z0-9_]$/) return 0
				} else if (label !~ /^[A-Za-z0-9_][A-Za-z0-9_-]*[A-Za-z0-9_]$/) return 0
			}
			return 1
		}
		{
			line = $0
			sub(/\r$/, "", line)
			if (length(line) > 1024) { invalid = 1; next }
			sub(/^[ \t]+/, "", line)
			sub(/[ \t]+$/, "", line)
			if (line == "" || line ~ /^#/) next
			fields_count = split(line, fields, /[ \t]+/)
			if (fields_count < 2 || !valid_address(fields[1])) { invalid = 1; next }
			normalized = fields[1]
			names = 0
			record_invalid = 0
			for (i = 2; i <= fields_count; i++) {
				if (substr(fields[i], 1, 1) == "#") break
				if (!valid_hostname(fields[i])) { invalid = 1; record_invalid = 1; break }
				normalized = normalized " " fields[i]
				names++
			}
			if (names < 1) { invalid = 1; record_invalid = 1 }
			if (!record_invalid) { print normalized >> output; records++ }
		}
		END { close(output); if (invalid || records == 0) exit 1 }
	' "$adbyby_hosts_input"
}

adbyby_prepare_hosts_transaction()
(
	umask 077
	adbyby_hosts_destination="$PROG_PATH/hosts"
	[ -d "$PROG_PATH" ] && [ ! -L "$PROG_PATH" ] || return 1
	if [ -e "$adbyby_hosts_destination" ] || [ -L "$adbyby_hosts_destination" ]; then
		[ -f "$adbyby_hosts_destination" ] && [ ! -L "$adbyby_hosts_destination" ] || return 1
	fi
	[ -f "$ADBYBY_HOST_LIST_FILE" ] && [ ! -L "$ADBYBY_HOST_LIST_FILE" ] && [ -r "$ADBYBY_HOST_LIST_FILE" ] || return 1
	adbyby_hosts_config_bytes=$(wc -c < "$ADBYBY_HOST_LIST_FILE" | awk '{print $1}') || return 1
	case "$adbyby_hosts_config_bytes" in ''|*[!0123456789]*) return 1 ;; esac
	[ "$adbyby_hosts_config_bytes" -le "$ADBYBY_HOST_MAX_CONFIG_BYTES" ] || return 1
	adbyby_create_private_stage_dir "$PROG_PATH" .adbyby-hosts || return 1
	adbyby_hosts_stage="$ADBYBY_PRIVATE_STAGE_DIR"
	trap 'rm -rf "$adbyby_hosts_stage"' 0
	trap 'exit 1' HUP INT TERM
	adbyby_hosts_aggregate="$adbyby_hosts_stage/all.hosts"
	( set -C; : > "$adbyby_hosts_aggregate" ) 2>/dev/null || return 1
	adbyby_hosts_source_count=0
	while IFS= read -r adbyby_hosts_url || [ -n "$adbyby_hosts_url" ]; do
		case "$adbyby_hosts_url" in ''|'#'*) continue ;; esac
		adbyby_hosts_source_count=$((adbyby_hosts_source_count + 1))
		[ "$adbyby_hosts_source_count" -le "$ADBYBY_HOST_MAX_SOURCES" ] || return 1
		adbyby_hosts_source="$adbyby_hosts_stage/source.$adbyby_hosts_source_count"
		adbyby_hosts_validated="$adbyby_hosts_stage/validated.$adbyby_hosts_source_count"
		if ! adbyby_download_https_200 "$adbyby_hosts_url" "$adbyby_hosts_source" "$ADBYBY_HOST_SOURCE_MAX_BYTES"; then
			logger -t "adbyby" "Hosts列表第 $adbyby_hosts_source_count 个来源下载或HTTPS校验失败。"
			return 1
		fi
		if ! adbyby_validate_hosts_file "$adbyby_hosts_source" "$adbyby_hosts_validated" "$ADBYBY_HOST_SOURCE_MAX_BYTES"; then
			logger -t "adbyby" "Hosts列表第 $adbyby_hosts_source_count 个来源格式无效。"
			return 1
		fi
		adbyby_hosts_source_bytes=$(wc -c < "$adbyby_hosts_validated" | awk '{print $1}') || return 1
		adbyby_hosts_aggregate_bytes=$(wc -c < "$adbyby_hosts_aggregate" | awk '{print $1}') || return 1
		case "$adbyby_hosts_source_bytes:$adbyby_hosts_aggregate_bytes" in *[!0123456789:]*) return 1 ;; esac
		[ $((adbyby_hosts_source_bytes + adbyby_hosts_aggregate_bytes)) -le "$ADBYBY_HOST_TOTAL_MAX_BYTES" ] || return 1
		cat "$adbyby_hosts_validated" >> "$adbyby_hosts_aggregate" || return 1
	done < "$ADBYBY_HOST_LIST_FILE"
	[ "$adbyby_hosts_source_count" -gt 0 ] && [ -s "$adbyby_hosts_aggregate" ] || return 1
	LC_ALL=C sort "$adbyby_hosts_aggregate" > "$adbyby_hosts_stage/hosts.sorted" || return 1
	uniq "$adbyby_hosts_stage/hosts.sorted" > "$adbyby_hosts_stage/hosts.next" || return 1
	[ -s "$adbyby_hosts_stage/hosts.next" ] || return 1
	adbyby_hosts_final_bytes=$(wc -c < "$adbyby_hosts_stage/hosts.next" | awk '{print $1}') || return 1
	case "$adbyby_hosts_final_bytes" in ''|*[!0123456789]*) return 1 ;; esac
	[ "$adbyby_hosts_final_bytes" -le "$ADBYBY_HOST_TOTAL_MAX_BYTES" ] || return 1
	adbyby_validate_hosts_file "$adbyby_hosts_stage/hosts.next" "" "$ADBYBY_HOST_TOTAL_MAX_BYTES" || return 1
	if [ -e "$adbyby_hosts_destination" ] || [ -L "$adbyby_hosts_destination" ]; then
		[ -f "$adbyby_hosts_destination" ] && [ ! -L "$adbyby_hosts_destination" ] || return 1
	fi
	chmod 0644 "$adbyby_hosts_stage/hosts.next" || return 1
	mv -f "$adbyby_hosts_stage/hosts.next" "$adbyby_hosts_destination" || return 1
)

adbyby_hosts_cache_is_usable()
{
	[ -d "$PROG_PATH" ] && [ ! -L "$PROG_PATH" ] &&
		[ -f "$PROG_PATH/hosts" ] && [ ! -L "$PROG_PATH/hosts" ] &&
		[ -s "$PROG_PATH/hosts" ] &&
		adbyby_validate_hosts_file "$PROG_PATH/hosts" "" "$ADBYBY_HOST_TOTAL_MAX_BYTES"
}

hosts_ads()
{
	adbyby_hosts_enabled=$(nvram get hosts_ad) || return 1
	if [ "$adbyby_hosts_enabled" != "1" ]; then
		nvram set adbyby_hostsad=0 || return 1
		return 0
	fi
	if ! adbyby_prepare_hosts_transaction; then
		if ! adbyby_hosts_cache_is_usable; then
			logger -t "adbyby" "Hosts列表更新失败且不存在有效的上一次完整列表，拒绝发布。"
			nvram set adbyby_hostsad=0 || return 1
			if ! adbyby_remove_generated_hosts_config "$ADBYBY_HOSTS_CONFIG_FILE" "$PROG_PATH/hosts"; then
				logger -t "adbyby" "移除无效Hosts配置失败。"
				return 1
			fi
			return 1
		fi
		logger -t "adbyby" "Hosts列表更新失败，保留并继续使用上一次完整列表。"
	fi
	if ! adbyby_remove_generated_hosts_config "$ADBYBY_HOSTS_CONFIG_FILE" "$PROG_PATH/hosts"; then
		logger -t "adbyby" "移除Adbyby Hosts配置失败，未追加新的Hosts配置。"
		return 1
	fi
	if ! printf 'addn-hosts=%s\n' "$PROG_PATH/hosts" >> "$ADBYBY_HOSTS_CONFIG_FILE"; then
		logger -t "adbyby" "写入Adbyby Hosts配置失败。"
		return 1
	fi
	adbyby_hosts_count=$(wc -l < "$PROG_PATH/hosts" | awk '{print $1}') || return 1
	case "$adbyby_hosts_count" in ''|*[!0123456789]*) return 1 ;; esac
	nvram set adbyby_hostsad="$adbyby_hosts_count"
}


addscripts()
{

	adbyby_rules="/etc/storage/adbyby_rules.sh"
	if [ ! -f "$adbyby_rules" ] || [ ! -s "$adbyby_rules" ] ; then
	cat > "$adbyby_rules" <<-\EEE
!  ------------------------------ ADByby 自定义过滤语法简表---------------------------------
!  --------------  规则基于abp规则，并进行了字符替换部分的扩展-----------------------------
!  ABP规则请参考https://adblockplus.org/zh_CN/filters，下面为大致摘要
!  "!" 为行注释符，注释行以该符号起始作为一行注释语义，用于规则描述
!  "*" 为字符通配符，能够匹配0长度或任意长度的字符串，该通配符不能与正则语法混用。
!  "^" 为分隔符，可以是除了字母、数字或者 _ - . % 之外的任何字符。
!  "|" 为管线符号，来表示地址的最前端或最末端
!  "||" 为子域通配符，方便匹配主域名下的所有子域。
!  "~" 为排除标识符，通配符能过滤大多数广告，但同时存在误杀, 可以通过排除标识符修正误杀链接。
!  "##" 为元素选择器标识符，后面跟需要隐藏元素的CSS样式例如 #ad_id  .ad_class
!!  元素隐藏暂不支持全局规则和排除规则
!! 字符替换扩展
!  文本替换选择器标识符，后面跟需要替换的文本数据，格式：$s@模式字符串@替换后的文本@
!  支持通配符*和？
!  -------------------------------------------------------------------------------------------

EEE
	chmod 755 "$adbyby_rules"
	fi

	adbyby_blockip="/etc/storage/adbyby_blockip.sh"
	if [ ! -f "$adbyby_blockip" ] || [ ! -s "$adbyby_blockip" ] ; then
	cat > "$adbyby_blockip" <<-\EEE
2.2.2.2

EEE
	chmod 755 "$adbyby_blockip"
	fi

	adbyby_adblack="/etc/storage/adbyby_adblack.sh"
	if [ ! -f "$adbyby_adblack" ] || [ ! -s "$adbyby_adblack" ] ; then
	cat > "$adbyby_adblack" <<-\EEE
gvod.aiseejapp.atianqi.com
stat.pandora.xiaomi.com
upgrade.mishop.pandora.xiaomi.com
logonext.tv.kuyun.com
config.kuyun.com
mishop.pandora.xiaomi.com
dvb.pandora.xiaomi.com
api.ad.xiaomi.com
de.pandora.xiaomi.com
data.mistat.xiaomi.com
jellyfish.pandora.xiaomi.com
gallery.pandora.xiaomi.com
o2o.api.xiaomi.com
bss.pandora.xiaomi.com

EEE
	chmod 755 "$adbyby_adblack"
	fi

	adbyby_adesc="/etc/storage/adbyby_adesc.sh"
	if [ ! -f "$adbyby_adesc" ] || [ ! -s "$adbyby_adesc" ] ; then
	cat > "$adbyby_adesc" <<-\EEE
weixin.qq.com
qpic.cn
imtt.qq.com

EEE
	chmod 755 "$adbyby_adesc"
	fi

	adbyby_adhost="/etc/storage/adbyby_adhost.sh"
	if [ ! -f "$adbyby_adhost" ] || [ ! -s "$adbyby_adhost" ] ; then
	cat > "$adbyby_adhost" <<-\EEE
cbjs.baidu.com
list.video.baidu.com
nsclick.baidu.com
play.baidu.com
sclick.baidu.com
tieba.baidu.com
baidustatic.com
bdimg.com
bdstatic.com
share.baidu.com
hm.baidu.com
v.baidu.com
cpro.baidu.com
1000fr.net
atianqi.com
56.com
v-56.com
acfun.com
acfun.tv
baofeng.com
baofeng.net
cntv.cn
hoopchina.com.cn
funshion.com
fun.tv
hitvs.cn
hljtv.com
iqiyi.com
qiyi.com
agn.aty.sohu.com
itc.cn
kankan.com
ku6.com
letv.com
letvcloud.com
letvimg.com
pplive.cn
pps.tv
ppsimg.com
pptv.com
www.qq.com
l.qq.com
v.qq.com
video.sina.com.cn
tudou.com
wasu.cn
analytics-union.xunlei.com
kankan.xunlei.com
youku.com
hunantv.com
ifeng.com
renren.com
mediav.com
cnbeta.com
mydrivers.com
168f.info
doubleclick.net
126.net
sohu.com
right.com.cn
50bang.org
you85.cn
jiuzhilan.com
googles.com
cnbetacdn.com
ptqy.gitv.tv
admaster.com.cn
serving-sys.com

EEE
	chmod 755 "$adbyby_adhost"
	fi
}

adbyby_lifecycle_lock_path() {
	printf '%s\n' '/tmp/.adbyby.lifecycle.lock'
}

# Keep a stable inode; unlinking a flock file can split active locks.
adbyby_lifecycle_lock_prepare() {
	adbyby_lock_file="$1"
	[ -n "$adbyby_lock_file" ] || return 1
	adbyby_lock_dir=$(dirname "$adbyby_lock_file") || return 1
	[ -n "$adbyby_lock_dir" ] || adbyby_lock_dir=/
	if [ -L "$adbyby_lock_dir" ] || [ ! -d "$adbyby_lock_dir" ]; then
		logger -t "adbyby" "生命周期锁目录不是普通目录"
		return 1
	fi
	adbyby_lock_uid=$(id -u) || return 1
	adbyby_dir_info=$(stat -c '%u %a' "$adbyby_lock_dir") || return 1
	set -- $adbyby_dir_info
	if [ "$#" -ne 2 ] || [ "$1" != "$adbyby_lock_uid" ]; then
		logger -t "adbyby" "生命周期锁目录所有者不安全"
		return 1
	fi
	adbyby_dir_mode=$((0$2))
	if [ $((adbyby_dir_mode & 0022)) -ne 0 ] && [ $((adbyby_dir_mode & 01000)) -eq 0 ]; then
		logger -t "adbyby" "生命周期锁目录可被其他用户写入且没有sticky保护"
		return 1
	fi
	if [ -L "$adbyby_lock_file" ]; then
		logger -t "adbyby" "生命周期锁文件不能是符号链接"
		return 1
	fi
	if [ ! -e "$adbyby_lock_file" ]; then
		(umask 077; set -C; : > "$adbyby_lock_file") 2>/dev/null || :
	fi
	if [ -L "$adbyby_lock_file" ] || [ ! -f "$adbyby_lock_file" ]; then
		logger -t "adbyby" "生命周期锁文件不是普通文件"
		return 1
	fi
	adbyby_file_info=$(stat -c '%u %a %h' "$adbyby_lock_file") || return 1
	set -- $adbyby_file_info
	if [ "$#" -ne 3 ] || [ "$1" != "$adbyby_lock_uid" ] || [ "$2" != 600 ] || [ "$3" != 1 ]; then
		logger -t "adbyby" "生命周期锁文件权限、所有者或链接数不安全"
		return 1
	fi
	return 0
}

adbyby_lifecycle_lock_execute() {
	adbyby_lock_file="$1"
	adbyby_wait_seconds="$2"
	shift 2
	case "$adbyby_wait_seconds" in ''|*[!0-9]*) return 1 ;; esac
	[ "$#" -gt 0 ] || return 1
	if ( : <&9 ) 2>/dev/null || ( : >&9 ) 2>/dev/null; then
		logger -t "adbyby" "生命周期锁FD 9已被占用，拒绝运行"
		return 1
	fi
	adbyby_old_umask=$(umask)
	umask 077
	if ! exec 9>>"$adbyby_lock_file"; then
		umask "$adbyby_old_umask"
		logger -t "adbyby" "无法打开生命周期锁文件"
		return 1
	fi
	umask "$adbyby_old_umask"
	adbyby_lock_attempt=0
	while ! flock -n 9; do
		if [ "$adbyby_lock_attempt" -ge "$adbyby_wait_seconds" ]; then
			exec 9>&-
			logger -t "adbyby" "等待生命周期锁超时"
			return 1
		fi
		adbyby_lock_attempt=$((adbyby_lock_attempt + 1))
		sleep 1
	done
	if "$@"; then adbyby_action_status=0; else adbyby_action_status=$?; fi
	exec 9>&-
	return "$adbyby_action_status"
}

adbyby_reset_transient_nvram_state() {
	for adbyby_reset_entry in \
		'adbyby_adb=0' \
		'adbybyip_mac_x_0=' \
		'adbybyip_ip_x_0=' \
		'adbybyip_name_x_0=' \
		'adbybyip_ip_road_x_0=' \
		'adbybyrules_x_0=' \
		'adbybyrules_road_x_0='; do
		if nvram set "$adbyby_reset_entry"; then
			:
		else
			adbyby_reset_status=$?
			logger -t "adbyby" "无法清理临时NVRAM状态[$adbyby_reset_entry](status=$adbyby_reset_status)。"
			return "$adbyby_reset_status"
		fi
	done
	return 0
}

adbyby_lifecycle_locked_action() {
	adbyby_action="$1"
	# Shutdown is safety cleanup; stale NVRAM must not block daemon teardown.
	if [ "$adbyby_action" = "stop" ]; then
		adbyby_stop_prepare_status=0
		if adbyby_refresh_nvram_state; then
			adbyby_reset_transient_nvram_state || adbyby_stop_prepare_status=$?
		else
			adbyby_stop_prepare_status=$?
		fi
		if adbyby_close; then
			adbyby_stop_action_status=0
		else
			adbyby_stop_action_status=$?
			if [ "$adbyby_stop_prepare_status" -ne 0 ]; then
				logger -t "adbyby" "服务清理同时发生NVRAM准备错误(status=$adbyby_stop_prepare_status)和关闭错误(status=$adbyby_stop_action_status)。"
			fi
		fi
		if [ "$adbyby_stop_prepare_status" -ne 0 ]; then
			return "$adbyby_stop_prepare_status"
		fi
		return "$adbyby_stop_action_status"
	fi
	if [ "$adbyby_action" != "B" ]; then
		adbyby_refresh_nvram_state || return $?
		adbyby_reset_transient_nvram_state || return $?
	fi
	case "$adbyby_action" in
		B) adbyby_refresh_blockip_set ;;
		start) adbyby_start ;;
		restart)
			adbyby_close || return 1
			if [ "$adbyby_enable" = "1" ]; then
				adbyby_start || return $?
			fi
			return 0
			;;
		A) add_rules ;;
		C) add_rule ;;
		D) add_dns ;;
		E) addscripts ;;
		F) hosts_ads ;;
		G|updateadb) adbyby_uprules ;;
		*) return 2 ;;
	esac
}

adbyby_lifecycle_lock_run() {
	adbyby_action="$1"
	adbyby_wait_seconds="${2:-30}"
	case "$adbyby_action" in B|start|stop|restart|A|C|D|E|F|G|updateadb) ;; *) return 2 ;; esac
	adbyby_lock_file=$(adbyby_lifecycle_lock_path) || return 1
	if ! adbyby_lifecycle_lock_prepare "$adbyby_lock_file"; then
		logger -t "adbyby" "生命周期锁准备失败，取消服务操作"
		return 1
	fi
	if ! command -v flock >/dev/null 2>&1; then
		logger -t "adbyby" "系统缺少flock，拒绝无锁执行生命周期操作"
		return 1
	fi
	adbyby_lifecycle_lock_execute "$adbyby_lock_file" "$adbyby_wait_seconds" \
		adbyby_lifecycle_locked_action "$adbyby_action"
}

case "${1:-}" in
	B|start|stop|restart|A|C|D|E|F|G|updateadb) adbyby_lifecycle_lock_run "$1" ;;
	*) echo "check" ;;
esac
