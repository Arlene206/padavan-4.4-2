#!/bin/sh
#/etc/storage/ap_script.sh
# 修复/tmp/apc.lock一直存在，无法启动检查进程
# 避免多次启动检查进程/etc/storage/sh_ezscript.sh
# 每隔15秒检查AP中断/连接(之前是63秒)

# AP中继连接守护功能。【0】 Internet互联网断线后自动搜寻；【1】 当中继信号断开时启动自动搜寻。
# Publish root-generated AP relay configs without following predictable /tmp links.
ap_cleanup_private_config_stage_file()
{
	_ap_cleanup_file=$1
	case "$_ap_cleanup_file" in
		/tmp/.ap-script-config.stage.*/file) ;;
		*) return 1 ;;
	esac
	_ap_cleanup_dir=$(dirname "$_ap_cleanup_file")
	case "$_ap_cleanup_dir" in
		"/tmp/.ap-script-config.stage.$$".[0-9] | "/tmp/.ap-script-config.stage.$$".1[0-5]) ;;
		*) return 1 ;;
	esac
	if [ -L /tmp ] || [ ! -d /tmp ] || [ ! -k /tmp ] || [ -L "$_ap_cleanup_dir" ]; then
		return 1
	fi
	if [ ! -e "$_ap_cleanup_dir" ]; then
		return 0
	fi
	[ -d "$_ap_cleanup_dir" ] || return 1
	if [ -L "$_ap_cleanup_file" ] ||
	   { [ -e "$_ap_cleanup_file" ] && [ ! -f "$_ap_cleanup_file" ]; }; then
		return 1
	fi
	if [ -e "$_ap_cleanup_file" ] && ! rm -f "$_ap_cleanup_file"; then
		return 1
	fi
	rmdir "$_ap_cleanup_dir"
}

ap_create_private_config_stage_file()
{
	_ap_stage_attempt=0
	_ap_stage_dir=
	if [ -L /tmp ] || [ ! -d /tmp ] || [ ! -k /tmp ]; then
		return 1
	fi
	while [ "$_ap_stage_attempt" -lt 16 ]; do
		_ap_stage_candidate="/tmp/.ap-script-config.stage.$$.$_ap_stage_attempt"
		if (umask 077; mkdir "$_ap_stage_candidate") 2>/dev/null; then
			_ap_stage_dir=$_ap_stage_candidate
			break
		fi
		_ap_stage_attempt=$((_ap_stage_attempt + 1))
	done
	[ -n "$_ap_stage_dir" ] || return 1
	_ap_stage_file="$_ap_stage_dir/file"
	if [ -L "$_ap_stage_dir" ] || [ ! -d "$_ap_stage_dir" ] ||
	   [ -e "$_ap_stage_file" ] || [ -L "$_ap_stage_file" ] ||
	   ! (umask 077; set -C; : > "$_ap_stage_file") ||
	   ! chmod 600 "$_ap_stage_file"; then
		ap_cleanup_private_config_stage_file "$_ap_stage_file" >/dev/null 2>&1 || :
		return 1
	fi
	printf '%s\n' "$_ap_stage_file"
}

ap_prepare_private_tmp_config_destination()
(
	[ "$#" -eq 1 ] || exit 1
	_ap_destination=$1
	case "$_ap_destination" in
		/tmp/ap2g5g.txt|/tmp/ap2g5g) ;;
		*) exit 1 ;;
	esac
	[ -L /tmp ] && exit 1
	[ -d /tmp ] && [ -k /tmp ] || exit 1
	if [ -L "$_ap_destination" ] ||
	   { [ -e "$_ap_destination" ] && [ ! -f "$_ap_destination" ]; }; then
		exit 1
	fi
	if [ ! -e "$_ap_destination" ]; then
		(umask 077; set -C; : > "$_ap_destination") 2>/dev/null || :
	fi
	[ -L "$_ap_destination" ] && exit 1
	[ -f "$_ap_destination" ] || exit 1
	_ap_destination_uid=$(id -u 2>/dev/null) || exit 1
	_ap_destination_owner=$(stat -c %u "$_ap_destination" 2>/dev/null) || exit 1
	[ "$_ap_destination_owner" = "$_ap_destination_uid" ] || exit 1
	chmod 600 "$_ap_destination"
)

ap_publish_tmp_config()
(
	[ "$#" -ge 1 ] || return 1
	_ap_publish_destination=$1
	shift
	case "$_ap_publish_destination" in
		/tmp/ap2g5g.txt|/tmp/ap2g5g) ;;
		*)
			logger -t "AP 中继" "拒绝写入非预期配置路径：$_ap_publish_destination"
			return 1
			;;
	esac
	_ap_publish_destination_was_missing=0
	if [ ! -e "$_ap_publish_destination" ] && [ ! -L "$_ap_publish_destination" ]; then
		_ap_publish_destination_was_missing=1
	fi
	ap_cleanup_new_config_placeholder()
	{
		[ "$_ap_publish_destination_was_missing" -eq 1 ] || return 0
		[ -f "$_ap_publish_destination" ] &&
			[ ! -L "$_ap_publish_destination" ] &&
			[ ! -s "$_ap_publish_destination" ] || return 0
		_ap_placeholder_uid=$(id -u 2>/dev/null) || return 1
		_ap_placeholder_owner=$(stat -c %u "$_ap_publish_destination" 2>/dev/null) || return 1
		[ "$_ap_placeholder_owner" = "$_ap_placeholder_uid" ] || return 1
		rm -f "$_ap_publish_destination"
	}
	if ! ap_prepare_private_tmp_config_destination "$_ap_publish_destination"; then
		logger -t "AP 中继" "拒绝写入非自有、非普通或不安全的配置路径：$_ap_publish_destination"
		return 1
	fi
	_ap_publish_tmp=$(ap_create_private_config_stage_file) || {
		ap_cleanup_new_config_placeholder >/dev/null 2>&1 || :
		logger -t "AP 中继" "无法创建私有配置暂存文件"
		return 1
	}
	if [ "$#" -gt 0 ]; then
		if ! "$@" > "$_ap_publish_tmp"; then
			ap_cleanup_private_config_stage_file "$_ap_publish_tmp" >/dev/null 2>&1 || :
			ap_cleanup_new_config_placeholder >/dev/null 2>&1 || :
			logger -t "AP 中继" "无法生成配置内容：$_ap_publish_destination"
			return 1
		fi
	else
		if ! cat > "$_ap_publish_tmp"; then
			ap_cleanup_private_config_stage_file "$_ap_publish_tmp" >/dev/null 2>&1 || :
			ap_cleanup_new_config_placeholder >/dev/null 2>&1 || :
			logger -t "AP 中继" "无法接收配置内容：$_ap_publish_destination"
			return 1
		fi
	fi
	if ! chmod 600 "$_ap_publish_tmp"; then
		ap_cleanup_private_config_stage_file "$_ap_publish_tmp" >/dev/null 2>&1 || :
		ap_cleanup_new_config_placeholder >/dev/null 2>&1 || :
		logger -t "AP 中继" "无法限制配置文件权限：$_ap_publish_destination"
		return 1
	fi
	if [ -L "$_ap_publish_destination" ] ||
	   { [ -e "$_ap_publish_destination" ] && [ ! -f "$_ap_publish_destination" ]; }; then
		ap_cleanup_private_config_stage_file "$_ap_publish_tmp" >/dev/null 2>&1 || :
		ap_cleanup_new_config_placeholder >/dev/null 2>&1 || :
		logger -t "AP 中继" "拒绝替换不安全的配置目标：$_ap_publish_destination"
		return 1
	fi
	if ! ap_prepare_private_tmp_config_destination "$_ap_publish_destination"; then
		ap_cleanup_private_config_stage_file "$_ap_publish_tmp" >/dev/null 2>&1 || :
		logger -t "AP 中继" "配置目标在发布前变为不安全：$_ap_publish_destination"
		return 1
	fi
	if ! mv -f "$_ap_publish_tmp" "$_ap_publish_destination"; then
		ap_cleanup_private_config_stage_file "$_ap_publish_tmp" >/dev/null 2>&1 || :
		ap_cleanup_new_config_placeholder >/dev/null 2>&1 || :
		logger -t "AP 中继" "无法原子发布配置文件：$_ap_publish_destination"
		return 1
	fi
	if ! ap_prepare_private_tmp_config_destination "$_ap_publish_destination"; then
		logger -t "AP 中继" "配置发布后路径所有权或类型验证失败：$_ap_publish_destination"
		return 1
	fi
	if ! ap_cleanup_private_config_stage_file "$_ap_publish_tmp"; then
		logger -t "AP 中继" "无法清理配置私有暂存目录：$_ap_publish_tmp"
		return 1
	fi
	return 0
)


ap_monitor_script_write_succeeded()
{
	[ "$1" -eq 0 ]
}

# Keep the current monitor alive: it rereads the atomically published profile
# on every loop. Sending SIGTERM and immediately probing ps can observe the
# shell while it is still waiting for a child, then discard the replacement.
ap_start_auto_monitor()
{
	_ap_auto_script=$1
	_ap_auto_argument=${2-}
	_ap_auto_dir=${_ap_auto_script%/*}

	# A failed process scan is UNKNOWN, not proof that no monitor is running.
	if ! _ap_auto_ps_output=$(ps -w 2>/dev/null); then
		return 1
	fi

	case "$_ap_auto_ps_output" in
		*sh_apauto.sh*)
			;;
		*)
			"$_ap_auto_script" "$_ap_auto_argument" &
			return 0
			;;
	esac

	rm -f "$_ap_auto_script" || return 1
	rmdir "$_ap_auto_dir" 2>/dev/null
}

# sh_ezscript.sh sources this file for shared AP helpers. Keep the router
# startup/configuration body exclusive to direct ap_script.sh execution.
if [ "${0##*/}" = "ap_script.sh" ]; then
nvram set ap_check=0

# AP连接成功条件，【0】 连上AP即可，不检查是否联网；【1】 连上AP并连上Internet互联网。
nvram set ap_inet_check=0

# 【0】 自动搜寻AP，成功连接后停止搜寻；大于等于【10】时则每隔【N】秒搜寻(无线网络会瞬断一下)，直到连上最优先信号。
nvram set ap_time_check=0

# 如搜寻的AP不联网则列入黑名单/tmp/apblack.txt 功能 【0】关闭；【1】启动
# 控制台输入【echo "" > /tmp/apblack.txt】可以清空黑名单
nvram set ap_black=0

# 自定义分隔符号，默认为【@】，注意:下面配置一同修改
nvram set ap_fenge='@'

# 搜寻AP排序设置【0】从第一行开始（第一行的是最优先信号）；【1】不分顺序自动连接最强信号
nvram set ap_rule=0

# 【自动切换中继信号】功能 填写配置参数启动
if ! ap_publish_tmp_config /tmp/ap2g5g.txt <<-\EOF
# 中继AP配置填写说明：
# 各参数用【@】分割开，如果有多个信号可回车换行继续填写即可(从第一行的参数开始搜寻)【第一行的是最优先信号】
# 搜寻时无线网络会瞬断一下
# 参数说明：
# ①2.4Ghz或5Ghz："2"=【2.4Ghz】"5"=【5Ghz】
# ②无线AP工作模式："3"=【AP-Client（AP被禁用）】"4"=【AP-Client + AP】（不支持WDS）
# ③无线AP-Client角色： "0"=【LAN bridge】"1"=【WAN (Wireless ISP)】
# ④中继AP 的 SSID："ASUS"
# ⑤中继AP 密码："1234567890"
# ⑥中继AP 的 MAC地址："20:76:90:20:B0:F0"【SSID有中文时需填写，不限大小写】
# 下面是信号填写例子：（删除前面的#可生效）
#2@4@1@ASUS@1234567890
#2@4@1@ASUS_中文@1234567890@34:bd:f9:1f:d2:b1
#2@4@1@ASUS3@1234567890@34:bd:f9:1f:d2:b0





EOF
then
	logger -t "AP 中继" "无法安全发布 AP 中继配置模板"
	exit 1
fi

rt_mode_x=`nvram get rt_mode_x`
wl_mode_x=`nvram get wl_mode_x`
if [ "$rt_mode_x" -gt 2 ] || [ "$wl_mode_x" -gt 2 ]; then
	if ! ap_publish_tmp_config /tmp/ap2g5g awk '!/^#/ && !/^$/' /tmp/ap2g5g.txt; then
		logger -t "AP 中继" "无法安全发布 AP 中继配置"
		exit 1
	fi
fi
if [ -f /tmp/ap2g5g ] ; then
ap_auto_dir=$(
	umask 077
	ap_auto_try=0
	while [ "$ap_auto_try" -lt 16 ]; do
		ap_auto_candidate="/home/root/.sh_apauto.$RANDOM.$ap_auto_try"
		if mkdir "$ap_auto_candidate" 2>/dev/null; then
			printf '%s\n' "$ap_auto_candidate"
			break
		fi
		ap_auto_try=$((ap_auto_try + 1))
	done
)
if [ -n "$ap_auto_dir" ]; then
ap_auto_script="$ap_auto_dir/sh_apauto.sh"
cat > "$ap_auto_script" <<-\EOF
#!/bin/sh
# Publish root-generated AP relay configs without following predictable /tmp links.
ap_cleanup_private_config_stage_file()
{
	_ap_cleanup_file=$1
	case "$_ap_cleanup_file" in
		/tmp/.ap-script-config.stage.*/file) ;;
		*) return 1 ;;
	esac
	_ap_cleanup_dir=$(dirname "$_ap_cleanup_file")
	case "$_ap_cleanup_dir" in
		"/tmp/.ap-script-config.stage.$$".[0-9] | "/tmp/.ap-script-config.stage.$$".1[0-5]) ;;
		*) return 1 ;;
	esac
	if [ -L /tmp ] || [ ! -d /tmp ] || [ ! -k /tmp ] || [ -L "$_ap_cleanup_dir" ]; then
		return 1
	fi
	if [ ! -e "$_ap_cleanup_dir" ]; then
		return 0
	fi
	[ -d "$_ap_cleanup_dir" ] || return 1
	if [ -L "$_ap_cleanup_file" ] ||
	   { [ -e "$_ap_cleanup_file" ] && [ ! -f "$_ap_cleanup_file" ]; }; then
		return 1
	fi
	if [ -e "$_ap_cleanup_file" ] && ! rm -f "$_ap_cleanup_file"; then
		return 1
	fi
	rmdir "$_ap_cleanup_dir"
}

ap_create_private_config_stage_file()
{
	_ap_stage_attempt=0
	_ap_stage_dir=
	if [ -L /tmp ] || [ ! -d /tmp ] || [ ! -k /tmp ]; then
		return 1
	fi
	while [ "$_ap_stage_attempt" -lt 16 ]; do
		_ap_stage_candidate="/tmp/.ap-script-config.stage.$$.$_ap_stage_attempt"
		if (umask 077; mkdir "$_ap_stage_candidate") 2>/dev/null; then
			_ap_stage_dir=$_ap_stage_candidate
			break
		fi
		_ap_stage_attempt=$((_ap_stage_attempt + 1))
	done
	[ -n "$_ap_stage_dir" ] || return 1
	_ap_stage_file="$_ap_stage_dir/file"
	if [ -L "$_ap_stage_dir" ] || [ ! -d "$_ap_stage_dir" ] ||
	   [ -e "$_ap_stage_file" ] || [ -L "$_ap_stage_file" ] ||
	   ! (umask 077; set -C; : > "$_ap_stage_file") ||
	   ! chmod 600 "$_ap_stage_file"; then
		ap_cleanup_private_config_stage_file "$_ap_stage_file" >/dev/null 2>&1 || :
		return 1
	fi
	printf '%s\n' "$_ap_stage_file"
}

ap_prepare_private_tmp_config_destination()
(
	[ "$#" -eq 1 ] || exit 1
	_ap_destination=$1
	case "$_ap_destination" in
		/tmp/ap2g5g.txt|/tmp/ap2g5g) ;;
		*) exit 1 ;;
	esac
	[ -L /tmp ] && exit 1
	[ -d /tmp ] && [ -k /tmp ] || exit 1
	if [ -L "$_ap_destination" ] ||
	   { [ -e "$_ap_destination" ] && [ ! -f "$_ap_destination" ]; }; then
		exit 1
	fi
	if [ ! -e "$_ap_destination" ]; then
		(umask 077; set -C; : > "$_ap_destination") 2>/dev/null || :
	fi
	[ -L "$_ap_destination" ] && exit 1
	[ -f "$_ap_destination" ] || exit 1
	_ap_destination_uid=$(id -u 2>/dev/null) || exit 1
	_ap_destination_owner=$(stat -c %u "$_ap_destination" 2>/dev/null) || exit 1
	[ "$_ap_destination_owner" = "$_ap_destination_uid" ] || exit 1
	chmod 600 "$_ap_destination"
)

ap_publish_tmp_config()
(
	[ "$#" -ge 1 ] || return 1
	_ap_publish_destination=$1
	shift
	case "$_ap_publish_destination" in
		/tmp/ap2g5g.txt|/tmp/ap2g5g) ;;
		*)
			logger -t "AP 中继" "拒绝写入非预期配置路径：$_ap_publish_destination"
			return 1
			;;
	esac
	_ap_publish_destination_was_missing=0
	if [ ! -e "$_ap_publish_destination" ] && [ ! -L "$_ap_publish_destination" ]; then
		_ap_publish_destination_was_missing=1
	fi
	ap_cleanup_new_config_placeholder()
	{
		[ "$_ap_publish_destination_was_missing" -eq 1 ] || return 0
		[ -f "$_ap_publish_destination" ] &&
			[ ! -L "$_ap_publish_destination" ] &&
			[ ! -s "$_ap_publish_destination" ] || return 0
		_ap_placeholder_uid=$(id -u 2>/dev/null) || return 1
		_ap_placeholder_owner=$(stat -c %u "$_ap_publish_destination" 2>/dev/null) || return 1
		[ "$_ap_placeholder_owner" = "$_ap_placeholder_uid" ] || return 1
		rm -f "$_ap_publish_destination"
	}
	if ! ap_prepare_private_tmp_config_destination "$_ap_publish_destination"; then
		logger -t "AP 中继" "拒绝写入非自有、非普通或不安全的配置路径：$_ap_publish_destination"
		return 1
	fi
	_ap_publish_tmp=$(ap_create_private_config_stage_file) || {
		ap_cleanup_new_config_placeholder >/dev/null 2>&1 || :
		logger -t "AP 中继" "无法创建私有配置暂存文件"
		return 1
	}
	if [ "$#" -gt 0 ]; then
		if ! "$@" > "$_ap_publish_tmp"; then
			ap_cleanup_private_config_stage_file "$_ap_publish_tmp" >/dev/null 2>&1 || :
			ap_cleanup_new_config_placeholder >/dev/null 2>&1 || :
			logger -t "AP 中继" "无法生成配置内容：$_ap_publish_destination"
			return 1
		fi
	else
		if ! cat > "$_ap_publish_tmp"; then
			ap_cleanup_private_config_stage_file "$_ap_publish_tmp" >/dev/null 2>&1 || :
			ap_cleanup_new_config_placeholder >/dev/null 2>&1 || :
			logger -t "AP 中继" "无法接收配置内容：$_ap_publish_destination"
			return 1
		fi
	fi
	if ! chmod 600 "$_ap_publish_tmp"; then
		ap_cleanup_private_config_stage_file "$_ap_publish_tmp" >/dev/null 2>&1 || :
		ap_cleanup_new_config_placeholder >/dev/null 2>&1 || :
		logger -t "AP 中继" "无法限制配置文件权限：$_ap_publish_destination"
		return 1
	fi
	if [ -L "$_ap_publish_destination" ] ||
	   { [ -e "$_ap_publish_destination" ] && [ ! -f "$_ap_publish_destination" ]; }; then
		ap_cleanup_private_config_stage_file "$_ap_publish_tmp" >/dev/null 2>&1 || :
		ap_cleanup_new_config_placeholder >/dev/null 2>&1 || :
		logger -t "AP 中继" "拒绝替换不安全的配置目标：$_ap_publish_destination"
		return 1
	fi
	if ! ap_prepare_private_tmp_config_destination "$_ap_publish_destination"; then
		ap_cleanup_private_config_stage_file "$_ap_publish_tmp" >/dev/null 2>&1 || :
		logger -t "AP 中继" "配置目标在发布前变为不安全：$_ap_publish_destination"
		return 1
	fi
	if ! mv -f "$_ap_publish_tmp" "$_ap_publish_destination"; then
		ap_cleanup_private_config_stage_file "$_ap_publish_tmp" >/dev/null 2>&1 || :
		ap_cleanup_new_config_placeholder >/dev/null 2>&1 || :
		logger -t "AP 中继" "无法原子发布配置文件：$_ap_publish_destination"
		return 1
	fi
	if ! ap_prepare_private_tmp_config_destination "$_ap_publish_destination"; then
		logger -t "AP 中继" "配置发布后路径所有权或类型验证失败：$_ap_publish_destination"
		return 1
	fi
	if ! ap_cleanup_private_config_stage_file "$_ap_publish_tmp"; then
		logger -t "AP 中继" "无法清理配置私有暂存目录：$_ap_publish_tmp"
		return 1
	fi
	return 0
)


ap_auto_cleanup() {
	rm -f "$0"
	rmdir "${0%/*}" 2>/dev/null
}
trap ap_auto_cleanup EXIT
trap 'exit 0' HUP INT TERM
[ "$1" = "crontabs" ] && sleep 15
logger -t "【AP 中继】" "连接守护启动"
while [ -s /tmp/ap2g5g ]; do
# Use one checked process snapshot. A failing ps piped through
# grep|wc used to look like an empty process list and could delete a live lock.
ap_refresh_scan_process_counts() {
	local ap_process_snapshot ap_lock_existed

	# A worker that creates a new lock after the snapshot must not have that
	# lock removed using the snapshot's stale zero-process result.
	ap_lock_existed=0
	if [ -e /tmp/apc.lock ] || [ -L /tmp/apc.lock ]; then
		ap_lock_existed=1
	fi

	if ap_process_snapshot=$(ps); then
		ap_script_num=$(printf '%s\n' "$ap_process_snapshot" | grep -E "[a]p_script.sh" | wc -l)
		sh_ezscript_num=$(printf '%s\n' "$ap_process_snapshot" | grep -E "[s]h_ezscript.sh" | wc -l)
		case "$ap_script_num:$sh_ezscript_num" in
			*[!0-9:]*)
				ap_script_num=unknown
				sh_ezscript_num=unknown
				return 0
				;;
		esac
		if [ "$ap_lock_existed" = "1" ] &&
		   [ "$ap_script_num" = "0" ] &&
		   [ "$sh_ezscript_num" = "0" ]; then
			rm -f /tmp/apc.lock
		fi
	else
		# Unknown process state is never evidence that the lock is stale.
		ap_script_num=unknown
		sh_ezscript_num=unknown
	fi
}
ap_refresh_scan_process_counts

radio2_apcli=`nvram get radio2_apcli`
[ -z $radio2_apcli ] && radio2_apcli="apcli0"
radio5_apcli=`nvram get radio5_apcli`
[ -z $radio5_apcli ] && radio5_apcli="apclii0"
  ap_check=`nvram get ap_check`
  if [[ "$ap_check" == 1 ]] && [ ! -f /tmp/apc.lock ] ; then
  #【1】 当中继信号断开时启动自动搜寻
  a2=`ifconfig | grep $radio2_apcli`
  sleep 1
  a5=`ifconfig | grep $radio5_apcli`
  sleep 1
  [ "$a2" = "" -a "$a5" = "" ] && ap=1 || ap=0
  if [ "$ap" = "1" ] ; then
    logger -t "【AP 中继】" "连接中断，启动自动搜寻"
    [ $sh_ezscript_num == "0" ] && /etc/storage/sh_ezscript.sh connAPSite_scan &
    sleep 10
  fi
  fi
  ap_time_check="$(nvram get ap_time_check)"
  if [ "$ap_time_check" -ge 9 ] && [ ! -f /tmp/apc.lock ] ; then
    ap_fenge="$(nvram get ap_fenge)"
    rtwlt_sta_ssid_1=$(echo $(grep -v '^#' /tmp/ap2g5g | grep -v "^$" | head -1) | cut -d $ap_fenge -f4)
    rtwlt_sta_bssid_1=$(echo $(grep -v '^#' /tmp/ap2g5g | grep -v "^$" | head -1) | cut -d $ap_fenge -f6 | tr 'A-Z' 'a-z')
    [ "$(echo $(grep -v '^#' /tmp/ap2g5g | grep -v "^$" | head -1) | cut -d $ap_fenge -f1)" = "5" ] && radio2_apcli="$radio5_apcli"
    rtwlt_sta_ssid="$(iwconfig $radio2_apcli | grep ESSID: | awk -F'"' '/ESSID/ {print $2}')"
    sleep 1
    rtwlt_sta_bssid="$(iwconfig $radio2_apcli |sed -n '/'$radio2_apcli'/,/Rate/{/'$radio2_apcli'/n;/Rate/b;p}' | tr 'A-Z' 'a-z'  | awk -F'point:' '/point/ {print $2}')"
    sleep 1
    rtwlt_sta_bssid="$(echo $rtwlt_sta_bssid)"
    [ ! -z "$rtwlt_sta_ssid_1" ] && [ ! -z "$rtwlt_sta_ssid" ] && [ "$rtwlt_sta_ssid_1" == "$rtwlt_sta_ssid" ] && ap_time_check=0
    [ ! -z "$rtwlt_sta_bssid_1" ] && [ ! -z "$rtwlt_sta_bssid" ] && [ "$rtwlt_sta_bssid_1" == "$rtwlt_sta_bssid" ] && ap_time_check=0
    if [ "$ap_time_check" -ge 9 ] && [ ! -f /tmp/apc.lock ] ; then
    
    logger -t "【连接 AP】" "$ap_time_check 秒后,自动搜寻 ap ,直到连上最优先信号 $rtwlt_sta_ssid_1 "
    sleep $ap_time_check
    [ $sh_ezscript_num == "0" ] && /etc/storage/sh_ezscript.sh connAPSite_scan &

    sleep 10
    fi
  fi
  if [[ "$ap_check" == 0 ]] && [ ! -f /tmp/apc.lock ] ; then
    #【2】 Internet互联网断线后自动搜寻
    ping_text=`ping -4 223.5.5.5 -c 1 -w 4 -q`
    ping_time=`echo $ping_text | awk -F '/' '{print $4}'| awk -F '.' '{print $1}'`
    ping_loss=`echo $ping_text | awk -F ', ' '{print $3}' | awk '{print $1}'`
    if [ ! -z "$ping_time" ] ; then
    echo "online"
    else
    echo "Internet互联网断线后自动搜寻"
    [ $sh_ezscript_num == "0" ] && /etc/storage/sh_ezscript.sh connAPSite_scan &
    sleep 10
    fi
  fi
  sleep 15
  if ! ap_publish_tmp_config /tmp/ap2g5g awk '!/^#/ && !/^$/' /tmp/ap2g5g.txt; then
    logger -t "【AP 中继】" "配置更新失败，停止连接守护"
    exit 1
  fi
done
EOF
_ap_auto_script_write_status=$?
if ! ap_monitor_script_write_succeeded "$_ap_auto_script_write_status"; then
	logger -t "AP 中继" "连接守护脚本写入不完整，拒绝启动"
	rm -f "$ap_auto_script"
	rmdir "$ap_auto_dir" 2>/dev/null
elif chmod 700 "$ap_auto_script"; then
	if ! ap_start_auto_monitor "$ap_auto_script" "$1"; then
		logger -t "AP 中继" "无法安全保留或启动连接守护"
		rm -f "$ap_auto_script"
		rmdir "$ap_auto_dir" 2>/dev/null
	fi
else
	rm -f "$ap_auto_script"
	rmdir "$ap_auto_dir" 2>/dev/null
fi
else
	logger -t "【AP 中继】" "无法创建安全的临时脚本目录"
fi
fi

fi
