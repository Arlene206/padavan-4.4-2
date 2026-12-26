#ifndef WLAN_NVRAM_READ_POLICY_H
#define WLAN_NVRAM_READ_POLICY_H

#include <errno.h>

typedef int (*wlan_nvram_read_fn)(void *context,
                                 const char *name,
                                 char **value);

/* Preserve NVRAM's tri-state contract: 1=found, 0=missing, -1=I/O error. */
static inline int
wlan_nvram_read_value_status(const char *name, char **value,
                             wlan_nvram_read_fn getter, void *context)
{
	int result, saved_errno;

	if (!name || !*name || !value || !getter) {
		errno = EINVAL;
		return -1;
	}

	*value = NULL;
	errno = 0;
	result = getter(context, name, value);
	saved_errno = errno;

	if (result == 1 && *value != NULL)
		return 1;
	if (result == 0 && *value == NULL)
		return 0;

	*value = NULL;
	errno = (result < 0 && saved_errno > 0) ? saved_errno : EIO;
	return -1;
}

#endif /* WLAN_NVRAM_READ_POLICY_H */
