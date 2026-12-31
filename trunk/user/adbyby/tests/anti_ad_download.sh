#!/bin/sh
set -eu
script_dir=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
repo_root=$(CDPATH= cd -- "$script_dir/../../../.." && pwd)
source_file="$repo_root/trunk/user/adbyby/adbyby.sh"
test_root=$(mktemp -d /tmp/adbyby-anti-ad-test.XXXXXX)
trap 'rm -rf "$test_root"' EXIT HUP INT TERM
. "$source_file" check >/dev/null

PROG_PATH="$test_root/adbyby"
DATA_PATH="$PROG_PATH/data"
ADBYBY_CA_BUNDLE="$test_root/ca-bundle.pem"
ADBYBY_ANTI_AD_FILE="$test_root/dnsmasq.d/anti-ad-for-dnsmasq.conf"
mkdir -p "$DATA_PATH" "$(dirname "$ADBYBY_ANTI_AD_FILE")"
printf 'test CA bundle\n' > "$ADBYBY_CA_BUNDLE"
: > "$test_root/curl.log"
: > "$test_root/curl-errors"
mock_mode=normal
publish_failure=0
anti_ad_enabled=1
configured_url='https://rules.example/adblock-for-dnsmasq.conf?channel=stable&format=dnsmasq'
nvram_count=
nvram_get_failure_key=
nvram_get_failure_status=0
nvram()
{
    case "$1" in
        get)
            if [ "$2" = "$nvram_get_failure_key" ]; then
                return "$nvram_get_failure_status"
            fi
            case "$2" in
                anti_ad) printf '%s\n' "$anti_ad_enabled" ;;
                anti_ad_link) printf '%s\n' "$configured_url" ;;
                *) return 1 ;;
            esac
            ;;
        set)
            case "$2" in
                anti_ad_count=*) nvram_count="${2#*=}" ;;
                *) return 1 ;;
            esac
            ;;
        *) return 2 ;;
    esac
}
logger() { :; }
fail() { echo "Adbyby anti-ad fragment regression: FAIL: $*" >&2; exit 1; }

valid_fragment()
{
    printf '#TITLE=anti-AD\n#VER=20261111073634\n#TOTAL_LINES=2\naddress=/ads.example/\naddress=/sub.ads.example/\n'
}

curl()
{
    output=
    url=
    saw_cacert=0
    saw_proto=0
    saw_fail=0
    saw_connect_timeout=0
    saw_max_time=0
    saw_retry=0
    saw_limit_rate=0
    saw_max_filesize=0
    saw_writeout=0
    while [ "$#" -gt 0 ]; do
        case "$1" in
            --cacert) [ "$2" = "$ADBYBY_CA_BUNDLE" ] || { echo "wrong CA bundle" >> "$test_root/curl-errors"; return 1; }; saw_cacert=1; shift 2 ;;
            --proto) [ "$2" = '=https' ] || { echo "wrong protocol" >> "$test_root/curl-errors"; return 1; }; saw_proto=1; shift 2 ;;
            --output) output="$2"; shift 2 ;;
            --max-filesize) [ "$2" = 16777216 ] || { echo "wrong max size" >> "$test_root/curl-errors"; return 1; }; saw_max_filesize=1; shift 2 ;;
            --limit-rate) [ "$2" = 512k ] || { echo "wrong rate limit" >> "$test_root/curl-errors"; return 1; }; saw_limit_rate=1; shift 2 ;;
            --write-out) [ "$2" = '%{http_code}' ] || { echo "wrong HTTP status format" >> "$test_root/curl-errors"; return 1; }; saw_writeout=1; shift 2 ;;
            --connect-timeout) [ "$2" = 5 ] || { echo "wrong connect timeout" >> "$test_root/curl-errors"; return 1; }; saw_connect_timeout=1; shift 2 ;;
            --max-time) [ "$2" = 30 ] || { echo "wrong max timeout" >> "$test_root/curl-errors"; return 1; }; saw_max_time=1; shift 2 ;;
            --retry) [ "$2" = 3 ] || { echo "wrong retry count" >> "$test_root/curl-errors"; return 1; }; saw_retry=1; shift 2 ;;
            --fail) saw_fail=1; shift ;;
            --silent|--show-error) shift ;;
            -k|--insecure|--location) echo "unsafe curl option" >> "$test_root/curl-errors"; return 1 ;;
            https://*) url="$1"; shift ;;
            *) echo "unexpected curl argument: $1" >> "$test_root/curl-errors"; return 1 ;;
        esac
    done
    [ -n "$output" ] && [ -n "$url" ] || { echo "missing output or URL" >> "$test_root/curl-errors"; return 1; }
    [ "$saw_cacert" -eq 1 ] && [ "$saw_proto" -eq 1 ] && [ "$saw_fail" -eq 1 ] &&
    [ "$saw_connect_timeout" -eq 1 ] && [ "$saw_max_time" -eq 1 ] &&
    [ "$saw_retry" -eq 1 ] && [ "$saw_limit_rate" -eq 1 ] &&
    [ "$saw_max_filesize" -eq 1 ] && [ "$saw_writeout" -eq 1 ] ||
        { echo "download policy incomplete" >> "$test_root/curl-errors"; return 1; }
    [ "$(stat -c '%a' "$(dirname "$output")")" = 700 ] || { echo "stage directory not private" >> "$test_root/curl-errors"; return 1; }
    printf '%s\n' "$url" >> "$test_root/curl.log"
    case "$mock_mode" in
        malformed) printf 'conf-file=/etc/passwd\n' > "$output" ;;
        bad_label) printf 'address=/%064d/\n' 0 > "$output" ;;
        empty) : > "$output" ;;
        oversize) dd if=/dev/zero of="$output" bs=1048576 count=16 2>/dev/null; printf x >> "$output" ;;
        *) valid_fragment > "$output" ;;
    esac
    case "$mock_mode" in
        tls_failure) printf '000'; return 60 ;;
        http_redirect) printf '302'; return 0 ;;
        http_failure) printf '404'; return 22 ;;
        *) printf '200'; return 0 ;;
    esac
}

expected=$(printf '#TITLE=anti-AD\n#VER=20261111073634\n#TOTAL_LINES=2\naddress=/ads.example/\naddress=/sub.ads.example/\n')
count=$(adbyby_prepare_anti_ad "$configured_url" "$ADBYBY_ANTI_AD_FILE") || fail "valid dnsmasq blocklist rejected"
[ "$count" = 2 ] || fail "valid rule count is wrong: $count"
[ "$(cat "$ADBYBY_ANTI_AD_FILE")" = "$expected" ] || fail "valid complete list was not published"
[ "$(stat -c '%a' "$ADBYBY_ANTI_AD_FILE")" = 644 ] || fail "published fragment mode changed"
[ "$(cat "$test_root/curl.log")" = "$configured_url" ] || fail "query URL was split or rewritten"
before=$(cat "$ADBYBY_ANTI_AD_FILE")

# A failed toggle read must not be interpreted as "feature disabled".
nvram_get_failure_key=anti_ad
nvram_get_failure_status=42
nvram_count=23
: > "$test_root/curl.log"
if anti_ad; then fail "NVRAM anti-AD toggle read failure was accepted"; else nvram_status=$?; fi
[ "$nvram_status" -eq 42 ] || fail "NVRAM anti-AD toggle read failure status was changed"
[ "$(cat "$ADBYBY_ANTI_AD_FILE")" = "$before" ] || fail "NVRAM anti-AD toggle read failure changed last-good"
[ "$nvram_count" = 23 ] || fail "NVRAM anti-AD toggle read failure changed count"
[ ! -s "$test_root/curl.log" ] || fail "NVRAM anti-AD toggle read failure reached curl"
nvram_get_failure_key=

# A failed URL read must propagate rather than silently retaining the cache.
nvram_get_failure_key=anti_ad_link
nvram_get_failure_status=43
nvram_count=24
: > "$test_root/curl.log"
if anti_ad; then fail "NVRAM anti-AD URL read failure was accepted"; else nvram_status=$?; fi
[ "$nvram_status" -eq 43 ] || fail "NVRAM anti-AD URL read failure status was changed"
[ "$(cat "$ADBYBY_ANTI_AD_FILE")" = "$before" ] || fail "NVRAM anti-AD URL read failure changed last-good"
[ "$nvram_count" = 24 ] || fail "NVRAM anti-AD URL read failure changed count"
[ ! -s "$test_root/curl.log" ] || fail "NVRAM anti-AD URL read failure reached curl"
nvram_get_failure_key=

for invalid_url in 'http://rules.example/list.conf' 'https://rules.example/bad path.conf'; do
    configured_url="$invalid_url"
    : > "$test_root/curl.log"
    if adbyby_prepare_anti_ad "$configured_url" "$ADBYBY_ANTI_AD_FILE"; then fail "invalid URL was accepted"; fi
    [ -z "$(cat "$test_root/curl.log")" ] || fail "invalid URL reached curl"
    [ "$(cat "$ADBYBY_ANTI_AD_FILE")" = "$before" ] || fail "invalid URL changed last-good"
done

for mode in tls_failure http_redirect http_failure malformed bad_label empty; do
    configured_url='https://rules.example/adblock-for-dnsmasq.conf?channel=stable&format=dnsmasq'
    mock_mode="$mode"
    if adbyby_prepare_anti_ad "$configured_url" "$ADBYBY_ANTI_AD_FILE"; then fail "$mode response was accepted"; fi
    [ "$(cat "$ADBYBY_ANTI_AD_FILE")" = "$before" ] || fail "$mode changed last-good"
done

rm -f "$ADBYBY_CA_BUNDLE"
: > "$test_root/curl.log"
if adbyby_prepare_anti_ad "$configured_url" "$ADBYBY_ANTI_AD_FILE"; then fail "missing CA bundle was accepted"; fi
[ -z "$(cat "$test_root/curl.log")" ] || fail "missing CA bundle reached curl"
adbyby_anti_ad_cache_is_usable "$ADBYBY_ANTI_AD_FILE" || fail "missing-CA fallback is not usable"
[ "$(adbyby_validate_dnsmasq_fragment "$ADBYBY_ANTI_AD_FILE")" = 2 ] || fail "last-good count was not retained"
printf 'test CA bundle\n' > "$ADBYBY_CA_BUNDLE"

mock_mode=oversize
if adbyby_prepare_anti_ad "$configured_url" "$ADBYBY_ANTI_AD_FILE"; then fail "oversized fragment was accepted"; fi
[ "$(cat "$ADBYBY_ANTI_AD_FILE")" = "$before" ] || fail "oversized response changed last-good"

sentinel="$test_root/sentinel"
printf 'sentinel\n' > "$sentinel"
unsafe="$test_root/dnsmasq.d/unsafe.conf"
ln -s "$sentinel" "$unsafe"
if adbyby_prepare_anti_ad "$configured_url" "$unsafe"; then fail "destination symlink was accepted"; fi
[ "$(cat "$sentinel")" = sentinel ] || fail "destination symlink referent changed"
rm -f "$unsafe"
mkdir "$unsafe"
if adbyby_prepare_anti_ad "$configured_url" "$unsafe"; then fail "non-regular destination was accepted"; fi
rmdir "$unsafe"

mock_mode=normal
publish_failure=1
mv()
{
    if [ "$publish_failure" = 1 ] && [ "$3" = "$ADBYBY_ANTI_AD_FILE" ]; then return 1; fi
    command mv "$@"
}
if adbyby_prepare_anti_ad "$configured_url" "$ADBYBY_ANTI_AD_FILE"; then fail "publication failure was accepted"; fi
publish_failure=0
unset -f mv

configured_url='http://rules.example/invalid.conf'
nvram_count=
anti_ad || fail "anti_ad wrapper unexpectedly failed"
[ "$nvram_count" = 2 ] || fail "anti_ad wrapper lost the last-good count: $nvram_count"
[ "$(cat "$ADBYBY_ANTI_AD_FILE")" = "$before" ] || fail "anti_ad wrapper changed last-good"

rm -f "$ADBYBY_ANTI_AD_FILE"
if adbyby_prepare_anti_ad "$configured_url" "$ADBYBY_ANTI_AD_FILE"; then fail "invalid source without last-good cache was accepted"; fi
[ ! -e "$ADBYBY_ANTI_AD_FILE" ] || fail "invalid first-time update left an active file"
nvram_count=2
anti_ad || fail "anti-AD wrapper failed without a last-good cache"
[ "$nvram_count" = 0 ] || fail "anti-AD wrapper kept a nonzero count without a cache"

# The NVRAM toggle must remove the included fragment when anti-AD is disabled.
mock_mode=normal
configured_url='https://rules.example/adblock-for-dnsmasq.conf?channel=stable&format=dnsmasq'
anti_ad || fail "enabled anti-AD could not refresh before disable test"
anti_ad_enabled=0
anti_ad || fail "disabling anti-AD failed"
[ ! -e "$ADBYBY_ANTI_AD_FILE" ] || fail "disabled anti-AD fragment remained active"
[ "$nvram_count" = 0 ] || fail "disabled anti-AD count was not reset"
anti_ad_enabled=1

# The wrapper unlinks an unsafe destination symlink without touching its target.
sentinel="$test_root/anti-ad-wrapper-symlink-target"
printf 'sentinel\n' > "$sentinel"
ln -s "$sentinel" "$ADBYBY_ANTI_AD_FILE"
configured_url='http://rules.example/invalid.conf'
: > "$test_root/curl.log"
anti_ad || fail "anti-AD wrapper did not recover from an unsafe symlink"
[ ! -L "$ADBYBY_ANTI_AD_FILE" ] || fail "anti-AD wrapper left a destination symlink in conf-dir"
[ "$(cat "$sentinel")" = sentinel ] || fail "anti-AD wrapper followed or modified symlink target"
[ -z "$(cat "$test_root/curl.log")" ] || fail "unsafe anti-AD symlink reached curl"
[ "$nvram_count" = 0 ] || fail "unsafe anti-AD symlink retained a nonzero count"

# A failed unlink must not be reported as successful recovery or allow the
# dnsmasq include to be regenerated while the unsafe target still exists.
sentinel_failed="$test_root/anti-ad-wrapper-failed-unlink-target"
printf 'sentinel\n' > "$sentinel_failed"
ln -s "$sentinel_failed" "$ADBYBY_ANTI_AD_FILE"
remove_failure=1
rm()
{
    if [ "$remove_failure" = 1 ] && [ "$1" = "-f" ] &&
       [ "$2" = "$ADBYBY_ANTI_AD_FILE" ]; then
        return 1
    fi
    command rm "$@"
}
nvram_count=7
if anti_ad; then fail "anti-AD wrapper accepted a failed unlink"; fi
[ -L "$ADBYBY_ANTI_AD_FILE" ] || fail "failed unlink did not preserve the symlink fixture"
[ "$(cat "$sentinel_failed")" = sentinel ] || fail "failed unlink touched the symlink target"
[ "$nvram_count" = 7 ] || fail "anti-AD wrapper changed count after failed unlink"
# Do not publish a zero count while a failed unlink leaves the include active.
anti_ad_enabled=0
nvram_count=9
if anti_ad; then fail "disabled anti-AD wrapper accepted a failed unlink"; fi
[ -L "$ADBYBY_ANTI_AD_FILE" ] || fail "disabled failed unlink removed the symlink fixture"
[ "$(cat "$sentinel_failed")" = sentinel ] || fail "disabled failed unlink touched the symlink target"
[ "$nvram_count" = 9 ] || fail "disabled anti-AD changed count after a failed unlink"
anti_ad_enabled=1
remove_failure=0
unset -f rm
rm -f "$ADBYBY_ANTI_AD_FILE"

# Unexpected directories are not recursively removed or followed.
mkdir "$ADBYBY_ANTI_AD_FILE"
nvram_count=8
if anti_ad; then fail "unremovable non-regular target reported success"; fi
[ -d "$ADBYBY_ANTI_AD_FILE" ] || fail "anti-AD wrapper removed an unexpected directory"
[ "$nvram_count" = 8 ] || fail "non-regular anti-AD target changed its count"
rmdir "$ADBYBY_ANTI_AD_FILE"

# Stop cleanup must keep a valid enabled last-good fragment but remove other
# generated snippets; disabling the feature removes the cached anti-AD file too.
configured_url='https://rules.example/adblock-for-dnsmasq.conf?channel=stable&format=dnsmasq'
anti_ad || fail "anti-AD could not seed cleanup test cache"
cleanup_dir=$(dirname "$ADBYBY_ANTI_AD_FILE")
printf 'generated rule\n' > "$cleanup_dir/06-dnsmasq.black"

# Stop cleanup must preserve the active include and generated files if the
# feature-toggle read fails; this is not evidence that the feature is disabled.
nvram_get_failure_key=anti_ad
nvram_get_failure_status=44
nvram_count=25
if adbyby_cleanup_dnsmasq_ad_dir "$cleanup_dir"; then
    fail "stop cleanup must preserve anti-AD state on NVRAM read failure"
else
    cleanup_status=$?
fi
[ "$cleanup_status" -eq 44 ] || fail "stop cleanup changed the NVRAM read failure status"
[ "$(cat "$ADBYBY_ANTI_AD_FILE")" = "$before" ] || fail "stop cleanup NVRAM read failure removed last-good"
[ -f "$cleanup_dir/06-dnsmasq.black" ] || fail "stop cleanup NVRAM read failure deleted generated file"
[ "$nvram_count" = 25 ] || fail "stop cleanup NVRAM read failure changed count"
nvram_get_failure_key=

adbyby_cleanup_dnsmasq_ad_dir "$cleanup_dir" || fail "enabled DNS cleanup failed"
[ -f "$ADBYBY_ANTI_AD_FILE" ] || fail "enabled last-good anti-AD was removed by stop cleanup"
[ ! -e "$cleanup_dir/06-dnsmasq.black" ] || fail "generated DNS fragment survived stop cleanup"
anti_ad_enabled=0
printf 'generated rule\n' > "$cleanup_dir/06-dnsmasq.black"
adbyby_cleanup_dnsmasq_ad_dir "$cleanup_dir" || fail "disabled DNS cleanup failed"
[ ! -e "$ADBYBY_ANTI_AD_FILE" ] || fail "disabled anti-AD cache survived stop cleanup"
[ ! -e "$cleanup_dir/06-dnsmasq.black" ] || fail "generated DNS fragment survived disabled cleanup"
[ "$nvram_count" = 0 ] || fail "disabled DNS cleanup left a nonzero anti-AD count"

[ ! -s "$test_root/curl-errors" ] || fail "$(cat "$test_root/curl-errors")"
echo "Adbyby anti-ad HTTPS fragment validation, private staging, atomic publication and last-good fallback: PASS"
