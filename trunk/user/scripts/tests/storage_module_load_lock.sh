#!/bin/sh
set -eux

repo_root=$(CDPATH= cd -- "$(dirname "$0")/../../../.." && pwd)
automount="$repo_root/trunk/user/scripts/files/sbin/automount.sh"
tmpdir=$(mktemp -d /tmp/padavan-module-load-lock.XXXXXX)
real_stat=$(command -v stat)
trap 'rm -rf "$tmpdir"' 0 HUP INT TERM
mkdir -p "$tmpdir/bin"

sed -n '/^func_validate_lock_file()/,/^)$/p; /^func_load_module()/,/^)$/p; /^func_read_module_catalog()/,/^}/p; /^func_module_catalog_contains()/,/^}/p; /^automount_acquire_mountpoint_lock()/,/^}/p' "$automount" |
	sed "s|/tmp/automount_mountpoint.lock|$tmpdir/mountpoint.lock|g" > "$tmpdir/module-function.sh"
[ -s "$tmpdir/module-function.sh" ]
. "$tmpdir/module-function.sh"

cat > "$tmpdir/bin/flock" <<'MOCK'
#!/bin/sh
printf 'flock %s\n' "$*" >> "$MOCK_CALLS"
if [ "$MOCK_RACE_LOAD" = 1 ]; then
	printf '%s 1 0 - Live 0x0\n' "$MOCK_RACE_MODULE" >> "$MOCK_MODULES_FILE"
fi
if [ "$MOCK_RACE_INVENTORY_ERROR" = 1 ]; then
	rm -f "$MOCK_MODULES_FILE"
	mkdir "$MOCK_MODULES_FILE"
fi
exit "$MOCK_FLOCK_STATUS"
MOCK
cat > "$tmpdir/bin/modprobe" <<'MOCK'
#!/bin/sh
if [ "$1" = "-l" ]; then
	printf 'modprobe -l\n' >> "$MOCK_CATALOG_CALLS"
	if [ -n "$MOCK_CATALOG_OUTPUT" ]; then
		printf '%s\n' "$MOCK_CATALOG_OUTPUT"
	fi
	exit "$MOCK_CATALOG_STATUS"
fi
printf 'modprobe %s\n' "$*" >> "$MOCK_CALLS"
exit "$MOCK_MODPROBE_STATUS"
MOCK
cat > "$tmpdir/bin/usleep" <<'MOCK'
#!/bin/sh
printf 'usleep %s\n' "$*" >> "$MOCK_CALLS"
exit 0
MOCK
cat > "$tmpdir/bin/logger" <<'MOCK'
#!/bin/sh
printf 'logger %s\n' "$*" >> "$MOCK_LOG"
exit 0
MOCK
cat > "$tmpdir/bin/stat" <<'MOCK_STAT'
#!/bin/sh
if [ "${1:-}" = "-c" ] && [ "${3:-}" = "$MOCK_STAT_PATH" ]; then
	case "$2" in
		%u) if [ -n "$MOCK_STAT_UID" ]; then printf '%s\n' "$MOCK_STAT_UID"; exit 0; fi ;;
		%h) if [ -n "$MOCK_STAT_LINKS" ]; then printf '%s\n' "$MOCK_STAT_LINKS"; exit 0; fi ;;
	esac
fi
exec "$REAL_STAT" "$@"
MOCK_STAT
chmod +x "$tmpdir/bin/"*
PATH="$tmpdir/bin:$PATH"
export PATH
MOCK_CALLS="$tmpdir/calls"
MOCK_LOG="$tmpdir/log"
MOCK_CATALOG_CALLS="$tmpdir/catalog-calls"
MOCK_CATALOG_OUTPUT=
MOCK_CATALOG_STATUS=0
MOCK_MODULES_FILE="$tmpdir/modules"
MOCK_FLOCK_STATUS=0
MOCK_MODPROBE_STATUS=0
MOCK_RACE_LOAD=0
MOCK_RACE_MODULE=
MOCK_RACE_INVENTORY_ERROR=0
export MOCK_CALLS MOCK_LOG MOCK_CATALOG_CALLS MOCK_CATALOG_OUTPUT MOCK_CATALOG_STATUS MOCK_MODULES_FILE
export MOCK_FLOCK_STATUS MOCK_MODPROBE_STATUS MOCK_RACE_LOAD MOCK_RACE_MODULE MOCK_RACE_INVENTORY_ERROR
export REAL_STAT="$real_stat"
MOCK_STAT_PATH="$tmpdir/fs_module.lock"
MOCK_STAT_UID=$(id -u)
MOCK_STAT_LINKS=1
export MOCK_STAT_PATH MOCK_STAT_UID MOCK_STAT_LINKS
lock_file="$tmpdir/fs_module.lock"
(umask 077; : > "$lock_file")
[ "$(stat -c %a "$lock_file")" = 600 ]

# A foreign-owned regular file in /tmp must be rejected before inventory or flock.
: > "$MOCK_MODULES_FILE"
: > "$MOCK_CALLS"
MOCK_STAT_UID=$(($(id -u) + 1))
export MOCK_STAT_UID
if func_load_module ext4 "$MOCK_MODULES_FILE" "$lock_file"; then
	echo "module loader accepted a foreign-owned lock" >&2
	exit 1
fi
[ ! -s "$MOCK_CALLS" ]

# A hard-linked lock must not alias the lock namespace from another path.
MOCK_STAT_UID=$(id -u)
MOCK_STAT_LINKS=2
export MOCK_STAT_UID MOCK_STAT_LINKS
: > "$MOCK_CALLS"
if func_load_module ext4 "$MOCK_MODULES_FILE" "$lock_file"; then
	echo "module loader accepted a multiply-linked lock" >&2
	exit 1
fi
[ ! -s "$MOCK_CALLS" ]
MOCK_STAT_LINKS=1
export MOCK_STAT_LINKS

# Automount's mountpoint lock uses the same policy before opening FD 8.
mount_lock_file="$tmpdir/mountpoint.lock"
(umask 077; : > "$mount_lock_file")
MOCK_STAT_PATH="$mount_lock_file"
MOCK_STAT_UID=$(($(id -u) + 1))
export MOCK_STAT_PATH MOCK_STAT_UID
: > "$MOCK_CALLS"
if automount_acquire_mountpoint_lock; then
	echo "automount accepted a foreign-owned mountpoint lock" >&2
	exec 8>&-
	exit 1
fi
[ ! -s "$MOCK_CALLS" ]
MOCK_STAT_UID=$(id -u)
MOCK_STAT_LINKS=2
export MOCK_STAT_UID MOCK_STAT_LINKS
if automount_acquire_mountpoint_lock; then
	echo "automount accepted a multiply-linked mountpoint lock" >&2
	exec 8>&-
	exit 1
fi
[ ! -s "$MOCK_CALLS" ]
MOCK_STAT_LINKS=1
export MOCK_STAT_LINKS
automount_acquire_mountpoint_lock
grep -qx 'flock 8' "$MOCK_CALLS"
exec 8>&-
MOCK_STAT_PATH="$lock_file"
export MOCK_STAT_PATH

# Catalog selection must retain the status of modprobe -l.
: > "$MOCK_CATALOG_CALLS"
MOCK_CATALOG_OUTPUT=$(printf '/lib/modules/test/kernel/fs/vfat/vfat.ko\n/lib/modules/test/kernel/fs/ext4/ext4.ko\n/lib/modules/test/kernel/fs/exfat/exfat.ko\n/lib/modules/test/kernel/fs/vfat-extra/vfat-extra.ko')
MOCK_CATALOG_STATUS=0
export MOCK_CATALOG_OUTPUT MOCK_CATALOG_STATUS
func_read_module_catalog
func_module_catalog_contains vfat
func_module_catalog_contains ext4
if func_module_catalog_contains fat; then
	echo "module catalog matched a substring of exfat" >&2
	exit 1
fi
if func_module_catalog_contains vfat2; then
	echo "module catalog matched a similarly named vfat module" >&2
	exit 1
fi
if func_module_catalog_contains ufsd; then
	echo "module catalog matched an absent module" >&2
	exit 1
fi
grep -qx 'modprobe -l' "$MOCK_CATALOG_CALLS"

MOCK_CATALOG_STATUS=17
export MOCK_CATALOG_STATUS
if func_read_module_catalog; then
	echo "module catalog swallowed modprobe -l failure" >&2
	exit 1
else
	catalog_status=$?
fi
[ "$catalog_status" -eq 17 ]
MOCK_CATALOG_STATUS=0
MOCK_CATALOG_OUTPUT=
export MOCK_CATALOG_STATUS MOCK_CATALOG_OUTPUT

# An already-loaded module needs neither the lock nor a second modprobe.
: > "$MOCK_CALLS"
: > "$MOCK_LOG"
printf 'ext4 123 1 - Live 0x0\n' > "$MOCK_MODULES_FILE"
MOCK_FLOCK_STATUS=19
export MOCK_FLOCK_STATUS
func_load_module ext4 "$MOCK_MODULES_FILE" "$lock_file"
[ ! -s "$MOCK_CALLS" ]

# A failed lock must stop before modprobe.
: > "$MOCK_CALLS"
: > "$MOCK_MODULES_FILE"
MOCK_FLOCK_STATUS=23
MOCK_RACE_LOAD=0
export MOCK_FLOCK_STATUS MOCK_RACE_LOAD
if func_load_module ext4 "$MOCK_MODULES_FILE" "$lock_file"; then
	echo "module loader ignored a failed lock" >&2
	exit 1
fi
grep -qx 'flock 9' "$MOCK_CALLS"
if grep -q '^modprobe ' "$MOCK_CALLS"; then
	echo "module loader ran modprobe without its lock" >&2
	exit 1
fi

# Successful load has strict lock -> modprobe -> settle ordering.
: > "$MOCK_CALLS"
MOCK_FLOCK_STATUS=0
MOCK_MODPROBE_STATUS=0
export MOCK_FLOCK_STATUS MOCK_MODPROBE_STATUS
func_load_module ext4 "$MOCK_MODULES_FILE" "$lock_file"
printf 'flock 9\nmodprobe -q ext4\nusleep 300000\n' > "$tmpdir/expected"
cmp "$tmpdir/expected" "$MOCK_CALLS"

# A competing worker may load the module while this process waits for the lock.
: > "$MOCK_CALLS"
: > "$MOCK_MODULES_FILE"
MOCK_RACE_LOAD=1
MOCK_RACE_MODULE=xfs
export MOCK_RACE_LOAD MOCK_RACE_MODULE
func_load_module xfs "$MOCK_MODULES_FILE" "$lock_file"
grep -qx 'flock 9' "$MOCK_CALLS"
if grep -q '^modprobe ' "$MOCK_CALLS"; then
	echo "module loader did not recheck after acquiring the lock" >&2
	exit 1
fi

# A real modprobe failure must propagate and must not be followed by a delay.
: > "$MOCK_CALLS"
: > "$MOCK_MODULES_FILE"
MOCK_RACE_LOAD=0
MOCK_MODPROBE_STATUS=7
export MOCK_RACE_LOAD MOCK_MODPROBE_STATUS
if func_load_module ntfs "$MOCK_MODULES_FILE" "$lock_file"; then
	echo "module loader hid a modprobe failure" >&2
	exit 1
fi
if grep -q '^usleep ' "$MOCK_CALLS"; then
	echo "module loader delayed after failed modprobe" >&2
	exit 1
fi

# Refuse a symlink lock before invoking flock or modprobe.
ln -s "$tmpdir/target" "$tmpdir/fs_module.symlink"
: > "$MOCK_CALLS"
if func_load_module ext4 "$MOCK_MODULES_FILE" "$tmpdir/fs_module.symlink"; then
	echo "module loader followed a symlink lock" >&2
	exit 1
fi
[ ! -s "$MOCK_CALLS" ]
[ "$lock_file" = "$tmpdir/fs_module.lock" ] || {
	echo "module loader leaked its lock path into the caller" >&2
	exit 1
}

# Invalid names must not reach any external command.
: > "$MOCK_CALLS"
if func_load_module ../ext4 "$MOCK_MODULES_FILE" "$lock_file"; then
	echo "module loader accepted an unsafe module name" >&2
	exit 1
fi
[ ! -s "$MOCK_CALLS" ]

# A read error after locking must also stop before modprobe.
: > "$MOCK_CALLS"
: > "$MOCK_MODULES_FILE"
MOCK_FLOCK_STATUS=0
MOCK_RACE_LOAD=0
MOCK_RACE_INVENTORY_ERROR=1
export MOCK_FLOCK_STATUS MOCK_RACE_LOAD MOCK_RACE_INVENTORY_ERROR
if func_load_module ext4 "$MOCK_MODULES_FILE" "$lock_file"; then
	echo "module loader ignored an inventory read error after locking" >&2
	exit 1
fi
grep -qx 'flock 9' "$MOCK_CALLS"
if grep -q '^modprobe ' "$MOCK_CALLS"; then
	echo "module loader ran modprobe after an inventory read error" >&2
	exit 1
fi
rmdir "$MOCK_MODULES_FILE"
: > "$MOCK_MODULES_FILE"
MOCK_RACE_INVENTORY_ERROR=0
export MOCK_RACE_INVENTORY_ERROR

# An unreadable module inventory is UNKNOWN, not evidence that the module is absent.
: > "$MOCK_CALLS"
mkdir "$tmpdir/not-a-module-file"
if func_load_module ext4 "$tmpdir/not-a-module-file" "$lock_file"; then
	echo "module loader treated an inventory error as module absence" >&2
	exit 1
fi
[ ! -s "$MOCK_CALLS" ]

echo "Filesystem module loader lock/recheck policy: PASS"
