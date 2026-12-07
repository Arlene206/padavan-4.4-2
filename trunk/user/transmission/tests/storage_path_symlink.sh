#!/bin/sh
set -eu
TEST_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
SCRIPT="$TEST_DIR/../transmission.sh"
TMP_DIR=$(mktemp -d "${TMPDIR:-/tmp}/transmission-storage-path.XXXXXX")
trap 'rm -rf "$TMP_DIR"' 0
trap 'exit 1' HUP INT TERM
fail() { echo "Transmission storage path symlink regression: FAIL: $*" >&2; exit 1; }
sed '/^case "$1" in/,$d' "$SCRIPT" > "$TMP_DIR/functions.sh"
[ -s "$TMP_DIR/functions.sh" ] || fail "could not extract lifecycle functions"
logger() { :; }
SVC_NAME=transmission
CONFIG_TMP=
CONFIG_TMP_OWNED=0
. "$TMP_DIR/functions.sh"

MEDIA_ROOT="$TMP_DIR/media"
VOLUME_ROOT="$MEDIA_ROOT/volume1"
REAL_DIR="$VOLUME_ROOT/transmission"
OUTSIDE_DIR="$TMP_DIR/outside"
LINK_DIR="$TMP_DIR/transmission-link"
DANGLING_LINK="$TMP_DIR/dangling-link"
mkdir -p "$REAL_DIR" "$OUTSIDE_DIR"
printf 'preserve\n' > "$REAL_DIR/marker"
ln -s "$REAL_DIR" "$LINK_DIR"
ln -s "$MEDIA_ROOT/missing-volume/transmission" "$DANGLING_LINK"

# Only the manager's exact /media/<single-volume>/transmission link is accepted.
DIR_LINK="$LINK_DIR"
transmission_require_storage_root "$MEDIA_ROOT" || fail "managed removable-media link was rejected"
[ "$DIR_LINK" = "/proc/self/fd/8/." ] || fail "storage root was not replaced by its pinned descriptor path"
[ -f "$DIR_LINK/marker" ] || fail "pinned root cannot read the original marker"
[ "$(cat "$DIR_LINK/marker")" = preserve ] || fail "pinned root marker content changed"

# Replacing the public leaf after open must not redirect subsequent service paths.
mv "$REAL_DIR" "$VOLUME_ROOT/transmission-original"
ln -s "$OUTSIDE_DIR" "$REAL_DIR"
printf 'pinned\n' > "$DIR_LINK/pinned-marker"
[ -f "$VOLUME_ROOT/transmission-original/pinned-marker" ] || fail "write escaped the pinned directory"
[ ! -e "$OUTSIDE_DIR/pinned-marker" ] || fail "replacement symlink received a privileged write"

# A link to an arbitrary location and a symlinked volume parent must fail closed.
DIR_LINK="$TMP_DIR/arbitrary-link"
ln -s "$OUTSIDE_DIR" "$DIR_LINK"
if transmission_require_storage_root "$MEDIA_ROOT" > "$TMP_DIR/arbitrary.out" 2>&1; then
    fail "arbitrary storage symlink was accepted"
else
    status=$?
fi
[ "$status" -eq 1 ] || fail "arbitrary storage symlink returned status $status"

REAL_VOLUME="$TMP_DIR/real-volume"
mkdir -p "$REAL_VOLUME/transmission"
ln -s "$REAL_VOLUME" "$MEDIA_ROOT/alias-volume"
DIR_LINK="$MEDIA_ROOT/alias-volume/transmission"
if transmission_require_storage_root "$MEDIA_ROOT" > "$TMP_DIR/parent-symlink.out" 2>&1; then
    fail "storage root beneath a symlinked volume parent was accepted"
else
    status=$?
fi
[ "$status" -eq 1 ] || fail "symlinked volume parent returned status $status"

DIR_LINK="$DANGLING_LINK"
if transmission_require_storage_root "$MEDIA_ROOT" > "$TMP_DIR/dangling.out" 2>&1; then
    fail "dangling managed storage link was accepted"
else
    status=$?
fi
[ "$status" -eq 1 ] || fail "dangling storage link returned status $status"

DIR_LINK="$REAL_VOLUME/transmission"
if transmission_require_storage_root "$MEDIA_ROOT" > "$TMP_DIR/direct.out" 2>&1; then
    fail "non-symlink storage root was accepted"
else
    status=$?
fi
[ "$status" -eq 1 ] || fail "non-symlink storage root returned status $status"
[ ! -e "$TMP_DIR/missing-volume/transmission" ] || fail "missing volume was unexpectedly created"

grep -F 'transmission_require_storage_root || return 1' "$SCRIPT" >/dev/null ||
    fail "func_start bypasses the managed storage-root check"
echo "Transmission managed media link validation and descriptor pinning: PASS"
