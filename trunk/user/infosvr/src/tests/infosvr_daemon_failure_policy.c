#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "infosvr_daemon_failure_policy.h"

static int close_calls;
static int last_closed_fd;

static int
close_and_clobber_errno(int fd)
{
	++close_calls;
	last_closed_fd = fd;
	errno = EBADF;
	return -1;
}

static void
test_daemon_errno_survives_close_failure(void)
{
	int status;

	close_calls = 0;
	last_closed_fd = -1;
	errno = 0;
	status = infosvr_daemon_failure_cleanup(37, EADDRINUSE,
						close_and_clobber_errno);
	assert(status == 1);
	assert(close_calls == 1);
	assert(last_closed_fd == 37);
	assert(errno == EADDRINUSE);
}

static void
test_missing_daemon_errno_is_normalized(void)
{
	int status;

	close_calls = 0;
	errno = 0;
	status = infosvr_daemon_failure_cleanup(42, 0,
						close_and_clobber_errno);
	assert(status == 1);
	assert(close_calls == 1);
	assert(last_closed_fd == 42);
	assert(errno == EIO);
}

static void
test_invalid_socket_is_not_closed(void)
{
	int previous_calls = close_calls;
	int status;

	errno = 0;
	status = infosvr_daemon_failure_cleanup(-1, EACCES,
						close_and_clobber_errno);
	assert(status == 1);
	assert(close_calls == previous_calls);
	assert(errno == EACCES);
}

int
main(void)
{
	test_daemon_errno_survives_close_failure();
	test_missing_daemon_errno_is_normalized();
	test_invalid_socket_is_not_closed();
	puts("infosvr daemonization failure errno preservation: PASS");
	return 0;
}
