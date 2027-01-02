#!/bin/sh
set -eu

if [ "$#" -ne 2 ]; then
	echo "usage: $0 <archive-name> <https-url>" >&2
	exit 2
fi

archive=$1
url=$2

case "$archive" in
	""|*/*)
		echo "refusing invalid source archive name: $archive" >&2
		exit 2
		;;
esac
case "$url" in
	https://*) ;;
	*)
		echo "refusing source URL without HTTPS: $url" >&2
		exit 2
		;;
esac

# Never follow a destination symlink or replace a non-regular filesystem object.
if [ -L "$archive" ] || { [ -e "$archive" ] && [ ! -f "$archive" ]; }; then
	echo "refusing unsafe Transmission source archive path: $archive" >&2
	exit 1
fi

# GNU tar can return success with an empty listing for an xz stream that
# contains no tar archive at all. Require a non-empty, fully read member list.
validation_listing=$(mktemp "${archive}.listing.XXXXXX") || {
	status=$?
	echo "cannot create Transmission archive validation listing (status=$status)" >&2
	exit "$status"
}
cleanup_validation()
{
	rm -f "$validation_listing"
}
trap cleanup_validation 0
trap 'exit 1' HUP INT TERM
archive_valid()
{
	candidate=$1
	if xz -t "$candidate" >/dev/null 2>&1 &&
	   tar -tJf "$candidate" > "$validation_listing" 2>/dev/null &&
	   [ -s "$validation_listing" ]; then
		return 0
	fi
	return 1
}

# A cached archive is reusable only after both the xz stream and a non-empty
# tar member list validate; a prior partial or malformed download is no cache hit.
if [ -f "$archive" ] && archive_valid "$archive"; then
	exit 0
fi

# Stage beside the final file. The last rename is atomic on the same filesystem.
temporary_archive=$(mktemp "${archive}.download.XXXXXX") || {
	status=$?
	echo "cannot create private Transmission download staging file (status=$status)" >&2
	exit "$status"
}
cleanup()
{
	rm -f "$temporary_archive" "$validation_listing"
}
trap cleanup 0

if wget -t5 --timeout=20 -O "$temporary_archive" "$url"; then
	:
else
	status=$?
	echo "Transmission source download failed (status=$status)" >&2
	exit "$status"
fi

if [ -L "$temporary_archive" ] || [ ! -f "$temporary_archive" ]; then
	echo "Transmission download did not produce a regular staging file" >&2
	exit 1
fi
if archive_valid "$temporary_archive"; then
	:
else
	echo "Transmission source archive failed xz/tar integrity validation" >&2
	exit 1
fi

mv -f "$temporary_archive" "$archive"
