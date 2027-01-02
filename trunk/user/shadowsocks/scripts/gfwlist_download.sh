#!/bin/sh
# Download a configured GFWList feed without allowing plaintext transport.
gfwlist_download_https()
(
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

	case "$GFWLIST_DOWNLOAD_OUTPUT" in
		*/*)
			output_dir=${GFWLIST_DOWNLOAD_OUTPUT%/*}
			[ -n "$output_dir" ] || output_dir=/
			output_name=${GFWLIST_DOWNLOAD_OUTPUT##*/}
			;;
		*)
			output_dir=.
			output_name=$GFWLIST_DOWNLOAD_OUTPUT
			;;
	esac
	case "$output_name" in
		""|.|..) return 2 ;;
	esac

	# BusyBox in supported firmware images does not enable mktemp. Create a
	# private directory atomically beside the destination so rename stays on
	# the same filesystem and cannot follow a pre-existing temp-file symlink.
	umask 077
	tmp_dir=
	cleanup()
	{
		[ -z "$tmp_dir" ] || rm -rf "$tmp_dir"
	}
	trap 'cleanup' 0
	trap 'exit 129' HUP
	trap 'exit 130' INT
	trap 'exit 143' TERM

	attempt=0
	while [ "$attempt" -lt 100 ]; do
		candidate="$output_dir/.$output_name.tmp.$$.$attempt"
		if mkdir "$candidate" 2>/dev/null; then
			tmp_dir=$candidate
			break
		fi
		attempt=$((attempt + 1))
	done
	[ -n "$tmp_dir" ] || return 1
	tmp="$tmp_dir/download"

	if curl --proto '=https' --proto-redir '=https' -s -f --connect-timeout 10 --retry 3 \
		-o "$tmp" "$GFWLIST_DOWNLOAD_URL"; then
		[ -s "$tmp" ] || return 1
		if mv -f "$tmp" "$GFWLIST_DOWNLOAD_OUTPUT"; then
			return 0
		else
			status=$?
			return "$status"
		fi
	else
		status=$?
		return "$status"
	fi
)
