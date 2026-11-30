#!/bin/sh
# Fetch a release archive with certificate verification and atomic publication.
set -eu

if [ -z "$FRP_NAME" ] || [ -z "$FRP_URL" ]; then
	echo "FRP_NAME and FRP_URL are required" >&2
	exit 2
fi
case "$FRP_NAME" in
	''|.*|*..*|*[!A-Za-z0-9_.-]*)
		echo "Unsafe FRP archive name" >&2
		exit 2
		;;
esac
case "$FRP_URL" in
	https://?*) ;;
	*)
		echo "FRP release URL must use HTTPS" >&2
		exit 2
		;;
esac

archive="./$FRP_NAME.tar.gz"
if [ ! -L "$archive" ] && [ -f "$archive" ] && [ -s "$archive" ] &&
   tar -tzf "$archive" >/dev/null 2>&1; then
	exit 0
fi

# Remove a stale/corrupt cache or symlink itself; never follow its referent.
rm -f "$archive"
umask 077
frp_stage=
frp_cleanup_stage()
{
	[ -z "$frp_stage" ] || rm -f "$frp_stage"
}
frp_stage=$(mktemp "./.$FRP_NAME.tar.gz.XXXXXX") || exit $?
trap 'frp_cleanup_stage' 0
trap 'exit 1' HUP INT TERM

# Do not weaken the host trust store: Wget verifies the TLS certificate chain.
wget -t5 --timeout=20 --https-only -O "$frp_stage" "$FRP_URL"
[ -s "$frp_stage" ]
tar -tzf "$frp_stage" >/dev/null
mv -f "$frp_stage" "$archive"
frp_stage=
trap - 0 HUP INT TERM
