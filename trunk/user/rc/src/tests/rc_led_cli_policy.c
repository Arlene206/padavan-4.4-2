#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include "rc_led_cli_policy.h"
int main(void)
{
	assert(rc_led_cli_argument_status(2, "0") == 0);
	assert(rc_led_cli_argument_status(2, "1") == 0);
	assert(rc_led_cli_argument_status(2, "-1") == 0);
	assert(rc_led_cli_argument_status(1, NULL) == EINVAL);
	assert(rc_led_cli_argument_status(0, NULL) == EINVAL);
	assert(rc_led_cli_argument_status(3, "1") == EINVAL);
	assert(rc_led_cli_argument_status(2, NULL) == EINVAL);
	puts("LED CLI exact-argument validation regression: PASS");
	return 0;
}
