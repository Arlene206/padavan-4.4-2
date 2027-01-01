#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "gpio_btn_instance_lock_policy.h"

enum { STAT_VALID, STAT_BAD_TYPE, STAT_BAD_OWNER, STAT_BAD_LINKS, STAT_BAD_MODE };
static int fake_stat_state;
static int seen_flags;
static mode_t seen_mode;
static unsigned int close_calls;

static int test_open(const char *path, int flags, mode_t mode)
{
	seen_flags = flags;
	seen_mode = mode;
	return open(path, flags, mode);
}

static int test_stat(int fd, struct stat *metadata)
{
	if (fstat(fd, metadata) < 0)
		return -1;
	metadata->st_uid = 0;
	metadata->st_nlink = 1;
	metadata->st_mode = (metadata->st_mode & S_IFMT) | 0600;
	switch (fake_stat_state) {
	case STAT_BAD_TYPE: metadata->st_mode = S_IFIFO | 0600; break;
	case STAT_BAD_OWNER: metadata->st_uid = 1; break;
	case STAT_BAD_LINKS: metadata->st_nlink = 2; break;
	case STAT_BAD_MODE: metadata->st_mode |= 0020; break;
	default: break;
	}
	return 0;
}

static int test_flock(int fd, int operation)
{
	return flock(fd, operation);
}

static int test_close(int fd)
{
	close_calls++;
	return close(fd);
}

static int acquire_lock(const char *path, int *fd)
{
	return gpio_btn_instance_lock_acquire_with_ops(
		path, fd, test_open, test_stat, test_flock, test_close);
}

static int probe_lock(const char *path, int *locked)
{
	return gpio_btn_instance_lock_probe_with_ops(
		path, locked, test_open, test_stat, test_flock, test_close);
}

static void test_probe_distinguishes_ready_from_unready_lock(void)
{
	char path[] = "/tmp/padavan-gpio-btn-ready.XXXXXX";
	int seed, owner = -1, locked = -1;

	seed = mkstemp(path);
	assert(seed >= 0);
	assert(fchmod(seed, 0600) == 0);
	assert(close(seed) == 0);
	fake_stat_state = STAT_VALID;
	assert(probe_lock(path, &locked) == 0 && locked == 0);
	assert(acquire_lock(path, &owner) == 0 && owner >= 0);
	assert(probe_lock(path, &locked) == 0 && locked == 1);
	assert(close(owner) == 0);
	assert(probe_lock(path, &locked) == 0 && locked == 0);
	assert(unlink(path) == 0);
}

static void test_probe_rejects_symlink_and_bad_arguments(void)
{
	char target[] = "/tmp/padavan-gpio-btn-ready-target.XXXXXX";
	char link_path[] = "/tmp/padavan-gpio-btn-ready-link.XXXXXX";
	int target_fd, link_fd, locked = 1;

	target_fd = mkstemp(target);
	assert(target_fd >= 0);
	assert(fchmod(target_fd, 0600) == 0);
	assert(close(target_fd) == 0);
	link_fd = mkstemp(link_path);
	assert(link_fd >= 0);
	assert(close(link_fd) == 0);
	assert(unlink(link_path) == 0);
	assert(symlink(target, link_path) == 0);
	fake_stat_state = STAT_VALID;
	assert(probe_lock(link_path, &locked) == ELOOP);
	assert(errno == ELOOP && locked == 0);
	assert(unlink(link_path) == 0);
	assert(unlink(target) == 0);
	assert(probe_lock(NULL, &locked) == EINVAL);
	assert(errno == EINVAL && locked == 0);
	assert(gpio_btn_instance_lock_probe_with_ops(
		"/tmp/unused", NULL, test_open, test_stat, test_flock, test_close) == EINVAL);
}

static void test_metadata_validation(void)
{
	struct stat metadata;
	memset(&metadata, 0, sizeof(metadata));
	metadata.st_mode = S_IFREG | 0600;
	metadata.st_uid = 0;
	metadata.st_nlink = 1;
	assert(gpio_btn_instance_lock_validate_stat(&metadata) == 0);
	assert(gpio_btn_instance_lock_validate_stat(NULL) == EINVAL);
	metadata.st_mode = S_IFIFO | 0600;
	assert(gpio_btn_instance_lock_validate_stat(&metadata) == EPERM);
	metadata.st_mode = S_IFREG | 0600;
	metadata.st_uid = 1;
	assert(gpio_btn_instance_lock_validate_stat(&metadata) == EPERM);
	metadata.st_uid = 0;
	metadata.st_nlink = 2;
	assert(gpio_btn_instance_lock_validate_stat(&metadata) == EPERM);
	metadata.st_nlink = 1;
	metadata.st_mode |= 0020;
	assert(gpio_btn_instance_lock_validate_stat(&metadata) == EPERM);
}

static void test_untrusted_lock_files_close_descriptor(void)
{
	char path[] = "/tmp/padavan-gpio-btn-lock.XXXXXX";
	int seed, fd, status, state;
	seed = mkstemp(path);
	assert(seed >= 0);
	assert(fchmod(seed, 0600) == 0);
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

static void test_symlink_lock_path_is_rejected(void)
{
	char target[] = "/tmp/padavan-gpio-btn-target.XXXXXX";
	char link_path[] = "/tmp/padavan-gpio-btn-link.XXXXXX";
	int target_fd, link_fd, fd = -1;
	target_fd = mkstemp(target);
	assert(target_fd >= 0);
	assert(fchmod(target_fd, 0600) == 0);
	assert(close(target_fd) == 0);
	link_fd = mkstemp(link_path);
	assert(link_fd >= 0);
	assert(close(link_fd) == 0);
	assert(unlink(link_path) == 0);
	assert(symlink(target, link_path) == 0);
	fake_stat_state = STAT_VALID;
	assert(acquire_lock(link_path, &fd) == ELOOP);
	assert(errno == ELOOP && fd == -1);
	assert(unlink(link_path) == 0);
	assert(unlink(target) == 0);
}

static void test_exclusive_lock_contention_and_release(void)
{
	char path[] = "/tmp/padavan-gpio-btn-lock.XXXXXX";
	int seed, owner, contender, replacement, status;
	seed = mkstemp(path);
	assert(seed >= 0);
	assert(fchmod(seed, 0600) == 0);
	assert(close(seed) == 0);
	fake_stat_state = STAT_VALID;
	owner = -1;
	seen_flags = 0;
	seen_mode = 0;
	status = acquire_lock(path, &owner);
	assert(status == 0 && owner >= 0);
	assert((seen_flags & O_CREAT) != 0 && (seen_flags & O_RDWR) != 0);
	assert((seen_flags & O_CLOEXEC) != 0 && (seen_flags & O_NOFOLLOW) != 0);
	assert(seen_mode == 0600);
	contender = -1;
	status = acquire_lock(path, &contender);
	assert((status == EWOULDBLOCK || status == EAGAIN) && errno == status);
	assert(contender == -1);
	assert(close(owner) == 0);
	replacement = -1;
	assert(acquire_lock(path, &replacement) == 0 && replacement >= 0);
	assert(close(replacement) == 0);
	assert(unlink(path) == 0);
}

static void test_invalid_arguments_fail_closed(void)
{
	char path[] = "/tmp/padavan-gpio-btn-lock.XXXXXX";
	int seed, fd = 7;
	assert(gpio_btn_instance_lock_acquire_with_ops(
		NULL, &fd, test_open, test_stat, test_flock, test_close) == EINVAL);
	assert(fd == -1);
	assert(gpio_btn_instance_lock_acquire_with_ops(
		path, NULL, test_open, test_stat, test_flock, test_close) == EINVAL);
	assert(gpio_btn_instance_lock_acquire_with_ops(
		path, &fd, NULL, test_stat, test_flock, test_close) == EINVAL);
	assert(gpio_btn_instance_lock_acquire(NULL, &fd) == EINVAL);
	assert(fd == -1);
	assert(gpio_btn_instance_lock_acquire(path, NULL) == EINVAL);
	seed = mkstemp(path);
	assert(seed >= 0);
	assert(close(seed) == 0);
	assert(acquire_lock(path, &fd) == 0 && fd >= 0);
	assert(close(fd) == 0);
	assert(unlink(path) == 0);
}

int main(void)
{
	test_metadata_validation();
	test_untrusted_lock_files_close_descriptor();
	test_symlink_lock_path_is_rejected();
	test_exclusive_lock_contention_and_release();
	test_probe_distinguishes_ready_from_unready_lock();
	test_probe_rejects_symlink_and_bad_arguments();
	test_invalid_arguments_fail_closed();
	puts("GPIO button daemon singleton advisory-lock regression: PASS");
	return 0;
}
