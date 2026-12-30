#ifndef STORAGE_HOTPLUG_RESTORE_POLICY_H
#define STORAGE_HOTPLUG_RESTORE_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <string.h>

typedef int (*storage_hotplug_restore_device_fn)(const char *device_name,
						 void *context);

/*
 * Match the original disk object, not just a reusable /dev node and USB
 * port. Vendor/model are the strongest per-device descriptors retained by
 * disk_info_t; at least one must be available to exclude a same-slot replacement.
 *
 * Return 1 for the same disk, 0 for a different disk, and -1 when identity
 * data is incomplete for a candidate occupying the original device slot.
 */
typedef struct storage_hotplug_disk_identity {
	const char *device;
	const char *vendor;
	const char *model;
	unsigned int port_root;
	unsigned int major;
	unsigned int minor;
	unsigned long long size_in_kilobytes;
	const char *identity;
} storage_hotplug_disk_identity_t;

static inline int
storage_hotplug_snapshot_disk_identity_status(
	const storage_hotplug_disk_identity_t *snapshot,
	const storage_hotplug_disk_identity_t *current)
{
	if (!snapshot || !current || !snapshot->device || !*snapshot->device ||
	    !current->device || !*current->device) {
		errno = EINVAL;
		return -1;
	}

	if (strcmp(snapshot->device, current->device) != 0 ||
	    snapshot->port_root != current->port_root ||
	    snapshot->major != current->major ||
	    snapshot->minor != current->minor ||
	    snapshot->size_in_kilobytes != current->size_in_kilobytes)
		return 0;

	/*
	 * A matching path, slot, capacity and model cannot distinguish two
	 * identical replacement disks. If either inventory exposes a stable
	 * serial/CID/WWID, require the other inventory to expose the same value.
	 */
	{
		const char *snapshot_identity = snapshot->identity ? snapshot->identity : "";
		const char *current_identity = current->identity ? current->identity : "";

		if (!!*snapshot_identity != !!*current_identity) {
			errno = EIO;
			return -1;
		}
		if (*snapshot_identity && strcmp(snapshot_identity, current_identity) != 0)
			return 0;
	}

	{
		const char *snapshot_vendor = snapshot->vendor ? snapshot->vendor : "";
		const char *current_vendor = current->vendor ? current->vendor : "";
		const char *snapshot_model = snapshot->model ? snapshot->model : "";
		const char *current_model = current->model ? current->model : "";

		if ((!*snapshot_vendor && !*snapshot_model) ||
		    (!*current_vendor && !*current_model)) {
			errno = EIO;
			return -1;
		}

		return strcmp(snapshot_vendor, current_vendor) == 0 &&
		       strcmp(snapshot_model, current_model) == 0;
	}
}

/*
 * A fresh inventory used during rollback must still describe the disk from
 * the pre-eject snapshot. A reused /dev name is not proof of device identity.
 */
static inline int
storage_hotplug_restore_disk_identity_confirmed(
	const storage_hotplug_disk_identity_t *snapshot,
	const storage_hotplug_disk_identity_t *current)
{
	int status = storage_hotplug_snapshot_disk_identity_status(
		snapshot, current);

	if (status > 0) {
		errno = 0;
		return 0;
	}
	if (status == 0)
		errno = ESTALE;
	return -1;
}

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

/* Re-run ADD only for a pre-eject target which is inactive in the fresh view. */
static inline int
storage_hotplug_restore_target_needed(int snapshot_active, int current_active)
{
	if ((snapshot_active != 0 && snapshot_active != 1) ||
	    (current_active != 0 && current_active != 1)) {
		errno = EINVAL;
		return -1;
	}
	return snapshot_active && !current_active;
}

/*
 * A zero mdev ADD status is not proof that a previously active target was
 * restored: whole-disk ADD deliberately skips mounting when partitions exist.
 * Require the fresh inventory to confirm the mount or swap state.
 */
static inline int
storage_hotplug_restore_confirmed_add_status(int target_is_active)
{
	if (target_is_active != 0 && target_is_active != 1) {
		errno = EINVAL;
		return -1;
	}
	if (!target_is_active) {
		errno = EIO;
		return -1;
	}
	errno = 0;
	return 0;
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
 * Once the same disk is matched to the snapshot, each pre-eject active child
 * must remain visible in its checked current inventory.
 */
typedef int (*storage_hotplug_partition_present_fn)(const char *device_name,
						    void *context);

static inline int
storage_hotplug_restore_snapshot_partitions_present(
	const char *const *partition_devices, size_t partition_count,
	storage_hotplug_partition_present_fn is_present, void *context)
{
	size_t i;
	int status;

	if ((partition_count && !partition_devices) || !is_present) {
		errno = EINVAL;
		return -1;
	}
	for (i = 0; i < partition_count; ++i) {
		if (!partition_devices[i] || !*partition_devices[i]) {
			errno = EINVAL;
			return -1;
		}
		status = is_present(partition_devices[i], context);
		if (status < 0) {
			if (!errno)
				errno = EIO;
			return -1;
		}
		if (!status) {
			errno = EIO;
			return -1;
		}
		if (status != 1) {
			errno = EINVAL;
			return -1;
		}
	}
	errno = 0;
	return 0;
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

	/*
	 * The whole-disk node and its partitions are independent mount/swap
	 * targets. Restore the whole node when it was active, even when one or
	 * more child partitions also need restoration.
	 */
	if (whole_device_was_active) {
		errno = 0;
		status = restore_device(whole_device, context);
		if (status != 0)
			first_error = errno > 0 ? errno : EIO;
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
