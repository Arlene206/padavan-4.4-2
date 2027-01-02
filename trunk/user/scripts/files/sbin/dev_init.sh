#!/bin/sh

# PID 1 enters device initialization before publishing the router's normal PATH.
PATH=/sbin:/bin:/usr/sbin:/usr/bin
export PATH

required_mount()
{
	if ! mount "$@"; then
		echo "dev_init: required mount failed: $*" >&2
		return 1
	fi
}

required_dir()
{
	dir_mode="$1"
	shift
	if ! mkdir -p "$@"; then
		echo "dev_init: required directory creation failed: $*" >&2
		return 1
	fi
	if ! chmod "$dir_mode" "$@"; then
		echo "dev_init: required directory permission setup failed: $*" >&2
		return 1
	fi
	return 0
}

required_symlink_parent_is_safe()
{
	local symlink_target symlink_parent symlink_components symlink_component symlink_current_parent

	symlink_target=$1
	case "$symlink_target" in
		/*) ;;
		*) return 1 ;;
	esac
	case "$symlink_target" in
		*/) return 1 ;;
	esac
	symlink_parent=${symlink_target%/*}
	[ -n "$symlink_parent" ] || symlink_parent=/

	# Walk each existing parent with -L before trusting it as a directory.
	# Reject empty, dot and dot-dot components so aliases cannot escape the
	# validated absolute parent path.
	symlink_components=${symlink_parent#/}
	symlink_current_parent=/
	while [ -n "$symlink_components" ]; do
		case "$symlink_components" in
			*/*)
				symlink_component=${symlink_components%%/*}
				symlink_components=${symlink_components#*/}
				;;
			*)
				symlink_component=$symlink_components
				symlink_components=
				;;
		esac
		case "$symlink_component" in
			''|.|..) return 1 ;;
		esac
		if [ "$symlink_current_parent" = "/" ]; then
			symlink_current_parent="/$symlink_component"
		else
			symlink_current_parent="$symlink_current_parent/$symlink_component"
		fi
		if [ -L "$symlink_current_parent" ] || [ ! -d "$symlink_current_parent" ]; then
			return 1
		fi
	done
	return 0
}

required_symlink_move()
{
	command mv -fT "$1" "$2"
}

required_symlink()
{
	local symlink_source symlink_target symlink_parent symlink_leaf
	local symlink_stage_dir symlink_stage_link symlink_candidate symlink_attempt
	local symlink_stage_inode symlink_published_inode

	if [ "$#" -ne 2 ] || [ -z "$1" ] || [ -z "$2" ]; then
		echo "dev_init: invalid required symlink arguments" >&2
		return 1
	fi
	symlink_source=$1
	symlink_target=$2
	if ! required_symlink_parent_is_safe "$symlink_target"; then
		echo "dev_init: unsafe required symlink parent: $symlink_target" >&2
		return 1
	fi

	symlink_parent=${symlink_target%/*}
	[ -n "$symlink_parent" ] || symlink_parent=/
	symlink_leaf=${symlink_target##*/}
	case "$symlink_leaf" in
		''|.|..)
			echo "dev_init: unsafe required symlink target: $symlink_target" >&2
			return 1
			;;
	esac
	if [ -d "$symlink_target" ] && [ ! -L "$symlink_target" ]; then
		echo "dev_init: required symlink target is a directory: $symlink_target" >&2
		return 1
	fi
	if [ -e "$symlink_target" ] && [ ! -L "$symlink_target" ] && [ ! -f "$symlink_target" ]; then
		echo "dev_init: required symlink target is not a regular file: $symlink_target" >&2
		return 1
	fi

	# Build the replacement in a private sibling directory. The final mv -T
	# atomically replaces the link entry itself, never a target directory's
	# contents and never a symlink's referent.
	symlink_stage_dir=
	symlink_attempt=0
	while [ "$symlink_attempt" -lt 16 ]; do
		symlink_candidate="$symlink_parent/.$symlink_leaf.dev-init-link.$symlink_attempt"
		if (umask 077; command mkdir "$symlink_candidate") 2>/dev/null; then
			symlink_stage_dir=$symlink_candidate
			break
		fi
		if [ -e "$symlink_candidate" ] || [ -L "$symlink_candidate" ]; then
			symlink_attempt=$((symlink_attempt + 1))
			continue
		fi
		echo "dev_init: cannot allocate required symlink stage: $symlink_candidate" >&2
		return 1
	done
	if [ -z "$symlink_stage_dir" ]; then
		echo "dev_init: cannot allocate required symlink stage in $symlink_parent" >&2
		return 1
	fi

	symlink_stage_link="$symlink_stage_dir/link"
	if ! command ln -s "$symlink_source" "$symlink_stage_link" || [ ! -L "$symlink_stage_link" ]; then
		command rm -f "$symlink_stage_link" 2>/dev/null || :
		command rmdir "$symlink_stage_dir" 2>/dev/null || :
		echo "dev_init: required symlink creation failed: $symlink_source -> $symlink_target" >&2
		return 1
	fi
	if ! required_symlink_parent_is_safe "$symlink_target" ||
	   { [ -d "$symlink_target" ] && [ ! -L "$symlink_target" ]; } ||
	   { [ -e "$symlink_target" ] && [ ! -L "$symlink_target" ] && [ ! -f "$symlink_target" ]; }; then
		command rm -f "$symlink_stage_link" 2>/dev/null || :
		command rmdir "$symlink_stage_dir" 2>/dev/null || :
		echo "dev_init: required symlink destination changed during publication: $symlink_target" >&2
		return 1
	fi
	symlink_stage_inode=$(command stat -c %i "$symlink_stage_link" 2>/dev/null) || symlink_stage_inode=
	case "$symlink_stage_inode" in
		''|*[!0-9]*)
			command rm -f "$symlink_stage_link" 2>/dev/null || :
			command rmdir "$symlink_stage_dir" 2>/dev/null || :
			echo "dev_init: cannot inspect staged required symlink: $symlink_stage_link" >&2
			return 1
			;;
	esac
	if ! required_symlink_move "$symlink_stage_link" "$symlink_target"; then
		command rm -f "$symlink_stage_link" 2>/dev/null || :
		command rmdir "$symlink_stage_dir" 2>/dev/null || :
		echo "dev_init: required symlink creation failed: $symlink_source -> $symlink_target" >&2
		return 1
	fi

	if [ -e "$symlink_stage_link" ] || [ -L "$symlink_stage_link" ]; then
		echo "dev_init: required symlink stage still exists after publication: $symlink_stage_link" >&2
		return 1
	fi
	symlink_published_inode=$(command stat -c %i "$symlink_target" 2>/dev/null) || symlink_published_inode=
	if [ "$symlink_published_inode" != "$symlink_stage_inode" ]; then
		echo "dev_init: required symlink publication identity changed: $symlink_target" >&2
		command rmdir "$symlink_stage_dir" 2>/dev/null || :
		return 1
	fi
	if ! command rmdir "$symlink_stage_dir"; then
		echo "dev_init: published required symlink but cannot remove stage directory: $symlink_stage_dir" >&2
		return 1
	fi
	return 0
}

required_lock_file()
{
	lock_path=$1
	lock_old_umask=$(umask)
	umask 077
	# noclobber makes creation exclusive; a pre-existing file or symlink is rejected.
	if ! ( set -C; : > "$lock_path" ); then
		umask "$lock_old_umask"
		echo "dev_init: cannot exclusively create lock file $lock_path" >&2
		return 1
	fi
	umask "$lock_old_umask"
	if [ -L "$lock_path" ] || [ ! -f "$lock_path" ]; then
		echo "dev_init: lock path is not a regular file: $lock_path" >&2
		return 1
	fi
	return 0
}

required_storage_load()
{
	if mtd_storage.sh load; then
		storage_load_status=0
	else
		storage_load_status=$?
	fi
	case "$storage_load_status" in
		0)
			return 0
			;;
		2)
			echo "dev_init: storage partition is blank; factory defaults will be generated" >&2
			return 0
			;;
		*)
			echo "dev_init: persistent storage restore failed (status=$storage_load_status)" >&2
			return 1
			;;
	esac
}

required_storage_fill()
{
	mtd_storage.sh fill
	storage_fill_status=$?
	if [ "$storage_fill_status" -ne 0 ]; then
		echo "dev_init: required persistent storage setup failed (status=$storage_fill_status)" >&2
		return "$storage_fill_status"
	fi
	return 0
}

required_mount -t proc proc /proc || exit 1
required_mount -t sysfs sysfs /sys || exit 1
[ -d /proc/bus/usb ] && mount -t usbfs usbfs /proc/bus/usb

size_tmp="24M"
size_var="4M"
size_etc="6M"

if [ "$1" == "-l" ] ; then
	size_tmp="8M"
	size_var="1M"
fi

# /dev is a privileged namespace. The sticky tmpfs default (01777) still
# lets other users squat on device names that have not been created yet.
# Individual device-node modes control access; the directory itself stays private.
required_mount -t tmpfs tmpfs /dev   -o size=8K,mode=0755 || exit 1
# Linux 4.4 tmpfs defaults its root directory to 01777. Keep the
# system configuration namespace private before publishing trusted CA files.
required_mount -t tmpfs tmpfs /etc   -o size=$size_etc,noatime,mode=0755 || exit 1
# Keep the shared home namespace root-managed; user write access belongs
# in the individual home directories created below. A failed mount must not
# silently fall back to an unverified root-filesystem directory.
required_mount -t tmpfs tmpfs /home  -o size=1M,mode=0755 || exit 1
required_mount -t tmpfs tmpfs /media -o size=8K,mode=0755 || exit 1
required_dir 755 /media || exit 1
# /mnt is a root-managed mount point; mounted filesystems set their own
# permissions below it, so the mount-point namespace need not be world-writable.
# Do not continue if its private mount-point namespace cannot be established.
required_mount -t tmpfs tmpfs /mnt   -o size=8K,mode=0755 || exit 1
required_mount -t tmpfs tmpfs /tmp   -o size=$size_tmp || exit 1
required_dir 1777 /tmp || exit 1
# Provision the DHCP route manifest namespace before any unprivileged workers
# start; runtime callers then validate this root-owned private directory.
required_dir 700 /tmp/.dhcp-route-ownership || exit 1
# mdev may start hotplug workers. Reserve root-owned lock paths in sticky /tmp
# before coldplug so unprivileged users cannot unlink or replace them.
required_lock_file /tmp/automount_mountpoint.lock || exit 1
required_lock_file /tmp/automount_fs_module.lock || exit 1
required_lock_file /tmp/aliyundrive-webdav.lock || exit 1
required_lock_file /tmp/optware-lifecycle.lock || exit 1
required_lock_file /tmp/watchdog.lock || exit 1
# /var/run is non-sticky and world-writable; reserve the Samba process lock
# in sticky /tmp before mdev can launch unprivileged hotplug workers.
required_lock_file /tmp/samba-config.lock || exit 1
# These monitor locks must live in sticky /tmp, not non-sticky 0777 /var/run.
# PID1 creates their private inodes before mdev can launch unprivileged workers.
required_lock_file /tmp/detect_wan.lock || exit 1
required_lock_file /tmp/detect_link.lock || exit 1
required_lock_file /tmp/detect_internet.lock || exit 1
# MTD storage save/restore uses this root-owned lock and marker namespace.
# Provision it before mdev can launch any hotplug worker.
required_dir 700 /tmp/.httpd-private || exit 1

# PID 1 notification queues carry privileged service actions.
required_dir 700 /tmp/rc_notification || exit 1
required_dir 700 /tmp/rc_action_incomplete || exit 1

# Keep the /var namespace root-owned while mdev can launch hotplug workers.
# Child directories below it grant only the write access their consumers need.
required_mount -t tmpfs tmpfs /var   -o size=$size_var,mode=0755 || exit 1
required_dir 777 /var/run || exit 1
# file_lock() stores privileged storage-operation locks under /var/lock.
# Reserve the global storage lock before mdev can start an unprivileged worker;
# otherwise a pre-created /var/lock/storage.lock would permanently block hotplug.
# Sticky ownership prevents unrelated users from unlinking a held lock inode.
required_dir 1777 /var/lock || exit 1
required_lock_file /var/lock/storage.lock || exit 1
# Reserve a root-owned private namespace for the IAPP lifecycle transaction lock.
required_dir 700 /var/lock/ralinkiappd || exit 1
# FRP's flock inode uses a private child so sticky /var/lock cannot be
# pre-squatted before the first daemon start.
required_dir 700 /var/lock/frp || exit 1
# WireGuard mutating actions share a pre-coldplug private lock namespace.
required_dir 700 /var/lock/wireguard || exit 1
# ZeroTier lifecycle lock must not be squattable before the first daemon transition.
required_dir 700 /var/lock/zerotier || exit 1
# AdGuardHome first creates its flock inode inside a private child, not sticky /tmp.
required_dir 700 /var/lock/adguardhome || exit 1
# RWFS conversion is privileged; do not let an unprivileged first writer squat on its lock directory.
required_dir 700 /var/lock/rwfs2ubi || exit 1

required_dir 755 /dev/pts || exit 1
required_mount -t devpts devpts /dev/pts || exit 1

mount -t debugfs debugfs /sys/kernel/debug

required_symlink /etc_ro/mdev.conf /etc/mdev.conf || exit 1
mdev -s || exit 1

# create dirs
mkdir -p -m 777 /var/locks
mkdir -p -m 777 /var/private
mkdir -p -m 700 /var/empty
mkdir -p -m 777 /var/lib
mkdir -p -m 777 /var/log
required_dir 1777 /var/tmp || exit 1
mkdir -p -m 777 /var/spool
mkdir -p -m 777 /var/lib/misc
mkdir -p -m 777 /var/state
mkdir -p -m 777 /var/state/parport
mkdir -p -m 777 /var/state/parport/svr_statue
mkdir -p -m 777 /tmp/var
mkdir -p -m 777 /tmp/hashes
mkdir -p -m 777 /tmp/modem
mkdir -p -m 700 /home/root
mkdir -p -m 700 /home/root/.ssh
mkdir -p -m 755 /etc/storage
mkdir -p -m 755 /etc/ssl
mkdir -p -m 755 /etc/Wireless
mkdir -p -m 750 /etc/Wireless/RT2860
mkdir -p -m 750 /etc/Wireless/iNIC

# mount cgroupfs if kernel provides cgroups
if [ -e /proc/cgroups ] && [ -d /sys/fs/cgroup ]; then
	if ! mountpoint -q /sys/fs/cgroup; then
		mount -t tmpfs -o uid=0,gid=0,mode=0755 cgroup /sys/fs/cgroup
	fi
	(cd /sys/fs/cgroup
	for sys in $(awk '!/^#/ { if ($4 == 1) print $1 }' /proc/cgroups); do
		mkdir -p $sys
		if ! mountpoint -q $sys; then
			if ! mount -n -t cgroup -o $sys cgroup $sys; then
				rmdir $sys || true
			fi
		fi
	done)
	if [ -e /sys/fs/cgroup/memory/memory.use_hierarchy ]; then
		echo 1 > /sys/fs/cgroup/memory/memory.use_hierarchy
	fi
fi

# Restore persisted settings before creating defaults or running user scripts.
# Status 2 is reserved for a fully verified erased first-boot partition.
required_storage_load || exit 1

touch /etc/resolv.conf

if [ -f /etc_ro/openssl.cnf ]; then
	cp -f /etc_ro/openssl.cnf /etc/ssl
fi

# create symlinks
required_symlink /home/root /home/admin
required_symlink /proc/mounts /etc/mtab
required_symlink /etc_ro/ethertypes /etc/ethertypes
required_symlink /etc_ro/protocols /etc/protocols
required_symlink /etc_ro/services /etc/services
required_symlink /etc_ro/shells /etc/shells
required_symlink /etc_ro/profile /etc/profile
required_symlink /etc_ro/e2fsck.conf /etc/e2fsck.conf
required_symlink /etc_ro/ipkg.conf /etc/ipkg.conf

# tune linux kernel
echo 65536        > /proc/sys/fs/file-max
echo "1024 65535" > /proc/sys/net/ipv4/ip_local_port_range

# Validate and populate required persistent settings before executing any user startup script.
# A failed fill means storage paths/defaults are unsafe or incomplete; keep PID 1 in recovery.
required_storage_fill || exit 1

# prepare ssh authorized_keys
if [ -f /etc/storage/authorized_keys ] ; then
	cp -f /etc/storage/authorized_keys /home/root/.ssh
	chmod 600 /home/root/.ssh/authorized_keys
fi

# setup htop default color
if [ -f /usr/bin/htop ]; then
	mkdir -p /home/root/.config/htop
	echo "color_scheme=6" > /home/root/.config/htop/htoprc
fi

# perform start script (best effort; do not mask required setup failures)
if [ -x /etc/storage/start_script.sh ] ; then
	/etc/storage/start_script.sh
fi

exit 0

