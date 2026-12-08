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
	# A complete extraction is reusable and needs no archive mutation.
	exit 0
fi

umask 077
frp_stage=$(mktemp -d "./.$FRP_NAME.extract.XXXXXX") ||
	fail "cannot allocate private extraction directory"
frp_cleanup_stage()
{
	[ -z "$frp_stage" ] || rm -rf "$frp_stage"
}
trap 'frp_cleanup_stage' 0
trap 'exit 1' HUP INT TERM

frp_members="$frp_stage/.members"
if ! tar -tzf "$frp_archive" > "$frp_members"; then
	fail "cannot list release archive"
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

if ! tar -xzf "$frp_archive" -C "$frp_stage"; then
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

# The stage lives beside the destination, so rename publishes the complete
# package atomically and cannot expose a partially extracted directory.
if [ -e "$frp_target" ] || [ -L "$frp_target" ]; then
	fail "package path appeared during extraction; refusing to overwrite it"
fi
mv "$frp_staged_package" "$frp_target" || fail "cannot publish extracted package"
