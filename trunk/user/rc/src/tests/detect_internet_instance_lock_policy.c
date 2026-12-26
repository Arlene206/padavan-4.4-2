#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "detect_internet_instance_lock_policy.h"

enum {
	STAT_VALID,
	STAT_BAD_TYPE,
	STAT_BAD_OWNER,
	STAT_BAD_LINKS,
	STAT_BAD_MODE
};

static int fake_stat_state;
static unsigned int close_calls;
static int seen_flags;
static mode_t seen_mode;

static int
test_open(const char *path, int flags, mode_t mode)
{
	seen_flags = flags;
	seen_mode = mode;
	return open(path, flags, mode);
}

static int
test_stat(int fd, struct stat *metadata)
{
	if (fstat(fd, metadata) < 0)
		return -1;
	metadata->st_uid = 0;
	metadata->st_mode = (metadata->st_mode & S_IFMT) | 0600;
	switch (fake_stat_state) {
	case STAT_BAD_TYPE:
		metadata->st_mode = S_IFIFO | 0600;
		break;
	case STAT_BAD_OWNER:
		metadata->st_uid = 1;
		break;
	case STAT_BAD_LINKS:
		metadata->st_nlink = 2;
		break;
	case STAT_BAD_MODE:
		metadata->st_mode |= 0020;
		break;
	default:
		break;
	}
	return 0;
}

static int
test_flock(int fd, int operation)
{
	return flock(fd, operation);
}

static int
test_close(int fd)
{
	close_calls++;
	return close(fd);
}

static int
acquire_lock(const char *path, int *fd)
{
	return detect_internet_instance_lock_acquire_with_ops(
		path, fd, test_open, test_stat, test_flock, test_close);
}

static int
make_lock_path(char path[], const char *prefix)
{
	int fd;

	if (snprintf(path, 128, "/tmp/%s.XXXXXX", prefix) >= 128)
		return -1;
	fd = mkstemp(path);
	if (fd < 0)
		return -1;
	if (fchmod(fd, 0600) != 0) {
		int saved_errno = errno;
		close(fd);
		unlink(path);
		errno = saved_errno;
		return -1;
	}
	return fd;
}

static void
test_metadata_validation(void)
{
	struct stat metadata;

	memset(&metadata, 0, sizeof(metadata));
	metadata.st_mode = S_IFREG | 0600;
	metadata.st_uid = 0;
	metadata.st_nlink = 1;
	assert(detect_internet_instance_lock_validate_stat(&metadata) == 0);
	assert(detect_internet_instance_lock_validate_stat(NULL) == EINVAL);
	metadata.st_mode = S_IFIFO | 0600;
	assert(detect_internet_instance_lock_validate_stat(&metadata) == EPERM);
	metadata.st_mode = S_IFREG | 0600;
	metadata.st_uid = 1;
	assert(detect_internet_instance_lock_validate_stat(&metadata) == EPERM);
	metadata.st_uid = 0;
	metadata.st_nlink = 2;
	assert(detect_internet_instance_lock_validate_stat(&metadata) == EPERM);
	metadata.st_nlink = 1;
	metadata.st_mode |= 0020;
	assert(detect_internet_instance_lock_validate_stat(&metadata) == EPERM);
}

static void
test_untrusted_files_are_rejected_and_closed(void)
{
	char path[128];
	int seed, fd, status, state;

	seed = make_lock_path(path, "padavan-detect-internet-lock");
	assert(seed >= 0);
	assert(close(seed) == 0);
	for (state = STAT_BAD_TYPE; state <= STAT_BAD_MODE; state++) {
		fake_stat_state = state;
		close_calls = 0;
		fd = -1;
		status = acquire_lock(path, &fd);
		assert(status == EPERM && errno == EPERM);
		assert(fd == -1 && close_calls == 1);
	}
	assert(unlink(path) == 0);
}

static void
test_symlink_is_rejected_before_stat(void)
{
	char target[128], link_path[160];
	int seed, fd = -1, status;

	seed = make_lock_path(target, "padavan-detect-internet-target");
	assert(seed >= 0);
	assert(close(seed) == 0);
	assert(snprintf(link_path, sizeof(link_path), "%s.link", target) <
	       (int)sizeof(link_path));
	assert(symlink(target, link_path) == 0);
	close_calls = 0;
	status = acquire_lock(link_path, &fd);
	assert(status == ELOOP && errno == ELOOP);
	assert(fd == -1 && close_calls == 0);
	assert(unlink(link_path) == 0);
	assert(unlink(target) == 0);
}

static void
test_hardlink_is_rejected_and_descriptor_closed(void)
{
	char path[128], hardlink_path[160];
	int seed, fd = -1, status;

	seed = make_lock_path(path, "padavan-detect-internet-hardlink");
	assert(seed >= 0);
	assert(close(seed) == 0);
	assert(snprintf(hardlink_path, sizeof(hardlink_path), "%s.hard", path) <
	       (int)sizeof(hardlink_path));
	assert(link(path, hardlink_path) == 0);
	fake_stat_state = STAT_VALID;
	close_calls = 0;
	status = acquire_lock(path, &fd);
	assert(status == EPERM && errno == EPERM);
	assert(fd == -1 && close_calls == 1);
	assert(unlink(hardlink_path) == 0);
	assert(unlink(path) == 0);
}

static void
test_exclusive_lock_serializes_competing_processes(void)
{
	char path[128];
	pid_t child;
	int seed, owner = -1, status, child_status;

	seed = make_lock_path(path, "padavan-detect-internet-contention");
	assert(seed >= 0);
	assert(close(seed) == 0);
	fake_stat_state = STAT_VALID;
	seen_flags = 0;
	seen_mode = 0;
	assert(acquire_lock(path, &owner) == 0 && owner >= 0);
	assert((seen_flags & O_CREAT) != 0 && (seen_flags & O_RDWR) != 0);
	assert((seen_flags & O_CLOEXEC) != 0 && (seen_flags & O_NOFOLLOW) != 0);
	assert(seen_mode == 0600);

	child = fork();
	assert(child >= 0);
	if (child == 0) {
		int contender = -1;
		status = acquire_lock(path, &contender);
		if ((status == EWOULDBLOCK || status == EAGAIN) && contender == -1)
			_exit(0);
		if (contender >= 0)
			(void)close(contender);
		_exit(1);
	}
	assert(waitpid(child, &child_status, 0) == child);
	assert(WIFEXITED(child_status) && WEXITSTATUS(child_status) == 0);
	assert(close(owner) == 0);
	owner = -1;
	assert(acquire_lock(path, &owner) == 0 && owner >= 0);
	assert(close(owner) == 0);
	assert(unlink(path) == 0);
}

static void
test_invalid_arguments_fail_closed(void)
{
	char path[128];
	int seed, fd = 7;

	assert(detect_internet_instance_lock_acquire_with_ops(
		NULL, &fd, test_open, test_stat, test_flock, test_close) == EINVAL);
	assert(fd == -1);
	assert(detect_internet_instance_lock_acquire_with_ops(
		"/tmp/unused", NULL, test_open, test_stat, test_flock, test_close) == EINVAL);
	assert(detect_internet_instance_lock_acquire_with_ops(
		"/tmp/unused", &fd, NULL, test_stat, test_flock, test_close) == EINVAL);
	assert(detect_internet_instance_lock_acquire(NULL, &fd) == EINVAL);
	assert(fd == -1);

	seed = make_lock_path(path, "padavan-detect-internet-arguments");
	assert(seed >= 0);
	assert(close(seed) == 0);
	fake_stat_state = STAT_VALID;
	assert(acquire_lock(path, &fd) == 0 && fd >= 0);
	assert(close(fd) == 0);
	assert(unlink(path) == 0);
}

int
main(void)
{
	test_metadata_validation();
	test_untrusted_files_are_rejected_and_closed();
	test_symlink_is_rejected_before_stat();
	test_hardlink_is_rejected_and_descriptor_closed();
	test_exclusive_lock_serializes_competing_processes();
	test_invalid_arguments_fail_closed();
	puts("detect_internet singleton lock regression: PASS");
	return 0;
}
