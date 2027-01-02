#!/bin/sh
set -eu

if [ "$#" -ne 3 ]; then
    echo "usage: $0 ARCHIVE HTTPS_URL SHA256" >&2
    exit 2
fi

archive=$1
url=$2
expected=$3

case "$url" in
    https://*) ;;
    *)
        echo "refusing non-HTTPS source URL" >&2
        exit 1
        ;;
esac
case "$expected" in
    ''|*[!0123456789abcdefABCDEF]*)
        echo "invalid SHA-256 digest" >&2
        exit 1
        ;;
esac
if [ "${#expected}" -ne 64 ]; then
    echo "invalid SHA-256 digest length" >&2
    exit 1
fi

# Revalidate checked-in and cached archives on every build. Do not trust a
# pre-existing symlink, FIFO, directory, or stale/mutated cached tarball.
if [ -L "$archive" ]; then
    :
elif [ -e "$archive" ] && [ ! -f "$archive" ]; then
    echo "source archive path is not a regular file" >&2
    exit 1
elif [ -f "$archive" ]; then
    if printf '%s  %s\n' "$expected" "$archive" | sha256sum -c - >/dev/null 2>&1; then
        exit 0
    fi
fi

# Download to a same-directory private temporary file, verify before
# replacing any existing archive, then atomically rename into place.
tmp=$(mktemp "${archive}.tmp.XXXXXX")
cleanup() {
    [ -z "$tmp" ] || rm -f "$tmp"
}
trap cleanup 0
trap 'exit 1' HUP INT TERM

if ! wget -t5 --timeout=20 -O "$tmp" "$url"; then
    echo "failed to download source archive" >&2
    exit 1
fi
if ! printf '%s  %s\n' "$expected" "$tmp" | sha256sum -c -; then
    echo "downloaded source archive failed SHA-256 verification" >&2
    exit 1
fi

# The temp file shares the archive directory, so mv -T uses one atomic rename.
# Replacing a symlink replaces the link itself; it does not follow the target.
mv -fT "$tmp" "$archive"
tmp=
trap - 0 HUP INT TERM

printf '%s  %s\n' "$expected" "$archive" | sha256sum -c -
