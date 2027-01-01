#ifndef PADAVAN_STORAGE_RWFS_MOUNT_POLICY_H
#define PADAVAN_STORAGE_RWFS_MOUNT_POLICY_H
#include <errno.h>
#include <stdlib.h>
#include "storage_optware_start_policy.h"

/* A missing UBI class prevents proving that an individual UBI device is absent. */
static inline int
storage_rwfs_ubi_sysfs_class_status(int stat_status, int saved_errno,
                                    int is_directory)
{
	if (stat_status != 0)
		return saved_errno > 0 ? saved_errno : EIO;
	return is_directory ? 0 : ENOTDIR;
}

/* Decode the checked NVRAM API's 1=present, 0=absent, -1=error result. */
/*
 * Keep a missing configured RWFS partition compatible with ENODEV, but do
 * not erase I/O, permission, or procfs parse errors from the MTD lookup.
 */
static inline int
storage_rwfs_mtd_lookup_status(int mtd_index, int lookup_errno)
{
	if (mtd_index >= 0)
		return 0;
	if (lookup_errno == ENOENT)
		return ENODEV;
	return lookup_errno > 0 ? lookup_errno : ENODEV;
}

/* fscanf() is successful only when the integer conversion count is one. */
static inline int
storage_rwfs_mtd_num_read_status(int scan_result, int scan_errno)
{
	if (scan_result == 1)
		return 0;
	return scan_errno > 0 ? scan_errno : EIO;
}

static inline int
storage_rwfs_mount_nvram_status(int api_result, int saved_errno,
				const char *value, int *enabled)
{
	char *end;
	long parsed;

	if (!enabled)
		return EINVAL;
	*enabled = 0;
	if (api_result < 0)
		return saved_errno > 0 ? saved_errno : EIO;
	if (api_result == 0)
		return 0;
	if (api_result != 1 || !value)
		return EIO;
	if (!value[0])
		return 0;

	errno = 0;
	parsed = strtol(value, &end, 10);
	if (end == value || errno == ERANGE || parsed < 0 || parsed > 1)
		return EINVAL;
	while (*end == ' ' || *end == 9 || *end == 13 || *end == 10)
		end++;
	if (*end != 0)
		return EINVAL;
	*enabled = (int)parsed;
	return 0;
}

typedef struct {
	void (*load_ubi_module)(void *context);
	int (*ubi_module_status)(void *context);
	int (*ubi_attachment_status)(void *context, int mtd_index, int *presence);
	int (*attach_ubi)(void *context, int mtd_index);
	int (*prepare_mountpoint)(void *context, const char *mountpoint);
	int (*mount_ubifs)(void *context, int mtd_index, const char *mountpoint);
} rc_rwfs_mount_ops_t;
static inline int
rc_rwfs_mount_execute(int enabled, int mtd_index, const char *mountpoint,
		      const rc_rwfs_mount_ops_t *ops, void *context)
{
	int module_status, presence, status, attach_status;
	if (!enabled || mtd_index < 3) return 0;
	if (!mountpoint || !*mountpoint || !ops || !ops->load_ubi_module ||
	    !ops->ubi_module_status || !ops->ubi_attachment_status ||
	    !ops->attach_ubi || !ops->prepare_mountpoint || !ops->mount_ubifs)
		return EINVAL;
	ops->load_ubi_module(context);
	module_status = ops->ubi_module_status(context);
	if (module_status < 0) return -module_status;
	if (module_status == 0) return ENODEV;
	if (module_status != 1) return EIO;
	status = ops->ubi_attachment_status(context, mtd_index, &presence);
	if (status != 0) return status;
	if (presence != STORAGE_OPTWARE_STOP_ABSENT &&
	    presence != STORAGE_OPTWARE_STOP_RUNNING) return EIO;
	if (presence == STORAGE_OPTWARE_STOP_ABSENT) {
		attach_status = ops->attach_ubi(context, mtd_index);
		status = ops->ubi_attachment_status(context, mtd_index, &presence);
		if (status != 0) return status;
		if (presence != STORAGE_OPTWARE_STOP_RUNNING)
			return attach_status != 0 ? attach_status : ENODEV;
	}
	status = ops->prepare_mountpoint(context, mountpoint);
	if (status != 0) return status;
	return ops->mount_ubifs(context, mtd_index, mountpoint);
}
#endif
