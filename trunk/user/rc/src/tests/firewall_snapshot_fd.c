#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include "../firewall_snapshot_file.h"

static unsigned int snapshot_mkstemp_eintr_remaining;
static unsigned int snapshot_mkstemp_calls;
static int snapshot_mkstemp_errno;
static unsigned int snapshot_fcntl_eintr_remaining;
static unsigned int snapshot_fcntl_calls;
static int snapshot_fcntl_error_command;
static int snapshot_fcntl_error;
static unsigned int snapshot_fchmod_eintr_remaining;
static unsigned int snapshot_fchmod_calls;
static int snapshot_fchmod_error;
static unsigned int snapshot_unlink_eintr_remaining;
static unsigned int snapshot_unlink_calls;
static int snapshot_unlink_error;

static int
test_snapshot_fchmod(int fd, mode_t mode, void *context)
{
	(void)context;
	++snapshot_fchmod_calls;
	if (snapshot_fchmod_eintr_remaining > 0) {
		--snapshot_fchmod_eintr_remaining;
		errno = EINTR;
		return -1;
	}
	if (snapshot_fchmod_error != 0) {
		errno = snapshot_fchmod_error;
		return -1;
	}
	return fchmod(fd, mode);
}

static int
test_snapshot_unlink(const char *path, void *context)
{
	(void)context;
	++snapshot_unlink_calls;
	if (snapshot_unlink_eintr_remaining > 0) {
		--snapshot_unlink_eintr_remaining;
		errno = EINTR;
		return -1;
	}
	if (snapshot_unlink_error != 0) {
		errno = snapshot_unlink_error;
		return -1;
	}
	return unlink(path);
}

static int
test_snapshot_fcntl(int fd, int command, int argument, void *context)
{
	(void)context;
	++snapshot_fcntl_calls;
	if (command == snapshot_fcntl_error_command &&
	    snapshot_fcntl_eintr_remaining > 0) {
		--snapshot_fcntl_eintr_remaining;
		errno = EINTR;
		return -1;
	}
	if (command == snapshot_fcntl_error_command &&
	    snapshot_fcntl_error != 0) {
		errno = snapshot_fcntl_error;
		return -1;
	}
	return fcntl(fd, command, argument);
}

static int
test_snapshot_mkstemp(char *path, void *context)
{
	(void)context;
	++snapshot_mkstemp_calls;
	if (snapshot_mkstemp_eintr_remaining > 0) {
		--snapshot_mkstemp_eintr_remaining;
		errno = EINTR;
		return -1;
	}
	if (snapshot_mkstemp_errno != 0) {
		errno = snapshot_mkstemp_errno;
		return -1;
	}
	return mkstemp(path);
}

static void
test_snapshot_mkstemp_retries_transient_eintr(void)
{
	char path[] = "/tmp/firewall-snapshot-retry.XXXXXX";
	struct stat st;
	int fd;

	snapshot_mkstemp_calls = 0;
	snapshot_mkstemp_eintr_remaining = 2;
	snapshot_mkstemp_errno = 0;
	fd = firewall_snapshot_create_fd_with_ops(
		path, sizeof(path), test_snapshot_mkstemp, NULL);
	assert(fd >= 0);
	assert(snapshot_mkstemp_calls == 3);
	assert(fstat(fd, &st) == 0);
	assert((st.st_mode & 0777) == 0600);
	assert(close(fd) == 0);
	assert(unlink(path) == 0);
}

static void
test_snapshot_mkstemp_persistent_eintr_is_bounded(void)
{
	char path[] = "/tmp/firewall-snapshot-persistent.XXXXXX";
	char original[sizeof(path)];

	memcpy(original, path, sizeof(path));
	snapshot_mkstemp_calls = 0;
	snapshot_mkstemp_eintr_remaining = RC_IO_MAX_EINTR_RETRIES + 1U;
	snapshot_mkstemp_errno = 0;
	errno = 0;
	assert(firewall_snapshot_create_fd_with_ops(
		path, sizeof(path), test_snapshot_mkstemp, NULL) == -1);
	assert(errno == EINTR);
	assert(snapshot_mkstemp_calls == RC_IO_MAX_EINTR_RETRIES + 1U);
	assert(strcmp(path, original) == 0);
	assert(access(path, F_OK) != 0 && errno == ENOENT);
	snapshot_mkstemp_eintr_remaining = 0;
}

static void
test_snapshot_mkstemp_non_eintr_is_not_retried(void)
{
	char path[] = "/tmp/firewall-snapshot-error.XXXXXX";
	char original[sizeof(path)];

	memcpy(original, path, sizeof(path));
	snapshot_mkstemp_calls = 0;
	snapshot_mkstemp_eintr_remaining = 0;
	snapshot_mkstemp_errno = EACCES;
	errno = 0;
	assert(firewall_snapshot_create_fd_with_ops(
		path, sizeof(path), test_snapshot_mkstemp, NULL) == -1);
	assert(errno == EACCES);
	assert(snapshot_mkstemp_calls == 1);
	assert(strcmp(path, original) == 0);
	snapshot_mkstemp_errno = 0;
}

static void
test_snapshot_fcntl_retries_transient_eintr(void)
{
	char path[] = "/tmp/firewall-snapshot-fcntl-retry.XXXXXX";
	int fd, flags;

	fd = mkstemp(path);
	assert(fd >= 0);
	assert(fcntl(fd, F_SETFD, FD_CLOEXEC) == 0);

	snapshot_fcntl_calls = 0;
	snapshot_fcntl_error_command = F_GETFD;
	snapshot_fcntl_eintr_remaining = 1;
	snapshot_fcntl_error = 0;
	assert(firewall_snapshot_prepare_writer_fd_with_ops(
		fd, test_snapshot_fcntl, NULL) == 0);
	assert(snapshot_fcntl_calls == 3);
	flags = fcntl(fd, F_GETFD, 0);
	assert(flags >= 0 && (flags & FD_CLOEXEC) == 0);

	assert(fcntl(fd, F_SETFD, FD_CLOEXEC) == 0);
	snapshot_fcntl_calls = 0;
	snapshot_fcntl_error_command = F_SETFD;
	snapshot_fcntl_eintr_remaining = 1;
	assert(firewall_snapshot_prepare_writer_fd_with_ops(
		fd, test_snapshot_fcntl, NULL) == 0);
	assert(snapshot_fcntl_calls == 3);
	flags = fcntl(fd, F_GETFD, 0);
	assert(flags >= 0 && (flags & FD_CLOEXEC) == 0);

	assert(close(fd) == 0);
	assert(unlink(path) == 0);
}

static void
test_snapshot_fcntl_persistent_eintr_is_bounded(void)
{
	char path[] = "/tmp/firewall-snapshot-fcntl-persistent.XXXXXX";
	int fd, flags;

	fd = mkstemp(path);
	assert(fd >= 0);
	assert(fcntl(fd, F_SETFD, FD_CLOEXEC) == 0);
	snapshot_fcntl_calls = 0;
	snapshot_fcntl_error_command = F_GETFD;
	snapshot_fcntl_eintr_remaining = RC_IO_MAX_EINTR_RETRIES + 1U;
	snapshot_fcntl_error = 0;
	errno = 0;
	assert(firewall_snapshot_prepare_writer_fd_with_ops(
		fd, test_snapshot_fcntl, NULL) == -1);
	assert(errno == EINTR);
	assert(snapshot_fcntl_calls == RC_IO_MAX_EINTR_RETRIES + 1U);
	flags = fcntl(fd, F_GETFD, 0);
	assert(flags >= 0 && (flags & FD_CLOEXEC) != 0);
	snapshot_fcntl_eintr_remaining = 0;
	assert(close(fd) == 0);
	assert(unlink(path) == 0);
}

static void
test_snapshot_fcntl_non_eintr_is_not_retried(void)
{
	char path[] = "/tmp/firewall-snapshot-fcntl-error.XXXXXX";
	int fd;

	fd = mkstemp(path);
	assert(fd >= 0);
	assert(fcntl(fd, F_SETFD, FD_CLOEXEC) == 0);
	snapshot_fcntl_calls = 0;
	snapshot_fcntl_error_command = F_GETFD;
	snapshot_fcntl_eintr_remaining = 0;
	snapshot_fcntl_error = EACCES;
	errno = 0;
	assert(firewall_snapshot_prepare_writer_fd_with_ops(
		fd, test_snapshot_fcntl, NULL) == -1);
	assert(errno == EACCES);
	assert(snapshot_fcntl_calls == 1);
	snapshot_fcntl_error = 0;
	assert(close(fd) == 0);
	assert(unlink(path) == 0);
}

static void
test_snapshot_fchmod_retries_transient_eintr(void)
{
	char path[] = "/tmp/firewall-snapshot-fchmod-retry.XXXXXX";
	struct stat st;
	int fd;

	fd = mkstemp(path);
	assert(fd >= 0);
	assert(fchmod(fd, 0644) == 0);
	snapshot_fchmod_calls = 0;
	snapshot_fchmod_eintr_remaining = 2;
	snapshot_fchmod_error = 0;
	assert(firewall_snapshot_set_private_mode_with_ops(
		fd, 0600, test_snapshot_fchmod, NULL) == 0);
	assert(snapshot_fchmod_calls == 3);
	assert(fstat(fd, &st) == 0 && (st.st_mode & 0777) == 0600);
	assert(close(fd) == 0);
	assert(unlink(path) == 0);
}

static void
test_snapshot_fchmod_persistent_eintr_is_bounded(void)
{
	char path[] = "/tmp/firewall-snapshot-fchmod-persistent.XXXXXX";
	struct stat st;
	int fd;

	fd = mkstemp(path);
	assert(fd >= 0);
	assert(fchmod(fd, 0644) == 0);
	snapshot_fchmod_calls = 0;
	snapshot_fchmod_eintr_remaining = RC_IO_MAX_EINTR_RETRIES + 1U;
	snapshot_fchmod_error = 0;
	errno = 0;
	assert(firewall_snapshot_set_private_mode_with_ops(
		fd, 0600, test_snapshot_fchmod, NULL) == -1);
	assert(errno == EINTR);
	assert(snapshot_fchmod_calls == RC_IO_MAX_EINTR_RETRIES + 1U);
	assert(fstat(fd, &st) == 0 && (st.st_mode & 0777) == 0644);
	snapshot_fchmod_eintr_remaining = 0;
	assert(close(fd) == 0);
	assert(unlink(path) == 0);
}

static void
test_snapshot_fchmod_non_eintr_is_not_retried(void)
{
	char path[] = "/tmp/firewall-snapshot-fchmod-error.XXXXXX";
	int fd;

	fd = mkstemp(path);
	assert(fd >= 0);
	snapshot_fchmod_calls = 0;
	snapshot_fchmod_eintr_remaining = 0;
	snapshot_fchmod_error = EACCES;
	errno = 0;
	assert(firewall_snapshot_set_private_mode_with_ops(
		fd, 0600, test_snapshot_fchmod, NULL) == -1);
	assert(errno == EACCES);
	assert(snapshot_fchmod_calls == 1);
	snapshot_fchmod_error = 0;
	assert(close(fd) == 0);
	assert(unlink(path) == 0);
}

static void
test_snapshot_unlink_retries_transient_eintr(void)
{
	char path[] = "/tmp/firewall-snapshot-unlink-retry.XXXXXX";
	int fd;

	fd = mkstemp(path);
	assert(fd >= 0);
	assert(close(fd) == 0);
	snapshot_unlink_calls = 0;
	snapshot_unlink_eintr_remaining = 2;
	snapshot_unlink_error = 0;
	assert(firewall_snapshot_unlink_if_present_with_ops(
		path, test_snapshot_unlink, NULL) == 0);
	assert(snapshot_unlink_calls == 3);
	assert(access(path, F_OK) != 0 && errno == ENOENT);
}

static void
test_snapshot_unlink_missing_path_is_success(void)
{
	char path[] = "/tmp/firewall-snapshot-unlink-missing.XXXXXX";

	snapshot_unlink_calls = 0;
	snapshot_unlink_eintr_remaining = 0;
	snapshot_unlink_error = 0;
	errno = 0;
	assert(firewall_snapshot_unlink_if_present_with_ops(
		path, test_snapshot_unlink, NULL) == 0);
	assert(snapshot_unlink_calls == 1);
	assert(errno == ENOENT);
}

static void
test_snapshot_unlink_persistent_eintr_is_bounded(void)
{
	char path[] = "/tmp/firewall-snapshot-unlink-persistent.XXXXXX";
	int fd;

	fd = mkstemp(path);
	assert(fd >= 0);
	assert(close(fd) == 0);
	snapshot_unlink_calls = 0;
	snapshot_unlink_eintr_remaining = RC_IO_MAX_EINTR_RETRIES + 1U;
	snapshot_unlink_error = 0;
	errno = 0;
	assert(firewall_snapshot_unlink_if_present_with_ops(
		path, test_snapshot_unlink, NULL) == -1);
	assert(errno == EINTR);
	assert(snapshot_unlink_calls == RC_IO_MAX_EINTR_RETRIES + 1U);
	assert(access(path, F_OK) == 0);
	snapshot_unlink_eintr_remaining = 0;
	assert(unlink(path) == 0);
}

static void
test_snapshot_unlink_non_eintr_is_not_retried(void)
{
	char path[] = "/tmp/firewall-snapshot-unlink-error.XXXXXX";
	int fd;

	fd = mkstemp(path);
	assert(fd >= 0);
	assert(close(fd) == 0);
	snapshot_unlink_calls = 0;
	snapshot_unlink_eintr_remaining = 0;
	snapshot_unlink_error = EACCES;
	errno = 0;
	assert(firewall_snapshot_unlink_if_present_with_ops(
		path, test_snapshot_unlink, NULL) == -1);
	assert(errno == EACCES);
	assert(snapshot_unlink_calls == 1);
	snapshot_unlink_error = 0;
	assert(unlink(path) == 0);
}

int
main(void)
{
	char path[] = "/tmp/firewall-snapshot-fd.XXXXXX";
	char command[64], buffer[32];
	struct stat snapshot_stat;
	int fd, fd_flags, status, length;
	ssize_t amount;

	test_snapshot_mkstemp_retries_transient_eintr();
	test_snapshot_mkstemp_persistent_eintr_is_bounded();
	test_snapshot_mkstemp_non_eintr_is_not_retried();
	test_snapshot_fchmod_retries_transient_eintr();
	test_snapshot_fchmod_persistent_eintr_is_bounded();
	test_snapshot_fchmod_non_eintr_is_not_retried();
	test_snapshot_unlink_retries_transient_eintr();
	test_snapshot_unlink_missing_path_is_success();
	test_snapshot_unlink_persistent_eintr_is_bounded();
	test_snapshot_unlink_non_eintr_is_not_retried();
	test_snapshot_fcntl_retries_transient_eintr();
	test_snapshot_fcntl_persistent_eintr_is_bounded();
	test_snapshot_fcntl_non_eintr_is_not_retried();

	fd = mkstemp(path);
	assert(fd >= 0);
	assert(fchmod(fd, S_IRUSR | S_IWUSR) == 0);
	assert(fstat(fd, &snapshot_stat) == 0);
	assert((snapshot_stat.st_mode & 0777) == 0600);

	/* The writer must retain this inode even if its pathname disappears. */
	assert(unlink(path) == 0);
	assert(access(path, F_OK) != 0 && errno == ENOENT);

	/* Model a close-on-exec descriptor and require an explicit inheritance gate. */
	fd_flags = fcntl(fd, F_GETFD, 0);
	assert(fd_flags >= 0);
	assert(fcntl(fd, F_SETFD, fd_flags | FD_CLOEXEC) == 0);
	fd_flags = fcntl(fd, F_GETFD, 0);
	assert(fd_flags >= 0 && (fd_flags & FD_CLOEXEC));
	assert(fcntl(fd, F_SETFD, fd_flags & ~FD_CLOEXEC) == 0);

	length = snprintf(command, sizeof(command), "printf snapshot-data >&%d", fd);
	assert(length > 0 && (size_t)length < sizeof(command));
	status = system(command);
	assert(status != -1 && WIFEXITED(status) && WEXITSTATUS(status) == 0);
	assert(fstat(fd, &snapshot_stat) == 0);
	assert(snapshot_stat.st_size == 13);
	assert(lseek(fd, 0, SEEK_SET) == 0);
	amount = read(fd, buffer, sizeof(buffer) - 1);
	assert(amount == 13);
	buffer[amount] = '\0';
	assert(strcmp(buffer, "snapshot-data") == 0);

	assert(close(fd) == 0);
	puts("firewall snapshot descriptor writer inheritance: PASS");
	return 0;
}
