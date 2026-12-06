#ifndef RC_LED_NVRAM_POLICY_H
#define RC_LED_NVRAM_POLICY_H

#include <errno.h>

/*
 * nvram_get_checked() returns 1 for a value, 0 for an absent key and -1 for
 * an I/O/backend error. Keep the legacy absent-key default (LED disabled),
 * but never reinterpret an unavailable NVRAM backend as a disabled LED.
 */
static inline int
rc_led_nvram_enabled_status(int get_result, int saved_errno,
			    int value_present, int parsed_value, int *enabled)
{
	if (!enabled)
		return EINVAL;

	if (get_result == 0) {
		*enabled = 0;
		return 0;
	}
	if (get_result == 1) {
		if (!value_present)
			return EIO;
		*enabled = parsed_value != 0;
		return 0;
	}
	if (get_result < 0)
		return saved_errno > 0 ? saved_errno : EIO;

	return EIO;
}

#endif /* RC_LED_NVRAM_POLICY_H */
