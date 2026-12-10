#include <assert.h>
#include <fcntl.h>
#include <stdarg.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <errno.h>
#include <stdio.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <string.h>
#include <unistd.h>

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

static unsigned int fake_sendto_interruptions;
static unsigned int fake_sendto_calls;
static int fake_sendto_short;
static int fake_sendto_error;
static int fake_sendto_fd;

static ssize_t
fake_sendto(int socket_fd, const void *buffer, size_t length, int flags,
	   const struct sockaddr *address, socklen_t address_length)
{
	assert(socket_fd == fake_sendto_fd);
	assert(flags == 0);
	++fake_sendto_calls;
	if (fake_sendto_interruptions != 0U) {
		--fake_sendto_interruptions;
		errno = EINTR;
		return -1;
	}
	if (fake_sendto_error != 0) {
		errno = fake_sendto_error;
		return -1;
	}
	if (fake_sendto_short)
		return length > 0U ? (ssize_t)(length - 1U) : 0;
	return sendto(socket_fd, buffer, length, flags, address, address_length);
}

static void
reset_sendto_fake(int socket_fd)
{
	fake_sendto_interruptions = 0U;
	fake_sendto_calls = 0U;
	fake_sendto_short = 0;
	fake_sendto_error = 0;
	fake_sendto_fd = socket_fd;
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


static int connect_current_flags;
static int connect_initial_flags;
static int connect_set_calls;
static int connect_fail_set_call;
static int connect_fail_set_errno;
static int connect_result;
static int connect_errno;
static int select_result;
static int select_errno;
static int selected_socket_error;
static int getsockopt_calls;
static int connect_calls;
static int select_calls;
static int connect_saved_timeout_seconds;

static void
reset_connect_fake(void)
{
	connect_current_flags = O_APPEND;
	connect_initial_flags = O_APPEND;
	connect_set_calls = 0;
	connect_fail_set_call = 0;
	connect_fail_set_errno = 0;
	connect_result = 0;
	connect_errno = 0;
	select_result = 1;
	select_errno = 0;
	selected_socket_error = 0;
	getsockopt_calls = 0;
	connect_calls = 0;
	select_calls = 0;
	connect_saved_timeout_seconds = -1;
}

static int
fake_fcntl(int socket_fd, int command, ...)
{
	va_list arguments;
	int flags;

	assert(socket_fd == 11);
	if (command == F_GETFL)
		return connect_current_flags;
	assert(command == F_SETFL);
	va_start(arguments, command);
	flags = va_arg(arguments, int);
	va_end(arguments);
	connect_set_calls++;
	if (connect_fail_set_call == connect_set_calls) {
		errno = connect_fail_set_errno;
		return -1;
	}
	connect_current_flags = flags;
	return 0;
}

static int
fake_connect(int socket_fd, const struct sockaddr *address,
	     socklen_t address_length)
{
	const struct sockaddr_in *ipv4 = (const struct sockaddr_in *)address;

	assert(socket_fd == 11);
	assert(address != NULL);
	assert(address_length == (socklen_t)sizeof(*ipv4));
	assert(connect_current_flags & O_NONBLOCK);
	assert(ipv4->sin_family == AF_INET);
	connect_calls++;
	if (connect_result < 0)
		errno = connect_errno;
	return connect_result;
}

static int
fake_select(int nfds, fd_set *read_fds, fd_set *write_fds,
	    fd_set *except_fds, struct timeval *timeout)
{
	assert(nfds == 12);
	assert(read_fds == NULL);
	assert(except_fds == NULL);
	assert(write_fds != NULL);
	assert(FD_ISSET(11, write_fds));
	assert(timeout != NULL);
	connect_saved_timeout_seconds = (int)timeout->tv_sec;
	select_calls++;
	if (select_result < 0) {
		errno = select_errno;
		return -1;
	}
	if (select_result > 0)
		FD_SET(11, write_fds);
	return select_result;
}

static int
fake_getsockopt(int socket_fd, int level, int option, void *value,
		socklen_t *value_length)
{
	assert(socket_fd == 11);
	assert(level == SOL_SOCKET);
	assert(option == SO_ERROR);
	assert(value != NULL);
	assert(value_length != NULL);
	getsockopt_calls++;
	*(int *)value = selected_socket_error;
	*value_length = (socklen_t)sizeof(int);
	return 0;
}

static struct sockaddr_in connect_address;
static struct timeval connect_timeout = {1, 0};

static int
run_connect_fake(void)
{
	return networkmap_socket_connect_with_timeout(
		11, (const struct sockaddr *)&connect_address,
		(socklen_t)sizeof(connect_address), &connect_timeout,
		fake_fcntl, fake_connect, fake_select, fake_getsockopt);
}

static void
test_nonblocking_connect_success_restores_original_flags(void)
{
	reset_connect_fake();
	connect_result = 0;
	assert(run_connect_fake() == 0);
	assert(connect_calls == 1);
	assert(connect_set_calls == 2);
	assert(connect_current_flags == O_APPEND);
	assert(select_calls == 0 && getsockopt_calls == 0);
}

static void
test_in_progress_connect_waits_for_writable_and_checks_so_error(void)
{
	reset_connect_fake();
	connect_result = -1;
	connect_errno = EINPROGRESS;
	assert(run_connect_fake() == 0);
	assert(connect_calls == 1 && select_calls == 1);
	assert(connect_saved_timeout_seconds == 1);
	assert(getsockopt_calls == 1);
	assert(connect_current_flags == O_APPEND);
}

static void
test_connect_timeout_is_reported_and_flags_are_restored(void)
{
	reset_connect_fake();
	connect_result = -1;
	connect_errno = EINPROGRESS;
	select_result = 0;
	errno = 0;
	assert(run_connect_fake() == -1);
	assert(errno == ETIMEDOUT);
	assert(select_calls == 1 && getsockopt_calls == 0);
	assert(connect_current_flags == O_APPEND);
}

static void
test_select_interruption_is_bounded_and_preserved(void)
{
	reset_connect_fake();
	connect_result = -1;
	connect_errno = EINPROGRESS;
	select_result = -1;
	select_errno = EINTR;
	errno = 0;
	assert(run_connect_fake() == -1);
	assert(errno == EINTR);
	assert(select_calls == 1 && getsockopt_calls == 0);
	assert(connect_current_flags == O_APPEND);
}

static void
test_completed_connect_propagates_socket_error(void)
{
	reset_connect_fake();
	connect_result = -1;
	connect_errno = EINPROGRESS;
	selected_socket_error = ECONNREFUSED;
	errno = 0;
	assert(run_connect_fake() == -1);
	assert(errno == ECONNREFUSED);
	assert(getsockopt_calls == 1);
	assert(connect_current_flags == O_APPEND);
}

static void
test_immediate_connect_error_is_preserved(void)
{
	reset_connect_fake();
	connect_result = -1;
	connect_errno = EACCES;
	errno = 0;
	assert(run_connect_fake() == -1);
	assert(errno == EACCES);
	assert(select_calls == 0 && getsockopt_calls == 0);
	assert(connect_current_flags == O_APPEND);
}

static void
test_fcntl_restore_failure_fails_closed(void)
{
	reset_connect_fake();
	connect_result = 0;
	connect_fail_set_call = 2;
	connect_fail_set_errno = EBADF;
	errno = 0;
	assert(run_connect_fake() == -1);
	assert(errno == EBADF);
	assert(connect_set_calls == 2);
}

static void
test_invalid_connect_inputs_fail_before_syscalls(void)
{
	struct timeval zero_timeout = {0, 0};
	struct timeval bad_fraction = {0, 1000000L};

	reset_connect_fake();
	errno = 0;
	assert(networkmap_socket_connect_with_timeout(
		-1, (const struct sockaddr *)&connect_address,
		(socklen_t)sizeof(connect_address), &connect_timeout,
		fake_fcntl, fake_connect, fake_select, fake_getsockopt) == -1);
	assert(errno == EINVAL);
	assert(networkmap_socket_connect_with_timeout(
		FD_SETSIZE, (const struct sockaddr *)&connect_address,
		(socklen_t)sizeof(connect_address), &connect_timeout,
		fake_fcntl, fake_connect, fake_select, fake_getsockopt) == -1);
	assert(errno == EINVAL);
	assert(networkmap_socket_connect_with_timeout(
		11, NULL, (socklen_t)sizeof(connect_address), &connect_timeout,
		fake_fcntl, fake_connect, fake_select, fake_getsockopt) == -1);
	assert(errno == EINVAL);
	assert(networkmap_socket_connect_with_timeout(
		11, (const struct sockaddr *)&connect_address,
		(socklen_t)sizeof(connect_address), &zero_timeout,
		fake_fcntl, fake_connect, fake_select, fake_getsockopt) == -1);
	assert(errno == EINVAL);
	assert(networkmap_socket_connect_with_timeout(
		11, (const struct sockaddr *)&connect_address,
		(socklen_t)sizeof(connect_address), &bad_fraction,
		fake_fcntl, fake_connect, fake_select, fake_getsockopt) == -1);
	assert(errno == EINVAL);
	assert(networkmap_socket_connect_with_timeout(
		11, (const struct sockaddr *)&connect_address,
		(socklen_t)sizeof(connect_address), &connect_timeout,
		NULL, fake_connect, fake_select, fake_getsockopt) == -1);
	assert(errno == EINVAL);
	assert(connect_calls == 0 && select_calls == 0 &&
	       getsockopt_calls == 0 && connect_set_calls == 0);
}

static void
test_udp_discovery_sendto_retries_eintr_and_requires_one_complete_datagram(void)
{
	int sockets[2];
	unsigned char request[24];
	unsigned char received[sizeof(request)];

	assert(socketpair(AF_UNIX, SOCK_DGRAM, 0, sockets) == 0);
	memset(request, 0x6b, sizeof(request));
	reset_sendto_fake(sockets[0]);

	/* An interrupted UDP request retries and is delivered once in full. */
	fake_sendto_interruptions = 2U;
	assert(networkmap_socket_sendto_exact_with(
		fake_sendto, sockets[0], request, sizeof(request), NULL, 0U) == 0);
	assert(fake_sendto_calls == 3U);
	assert(recv(sockets[1], received, sizeof(received), 0) ==
	       (ssize_t)sizeof(request));
	assert(memcmp(received, request, sizeof(request)) == 0);

	/* Eight retries plus the initial attempt terminate without sending. */
	reset_sendto_fake(sockets[0]);
	fake_sendto_interruptions =
		NETWORKMAP_SOCKET_SENDTO_MAX_EINTR_RETRIES + 1U;
	errno = 0;
	assert(networkmap_socket_sendto_exact_with(
		fake_sendto, sockets[0], request, sizeof(request), NULL, 0U) == -1);
	assert(errno == EINTR);
	assert(fake_sendto_calls ==
	       NETWORKMAP_SOCKET_SENDTO_MAX_EINTR_RETRIES + 1U);
	errno = 0;
	assert(recv(sockets[1], received, sizeof(received), MSG_DONTWAIT) == -1);
	assert(errno == EAGAIN || errno == EWOULDBLOCK);

	/* Datagram sends are atomic; never accept a short positive result. */
	reset_sendto_fake(sockets[0]);
	fake_sendto_short = 1;
	errno = 0;
	assert(networkmap_socket_sendto_exact_with(
		fake_sendto, sockets[0], request, sizeof(request), NULL, 0U) == -1);
	assert(errno == EIO && fake_sendto_calls == 1U);
	errno = 0;
	assert(recv(sockets[1], received, sizeof(received), MSG_DONTWAIT) == -1);
	assert(errno == EAGAIN || errno == EWOULDBLOCK);

	reset_sendto_fake(sockets[0]);
	fake_sendto_error = EACCES;
	errno = 0;
	assert(networkmap_socket_sendto_exact_with(
		fake_sendto, sockets[0], request, sizeof(request), NULL, 0U) == -1);
	assert(errno == EACCES && fake_sendto_calls == 1U);

	/* Reject malformed arguments before entering the system-call callback. */
	errno = 0;
	assert(networkmap_socket_sendto_exact_with(
		fake_sendto, -1, request, sizeof(request), NULL, 0U) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(networkmap_socket_sendto_exact_with(
		NULL, sockets[0], request, sizeof(request), NULL, 0U) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(networkmap_socket_sendto_exact_with(
		fake_sendto, sockets[0], NULL, sizeof(request), NULL, 0U) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(networkmap_socket_sendto_exact_with(
		fake_sendto, sockets[0], request, sizeof(request), NULL,
		(socklen_t)sizeof(struct sockaddr)) == -1);
	assert(errno == EINVAL);
	assert(fake_sendto_calls == 1U);

	assert(close(sockets[0]) == 0);
	assert(close(sockets[1]) == 0);
}

int
main(void)
{
	struct timeval timeout = {0, 500000};
	struct timeval zero_timeout = {0, 0};
	struct timeval invalid_timeout = {0, 1000000};

	memset(&connect_address, 0, sizeof(connect_address));
	connect_address.sin_family = AF_INET;
	connect_address.sin_port = htons(80);
	connect_address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	test_nonblocking_connect_success_restores_original_flags();
	test_in_progress_connect_waits_for_writable_and_checks_so_error();
	test_connect_timeout_is_reported_and_flags_are_restored();
	test_select_interruption_is_bounded_and_preserved();
	test_completed_connect_propagates_socket_error();
	test_immediate_connect_error_is_preserved();
	test_fcntl_restore_failure_fails_closed();
	test_invalid_connect_inputs_fail_before_syscalls();
	test_udp_discovery_sendto_retries_eintr_and_requires_one_complete_datagram();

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

	puts("networkmap discovery socket timeouts, bounded TCP connect, complete HTTP writes and exact UDP requests: PASS");
	return 0;
}
