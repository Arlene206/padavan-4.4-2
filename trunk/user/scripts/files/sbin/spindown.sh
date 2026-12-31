#!/bin/sh

# Validate the shared /tmp lock before opening it. The mountpoint lock
# must not be owned by an unrelated user or alias another pathname.
spindown_validate_lock_file()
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

[ ! -x /sbin/hdparm ] && exit 1

# check param
[ -z "$1" ] && exit 1
[ "$#" -eq 1 ] || exit 2
case "$1" in
	[!A-Za-z0-9]*|*[!A-Za-z0-9_-]*) exit 1 ;;
esac

# Share automount.sh's pre-created root-owned mountpoint lock across the inventory check and
# hdparm command. Keep FD 9 open until hdparm returns so a hotplug mount cannot
# start between the snapshot and the power command.
spindown_lock_file=/tmp/automount_mountpoint.lock
if [ -L "$spindown_lock_file" ] || [ ! -f "$spindown_lock_file" ]; then
	exit 1
fi
if ! spindown_validate_lock_file "$spindown_lock_file"; then
	exit 1
fi
exec 9>>"$spindown_lock_file" || exit 1
if ! flock 9; then
	exec 9>&-
	exit 1
fi

# Compare a mount source to the real block-device identity. /dev/disk/by-*
# and /dev/disk/by-id entries are symlinks, so string-prefix checks alone can
# miss a mounted partition and incorrectly allow hdparm to stop its disk.
# Return 0 for the disk/partition, 1 for an unrelated source, 2 if unknown.
# Validate a partition hierarchy such as 1, 1p2 or 1p2p3.
# Every component must be positive decimal without leading zeroes.
spindown_partition_suffix_is_valid() {
	spindown_partition_suffix=$1
	[ -n "$spindown_partition_suffix" ] || return 1

	while :; do
		case "$spindown_partition_suffix" in
			*p*)
				spindown_partition_component=${spindown_partition_suffix%%p*}
				spindown_partition_remainder=${spindown_partition_suffix#*p}
				[ -n "$spindown_partition_remainder" ] || return 1
				;;
			*)
				spindown_partition_component=$spindown_partition_suffix
				spindown_partition_remainder=
				;;
		esac
		case "$spindown_partition_component" in
			''|0*|*[!0-9]*) return 1 ;;
		esac
		[ -n "$spindown_partition_remainder" ] || return 0
		spindown_partition_suffix=$spindown_partition_remainder
	done
}

spindown_mount_source_matches_device() {
	spindown_mount_source=$1
	spindown_mount_device=$2
	spindown_mount_device_root=$3

	case "$spindown_mount_source" in
		"$spindown_mount_device_root/$spindown_mount_device") return 0 ;;
		"$spindown_mount_device_root/$spindown_mount_device"*)
			spindown_source_suffix=${spindown_mount_source#"$spindown_mount_device_root/$spindown_mount_device"}
			case "$spindown_mount_device" in
				mmcblk[0-9]*)
					case "$spindown_source_suffix" in p[1-9]*) spindown_source_suffix=${spindown_source_suffix#p} ;; *) spindown_source_suffix=invalid ;; esac
					;;
				*)
					;;
			esac
			case "$spindown_source_suffix" in
				p[1-9]*) spindown_source_suffix=${spindown_source_suffix#p} ;;
			esac
			spindown_partition_suffix_is_valid "$spindown_source_suffix" && return 0
			;;
		"$spindown_mount_device_root"/*) ;;
		*) return 1 ;;
	esac

	# Only symlink mount sources need identity resolution. Direct /dev nodes
	# naming another disk are conclusively unrelated; do not turn a missing
	# synthetic test node or stale direct path into an UNKNOWN inventory.
	[ -L "$spindown_mount_source" ] || return 1
	spindown_source_identity=$(stat -L -c '%F:%t:%T' "$spindown_mount_source" 2>/dev/null) || return 2
	case "$spindown_source_identity" in
		"block special file:"*) ;;
		*) return 1 ;;
	esac

	case "$spindown_mount_device" in
		mmcblk[0-9]*) set -- "$spindown_mount_device_root/$spindown_mount_device" "$spindown_mount_device_root/$spindown_mount_device"p[1-9]* ;;
		*) set -- "$spindown_mount_device_root/$spindown_mount_device" "$spindown_mount_device_root/$spindown_mount_device"[1-9]* "$spindown_mount_device_root/$spindown_mount_device"p[1-9]* ;;
	esac
	for spindown_candidate do
		[ -e "$spindown_candidate" ] || continue
		spindown_candidate_name=${spindown_candidate#"$spindown_mount_device_root"/}
		case "$spindown_candidate_name" in
			"$spindown_mount_device") ;;
			"$spindown_mount_device"*)
				spindown_candidate_suffix=${spindown_candidate_name#"$spindown_mount_device"}
				case "$spindown_mount_device" in
					mmcblk[0-9]*)
						case "$spindown_candidate_suffix" in p[1-9]*) spindown_candidate_suffix=${spindown_candidate_suffix#p} ;; *) continue ;; esac
						;;
					*) ;;
				esac
				case "$spindown_candidate_suffix" in
					p[1-9]*) spindown_candidate_suffix=${spindown_candidate_suffix#p} ;;
				esac
				spindown_partition_suffix_is_valid "$spindown_candidate_suffix" || continue
				;;
			*) continue ;;
		esac
		spindown_candidate_identity=$(stat -L -c '%F:%t:%T' "$spindown_candidate" 2>/dev/null) || return 2
		[ "$spindown_candidate_identity" = "$spindown_source_identity" ] && return 0
	done
	return 1
}

# Return 0 when the disk or one of its partitions is mounted, 1 only after a
# complete mount-table read proves it is absent, and 2 on any incomplete read.
# The optional device-root parameter allows alias resolution to be regression
# tested against a temporary /dev tree; production callers use /dev.
spindown_mount_status() {
	spindown_device=$1
	spindown_mounts_file=$2
	spindown_device_root=${3:-/dev}

	if [ -z "$spindown_device" ] || [ -z "$spindown_mounts_file" ] ||
	   [ -z "$spindown_device_root" ] || [ ! -r "$spindown_mounts_file" ]; then
		return 2
	fi
	if spindown_mount_snapshot=$(cat "$spindown_mounts_file" && printf '.'); then
		case "$spindown_mount_snapshot" in
			*.) spindown_mount_snapshot=${spindown_mount_snapshot%.} ;;
			*) return 2 ;;
		esac
	else
		return 2
	fi
	# Command substitution normally strips trailing newlines. Preserve one
	# sentinel byte above so an unterminated final /proc/mounts record is UNKNOWN.
	case "$spindown_mount_snapshot" in
		*'
') ;;
		*) return 2 ;;
	esac

	if ! spindown_mount_sources=$(printf '%s' "$spindown_mount_snapshot" | awk -v root="$spindown_device_root" '
NF == 0 { invalid = 1; next }
NF != 6 || $1 == "" || $2 == "" || $3 == "" ||
    $4 == "" || $5 !~ /^[0-9]+$/ || $6 !~ /^[0-9]+$/ {
	invalid = 1
	next
}
{
	records++
	if (index($1, root "/") == 1)
		print $1
}
END {
	if (invalid || records == 0)
		exit 2
}'); then
		return 2
	fi

	while IFS= read -r spindown_mount_source; do
		[ -n "$spindown_mount_source" ] || continue
		spindown_mount_source_matches_device "$spindown_mount_source" "$spindown_device" "$spindown_device_root"
		spindown_source_status=$?
		case "$spindown_source_status" in
			0) return 0 ;;
			1) ;;
			*) return 2 ;;
		esac
	done <<EOF_SPINDOWN_MOUNT_SOURCES
$spindown_mount_sources
EOF_SPINDOWN_MOUNT_SOURCES
	return 1
}

# Return 0 for an active swap partition, 1 when a complete /proc/swaps
# inventory proves it is inactive, and 2 when the inventory is unknown.
spindown_swap_status() {
	spindown_device=$1
	spindown_swaps_file=$2
	spindown_device_root=${3:-/dev}

	if [ -z "$spindown_device" ] || [ -z "$spindown_swaps_file" ] ||
	   [ -z "$spindown_device_root" ] || [ ! -r "$spindown_swaps_file" ]; then
		return 2
	fi
	if spindown_swap_snapshot=$(cat "$spindown_swaps_file" && printf '.'); then
		case "$spindown_swap_snapshot" in
			*.) spindown_swap_snapshot=${spindown_swap_snapshot%.} ;;
			*) return 2 ;;
		esac
	else
		return 2
	fi
	case "$spindown_swap_snapshot" in
		*'
') ;;
		*) return 2 ;;
	esac

	if ! spindown_swap_sources=$(printf '%s' "$spindown_swap_snapshot" | awk '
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
	if ($2 == "partition")
		print $1
}
END {
	if (NR == 0 || invalid)
		exit 2
}'); then
		return 2
	fi

	while IFS= read -r spindown_swap_source; do
		[ -n "$spindown_swap_source" ] || continue
		spindown_mount_source_matches_device "$spindown_swap_source" "$spindown_device" "$spindown_device_root"
		spindown_swap_source_status=$?
		case "$spindown_swap_source_status" in
			0) return 0 ;;
			1) ;;
			*) return 2 ;;
		esac
	done <<EOF_SPINDOWN_SWAP_SOURCES
$spindown_swap_sources
EOF_SPINDOWN_SWAP_SOURCES

	return 1
}

# Refuse to spin down a mounted disk or any of its partitions.
spindown_mount_status "$1" /proc/mounts
mount_status=$?
case "$mount_status" in
	0) exit 1 ;; # mounted; do not spin down
	1) ;;        # full read succeeded and no matching mount exists
	*) exit 1 ;; # cannot prove the disk is unused
esac

# /proc/mounts does not list active swap partitions.
spindown_swap_status "$1" /proc/swaps
swap_status=$?
case "$swap_status" in
	0) exit 1 ;; # active swap; do not spin down
	1) ;;        # complete swap inventory confirms no active partition
	*) exit 1 ;; # cannot prove the disk has no active swap
esac

if [ ! -r "/sys/block/$1/removable" ]; then
	logger -t "Storage" "cannot verify removable state for /dev/$1"
	exit 1
fi
if ! dev_removable=$(cat "/sys/block/$1/removable" 2>/dev/null); then
	logger -t "Storage" "cannot read removable state for /dev/$1"
	exit 1
fi
case "$dev_removable" in
	0) ;;
	1) exit 0 ;; # Removable media is intentionally not spun down here.
	*)
		logger -t "Storage" "invalid removable state for /dev/$1: $dev_removable"
		exit 1
		;;
esac

if /sbin/hdparm -y "/dev/$1"; then
	exit 0
else
	hdparm_status=$?
	logger -t "Storage" "hdparm failed for /dev/$1 (status=$hdparm_status)"
	exit "$hdparm_status"
fi
