#include <assert.h>
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include "../miniupnpd_udp_receive_policy.h"

static ssize_t
receive_datagram(int fd, char *buffer, size_t capacity, int *message_flags)
{
	struct msghdr message;
	struct iovec vector;
	ssize_t received;

	memset(&message, 0, sizeof(message));
	vector.iov_base = buffer;
	vector.iov_len = capacity;
	message.msg_iov = &vector;
	message.msg_iovlen = 1;
	received = recvmsg(fd, &message, 0);
	*message_flags = message.msg_flags;
	return received;
}

static void
test_complete_datagram_at_capacity_is_accepted(void)
{
	int sockets[2];
	int flags = 0;
	char payload[8] = { 'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h' };
	char buffer[8];
	ssize_t received;

	assert(socketpair(AF_UNIX, SOCK_DGRAM, 0, sockets) == 0);
	assert(send(sockets[0], payload, sizeof(payload), 0) ==
	       (ssize_t)sizeof(payload));
	received = receive_datagram(sockets[1], buffer, sizeof(buffer), &flags);
	assert(received == (ssize_t)sizeof(payload));
	assert(miniupnpd_udp_receive_is_complete(received, sizeof(buffer), flags));
	assert(memcmp(buffer, payload, sizeof(payload)) == 0);
	close(sockets[0]);
	close(sockets[1]);
}

static void
test_oversized_datagram_is_rejected(void)
{
	int sockets[2];
	int flags = 0;
	char payload[9] = { 'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h', 'i' };
	char buffer[8];
	ssize_t received;

	assert(socketpair(AF_UNIX, SOCK_DGRAM, 0, sockets) == 0);
	assert(send(sockets[0], payload, sizeof(payload), 0) ==
	       (ssize_t)sizeof(payload));
	received = receive_datagram(sockets[1], buffer, sizeof(buffer), &flags);
	assert(received == (ssize_t)sizeof(buffer));
	assert((flags & MSG_TRUNC) != 0);
	errno = 0;
	assert(!miniupnpd_udp_receive_is_complete(received, sizeof(buffer), flags));
	assert(errno == EMSGSIZE);
	close(sockets[0]);
	close(sockets[1]);
}

static void
test_control_truncation_is_rejected(void)
{
	int sockets[2];
	int descriptors[2];
	char payload = 'x';
	char received_payload;
	union {
		struct cmsghdr align;
		char bytes[CMSG_SPACE(sizeof(int))];
	} send_control;
	struct msghdr send_message;
	struct iovec send_vector;
	struct cmsghdr *header;
	struct msghdr receive_message;
	struct iovec receive_vector;
	ssize_t received;

	assert(socketpair(AF_UNIX, SOCK_DGRAM, 0, sockets) == 0);
	assert(pipe(descriptors) == 0);
	memset(&send_message, 0, sizeof(send_message));
	memset(&send_control, 0, sizeof(send_control));
	send_vector.iov_base = &payload;
	send_vector.iov_len = sizeof(payload);
	send_message.msg_iov = &send_vector;
	send_message.msg_iovlen = 1;
	send_message.msg_control = send_control.bytes;
	send_message.msg_controllen = sizeof(send_control.bytes);
	header = CMSG_FIRSTHDR(&send_message);
	assert(header != NULL);
	header->cmsg_level = SOL_SOCKET;
	header->cmsg_type = SCM_RIGHTS;
	header->cmsg_len = CMSG_LEN(sizeof(int));
	memcpy(CMSG_DATA(header), &descriptors[0], sizeof(int));
	assert(sendmsg(sockets[0], &send_message, 0) == 1);

	memset(&receive_message, 0, sizeof(receive_message));
	receive_vector.iov_base = &received_payload;
	receive_vector.iov_len = sizeof(received_payload);
	receive_message.msg_iov = &receive_vector;
	receive_message.msg_iovlen = 1;
	received = recvmsg(sockets[1], &receive_message, 0);
	assert(received == 1);
	assert((receive_message.msg_flags & MSG_CTRUNC) != 0);
	errno = 0;
	assert(!miniupnpd_udp_receive_is_complete(received,
	                                          sizeof(received_payload),
	                                          receive_message.msg_flags));
	assert(errno == EMSGSIZE);
	close(descriptors[0]);
	close(descriptors[1]);
	close(sockets[0]);
	close(sockets[1]);
}

static void
test_invalid_lengths_and_syscall_errors_fail_closed(void)
{
	errno = EIO;
	assert(!miniupnpd_udp_receive_is_complete(-1, 8, 0));
	assert(errno == EIO);
	assert(!miniupnpd_udp_receive_is_complete(9, 8, 0));
	assert(errno == EMSGSIZE);
	assert(!miniupnpd_udp_receive_is_complete(1, 8, MSG_TRUNC));
	assert(errno == EMSGSIZE);
	assert(!miniupnpd_udp_receive_is_complete(1, 8, MSG_CTRUNC));
	assert(errno == EMSGSIZE);
	assert(miniupnpd_udp_receive_is_complete(8, 8, 0));
}

int
main(void)
{
	test_complete_datagram_at_capacity_is_accepted();
	test_oversized_datagram_is_rejected();
	test_control_truncation_is_rejected();
	test_invalid_lengths_and_syscall_errors_fail_closed();
	puts("MiniUPnP UDP datagram receive framing regression: PASS");
	return 0;
}
