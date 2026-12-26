#ifndef STORAGE_HOTPLUG_RESTORE_POLICY_H
#define STORAGE_HOTPLUG_RESTORE_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <string.h>

typedef int (*storage_hotplug_restore_device_fn)(const char *device_name,
						 void *context);

/*
 * Reuse the normal mdev ADD path after a firmware-update abort. A disk with
 * partition records is restored partition-by-partition; a disk with no
 * partition records is restored through its whole-device node.
 */
static inline int
storage_hotplug_restore_disk_devices(
	const char *whole_device, const char *const *partition_devices,
	size_t partition_count,
	storage_hotplug_restore_device_fn restore_device, void *context)
{
	size_t i;
	int status, first_error = 0;

	if (!whole_device || !*whole_device || !restore_device ||
	    (partition_count != 0 && !partition_devices)) {
		errno = EINVAL;
		return -1;
	}

	if (partition_count == 0) {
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
