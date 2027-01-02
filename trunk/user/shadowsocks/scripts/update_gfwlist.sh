#!/bin/sh

set -e -o pipefail

NAME=shadowsocksr
GFWLIST_URL="$(nvram get ss_gfwlist_url)"
. /usr/bin/gfwlist_download.sh

log() {
	logger -t "$NAME" "$@"
	echo "$(date "+%Y-%m-%d %H:%M:%S") $@" >> "/tmp/ssrplus.log"
}

[ "$1" != "force" ] && [ "$(nvram get ss_update_gfwlist)" != "1" ] && exit 0

log "GFWList 开始更新..."
[ ! -d /etc/storage/gfwlist/ ] && mkdir -p /etc/storage/gfwlist/
rm -f /tmp/gfwlist_list_origin.conf
if ! gfwlist_download_https "$GFWLIST_URL" /tmp/gfwlist_list_origin.conf; then
    rm -f /tmp/gfwlist_list_origin.conf
    log "GFWList 下载失败：仅允许 HTTPS，或下载请求失败"
    exit 1
fi
lua /etc_ro/ss/gfwupdate.lua
count=`awk '{print NR}' /tmp/gfwlist_list.conf|tail -n1`
if [ $count -gt 1000 ]; then
    rm -f /etc/storage/gfwlist/gfwlist_list.conf
    mv -f /tmp/gfwlist_list.conf /etc/storage/gfwlist/gfwlist_list.conf
	mtd_storage.sh save >/dev/null 2>&1
	log "GFWList 更新完成！"
	echo 3 > /proc/sys/vm/drop_caches
	if [ $(nvram get ss_enable) = 1 ]; then
		lua /etc_ro/ss/gfwcreate.lua
		log "正在重启 ShadowSocksR Plus..."
		/usr/bin/shadowsocks.sh stop
		/usr/bin/shadowsocks.sh start
	fi
else
	log "GFWList 下载失败,请重试！"
fi
rm -f /tmp/gfwlist_list_origin.conf
rm -f /tmp/gfwlist_list.conf