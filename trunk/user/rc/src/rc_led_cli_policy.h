#ifndef RC_LED_CLI_POLICY_H
#define RC_LED_CLI_POLICY_H
#include <errno.h>
static inline int
rc_led_cli_argument_status(int argc, const char *value)
{
	if (argc != 2 || value == NULL)
		return EINVAL;
	return 0;
}
#endif /* RC_LED_CLI_POLICY_H */
