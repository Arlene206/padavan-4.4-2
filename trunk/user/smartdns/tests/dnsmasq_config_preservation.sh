#!/bin/sh
set -eu
HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
. "$HERE/../smartdns_config_file.sh"
. "$HERE/../smartdns_dnsmasq_config.sh"
T=$(mktemp -d "${TMPDIR:-/tmp}/smartdns-dnsmasq.XXXXXX")
trap 'rm -rf "$T"' 0
trap 'exit 1' HUP INT TERM
fail() { echo "SmartDNS DNSMasq regression: FAIL: $*" >&2; exit 1; }
pass() { echo "SmartDNS DNSMasq regression: PASS: $*"; }
count_line() { grep -Fxc "$1" "$2" || :; }
write_managed_fixture() {
	cat > "$1" <<'CONFIG'
# user resolver settings
no-resolv
server=127.0.0.1#6053
port=0
# smartdns-managed-dnsmasq-begin
no-resolv
server=127.0.0.1#6053
port=0
# smartdns-managed-dnsmasq-end
# user tail
no-resolv-extra
http-port=0
CONFIG
}
F="$T/dnsmasq.conf"
write_managed_fixture "$F"
smartdns_dnsmasq_remove_saved_directives "$F" 1 6053 managed-v1 || fail "managed block cleanup failed"
[ "$(count_line no-resolv "$F")" -eq 1 ] || fail "user no-resolv directive was removed"
[ "$(count_line 'server=127.0.0.1#6053' "$F")" -eq 1 ] || fail "user upstream was removed"
[ "$(count_line port=0 "$F")" -eq 1 ] || fail "user port=0 was removed"
! grep -Fq 'smartdns-managed-dnsmasq-' "$F" || fail "managed markers remained"
grep -Fxq '# user tail' "$F" || fail "user tail was removed"
grep -Fxq 'no-resolv-extra' "$F" || fail "near-match directive was removed"
cp "$F" "$T/after-managed"
smartdns_dnsmasq_remove_saved_directives "$F" 1 6053 managed-v1 || fail "repeat managed cleanup failed"
cmp -s "$F" "$T/after-managed" || fail "managed cleanup is not idempotent"
pass "marked cleanup preserves user-owned exact directives and is idempotent"

cat > "$F" <<'CONFIG'
port=0
no-resolv
# smartdns-managed-dnsmasq-begin
port=0
# smartdns-managed-dnsmasq-end
server=127.0.0.1#53
CONFIG
smartdns_dnsmasq_remove_saved_directives "$F" 2 53 managed-v1 || fail "port 53 marked cleanup failed"
[ "$(count_line port=0 "$F")" -eq 1 ] || fail "user port=0 was removed for port 53"
grep -Fxq no-resolv "$F" || fail "unmanaged no-resolv was removed"
grep -Fxq 'server=127.0.0.1#53' "$F" || fail "unmanaged server directive was removed"
pass "port 53 marker cleanup leaves same-valued user directives intact"

cat > "$F" <<'CONFIG'
no-resolv
server=127.0.0.1#6053
port=0
# no-resolv
no-resolv-extra
server=127.0.0.1#60530
port=0 # user note
http-port=0
CONFIG
smartdns_dnsmasq_remove_saved_directives "$F" 1 6053 legacy || fail "legacy exact cleanup failed"
! grep -Fxq no-resolv "$F" || fail "legacy no-resolv remained"
! grep -Fxq 'server=127.0.0.1#6053' "$F" || fail "legacy upstream remained"
grep -Fxq '# no-resolv' "$F" || fail "legacy cleanup removed a comment"
grep -Fxq no-resolv-extra "$F" || fail "legacy cleanup removed a near match"
grep -Fxq 'server=127.0.0.1#60530' "$F" || fail "legacy cleanup removed another port"
grep -Fxq 'port=0' "$F" || fail "legacy cleanup removed port=0 for a non-53 port"
grep -Fxq 'port=0 # user note' "$F" || fail "legacy cleanup removed annotated port"
pass "upgrade cleanup removes only exact legacy directives"

cat > "$F" <<'CONFIG'
user-before
# smartdns-managed-dnsmasq-begin
no-resolv
user-after
CONFIG
cp "$F" "$T/bad-marker.before"
if smartdns_dnsmasq_remove_saved_directives "$F" 1 6053 managed-v1; then fail "incomplete managed block accepted"; fi
cmp -s "$F" "$T/bad-marker.before" || fail "incomplete block changed live config"
pass "malformed marker block fails closed"

ln -s "$F" "$T/config-link"
if smartdns_dnsmasq_remove_saved_directives "$T/config-link" 1 6053 managed-v1; then fail "symlink config accepted"; fi
[ -L "$T/config-link" ] || fail "symlink replaced"
cmp -s "$F" "$T/bad-marker.before" || fail "symlink target changed"
pass "symlink configuration is refused"

smartdns_dnsmasq_remove_saved_directives "$T/missing.conf" 1 6053 managed-v1 || fail "missing file was not a no-op"
pass "missing configuration is a safe no-op"

# AWK's END block must not replace an input/read failure with a successful
# no-match result. Exercise every preliminary scan using a failing awk shim.
mkdir "$T/failing-bin"
cat > "$T/failing-bin/awk" <<'AWK_FAIL'
#!/bin/sh
exit 37
AWK_FAIL
chmod 0700 "$T/failing-bin/awk"
saved_path=$PATH
PATH="$T/failing-bin:$PATH"
export PATH

cat > "$F" <<'CONFIG'
no-resolv
server=127.0.0.1#6053
# smartdns-managed-dnsmasq-begin
no-resolv
# smartdns-managed-dnsmasq-end
user-tail
CONFIG
cp "$F" "$T/awk-failure.before"
if smartdns_dnsmasq_remove_exact_directives "$F" no-resolv; then
	scan_status=0
else
	scan_status=$?
fi
[ "$scan_status" -eq 37 ] || fail "exact-directive scan failure status was masked: $scan_status"
cmp -s "$F" "$T/awk-failure.before" || fail "exact-directive scan failure changed live config"

if smartdns_dnsmasq_remove_managed_block "$F"; then
	scan_status=0
else
	scan_status=$?
fi
[ "$scan_status" -eq 37 ] || fail "managed-block scan failure status was masked: $scan_status"
cmp -s "$F" "$T/awk-failure.before" || fail "managed-block scan failure changed live config"

if smartdns_dnsmasq_publish_managed_block "$F" no-resolv; then
	scan_status=0
else
	scan_status=$?
fi
[ "$scan_status" -eq 37 ] || fail "managed-block publish scan failure status was masked: $scan_status"
cmp -s "$F" "$T/awk-failure.before" || fail "publish scan failure changed live config"

PATH=$saved_path
export PATH
pass "all DNSMasq preliminary AWK scan failures propagate without changing live config"

cat > "$F" <<'CONFIG'
# user resolver before SmartDNS
no-resolv
server=127.0.0.1#6053
port=0
# user resolver after SmartDNS
CONFIG
cp "$F" "$T/publish.before"
smartdns_dnsmasq_publish_managed_block "$F" no-resolv 'server=127.0.0.1#6053' port=0 || fail "atomic managed-block publication failed"
grep -Fxq '# smartdns-managed-dnsmasq-begin' "$F" || fail "managed begin marker missing"
grep -Fxq '# smartdns-managed-dnsmasq-end' "$F" || fail "managed end marker missing"
[ "$(grep -Fxc no-resolv "$F")" -eq 2 ] || fail "publisher replaced or dropped user resolver"
[ "$(grep -Fxc 'server=127.0.0.1#6053' "$F")" -eq 2 ] || fail "publisher replaced or dropped user upstream"
[ "$(grep -Fxc port=0 "$F")" -eq 2 ] || fail "publisher replaced or dropped user port directive"
smartdns_dnsmasq_remove_saved_directives "$F" 1 6053 managed-v1 || fail "published managed-block cleanup failed"
cmp -s "$F" "$T/publish.before" || fail "managed block cleanup did not restore exact original file"
pass "managed-block publication is atomic and preserves same-valued user directives"

# Preserve a user-owned final line that has no terminating LF. The publisher
# must separate the managed marker, and the normal stop path must still find it.
printf '%s' 'user-setting=keep' > "$F"
cp "$F" "$T/publish-no-final-lf.before"
smartdns_dnsmasq_publish_managed_block "$F" no-resolv || fail "unterminated config publication failed"
grep -Fxq 'user-setting=keep' "$F" || fail "unterminated user directive was joined to a marker"
grep -Fxq '# smartdns-managed-dnsmasq-begin' "$F" || fail "unterminated config marker was not placed on its own line"
smartdns_dnsmasq_remove_saved_directives "$F" 1 6053 managed-v1 || fail "unterminated config managed block was not removable"
! grep -Fq 'smartdns-managed-dnsmasq-' "$F" || fail "unterminated config cleanup left managed markers"
grep -Fxq 'user-setting=keep' "$F" || fail "unterminated user directive was lost during cleanup"
pass "unterminated user config line is separated from managed markers and remains removable"

# Failure while inspecting the source's final byte must abort before rename.
mkdir "$T/failing-tail-bin"
cat > "$T/failing-tail-bin/tail" <<'TAIL_FAIL'
#!/bin/sh
exit 47
TAIL_FAIL
chmod 0700 "$T/failing-tail-bin/tail"
printf '%s' 'user-setting=keep' > "$F"
cp "$F" "$T/publish-tail-failure.before"
saved_path=$PATH
PATH="$T/failing-tail-bin:$PATH"
export PATH
if smartdns_dnsmasq_publish_managed_block "$F" no-resolv; then fail "separator probe failure was ignored"; else status=$?; fi
PATH=$saved_path
export PATH
[ "$status" -eq 47 ] || fail "separator probe failure status changed to $status"
cmp -s "$F" "$T/publish-tail-failure.before" || fail "separator probe failure changed live config"
for tmp in "$F".tmp.*; do [ ! -e "$tmp" ] || fail "separator probe failure leaked a stage"; done
pass "separator inspection failure preserves original config and removes stage"


write_managed_fixture "$F"
cp "$F" "$T/publish-existing.before"
if smartdns_dnsmasq_publish_managed_block "$F" no-resolv; then fail "publisher accepted an existing marker block"; fi
cmp -s "$F" "$T/publish-existing.before" || fail "refused duplicate publication changed the file"
pass "duplicate or interrupted managed blocks fail closed"

write_managed_fixture "$F"
cp "$F" "$T/before-mv"
mv() { return 37; }
if smartdns_dnsmasq_remove_saved_directives "$F" 1 6053 managed-v1; then fail "rename failure ignored"; else status=$?; fi
unset -f mv
[ "$status" -eq 37 ] || fail "rename status not propagated"
cmp -s "$F" "$T/before-mv" || fail "rename failure modified live config"
for tmp in "$F".tmp.*; do [ ! -e "$tmp" ] || fail "temporary file leaked"; done
pass "rename failure preserves original config and cleans temporary file"

cat > "$F" <<'CONFIG'
user-before
user-after
CONFIG
cp "$F" "$T/publish-before-mv"
mv() { return 41; }
if smartdns_dnsmasq_publish_managed_block "$F" no-resolv; then fail "publish rename failure ignored"; else status=$?; fi
unset -f mv
[ "$status" -eq 41 ] || fail "publish rename status not propagated"
cmp -s "$F" "$T/publish-before-mv" || fail "failed publication changed live DNSMasq configuration"
for tmp in "$F".tmp.*; do [ ! -e "$tmp" ] || fail "publish leaked temporary file"; done
pass "failed managed-block publication leaves original config intact"

# Critical resolver mode/port reads must fail before any DNS state can be changed.
SMARTDNS_SOURCE="$HERE/../smartdns.sh"
sed -n '/^smartdns_nvram_read_checked()/,/^}/p' "$SMARTDNS_SOURCE" > "$T/startup-nvram-reader.sh"
[ -s "$T/startup-nvram-reader.sh" ] || fail "checked startup NVRAM reader missing"
. "$T/startup-nvram-reader.sh"
NVRAM_READ_FAIL_KEY=sdns_enable
NVRAM_READ_STATUS=51
nvram() {
    [ "${1:-}" = get_checked ] && [ "${2:-}" = "$NVRAM_READ_FAIL_KEY" ] || return 2
    return "$NVRAM_READ_STATUS"
}
logger() { printf '%s\n' "$*" >> "$T/startup-nvram.log"; }
: > "$T/startup-nvram.log"
if smartdns_nvram_read_checked sdns_enable; then
    fail "failed critical sdns_enable read was accepted"
else
    status=$?
fi
[ "$status" -eq 51 ] || fail "critical sdns_enable read status changed to $status"
grep -Fq 'Failed to read NVRAM key sdns_enable' "$T/startup-nvram.log" || fail "critical sdns_enable read failure was not logged"
NVRAM_READ_FAIL_KEY=sdns_port
NVRAM_READ_STATUS=52
if smartdns_nvram_read_checked sdns_port; then
    fail "failed critical sdns_port read was accepted"
else
    status=$?
fi
[ "$status" -eq 52 ] || fail "critical sdns_port read status changed to $status"
NVRAM_READ_FAIL_KEY=sdns_redirect
NVRAM_READ_STATUS=53
if smartdns_nvram_read_checked sdns_redirect; then
    fail "failed critical sdns_redirect read was accepted"
else
    status=$?
fi
[ "$status" -eq 53 ] || fail "critical sdns_redirect read status changed to $status"
NVRAM_READ_FAIL_KEY=sdnse_enable
NVRAM_READ_STATUS=54
if smartdns_nvram_read_checked sdnse_enable; then
    fail "failed secondary-resolver enable read was accepted"
else
    status=$?
fi
[ "$status" -eq 54 ] || fail "secondary-resolver enable read status changed to $status"
NVRAM_READ_FAIL_KEY=sdnse_port
NVRAM_READ_STATUS=55
if smartdns_nvram_read_checked sdnse_port; then
    fail "failed secondary-resolver port read was accepted"
else
    status=$?
fi
[ "$status" -eq 55 ] || fail "secondary-resolver port read status changed to $status"
pass "critical SmartDNS resolver NVRAM reads fail closed before lifecycle changes"

# Starting from disabled/empty must persist sdns_enable before touching a
# running daemon. A failed write leaves all runtime state untouched.
sed -n '/^Start_smartdns () {$/,/^}/p' "$SMARTDNS_SOURCE" > "$T/start-enable-preflight.sh"
[ -s "$T/start-enable-preflight.sh" ] || fail "Start_smartdns function missing"
. "$T/start-enable-preflight.sh"
NVRAM_SET_STATUS=37
PROCESS_STATE_CALLS=0
smartdns_process_state() {
    PROCESS_STATE_CALLS=$((PROCESS_STATE_CALLS + 1))
    return 2
}
nvram() {
    [ "${1:-} ${2:-}" = "set sdns_enable=1" ] || return 2
    return "$NVRAM_SET_STATUS"
}
for selector in 0 ''; do
    sdns_enable=$selector
    PROCESS_STATE_CALLS=0
    if Start_smartdns; then
        fail "failed sdns_enable write was accepted for selector '$selector'"
    else
        status=$?
    fi
    [ "$status" -eq 37 ] || fail "sdns_enable write status changed to $status"
    [ "$sdns_enable" = "$selector" ] || fail "failed sdns_enable write changed in-memory selector"
    [ "$PROCESS_STATE_CALLS" -eq 0 ] || fail "daemon state was inspected before enable persistence"
done
NVRAM_SET_STATUS=0
sdns_enable=0
sdns_redirected=0
PROCESS_STATE_CALLS=0
if Start_smartdns; then
    fail "unknown daemon state should abort the post-persistence probe"
else
    status=$?
fi
[ "$status" -eq 2 ] || fail "unknown daemon state returned $status instead of 2"
[ "$sdns_enable" = 1 ] || fail "successful enable write did not update in-memory selector"
[ "$PROCESS_STATE_CALLS" -eq 1 ] || fail "daemon state was not checked after successful persistence"
pass "SmartDNS enable selector is persisted before daemon lifecycle changes"

if grep -Fq '/usr/bin/adbyby.sh switch' "$SMARTDNS_SOURCE"; then
    fail "SmartDNS dispatched an unsupported Adbyby switch action"
fi
{
    sed -n '/^smartdns_named_process_state()/,/^}/p' "$HERE/../smartdns_process_lifecycle.sh"
    sed -n '/^smartdns_nvram_read_checked()/,/^}/p' "$SMARTDNS_SOURCE"
    sed -n '/^Change_adbyby () {$/,/^}/p' "$SMARTDNS_SOURCE"
} > "$T/change-adbyby.sh"
[ -s "$T/change-adbyby.sh" ] || fail "Change_adbyby helper missing"
. "$T/change-adbyby.sh"
NVRAM_ADDBYBY_VALUE=1
NVRAM_SET_STATUS=37
NVRAM_READ_FAIL_KEY=
NVRAM_READ_STATUS=41
NVRAM_WRITE_LOG="$T/adbyby-writes.log"
: > "$NVRAM_WRITE_LOG"
pidof() { [ "${1:-}" = adbyby ] || return 1; printf '123\n'; }
nvram() {
    case "${1:-} ${2:-}" in
        "get_checked adbyby_enable")
            [ "$NVRAM_READ_FAIL_KEY" != adbyby_enable ] || return "$NVRAM_READ_STATUS"
            printf '1\n'
            ;;
        "get_checked adbyby_add")
            [ "$NVRAM_READ_FAIL_KEY" != adbyby_add ] || return "$NVRAM_READ_STATUS"
            printf '%s\n' "$NVRAM_ADDBYBY_VALUE"
            ;;
        "set adbyby_add=0"|"set adbyby_add=1")
            printf '%s\n' "$1 $2" >> "$NVRAM_WRITE_LOG"
            return "$NVRAM_SET_STATUS"
            ;;
        *) return 2 ;;
    esac
}
logger() { printf '%s\n' "$*" >> "$T/adbyby.log"; }

# Failed service-enabled reads must abort both ownership transitions.
: > "$T/adbyby.log"
NVRAM_SET_STATUS=0
NVRAM_READ_FAIL_KEY=adbyby_enable
NVRAM_READ_STATUS=41
sdns_enable=0
hosts_type=SmartDNS
action=start
if Change_adbyby; then
    fail "failed adbyby_enable read was accepted"
else
    status=$?
fi
[ "$status" -eq 41 ] || fail "adbyby_enable read error changed status to $status"
[ "$hosts_type" = SmartDNS ] || fail "adbyby_enable read failure changed active host mode"
[ "$NVRAM_ADDBYBY_VALUE" = 1 ] || fail "adbyby_enable read failure changed persistent state"
[ ! -s "$NVRAM_WRITE_LOG" ] || fail "adbyby_enable read failure attempted a persistent write"
grep -Fq 'Failed to read NVRAM key adbyby_enable' "$T/adbyby.log" || fail "adbyby_enable read failure was not logged"

# SmartDNS -> DNSMasq must not treat an unreadable adbyby_add as disabled.
: > "$T/adbyby.log"
: > "$NVRAM_WRITE_LOG"
NVRAM_READ_FAIL_KEY=adbyby_add
NVRAM_READ_STATUS=42
sdns_enable=0
hosts_type=SmartDNS
action=start
if Change_adbyby; then
    fail "failed adbyby_add read was accepted for DNSMasq transition"
else
    status=$?
fi
[ "$status" -eq 42 ] || fail "SmartDNS-to-DNSMasq read error changed status to $status"
[ "$hosts_type" = SmartDNS ] || fail "adbyby_add read failure changed active host mode"
[ "$NVRAM_ADDBYBY_VALUE" = 1 ] || fail "adbyby_add read failure changed persistent state"
[ ! -s "$NVRAM_WRITE_LOG" ] || fail "adbyby_add read failure attempted a persistent write"

# DNSMasq -> SmartDNS must also refuse an unreadable adbyby_add decision.
: > "$T/adbyby.log"
: > "$NVRAM_WRITE_LOG"
NVRAM_READ_STATUS=43
sdns_enable=1
hosts_type=dnsmasq
sdns_port=6053
sdns_redirect=0
action=start
if Change_adbyby; then
    fail "failed adbyby_add read was accepted for SmartDNS transition"
else
    status=$?
fi
[ "$status" -eq 43 ] || fail "DNSMasq-to-SmartDNS read error changed status to $status"
[ "$hosts_type" = dnsmasq ] || fail "reverse adbyby_add read failure changed active host mode"
[ "$NVRAM_ADDBYBY_VALUE" = 1 ] || fail "reverse adbyby_add read failure changed persistent state"
[ ! -s "$NVRAM_WRITE_LOG" ] || fail "reverse adbyby_add read failure attempted a persistent write"
pass "Adbyby NVRAM read failures preserve both DNS ownership targets and propagate status"

# A failed persistent write must likewise leave the active in-memory owner unchanged.
: > "$T/adbyby.log"
: > "$NVRAM_WRITE_LOG"
NVRAM_READ_FAIL_KEY=
NVRAM_SET_STATUS=37
NVRAM_ADDBYBY_VALUE=1
sdns_enable=0
hosts_type=SmartDNS
action=start
if Change_adbyby; then
    fail "failed SmartDNS-to-DNSMasq NVRAM transition was accepted"
else
    status=$?
fi
[ "$status" -eq 37 ] || fail "SmartDNS-to-DNSMasq NVRAM status changed to $status"
[ "$hosts_type" = SmartDNS ] || fail "failed DNSMasq transition changed active host mode"
[ "$NVRAM_ADDBYBY_VALUE" = 1 ] || fail "failed DNSMasq transition changed mock persistent value"
grep -Fq 'Failed to persist adbyby_add=0' "$T/adbyby.log" || fail "DNSMasq transition failure was not logged"
! grep -Fq 'DNS 去广告规则:' "$T/adbyby.log" || fail "failed DNSMasq transition was reported as successful"

: > "$T/adbyby.log"
: > "$NVRAM_WRITE_LOG"
NVRAM_ADDBYBY_VALUE=0
sdns_enable=1
hosts_type=dnsmasq
sdns_port=6053
sdns_redirect=2
if Change_adbyby; then
    fail "failed DNSMasq-to-SmartDNS NVRAM transition was accepted"
else
    status=$?
fi
[ "$status" -eq 37 ] || fail "SmartDNS transition NVRAM status changed to $status"
[ "$hosts_type" = dnsmasq ] || fail "failed SmartDNS transition changed active host mode"
[ "$NVRAM_ADDBYBY_VALUE" = 0 ] || fail "failed SmartDNS transition changed mock persistent value"
grep -Fq 'Failed to persist adbyby_add=1' "$T/adbyby.log" || fail "SmartDNS transition failure was not logged"
! grep -Fq 'DNS 去广告规则:' "$T/adbyby.log" || fail "failed SmartDNS transition was reported as successful"
pass "Adbyby NVRAM write failures preserve the active DNS target and propagate status"
pass "SmartDNS does not dispatch unsupported Adbyby switch action"


# Contract-test the actual SmartDNS and Adbyby helpers against one DNSMasq file.
# Adbyby's conf-dir/addn-hosts outputs remain DNSMasq-owned; SmartDNS's own
# adblock input is a separate SmartDNS config file, not an import of Adbyby data.
SMARTDNS_SOURCE="$HERE/../smartdns.sh"
ADBYBY_SOURCE="$HERE/../../adbyby/adbyby.sh"
{
    sed -n '/^smartdns_named_process_state()/,/^}/p' "$HERE/../smartdns_process_lifecycle.sh"
    sed -n '/^smartdns_nvram_read_checked()/,/^}/p' "$SMARTDNS_SOURCE"
    sed -n '/^Change_adbyby () {$/,/^}/p' "$SMARTDNS_SOURCE"
    sed -n '/^Change_dnsmasq () {$/,/^}/p' "$SMARTDNS_SOURCE"
    sed -n '/^Get_sdnse_conf () {$/,/^}/p' "$SMARTDNS_SOURCE"
    sed -n '/^Get_sdns_conf () {$/,/^}/p' "$SMARTDNS_SOURCE"
} > "$T/runtime-owner-functions.sh"
[ -s "$T/runtime-owner-functions.sh" ] || fail "SmartDNS runtime ownership functions missing"
{
    sed -n '/^adbyby_create_private_stage_dir()/,/^}/p' "$ADBYBY_SOURCE"
    sed -n '/^adbyby_discard_private_stage_dir()/,/^}/p' "$ADBYBY_SOURCE"
    sed -n '/^adbyby_remove_generated_hosts_config()/,/^}/p' "$ADBYBY_SOURCE"
    sed -n '/^adbyby_dnsmasq_output_is_replaceable()/,/^}/p' "$ADBYBY_SOURCE"
    sed -n '/^adbyby_publish_dnsmasq_stage()/,/^}/p' "$ADBYBY_SOURCE"
    sed -n '/^adbyby_discard_dnsmasq_stage()/,/^}/p' "$ADBYBY_SOURCE"
    sed -n '/^adbyby_backup_dnsmasq_target()/,/^}/p' "$ADBYBY_SOURCE"
    sed -n '/^adbyby_restore_dnsmasq_target()/,/^}/p' "$ADBYBY_SOURCE"
    sed -n '/^adbyby_rollback_dnsmasq_publication()/,/^}/p' "$ADBYBY_SOURCE"
    sed -n '/^add_dns()/,/^}/p' "$ADBYBY_SOURCE"
    sed -n '/^hosts_ads()/,/^}/p' "$ADBYBY_SOURCE"
} > "$T/adbyby-runtime-functions.sh"
[ -s "$T/adbyby-runtime-functions.sh" ] || fail "Adbyby runtime host functions missing"
. "$T/runtime-owner-functions.sh"
. "$T/adbyby-runtime-functions.sh"

dnsmasq_Conf="$T/runtime-dnsmasq.conf"
smartdns_tmp_Conf="$T/runtime-smartdns.conf"
PROG_PATH="$T/adbyby"
ADBYBY_DNSMASQ_AD_DIR="$T/dnsmasq-adbyby.d"
ADBYBY_ANTI_AD_FILE="$ADBYBY_DNSMASQ_AD_DIR/anti-ad-for-dnsmasq.conf"
WAN_FILE="$ADBYBY_DNSMASQ_AD_DIR/03-adbyby-ipset.conf"
ADBYBY_HOSTS_CONFIG_FILE="$dnsmasq_Conf"
mkdir -p "$PROG_PATH" "$ADBYBY_DNSMASQ_AD_DIR"
cat > "$dnsmasq_Conf" <<CONFIG
# operator-owned resolver configuration
conf-dir=$ADBYBY_DNSMASQ_AD_DIR
addn-hosts=/etc/storage/custom-hosts
CONFIG
adbyby_prepare_hosts_transaction() {
    mkdir -p "$PROG_PATH" || return 1
    printf '%s\n' '192.0.2.44 ads.example.test' > "$PROG_PATH/hosts" || return 1
}
adbyby_hosts_cache_is_usable() { return 1; }
anti_ad() {
    printf '%s\n' 'address=/anti-ad.example.test/0.0.0.0' > "$ADBYBY_ANTI_AD_FILE"
}

NVRAM_ADDBYBY_VALUE=1
NVRAM_SET_STATUS=0
NVRAM_REDIRECT_VALUE=1
NVRAM_REDIRECT_SET_STATUS=0
pidof() { [ "${1:-}" = adbyby ] || return 1; printf '123\n'; }
nvram() {
    case "${1:-} ${2:-}" in
        "get_checked adbyby_enable"|"get adbyby_enable") printf '1\n' ;;
        "get_checked adbyby_add"|"get adbyby_add") printf '%s\n' "$NVRAM_ADDBYBY_VALUE" ;;
        "get hosts_ad") printf '1\n' ;;
        "get block_ios") printf '1\n' ;;
        "get block_douyin") printf '1\n' ;;
        "get_checked sdns_staticnum_x"|"get sdns_staticnum_x") printf '0\n' ;;
        "set sdns_redirect=0")
            [ "$NVRAM_REDIRECT_SET_STATUS" -eq 0 ] || return "$NVRAM_REDIRECT_SET_STATUS"
            NVRAM_REDIRECT_VALUE=0
            ;;
        "set adbyby_add=0")
            [ "$NVRAM_SET_STATUS" -eq 0 ] || return "$NVRAM_SET_STATUS"
            NVRAM_ADDBYBY_VALUE=0
            ;;
        "set adbyby_add=1")
            [ "$NVRAM_SET_STATUS" -eq 0 ] || return "$NVRAM_SET_STATUS"
            NVRAM_ADDBYBY_VALUE=1
            ;;
        set\ adbyby_hostsad=*) return 0 ;;
        *) return 2 ;;
    esac
}
logger() { :; }

# Run Adbyby's real DNS generator against an isolated runtime config directory.
printf '%s\n' 'tracker.example.test' '# ignored' > "$PROG_PATH/adesc.conf"
printf '%s\n' 'blocked.example.test' > "$PROG_PATH/adblack.conf"
printf '%s\n' 'wan.example.test' > "$PROG_PATH/adhost.conf"
wan_mode=1
add_dns || fail "Adbyby did not publish its DNSMasq rule fragments"
grep -Fxq "conf-dir=$ADBYBY_DNSMASQ_AD_DIR" "$dnsmasq_Conf" ||
    fail "Adbyby DNSMasq conf-dir reference missing"
grep -Fxq 'ipset=/tracker.example.test/adbyby_esc' "$ADBYBY_DNSMASQ_AD_DIR/06-dnsmasq.esc" ||
    fail "Adbyby escape-domain fragment was not generated"
grep -Fxq 'address=/blocked.example.test/0.0.0.0' "$ADBYBY_DNSMASQ_AD_DIR/07-dnsmasq.black" ||
    fail "Adbyby block-domain fragment was not generated"
grep -Fxq 'address=/mesu.apple.com/0.0.0.0' "$ADBYBY_DNSMASQ_AD_DIR/07-dnsmasq.black" ||
    fail "Adbyby optional iOS block rule was not generated"
for domain in api.amemv.com .snssdk.com .douyin.com; do
    grep -Fxq "address=/$domain/0.0.0.0" "$ADBYBY_DNSMASQ_AD_DIR/08-dnsmasq.douyin" ||
        fail "Adbyby optional Douyin rule was not generated: $domain"
done
grep -Fxq 'address=/anti-ad.example.test/0.0.0.0' "$ADBYBY_ANTI_AD_FILE" ||
    fail "Adbyby anti-AD fragment was not generated"
grep -Fxq 'ipset=/wan.example.test/adbyby_wan' "$WAN_FILE" ||
    fail "Adbyby WAN ipset fragment was not generated"
pass "Adbyby add_dns publishes actual DNSMasq fragments and conf-dir consumer"

# Produce the same host-file reference used by Adbyby's real hosts_ads()
# function, then verify the DNSMasq host-file consumer.
hosts_ads || fail "Adbyby did not publish its generated hosts file reference"
grep -Fxq "conf-dir=$ADBYBY_DNSMASQ_AD_DIR" "$dnsmasq_Conf" ||
    fail "Adbyby DNSMasq conf-dir reference missing after host publication"
grep -Fxq "addn-hosts=$PROG_PATH/hosts" "$dnsmasq_Conf" ||
    fail "Adbyby generated addn-hosts reference missing"
grep -Fxq '192.0.2.44 ads.example.test' "$PROG_PATH/hosts" ||
    fail "Adbyby generated hosts file was not materialized"

# Port-53 mode must persist redirect normalization before touching DNSMasq.
# A failed NVRAM write cannot be treated as a successful local-only update.
dnsmasq_Conf="$T/redirect-normalization.conf"
cp "$T/runtime-dnsmasq.conf" "$dnsmasq_Conf"
cp "$dnsmasq_Conf" "$T/redirect-normalization.before"
sdns_port=53
sdns_redirect=1
NVRAM_REDIRECT_VALUE=1
NVRAM_REDIRECT_SET_STATUS=37
if Change_dnsmasq start; then
    fail "failed sdns_redirect normalization write was accepted"
else
    redirect_status=$?
fi
[ "$redirect_status" -eq 37 ] || fail "sdns_redirect write status changed to $redirect_status"
[ "$sdns_redirect" = 1 ] || fail "failed NVRAM write changed the in-memory redirect selector"
[ "$NVRAM_REDIRECT_VALUE" = 1 ] || fail "failed NVRAM write changed persisted redirect state"
cmp -s "$dnsmasq_Conf" "$T/redirect-normalization.before" ||
    fail "failed sdns_redirect write changed live DNSMasq configuration"
for tmp in "$dnsmasq_Conf".tmp.*; do
    [ ! -e "$tmp" ] || fail "failed redirect normalization leaked a staged DNSMasq file"
done
NVRAM_REDIRECT_SET_STATUS=0
Change_dnsmasq start || fail "successful port-53 redirect normalization failed"
[ "$sdns_redirect" = 0 ] || fail "successful redirect normalization did not update local state"
[ "$NVRAM_REDIRECT_VALUE" = 0 ] || fail "successful redirect normalization was not persisted"
grep -Fxq 'port=0' "$dnsmasq_Conf" ||
    fail "successful port-53 normalization did not publish the DNSMasq listener marker"
dnsmasq_Conf="$T/runtime-dnsmasq.conf"
pass "port-53 DNS redirect normalization fails closed on NVRAM write errors"

# SmartDNS as a non-53 upstream leaves DNSMasq as the request front end.
# Therefore DNSMasq must continue consuming the real Adbyby conf-dir and hosts file.
NVRAM_ADDBYBY_VALUE=0
hosts_type=dnsmasq
sdns_enable=1
sdns_port=6053
sdns_redirect=1
sdnse_enable=0
action=start
Change_adbyby || fail "DNSMasq-front-end SmartDNS transition failed"
[ "$hosts_type" = dnsmasq ] || fail "alternate-port SmartDNS incorrectly transferred Adbyby ownership"
[ "$NVRAM_ADDBYBY_VALUE" = 0 ] || fail "alternate-port SmartDNS changed adbyby_add while DNSMasq remained active"
Change_dnsmasq start || fail "alternate-port SmartDNS upstream configuration failed"
grep -Fxq 'no-resolv' "$dnsmasq_Conf" ||
    fail "alternate-port SmartDNS did not disable the inherited DNSMasq upstream list"
grep -Fxq 'server=127.0.0.1#6053' "$dnsmasq_Conf" ||
    fail "alternate-port SmartDNS upstream was not published"
! grep -Fxq 'port=0' "$dnsmasq_Conf" ||
    fail "alternate-port SmartDNS disabled DNSMasq's DNS listener"
grep -Fxq "conf-dir=$ADBYBY_DNSMASQ_AD_DIR" "$dnsmasq_Conf" ||
    fail "alternate-port SmartDNS removed the Adbyby conf-dir consumer"
grep -Fxq "addn-hosts=$PROG_PATH/hosts" "$dnsmasq_Conf" ||
    fail "alternate-port SmartDNS removed the Adbyby hosts consumer"
grep -Fxq 'ipset=/tracker.example.test/adbyby_esc' "$ADBYBY_DNSMASQ_AD_DIR/06-dnsmasq.esc" ||
    fail "alternate-port SmartDNS lost the Adbyby DNS fragment"
smartdns_state_saved=1
smartdns_state_version=managed-v1
sdns_redirected=1
sdns_ported=6053
sdns_enable=0
sdns_port=6053
action=stop
Change_dnsmasq stop || fail "alternate-port SmartDNS upstream cleanup failed"
[ "$hosts_type" = dnsmasq ] || fail "alternate-port SmartDNS stop changed the DNSMasq owner"
! grep -Fxq 'no-resolv' "$dnsmasq_Conf" ||
    fail "alternate-port SmartDNS left no-resolv after stop"
! grep -Fxq 'server=127.0.0.1#6053' "$dnsmasq_Conf" ||
    fail "alternate-port SmartDNS left its managed upstream after stop"
grep -Fxq "conf-dir=$ADBYBY_DNSMASQ_AD_DIR" "$dnsmasq_Conf" ||
    fail "alternate-port SmartDNS cleanup removed Adbyby DNS fragments"
grep -Fxq "addn-hosts=$PROG_PATH/hosts" "$dnsmasq_Conf" ||
    fail "alternate-port SmartDNS cleanup removed Adbyby hosts data"
pass "Alternate-port SmartDNS keeps DNSMasq Adbyby rules active across both ownership directions"

# SmartDNS -> DNSMasq: stop removes only SmartDNS's marked port=0 override,
# then Change_adbyby changes the saved target flag. Adbyby-owned DNSMasq
# files and host references must remain available to the restored resolver.
smartdns_dnsmasq_publish_managed_block "$dnsmasq_Conf" port=0 ||
    fail "could not install SmartDNS port-53 ownership marker"
smartdns_state_saved=1
smartdns_state_version=managed-v1
NVRAM_READ_FAIL_KEY=
NVRAM_READ_STATUS=0
NVRAM_SET_STATUS=0
NVRAM_ADDBYBY_VALUE=1
sdns_redirected=0
sdns_ported=53
sdns_enable=0
sdns_port=53
sdns_redirect=0
sdnse_enable=0
hosts_type=SmartDNS
action=stop
Change_dnsmasq stop || fail "SmartDNS -> DNSMasq resolver restoration failed"
Change_adbyby || fail "SmartDNS -> DNSMasq Adbyby target transition failed"
[ "$hosts_type" = dnsmasq ] || fail "SmartDNS -> DNSMasq transition did not update hosts_type (value=$hosts_type, adbyby_add=$NVRAM_ADDBYBY_VALUE, set_status=$NVRAM_SET_STATUS, read_fail=$NVRAM_READ_FAIL_KEY)"
[ "$NVRAM_ADDBYBY_VALUE" = 0 ] || fail "SmartDNS -> DNSMasq transition did not persist adbyby_add=0"
! grep -Fxq 'port=0' "$dnsmasq_Conf" ||
    fail "SmartDNS port=0 override remained after returning ownership to DNSMasq"
! grep -Fq 'smartdns-managed-dnsmasq-' "$dnsmasq_Conf" ||
    fail "SmartDNS managed markers remained after resolver restoration"
grep -Fxq "conf-dir=$ADBYBY_DNSMASQ_AD_DIR" "$dnsmasq_Conf" ||
    fail "SmartDNS cleanup removed Adbyby's DNSMasq conf-dir"
grep -Fxq "addn-hosts=$PROG_PATH/hosts" "$dnsmasq_Conf" ||
    fail "SmartDNS cleanup removed Adbyby's generated hosts reference"

# DNSMasq -> SmartDNS: the inverse transition persists adbyby_add=1 and adds
# port=0 when SmartDNS owns port 53. The DNSMasq-only Adbyby directives remain
# stored but are not imported into SmartDNS's generated configuration.
NVRAM_ADDBYBY_VALUE=0
hosts_type=dnsmasq
sdns_enable=1
sdns_port=53
sdns_redirect=0
sdnse_enable=0
action=start
Change_adbyby || fail "DNSMasq -> SmartDNS Adbyby target transition failed"
[ "$hosts_type" = SmartDNS ] || fail "DNSMasq -> SmartDNS transition did not update hosts_type"
[ "$NVRAM_ADDBYBY_VALUE" = 1 ] || fail "DNSMasq -> SmartDNS transition did not persist adbyby_add=1"
Change_dnsmasq start || fail "DNSMasq -> SmartDNS resolver takeover failed"
grep -Fxq 'port=0' "$dnsmasq_Conf" ||
    fail "DNSMasq did not disable its DNS listener for SmartDNS port 53"
grep -Fxq "conf-dir=$ADBYBY_DNSMASQ_AD_DIR" "$dnsmasq_Conf" ||
    fail "SmartDNS takeover unexpectedly removed DNSMasq Adbyby fragments"
grep -Fxq "addn-hosts=$PROG_PATH/hosts" "$dnsmasq_Conf" ||
    fail "SmartDNS takeover unexpectedly removed Adbyby host reference"

# Exercise the real SmartDNS config generator: its optional anti-ad input is
# /tmp/anti-ad-for-smartdns.conf, not the Adbyby hosts/DNSMasq fragment paths.
sdns_name=contract-test
sdns_address=0
sdns_ns=0
sdns_ipset=0
sdns_speed=0
sdns_as=0
sdns_ipv6_server=0
sdns_tcp_server=0
sdns_port=53
sdns_cache=128
sdns_rr_ttl=60
sdns_rr_ttl_min=10
sdns_rr_ttl_max=86400
sdns_tcp_idle_time=60
sdns_rr_ttl_reply_max=60
sdns_max_reply_ip_num=16
sdns_exp_ttl=60
sdns_exp_ttl_max=60
sdns_exp_prefetch_time=10
sdns_force_qtype_soa=0
sdns_speed_mode=ping
sdns_ip_change=0
sdns_force_aaaa_soa=0
sdns_dualstack_ip_allow_force_aaaa=0
sdns_cache_persist=0
sdns_prefetch_domain=0
sdns_ipset_timeout=0
sdns_exp=0
sdns_adblock=1
sdns_white=0
sdns_black=0
sdnse_enable=0
chn_Route="$T/absent-route"
smartdns_nvram_read_checked sdns_staticnum_x >/dev/null
Get_sdns_conf || fail "SmartDNS runtime config generation failed"
grep -Fxq 'conf-file /tmp/anti-ad-for-smartdns.conf' "$smartdns_tmp_Conf" ||
    fail "SmartDNS adblock config input was not emitted"
! grep -Fq '/etc/storage/dnsmasq-adbyby.d' "$smartdns_tmp_Conf" ||
    fail "SmartDNS config imported DNSMasq-only Adbyby fragments"
! grep -Fq "$PROG_PATH/hosts" "$smartdns_tmp_Conf" ||
    fail "SmartDNS config imported the DNSMasq-only Adbyby hosts file"
pass "SmartDNS/DNSMasq ownership transitions preserve Adbyby DNSMasq inputs and use separate SmartDNS adblock config"

[ "$(smartdns_dnsmasq_normalize_port 00053)" = 53 ] || fail "port normalization failed"
for bad in '' 0 65536 999999 abc 000000; do
	if smartdns_dnsmasq_normalize_port "$bad" >/dev/null; then fail "invalid port accepted"; fi
done
pass "SmartDNS port-53 mode keeps DNSMasq-only Adbyby rules separate from SmartDNS input"
# The start routine stores the desired redirect mode before applying firewall
# rules. Preserve Read_ini's prior mode separately so first start and restart
# can still detect that mode-2 redirects need to be installed.
SMARTDNS_SOURCE="$HERE/../smartdns.sh"
{
    sed -n '/^smartdns_firewall_add () {$/,/^}/p' "$SMARTDNS_SOURCE"
    sed -n '/^smartdns_firewall_delete () {$/,/^}/p' "$SMARTDNS_SOURCE"
    sed -n '/^Change_iptable () {$/,/^}/p' "$SMARTDNS_SOURCE"
} > "$T/change-iptable.sh"
[ -s "$T/change-iptable.sh" ] || fail "SmartDNS firewall policy functions missing"
. "$T/change-iptable.sh"
iptables() { printf 'iptables %s\n' "$*" >> "$T/firewall.log"; }
ip6tables() { printf 'ip6tables %s\n' "$*" >> "$T/firewall.log"; }
logger() { :; }
for firewall_action in start restart; do
    : > "$T/firewall.log"
    action=$firewall_action
    smartdns_previous_redirected=0
    sdns_redirected=2
    sdns_redirect=2
    sdns_port=6053
    sdns_ported=6053
    sdns_tcp_server=1
    sdns_ipv6_server=1
    IPS4=192.0.2.1
    IPS6=2001:db8::1
    Change_iptable || fail "$firewall_action did not install mode-2 redirects"
    [ "$(grep -c -- '-A PREROUTING' "$T/firewall.log" || :)" -eq 4 ] ||
        fail "$firewall_action did not install all four IPv4/IPv6 TCP/UDP rules"
done
: > "$T/firewall.log"
action=restart
smartdns_previous_redirected=2
sdns_redirected=2
sdns_redirect=2
Change_iptable || fail "unchanged mode-2 restart failed"
[ ! -s "$T/firewall.log" ] || fail "unchanged mode-2 restart duplicated redirect rules"
pass "SmartDNS start and restart install DNS redirects from the saved prior mode"

# Stop_smartdns is also used by start rollback. Its firewall cleanup must not
# inherit the caller's global start/restart action.
: > "$T/firewall.log"
action=start
smartdns_previous_redirected=0
sdns_redirected=2
sdns_redirect=2
sdns_ported=6053
sdns_enable=0
Change_iptable stop || fail "explicit stop action failed during start rollback"
[ "$(grep -c -- '-D PREROUTING' "$T/firewall.log" || :)" -eq 4 ] ||
    fail "start rollback did not attempt all four mode-2 firewall deletions"
pass "SmartDNS stop explicitly removes firewall redirects during start rollback"


# The firmware BusyBox omits its mktemp applet. DNSMasq resolver publication
# and both cleanup paths must use the same private, same-directory allocator.
NO_MKTEMP_CONFIG="$T/no-mktemp-dnsmasq.conf"
cat > "$NO_MKTEMP_CONFIG" <<'CONFIG'
# user-before
no-resolv
server=127.0.0.1#6053
port=0
# user-after
CONFIG
dnsmasq_mktemp_calls=0
mktemp()
{
	dnsmasq_mktemp_calls=$((dnsmasq_mktemp_calls + 1))
	return 127
}
smartdns_dnsmasq_publish_managed_block "$NO_MKTEMP_CONFIG" \
	no-resolv 'server=127.0.0.1#6053' port=0 ||
	fail "managed publication still requires the disabled mktemp applet"
grep -Fxq '# smartdns-managed-dnsmasq-begin' "$NO_MKTEMP_CONFIG" ||
	fail "managed begin marker missing after mktemp-free publication"
smartdns_dnsmasq_remove_managed_block "$NO_MKTEMP_CONFIG" ||
	fail "managed cleanup still requires the disabled mktemp applet"
grep -Fxq '# user-before' "$NO_MKTEMP_CONFIG" ||
	fail "mktemp-free managed cleanup removed user prefix"
grep -Fxq '# user-after' "$NO_MKTEMP_CONFIG" ||
	fail "mktemp-free managed cleanup removed user suffix"
! grep -Fq 'smartdns-managed-dnsmasq-' "$NO_MKTEMP_CONFIG" ||
	fail "mktemp-free managed cleanup left its markers"

cat > "$NO_MKTEMP_CONFIG" <<'CONFIG'
no-resolv
server=127.0.0.1#6053
user-owned-tail
CONFIG
smartdns_dnsmasq_remove_exact_directives "$NO_MKTEMP_CONFIG" \
	no-resolv 'server=127.0.0.1#6053' ||
	fail "legacy exact cleanup still requires the disabled mktemp applet"
! grep -Fxq no-resolv "$NO_MKTEMP_CONFIG" ||
	fail "mktemp-free legacy cleanup retained no-resolv"
! grep -Fxq 'server=127.0.0.1#6053' "$NO_MKTEMP_CONFIG" ||
	fail "mktemp-free legacy cleanup retained the old upstream"
grep -Fxq user-owned-tail "$NO_MKTEMP_CONFIG" ||
	fail "mktemp-free legacy cleanup removed user data"
for no_mktemp_stage in "$T"/.no-mktemp-dnsmasq.conf.tmp.*; do
	[ ! -e "$no_mktemp_stage" ] && [ ! -L "$no_mktemp_stage" ] ||
		fail "mktemp-free DNSMasq operation leaked a staging directory"
done
unset -f mktemp
[ "$dnsmasq_mktemp_calls" -eq 0 ] ||
	fail "DNSMasq staging invoked mktemp $dnsmasq_mktemp_calls times"
pass "all DNSMasq stage operations work with mktemp disabled"

echo "SmartDNS DNSMasq configuration preservation regression: PASS"
