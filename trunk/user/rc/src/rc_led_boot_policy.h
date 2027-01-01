#ifndef PADAVAN_RC_LED_BOOT_POLICY_H
#define PADAVAN_RC_LED_BOOT_POLICY_H

#include <errno.h>

#include "service_start_status.h"

typedef int (*rc_led_boot_control_fn)(void *context, int gpio_led, int flag);

/* Attempt both boot indicators, but retain the first failure for PID 1. */
static inline int
rc_led_boot_initialize_status(rc_led_boot_control_fn control, void *context,
			      int wifi_led, int power_led, int led_on)
{
	int saved_errno = errno;
	int first_status = 0;
	int status;
	int operation_errno;

	if (!control) {
		errno = EINVAL;
		return EINVAL;
	}

	errno = 0;
	status = control(context, wifi_led, led_on);
	operation_errno = errno;
	first_status = rc_service_start_status_with_errno(
		first_status, status, operation_errno);

	/* A Wi-Fi indicator failure must not suppress the power indicator. */
	errno = 0;
	status = control(context, power_led, led_on);
	operation_errno = errno;
	first_status = rc_service_start_status_with_errno(
		first_status, status, operation_errno);

	if (first_status != 0)
		errno = first_status;
	else
		errno = saved_errno;
	return first_status;
}

#endif /* PADAVAN_RC_LED_BOOT_POLICY_H */
