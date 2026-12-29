#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "rc_factory_reset_cli_policy.h"

static void
test_factory_reset_failure_errno_preserves_nvram_cause(void)
{
	assert(rc_factory_reset_failure_errno(0, ENOSPC) == 0);
	assert(rc_factory_reset_failure_errno(-1, ENOSPC) == ENOSPC);
	assert(rc_factory_reset_failure_errno(-1, 0) == EIO);
	assert(rc_factory_reset_failure_errno(EACCES, 0) == EACCES);
	assert(rc_factory_reset_failure_errno(EACCES, ENOSPC) == EACCES);
}

int
main(void)
{
	assert(rc_factory_reset_cli_argument_status(1) == 0);
	assert(rc_factory_reset_cli_argument_status(0) == EINVAL);
	assert(rc_factory_reset_cli_argument_status(2) == EINVAL);
	assert(rc_factory_reset_cli_argument_status(3) == EINVAL);
	assert(rc_factory_reset_cli_argument_status(4) == EINVAL);
	test_factory_reset_failure_errno_preserves_nvram_cause();

	puts("Factory reset CLI argument regression: PASS");
	return 0;
}
