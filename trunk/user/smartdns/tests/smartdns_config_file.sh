#!/bin/sh
set -eu
HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
. "$HERE/../smartdns_config_file.sh"
. "$HERE/../smartdns_dnsmasq_config.sh"
if [ -n "${SMARTDNS_TEMP_TEST_ROOT:-}" ]; then
    T=$SMARTDNS_TEMP_TEST_ROOT
else
    T=$(mktemp -d "${TMPDIR:-/tmp}/smartdns-config-file.XXXXXX")
fi
[ -d "$T" ] && [ ! -L "$T" ] || { echo "invalid SmartDNS test temp root" >&2; exit 1; }
TEST_WHITELIST_LINK=0
TEST_BLACKLIST_LINK=0
cleanup()
{
    if [ "$TEST_WHITELIST_LINK" = 1 ] &&
       [ -L /tmp/whitelist.conf ] &&
       [ "$(readlink /tmp/whitelist.conf)" = "$T/whitelist-sentinel" ]; then
        rm -f /tmp/whitelist.conf
    fi
    if [ "$TEST_BLACKLIST_LINK" = 1 ] &&
       [ -L /tmp/blacklist.conf ] &&
       [ "$(readlink /tmp/blacklist.conf)" = "$T/blacklist-sentinel" ]; then
        rm -f /tmp/blacklist.conf
    fi
    rm -rf "$T"
}
trap cleanup 0
trap 'exit 1' HUP INT TERM
fail() { echo "SmartDNS atomic config regression: FAIL: $*" >&2; exit 1; }
pass() { echo "SmartDNS atomic config regression: PASS: $*"; }

if [ "${SMARTDNS_NO_MKTEMP:-0}" = 1 ]; then
    MKTEMP_CALLS=0
    mktemp() { MKTEMP_CALLS=$((MKTEMP_CALLS + 1)); return 127; }

    smartdns_temp_file_create "$T/result.conf" || fail "first private allocation failed"
    first=$SMARTDNS_TEMP_FILE
    smartdns_temp_file_create "$T/result.conf" || fail "second private allocation failed"
    second=$SMARTDNS_TEMP_FILE
    [ "$first" != "$second" ] || fail "allocator reused a path"
    first_dir=${first%/*}
    [ "${first_dir%/*}" = "$T" ] || fail "stage dir is not beside target"
    [ "$(stat -c '%a' "$first_dir")" = 700 ] || fail "private directory mode is not 0700"
    [ "$(stat -c '%a' "$first")" = 600 ] || fail "private file mode is not 0600"
    smartdns_temp_file_cleanup "$first" || fail "first temp cleanup failed"
    smartdns_temp_file_cleanup "$second" || fail "second temp cleanup failed"

    src="$T/no-mktemp.source"
    dst="$T/no-mktemp.conf"
    printf 'server-name router\ncache-size 4096\nserver-name router\n' > "$src"
    printf 'previous-good-config\n' > "$dst"
    smartdns_config_publish_deduplicated "$src" "$dst" || fail "atomic publish failed"
    [ "$(cat "$dst")" = "$(printf 'server-name router\ncache-size 4096')" ] || fail "deduplicated result incorrect"
    [ "$(stat -c '%a' "$dst")" = 644 ] || fail "published config mode is not 0644"

    printf '%s\n' last-good > "$dst"
    awk() { printf '%s\n' partial; return 37; }
    if smartdns_config_publish_deduplicated "$src" "$dst"; then fail "AWK failure accepted"; else status=$?; fi
    unset -f awk
    [ "$status" -eq 37 ] || fail "AWK status changed"
    [ "$(cat "$dst")" = last-good ] || fail "AWK failure damaged live config"

    mv() { return 41; }
    if smartdns_config_publish_deduplicated "$src" "$dst"; then fail "rename failure accepted"; else status=$?; fi
    unset -f mv
    [ "$status" -eq 41 ] || fail "rename status changed"
    [ "$(cat "$dst")" = last-good ] || fail "rename failure damaged live config"
    for temp_dir in "$T"/.result.conf.tmp.* "$T"/.no-mktemp.conf.tmp.*; do
        [ ! -e "$temp_dir" ] && [ ! -L "$temp_dir" ] || fail "staging directory leaked"
    done
    [ "$MKTEMP_CALLS" -eq 0 ] || fail "mktemp command was invoked"
    pass "firmware temp allocator works with mktemp disabled"
    exit 0
fi

sed -n '/^Get_sdns_conf () {/,/^}/p' "$HERE/../smartdns.sh" > "$T/smartdns_generators.sh"
sed -n '/^Get_sdnse_conf () {/,/^}/p' "$HERE/../smartdns.sh" >> "$T/smartdns_generators.sh"
[ -s "$T/smartdns_generators.sh" ] || fail "SmartDNS generator extraction failed"
. "$T/smartdns_generators.sh"

# The full base generator must not return success after a middle append
# fails: the previous unchecked echoes let a later successful command hide it.
smartdns_nvram_read_checked() {
    [ "$#" -eq 1 ] && [ "$1" = "sdns_staticnum_x" ] || return 90
    smartdns_nvram_value=0
    return 0
}
sdns_name=router
sdns_port=6053
sdns_address=0
sdns_ns=0
sdns_ipset=0
sdns_speed=0
sdns_as=0
sdns_ipv6_server=0
sdns_tcp_server=0
sdns_cache=4096
sdns_rr_ttl=60
sdns_rr_ttl_min=1
sdns_rr_ttl_max=86400
sdns_tcp_idle_time=300
sdns_rr_ttl_reply_max=3600
sdns_max_reply_ip_num=16
sdns_exp_ttl=600
sdns_exp_ttl_max=60
sdns_exp_prefetch_time=30
sdns_force_qtype_soa=0
sdns_speed_mode=ping,tcp:80
sdns_ip_change=0
sdns_ip_change_time=0
sdns_dualstack_ip_allow_force_aaaa=0
sdns_cache_persist=0
sdns_prefetch_domain=0
sdns_ipset_timeout=0
sdns_force_aaaa_soa=0
sdns_exp=0
sdns_adblock=0
sdns_white=0
sdns_black=0
sdnse_enable=0
# Reject line injection and malformed numeric NVRAM values before the
# staged base configuration is truncated or any directive is written.
expect_base_config_rejection()
{
    base_case=$1
    smartdns_tmp_Conf="$T/rejected-base.conf"
    printf '%s\n' 'previous-stage' > "$smartdns_tmp_Conf"
    if Get_sdns_conf; then
        fail "unsafe base NVRAM value was accepted: $base_case"
    else
        status=$?
    fi
    [ "$status" -ne 0 ] || fail "unsafe base value returned success: $base_case"
    [ "$(cat "$smartdns_tmp_Conf")" = previous-stage ] ||
        fail "unsafe base value truncated staging before validation: $base_case"
}
sdns_name=$(printf 'router\nbind :9999')
expect_base_config_rejection "server-name newline"
sdns_name=router
sdns_speed_mode=$(printf 'ping\nbind :9999')
expect_base_config_rejection "speed-check-mode newline"
sdns_speed_mode=ping,tcp:80
sdns_cache=$(printf '4096\ncache-size 999999')
expect_base_config_rejection "cache-size numeric injection"
sdns_cache=4096
pass "base SmartDNS NVRAM tokens and numeric directives reject line injection before staging"

# The dual-stack threshold is only emitted when selection is enabled. Keep
# legacy empty values accepted while disabled, but reject them when consumed.
sdns_ip_change_time=
sdns_ip_change=0
smartdns_tmp_Conf="$T/dualstack-disabled.conf"
Get_sdns_conf || fail "disabled dual-stack selection rejected a legacy empty threshold"
! grep -Fq 'dualstack-ip-selection-threshold' "$smartdns_tmp_Conf" ||
    fail "disabled dual-stack selection emitted an empty threshold"
sdns_ip_change=1
expect_base_config_rejection "enabled dual-stack empty threshold"
sdns_ip_change=0
sdns_ip_change_time=0

smartdns_echo_count=0
echo() {
    smartdns_echo_count=$((smartdns_echo_count + 1))
    [ "$smartdns_echo_count" -ne 5 ] || return 43
    command echo "$@"
}
smartdns_tmp_Conf="$T/base-config-failed.conf"
if Get_sdns_conf; then fail "base config generator hid a middle append failure"; else status=$?; fi
unset -f echo
[ "$status" -eq 43 ] || fail "base config generator changed the append error to $status"
[ "$smartdns_echo_count" -eq 5 ] || fail "base config generator continued after failed append"
[ "$(wc -l < "$smartdns_tmp_Conf")" -eq 4 ] || fail "base config generator wrote past the failed append"
! grep -Fq 'rr-ttl-min ' "$smartdns_tmp_Conf" || fail "directive after failed append was published"
pass "base config generator propagates the exact mid-file append failure"

# A full filesystem must be reported on the first base-config write too.
smartdns_tmp_Conf=/dev/full
if Get_sdns_conf; then fail "base config generator ignored /dev/full"; else status=$?; fi
[ "$status" -ne 0 ] || fail "base config /dev/full failure returned success"
pass "base config generator rejects an unwritable staged file"

# The SmartDNS web form persists sdnse_tcp_server. A leading-zero port is normalized
# before either listener directive is emitted.
sdnse_enable=1
sdnse_speed=0
sdnse_name=secondary_group
sdnse_address=0
sdnse_ns=0
sdnse_ipset=0
sdnse_as=0
sdnse_ipc=0
sdnse_cache=0
sdnse_ipv6_server=0
sdnse_tcp=0
sdnse_tcp_server=1
sdnse_port=05335
smartdns_tmp_Conf="$T/secondary-valid.conf"
: > "$smartdns_tmp_Conf"
Get_sdnse_conf || fail "valid secondary listener config was rejected"
grep -Fqx 'bind :5335 -group secondary_group' "$smartdns_tmp_Conf" ||
    fail "secondary UDP bind did not normalize port and group"
grep -Fqx 'bind-tcp :5335 -group secondary_group' "$smartdns_tmp_Conf" ||
    fail "sdnse_tcp_server=1 did not generate the secondary TCP listener"
pass "secondary listener uses the UI-backed sdnse_tcp_server NVRAM key"

# Invalid values are rejected before the first directive reaches the staged file.
expect_secondary_rejection()
{
    secondary_case=$1
    smartdns_tmp_Conf="$T/rejected-secondary.conf"
    : > "$smartdns_tmp_Conf"
    if Get_sdnse_conf; then
        fail "invalid secondary config was accepted: $secondary_case"
    else
        status=$?
    fi
    [ "$status" -ne 0 ] || fail "invalid secondary config returned success: $secondary_case"
    [ ! -s "$smartdns_tmp_Conf" ] ||
        fail "invalid secondary config wrote a partial directive: $secondary_case"
}
sdnse_port=65536
expect_secondary_rejection "port above 65535"
sdnse_port=5335
sdnse_name='secondary
bind-tcp :9999'
expect_secondary_rejection "newline in group name"
sdnse_name=secondary_group
sdnse_tcp_server='1
bind-tcp :9999'
expect_secondary_rejection "newline in TCP selector"
sdnse_tcp_server=1
sdnse_speed=2
expect_secondary_rejection "non-binary speed selector"
sdnse_speed=0
sdnse_enable=2
expect_secondary_rejection "non-binary enable selector"
sdnse_enable=1
sdnse_port=5335
sdnse_name=
sdnse_tcp_server=0
pass "invalid secondary selectors, ports and group tokens fail before config writes"

# Static upstream fields are also untrusted NVRAM tokens. Exercise the
# production generator with newlines in the endpoint, group and port.
STATIC_IP=
STATIC_PORT=default
STATIC_TYPE=udp
STATIC_NAMED=
smartdns_nvram_read_checked()
{
    case "$1" in
        sdns_staticnum_x) smartdns_nvram_value=1 ;;
        sdnss_enable_x0) smartdns_nvram_value=1 ;;
        sdnss_name_x0) smartdns_nvram_value=resolver ;;
        sdnss_ip_x0) smartdns_nvram_value=$STATIC_IP ;;
        sdnss_port_x0) smartdns_nvram_value=$STATIC_PORT ;;
        sdnss_type_x0) smartdns_nvram_value=$STATIC_TYPE ;;
        sdnss_ipc_x0) smartdns_nvram_value= ;;
        sdnss_named_x0) smartdns_nvram_value=$STATIC_NAMED ;;
        sdnss_non_x0) smartdns_nvram_value=0 ;;
        sdnss_ipset_x0) smartdns_nvram_value= ;;
        *) return 90 ;;
    esac
    return 0
}
expect_static_upstream_rejection()
{
    static_case=$1
    smartdns_tmp_Conf="$T/rejected-static.conf"
    : > "$smartdns_tmp_Conf"
    if Get_sdns_conf; then
        fail "unsafe static upstream token was accepted: $static_case"
    else
        status=$?
    fi
    [ "$status" -ne 0 ] || fail "unsafe static upstream token returned success: $static_case"
    ! grep -Fq 'bind :9999' "$smartdns_tmp_Conf" ||
        fail "static upstream injection emitted a daemon directive: $static_case"
}
STATIC_IP=$(printf '9.9.9.9\nbind :9999')
expect_static_upstream_rejection "upstream address newline"
STATIC_IP=9.9.9.9
STATIC_NAMED=$(printf 'trusted\nbind :9999')
expect_static_upstream_rejection "upstream group newline"
STATIC_NAMED=
STATIC_PORT=$(printf '53\nbind :9999')
expect_static_upstream_rejection "upstream port newline"
STATIC_PORT=default
smartdns_nvram_read_checked()
{
    [ "$#" -eq 1 ] && [ "$1" = "sdns_staticnum_x" ] || return 90
    smartdns_nvram_value=0
    return 0
}
pass "static SmartDNS upstream address, port and group reject line injection"

# The former fixed route include names were root-truncated in /tmp. Put
# symlinks there and prove the production generator writes only its private
# staging config, preserving both files behind the links.
for legacy_path in /tmp/whitelist.conf /tmp/blacklist.conf; do
    [ ! -e "$legacy_path" ] && [ ! -L "$legacy_path" ] ||
        fail "cannot safely run fixed-path symlink regression: $legacy_path already exists"
done
printf '%s\n' 'preserve-whitelist-sentinel' > "$T/whitelist-sentinel"
printf '%s\n' 'preserve-blacklist-sentinel' > "$T/blacklist-sentinel"
ln -s "$T/whitelist-sentinel" /tmp/whitelist.conf ||
    fail "could not create whitelist symlink fixture"
TEST_WHITELIST_LINK=1
ln -s "$T/blacklist-sentinel" /tmp/blacklist.conf ||
    fail "could not create blacklist symlink fixture"
TEST_BLACKLIST_LINK=1
printf '1.1.1.0/24\n2.2.2.0/24\n' > "$T/chnroute.txt"
chn_Route="$T/chnroute.txt"
sdns_white=1
sdns_black=1
smartdns_tmp_Conf="$T/inline-route-config.conf"
: > "$smartdns_tmp_Conf"
Get_sdns_conf || fail "route directives failed to append to private SmartDNS staging config"
grep -Fqx 'whitelist-ip 1.1.1.0/24' "$smartdns_tmp_Conf" ||
    fail "whitelist directive was not emitted inline"
grep -Fqx 'blacklist-ip 1.1.1.0/24' "$smartdns_tmp_Conf" ||
    fail "blacklist directive was not emitted inline"
! grep -Fq '/tmp/whitelist.conf' "$smartdns_tmp_Conf" ||
    fail "config retained the predictable whitelist include"
! grep -Fq '/tmp/blacklist.conf' "$smartdns_tmp_Conf" ||
    fail "config retained the predictable blacklist include"
[ "$(cat "$T/whitelist-sentinel")" = preserve-whitelist-sentinel ] ||
    fail "whitelist symlink target was modified"
[ "$(cat "$T/blacklist-sentinel")" = preserve-blacklist-sentinel ] ||
    fail "blacklist symlink target was modified"
[ -L /tmp/whitelist.conf ] && [ -L /tmp/blacklist.conf ] ||
    fail "route generator replaced a fixed-path symlink"
rm -f /tmp/whitelist.conf /tmp/blacklist.conf
TEST_WHITELIST_LINK=0
TEST_BLACKLIST_LINK=0
pass "SmartDNS route generation avoids predictable /tmp symlink clobbering"

sdns_white=0
sdns_black=0
chn_Route=
# A secondary listener write error must still propagate from the first write.
smartdns_tmp_Conf=/dev/full
[ -e "$smartdns_tmp_Conf" ] || fail "/dev/full is unavailable for write-failure injection"
if Get_sdnse_conf; then fail "failed secondary UDP bind write was ignored"; else status=$?; fi
[ "$status" -ne 0 ] || fail "secondary UDP bind write returned success"
pass "secondary UDP bind write failure propagates with TCP binding disabled"

# Also inject a failure on the second (TCP) line after UDP was written.
smartdns_tmp_Conf="$T/secondary-write-failure.conf"
: > "$smartdns_tmp_Conf"
sdnse_tcp_server=1
printf() {
    case "${2:-}" in
        "bind-tcp "*) return 39 ;;
    esac
    command printf "$@"
}
if Get_sdnse_conf; then fail "failed secondary TCP bind write was ignored"; else status=$?; fi
unset -f printf
[ "$status" -eq 39 ] || fail "secondary TCP bind status changed to $status"
grep -Fq 'bind :5335' "$smartdns_tmp_Conf" || fail "successful UDP bind was not retained"
! grep -Fq 'bind-tcp ' "$smartdns_tmp_Conf" || fail "failed TCP bind was published"
pass "secondary TCP bind failure propagates without a false directive"
SRC="$T/input.conf"
DST="$T/smartdns.conf"
printf 'server-name router\ncache-size 4096\nserver-name router\n' > "$SRC"
printf 'old-good-config\n' > "$DST"
smartdns_config_publish_deduplicated "$SRC" "$DST" || fail "valid deduplicated publication failed"
[ "$(cat "$DST")" = "$(printf 'server-name router\ncache-size 4096')" ] || fail "deduplicated content mismatch"
[ "$(stat -c '%a' "$DST")" = 644 ] || fail "published config mode is not 0644"
pass "successful publication is complete, deduplicated and mode-safe"

printf 'last-good-config\n' > "$DST"
cp "$DST" "$T/before-awk-failure"
mkdir "$T/failing-bin"
cat > "$T/failing-bin/awk" <<'AWK_FAIL'
#!/bin/sh
printf 'partial-output\n'
exit 37
AWK_FAIL
chmod 0700 "$T/failing-bin/awk"
old_path=$PATH
PATH="$T/failing-bin:$PATH"
export PATH
if smartdns_config_publish_deduplicated "$SRC" "$DST"; then fail "AWK failure was ignored"; else status=$?; fi
PATH=$old_path
export PATH
[ "$status" -eq 37 ] || fail "AWK status not propagated: $status"
cmp -s "$DST" "$T/before-awk-failure" || fail "AWK failure truncated the live config"
for tmp in "$T"/.smartdns.conf.tmp.*; do [ ! -e "$tmp" ] && [ ! -L "$tmp" ] || fail "AWK failure leaked staging directory"; done
pass "generator failure preserves last-good config and removes stage"

cp "$DST" "$T/before-mv-failure"
mv() { return 41; }
if smartdns_config_publish_deduplicated "$SRC" "$DST"; then fail "rename failure was ignored"; else status=$?; fi
unset -f mv
[ "$status" -eq 41 ] || fail "rename status not propagated: $status"
cmp -s "$DST" "$T/before-mv-failure" || fail "rename failure changed live config"
for tmp in "$T"/.smartdns.conf.tmp.*; do [ ! -e "$tmp" ] && [ ! -L "$tmp" ] || fail "rename failure leaked staging directory"; done
pass "rename failure preserves last-good config and cleans stage"

ln -s "$DST" "$T/source-link"
if smartdns_config_publish_deduplicated "$T/source-link" "$DST"; then fail "source symlink accepted"; fi
ln -s "$DST" "$T/destination-link"
if smartdns_config_publish_deduplicated "$SRC" "$T/destination-link"; then fail "destination symlink accepted"; fi
[ -L "$T/destination-link" ] || fail "destination symlink replaced"
mkdir "$T/directory-target"
if smartdns_config_publish_deduplicated "$SRC" "$T/directory-target"; then fail "directory destination accepted"; fi
if smartdns_config_publish_deduplicated "$T/missing-source" "$DST"; then fail "missing source accepted"; fi
pass "symlink, special-file and missing-source targets fail closed"

printf '%s\n' 'base-config' > "$DST"
printf '%s\n' '#comment' '' 'plain-rule' '  ' > "$T/extra.conf"
smartdns_config_append_filtered "$T/extra.conf" "$DST" || fail "optional config append failed"
[ "$(cat "$DST")" = "$(printf '%s\n' 'base-config' 'plain-rule' '  ')" ] || fail "filtered append content mismatch"
smartdns_config_append_filtered "$T/missing.conf" "$DST" || fail "missing optional config was not ignored"
pass "optional config append filters comments and empty lines"

printf '%s\n' 'staging-config' > "$T/stage.conf"
cp "$DST" "$T/live-before-append-error"
if smartdns_config_append_filtered "$T" "$T/stage.conf"; then fail "directory source was accepted"; fi
[ "$(cat "$T/stage.conf")" = "staging-config" ] || fail "invalid source changed staging file"
mkdir "$T/append-bin"
cat > "$T/append-bin/awk" <<'AWK_APPEND_FAIL'
#!/bin/sh
printf '%s\n' 'partial-rule'
exit 43
AWK_APPEND_FAIL
chmod 0700 "$T/append-bin/awk"
old_path=$PATH
PATH="$T/append-bin:$PATH"
export PATH
if smartdns_config_append_filtered "$T/extra.conf" "$T/stage.conf"; then fail "append AWK failure was ignored"; else status=$?; fi
PATH=$old_path
export PATH
[ "$status" -eq 43 ] || fail "append AWK failure status not propagated"
cmp -s "$DST" "$T/live-before-append-error" || fail "failed append changed the active config"
pass "append generator failure is propagated before publication"
echo "SmartDNS atomic configuration publication regression: PASS"
