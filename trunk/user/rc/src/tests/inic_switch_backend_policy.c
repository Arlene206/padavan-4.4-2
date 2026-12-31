#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "inic_switch_backend_policy.h"

static void test_unsupported_capability_is_not_reported_as_success(void)
{
	errno = 0;
	assert(inic_switch_backend_unsupported() == EOPNOTSUPP);
	assert(errno == EOPNOTSUPP);
}

int main(void)
{
	test_unsupported_capability_is_not_reported_as_success();
	puts("MTK iNIC unsupported-capability policy: PASS");
	return 0;
}
