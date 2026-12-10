#ifndef PADAVAN_STORAGE_SERVICE_ENABLE_POLICY_H
#define PADAVAN_STORAGE_SERVICE_ENABLE_POLICY_H

#include <errno.h>
#include <string.h>

/* Preserve nvram_match(key, "1")'s exact-string semantics while retaining
 * backend failures instead of silently treating them as a disabled service. */
static inline int
storage_service_enable_value_status(int read_status, const char *stored_value,
                                    int *enabled)
{
	if (!enabled || !stored_value) {
		errno = EINVAL;
		return EINVAL;
	}
	*enabled = 0;
	if (read_status != 0) {
		errno = read_status > 0 ? read_status : EIO;
		return errno;
	}
	*enabled = (strcmp(stored_value, "1") == 0);
	return 0;
}


/*
 * A restart must finish every fallible prerequisite before stopping the
 * current daemon. Preserve the checked enable-read error first, then the
 * mounted-storage inventory error. mount_status is 0/1 when known and -1
 * when the inventory could not be completed.
 */
static inline int
storage_service_restart_preflight_status(int enable_read_status,
                                         int mount_status,
                                         int mount_errno)
{
	if (enable_read_status != 0)
		return enable_read_status > 0 ? enable_read_status : EIO;
	if (mount_status < 0)
		return mount_errno > 0 ? mount_errno : EIO;
	if (mount_status > 1)
		return EIO;
	return 0;
}

#endif /* PADAVAN_STORAGE_SERVICE_ENABLE_POLICY_H */
