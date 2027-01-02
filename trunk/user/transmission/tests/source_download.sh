#!/bin/sh
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../../../.." && pwd)
FETCHER="$ROOT/trunk/user/transmission/download_source.sh"
TMP=$(mktemp -d "${TMPDIR:-/tmp}/transmission-download.XXXXXX")
trap 'rm -rf "$TMP"' EXIT HUP INT TERM

fail()
{
	echo "Transmission source download regression: FAIL: $*" >&2
	exit 1
}

WORK="$TMP/work"
BIN="$TMP/bin"
FIXTURE="$TMP/valid.tar.xz"
INVALID_FIXTURE="$TMP/invalid-tar.xz"
EMPTY_FIXTURE="$TMP/empty.tar.xz"
CALLS="$TMP/wget.calls"
ARCHIVE="transmission-test.tar.xz"
URL="https://example.invalid/transmission-test.tar.xz"
mkdir -p "$WORK" "$BIN" "$TMP/payload"
printf 'verified Transmission source fixture\n' > "$TMP/payload/README"
tar -cJf "$FIXTURE" -C "$TMP/payload" README
printf 'valid xz stream, invalid tar payload\n' | xz -c > "$INVALID_FIXTURE"
tar -cJf "$EMPTY_FIXTURE" -T /dev/null
: > "$CALLS"

cat > "$BIN/wget" <<'WGET'
#!/bin/sh
set -eu
destination=
while [ "$#" -gt 0 ]; do
	case "$1" in
		-O)
			destination=$2
			shift 2
			;;
		*)
			shift
			;;
	esac
done
[ -n "$destination" ] || exit 64
printf 'call\n' >> "$FETCH_CALLS"
case "${FETCH_MODE:-good}" in
	good)
		cat "$FETCH_FIXTURE" > "$destination"
		;;
	partial)
		printf 'partial download\n' > "$destination"
		exit 73
		;;
	invalid)
		cat "$FETCH_INVALID_FIXTURE" > "$destination"
		;;
	empty)
		cat "$FETCH_EMPTY_FIXTURE" > "$destination"
		;;
	no-call)
		exit 74
		;;
	*)
		exit 75
		;;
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
		FETCH_INVALID_FIXTURE="$INVALID_FIXTURE" \
		FETCH_EMPTY_FIXTURE="$EMPTY_FIXTURE" \
		FETCH_CALLS="$CALLS" \
		sh "$FETCHER" "$ARCHIVE" "$url"
	)
}

calls()
{
	wc -l < "$CALLS" | tr -d ' '
}

assert_no_stage()
{
	if find "$WORK" -maxdepth 1 \( -name "$ARCHIVE.download.*" -o -name "$ARCHIVE.listing.*" \) -print | grep -q .; then
		fail "download or validation staging file leaked"
	fi
}

# A valid HTTPS response is verified before publication.
fetch good || fail "valid HTTPS source archive was not downloaded"
[ -f "$WORK/$ARCHIVE" ] || fail "verified archive was not published"
xz -t "$WORK/$ARCHIVE" || fail "published archive is not a valid xz stream"
tar -tJf "$WORK/$ARCHIVE" | grep -F 'README' >/dev/null || fail "published tar contents are incomplete"
[ "$(calls)" -eq 1 ] || fail "expected exactly one initial wget"
assert_no_stage

# A valid cached archive is reused without a network request.
fetch no-call || fail "valid existing archive was not reused"
[ "$(calls)" -eq 1 ] || fail "valid cached archive triggered an unnecessary wget"

# A partial transfer cannot truncate/replace the previous destination.
printf 'last-good-corrupt-cache-bytes\n' > "$WORK/$ARCHIVE"
if fetch partial; then
	fail "accepted a wget failure after a partial write"
fi
[ "$(cat "$WORK/$ARCHIVE")" = "last-good-corrupt-cache-bytes" ] || fail "partial transfer modified the prior archive"
[ "$(calls)" -eq 2 ] || fail "partial failure did not invoke wget exactly once"
assert_no_stage

# A complete xz stream that is not a tar archive must also be rejected.
if fetch invalid; then
	fail "accepted an xz stream with an invalid tar payload"
fi
[ "$(cat "$WORK/$ARCHIVE")" = "last-good-corrupt-cache-bytes" ] || fail "invalid response replaced the prior archive"
[ "$(calls)" -eq 3 ] || fail "invalid response did not invoke wget exactly once"
assert_no_stage

# A valid xz stream with a zero-member tar listing is also unusable.
if fetch empty; then
	fail "accepted an empty tar archive"
fi
[ "$(cat "$WORK/$ARCHIVE")" = "last-good-corrupt-cache-bytes" ] || fail "empty tar response replaced the prior archive"
[ "$(calls)" -eq 4 ] || fail "empty tar response did not invoke wget exactly once"
assert_no_stage

# A later verified response atomically replaces the corrupt cache.
fetch good || fail "valid retry did not replace a corrupt cache"
xz -t "$WORK/$ARCHIVE" || fail "retry did not publish a valid xz archive"
[ "$(calls)" -eq 5 ] || fail "valid retry did not invoke wget exactly once"
assert_no_stage

# A symlink destination is rejected without touching its victim.
printf 'symlink-victim\n' > "$TMP/victim"
rm -f "$WORK/$ARCHIVE"
ln -s "$TMP/victim" "$WORK/$ARCHIVE"
if fetch good; then
	fail "accepted a symlink source archive destination"
fi
[ -L "$WORK/$ARCHIVE" ] || fail "source archive symlink was replaced"
[ "$(cat "$TMP/victim")" = "symlink-victim" ] || fail "source archive symlink victim was modified"
[ "$(calls)" -eq 5 ] || fail "symlink path invoked wget"
rm -f "$WORK/$ARCHIVE"

# A first failed download leaves no final archive and cleans the stage.
if fetch partial; then
	fail "accepted a first partial download"
fi
[ ! -e "$WORK/$ARCHIVE" ] || fail "failed first download left a final archive"
[ "$(calls)" -eq 6 ] || fail "first download failure did not invoke wget"
assert_no_stage

# A non-HTTPS URL is rejected before wget can run.
if fetch good "http://example.invalid/transmission-test.tar.xz"; then
	fail "accepted a non-HTTPS source URL"
fi
[ "$(calls)" -eq 6 ] || fail "non-HTTPS URL invoked wget"
assert_no_stage

echo "Transmission atomic source download and archive validation: PASS"
