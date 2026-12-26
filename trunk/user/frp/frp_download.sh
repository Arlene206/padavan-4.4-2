#!/bin/sh
# Fetch a release archive with certificate verification and atomic publication.
set -eu

if [ -z "$FRP_NAME" ] || [ -z "$FRP_URL" ] || [ -z "${FRP_SHA256:-}" ]; then
	echo "FRP_NAME, FRP_URL and FRP_SHA256 are required" >&2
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

case "$FRP_SHA256" in
	*[!0123456789abcdef]*)
		echo "FRP_SHA256 must be 64 lowercase hexadecimal characters" >&2
		exit 2
		;;
esac
if [ "${#FRP_SHA256}" -ne 64 ]; then
	echo "FRP_SHA256 must be 64 lowercase hexadecimal characters" >&2
	exit 2
fi
command -v sha256sum >/dev/null 2>&1 || {
	echo "sha256sum is required to verify the FRP release archive" >&2
	exit 1
}
frp_archive_digest_matches()
{
	frp_digest_line=$(sha256sum "$1") || return 1
	frp_digest=${frp_digest_line%% *}
	[ "$frp_digest" = "$FRP_SHA256" ]
}

archive="./$FRP_NAME.tar.gz"
if [ ! -L "$archive" ] && [ -f "$archive" ] && [ -s "$archive" ] &&
   frp_archive_digest_matches "$archive" &&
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
if ! frp_archive_digest_matches "$frp_stage"; then
	echo "FRP downloaded archive SHA-256 mismatch" >&2
	exit 1
fi
tar -tzf "$frp_stage" >/dev/null
mv -f "$frp_stage" "$archive"
frp_stage=
trap - 0 HUP INT TERM
