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

typedef int (*gpio_scan_cache_discover_fn)(void *context, int *discovered_mask);

/* Cache only complete scans; failed discovery leaves output/cache untouched. */
static inline int
gpio_scan_cache_read_status(int *cached_mask,
			    gpio_scan_cache_discover_fn discover,
			    void *context, int *result_mask)
{
	int discovered_mask = 0;
	int status;

	if (!cached_mask || !discover || !result_mask)
		return EINVAL;
	if (gpio_scan_cache_needs_refresh(*cached_mask)) {
		status = discover(context, &discovered_mask);
		if (status != 0)
			return status > 0 ? status : EIO;
		status = gpio_scan_cache_publish(0, discovered_mask, cached_mask);
		if (status != 0)
			return status;
	}
	*result_mask = *cached_mask;
	return 0;
}

#endif /* PADAVAN_GPIO_SCAN_CACHE_POLICY_H */
