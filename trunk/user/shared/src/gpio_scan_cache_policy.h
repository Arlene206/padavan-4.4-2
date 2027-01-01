#ifndef PADAVAN_GPIO_SCAN_CACHE_POLICY_H
#define PADAVAN_GPIO_SCAN_CACHE_POLICY_H

#include <errno.h>

/*
 * A failed sysfs/devicetree scan is transient: do not memoize an empty
 * device set when the directory could not be opened or read completely.
 */
static inline int
gpio_scan_cache_needs_refresh(int cached_mask)
{
	return cached_mask < 0;
}

static inline int
gpio_scan_cache_publish(int scan_status, int discovered_mask,
			int *cached_mask)
{
	if (!cached_mask)
		return EINVAL;
	if (scan_status != 0)
		return scan_status > 0 ? scan_status : EIO;
	*cached_mask = discovered_mask;
	return 0;
}

#endif /* PADAVAN_GPIO_SCAN_CACHE_POLICY_H */
