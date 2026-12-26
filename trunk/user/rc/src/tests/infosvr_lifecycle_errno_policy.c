#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "infosvr_lifecycle_errno_policy.h"

static void
simulate_errno_clobbering_log(void)
{
	errno = EINTR;
}

static void
test_original_errno_survives_logging(void)
{
	int saved_errno;

	errno = EACCES;
	saved_errno = infosvr_lifecycle_error_status(errno);
	simulate_errno_clobbering_log();
	assert(errno == EINTR);
	infosvr_lifecycle_restore_errno(saved_errno);
	assert(errno == EACCES);
}

static void
test_missing_errno_is_normalized(void)
{
	int saved_errno;

	errno = 0;
	saved_errno = infosvr_lifecycle_error_status(errno);
	assert(saved_errno == EIO);
	simulate_errno_clobbering_log();
	infosvr_lifecycle_restore_errno(saved_errno);
	assert(errno == EIO);
}

int
main(void)
{
	test_original_errno_survives_logging();
	test_missing_errno_is_normalized();
	puts("infosvr lifecycle errno preservation policy: PASS");
	return 0;
}
