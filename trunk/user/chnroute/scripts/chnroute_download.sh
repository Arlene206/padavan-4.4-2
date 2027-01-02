#!/bin/sh
# Download the configured CHNRoute list, or derive one from APNIC when unset.

chnroute_require_https_url()
{
	case "$1" in
		https://?*) ;;
		*) return 1 ;;
	esac
	case "$1" in
		*[[:space:]]*) return 1 ;;
	esac
}

chnroute_download()
{
	if [ "$#" -ne 3 ]; then
		return 2
	fi

	CHNROUTE_DOWNLOAD_CUSTOM_URL=$1
	CHNROUTE_DOWNLOAD_APNIC_URL=$2
	CHNROUTE_DOWNLOAD_OUTPUT=$3

	if [ -n "$CHNROUTE_DOWNLOAD_CUSTOM_URL" ]; then
		chnroute_require_https_url "$CHNROUTE_DOWNLOAD_CUSTOM_URL" || return 2
		curl --proto '=https' -s -f --connect-timeout 10 --retry 3 \
			-o "$CHNROUTE_DOWNLOAD_OUTPUT" "$CHNROUTE_DOWNLOAD_CUSTOM_URL"
	else
		chnroute_require_https_url "$CHNROUTE_DOWNLOAD_APNIC_URL" || return 2
		curl --proto '=https' -s -f --connect-timeout 10 --retry 3 \
			"$CHNROUTE_DOWNLOAD_APNIC_URL" | \
			awk -F'|' '/CN\|ipv4/ { printf("%s/%d\n", $4, 32-log($5)/log(2)) }' \
			> "$CHNROUTE_DOWNLOAD_OUTPUT"
	fi
}
