#ifndef PADAVAN_GPIO_LED_WRITE_POLICY_H
#define PADAVAN_GPIO_LED_WRITE_POLICY_H

#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>

typedef int (*gpio_led_write_int_fn)(void *context, const char *path, int value);

static inline int
gpio_led_write_status(const char *led_name, int value,
		      gpio_led_write_int_fn write_int, void *context)
{
	char path[128];
	int path_length, status, saved_errno, caller_errno;

	if (!led_name || !led_name[0] || !write_int) {
		errno = EINVAL;
		return EINVAL;
	}
	path_length = snprintf(path, sizeof(path),
			       "/sys/class/leds/%s/brightness", led_name);
	if (path_length < 0) {
		status = errno > 0 ? errno : EIO;
		errno = status;
		return status;
	}
	if ((size_t)path_length >= sizeof(path)) {
		errno = ENAMETOOLONG;
		return ENAMETOOLONG;
	}

	caller_errno = errno;
	errno = 0;
	status = write_int(context, path, value);
	saved_errno = errno;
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

#endif /* PADAVAN_GPIO_LED_WRITE_POLICY_H */
