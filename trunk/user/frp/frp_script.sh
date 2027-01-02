#!/bin/sh
#from hiboy
# FRP runtime configs contain the shared token and (for FRPS) dashboard
# credentials. Change all placeholders before enabling either service.
umask 077
frp_script_mode=${1:-start}
case "${1:-}" in
	start|prepare|launch) shift ;;
esac
frp_read_enable_selectors()
{
	frp_enable_snapshot=$(nvram get_snapshot_checked -- frpc_enable frps_enable) || return $?
	case "$frp_enable_snapshot" in
		MQ==:MQ==) frpc_enable=1; frps_enable=1 ;;
		MQ==:MA==) frpc_enable=1; frps_enable=0 ;;
		MA==:MQ==) frpc_enable=0; frps_enable=1 ;;
		MA==:MA==) frpc_enable=0; frps_enable=0 ;;
		*) return 1 ;;
	esac
	return 0
}
case "$frp_script_mode" in
	start)
		[ "$#" -eq 0 ] || exit 2
		if frp_read_enable_selectors; then
			:
		else
			frp_enable_read_status=$?
			logger -t "frp" "无法可靠读取FRP启用状态，拒绝生成配置或启动服务。"
			exit "$frp_enable_read_status"
		fi
		;;
	prepare|launch)
		[ "$#" -eq 2 ] || exit 2
		frpc_enable=$1
		frps_enable=$2
		case "$frpc_enable" in 0|1) ;; *) exit 2 ;; esac
		case "$frps_enable" in 0|1) ;; *) exit 2 ;; esac
		;;
	*)
		exit 2
		;;
esac
frp_token='CHANGE_ME_TO_A_UNIQUE_RANDOM_TOKEN'
frp_dashboard_user='CHANGE_ME'
frp_dashboard_password='CHANGE_ME_TO_A_UNIQUE_PASSWORD'
frp_runtime_dir='/tmp/frp'
frp_client_tmp=
frp_server_tmp=
frp_client_stage_dir=
frp_server_stage_dir=
frp_backup_dir=
frp_client_backup=
frp_server_backup=
frp_client_published=0
frp_server_published=0
frp_pair_transaction_active=0
frp_preserve_config_backups=0

frp_validate_credentials()
{
	if [ "$frpc_enable" = "1" ] || [ "$frps_enable" = "1" ]; then
		case "$frp_token" in
			''|'CHANGE_ME_TO_A_UNIQUE_RANDOM_TOKEN'|*[!A-Za-z0-9_-]*)
				return 1
				;;
		esac
		[ "${#frp_token}" -ge 24 ] || return 1
	fi

	if [ "$frps_enable" = "1" ]; then
		case "$frp_dashboard_user" in
			''|CHANGE_ME|admin|root|*[!A-Za-z0-9_-]*)
				return 1
				;;
		esac
		[ "${#frp_dashboard_user}" -ge 4 ] || return 1
		case "$frp_dashboard_password" in
			''|CHANGE_ME_TO_A_UNIQUE_PASSWORD|admin|password|*[!A-Za-z0-9_.@-]*)
				return 1
				;;
		esac
		[ "${#frp_dashboard_password}" -ge 16 ] || return 1
	fi
	return 0
}

frp_prepare_runtime_dir()
{
	frp_check_dir="$1"
	frp_expected_owner="$2"

	[ -d /tmp ] && [ ! -L /tmp ] || return 1
	set -- $(ls -lnd /tmp 2>/dev/null) || return 1
	[ "$3" = "0" ] || return 1
	case "$1" in
		*t) ;;
		*) return 1 ;;
	esac

	if [ -L "$frp_check_dir" ] ||
	   { [ -e "$frp_check_dir" ] && [ ! -d "$frp_check_dir" ]; }; then
		return 1
	fi
	if [ ! -e "$frp_check_dir" ]; then
		mkdir "$frp_check_dir" || return 1
	fi
	[ -d "$frp_check_dir" ] && [ ! -L "$frp_check_dir" ] || return 1
	set -- $(ls -lnd "$frp_check_dir" 2>/dev/null) || return 1
	[ "$3" = "$frp_expected_owner" ] || return 1
	chmod 700 "$frp_check_dir" || return 1
	return 0
}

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

frp_validate_config_target()
{
	frp_config_target="$1"
	case "$frp_config_target" in
		"$frp_runtime_dir/myfrpc.ini"|"$frp_runtime_dir/myfrps.ini") ;;
		*) return 1 ;;
	esac
	if [ -L "$frp_config_target" ] ||
	   { [ -e "$frp_config_target" ] && [ ! -f "$frp_config_target" ]; }; then
		return 1
	fi
	return 0
}

# launch mode only consumes configs that completed the earlier prepare phase.
# Require a root-owned, private, single-link regular file before any daemon exec.
frp_validate_published_config()
{
	frp_published_path="$1"
	frp_published_owner=${2:-0}
	frp_config_target="$frp_published_path"
	frp_validate_config_target "$frp_published_path" || return 1
	frp_published_info=$(stat -c '%u %a %h' "$frp_published_path") || return 1
	set -- $frp_published_info
	[ "$#" -eq 3 ] &&
		[ "$1" = "$frp_published_owner" ] &&
		[ "$2" = 600 ] &&
		[ "$3" = 1 ]
}

frp_stage_client_config()
{
	frp_client_stage_dir=$(frp_create_private_stage_dir "$frp_runtime_dir" "frp-client-stage") || {
		frp_client_stage_dir=
		frp_client_tmp=
		return 1
	}
	frp_client_tmp="$frp_client_stage_dir/myfrpc.ini"
	if ! cat > "$frp_client_tmp" <<-FRP_CLIENT_CONFIG
		# ==========客户端配置：==========
		[common]
		server_addr = 1192.0.0.3
		server_port = 7000
		token = $frp_token

		[web]
		remote_port = 6000
		type = http
		local_ip = 192.168.2.1
		local_port = 80
		subdomain = test
		# host_header_rewrite 可按实际内网域名配置
		# ====================
		FRP_CLIENT_CONFIG
	then
		return 1
	fi
	if ! chmod 0600 "$frp_client_tmp"; then
		rm -f "$frp_client_tmp"
		frp_client_tmp=
		return 1
	fi
	return 0
}

frp_stage_server_config()
{
	frp_server_stage_dir=$(frp_create_private_stage_dir "$frp_runtime_dir" "frp-server-stage") || {
		frp_server_stage_dir=
		frp_server_tmp=
		return 1
	}
	frp_server_tmp="$frp_server_stage_dir/myfrps.ini"
	if ! cat > "$frp_server_tmp" <<-FRP_SERVER_CONFIG
		# ==========服务端配置：==========
		[common]
		bind_port = 7000
		dashboard_port = 7500
		dashboard_user = $frp_dashboard_user
		dashboard_pwd = $frp_dashboard_password
		vhost_http_port = 88
		token = $frp_token
		subdomain_host = frps.com
		max_pool_count = 50
		# ====================
		FRP_SERVER_CONFIG
	then
		return 1
	fi
	if ! chmod 0600 "$frp_server_tmp"; then
		rm -f "$frp_server_tmp"
		frp_server_tmp=
		return 1
	fi
	return 0
}

frp_publish_staged_config()
{
	frp_stage_path="$1"
	frp_config_target="$2"
	[ -n "$frp_stage_path" ] && [ -f "$frp_stage_path" ] &&
		[ ! -L "$frp_stage_path" ] || return 1
	frp_validate_config_target "$frp_config_target" || return 1
	mv -fT "$frp_stage_path" "$frp_config_target" || return 1
	return 0
}

frp_rollback_config_pair()
{
	frp_rollback_status=0
	frp_client_target="$frp_runtime_dir/myfrpc.ini"
	frp_server_target="$frp_runtime_dir/myfrps.ini"

	# A backup exists only after the old target was moved. If there was no old
	# target, a consumed stage plus a new target identifies an interrupted publish.
	if [ -n "$frp_client_backup" ] && [ -e "$frp_client_backup" ]; then
		mv -fT "$frp_client_backup" "$frp_client_target" || frp_rollback_status=1
	else
		if { [ "$frp_client_published" = "1" ] ||
		     { [ -n "$frp_client_tmp" ] && [ ! -e "$frp_client_tmp" ] && [ -e "$frp_client_target" ]; }; } &&
		   ! rm -f "$frp_client_target"; then
			frp_rollback_status=1
		fi
	fi

	if [ -n "$frp_server_backup" ] && [ -e "$frp_server_backup" ]; then
		mv -fT "$frp_server_backup" "$frp_server_target" || frp_rollback_status=1
	else
		if { [ "$frp_server_published" = "1" ] ||
		     { [ -n "$frp_server_tmp" ] && [ ! -e "$frp_server_tmp" ] && [ -e "$frp_server_target" ]; }; } &&
		   ! rm -f "$frp_server_target"; then
			frp_rollback_status=1
		fi
	fi

	frp_pair_transaction_active=0
	if [ "$frp_rollback_status" != "0" ]; then
		frp_preserve_config_backups=1
		logger -t "frp" "FRP配置回滚未完全完成；保留私有备份供恢复。"
		return 1
	fi
	if [ -n "$frp_backup_dir" ]; then
		if rm -rf "$frp_backup_dir"; then
			frp_backup_dir=
			frp_preserve_config_backups=0
		else
			frp_preserve_config_backups=1
			logger -t "frp" "FRP旧配置已恢复，但私有备份目录清理失败。"
		fi
	else
		frp_preserve_config_backups=0
	fi
	return 0
}

# Back up both enabled targets before publishing either replacement. A failed
# second rename restores the last-good pair; EXIT traps roll back interrupted
# transactions and retain backups if restoration itself cannot complete.
frp_publish_enabled_configs()
{
	frp_client_target="$frp_runtime_dir/myfrpc.ini"
	frp_server_target="$frp_runtime_dir/myfrps.ini"
	frp_backup_dir=
	frp_client_backup=
	frp_server_backup=
	frp_client_published=0
	frp_server_published=0
	frp_pair_transaction_active=0
	frp_preserve_config_backups=0

	if [ "$frpc_enable" = "1" ]; then
		[ -n "$frp_client_tmp" ] && [ -f "$frp_client_tmp" ] &&
			[ ! -L "$frp_client_tmp" ] || return 1
		frp_validate_config_target "$frp_client_target" || return 1
	fi
	if [ "$frps_enable" = "1" ]; then
		[ -n "$frp_server_tmp" ] && [ -f "$frp_server_tmp" ] &&
			[ ! -L "$frp_server_tmp" ] || return 1
		frp_validate_config_target "$frp_server_target" || return 1
	fi

	frp_backup_dir=$(frp_create_private_stage_dir "$frp_runtime_dir" "frp-config-backup") || {
		frp_pair_transaction_active=0
		frp_preserve_config_backups=0
		return 1
	}
	chmod 0700 "$frp_backup_dir" || {
		rm -rf "$frp_backup_dir"
		frp_backup_dir=
		frp_pair_transaction_active=0
		frp_preserve_config_backups=0
		return 1
	}
	frp_client_backup="$frp_backup_dir/client.previous"
	frp_server_backup="$frp_backup_dir/server.previous"
	frp_pair_transaction_active=1
	frp_preserve_config_backups=1

	if [ "$frpc_enable" = "1" ] &&
	   { [ -e "$frp_client_target" ] || [ -L "$frp_client_target" ]; }; then
		if ! mv -f "$frp_client_target" "$frp_client_backup"; then
			frp_rollback_config_pair
			return 1
		fi
	fi
	if [ "$frps_enable" = "1" ] &&
	   { [ -e "$frp_server_target" ] || [ -L "$frp_server_target" ]; }; then
		if ! mv -f "$frp_server_target" "$frp_server_backup"; then
			frp_rollback_config_pair
			return 1
		fi
	fi

	if [ "$frpc_enable" = "1" ]; then
		if ! frp_publish_staged_config "$frp_client_tmp" "$frp_client_target"; then
			frp_rollback_config_pair
			return 1
		fi
		frp_client_published=1
	fi
	if [ "$frps_enable" = "1" ]; then
		if ! frp_publish_staged_config "$frp_server_tmp" "$frp_server_target"; then
			frp_rollback_config_pair
			return 1
		fi
		frp_server_published=1
	fi

	frp_client_tmp=
	frp_server_tmp=
	frp_pair_transaction_active=0
	if rm -rf "$frp_backup_dir"; then
		frp_backup_dir=
		frp_client_backup=
		frp_server_backup=
		frp_preserve_config_backups=0
	else
		frp_preserve_config_backups=1
		logger -t "frp" "FRP配置对已发布，但旧备份目录清理失败。"
	fi
	return 0
}

frp_cleanup_config_stages()
{
	if [ "$frp_pair_transaction_active" = "1" ]; then
		frp_rollback_config_pair || :
	fi
	[ -z "$frp_client_tmp" ] || rm -f "$frp_client_tmp"
	[ -z "$frp_server_tmp" ] || rm -f "$frp_server_tmp"
	if [ -n "$frp_client_stage_dir" ]; then
		if rmdir "$frp_client_stage_dir" 2>/dev/null; then
			frp_client_stage_dir=
		else
			logger -t "frp" "FRPC私有暂存目录无法清理，保留供诊断。"
		fi
	fi
	if [ -n "$frp_server_stage_dir" ]; then
		if rmdir "$frp_server_stage_dir" 2>/dev/null; then
			frp_server_stage_dir=
		else
			logger -t "frp" "FRPS私有暂存目录无法清理，保留供诊断。"
		fi
	fi
	if [ "$frp_preserve_config_backups" != "1" ] && [ -n "$frp_backup_dir" ]; then
		rm -rf "$frp_backup_dir"
		frp_backup_dir=
	fi
}

trap 'frp_cleanup_config_stages' 0
trap 'exit 1' HUP INT TERM

# The serialized launcher owns stop-before-start and disabled cleanup.
# Do not signal by comm name here: only frp.sh stops exact owned argv.

if [ "$frp_script_mode" = "launch" ]; then
	# Do not reread NVRAM or publish configuration after the old daemons stop.
	# Revalidate the prepared files to reject path, ownership, mode or link races.
	if ! frp_prepare_runtime_dir "$frp_runtime_dir" 0; then
		logger -t "frp" "FRP运行目录不再满足安全要求，拒绝启动。"
		exit 1
	fi
	if [ "$frpc_enable" = "1" ] &&
	   ! frp_validate_published_config "$frp_runtime_dir/myfrpc.ini" 0; then
		logger -t "frp" "FRPC已发布配置不再满足安全要求，拒绝启动。"
		exit 1
	fi
	if [ "$frps_enable" = "1" ] &&
	   ! frp_validate_published_config "$frp_runtime_dir/myfrps.ini" 0; then
		logger -t "frp" "FRPS已发布配置不再满足安全要求，拒绝启动。"
		exit 1
	fi
else
	if ! frp_validate_credentials; then
		logger -t "frp" "FRP令牌或Dashboard凭据仍为示例值或不符合安全格式，拒绝启动。"
		exit 1
	fi
	if ! frp_prepare_runtime_dir "$frp_runtime_dir" 0; then
		logger -t "frp" "FRP运行目录不是root拥有的安全目录，拒绝写入配置。"
		exit 1
	fi

	# Validate every destination and stage every enabled config before replacing
	# any live config or stopping a currently running daemon.
	if [ "$frpc_enable" = "1" ]; then
		frp_validate_config_target "$frp_runtime_dir/myfrpc.ini" || {
			logger -t "frp" "FRPC配置目标不是安全的普通文件路径。"
			exit 1
		}
		frp_stage_client_config || {
			logger -t "frp" "FRPC配置暂存失败，保留现有配置和运行中的服务。"
			exit 1
		}
	fi
	if [ "$frps_enable" = "1" ]; then
		frp_validate_config_target "$frp_runtime_dir/myfrps.ini" || {
			logger -t "frp" "FRPS配置目标不是安全的普通文件路径。"
			exit 1
		}
		frp_stage_server_config || {
			logger -t "frp" "FRPS配置暂存失败，保留现有配置和运行中的服务。"
			exit 1
		}
	fi

	if ! frp_publish_enabled_configs; then
		logger -t "frp" "FRP配置对发布失败，拒绝启动服务。"
		exit 1
	fi
	if [ "$frp_script_mode" = "prepare" ]; then
		exit 0
	fi
fi

# start remains backward-compatible and performs both phases in one process.
# The serialized launcher separates prepare and launch around safe teardown.
if [ "$frpc_enable" = "1" ]; then
	frpc -c "$frp_runtime_dir/myfrpc.ini" 2>&1 &
fi
if [ "$frps_enable" = "1" ]; then
	frps -c "$frp_runtime_dir/myfrps.ini" 2>&1 &
fi
