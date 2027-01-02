#!/bin/sh
set -eu

repo_root=$(CDPATH= cd -- "$(dirname "$0")/../../../.." && pwd)
policy=$(sed -n '/^required_mount()/,/^}/p; /^required_dir()/,/^}/p; /^required_symlink_move()/,/^}/p; /^required_symlink_parent_is_safe()/,/^}/p; /^required_symlink()/,/^}/p; /^required_lock_file()/,/^}/p; /^required_storage_load()/,/^}/p; /^required_storage_fill()/,/^}/p' \
	"$repo_root/trunk/user/scripts/files/sbin/dev_init.sh")
[ -n "$policy" ] || {
	echo "could not extract dev_init required setup helpers" >&2
	exit 1
}
eval "$policy"

# The exact global lock used by file_lock("storage") must be root-created
# before mdev can launch hotplug workers in the sticky /var/lock directory.
dev_init_source="$repo_root/trunk/user/scripts/files/sbin/dev_init.sh"
storage_dir_line=$(grep -nF 'required_dir 1777 /var/lock || exit 1' "$dev_init_source" | cut -d: -f1)
storage_lock_line=$(grep -nF 'required_lock_file /var/lock/storage.lock || exit 1' "$dev_init_source" | cut -d: -f1)
frp_lock_dir_line=$(grep -nF 'required_dir 700 /var/lock/frp || exit 1' "$dev_init_source" | cut -d: -f1)
wireguard_lock_dir_line=$(grep -nF 'required_dir 700 /var/lock/wireguard || exit 1' "$dev_init_source" | cut -d: -f1)
zerotier_lock_dir_line=$(grep -nF 'required_dir 700 /var/lock/zerotier || exit 1' "$dev_init_source" | cut -d: -f1)
adguardhome_lock_dir_line=$(grep -nF 'required_dir 700 /var/lock/adguardhome || exit 1' "$dev_init_source" | cut -d: -f1)
rwfs2ubi_lock_dir_line=$(grep -nF 'required_dir 700 /var/lock/rwfs2ubi || exit 1' "$dev_init_source" | cut -d: -f1)
detect_wan_lock_line=$(grep -nF 'required_lock_file /tmp/detect_wan.lock || exit 1' "$dev_init_source" | cut -d: -f1)
detect_link_lock_line=$(grep -nF 'required_lock_file /tmp/detect_link.lock || exit 1' "$dev_init_source" | cut -d: -f1)
detect_internet_lock_line=$(grep -nF 'required_lock_file /tmp/detect_internet.lock || exit 1' "$dev_init_source" | cut -d: -f1)
httpd_private_dir_line=$(grep -nF 'required_dir 700 /tmp/.httpd-private || exit 1' "$dev_init_source" | cut -d: -f1)
tmp_guard_line=$(grep -nF 'required_dir 1777 /tmp || exit 1' "$dev_init_source" | cut -d: -f1)
mdev_scan_line=$(grep -nF 'mdev -s || exit 1' "$dev_init_source" | cut -d: -f1)
dev_mount_line=$(grep -nF 'required_mount -t tmpfs tmpfs /dev   -o size=8K,mode=0755 || exit 1' "$dev_init_source" | cut -d: -f1)
[ -n "$dev_mount_line" ] && [ "$dev_mount_line" -lt "$mdev_scan_line" ] || {
	echo "/dev tmpfs must be private before mdev coldplug" >&2
	exit 54
}
home_mount_line=$(grep -nF 'required_mount -t tmpfs tmpfs /home  -o size=1M,mode=0755 || exit 1' "$dev_init_source" | cut -d: -f1)
[ -n "$home_mount_line" ] && [ "$home_mount_line" -lt "$mdev_scan_line" ] || {
	echo "/home tmpfs must mount successfully and be root-managed before mdev coldplug" >&2
	exit 57
}
mnt_mount_line=$(grep -nF 'required_mount -t tmpfs tmpfs /mnt   -o size=8K,mode=0755 || exit 1' "$dev_init_source" | cut -d: -f1)
[ -n "$mnt_mount_line" ] && [ "$mnt_mount_line" -lt "$mdev_scan_line" ] || {
	echo "/mnt tmpfs must mount successfully and remain root-managed before mdev coldplug" >&2
	exit 58
}
var_tmp_mode_line=$(grep -nF 'required_dir 1777 /var/tmp || exit 1' "$dev_init_source" | cut -d: -f1)
[ -n "$var_tmp_mode_line" ] || {
	echo "/var/tmp must be sticky to protect cross-user temporary files" >&2
	exit 55
}
var_mount_line=$(grep -nF 'required_mount -t tmpfs tmpfs /var   -o size=$size_var,mode=0755 || exit 1' "$dev_init_source" | cut -d: -f1)
var_run_line=$(grep -nF 'required_dir 777 /var/run || exit 1' "$dev_init_source" | cut -d: -f1)
[ -n "$var_mount_line" ] && [ "$var_mount_line" -lt "$var_run_line" ] && [ "$var_run_line" -lt "$mdev_scan_line" ] || {
	echo "/var namespace must be private before creating shared children and mdev coldplug" >&2
	exit 56
}
[ "$storage_dir_line" -lt "$storage_lock_line" ] || {
	echo "storage lock must be provisioned after /var/lock exists" >&2
	exit 48
}
[ "$storage_lock_line" -lt "$mdev_scan_line" ] || {
	echo "storage lock must be provisioned before the first mdev scan" >&2
	exit 49
}
[ -n "$frp_lock_dir_line" ] && [ "$storage_lock_line" -lt "$frp_lock_dir_line" ] &&
[ "$frp_lock_dir_line" -lt "$mdev_scan_line" ] || {
	echo "FRP private lock namespace must be provisioned before the first mdev scan" >&2
	exit 62
}
[ -n "$wireguard_lock_dir_line" ] && [ "$frp_lock_dir_line" -lt "$wireguard_lock_dir_line" ] &&
[ "$wireguard_lock_dir_line" -lt "$mdev_scan_line" ] || {
	echo "WireGuard private lock namespace must be provisioned before the first mdev scan" >&2
	exit 63
}
[ -n "$zerotier_lock_dir_line" ] && [ "$wireguard_lock_dir_line" -lt "$zerotier_lock_dir_line" ] &&
[ "$zerotier_lock_dir_line" -lt "$mdev_scan_line" ] || {
	echo "ZeroTier private lock namespace must be provisioned before the first mdev scan" >&2
	exit 67
}
[ -n "$detect_wan_lock_line" ] && [ "$detect_wan_lock_line" -lt "$detect_link_lock_line" ] &&
[ "$detect_link_lock_line" -lt "$detect_internet_lock_line" ] &&
[ "$detect_internet_lock_line" -lt "$httpd_private_dir_line" ] &&
[ "$tmp_guard_line" -lt "$httpd_private_dir_line" ] &&
[ "$httpd_private_dir_line" -lt "$mdev_scan_line" ] || {
	echo "WAN/link/Internet locks and private MTD storage namespace must be root-provisioned before mdev" >&2
	exit 71
}
media_mount_line=$(grep -nF 'required_mount -t tmpfs tmpfs /media -o size=8K,mode=0755 || exit 1' "$dev_init_source" | cut -d: -f1)
media_dir_line=$(grep -nF 'required_dir 755 /media || exit 1' "$dev_init_source" | cut -d: -f1)
[ "$media_mount_line" -lt "$media_dir_line" ] &&
[ "$media_dir_line" -lt "$mdev_scan_line" ] || {
	echo "/media tmpfs must mount successfully before permissions and coldplug" >&2
	exit 53
}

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
required_dir 700 /var/lock/ralinkiappd
[ "$mkdir_calls" -eq 6 ] && [ "$chmod_calls" -eq 4 ] || exit 45
[ "$mkdir_last_args" = "-p /var/lock/ralinkiappd" ] || exit 46
[ "$chmod_last_args" = "700 /var/lock/ralinkiappd" ] || exit 47
required_dir 700 /var/lock/frp
[ "$mkdir_calls" -eq 7 ] && [ "$chmod_calls" -eq 5 ] || exit 59
[ "$mkdir_last_args" = "-p /var/lock/frp" ] || exit 60
[ "$chmod_last_args" = "700 /var/lock/frp" ] || exit 61
required_dir 700 /var/lock/wireguard
[ "$mkdir_calls" -eq 8 ] && [ "$chmod_calls" -eq 6 ] || exit 64
[ "$mkdir_last_args" = "-p /var/lock/wireguard" ] || exit 65
[ "$chmod_last_args" = "700 /var/lock/wireguard" ] || exit 66
required_dir 700 /var/lock/zerotier
[ "$mkdir_calls" -eq 9 ] && [ "$chmod_calls" -eq 7 ] || exit 68
[ "$mkdir_last_args" = "-p /var/lock/zerotier" ] || exit 69
[ "$chmod_last_args" = "700 /var/lock/zerotier" ] || exit 70
[ -n "$adguardhome_lock_dir_line" ] &&
[ "$zerotier_lock_dir_line" -lt "$adguardhome_lock_dir_line" ] &&
[ "$adguardhome_lock_dir_line" -lt "$mdev_scan_line" ] || {
  echo "AdGuardHome private lock namespace must be provisioned before mdev coldplug" >&2
  exit 72
}
[ -n "$rwfs2ubi_lock_dir_line" ] &&
[ "$adguardhome_lock_dir_line" -lt "$rwfs2ubi_lock_dir_line" ] &&
[ "$rwfs2ubi_lock_dir_line" -lt "$mdev_scan_line" ] || {
  echo "RWFS conversion lock namespace must be provisioned before mdev coldplug" >&2
  exit 76
}
required_dir 700 /var/lock/adguardhome
[ "$mkdir_calls" -eq 10 ] && [ "$chmod_calls" -eq 8 ] || exit 73
[ "$mkdir_last_args" = "-p /var/lock/adguardhome" ] || exit 74
[ "$chmod_last_args" = "700 /var/lock/adguardhome" ] || exit 75
required_dir 700 /var/lock/rwfs2ubi
[ "$mkdir_calls" -eq 11 ] && [ "$chmod_calls" -eq 9 ] || exit 77
[ "$mkdir_last_args" = "-p /var/lock/rwfs2ubi" ] || exit 78
[ "$chmod_last_args" = "700 /var/lock/rwfs2ubi" ] || exit 79

# Mirror the boot-created /var/lock/storage.lock using the same helper.
required_lock_file "$tmpdir/storage.lock"
[ -f "$tmpdir/storage.lock" ] && [ ! -L "$tmpdir/storage.lock" ] || exit 50
[ "$(stat -c %a "$tmpdir/storage.lock")" = 600 ] || exit 51
if required_lock_file "$tmpdir/storage.lock"; then
	echo "storage operation lock was unexpectedly reused" >&2
	exit 52
fi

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
required_lock_file "$tmpdir/detect_wan.lock"
required_lock_file "$tmpdir/detect_link.lock"
required_lock_file "$tmpdir/detect_internet.lock"
[ "$(stat -c %a "$tmpdir/detect_wan.lock")" = 600 ]
[ "$(stat -c %a "$tmpdir/detect_link.lock")" = 600 ]
[ "$(stat -c %a "$tmpdir/detect_internet.lock")" = 600 ]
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

# Required symlinks are published from a same-parent private stage. Replacing
# a regular hard link must not modify the other name for the original inode.
symlink_source="$tmpdir/required-link-source"
printf '%s\n' 'new required link target' > "$symlink_source"
symlink_target="$tmpdir/required-link-target"
symlink_alias="$tmpdir/required-link-alias"
printf '%s\n' 'preserve hard-link inode' > "$symlink_target"
command ln "$symlink_target" "$symlink_alias"
required_symlink "$symlink_source" "$symlink_target"
[ -L "$symlink_target" ] || exit 24
[ "$(command readlink "$symlink_target")" = "$symlink_source" ] || exit 25
[ "$(cat "$symlink_alias")" = "preserve hard-link inode" ] || {
	echo "hard-link alias changed during atomic symlink replacement" >&2
	exit 26
}

# Replacing an existing symlink must replace the link entry, not write through.
symlink_referent="$tmpdir/required-link-referent"
command rm -f "$symlink_target"
printf '%s\n' 'preserve old symlink referent' > "$symlink_referent"
command ln -s "$symlink_referent" "$symlink_target"
required_symlink "$symlink_source" "$symlink_target"
[ -L "$symlink_target" ] || exit 27
[ "$(command readlink "$symlink_target")" = "$symlink_source" ] || exit 28
[ "$(cat "$symlink_referent")" = "preserve old symlink referent" ] || {
	echo "atomic symlink replacement modified the previous symlink referent" >&2
	exit 29
}

# A directory destination must never capture the new link as a child.
directory_target="$tmpdir/required-link-directory"
command mkdir "$directory_target"
printf '%s\n' 'preserve directory destination' > "$directory_target/marker"
if required_symlink "$symlink_source" "$directory_target"; then
	echo "required symlink accepted a directory destination" >&2
	exit 30
fi
[ "$(cat "$directory_target/marker")" = "preserve directory destination" ] || exit 31
[ ! -e "$directory_target/link" ] || exit 32

# No parent component may be a symlink, even when it resolves to a directory.
command mkdir "$tmpdir/real-parent"
command ln -s "$tmpdir/real-parent" "$tmpdir/parent-link"
if required_symlink "$symlink_source" "$tmpdir/parent-link/new-link"; then
	echo "required symlink followed a symlinked parent directory" >&2
	exit 33
fi
[ ! -e "$tmpdir/real-parent/new-link" ] || {
	echo "symlink parent validation followed a symlink directory" >&2
	exit 34
}

# A failed final rename must leave an existing symlink and its referent intact.
command ln -s "$symlink_referent" "$tmpdir/failed-link"
required_symlink_move()
{
	return 1
}
if required_symlink "$symlink_source" "$tmpdir/failed-link"; then
	echo "required symlink accepted an injected rename failure" >&2
	exit 35
fi
required_symlink_move()
{
	command mv -fT "$1" "$2"
}
[ -L "$tmpdir/failed-link" ] || exit 36
[ "$(command readlink "$tmpdir/failed-link")" = "$symlink_referent" ] || {
	echo "failed symlink publication changed the existing target" >&2
	exit 37
}
[ "$(cat "$symlink_referent")" = "preserve old symlink referent" ] || exit 38
for scratch in "$tmpdir"/.failed-link.dev-init-link.*; do
	[ ! -e "$scratch" ] && [ ! -L "$scratch" ] || {
		echo "failed symlink publication leaked stage: $scratch" >&2
		exit 39
	}
done

# A real directory created at rename dispatch must not receive the staged link.
race_target="$tmpdir/raced-link"
RACE_TARGET="$race_target"
export RACE_TARGET
required_symlink_move()
{
	if [ "$2" = "$RACE_TARGET" ]; then
		command mkdir "$2" || return 71
		printf '%s\n' 'preserve raced directory' > "$2/marker" || return 72
	fi
	command mv -fT "$1" "$2"
}
if required_symlink "$symlink_source" "$race_target"; then
	echo "symlink publication accepted a destination-directory race" >&2
	exit 40
fi
[ -d "$race_target" ] || exit 41
[ "$(cat "$race_target/marker")" = "preserve raced directory" ] || exit 42
[ ! -e "$race_target/link" ] || exit 43
for scratch in "$tmpdir"/.raced-link.dev-init-link.*; do
	[ ! -e "$scratch" ] && [ ! -L "$scratch" ] || {
		echo "directory-race failure leaked symlink stage: $scratch" >&2
		exit 44
	}
done

echo "dev_init required mounts/directories, atomic symlink publication, pre-coldplug locks and storage-fill gates: PASS"
