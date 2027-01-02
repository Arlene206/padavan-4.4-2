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

# A cached archive is reusable only after both the xz stream and tar index
# validate; a prior interrupted or malformed download is never a cache hit.
if [ -f "$archive" ] &&
   xz -t "$archive" >/dev/null 2>&1 &&
   tar -tJf "$archive" >/dev/null 2>&1; then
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
	rm -f "$temporary_archive"
}
trap cleanup 0
trap 'exit 1' HUP INT TERM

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
if xz -t "$temporary_archive" >/dev/null 2>&1 &&
   tar -tJf "$temporary_archive" >/dev/null 2>&1; then
	:
else
	echo "Transmission source archive failed xz/tar integrity validation" >&2
	exit 1
fi

mv -f "$temporary_archive" "$archive"
