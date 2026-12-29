#!/bin/sh

self_name="opt-umount.sh"

# check params
[ -z "$1" ] || [ -z "$2" ] && exit 1

. /sbin/optware_lifecycle_lock.sh || exit 1
if ! optware_lifecycle_lock_try_acquire; then
	logger -t "${self_name}" "Optware lifecycle is busy; refusing unmount so storage remains attached"
	exit 1
fi

# Complete a previously interrupted teardown after /opt has already been
# detached. Only repair the exact managed home link; never replace a user link.
optware_recover_unmounted_host_links()
{
	local home_link=${1:-/home/admin}
	local home_target=${2:-/home/root}
	local localtime_link=${3:-/etc/localtime}
	local home_link_tmp
	local home_link_tmp_suffix=0
	local current_home_target

	if [ -L "$home_link" ]; then
		if ! current_home_target=$(readlink "$home_link"); then
			logger -t "$self_name" "cannot inspect host home link during Optware recovery [$home_link]"
			return 1
		fi
		if [ "$current_home_target" = "/opt/home/admin" ]; then
			home_link_tmp="${home_link}.optware-restore"
			while [ -e "$home_link_tmp" ] || [ -L "$home_link_tmp" ]; do
				home_link_tmp_suffix=$((home_link_tmp_suffix + 1))
				if [ "$home_link_tmp_suffix" -gt 100 ]; then
					logger -t "$self_name" "too many stale Optware home-link recovery stages for [$home_link]"
					return 1
				fi
				home_link_tmp="${home_link}.optware-restore.${home_link_tmp_suffix}"
			done
			if ! ln -s "$home_target" "$home_link_tmp"; then
				logger -t "$self_name" "cannot stage stale Optware home-link recovery [$home_link_tmp]"
				return 1
			fi
			if ! mv -fT "$home_link_tmp" "$home_link"; then
				if ! rm -f "$home_link_tmp"; then
					logger -t "$self_name" "cannot remove failed Optware home-link recovery stage [$home_link_tmp]"
				fi
				logger -t "$self_name" "cannot restore stale Optware home link [$home_link]"
				return 1
			fi
		fi
	fi

	# This is a no-op without a persisted backup/absence marker, and completes
	# a failed localtime restore when the previous unmount already succeeded.
	if ! optware_lifecycle_restore_host_localtime "$localtime_link"; then
		logger -t "$self_name" "cannot restore pending host localtime after /opt unmount [$localtime_link]"
		return 1
	fi
	return 0
}

# Recheck /opt while holding the same lock as opt-start.sh. Use the
# complete procfs inventory so UNKNOWN is never confused with an absent mount.
if optware_mount_state=$(optware_lifecycle_mount_state /opt /proc/mounts); then
	:
else
	mount_state_status=$?
	logger -t "$self_name" "cannot read a complete /proc/mounts inventory (status=$mount_state_status); refusing teardown"
	optware_lifecycle_lock_release
	exit 1
fi

case "$optware_mount_state" in
	absent)
		if ! optware_recover_unmounted_host_links; then
			logger -t "$self_name" "cannot finish Optware host-link recovery after /opt unmount; refusing storage detach"
			optware_lifecycle_lock_release
			exit 1
		fi
		optware_lifecycle_lock_release
		exit 0
		;;
	mounted)
		;;
	*)
		logger -t "$self_name" "unexpected /opt mount state [$optware_mount_state]; refusing teardown"
		optware_lifecycle_lock_release
		exit 1
		;;
esac

# Only the exact device+mountpoint row owns the Optware teardown. A
# substring match could mistake /dev/sda10 for /dev/sda1 and stop services
# while the actual /opt filesystem belongs to a different partition.
if optware_lifecycle_mount_matches "$1" "$2" /proc/mounts; then
	:
else
	mount_match_status=$?
	if [ "$mount_match_status" -eq 1 ]; then
		optware_lifecycle_lock_release
		exit 0
	fi
	logger -t "$self_name" "cannot verify exact /opt mount owner for [$1] [$2]; refusing teardown"
	optware_lifecycle_lock_release
	exit 1
fi

logger -t "${self_name}" "started [$@]"

# Package managers are shell scripts, so their process comm is "sh";
# killall ipkg/opkg does not reliably find these command lines. Refuse to
# detach /opt while a script/update client is active or its inventory unknown.
. /usr/lib/process_lifecycle.sh || {
	logger -t "$self_name" "cannot load shared process lifecycle checks; refusing unmount"
	optware_lifecycle_lock_release
	exit 1
}

optware_lifecycle_check_package_clients()
{
	for package_pattern in \
		'(^|[[:space:]])/usr/bin/ipkg[.]sh([[:space:]]|$)' \
		'(^|[[:space:]])/usr/bin/opkg[.]sh([[:space:]]|$)' \
		'(^|[[:space:]])/usr/bin/opt-ipkg-upd[.]sh([[:space:]]|$)' \
		'(^|[[:space:]])/usr/bin/opt-opkg-upd[.]sh([[:space:]]|$)'; do
		if pl_process_pattern_state "$package_pattern"; then
			logger -t "$self_name" "package manager is still active; refusing unmount: $package_pattern"
			return 1
		else
			package_pattern_status=$?
			if [ "$package_pattern_status" -ne 1 ]; then
				logger -t "$self_name" "cannot verify package manager state; refusing unmount: $package_pattern"
				return 1
			fi
		fi
	done

	# The script wrappers must be absent before stopping any remaining binaries.
	for package_binary in ipkg opkg mc; do
		if ! pl_stop_named "$package_binary" 5 2; then
			logger -t "$self_name" "package client did not stop cleanly: $package_binary"
			return 1
		fi
	done
	return 0
}

if ! optware_lifecycle_check_package_clients; then
	logger -t "$self_name" "package clients are active or process inventory is unknown; refusing /opt teardown"
	optware_lifecycle_lock_release
	exit 1
fi

# Stop every service even if one fails, but do not detach /opt unless all
# service stop hooks succeeded. The storage caller will retain the mount and
# retry later when the external service failure is corrected.
# Revalidate /opt/etc/init.d and every ancestor at teardown time. A
# replacement symlink must not redirect root-run stop hooks into the host tree.
if ! optware_lifecycle_run_services_checked /opt /opt/etc/init.d stop; then
	logger -t "${self_name}" "Optware service directory is missing or one or more services could not be stopped; refusing unmount"
	optware_lifecycle_lock_release
	exit 1
fi

if ! optware_lifecycle_check_package_clients; then
	logger -t "${self_name}" "package client appeared while stopping services; refusing swapoff and unmount"
	optware_lifecycle_lock_release
	exit 1
fi

# Do not change home/localtime or unmount /opt until swap release is
# confirmed from a complete /proc/swaps inventory.
if ! optware_lifecycle_swapoff_file /opt/.swap; then
	logger -t "${self_name}" "cannot confirm /opt/.swap is inactive; refusing cleanup and unmount"
	optware_lifecycle_lock_release
	exit 1
fi

# Keep host links pointed at the mounted Optware tree until unmount has
# succeeded. The storage caller may retry after a busy/failed unmount, and
# changing these links early would leave a still-mounted filesystem unusable.
# This helper is deliberately called only after optware_lifecycle_umount_opt.
optware_restore_host_links()
{
	local home_link=${1:-/home/admin}
	local home_target=${2:-/home/root}
	local localtime_link=${3:-/etc/localtime}

	local home_link_tmp="${home_link}.optware-restore.$$"

	# Build the replacement beside the destination, then rename it over the
	# old link. A failed ln/mv leaves the original host link in place.
	if ! ln -s "$home_target" "$home_link_tmp"; then
		logger -t "$self_name" "cannot stage Optware home link [$home_link_tmp]"
		return 1
	fi
	if ! mv -fT "$home_link_tmp" "$home_link"; then
		if ! rm -f "$home_link_tmp"; then
			logger -t "$self_name" "cannot remove temporary Optware home link [$home_link_tmp]"
		fi
		logger -t "$self_name" "cannot atomically restore home link [$home_link]"
		return 1
	fi
	if ! optware_lifecycle_restore_host_localtime "$localtime_link"; then
		logger -t "$self_name" "cannot restore original host localtime [$localtime_link]"
		return 1
	fi
	return 0
}

# flush buffers
sync

if ! optware_lifecycle_check_package_clients; then
	logger -t "${self_name}" "package client appeared during swap release; refusing /opt unmount"
	optware_lifecycle_lock_release
	exit 1
fi

# unbinding; return failure if both attempts fail so the C storage caller
# cannot proceed to detach a still-mounted /opt filesystem.
if ! optware_lifecycle_umount_opt; then
	optware_lifecycle_lock_release
	exit 1
fi

# Restore host paths only after /opt is confirmed detached. If a host-link
# operation fails, report it rather than silently claiming teardown success.
if ! optware_restore_host_links; then
	logger -t "$self_name" "Optware is unmounted but host-link restoration failed"
	optware_lifecycle_lock_release
	exit 1
fi

optware_lifecycle_lock_release
exit 0
