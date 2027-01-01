#define _GNU_SOURCE
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/select.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

static unsigned int test_fcntl_eintr_remaining;
static unsigned int test_fcntl_calls;
static unsigned int test_lock_close_calls;

static int
test_vpn_lease_fcntl(int fd, int command, struct flock *lock)
{
	++test_fcntl_calls;
	if ((command == F_SETLKW || command == F_SETLK) &&
	    test_fcntl_eintr_remaining != 0) {
		--test_fcntl_eintr_remaining;
		errno = EINTR;
		return -1;
	}
	return fcntl(fd, command, lock);
}

static int
test_vpn_lease_close(int fd)
{
	++test_lock_close_calls;
	return close(fd);
}

#define VPN_SERVER_LEASE_LOCK_FCNTL test_vpn_lease_fcntl
#define VPN_SERVER_LEASE_LOCK_CLOSE test_vpn_lease_close
#include "vpn_server_lease_lock.h"

static void
test_tmp_directory_trust_policy(void)
{
	struct stat tmp_stat;

	memset(&tmp_stat, 0, sizeof(tmp_stat));
	tmp_stat.st_mode = S_IFDIR | S_ISVTX | 0777;
	tmp_stat.st_uid = (uid_t)0;
	assert(vpn_server_lease_lock_tmp_directory_is_trusted(&tmp_stat) == 0);

	/* A writable but non-sticky parent lets other users unlink the lock name. */
	tmp_stat.st_mode &= ~S_ISVTX;
	errno = 0;
	assert(vpn_server_lease_lock_tmp_directory_is_trusted(&tmp_stat) == -1);
	assert(errno == EPERM);

	/* A sticky regular file or a non-root-owned directory is not a trust root. */
	tmp_stat.st_mode = S_IFREG | S_ISVTX | 0777;
	tmp_stat.st_uid = (uid_t)0;
	errno = 0;
	assert(vpn_server_lease_lock_tmp_directory_is_trusted(&tmp_stat) == -1);
	assert(errno == EPERM);

	tmp_stat.st_mode = S_IFDIR | S_ISVTX | 0777;
	tmp_stat.st_uid = (uid_t)1;
	errno = 0;
	assert(vpn_server_lease_lock_tmp_directory_is_trusted(&tmp_stat) == -1);
	assert(errno == EPERM);

	errno = 0;
	assert(vpn_server_lease_lock_tmp_directory_is_trusted(NULL) == -1);
	assert(errno == EPERM);
}

static void
test_eintr_retries_are_bounded(void)
{
	char directory[] = "/tmp/vpns-ppp-lease-eintr.XXXXXX";
	char path[256];
	int fd, pipefd[2], ready, status;
	pid_t child;
	struct timeval timeout;
	fd_set readfds;

	assert(mkdtemp(directory) != NULL);
	assert(snprintf(path, sizeof(path), "%s/lock", directory) > 0);
	test_fcntl_eintr_remaining = RC_LIFECYCLE_LOCK_MAX_INTERRUPTS;
	test_fcntl_calls = 0;
	test_lock_close_calls = 0;
	fd = vpn_server_lease_lock_acquire(path);
	assert(fd >= 0);
	assert(test_fcntl_calls == RC_LIFECYCLE_LOCK_MAX_INTERRUPTS + 1U);
	assert(test_lock_close_calls == 0U);
	assert(vpn_server_lease_lock_release(fd) == 0);

	test_fcntl_eintr_remaining = RC_LIFECYCLE_LOCK_MAX_INTERRUPTS + 1U;
	test_fcntl_calls = 0;
	test_lock_close_calls = 0;
	errno = 0;
	assert(vpn_server_lease_lock_acquire(path) == -1);
	assert(errno == EINTR);
	assert(test_fcntl_calls == RC_LIFECYCLE_LOCK_MAX_INTERRUPTS + 1U);
	assert(test_lock_close_calls == 1U);

	test_fcntl_eintr_remaining = 0;
	fd = vpn_server_lease_lock_acquire(path);
	assert(fd >= 0);
	test_fcntl_eintr_remaining = RC_LIFECYCLE_LOCK_MAX_INTERRUPTS;
	test_fcntl_calls = 0;
	test_lock_close_calls = 0;
	assert(vpn_server_lease_lock_release(fd) == 0);
	assert(test_fcntl_calls == RC_LIFECYCLE_LOCK_MAX_INTERRUPTS + 1U);
	assert(test_lock_close_calls == 1U);

	fd = vpn_server_lease_lock_acquire(path);
	assert(fd >= 0);
	test_fcntl_eintr_remaining = RC_LIFECYCLE_LOCK_MAX_INTERRUPTS + 1U;
	test_fcntl_calls = 0;
	test_lock_close_calls = 0;
	errno = 0;
	assert(vpn_server_lease_lock_release(fd) == -1);
	assert(errno == EINTR);
	assert(test_fcntl_calls == RC_LIFECYCLE_LOCK_MAX_INTERRUPTS + 1U);
	assert(test_lock_close_calls == 1U);

	test_fcntl_eintr_remaining = 0;
	assert(pipe(pipefd) == 0);
	child = fork();
	assert(child >= 0);
	if (child == 0) {
		int child_fd;
		char marker;
		close(pipefd[0]);
		child_fd = vpn_server_lease_lock_acquire(path);
		if (child_fd < 0)
			_exit(41);
		marker = 'A';
		if (write(pipefd[1], &marker, 1) != 1)
			_exit(42);
		if (vpn_server_lease_lock_release(child_fd) != 0)
			_exit(43);
		_exit(0);
	}
	close(pipefd[1]);
	FD_ZERO(&readfds);
	FD_SET(pipefd[0], &readfds);
	timeout.tv_sec = 2;
	timeout.tv_usec = 0;
	ready = select(pipefd[0] + 1, &readfds, NULL, NULL, &timeout);
	assert(ready == 1);
	{
		char marker;
		assert(read(pipefd[0], &marker, 1) == 1 && marker == 'A');
	}
	assert(waitpid(child, &status, 0) == child);
	assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);
	close(pipefd[0]);
	assert(unlink(path) == 0);
	assert(rmdir(directory) == 0);
}

int
main(void)
{
	test_tmp_directory_trust_policy();
	test_eintr_retries_are_bounded();
	puts("VPN PPP-only lease lock bounded EINTR regression: PASS");
	return 0;
}
