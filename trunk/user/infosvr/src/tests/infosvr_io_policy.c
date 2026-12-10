#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "infosvr_io_policy.h"

int
main(void)
{
	unsigned int interruptions = 0;
	unsigned int i;

	for (i = 0; i < INFOSVR_IO_MAX_INTERRUPTS; ++i)
		assert(infosvr_io_retry_interrupted(&interruptions));
	assert(interruptions == INFOSVR_IO_MAX_INTERRUPTS);
	assert(!infosvr_io_retry_interrupted(&interruptions));
	assert(interruptions == INFOSVR_IO_MAX_INTERRUPTS);

	errno = 0;
	assert(!infosvr_io_retry_interrupted(NULL));
	assert(errno == EINVAL);

	assert(infosvr_io_error_retryable(EINTR));
	assert(infosvr_io_error_retryable(EAGAIN));
	assert(infosvr_io_error_retryable(EWOULDBLOCK));
	assert(!infosvr_io_error_retryable(EIO));
	assert(!infosvr_io_error_retryable(EBADF));
	assert(!infosvr_io_error_retryable(EINVAL));
	assert(!infosvr_io_error_retryable(0));

	puts("infosvr socket I/O retry policy: PASS");
	return 0;
}
