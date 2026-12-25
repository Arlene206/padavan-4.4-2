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

sed '/^[[:space:]]*case "\${1:-}" in/,$d' "$SCRIPT" > "$TMP_DIR/functions.sh"
[ -s "$TMP_DIR/functions.sh" ] || fail "could not extract launcher functions"
if grep -F 'case "${1:-}" in' "$TMP_DIR/functions.sh" >/dev/null; then
    fail "lifecycle argument validation must not be sourced by the regression"
fi
logger() { :; }
. "$TMP_DIR/functions.sh"

# A post-publication directory-fsync error leaves the destination visible but
# must not be mistaken for the EEXIST race from a concurrent config creator.
STORAGE_FILE_STUB="$TMP_DIR/storage-file-stub"
STORAGE_FILE_STUB_LOG="$TMP_DIR/storage-file-stub.log"
cat > "$STORAGE_FILE_STUB" <<'STUB'
#!/bin/sh
case "$1" in
    exists)
        [ "$#" -eq 3 ] && [ "$2" = 7 ] && [ "$3" = aria2.conf ] || exit 90
        printf '%s\n' "$*" >> "$ARIA_TEST_FILE_OPS_LOG" || exit 91
        exit "${ARIA_TEST_EXISTS_STATUS:-0}"
        ;;
    ensure)
        [ "$#" -eq 4 ] && [ "$2" = 7 ] && [ "$3" = aria2.conf ] && [ "$4" = 0600 ] || exit 90
        printf '%s\n' "$*" >> "$ARIA_TEST_FILE_OPS_LOG" || exit 91
        exit "${ARIA_TEST_ENSURE_STATUS:-0}"
        ;;
esac
exit 90
STUB
chmod 700 "$STORAGE_FILE_STUB"
ARIA_FILE_OPS="$STORAGE_FILE_STUB"
ARIA_TEST_FILE_OPS_LOG="$STORAGE_FILE_STUB_LOG"
ARIA_TEST_EXISTS_STATUS=0
ARIA_TEST_ENSURE_STATUS=0
export ARIA_FILE_OPS ARIA_TEST_FILE_OPS_LOG ARIA_TEST_EXISTS_STATUS ARIA_TEST_ENSURE_STATUS
aria_config_create_race_is_safe 17 || fail "safe EEXIST winner was rejected"
[ "$(cat "$STORAGE_FILE_STUB_LOG")" = "$(printf 'exists 7 aria2.conf\nensure 7 aria2.conf 0600')" ] ||
    fail "EEXIST winner was not re-synced through ensure"

: > "$STORAGE_FILE_STUB_LOG"
for failed_status in 4 5 13; do
    if aria_config_create_race_is_safe "$failed_status"; then
        fail "non-EEXIST publication failure $failed_status was accepted"
    fi
done
[ ! -s "$STORAGE_FILE_STUB_LOG" ] ||
    fail "non-EEXIST publication failure performed a misleading winner check"

ARIA_TEST_ENSURE_STATUS=5
: > "$STORAGE_FILE_STUB_LOG"
if aria_config_create_race_is_safe 17; then
    fail "EEXIST winner with failed durability repair was accepted"
fi
[ "$(cat "$STORAGE_FILE_STUB_LOG")" = "$(printf 'exists 7 aria2.conf\nensure 7 aria2.conf 0600')" ] ||
    fail "EEXIST winner durability repair was not attempted"
ARIA_TEST_ENSURE_STATUS=0
: > "$STORAGE_FILE_STUB_LOG"

ARIA_TEST_EXISTS_STATUS=1
if aria_config_create_race_is_safe 17; then
    fail "EEXIST without a visible config winner was accepted"
fi
ARIA_TEST_EXISTS_STATUS=13
if aria_config_create_race_is_safe 17; then
    fail "EEXIST with an unsafe config winner was accepted"
fi
[ "$(cat "$STORAGE_FILE_STUB_LOG")" = "$(printf 'exists 7 aria2.conf\nexists 7 aria2.conf')" ] ||
    fail "EEXIST winner validation did not run for both collision cases"
ARIA_FILE_OPS=/sbin/storage_file
export ARIA_FILE_OPS
unset ARIA_TEST_FILE_OPS_LOG ARIA_TEST_EXISTS_STATUS ARIA_TEST_ENSURE_STATUS
ARIA_SECRET_TEST_DIR="$TMP_DIR/aria-secret"
mkdir -p "$ARIA_SECRET_TEST_DIR"
ARIA_SECRET_TEST_FILE="$ARIA_SECRET_TEST_DIR/aria2.rpc-secret"
ARIA_SECRET_TEST_LOG="$TMP_DIR/aria-secret-file-ops.log"
ARIA_SECRET_FILE_OPS_STUB="$TMP_DIR/aria-secret-file-ops"
cat > "$ARIA_SECRET_FILE_OPS_STUB" <<'STUB'
#!/bin/sh
printf '%s\n' "$*" >> "$ARIA_SECRET_TEST_LOG" || exit 91
case "$1" in
    exists)
        [ "$#" -eq 3 ] && [ "$2" = 7 ] && [ "$3" = aria2.rpc-secret ] || exit 90
        [ -e "$ARIA_SECRET_TEST_FILE" ] && [ ! -L "$ARIA_SECRET_TEST_FILE" ] &&
        [ -f "$ARIA_SECRET_TEST_FILE" ] &&
        [ "$(stat -c '%h' "$ARIA_SECRET_TEST_FILE" 2>/dev/null)" = 1 ] || exit 1
        exit 0
        ;;
    ensure)
        [ "$#" -eq 4 ] && [ "$2" = 7 ] && [ "$3" = aria2.rpc-secret ] && [ "$4" = 0600 ] || exit 90
        [ -e "$ARIA_SECRET_TEST_FILE" ] && [ ! -L "$ARIA_SECRET_TEST_FILE" ] &&
        [ -f "$ARIA_SECRET_TEST_FILE" ] &&
        [ "$(stat -c '%h' "$ARIA_SECRET_TEST_FILE" 2>/dev/null)" = 1 ] || exit 40
        exit "${ARIA_SECRET_ENSURE_STATUS:-0}"
        ;;
    read)
        [ "$#" -eq 4 ] && [ "$2" = 7 ] && [ "$3" = aria2.rpc-secret ] && [ "$4" = 600 ] || exit 90
        [ -f "$ARIA_SECRET_TEST_FILE" ] && [ ! -L "$ARIA_SECRET_TEST_FILE" ] || exit 40
        cat "$ARIA_SECRET_TEST_FILE"
        exit 0
        ;;
    create)
        [ "$#" -eq 4 ] && [ "$2" = 7 ] && [ "$3" = aria2.rpc-secret ] && [ "$4" = 600 ] || exit 90
        [ ! -e "$ARIA_SECRET_TEST_FILE" ] && [ ! -L "$ARIA_SECRET_TEST_FILE" ] || exit 17
        aria_secret_create_status="${ARIA_SECRET_CREATE_STATUS:-0}"
        case "$aria_secret_create_status" in
            17)
                cat >/dev/null || exit 92
                if [ "${ARIA_SECRET_RACE_WINNER:-__missing__}" != "__missing__" ]; then
                    printf '%s\n' "$ARIA_SECRET_RACE_WINNER" > "$ARIA_SECRET_TEST_FILE" || exit 93
                    chmod 600 "$ARIA_SECRET_TEST_FILE" || exit 94
                fi
                exit 17
                ;;
            5)
                cat > "$ARIA_SECRET_TEST_FILE" || exit 92
                chmod 600 "$ARIA_SECRET_TEST_FILE" || exit 94
                exit 5
                ;;
            0)
                (umask 077; set -C; cat > "$ARIA_SECRET_TEST_FILE") 2>/dev/null || exit 1
                chmod 600 "$ARIA_SECRET_TEST_FILE" || exit 94
                exit 0
                ;;
            *)
                cat >/dev/null || exit 92
                exit "$aria_secret_create_status"
                ;;
        esac
        ;;
esac
exit 90
STUB
chmod 700 "$ARIA_SECRET_FILE_OPS_STUB"
ARIA_FILE_OPS="$ARIA_SECRET_FILE_OPS_STUB"
export ARIA_FILE_OPS
export ARIA_SECRET_TEST_FILE ARIA_SECRET_TEST_LOG
ARIA_SECRET_ENSURE_STATUS=0
ARIA_SECRET_CREATE_STATUS=0
ARIA_SECRET_RACE_WINNER=__missing__
export ARIA_SECRET_ENSURE_STATUS ARIA_SECRET_CREATE_STATUS ARIA_SECRET_RACE_WINNER

# EIO can be reported after a secret becomes visible. The first start fails;
# the next start must re-sync the leaf before accepting its contents.
rm -f "$ARIA_SECRET_TEST_FILE"
: > "$ARIA_SECRET_TEST_LOG"
ARIA_SECRET_CREATE_STATUS=5
if aria_load_or_create_rpc_secret; then
    fail "post-publication RPC secret create EIO was accepted"
fi
[ -s "$ARIA_SECRET_TEST_FILE" ] || fail "RPC secret EIO fixture did not expose the leaf"
[ "$(cat "$ARIA_SECRET_TEST_LOG")" = "$(printf 'exists 7 aria2.rpc-secret\ncreate 7 aria2.rpc-secret 600')" ] ||
    fail "RPC secret create EIO incorrectly attempted winner recovery"
ARIA_SECRET_CREATE_STATUS=0
: > "$ARIA_SECRET_TEST_LOG"
if aria_load_or_create_rpc_secret; then
    :
else
    secret_status=$?
    secret_trace=$(tr '\n' ',' < "$ARIA_SECRET_TEST_LOG")
    secret_file_bytes=$(wc -c < "$ARIA_SECRET_TEST_FILE" | tr -d ' ')
    secret_hex_bytes=$(LC_ALL=C tr -cd '0123456789abcdef' < "$ARIA_SECRET_TEST_FILE" | wc -c | tr -d ' ')
    secret_last_byte=$(tail -c 1 "$ARIA_SECRET_TEST_FILE" | od -An -tu1 | tr -d ' ')
    fail "visible RPC secret was not recovered on the next startup (status=$secret_status trace=$secret_trace bytes=$secret_file_bytes hex_bytes=$secret_hex_bytes last_byte=$secret_last_byte)"
fi
[ "$(cat "$ARIA_SECRET_TEST_LOG")" = "$(printf 'exists 7 aria2.rpc-secret\nensure 7 aria2.rpc-secret 0600\nread 7 aria2.rpc-secret 600')" ] ||
    fail "existing RPC secret was read before durability was repaired"

# A concurrent EEXIST winner also needs a successful durability repair.
rm -f "$ARIA_SECRET_TEST_FILE"
ARIA_SECRET_CREATE_STATUS=17
ARIA_SECRET_RACE_WINNER=0123456789abcdef0123456789abcdef
ARIA_SECRET_ENSURE_STATUS=5
: > "$ARIA_SECRET_TEST_LOG"
if aria_load_or_create_rpc_secret; then
    fail "EEXIST RPC secret winner with ensure EIO was accepted"
else
    secret_status=$?
fi
[ "$secret_status" -eq 5 ] || fail "RPC secret EEXIST ensure EIO status was not preserved"
[ "$(cat "$ARIA_SECRET_TEST_LOG")" = "$(printf 'exists 7 aria2.rpc-secret\ncreate 7 aria2.rpc-secret 600\nensure 7 aria2.rpc-secret 0600')" ] ||
    fail "EEXIST RPC secret winner was read before failed durability repair"

ARIA_SECRET_ENSURE_STATUS=0
rm -f "$ARIA_SECRET_TEST_FILE"
: > "$ARIA_SECRET_TEST_LOG"
aria_load_or_create_rpc_secret || fail "safe EEXIST RPC secret winner was rejected"
[ "$aria_rpc_secret" = "$ARIA_SECRET_RACE_WINNER" ] || fail "RPC secret EEXIST winner bytes were not loaded"
[ "$(cat "$ARIA_SECRET_TEST_LOG")" = "$(printf 'exists 7 aria2.rpc-secret\ncreate 7 aria2.rpc-secret 600\nensure 7 aria2.rpc-secret 0600\nread 7 aria2.rpc-secret 600')" ] ||
    fail "RPC secret EEXIST winner was not re-synced before read"

ARIA_SECRET_ENSURE_STATUS=5
: > "$ARIA_SECRET_TEST_LOG"
if aria_load_or_create_rpc_secret; then
    fail "existing RPC secret with ensure EIO was accepted"
else
    secret_status=$?
fi
[ "$secret_status" -eq 5 ] || fail "existing RPC secret ensure EIO status was not preserved"
[ "$(cat "$ARIA_SECRET_TEST_LOG")" = "$(printf 'exists 7 aria2.rpc-secret\nensure 7 aria2.rpc-secret 0600')" ] ||
    fail "existing RPC secret was read despite failed durability repair"

ARIA_FILE_OPS=/sbin/storage_file
export ARIA_FILE_OPS
unset ARIA_SECRET_TEST_FILE ARIA_SECRET_TEST_LOG
unset ARIA_SECRET_ENSURE_STATUS ARIA_SECRET_CREATE_STATUS ARIA_SECRET_RACE_WINNER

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
    printf '%s\n' pinned-config > "$DIR_CFG/pinned-marker" || exit 1
    [ -f "$STORAGE_ROOT/config-original/pinned-marker" ] || exit 1
    [ ! -e "$OUTSIDE/pinned-marker" ] || exit 1
    rm "$STORAGE_ROOT/config" || exit 1
    mv "$STORAGE_ROOT/config-original" "$STORAGE_ROOT/config" || exit 1

    mv "$VOLUME_ROOT/Downloads" "$VOLUME_ROOT/Downloads-original" || exit 1
    ln -s "$OUTSIDE" "$VOLUME_ROOT/Downloads" || exit 1
    printf '%s\n' pinned-download > "$DIR_DL1/pinned-marker" || exit 1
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
    printf '%s\n' fallback > "$DIR_DL1/fallback-marker" || exit 1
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



root_guard_line=$(grep -n -F 'if ! aria_require_storage_root; then' "$SCRIPT" | cut -d: -f1)
identity_line=$(grep -n -F 'if [ "$aria_http_proto" != "0" ]; then' "$SCRIPT" | head -n 1 | cut -d: -f1)
pin_line=$(grep -n -F 'if ! aria_pin_start_directories; then' "$SCRIPT" | cut -d: -f1)
config_mode_line=$(grep -n -F 'if ! chmod 700 "$DIR_CFG"; then' "$SCRIPT" | cut -d: -f1)
config_owner_line=$(grep -n -F 'if ! /sbin/storage_tree_permissions 7 "$aria_config_owner" -; then' "$SCRIPT" | cut -d: -f1)
tree_validate_line=$(grep -n -F 'if ! /sbin/storage_tree_permissions 7 - -; then' "$SCRIPT" | cut -d: -f1)
ensure_line=$(grep -n -F '"$ARIA_FILE_OPS" ensure 7 incomplete.lst 0666' "$SCRIPT" | cut -d: -f1)
config_exists_line=$(grep -n -F 'if "$ARIA_FILE_OPS" exists 7 aria2.conf' "$SCRIPT" | cut -d: -f1)
config_ensure_line=$(grep -n -F 'if "$ARIA_FILE_OPS" ensure 7 aria2.conf 0600; then' "$SCRIPT" | cut -d: -f1)
config_create_line=$(grep -n -F '"$ARIA_FILE_OPS" create 7 aria2.conf 600 <<EOF' "$SCRIPT" | cut -d: -f1)
config_create_guard_line=$(grep -n -F 'if ! aria_config_create_race_is_safe "$aria_config_create_status"; then' "$SCRIPT" | cut -d: -f1)
permissions_line=$(grep -n -F '/sbin/storage_tree_permissions 9 - 777' "$SCRIPT" | cut -d: -f1)
	secure_rpc_line=$(grep -n -F 'if ! aria_secure_rpc_config ||' "$SCRIPT" | cut -d: -f1)
exec_line=$(grep -n -F '"$ARIA_FILE_OPS" "$aria_exec_mode" 7 aria2.conf incomplete.lst "$aria_log_leaf" "$aria_file_owner" -- start-stop-daemon "$@"' "$SCRIPT" | cut -d: -f1)

for expected in \
    'ARIA_FILE_OPS=/sbin/storage_file' \
    'aria_pin_start_directories' \
    'aria_select_log_file_descriptor' \
	    'aria_reject_privileged_event_hooks' \
    'aria_use_log_fd=0' \
    'aria_use_log_fd=1' \
    'aria_log_leaf=-' \
    'aria_log_leaf=aria2.log' \
    'aria_exec_mode=exec' \
    'aria_exec_mode=exec-keep-fds' \
    'aria_file_owner=nobody' \
    'aria_file_owner=current' \
    'DIR_CFG="/proc/self/fd/7/."' \
    'DIR_DL1="/proc/self/fd/9/."' \
    '"$ARIA_FILE_OPS" read 7 aria2.conf' \
    '"$ARIA_FILE_OPS" read 7 aria2.rpc-secret 600' \
    '"$ARIA_FILE_OPS" create 7 aria2.rpc-secret 600' \
    '"$ARIA_FILE_OPS" ensure 7 incomplete.lst 0666' \
    '"$ARIA_FILE_OPS" create 7 aria2.conf 600 <<EOF' \
    '"$ARIA_FILE_OPS" publish 7 aria2.conf 600' \
    '--conf-path=/proc/self/fd/3' \
    '--dir="$DIR_DL1"' \
    '--input-file=/proc/self/fd/4' \
    '--save-session=/proc/self/fd/7/incomplete.lst' \
    '--dht-file-path="$DIR_CFG/.cache/aria2/dht.dat"' \
    '--dht-file-path6="$DIR_CFG/.cache/aria2/dht6.dat"' \
    '--log=/proc/self/fd/5' \
    '/sbin/storage_tree_permissions 7 "$aria_config_owner" -' \
    '/sbin/storage_tree_permissions 7 - -' \
    'XDG_CACHE_HOME="$DIR_CFG/.cache"' \
    'export XDG_CACHE_HOME' \
    '/sbin/storage_tree_permissions 9 - 777'; do
    grep -F -- "$expected" "$SCRIPT" >/dev/null || fail "missing descriptor-safe production operation: $expected"
done

ARIA_MAKEFILE="$TEST_DIR/../Makefile"
ARIA_PATCH="$TEST_DIR/../storage-path-confinement.patch"
grep -F -- 'storage-path-confinement.patch' "$ARIA_MAKEFILE" >/dev/null || fail "firmware build does not apply the Aria2 confinement patch"
grep -F -- 'util::detectDirTraversal(path)' "$ARIA_PATCH" >/dev/null || fail "Aria2 --out path validation is missing"
grep -F -- 'util::detectDirTraversal(indexPath.second)' "$ARIA_PATCH" >/dev/null || fail "Aria2 --index-out path validation is missing"
grep -F -- 'per-download, session, or RPC directory overrides' "$ARIA_PATCH" >/dev/null || fail "Aria2 per-download directory overrides are still enabled"
grep -F -- 'flags |= O_NOFOLLOW;' "$ARIA_PATCH" >/dev/null || fail "Aria2 existing output leaves are not opened with O_NOFOLLOW"
grep -F -- 'addFlags |= O_NOFOLLOW;' "$ARIA_PATCH" >/dev/null || fail "Aria2 created output leaves are not opened with O_NOFOLLOW"
grep -F -- 'current = duplicateCloseOnExec(rootFd);' "$ARIA_PATCH" >/dev/null || fail "Aria2 parent walk is not initialized from the pinned root descriptor"
grep -F -- 'openat(current, component.c_str()' "$ARIA_PATCH" >/dev/null || fail "Aria2 parent components are not opened relative to the pinned root"
grep -F -- 'mkdirat(current, component.c_str(), 0777)' "$ARIA_PATCH" >/dev/null || fail "Aria2 output directories are not created relative to the pinned root"
grep -F -- 'O_RDONLY | O_DIRECTORY | O_NOFOLLOW' "$ARIA_PATCH" >/dev/null || fail "Aria2 parent directory symlinks are not rejected"
grep -F -- '"/proc/self/fd/9/./"' "$ARIA_PATCH" >/dev/null || fail "Aria2 descriptor-pinned root prefix is not recognized"

# aria2 1.37.0 SessionSerializer writes to <filename>__temp and renames it.
# Saving through /proc/self/fd/4 would resolve to the nonexistent
# /proc/self/fd/4__temp; the output must be a path beneath pinned directory fd 7.
if grep -F -- '--save-session=/proc/self/fd/4' "$SCRIPT" >/dev/null; then
    fail "save-session target cannot be a file-descriptor path because aria2 atomically renames a suffixed temporary file"
fi
[ -n "$root_guard_line" ] && [ -n "$identity_line" ] && [ -n "$pin_line" ] &&
    [ -n "$config_mode_line" ] && [ -n "$config_owner_line" ] && [ -n "$tree_validate_line" ] &&
    [ "$identity_line" -lt "$root_guard_line" ] && [ "$root_guard_line" -lt "$pin_line" ] &&
    [ "$pin_line" -lt "$config_mode_line" ] && [ "$config_mode_line" -lt "$config_owner_line" ] &&
    [ "$config_owner_line" -lt "$tree_validate_line" ] &&
    [ "$tree_validate_line" -lt "$ensure_line" ] ||
    fail "Aria config must be pinned, made private, owner-locked, and strictly validated before leaf access"
[ "$ensure_line" -lt "$config_exists_line" ] || fail "session list must be ensured before config inspection"
[ -n "$config_ensure_line" ] && [ "$config_exists_line" -lt "$config_ensure_line" ] &&
    [ "$config_ensure_line" -lt "$config_create_line" ] ||
    fail "existing config must be re-synced before it is used or a default is created"
[ -n "$config_create_guard_line" ] && [ "$config_create_line" -lt "$config_create_guard_line" ] &&
    [ "$config_create_guard_line" -lt "$secure_rpc_line" ] ||
    fail "only a verified EEXIST race may recover from default config publication"
[ "$config_create_line" -lt "$secure_rpc_line" ] || fail "default config must precede RPC security migration"
[ "$secure_rpc_line" -lt "$exec_line" ] || fail "RPC security migration must complete before daemon launch"
[ "$ensure_line" -lt "$permissions_line" ] || fail "session list must be ensured before download permission updates"

if grep -E 'aria_validate_file_path|touch "\$FILE_LIST"|CONFIG_TMP|aria_secret_tmp' "$SCRIPT" >/dev/null; then
    fail "legacy pathname check-and-use or shell staging remains in Aria launcher"
fi

echo "Aria2 pinned directories and descriptor-safe file leaves: PASS"
