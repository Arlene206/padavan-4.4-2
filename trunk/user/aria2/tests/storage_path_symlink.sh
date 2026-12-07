#!/bin/sh
set -eu

TEST_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
SCRIPT="$TEST_DIR/../aria.sh"
TMP_DIR=$(mktemp -d "${TMPDIR:-/tmp}/aria2-storage-path.XXXXXX")
trap 'rm -rf "$TMP_DIR"' 0
trap 'exit 1' HUP INT TERM

fail()
{
    echo "Aria2 storage path symlink regression: FAIL: $*" >&2
    exit 1
}

sed '/^case "$1" in/,$d' "$SCRIPT" > "$TMP_DIR/functions.sh"
[ -s "$TMP_DIR/functions.sh" ] || fail "could not extract launcher functions"
logger() { :; }
. "$TMP_DIR/functions.sh"

MEDIA_ROOT="$TMP_DIR/media"
VOLUME_ROOT="$MEDIA_ROOT/volume"
STORAGE_ROOT="$VOLUME_ROOT/aria"
MANAGED_LINK="$TMP_DIR/managed-aria"
OUTSIDE="$TMP_DIR/outside"
mkdir -p "$STORAGE_ROOT" "$OUTSIDE" "$VOLUME_ROOT/Downloads"
printf '%s\n' outside-sentinel > "$OUTSIDE/sentinel"
ln -s "$STORAGE_ROOT" "$MANAGED_LINK"

(
    DIR_LINK="$MANAGED_LINK"
    aria_require_storage_root "$MEDIA_ROOT" || exit 1
    [ "$DIR_LINK" = "/proc/self/fd/8/." ] || exit 1
    [ "$ARIA_STORAGE_REAL_ROOT" = "$STORAGE_ROOT" ] || exit 1

    # Replacing the writable volume's leaf after pinning must not redirect
    # later daemon-side paths through DIR_LINK.
    mv "$STORAGE_ROOT" "$VOLUME_ROOT/aria-original" || exit 1
    ln -s "$OUTSIDE" "$STORAGE_ROOT" || exit 1
    printf '%s\n' pinned > "$DIR_LINK/pinned-marker" || exit 1
    [ -f "$VOLUME_ROOT/aria-original/pinned-marker" ] || exit 1
    [ ! -e "$OUTSIDE/pinned-marker" ] || exit 1
    rm "$STORAGE_ROOT" || exit 1
    mv "$VOLUME_ROOT/aria-original" "$STORAGE_ROOT" || exit 1
) || fail "pinned media root followed a replaced storage leaf"

# The config and sibling Downloads folders are pinned independently from the
# C-published service root. Replacing either visible name after pinning must
# not redirect writes performed through the inherited directory descriptors.
(
    DIR_LINK="$MANAGED_LINK"
    aria_require_storage_root "$MEDIA_ROOT" || { echo "managed root pin failed" >&2; exit 1; }
    aria_pin_start_directories || { echo "config/download directory pin failed" >&2; exit 1; }
    [ "$DIR_CFG" = "/proc/self/fd/7/." ] || exit 1
    [ "$DIR_DL1" = "/proc/self/fd/9/." ] || exit 1

    mv "$STORAGE_ROOT/config" "$STORAGE_ROOT/config-original" || exit 1
    ln -s "$OUTSIDE" "$STORAGE_ROOT/config" || exit 1
    printf '%s\\n' pinned-config > "$DIR_CFG/pinned-marker" || exit 1
    [ -f "$STORAGE_ROOT/config-original/pinned-marker" ] || exit 1
    [ ! -e "$OUTSIDE/pinned-marker" ] || exit 1
    rm "$STORAGE_ROOT/config" || exit 1
    mv "$STORAGE_ROOT/config-original" "$STORAGE_ROOT/config" || exit 1

    mv "$VOLUME_ROOT/Downloads" "$VOLUME_ROOT/Downloads-original" || exit 1
    ln -s "$OUTSIDE" "$VOLUME_ROOT/Downloads" || exit 1
    printf '%s\\n' pinned-download > "$DIR_DL1/pinned-marker" || exit 1
    [ -f "$VOLUME_ROOT/Downloads-original/pinned-marker" ] || exit 1
    [ ! -e "$OUTSIDE/pinned-marker" ] || exit 1
    rm "$VOLUME_ROOT/Downloads" || exit 1
    mv "$VOLUME_ROOT/Downloads-original" "$VOLUME_ROOT/Downloads" || exit 1
) || fail "pinned config/download descriptors followed replaced directory names"

# A missing sibling Downloads directory retains the legacy private fallback
# below /mnt/aria, but that fallback must also be pinned.
rm -rf "$VOLUME_ROOT/Downloads"
(
    DIR_LINK="$MANAGED_LINK"
    aria_require_storage_root "$MEDIA_ROOT" || exit 1
    aria_pin_start_directories || exit 1
    [ "$DIR_DL1" = "/proc/self/fd/9/." ] || exit 1
    [ -d "$STORAGE_ROOT/downloads" ] || exit 1
    printf '%s\\n' fallback > "$DIR_DL1/fallback-marker" || exit 1
    [ -f "$STORAGE_ROOT/downloads/fallback-marker" ] || exit 1
) || fail "pinned downloads fallback was not safely provisioned"

# A pre-existing symlinked child directory is rejected rather than followed.
# Move the real directory aside first; otherwise ln -s treats an existing
# destination directory as a container and creates the link inside it.
mv "$STORAGE_ROOT/config" "$STORAGE_ROOT/config-real"
ln -s "$OUTSIDE" "$STORAGE_ROOT/config"
if (
    DIR_LINK="$MANAGED_LINK"
    aria_require_storage_root "$MEDIA_ROOT" && aria_pin_start_directories
); then
    fail "symlinked config directory was accepted"
fi
rm "$STORAGE_ROOT/config"
mv "$STORAGE_ROOT/config-real" "$STORAGE_ROOT/config"

expect_storage_root_rejected()
{
    name=$1
    media_root=$2
    link_path=$3
    if (DIR_LINK="$link_path"; aria_require_storage_root "$media_root"); then
        fail "$name storage root was accepted"
    fi
}

mkdir -p "$TMP_DIR/direct-root"
expect_storage_root_rejected direct-directory "$MEDIA_ROOT" "$TMP_DIR/direct-root"
ln -s "$OUTSIDE" "$TMP_DIR/unrelated-link"
expect_storage_root_rejected unrelated-symlink "$MEDIA_ROOT" "$TMP_DIR/unrelated-link"
ln -s "$MEDIA_ROOT/missing/aria" "$TMP_DIR/managed-dangling-link"
expect_storage_root_rejected dangling-volume "$MEDIA_ROOT" "$TMP_DIR/managed-dangling-link"
ln -s "$VOLUME_ROOT" "$MEDIA_ROOT/volume-alias"
ln -s "$MEDIA_ROOT/volume-alias/aria" "$TMP_DIR/symlink-parent-link"
expect_storage_root_rejected symlink-volume-parent "$MEDIA_ROOT" "$TMP_DIR/symlink-parent-link"
mv "$STORAGE_ROOT" "$VOLUME_ROOT/aria-real"
ln -s "$OUTSIDE" "$STORAGE_ROOT"
ln -s "$STORAGE_ROOT" "$TMP_DIR/symlink-leaf-link"
expect_storage_root_rejected symlink-target-leaf "$MEDIA_ROOT" "$TMP_DIR/symlink-leaf-link"
mkdir -p "$VOLUME_ROOT/nested/aria"
ln -s "$VOLUME_ROOT/nested/aria" "$TMP_DIR/nested-volume-link"
expect_storage_root_rejected nested-volume-component "$MEDIA_ROOT" "$TMP_DIR/nested-volume-link"
[ "$(cat "$OUTSIDE/sentinel")" = outside-sentinel ] || fail "rejected link checks modified an outside target"

REAL_DIR="$TMP_DIR/real-config"
NEW_DIR="$TMP_DIR/new-config"
LINK_DIR="$TMP_DIR/config-link"
DANGLING_LINK="$TMP_DIR/dangling-link"
mkdir -p "$REAL_DIR"
printf 'preserve\n' > "$REAL_DIR/marker"
ln -s "$REAL_DIR" "$LINK_DIR"
ln -s "$TMP_DIR/missing-target" "$DANGLING_LINK"

aria_require_dir "$REAL_DIR" || fail "real directory was rejected"
aria_require_dir "$NEW_DIR" || fail "new directory could not be created"
[ -d "$NEW_DIR" ] || fail "new directory was not published"

if aria_require_dir "$LINK_DIR" > "$TMP_DIR/symlink.out" 2>&1; then
    fail "directory symlink was accepted"
else
    status=$?
fi
[ "$status" -eq 1 ] || fail "directory symlink returned status $status"
[ -f "$REAL_DIR/marker" ] || fail "symlink target marker disappeared"
[ "$(cat "$REAL_DIR/marker")" = preserve ] || fail "symlink target contents changed"

if aria_require_dir "$DANGLING_LINK" > "$TMP_DIR/dangling.out" 2>&1; then
    fail "dangling directory symlink was accepted"
else
    status=$?
fi
[ "$status" -eq 1 ] || fail "dangling directory symlink returned status $status"
[ ! -e "$TMP_DIR/missing-target" ] || fail "dangling target directory was created"

REAL_FILE="$REAL_DIR/session.list"
LINK_FILE="$TMP_DIR/session-link"
DANGLING_FILE="$TMP_DIR/session-dangling"
printf 'sentinel\n' > "$REAL_FILE"
ln -s "$REAL_FILE" "$LINK_FILE"
ln -s "$TMP_DIR/missing-file" "$DANGLING_FILE"

aria_validate_file_path "$REAL_FILE" || fail "regular file was rejected"
aria_validate_file_path "$TMP_DIR/absent-file" || fail "missing file path was rejected"
if aria_validate_file_path "$LINK_FILE" > "$TMP_DIR/file-link.out" 2>&1; then
    fail "symlinked config/session file was accepted"
else
    status=$?
fi
[ "$status" -eq 1 ] || fail "symlinked file path returned status $status"
[ "$(cat "$REAL_FILE")" = sentinel ] || fail "symlink target file was modified"
if aria_validate_file_path "$DANGLING_FILE" > "$TMP_DIR/file-dangling.out" 2>&1; then
    fail "dangling config/session file symlink was accepted"
else
    status=$?
fi
[ "$status" -eq 1 ] || fail "dangling file symlink returned status $status"
[ ! -e "$TMP_DIR/missing-file" ] || fail "dangling file symlink target was created"

root_guard_line=$(grep -n -F 'if ! aria_require_storage_root; then' "$SCRIPT" | cut -d: -f1)
config_guard_line=$(grep -n -F 'aria_validate_file_path "$FILE_CONF"' "$SCRIPT" | cut -d: -f1)
[ -n "$root_guard_line" ] && [ "$root_guard_line" -lt "$config_guard_line" ] || fail "managed root must be pinned before storage config operations"

for expected in \
    'aria_pin_start_directories' \
    'aria_validate_file_path "$FILE_CONF"' \
    'aria_validate_file_path "$FILE_LIST"' \
    'DIR_CFG="/proc/self/fd/7/."' \
    'DIR_DL1="/proc/self/fd/9/."' \
    '/sbin/storage_tree_permissions 9 - 777'; do
    grep -F "$expected" "$SCRIPT" >/dev/null || fail "missing production guard: $expected"
done
config_guard_line=$(grep -n -F 'aria_validate_file_path "$FILE_CONF"' "$SCRIPT" | cut -d: -f1)
list_guard_line=$(grep -n -F 'aria_validate_file_path "$FILE_LIST"' "$SCRIPT" | cut -d: -f1)
touch_line=$(grep -n -F 'touch "$FILE_LIST"' "$SCRIPT" | cut -d: -f1)
permissions_line=$(grep -n -F '/sbin/storage_tree_permissions 9 - 777' "$SCRIPT" | cut -d: -f1)
[ "$config_guard_line" -lt "$touch_line" ] || fail "config guard must precede session-list touch"
[ "$list_guard_line" -lt "$touch_line" ] || fail "session-list guard must precede touch"
[ "$list_guard_line" -lt "$permissions_line" ] || fail "session-list guard must precede descriptor-safe download permission update"

echo "Aria2 storage directory and file symlinks fail closed: PASS"
