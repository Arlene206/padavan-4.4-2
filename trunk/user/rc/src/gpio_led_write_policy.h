#ifndef PADAVAN_GPIO_LED_WRITE_POLICY_H
#define PADAVAN_GPIO_LED_WRITE_POLICY_H

#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>

typedef int (*gpio_led_write_int_fn)(void *context, const char *path, int value);
typedef int (*gpio_led_write_string_fn)(void *context, const char *path,
					const char *value);

static inline int
gpio_led_write_result_status(int status, int saved_errno, int caller_errno)
{
	if (status == 0) {
		errno = caller_errno;
		return 0;
	}
	if (status > 0) {
		errno = status;
		return status;
	}
	if (status == INT_MIN) {
		errno = EIO;
		return EIO;
	}
	if (status < -1) {
		errno = -status;
		return -status;
	}
	status = saved_errno > 0 ? saved_errno : EIO;
	errno = status;
	return status;
}

static inline int
gpio_led_attribute_path_status(const char *led_name, const char *attribute,
			       char *path, size_t path_size)
{
	int path_length;

	if (!led_name || !led_name[0] || !attribute || !attribute[0] ||
	    !path || path_size == 0) {
		errno = EINVAL;
		return EINVAL;
	}
	path_length = snprintf(path, path_size, "/sys/class/leds/%s/%s",
			       led_name, attribute);
	if (path_length < 0) {
		int status = errno > 0 ? errno : EIO;
		errno = status;
		return status;
	}
	if ((size_t)path_length >= path_size) {
		errno = ENAMETOOLONG;
		return ENAMETOOLONG;
	}
	return 0;
}

static inline int
gpio_led_write_status(const char *led_name, int value,
		      gpio_led_write_int_fn write_int, void *context)
{
	char path[128];
	int status, saved_errno, caller_errno;

	if (!write_int) {
		errno = EINVAL;
		return EINVAL;
	}
	status = gpio_led_attribute_path_status(
		led_name, "brightness", path, sizeof(path));
	if (status != 0)
		return status;

	caller_errno = errno;
	errno = 0;
	status = write_int(context, path, value);
	saved_errno = errno;
	return gpio_led_write_result_status(status, saved_errno, caller_errno);
}

static inline int
gpio_led_trigger_write_status(const char *led_name, const char *trigger_name,
			      gpio_led_write_string_fn write_string,
			      void *context)
{
	char path[128];
	int status, saved_errno, caller_errno;

	if (!trigger_name || !trigger_name[0] || !write_string) {
		errno = EINVAL;
		return EINVAL;
	}
	status = gpio_led_attribute_path_status(
		led_name, "trigger", path, sizeof(path));
	if (status != 0)
		return status;

	caller_errno = errno;
	errno = 0;
	status = write_string(context, path, trigger_name);
	saved_errno = errno;
	return gpio_led_write_result_status(status, saved_errno, caller_errno);
}

#endif /* PADAVAN_GPIO_LED_WRITE_POLICY_H */
