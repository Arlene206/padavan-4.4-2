#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/select.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "logger_lifecycle_lock.h"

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
	lock_fd = logger_lifecycle_lock_acquire_path(path, 0);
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
	lock_fd = logger_lifecycle_lock_acquire_path(path, 0);
	CHECK(lock_fd < 0);
	CHECK(errno == EPERM);
	CHECK(unlink(path) == 0);
	CHECK(unlink(target) == 0);
	return 0;
}

static int
test_serializes_processes_and_preserves_inode(const char *directory)
{
	char path[512], token;
	struct stat before, after;
	int lock_fd, pipe_fds[2], selected, child_status;
	pid_t child;
	fd_set read_set;
	struct timeval timeout;

	CHECK(join_path(path, sizeof(path), directory, "lifecycle") == 0);
	lock_fd = logger_lifecycle_lock_acquire_path(path, 2);
	CHECK(lock_fd >= 0);
	CHECK(fstat(lock_fd, &before) == 0);
	CHECK(S_ISREG(before.st_mode) && before.st_uid == geteuid());
	CHECK(before.st_nlink == 1 && (before.st_mode & 0777) == 0600);
	CHECK(pipe(pipe_fds) == 0);
	child = fork();
	CHECK(child >= 0);
	if (child == 0) {
		int child_lock;

		(void)close(pipe_fds[0]);
		errno = 0;
		child_lock = logger_lifecycle_lock_acquire_path(path, 0);
		if (child_lock >= 0) {
			(void)logger_lifecycle_lock_release(child_lock);
			_exit(10);
		}
		if (errno != EBUSY)
			_exit(11);
		token = 'T';
		if (write(pipe_fds[1], &token, 1) != 1)
			_exit(12);
		child_lock = logger_lifecycle_lock_acquire_path(path, 5);
		if (child_lock < 0)
			_exit(13);
		token = 'L';
		if (write(pipe_fds[1], &token, 1) != 1)
			_exit(14);
		if (logger_lifecycle_lock_release(child_lock) != 0)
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

	CHECK(logger_lifecycle_lock_release(lock_fd) == 0);
	CHECK(stat(path, &after) == 0);
	CHECK(before.st_dev == after.st_dev && before.st_ino == after.st_ino);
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
test_private_lock_directory_requires_sticky_parent(const char *directory)
{
	char private_path[512], squatted_path[512], unsafe_parent[512];
	char unsafe_lock_path[512];
	struct stat st;

	CHECK(chmod(directory, 01777) == 0);
	CHECK(join_path(private_path, sizeof(private_path), directory,
			"logger-private") == 0);
	CHECK(logger_lifecycle_lock_prepare_directory_path(
		      directory, private_path, geteuid()) == 0);
	CHECK(lstat(private_path, &st) == 0);
	CHECK(S_ISDIR(st.st_mode) && st.st_uid == geteuid());
	CHECK((st.st_mode & 07777) == 0700);
	/* Existing, valid private directories are safe to reuse. */
	CHECK(logger_lifecycle_lock_prepare_directory_path(
		      directory, private_path, geteuid()) == 0);

	/* A pre-created ordinary file must never be followed or repaired. */
	CHECK(join_path(squatted_path, sizeof(squatted_path), directory,
			"squatted-file") == 0);
	{
		int fd = open(squatted_path, O_WRONLY | O_CREAT | O_EXCL, 0600);
		CHECK(fd >= 0);
		CHECK(close(fd) == 0);
	}
	errno = 0;
	CHECK(logger_lifecycle_lock_prepare_directory_path(
		      directory, squatted_path, geteuid()) < 0);
	CHECK(errno == EPERM);
	CHECK(unlink(squatted_path) == 0);

	/* A directory with permissive mode is also an unsafe lock parent. */
	CHECK(join_path(unsafe_parent, sizeof(unsafe_parent), directory,
			"unsafe-parent") == 0);
	CHECK(mkdir(unsafe_parent, 0700) == 0);
	CHECK(chmod(unsafe_parent, 0755) == 0);
	CHECK(join_path(unsafe_lock_path, sizeof(unsafe_lock_path),
			unsafe_parent, "lifecycle") == 0);
	errno = 0;
	CHECK(logger_lifecycle_lock_prepare_directory_path(
		      unsafe_parent, unsafe_lock_path, geteuid()) < 0);
	CHECK(errno == EPERM);
	CHECK(rmdir(unsafe_parent) == 0);

	CHECK(rmdir(private_path) == 0);
	CHECK(chmod(directory, 0700) == 0);
	return 0;
}

int
main(void)
{
	char directory[] = "/tmp/logger-lock-test-XXXXXX";

	CHECK(logger_lifecycle_lock_acquire_path(NULL, 0) < 0 && errno == EINVAL);
	CHECK(logger_lifecycle_lock_acquire_path("", 0) < 0 && errno == EINVAL);
	CHECK(logger_lifecycle_lock_release(-1) < 0 && errno == EBADF);
	CHECK(mkdtemp(directory) != NULL);
	CHECK(test_rejects_symlink(directory) == 0);
	CHECK(test_rejects_hard_link(directory) == 0);
	CHECK(test_serializes_processes_and_preserves_inode(directory) == 0);
	CHECK(test_private_lock_directory_requires_sticky_parent(directory) == 0);
	CHECK(rmdir(directory) == 0);
	puts("logger cross-process lifecycle serialization and lock-path integrity: PASS");
	return 0;
}
