#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <sys/socket.h>
#include <sys/time.h>

#include "networkmap_socket_timeout_policy.h"

static int fake_calls;
static int fake_fail_option;
static int fake_fail_errno;
static int fake_seen_options;

static int
fake_setsockopt(int socket_fd, int level, int option,
		const void *option_value, socklen_t option_length)
{
	const struct timeval *timeout = (const struct timeval *)option_value;

	fake_calls++;
	assert(socket_fd == 7);
	assert(level == SOL_SOCKET);
	assert(option_length == (socklen_t)sizeof(*timeout));
	assert(timeout->tv_sec == 0);
	assert(timeout->tv_usec == 500000);
	if (option == SO_SNDTIMEO)
		fake_seen_options |= 1;
	else if (option == SO_RCVTIMEO)
		fake_seen_options |= 2;
	else
		assert(0 && "unexpected socket option");

	if (option == fake_fail_option) {
		errno = fake_fail_errno;
		return -1;
	}
	return 0;
}

static void
reset_fake(void)
{
	fake_calls = 0;
	fake_fail_option = 0;
	fake_fail_errno = 0;
	fake_seen_options = 0;
}

int
main(void)
{
	struct timeval timeout = {0, 500000};
	struct timeval zero_timeout = {0, 0};
	struct timeval invalid_timeout = {0, 1000000};

	reset_fake();
	assert(networkmap_socket_set_timeouts_with(fake_setsockopt, 7, &timeout) == 0);
	assert(fake_calls == 2 && fake_seen_options == 3);

	reset_fake();
	fake_fail_option = SO_SNDTIMEO;
	fake_fail_errno = EACCES;
	assert(networkmap_socket_set_timeouts_with(fake_setsockopt, 7, &timeout) == -1);
	assert(errno == EACCES && fake_calls == 1 && fake_seen_options == 1);

	reset_fake();
	fake_fail_option = SO_RCVTIMEO;
	fake_fail_errno = ENOPROTOOPT;
	assert(networkmap_socket_set_timeouts_with(fake_setsockopt, 7, &timeout) == -1);
	assert(errno == ENOPROTOOPT && fake_calls == 2 && fake_seen_options == 3);

	reset_fake();
	fake_fail_option = SO_RCVTIMEO;
	fake_fail_errno = 0;
	assert(networkmap_socket_set_timeouts_with(fake_setsockopt, 7, &timeout) == -1);
	assert(errno == EIO && fake_calls == 2);

	reset_fake();
	assert(networkmap_socket_set_timeouts_with(fake_setsockopt, -1, &timeout) == -1);
	assert(errno == EINVAL && fake_calls == 0);
	assert(networkmap_socket_set_timeouts_with(fake_setsockopt, 7, NULL) == -1);
	assert(errno == EINVAL && fake_calls == 0);
	assert(networkmap_socket_set_timeouts_with(NULL, 7, &timeout) == -1);
	assert(errno == EINVAL && fake_calls == 0);
	assert(networkmap_socket_set_timeouts_with(fake_setsockopt, 7, &zero_timeout) == -1);
	assert(errno == EINVAL && fake_calls == 0);
	assert(networkmap_socket_set_timeouts_with(fake_setsockopt, 7, &invalid_timeout) == -1);
	assert(errno == EINVAL && fake_calls == 0);

	puts("networkmap discovery socket timeouts fail closed: PASS");
	return 0;
}
