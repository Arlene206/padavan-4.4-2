#!/bin/sh
set -eu
if [ "$#" -ne 2 ]; then
	echo "usage: $0 <archive-name> <https-url>" >&2
	exit 2
fi
archive=$1
url=$2
case "$archive" in
	""|*/*) echo "refusing invalid source archive name: $archive" >&2; exit 2 ;;
esac
case "$url" in
	https://*) ;;
	*) echo "refusing source URL without HTTPS: $url" >&2; exit 2 ;;
esac
if [ -L "$archive" ] || { [ -e "$archive" ] && [ ! -f "$archive" ]; }; then
	echo "refusing unsafe source archive path: $archive" >&2
	exit 1
fi
if [ -f "$archive" ] &&
   gzip -t "$archive" >/dev/null 2>&1 &&
   tar -tzf "$archive" >/dev/null 2>&1; then
	exit 0
fi
temporary_archive=$(mktemp "${archive}.download.XXXXXX") || {
	status=$?
	echo "cannot create private source-download staging file (status=$status)" >&2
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
	echo "SoftEther source download failed (status=$status)" >&2
	exit "$status"
fi
if [ -L "$temporary_archive" ] || [ ! -f "$temporary_archive" ]; then
	echo "SoftEther source download did not produce a regular staging file" >&2
	exit 1
fi
if gzip -t "$temporary_archive" >/dev/null 2>&1 &&
   tar -tzf "$temporary_archive" >/dev/null 2>&1; then
	:
else
	echo "SoftEther source archive failed gzip/tar integrity validation" >&2
	exit 1
fi
mv -f "$temporary_archive" "$archive"
