#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "inicd_lifecycle_lock.h"
#include "service_start_status.h"

#define CHECK(condition) do { \
	if (!(condition)) { \
		fprintf(stderr, "%s:%d: check failed: %s (errno=%d)\n", \
			__FILE__, __LINE__, #condition, errno); \
		return 1; \
	} \
} while (0)

static int
join_path(char *path, size_t path_size, const char *directory,
	  const char *name)
{
	int length = snprintf(path, path_size, "%s/%s", directory, name);

	if (length < 0 || (size_t)length >= path_size) {
		errno = ENAMETOOLONG;
		return -1;
	}
	return 0;
}

static int
test_rejects_untrusted_tmp_directory_metadata(void)
{
	errno = 0;
	CHECK(inicd_lifecycle_lock_tmp_directory_status(
		      S_IFDIR | S_ISVTX | 0777, (uid_t)0) == 0);

	errno = 0;
	CHECK(inicd_lifecycle_lock_tmp_directory_status(
		      S_IFDIR | 0777, (uid_t)0) == -1);
	CHECK(errno == EPERM);

	errno = 0;
	CHECK(inicd_lifecycle_lock_tmp_directory_status(
		      S_IFDIR | S_ISVTX | 0777, (uid_t)1000) == -1);
	CHECK(errno == EPERM);

	errno = 0;
	CHECK(inicd_lifecycle_lock_tmp_directory_status(
		      S_IFREG | S_ISVTX | 0777, (uid_t)0) == -1);
	CHECK(errno == EPERM);
	return 0;
}

static int
test_rejects_symlink(const char *directory)
{
	char target[512], path[512];
	int fd, lock_fd;

	CHECK(join_path(target, sizeof(target), directory, "target") == 0);
	CHECK(join_path(path, sizeof(path), directory, "symlink") == 0);
	fd = open(target, O_WRONLY | O_CREAT | O_EXCL, 0600);
	CHECK(fd >= 0);
	CHECK(close(fd) == 0);
	CHECK(symlink(target, path) == 0);
	errno = 0;
	lock_fd = inicd_lifecycle_lock_acquire_path(path, 0);
	CHECK(lock_fd < 0);
	CHECK(errno == ELOOP);
	CHECK(unlink(path) == 0);
	CHECK(unlink(target) == 0);
	return 0;
}

static int
test_rejects_hard_link(const char *directory)
{
	char target[512], path[512];
	int fd, lock_fd;

	CHECK(join_path(target, sizeof(target), directory, "hardlink-target") == 0);
	CHECK(join_path(path, sizeof(path), directory, "hardlink") == 0);
	fd = open(target, O_WRONLY | O_CREAT | O_EXCL, 0600);
	CHECK(fd >= 0);
	CHECK(close(fd) == 0);
	CHECK(link(target, path) == 0);
	errno = 0;
	lock_fd = inicd_lifecycle_lock_acquire_path(path, 0);
	CHECK(lock_fd < 0);
	CHECK(errno == EPERM);
	CHECK(unlink(path) == 0);
	CHECK(unlink(target) == 0);
	return 0;
}

static int
test_serializes_processes_and_reports_timeout(const char *directory)
{
	char path[512], token;
	int lock_fd, pipe_fds[2], selected, child_status;
	pid_t child;
	fd_set read_set;
	struct timeval timeout;

	CHECK(join_path(path, sizeof(path), directory, "lifecycle") == 0);
	lock_fd = inicd_lifecycle_lock_acquire_path(path, 2);
	CHECK(lock_fd >= 0);
	CHECK(pipe(pipe_fds) == 0);
	child = fork();
	CHECK(child >= 0);
	if (child == 0) {
		int child_lock;

		(void)close(pipe_fds[0]);
		errno = 0;
		child_lock = inicd_lifecycle_lock_acquire_path(path, 0);
		if (child_lock >= 0) {
			(void)inicd_lifecycle_lock_release(child_lock);
			_exit(10);
		}
		if (errno != EBUSY)
			_exit(11);
		token = 'T';
		if (write(pipe_fds[1], &token, 1) != 1)
			_exit(12);
		child_lock = inicd_lifecycle_lock_acquire_path(path, 5);
		if (child_lock < 0)
			_exit(13);
		token = 'L';
		if (write(pipe_fds[1], &token, 1) != 1)
			_exit(14);
		if (inicd_lifecycle_lock_release(child_lock) != 0)
			_exit(15);
		(void)close(pipe_fds[1]);
		_exit(0);
	}
	CHECK(close(pipe_fds[1]) == 0);
	CHECK(read(pipe_fds[0], &token, 1) == 1);
	CHECK(token == 'T');

	FD_ZERO(&read_set);
	FD_SET(pipe_fds[0], &read_set);
	timeout.tv_sec = 0;
	timeout.tv_usec = 200000;
	selected = select(pipe_fds[0] + 1, &read_set, NULL, NULL, &timeout);
	CHECK(selected == 0);

	CHECK(inicd_lifecycle_lock_release(lock_fd) == 0);
	FD_ZERO(&read_set);
	FD_SET(pipe_fds[0], &read_set);
	timeout.tv_sec = 3;
	timeout.tv_usec = 0;
	selected = select(pipe_fds[0] + 1, &read_set, NULL, NULL, &timeout);
	CHECK(selected == 1);
	CHECK(read(pipe_fds[0], &token, 1) == 1);
	CHECK(token == 'L');
	CHECK(close(pipe_fds[0]) == 0);
	CHECK(waitpid(child, &child_status, 0) == child);
	CHECK(WIFEXITED(child_status));
	CHECK(WEXITSTATUS(child_status) == 0);
	CHECK(unlink(path) == 0);
	return 0;
}

static int
test_stop_error_errno_survives_diagnostics(void)
{
	int captured_errno;

	captured_errno = ELOOP;
	errno = EBUSY; /* Simulate logmessage() replacing errno. */
	rc_service_lifecycle_restore_errno(captured_errno);
	CHECK(errno == ELOOP);

	captured_errno = EIO;
	errno = EINTR; /* Simulate the lock-release diagnostic changing errno. */
	rc_service_lifecycle_restore_errno(captured_errno);
	CHECK(errno == EIO);
	return 0;
}

int
main(void)
{
	char directory[] = "/tmp/inicd-lock-test-XXXXXX";

	CHECK(mkdtemp(directory) != NULL);
	CHECK(test_rejects_untrusted_tmp_directory_metadata() == 0);
	CHECK(test_rejects_symlink(directory) == 0);
	CHECK(test_rejects_hard_link(directory) == 0);
	CHECK(test_serializes_processes_and_reports_timeout(directory) == 0);
	CHECK(test_stop_error_errno_survives_diagnostics() == 0);
	CHECK(rmdir(directory) == 0);
	puts("iNIC lifecycle lock regression: PASS");
	return 0;
}
