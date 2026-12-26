#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>

#include "../miniupnpd_select_fd_policy.h"

static void
test_valid_boundaries(void)
{
	fd_set set;
	int max_fd = -1;

	FD_ZERO(&set);
	assert(miniupnpd_select_fd_is_valid(0));
	assert(miniupnpd_select_fd_add(&set, 0, &max_fd) == 0);
	assert(max_fd == 0);
	assert(miniupnpd_select_fd_is_set(&set, 0));
	assert(miniupnpd_select_fd_add(&set, FD_SETSIZE - 1, &max_fd) == 0);
	assert(max_fd == FD_SETSIZE - 1);
	assert(miniupnpd_select_fd_is_set(&set, FD_SETSIZE - 1));
}

static void
test_invalid_boundaries_do_not_change_fdset_maximum(void)
{
	fd_set set;
	int max_fd = 11;

	FD_ZERO(&set);
	errno = 0;
	assert(miniupnpd_select_fd_add(&set, -1, &max_fd) == -1);
	assert(errno == EINVAL && max_fd == 11);
	errno = 0;
	assert(miniupnpd_select_fd_add(&set, FD_SETSIZE, &max_fd) == -1);
	assert(errno == ERANGE && max_fd == 11);
	errno = 0;
	assert(miniupnpd_select_fd_add(&set, INT_MAX, &max_fd) == -1);
	assert(errno == ERANGE && max_fd == 11);
	assert(!miniupnpd_select_fd_is_valid(-1));
	assert(!miniupnpd_select_fd_is_valid(FD_SETSIZE));
	assert(!miniupnpd_select_fd_is_valid(INT_MAX));
	assert(!miniupnpd_select_fd_is_set(&set, -1));
	assert(!miniupnpd_select_fd_is_set(&set, FD_SETSIZE));
	assert(!miniupnpd_select_fd_is_set(&set, INT_MAX));
}

static void
test_invalid_helper_arguments_fail_closed(void)
{
	fd_set set;
	int max_fd = -1;

	FD_ZERO(&set);
	errno = 0;
	assert(miniupnpd_select_fd_add(0, 0, &max_fd) == -1);
	assert(errno == EINVAL && max_fd == -1);
	errno = 0;
	assert(miniupnpd_select_fd_add(&set, 0, 0) == -1);
	assert(errno == EINVAL && max_fd == -1);
	assert(!miniupnpd_select_fd_is_set(0, 0));
}

int
main(void)
{
	test_valid_boundaries();
	test_invalid_boundaries_do_not_change_fdset_maximum();
	test_invalid_helper_arguments_fail_closed();
	puts("PASS: MiniUPnP select descriptor bounds");
	return 0;
}
