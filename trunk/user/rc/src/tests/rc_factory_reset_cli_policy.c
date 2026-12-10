#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "rc_factory_reset_cli_policy.h"

int
main(void)
{
	assert(rc_factory_reset_cli_argument_status(1) == 0);
	assert(rc_factory_reset_cli_argument_status(0) == EINVAL);
	assert(rc_factory_reset_cli_argument_status(2) == EINVAL);
	assert(rc_factory_reset_cli_argument_status(3) == EINVAL);
	assert(rc_factory_reset_cli_argument_status(4) == EINVAL);

	puts("Factory reset CLI argument regression: PASS");
	return 0;
}
