#!/bin/sh

ADG_START_WAIT_ATTEMPTS=5
ADG_PROC_ROOT='/proc'
ADG_EXECUTABLE='/usr/bin/AdGuardHome'
ADG_WORKDIR='/etc/storage/AdGuardHome'

adg_lifecycle_lock_path() {
  echo /var/lock/adguardhome/lifecycle.lock
}

# Keep the lock inode stable. A stale file is harmless: flock(2) releases the
# kernel lock when the last descriptor closes, so never unlink this file.
adg_lifecycle_lock_prepare() {
  adg_lock_file="$1"
  [ -n "$adg_lock_file" ] || return 1

  case "$adg_lock_file" in
    */*) adg_lock_dir="${adg_lock_file%/*}" ;;
    *) adg_lock_dir=. ;;
  esac
  [ -n "$adg_lock_dir" ] || adg_lock_dir=/
  if [ -L "$adg_lock_dir" ] || [ ! -d "$adg_lock_dir" ]; then
    logger -t "AdGuardHome" "生命周期锁目录不是普通目录"
    return 1
  fi

  adg_lock_uid="$(id -u)" || return 1
  adg_dir_info="$(stat -c '%u %a' "$adg_lock_dir")" || return 1
  set -- $adg_dir_info
  if [ "$#" -ne 2 ] || [ "$1" != "$adg_lock_uid" ]; then
    logger -t "AdGuardHome" "生命周期锁目录所有者不安全"
    return 1
  fi
  adg_dir_mode=$((0$2))
  # Sticky directories still let another user squat on a predictable name
  # before this service creates its lock inode. Require a non-writable,
  # root-owned leaf directory instead of treating the sticky bit as sufficient.
  if [ $((adg_dir_mode & 0022)) -ne 0 ]; then
    logger -t "AdGuardHome" "生命周期锁目录不能由其他用户写入"
    return 1
  fi

  if [ -L "$adg_lock_file" ]; then
    logger -t "AdGuardHome" "生命周期锁文件不能是符号链接"
    return 1
  fi
  if [ ! -e "$adg_lock_file" ]; then
    # noclobber makes first creation exclusive; umask protects the inode.
    (umask 077; set -C; : > "$adg_lock_file") 2>/dev/null || :
  fi
  if [ -L "$adg_lock_file" ] || [ ! -f "$adg_lock_file" ]; then
    logger -t "AdGuardHome" "生命周期锁文件不是普通文件"
    return 1
  fi

  adg_file_info="$(stat -c '%u %a %h' "$adg_lock_file")" || return 1
  set -- $adg_file_info
  if [ "$#" -ne 3 ] || [ "$1" != "$adg_lock_uid" ] ||
     [ "$2" != 600 ] || [ "$3" != 1 ]; then
    logger -t "AdGuardHome" "生命周期锁文件权限、所有者或链接数不安全"
    return 1
  fi
  return 0
}

# FD 9 is reserved for this short-lived launcher. BusyBox 1.24 flock supports
# locking an inherited descriptor; the shell keeps the same open description
# locked until the action ends. A bounded retry avoids indefinite RC stalls.
adg_lifecycle_lock_execute() {
  adg_lock_file="$1"
  adg_wait_seconds="$2"
  shift 2
  case "$adg_wait_seconds" in
    ''|*[!0-9]*) return 1 ;;
  esac
  [ "$#" -gt 0 ] || return 1

  if ( : <&9 ) 2>/dev/null || ( : >&9 ) 2>/dev/null; then
    logger -t "AdGuardHome" "生命周期锁FD 9已被占用，拒绝运行"
    return 1
  fi

  adg_old_umask="$(umask)"
  umask 077
  if ! exec 9>>"$adg_lock_file"; then
    umask "$adg_old_umask"
    logger -t "AdGuardHome" "无法打开生命周期锁文件"
    return 1
  fi
  umask "$adg_old_umask"

  adg_lock_attempt=0
  while :; do
    if flock -n 9; then
      break
    else
      adg_flock_status=$?
    fi
    case "$adg_flock_status" in
      1) ;; # Lock contention; continue the bounded wait.
      127)
        exec 9>&-
        logger -t "AdGuardHome" "系统缺少flock，拒绝无锁执行生命周期操作"
        return 127
        ;;
      *)
        exec 9>&-
        logger -t "AdGuardHome" "执行flock失败(status=$adg_flock_status)"
        return "$adg_flock_status"
        ;;
    esac
    if [ "$adg_lock_attempt" -ge "$adg_wait_seconds" ]; then
      exec 9>&-
      logger -t "AdGuardHome" "等待生命周期锁超时"
      return 1
    fi
    adg_lock_attempt=$((adg_lock_attempt + 1))
    if sleep 1; then
      :
    else
      adg_sleep_status=$?
      exec 9>&-
      logger -t "AdGuardHome" "等待生命周期锁退避失败(status=$adg_sleep_status)"
      return "$adg_sleep_status"
    fi
  done

  if "$@"; then
    adg_action_status=0
  else
    adg_action_status=$?
  fi
  exec 9>&-
  return "$adg_action_status"
}

# Checked enable-state preflight prevents transient/corrupt NVRAM values
# from being mistaken for "disabled" after a running daemon is stopped.
adg_read_enable_state() {
  if adg_enable_value=$(nvram get_checked adg_enable); then
    case "$adg_enable_value" in
      ''|0|1)
        return 0
        ;;
      *)
        logger -t "AdGuardHome" "AdGuardHome enable selector is invalid; refusing to change process state"
        return 22
        ;;
    esac
  else
    adg_enable_status=$?
  fi
  logger -t "AdGuardHome" "无法读取AdGuardHome启用状态(status=$adg_enable_status)，取消重启"
  [ "$adg_enable_status" -ne 0 ] || adg_enable_status=1
  return "$adg_enable_status"
}

# A missing legacy selector remains mode 0; backend errors and unsupported
# non-empty values must never be interpreted as an explicit disable.
adg_read_redirect_mode() {
  if adg_redirect_raw=$(nvram get_checked adg_redirect); then
    case "$adg_redirect_raw" in
      ''|0) adg_redirect_mode=0 ;;
      1|2) adg_redirect_mode="$adg_redirect_raw" ;;
      *)
        logger -t "AdGuardHome" "AdGuardHome redirect selector is invalid"
        return 22
        ;;
    esac
    return 0
  else
    adg_redirect_status=$?
  fi
  logger -t "AdGuardHome" "无法读取AdGuardHome DNS重定向模式(status=$adg_redirect_status)"
  [ "$adg_redirect_status" -ne 0 ] || adg_redirect_status=1
  return "$adg_redirect_status"
}

# start_adg pins one checked selector for its firewall + resolver transaction.
# Direct helper invocations still perform their own checked read.
adg_effective_redirect_mode() {
  if [ "${adg_start_redirect_snapshot:-0}" = 1 ]; then
    return 0
  fi
  adg_read_redirect_mode
}

adg_lifecycle_locked_action() {
  case "$1" in
    start)
      start_adg
      ;;
    stop)
      stop_adg
      ;;
    restart)
      # Validate every start prerequisite before stopping a healthy daemon.
      adg_read_enable_state || return $?
      if [ "$adg_enable_value" = 1 ]; then
        if adg_prepare_restart_start_config; then
          :
        else
          adg_restart_preflight_status=$?
          return "$adg_restart_preflight_status"
        fi
      fi
      # Stop + optional start is one transaction under one inter-process lock.
      if ! stop_adg; then
        adg_restart_preflight_ready=0
        return 1
      fi
      if [ "$adg_enable_value" = 1 ]; then
        start_adg
      fi
      ;;
    *)
      return 2
      ;;
  esac
}

adg_lifecycle_lock_run() {
  adg_action="$1"
  adg_wait_seconds="${2:-10}"
  case "$adg_action" in
    start|stop|restart) ;;
    *) return 2 ;;
  esac
  adg_lock_file="$(adg_lifecycle_lock_path)" || return 1
  if ! adg_lifecycle_lock_prepare "$adg_lock_file"; then
    logger -t "AdGuardHome" "生命周期锁准备失败，取消服务操作"
    return 1
  fi
  adg_lifecycle_lock_execute "$adg_lock_file" "$adg_wait_seconds" \
    adg_lifecycle_locked_action "$adg_action"
}


adg_dnsmasq_config_path() {
  echo /etc/storage/dnsmasq/dnsmasq.conf
}

adg_restart_dhcpd() {
  # The RC helper may detach dnsmasq; do not leak the launcher lock FD.
  /sbin/restart_dhcpd 9>&-
}

# Allocate a private sibling directory without the optional BusyBox applet.
# mkdir is atomic and exclusive; collisions are retried a bounded number of times.
# Staged files stay on the same filesystem as their final rename destination.
adg_create_private_stage_dir() {
  [ "$#" -eq 2 ] || return 1
  adg_stage_parent="$1"
  adg_stage_prefix="$2"
  case "$adg_stage_prefix" in
    ''|*[!A-Za-z0-9_-]*) return 1 ;;
  esac
  [ -d "$adg_stage_parent" ] && [ ! -L "$adg_stage_parent" ] || return 1

  adg_stage_attempt=0
  while [ "$adg_stage_attempt" -lt 16 ]; do
    adg_stage_candidate="$adg_stage_parent/.$adg_stage_prefix.$$.${adg_stage_attempt}"
    if (umask 077; mkdir "$adg_stage_candidate") 2>/dev/null; then
      printf '%s\n' "$adg_stage_candidate"
      return 0
    fi
    adg_stage_attempt=$((adg_stage_attempt + 1))
  done
  return 1
}
# Update dnsmasq config by same-directory staging and preserve the exact prior
# file until the daemon has accepted the new configuration.
adg_update_dns_config() {
  adg_dns_action="$1"
  adg_dns_conf="$(adg_dnsmasq_config_path)" || return 1

  if [ -L "$adg_dns_conf" ] || [ ! -f "$adg_dns_conf" ]; then
    logger -t "AdGuardHome" "DNSMasq配置不是普通文件，拒绝修改"
    return 1
  fi

  case "$adg_dns_action" in
    enable|disable) ;;
    *) return 1 ;;
  esac

  adg_dns_parent="${adg_dns_conf%/*}"
  [ "$adg_dns_parent" != "$adg_dns_conf" ] || adg_dns_parent=.
  [ -n "$adg_dns_parent" ] || adg_dns_parent=/
  adg_dns_stage_dir="$(adg_create_private_stage_dir "$adg_dns_parent" "adg-dns-config")" || {
    logger -t "AdGuardHome" "无法创建DNSMasq配置私有暂存目录"
    return 1
  }
  adg_dns_tmp="$adg_dns_stage_dir/new"
  adg_dns_backup="$adg_dns_stage_dir/previous"

  if ! cp -p "$adg_dns_conf" "$adg_dns_tmp" ||
     ! cp -p "$adg_dns_conf" "$adg_dns_backup"; then
    rm -f "$adg_dns_tmp" "$adg_dns_backup"
    rmdir "$adg_dns_stage_dir" 2>/dev/null || :
    logger -t "AdGuardHome" "备份或暂存DNSMasq配置失败"
    return 1
  fi

  case "$adg_dns_action" in
    enable)
      if ! sed -i '/^no-resolv[[:space:]]*$/d; /^server=127\.0\.0\.1$/d; /^server=127\.0\.0\.1[#[:space:]]/d' "$adg_dns_tmp" ||
         ! printf '%s\n' 'no-resolv' 'server=127.0.0.1#5335' >> "$adg_dns_tmp"; then
        rm -f "$adg_dns_tmp" "$adg_dns_backup"
        rmdir "$adg_dns_stage_dir" 2>/dev/null || :
        logger -t "AdGuardHome" "生成AdGuardHome DNSMasq配置失败"
        return 1
      fi
      ;;
    disable)
      if ! sed -i '/^no-resolv[[:space:]]*$/d; /^server=127\.0\.0\.1#5335[[:space:]]*$/d' "$adg_dns_tmp"; then
        rm -f "$adg_dns_tmp" "$adg_dns_backup"
        rmdir "$adg_dns_stage_dir" 2>/dev/null || :
        logger -t "AdGuardHome" "清理AdGuardHome DNSMasq配置失败"
        return 1
      fi
      ;;
  esac

  if ! mv -fT "$adg_dns_tmp" "$adg_dns_conf"; then
    rm -f "$adg_dns_tmp" "$adg_dns_backup"
    rmdir "$adg_dns_stage_dir" 2>/dev/null || :
    logger -t "AdGuardHome" "发布DNSMasq配置失败"
    return 1
  fi

  if adg_restart_dhcpd; then
    if rm -f "$adg_dns_backup"; then
      rmdir "$adg_dns_stage_dir" 2>/dev/null || logger -t "AdGuardHome" "无法清理DNSMasq配置暂存目录"
    else
      logger -t "AdGuardHome" "删除DNSMasq回滚副本失败，保留私有暂存目录: $adg_dns_stage_dir"
    fi
    return 0
  fi

  logger -t "AdGuardHome" "DNSMasq重载失败，恢复原配置"
  if ! mv -fT "$adg_dns_backup" "$adg_dns_conf"; then
    logger -t "AdGuardHome" "恢复DNSMasq原配置失败，保留回滚副本: $adg_dns_backup"
    rm -f "$adg_dns_tmp"
    return 1
  fi
  rm -f "$adg_dns_tmp"
  rmdir "$adg_dns_stage_dir" 2>/dev/null || logger -t "AdGuardHome" "无法清理DNSMasq回滚暂存目录"
  if ! adg_restart_dhcpd; then
    logger -t "AdGuardHome" "DNSMasq回滚配置重载也失败"
  fi
  return 1
}

change_dns() {
  adg_effective_redirect_mode || return $?
  [ "$adg_redirect_mode" = 1 ] || return 0
  if ! adg_update_dns_config enable; then
    logger -t "AdGuardHome" "添加DNS转发到5335端口失败"
    return 1
  fi
  logger -t "AdGuardHome" "添加DNS转发到5335端口"
  return 0
}

del_dns() {
  adg_update_dns_config disable
}

adg_remove_redirect_rule()
{
	adg_iptables="$1"
	shift
	adg_remove_count=0

	# Bound duplicate cleanup and distinguish "no match" from xtables errors.
	while [ "$adg_remove_count" -lt 64 ]; do
		"$adg_iptables" -t nat -C PREROUTING "$@" >/dev/null 2>&1
		adg_check_status=$?
		case "$adg_check_status" in
			0)
				if ! "$adg_iptables" -t nat -D PREROUTING "$@" >/dev/null 2>&1; then
					return 1
				fi
				adg_remove_count=$((adg_remove_count + 1))
				;;
			1)
				return 0
				;;
			*)
				logger -t "AdGuardHome" "查询DNS重定向规则失败"
				return "$adg_check_status"
				;;
		esac
	done

	# A 65th duplicate is abnormal; fail closed instead of looping forever.
	"$adg_iptables" -t nat -C PREROUTING "$@" >/dev/null 2>&1
	adg_check_status=$?
	case "$adg_check_status" in
		0)
			logger -t "AdGuardHome" "DNS重定向规则数量超过清理上限"
			return 1
			;;
		1)
			return 0
			;;
		*)
			logger -t "AdGuardHome" "验证DNS重定向清理结果失败"
			return "$adg_check_status"
			;;
	esac
}

set_iptable()
{
	# Resolve the selector before deleting or publishing any traffic rules.
	adg_effective_redirect_mode || return $?
	# Route-derived LOCAL matching follows DHCP/PPPoE and IPv6 address changes;
	# it does not pin rules to a snapshot of interface addresses.
	if ! clear_iptable; then
		logger -t "AdGuardHome" "清理旧DNS重定向规则失败"
		return 1
	fi

	if [ "$adg_redirect_mode" = 2 ]; then
		if ! iptables -t nat -A PREROUTING -p tcp -m addrtype --dst-type LOCAL ! -d 127.0.0.0/8 --dport 53 -j REDIRECT --to-ports 5335 >/dev/null 2>&1; then
			logger -t "AdGuardHome" "添加IPv4 TCP DNS重定向失败"
			return 1
		fi
		if ! iptables -t nat -A PREROUTING -p udp -m addrtype --dst-type LOCAL ! -d 127.0.0.0/8 --dport 53 -j REDIRECT --to-ports 5335 >/dev/null 2>&1; then
			logger -t "AdGuardHome" "添加IPv4 UDP DNS重定向失败"
			clear_iptable
			return 1
		fi

		# A missing ip6tables applet (status 127) is normal on IPv6-disabled
		# firmware. Probe it directly so ash need not provide command -v.
		if ip6tables -t nat -L PREROUTING -n >/dev/null 2>&1; then
			if ! ip6tables -t nat -A PREROUTING -p tcp -m addrtype --dst-type LOCAL ! -d ::1/128 ! -d fe80::/10 --dport 53 -j REDIRECT --to-ports 5335 >/dev/null 2>&1; then
				logger -t "AdGuardHome" "添加IPv6 TCP DNS重定向失败"
				clear_iptable
				return 1
			fi
			if ! ip6tables -t nat -A PREROUTING -p udp -m addrtype --dst-type LOCAL ! -d ::1/128 ! -d fe80::/10 --dport 53 -j REDIRECT --to-ports 5335 >/dev/null 2>&1; then
				logger -t "AdGuardHome" "添加IPv6 UDP DNS重定向失败"
				clear_iptable
				return 1
			fi
		else
			adg_ipv6_probe_status=$?
			case "$adg_ipv6_probe_status" in
				127) : ;; # Optional applet is not installed on this image.
				*)
					logger -t "AdGuardHome" "检查IPv6 DNS NAT表失败"
					clear_iptable
					return 1
					;;
			esac
		fi
		logger -t "AdGuardHome" "重定向53端口"
	fi
	return 0
}

clear_iptable()
{
	adg_cleanup_status=0

	adg_remove_redirect_rule iptables -p tcp -m addrtype --dst-type LOCAL ! -d 127.0.0.0/8 --dport 53 -j REDIRECT --to-ports 5335 || adg_cleanup_status=1
	adg_remove_redirect_rule iptables -p udp -m addrtype --dst-type LOCAL ! -d 127.0.0.0/8 --dport 53 -j REDIRECT --to-ports 5335 || adg_cleanup_status=1

	# Status 127 means the optional ip6tables applet is absent; other probe
	# failures must remain visible rather than pretending IPv6 cleanup succeeded.
	if ip6tables -t nat -L PREROUTING -n >/dev/null 2>&1; then
		adg_remove_redirect_rule ip6tables -p tcp -m addrtype --dst-type LOCAL ! -d ::1/128 ! -d fe80::/10 --dport 53 -j REDIRECT --to-ports 5335 || adg_cleanup_status=1
		adg_remove_redirect_rule ip6tables -p udp -m addrtype --dst-type LOCAL ! -d ::1/128 ! -d fe80::/10 --dport 53 -j REDIRECT --to-ports 5335 || adg_cleanup_status=1
	else
		adg_ipv6_probe_status=$?
		case "$adg_ipv6_probe_status" in
			127) : ;; # IPv6-disabled image has no optional applet.
			*)
				logger -t "AdGuardHome" "检查IPv6 DNS NAT表失败"
				adg_cleanup_status=1
				;;
		esac
	fi

	return "$adg_cleanup_status"
}

getconfig(){
  adg_file="${ADG_CONFIG_FILE:-/etc/storage/adg.sh}"

  # This YAML contains the web UI password and may contain a TLS private key.
  # Never follow a link or write credentials into a non-regular destination.
  if [ -L "$adg_file" ]; then
    logger -t "AdGuardHome" "配置文件是符号链接，拒绝启动"
    return 1
  fi
  if [ -e "$adg_file" ] && [ ! -f "$adg_file" ]; then
    logger -t "AdGuardHome" "配置文件不是普通文件，拒绝启动"
    return 1
  fi

  # Existing secret-bearing files must belong to the account that runs
  # this privileged launcher. chmod 600 does not stop a foreign owner from
  # changing the file again after validation.
  adg_config_exists=0
  adg_config_published=0
  if [ -L "$adg_file" ]; then
    logger -t "AdGuardHome" "配置文件在校验期间变成符号链接，拒绝启动"
    return 1
  fi
  if [ -f "$adg_file" ]; then
    adg_config_exists=1
    # An empty existing file may be an operator-created placeholder or a
    # damaged config. Do not replace it: ask the operator to inspect/remove it.
    if [ ! -s "$adg_file" ]; then
      logger -t "AdGuardHome" "现有配置文件为空，拒绝自动覆盖；请检查后手动删除"
      return 1
    fi
    adg_config_uid="$(id -u)" || {
      logger -t "AdGuardHome" "无法确认配置文件运行账户，拒绝启动"
      return 1
    }
    case "$adg_config_uid" in
      ''|*[!0-9]*)
        logger -t "AdGuardHome" "配置文件运行账户无效，拒绝启动"
        return 1
        ;;
    esac
    adg_config_owner="$(stat -c '%u' "$adg_file")" || {
      logger -t "AdGuardHome" "无法确认配置文件所有者，拒绝启动"
      return 1
    }
    case "$adg_config_owner" in
      ''|*[!0-9]*)
        logger -t "AdGuardHome" "配置文件所有者无效，拒绝启动"
        return 1
        ;;
    esac
    if [ "$adg_config_owner" != "$adg_config_uid" ]; then
      logger -t "AdGuardHome" "配置文件不属于当前运行账户，拒绝启动"
      return 1
    fi

    # chmod on a hardlinked config also changes the permissions of every alias.
    # Refuse shared inodes rather than applying privileged mode changes elsewhere.
    adg_config_links="$(stat -c '%h' "$adg_file")" || {
      logger -t "AdGuardHome" "无法确认配置文件硬链接数量，拒绝启动"
      return 1
    }
    if [ "$adg_config_links" != 1 ]; then
      logger -t "AdGuardHome" "配置文件存在硬链接别名，拒绝启动"
      return 1
    fi
  fi

  if [ "$adg_config_exists" -eq 0 ]; then
    # Publish a complete default file from a private same-directory stage.
    adg_config_parent="${adg_file%/*}"
    [ "$adg_config_parent" != "$adg_file" ] || adg_config_parent=.
    [ -n "$adg_config_parent" ] || adg_config_parent=/
    adg_config_stage_dir="$(adg_create_private_stage_dir "$adg_config_parent" "adg-config")" || {
      logger -t "AdGuardHome" "无法创建私有配置暂存目录"
      return 1
    }
    adg_tmp="$adg_config_stage_dir/config"
    if ! (
      umask 077
      cat > "$adg_tmp" <<-\EEE
bind_host: 0.0.0.0
bind_port: 3030
auth_name: adguardhome
auth_pass: adguardhome
language: zh-cn
rlimit_nofile: 0
dns:
  bind_host: 0.0.0.0
  port: 5335
  protection_enabled: true
  filtering_enabled: true
  blocking_mode: nxdomain
  blocked_response_ttl: 10
  querylog_enabled: true
  ratelimit: 20
  ratelimit_whitelist: []
  refuse_any: true
  bootstrap_dns:
  - 223.5.5.5
  all_servers: true
  allowed_clients: []
  disallowed_clients: []
  blocked_hosts: []
  parental_sensitivity: 0
  parental_enabled: false
  safesearch_enabled: false
  safebrowsing_enabled: false
  resolveraddress: ""
  upstream_dns:
  - 223.5.5.5
tls:
  enabled: false
  server_name: ""
  force_https: false
  port_https: 443
  port_dns_over_tls: 853
  certificate_chain: ""
  private_key: ""
filters:
- enabled: true
  url: https://adguardteam.github.io/AdGuardSDNSFilter/Filters/filter.txt
  name: AdGuard Simplified Domain Names filter
  id: 1
- enabled: true
  url: https://adaway.org/hosts.txt
  name: AdAway
  id: 2
user_rules: []
dhcp:
  enabled: false
  interface_name: ""
  gateway_ip: ""
  subnet_mask: ""
  range_start: ""
  range_end: ""
  lease_duration: 86400
  icmp_timeout_msec: 1000
log_file: ""
verbose: false
schema_version: 3

EEE
    ); then
      rm -f "$adg_tmp"
      rmdir "$adg_config_stage_dir" 2>/dev/null || :
      logger -t "AdGuardHome" "生成默认配置失败"
      return 1
    fi
    if ! chmod 600 "$adg_tmp"; then
      rm -f "$adg_tmp"
      rmdir "$adg_config_stage_dir" 2>/dev/null || :
      logger -t "AdGuardHome" "无法设置默认配置权限"
      return 1
    fi
    # The path was absent during preflight. Publish with an atomic
    # no-replace rename and force leaf semantics: a concurrent regular file,
    # symlink, directory or other entry must never be overwritten or followed.
    if ! mv -nT "$adg_tmp" "$adg_file"; then
      rm -f "$adg_tmp"
      rmdir "$adg_config_stage_dir" 2>/dev/null || :
      logger -t "AdGuardHome" "无法安全发布默认配置"
      return 1
    fi
    # BusyBox mv -n may return success when it declines an existing target.
    # A remaining stage therefore means a concurrent destination won the race.
    if [ -e "$adg_tmp" ] || [ -L "$adg_tmp" ]; then
      rm -f "$adg_tmp"
      rmdir "$adg_config_stage_dir" 2>/dev/null || logger -t "AdGuardHome" "无法清理并发配置暂存目录"
      logger -t "AdGuardHome" "默认配置发布期间已有目标出现，拒绝覆盖并取消启动"
      return 1
    fi
    adg_config_published=1
    rmdir "$adg_config_stage_dir" 2>/dev/null || logger -t "AdGuardHome" "无法清理默认配置暂存目录"
  fi

  # Existing configurations can also contain secrets; repair permissive modes
  # on every start and fail closed if confidentiality cannot be enforced.
  # The freshly published stage was chmod 600 before rename. Avoid
  # resolving the destination pathname a second time after publication.
  if [ "$adg_config_published" -ne 1 ] && ! chmod 600 "$adg_file"; then
    logger -t "AdGuardHome" "无法保护配置文件权限，拒绝启动"
    return 1
  fi
  return 0
}

# AdGuard Home stores filter data, query history and other mutable state in
# its working directory.  Keep this directory on persistent storage, private,
# and stable across service stops and router reboots.
adg_prepare_workdir() {
  adg_work_dir="$ADG_WORKDIR"

  if [ -L "$adg_work_dir" ]; then
    logger -t "AdGuardHome" "工作目录不能是符号链接，拒绝启动"
    return 1
  fi
  if [ -e "$adg_work_dir" ] && [ ! -d "$adg_work_dir" ]; then
    logger -t "AdGuardHome" "工作目录不是目录，拒绝启动"
    return 1
  fi
  if [ ! -d "$adg_work_dir" ]; then
    if ! (umask 077; mkdir -p "$adg_work_dir"); then
      logger -t "AdGuardHome" "无法创建持久工作目录，拒绝启动"
      return 1
    fi
  fi

  if [ -L "$adg_work_dir" ] || [ ! -d "$adg_work_dir" ]; then
    logger -t "AdGuardHome" "工作目录类型在创建后发生变化，拒绝启动"
    return 1
  fi

  adg_work_uid="$(id -u)" || return 1
  adg_work_info="$(stat -c '%u' "$adg_work_dir")" || return 1
  if [ "$adg_work_info" != "$adg_work_uid" ]; then
    logger -t "AdGuardHome" "持久工作目录所有者不安全，拒绝启动"
    return 1
  fi
  if ! chmod 700 "$adg_work_dir"; then
    logger -t "AdGuardHome" "无法保护持久工作目录权限，拒绝启动"
    return 1
  fi
  return 0
}

# The process identity scan compares executable inode and argv, not mode bits.
# A chmod of a still-running image can therefore leave a matching daemon while
# making the next launch impossible. Check the replacement before teardown.
adg_require_executable() {
  if [ -n "$ADG_EXECUTABLE" ] && [ -f "$ADG_EXECUTABLE" ] && [ -x "$ADG_EXECUTABLE" ]; then
    return 0
  fi
  logger -t "AdGuardHome" "AdGuardHome executable is missing or not executable ($ADG_EXECUTABLE)"
  return 127
}

# Restart validates all local prerequisites while the old daemon still runs.
# Pin the redirect selector and reuse the same config/workdir validation after stop.
adg_prepare_restart_start_config() {
  adg_restart_preflight_ready=0
  adg_start_redirect_snapshot=0

  if adg_require_executable; then
    :
  else
    adg_restart_executable_status=$?
    return "$adg_restart_executable_status"
  fi

  if ! getconfig; then
    logger -t "AdGuardHome" "重启前配置准备失败，保留现有服务"
    return 1
  fi
  if adg_read_redirect_mode; then
    :
  else
    adg_restart_preflight_status=$?
    logger -t "AdGuardHome" "重启前DNS重定向配置预检失败，保留现有服务"
    return "$adg_restart_preflight_status"
  fi
  adg_restart_redirect_mode=$adg_redirect_mode
  if ! adg_prepare_workdir; then
    logger -t "AdGuardHome" "重启前持久工作目录预检失败，保留现有服务"
    return 1
  fi

  adg_restart_preflight_ready=1
  return 0
}

start_adg(){
  adg_start_uses_restart_preflight=${adg_restart_preflight_ready:-0}
  adg_restart_preflight_ready=0
  adg_start_redirect_snapshot=0
  # Avoid duplicate daemon instances and repeated DNS/firewall mutations.
  if adg_process_state; then
    logger -t "AdGuardHome" "AdGuardHome 已在运行，跳过重复启动"
    return 0
  else
    adg_start_state=$?
  fi
  if [ "$adg_start_state" -ne 1 ]; then
    logger -t "AdGuardHome" "无法确认AdGuardHome进程状态，拒绝启动"
    return 1
  fi

  if adg_require_executable; then
    :
  else
    adg_start_executable_status=$?
    return "$adg_start_executable_status"
  fi

  if [ "$adg_start_uses_restart_preflight" = 1 ]; then
    # Reuse the exact config and redirect-policy snapshot checked before stop.
    adg_redirect_mode=$adg_restart_redirect_mode
  else
    # Do not alter resolver/firewall state until the credential-bearing config
    # has been validated, privately published and made owner-readable only.
    if ! getconfig; then
      logger -t "AdGuardHome" "配置准备失败，取消启动"
      return 1
    fi
    adg_read_redirect_mode || {
      adg_redirect_status=$?
      logger -t "AdGuardHome" "DNS重定向配置预检失败，取消启动"
      return "$adg_redirect_status"
    }
  fi
  adg_start_redirect_snapshot=1
  if [ "$adg_start_uses_restart_preflight" != 1 ] && ! adg_prepare_workdir; then
    adg_start_redirect_snapshot=0
    logger -t "AdGuardHome" "持久工作目录准备失败，取消启动"
    return 1
  fi
	if ! set_iptable; then
		adg_start_redirect_snapshot=0
		logger -t "AdGuardHome" "DNS 防火墙规则准备失败，取消启动"
		return 1
	fi
	if ! change_dns; then
		adg_start_redirect_snapshot=0
		# Resolver rollback/reload status is uncertain. Retain interception:
		# deleting these rules could let clients bypass filtering if dnsmasq
		# still has the candidate 127.0.0.1:5335 upstream in memory.
		logger -t "AdGuardHome" "DNSMasq配置或重载失败，保留DNS防火墙拦截规则"
		return 1
	fi
	logger -t "AdGuardHome" "启动 AdGuardHome"
	# The background daemon must not inherit the launcher lock descriptor.
	( exec 9>&-; AdGuardHome -c "$adg_file" -w "$ADG_WORKDIR" -v ) &
  if adg_wait_started; then
    adg_start_redirect_snapshot=0
    return 0
  else
    adg_start_wait_status=$?
  fi
  adg_start_redirect_snapshot=0
  case "$adg_start_wait_status" in
    1)
      logger -t "AdGuardHome" "启动后在限定时间内未检测到AdGuardHome进程，回滚DNS配置和防火墙规则"
      if ! del_dns; then
        # Keep DNS interception in place when resolver rollback is unconfirmed.
        # Removing it here would turn a failed startup into a DNS-policy bypass.
        logger -t "AdGuardHome" "启动超时后的DNS配置回滚失败，保留防火墙拦截规则"
      else
        if ! clear_iptable; then
          logger -t "AdGuardHome" "启动超时后的防火墙回滚失败"
        fi
      fi
      ;;
    *)
      # UNKNOWN may mean that the daemon is alive; do not dismantle traffic
      # state that a live AdGuardHome instance could still depend on.
      logger -t "AdGuardHome" "启动后无法确认AdGuardHome进程状态，保留DNS和防火墙配置"
      ;;
  esac
  return 1
}

# Revalidate the exact service argv independently of executable identity.
# execve() can preserve PID/start_time and even reuse the same executable inode
# while replacing argv; the signal gate therefore needs a final cmdline sample.
adg_process_cmdline_matches() {
  adg_cmdline_pid="$1"
  adg_cmdline_dir="$ADG_PROC_ROOT/$adg_cmdline_pid"
  # procfs cmdline pseudo-files report st_size=0 even when bytes are readable.
  # The exact bytewise comparison below determines whether argv is empty/matching.
  [ -r "$adg_cmdline_dir/cmdline" ] &&
    [ -f "$adg_cmdline_dir/cmdline" ] || {
      [ -d "$adg_cmdline_dir" ] || return 1
      return 2
    }
  adg_cmdline_config="${ADG_CONFIG_FILE:-/etc/storage/adg.sh}"
  adg_cmdline_executable=${ADG_EXECUTABLE##*/}

  # BusyBox hexdump is enabled on this board; od is deliberately omitted.
  # A one-byte format preserves every NUL delimiter and embedded newline.
  if adg_cmdline_dump=$(hexdump -v -e '1/1 "%02x"' "$adg_cmdline_dir/cmdline" 2>/dev/null); then
    :
  else
    [ -d "$adg_cmdline_dir" ] && return 2
    return 1
  fi

  if adg_expected_cmdline_dump=$(
    printf '%s\000-c\000%s\000-w\000%s\000-v\000' \
      "$adg_cmdline_executable" "$adg_cmdline_config" "$ADG_WORKDIR" |
      hexdump -v -e '1/1 "%02x"' 2>/dev/null
  ); then
    :
  else
    return 2
  fi

  if [ "$adg_cmdline_dump" = "$adg_expected_cmdline_dump" ]; then
    return 0
  fi
  # A readable, complete argv snapshot that differs from the service tuple is
  # a definite non-match, distinct from a vanished PID or unreadable procfs.
  return 3
}

# Read state, flags and start_time from one validated /proc/PID/stat record.
# The comm field is mutable through PR_SET_NAME and is not process identity.
adg_read_process_snapshot() {
  adg_stat_pid="$1"
  adg_stat_dir="$ADG_PROC_ROOT/$adg_stat_pid"
  [ -d "$adg_stat_dir" ] || return 1
  [ -r "$adg_stat_dir/stat" ] && [ -f "$adg_stat_dir/stat" ] || return 2
  awk -v expected_pid="$adg_stat_pid" '
    NR != 1 { invalid = 1 }
    NR == 1 {
      if (index($0, expected_pid " (") != 1) {
        invalid = 1
        next
      }
      stat_line = $0
      if (sub(/^.*\) /, "", stat_line) != 1) {
        invalid = 1
        next
      }
      count = split(stat_line, field, /[[:space:]]+/)
      if (count < 20 ||
          field[1] !~ /^[RSDZTtXxKWPI]$/ ||
          field[7] !~ /^[0-9]+$/ ||
          field[20] !~ /^[0-9]+$/ || field[20] !~ /[1-9]/) {
        invalid = 1
        next
      }
      printf "%s %s %s\n", field[1], field[7], field[20]
    }
    END {
      if (invalid || NR != 1)
        exit 1
    }
  ' "$adg_stat_dir/stat" 2>/dev/null || {
    [ -d "$adg_stat_dir" ] || return 1
    return 2
  }
}

# Z/X tasks and PF_KTHREAD processes have no userspace executable image.
# The target is Linux 4.4; PF_KTHREAD is 0x00200000.
adg_process_has_no_userspace_image() {
  adg_no_image_state="$1"
  adg_no_image_flags="$2"
  case "$adg_no_image_state" in
    Z|X|x) return 0 ;;
  esac
  case "$adg_no_image_flags" in
    ''|*[!0-9]*) return 2 ;;
  esac
  [ $((adg_no_image_flags & 2097152)) -ne 0 ]
}

# Revalidate a no-image observation before excluding a PID from inventory.
# A reused PID, changed state/flags, or unreadable owner remains UNKNOWN.
adg_confirm_no_userspace_identity() {
  adg_confirm_pid="$1"
  adg_confirm_state="$2"
  adg_confirm_flags="$3"
  adg_confirm_start="$4"
  adg_confirm_dir="$ADG_PROC_ROOT/$adg_confirm_pid"
  adg_confirm_snapshot="$adg_confirm_state $adg_confirm_flags $adg_confirm_start"

  if adg_confirm_current=$(adg_read_process_snapshot "$adg_confirm_pid"); then
    :
  else
    [ -d "$adg_confirm_dir" ] && return 2
    return 1
  fi
  [ "$adg_confirm_current" = "$adg_confirm_snapshot" ] || return 2
  if adg_process_has_no_userspace_image "$adg_confirm_state" "$adg_confirm_flags"; then
    :
  else
    return 2
  fi

  if adg_confirm_uid=$(stat -c %u "$adg_confirm_dir" 2>/dev/null); then
    :
  else
    [ -d "$adg_confirm_dir" ] && return 2
    return 1
  fi
  case "$adg_confirm_uid" in
    ''|*[!0-9]*) return 2 ;;
  esac

  if adg_confirm_final=$(adg_read_process_snapshot "$adg_confirm_pid"); then
    :
  else
    [ -d "$adg_confirm_dir" ] && return 2
    return 1
  fi
  [ "$adg_confirm_final" = "$adg_confirm_snapshot" ] || return 2
  if adg_confirm_final_uid=$(stat -c %u "$adg_confirm_dir" 2>/dev/null); then
    :
  else
    [ -d "$adg_confirm_dir" ] && return 2
    return 1
  fi
  [ "$adg_confirm_final_uid" = "$adg_confirm_uid" ] || return 2

  if adg_confirm_last=$(adg_read_process_snapshot "$adg_confirm_pid"); then
    :
  else
    [ -d "$adg_confirm_dir" ] && return 2
    return 1
  fi
  [ "$adg_confirm_last" = "$adg_confirm_snapshot" ] || return 2
  if adg_process_has_no_userspace_image "$adg_confirm_state" "$adg_confirm_flags"; then
    return 0
  fi
  return 2
}

# Identity results: 0=match, 1=absent, 2=unknown or changed PID generation,
# 3=definite executable/argv non-match. pidof only enumerates candidates.
adg_read_process_start_time() {
  adg_stat_summary=$(adg_read_process_snapshot "$1") || return $?
  set -- $adg_stat_summary
  [ "$#" -eq 3 ] || return 2
  case "$1" in
    Z|X|x) return 2 ;;
  esac
  if adg_process_has_no_userspace_image "$1" "$2"; then
    return 2
  else
    adg_stat_image_status=$?
    [ "$adg_stat_image_status" -eq 1 ] || return 2
  fi
  printf '%s\n' "$3"
}


adg_process_identity() {
  adg_identity_pid="$1"
  case "$adg_identity_pid" in
    ''|0|1|0*|*[!0-9]*) return 1 ;;
  esac
  adg_identity_dir="$ADG_PROC_ROOT/$adg_identity_pid"
  [ -d "$adg_identity_dir" ] || return 1

  # Capture start_time before touching /proc/PID/exe or cmdline. The second
  # sample below must match, otherwise these procfs observations may belong to
  # different processes after a PID reuse.
  adg_identity_start=$(adg_read_process_start_time "$adg_identity_pid") || return $?
  case "$adg_identity_start" in
    ''|*[!0-9]*) return 2 ;;
  esac
  if [ -n "${2:-}" ] && [ "$adg_identity_start" != "$2" ]; then
    # The PID still exists but belongs to a different generation than the
    # candidate captured by the inventory pass.
    return 2
  fi

  # The initial scan checks ownership, but stop/start signal paths also call
  # this helper directly. Bind the identity to this launcher UID here and
  # recheck it after executable, argv and generation validation.
  adg_identity_expected_uid=$(id -u 2>/dev/null) || return 2
  case "$adg_identity_expected_uid" in
    ''|*[!0-9]*) return 2 ;;
  esac
  if adg_identity_uid=$(stat -c %u "$adg_identity_dir" 2>/dev/null); then
    :
  else
    [ -d "$adg_identity_dir" ] && return 2
    return 1
  fi
  case "$adg_identity_uid" in
    ''|*[!0-9]*) return 2 ;;
  esac
  [ "$adg_identity_uid" = "$adg_identity_expected_uid" ] || return 2

  [ -L "$adg_identity_dir/exe" ] || return 2
  # BusyBox builds this firmware with STAT and %N enabled but no READLINK applet.
  # stat renders both the procfs symlink path and its target.
  adg_identity_exe=$(stat -c '%N' "$adg_identity_dir/exe" 2>/dev/null) || {
    [ -d "$adg_identity_dir" ] || return 1
    return 2
  }
  case "$adg_identity_exe" in
    "'$adg_identity_dir/exe' -> '$ADG_EXECUTABLE'"|"'$adg_identity_dir/exe' -> '$ADG_EXECUTABLE (deleted)'") ;;
    *) return 3 ;;
  esac

  if adg_process_cmdline_matches "$adg_identity_pid"; then
    :
  else
    adg_identity_cmdline_status=$?
    return "$adg_identity_cmdline_status"
  fi

  # start_time is unchanged by execve(); confirm /proc/PID/exe still names
  # the same image after argv validation, not merely the same process generation.
  adg_identity_recheck_exe=$(stat -c '%N' "$adg_identity_dir/exe" 2>/dev/null) || {
    [ -d "$adg_identity_dir" ] && return 2
    return 1
  }
  [ "$adg_identity_recheck_exe" = "$adg_identity_exe" ] || return 3

  # Confirm argv still names this exact service after the final executable
  # observation. PID/start_time alone cannot detect same-inode execve argv swaps.
  if adg_process_cmdline_matches "$adg_identity_pid"; then
    :
  else
    adg_identity_cmdline_status=$?
    return "$adg_identity_cmdline_status"
  fi

  adg_identity_recheck_start=$(adg_read_process_start_time "$adg_identity_pid") || return $?
  [ "$adg_identity_recheck_start" = "$adg_identity_start" ] || return 2

  if adg_identity_final_uid=$(stat -c %u "$adg_identity_dir" 2>/dev/null); then
    :
  else
    [ -d "$adg_identity_dir" ] && return 2
    return 1
  fi
  case "$adg_identity_final_uid" in
    ''|*[!0-9]*) return 2 ;;
  esac
  [ "$adg_identity_final_uid" = "$adg_identity_uid" ] &&
    [ "$adg_identity_final_uid" = "$adg_identity_expected_uid" ] || return 2

  printf '%s\n' "$adg_identity_recheck_start"
}

# Return 0 for RUNNING, 1 only for confirmed ABSENT, and 2 for UNKNOWN.
# A pidof name match alone never authorizes a duplicate start or a signal.
# A pidof name match is only a hint. BusyBox pidof can omit a live process,
# so ABSENT requires a complete procfs scan and a second clean snapshot.
adg_process_scan_once() {
  adg_process_pids=
  adg_process_ids=
  adg_scan_candidate_ids=
  [ -d "$ADG_PROC_ROOT" ] &&
    [ -r "$ADG_PROC_ROOT" ] &&
    [ -x "$ADG_PROC_ROOT" ] || return 2
  # Direct checked invocations below fail closed on missing applets; avoid
  # depending on ash's optional command builtin (CONFIG_ASH_CMDCMD).

  adg_scan_entries=$(ls -1 "$ADG_PROC_ROOT" 2>/dev/null) || return 2
  [ -n "$adg_scan_entries" ] || return 2

  # A pidof candidate omitted from a still-live directory snapshot signals a
  # partial/racing inventory. A candidate that has vanished is harmless.
  for adg_candidate_pid in $1; do
    adg_candidate_dir="$ADG_PROC_ROOT/$adg_candidate_pid"
    if [ -d "$adg_candidate_dir" ]; then
      if printf '%s\n' "$adg_scan_entries" |
        grep -Fqx "$adg_candidate_pid"; then
        :
      else
        return 2
      fi
    fi
  done

  adg_scan_owner_uid=$(id -u) || return 2
  case "$adg_scan_owner_uid" in
    ''|*[!0-9]*) return 2 ;;
  esac

  adg_scan_numeric_found=0
  while IFS= read -r adg_scan_pid; do
    case "$adg_scan_pid" in
      ''|*[!0-9]*) continue ;;
      0*) return 2 ;;
    esac
    adg_scan_dir="$ADG_PROC_ROOT/$adg_scan_pid"
    [ -d "$adg_scan_dir" ] || continue
    adg_scan_numeric_found=1

    # The service is launched by this user and its private config/workdir
    # belong to the same account. Ignore other users' tasks before touching
    # /proc/PID/exe, which may be unreadable under host procfs permissions.
    if adg_scan_pid_uid=$(stat -c %u "$adg_scan_dir" 2>/dev/null); then
      :
    else
      [ -d "$adg_scan_dir" ] && return 2
      continue
    fi
    case "$adg_scan_pid_uid" in
      ''|*[!0-9]*) return 2 ;;
    esac
    [ "$adg_scan_pid_uid" = "$adg_scan_owner_uid" ] || continue

    # comm is mutable via PR_SET_NAME. Inspect every userspace process and
    # identify this daemon only by executable plus exact NUL-delimited argv.
    if adg_scan_summary=$(adg_read_process_snapshot "$adg_scan_pid"); then
      :
    else
      adg_scan_stat_status=$?
      case "$adg_scan_stat_status" in
        1) continue ;;
        *) return 2 ;;
      esac
    fi
    set -- $adg_scan_summary
    [ "$#" -eq 3 ] || return 2
    adg_scan_state="$1"
    adg_scan_flags="$2"
    adg_scan_start="$3"

    if adg_process_has_no_userspace_image "$adg_scan_state" "$adg_scan_flags"; then
      if adg_confirm_no_userspace_identity "$adg_scan_pid" \
         "$adg_scan_state" "$adg_scan_flags" "$adg_scan_start"; then
        adg_scan_final_uid=$(stat -c %u "$adg_scan_dir" 2>/dev/null) || return 2
        [ "$adg_scan_final_uid" = "$adg_scan_pid_uid" ] || return 2
        continue
      else
        adg_no_image_status=$?
        case "$adg_no_image_status" in
          1) continue ;;
          *) return 2 ;;
        esac
      fi
    else
      adg_no_image_status=$?
      [ "$adg_no_image_status" -eq 1 ] || return 2
    fi
    if adg_candidate_start=$(adg_process_identity "$adg_scan_pid" "$adg_scan_start"); then
      adg_candidate_status=0
    else
      adg_candidate_status=$?
    fi
    if adg_scan_final_uid=$(stat -c %u "$adg_scan_dir" 2>/dev/null); then
      [ "$adg_scan_final_uid" = "$adg_scan_pid_uid" ] || return 2
    else
      [ -d "$adg_scan_dir" ] && return 2
      continue
    fi
    case "$adg_candidate_status" in
      0)
        [ "$adg_candidate_start" = "$adg_scan_start" ] || return 2
        if [ -n "$adg_scan_candidate_ids" ]; then
          adg_scan_candidate_ids="$adg_scan_candidate_ids $adg_scan_pid:$adg_candidate_start"
        else
          adg_scan_candidate_ids="$adg_scan_pid:$adg_candidate_start"
        fi
        ;;
      1|3) ;; # absent or a definite executable/argv non-match
      *) return 2 ;; # generation change or unreadable metadata is UNKNOWN
    esac
  done <<EOF_ADGUARD_PIDS
$adg_scan_entries
EOF_ADGUARD_PIDS

  [ "$adg_scan_numeric_found" -eq 1 ] || return 2

  # A PID validated early in the directory walk can exit, be reused or exec
  # while later entries are inspected. Revalidate the complete matched set
  # before publishing any process identity to start/stop callers.
  adg_scan_verified_pids=
  adg_scan_verified_ids=
  adg_process_pids=
  adg_process_ids=
  for adg_scan_identity in $adg_scan_candidate_ids; do
    case "$adg_scan_identity" in
      *:*)
        adg_scan_check_pid=${adg_scan_identity%%:*}
        adg_scan_check_start=${adg_scan_identity#*:}
        ;;
      *) return 2 ;;
    esac
    case "$adg_scan_check_pid" in
      ''|0*|*[!0-9]*) return 2 ;;
    esac
    case "$adg_scan_check_start" in
      ''|*[!0-9]*) return 2 ;;
    esac
    adg_scan_check_dir="$ADG_PROC_ROOT/$adg_scan_check_pid"
    [ -d "$adg_scan_check_dir" ] || continue

    if adg_scan_check_uid=$(stat -c %u "$adg_scan_check_dir" 2>/dev/null); then
      :
    else
      [ -d "$adg_scan_check_dir" ] && return 2
      continue
    fi
    case "$adg_scan_check_uid" in
      ''|*[!0-9]*) return 2 ;;
    esac
    [ "$adg_scan_check_uid" = "$adg_scan_owner_uid" ] || return 2

    if adg_scan_verified_start=$(adg_process_identity "$adg_scan_check_pid" "$adg_scan_check_start"); then
      :
    else
      adg_scan_identity_status=$?
      case "$adg_scan_identity_status" in
        1)
          # The original process disappeared. If the PID reappeared before
          # this check, its new owner/generation makes the scan UNKNOWN.
          [ -d "$adg_scan_check_dir" ] && return 2
          continue
          ;;
        2)
          # A still-live PID with a changed start_time is a new generation.
          [ -d "$adg_scan_check_dir" ] && return 2
          continue
          ;;
        3)
          # The same PID generation is now definitely a different executable
          # or argv tuple; drop it without discarding other verified daemons.
          continue
          ;;
        *) return 2 ;;
      esac
    fi
    [ "$adg_scan_verified_start" = "$adg_scan_check_start" ] || return 2

    if adg_scan_final_uid=$(stat -c %u "$adg_scan_check_dir" 2>/dev/null); then
      :
    else
      [ -d "$adg_scan_check_dir" ] && return 2
      continue
    fi
    case "$adg_scan_final_uid" in
      ''|*[!0-9]*) return 2 ;;
    esac
    [ "$adg_scan_final_uid" = "$adg_scan_check_uid" ] &&
      [ "$adg_scan_final_uid" = "$adg_scan_owner_uid" ] || return 2

    adg_scan_verified_pids="${adg_scan_verified_pids}${adg_scan_verified_pids:+ }$adg_scan_check_pid"
    adg_scan_verified_ids="${adg_scan_verified_ids}${adg_scan_verified_ids:+ }$adg_scan_check_pid:$adg_scan_check_start"
  done

  adg_process_pids=$adg_scan_verified_pids
  adg_process_ids=$adg_scan_verified_ids
  [ -n "$adg_process_pids" ] && return 0
  return 1
}

# Return 0 for RUNNING, 1 only for confirmed ABSENT, and 2 for UNKNOWN.
# pidof output is validated but never treated as a complete process inventory.
adg_process_state() {
  # Never leave a previous or partially collected identity visible on UNKNOWN.
  adg_process_pids=
  adg_process_ids=
  adg_process_pid_candidates=
  if adg_pidof_output=$(pidof AdGuardHome 2>/dev/null); then
    adg_pidof_status=0
  else
    adg_pidof_status=$?
  fi
  case "$adg_pidof_status" in
    0)
      [ -n "$adg_pidof_output" ] || return 2
      case "$adg_pidof_output" in
        *[!0123456789\ ]*) return 2 ;;
      esac
      for adg_candidate_pid in $adg_pidof_output; do
        case "$adg_candidate_pid" in
          ''|0*|1|*[!0-9]*) return 2 ;;
        esac
        [ "${#adg_candidate_pid}" -le 10 ] || return 2
        [ "$adg_candidate_pid" -gt 1 ] 2>/dev/null || return 2
        adg_process_pid_candidates="$adg_process_pid_candidates $adg_candidate_pid"
      done
      ;;
    1)
      [ -z "$adg_pidof_output" ] || return 2
      ;;
    *) return 2 ;;
  esac

  if adg_process_scan_once "$adg_process_pid_candidates"; then
    return 0
  else
    adg_scan_status=$?
  fi
  case "$adg_scan_status" in
    1)
      # A second complete scan closes the race where a daemon appears after
      # the first directory snapshot. Only two clean ABSENT scans prove stop.
      if adg_process_scan_once "$adg_process_pid_candidates"; then
        return 0
      else
        adg_scan_status=$?
      fi
      [ "$adg_scan_status" -eq 1 ] && return 1
      return 2
      ;;
    *) return 2 ;;
  esac
}

# Return 0 only after a validated RUNNING snapshot, 1 on confirmed ABSENT timeout,
# and 2 when the process inventory or wait primitive is UNKNOWN.
adg_wait_started() {
  case "$ADG_START_WAIT_ATTEMPTS" in
    ""|*[!0-9]*|0) return 2 ;;
  esac
  adg_start_wait=0
  while [ "$adg_start_wait" -lt "$ADG_START_WAIT_ATTEMPTS" ]; do
    if adg_process_state; then
      return 0
    else
      adg_start_state=$?
    fi
    case "$adg_start_state" in
      1) ;;
      *) return 2 ;;
    esac
    adg_start_wait=$((adg_start_wait + 1))
    if [ "$adg_start_wait" -lt "$ADG_START_WAIT_ATTEMPTS" ]; then
      if ! sleep 1; then
        return 2
      fi
    fi
  done
  return 1
}

# Return 0 when absent, 1 when still running after five polls, 2 when UNKNOWN.
adg_wait_stopped() {
  adg_wait=0
  while [ "$adg_wait" -lt 5 ]; do
    if adg_process_state; then
      adg_wait_state=0
    else
      adg_wait_state=$?
    fi
    case "$adg_wait_state" in
      1) return 0 ;;
      0) ;;
      *) return 2 ;;
    esac
    if ! sleep 1; then
      return 2
    fi
    adg_wait=$((adg_wait + 1))
  done
  if adg_process_state; then
    return 1
  else
    adg_wait_state=$?
  fi
  case "$adg_wait_state" in
    1) return 0 ;;
    2) return 2 ;;
    *) return 1 ;;
  esac
}

adg_stop_daemon() {
  if adg_process_state; then
    adg_stop_state=0
  else
    adg_stop_state=$?
  fi
  case "$adg_stop_state" in
    1) return 0 ;;
    0) adg_stop_process_ids="$adg_process_ids" ;;
    *)
      logger -t "AdGuardHome" "无法验证AdGuardHome进程身份，拒绝发送信号"
      return 1
      ;;
  esac

  # Recheck executable, argv and start_time immediately before every signal.
  # Linux 4.4 has no pidfd, so a final validate-to-kill race remains.
  adg_term_status=0
  for adg_stop_identity in $adg_stop_process_ids; do
    case "$adg_stop_identity" in *:*) ;; *) return 1 ;; esac
    adg_stop_pid="${adg_stop_identity%%:*}"
    adg_stop_start="${adg_stop_identity#*:}"
    if adg_current_start=$(adg_process_identity "$adg_stop_pid"); then
      [ "$adg_current_start" = "$adg_stop_start" ] || continue
    else
      adg_identity_status=$?
      case "$adg_identity_status" in
        1|3) continue ;;
        *) return 1 ;;
      esac
    fi
    if kill -TERM "$adg_stop_pid" >/dev/null 2>&1; then
      :
    else
      adg_signal_status=$?
      if [ "$adg_term_status" -eq 0 ]; then
        adg_term_status=$adg_signal_status
        [ "$adg_term_status" -ne 0 ] || adg_term_status=1
      fi
    fi
  done
  if [ "$adg_term_status" -ne 0 ]; then
    logger -t "AdGuardHome" "TERM信号返回错误(status=$adg_term_status)，继续验证进程状态"
  fi
  if adg_wait_stopped; then
    return 0
  else
    adg_wait_status=$?
  fi
  case "$adg_wait_status" in
    1) adg_kill_process_ids="$adg_process_ids" ;;
    *)
      logger -t "AdGuardHome" "TERM后进程状态未知，拒绝升级信号"
      return 1
      ;;
  esac

  logger -t "AdGuardHome" "正常停止超时，尝试强制停止"
  # adg_wait_stopped's final RUNNING result refreshed PID:start_time identities.
  adg_kill_status=0
  for adg_kill_identity in $adg_kill_process_ids; do
    case "$adg_kill_identity" in *:*) ;; *) return 1 ;; esac
    adg_kill_pid="${adg_kill_identity%%:*}"
    adg_kill_start="${adg_kill_identity#*:}"
    if adg_current_start=$(adg_process_identity "$adg_kill_pid"); then
      [ "$adg_current_start" = "$adg_kill_start" ] || continue
    else
      adg_identity_status=$?
      case "$adg_identity_status" in
        1|3) continue ;;
        *) return 1 ;;
      esac
    fi
    if kill -9 "$adg_kill_pid" >/dev/null 2>&1; then
      :
    else
      adg_signal_status=$?
      if [ "$adg_kill_status" -eq 0 ]; then
        adg_kill_status=$adg_signal_status
        [ "$adg_kill_status" -ne 0 ] || adg_kill_status=1
      fi
    fi
  done
  if [ "$adg_kill_status" -ne 0 ]; then
    logger -t "AdGuardHome" "SIGKILL信号返回错误(status=$adg_kill_status)，继续验证进程状态"
  fi
  if adg_wait_stopped; then
    return 0
  else
    adg_wait_status=$?
  fi
  case "$adg_wait_status" in
    1)
      logger -t "AdGuardHome" "SIGKILL后进程仍在运行"
      ;;
    *)
      logger -t "AdGuardHome" "SIGKILL后无法确认AdGuardHome进程状态"
      ;;
  esac
  return 1
}

# A stop is a transaction: if the daemon cannot be proven stopped after
# traffic teardown, restore the exact checked redirect mode before returning.
# Pin the selector while restoring so a concurrent NVRAM edit cannot split the
# firewall and resolver rollback into different policy generations.
adg_restore_traffic_state() {
  [ "$#" -eq 1 ] || return 1
  case "$1" in
    0|1|2) ;;
    *) return 1 ;;
  esac

  adg_restore_previous_mode=$adg_redirect_mode
  adg_restore_previous_snapshot=${adg_start_redirect_snapshot:-0}
  adg_redirect_mode="$1"
  adg_start_redirect_snapshot=1
  adg_restore_status=0

  if ! set_iptable; then
    logger -t "AdGuardHome" "停止回滚时恢复DNS防火墙规则失败"
    adg_restore_status=1
  fi
  if ! change_dns; then
    logger -t "AdGuardHome" "停止回滚时恢复DNSMasq上游失败"
    adg_restore_status=1
  fi

  adg_redirect_mode=$adg_restore_previous_mode
  adg_start_redirect_snapshot=$adg_restore_previous_snapshot
  return "$adg_restore_status"
}

stop_adg(){
  logger -t "AdGuardHome" "停止 AdGuardHome"

  # Restart pins the next-start selector before stop; direct stops read it here.
  if [ "${adg_restart_preflight_ready:-0}" = 1 ]; then
    adg_redirect_mode=$adg_restart_redirect_mode
  else
    if ! adg_read_redirect_mode; then
      logger -t "AdGuardHome" "无法确认DNS重定向模式，取消停止"
      return 1
    fi
  fi
  adg_stop_redirect_mode=$adg_redirect_mode
  if adg_process_state; then
    adg_stop_preflight_state=0
  else
    adg_stop_preflight_state=$?
  fi
  case "$adg_stop_preflight_state" in
    0|1) ;;
    *)
      logger -t "AdGuardHome" "无法确认AdGuardHome进程身份，取消DNS和防火墙清理"
      return 1
      ;;
  esac

  # Keep the daemon alive until resolver publication/reload is confirmed.
  if ! clear_iptable; then
    logger -t "AdGuardHome" "DNS 防火墙规则清理失败，保留运行状态"
    # clear_iptable() may have removed only part of the redirect rule set.
    # Restore the pinned pre-stop policy before leaving the daemon available.
    if ! adg_restore_traffic_state "$adg_stop_redirect_mode"; then
      logger -t "AdGuardHome" "防火墙清理失败后的流量状态回滚不完整"
    fi
    return 1
  fi
  if ! del_dns; then
    logger -t "AdGuardHome" "DNSMasq配置或重载失败，保留AdGuardHome进程和工作目录"
    # del_dns() attempts file rollback; rebuild interception before returning.
    if ! set_iptable; then
      logger -t "AdGuardHome" "DNSMasq回滚失败后恢复DNS防火墙规则也失败"
    fi
    return 1
  fi
  if ! adg_stop_daemon; then
    logger -t "AdGuardHome" "进程仍在运行或状态未知，保留并恢复DNS流量路径"
    if ! adg_restore_traffic_state "$adg_stop_redirect_mode"; then
      logger -t "AdGuardHome" "AdGuardHome停止失败后的流量状态回滚不完整"
    fi
    return 1
  fi
  # Keep the work directory: filters, query history and other service data are persistent.
  return 0
}

case "${1:-}" in
start|stop|restart)
	adg_lifecycle_lock_run "$1"
	exit $?
	;;
*)
	echo "check"
	;;
esac
