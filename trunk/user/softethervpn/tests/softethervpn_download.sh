#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname "$0")/../../../.." && pwd)
FETCHER="$ROOT/trunk/user/softethervpn/download_source.sh"
TMP=$(mktemp -d "${TMPDIR:-/tmp}/softethervpn-download.XXXXXX")
trap 'rm -rf "$TMP"' EXIT HUP INT TERM
fail(){ echo "SoftEther source download regression: FAIL: $*" >&2; exit 1; }
WORK="$TMP/work"
BIN="$TMP/bin"
FIXTURE="$TMP/valid.tar.gz"
CALLS="$TMP/wget.calls"
ARCHIVE="softether-test.tar.gz"
URL="https://example.invalid/softether-test.tar.gz"
mkdir -p "$WORK" "$BIN" "$TMP/payload"
printf 'verified source fixture\n' > "$TMP/payload/README"
tar -czf "$FIXTURE" -C "$TMP/payload" README
: > "$CALLS"
cat > "$BIN/wget" <<'WGET'
#!/bin/sh
set -eu
destination=
while [ "$#" -gt 0 ]; do
	case "$1" in
		-O) destination=$2; shift 2 ;;
		*) shift ;;
	esac
done
[ -n "$destination" ] || exit 64
printf 'call\n' >> "$FETCH_CALLS"
case "${FETCH_MODE:-good}" in
	good) cat "$FETCH_FIXTURE" > "$destination" ;;
	partial) printf 'partial download\n' > "$destination"; exit 73 ;;
	invalid) printf 'not a gzip archive\n' > "$destination" ;;
	no-call) exit 74 ;;
	*) exit 75 ;;
esac
WGET
chmod 755 "$BIN/wget"
fetch()
{
	mode=$1
	url=${2:-$URL}
	(
		cd "$WORK"
		PATH="$BIN:$PATH" \
		FETCH_MODE="$mode" \
		FETCH_FIXTURE="$FIXTURE" \
		FETCH_CALLS="$CALLS" \
		"$FETCHER" "$ARCHIVE" "$url"
	)
}
calls(){ wc -l < "$CALLS" | tr -d ' '; }
assert_no_stage()
{
	if find "$WORK" -maxdepth 1 -name "$ARCHIVE.download.*" -print | grep -q .; then
		fail "download staging file leaked"
	fi
}
fetch good || fail "valid HTTPS source archive was not downloaded"
[ -f "$WORK/$ARCHIVE" ] || fail "verified archive was not published"
gzip -t "$WORK/$ARCHIVE" || fail "published archive is not valid gzip"
tar -tzf "$WORK/$ARCHIVE" | grep -F 'README' >/dev/null || fail "published tar contents are incomplete"
[ "$(calls)" -eq 1 ] || fail "expected exactly one initial wget"
assert_no_stage
fetch no-call || fail "valid existing archive was not reused"
[ "$(calls)" -eq 1 ] || fail "valid cached archive triggered an unnecessary wget"
printf 'last-good-corrupt-cache-bytes\n' > "$WORK/$ARCHIVE"
if fetch partial; then fail "accepted a wget failure after a partial write"; fi
[ "$(cat "$WORK/$ARCHIVE")" = "last-good-corrupt-cache-bytes" ] || fail "partial transfer modified the prior archive"
[ "$(calls)" -eq 2 ] || fail "partial failure did not invoke wget exactly once"
assert_no_stage
if fetch invalid; then fail "accepted a non-gzip source response"; fi
[ "$(cat "$WORK/$ARCHIVE")" = "last-good-corrupt-cache-bytes" ] || fail "invalid response replaced the prior archive"
[ "$(calls)" -eq 3 ] || fail "invalid response did not invoke wget exactly once"
assert_no_stage
fetch good || fail "valid retry did not replace a corrupt cache"
gzip -t "$WORK/$ARCHIVE" || fail "retry did not publish a valid gzip archive"
[ "$(calls)" -eq 4 ] || fail "valid retry did not invoke wget exactly once"
assert_no_stage
printf 'symlink-victim\n' > "$TMP/victim"
rm -f "$WORK/$ARCHIVE"
ln -s "$TMP/victim" "$WORK/$ARCHIVE"
if fetch good; then fail "accepted a symlink source archive destination"; fi
[ -L "$WORK/$ARCHIVE" ] || fail "source archive symlink was replaced"
[ "$(cat "$TMP/victim")" = "symlink-victim" ] || fail "source archive symlink victim was modified"
[ "$(calls)" -eq 4 ] || fail "symlink path invoked wget"
rm -f "$WORK/$ARCHIVE"
if fetch partial; then fail "accepted a first partial download"; fi
[ ! -e "$WORK/$ARCHIVE" ] || fail "failed first download left a final archive"
[ "$(calls)" -eq 5 ] || fail "first download failure did not invoke wget"
assert_no_stage
if fetch good "http://example.invalid/softether-test.tar.gz"; then fail "accepted a non-HTTPS source URL"; fi
[ "$(calls)" -eq 5 ] || fail "non-HTTPS URL invoked wget"
assert_no_stage
echo "SoftEther atomic source download and archive validation regression: PASS"
