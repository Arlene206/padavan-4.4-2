#!/bin/sh
# Fault-injected host regression for the FRP release archive cache.
set -eu
repo_root=$(CDPATH= cd -- "$(dirname "$0")/../../../.." && pwd)
makefile="$repo_root/trunk/user/frp/Makefile"
helper="$repo_root/trunk/user/frp/frp_download.sh"
test_root=$(mktemp -d /tmp/frp-download-test.XXXXXX)
trap 'rm -rf "$test_root"' 0 HUP INT TERM
work="$test_root/work"
mockbin="$test_root/bin"
mkdir -p "$work" "$mockbin" "$test_root/payload" "$test_root/alternate-payload"
printf 'fixture payload\n' > "$test_root/payload/README"
tar -czf "$test_root/frp-fixture.tar.gz" -C "$test_root/payload" .
printf 'alternate but valid payload\n' > "$test_root/alternate-payload/README"
tar -czf "$test_root/frp-alternate.tar.gz" -C "$test_root/alternate-payload" .

cat > "$mockbin/wget" <<'MOCK_WGET'
#!/bin/sh
set -eu
printf '%s\n' "$@" >> "$FRP_WGET_LOG"
output=
url=
https_only=0
while [ "$#" -gt 0 ]; do
	case "$1" in
		-O)
			shift
			[ "$#" -gt 0 ] || exit 90
			output=$1
			;;
		--https-only) https_only=1 ;;
		--no-check-certificate) exit 91 ;;
		-t5|--timeout=20) ;;
		https://*) url=$1 ;;
		*) echo "unexpected wget argument: $1" >&2; exit 92 ;;
	esac
	shift
done
[ "$https_only" -eq 1 ] && [ "$url" = "$FRP_TEST_URL" ] || exit 93
count=$(cat "$FRP_WGET_COUNT")
count=$((count + 1))
printf '%s\n' "$count" > "$FRP_WGET_COUNT"
if [ "$count" -eq 1 ]; then
	printf 'partial-transfer\n' > "$output"
	exit 23
fi
if [ "$count" -eq 3 ]; then
	printf 'corrupt-download\n' > "$output"
	exit 0
fi
cp "$FRP_ARCHIVE_FIXTURE" "$output"
MOCK_WGET
chmod 0700 "$mockbin/wget"
cp "$makefile" "$work/Makefile"
cp "$helper" "$work/frp_download.sh"
export FRP_TEST_URL=https://downloads.example.invalid/frp.tar.gz
export FRP_WGET_COUNT="$test_root/wget-count"
export FRP_WGET_LOG="$test_root/wget-args"
export FRP_ARCHIVE_FIXTURE="$test_root/frp-fixture.tar.gz"
checksum_line=$(sha256sum "$FRP_ARCHIVE_FIXTURE")
FRP_TEST_SHA256=${checksum_line%% *}
FRP_WRONG_SHA256=0000000000000000000000000000000000000000000000000000000000000000
[ "$FRP_TEST_SHA256" != "$FRP_WRONG_SHA256" ]
printf '0\n' > "$FRP_WGET_COUNT"
: > "$FRP_WGET_LOG"

run_download_with_sha() (
	cd "$work"
	PATH="$mockbin:$PATH" make --no-print-directory \
		FRP_NAME=frp-fixture FRP_URL="$FRP_TEST_URL" FRP_SHA256="$1" download_test
)
run_download() {
	run_download_with_sha "$FRP_TEST_SHA256"
}
assert_no_stages() {
	for stage in "$work"/.frp-fixture.tar.gz.*; do
		[ ! -e "$stage" ] || {
			echo "FAIL: temporary archive stage leaked: $stage" >&2
			exit 1
		}
	done
}

if run_download >/dev/null 2>&1; then
	echo "FAIL: injected partial transfer was accepted" >&2
	exit 1
fi
[ ! -e "$work/frp-fixture.tar.gz" ] || {
	echo "FAIL: partial transfer was published as the archive cache" >&2
	exit 1
}
assert_no_stages
[ "$(cat "$FRP_WGET_COUNT")" = 1 ] || {
	echo "FAIL: first transfer attempt count is incorrect" >&2
	exit 1
}

run_download
cmp "$FRP_ARCHIVE_FIXTURE" "$work/frp-fixture.tar.gz"
assert_no_stages
[ "$(cat "$FRP_WGET_COUNT")" = 2 ] || {
	echo "FAIL: retry did not download the archive" >&2
	exit 1
}

# A valid archive is reused without contacting the network.
run_download
[ "$(cat "$FRP_WGET_COUNT")" = 2 ] || {
	echo "FAIL: valid cached archive was downloaded again" >&2
	exit 1
}

# A corrupt cache is discarded; an invalid successful download is rejected.
printf 'corrupt-cache\n' > "$work/frp-fixture.tar.gz"
if run_download >/dev/null 2>&1; then
	echo "FAIL: corrupt successful transfer was accepted as a tar archive" >&2
	exit 1
fi
[ ! -e "$work/frp-fixture.tar.gz" ] || {
	echo "FAIL: invalid downloaded archive was published" >&2
	exit 1
}
assert_no_stages
[ "$(cat "$FRP_WGET_COUNT")" = 3 ] || {
	echo "FAIL: corrupt download injection was not reached" >&2
	exit 1
}
run_download
cmp "$FRP_ARCHIVE_FIXTURE" "$work/frp-fixture.tar.gz"
[ "$(cat "$FRP_WGET_COUNT")" = 4 ] || {
	echo "FAIL: valid retry after corrupt download failed" >&2
	exit 1
}
echo "FRP successful but invalid downloads are rejected before cache publication: PASS"

# A symlink cache must be replaced without touching its referent.
printf 'protected referent\n' > "$test_root/referent"
rm -f "$work/frp-fixture.tar.gz"
ln -s "$test_root/referent" "$work/frp-fixture.tar.gz"
run_download
[ ! -L "$work/frp-fixture.tar.gz" ] && [ -f "$work/frp-fixture.tar.gz" ] || {
	echo "FAIL: symlinked cache was not replaced with a regular archive" >&2
	exit 1
}
[ "$(cat "$test_root/referent")" = "protected referent" ] || {
	echo "FAIL: download modified the symlink referent" >&2
	exit 1
}
cmp "$FRP_ARCHIVE_FIXTURE" "$work/frp-fixture.tar.gz"
[ "$(cat "$FRP_WGET_COUNT")" = 5 ] || {
	echo "FAIL: symlinked cache was not re-downloaded" >&2
	exit 1
}

# A valid tar archive is not a valid cache unless its digest matches.
cp "$test_root/frp-alternate.tar.gz" "$work/frp-fixture.tar.gz"
run_download
cmp "$FRP_ARCHIVE_FIXTURE" "$work/frp-fixture.tar.gz"
[ "$(cat "$FRP_WGET_COUNT")" = 6 ] || {
	echo "FAIL: valid archive with a mismatched checksum was reused" >&2
	exit 1
}
echo "FRP cached archive with the wrong checksum is redownloaded: PASS"

# Malformed checksum input is rejected before cache mutation or network access.
if run_download_with_sha "not-a-sha256"; then
	echo "FAIL: invalid checksum format was accepted" >&2
	exit 1
fi
[ "$(cat "$FRP_WGET_COUNT")" = 6 ] && cmp "$FRP_ARCHIVE_FIXTURE" "$work/frp-fixture.tar.gz" || {
	echo "FAIL: invalid checksum format accessed or changed the cache" >&2
	exit 1
}
echo "FRP malformed checksum is rejected before cache access: PASS"

# A syntactically valid but wrong pin must reject both cache and fresh download.
if run_download_with_sha "$FRP_WRONG_SHA256"; then
	echo "FAIL: mismatched downloaded release archive was accepted" >&2
	exit 1
fi
[ ! -e "$work/frp-fixture.tar.gz" ] || {
	echo "FAIL: archive with a mismatched digest was published" >&2
	exit 1
}
[ "$(cat "$FRP_WGET_COUNT")" = 7 ] || {
	echo "FAIL: mismatched download was not tested" >&2
	exit 1
}
assert_no_stages
run_download
cmp "$FRP_ARCHIVE_FIXTURE" "$work/frp-fixture.tar.gz"
[ "$(cat "$FRP_WGET_COUNT")" = 8 ] || {
	echo "FAIL: valid retry after a digest mismatch failed" >&2
	exit 1
}
assert_no_stages
run_download
[ "$(cat "$FRP_WGET_COUNT")" = 8 ] || {
	echo "FAIL: checksum-verified cache was not reused" >&2
	exit 1
}
echo "FRP downloaded archive with the wrong checksum is rejected: PASS"
echo "FRP cached and staged archives require the pinned SHA-256: PASS"

# Explicitly reject a caller-supplied URL downgrade, even with a valid cache.
if (
	cd "$work"
	PATH="$mockbin:$PATH" make --no-print-directory \
		FRP_NAME=frp-fixture FRP_URL=http://downloads.example.invalid/frp.tar.gz FRP_SHA256="$FRP_TEST_SHA256" download_test
) >/dev/null 2>&1; then
	echo "FAIL: HTTP downgrade was accepted" >&2
	exit 1
fi
[ "$(cat "$FRP_WGET_COUNT")" = 8 ] || {
	echo "FAIL: HTTP downgrade reached wget" >&2
	exit 1
}
# Reject path traversal before creating an archive or invoking Wget.
if (
	cd "$work"
	PATH="$mockbin:$PATH" make --no-print-directory \
		FRP_NAME=../escape FRP_URL="$FRP_TEST_URL" FRP_SHA256="$FRP_TEST_SHA256" download_test
) >/dev/null 2>&1; then
	echo "FAIL: path-traversing archive name was accepted" >&2
	exit 1
fi
[ "$(cat "$FRP_WGET_COUNT")" = 8 ] && [ ! -e "$test_root/escape.tar.gz" ] || {
	echo "FAIL: invalid archive name reached the downloader or wrote outside workdir" >&2
	exit 1
}
echo "FRP archive name traversal is rejected: PASS"

grep -q -- '--https-only' "$FRP_WGET_LOG"
! grep -q -- '--no-check-certificate' "$FRP_WGET_LOG"

echo "FRP partial downloads are not published and retry succeeds: PASS"
echo "FRP archive cache is validated, reused and corrupt cache replaced: PASS"
echo "FRP symlinked cache is replaced without touching referent: PASS"
echo "FRP download requires HTTPS and Wget certificate verification: PASS"
