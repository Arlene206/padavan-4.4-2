#include <assert.h>
#include <errno.h>
#include <signal.h>
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "llmnr_tcp_policy.h"

static void
write_all(int fd, const void *data, size_t length)
{
	const unsigned char *cursor = (const unsigned char *)data;
	size_t offset = 0;

	while (offset < length) {
		ssize_t written = write(fd, cursor + offset, length - offset);
		if (written < 0 && errno == EINTR)
			continue;
		assert(written > 0);
		offset += (size_t)written;
	}
}

static void
test_prefix_boundaries(void)
{
	uint8_t prefix[2];
	size_t length = 0;

	assert(llmnr_tcp_frame_prefix(17, prefix) == 0);
	assert(prefix[0] == 0 && prefix[1] == 17);
	assert(llmnr_tcp_frame_length(prefix, 17, &length) == 0);
	assert(length == 17);

	assert(llmnr_tcp_frame_prefix(65535, prefix) == 0);
	assert(prefix[0] == 0xff && prefix[1] == 0xff);
	assert(llmnr_tcp_frame_length(prefix, 65535, &length) == 0);
	assert(length == 65535);

	prefix[0] = 0;
	prefix[1] = 16;
	errno = 0;
	assert(llmnr_tcp_frame_length(prefix, 65535, &length) == -1);
	assert(errno == EMSGSIZE);
	prefix[0] = 0;
	prefix[1] = 17;
	errno = 0;
	assert(llmnr_tcp_frame_length(prefix, 16, &length) == -1);
	assert(errno == EMSGSIZE);
	errno = 0;
	assert(llmnr_tcp_frame_prefix(65536, prefix) == -1);
	assert(errno == EMSGSIZE);
	assert(llmnr_tcp_frame_prefix(17, NULL) == -1);
	assert(llmnr_tcp_frame_length(NULL, 17, &length) == -1);
}

static void
test_fragmented_frame_read(void)
{
	int sockets[2];
	pid_t child;
	uint8_t payload[21], *received = NULL;
	size_t received_length = 0;
	struct timespec deadline;
	uint8_t prefix[2];

	memset(payload, 0x5a, sizeof(payload));
	payload[0] = 0x12;
	payload[1] = 0x34;
	assert(llmnr_tcp_frame_prefix(sizeof(payload), prefix) == 0);
	assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
	child = fork();
	assert(child >= 0);
	if (child == 0) {
		close(sockets[0]);
		write_all(sockets[1], prefix, 1);
		usleep(20000);
		write_all(sockets[1], prefix + 1, 1);
		usleep(20000);
		write_all(sockets[1], payload, 7);
		usleep(20000);
		write_all(sockets[1], payload + 7, sizeof(payload) - 7);
		close(sockets[1]);
		_exit(0);
	}

	close(sockets[1]);
	assert(wsd_http_deadline_after_ms(&deadline, 1000) == 0);
	assert(llmnr_tcp_read_frame(sockets[0], &received,
				    &received_length, &deadline) == 0);
	assert(received_length == sizeof(payload));
	assert(memcmp(received, payload, sizeof(payload)) == 0);
	free(received);
	close(sockets[0]);
	{
		int status;
		assert(waitpid(child, &status, 0) == child);
		assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);
	}
}

static void
test_incomplete_frame_fails_closed(void)
{
	int sockets[2];
	uint8_t prefix[2] = {0, 17};
	uint8_t partial[3] = {1, 2, 3};
	uint8_t *received = NULL;
	size_t received_length = 0;
	struct timespec deadline;

	assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
	write_all(sockets[1], prefix, sizeof(prefix));
	write_all(sockets[1], partial, sizeof(partial));
	close(sockets[1]);
	assert(wsd_http_deadline_after_ms(&deadline, 500) == 0);
	errno = 0;
	assert(llmnr_tcp_read_frame(sockets[0], &received,
				    &received_length, &deadline) == -1);
	assert(errno == ECONNRESET);
	assert(received == NULL && received_length == 0);
	close(sockets[0]);
}

static void
test_invalid_prefix_is_rejected_without_body_read(void)
{
	int sockets[2];
	uint8_t prefix[2] = {0, 16};
	uint8_t *received = NULL;
	size_t received_length = 0;
	struct timespec deadline;

	assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
	write_all(sockets[1], prefix, sizeof(prefix));
	assert(wsd_http_deadline_after_ms(&deadline, 500) == 0);
	errno = 0;
	assert(llmnr_tcp_read_frame(sockets[0], &received,
				    &received_length, &deadline) == -1);
	assert(errno == EMSGSIZE);
	assert(received == NULL && received_length == 0);
	close(sockets[0]);
	close(sockets[1]);
}

static void
test_slow_trickle_cannot_extend_absolute_deadline(void)
{
	int sockets[2];
	pid_t child;
	uint8_t *received = NULL;
	size_t received_length = 0;
	struct timespec deadline;

	assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
	child = fork();
	assert(child >= 0);
	if (child == 0) {
		const uint8_t prefix[2] = {0, 17};
		const uint8_t byte = 0;
		close(sockets[0]);
		(void)signal(SIGPIPE, SIG_IGN);
		write_all(sockets[1], prefix, sizeof(prefix));
		for (;;) {
			if (write(sockets[1], &byte, 1) != 1)
				_exit(0);
			usleep(30000);
		}
	}

	close(sockets[1]);
	assert(wsd_http_deadline_after_ms(&deadline, 120) == 0);
	errno = 0;
	assert(llmnr_tcp_read_frame(sockets[0], &received,
				    &received_length, &deadline) == -1);
	assert(errno == ETIMEDOUT);
	assert(received == NULL && received_length == 0);
	close(sockets[0]);
	{
		int status;
		assert(waitpid(child, &status, 0) == child);
		assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);
	}
}

static void
test_send_frame_uses_dns_length_prefix(void)
{
	int sockets[2];
	uint8_t payload[19], *received = NULL;
	size_t received_length = 0;
	struct timespec deadline;

	memset(payload, 0xa5, sizeof(payload));
	assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
	assert(llmnr_tcp_send_frame(sockets[0], payload, sizeof(payload),
				    send) == 0);
	assert(wsd_http_deadline_after_ms(&deadline, 500) == 0);
	assert(llmnr_tcp_read_frame(sockets[1], &received,
				    &received_length, &deadline) == 0);
	assert(received_length == sizeof(payload));
	assert(memcmp(received, payload, sizeof(payload)) == 0);
	free(received);
	close(sockets[0]);
	close(sockets[1]);
}

int
main(void)
{
	test_prefix_boundaries();
	test_fragmented_frame_read();
	test_incomplete_frame_fails_closed();
	test_invalid_prefix_is_rejected_without_body_read();
	test_slow_trickle_cannot_extend_absolute_deadline();
	test_send_frame_uses_dns_length_prefix();
	return 0;
}
