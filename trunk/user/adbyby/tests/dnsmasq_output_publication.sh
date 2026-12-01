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

# The production image does not install this optional applet. Any runtime
# reference to it must fail the regression rather than silently use the host one.
mktemp()
{
	echo "mktemp unavailable regression: unexpected invocation" >&2
	return 127
}

saved_umask=$(umask)
umask 0027 || fail "could not set allocator test umask"
stage_prefix="$ADBYBY_DNSMASQ_AD_DIR/.adbyby-config.$$"
stage_sentinel="$test_root/stage-sentinel"
printf 'private-stage-sentinel\n' > "$stage_sentinel"
ln -s "$stage_sentinel" "$stage_prefix.0" || fail "could not create allocator symlink collision"
mkdir "$stage_prefix.1" || fail "could not create allocator directory collision"
adbyby_create_private_stage_dir "$ADBYBY_DNSMASQ_AD_DIR" .adbyby-config || fail "stage allocator did not skip symlink/directory collisions"
[ "$ADBYBY_PRIVATE_STAGE_DIR" = "$stage_prefix.2" ] || fail "stage allocator did not select the first free collision slot"
[ "$(stat -c %a "$ADBYBY_PRIVATE_STAGE_DIR")" = 700 ] || fail "stage directory is not mode 0700"
[ "$(umask)" = 0027 ] || fail "stage allocator did not restore the caller umask"
adbyby_discard_private_stage_dir "$ADBYBY_PRIVATE_STAGE_DIR" || fail "stage allocator directory cleanup failed"
rm -f "$stage_prefix.0"
rmdir "$stage_prefix.1"

exhaustion_prefix="$ADBYBY_DNSMASQ_AD_DIR/.stage-exhaustion.$$"
stage_attempt=0
while [ "$stage_attempt" -lt 32 ]; do
	mkdir "$exhaustion_prefix.$stage_attempt" || fail "could not prepare bounded-collision fixture"
	stage_attempt=$((stage_attempt + 1))
done
if adbyby_create_private_stage_dir "$ADBYBY_DNSMASQ_AD_DIR" .stage-exhaustion; then
	fail "stage allocator exceeded its bounded collision budget"
fi
[ "$(umask)" = 0027 ] || fail "stage allocator did not restore umask after exhaustion"
stage_attempt=0
while [ "$stage_attempt" -lt 32 ]; do
	rmdir "$exhaustion_prefix.$stage_attempt" || fail "could not remove bounded-collision fixture"
	stage_attempt=$((stage_attempt + 1))
done
umask "$saved_umask" || fail "could not restore original test umask"

# A failed optional anti-AD cleanup is harmless only after its persistent
# conf-dir entry is absent. Exercise the add_dns() caller, not only anti_ad().
guard_hosts_before=$(cat "$ADBYBY_HOSTS_CONFIG_FILE")
anti_ad() { return 1; }
anti_ad_sentinel="$test_root/anti-ad-unlink-failure.sentinel"
printf 'anti-ad-unlink-failure-sentinel\\n' > "$anti_ad_sentinel"
ln -s "$anti_ad_sentinel" "$ADBYBY_ANTI_AD_FILE" || fail "could not create stale anti-AD symlink"
if add_dns; then fail "add_dns accepted anti-AD cleanup failure with a persistent symlink"; fi
[ -L "$ADBYBY_ANTI_AD_FILE" ] || fail "failed anti-AD cleanup symlink was unexpectedly removed"
[ "$(cat "$anti_ad_sentinel")" = anti-ad-unlink-failure-sentinel ] || fail "anti-AD cleanup followed or changed its symlink target"
[ "$(cat "$ADBYBY_HOSTS_CONFIG_FILE")" = "$guard_hosts_before" ] || fail "anti-AD cleanup failure changed top-level DNSMasq config"
for guarded_target in \
    "$ADBYBY_DNSMASQ_AD_DIR/06-dnsmasq.esc" \
    "$ADBYBY_DNSMASQ_AD_DIR/07-dnsmasq.black" \
    "$ADBYBY_DNSMASQ_AD_DIR/08-dnsmasq.douyin" \
    "$WAN_FILE"; do
    [ ! -e "$guarded_target" ] && [ ! -L "$guarded_target" ] || fail "anti-AD cleanup failure published a sibling fragment: $guarded_target"
done
rm -f "$ADBYBY_ANTI_AD_FILE" || fail "could not remove anti-AD symlink fixture"

# A directory at the include path is also an unsafe leftover; it must not
# be recursively removed or allow publication of unrelated fragments.
mkdir "$ADBYBY_ANTI_AD_FILE" || fail "could not create unexpected anti-AD directory"
if add_dns; then fail "add_dns accepted anti-AD cleanup failure with an unexpected directory"; fi
[ -d "$ADBYBY_ANTI_AD_FILE" ] && [ ! -L "$ADBYBY_ANTI_AD_FILE" ] || fail "anti-AD cleanup removed or replaced an unexpected directory"
[ "$(cat "$ADBYBY_HOSTS_CONFIG_FILE")" = "$guard_hosts_before" ] || fail "anti-AD directory failure changed top-level DNSMasq config"
for guarded_target in \
    "$ADBYBY_DNSMASQ_AD_DIR/06-dnsmasq.esc" \
    "$ADBYBY_DNSMASQ_AD_DIR/07-dnsmasq.black" \
    "$ADBYBY_DNSMASQ_AD_DIR/08-dnsmasq.douyin" \
    "$WAN_FILE"; do
    [ ! -e "$guarded_target" ] && [ ! -L "$guarded_target" ] || fail "anti-AD directory failure published a sibling fragment: $guarded_target"
done
rmdir "$ADBYBY_ANTI_AD_FILE" || fail "could not remove anti-AD directory fixture"
anti_ad() { return 0; }

add_dns || fail "valid DNSMasq configuration was not published"
grep -qx 'ipset=/ads.example/adbyby_esc' "$ADBYBY_DNSMASQ_AD_DIR/06-dnsmasq.esc" || fail "escaped-domain rule is wrong"
grep -qx 'address=/tracker.example/0.0.0.0' "$ADBYBY_DNSMASQ_AD_DIR/07-dnsmasq.black" || fail "blacklist rule is wrong"
grep -qx 'address=/mesu.apple.com/0.0.0.0' "$ADBYBY_DNSMASQ_AD_DIR/07-dnsmasq.black" || fail "iOS rule is missing"
grep -qx 'address=/api.amemv.com/0.0.0.0' "$ADBYBY_DNSMASQ_AD_DIR/08-dnsmasq.douyin" || fail "Douyin rule is missing"
grep -qx 'ipset=/wan.example/adbyby_wan' "$WAN_FILE" || fail "WAN-domain rule is wrong"
grep -qx "conf-dir=$ADBYBY_DNSMASQ_AD_DIR" "$ADBYBY_HOSTS_CONFIG_FILE" || fail "managed include is missing"
grep -qx 'server=1.1.1.1' "$ADBYBY_HOSTS_CONFIG_FILE" || fail "unrelated DNSMasq config was lost"
[ "$(stat -c %a "$ADBYBY_DNSMASQ_AD_DIR/06-dnsmasq.esc")" = 644 ] || fail "published dnsmasq fragment mode changed"
[ "$(stat -c %a "$ADBYBY_HOSTS_CONFIG_FILE")" = 644 ] || fail "published dnsmasq include mode changed"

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

# A later fragment rename fails after 06 has already been published. Every
# earlier target must be restored from its private hard-link snapshot.
printf 'old-escaped-fragment\n' > "$ADBYBY_DNSMASQ_AD_DIR/06-dnsmasq.esc"
printf 'old-blacklist-fragment\n' > "$ADBYBY_DNSMASQ_AD_DIR/07-dnsmasq.black"
printf 'old-douyin-fragment\n' > "$ADBYBY_DNSMASQ_AD_DIR/08-dnsmasq.douyin"
printf 'old-wan-fragment\n' > "$WAN_FILE"
printf 'old-top-level-config\n' > "$ADBYBY_HOSTS_CONFIG_FILE"
transaction_hosts_before=$(cat "$ADBYBY_HOSTS_CONFIG_FILE")
transaction_esc_before=$(cat "$ADBYBY_DNSMASQ_AD_DIR/06-dnsmasq.esc")
transaction_black_before=$(cat "$ADBYBY_DNSMASQ_AD_DIR/07-dnsmasq.black")
transaction_douyin_before=$(cat "$ADBYBY_DNSMASQ_AD_DIR/08-dnsmasq.douyin")
transaction_wan_before=$(cat "$WAN_FILE")
publish_failure_target="$ADBYBY_DNSMASQ_AD_DIR/07-dnsmasq.black"
publish_failure=1
mv()
{
	if [ "$publish_failure" = "1" ] && [ "$3" = "$publish_failure_target" ]; then
		publish_failure=0
		return 1
	fi
	command mv "$@"
}
if add_dns; then fail "late fragment rename failure was accepted"; fi
unset -f mv
[ "$(cat "$ADBYBY_DNSMASQ_AD_DIR/06-dnsmasq.esc")" = "$transaction_esc_before" ] || fail "late fragment failure did not roll back the earlier escaped fragment"
[ "$(cat "$ADBYBY_DNSMASQ_AD_DIR/07-dnsmasq.black")" = "$transaction_black_before" ] || fail "late fragment failure changed the blacklist"
[ "$(cat "$ADBYBY_DNSMASQ_AD_DIR/08-dnsmasq.douyin")" = "$transaction_douyin_before" ] || fail "late fragment failure changed the Douyin fragment"
[ "$(cat "$WAN_FILE")" = "$transaction_wan_before" ] || fail "late fragment failure changed the WAN fragment"
[ "$(cat "$ADBYBY_HOSTS_CONFIG_FILE")" = "$transaction_hosts_before" ] || fail "late fragment failure changed the top-level config"

# A failure at the final include rename must roll back all published fragments.
publish_failure_target="$ADBYBY_HOSTS_CONFIG_FILE"
publish_failure=1
mv()
{
	if [ "$publish_failure" = "1" ] && [ "$3" = "$publish_failure_target" ]; then
		publish_failure=0
		return 1
	fi
	command mv "$@"
}
if add_dns; then fail "final top-level rename failure was accepted"; fi
unset -f mv
[ "$(cat "$ADBYBY_DNSMASQ_AD_DIR/06-dnsmasq.esc")" = "$transaction_esc_before" ] || fail "final rename failure did not roll back the escaped fragment"
[ "$(cat "$ADBYBY_DNSMASQ_AD_DIR/07-dnsmasq.black")" = "$transaction_black_before" ] || fail "final rename failure did not roll back the blacklist"
[ "$(cat "$ADBYBY_DNSMASQ_AD_DIR/08-dnsmasq.douyin")" = "$transaction_douyin_before" ] || fail "final rename failure did not roll back the Douyin fragment"
[ "$(cat "$WAN_FILE")" = "$transaction_wan_before" ] || fail "final rename failure did not roll back the WAN fragment"
[ "$(cat "$ADBYBY_HOSTS_CONFIG_FILE")" = "$transaction_hosts_before" ] || fail "final rename failure changed the top-level config"
for stage in "$ADBYBY_DNSMASQ_AD_DIR"/.adbyby-config.*; do
	[ ! -e "$stage" ] && [ ! -L "$stage" ] || fail "successful publication rollback leaked its private backup directory"
done
for stage in "$test_root"/.adbyby-dnsmasq.*; do
	[ ! -e "$stage" ] && [ ! -L "$stage" ] || fail "successful publication rollback leaked its top-level backup directory"
done

# A rollback failure must retain the exact previous file and private recovery
# directories instead of deleting the only remaining copy of the old state.
rollback_failure_backup="$adbyby_dnsmasq_stage_dir/06-dnsmasq.esc.previous"
rollback_failure=1
publish_failure=1
mv()
{
	if [ "$publish_failure" = "1" ] && [ "$3" = "$publish_failure_target" ]; then
		publish_failure=0
		return 1
	fi
	if [ "$rollback_failure" = "1" ] && [ "$2" = "$rollback_failure_backup" ]; then
		rollback_failure=0
		return 1
	fi
	command mv "$@"
}
publish_failure_target="$ADBYBY_DNSMASQ_AD_DIR/07-dnsmasq.black"
if add_dns; then fail "publication with an injected rollback failure was accepted"; fi
unset -f mv
[ -d "$adbyby_dnsmasq_stage_dir" ] || fail "incomplete rollback discarded its fragment recovery directory"
[ -d "$adbyby_dnsmasq_hosts_stage_dir" ] || fail "incomplete rollback discarded its top-level recovery directory"
[ -f "$rollback_failure_backup" ] && [ ! -L "$rollback_failure_backup" ] || fail "incomplete rollback did not retain the escaped-fragment backup"
[ "$(cat "$rollback_failure_backup")" = "$transaction_esc_before" ] || fail "retained rollback backup does not contain the previous escaped fragment"
[ "$(cat "$ADBYBY_DNSMASQ_AD_DIR/06-dnsmasq.esc")" != "$transaction_esc_before" ] || fail "rollback fault injection did not leave the published fragment for recovery"
[ -f "$adbyby_dnsmasq_hosts_stage_dir/dnsmasq.conf.previous" ] || fail "incomplete rollback discarded the top-level config snapshot"
[ "$(cat "$adbyby_dnsmasq_hosts_stage_dir/dnsmasq.conf.previous")" = "$transaction_hosts_before" ] || fail "retained top-level snapshot does not match the previous config"

# Recover the deliberately incomplete rollback, then remove only its private
# stage directories before proceeding with the normal success-path assertions.
mv -f "$rollback_failure_backup" "$ADBYBY_DNSMASQ_AD_DIR/06-dnsmasq.esc" || fail "test cleanup could not restore retained escaped-fragment snapshot"
adbyby_discard_private_stage_dir "$adbyby_dnsmasq_hosts_stage_dir" || fail "test cleanup could not remove retained top-level recovery directory"
adbyby_discard_dnsmasq_stage "$adbyby_dnsmasq_stage_dir" || fail "test cleanup could not remove retained fragment recovery directory"

# The disabled-Douyin branch deletes a stale fragment. If a later WAN
# publish fails, restore the deleted file along with all changed fragments.
block_douyin=0
publish_failure_target="$WAN_FILE"
publish_failure=1
rollback_failure=0
mv()
{
	if [ "$publish_failure" = "1" ] && [ "$3" = "$publish_failure_target" ]; then
		publish_failure=0
		return 1
	fi
	command mv "$@"
}
if add_dns; then fail "WAN failure after Douyin removal was accepted"; fi
unset -f mv
[ -f "$ADBYBY_DNSMASQ_AD_DIR/08-dnsmasq.douyin" ] || fail "failed WAN publication did not restore the removed Douyin fragment"
[ "$(cat "$ADBYBY_DNSMASQ_AD_DIR/08-dnsmasq.douyin")" = "$transaction_douyin_before" ] || fail "Douyin deletion rollback restored the wrong content"
[ "$(cat "$ADBYBY_DNSMASQ_AD_DIR/06-dnsmasq.esc")" = "$transaction_esc_before" ] || fail "WAN failure after Douyin removal changed escaped rules"
[ "$(cat "$ADBYBY_DNSMASQ_AD_DIR/07-dnsmasq.black")" = "$transaction_black_before" ] || fail "WAN failure after Douyin removal changed blacklist rules"
[ "$(cat "$WAN_FILE")" = "$transaction_wan_before" ] || fail "WAN failure changed the prior WAN fragment"
[ "$(cat "$ADBYBY_HOSTS_CONFIG_FILE")" = "$transaction_hosts_before" ] || fail "WAN failure after Douyin removal changed top-level config"

# The same path may have been absent before the transaction. Rollback must
# preserve absence rather than inventing a stale Douyin output.
rm -f "$ADBYBY_DNSMASQ_AD_DIR/08-dnsmasq.douyin"
publish_failure=1
mv()
{
	if [ "$publish_failure" = "1" ] && [ "$3" = "$publish_failure_target" ]; then
		publish_failure=0
		return 1
	fi
	command mv "$@"
}
if add_dns; then fail "WAN failure with originally absent Douyin output was accepted"; fi
unset -f mv
[ ! -e "$ADBYBY_DNSMASQ_AD_DIR/08-dnsmasq.douyin" ] && [ ! -L "$ADBYBY_DNSMASQ_AD_DIR/08-dnsmasq.douyin" ] || fail "rollback recreated an originally absent Douyin fragment"
[ "$(cat "$ADBYBY_DNSMASQ_AD_DIR/06-dnsmasq.esc")" = "$transaction_esc_before" ] || fail "absent-Douyin rollback changed escaped rules"
[ "$(cat "$ADBYBY_DNSMASQ_AD_DIR/07-dnsmasq.black")" = "$transaction_black_before" ] || fail "absent-Douyin rollback changed blacklist rules"
[ "$(cat "$WAN_FILE")" = "$transaction_wan_before" ] || fail "absent-Douyin rollback changed WAN rules"
[ "$(cat "$ADBYBY_HOSTS_CONFIG_FILE")" = "$transaction_hosts_before" ] || fail "absent-Douyin rollback changed top-level config"
block_douyin=1

# Return to the normal successful state for the remaining output checks.
add_dns || fail "valid DNSMasq configuration could not be republished after rollback"
for stage in "$ADBYBY_DNSMASQ_AD_DIR"/.adbyby-config.*; do
	[ ! -e "$stage" ] && [ ! -L "$stage" ] || fail "private dnsmasq stage was not cleaned"
done
for stage in "$test_root"/.adbyby-dnsmasq.*; do
	[ ! -e "$stage" ] && [ ! -L "$stage" ] || fail "private top-level config stage was not cleaned"
done

echo "Adbyby DNSMasq symlink/hard-link-safe publication without mktemp: PASS"
