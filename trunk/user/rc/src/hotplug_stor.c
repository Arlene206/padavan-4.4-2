/*
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of
 * the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston,
 * MA 02111-1307 USA
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <string.h>
#include <limits.h>
#include <dirent.h>
#include <errno.h>
#include <signal.h>

#include <dev_info.h>
#include <disk_initial.h>

#include "rc.h"
#include "hotplug_action_policy.h"
#include "storage_operation_lock.h"
#include "storage_partition_probe.h"
#include "storage_hotplug_name_policy.h"
#include "storage_hotplug_notify_policy.h"
#include "storage_hotplug_restore_policy.h"

static int
storage_hotplug_notify_once(const char *event_name, void *context)
{
	(void)context;
	errno = 0;
	return notify_rc_status(event_name);
}


static int
storage_hotplug_schedule_retry(const char *event_name, void *context)
{
	(void)context;
	errno = 0;
	return rc_notify_schedule_deferred_hotplug_retry(event_name);
}


static int
queue_storage_hotplug_notification(const char *device_name, const char *event_name)
{
	storage_hotplug_notification_result_t result;
	int status, saved_errno;

	result.initial_status = 0;
	result.retry_status = 0;
	result.retry_attempted = 0;
	status = storage_hotplug_notify_with_retry(
		event_name, storage_hotplug_notify_once,
		storage_hotplug_schedule_retry, NULL, &result);
	if (result.retry_attempted) {
		if (result.retry_status == 0) {
			logmessage("Storage",
				   "initial %s notification queue failed for %s (status %d); deferred retry accepted",
				   event_name, device_name ? device_name : "(unknown)",
				   result.initial_status);
		} else {
			saved_errno = errno ? errno : EIO;
			logmessage("Storage",
				   "cannot queue %s notification for %s (initial status %d, retry status %d, errno %d)",
				   event_name, device_name ? device_name : "(unknown)",
				   result.initial_status, result.retry_status, saved_errno);
			errno = saved_errno;
		}
	}

	return status;
}

/*
 * Firmware-abort rollback may need to restart storage applications even when
 * every pre-existing mount survived and no mdev ADD was required.
 */
static int
storage_hotplug_queue_restore_start(const char *event_name, void *context)
{
	(void)context;
	return queue_storage_hotplug_notification(
		"firmware-update abort rollback", event_name);
}



static int
report_device_swapoff(const char *device_name)
{
	int status, saved_errno;

	status = try_device_swapoff(device_name);
	if (status != 0) {
		saved_errno = errno ? errno : EIO;
		logmessage("Storage", "could not verify or disable swap for removed device %s (status %d, errno %d)",
			   device_name ? device_name : "(unknown)", status, saved_errno);
		errno = saved_errno;
	}

	return status;
}


static int
check_root_partition(const char *devname, int is_mmc)
{
	FILE *procpt;
	int result;

	if (!storage_disk_name_is_valid(devname, is_mmc))
		return -1;

	procpt = fopen(PROC_PARTITIONS_FILE, "r");
	if (!procpt)
		return -1;

	result = storage_disk_has_partitions(procpt, devname, is_mmc);
	if (fclose(procpt) != 0 && result == 0)
		return -1;

	return result;
}

#if defined (USE_STORAGE)
struct storage_hotplug_restore_context {
	int is_mmc;
	const disk_info_t *snapshot_disk;
};

static int
storage_hotplug_find_snapshot_disk(const disk_info_t *snapshot_disks,
				   const disk_info_t *current_disk,
				   const disk_info_t **snapshot_disk_out)
{
	storage_hotplug_disk_identity_t snapshot_identity;
	storage_hotplug_disk_identity_t current_identity;
	const disk_info_t *snapshot_disk;
	int identity_status;

	if (!current_disk || !snapshot_disk_out) {
		errno = EINVAL;
		return -1;
	}
	*snapshot_disk_out = NULL;

	current_identity.device = current_disk->device;
	current_identity.vendor = current_disk->vendor;
	current_identity.model = current_disk->model;
	current_identity.identity = current_disk->identity;
	current_identity.port_root = current_disk->port_root;
	current_identity.major = current_disk->major;
	current_identity.minor = current_disk->minor;
	current_identity.size_in_kilobytes = current_disk->size_in_kilobytes;

	for (snapshot_disk = snapshot_disks; snapshot_disk;
	     snapshot_disk = snapshot_disk->next) {
		snapshot_identity.device = snapshot_disk->device;
		snapshot_identity.vendor = snapshot_disk->vendor;
		snapshot_identity.model = snapshot_disk->model;
		snapshot_identity.identity = snapshot_disk->identity;
		snapshot_identity.port_root = snapshot_disk->port_root;
		snapshot_identity.major = snapshot_disk->major;
		snapshot_identity.minor = snapshot_disk->minor;
		snapshot_identity.size_in_kilobytes = snapshot_disk->size_in_kilobytes;
		identity_status = storage_hotplug_snapshot_disk_identity_status(
			&snapshot_identity, &current_identity);
		if (identity_status < 0)
			return -1;
		if (identity_status > 0) {
			*snapshot_disk_out = snapshot_disk;
			errno = 0;
			return 1;
		}
	}
	errno = 0;
	return 0;
}

static int
storage_hotplug_snapshot_device_was_active(const disk_info_t *snapshot_disk,
					   const char *device_name)
{
	const partition_info_t *partition;

	if (!snapshot_disk || !device_name || !*device_name)
		return 0;

	for (partition = snapshot_disk->partitions; partition;
	     partition = partition->next) {
		if (!partition->device ||
		    strcmp(partition->device, device_name) != 0)
			continue;
		return storage_hotplug_partition_was_active(
			partition->mount_point, partition->swapon);
	}
	return 0;
}

static int
storage_hotplug_snapshot_device_was_swap(const disk_info_t *snapshot_disk,
					 const char *device_name)
{
	const partition_info_t *partition;

	if (!snapshot_disk || !device_name || !*device_name)
		return 0;
	for (partition = snapshot_disk->partitions; partition;
	     partition = partition->next) {
		if (!partition->device ||
		    strcmp(partition->device, device_name) != 0)
			continue;
		if (partition->swapon != 0 && partition->swapon != 1) {
			errno = EINVAL;
			return -1;
		}
		return partition->swapon;
	}
	return 0;
}

static int
storage_hotplug_current_disk_identity_confirmed(
	const disk_info_t *snapshot_disk, const disk_info_t *current_disk)
{
	storage_hotplug_disk_identity_t snapshot_identity;
	storage_hotplug_disk_identity_t current_identity;

	if (!snapshot_disk || !current_disk) {
		errno = EINVAL;
		return -1;
	}

	snapshot_identity.device = snapshot_disk->device;
	snapshot_identity.vendor = snapshot_disk->vendor;
	snapshot_identity.model = snapshot_disk->model;
	snapshot_identity.identity = snapshot_disk->identity;
	snapshot_identity.port_root = snapshot_disk->port_root;
	snapshot_identity.major = snapshot_disk->major;
	snapshot_identity.minor = snapshot_disk->minor;
	snapshot_identity.size_in_kilobytes = snapshot_disk->size_in_kilobytes;

	current_identity.device = current_disk->device;
	current_identity.vendor = current_disk->vendor;
	current_identity.model = current_disk->model;
	current_identity.identity = current_disk->identity;
	current_identity.port_root = current_disk->port_root;
	current_identity.major = current_disk->major;
	current_identity.minor = current_disk->minor;
	current_identity.size_in_kilobytes = current_disk->size_in_kilobytes;

	return storage_hotplug_restore_disk_identity_confirmed(
		&snapshot_identity, &current_identity);
}

/* Return 1/0 for active/inactive swap; -1 means inventory or identity is unknown. */
static int
storage_hotplug_current_device_is_swapon(
	const disk_info_t *snapshot_disk, const char *device_name)
{
	disk_info_t *disks_info = NULL, *disk;
	partition_info_t *partition;
	int active, saved_errno, disk_found = 0;

	if (!snapshot_disk || !snapshot_disk->device ||
	    !*snapshot_disk->device || !device_name || !*device_name) {
		errno = EINVAL;
		return -1;
	}
	if (read_disk_data_checked(&disks_info) != 0) {
		if (errno <= 0)
			errno = EIO;
		return -1;
	}

	for (disk = disks_info; disk; disk = disk->next) {
		if (!disk->device ||
		    strcmp(disk->device, snapshot_disk->device) != 0)
			continue;
		if (storage_hotplug_current_disk_identity_confirmed(
			    snapshot_disk, disk) != 0) {
			saved_errno = errno > 0 ? errno : EIO;
			free_disk_data(disks_info);
			errno = saved_errno;
			return -1;
		}
		disk_found = 1;
		for (partition = disk->partitions; partition;
		     partition = partition->next) {
			if (!partition->device) {
				free_disk_data(disks_info);
				errno = EIO;
				return -1;
			}
			if (strcmp(partition->device, device_name) != 0)
				continue;
			if (partition->swapon != 0 && partition->swapon != 1) {
				free_disk_data(disks_info);
				errno = EINVAL;
				return -1;
			}
			active = partition->swapon;
			free_disk_data(disks_info);
			errno = 0;
			return active;
		}
		break;
	}

	free_disk_data(disks_info);
	errno = disk_found ? EIO : ENODEV;
	return -1;
}

/*
 * Verify the effect of a successful mdev ADD against a fresh checked
 * inventory and the complete pre-eject disk identity. A reused /dev name
 * must not let a replacement disk satisfy the old mount/swap snapshot.
 *
 * An unmounted whole-disk node is omitted from disk_info->partitions by
 * create_partition(), so a present matching disk with no whole-device row
 * is an inactive target, not an unknown inventory.
 */
static int
storage_hotplug_current_device_is_active(
	const disk_info_t *snapshot_disk, const char *device_name)
{
	disk_info_t *disks_info = NULL, *disk;
	partition_info_t *partition;
	int disk_found = 0, whole_disk_found = 0, active, saved_errno;

	if (!snapshot_disk || !snapshot_disk->device ||
	    !*snapshot_disk->device || !device_name || !*device_name) {
		errno = EINVAL;
		return -1;
	}
	if (read_disk_data_checked(&disks_info) != 0) {
		if (errno <= 0)
			errno = EIO;
		return -1;
	}

	for (disk = disks_info; disk; disk = disk->next) {
		if (!disk->device ||
		    strcmp(disk->device, snapshot_disk->device) != 0)
			continue;
		if (storage_hotplug_current_disk_identity_confirmed(
			    snapshot_disk, disk) != 0) {
			saved_errno = errno > 0 ? errno : EIO;
			free_disk_data(disks_info);
			errno = saved_errno;
			return -1;
		}
		disk_found = 1;
		whole_disk_found = strcmp(disk->device, device_name) == 0;
		for (partition = disk->partitions; partition;
		     partition = partition->next) {
			if (!partition->device) {
				free_disk_data(disks_info);
				errno = EIO;
				return -1;
			}
			if (strcmp(partition->device, device_name) != 0)
				continue;
			active = storage_hotplug_partition_was_active(
				partition->mount_point, partition->swapon);
			saved_errno = errno;
			free_disk_data(disks_info);
			if (active < 0) {
				errno = saved_errno > 0 ? saved_errno : EIO;
				return -1;
			}
			errno = 0;
			return active;
		}
		break;
	}

	free_disk_data(disks_info);
	if (whole_disk_found) {
		errno = 0;
		return 0;
	}
	errno = disk_found ? EIO : ENODEV;
	return -1;
}

static int
storage_hotplug_restore_one_device(const char *device_name, void *context)
{
	struct storage_hotplug_restore_context *restore_context =
		(struct storage_hotplug_restore_context *)context;
	int status, was_active_swap, swap_is_active = 0, add_errno;
	int target_is_active, snapshot_was_active, restore_needed;

	if (!device_name || !*device_name || !restore_context) {
		errno = EINVAL;
		return -1;
	}

	snapshot_was_active = storage_hotplug_snapshot_device_was_active(
		restore_context->snapshot_disk, device_name);
	if (snapshot_was_active < 0)
		return -1;

	/* A partial eject may have left this target mounted/swapped already.
	 * Do not replay ADD: automount intentionally unmounts an owned target
	 * before mounting it, which would otherwise tear down a retained mount. */
	target_is_active = storage_hotplug_current_device_is_active(
		restore_context->snapshot_disk, device_name);
	if (target_is_active < 0) {
		/* A complete inventory can prove the removable target disappeared. */
		if (errno == ENODEV) {
			errno = 0;
			return 0;
		}
		return -1;
	}
	restore_needed = storage_hotplug_restore_target_needed(
		snapshot_was_active, target_is_active);
	if (restore_needed < 0)
		return -1;
	if (!restore_needed) {
		errno = 0;
		return 0;
	}

	errno = 0;
#if defined (USE_MMC_SUPPORT)
	if (restore_context->is_mmc) {
		char *argv[] = { "mdev_mmc", (char *)device_name, "add", NULL };
		status = mdev_mmc_main(3, argv);
	} else
#endif
#if defined (USE_BLK_DEV_SD)
	{
		char *argv[] = { "mdev_sd", (char *)device_name, "add", NULL };
		status = mdev_sd_main(3, argv);
	}
#else
	{
		errno = ENODEV;
		return -1;
	}
#endif
	if (status == 0) {
		target_is_active = storage_hotplug_current_device_is_active(
		restore_context->snapshot_disk, device_name);
		if (target_is_active < 0)
			return -1;
		return storage_hotplug_restore_confirmed_add_status(target_is_active);
	}
	add_errno = errno;
	was_active_swap = storage_hotplug_snapshot_device_was_swap(
		restore_context->snapshot_disk, device_name);
	if (was_active_swap < 0)
		return -1;
	if (was_active_swap) {
		swap_is_active = storage_hotplug_current_device_is_swapon(
			restore_context->snapshot_disk, device_name);
		if (swap_is_active < 0)
			return -1;
	}
	errno = add_errno;
	return storage_hotplug_restore_add_status(status, was_active_swap,
						  swap_is_active);
}

/*
 * The parent disk has already been matched to the snapshot by stable identity.
 * A missing child here is an incomplete current inventory.
 */
static int
storage_hotplug_restore_partition_is_present(const char *device_name,
					      void *context)
{
	const disk_info_t *disk = (const disk_info_t *)context;
	const partition_info_t *partition;

	if (!disk || !device_name || !*device_name) {
		errno = EINVAL;
		return -1;
	}
	for (partition = disk->partitions; partition; partition = partition->next) {
		if (!partition->device) {
			errno = EIO;
			return -1;
		}
		if (strcmp(partition->device, device_name) == 0) {
			errno = 0;
			return 1;
		}
	}
	errno = 0;
	return 0;
}

static int
storage_hotplug_restore_inventory_disk(disk_info_t *disk,
				       const disk_info_t *snapshot_disks)
{
	struct storage_hotplug_restore_context context;
	const disk_info_t *snapshot_disk;
	partition_info_t *partition;
	const char **partition_devices = NULL;
	size_t partition_count = 0, index = 0;
	int whole_device_active, device_active, status, saved_errno;

	if (!disk || !disk->device || !*disk->device) {
		errno = EINVAL;
		return -1;
	}
	status = storage_hotplug_find_snapshot_disk(
		snapshot_disks, disk, &snapshot_disk);
	if (status < 0)
		return -1;
	if (status == 0)
		return 0;

	whole_device_active = storage_hotplug_snapshot_device_was_active(
		snapshot_disk, disk->device);
	if (whole_device_active < 0)
		return -1;

	/*
	 * Build the restore set from the pre-eject snapshot. A child that was
	 * active then must not be silently omitted because it is absent now.
	 */
	for (partition = snapshot_disk->partitions; partition;
	     partition = partition->next) {
		if (!partition->device) {
			errno = EINVAL;
			return -1;
		}
		if (!strcmp(partition->device, disk->device))
			continue;
		device_active = storage_hotplug_partition_was_active(
			partition->mount_point, partition->swapon);
		if (device_active < 0)
			return -1;
		if (device_active)
			partition_count++;
	}
	if (partition_count > 0) {
		if (partition_count > (size_t)-1 / sizeof(*partition_devices)) {
			errno = EOVERFLOW;
			return -1;
		}
		partition_devices = malloc(partition_count * sizeof(*partition_devices));
		if (!partition_devices)
			return -1;
		for (partition = snapshot_disk->partitions; partition;
		     partition = partition->next) {
			if (!strcmp(partition->device, disk->device))
				continue;
			device_active = storage_hotplug_partition_was_active(
				partition->mount_point, partition->swapon);
			if (device_active > 0)
				partition_devices[index++] = partition->device;
		}
	}
	if (index != partition_count) {
		free(partition_devices);
		errno = EIO;
		return -1;
	}
	if (storage_hotplug_restore_snapshot_partitions_present(
		    partition_devices, partition_count,
		    storage_hotplug_restore_partition_is_present, disk) != 0) {
		saved_errno = errno ? errno : EIO;
		free(partition_devices);
		errno = saved_errno;
		return -1;
	}

	context.is_mmc = (disk->port_root == MMC_VIRT_PORT_ID);
	context.snapshot_disk = snapshot_disk;
	status = storage_hotplug_restore_disk_devices(
		disk->device, partition_devices, partition_count,
		whole_device_active, storage_hotplug_restore_one_device, &context);
	saved_errno = errno;
	free(partition_devices);
	errno = saved_errno;
	return status;
}

/*
 * A successful firmware-preparation eject unmounts devices but does not
 * physically detach them, so the kernel will not emit another ADD event.
 * Re-enter only the existing storage mdev ADD handlers on abort. Those
 * handlers own the per-device/storage locks and queue the normal PID 1
 * deferred service-start marker; a broad "mdev -s" scan would replay
 * unrelated printer/modem events.
 */
int
restore_storage_devices_after_firmware_update_abort(
	const disk_info_t *snapshot_disks)
{
	disk_info_t *disks_info = NULL, *disk;
	int result = 0, saved_errno = 0, status;

	if (read_disk_data_checked(&disks_info) != 0) {
		saved_errno = errno > 0 ? errno : EIO;
		logmessage("Storage",
			   "firmware update abort cannot read complete storage inventory (errno=%d)",
			   saved_errno);
		errno = saved_errno;
		return -1;
	}

	for (disk = disks_info; disk; disk = disk->next) {
		errno = 0;
		status = storage_hotplug_restore_inventory_disk(disk, snapshot_disks);
		if (status != 0) {
			int device_errno = errno > 0 ? errno : EIO;

			if (saved_errno == 0)
				saved_errno = device_errno;
			logmessage("Storage",
				   "firmware update abort could not restore storage disk %s (errno=%d)",
				   disk->device ? disk->device : "(unknown)", device_errno);
			result = -1;
		}
	}
	free_disk_data(disks_info);

	/*
	 * Successful target restoration does not always execute mdev ADD:
	 * partially-ejected devices can remain mounted/swapped and be skipped.
	 * Queue the normal PID 1 start event once the full inventory is restored.
	 */
	errno = saved_errno;
	status = storage_hotplug_notify_after_restore(
		result, "on_hotplug_mass_storage",
		storage_hotplug_queue_restore_start, NULL);
	if (result == 0 && status != 0) {
		saved_errno = errno > 0 ? errno : (status > 0 ? status : EIO);
		result = -1;
		logmessage("Storage",
			   "firmware update abort restored mounts but could not queue storage application restart (status=%d, errno=%d)",
			   status, saved_errno);
	}
	if (result != 0)
		errno = saved_errno > 0 ? saved_errno : EIO;
	else
		errno = 0;
	return result;
}
#endif

#if defined (USE_BLK_DEV_SD)
int
mdev_sd_main(int argc, char **argv)
{
	int isLock, storage_lock;
	int hotplug_action;
	int swapoff_status = 0;
	int mount_status = 0;
	int notification_status = 0;
	int root_partition_status = 0;
	int topology_status = 0;
	int share_name_status;
	int tune_status = 0;
	size_t len, disk_len;
	char share_name[32], disk_name[32];
	char *device_name, *action, *partno;

	if (argc != 3){
		printf("Usage: %s [device_name] [action]\n", argv[0]);
		return 1;
	}

	device_name = argv[1];
	action = argv[2];

	if (!storage_hotplug_device_name_is_valid(device_name, 0) ||
	    get_device_type_by_device(device_name) != DEVICE_TYPE_SCSI_DISK)
		return 1;

	// Check Lock.
	if ((isLock = file_lock(device_name)) == -1)
		return 1;

	storage_lock = storage_operation_lock_acquire(file_lock);
	if (storage_lock == -1) {
		file_unlock(isLock);
		return 1;
	}
	hotplug_action = get_hotplug_action(action);
	if (hotplug_action < 0) {
		logmessage("Storage", "ignoring invalid hotplug action '%s' for %s", action, device_name);
		topology_status = 1;
		goto out_unlock;
	}

	// If remove the device?
	if (hotplug_action == HOTPLUG_ACTION_REMOVE) {
		swapoff_status = report_device_swapoff(device_name);
		/* Only a canonical whole-disk node can trigger the global eject worker. */
		if (storage_disk_name_is_valid(device_name, 0))
			notification_status = queue_storage_hotplug_notification(device_name, "on_unplug_mass_storage");
		
		goto out_unlock;
	}

	len = strlen(device_name);
	if (len >= sizeof(disk_name) || strncmp(device_name, "sd", 2) != 0)
		goto out_unlock;

	disk_len = len;
	while (disk_len > 2 &&
	       device_name[disk_len - 1] >= '0' &&
	       device_name[disk_len - 1] <= '9')
		disk_len--;
	if (disk_len <= 2)
		goto out_unlock;

	memcpy(disk_name, device_name, disk_len);
	disk_name[disk_len] = '\0';
	/* Reject malformed disk prefixes before tuning or mounting a node. */
	if (!storage_disk_name_is_valid(disk_name, 0)) {
		logmessage("Storage", "invalid SCSI disk identity %s; refusing mount", device_name);
		topology_status = 1;
		goto out_unlock;
	}
	if (disk_len == len) {
		char *tune_argv[] = { "/sbin/hddtune.sh", disk_name, NULL };

		/* Whole disk: tune it and wait for partition-specific hotplug events. */
		tune_status = _eval(tune_argv, NULL, 0, NULL);
		if (tune_status != 0)
			logmessage("Storage", "disk tuning failed for %s (status %d); continuing storage mount",
				   disk_name, tune_status);
		root_partition_status = check_root_partition(disk_name, 0);
		if (root_partition_status < 0) {
			logmessage("Storage", "partition inventory is unknown for %s; refusing whole-device mount",
				   disk_name);
			topology_status = 1;
			goto out_unlock;
		}
		if (root_partition_status > 0)
			goto out_unlock;
		partno = "1";
	} else {
		partno = device_name + disk_len;
	}

	share_name_status = snprintf(share_name, sizeof(share_name),
				 "AiDisk_%s%s", disk_name + 2, partno);
	if (storage_hotplug_name_format_status(share_name_status,
					       sizeof(share_name)) != 0) {
		logmessage("Storage", "share name cannot be represented for %s (status %d); refusing mount",
			   device_name, share_name_status);
		topology_status = 1;
		goto out_unlock;
	}

	umask(0000);
	{
		char *mount_argv[] = { "/sbin/automount.sh", device_name, share_name, NULL };
		mount_status = _eval(mount_argv, NULL, 0, NULL);
		if (mount_status == 0)
			notification_status = queue_storage_hotplug_notification(device_name, "on_hotplug_mass_storage");
		else
			logmessage("Storage", "automount helper failed for %s (status %d)",
				   device_name, mount_status);
	}

out_unlock:
	file_unlock(storage_lock);
	file_unlock(isLock);

	return storage_hotplug_completion_status(
		(swapoff_status != 0 || tune_status != 0 || mount_status != 0 || topology_status != 0),
		notification_status);
}
#endif

#if defined (USE_MMC_SUPPORT)
int
mdev_mmc_main(int argc, char **argv)
{
	int isLock, storage_lock;
	int hotplug_action;
	int swapoff_status = 0;
	int mount_status = 0;
	int notification_status = 0;
	int root_partition_status = 0;
	int topology_status = 0;
	int share_name_status;
	size_t len, disk_len, i;
	const char *p;
	char share_name[32], disk_name[32];
	char *device_name, *action, *partno;

	if (argc != 3){
		printf("Usage: %s [device_name] [action]\n", argv[0]);
		return 1;
	}

	device_name = argv[1];
	action = argv[2];

	if (!storage_hotplug_device_name_is_valid(device_name, 1) ||
	    get_device_type_by_device(device_name) != DEVICE_TYPE_MMC)
		return 1;

	// Check Lock.
	if ((isLock = file_lock(device_name)) == -1)
		return 1;

	storage_lock = storage_operation_lock_acquire(file_lock);
	if (storage_lock == -1) {
		file_unlock(isLock);
		return 1;
	}
	hotplug_action = get_hotplug_action(action);
	if (hotplug_action < 0) {
		logmessage("Storage", "ignoring invalid hotplug action '%s' for %s", action, device_name);
		topology_status = 1;
		goto out_unlock;
	}

	len = strlen(device_name);

	// If remove the device?
	if (hotplug_action == HOTPLUG_ACTION_REMOVE) {
		swapoff_status = report_device_swapoff(device_name);
		/* Ignore partition and auxiliary boot/RPMB/GPP block nodes. */
		if (storage_disk_name_is_valid(device_name, 1))
			notification_status = queue_storage_hotplug_notification(device_name, "on_unplug_mass_storage");
		
		goto out_unlock;
	}

	if (len >= sizeof(disk_name) || strncmp(device_name, "mmcblk", 6) != 0)
		goto out_unlock;

	{
		char *partition = strrchr(device_name, 'p');
		if (partition) {
			disk_len = (size_t)(partition - device_name);
			partno = partition + 1;
			if (disk_len <= 6 || !*partno)
				goto out_unlock;
		} else {
			disk_len = len;
			partno = "1";
			root_partition_status = check_root_partition(device_name, 1);
			if (root_partition_status < 0) {
				logmessage("Storage", "partition inventory is unknown for %s; refusing whole-device mount",
					   device_name);
				topology_status = 1;
				goto out_unlock;
			}
			if (root_partition_status > 0)
				goto out_unlock;
		}
	}

	for (i = 6; i < disk_len; i++) {
		if (device_name[i] < '0' || device_name[i] > '9')
			goto out_unlock;
	}
	for (p = partno; *p; p++) {
		if (*p < '0' || *p > '9')
			goto out_unlock;
	}

	memcpy(disk_name, device_name, disk_len);
	disk_name[disk_len] = '\0';
	share_name_status = snprintf(share_name, sizeof(share_name),
				 "AiCard_%s%s", disk_name + 6, partno);
	if (storage_hotplug_name_format_status(share_name_status,
					       sizeof(share_name)) != 0) {
		logmessage("Storage", "share name cannot be represented for %s (status %d); refusing mount",
			   device_name, share_name_status);
		topology_status = 1;
		goto out_unlock;
	}

	umask(0000);
	{
		char *mount_argv[] = { "/sbin/automount.sh", device_name, share_name, NULL };
		mount_status = _eval(mount_argv, NULL, 0, NULL);
		if (mount_status == 0)
			notification_status = queue_storage_hotplug_notification(device_name, "on_hotplug_mass_storage");
		else
			logmessage("Storage", "automount helper failed for %s (status %d)",
				   device_name, mount_status);
	}

out_unlock:
	file_unlock(storage_lock);
	file_unlock(isLock);

	return storage_hotplug_completion_status(
		(swapoff_status != 0 || mount_status != 0 || topology_status != 0),
		notification_status);
}
#endif
