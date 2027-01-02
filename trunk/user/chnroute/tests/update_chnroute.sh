#!/bin/bash
set -euo pipefail
HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
HELPER="$HERE/../scripts/chnroute_download.sh"
SCRIPT="$HERE/../scripts/update_chnroute.sh"
MAKEFILE="$HERE/../Makefile"
TMP_DIR=$(mktemp -d)
trap 'rm -rf "$TMP_DIR"' EXIT HUP INT TERM
MOCK_BIN="$TMP_DIR/bin"
mkdir -p "$MOCK_BIN"
export CHNROUTE_CURL_ARGS="$TMP_DIR/curl.args"
export CHNROUTE_CURL_MODE
export CHNROUTE_CURL_FAIL

cat > "$MOCK_BIN/curl" <<'CURL_STUB'
#!/bin/sh
printf '%s\n' "$@" > "$CHNROUTE_CURL_ARGS"
if [ "${CHNROUTE_CURL_FAIL:-0}" -ne 0 ]; then
	exit "$CHNROUTE_CURL_FAIL"
fi
case "${CHNROUTE_CURL_MODE:-}" in
custom)
	output=
	while [ "$#" -gt 0 ]; do
		if [ "$1" = "-o" ]; then
			output=$2
			shift 2
		else
			shift
		fi
	done
	[ -n "$output" ] || exit 91
	printf '198.51.100.0/24\n203.0.113.0/24\n' > "$output"
	;;
apnic)
	cat <<'APNIC_FIXTURE'
apnic|CN|ipv4|1.0.1.0|256|20110414|allocated
apnic|US|ipv4|8.8.8.0|256|20110414|allocated
apnic|CN|ipv4|1.0.2.0|512|20110414|allocated
APNIC_FIXTURE
	;;
*)
	exit 92
	;;
esac
CURL_STUB
chmod 755 "$MOCK_BIN/curl"
PATH="$MOCK_BIN:$PATH"
export PATH
. "$HELPER"

# Keep the helper connected to the production updater and the ROMFS package.
grep -Fqx '. /usr/bin/chnroute_download.sh' "$SCRIPT" || {
	echo "CHNRoute downloader regression: FAIL: updater does not source the installed helper" >&2
	exit 1
}
grep -Fqx 'CHNROUTE_APNIC_URL="https://ftp.apnic.net/pub/stats/apnic/delegated-apnic-latest"' "$SCRIPT" || {
	echo "CHNRoute downloader regression: FAIL: APNIC fallback URL is not HTTPS" >&2
	exit 1
}
grep -Fqx 'url = https://ftp.apnic.net/pub/stats/apnic/delegated-apnic-latest' "$MAKEFILE" || {
	echo "CHNRoute downloader regression: FAIL: build-time APNIC URL is not HTTPS" >&2
	exit 1
}
grep -Fq 'wget -t3 -4 --timeout=5 --https-only -O' "$MAKEFILE" || {
	echo "CHNRoute downloader regression: FAIL: build-time wget permits protocol downgrade" >&2
	exit 1
}
grep -Fqx 'chnroute_download "$CHNROUTE_URL" "$CHNROUTE_APNIC_URL" /tmp/chinadns_chnroute.txt' "$SCRIPT" || {
	echo "CHNRoute downloader regression: FAIL: updater bypasses tested URL selection" >&2
	exit 1
}
if grep -Fq 'if [ -z "$CHNROUTE_URL" ]; then' "$SCRIPT"; then
	echo "CHNRoute downloader regression: FAIL: inverted URL branch returned" >&2
	exit 1
fi
grep -Fq '$(ROMFSINST) $(THISDIR)/scripts/ /usr/bin/' "$MAKEFILE" || {
	echo "CHNRoute downloader regression: FAIL: helper is not installed by ROMFS" >&2
	exit 1
}

fail() { echo "CHNRoute downloader regression: FAIL: $*" >&2; exit 1; }
called_url() { grep -Fqx "$1" "$CHNROUTE_CURL_ARGS" || fail "curl did not receive URL: $1"; }
not_called_url() { if grep -Fqx "$1" "$CHNROUTE_CURL_ARGS"; then fail "curl unexpectedly received URL: $1"; fi; }
assert_https_policy() {
	grep -Fqx -- '--proto' "$CHNROUTE_CURL_ARGS" || fail "curl invocation did not restrict protocols"
	grep -Fqx -- '=https' "$CHNROUTE_CURL_ARGS" || fail "curl invocation did not allow HTTPS only"
}

CUSTOM_URL='https://mirror.example.invalid/custom-chnroute.txt'
APNIC_URL='https://apnic.example.invalid/delegated-apnic-latest'
CUSTOM_OUTPUT="$TMP_DIR/custom.txt"
CHNROUTE_CURL_MODE=custom
CHNROUTE_CURL_FAIL=0
chnroute_download "$CUSTOM_URL" "$APNIC_URL" "$CUSTOM_OUTPUT"
called_url "$CUSTOM_URL"
not_called_url "$APNIC_URL"
assert_https_policy
grep -Fqx '198.51.100.0/24' "$CUSTOM_OUTPUT" || fail "custom URL content was not downloaded"
grep -Fqx '203.0.113.0/24' "$CUSTOM_OUTPUT" || fail "custom URL content was truncated"

# Reject plaintext, non-HTTPS, and whitespace-bearing configured URLs before curl.
for invalid_url in 'http://mirror.example.invalid/list' 'ftp://mirror.example.invalid/list' 'https://mirror.example.invalid/bad path'; do
	: > "$CHNROUTE_CURL_ARGS"
	if chnroute_download "$invalid_url" "$APNIC_URL" "$TMP_DIR/invalid.txt"; then
		fail "invalid custom URL was accepted: $invalid_url"
	else
		status=$?
	fi
	[ "$status" -eq 2 ] || fail "invalid custom URL returned $status instead of 2"
	[ ! -s "$CHNROUTE_CURL_ARGS" ] || fail "invalid custom URL reached curl"
done

# Custom URL transport errors must be returned to the caller.
CHNROUTE_CURL_FAIL=23
if chnroute_download "$CUSTOM_URL" "$APNIC_URL" "$TMP_DIR/custom-failed.txt"; then
	fail "failed custom URL download was reported as success"
else
	status=$?
fi
[ "$status" -eq 23 ] || fail "custom URL curl status $status was not preserved"
assert_https_policy

CHNROUTE_CURL_FAIL=0
# An unset custom URL must select and parse APNIC's delegated-address feed.
APNIC_OUTPUT="$TMP_DIR/apnic.txt"
CHNROUTE_CURL_MODE=apnic
: > "$CHNROUTE_CURL_ARGS"
chnroute_download "" "$APNIC_URL" "$APNIC_OUTPUT"
called_url "$APNIC_URL"
assert_https_policy
grep -Fqx '1.0.1.0/24' "$APNIC_OUTPUT" || fail "APNIC /24 route was not derived"
grep -Fqx '1.0.2.0/23' "$APNIC_OUTPUT" || fail "APNIC /23 route was not derived"
[ "$(wc -l < "$APNIC_OUTPUT" | tr -d ' ')" -eq 2 ] || fail "non-CN records were not filtered"

# Reject an HTTP fallback URL before invoking curl.
: > "$CHNROUTE_CURL_ARGS"
if chnroute_download "" 'http://ftp.apnic.net/delegated-apnic-latest' "$TMP_DIR/http-apnic.txt"; then
	fail "HTTP APNIC fallback was accepted"
else
	status=$?
fi
[ "$status" -eq 2 ] || fail "HTTP APNIC fallback returned $status instead of 2"
[ ! -s "$CHNROUTE_CURL_ARGS" ] || fail "HTTP APNIC fallback reached curl"

# With pipefail enabled, a failed APNIC fetch must never publish as success.
CHNROUTE_CURL_FAIL=22
if chnroute_download "" "$APNIC_URL" "$TMP_DIR/failed.txt"; then
	fail "failed APNIC download was reported as success"
else
	status=$?
fi
[ "$status" -eq 22 ] || fail "APNIC curl status $status was not preserved"
assert_https_policy

echo "CHNRoute HTTPS-only custom URL and APNIC fallback regression: PASS"
