#!/bin/sh
set -eu

TEST_DIR=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
HELPER="$TEST_DIR/../scripts/gfwlist_download.sh"
SCRIPT="$TEST_DIR/../scripts/update_gfwlist.sh"
MAKEFILE="$TEST_DIR/../Makefile"
BUSYBOX_CONFIG="$TEST_DIR/../../../configs/boards/busybox.config"
TMP_DIR=$(mktemp -d "${TMPDIR:-/tmp}/gfwlist-download.XXXXXX")
trap 'rm -rf "$TMP_DIR"' EXIT HUP INT TERM
MOCK_BIN="$TMP_DIR/bin"
mkdir -p "$MOCK_BIN"
export GFWLIST_CURL_ARGS="$TMP_DIR/curl.args"
export GFWLIST_CURL_FAIL GFWLIST_CURL_EMPTY GFWLIST_CURL_PARTIAL

cat > "$MOCK_BIN/curl" <<'CURL_STUB'
#!/bin/sh
printf '%s\n' "$@" > "$GFWLIST_CURL_ARGS"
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
		-s|-f) shift ;;
		https://?*) url=$1; shift ;;
		*) echo "unexpected curl argument: $1" >&2; exit 92 ;;
	esac
done
[ -n "$output" ] && [ -n "$url" ] || exit 93
if [ "${GFWLIST_CURL_EMPTY:-0}" -eq 0 ]; then
	if [ "${GFWLIST_CURL_PARTIAL:-0}" -ne 0 ]; then
		printf 'partial response\n' > "$output"
	else
		printf '||ads.example.test^\n||tracker.example.test^\n' > "$output"
	fi
fi
exit "${GFWLIST_CURL_FAIL:-0}"
CURL_STUB
cat > "$MOCK_BIN/mktemp" <<'MKTEMP_STUB'
#!/bin/sh
echo 'mktemp must not be invoked by the target helper' >&2
exit 97
MKTEMP_STUB
chmod 755 "$MOCK_BIN/curl" "$MOCK_BIN/mktemp"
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
assert_no_staging_dirs() {
	for temp_dir in "$TMP_DIR"/.output\ with\ spaces.txt.tmp.*; do
		[ ! -e "$temp_dir" ] || fail "staging directory leaked: $temp_dir"
	done
}

grep -Fqx '# CONFIG_MKTEMP is not set' "$BUSYBOX_CONFIG" ||
	fail "target BusyBox configuration no longer documents mktemp as disabled"
grep -Fqx '. /usr/bin/gfwlist_download.sh' "$SCRIPT" ||
	fail "updater does not source the installed downloader"
grep -Fqx 'if ! gfwlist_download_https "$GFWLIST_URL" /tmp/gfwlist_list_origin.conf; then' "$SCRIPT" ||
	fail "updater bypasses the HTTPS downloader"
grep -Fq '$(ROMFSINST) $(THISDIR)/scripts/ /usr/bin/' "$MAKEFILE" ||
	fail "scripts directory, including the helper, is not installed"

URL='https://raw.githubusercontent.com/gfwlist/gfwlist/master/gfwlist.txt?channel=stable&format=plain'
OUTPUT="$TMP_DIR/output with spaces.txt"
GFWLIST_CURL_FAIL=0
GFWLIST_CURL_EMPTY=0
GFWLIST_CURL_PARTIAL=0
gfwlist_download_https "$URL" "$OUTPUT"
has_arg "$URL"
assert_https_policy
grep -Fqx '||ads.example.test^' "$OUTPUT" || fail "feed body was not written"
grep -Fqx '||tracker.example.test^' "$OUTPUT" || fail "feed body was truncated"
assert_no_staging_dirs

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

if gfwlist_download_https "$URL"; then fail "missing output argument was accepted"; else status=$?; fi
[ "$status" -eq 2 ] || fail "argument error returned $status instead of 2"

printf 'last known-good data\n' > "$OUTPUT"
cp "$OUTPUT" "$TMP_DIR/last-good.txt"
GFWLIST_CURL_FAIL=22
GFWLIST_CURL_PARTIAL=1
if gfwlist_download_https "$URL" "$OUTPUT"; then fail "curl failure was reported as success"; else status=$?; fi
[ "$status" -eq 22 ] || fail "curl exit status $status was not preserved"
cmp -s "$TMP_DIR/last-good.txt" "$OUTPUT" || fail "failed transfer replaced last-good data"
assert_no_staging_dirs

GFWLIST_CURL_FAIL=0
GFWLIST_CURL_PARTIAL=0
GFWLIST_CURL_EMPTY=1
if gfwlist_download_https "$URL" "$OUTPUT"; then fail "empty response was reported as success"; else status=$?; fi
[ "$status" -eq 1 ] || fail "empty response returned $status instead of 1"
cmp -s "$TMP_DIR/last-good.txt" "$OUTPUT" || fail "empty response replaced last-good data"
assert_no_staging_dirs

GFWLIST_CURL_EMPTY=0
TARGET="$TMP_DIR/protected-target.txt"
SYMLINK="$TMP_DIR/symlink-output.txt"
printf 'target must remain unchanged\n' > "$TARGET"
ln -s "$TARGET" "$SYMLINK"
gfwlist_download_https "$URL" "$SYMLINK"
[ ! -L "$SYMLINK" ] || fail "destination symlink was not replaced"
grep -Fqx 'target must remain unchanged' "$TARGET" || fail "symlink target was modified"
grep -Fqx '||ads.example.test^' "$SYMLINK" || fail "new output was not published"

assert_https_policy
echo "GFWList HTTPS-only download regression: PASS"
