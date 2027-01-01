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

static void
test_stop_failure_errno_capture_and_fallback(void)
{
	int saved_errno;

	assert(infosvr_lifecycle_stop_errno(0, EACCES) == 0);
	assert(infosvr_lifecycle_stop_errno(-1, EACCES) == EACCES);
	assert(infosvr_lifecycle_stop_errno(ETIMEDOUT, 0) == ETIMEDOUT);

	errno = 0;
	saved_errno = infosvr_lifecycle_stop_errno(-1, errno);
	assert(saved_errno == EIO);
	errno = EBADF; /* The lifecycle lock release must not overwrite the cause. */
	infosvr_lifecycle_restore_errno(saved_errno);
	assert(errno == EIO);
}

static void
test_restart_stop_failure_restores_normalized_errno(void)
{
	int stop_errno;

	/* A stale readiness errno must not hide a stop failure without errno. */
	errno = EACCES;
	errno = 0;
	stop_errno = infosvr_lifecycle_stop_errno(-1, errno);
	assert(stop_errno == EIO);

	/* The subsequent process scan/logging path must not overwrite this cause. */
	errno = EBADF;
	infosvr_lifecycle_restore_errno(stop_errno);
	assert(errno == EIO);
}

int
main(void)
{
	test_original_errno_survives_logging();
	test_missing_errno_is_normalized();
	test_stop_failure_errno_capture_and_fallback();
	test_restart_stop_failure_restores_normalized_errno();
	puts("infosvr lifecycle errno preservation policy: PASS");
	return 0;
}
