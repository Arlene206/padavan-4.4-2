#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static unsigned int test_write_interruptions;
static unsigned int test_read_interruptions_remaining;
static unsigned int test_read_success_calls_before_interrupt;

static ssize_t
test_pidfile_write(int fd, const void *buffer, size_t length)
{
	if (test_write_interruptions > 0) {
		--test_write_interruptions;
		errno = EINTR;
		return -1;
	}
	return write(fd, buffer, length);
}

static ssize_t
test_pidfile_read(int fd, void *buffer, size_t length)
{
	if (test_read_interruptions_remaining > 0) {
		if (test_read_success_calls_before_interrupt > 0) {
			--test_read_success_calls_before_interrupt;
		} else {
			--test_read_interruptions_remaining;
			errno = EINTR;
			return -1;
		}
	}
	return read(fd, buffer, length);
}

#define INFOSVR_PIDFILE_WRITE test_pidfile_write
#define INFOSVR_PIDFILE_READ test_pidfile_read
#include "infosvr_pidfile_policy.h"

static void
read_exact(int fd, const char *expected)
{
	char actual[32];
	ssize_t amount;
	size_t length = strlen(expected);

	assert(length < sizeof(actual));
	assert(lseek(fd, 0, SEEK_SET) == 0);
	amount = read(fd, actual, sizeof(actual));
	assert(amount == (ssize_t)length);
	assert(memcmp(actual, expected, length) == 0);
}

int
main(void)
{
	char path[] = "/tmp/infosvr-pidfile.XXXXXX";
	int owner_fd;
	int contender_fd;
	int result;

	owner_fd = mkstemp(path);
	assert(owner_fd >= 0);
	assert(infosvr_pidfile_try_exclusive_lock(owner_fd) == 0);
	/* A bounded burst of interruptions is retried and makes progress. */
	test_write_interruptions = INFOSVR_PIDFILE_MAX_INTERRUPTS;
	assert(infosvr_pidfile_write(owner_fd, (pid_t)4321) == 0);

	/* A persistent signal storm fails instead of pinning startup forever. */
	test_write_interruptions = INFOSVR_PIDFILE_MAX_INTERRUPTS + 1U;
	errno = 0;
	assert(infosvr_pidfile_write(owner_fd, (pid_t)5432) == -1);
	assert(errno == EINTR);
	test_write_interruptions = 0;
	assert(infosvr_pidfile_write(owner_fd, (pid_t)4321) == 0);

	/* Bounded EINTR retries cover both the PID bytes and the final EOF read. */
	test_read_interruptions_remaining = INFOSVR_PIDFILE_MAX_INTERRUPTS;
	assert(infosvr_pidfile_matches(owner_fd, (pid_t)4321) == 1);
	test_read_interruptions_remaining = INFOSVR_PIDFILE_MAX_INTERRUPTS + 1U;
	errno = 0;
	assert(infosvr_pidfile_matches(owner_fd, (pid_t)4321) == -1);
	assert(errno == EINTR);
	test_read_interruptions_remaining = 0;

	test_read_success_calls_before_interrupt = 1U;
	test_read_interruptions_remaining = INFOSVR_PIDFILE_MAX_INTERRUPTS;
	assert(infosvr_pidfile_matches(owner_fd, (pid_t)4321) == 1);
	test_read_success_calls_before_interrupt = 1U;
	test_read_interruptions_remaining = INFOSVR_PIDFILE_MAX_INTERRUPTS + 1U;
	errno = 0;
	assert(infosvr_pidfile_matches(owner_fd, (pid_t)4321) == -1);
	assert(errno == EINTR);
	test_read_success_calls_before_interrupt = 0;
	test_read_interruptions_remaining = 0;

	assert(infosvr_pidfile_matches(owner_fd, (pid_t)4321) == 1);
	assert(infosvr_pidfile_matches(owner_fd, (pid_t)4322) == 0);
	read_exact(owner_fd, "4321");

	contender_fd = open(path, O_RDWR);
	assert(contender_fd >= 0);
	errno = 0;
	result = infosvr_pidfile_try_exclusive_lock(contender_fd);
	assert(result == -1);
	assert(errno == EWOULDBLOCK || errno == EAGAIN);
	/* A contender must not truncate or replace the active owner's record. */
	read_exact(contender_fd, "4321");
	assert(infosvr_pidfile_matches(contender_fd, (pid_t)4321) == 1);
	assert(infosvr_pidfile_matches(contender_fd, (pid_t)4322) == 0);

	assert(close(owner_fd) == 0);
	assert(infosvr_pidfile_try_exclusive_lock(contender_fd) == 0);
	assert(infosvr_pidfile_write(contender_fd, (pid_t)9876) == 0);
	assert(infosvr_pidfile_matches(contender_fd, (pid_t)4321) == 0);
	assert(infosvr_pidfile_matches(contender_fd, (pid_t)9876) == 1);
	read_exact(contender_fd, "9876");

	errno = 0;
	assert(infosvr_pidfile_write(contender_fd, (pid_t)0) == -1);
	assert(errno == EINVAL);
	read_exact(contender_fd, "9876");
	errno = 0;
	assert(infosvr_pidfile_matches(contender_fd, (pid_t)0) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(infosvr_pidfile_try_exclusive_lock(-1) == -1);
	assert(errno == EBADF);

	assert(close(contender_fd) == 0);
	assert(unlink(path) == 0);
	puts("infosvr PID-file exclusive lock, complete publication and owner cleanup policy: PASS");
	return 0;
}
