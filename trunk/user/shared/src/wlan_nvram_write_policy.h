#ifndef WLAN_NVRAM_WRITE_POLICY_H
#define WLAN_NVRAM_WRITE_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <stdio.h>

typedef int (*wlan_nvram_write_fn)(void *context,
                                  const char *name,
                                  const char *value);

static inline int
wlan_nvram_param_name(int is_aband, const char *param,
                      char *destination, size_t destination_size)
{
	int length;

	if (!param || !*param || !destination || destination_size == 0)
		return EINVAL;

	length = snprintf(destination, destination_size, "%s_%s",
			  is_aband ? "wl" : "rt", param);
	if (length < 0) {
		destination[0] = '\0';
		return EIO;
	}
	if ((size_t)length >= destination_size) {
		destination[0] = '\0';
		return ENAMETOOLONG;
	}

	return 0;
}

static inline int
wlan_nvram_write_status(int api_result, int saved_errno)
{
	if (api_result == 0)
		return 0;
	return saved_errno > 0 ? saved_errno : EIO;
}

static inline int
wlan_nvram_write_value_status(int is_aband, const char *param,
			      const char *value,
			      wlan_nvram_write_fn setter, void *context)
{
	char name[64];
	int status, api_result, saved_errno;

	if (!setter || !value) {
		errno = EINVAL;
		return EINVAL;
	}

	status = wlan_nvram_param_name(is_aband, param, name, sizeof(name));
	if (status != 0) {
		errno = status;
		return status;
	}

	errno = 0;
	api_result = setter(context, name, value);
	saved_errno = errno;
	status = wlan_nvram_write_status(api_result, saved_errno);
	if (status != 0)
		errno = status;
	return status;
}

static inline int
wlan_nvram_write_int_status(int is_aband, const char *param, int value,
			    wlan_nvram_write_fn setter, void *context)
{
	char value_string[16];
	int length;

	length = snprintf(value_string, sizeof(value_string), "%d", value);
	if (length < 0 || (size_t)length >= sizeof(value_string)) {
		errno = EIO;
		return EIO;
	}

	return wlan_nvram_write_value_status(is_aband, param, value_string,
					     setter, context);
}

#endif /* WLAN_NVRAM_WRITE_POLICY_H */
