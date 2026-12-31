#include <assert.h>
#include <errno.h>
#include <stddef.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/uio.h>
#include <unistd.h>
#include "wsd_datagram_receive_policy.h"

static void test_exact_capacity_is_accepted(void)
{
	errno = 0;
	assert(!wsd_datagram_receive_is_truncated(8, 8, 0));
	assert(errno == 0);
}
static void test_over_capacity_length_is_rejected(void)
{
	errno = 0;
	assert(wsd_datagram_receive_is_truncated(9, 8, 0));
	assert(errno == EMSGSIZE);
}
static void test_truncation_flag_is_rejected_even_when_length_fits(void)
{
	errno = 0;
	assert(wsd_datagram_receive_is_truncated(8, 8, MSG_TRUNC));
	assert(errno == EMSGSIZE);
}
static void test_receive_error_is_preserved(void)
{
	errno = EINTR;
	assert(!wsd_datagram_receive_is_truncated(-1, 8, 0));
	assert(errno == EINTR);
}
static void test_real_datagram_truncation_is_reported_by_recvmsg(void)
{
	int sockets[2];
	char payload[16];
	char buffer[8];
	struct iovec iov;
	struct msghdr message;
	ssize_t received;
	memset(payload, 'x', sizeof(payload));
	assert(socketpair(AF_UNIX, SOCK_DGRAM, 0, sockets) == 0);
	assert(send(sockets[0], payload, sizeof(payload), 0) == (ssize_t)sizeof(payload));
	memset(&message, 0, sizeof(message));
	iov.iov_base = buffer;
	iov.iov_len = sizeof(buffer);
	message.msg_iov = &iov;
	message.msg_iovlen = 1;
	received = recvmsg(sockets[1], &message, 0);
	assert(received == (ssize_t)sizeof(buffer));
	assert((message.msg_flags & MSG_TRUNC) != 0);
	errno = 0;
	assert(wsd_datagram_receive_is_truncated(received, iov.iov_len, message.msg_flags));
	assert(errno == EMSGSIZE);
	close(sockets[0]);
	close(sockets[1]);
}
int main(void)
{
	test_exact_capacity_is_accepted();
	test_over_capacity_length_is_rejected();
	test_truncation_flag_is_rejected_even_when_length_fits();
	test_receive_error_is_preserved();
	test_real_datagram_truncation_is_reported_by_recvmsg();
	return 0;
}
