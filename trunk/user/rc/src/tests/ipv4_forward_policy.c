#include <assert.h>
#include <stddef.h>
#include <errno.h>
#include <limits.h>
#include "../ipv4_forward_policy.h"

typedef struct {
	int requested;
	int result;
	int result_errno;
	int calls;
} mock_forward_writer_t;

static int
mock_forward_write(void *context, int enabled)
{
	mock_forward_writer_t *mock = (mock_forward_writer_t *)context;
	mock->requested = enabled;
	mock->calls++;
	if (mock->result_errno > 0)
		errno = mock->result_errno;
	return mock->result;
}

int
main(void)
{
	mock_forward_writer_t mock;
	mock.requested = -1;
	mock.result = 0;
	mock.result_errno = 0;
	mock.calls = 0;
	assert(rc_ipv4_forward_apply(0, mock_forward_write, &mock) == 0);
	assert(mock.requested == 0 && mock.calls == 1);
	assert(rc_ipv4_forward_apply(1, mock_forward_write, &mock) == 0);
	assert(mock.requested == 1 && mock.calls == 2);
	mock.result = EACCES;
	assert(rc_ipv4_forward_apply(0, mock_forward_write, &mock) == EACCES);
	assert(mock.requested == 0 && mock.calls == 3);
	mock.result = EROFS;
	assert(rc_ipv4_forward_apply(1, mock_forward_write, &mock) == EROFS);
	assert(mock.requested == 1 && mock.calls == 4);
	/* A raw -1 must preserve the writer's syscall errno, not collapse to EIO. */
	mock.result = -1;
	mock.result_errno = EACCES;
	assert(rc_ipv4_forward_apply(0, mock_forward_write, &mock) == EACCES);
	assert(mock.requested == 0 && mock.calls == 5);

	/* A negative errno status is self-describing and beats stale errno. */
	mock.result = -ENOSPC;
	mock.result_errno = EBUSY;
	assert(rc_ipv4_forward_apply(1, mock_forward_write, &mock) == ENOSPC);
	assert(mock.requested == 1 && mock.calls == 6);

	/* Missing errno and INT_MIN use the safe EIO fallback without overflow. */
	mock.result = -1;
	mock.result_errno = 0;
	assert(rc_ipv4_forward_apply(0, mock_forward_write, &mock) == EIO);
	mock.result = INT_MIN;
	mock.result_errno = EACCES;
	assert(rc_ipv4_forward_apply(0, mock_forward_write, &mock) == EIO);

	/* Successful/positive returns are authoritative despite unrelated errno. */
	mock.result = EROFS;
	mock.result_errno = EBUSY;
	assert(rc_ipv4_forward_apply(0, mock_forward_write, &mock) == EROFS);
	assert(rc_ipv4_forward_apply(0, NULL, &mock) == EINVAL);
	return 0;
}
