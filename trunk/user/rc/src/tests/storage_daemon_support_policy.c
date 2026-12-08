#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "storage_daemon_support_policy.h"

static void
test_present_executable_is_supported(void)
{
	int supported = 77;

	assert(storage_daemon_support_policy(0, 1, &supported) == 0);
	assert(supported == 1);
}

static void
test_missing_executable_is_unsupported(void)
{
	int supported = 77;

	assert(storage_daemon_support_policy(0, 0, &supported) == 0);
	assert(supported == 0);
}

static void
test_inspection_error_is_propagated(void)
{
	int supported = 77;

	assert(storage_daemon_support_policy(EACCES, 1, &supported) == EACCES);
	assert(supported == 0);
	assert(errno == EACCES);
	assert(storage_daemon_support_policy(EIO, 0, &supported) == EIO);
	assert(supported == 0);
	assert(errno == EIO);
}

static void
test_errno_less_failure_becomes_eio(void)
{
	int supported = 77;

	assert(storage_daemon_support_policy(-1, 1, &supported) == EIO);
	assert(supported == 0);
	assert(errno == EIO);
}

static void
test_invalid_availability_is_rejected(void)
{
	int supported = 77;

	assert(storage_daemon_support_policy(0, -1, &supported) == EIO);
	assert(supported == 0);
	assert(errno == EIO);
	assert(storage_daemon_support_policy(0, 2, &supported) == EIO);
	assert(supported == 0);
	assert(errno == EIO);
}

static void
test_invalid_output_is_rejected(void)
{
	int supported = 77;

	assert(storage_daemon_support_policy(0, 1, NULL) == EINVAL);
	assert(supported == 77);
	assert(errno == EINVAL);
}

int
main(void)
{
	test_present_executable_is_supported();
	test_missing_executable_is_unsupported();
	test_inspection_error_is_propagated();
	test_errno_less_failure_becomes_eio();
	test_invalid_availability_is_rejected();
	test_invalid_output_is_rejected();
	puts("Storage daemon checked executable support policy: PASS");
	return 0;
}
