#!/bin/sh
set -eu
script_dir=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
repo_root=$(CDPATH= cd -- "$script_dir/../../../.." && pwd)
source_file="$repo_root/trunk/user/adbyby/adbyby.sh"
test_root=$(mktemp -d /tmp/adbyby-dnsmasq-publication.XXXXXX)
trap 'rm -rf "$test_root"' EXIT HUP INT TERM
. "$source_file" check >/dev/null

PROG_PATH="$test_root/program"
DATA_PATH="$PROG_PATH/data"
ADBYBY_DNSMASQ_AD_DIR="$test_root/dnsmasq-adbyby.d"
ADBYBY_ANTI_AD_FILE="$ADBYBY_DNSMASQ_AD_DIR/anti-ad-for-dnsmasq.conf"
WAN_FILE="$ADBYBY_DNSMASQ_AD_DIR/03-adbyby-ipset.conf"
ADBYBY_HOSTS_CONFIG_FILE="$test_root/dnsmasq.conf"
mkdir -p "$PROG_PATH" "$DATA_PATH" "$ADBYBY_DNSMASQ_AD_DIR"
printf 'ads.example\n' > "$PROG_PATH/adesc.conf"
printf 'tracker.example\n' > "$PROG_PATH/adblack.conf"
printf 'wan.example\n' > "$PROG_PATH/adhost.conf"
printf 'server=1.1.1.1\n# dnsmasq-adbyby old marker\n' > "$ADBYBY_HOSTS_CONFIG_FILE"
block_ios=1
block_douyin=1
wan_mode=1
nvram()
{
	case "$1:$2" in
		get:block_ios) printf '%s\n' "$block_ios" ;;
		get:block_douyin) printf '%s\n' "$block_douyin" ;;
		get:adbybyip_ip_x0) printf '%s\n' '192.0.2.10' ;;
		get:adbybyip_ip_road_x0) printf '%s\n' '2' ;;
		*) return 1 ;;
	esac
}
anti_ad() { return 0; }
logger() { :; }
fail() { echo "Adbyby dnsmasq publication regression: FAIL: $*" >&2; exit 1; }

add_dns || fail "valid DNSMasq configuration was not published"
grep -qx 'ipset=/ads.example/adbyby_esc' "$ADBYBY_DNSMASQ_AD_DIR/06-dnsmasq.esc" || fail "escaped-domain rule is wrong"
grep -qx 'address=/tracker.example/0.0.0.0' "$ADBYBY_DNSMASQ_AD_DIR/07-dnsmasq.black" || fail "blacklist rule is wrong"
grep -qx 'address=/mesu.apple.com/0.0.0.0' "$ADBYBY_DNSMASQ_AD_DIR/07-dnsmasq.black" || fail "iOS rule is missing"
grep -qx 'address=/api.amemv.com/0.0.0.0' "$ADBYBY_DNSMASQ_AD_DIR/08-dnsmasq.douyin" || fail "Douyin rule is missing"
grep -qx 'ipset=/wan.example/adbyby_wan' "$WAN_FILE" || fail "WAN-domain rule is wrong"
grep -qx "conf-dir=$ADBYBY_DNSMASQ_AD_DIR" "$ADBYBY_HOSTS_CONFIG_FILE" || fail "managed include is missing"
grep -qx 'server=1.1.1.1' "$ADBYBY_HOSTS_CONFIG_FILE" || fail "unrelated DNSMasq config was lost"

# Exercise the actual per-client Plus+ caller while global mode is different.
adbyby_static_ip_rules_count=1
wan_mode=2
ipt_n="iptables -t nat"
ipset() { :; }
iptables() { :; }
adbyby_refresh_blockip_set() { :; }
ip_rule || fail "per-client Plus+ rule failed to publish its WAN fragment"
grep -qx 'ipset=/wan.example/adbyby_wan' "$WAN_FILE" || fail "per-client Plus+ fragment is wrong"
wan_mode=1

wan_sentinel="$test_root/per-client-wan.sentinel"
printf 'per-client-sentinel\n' > "$wan_sentinel"
rm -f "$WAN_FILE"
ln -s "$wan_sentinel" "$WAN_FILE"
if adbyby_publish_wan_dnsmasq_fragment; then fail "per-client WAN symlink was accepted"; fi
[ -L "$WAN_FILE" ] || fail "per-client WAN symlink was replaced"
[ "$(cat "$wan_sentinel")" = per-client-sentinel ] || fail "per-client WAN symlink target was modified"
rm -f "$WAN_FILE"

test_symlink_rejected()
{
	test_target="$1"
	test_name="$2"
	test_sentinel="$test_root/$test_name.sentinel"
	printf 'sentinel-%s\n' "$test_name" > "$test_sentinel"
	rm -f "$test_target"
	ln -s "$test_sentinel" "$test_target"
	host_config_before=$(cat "$ADBYBY_HOSTS_CONFIG_FILE")
	if add_dns; then fail "$test_name symlink was accepted"; fi
	[ -L "$test_target" ] || fail "$test_name symlink was removed or replaced"
	[ "$(cat "$test_sentinel")" = "sentinel-$test_name" ] || fail "$test_name symlink target was modified"
	[ "$(cat "$ADBYBY_HOSTS_CONFIG_FILE")" = "$host_config_before" ] || fail "$test_name failure changed top-level DNSMasq config"
	rm -f "$test_target"
}

test_symlink_rejected "$ADBYBY_DNSMASQ_AD_DIR/06-dnsmasq.esc" escaped
test_symlink_rejected "$ADBYBY_DNSMASQ_AD_DIR/07-dnsmasq.black" blacklist
test_symlink_rejected "$ADBYBY_DNSMASQ_AD_DIR/08-dnsmasq.douyin" douyin
test_symlink_rejected "$WAN_FILE" wan

host_sentinel="$test_root/hosts-config.sentinel"
printf 'hosts-sentinel\n' > "$host_sentinel"
mv "$ADBYBY_HOSTS_CONFIG_FILE" "$test_root/dnsmasq.conf.saved"
ln -s "$host_sentinel" "$ADBYBY_HOSTS_CONFIG_FILE"
if add_dns; then fail "top-level DNSMasq config symlink was accepted"; fi
[ "$(cat "$host_sentinel")" = hosts-sentinel ] || fail "top-level config symlink target was modified"
[ -L "$ADBYBY_HOSTS_CONFIG_FILE" ] || fail "top-level config symlink was removed or replaced"
rm -f "$ADBYBY_HOSTS_CONFIG_FILE"
mv "$test_root/dnsmasq.conf.saved" "$ADBYBY_HOSTS_CONFIG_FILE"

hardlink_sentinel="$test_root/hardlink.sentinel"
printf 'hardlink-sentinel\n' > "$hardlink_sentinel"
rm -f "$ADBYBY_DNSMASQ_AD_DIR/06-dnsmasq.esc"
ln "$hardlink_sentinel" "$ADBYBY_DNSMASQ_AD_DIR/06-dnsmasq.esc"
add_dns || fail "regular hard-link destination could not be atomically replaced"
[ "$(cat "$hardlink_sentinel")" = hardlink-sentinel ] || fail "hard-link referent was modified"
grep -qx 'ipset=/ads.example/adbyby_esc' "$ADBYBY_DNSMASQ_AD_DIR/06-dnsmasq.esc" || fail "hard-link leaf was not replaced"

rm -f "$ADBYBY_DNSMASQ_AD_DIR/07-dnsmasq.black"
mkdir "$ADBYBY_DNSMASQ_AD_DIR/07-dnsmasq.black"
if add_dns; then fail "directory output target was accepted"; fi
[ -d "$ADBYBY_DNSMASQ_AD_DIR/07-dnsmasq.black" ] || fail "unexpected directory target was removed"
rmdir "$ADBYBY_DNSMASQ_AD_DIR/07-dnsmasq.black"

host_config_before=$(cat "$ADBYBY_HOSTS_CONFIG_FILE")
publish_failure=1
mv()
{
	if [ "$publish_failure" = "1" ] && [ "$3" = "$ADBYBY_DNSMASQ_AD_DIR/06-dnsmasq.esc" ]; then
		return 1
	fi
	command mv "$@"
}
if add_dns; then fail "failed fragment rename was accepted"; fi
publish_failure=0
unset -f mv
[ "$(cat "$ADBYBY_HOSTS_CONFIG_FILE")" = "$host_config_before" ] || fail "failed fragment rename changed main config"
for stage in "$ADBYBY_DNSMASQ_AD_DIR"/.adbyby-config.*; do
	[ ! -e "$stage" ] && [ ! -L "$stage" ] || fail "private dnsmasq stage was not cleaned"
done

echo "Adbyby DNSMasq symlink/hard-link-safe fragment and include publication: PASS"
