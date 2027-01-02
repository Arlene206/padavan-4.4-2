#!/bin/sh
#
# Copyright (C) 2022 TurBoTse <860018505@qq.com>
#
#nvram set ntp_ready=0

# PID 1 passes its checked WAN/firewall authorization for remote VPN services.
# Missing or malformed arguments must never authorize a remote listener.
remote_services_boot_allowed=0
case "${1:-}" in
	1) remote_services_boot_allowed=1 ;;
esac

if /sbin/dnsmasq_dom_dir.sh; then
	logger -t "防止 DNSmasq 启动失败，已安全创建/tmp/dnsmasq.dom/"
else
	logger -t "自动启动" "拒绝不安全的 /tmp/dnsmasq.dom，相关 DNS 规则将保持关闭"
fi

# Publish packaged defaults without following persistent symlinks. These
# paths are restored from user-controlled storage archives, so a dangling link
# must not redirect a privileged boot-time copy outside /etc/storage.
autostart_seed_cleanup_stage()
{
	_autostart_cleanup_tmp=$1
	_autostart_cleanup_dir=$2

	if [ -n "$_autostart_cleanup_tmp" ] &&
	   { [ -e "$_autostart_cleanup_tmp" ] || [ -L "$_autostart_cleanup_tmp" ]; }; then
		if ! rm -f "$_autostart_cleanup_tmp"; then
			return 1
		fi
	fi
	if [ -n "$_autostart_cleanup_dir" ] &&
	   [ -d "$_autostart_cleanup_dir" ]; then
		if ! rmdir "$_autostart_cleanup_dir"; then
			return 1
		fi
	fi
	return 0
}

autostart_seed_storage_script()
{
	_autostart_source=$1
	_autostart_destination=$2
	_autostart_tmp=
	_autostart_stage_dir=

	_autostart_storage_root=/etc/storage
	case "$_autostart_destination" in
		"$_autostart_storage_root"/*)
			_autostart_destination_relative=${_autostart_destination#"$_autostart_storage_root"/}
			;;
		*)
			logger -t "自动启动" "Refusing to seed script outside /etc/storage: $_autostart_destination"
			return 1
			;;
	esac
	# This helper only publishes root-level packaged scripts. A textual
	# prefix is not a path boundary: reject traversal and nested destinations.
	case "$_autostart_destination_relative" in
		""|"."|".."|*/*)
			logger -t "自动启动" "Refusing a non-leaf persistent script destination: $_autostart_destination"
			return 1
			;;
	esac
	if [ -L /etc/storage ] || [ ! -d /etc/storage ]; then
		logger -t "自动启动" "Refusing to seed script through an invalid storage directory"
		return 1
	fi
	if [ -L "$_autostart_destination" ]; then
		logger -t "自动启动" "Refusing to follow persistent script symlink: $_autostart_destination"
		return 1
	fi
	_autostart_destination_exists=0
	if [ -e "$_autostart_destination" ]; then
		if [ ! -f "$_autostart_destination" ]; then
			logger -t "自动启动" "Refusing to replace non-regular persistent script: $_autostart_destination"
			return 1
		fi
		if [ -x "$_autostart_destination" ]; then
			return 0
		fi
		_autostart_destination_exists=1
	fi
	if [ ! -f "$_autostart_source" ] || [ -L "$_autostart_source" ] || [ ! -r "$_autostart_source" ]; then
		logger -t "自动启动" "Packaged script source is unavailable: $_autostart_source"
		return 1
	fi

	# BusyBox is built without CONFIG_MKTEMP. Allocate a private sibling
	# directory using bounded exclusive mkdir attempts instead of relying on
	# an applet that is absent from the firmware image.
	_autostart_attempt=0
	while [ "$_autostart_attempt" -lt 16 ]; do
		_autostart_stage_dir="${_autostart_destination}.stage.$$.${_autostart_attempt}"
		if (umask 077; mkdir -m 700 "$_autostart_stage_dir") 2>/dev/null; then
			break
		fi
		_autostart_stage_dir=
		_autostart_attempt=$((_autostart_attempt + 1))
	done
	if [ -z "$_autostart_stage_dir" ]; then
		logger -t "自动启动" "Cannot allocate private temporary directory beside $_autostart_destination"
		return 1
	fi

	_autostart_tmp="$_autostart_stage_dir/script"
	if ! (umask 077; : > "$_autostart_tmp"); then
		if ! rmdir "$_autostart_stage_dir"; then
			logger -t "自动启动" "Cannot remove empty temporary directory $_autostart_stage_dir"
		fi
		logger -t "自动启动" "Cannot create temporary script for $_autostart_destination"
		return 1
	fi
	if ! cat "$_autostart_source" > "$_autostart_tmp" ||
	   ! chmod 755 "$_autostart_tmp"; then
		if ! autostart_seed_cleanup_stage "$_autostart_tmp" "$_autostart_stage_dir"; then
			logger -t "自动启动" "Cannot clean temporary script stage $_autostart_stage_dir"
		fi
		logger -t "自动启动" "Cannot prepare packaged script for $_autostart_destination"
		return 1
	fi
	if [ "$_autostart_destination_exists" = "1" ]; then
		# Repair a pre-existing regular but non-executable default atomically.
		# -T replaces the destination leaf itself if it races to a symlink
		# to a directory; without it mv would publish inside that directory.
		if ! mv -fT "$_autostart_tmp" "$_autostart_destination"; then
			if ! autostart_seed_cleanup_stage "$_autostart_tmp" "$_autostart_stage_dir"; then
				logger -t "自动启动" "Cannot clean temporary script stage $_autostart_stage_dir"
			fi
			logger -t "自动启动" "Cannot replace non-executable persistent script: $_autostart_destination"
			return 1
		fi
	else
		# A same-filesystem hard link publishes without replacing a destination
		# created concurrently after the initial no-follow checks.
		if ! ln "$_autostart_tmp" "$_autostart_destination"; then
			if [ -L "$_autostart_destination" ] ||
			   [ ! -f "$_autostart_destination" ]; then
				if ! autostart_seed_cleanup_stage "$_autostart_tmp" "$_autostart_stage_dir"; then
					logger -t "自动启动" "Cannot clean temporary script stage $_autostart_stage_dir"
				fi
				logger -t "自动启动" "Cannot publish packaged script: $_autostart_destination"
				return 1
			fi
			# A concurrently published regular file wins; preserve its contents.
			logger -t "自动启动" "Persistent script appeared during publication; preserving it: $_autostart_destination"
		fi
	fi

	if ! autostart_seed_cleanup_stage "$_autostart_tmp" "$_autostart_stage_dir"; then
		logger -t "自动启动" "Cannot clean temporary script stage $_autostart_stage_dir"
		return 1
	fi
	return 0
}

# ap relay monitor [simonchen]
if ! autostart_seed_storage_script /usr/bin/sh_ezscript.sh /etc/storage/sh_ezscript.sh; then
	logger -t "自动启动" "Skipping sh_ezscript default publication"
fi
if [ -L /etc/storage/ap_script.sh ]; then
	logger -t "自动启动" "Skipping symlinked persistent ap_script.sh"
elif [ -x /etc/storage/ap_script.sh ]; then
	# Replace only the byte-identical pre-hardening stock copy; never clobber
	# a user-customized persistent script.
	if [ -x /usr/bin/ap_script_migrate.sh ]; then
		/usr/bin/ap_script_migrate.sh /etc/storage/ap_script.sh /usr/bin/ap_script.sh
	fi
	/etc/storage/ap_script.sh >/dev/null 2>&1 &
else
	if ! autostart_seed_storage_script /usr/bin/ap_script.sh /etc/storage/ap_script.sh; then
		logger -t "自动启动" "Skipping ap_script default publication"
	fi
fi
smartdns_conf="/etc/storage/smartdns_custom.conf"

logger -t "自动启动" "正在检查路由是否已连接互联网..."
count=0
while :
do
	ping -c 1 -W 1 -q 223.5.5.5 1>/dev/null 2>&1
	if [ "$?" = "0" ]; then
		break
	fi
	sleep 5
	ping -c 1 -W 1 -q baidu.com 1>/dev/null 2>&1
	if [ "$?" = "0" ]; then
		break
	fi
	sleep 5
	count=$((count+1))
	if [ $count -gt 18 ]; then
		break
	fi
done

autostart_nvram_read()
{
	_autostart_nvram_key=$1
	if _autostart_nvram_value=$(nvram get_checked "$_autostart_nvram_key"); then
		return 0
	else
		_autostart_nvram_status=$?
	fi
	logger -t "自动启动" "NVRAM read failed for $_autostart_nvram_key (status=$_autostart_nvram_status); dependent service remains disabled"
	[ "$_autostart_nvram_status" -ne 0 ] || _autostart_nvram_status=1
	return "$_autostart_nvram_status"
}

autostart_nvram_enabled()
{
	autostart_nvram_read "$1" || return $?
	[ "$_autostart_nvram_value" = "1" ]
}

if autostart_nvram_enabled pppoemwan_enable; then
sleep 20
fi

if autostart_nvram_enabled sqm_enable; then
sleep 10
logger -t "自动启动" "正在启动 SQM QOS..."
/usr/lib/sqm/run.sh
fi

run_optional_start()
{
	_autostart_label=$1
	shift
	"$@"
	_autostart_status=$?
	if [ "$_autostart_status" -ne 0 ]; then
		logger -t "自动启动" "$_autostart_label autostart failed (status=$_autostart_status)"
	fi
	# One optional add-on must not abort the independent boot launchers.
	return 0
}

# Re-enter PID 1 so current AP/router, WAN and firewall authorization is
# checked when delayed autostart runs, not only during init_router().
run_optional_protected_listener_start()
{
	_autostart_label=$1
	_autostart_service=$2
	/sbin/notify_protected_listener "$_autostart_service"
	_autostart_status=$?
	if [ "$_autostart_status" -ne 0 ]; then
		logger -t "自动启动" "$_autostart_label start request rejected (status=$_autostart_status)"
	fi
	# A failed optional listener request must not abort unrelated boot launchers.
	return 0
}

if autostart_nvram_enabled adbyby_enable; then
logger -t "自动启动" "正在启动 Adbyby plus..."

run_optional_protected_listener_start "Adbyby" "adbyby"
fi

if autostart_nvram_enabled adg_enable; then
logger -t "自动启动" "正在启动 adguardhome..."
run_optional_protected_listener_start "AdGuardHome" "adguardhome"
fi

if autostart_nvram_enabled ss_enable; then
	logger -t "自动启动" "正在检查科学上网服务状态..."
	if /usr/bin/shadowsocks.sh status; then
		logger -t "自动启动" "Shadowsocks 已由路由启动阶段启动，跳过重复启动"
	else
		_autostart_ss_status=$?
		case "$_autostart_ss_status" in
			3)
				logger -t "自动启动" "Shadowsocks 尚未运行，执行网络就绪后的启动..."
				run_optional_protected_listener_start "Shadowsocks" "shadowsocks"
				;;
			4)
				logger -t "自动启动" "Shadowsocks 进程状态未知 (status=4)，拒绝重复启动"
				;;
			*)
				logger -t "自动启动" "Shadowsocks 状态检查失败 (status=$_autostart_ss_status)，拒绝启动"
				;;
		esac
	fi
fi

if autostart_nvram_enabled sdns_enable; then
   if [ -f "$smartdns_conf" ] ; then
       sed -i '/去广告/d' "$smartdns_conf"
       sed -i '/adbyby/d' "$smartdns_conf"
   fi
logger -t "自动启动" "正在启动 SmartDNS..."
run_optional_protected_listener_start "SmartDNS" "smartdns"
fi

# AliDDNS must only consume a CA bundle under a trusted directory chain.
# Match the firmware trust-store publisher's owner, mode and hard-link checks;
# checking only the leaf would still follow a symlinked or writable parent.
autostart_ca_directory_is_trusted()
{
	_autostart_ca_check_path=$1
	[ -n "$_autostart_ca_check_path" ] || return 1
	[ ! -L "$_autostart_ca_check_path" ] && [ -d "$_autostart_ca_check_path" ] || return 1
	_autostart_ca_check_info=$(stat -c '%u %a' "$_autostart_ca_check_path") || return 1
	set -- $_autostart_ca_check_info
	[ "$#" -eq 2 ] || return 1
	[ "$1" = "$_autostart_ca_uid" ] || return 1
	_autostart_ca_check_mode=$((0$2))
	[ $((_autostart_ca_check_mode & 0022)) -eq 0 ] || return 1
	return 0
}

autostart_ca_bundle_trusted()
{
	_autostart_ca_cert_dir=${1:-/etc/ssl}
	case "$_autostart_ca_cert_dir" in
		/*) ;;
		*) return 1 ;;
	esac
	_autostart_ca_parent=${_autostart_ca_cert_dir%/*}
	[ -n "$_autostart_ca_parent" ] || _autostart_ca_parent=/
	_autostart_ca_certs_dir="$_autostart_ca_cert_dir/certs"
	_autostart_ca_bundle="$_autostart_ca_certs_dir/ca-certificates.crt"
	_autostart_ca_uid=$(id -u) || return 1

	autostart_ca_directory_is_trusted "$_autostart_ca_parent" || return 1
	autostart_ca_directory_is_trusted "$_autostart_ca_cert_dir" || return 1
	autostart_ca_directory_is_trusted "$_autostart_ca_certs_dir" || return 1
	[ ! -L "$_autostart_ca_bundle" ] &&
		[ -f "$_autostart_ca_bundle" ] &&
		[ -s "$_autostart_ca_bundle" ] &&
		[ -r "$_autostart_ca_bundle" ] || return 1

	_autostart_ca_bundle_info=$(stat -c '%u %a %h' "$_autostart_ca_bundle") || return 1
	set -- $_autostart_ca_bundle_info
	[ "$#" -eq 3 ] || return 1
	[ "$1" = "$_autostart_ca_uid" ] && [ "$3" = 1 ] || return 1
	_autostart_ca_bundle_mode=$((0$2))
	[ $((_autostart_ca_bundle_mode & 0022)) -eq 0 ] || return 1
	return 0
}

if autostart_nvram_enabled aliddns_enable; then
	if autostart_ca_bundle_trusted; then
		logger -t "自动启动" "正在启动阿里 ddns..."
		run_optional_start "AliDDNS" /usr/bin/aliddns.sh start
	else
		logger -t "自动启动" "AliDDNS autostart skipped: CA trust bundle is not readable or not trusted (missing, empty, linked or unsafe path)"
	fi
fi

if autostart_nvram_enabled ddnsto_enable; then
logger -t "自动启动" "正在启动 ddnsto..."
run_optional_start "DDNSTO" /usr/bin/ddnsto.sh start
fi

if autostart_nvram_enabled aliyundrive_enable; then
logger -t "自动启动" "正在启动阿里云盘..."
run_optional_protected_listener_start "AliyunDrive WebDAV" "aldriver"
fi

if autostart_nvram_enabled zerotier_enable; then
logger -t "自动启动" "正在启动 zerotier..."
run_optional_start "ZeroTier" /usr/bin/zerotier.sh start
fi

if [ "$remote_services_boot_allowed" = "1" ]; then
	if autostart_nvram_enabled wireguard_enable; then
		logger -t "自动启动" "正在启动 wireguard..."
		run_optional_protected_listener_start "WireGuard" "wireguard"
	fi
else
	logger -t "自动启动" "Skipping WireGuard autostart: remote firewall/WAN authorization was not granted"
fi

frp_launch()
{
	/sbin/notify_frp
}

frp_autostart()
{
	if _frp_enable_snapshot=$(nvram get_snapshot_checked -- frpc_enable frps_enable); then
		:
	else
		_frp_enable_status=$?
		logger -t "自动启动" "FRP enable snapshot read failed (status=$_frp_enable_status)"
		return "$_frp_enable_status"
	fi
	case "$_frp_enable_snapshot" in
		MQ==:MQ==) frp_client_enabled=1; frp_server_enabled=1 ;;
		MQ==:MA==) frp_client_enabled=1; frp_server_enabled=0 ;;
		MA==:MQ==) frp_client_enabled=0; frp_server_enabled=1 ;;
		MA==:MA==) frp_client_enabled=0; frp_server_enabled=0 ;;
		*)
			logger -t "自动启动" "FRP enable snapshot contains invalid selectors"
			return 1
			;;
	esac
	if [ "$frp_client_enabled" = "1" ] || [ "$frp_server_enabled" = "1" ]; then
		logger -t "自动启动" "正在启动 FRP..."
		frp_launch
		return $?
	fi
	return 0
}

run_optional_start "FRP" frp_autostart
