#!/bin/sh
set -eu

TEST_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
SCRIPT="$TEST_DIR/../transmission.sh"
MAKEFILE="$TEST_DIR/../Makefile"
FETCHER="$TEST_DIR/../download_source.sh"
TMP_DIR=$(mktemp -d "${TMPDIR:-/tmp}/transmission-tls.XXXXXX")
trap 'rm -rf "$TMP_DIR"' 0
trap 'exit 1' HUP INT TERM

fail()
{
    echo "Transmission tracker TLS verification regression: FAIL: $*" >&2
    exit 1
}

# Source archives and tracker connections must both keep TLS certificate verification enabled.
if grep -Fq -- '--no-check-certificate' "$MAKEFILE"; then
    fail "Transmission source download disables TLS certificate validation"
fi
grep -Fq 'SRC_URL = https://' "$MAKEFILE" ||
    fail "Transmission source archive is not fetched over HTTPS"
grep -Fq 'sh "$(THISDIR)/download_source.sh" "$(SRC_NAME).tar.xz" "$(SRC_URL)"' "$MAKEFILE" ||
    fail "Transmission source download does not use the atomic verified downloader"
grep -Fq 'wget -t5 --timeout=20 -O "$temporary_archive" "$url"' "$FETCHER" ||
    fail "Transmission downloader no longer uses certificate-verified wget"
grep -Fq 'tar -tJf "$candidate" > "$validation_listing" 2>/dev/null' "$FETCHER" ||
    fail "Transmission downloader no longer fully reads the tar.xz member listing"
grep -Fq '[ -s "$validation_listing" ]' "$FETCHER" ||
    fail "Transmission downloader accepts a tar.xz archive with no members"
grep -Fqx 'all: config_test' "$MAKEFILE" ||
    fail "Transmission build does not start from the serialized configuration target"
grep -Fqx 'extract_test: download_test' "$MAKEFILE" ||
    fail "Transmission extraction is not ordered after source download"
grep -Fqx 'config_test: extract_test' "$MAKEFILE" ||
    fail "Transmission configuration is not ordered after archive extraction"
if grep -Fq -- '--no-check-certificate' "$FETCHER"; then
    fail "Transmission downloader disables TLS certificate validation"
fi

# The launcher must not enable Transmission's explicit TLS verification bypass.
if grep -Eq '^[[:space:]]*(export[[:space:]]+)?TR_CURL_SSL_NO_VERIFY[[:space:]]*=' "$SCRIPT"; then
    fail "launcher assigns the TLS verification bypass variable"
fi

# Run the exact top-level launcher preamble with an inherited insecure value.
# It must be cleared before any lifecycle function can launch a daemon.
sed '/^transmission_start_fail()/,$d' "$SCRIPT" > "$TMP_DIR/launcher-header.sh"
[ -s "$TMP_DIR/launcher-header.sh" ] || fail "could not extract launcher preamble"
(
    TR_CURL_SSL_NO_VERIFY=1
    export TR_CURL_SSL_NO_VERIFY
    . "$TMP_DIR/launcher-header.sh"
    [ "${TR_CURL_SSL_NO_VERIFY+x}" != x ]
) || fail "launcher inherited TR_CURL_SSL_NO_VERIFY and disabled tracker verification"

echo "Transmission source download and tracker TLS certificate verification: PASS"
