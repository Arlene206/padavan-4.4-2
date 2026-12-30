#!/bin/sh
#copyright by hiboy
#source /etc/storage/init.sh
#ACTION=$1
ALIDDNS_HELPER_DIR="/home/root/.aliddns"
ALIDDNS_HELPER="$ALIDDNS_HELPER_DIR/_aliddns"
export PATH="/etc/storage/bin:$ALIDDNS_HELPER_DIR:/tmp/script:/etc/storage/script:/opt/usr/sbin:/opt/usr/bin:/opt/sbin:/opt/bin:/usr/local/sbin:/usr/sbin:/usr/bin:/sbin:/bin"
export LD_LIBRARY_PATH=/lib:/opt/lib
ACTION=$1
scriptfilepath=$(cd "$(dirname "$0")"; pwd)/$(basename $0)
#echo $scriptfilepath
scriptpath=$(cd "$(dirname "$0")"; pwd)
#echo $scriptpath
scriptname=$(basename $0)

# STOP and STATUS must not depend on service configuration being readable.
# In particular, cleanup must remain possible during an NVRAM backend outage.
aliddns_action_requires_config() {
	case "$1" in
		stop|status) return 1 ;;
		*) return 0 ;;
	esac
}

# The web UI's keypress filter is not a trust boundary: NVRAM can also be
# changed by scripts or direct requests. Keep the polling delay one integer
# in the UI's five-digit range, and never allow zero to spin the keeper loop.
aliddns_interval_normalize() {
	aliddns_interval_value="$1"
	case "$aliddns_interval_value" in
		''|*[!0-9]*) printf '600\n'; return 0 ;;
	esac
	if [ "${#aliddns_interval_value}" -gt 5 ]; then
		printf '600\n'
		return 0
	fi
	while [ "${#aliddns_interval_value}" -gt 1 ]; do
		case "$aliddns_interval_value" in
			0*) aliddns_interval_value="${aliddns_interval_value#0}" ;;
			*) break ;;
		esac
	done
	[ "$aliddns_interval_value" != "0" ] || aliddns_interval_value=1
	printf '%s\n' "$aliddns_interval_value"
}


# An empty provider TTL gets the historical default. NVRAM is not constrained
# by the web form, so use a quoted case match rather than unquoted test data.
aliddns_ttl_default() {
	case "$1" in
		'') printf '600\n' ;;
		*) printf '%s\n' "$1" ;;
	esac
}

aliddns_nvram_read_checked() {
	aliddns_nvram_value=$(nvram get_checked "$1")
	aliddns_nvram_status=$?
	if [ "$aliddns_nvram_status" -ne 0 ]; then
		logger -t "AliDDNS" "NVRAM read failed for $1 (status=$aliddns_nvram_status)"
		return "$aliddns_nvram_status"
	fi
	return 0
}

aliddns_nvram_write_checked() {
	[ "$#" -eq 2 ] || return 2
	nvram set "$1=$2"
	aliddns_nvram_status=$?
	if [ "$aliddns_nvram_status" -ne 0 ]; then
		logger -t "AliDDNS" "NVRAM write failed for $1 (status=$aliddns_nvram_status)"
		return "$aliddns_nvram_status"
	fi
	return 0
}

aliddns_enable_initialize() {
	aliddns_nvram_read_checked aliddns_enable || return $?
	case "$aliddns_nvram_value" in
		'')
			if nvram set aliddns_enable=0; then
				aliddns_enable=0
			else
				aliddns_nvram_status=$?
				logger -t "AliDDNS" "NVRAM default for aliddns_enable could not be saved (status=$aliddns_nvram_status)"
				return "$aliddns_nvram_status"
			fi
			;;
		0|1)
			aliddns_enable=$aliddns_nvram_value
			;;
		*)
			logger -t "AliDDNS" "invalid aliddns_enable selector; refusing to change keeper state"
			return 22
			;;
	esac
	return 0
}

if aliddns_action_requires_config "$ACTION"; then
	aliddns_enable_initialize || exit $?
fi
if aliddns_action_requires_config "$ACTION" && [ "$aliddns_enable" != "0" ] ; then
#nvramshow=`nvram showall | grep '=' | grep aliddns | awk '{print gensub(/'"'"'/,"'"'"'\"'"'"'\"'"'"'","g",$0);}'| awk '{print gensub(/=/,"='\''",1,$0)"'\'';";}'` && eval $nvramshow

aliddns_nvram_read_checked aliddns_interval || exit $?
aliddns_interval_raw=$aliddns_nvram_value
aliddns_interval=$(aliddns_interval_normalize "$aliddns_interval_raw")
if [ "$aliddns_interval" != "$aliddns_interval_raw" ]; then
	nvram set aliddns_interval="$aliddns_interval" ||
		logger -t "AliDDNS" "无法持久化安全检查周期，当前运行使用 $aliddns_interval 秒"
fi
aliddns_nvram_read_checked aliddns_ak || exit $?
aliddns_ak=$aliddns_nvram_value
aliddns_nvram_read_checked aliddns_sk || exit $?
aliddns_sk=$aliddns_nvram_value
aliddns_nvram_read_checked aliddns_domain || exit $?
aliddns_domain=$aliddns_nvram_value
aliddns_nvram_read_checked aliddns_name || exit $?
aliddns_name=$aliddns_nvram_value
aliddns_nvram_read_checked aliddns_domain2 || exit $?
aliddns_domain2=$aliddns_nvram_value
aliddns_nvram_read_checked aliddns_name2 || exit $?
aliddns_name2=$aliddns_nvram_value
aliddns_nvram_read_checked aliddns_domain6 || exit $?
aliddns_domain6=$aliddns_nvram_value
aliddns_nvram_read_checked aliddns_name6 || exit $?
aliddns_name6=$aliddns_nvram_value
aliddns_nvram_read_checked aliddns_ttl || exit $?
aliddns_ttl=$aliddns_nvram_value

if [ "$aliddns_domain"x != "x" ] && [ "$aliddns_name"x = "x" ] ; then
	aliddns_name="www"
	aliddns_nvram_write_checked aliddns_name www || :
fi
if [ "$aliddns_domain2"x != "x" ] && [ "$aliddns_name2"x = "x" ] ; then
	aliddns_name2="www"
	aliddns_nvram_write_checked aliddns_name2 www || :
fi
if [ "$aliddns_domain6"x != "x" ] && [ "$aliddns_name6"x = "x" ] ; then
	aliddns_name6="www"
	aliddns_nvram_write_checked aliddns_name6 www || :
fi

IPv6=0
domain_type=""
hostIP=""
domain=""
name=""
name1=""
timestamp=`date -u "+%Y-%m-%dT%H%%3A%M%%3A%SZ"`
aliddns_record_id=""
aliddns_ttl_raw=$aliddns_ttl
aliddns_ttl=$(aliddns_ttl_default "$aliddns_ttl_raw")
if [ "$aliddns_ttl" != "$aliddns_ttl_raw" ]; then
	nvram set "aliddns_ttl=$aliddns_ttl" ||
		logger -t "AliDDNS" "无法持久化默认 TTL，当前运行使用 $aliddns_ttl"
fi
aliddns_nvram_read_checked aliddns_renum || exit $?
aliddns_renum=$aliddns_nvram_value

fi

if aliddns_action_requires_config "$ACTION" && [ ! -z "$(echo $scriptfilepath | grep -v "/tmp/script/" | grep aliddns)" ] && [ ! -s "$ALIDDNS_HELPER" ]; then
	if [ ! -d "$ALIDDNS_HELPER_DIR" ] && [ ! -e "$ALIDDNS_HELPER_DIR" ] && [ ! -L "$ALIDDNS_HELPER_DIR" ]; then
		(umask 077; mkdir "$ALIDDNS_HELPER_DIR") 2>/dev/null
	fi
	if [ -d "$ALIDDNS_HELPER_DIR" ] && [ ! -L "$ALIDDNS_HELPER_DIR" ]; then
		chmod 700 "$ALIDDNS_HELPER_DIR"
		if [ ! -L "$ALIDDNS_HELPER" ]; then
			(umask 077; printf '#!/bin/sh\n"%s" "$@" &\n' "$scriptfilepath" > "$ALIDDNS_HELPER") 2>/dev/null
		fi
		if [ -f "$ALIDDNS_HELPER" ] && [ ! -L "$ALIDDNS_HELPER" ]; then
			chmod 700 "$ALIDDNS_HELPER"
		fi
	fi
fi

# The retry counter is internal persistent state, but NVRAM can be corrupt.
# Only 0..2 are valid pre-backoff values; clamp every other value to 2 so
# the next failure enters the bounded cooldown instead of bypassing it.
aliddns_retry_count_normalize() {
	case "$1" in
		''|0) printf '0\n' ;;
		1) printf '1\n' ;;
		2) printf '2\n' ;;
		*)
			logger -t "AliDDNS" "invalid aliddns_renum retry counter; forcing bounded cooldown"
			printf '2\n'
			;;
	esac
}

aliddns_restart_lock_read() {
	[ "$#" -eq 1 ] || return 2
	aliddns_lock_path="$1"
	[ -n "$aliddns_lock_path" ] || return 1
	case "$aliddns_lock_path" in
		*/*)
			aliddns_lock_dir="${aliddns_lock_path%/*}"
			aliddns_lock_base="${aliddns_lock_path##*/}"
			[ -n "$aliddns_lock_dir" ] || aliddns_lock_dir=/
			;;
		*)
			aliddns_lock_dir=.
			aliddns_lock_base=$aliddns_lock_path
			;;
	esac
	case "$aliddns_lock_base" in ''|.|..) return 1 ;; esac
	if [ -L "$aliddns_lock_dir" ] || [ ! -d "$aliddns_lock_dir" ]; then
		logger -t "AliDDNS" "拒绝读取不安全的重启锁目录：$aliddns_lock_dir"
		return 1
	fi
	aliddns_lock_uid=$(id -u) || return 1
	aliddns_lock_dir_info=$(stat -c '%u %a' "$aliddns_lock_dir") || return 1
	set -- $aliddns_lock_dir_info
	if [ "$#" -ne 2 ] || [ "$1" != "$aliddns_lock_uid" ]; then
		logger -t "AliDDNS" "拒绝读取所有者不安全的重启锁目录：$aliddns_lock_dir"
		return 1
	fi
	aliddns_lock_dir_mode=$((0$2))
	if [ $((aliddns_lock_dir_mode & 0022)) -ne 0 ] &&
	   [ $((aliddns_lock_dir_mode & 01000)) -eq 0 ]; then
		logger -t "AliDDNS" "拒绝读取可被其他用户写入的重启锁目录：$aliddns_lock_dir"
		return 1
	fi
	# A symlink in a sticky /var/lock directory can be planted by another
	# user even though the lock writer itself correctly rejects symlinks.
	if [ -L "$aliddns_lock_path" ]; then
		logger -t "AliDDNS" "拒绝读取符号链接重启锁：$aliddns_lock_path"
		return 1
	fi
	if [ ! -e "$aliddns_lock_path" ]; then
		return 3
	fi
	if [ ! -f "$aliddns_lock_path" ]; then
		logger -t "AliDDNS" "拒绝读取非普通文件重启锁：$aliddns_lock_path"
		return 1
	fi
	aliddns_lock_file_info=$(stat -c '%u %h %s %a' "$aliddns_lock_path") || return 1
	set -- $aliddns_lock_file_info
	if [ "$#" -ne 4 ] || [ "$1" != "$aliddns_lock_uid" ] || [ "$2" != 1 ] ||
	   [ "$3" -gt 3 ]; then
		logger -t "AliDDNS" "拒绝读取所有者、链接数或大小不安全的重启锁：$aliddns_lock_path"
		return 1
	fi
	aliddns_lock_file_mode=$((0$4))
	if [ $((aliddns_lock_file_mode & 0022)) -ne 0 ]; then
		logger -t "AliDDNS" "拒绝读取可被其他用户写入的重启锁：$aliddns_lock_path"
		return 1
	fi
	aliddns_lock_value=$(cat "$aliddns_lock_path") || return $?
	case "$aliddns_lock_value" in
		0|[1-9]|1[0-9]) ;;
		*)
			logger -t "AliDDNS" "拒绝读取内容无效的重启锁：$aliddns_lock_path"
			return 1
			;;
	esac
	aliddns_restart_lock_value="$aliddns_lock_value"
	return 0
}

aliddns_restart () {

relock="${ALIDDNS_RELOCK_PATH:-/var/lock/aliddns_restart.lock}"
if [ "$1" = "o" ] ; then
	aliddns_nvram_write_checked aliddns_renum 0 || return $?
	aliddns_restart_lock_remove "$relock" || return $?
	return 0
fi
if [ "$1" = "x" ] ; then
	if aliddns_restart_lock_read "$relock"; then
		logger -t "【aliddns】" "多次尝试启动失败，等待【$aliddns_restart_lock_value分钟】后自动尝试重新启动"
		exit 0
	else
		aliddns_lock_read_status=$?
		case "$aliddns_lock_read_status" in
			3) ;;
			*)
				logger -t "AliDDNS" "重启锁读取失败，取消自动重启 (status=$aliddns_lock_read_status)"
				return "$aliddns_lock_read_status"
				;;
		esac
	fi
	aliddns_renum=${aliddns_renum:-"0"}
	aliddns_renum=$(aliddns_retry_count_normalize "$aliddns_renum")
	case "$aliddns_renum" in
		0) aliddns_renum=1 ;;
		1) aliddns_renum=2 ;;
		*) aliddns_renum=3 ;;
	esac
	aliddns_nvram_write_checked aliddns_renum "$aliddns_renum" || return $?
	if [ "$aliddns_renum" -gt "2" ] ; then
		I=19
		aliddns_restart_lock_write "$relock" "$I" || return $?
		logger -t "【aliddns】" "多次尝试启动失败，等待【$I分钟】后自动尝试重新启动"
		while [ $I -gt 0 ]; do
			I=$(($I - 1))
			aliddns_restart_lock_write "$relock" "$I" || return $?
			if sleep 60; then
				:
			else
				aliddns_cooldown_sleep_status=$?
				logger -t "AliDDNS" "重启冷却等待sleep失败(status=$aliddns_cooldown_sleep_status)，保留重试锁并拒绝提前重启"
				return "$aliddns_cooldown_sleep_status"
			fi
			if aliddns_restart_cancel_requested; then
				exit 0
			fi
			[ $I -lt 0 ] && break
		done
		aliddns_nvram_write_checked aliddns_renum 0 || return $?
	fi
	aliddns_restart_lock_remove "$relock" || return $?
fi
aliddns_nvram_write_checked aliddns_status 0 || return $?
"$scriptfilepath" start 9>&- &
exit 0
}

aliddns_restart_lock_write() {
	[ "$#" -eq 2 ] || return 2
	aliddns_lock_path="$1"
	aliddns_lock_value="$2"
	[ -n "$aliddns_lock_path" ] || return 1

	case "$aliddns_lock_path" in
		*/*)
			aliddns_lock_dir="${aliddns_lock_path%/*}"
			aliddns_lock_base="${aliddns_lock_path##*/}"
			[ -n "$aliddns_lock_dir" ] || aliddns_lock_dir=/
			;;
		*)
			aliddns_lock_dir=.
			aliddns_lock_base=$aliddns_lock_path
			;;
	esac
	case "$aliddns_lock_base" in
		''|.|..) return 1 ;;
	esac

	# A sticky directory permits another user to create a missing pathname
	# between our checks and a shell redirection. Keep that directory supported,
	# but never open the live lock path for writing: publish a private same-fs
	# stage with rename so a raced symlink/hardlink entry is replaced, not followed.
	if [ -L "$aliddns_lock_dir" ] || [ ! -d "$aliddns_lock_dir" ]; then
		logger -t "AliDDNS" "重启锁目录不是普通目录：$aliddns_lock_dir"
		return 1
	fi
	aliddns_lock_uid=$(id -u) || return 1
	aliddns_lock_dir_info=$(stat -c '%u %a' "$aliddns_lock_dir") || return 1
	set -- $aliddns_lock_dir_info
	if [ "$#" -ne 2 ] || [ "$1" != "$aliddns_lock_uid" ]; then
		logger -t "AliDDNS" "重启锁目录所有者不安全：$aliddns_lock_dir"
		return 1
	fi
	aliddns_lock_dir_mode=$((0$2))
	if [ $((aliddns_lock_dir_mode & 0022)) -ne 0 ] &&
	   [ $((aliddns_lock_dir_mode & 01000)) -eq 0 ]; then
		logger -t "AliDDNS" "重启锁目录可被其他用户写入且没有sticky保护：$aliddns_lock_dir"
		return 1
	fi

	# Reject unsafe pre-existing entries before staging. The final rename is
	# still the security boundary: it cannot follow a link planted after checks.
	if [ -L "$aliddns_lock_path" ]; then
		logger -t "AliDDNS" "拒绝写入符号链接重启锁：$aliddns_lock_path"
		return 1
	fi
	if [ -e "$aliddns_lock_path" ]; then
		if [ ! -f "$aliddns_lock_path" ]; then
			logger -t "AliDDNS" "拒绝写入非普通文件重启锁：$aliddns_lock_path"
			return 1
		fi
		aliddns_lock_file_info=$(stat -c '%u %h' "$aliddns_lock_path") || return 1
		set -- $aliddns_lock_file_info
		if [ "$#" -ne 2 ] || [ "$1" != "$aliddns_lock_uid" ] || [ "$2" != 1 ]; then
			logger -t "AliDDNS" "重启锁所有者或链接数不安全：$aliddns_lock_path"
			return 1
		fi
	fi

	aliddns_lock_stage_attempt=0
	aliddns_lock_stage_dir=
	while [ "$aliddns_lock_stage_attempt" -lt 16 ]; do
		aliddns_lock_stage_candidate="$aliddns_lock_dir/.${aliddns_lock_base}.stage.$$.$aliddns_lock_stage_attempt"
		if (umask 077; mkdir "$aliddns_lock_stage_candidate") 2>/dev/null; then
			aliddns_lock_stage_dir=$aliddns_lock_stage_candidate
			break
		fi
		aliddns_lock_stage_attempt=$((aliddns_lock_stage_attempt + 1))
	done
	if [ -z "$aliddns_lock_stage_dir" ]; then
		logger -t "AliDDNS" "无法分配私有重启锁暂存目录：$aliddns_lock_path"
		return 1
	fi

	aliddns_lock_stage_file="$aliddns_lock_stage_dir/value"
	(umask 077; printf '%s\n' "$aliddns_lock_value" > "$aliddns_lock_stage_file")
	aliddns_lock_status=$?
	if [ "$aliddns_lock_status" -ne 0 ]; then
		rm -f "$aliddns_lock_stage_file" 2>/dev/null || :
		rmdir "$aliddns_lock_stage_dir" 2>/dev/null || :
		logger -t "AliDDNS" "重启锁暂存写入失败：$aliddns_lock_path (status=$aliddns_lock_status)"
		return "$aliddns_lock_status"
	fi
	if [ -L "$aliddns_lock_stage_file" ] || [ ! -f "$aliddns_lock_stage_file" ]; then
		rm -f "$aliddns_lock_stage_file" 2>/dev/null || :
		rmdir "$aliddns_lock_stage_dir" 2>/dev/null || :
		logger -t "AliDDNS" "重启锁暂存文件不是普通文件：$aliddns_lock_path"
		return 1
	fi
	aliddns_lock_stage_info=$(stat -c '%u %h %s %a' "$aliddns_lock_stage_file")
	aliddns_lock_status=$?
	if [ "$aliddns_lock_status" -ne 0 ]; then
		rm -f "$aliddns_lock_stage_file" 2>/dev/null || :
		rmdir "$aliddns_lock_stage_dir" 2>/dev/null || :
		return "$aliddns_lock_status"
	fi
	set -- $aliddns_lock_stage_info
	if [ "$#" -ne 4 ] || [ "$1" != "$aliddns_lock_uid" ] || [ "$2" != 1 ] || [ "$3" -gt 3 ]; then
		rm -f "$aliddns_lock_stage_file" 2>/dev/null || :
		rmdir "$aliddns_lock_stage_dir" 2>/dev/null || :
		logger -t "AliDDNS" "重启锁暂存文件元数据不安全：$aliddns_lock_path"
		return 1
	fi
	aliddns_lock_stage_mode=$((0$4))
	if [ $((aliddns_lock_stage_mode & 0077)) -ne 0 ]; then
		rm -f "$aliddns_lock_stage_file" 2>/dev/null || :
		rmdir "$aliddns_lock_stage_dir" 2>/dev/null || :
		logger -t "AliDDNS" "重启锁暂存文件权限不安全：$aliddns_lock_path"
		return 1
	fi

	# -T is essential: a raced destination symlink is replaced as one entry.
	mv -fT -- "$aliddns_lock_stage_file" "$aliddns_lock_path"
	aliddns_lock_status=$?
	if [ "$aliddns_lock_status" -ne 0 ]; then
		rm -f "$aliddns_lock_stage_file" 2>/dev/null || :
		rmdir "$aliddns_lock_stage_dir" 2>/dev/null || :
		logger -t "AliDDNS" "重启锁原子发布失败：$aliddns_lock_path (status=$aliddns_lock_status)"
		return "$aliddns_lock_status"
	fi
	rmdir "$aliddns_lock_stage_dir"
	aliddns_lock_status=$?
	if [ "$aliddns_lock_status" -ne 0 ]; then
		logger -t "AliDDNS" "重启锁暂存目录清理失败：$aliddns_lock_stage_dir (status=$aliddns_lock_status)"
		return "$aliddns_lock_status"
	fi
	return 0
}

aliddns_restart_lock_remove() {
	[ "$#" -eq 1 ] || return 2
	if [ -e "$1" ] || [ -L "$1" ]; then
		if [ ! -f "$1" ] && [ ! -L "$1" ]; then
			logger -t "AliDDNS" "拒绝移除非普通文件重启锁：$1"
			return 1
		fi
		rm -f "$1"
		aliddns_lock_status=$?
		if [ "$aliddns_lock_status" -ne 0 ]; then
			logger -t "AliDDNS" "重启锁移除失败：$1 (status=$aliddns_lock_status)"
			return "$aliddns_lock_status"
		fi
	fi
	return 0
}

aliddns_restart_cancel_requested() {
	aliddns_nvram_read_checked aliddns_renum || return $?
	[ "$aliddns_nvram_value" = "0" ]
}

aliddns_config_fingerprint () {
  [ "$#" -eq 1 ] || return 2
  [ -f "$1" ] && [ ! -L "$1" ] || return 1

  # Hash the script separately, then include its digest as a delimited field.
  # Shell variables cannot contain NUL, so NUL separators make adjacent NVRAM
  # values unambiguous (unlike the former plain string concatenation).
  aliddns_config_script_sum=$(md5sum "$1") || return 1
  set -- $aliddns_config_script_sum
  [ "$#" -ge 1 ] || return 1
  case "$1" in
    ''|*[!0123456789abcdefABCDEF]*) return 1 ;;
  esac
  aliddns_config_script_digest=$1

  aliddns_config_fingerprint_value=$(
    printf '%s\0' \
      "$aliddns_enable" "$aliddns_interval" "$aliddns_ak" "$aliddns_sk" \
      "$aliddns_domain" "$aliddns_name" "$aliddns_domain2" "$aliddns_name2" \
      "$aliddns_domain6" "$aliddns_name6" "$aliddns_ttl" \
      "$aliddns_config_script_digest" | md5sum | awk 'NR == 1 { print $1 }'
  ) || return 1
  case "$aliddns_config_fingerprint_value" in
    ''|*[!0123456789abcdefABCDEF]*) return 1 ;;
  esac
  printf '%s\n' "$aliddns_config_fingerprint_value"
}

aliddns_get_status () {

aliddns_nvram_read_checked aliddns_status || return $?
A_restart=$aliddns_nvram_value
B_restart=$(aliddns_config_fingerprint /etc/storage/ddns_script.sh) || return 1
if [ "$A_restart" != "$B_restart" ] ; then
	needed_restart=1
else
	needed_restart=0
fi
}

# Commit the new configuration fingerprint only after the previous keeper was
# closed successfully. A failed close must leave the old fingerprint so the
# next lifecycle check retries the same reconfiguration.
aliddns_persist_config_fingerprint() {
	[ "$needed_restart" = "1" ] || return 0
	[ -n "$B_restart" ] || return 1
	aliddns_nvram_write_checked aliddns_status "$B_restart" || return $?
	return 0
}

# Launch the keeper as a detached child and require its exact /proc argv
# identity before reporting that the service has started.
aliddns_start_keeper() {
	ALIDDNS_STARTED_KEEPER_PID=""
	[ -n "$scriptfilepath" ] || return 1
	aliddns_session_helper="$ALIDDNS_SESSION_HELPER"
	[ -n "$aliddns_session_helper" ] || aliddns_session_helper=/usr/bin/aliddns-session
	[ -x "$aliddns_session_helper" ] || {
		logger -t "AliDDNS" "独立 keeper session launcher is unavailable: $aliddns_session_helper"
		return 127
	}
	"$aliddns_session_helper" "$scriptfilepath" keep 9>&- &
	aliddns_start_pid=$!
	aliddns_start_wait=5
	aliddns_start_attempt=0
	aliddns_start_wait_status=0
	aliddns_proc_root="$ALIDDNS_PROC_ROOT"
	[ -n "$aliddns_proc_root" ] || aliddns_proc_root=/proc
	while [ "$aliddns_start_attempt" -lt "$aliddns_start_wait" ]; do
		if aliddns_keeper_pid_matches "$aliddns_start_pid" "$aliddns_proc_root" &&
		   aliddns_keeper_group_isolated "$aliddns_start_pid" "$aliddns_proc_root"; then
			ALIDDNS_STARTED_KEEPER_PID="$aliddns_start_pid"
			return 0
		fi
		if ! kill -0 "$aliddns_start_pid" 2>/dev/null; then
			break
		fi
		if sleep 1; then
			aliddns_start_attempt=$((aliddns_start_attempt + 1))
		else
			aliddns_start_wait_status=$?
			logger -t "AliDDNS" "keeper 启动身份轮询sleep失败(status=$aliddns_start_wait_status)，停止轮询并进入有界清理"
			break
		fi
	done

	if aliddns_keeper_pid_matches "$aliddns_start_pid" "$aliddns_proc_root" &&
	   aliddns_keeper_group_isolated "$aliddns_start_pid" "$aliddns_proc_root"; then
		ALIDDNS_STARTED_KEEPER_PID="$aliddns_start_pid"
		return 0
	fi

	# A saved numeric $! is not signal authority: the helper can exit and
	# its PID can be reused before cleanup. Signal only while procfs still
	# proves the exact keeper argv/UID/generation and its private session.
	aliddns_start_grace_status=0
	if aliddns_keeper_group_isolated "$aliddns_start_pid" "$aliddns_proc_root" &&
	   aliddns_keeper_pid_matches "$aliddns_start_pid" "$aliddns_proc_root"; then
		kill -TERM "-$aliddns_start_pid" 2>/dev/null || :
		aliddns_start_grace=0
		aliddns_start_grace_status=0
		while [ "$aliddns_start_grace" -lt 1 ]; do
			if ! kill -0 "-$aliddns_start_pid" 2>/dev/null; then
				break
			fi
			if sleep 1; then
				aliddns_start_grace=$((aliddns_start_grace + 1))
			else
				aliddns_start_grace_status=$?
				logger -t "AliDDNS" "keeper 启动失败后的TERM宽限等待sleep失败(status=$aliddns_start_grace_status)，拒绝提前发送KILL"
				break
			fi
		done
		# Revalidate session and exact process identity immediately before escalation.
		# A missing grace interval is never permission to send KILL early.
		if [ "$aliddns_start_grace_status" -eq 0 ] &&
		   [ "$aliddns_start_grace" -ge 1 ] &&
		   aliddns_keeper_group_isolated "$aliddns_start_pid" "$aliddns_proc_root" &&
		   aliddns_keeper_pid_matches "$aliddns_start_pid" "$aliddns_proc_root"; then
			kill -KILL "-$aliddns_start_pid" 2>/dev/null || :
		elif [ "$aliddns_start_grace_status" -ne 0 ] &&
		     kill -0 "-$aliddns_start_pid" 2>/dev/null; then
			logger -t "AliDDNS" "keeper 启动清理尚未等待完整TERM宽限期，保留进程并拒绝冒险升级信号"
			return "$aliddns_start_grace_status"
		fi
	else
		logger -t "AliDDNS" "keeper 启动清理无法确认 PID 身份或隔离 session，拒绝发送信号 (pid=$aliddns_start_pid)"
	fi
	aliddns_start_exit_status=0
	wait "$aliddns_start_pid" 2>/dev/null || aliddns_start_exit_status=$?
	logger -t "AliDDNS" "keeper 启动后未能确认精确 session/argv identity (pid=$aliddns_start_pid, status=$aliddns_start_exit_status)"
	[ "$aliddns_start_wait_status" -eq 0 ] || return "$aliddns_start_wait_status"
	[ "$aliddns_start_grace_status" -eq 0 ] || return "$aliddns_start_grace_status"
	return 1
}
aliddns_check () {

  aliddns_get_status || return $?
if [ "$aliddns_enable" != "1" ] && [ "$needed_restart" = "1" ] ; then
	aliddns_find_keeper_pids || return $?
	[ -z "$ALIDDNS_KEEPER_PIDS" ] || logger -t "【aliddns动态域名】" "停止 aliddns"
	aliddns_close || return $?
	aliddns_persist_config_fingerprint || return $?
	return 0
fi
if [ "$aliddns_enable" = "1" ] ; then
	if [ "$needed_restart" = "1" ] ; then
		aliddns_close || return $?
		aliddns_persist_config_fingerprint || return $?
		if aliddns_start_keeper; then
			exit 0
		else
			aliddns_start_status=$?
			return "$aliddns_start_status"
		fi
	else
		aliddns_find_keeper_pids || return $?
		if [ -z "$ALIDDNS_KEEPER_PIDS" ] || [ ! -s "`which curl`" ]; then
			aliddns_restart x
		fi
	fi
fi
}

aliddns_keep () {
aliddns_start
logger -t "【AliDDNS动态域名】" "守护进程启动"
while true; do
sleep "$aliddns_interval"
[ ! -s "`which curl`" ] && aliddns_restart x
#nvramshow=`nvram showall | grep '=' | grep aliddns | awk '{print gensub(/'"'"'/,"'"'"'\"'"'"'\"'"'"'","g",$0);}'| awk '{print gensub(/=/,"='\''",1,$0)"'\'';";}'` && eval $nvramshow
if aliddns_nvram_read_checked aliddns_enable; then
	aliddns_runtime_enable=$aliddns_nvram_value
else
	aliddns_runtime_read_status=$?
	logger -t "AliDDNS" "无法读取服务开关，保留当前 keeper 并稍后重试 (status=$aliddns_runtime_read_status)"
	continue
fi
case "$aliddns_runtime_enable" in
	0)
		aliddns_close && exit 0
		;;
	1)
		aliddns_start
		;;
	*)
		logger -t "AliDDNS" "invalid runtime aliddns_enable selector; preserving the current keeper"
		continue
		;;
esac
done
}

# Read /proc/PID/stat field 22 as a PID-generation marker. Return 1 for a
# vanished PID and 2 when a live process cannot be classified safely.
aliddns_keeper_read_start_time() {
	aliddns_stat_pid="$1"
	aliddns_stat_root="$2"
	[ -n "$aliddns_stat_root" ] || aliddns_stat_root="${ALIDDNS_PROC_ROOT:-/proc}"
	case "$aliddns_stat_pid" in
		''|0|1|0*|*[!0-9]*) return 2 ;;
	esac
	aliddns_stat_dir="$aliddns_stat_root/$aliddns_stat_pid"
	[ -d "$aliddns_stat_dir" ] || return 1
	[ -r "$aliddns_stat_dir/stat" ] && [ -f "$aliddns_stat_dir/stat" ] || return 2
	aliddns_start_time="$(awk -v expected_pid="$aliddns_stat_pid" '
		NR != 1 { invalid = 1 }
		NR == 1 {
			prefix = expected_pid " ("
			if (index($0, prefix) != 1)
				invalid = 1
			sub(/^.*\) /, "")
			if (NF < 20 || $1 !~ /^[RSDZTtXxKWPI]$/ ||
			    $20 !~ /^[0-9]+$/ || $20 !~ /[1-9]/ ||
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
	' "$aliddns_stat_dir/stat" 2>/dev/null)" || {
		[ -d "$aliddns_stat_dir" ] || return 1
		return 2
	}
	case "$aliddns_start_time" in ''|*[!0-9]*) return 2 ;; esac
	printf '%s\n' "$aliddns_start_time"
}

# A malformed command-line sample is a non-match only if it still belongs
# to the same PID generation and UID. A PID can be reused while procfs bytes
# are sampled; in that case callers must keep the inventory UNKNOWN.
aliddns_keeper_nonmatch_status() {
	[ "$#" -eq 4 ] || return 2
	aliddns_nonmatch_pid="$1"
	aliddns_nonmatch_root="$2"
	aliddns_nonmatch_uid="$3"
	aliddns_nonmatch_start_time="$4"
	aliddns_nonmatch_dir="$aliddns_nonmatch_root/$aliddns_nonmatch_pid"

	[ -d "$aliddns_nonmatch_dir" ] || return 1
	if aliddns_nonmatch_final_uid="$(stat -c %u "$aliddns_nonmatch_dir" 2>/dev/null)"; then
		:
	else
		[ -d "$aliddns_nonmatch_dir" ] && return 2
		return 1
	fi
	case "$aliddns_nonmatch_final_uid" in ''|*[!0-9]*) return 2 ;; esac
	[ "$aliddns_nonmatch_final_uid" = "$aliddns_nonmatch_uid" ] || return 2

	if aliddns_nonmatch_final_start_time="$(aliddns_keeper_read_start_time "$aliddns_nonmatch_pid" "$aliddns_nonmatch_root")"; then
		:
	else
		aliddns_nonmatch_read_status=$?
		[ "$aliddns_nonmatch_read_status" -eq 1 ] && return 1
		return 2
	fi
	[ "$aliddns_nonmatch_final_start_time" = "$aliddns_nonmatch_start_time" ] || return 2
	return 1
}

# Match only the exact script-path argument followed by the "keep" action.
# /proc cmdline is NUL-delimited; converting it to lines avoids grep-pattern
# matches against unrelated commands that merely contain the script name.
aliddns_keeper_pid_matches() {
	aliddns_pid="$1"
	aliddns_proc_root="${2:-${ALIDDNS_PROC_ROOT:-/proc}}"
	ALIDDNS_KEEPER_MATCHED_START_TIME=""
	case "$aliddns_pid" in
		''|*[!0-9]*|0|1) return 1 ;;
	esac
	[ "$aliddns_pid" != "$$" ] || return 1
	[ -n "$scriptfilepath" ] || return 1

	# Only the service's effective runtime UID may own a keeper. An exact
	# argv string is not authentication: another user can execute this script
	# with the same arguments and must never become a privileged stop target.
	aliddns_expected_uid="$(id -u 2>/dev/null)" || return 2
	case "$aliddns_expected_uid" in ''|*[!0-9]*) return 2 ;; esac

	# Bind owner and argv observations to one process generation. Check the
	# owner twice so UID changes/reuse during cmdline sampling remain UNKNOWN.
	aliddns_start_time_before="$(aliddns_keeper_read_start_time "$aliddns_pid" "$aliddns_proc_root")" || return $?
	if [ -n "${3:-}" ]; then
		case "$3" in ''|*[!0-9]*) return 2 ;; esac
		[ "$aliddns_start_time_before" = "$3" ] || return 2
	fi
	if aliddns_actual_uid="$(stat -c %u "$aliddns_proc_root/$aliddns_pid" 2>/dev/null)"; then
		:
	else
		[ -d "$aliddns_proc_root/$aliddns_pid" ] && return 2
		return 1
	fi
	case "$aliddns_actual_uid" in ''|*[!0-9]*) return 2 ;; esac

	# A different owner is a confirmed non-match only when both its UID and
	# process-generation observations remain stable across the check.
	if [ "$aliddns_actual_uid" != "$aliddns_expected_uid" ]; then
		if aliddns_final_uid="$(stat -c %u "$aliddns_proc_root/$aliddns_pid" 2>/dev/null)"; then
			:
		else
			[ -d "$aliddns_proc_root/$aliddns_pid" ] && return 2
			return 1
		fi
		case "$aliddns_final_uid" in ''|*[!0-9]*) return 2 ;; esac
		[ "$aliddns_final_uid" = "$aliddns_actual_uid" ] || return 2
		aliddns_start_time_after="$(aliddns_keeper_read_start_time "$aliddns_pid" "$aliddns_proc_root")" || return $?
		[ "$aliddns_start_time_after" = "$aliddns_start_time_before" ] || return 2
		return 1
	fi

	# Distinguish a confirmed non-match/process-exit from a live PID whose
	# command-line metadata could not be read. Callers must fail closed on 2.
	if [ ! -r "$aliddns_proc_root/$aliddns_pid/cmdline" ]; then
		if [ -d "$aliddns_proc_root/$aliddns_pid" ]; then
			return 2
		fi
		return 1
	fi
	# Newlines inside an argv element would become indistinguishable from
	# the NUL argv separators below, so reject such command lines as non-matches.
	aliddns_process_line_count="$(wc -l < "$aliddns_proc_root/$aliddns_pid/cmdline")" || {
		if [ -d "$aliddns_proc_root/$aliddns_pid" ]; then
			return 2
		fi
		return 1
	}
	aliddns_process_line_count="$(printf '%s' "$aliddns_process_line_count" | tr -d '[:space:]')" || {
		if [ -d "$aliddns_proc_root/$aliddns_pid" ]; then
			return 2
		fi
		return 1
	}
	case "$aliddns_process_line_count" in
		0) ;;
		''|*[!0-9]*)
			if [ -d "$aliddns_proc_root/$aliddns_pid" ]; then
				return 2
			fi
			return 1
			;;
		*) aliddns_keeper_nonmatch_status "$aliddns_pid" "$aliddns_proc_root" "$aliddns_actual_uid" "$aliddns_start_time_before"; return $? ;;
	esac
	# Command substitution strips trailing LF bytes. Map NUL separators to
	# SOH instead, and reject literal SOH in argv so the encoding stays unique.
	aliddns_process_separator_bytes="$(LC_ALL=C tr -cd '\001' < "$aliddns_proc_root/$aliddns_pid/cmdline" 2>/dev/null)" || {
		if [ -d "$aliddns_proc_root/$aliddns_pid" ]; then
			return 2
		fi
		return 1
	}
	[ -z "$aliddns_process_separator_bytes" ] || {
		aliddns_keeper_nonmatch_status "$aliddns_pid" "$aliddns_proc_root" "$aliddns_actual_uid" "$aliddns_start_time_before"
		return $?
	}
	aliddns_process_separator="$(printf '\001')"
	aliddns_process_args="$(LC_ALL=C tr '\000' '\001' < "$aliddns_proc_root/$aliddns_pid/cmdline" 2>/dev/null)" || {
		if [ -d "$aliddns_proc_root/$aliddns_pid" ]; then
			return 2
		fi
		return 1
	}
	# Empty cmdline is normal for kernel threads and is a definite non-match.
	[ -n "$aliddns_process_args" ] || {
		aliddns_keeper_nonmatch_status "$aliddns_pid" "$aliddns_proc_root" "$aliddns_actual_uid" "$aliddns_start_time_before"
		return $?
	}
	# A non-empty procfs cmdline read must retain its final NUL terminator.
	case "$aliddns_process_args" in
		*"$aliddns_process_separator") ;;
		*)
			if [ -d "$aliddns_proc_root/$aliddns_pid" ]; then
				return 2
			fi
			aliddns_keeper_nonmatch_status "$aliddns_pid" "$aliddns_proc_root" "$aliddns_actual_uid" "$aliddns_start_time_before"
			return $?
			;;
	esac
	if aliddns_final_uid="$(stat -c %u "$aliddns_proc_root/$aliddns_pid" 2>/dev/null)"; then
		:
	else
		[ -d "$aliddns_proc_root/$aliddns_pid" ] && return 2
		return 1
	fi
	case "$aliddns_final_uid" in ''|*[!0-9]*) return 2 ;; esac
	[ "$aliddns_final_uid" = "$aliddns_actual_uid" ] || return 2
	[ "$aliddns_final_uid" = "$aliddns_expected_uid" ] || return 2
	aliddns_start_time_after="$(aliddns_keeper_read_start_time "$aliddns_pid" "$aliddns_proc_root")" || return $?
	[ "$aliddns_start_time_after" = "$aliddns_start_time_before" ] || return 2
	# The non-whitespace separator survives command substitution, so a
	# trailing empty argv remains visible and cannot impersonate final "keep".
	case "$aliddns_process_args" in
		*"$aliddns_process_separator$scriptfilepath${aliddns_process_separator}keep$aliddns_process_separator")
			ALIDDNS_KEEPER_MATCHED_START_TIME=$aliddns_start_time_before
			return 0
			;;
	esac
	return 1
}
# Keep the discovered PID set stable for this stop attempt. A missing /proc
# view is an error, not proof that the service is stopped.

aliddns_keeper_group_isolated() {
	[ "$#" -eq 2 ] || return 2
	aliddns_group_pid="$1"
	aliddns_group_root="$2"
	case "$aliddns_group_pid" in
		''|0|1|0*|*[!0-9]*) return 2 ;;
	esac
	aliddns_group_start_before="$(aliddns_keeper_read_start_time "$aliddns_group_pid" "$aliddns_group_root")" || return $?
	aliddns_group_info="$(awk -v expected_pid="$aliddns_group_pid" '
		NR != 1 { invalid = 1 }
		NR == 1 {
			prefix = expected_pid " ("
			if (index($0, prefix) != 1)
				invalid = 1
			sub(/^.*\) /, "")
			if (NF < 20 || $1 !~ /^[RSDZTtXxKWPI]$/ ||
			    $1 == "Z" || $1 == "X" || $1 == "x" ||
			    $3 !~ /^[0-9]+$/ || $4 !~ /^[0-9]+$/ ||
			    $20 !~ /^[0-9]+$/)
				invalid = 1
			else
				printf "%s %s %s\n", $3, $4, $20
		}
		END {
			if (invalid || NR != 1)
				exit 1
		}
	' "$aliddns_group_root/$aliddns_group_pid/stat" 2>/dev/null)" || {
		[ -d "$aliddns_group_root/$aliddns_group_pid" ] || return 1
		return 2
	}
	aliddns_group_start_after="$(aliddns_keeper_read_start_time "$aliddns_group_pid" "$aliddns_group_root")" || return $?
	[ "$aliddns_group_start_after" = "$aliddns_group_start_before" ] || return 2
	set -- $aliddns_group_info
	[ "$#" -eq 3 ] || return 2
	if [ "$1" = "$aliddns_group_pid" ] &&
	   [ "$2" = "$aliddns_group_pid" ] &&
	   [ "$3" = "$aliddns_group_start_before" ]; then
		ALIDDNS_KEEPER_GROUP_START_TIME=$aliddns_group_start_before
		return 0
	fi
	return 1
}



# Capture PID:start_time identities for members of the keeper's private
# process group. These anchors prevent a recycled numeric PGID from authorizing
# a later TERM/KILL against an unrelated process group.
aliddns_keeper_group_members_snapshot() {
	[ "$#" -eq 2 ] || return 2
	aliddns_snapshot_pgid="$1"
	aliddns_snapshot_root="$2"
	ALIDDNS_KEEPER_GROUP_MEMBER_IDS=""
	case "$aliddns_snapshot_pgid" in
		''|0|1|0*|*[!0-9]*) return 2 ;;
	esac
	case "$ALIDDNS_KEEPER_GROUP_START_TIME" in
		''|*[!0-9]*) return 2 ;;
	esac
	[ -d "$aliddns_snapshot_root" ] &&
		[ -r "$aliddns_snapshot_root" ] &&
		[ -x "$aliddns_snapshot_root" ] || return 2

	aliddns_snapshot_members="$(awk -v target_pgid="$aliddns_snapshot_pgid" '
		FNR == 1 {
			pid = FILENAME
			sub(/\/stat$/, "", pid)
			sub(/^.*\//, "", pid)
			if (pid !~ /^[1-9][0-9]*$/ || index($0, pid " (") != 1)
				next
			sub(/^.*\) /, "")
			if (NF < 20 || $1 !~ /^[RSDZTtXxKWPI]$/ ||
			    $3 !~ /^[0-9]+$/ || $4 !~ /^[0-9]+$/ ||
			    $20 !~ /^[0-9]+$/)
				next
			if ($3 == target_pgid && $4 == target_pgid)
				printf "%s.%s,", pid, $20
		}
	' "$aliddns_snapshot_root"/[0-9]*/stat 2>/dev/null)" || :
	aliddns_snapshot_members="$(printf '%s\n' "$aliddns_snapshot_members" | sed 's/,$//')"
	case ",$aliddns_snapshot_members," in
		*",$aliddns_snapshot_pgid.$ALIDDNS_KEEPER_GROUP_START_TIME,"*) ;;
		*) return 2 ;;
	esac
	ALIDDNS_KEEPER_GROUP_MEMBER_IDS=$aliddns_snapshot_members
	return 0
}

# Return success only while at least one process from the original group
# snapshot still has the same PID generation, PGID and session ID.
aliddns_keeper_group_has_original_member() {
	[ "$#" -eq 3 ] || return 2
	aliddns_member_pgid="$1"
	aliddns_member_root="$2"
	aliddns_member_tokens="$3"
	case "$aliddns_member_pgid" in
		''|0|1|0*|*[!0-9]*) return 2 ;;
	esac
	[ -n "$aliddns_member_tokens" ] || return 2

	aliddns_member_old_ifs=$IFS
	IFS=,
	set -- $aliddns_member_tokens
	IFS=$aliddns_member_old_ifs
	for aliddns_member_token in "$@"; do
		case "$aliddns_member_token" in
			*.*)
				aliddns_member_pid="$(printf '%s\n' "$aliddns_member_token" | cut -d. -f1)"
				aliddns_member_start="$(printf '%s\n' "$aliddns_member_token" | cut -d. -f2)"
				;;
			*) return 2 ;;
		esac
		case "$aliddns_member_pid" in ''|0|1|0*|*[!0-9]*) return 2 ;; esac
		case "$aliddns_member_start" in ''|*[!0-9]*) return 2 ;; esac
		aliddns_member_dir="$aliddns_member_root/$aliddns_member_pid"
		[ -r "$aliddns_member_dir/stat" ] && [ -f "$aliddns_member_dir/stat" ] || {
			[ -d "$aliddns_member_dir" ] && return 2
			continue
		}
		if aliddns_member_info="$(awk -v expected_pid="$aliddns_member_pid" '
			NR != 1 { invalid = 1 }
			NR == 1 {
				prefix = expected_pid " ("
				if (index($0, prefix) != 1)
					invalid = 1
				sub(/^.*\) /, "")
				if (NF < 20 || $1 !~ /^[RSDZTtXxKWPI]$/ ||
				    $3 !~ /^[0-9]+$/ || $4 !~ /^[0-9]+$/ ||
				    $20 !~ /^[0-9]+$/)
					invalid = 1
				else
					printf "%s %s %s\n", $3, $4, $20
			}
			END {
				if (invalid || NR != 1)
					exit 1
			}
		' "$aliddns_member_dir/stat" 2>/dev/null)"; then
			:
		else
			[ -d "$aliddns_member_dir" ] && return 2
			continue
		fi
		set -- $aliddns_member_info
		[ "$#" -eq 3 ] || return 2
		if [ "$1" = "$aliddns_member_pgid" ] &&
		   [ "$2" = "$aliddns_member_pgid" ] &&
		   [ "$3" = "$aliddns_member_start" ]; then
			return 0
		fi
	done
	return 1
}

aliddns_keeper_stop_refresh_pending() {
	ALIDDNS_KEEPER_STOP_PENDING_GROUPS=""
	ALIDDNS_KEEPER_STOP_PENDING_PIDS=""
	for aliddns_group_identity in $ALIDDNS_KEEPER_STOP_GROUP_IDENTITIES; do
		case "$aliddns_group_identity" in
			*:*)
				aliddns_pgid="$(printf '%s
' "$aliddns_group_identity" | cut -d: -f1)"
				aliddns_group_members="$(printf '%s
' "$aliddns_group_identity" | cut -d: -f2-)"
				;;
			*) return 2 ;;
		esac
		if aliddns_keeper_group_has_original_member "$aliddns_pgid" "$ALIDDNS_KEEPER_STOP_PROC_ROOT" "$aliddns_group_members"; then
			if kill -0 "-$aliddns_pgid" 2>/dev/null; then
				if [ -n "$ALIDDNS_KEEPER_STOP_PENDING_GROUPS" ]; then
					ALIDDNS_KEEPER_STOP_PENDING_GROUPS="$ALIDDNS_KEEPER_STOP_PENDING_GROUPS $aliddns_group_identity"
				else
					ALIDDNS_KEEPER_STOP_PENDING_GROUPS="$aliddns_group_identity"
				fi
			else
				logger -t "AliDDNS" "original keeper group member is present but PGID $aliddns_pgid cannot be verified by kill -0"
				return 2
			fi
		else
			aliddns_member_status=$?
			if [ "$aliddns_member_status" -eq 1 ]; then
				if kill -0 "-$aliddns_pgid" 2>/dev/null; then
					logger -t "AliDDNS" "PGID $aliddns_pgid still exists but no original keeper member can anchor it; refusing to signal a recycled process group"
					return 2
				fi
			else
				logger -t "AliDDNS" "cannot revalidate original keeper process-group members for PGID $aliddns_pgid"
				return "$aliddns_member_status"
			fi
		fi
	done
	if [ -n "$ALIDDNS_KEEPER_STOP_LEGACY_PIDS" ]; then
		aliddns_keeper_collect_matches "$ALIDDNS_KEEPER_STOP_LEGACY_PIDS" "$ALIDDNS_KEEPER_STOP_PROC_ROOT" || return 1
		ALIDDNS_KEEPER_STOP_PENDING_PIDS="$ALIDDNS_KEEPER_MATCHING_PIDS"
	fi
	return 0
}

aliddns_keeper_stop_signal_pending() {
	[ "$#" -eq 1 ] || return 2
	aliddns_signal="$1"
	case "$aliddns_signal" in
		TERM|KILL) ;;
		*) return 2 ;;
	esac
	for aliddns_group_identity in $ALIDDNS_KEEPER_STOP_PENDING_GROUPS; do
		case "$aliddns_group_identity" in
			*:*)
				aliddns_pgid="$(printf '%s
' "$aliddns_group_identity" | cut -d: -f1)"
				aliddns_group_members="$(printf '%s
' "$aliddns_group_identity" | cut -d: -f2-)"
				;;
			*) return 2 ;;
		esac
		if aliddns_keeper_group_has_original_member "$aliddns_pgid" "$ALIDDNS_KEEPER_STOP_PROC_ROOT" "$aliddns_group_members"; then
			if kill -0 "-$aliddns_pgid" 2>/dev/null; then
				if ! kill -"$aliddns_signal" "-$aliddns_pgid" 2>/dev/null &&
				   aliddns_keeper_group_has_original_member "$aliddns_pgid" "$ALIDDNS_KEEPER_STOP_PROC_ROOT" "$aliddns_group_members"; then
					logger -t "AliDDNS" "无法向 keeper session/process group $aliddns_pgid 发送 $aliddns_signal"
					return 1
				fi
			else
				logger -t "AliDDNS" "original keeper group members remain but PGID $aliddns_pgid cannot be signalled safely"
				return 1
			fi
		else
			aliddns_member_status=$?
			if [ "$aliddns_member_status" -eq 1 ] &&
			   ! kill -0 "-$aliddns_pgid" 2>/dev/null; then
				continue
			fi
			logger -t "AliDDNS" "refusing $aliddns_signal for unverified keeper PGID $aliddns_pgid"
			return 2
		fi
	done
	for aliddns_pid in $ALIDDNS_KEEPER_STOP_PENDING_PIDS; do
		if aliddns_keeper_pid_matches "$aliddns_pid" "$ALIDDNS_KEEPER_STOP_PROC_ROOT"; then
			if ! kill -"$aliddns_signal" "$aliddns_pid" 2>/dev/null; then
				if aliddns_keeper_pid_matches "$aliddns_pid" "$ALIDDNS_KEEPER_STOP_PROC_ROOT"; then
					logger -t "AliDDNS" "无法向 legacy keeper PID $aliddns_pid 发送 $aliddns_signal"
					return 1
				else
					aliddns_match_status=$?
					[ "$aliddns_match_status" -le 1 ] || return 1
				fi
			fi
		else
			aliddns_match_status=$?
			[ "$aliddns_match_status" -le 1 ] || return 1
		fi
	done
	return 0
}

aliddns_keeper_collect_matches() {
	aliddns_pid_list="$1"
	aliddns_proc_root="${2:-${ALIDDNS_PROC_ROOT:-/proc}}"
	ALIDDNS_KEEPER_MATCHING_PIDS=""

	for aliddns_pid in $aliddns_pid_list; do
		if aliddns_keeper_pid_matches "$aliddns_pid" "$aliddns_proc_root"; then
			if [ -n "$ALIDDNS_KEEPER_MATCHING_PIDS" ]; then
				ALIDDNS_KEEPER_MATCHING_PIDS="$ALIDDNS_KEEPER_MATCHING_PIDS $aliddns_pid"
			else
				ALIDDNS_KEEPER_MATCHING_PIDS="$aliddns_pid"
			fi
		else
			aliddns_match_status=$?
			if [ "$aliddns_match_status" -gt 1 ]; then
				ALIDDNS_KEEPER_MATCHING_PIDS=""
				return "$aliddns_match_status"
			fi
		fi
	done
	return 0
}

aliddns_find_keeper_pids() {
	ALIDDNS_KEEPER_PIDS=""
	ALIDDNS_KEEPER_CANDIDATE_IDS=""
	aliddns_proc_root="${ALIDDNS_PROC_ROOT:-/proc}"
	if [ ! -d "$aliddns_proc_root" ] || [ ! -r "$aliddns_proc_root/self/cmdline" ]; then
		logger -t "AliDDNS" "无法读取 /proc，拒绝确认 keeper 已停止"
		return 1
	fi

	for aliddns_cmdline_file in "$aliddns_proc_root"/[0-9]*/cmdline; do
		aliddns_pid="${aliddns_cmdline_file%/cmdline}"
		aliddns_pid="${aliddns_pid##*/}"
		if [ ! -r "$aliddns_cmdline_file" ]; then
			# A vanished PID is a normal procfs race; a still-present PID with
			# unreadable metadata makes the inventory incomplete.
			if [ -d "$aliddns_proc_root/$aliddns_pid" ]; then
				ALIDDNS_KEEPER_PIDS=""
				logger -t "AliDDNS" "无法读取 PID $aliddns_pid 的 /proc cmdline，拒绝确认 keeper 已停止"
				return 1
			fi
			continue
		fi
		if aliddns_keeper_pid_matches "$aliddns_pid" "$aliddns_proc_root"; then
			case "$ALIDDNS_KEEPER_MATCHED_START_TIME" in
				''|*[!0-9]*)
					ALIDDNS_KEEPER_PIDS=""
					ALIDDNS_KEEPER_CANDIDATE_IDS=""
					return 1
					;;
			esac
			ALIDDNS_KEEPER_CANDIDATE_IDS="${ALIDDNS_KEEPER_CANDIDATE_IDS}${ALIDDNS_KEEPER_CANDIDATE_IDS:+ }$aliddns_pid:$ALIDDNS_KEEPER_MATCHED_START_TIME"
		else
			aliddns_match_status=$?
			if [ "$aliddns_match_status" -gt 1 ]; then
				ALIDDNS_KEEPER_PIDS=""
				logger -t "AliDDNS" "无法读取 PID $aliddns_pid 的 /proc cmdline，拒绝确认 keeper 已停止"
				return 1
			fi
		fi
	done

	aliddns_scan_candidate_ids=$ALIDDNS_KEEPER_CANDIDATE_IDS
	aliddns_scan_verified_pids=""
	ALIDDNS_KEEPER_PIDS=""
	for aliddns_scan_identity in $aliddns_scan_candidate_ids; do
		case "$aliddns_scan_identity" in
			*:*)
				aliddns_scan_pid=${aliddns_scan_identity%%:*}
				aliddns_scan_start_time=${aliddns_scan_identity#*:}
				;;
			*) ALIDDNS_KEEPER_PIDS=""; return 1 ;;
		esac
		case "$aliddns_scan_pid" in ''|*[!0-9]*) ALIDDNS_KEEPER_PIDS=""; return 1 ;; esac
		case "$aliddns_scan_start_time" in ''|*[!0-9]*) ALIDDNS_KEEPER_PIDS=""; return 1 ;; esac

		if aliddns_keeper_pid_matches "$aliddns_scan_pid" "$aliddns_proc_root" "$aliddns_scan_start_time"; then
			aliddns_scan_verified_pids="${aliddns_scan_verified_pids}${aliddns_scan_verified_pids:+ }$aliddns_scan_pid"
		else
			aliddns_scan_match_status=$?
			if [ -d "$aliddns_proc_root/$aliddns_scan_pid" ]; then
				ALIDDNS_KEEPER_PIDS=""
				logger -t "AliDDNS" "keeper PID $aliddns_scan_pid changed identity during the full /proc scan; refusing an incomplete snapshot (status=$aliddns_scan_match_status)"
				return 1
			fi
		fi
	done
	ALIDDNS_KEEPER_PIDS=$aliddns_scan_verified_pids
	return 0
}
# TERM gets five seconds. Only processes that still have the exact keeper
# argv are escalated to KILL; two more seconds confirm disappearance. A
# failed postcondition prevents restart from starting a second keeper.
aliddns_stop_keeper() {
	aliddns_proc_root="$ALIDDNS_PROC_ROOT"
	[ -n "$aliddns_proc_root" ] || aliddns_proc_root=/proc
	aliddns_find_keeper_pids || return 1
	aliddns_stop_pids="$ALIDDNS_KEEPER_PIDS"
	[ -n "$aliddns_stop_pids" ] || return 0

	# Isolated keepers are stopped as a complete process group so an in-flight
	# curl/nslookup child cannot outlive the service stop. Legacy keepers from
	# before this launcher existed retain the exact PID-only compatibility path.
	aliddns_keeper_collect_matches "$aliddns_stop_pids" "$aliddns_proc_root" || {
		logger -t "AliDDNS" "keeper identity became unreadable before TERM; refusing stop"
		return 1
	}
	aliddns_stop_pids="$ALIDDNS_KEEPER_MATCHING_PIDS"
	[ -n "$aliddns_stop_pids" ] || return 0
	ALIDDNS_KEEPER_STOP_PROC_ROOT="$aliddns_proc_root"
	ALIDDNS_KEEPER_STOP_GROUP_IDENTITIES=""
	ALIDDNS_KEEPER_STOP_LEGACY_PIDS=""
	for aliddns_pid in $aliddns_stop_pids; do
		if aliddns_keeper_pid_matches "$aliddns_pid" "$aliddns_proc_root"; then
			if aliddns_keeper_group_isolated "$aliddns_pid" "$aliddns_proc_root"; then
				aliddns_keeper_group_members_snapshot "$aliddns_pid" "$aliddns_proc_root" || {
					logger -t "AliDDNS" "无法固定 keeper process-group PID generations，拒绝停止"
					return 1
				}
				aliddns_group_identity="$aliddns_pid:$ALIDDNS_KEEPER_GROUP_MEMBER_IDS"
				if [ -n "$ALIDDNS_KEEPER_STOP_GROUP_IDENTITIES" ]; then
					ALIDDNS_KEEPER_STOP_GROUP_IDENTITIES="$ALIDDNS_KEEPER_STOP_GROUP_IDENTITIES $aliddns_group_identity"
				else
					ALIDDNS_KEEPER_STOP_GROUP_IDENTITIES="$aliddns_group_identity"
				fi
			else
				aliddns_group_status=$?
				if [ "$aliddns_group_status" -eq 1 ]; then
					if [ -n "$ALIDDNS_KEEPER_STOP_LEGACY_PIDS" ]; then
						ALIDDNS_KEEPER_STOP_LEGACY_PIDS="$ALIDDNS_KEEPER_STOP_LEGACY_PIDS $aliddns_pid"
					else
						ALIDDNS_KEEPER_STOP_LEGACY_PIDS="$aliddns_pid"
					fi
				else
					logger -t "AliDDNS" "无法确认 keeper PID $aliddns_pid 的进程组身份，拒绝停止"
					return 1
				fi
			fi
		else
			aliddns_match_status=$?
			if [ "$aliddns_match_status" -gt 1 ]; then
				logger -t "AliDDNS" "keeper PID $aliddns_pid 的身份变为未知，拒绝继续停止"
				return 1
			fi
		fi
	done

	aliddns_keeper_stop_refresh_pending || {
		logger -t "AliDDNS" "无法刷新 keeper worker/process-group inventory before TERM"
		return 1
	}
	[ -n "$ALIDDNS_KEEPER_STOP_PENDING_GROUPS$ALIDDNS_KEEPER_STOP_PENDING_PIDS" ] || return 0
	aliddns_keeper_stop_signal_pending TERM || return 1

	aliddns_attempt=0
	while [ "$aliddns_attempt" -lt 5 ]; do
		aliddns_keeper_stop_refresh_pending || {
			logger -t "AliDDNS" "keeper/worker 身份在 TERM 等待期间变为未知"
			return 1
		}
		[ -z "$ALIDDNS_KEEPER_STOP_PENDING_GROUPS$ALIDDNS_KEEPER_STOP_PENDING_PIDS" ] && return 0
		# An interrupted wait does not prove the full TERM grace elapsed.
		sleep 1 || {
			aliddns_wait_status=$?
			logger -t "AliDDNS" "graceful keeper stop wait failed (status=$aliddns_wait_status); refusing early KILL"
			return "$aliddns_wait_status"
		}
		aliddns_attempt=$((aliddns_attempt + 1))
	done

	aliddns_keeper_stop_refresh_pending || {
		logger -t "AliDDNS" "keeper/worker identity in TERM window became unknown"
		return 1
	}
	[ -z "$ALIDDNS_KEEPER_STOP_PENDING_GROUPS$ALIDDNS_KEEPER_STOP_PENDING_PIDS" ] && return 0
	aliddns_keeper_stop_signal_pending KILL || return 1

	aliddns_attempt=0
	while [ "$aliddns_attempt" -lt 2 ]; do
		aliddns_keeper_stop_refresh_pending || {
			logger -t "AliDDNS" "keeper/worker identity in KILL wait became unknown"
			return 1
		}
		[ -z "$ALIDDNS_KEEPER_STOP_PENDING_GROUPS$ALIDDNS_KEEPER_STOP_PENDING_PIDS" ] && return 0
		# Do not report a complete stop when the post-KILL wait was interrupted.
		sleep 1 || {
			aliddns_wait_status=$?
			logger -t "AliDDNS" "post-KILL keeper wait failed (status=$aliddns_wait_status); stop remains incomplete"
			return "$aliddns_wait_status"
		}
		aliddns_attempt=$((aliddns_attempt + 1))
	done

	aliddns_keeper_stop_refresh_pending || {
		logger -t "AliDDNS" "keeper/worker identity in KILL window became unknown"
		return 1
	}
	if [ -n "$ALIDDNS_KEEPER_STOP_PENDING_GROUPS$ALIDDNS_KEEPER_STOP_PENDING_PIDS" ]; then
		logger -t "AliDDNS" "keeper session workers did not exit within bounded wait; groups:$ALIDDNS_KEEPER_STOP_PENDING_GROUPS pids:$ALIDDNS_KEEPER_STOP_PENDING_PIDS"
		return 1
	fi
	return 0
}
aliddns_close () {

	aliddns_stop_keeper

}

aliddns_start () {
IPv6=0
if [ "$aliddns_domain"x != "x" ] && [ "$aliddns_name"x != "x" ] ; then
	sleep 1
	timestamp=`date -u "+%Y-%m-%dT%H%%3A%M%%3A%SZ"`
	aliddns_record_id=""
	domain="$aliddns_domain"
	name="$aliddns_name"
	arDdnsCheck "$aliddns_domain" "$aliddns_name"
fi
if [ "$aliddns_domain2"x != "x" ] && [ "$aliddns_name2"x != "x" ] ; then
	sleep 1
	timestamp=`date -u "+%Y-%m-%dT%H%%3A%M%%3A%SZ"`
	aliddns_record_id=""
	domain="$aliddns_domain2"
	name="$aliddns_name2"
	arDdnsCheck "$aliddns_domain2" "$aliddns_name2"
fi
if [ "$aliddns_domain6"x != "x" ] && [ "$aliddns_name6"x != "x" ] ; then
	IPv6=1
	sleep 1
	timestamp=`date -u "+%Y-%m-%dT%H%%3A%M%%3A%SZ"`
	aliddns_record_id=""
	domain="$aliddns_domain6"
	name="$aliddns_name6"
	arDdnsCheck "$aliddns_domain6" "$aliddns_name6"
fi

}

urlencode() {
	# POSIX read -r preserves bytes without optional shell extensions.
	# Process lines in the C locale and encode each consumed LF explicitly.
	LC_ALL=C
	export LC_ALL
	while :; do
		value=
		if IFS= read -r value; then
			have_newline=1
		else
			have_newline=0
		fi
		while [ -n "$value" ]; do
			c=${value%"${value#?}"}
			value=${value#?}
			case "$c" in
				[a-zA-Z0-9._~-]) printf '%s' "$c" ;;
				*) printf '%%%02X' "'$c" ;;
			esac
		done
		[ "$have_newline" -eq 0 ] && break
		printf '%%0A'
	done
}

enc() {
	printf '%s' "$1" | urlencode
}

ALIDDNS_CA_BUNDLE="/etc/ssl/certs/ca-certificates.crt"

# Match the trust-store publisher's owner, link-count and write-permission checks.
aliddns_ca_bundle_is_trusted() {
	aliddns_ca_uid=$(id -u) || return 1
	aliddns_ca_certs_dir=${ALIDDNS_CA_BUNDLE%/*}
	aliddns_ca_ssl_dir=${aliddns_ca_certs_dir%/*}
	if [ "$aliddns_ca_certs_dir" = "$ALIDDNS_CA_BUNDLE" ] ||
	   [ -z "$aliddns_ca_ssl_dir" ] ||
	   [ -L "$aliddns_ca_ssl_dir" ] || [ ! -d "$aliddns_ca_ssl_dir" ] ||
	   [ -L "$aliddns_ca_certs_dir" ] || [ ! -d "$aliddns_ca_certs_dir" ]; then
		return 1
	fi

	for aliddns_ca_checked_dir in "$aliddns_ca_ssl_dir" "$aliddns_ca_certs_dir"; do
		aliddns_ca_dir_info=$(stat -c '%u %a' "$aliddns_ca_checked_dir") || return 1
		set -- $aliddns_ca_dir_info
		if [ "$#" -ne 2 ] || [ "$1" != "$aliddns_ca_uid" ]; then
			return 1
		fi
		aliddns_ca_dir_mode=$((0$2))
		if [ $((aliddns_ca_dir_mode & 0022)) -ne 0 ]; then
			return 1
		fi
	done

	if [ -L "$ALIDDNS_CA_BUNDLE" ] ||
	   [ ! -f "$ALIDDNS_CA_BUNDLE" ] ||
	   [ ! -s "$ALIDDNS_CA_BUNDLE" ] ||
	   [ ! -r "$ALIDDNS_CA_BUNDLE" ]; then
		return 1
	fi
	aliddns_ca_bundle_info=$(stat -c '%u %a %h' "$ALIDDNS_CA_BUNDLE") || return 1
	set -- $aliddns_ca_bundle_info
	if [ "$#" -ne 3 ] || [ "$1" != "$aliddns_ca_uid" ] || [ "$3" != 1 ]; then
		return 1
	fi
	aliddns_ca_bundle_mode=$((0$2))
	if [ $((aliddns_ca_bundle_mode & 0022)) -ne 0 ]; then
		return 1
	fi
	return 0
}

aliddns_hmac_sha1() {
	/usr/bin/aliddns-hmac-sha1
}

send_request() {
	access_key_id_encoded=$(enc "$aliddns_ak") || return $?
	args="AccessKeyId=$access_key_id_encoded&Action=$1&Format=json&$2&Version=2015-01-09"
	signing_input="GET&%2F&$(enc "$args")"
	hash=$(printf '%s\000%s' "$aliddns_sk&" "$signing_input" | aliddns_hmac_sha1) || {
		logger -t "【AliDDNS动态域名】" "HMAC-SHA1 签名失败"
		return 1
	}

	# The signed query contains credentials. Require a readable trust bundle,
	# verified HTTPS, a bounded transfer and a 2xx response. Do not follow
	# redirects: the request must stay on the official AliDNS endpoint.
	if ! aliddns_ca_bundle_is_trusted; then
		logger -t "【AliDDNS动态域名】" "CA 信任库路径或文件元数据不可信：$ALIDDNS_CA_BUNDLE"
		return 1
	fi

	request_url="https://alidns.aliyuncs.com/?$args&Signature=$(enc "$hash")"
	# curl's process argv must not contain AccessKeyId or the signed URL.
	# Reject config delimiters/control bytes rather than allowing a value to
	# inject additional curl config directives through stdin.
	carriage_return=$(printf '\r')
	tab=$(printf '\t')
	case "$request_url" in
		*'"'*|*'\'*|*'
'*|*"$carriage_return"*|*"$tab"*)
			logger -t "【AliDDNS动态域名】" "AliDNS 请求参数包含非法控制字符"
			return 1
			;;
	esac

	if response=$(curl --fail --silent --show-error \
		--connect-timeout 5 --max-time 20 --proto '=https' \
		--cacert "$ALIDDNS_CA_BUNDLE" --write-out '\n%{http_code}' \
		--config - <<EOF
url = "$request_url"
EOF
	); then
		:
	else
		return $?
	fi

	http_status=$(printf '%s\n' "$response" | tail -n 1)
	case "$http_status" in
		2[0-9][0-9]) ;;
		*)
			logger -t "【AliDDNS动态域名】" "AliDNS HTTPS 请求返回 HTTP $http_status"
			return 22
			;;
	esac

	printf '%s\n' "$response" | sed '$d'
}

aliddns_response_ok() {
	[ -n "$1" ] || return 1
	case "$1" in
		\{*) ;;
		*) return 1 ;;
	esac
	printf '%s\n' "$1" | grep -q '"RequestId"[[:space:]]*:'
	[ $? -eq 0 ] || return 1
	if printf '%s\n' "$1" | grep -q '"Code"[[:space:]]*:'; then
		return 1
	fi
	return 0
}

aliddns_update_failed() {
	if aliddns_nvram_write_checked aliddns_last_act "$(date '+%Y-%m-%d %H:%M:%S')   更新失败"; then
		aliddns_update_status=1
	else
		aliddns_update_status=$?
		logger -t "AliDDNS" "更新失败状态未能保存 (status=$aliddns_update_status)"
	fi
	logger -t "【AliDDNS动态域名】" "更新失败"
	return "$aliddns_update_status"
}

aliddns_ipv4_valid() {
	case "$1" in
		""|*[!0-9.]*)
			return 1
			;;
	esac
	printf '%s\n' "$1" | awk -F. '
		NR != 1 { exit 1 }
		{
			if (NF != 4)
				exit 1
			for (i = 1; i <= 4; i++) {
				if ($i !~ /^(0|[1-9][0-9]?[0-9]?)$/ || ($i + 0) > 255)
					exit 1
			}
			valid = 1
		}
		END {
			if (NR != 1 || !valid)
				exit 1
		}
	'
}

aliddns_ipv6_valid() {
	case "$1" in
		""|*[!0-9A-Fa-f:]*)
			return 1
			;;
	esac
	printf '%s\n' "$1" | awk '
		function valid_part(part, groups, count, i) {
			if (part == "")
				return 0
			count = split(part, groups, ":")
			for (i = 1; i <= count; i++) {
				if (length(groups[i]) < 1 || length(groups[i]) > 4 ||
				    groups[i] !~ /^[[:xdigit:]]+$/)
					return 0
			}
			return count
		}
		{
			if (NR != 1 || $0 !~ /^[[:xdigit:]:]+$/ || index($0, ":::"))
				exit 1
			compression = index($0, "::")
			count = 0
			if (compression) {
				left = substr($0, 1, compression - 1)
				right = substr($0, compression + 2)
				if (index(right, "::"))
					exit 1
				if (left != "") {
					n = valid_part(left, left_groups)
					if (!n)
						exit 1
					count += n
				}
				if (right != "") {
					n = valid_part(right, right_groups)
					if (!n)
						exit 1
					count += n
				}
				if (count >= 8)
					exit 1
			} else {
				count = valid_part($0, all_groups)
				if (count != 8)
					exit 1
			}
			valid = 1
		}
		END {
			if (NR != 1 || !valid)
				exit 1
		}
	'
}

aliddns_ipv6_public_valid() {
	aliddns_ipv6_valid "$1" || return 1
	printf '%s\n' "$1" | awk '
		function hexvalue(s, i, digit, value) {
			value = 0
			for (i = 1; i <= length(s); i++) {
				digit = index("0123456789abcdef", substr(s, i, 1)) - 1
				if (digit < 0)
					return -1
				value = value * 16 + digit
			}
			return value
		}
		function parse_part(part, target, offset, i, n, parts, value) {
			if (part == "")
				return 0
			n = split(part, parts, ":")
			for (i = 1; i <= n; i++) {
				if (length(parts[i]) < 1 || length(parts[i]) > 4 ||
				    parts[i] !~ /^[[:xdigit:]]+$/)
					return -1
				value = hexvalue(parts[i])
				if (value < 0)
					return -1
				target[offset + i] = value
			}
			return n
		}
		{
			address = tolower($0)
			if (NR != 1 || address !~ /^[[:xdigit:]:]+$/ || index(address, ":::"))
				exit 1
			compression = index(address, "::")
			if (compression) {
				left = substr(address, 1, compression - 1)
				right = substr(address, compression + 2)
				if (index(right, "::"))
					exit 1
				left_count = parse_part(left, groups, 0)
				right_count = parse_part(right, right_groups, 0)
				if (left_count < 0 || right_count < 0 ||
				    left_count + right_count >= 8)
					exit 1
				zero_count = 8 - left_count - right_count
				for (i = 1; i <= zero_count; i++)
					groups[left_count + i] = 0
				for (i = 1; i <= right_count; i++)
					groups[left_count + zero_count + i] = right_groups[i]
			} else {
				group_count = parse_part(address, groups, 0)
				if (group_count != 8)
					exit 1
			}
			first = groups[1]
			second = groups[2]
			third = groups[3]
			# Special-purpose exceptions inside the broad 2000::/3 allocation:
			# 2001::/23 is reserved unless a more-specific globally reachable
			# assignment exists; retain those exact IANA exceptions only.
			# IANA reserves the GUA tail from 2d00:: through 3fff::; 2c00::/12
			# is the preceding allocated RIR block and remains eligible.
			# 2002::/16 (6to4) is not a direct, universally reachable endpoint.
			# 2001:db8::/32 is documentation and is filtered below.
			if (first < 8192 || first >= 11520)
				exit 1
			if (first == 8194)
				exit 1
			if (first == 8193 && second <= 511) {
				allowed = 0
				if (second == 1 && third == 0 &&
				    groups[4] == 0 && groups[5] == 0 &&
				    groups[6] == 0 && groups[7] == 0 &&
				    (groups[8] == 1 || groups[8] == 2 || groups[8] == 3))
					allowed = 1
				if (second == 3)
					allowed = 1
				if (second == 4 && third == 274)
					allowed = 1
				if (second >= 32 && second <= 63)
					allowed = 1
				if (!allowed)
					exit 1
			}
			if (first == 8193 && second == 3512)
				exit 1
			valid = 1
		}
		END {
			if (NR != 1 || !valid)
				exit 1
		}
	'
}

get_recordid() {
	tr -d '\r\n' |
		grep -Eo '"RecordId"[[:space:]]*:[[:space:]]*"[0-9]+"' |
		awk -F '"' 'NR == 1 { print $4; exit }'
}

get_recordIP() {
	tr -d '\r\n' |
		sed -e 's/"TTL"[[:space:]]*:/\n"TTL":/g' |
		grep -E '"Type"[[:space:]]*:[[:space:]]*"'$domain_type'"' |
		grep -Eo '"Value"[[:space:]]*:[[:space:]]*"[^"]*"' |
		awk -F '"' 'NR == 1 { print $4; exit }'
}

/* RecordId is API-supplied; enforce a decimal-only request boundary. */
aliddns_record_id_is_numeric() {
	case "$1" in
		''|*[!0-9]*) return 1 ;;
	esac
	return 0
}

query_recordInfo() {
	aliddns_record_id_is_numeric "$1" || return 1
	send_request "DescribeDomainRecordInfo" "RecordId=$1&SignatureMethod=HMAC-SHA1&SignatureNonce=$timestamp&SignatureVersion=1.0&Timestamp=$timestamp"
}

query_recordid() {
	subdomain_encoded=$(enc "$name.$domain") || return $?
	send_request "DescribeSubDomainRecords" "SignatureMethod=HMAC-SHA1&SignatureNonce=$timestamp&SignatureVersion=1.0&SubDomain=$subdomain_encoded&Timestamp=$timestamp&Type=$domain_type"
}

update_record() {
	aliddns_record_id_is_numeric "$1" || return 1
	rr_encoded=$(enc "$name") || return $?
	ttl_encoded=$(enc "$aliddns_ttl") || return $?
	hostIP_tmp=$(enc "$hostIP") || return $?
	send_request "UpdateDomainRecord" "RR=$rr_encoded&RecordId=$1&SignatureMethod=HMAC-SHA1&SignatureNonce=$timestamp&SignatureVersion=1.0&TTL=$ttl_encoded&Timestamp=$timestamp&Type=$domain_type&Value=$hostIP_tmp"
}

add_record() {
	domain_encoded=$(enc "$domain") || return $?
	rr_encoded=$(enc "$name") || return $?
	ttl_encoded=$(enc "$aliddns_ttl") || return $?
	hostIP_tmp=$(enc "$hostIP") || return $?
	send_request "AddDomainRecord&DomainName=$domain_encoded" "RR=$rr_encoded&SignatureMethod=HMAC-SHA1&SignatureNonce=$timestamp&SignatureVersion=1.0&TTL=$ttl_encoded&Timestamp=$timestamp&Type=$domain_type&Value=$hostIP_tmp"
}

arDdnsInfo() {
# Request builders encode the raw record name and domain per query parameter.

	if [ "$IPv6" = "1" ]; then
		domain_type="AAAA"
	else
		domain_type="A"
	fi
	timestamp=$(date -u "+%Y-%m-%dT%H%%3A%M%%3A%SZ")

	response=$(query_recordid) || {
		logger -t "【AliDDNS动态域名】" "查询记录失败，检查 HTTPS、CA 证书和网络"
		return 1
	}
	if ! aliddns_response_ok "$response"; then
		logger -t "【AliDDNS动态域名】" "AliDNS 返回无效或错误的查询响应"
		return 1
	fi
	aliddns_record_id=$(printf '%s\n' "$response" | get_recordid)
	if [ -z "$aliddns_record_id" ]; then
		# A successful, valid empty result is distinct from a failed query.
		return 2
	fi

	sleep 1
	timestamp=$(date -u "+%Y-%m-%dT%H%%3A%M%%3A%SZ")
	response=$(query_recordInfo "$aliddns_record_id") || {
		logger -t "【AliDDNS动态域名】" "查询记录详情失败"
		return 1
	}
	if ! aliddns_response_ok "$response"; then
		logger -t "【AliDDNS动态域名】" "AliDNS 返回无效或错误的记录详情"
		return 1
	fi
	recordIP=$(printf '%s\n' "$response" | get_recordIP)
	if [ "$IPv6" = "1" ]; then
		aliddns_ipv6_valid "$recordIP" || return 1
	else
		aliddns_ipv4_valid "$recordIP" || return 1
	fi
	printf '%s\n' "$recordIP"
	return 0
}

# Resolve DNS answers with private per-call state and a bounded child lifecycle.
# Atomic mkdir allocation avoids $$ collisions without depending on the target
# BusyBox build's optional mktemp applet.
aliddns_nslookup() {
	(
		lookup_family="$1"
		lookup_name="$2"
		[ -n "$lookup_name" ] || exit 1

		lookup_old_umask=$(umask)
		umask 077
		# POSIX shells retain the parent $ value in subshells; seed each call from a unique helper PID.
		lookup_owner_pid=$(sh -c 'printf "%s\n" "$$"') || exit 1
		lookup_dir=""
		lookup_index=0
		while [ "$lookup_index" -lt 100 ]; do
			lookup_candidate_dir="/tmp/arNslookup.${lookup_owner_pid}.${lookup_index}"
			if mkdir "$lookup_candidate_dir" 2>/dev/null; then
				lookup_dir="$lookup_candidate_dir"
				break
			fi
			lookup_index=$((lookup_index + 1))
		done
		umask "$lookup_old_umask"
		[ -n "$lookup_dir" ] || exit 1

		trap 'rm -rf "$lookup_dir"' 0

		lookup_file="$lookup_dir/output"
		nslookup "$lookup_name" > "$lookup_file" 2>&1 &
		lookup_pid=$!
		trap 'trap "" HUP INT TERM; kill "$lookup_pid" 2>/dev/null || :; sleep 1; if kill -0 "$lookup_pid" 2>/dev/null; then kill -9 "$lookup_pid" 2>/dev/null || :; fi; wait "$lookup_pid" 2>/dev/null || :; exit 1' HUP INT TERM
		lookup_remaining=5
		lookup_timed_out=0
		while [ "$lookup_remaining" -gt 0 ]; do
			if ! kill -0 "$lookup_pid" 2>/dev/null; then
				break
			fi
			sleep 1
			lookup_remaining=$((lookup_remaining - 1))
		done

		if kill -0 "$lookup_pid" 2>/dev/null; then
			lookup_timed_out=1
			kill "$lookup_pid" 2>/dev/null || :
			lookup_grace=1
			while [ "$lookup_grace" -gt 0 ]; do
				if ! kill -0 "$lookup_pid" 2>/dev/null; then
					break
				fi
				sleep 1
				lookup_grace=$((lookup_grace - 1))
			done
			if kill -0 "$lookup_pid" 2>/dev/null; then
				kill -9 "$lookup_pid" 2>/dev/null || :
			fi
		fi

		lookup_status=0
		wait "$lookup_pid" 2>/dev/null || lookup_status=$?
		trap - HUP INT TERM
		lookup_pid=""
		if [ "$lookup_timed_out" -ne 0 ] || [ "$lookup_status" -ne 0 ]; then
			exit 1
		fi

		case "$lookup_family" in
			4|6) ;;
			*) exit 1 ;;
		esac
		tail -n +3 "$lookup_file" | awk '$1 == "Address" && NF >= 3 { print $3 }' > "$lookup_dir/candidates"
		lookup_result=""
		while IFS= read -r lookup_candidate; do
			if [ "$lookup_family" = "4" ]; then
				aliddns_ipv4_valid "$lookup_candidate" || continue
			else
				aliddns_ipv6_valid "$lookup_candidate" || continue
			fi
			lookup_result="$lookup_candidate"
			break
		done < "$lookup_dir/candidates"

		[ -n "$lookup_result" ] || exit 1
		printf '%s\n' "$lookup_result"
	)
}

# 查询域名地址
# 参数: 待查询域名
arNslookup() {
	aliddns_nslookup 4 "$1"
}

arNslookup6() {
	aliddns_nslookup 6 "$1"
}

# 更新记录信息
# 参数: 主域名 子域名
arDdnsUpdate() {
# Request builders encode the raw record name and domain per query parameter.
	if [ "$IPv6" = "1" ]; then
		domain_type="AAAA"
		aliddns_ipv6_valid "$hostIP" || {
			logger -t "【AliDDNS动态域名】" "拒绝更新无效的 IPv6 地址"
			aliddns_update_failed
			return $?
		}
	else
		domain_type="A"
		aliddns_ipv4_valid "$hostIP" || {
			logger -t "【AliDDNS动态域名】" "拒绝更新无效的 IPv4 地址"
			aliddns_update_failed
			return $?
		}
	fi

	I=3
	aliddns_record_id=""
	query_ok=0
	while [ "$I" -gt 0 ]; do
		I=$((I - 1))
		timestamp=$(date -u "+%Y-%m-%dT%H%%3A%M%%3A%SZ")
		response=$(query_recordid)
		request_status=$?
		query_ok=0
		if [ "$request_status" -eq 0 ] && aliddns_response_ok "$response"; then
			query_ok=1
			aliddns_record_id=$(printf '%s\n' "$response" | get_recordid)
			echo "recordID $aliddns_record_id"
			[ -n "$aliddns_record_id" ] && break
		else
			logger -t "【AliDDNS动态域名】" "查询记录失败，拒绝在查询错误时添加新记录"
		fi
		if [ "$I" -gt 0 ]; then
			if sleep 1; then
				:
			else
				aliddns_retry_sleep_status=$?
				logger -t "AliDDNS" "查询重试间隔sleep失败(status=$aliddns_retry_sleep_status)，终止重试以避免连续请求"
				aliddns_update_failed || :
				return "$aliddns_retry_sleep_status"
			fi
		fi
	done

	timestamp=$(date -u "+%Y-%m-%dT%H%%3A%M%%3A%SZ")
	if [ "$query_ok" != "1" ]; then
		aliddns_update_failed
		return $?
	fi

	if [ -z "$aliddns_record_id" ]; then
		response=$(add_record)
		request_status=$?
		if [ "$request_status" -ne 0 ] || ! aliddns_response_ok "$response"; then
			logger -t "【AliDDNS动态域名】" "添加记录请求失败"
			aliddns_update_failed
			return $?
		fi
		aliddns_record_id=$(printf '%s\n' "$response" | get_recordid)
		if [ -z "$aliddns_record_id" ]; then
			logger -t "【AliDDNS动态域名】" "添加记录响应缺少记录ID"
			aliddns_update_failed
			return $?
		fi
		echo "added record $aliddns_record_id"
		logger -t "【AliDDNS动态域名】" "添加的记录  $aliddns_record_id"
	else
		response=$(update_record "$aliddns_record_id")
		request_status=$?
		if [ "$request_status" -ne 0 ] || ! aliddns_response_ok "$response"; then
			logger -t "【AliDDNS动态域名】" "更新记录请求失败"
			aliddns_update_failed
			return $?
		fi
		echo "updated record $aliddns_record_id"
		logger -t "【AliDDNS动态域名】" "更新的记录  $aliddns_record_id"
	fi

	aliddns_nvram_write_checked aliddns_record_id "$aliddns_record_id" || {
		aliddns_persist_status=$?
		logger -t "【AliDDNS动态域名】" "远端 DNS 记录已更新，但记录 ID 未能保存 (status=$aliddns_persist_status)"
		return "$aliddns_persist_status"
	}
	aliddns_nvram_write_checked aliddns_last_act "$(date '+%Y-%m-%d %H:%M:%S')   成功更新：$hostIP" || {
		aliddns_persist_status=$?
		logger -t "【AliDDNS动态域名】" "远端 DNS 记录已更新，但状态未能保存 (status=$aliddns_persist_status)"
		return "$aliddns_persist_status"
	}
	logger -t "【AliDDNS动态域名】" "成功更新： $hostIP"
	return 0
}

# 动态检查更新
# 参数: 主域名 子域名
arDdnsCheck() {
	#local postRS
	#local lastIP
	ddns_script_path="${ALIDDNS_DDNS_SCRIPT_PATH:-/etc/storage/ddns_script.sh}"
	# Clear the previous domain's value before sourcing an operator script.
	arIpAddress=""
	if [ -L "$ddns_script_path" ] || [ ! -f "$ddns_script_path" ]; then
		logger -t "【AliDDNS动态域名】" "地址获取脚本不存在或是符号链接：$ddns_script_path"
		return 1
	fi
	if ! . "$ddns_script_path"; then
		logger -t "【AliDDNS动态域名】" "地址获取脚本执行失败：$ddns_script_path"
		return 1
	fi
	hostIP=$arIpAddress

	if [ "$IPv6" = "1" ]; then
		if ! aliddns_ipv6_valid "$hostIP"; then
			logger -t "【AliDDNS动态域名】" "错误！获取到的 IPv6 地址无效或为空"
			return 1
		fi
	else
		if [ -z "$hostIP" ]; then
			hostIP=$(/usr/bin/aliddns-ipv4.sh) || {
				logger -t "【AliDDNS动态域名】" "错误！HTTPS 公网 IPv4 获取失败，请检查 CA 证书和网络"
				return 1
			}
		fi
		if ! aliddns_ipv4_valid "$hostIP"; then
			logger -t "【AliDDNS动态域名】" "错误！获取到的 IPv4 地址无效"
			return 1
		fi
	fi

	echo "Updating Domain: $2.$1"
	echo "hostIP: $hostIP"
	lastIP=$(arDdnsInfo "$1 $2")
	info_status=$?
	if [ "$info_status" -eq 2 ]; then
		# Valid empty AliDNS result: a new record may be created.
		lastIP=""
	elif [ "$info_status" -ne 0 ]; then
		# API failed; compare with the current DNS answer, but never infer
		# that an unresolved hostname has no record.
		if [ "$IPv6" != "1" ]; then
			lastIP=$(arNslookup "$2.$1") || return 1
			aliddns_ipv4_valid "$lastIP" || return 1
		else
			lastIP=$(arNslookup6 "$2.$1") || return 1
			aliddns_ipv6_valid "$lastIP" || return 1
		fi
	fi
	echo "lastIP: $lastIP"
	if [ "$lastIP" != "$hostIP" ] ; then
		logger -t "【AliDDNS动态域名】" "开始更新 $2.$1 域名 IP 指向"
		logger -t "【AliDDNS动态域名】" "目前 IP: $hostIP"
		logger -t "【AliDDNS动态域名】" "上次 IP: $lastIP"
		sleep 1
		postRS=$(arDdnsUpdate "$1" "$2")
		update_status=$?
		if [ "$update_status" -eq 0 ]; then
			echo "postRS: $postRS"
			logger -t "【AliDDNS动态域名】" "更新动态DNS记录成功！"
			return 0
		fi
		echo "$postRS"
		logger -t "【AliDDNS动态域名】" "更新动态DNS记录失败！请检查您的网络。"
		return 1
	fi
	echo "$lastIP"
	echo "Last IP is the same as current IP!"
	return 1
}




aliddns_lifecycle_lock_path() {
	echo /tmp/.aliddns.lifecycle.lock
}

# The lock inode is stable for this boot. Kernel flock state is released with
# the last descriptor; never unlink a possibly-held lock file.
aliddns_lifecycle_lock_prepare() {
	aliddns_lock_file="$1"
	[ -n "$aliddns_lock_file" ] || return 1

	case "$aliddns_lock_file" in
		*/*) aliddns_lock_dir="${aliddns_lock_file%/*}" ;;
		*) aliddns_lock_dir=. ;;
	esac
	[ -n "$aliddns_lock_dir" ] || aliddns_lock_dir=/
	if [ -L "$aliddns_lock_dir" ] || [ ! -d "$aliddns_lock_dir" ]; then
		logger -t "AliDDNS" "生命周期锁目录不是普通目录"
		return 1
	fi

	aliddns_lock_uid="$(id -u)" || return 1
	aliddns_dir_info="$(stat -c '%u %a' "$aliddns_lock_dir")" || return 1
	set -- $aliddns_dir_info
	if [ "$#" -ne 2 ] || [ "$1" != "$aliddns_lock_uid" ]; then
		logger -t "AliDDNS" "生命周期锁目录所有者不安全"
		return 1
	fi
	aliddns_dir_mode=$((0$2))
	if [ $((aliddns_dir_mode & 0022)) -ne 0 ] &&
	   [ $((aliddns_dir_mode & 01000)) -eq 0 ]; then
		logger -t "AliDDNS" "生命周期锁目录可被其他用户写入且没有sticky保护"
		return 1
	fi

	if [ -L "$aliddns_lock_file" ]; then
		logger -t "AliDDNS" "生命周期锁文件不能是符号链接"
		return 1
	fi
	if [ ! -e "$aliddns_lock_file" ]; then
		(umask 077; set -C; : > "$aliddns_lock_file") 2>/dev/null || :
	fi
	if [ -L "$aliddns_lock_file" ] || [ ! -f "$aliddns_lock_file" ]; then
		logger -t "AliDDNS" "生命周期锁文件不是普通文件"
		return 1
	fi

	aliddns_file_info="$(stat -c '%u %a %h' "$aliddns_lock_file")" || return 1
	set -- $aliddns_file_info
	if [ "$#" -ne 3 ] || [ "$1" != "$aliddns_lock_uid" ] ||
	   [ "$2" != 600 ] || [ "$3" != 1 ]; then
		logger -t "AliDDNS" "生命周期锁文件权限、所有者或链接数不安全"
		return 1
	fi
	return 0
}

# FD 9 is reserved by the short-lived launcher. Bounded waiting prevents
# queued RC notifications from blocking PID 1 indefinitely.
aliddns_lifecycle_lock_execute() {
	aliddns_lock_file="$1"
	aliddns_wait_seconds="$2"
	shift 2
	case "$aliddns_wait_seconds" in
		''|*[!0-9]*) return 1 ;;
	esac
	[ "$#" -gt 0 ] || return 1

	if ( : <&9 ) 2>/dev/null || ( : >&9 ) 2>/dev/null; then
		logger -t "AliDDNS" "生命周期锁FD 9已被占用，拒绝运行"
		return 1
	fi

	aliddns_old_umask="$(umask)"
	umask 077
	if ! exec 9>>"$aliddns_lock_file"; then
		umask "$aliddns_old_umask"
		logger -t "AliDDNS" "无法打开生命周期锁文件"
		return 1
	fi
	umask "$aliddns_old_umask"

	aliddns_lock_attempt=0
	while :; do
		if flock -n 9; then
			break
		else
			aliddns_flock_status=$?
		fi
		case "$aliddns_flock_status" in
			1) ;; # Lock contention; continue the bounded wait.
			127)
				exec 9>&-
				logger -t "AliDDNS" "系统缺少flock，拒绝无锁执行生命周期操作"
				return 127
				;;
			*)
				exec 9>&-
				logger -t "AliDDNS" "执行flock失败(status=$aliddns_flock_status)"
				return "$aliddns_flock_status"
				;;
		esac
		if [ "$aliddns_lock_attempt" -ge "$aliddns_wait_seconds" ]; then
			exec 9>&-
			logger -t "AliDDNS" "等待生命周期锁超时"
			return 1
		fi
		aliddns_lock_attempt=$((aliddns_lock_attempt + 1))
		if sleep 1; then
			:
		else
			aliddns_sleep_status=$?
			exec 9>&-
			logger -t "AliDDNS" "生命周期锁竞争等待中sleep失败(status=$aliddns_sleep_status)，终止等待"
			return "$aliddns_sleep_status"
		fi
	done

	if "$@"; then
		aliddns_action_status=0
	else
		aliddns_action_status=$?
	fi
	exec 9>&-
	return "$aliddns_action_status"
}

aliddns_lifecycle_control_start() {
	# A new keeper must not overlap a process whose stop postcondition failed.
	aliddns_close || return $?
	# Recompute the config digest after closing the prior keeper.
	nvram set aliddns_status=0 || return $?
	aliddns_check
}

aliddns_lifecycle_locked_action() {
	case "$1" in
		status)
			# Only a complete exact keeper inventory can prove absence.
			if ! aliddns_find_keeper_pids; then
				return 4
			fi
			if [ -n "$ALIDDNS_KEEPER_PIDS" ]; then
				return 0
			fi
			return 3
			;;
		start|restart)
			aliddns_lifecycle_control_start
			;;
		stop)
			aliddns_close
			;;
		check)
			aliddns_check
			;;
		*)
			return 2
			;;
	esac
}

aliddns_lifecycle_lock_run() {
	aliddns_action="$1"
	aliddns_wait_seconds="${2:-10}"
	case "$aliddns_action" in
		start|stop|restart|check|status) ;;
		*) return 2 ;;
	esac
	if [ "$aliddns_action" = "status" ]; then
		case "$aliddns_wait_seconds" in
			''|*[!0-9]*) return 4 ;;
		esac
		aliddns_lock_file="$(aliddns_lifecycle_lock_path)" || return 4
		if ! aliddns_lifecycle_lock_prepare "$aliddns_lock_file"; then
			logger -t "AliDDNS" "生命周期锁准备失败，无法确认keeper状态"
			return 4
		fi
		if aliddns_lifecycle_lock_execute "$aliddns_lock_file" "$aliddns_wait_seconds" \
			aliddns_lifecycle_locked_action status; then
			aliddns_status_result=0
		else
			aliddns_status_result=$?
		fi
		case "$aliddns_status_result" in
			0|3|4) return "$aliddns_status_result" ;;
			*) return 4 ;;
		esac
	fi

	case "$aliddns_wait_seconds" in
		''|*[!0-9]*) return 1 ;;
	esac

	aliddns_lock_file="$(aliddns_lifecycle_lock_path)" || return 1
	if ! aliddns_lifecycle_lock_prepare "$aliddns_lock_file"; then
		logger -t "AliDDNS" "生命周期锁准备失败，取消服务操作"
		return 1
	fi
	aliddns_lifecycle_lock_execute "$aliddns_lock_file" "$aliddns_wait_seconds" \
		aliddns_lifecycle_locked_action "$aliddns_action"
}
initconfig () {
	ddns_script_path="${ALIDDNS_DDNS_SCRIPT_PATH:-/etc/storage/ddns_script.sh}"
	ddns_template_path="${ALIDDNS_DDNS_TEMPLATE_PATH:-/etc_ro/ddns_script.sh}"
	(
		# Do not follow a persistent-script symlink, including a dangling one.
		[ ! -L "$ddns_script_path" ] || exit 1
		if [ -s "$ddns_script_path" ]; then
			[ -f "$ddns_script_path" ] || exit 1
			exit 0
		fi
		if [ -e "$ddns_script_path" ] && [ ! -f "$ddns_script_path" ]; then
			exit 1
		fi
		[ -f "$ddns_template_path" ] && [ ! -L "$ddns_template_path" ] || exit 1
		[ -s "$ddns_template_path" ] || exit 1

		case "$ddns_script_path" in
			*/*)
				ddns_parent_dir="${ddns_script_path%/*}"
				[ -n "$ddns_parent_dir" ] || ddns_parent_dir="/"
				;;
			*) ddns_parent_dir="." ;;
		esac
		[ -d "$ddns_parent_dir" ] || exit 1

		# Allocate a private staging directory atomically on the destination
		# filesystem; this does not depend on the optional BusyBox mktemp applet.
		ddns_old_umask=$(umask)
		umask 077
		ddns_stage_dir=""
		ddns_index=0
		while [ "$ddns_index" -lt 100 ]; do
			ddns_candidate_dir="$ddns_parent_dir/.ddns_script.$$.${ddns_index}"
			if mkdir "$ddns_candidate_dir" 2>/dev/null; then
				ddns_stage_dir="$ddns_candidate_dir"
				break
			fi
			ddns_index=$((ddns_index + 1))
		done
		umask "$ddns_old_umask"
		[ -n "$ddns_stage_dir" ] || exit 1
		trap 'rm -rf "$ddns_stage_dir"' 0
		trap 'exit 1' HUP INT TERM

		ddns_stage_file="$ddns_stage_dir/ddns_script.sh"
		if ! cp "$ddns_template_path" "$ddns_stage_file" ||
		   ! chmod 755 "$ddns_stage_file" ||
		   [ ! -s "$ddns_stage_file" ]; then
			exit 1
		fi

		# Recheck so a symlink or nonempty operator override wins over staging.
		[ ! -L "$ddns_script_path" ] || exit 1
		if [ -s "$ddns_script_path" ]; then
			[ -f "$ddns_script_path" ] || exit 1
			exit 0
		fi
		if [ -e "$ddns_script_path" ] && [ ! -f "$ddns_script_path" ]; then
			exit 1
		fi
		mv -f "$ddns_stage_file" "$ddns_script_path"
	)
	ddns_init_status=$?
	if [ "$ddns_init_status" -ne 0 ]; then
		logger -t "【AliDDNS动态域名】" "默认地址获取脚本初始化失败：$ddns_script_path"
	fi
	return "$ddns_init_status"
}

if aliddns_action_requires_config "$ACTION"; then
	initconfig
fi

case $ACTION in
start|stop|restart|check|status)
	aliddns_lifecycle_lock_run "$ACTION"
	;;
keep)
	aliddns_keep
	;;
*)
	aliddns_lifecycle_lock_run check
	;;
esac

