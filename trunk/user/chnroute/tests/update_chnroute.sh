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
grep -Fqx 'CHNROUTE_APNIC_URL="http://ftp.apnic.net/apnic/stats/apnic/delegated-apnic-latest"' "$SCRIPT" || {
	echo "CHNRoute downloader regression: FAIL: APNIC fallback URL changed" >&2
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

CUSTOM_URL='https://mirror.example.invalid/custom-chnroute.txt'
APNIC_URL='http://apnic.example.invalid/delegated-apnic-latest'
CUSTOM_OUTPUT="$TMP_DIR/custom.txt"
CHNROUTE_CURL_MODE=custom
CHNROUTE_CURL_FAIL=0
chnroute_download "$CUSTOM_URL" "$APNIC_URL" "$CUSTOM_OUTPUT"
called_url "$CUSTOM_URL"
not_called_url "$APNIC_URL"
grep -Fqx '198.51.100.0/24' "$CUSTOM_OUTPUT" || fail "custom URL content was not downloaded"
grep -Fqx '203.0.113.0/24' "$CUSTOM_OUTPUT" || fail "custom URL content was truncated"

# Custom URL transport errors must be returned to the caller.
CHNROUTE_CURL_FAIL=23
if chnroute_download "$CUSTOM_URL" "$APNIC_URL" "$TMP_DIR/custom-failed.txt"; then
	fail "failed custom URL download was reported as success"
else
	status=$?
fi
[ "$status" -eq 23 ] || fail "custom URL curl status $status was not preserved"

CHNROUTE_CURL_FAIL=0
# An unset custom URL must select and parse APNIC's delegated-address feed.
APNIC_OUTPUT="$TMP_DIR/apnic.txt"
CHNROUTE_CURL_MODE=apnic
: > "$CHNROUTE_CURL_ARGS"
chnroute_download "" "$APNIC_URL" "$APNIC_OUTPUT"
called_url "$APNIC_URL"
grep -Fqx '1.0.1.0/24' "$APNIC_OUTPUT" || fail "APNIC /24 route was not derived"
grep -Fqx '1.0.2.0/23' "$APNIC_OUTPUT" || fail "APNIC /23 route was not derived"
[ "$(wc -l < "$APNIC_OUTPUT" | tr -d ' ')" -eq 2 ] || fail "non-CN records were not filtered"

# With pipefail enabled, a failed APNIC fetch must never publish as success.
CHNROUTE_CURL_FAIL=22
if chnroute_download "" "$APNIC_URL" "$TMP_DIR/failed.txt"; then
	fail "failed APNIC download was reported as success"
else
	status=$?
fi
[ "$status" -eq 22 ] || fail "APNIC curl status $status was not preserved"

echo "CHNRoute custom URL and APNIC fallback regression: PASS"
