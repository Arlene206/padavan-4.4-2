#!/bin/sh
# Extract the verified FRP archive into a private sibling directory and publish
# the complete package directory with one same-filesystem rename.
set -eu

fail()
{
	echo "FRP extraction: $*" >&2
	exit 1
}

: "${FRP_NAME:?FRP_NAME is required}"
frp_archive=${FRP_ARCHIVE:-"./$FRP_NAME.tar.gz"}

case "$FRP_NAME" in
	''|.*|*..*|*[!A-Za-z0-9_.-]*)
		fail "unsafe package directory name"
		;;
esac

[ -f "$frp_archive" ] && [ ! -L "$frp_archive" ] && [ -s "$frp_archive" ] ||
	fail "release archive is missing, empty, or not a regular file"

frp_target="./$FRP_NAME"
if [ -L "$frp_target" ]; then
	fail "refusing a symlinked package directory"
fi
if [ -e "$frp_target" ]; then
	[ -d "$frp_target" ] || fail "existing package path is not a directory"
	for frp_binary in frpc frps; do
		[ -f "$frp_target/$frp_binary" ] &&
			[ ! -L "$frp_target/$frp_binary" ] &&
			[ -s "$frp_target/$frp_binary" ] ||
			fail "existing package directory is incomplete ($frp_binary missing)"
	done
	# Do not trust a prior build's nonempty filenames as release provenance.
	# The existing binaries are compared with the pinned archive below.
fi

# The downloader validates the cache before Make starts extraction, but
# the archive pathname remains mutable between those two helper invocations.
# Require the same pinned digest here and extract only a private snapshot.
: "${FRP_SHA256:?FRP_SHA256 is required for package extraction}"
case "$FRP_SHA256" in
	*[!0123456789abcdef]*)
		fail "FRP_SHA256 must be 64 lowercase hexadecimal characters"
		;;
esac
[ "${#FRP_SHA256}" -eq 64 ] ||
	fail "FRP_SHA256 must be 64 lowercase hexadecimal characters"
command -v sha256sum >/dev/null 2>&1 ||
	fail "sha256sum is required to verify the release archive"

frp_archive_digest_matches()
{
	frp_digest_line=$(sha256sum "$1") || return 1
	frp_digest=${frp_digest_line%% *}
	[ "$frp_digest" = "$FRP_SHA256" ]
}

umask 077
frp_stage=$(mktemp -d "./.$FRP_NAME.extract.XXXXXX") ||
	fail "cannot allocate private extraction directory"
frp_cleanup_stage()
{
	[ -z "$frp_stage" ] || rm -rf "$frp_stage"
}
trap 'frp_cleanup_stage' 0
trap 'exit 1' HUP INT TERM

frp_archive_snapshot="$frp_stage/release.tar.gz"
if ! cat "$frp_archive" > "$frp_archive_snapshot"; then
	fail "cannot snapshot release archive"
fi
[ -s "$frp_archive_snapshot" ] ||
	fail "release archive snapshot is empty"
if ! frp_archive_digest_matches "$frp_archive_snapshot"; then
	fail "release archive SHA-256 mismatch"
fi

frp_members="$frp_stage/.members"
if ! tar -tzf "$frp_archive_snapshot" > "$frp_members"; then
	fail "cannot list release archive snapshot"
fi
frp_member_count=0
while IFS= read -r frp_member || [ -n "$frp_member" ]; do
	[ -n "$frp_member" ] || fail "archive contains an empty member name"
	case "$frp_member" in
		"$FRP_NAME"|"$FRP_NAME/"|"$FRP_NAME/"*) ;;
		*) fail "archive member escapes the expected package root" ;;
	esac
	frp_normalized_member=${frp_member%/}
	case "/$frp_normalized_member/" in
		*"/../"*|*"/./"*|*"//"*)
			fail "archive member contains an unsafe path component"
			;;
	esac
	frp_member_count=$((frp_member_count + 1))
done < "$frp_members"
[ "$frp_member_count" -gt 0 ] || fail "release archive is empty"

if ! tar -xzf "$frp_archive_snapshot" -C "$frp_stage"; then
	fail "release archive extraction failed"
fi
frp_staged_package="$frp_stage/$FRP_NAME"
[ -d "$frp_staged_package" ] && [ ! -L "$frp_staged_package" ] ||
	fail "archive did not produce the expected package directory"
for frp_binary in frpc frps; do
	[ -f "$frp_staged_package/$frp_binary" ] &&
		[ ! -L "$frp_staged_package/$frp_binary" ] &&
		[ -s "$frp_staged_package/$frp_binary" ] ||
		fail "archive is missing a nonempty regular $frp_binary binary"
done

# A previous build may have left a directory with plausible filenames but
# untrusted bytes. Reuse it only after comparing both binaries with the
# freshly extracted, pinned archive snapshot.
if [ -e "$frp_target" ] || [ -L "$frp_target" ]; then
	[ -d "$frp_target" ] && [ ! -L "$frp_target" ] ||
		fail "existing package path changed during verification"
	for frp_binary in frpc frps; do
		[ -f "$frp_target/$frp_binary" ] &&
			[ ! -L "$frp_target/$frp_binary" ] &&
			[ -s "$frp_target/$frp_binary" ] ||
			fail "existing package directory changed during verification ($frp_binary)"
		frp_staged_digest_line=$(sha256sum "$frp_staged_package/$frp_binary") ||
			fail "cannot hash verified $frp_binary"
		frp_existing_digest_line=$(sha256sum "$frp_target/$frp_binary") ||
			fail "cannot hash existing $frp_binary"
		frp_staged_digest=${frp_staged_digest_line%% *}
		frp_existing_digest=${frp_existing_digest_line%% *}
		[ "$frp_existing_digest" = "$frp_staged_digest" ] ||
			fail "existing package binary differs from the pinned release ($frp_binary)"
	done
	exit 0
fi

# The stage lives beside the destination, so rename publishes the complete
# package atomically and cannot expose a partially extracted directory.
if [ -e "$frp_target" ] || [ -L "$frp_target" ]; then
	fail "package path appeared during extraction; refusing to overwrite it"
fi
# -T prevents a destination directory/symlink from being treated as a
# container for the staged directory. -n prevents clobbering a path that
# appears after the preflight check; verify that the source was moved.
if ! mv -nT "$frp_staged_package" "$frp_target" ||
   [ -e "$frp_staged_package" ] || [ -L "$frp_staged_package" ]; then
	fail "cannot publish extracted package without replacing a raced destination"
fi
