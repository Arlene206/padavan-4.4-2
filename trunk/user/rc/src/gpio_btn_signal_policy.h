#ifndef __GPIO_BTN_SIGNAL_POLICY_H__
#define __GPIO_BTN_SIGNAL_POLICY_H__

#include <errno.h>

enum gpio_btn_signal_setup_step {
	GPIO_BTN_SIGNAL_SETUP_MASK = 0,
	GPIO_BTN_SIGNAL_SETUP_TERM,
	GPIO_BTN_SIGNAL_SETUP_INT,
	GPIO_BTN_SIGNAL_SETUP_STEP_COUNT
};

typedef int (*gpio_btn_signal_setup_operation)(
	void *context, enum gpio_btn_signal_setup_step step);

static inline int
gpio_btn_signal_setup_status_with(
	gpio_btn_signal_setup_operation operation, void *context)
{
	enum gpio_btn_signal_setup_step step;
	int status, error;

	if (!operation) {
		errno = EINVAL;
		return EINVAL;
	}
	for (step = GPIO_BTN_SIGNAL_SETUP_MASK;
	     step < GPIO_BTN_SIGNAL_SETUP_STEP_COUNT; step++) {
		errno = 0;
		status = operation(context, step);
		if (status != 0) {
			error = errno > 0 ? errno : EIO;
			errno = error;
			return error;
		}
	}
	return 0;
}

#endif
