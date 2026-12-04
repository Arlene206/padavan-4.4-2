#!/bin/sh
set -eu

repo_root=$(CDPATH= cd -- "$(dirname "$0")/../../../.." && pwd)
policy=$(sed -n '/^required_mount()/,/^}/p; /^required_dir()/,/^}/p; /^required_symlink()/,/^}/p; /^required_lock_file()/,/^}/p; /^required_storage_load()/,/^}/p; /^required_storage_fill()/,/^}/p' \
	"$repo_root/trunk/user/scripts/files/sbin/dev_init.sh")
[ -n "$policy" ] || {
	echo "could not extract dev_init required setup helpers" >&2
	exit 1
}
eval "$policy"

tmpdir=$(mktemp -d)
trap 'rm -rf "$tmpdir"' 0 HUP INT TERM

mount_calls=0
mount_status=0
mount()
{
	mount_calls=$((mount_calls + 1))
	return "$mount_status"
}

mkdir_calls=0
mkdir_status=0
mkdir_last_args=
mkdir()
{
	mkdir_calls=$((mkdir_calls + 1))
	mkdir_last_args="$*"
	[ "$1" = "-p" ] || return 90
		return "$mkdir_status"
}

chmod_calls=0
chmod_status=0
chmod_last_args=
chmod()
{
	chmod_calls=$((chmod_calls + 1))
	chmod_last_args="$*"
		return "$chmod_status"
}

# Only a successful restore or a proven-erased first boot may continue.
cat > "$tmpdir/mtd_storage.sh" <<'EOF_MTD_LOAD'
#!/bin/sh
[ "$1" = "load" ] || exit 90
exit "$MOCK_STORAGE_LOAD_STATUS"
EOF_MTD_LOAD
command chmod 700 "$tmpdir/mtd_storage.sh"
saved_path=$PATH
PATH="$tmpdir:$PATH"
export PATH
MOCK_STORAGE_LOAD_STATUS=0
export MOCK_STORAGE_LOAD_STATUS
required_storage_load
MOCK_STORAGE_LOAD_STATUS=2
export MOCK_STORAGE_LOAD_STATUS
required_storage_load
MOCK_STORAGE_LOAD_STATUS=1
export MOCK_STORAGE_LOAD_STATUS
if required_storage_load; then
	echo "required_storage_load accepted a corrupt/unknown restore" >&2
	exit 20
else
	storage_load_test_status=$?
fi
[ "$storage_load_test_status" -eq 1 ] || exit 21
MOCK_STORAGE_LOAD_STATUS=127
export MOCK_STORAGE_LOAD_STATUS
if required_storage_load; then
	echo "required_storage_load accepted an unavailable loader" >&2
	exit 22
else
	storage_load_test_status=$?
fi
[ "$storage_load_test_status" -eq 1 ] || exit 23
PATH=$saved_path
export PATH

required_mount -t proc proc /proc
[ "$mount_calls" -eq 1 ] || exit 2
mount_status=1
if required_mount -t sysfs sysfs /sys; then
	echo "required_mount accepted a failed mount" >&2
	exit 3
fi
[ "$mount_calls" -eq 2 ] || exit 4

required_dir 700 /tmp/rc_notification
[ "$mkdir_calls" -eq 1 ] && [ "$chmod_calls" -eq 1 ] || exit 5
mkdir_status=1
if required_dir 700 /tmp/rc_action_incomplete; then
	echo "required_dir accepted failed mkdir" >&2
	exit 6
fi
[ "$chmod_calls" -eq 1 ] || exit 7

mkdir_status=0
chmod_status=1
if required_dir 700 /tmp/.httpd-private; then
	echo "required_dir accepted failed chmod" >&2
	exit 8
fi
[ "$mkdir_calls" -eq 3 ] && [ "$chmod_calls" -eq 2 ] || exit 9

# /var/run is a required PID/lock namespace after mounting the empty tmpfs.
mkdir_status=1
chmod_status=0
if required_dir 777 /var/run; then
	echo "required /var/run accepted failed directory creation" >&2
	exit 10
fi
[ "$mkdir_calls" -eq 4 ] && [ "$chmod_calls" -eq 2 ] || exit 11
mkdir_status=0
chmod_status=0
required_dir 1777 /var/lock
[ "$mkdir_calls" -eq 5 ] && [ "$chmod_calls" -eq 3 ] || exit 17
[ "$mkdir_last_args" = "-p /var/lock" ] || exit 18
[ "$chmod_last_args" = "1777 /var/lock" ] || exit 19

# Lock creation is exclusive, private and umask-preserving. Existing files
# and symlinks are rejected rather than truncated or followed.
saved_umask=$(umask)
required_lock_file "$tmpdir/mountpoint.lock"
required_lock_file "$tmpdir/fs-module.lock"
required_lock_file "$tmpdir/aliyundrive-webdav.lock"
[ "$(stat -c %a "$tmpdir/aliyundrive-webdav.lock")" = 600 ]
required_lock_file "$tmpdir/optware-lifecycle.lock"
[ "$(stat -c %a "$tmpdir/optware-lifecycle.lock")" = 600 ]
required_lock_file "$tmpdir/watchdog.lock"
[ "$(stat -c %a "$tmpdir/watchdog.lock")" = 600 ]
required_lock_file "$tmpdir/samba-config.lock"
[ "$(stat -c %a "$tmpdir/samba-config.lock")" = 600 ]
[ "$(stat -c %a "$tmpdir/fs-module.lock")" = 600 ]
[ "$(umask)" = "$saved_umask" ]
[ -f "$tmpdir/mountpoint.lock" ] && [ ! -L "$tmpdir/mountpoint.lock" ]
[ "$(stat -c %a "$tmpdir/mountpoint.lock")" = 600 ]
if required_lock_file "$tmpdir/mountpoint.lock"; then
	echo "required_lock_file reused an existing path" >&2
	exit 10
fi
printf 'sentinel\n' > "$tmpdir/target"
ln -s "$tmpdir/target" "$tmpdir/lock-symlink"
if required_lock_file "$tmpdir/lock-symlink"; then
	echo "required_lock_file followed a pre-existing symlink" >&2
	exit 11
fi
grep -Fqx sentinel "$tmpdir/target"

# Persistent storage fill is a required security gate before user scripts run.
cat > "$tmpdir/mtd_storage.sh" <<'EOF_MTD_STORAGE'
#!/bin/sh
[ "$1" = "fill" ] || exit 91
exit "$MOCK_MTD_STORAGE_STATUS"
EOF_MTD_STORAGE
command chmod 700 "$tmpdir/mtd_storage.sh"
saved_path=$PATH
PATH="$tmpdir:$PATH"
export PATH
MOCK_MTD_STORAGE_STATUS=0
export MOCK_MTD_STORAGE_STATUS
required_storage_fill
MOCK_MTD_STORAGE_STATUS=27
export MOCK_MTD_STORAGE_STATUS
if required_storage_fill; then
	echo "required_storage_fill accepted an incomplete storage setup" >&2
	exit 12
else
	storage_fill_status=$?
fi
[ "$storage_fill_status" -eq 27 ] || exit 13
PATH=$saved_path
export PATH

# The initial mdev coldplug scan depends on this exact configuration link.
ln_calls=0
ln_status=0
ln()
{
	ln_calls=$((ln_calls + 1))
	[ "$#" -eq 3 ] || return 90
	[ "$1" = "-sf" ] || return 91
	[ "$2" = "/etc_ro/mdev.conf" ] || return 92
	[ "$3" = "/etc/mdev.conf" ] || return 93
	return "$ln_status"
}
required_symlink /etc_ro/mdev.conf /etc/mdev.conf
[ "$ln_calls" -eq 1 ] || exit 14
ln_status=1
if required_symlink /etc_ro/mdev.conf /etc/mdev.conf; then
	echo "required_symlink accepted a failed mdev config link" >&2
	exit 15
fi
[ "$ln_calls" -eq 2 ] || exit 16

echo "dev_init required mounts/directories, pre-coldplug private locks, mdev link and storage-fill gates: PASS"
