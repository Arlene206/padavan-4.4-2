#ifndef STORAGE_HOTPLUG_RESTORE_POLICY_H
#define STORAGE_HOTPLUG_RESTORE_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <string.h>

typedef int (*storage_hotplug_restore_device_fn)(const char *device_name,
						 void *context);

/* Only restore a partition which was mounted or active as swap pre-eject. */
static inline int
storage_hotplug_partition_was_active(const char *mount_point, int swapon)
{
	if (swapon != 0 && swapon != 1) {
		errno = EINVAL;
		return -1;
	}
	return ((mount_point && *mount_point) || swapon == 1) ? 1 : 0;
}

/*
 * automount.sh deliberately returns nonzero for swap devices even when
 * swapon succeeded. Accept that mdev result only after a fresh inventory
 * confirms that a device marked as swap before eject is active again.
 */
static inline int
storage_hotplug_restore_add_status(int add_status, int was_active_swap,
				   int swap_is_active)
{
	if ((was_active_swap != 0 && was_active_swap != 1) ||
	    (swap_is_active != 0 && swap_is_active != 1)) {
		errno = EINVAL;
		return -1;
	}
	if (add_status == 0 || (was_active_swap && swap_is_active)) {
		errno = 0;
		return 0;
	}
	if (errno <= 0)
		errno = EIO;
	return -1;
}

/*
 * Reuse the normal mdev ADD path after a firmware-update abort. Child
 * partitions are restored only when their pre-eject snapshot was active.
 * The whole-device node is used only when it itself was active.
 */
static inline int
storage_hotplug_restore_disk_devices(
	const char *whole_device, const char *const *partition_devices,
	size_t partition_count, int whole_device_was_active,
	storage_hotplug_restore_device_fn restore_device, void *context)
{
	size_t i;
	int status, first_error = 0;

	if (!whole_device || !*whole_device || !restore_device ||
	    (whole_device_was_active != 0 && whole_device_was_active != 1) ||
	    (partition_count != 0 && !partition_devices)) {
		errno = EINVAL;
		return -1;
	}

	if (partition_count == 0) {
		if (!whole_device_was_active) {
			errno = 0;
			return 0;
		}
		errno = 0;
		status = restore_device(whole_device, context);
		if (status != 0) {
			errno = errno > 0 ? errno : EIO;
			return -1;
		}
		errno = 0;
		return 0;
	}

	/* Attempt every valid partition while preserving the first failure. */
	for (i = 0; i < partition_count; ++i) {
		if (!partition_devices[i] || !*partition_devices[i] ||
		    strcmp(partition_devices[i], whole_device) == 0) {
			if (first_error == 0)
				first_error = EINVAL;
			continue;
		}

		errno = 0;
		status = restore_device(partition_devices[i], context);
		if (status != 0 && first_error == 0)
			first_error = errno > 0 ? errno : EIO;
	}

	if (first_error != 0) {
		errno = first_error;
		return -1;
	}
	errno = 0;
	return 0;
}

#endif /* STORAGE_HOTPLUG_RESTORE_POLICY_H */
