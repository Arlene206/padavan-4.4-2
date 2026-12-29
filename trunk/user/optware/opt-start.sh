#!/bin/sh

self_name="opt-start.sh"

. /sbin/optware_lifecycle_lock.sh || exit 1

if ! optw_enable=$(optware_lifecycle_read_enable_mode); then
	logger -t "${self_name}" "cannot read optw_enable from NVRAM; refusing startup"
	exit 1
fi
[ "$optw_enable" != "1" -a "$optw_enable" != "2" ] && exit 0
if ! optware_lifecycle_lock_acquire; then
	logger -t "${self_name}" "cannot acquire Optware lifecycle lock; refusing startup"
	exit 1
fi

# Recheck configuration and mount state after entering the lifecycle critical section.
if ! optw_enable=$(optware_lifecycle_read_enable_mode); then
	logger -t "${self_name}" "cannot re-read optw_enable from NVRAM; refusing startup"
	optware_lifecycle_lock_release
	exit 1
fi
if [ "$optw_enable" != "1" -a "$optw_enable" != "2" ]; then
	optware_lifecycle_lock_release
	exit 0
fi
if optware_mount_state=$(optware_lifecycle_mount_state "/opt" "/proc/mounts"); then
	case "$optware_mount_state" in
		mounted)
			;;
		absent)
			optware_lifecycle_lock_release
			exit 0
			;;
		*)
			logger -t "$self_name" "unexpected /opt mount state [$optware_mount_state]; refusing startup"
			optware_lifecycle_lock_release
			exit 1
			;;
	esac
else
	mount_state_status=$?
	logger -t "$self_name" "cannot read a complete /proc/mounts inventory (status=$mount_state_status); refusing startup"
	optware_lifecycle_lock_release
	exit 1
fi

logger -t "${self_name}" "call /opt/etc/init.d"

# extend path to /opt
export PATH=/opt/sbin:/opt/bin:/usr/sbin:/usr/bin:/sbin:/bin

# Revalidate all /opt ancestors because removable media can change after mount.
# Start services in order and undo partial startup if any hook fails.
if ! optware_lifecycle_run_services_checked /opt /opt/etc/init.d start; then
	logger -t "${self_name}" "Optware service startup failed; see hook and rollback errors"
	optware_lifecycle_lock_release
	exit 1
fi

# install and update ipkg/opkg in background
if [ "$optw_enable" == "1" ] ; then
	if [ ! -f /opt/bin/ipkg ] ; then
		if [ -f /opt/bin/opkg ] ; then
			logger -t "Optware:" "WARNING! Entware detected (/opt). Please remove Entware first!"
			optware_lifecycle_lock_release
			exit 0
		fi
		if ! optware_lifecycle_run_package_updater /usr/bin/opt-ipkg-upd.sh; then
			logger -t "opt-start.sh" "legacy Optware package bootstrap/update failed"
			optware_lifecycle_lock_release
			exit 1
		fi
	fi
elif [ "$optw_enable" == "2" ] ; then
	if [ -f /opt/bin/ipkg ] ; then
		logger -t "Entware:" "WARNING! Optware detected (/opt). Please remove Optware first!"
		optware_lifecycle_lock_release
		exit 0
	fi
	# The updater validates an already-installed opkg/configuration and exits
	# without network access; do not let the existence check bypass that gate.
	if ! optware_lifecycle_run_package_updater /usr/bin/opt-opkg-upd.sh; then
		logger -t "opt-start.sh" "Entware package bootstrap/update failed"
		optware_lifecycle_lock_release
		exit 1
	fi
fi

optware_lifecycle_lock_release
exit 0
