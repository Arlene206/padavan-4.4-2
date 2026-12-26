#ifndef __STORAGE_HOTPLUG_NAME_POLICY_H__
#define __STORAGE_HOTPLUG_NAME_POLICY_H__

#include <stddef.h>
#include <string.h>

/* Parse a whole unsigned decimal token without accepting signs or suffixes. */
static inline int
storage_hotplug_parse_decimal_token(const char *token, unsigned int minimum,
				    unsigned int maximum, unsigned int *value_out)
{
	const unsigned char *p;
	unsigned int value = 0, digit;

	if (!token || !*token || !value_out || minimum > maximum)
		return -1;
	p = (const unsigned char *)token;
	for (; *p; ++p) {
		if (*p < '0' || *p > '9')
			return -1;
		digit = (unsigned int)(*p - '0');
		if (digit > maximum || value > (maximum - digit) / 10)
			return -1;
		value = value * 10 + digit;
	}
	if (value < minimum)
		return -1;
	*value_out = value;
	return 0;
}

/* Accept only canonical /dev/sd* and /dev/mmcblk* block-node names. */
static inline int
storage_hotplug_device_name_is_valid(const char *device_name, int is_mmc)
{
	const unsigned char *p;
	size_t length;

	if (!device_name)
		return 0;
	length = strlen(device_name);
	if (length < 3 || length >= 32)
		return 0;

	if (is_mmc) {
		if (length < 7 || strncmp(device_name, "mmcblk", 6) != 0)
			return 0;
		p = (const unsigned char *)device_name + 6;
		if (*p < '0' || *p > '9')
			return 0;
		/* Kernel disk indices use canonical decimal without leading zeroes. */
		if (*p == '0' && p[1] >= '0' && p[1] <= '9')
			return 0;
		while (*p >= '0' && *p <= '9')
			p++;
		if (!*p)
			return 1;
		/* Partition indices are positive canonical decimal integers. */
		if (*p++ != 'p' || *p < '1' || *p > '9')
			return 0;
		for (; *p; ++p) {
			if (*p < '0' || *p > '9')
				return 0;
		}
		return 1;
	}

	if (strncmp(device_name, "sd", 2) != 0)
		return 0;
	p = (const unsigned char *)device_name + 2;
	if (*p < 'a' || *p > 'z')
		return 0;
	while (*p >= 'a' && *p <= 'z')
		p++;
	if (!*p)
		return 1;

	/* A partition suffix is a positive canonical decimal index. */
	if (*p < '1' || *p > '9')
		return 0;
	for (; *p; ++p) {
		if (*p < '0' || *p > '9')
			return 0;
	}
	return 1;
}

/* Validate a complete /dev path before treating it as removable storage. */
static inline int
storage_hotplug_device_path_is_valid(const char *device_path, int allow_mmc)
{
	const char *device_name;

	if (!device_path || strncmp(device_path, "/dev/", 5) != 0)
		return 0;

	device_name = device_path + 5;
	if (storage_hotplug_device_name_is_valid(device_name, 0))
		return 1;

	return allow_mmc && storage_hotplug_device_name_is_valid(device_name, 1);
}

/* snprintf succeeds only when its complete output fits and no error occurred. */
static inline int
storage_hotplug_name_format_status(int format_status, size_t buffer_size)
{
	return (format_status >= 0 && (size_t)format_status < buffer_size) ? 0 : -1;
}

#endif
