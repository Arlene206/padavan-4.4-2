#!/bin/sh
set -eu
TEST_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
SCRIPT="$TEST_DIR/../transmission.sh"
TMP_DIR=$(mktemp -d "${TMPDIR:-/tmp}/transmission-storage-path.XXXXXX")
trap 'rm -rf "$TMP_DIR"' 0
trap 'exit 1' HUP INT TERM
fail() { echo "Transmission storage path symlink regression: FAIL: $*" >&2; exit 1; }
sed '/^[[:space:]]*case "\${1:-}" in/,$d' "$SCRIPT" > "$TMP_DIR/functions.sh"
[ -s "$TMP_DIR/functions.sh" ] || fail "could not extract lifecycle functions"
if grep -F 'case "${1:-}" in' "$TMP_DIR/functions.sh" >/dev/null; then
    fail "lifecycle argument validation must not be sourced by the regression"
fi
logger() { :; }
SVC_NAME=transmission
CONFIG_TMP=
CONFIG_TMP_OWNED=0
. "$TMP_DIR/functions.sh"

# Settings publication must preserve helper errors after the target becomes
# visible, while accepting only a verified EEXIST race from a concurrent start.
TRANSMISSION_TEST_DIR="$TMP_DIR/publish"
mkdir -p "$TRANSMISSION_TEST_DIR"
TRANSMISSION_TEST_CONFIG_FILE="$TRANSMISSION_TEST_DIR/settings.json"
TRANSMISSION_TEST_LOG="$TMP_DIR/storage-file-ops.log"
TRANSMISSION_FILE_OPS_STUB="$TMP_DIR/storage-file-ops"
cat > "$TRANSMISSION_FILE_OPS_STUB" <<'STUB'
#!/bin/sh
printf '%s\n' "$*" >> "$TRANSMISSION_TEST_LOG" || exit 91
case "$1" in
    exists)
        [ "$#" -eq 3 ] && [ "$2" = 5 ] && [ "$3" = settings.json ] || exit 90
        [ -f "$TRANSMISSION_TEST_CONFIG_FILE" ] && exit 0
        exit 1
        ;;
    ensure)
        [ "$#" -eq 4 ] && [ "$2" = 5 ] && [ "$3" = settings.json ] && [ "$4" = 600 ] || exit 90
        [ -f "$TRANSMISSION_TEST_CONFIG_FILE" ] || exit 1
        exit "${TRANSMISSION_TEST_ENSURE_STATUS:-0}"
        ;;
    create|publish)
        [ "$#" -eq 4 ] && [ "$2" = 5 ] &&
        [ "$3" = settings.json ] && [ "$4" = 600 ] || exit 90
        if [ "$1" = create ]; then
            transmission_test_status=${TRANSMISSION_TEST_CREATE_STATUS:-0}
        else
            transmission_test_status=${TRANSMISSION_TEST_PUBLISH_STATUS:-0}
        fi
        case "$transmission_test_status" in
            17) cat >/dev/null || exit 92 ;;
            *) cat > "$TRANSMISSION_TEST_CONFIG_FILE" || exit 92 ;;
        esac
        exit "$transmission_test_status"
        ;;
esac
exit 90
STUB
chmod 700 "$TRANSMISSION_FILE_OPS_STUB"
TRANSMISSION_FILE_OPS="$TRANSMISSION_FILE_OPS_STUB"
CONFIG_FILE="$TRANSMISSION_TEST_CONFIG_FILE"
DIR_CFG="$TRANSMISSION_TEST_DIR"
TRANSMISSION_TEST_CREATE_STATUS=0
TRANSMISSION_TEST_PUBLISH_STATUS=0
TRANSMISSION_TEST_ENSURE_STATUS=0
export TRANSMISSION_FILE_OPS CONFIG_FILE DIR_CFG
export TRANSMISSION_TEST_CONFIG_FILE TRANSMISSION_TEST_LOG
export TRANSMISSION_TEST_CREATE_STATUS TRANSMISSION_TEST_PUBLISH_STATUS TRANSMISSION_TEST_ENSURE_STATUS

# First-time create succeeds and removes the private generator output.
CONFIG_TMP="$TMP_DIR/settings-create"
printf 'created-settings\n' > "$CONFIG_TMP"
CONFIG_TMP_OWNED=1
transmission_settings_present=0
: > "$TRANSMISSION_TEST_LOG"
transmission_publish_settings_file || fail "first-time settings create failed"
[ "$(cat "$CONFIG_FILE")" = "created-settings" ] || fail "create did not publish generated settings"
[ -z "$CONFIG_TMP" ] && [ "$CONFIG_TMP_OWNED" -eq 0 ] || fail "successful create retained its staging file"
[ "$(cat "$TRANSMISSION_TEST_LOG")" = "create 5 settings.json 600" ] || fail "create used the wrong storage-file operation"

# A concurrent creator may win with EEXIST; validate the winner without
# replacing its bytes or misinterpreting an arbitrary error as a race.
printf 'concurrent-winner\n' > "$CONFIG_FILE"
CONFIG_TMP="$TMP_DIR/settings-race"
printf 'losing-settings\n' > "$CONFIG_TMP"
CONFIG_TMP_OWNED=1
transmission_settings_present=0
TRANSMISSION_TEST_CREATE_STATUS=17
: > "$TRANSMISSION_TEST_LOG"
transmission_publish_settings_file || fail "safe EEXIST winner was rejected"
[ "$(cat "$CONFIG_FILE")" = "concurrent-winner" ] || fail "EEXIST race overwrote the winner"
[ "$(cat "$TRANSMISSION_TEST_LOG")" = "$(printf 'create 5 settings.json 600\nexists 5 settings.json\nensure 5 settings.json 600')" ] ||
    fail "EEXIST winner was not re-synced through ensure"

# Do not accept a visible EEXIST winner if its durability repair fails.
CONFIG_TMP="$TMP_DIR/settings-race-eio"
printf 'losing-settings\n' > "$CONFIG_TMP"
CONFIG_TMP_OWNED=1
transmission_settings_present=0
TRANSMISSION_TEST_CREATE_STATUS=17
TRANSMISSION_TEST_ENSURE_STATUS=5
: > "$TRANSMISSION_TEST_LOG"
if transmission_publish_settings_file; then
    fail "EEXIST winner with failed durability repair was accepted"
else
    transmission_test_status=$?
fi
[ "$transmission_test_status" -eq 5 ] || fail "EEXIST winner ensure EIO was not preserved"
[ "$(cat "$CONFIG_FILE")" = "concurrent-winner" ] || fail "failed EEXIST repair overwrote the winner"
[ -f "$CONFIG_TMP" ] && [ "$CONFIG_TMP_OWNED" -eq 1 ] || fail "failed EEXIST repair discarded the private stage"
[ "$(cat "$TRANSMISSION_TEST_LOG")" = "$(printf 'create 5 settings.json 600\nexists 5 settings.json\nensure 5 settings.json 600')" ] ||
    fail "failed EEXIST repair skipped ensure"
failed_config_tmp="$CONFIG_TMP"
transmission_start_fail "test EEXIST ensure cleanup" >/dev/null 2>&1 || :
[ ! -e "$failed_config_tmp" ] || fail "failed EEXIST repair stage was not cleaned"

# A directory-fsync EIO can be reported after the destination is visible.
# The launcher must still fail and leave its owned staging file for cleanup.
CONFIG_TMP="$TMP_DIR/settings-create-eio"
printf 'new-visible-settings\n' > "$CONFIG_TMP"
CONFIG_TMP_OWNED=1
transmission_settings_present=0
TRANSMISSION_TEST_CREATE_STATUS=5
: > "$TRANSMISSION_TEST_LOG"
if transmission_publish_settings_file; then
    fail "post-publication create EIO was accepted"
else
    transmission_test_status=$?
fi
[ "$transmission_test_status" -eq 5 ] || fail "create EIO status was not preserved"
[ "$(cat "$CONFIG_FILE")" = "new-visible-settings" ] || fail "create EIO fixture did not expose the published target"
[ -f "$CONFIG_TMP" ] && [ "$CONFIG_TMP_OWNED" -eq 1 ] || fail "failed create discarded its private staging file"
failed_config_tmp="$CONFIG_TMP"
transmission_start_fail "test create cleanup" >/dev/null 2>&1 || :
[ ! -e "$failed_config_tmp" ] || fail "failed create staging file was not cleaned by startup failure"
[ "$CONFIG_TMP_OWNED" -eq 0 ] || fail "failed create cleanup retained ownership"

# Replacing an empty existing settings file uses atomic publish, and a failed
# publish after visibility must likewise propagate EIO.
: > "$CONFIG_FILE"
CONFIG_TMP="$TMP_DIR/settings-publish"
printf 'published-settings\n' > "$CONFIG_TMP"
CONFIG_TMP_OWNED=1
transmission_settings_present=1
TRANSMISSION_TEST_PUBLISH_STATUS=0
: > "$TRANSMISSION_TEST_LOG"
transmission_publish_settings_file || fail "atomic settings publish failed"
[ "$(cat "$CONFIG_FILE")" = "published-settings" ] || fail "publish did not replace the empty settings file"
[ -z "$CONFIG_TMP" ] && [ "$CONFIG_TMP_OWNED" -eq 0 ] || fail "successful publish retained its staging file"
[ "$(cat "$TRANSMISSION_TEST_LOG")" = "publish 5 settings.json 600" ] || fail "existing settings did not use replace publication"

printf 'previous-settings\n' > "$CONFIG_FILE"
CONFIG_TMP="$TMP_DIR/settings-publish-eio"
printf 'visible-after-eio\n' > "$CONFIG_TMP"
CONFIG_TMP_OWNED=1
transmission_settings_present=1
TRANSMISSION_TEST_PUBLISH_STATUS=5
: > "$TRANSMISSION_TEST_LOG"
if transmission_publish_settings_file; then
    fail "post-publication replace EIO was accepted"
else
    transmission_test_status=$?
fi
[ "$transmission_test_status" -eq 5 ] || fail "publish EIO status was not preserved"
[ "$(cat "$CONFIG_FILE")" = "visible-after-eio" ] || fail "publish EIO fixture did not expose the destination"
[ -f "$CONFIG_TMP" ] && [ "$CONFIG_TMP_OWNED" -eq 1 ] || fail "failed publish discarded its staging file"
failed_config_tmp="$CONFIG_TMP"
transmission_start_fail "test publish cleanup" >/dev/null 2>&1 || :
[ ! -e "$failed_config_tmp" ] || fail "failed publish staging file was not cleaned"

# Existing settings must be re-synced before the daemon uses them.
: > "$TRANSMISSION_TEST_LOG"
TRANSMISSION_TEST_ENSURE_STATUS=0
transmission_ensure_settings_durable || fail "existing settings durability repair failed"
[ "$(cat "$TRANSMISSION_TEST_LOG")" = "ensure 5 settings.json 600" ] ||
    fail "existing settings durability repair used the wrong operation"

# EEXIST without a safe, visible winner remains a failure.
rm -f "$CONFIG_FILE"
CONFIG_TMP="$TMP_DIR/settings-missing-winner"
printf 'losing-settings\n' > "$CONFIG_TMP"
CONFIG_TMP_OWNED=1
transmission_settings_present=0
TRANSMISSION_TEST_CREATE_STATUS=17
: > "$TRANSMISSION_TEST_LOG"
if transmission_publish_settings_file; then
    fail "EEXIST without a settings winner was accepted"
else
    transmission_test_status=$?
fi
[ "$transmission_test_status" -eq 17 ] || fail "missing-winner EEXIST status was not preserved"
[ ! -e "$CONFIG_FILE" ] || fail "missing-winner EEXIST created a target"
failed_config_tmp="$CONFIG_TMP"
transmission_start_fail "test missing winner cleanup" >/dev/null 2>&1 || :
[ ! -e "$failed_config_tmp" ] || fail "missing-winner staging file was not cleaned"

TRANSMISSION_FILE_OPS=/sbin/storage_file
export TRANSMISSION_FILE_OPS
unset TRANSMISSION_TEST_CONFIG_FILE TRANSMISSION_TEST_LOG
unset TRANSMISSION_TEST_CREATE_STATUS TRANSMISSION_TEST_PUBLISH_STATUS TRANSMISSION_TEST_ENSURE_STATUS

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

# Every writable service child must remain attached to its opened inode.
CHILD_MEDIA="$TMP_DIR/child-media"
CHILD_VOLUME="$CHILD_MEDIA/volume2"
CHILD_REAL="$CHILD_VOLUME/transmission"
CHILD_LINK="$TMP_DIR/child-transmission-link"
mkdir -p "$CHILD_REAL/config" "$CHILD_REAL/incomplete" "$CHILD_REAL/watch" "$CHILD_VOLUME/Downloads"
ln -s "$CHILD_REAL" "$CHILD_LINK"
(
    DIR_LINK="$CHILD_LINK"
    transmission_require_storage_root "$CHILD_MEDIA" || exit 1
    transmission_pin_start_directories || exit 1
    [ "$DIR_CFG" = "/proc/self/fd/5/." ] || exit 1
    [ "$DIR_DL1" = "/proc/self/fd/6/." ] || exit 1
    [ "$DIR_DL2" = "/proc/self/fd/7/." ] || exit 1
    [ "$DIR_DL3" = "/proc/self/fd/9/." ] || exit 1

    for child in config incomplete watch; do
        mv "$CHILD_REAL/$child" "$CHILD_REAL/$child-original" || exit 1
        ln -s "$OUTSIDE_DIR" "$CHILD_REAL/$child" || exit 1
        case "$child" in
            config) child_fd="$DIR_CFG" ;;
            incomplete) child_fd="$DIR_DL2" ;;
            watch) child_fd="$DIR_DL3" ;;
        esac
        printf '%s\n' pinned > "$child_fd/pinned-marker" || exit 1
        [ -f "$CHILD_REAL/$child-original/pinned-marker" ] || exit 1
        [ ! -e "$OUTSIDE_DIR/pinned-marker" ] || exit 1
        rm "$CHILD_REAL/$child" || exit 1
        mv "$CHILD_REAL/$child-original" "$CHILD_REAL/$child" || exit 1
    done

    mv "$CHILD_VOLUME/Downloads" "$CHILD_VOLUME/Downloads-original" || exit 1
    ln -s "$OUTSIDE_DIR" "$CHILD_VOLUME/Downloads" || exit 1
    printf '%s\n' pinned > "$DIR_DL1/pinned-marker" || exit 1
    [ -f "$CHILD_VOLUME/Downloads-original/pinned-marker" ] || exit 1
    [ ! -e "$OUTSIDE_DIR/pinned-marker" ] || exit 1
    rm "$CHILD_VOLUME/Downloads" || exit 1
    mv "$CHILD_VOLUME/Downloads-original" "$CHILD_VOLUME/Downloads" || exit 1
) || fail "pinned Transmission child descriptors followed replaced directory names"

# Missing sibling Downloads uses the in-root fallback, which is also pinned.
rm -rf "$CHILD_VOLUME/Downloads"
(
    DIR_LINK="$CHILD_LINK"
    transmission_require_storage_root "$CHILD_MEDIA" || exit 1
    transmission_pin_start_directories || exit 1
    [ "$DIR_DL1" = "/proc/self/fd/6/." ] || exit 1
    [ -d "$CHILD_REAL/downloads" ] || exit 1
) || fail "Transmission downloads fallback was not pinned"

# A symlinked child must fail before any service permissions or writes.
for child in config incomplete watch; do
    mv "$CHILD_REAL/$child" "$CHILD_REAL/$child-original"
    ln -s "$OUTSIDE_DIR" "$CHILD_REAL/$child"
    if (
        DIR_LINK="$CHILD_LINK"
        transmission_require_storage_root "$CHILD_MEDIA" && transmission_pin_start_directories
    ); then
        fail "symlinked Transmission $child directory was accepted"
    fi
    rm "$CHILD_REAL/$child"
    mv "$CHILD_REAL/$child-original" "$CHILD_REAL/$child"
done
ln -s "$OUTSIDE_DIR" "$CHILD_VOLUME/Downloads"
if (
    DIR_LINK="$CHILD_LINK"
    transmission_require_storage_root "$CHILD_MEDIA" && transmission_pin_start_directories
); then
    fail "symlinked sibling Downloads directory was accepted"
fi
rm "$CHILD_VOLUME/Downloads"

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
grep -F 'transmission_pin_start_directories || return 1' "$SCRIPT" >/dev/null ||
    fail "func_start bypasses child directory descriptor pinning"
pin_line=$(grep -n -F 'transmission_pin_start_directories || return 1' "$SCRIPT" | cut -d: -f1)
lock_line=$(grep -n -F 'if ! chmod 700 "$DIR_CFG"; then' "$SCRIPT" | cut -d: -f1)
owner_lock_line=$(grep -n -F 'if ! /sbin/storage_tree_permissions 5 nobody -; then' "$SCRIPT" | head -n 1 | cut -d: -f1)
tree_validate_line=$(grep -n -F '"$TRANSMISSION_TREE_PERMISSIONS" 5 - -' "$SCRIPT" | cut -d: -f1)
settings_line=$(grep -n -F 'if "$TRANSMISSION_FILE_OPS" exists 5 settings.json; then' "$SCRIPT" | cut -d: -f1)
settings_ensure_call_line=$(grep -n -F 'if transmission_ensure_settings_durable; then' "$SCRIPT" | tail -n 1 | cut -d: -f1)
settings_create_line=$(grep -n -F '"$TRANSMISSION_FILE_OPS" create 5 settings.json 600 < "$CONFIG_TMP"' "$SCRIPT" | cut -d: -f1)
settings_publish_line=$(grep -n -F '"$TRANSMISSION_FILE_OPS" publish 5 settings.json 600 < "$CONFIG_TMP"' "$SCRIPT" | cut -d: -f1)
settings_publish_call_line=$(grep -n -F 'if transmission_publish_settings_file; then' "$SCRIPT" | cut -d: -f1)
log_line=$(grep -n -F '"$TRANSMISSION_FILE_OPS" exec-leaf 8 transmission.log' "$SCRIPT" | cut -d: -f1)
grep -F 'TRANSMISSION_TREE_PERMISSIONS="/sbin/storage_tree_permissions"' "$SCRIPT" >/dev/null ||
    fail "strict config-tree validator path is not fixed to the firmware applet"
[ -n "$pin_line" ] && [ -n "$lock_line" ] && [ -n "$owner_lock_line" ] && [ -n "$tree_validate_line" ] && [ -n "$settings_line" ] && [ -n "$settings_ensure_call_line" ] && [ -n "$settings_create_line" ] && [ -n "$settings_publish_line" ] && [ -n "$settings_publish_call_line" ] && [ -n "$log_line" ] ||
    fail "missing pinned config/tree-owner/tree-validation/atomic settings/log operations"
grep -F 'transmission_publish_settings_file' "$SCRIPT" >/dev/null ||
    fail "settings publication bypasses the status-preserving helper"
if grep -F 'mv "$CONFIG_TMP" "$CONFIG_FILE"' "$SCRIPT" >/dev/null; then
    fail "settings publication bypasses the shared fsyncing storage-file helper"
fi
[ "$pin_line" -lt "$lock_line" ] && [ "$lock_line" -lt "$owner_lock_line" ] &&
    [ "$owner_lock_line" -lt "$tree_validate_line" ] && [ "$tree_validate_line" -lt "$settings_line" ] &&
    [ "$settings_line" -lt "$settings_ensure_call_line" ] && [ "$settings_ensure_call_line" -lt "$log_line" ] ||
    fail "config ownership must be locked before strict validation and leaf access/launch"
grep -F "stat -L -c '%a' \"\$DIR_CFG\"" "$SCRIPT" >/dev/null ||
    fail "effective config directory mode is not verified"
grep -F -- '-x "$DIR_CFG/transmission.pid"' "$SCRIPT" >/dev/null ||
    fail "Transmission daemon pidfile is not confined beneath the pinned config directory"
if grep -F 'if [ -L "$CONFIG_FILE" ]' "$SCRIPT" >/dev/null ||
   grep -F '"${DIR_LINK}/transmission.log"' "$SCRIPT" >/dev/null; then
    fail "path-only Transmission settings/log leaf access returned"
fi
echo "Transmission managed root, settings leaf and log descriptor validation: PASS"
