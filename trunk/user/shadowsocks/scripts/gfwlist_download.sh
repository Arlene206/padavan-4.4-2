#!/bin/sh
# Download a configured GFWList feed without allowing plaintext transport.
gfwlist_download_https()
{
	if [ "$#" -ne 2 ]; then
		return 2
	fi

	GFWLIST_DOWNLOAD_URL=$1
	GFWLIST_DOWNLOAD_OUTPUT=$2

	case "$GFWLIST_DOWNLOAD_URL" in
		https://?*) ;;
		*) return 2 ;;
	esac
	case "$GFWLIST_DOWNLOAD_URL" in
		*[[:space:]]*) return 2 ;;
	esac

	# Stage beside the destination so publication is a single rename. mktemp
	# creates a private file and mv replaces a stale symlink, not its target.
	tmp=$(mktemp "${GFWLIST_DOWNLOAD_OUTPUT}.tmp.XXXXXX") || return 1
	if curl --proto '=https' --proto-redir '=https' -s -f --connect-timeout 10 --retry 3 \
		-o "$tmp" "$GFWLIST_DOWNLOAD_URL"; then
		if [ ! -s "$tmp" ]; then
			rm -f "$tmp"
			return 1
		fi
		if mv -f "$tmp" "$GFWLIST_DOWNLOAD_OUTPUT"; then
			return 0
		else
			status=$?
		fi
	else
		status=$?
	fi
	rm -f "$tmp"
	return "$status"
}
