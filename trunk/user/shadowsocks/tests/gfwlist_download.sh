#!/bin/sh
set -eu

TEST_DIR=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
HELPER="$TEST_DIR/../scripts/gfwlist_download.sh"
SCRIPT="$TEST_DIR/../scripts/update_gfwlist.sh"
MAKEFILE="$TEST_DIR/../Makefile"
TMP_DIR=$(mktemp -d "${TMPDIR:-/tmp}/gfwlist-download.XXXXXX")
trap 'rm -rf "$TMP_DIR"' EXIT HUP INT TERM
MOCK_BIN="$TMP_DIR/bin"
mkdir -p "$MOCK_BIN"
export GFWLIST_CURL_ARGS="$TMP_DIR/curl.args"
export GFWLIST_CURL_FAIL

cat > "$MOCK_BIN/curl" <<'CURL_STUB'
#!/bin/sh
printf '%s\n' "$@" > "$GFWLIST_CURL_ARGS"
if [ "${GFWLIST_CURL_FAIL:-0}" -ne 0 ]; then
	exit "$GFWLIST_CURL_FAIL"
fi
output=
url=
while [ "$#" -gt 0 ]; do
	case "$1" in
		--proto|--proto-redir)
			[ "$2" = '=https' ] || exit 91
			shift 2
			;;
		--connect-timeout|--retry|-o)
			if [ "$1" = "-o" ]; then output=$2; fi
			shift 2
			;;
		-s|-f)
			shift
			;;
		https://?*)
			url=$1
			shift
			;;
		*)
			echo "unexpected curl argument: $1" >&2
			exit 92
			;;
	esac
done
[ -n "$output" ] && [ -n "$url" ] || exit 93
printf '||ads.example.test^\n||tracker.example.test^\n' > "$output"
CURL_STUB
chmod 755 "$MOCK_BIN/curl"
PATH="$MOCK_BIN:$PATH"
export PATH
. "$HELPER"

fail() { echo "GFWList download regression: FAIL: $*" >&2; exit 1; }
has_arg() { grep -Fqx -- "$1" "$GFWLIST_CURL_ARGS" || fail "curl args missing: $1"; }
assert_https_policy() {
	has_arg --proto
	has_arg --proto-redir
	has_arg '=https'
	has_arg -f
}

# Production updater must source the tested helper and stop before Lua on error.
grep -Fqx '. /usr/bin/gfwlist_download.sh' "$SCRIPT" || fail "updater does not source the installed helper"
grep -Fqx 'if ! gfwlist_download_https "$GFWLIST_URL" /tmp/gfwlist_list_origin.conf; then' "$SCRIPT" || fail "updater bypasses the HTTPS downloader"
grep -Fq '$(ROMFSINST) $(THISDIR)/scripts/ /usr/bin/' "$MAKEFILE" || fail "scripts directory, including the HTTPS helper, is not installed"

URL='https://raw.githubusercontent.com/gfwlist/gfwlist/master/gfwlist.txt?channel=stable&format=plain'
OUTPUT="$TMP_DIR/output with spaces.txt"
GFWLIST_CURL_FAIL=0
gfwlist_download_https "$URL" "$OUTPUT"
has_arg "$URL"
assert_https_policy
grep -Fqx '||ads.example.test^' "$OUTPUT" || fail "GFWList body was not written"
grep -Fqx '||tracker.example.test^' "$OUTPUT" || fail "GFWList body was truncated"

# Reject plaintext, FTP, and whitespace-bearing URLs before curl is invoked.
for invalid_url in 'http://rules.example/list.txt' 'ftp://rules.example/list.txt' 'https://rules.example/bad path.txt'; do
	: > "$GFWLIST_CURL_ARGS"
	if gfwlist_download_https "$invalid_url" "$TMP_DIR/invalid.txt"; then
		fail "invalid URL was accepted: $invalid_url"
	else
		status=$?
	fi
	[ "$status" -eq 2 ] || fail "invalid URL returned $status instead of 2"
	[ ! -s "$GFWLIST_CURL_ARGS" ] || fail "invalid URL reached curl"
done

# Argument errors must be reported before invoking curl.
if gfwlist_download_https "$URL"; then fail "missing output path was accepted"; else status=$?; fi
[ "$status" -eq 2 ] || fail "argument error returned $status instead of 2"

# HTTP failures must propagate because the caller uses -f and checks the result.
printf 'last known-good data\n' > "$OUTPUT"
cp "$OUTPUT" "$TMP_DIR/last-good.txt"
GFWLIST_CURL_FAIL=22
if gfwlist_download_https "$URL" "$OUTPUT"; then fail "curl failure was reported as success"; else status=$?; fi
[ "$status" -eq 22 ] || fail "curl error status $status was not preserved"
cmp -s "$TMP_DIR/last-good.txt" "$OUTPUT" || fail "failed download replaced the last-good file"
for temp_file in "$OUTPUT".tmp.*; do
	[ ! -e "$temp_file" ] || fail "temporary download leaked: $temp_file"
done
assert_https_policy

echo "GFWList HTTPS-only download regression: PASS"
