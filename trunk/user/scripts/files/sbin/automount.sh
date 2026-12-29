#!/bin/sh
logger -t "automount" "/sbin/automount.sh $1    $2"
# Validate predictable /tmp lock files before opening them. A sticky
# directory does not stop a file owner from holding a regular-file lock.
func_validate_lock_file()
(
	lock_file=$1
	if [ -z "$lock_file" ] || [ -L "$lock_file" ] || [ ! -f "$lock_file" ]; then
		return 1
	fi
	process_uid=$(id -u 2>/dev/null) || return 1
	lock_file_owner=$(stat -c %u "$lock_file" 2>/dev/null) || return 1
	lock_file_links=$(stat -c %h "$lock_file" 2>/dev/null) || return 1
	case "$process_uid" in
		''|*[!0-9]*) return 1 ;;
	esac
	case "$lock_file_owner" in
		''|*[!0-9]*) return 1 ;;
	esac
	case "$lock_file_links" in
		''|*[!0-9]*) return 1 ;;
	esac
	[ "$lock_file_owner" = "$process_uid" ] || return 1
	[ "$lock_file_links" = 1 ] || return 1
	chmod 600 "$lock_file"
)

func_load_module()
(
	module_name=$1
	modules_file=/proc/modules
	lock_file=/tmp/automount_fs_module.lock
	if [ "$#" -ge 2 ]; then
		modules_file=$2
	fi
	if [ "$#" -ge 3 ]; then
		lock_file=$3
	fi
	if [ -L "$lock_file" ] || [ ! -f "$lock_file" ]; then
		logger -t "automount" "Refusing unsafe or missing filesystem-module lock $lock_file"
		return 1
	fi
	if ! func_validate_lock_file "$lock_file"; then
		logger -t "automount" "Refusing filesystem-module lock with unsafe owner or links: $lock_file"
		return 1
	fi
	case "$module_name" in
		''|*[!A-Za-z0-9_-]*) return 1 ;;
	esac

	# Snapshot the inventory so read errors cannot be mistaken for "module absent".
	if module_inventory=$(cat "$modules_file" 2>/dev/null); then
		:
	else
		module_status=$?
		logger -t "automount" "Unable to read loaded-module inventory $modules_file (status=$module_status)"
		return "$module_status"
	fi
	if printf '%s\n' "$module_inventory" | awk -v module="$module_name" '$1 == module { found=1 } END { exit !found }'; then
		return 0
	else
		module_status=$?
		if [ "$module_status" -ne 1 ]; then
			logger -t "automount" "Unable to inspect loaded-module inventory $modules_file (status=$module_status)"
			return "$module_status"
		fi
	fi

	(
		if ! flock 9; then
			logger -t "automount" "Unable to acquire filesystem-module lock $lock_file"
			exit 1
		fi

		# Another hotplug worker may have loaded it while this process waited.
		if module_inventory=$(cat "$modules_file" 2>/dev/null); then
			:
		else
			module_status=$?
			logger -t "automount" "Unable to re-read loaded-module inventory $modules_file (status=$module_status)"
			exit "$module_status"
		fi
		if printf '%s\n' "$module_inventory" | awk -v module="$module_name" '$1 == module { found=1 } END { exit !found }'; then
			exit 0
		else
			module_status=$?
			if [ "$module_status" -ne 1 ]; then
				logger -t "automount" "Unable to inspect loaded-module inventory $modules_file (status=$module_status)"
				exit "$module_status"
			fi
		fi

		modprobe -q "$module_name"
		module_status=$?
		if [ "$module_status" -ne 0 ]; then
			logger -t "automount" "Unable to load filesystem module $module_name (status=$module_status)"
			exit "$module_status"
		fi
		usleep 300000
	) 9>>"$lock_file"
)

func_read_module_catalog()
{
	# Do not hide modprobe -l failures behind a grep pipeline's status.
	if module_catalog=$(modprobe -l 2>/dev/null); then
		return 0
	else
		module_catalog_status=$?
		logger -t "automount" "Unable to read available filesystem-module catalog (status=$module_catalog_status)"
		return "$module_catalog_status"
	fi
}

func_module_catalog_contains()
{
	case "$1" in
		''|*[!A-Za-z0-9_-]*) return 1 ;;
	esac

	# Match the module basename exactly; substring matching would confuse
	# "fat" with exfat or "vfat" with a similarly named module.
	module_catalog_remaining=$module_catalog
	while [ -n "$module_catalog_remaining" ]; do
		case "$module_catalog_remaining" in
			*'
'*)
				module_catalog_entry=${module_catalog_remaining%%'
'*}
				module_catalog_remaining=${module_catalog_remaining#*'
'}
				;;
			*)
				module_catalog_entry=$module_catalog_remaining
				module_catalog_remaining=
				;;
		esac
		module_catalog_file=${module_catalog_entry##*/}
		case "$module_catalog_file" in
			"$1".ko|"$1".ko.gz|"$1".ko.xz) return 0 ;;
		esac
	done
	return 1
}

# Device names come from hotplug. Keep them as a single block-device component.
load_module_or_abort()
{
	if ! func_load_module "$1"; then
		logger -t "automount" "Refusing to mount $dev_full: filesystem module $1 could not be loaded safely"
		rmdir "$dev_mount"
		exit 1
	fi
}

case "$1" in
	''|[!A-Za-z0-9]*|*[!A-Za-z0-9_-]*) exit 1 ;;
esac
case "$2" in
	''|.|..|*[!A-Za-z0-9_.-]*) exit 1 ;;
esac

existed=`grep -wF -- "$1" /proc/partitions | wc -l`
[ "$existed" = "0" ] && exit 1

[ ! -x /sbin/blkid ] && exit 1

dev_full="/dev/$1"

# Read blkid values separately. Never eval metadata from an inserted disk.
ID_FS_TYPE=$(/sbin/blkid -s TYPE -o value "$dev_full" 2>/dev/null)
ID_FS_UUID=$(/sbin/blkid -s UUID -o value "$dev_full" 2>/dev/null)
ID_FS_LABEL=$(/sbin/blkid -s LABEL -o value "$dev_full" 2>/dev/null)


# Use one exclusive lock for filesystem mounts and swap activation. Disk
# spindown holds the same lock while checking both inventories and issuing hdparm.
automount_acquire_mountpoint_lock()
{
	automount_lock_file="/tmp/automount_mountpoint.lock"
	if [ -L "$automount_lock_file" ] || [ ! -f "$automount_lock_file" ]; then
		logger -t "automount" "Refusing unsafe or missing mountpoint lock $automount_lock_file"
		return 1
	fi
	if ! func_validate_lock_file "$automount_lock_file"; then
		logger -t "automount" "Refusing mountpoint lock with unsafe owner or links: $automount_lock_file"
		return 1
	fi
	exec 8>>"$automount_lock_file" || return 1
	if ! flock 8; then
		exec 8>&-
		logger -t "automount" "Unable to acquire mountpoint lock $automount_lock_file"
		return 1
	fi
	return 0
}

automount_swap_status()
{
	automount_swap_device=$1
	automount_swap_file=${2:-/proc/swaps}

	if [ -z "$automount_swap_device" ] || [ -z "$automount_swap_file" ] ||
	   [ ! -r "$automount_swap_file" ]; then
		return 2
	fi
	if automount_swap_inventory=$(cat "$automount_swap_file" 2>/dev/null && printf '.'); then
		case "$automount_swap_inventory" in
			*.) automount_swap_inventory=${automount_swap_inventory%.} ;;
			*) return 2 ;;
		esac
	else
		return 2
	fi
	case "$automount_swap_inventory" in
		*'
') ;;
		*) return 2 ;;
	esac

	printf '%s' "$automount_swap_inventory" | awk -v dev="$automount_swap_device" '
	NR == 1 {
		if (NF != 5 || $1 != "Filename" || $2 != "Type" || $3 != "Size" ||
		    $4 != "Used" || $5 != "Priority")
			invalid = 1
		next
	}
	NF == 0 { invalid = 1; next }
	{
		if (NF != 5 || ($2 != "partition" && $2 != "file") ||
		    $3 !~ /^[0-9]+$/ || $4 !~ /^[0-9]+$/ || $5 !~ /^-?[0-9]+$/) {
			invalid = 1
			next
		}
		if ($1 == dev)
			found = 1
	}
	END {
		if (NR == 0 || invalid)
			exit 2
		exit !found
	}'
	automount_swap_awk_status=$?
	case "$automount_swap_awk_status" in
		0|1) return "$automount_swap_awk_status" ;;
		*) return 2 ;;
	esac
}

if [ "$ID_FS_TYPE" == "swap" ] ; then
	[ ! -x /sbin/swapon ] && exit 1
	if ! automount_acquire_mountpoint_lock; then
		exit 1
	fi
	automount_swap_status "$dev_full" /proc/swaps
	swap_status=$?
	case "$swap_status" in
		0) ;; # Already active; do not re-enable it.
		1)
			if swapon "$dev_full"; then
				logger -t "automount" "Activate swap partition $dev_full SUCCESS!"
			else
				swapon_status=$?
				logger -t "automount" "Unable to activate swap partition $dev_full (status=$swapon_status)"
			fi
			;;
		*)
			logger -t "automount" "Unable to verify active swap inventory; refusing to activate $dev_full (status=$swap_status)"
			;;
	esac
	exec 8>&-

	# always return !=0 for swap
	exit 1
fi

dev_label=`printf '%s' "$ID_FS_LABEL" | LC_ALL=C tr -cd 'A-Za-z0-9._-'`
case "$dev_label" in
	''|.|..|NO_NAME) dev_label="" ;;
esac

mnt_legacy="/media/$2"
if [ -z "$dev_label" ] ; then
	dev_mount="$mnt_legacy"
else
	dev_mount="/media/$dev_label"
fi

# Serialize mountpoint ownership checks and mounting, then release before app hooks.
if ! automount_acquire_mountpoint_lock; then
	exit 1
fi

# Publish predictable fsck result names without following attacker-created
# symlinks in sticky /tmp. Reserve the final name with noclobber before rename,
# so a racing user cannot turn the destination into a symlink or directory.
# Allocate private same-filesystem directories because firmware BusyBox
# deliberately omits CONFIG_MKTEMP.
automount_cleanup_private_log()
{
	automount_log_cleanup_file=$1
	case "$automount_log_cleanup_file" in
		/tmp/*/file) ;;
		*) return 1 ;;
	esac
	automount_log_cleanup_dir=${automount_log_cleanup_file%/*}
	automount_log_cleanup_name=${automount_log_cleanup_dir##*/}
	case "$automount_log_cleanup_name" in
		*.stage.*) ;;
		*) return 1 ;;
	esac
	if [ -L /tmp ] || [ ! -d /tmp ]; then
		return 1
	fi
	if [ -L "$automount_log_cleanup_dir" ]; then
		return 1
	fi
	if [ ! -e "$automount_log_cleanup_dir" ]; then
		return 0
	fi
	if [ ! -d "$automount_log_cleanup_dir" ]; then
		return 1
	fi
	if [ -L "$automount_log_cleanup_file" ] ||
	   { [ -e "$automount_log_cleanup_file" ] &&
	     [ ! -f "$automount_log_cleanup_file" ]; }; then
		return 1
	fi
	if { [ -e "$automount_log_cleanup_file" ] ||
	     [ -L "$automount_log_cleanup_file" ]; } &&
	   ! rm -f "$automount_log_cleanup_file"; then
		return 1
	fi
	rmdir "$automount_log_cleanup_dir"
}

automount_create_private_log()
{
	automount_log_create_target=$1
	case "$automount_log_create_target" in
		/tmp/*) ;;
		*) return 1 ;;
	esac
	if [ -L /tmp ] || [ ! -d /tmp ]; then
		return 1
	fi
	automount_log_create_parent=${automount_log_create_target%/*}
	if [ -L "$automount_log_create_parent" ] || [ ! -d "$automount_log_create_parent" ]; then
		return 1
	fi

	automount_log_stage_attempt=0
	automount_log_stage_dir=
	while [ "$automount_log_stage_attempt" -lt 16 ]; do
		automount_log_candidate_dir="${automount_log_create_target}.stage.$$.${automount_log_stage_attempt}"
		if (umask 077; mkdir "$automount_log_candidate_dir") 2>/dev/null; then
			automount_log_stage_dir=$automount_log_candidate_dir
			break
		fi
		automount_log_stage_attempt=$((automount_log_stage_attempt + 1))
	done
	if [ -z "$automount_log_stage_dir" ]; then
		return 1
	fi

	automount_log_stage_file="$automount_log_stage_dir/file"
	if [ -L "$automount_log_stage_dir" ] || [ ! -d "$automount_log_stage_dir" ] ||
	   [ -e "$automount_log_stage_file" ] || [ -L "$automount_log_stage_file" ] ||
	   ! (umask 077; set -C; : > "$automount_log_stage_file") ||
	   ! chmod 600 "$automount_log_stage_file"; then
		automount_cleanup_private_log "$automount_log_stage_file" >/dev/null 2>&1 || :
		return 1
	fi
	printf '%s\n' "$automount_log_stage_file"
}

automount_publish_private_log()
{
	automount_log_tmp_arg=$1
	automount_log_target=$2

	case "$automount_log_tmp_arg" in
		/tmp/*/file) ;;
		*) return 1 ;;
	esac
	case "$automount_log_target" in
		/tmp/*) ;;
		*) return 1 ;;
	esac
	if [ -L "$automount_log_tmp_arg" ] || [ ! -f "$automount_log_tmp_arg" ]; then
		return 1
	fi
	# Keep the previous diagnostic snapshot until the staged replacement
	# can be atomically renamed over it. A failed mv must not erase the last
	# successful fsck log. Reject directories (including symlinks to them),
	# because mv would otherwise treat the destination as a container.
	if [ -e "$automount_log_target" ] &&
	   [ ! -f "$automount_log_target" ]; then
		return 1
	fi
	if ! mv -fT "$automount_log_tmp_arg" "$automount_log_target"; then
		return 1
	fi
	if [ -L "$automount_log_target" ] || [ ! -f "$automount_log_target" ]; then
		return 1
	fi
	if ! automount_cleanup_private_log "$automount_log_tmp_arg"; then
		return 1
	fi
	return 0
}


# Keep the unmounted placeholder root-only. The mdev caller currently uses
# umask 0000 and cleanup's rmdir is best-effort; a leftover 0777 directory
# would let unprivileged users plant content that reappears after unmount.
# Only manage a single child of the trusted media root, never a symlink.
automount_prepare_mountpoint()
{
	automount_mount_root=$1
	automount_mount_path=$2

	if [ -z "$automount_mount_root" ] || [ -z "$automount_mount_path" ] ||
	   [ -L "$automount_mount_root" ] || [ ! -d "$automount_mount_root" ]; then
		return 1
	fi
	case "$automount_mount_path" in
		"$automount_mount_root"/*) ;;
		*) return 1 ;;
	esac
	automount_mount_name=${automount_mount_path#"$automount_mount_root"/}
	case "$automount_mount_name" in
		''|.|..|*/*|*[!A-Za-z0-9_.-]*) return 1 ;;
	esac

	if [ -L "$automount_mount_path" ] ||
	   { [ -e "$automount_mount_path" ] && [ ! -d "$automount_mount_path" ]; }; then
		return 1
	fi
	if ! (umask 077; mkdir -p "$automount_mount_path"); then
		return 1
	fi
	if [ -L "$automount_mount_path" ] || [ ! -d "$automount_mount_path" ]; then
		return 1
	fi
	chmod 700 "$automount_mount_path"
}

# Never unmount a different disk that happens to use the same filesystem label.
mount_from_device()
{
	mounts_file=/proc/mounts
	if [ "$#" -ge 2 ]; then
		mounts_file=$2
	fi

	# Preserve the procfs record terminator across command substitution.
	# Without the sentinel, an unterminated final row could be mistaken for a
	# complete mount record and authorize an unsafe unmount.
	if mount_inventory=$(cat "$mounts_file" 2>/dev/null && printf '.'); then
		case "$mount_inventory" in
			*.) mount_inventory=${mount_inventory%.} ;;
			*) return 3 ;;
		esac
	else
		return 3
	fi
	case "$mount_inventory" in
		*'
') ;;
		*) return 3 ;;
	esac

	if mount_state=$(printf '%s' "$mount_inventory" | awk -v mount="$1" -v device="$dev_full" '
		NF == 0 { invalid = 1; next }
		NF != 6 || $1 == "" || $2 == "" || $3 == "" ||
		    $4 == "" || $5 !~ /^[0-9]+$/ || $6 !~ /^[0-9]+$/ {
			invalid = 1
			next
		}
		{
			records++
		}
		$2 == mount {
			if ($1 == device)
				found = 1
			else
				conflict = 1
		}
		END {
			if (invalid || records == 0)
				print "unknown"
			else if (conflict)
				print "foreign"
			else if (found)
				print "owned"
			else
				print "absent"
		}
	'); then
		case "$mount_state" in
			owned) return 0 ;;
			foreign) return 1 ;; # Confirmed mountpoint belongs to another device.
			absent) return 2 ;; # No mount entry for this mountpoint.
			*) return 3 ;; # Malformed/inconsistent inventory or parser output.
		esac
	else
		return 3
	fi
}

# Confirm ownership directly from the checked mount table; do not interpret
# mountpoint(1)'s generic nonzero status as proof that a path is unmounted.
mount_from_device "$dev_mount"
mount_status=$?
case "$mount_status" in
	0) ;; # This device owns the selected path; revalidate before unmount.
	1) dev_mount="$mnt_legacy" ;; # A confirmed foreign owner uses its private path.
	2) ;; # The selected path is not mounted.
	*)
		logger -t "automount" "Unable to verify mount ownership for $dev_mount; refusing to mount $dev_full"
		exit 1
		;;
esac

# Recheck the final target. Only an owned mount can be replaced; absence is safe.
mount_from_device "$dev_mount"
mount_status=$?
case "$mount_status" in
	0)
		if ! umount -f "$dev_mount" ; then
			logger -t "automount" "Unable to prepare mountpoint $dev_mount!"
			exit 1
		fi
		;;
	2) ;; # Not mounted; proceed.
	1)
		logger -t "automount" "Mountpoint $dev_mount is already used by another device!"
		exit 1
		;;
	*)
		logger -t "automount" "Unable to verify mount ownership for $dev_mount; refusing to unmount"
		exit 1
		;;
esac

logger -t "automount" "mount  device $dev_full ($ID_FS_TYPE) to $dev_mount @@@@@ $mnt_legacy"

if ! automount_prepare_mountpoint /media "$dev_mount"; then
	logger -t "automount" "Refusing unsafe or inaccessible mountpoint $dev_mount"
	exec 8>&-
	exit 1
fi

achk_enable=0
case "$ID_FS_TYPE" in
	msdos|vfat) fsck_nvram_tool=/sbin/fsck.fat ;;
	ntfs) fsck_nvram_tool=/sbin/chkntfs ;;
	ext4|ext3|ext2) fsck_nvram_tool=/sbin/e2fsck ;;
	*) fsck_nvram_tool= ;;
esac
if [ -n "$fsck_nvram_tool" ] && [ -x "$fsck_nvram_tool" ]; then
	if [ ! -r /sbin/storage_fsck_status.sh ]; then
		logger -t "automount" "Missing filesystem-check status policy; refusing to mount $dev_full"
		rmdir "$dev_mount"
		exec 8>&-
		exit 1
	fi
	. /sbin/storage_fsck_status.sh || {
		logger -t "automount" "Cannot load filesystem-check status policy; refusing to mount $dev_full"
		rmdir "$dev_mount"
		exec 8>&-
		exit 1
	}
	achk_enable=$(storage_fsck_read_achk_enable)
	achk_enable_status=$?
	if [ "$achk_enable_status" -ne 0 ]; then
		logger -t "automount" "Unable to read filesystem-check setting from NVRAM (status=$achk_enable_status); refusing to mount $dev_full"
		rmdir "$dev_mount"
		exec 8>&-
		exit 1
	fi
fi

if [ "$ID_FS_TYPE" == "msdos" -o "$ID_FS_TYPE" == "vfat" ] ; then
	if [ "$achk_enable" != "0" ] && [ -x /sbin/fsck.fat ] ; then
		if [ ! -r /sbin/storage_fsck_status.sh ]; then
			logger -t "automount" "Missing FAT checker status policy; refusing to mount $dev_full"
			rmdir "$dev_mount"
			exit 1
		fi
		fsck_fat_result_path="/tmp/fsck.fat_result_$1"
		fsck_fat_result_tmp=$(automount_create_private_log "$fsck_fat_result_path") || {
			logger -t "automount" "Unable to create a private FAT checker log for $dev_full"
			rmdir "$dev_mount"
			exit 1
		}
		if ! chmod 600 "$fsck_fat_result_tmp"; then
			automount_cleanup_private_log "$fsck_fat_result_tmp"
			logger -t "automount" "Unable to protect the FAT checker log for $dev_full"
			rmdir "$dev_mount"
			exit 1
		fi
		/sbin/fsck.fat -a -v "$dev_full" > "$fsck_fat_result_tmp" 2>&1
		fsck_fat_status=$?
		if storage_fsck_fat_status_needs_verification "$fsck_fat_status"; then
			/sbin/fsck.fat -a -v "$dev_full" >> "$fsck_fat_result_tmp" 2>&1
			fsck_fat_status=$?
		fi
		if ! automount_publish_private_log "$fsck_fat_result_tmp" "$fsck_fat_result_path"; then
			automount_cleanup_private_log "$fsck_fat_result_tmp"
			logger -t "automount" "Unable to publish the FAT checker log safely for $dev_full"
			rmdir "$dev_mount"
			exit 1
		fi
		if ! storage_fsck_fat_status_allows_mount "$fsck_fat_status"; then
			logger -t "automount" "Refusing to mount $dev_full after fsck.fat status $fsck_fat_status"
			rmdir "$dev_mount"
			exit 1
		fi
	fi
	if ! func_read_module_catalog; then
		logger -t "automount" "Refusing to mount $dev_full: filesystem-module catalog is unavailable"
		rmdir "$dev_mount"
		exit 1
	fi
	if func_module_catalog_contains vfat ; then
		load_module_or_abort vfat
		mount -t vfat "$dev_full" "$dev_mount" -o noatime,umask=0,iocharset=utf8,codepage=936,shortname=winnt 8>&-
	else
		load_module_or_abort exfat
		mount -t exfat "$dev_full" "$dev_mount" -o noatime,umask=0,iocharset=utf8 8>&-
	fi
elif [ "$ID_FS_TYPE" == "exfat" ] ; then
	load_module_or_abort exfat
	mount -t exfat "$dev_full" "$dev_mount" -o noatime,umask=0,iocharset=utf8 8>&-
elif [ "$ID_FS_TYPE" == "ntfs" ] ; then
	if [ "$achk_enable" != "0" ] && [ -x /sbin/chkntfs ] ; then
		if [ ! -r /sbin/storage_fsck_status.sh ]; then
			logger -t "automount" "Missing NTFS checker status policy; refusing to mount $dev_full"
			rmdir "$dev_mount"
			exit 1
		fi
		chkntfs_result_path="/tmp/chkntfs_result_$1"
		chkntfs_result_tmp=$(automount_create_private_log "$chkntfs_result_path") || {
			logger -t "automount" "Unable to create a private NTFS checker log for $dev_full"
			rmdir "$dev_mount"
			exit 1
		}
		if ! chmod 600 "$chkntfs_result_tmp"; then
			automount_cleanup_private_log "$chkntfs_result_tmp"
			logger -t "automount" "Unable to protect the NTFS checker log for $dev_full"
			rmdir "$dev_mount"
			exit 1
		fi
		/sbin/chkntfs -a -f --verbose "$dev_full" > "$chkntfs_result_tmp" 2>&1
		chkntfs_status=$?
		if ! automount_publish_private_log "$chkntfs_result_tmp" "$chkntfs_result_path"; then
			automount_cleanup_private_log "$chkntfs_result_tmp"
			logger -t "automount" "Unable to publish the NTFS checker log safely for $dev_full"
			rmdir "$dev_mount"
			exit 1
		fi
		if ! storage_chkntfs_status_allows_mount "$chkntfs_status"; then
			logger -t "automount" "Refusing to mount $dev_full after chkntfs status $chkntfs_status"
			rmdir "$dev_mount"
			exit 1
		fi
	fi
	if ! func_read_module_catalog; then
		logger -t "automount" "Refusing to mount $dev_full: filesystem-module catalog is unavailable"
		rmdir "$dev_mount"
		exit 1
	fi
	if func_module_catalog_contains antfs; then
		load_module_or_abort antfs
		mount -t antfs "$dev_full" "$dev_mount" -o noatime,utf8 8>&-
	elif func_module_catalog_contains ufsd ; then
		load_module_or_abort ufsd
		mount -t ufsd "$dev_full" "$dev_mount" -o noatime,sparse,nls=utf8,force 8>&-
	elif [ -x /sbin/ntfs-3g ] ; then
		/sbin/ntfs-3g "$dev_full" "$dev_mount" -o noatime,umask=0,big_writes 8>&-
		if [ $? -ne 0 ] ; then
			/sbin/ntfs-3g "$dev_full" "$dev_mount" -o noatime,umask=0,ro 8>&-
		fi
	fi
elif [ "$ID_FS_TYPE" == "hfsplus" -o "$ID_FS_TYPE" == "hfs" ] ; then
	if ! func_read_module_catalog; then
		logger -t "automount" "Refusing to mount $dev_full: filesystem-module catalog is unavailable"
		rmdir "$dev_mount"
		exit 1
	fi
	if func_module_catalog_contains hfsplus ; then
		load_module_or_abort hfsplus
		mount -t $ID_FS_TYPE -o noatime,umask=0,nls=utf8 "$dev_full" "$dev_mount" 8>&-
	else
		load_module_or_abort ufsd
		mount -t ufsd -o noatime,nls=utf8,force "$dev_full" "$dev_mount" 8>&-
	fi
elif [ "$ID_FS_TYPE" == "ext4" -o "$ID_FS_TYPE" == "ext3" -o "$ID_FS_TYPE" == "ext2" ] ; then
	if [ "$achk_enable" != "0" ] && [ -x /sbin/e2fsck ] ; then
		if [ ! -r /sbin/storage_fsck_status.sh ]; then
			logger -t "automount" "Missing e2fsck status policy; refusing to mount $dev_full"
			exit 1
		fi
		e2fsck_result_path="/tmp/e2fsck_result_$1"
		e2fsck_result_tmp=$(automount_create_private_log "$e2fsck_result_path") || {
			logger -t "automount" "Unable to create a private ext filesystem checker log for $dev_full"
			exit 1
		}
		if ! chmod 600 "$e2fsck_result_tmp"; then
			automount_cleanup_private_log "$e2fsck_result_tmp"
			logger -t "automount" "Unable to protect the ext filesystem checker log for $dev_full"
			exit 1
		fi
		/sbin/e2fsck -p -v "$dev_full" > "$e2fsck_result_tmp" 2>&1
		e2fsck_status=$?
		if ! automount_publish_private_log "$e2fsck_result_tmp" "$e2fsck_result_path"; then
			automount_cleanup_private_log "$e2fsck_result_tmp"
			logger -t "automount" "Unable to publish the ext filesystem checker log safely for $dev_full"
			exit 1
		fi
		if ! storage_e2fsck_status_allows_mount "$e2fsck_status"; then
			logger -t "automount" "Refusing to mount $dev_full after e2fsck exit status $e2fsck_status"
			exit 1
		fi
	fi
	if [ "$ID_FS_TYPE" != "ext4" ]; then
		if ! func_read_module_catalog; then
			logger -t "automount" "Refusing to mount $dev_full: filesystem-module catalog is unavailable"
			rmdir "$dev_mount"
			exit 1
		fi
	fi
	if [ "$ID_FS_TYPE" == "ext4" ] ; then
		load_module_or_abort ext4
	elif [ "$ID_FS_TYPE" == "ext3" ] ; then
		if func_module_catalog_contains ext3 ; then
			load_module_or_abort ext3
		else
			load_module_or_abort ext4
		fi
	elif [ "$ID_FS_TYPE" == "ext2" ] ; then
		if func_module_catalog_contains ext2 ; then
			load_module_or_abort ext2
		else
			load_module_or_abort ext4
		fi
	fi
	mount -t $ID_FS_TYPE -o noatime "$dev_full" "$dev_mount" 8>&-
elif [ "$ID_FS_TYPE" == "xfs" ] ; then
	load_module_or_abort xfs
	mount -t $ID_FS_TYPE -o noatime "$dev_full" "$dev_mount" 8>&-
fi

# Verify the mount table names this exact device as the owner of the target.
mount_from_device "$dev_mount"
mount_status=$?
case "$mount_status" in
	0) ;; # The intended device is mounted at the selected path.
	1)
		logger -t "automount" "Mount result for $dev_mount belongs to another device; refusing to continue"
		exit 1
		;;
	*)
		if [ -n "$ID_FS_TYPE" ] ; then
			logger -t "automount" "Unable to verify mount of $dev_full ($ID_FS_TYPE) at $dev_mount (status=$mount_status)"
		fi
		rmdir "$dev_mount"
		exit 1
		;;
esac

# The ownership decision and mount are complete; do not let hooks inherit the lock.
exec 8>&-

chmod 777 "$dev_mount"

# check ACL files
if [ -x /sbin/test_share ] ; then
	/sbin/test_share "$dev_mount"
fi

# call optware script
/usr/bin/opt-mount.sh "$dev_full" "$dev_mount"

exit 0
