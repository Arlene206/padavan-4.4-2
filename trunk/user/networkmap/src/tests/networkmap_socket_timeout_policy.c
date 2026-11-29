#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <string.h>

#include "networkmap_socket_timeout_policy.h"

static ssize_t fake_send_script[8];
static int fake_send_errno[8];
static int fake_send_calls;
static int fake_send_script_length;
static char fake_send_output[128];
static size_t fake_send_output_length;

static ssize_t
fake_send(int socket_fd, const void *buffer, size_t length, int flags)
{
	ssize_t result;

	assert(socket_fd == 9);
	assert(flags == 0);
	assert(fake_send_calls < fake_send_script_length);
	result = fake_send_script[fake_send_calls];
	if (result < 0) {
		errno = fake_send_errno[fake_send_calls];
		fake_send_calls++;
		return result;
	}
	if ((size_t)result <= length) {
		assert(fake_send_output_length + (size_t)result <
		       sizeof(fake_send_output));
		memcpy(fake_send_output + fake_send_output_length, buffer,
		       (size_t)result);
		fake_send_output_length += (size_t)result;
	}
	fake_send_calls++;
	return result;
}

static void
reset_send_fake(void)
{
	memset(fake_send_script, 0, sizeof(fake_send_script));
	memset(fake_send_errno, 0, sizeof(fake_send_errno));
	fake_send_calls = 0;
	fake_send_script_length = 0;
	memset(fake_send_output, 0, sizeof(fake_send_output));
	fake_send_output_length = 0;
}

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

	const char request[] = "GET / HTTP/1.1\r\n";
	const char expected[] = "GET / HTTP/1.1\r\n";

	reset_send_fake();
	fake_send_script[0] = 3;
	fake_send_script[1] = 5;
	fake_send_script[2] = 8;
	fake_send_script_length = 3;
	assert(networkmap_socket_send_all_with(
		fake_send, 9, request, sizeof(request) - 1U, 0) == 0);
	assert(fake_send_calls == 3);
	assert(fake_send_output_length == sizeof(expected) - 1U);
	assert(memcmp(fake_send_output, expected, sizeof(expected) - 1U) == 0);

	reset_send_fake();
	fake_send_script[0] = 0;
	fake_send_script_length = 1;
	assert(networkmap_socket_send_all_with(
		fake_send, 9, request, sizeof(request) - 1U, 0) == -1);
	assert(errno == EPIPE && fake_send_calls == 1);

	reset_send_fake();
	fake_send_script[0] = -1;
	fake_send_errno[0] = EINTR;
	fake_send_script_length = 1;
	assert(networkmap_socket_send_all_with(
		fake_send, 9, request, sizeof(request) - 1U, 0) == -1);
	assert(errno == EINTR && fake_send_calls == 1);

	reset_send_fake();
	assert(networkmap_socket_send_all_with(
		fake_send, 9, NULL, 0U, 0) == 0);
	assert(fake_send_calls == 0);
	assert(networkmap_socket_send_all_with(
		fake_send, -1, request, sizeof(request) - 1U, 0) == -1);
	assert(errno == EINVAL);
	assert(networkmap_socket_send_all_with(
		NULL, 9, request, sizeof(request) - 1U, 0) == -1);
	assert(errno == EINVAL);
	assert(networkmap_socket_send_all_with(
		fake_send, 9, NULL, sizeof(request) - 1U, 0) == -1);
	assert(errno == EINVAL);

	puts("networkmap discovery socket timeouts and complete HTTP writes: PASS");
	return 0;
}
