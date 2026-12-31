/* Generic BusyBox PID-file target and complete-write policy regression. */
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "pidfile_policy.h"

struct writer_state {
	char buffer[64];
	size_t used;
	unsigned int calls;
	unsigned int interrupted;
	int fail_after_first;
	int zero_after_first;
};

static struct writer_state writer;

static ssize_t mock_write(int fd, const void *data, size_t length)
{
	size_t amount;

	(void)fd;

	++writer.calls;
	if (writer.interrupted != 0) {
		--writer.interrupted;
		errno = EINTR;
		return -1;
	}
	if (writer.fail_after_first && writer.used != 0) {
		errno = EIO;
		return -1;
	}
	if (writer.zero_after_first && writer.used != 0)
		return 0;
	amount = length > 2 ? 2 : length;
	assert(writer.used + amount <= sizeof(writer.buffer));
	memcpy(writer.buffer + writer.used, data, amount);
	writer.used += amount;
	return (ssize_t)amount;
}

static void test_open_flags(void)
{
	int flags = bb_pidfile_open_flags();

	assert((flags & O_WRONLY) != 0);
	assert((flags & O_CREAT) != 0);
	assert((flags & O_NOFOLLOW) != 0);
	assert((flags & O_NONBLOCK) != 0);
	assert((flags & O_NOCTTY) != 0);
	assert((flags & O_CLOEXEC) != 0);
	assert((flags & O_TRUNC) == 0);
}

static void test_target_validation(void)
{
	char target[] = "/tmp/busybox-pidfile-target-XXXXXX";
	char link_path[] = "/tmp/busybox-pidfile-link-XXXXXX";
	char fifo_path[] = "/tmp/busybox-pidfile-fifo-XXXXXX";
	char hard_path[] = "/tmp/busybox-pidfile-hard-XXXXXX";
	char contents[16] = { 0 };
	struct stat st;
	uid_t other_owner;
	int fd, temp_fd, link_fd;
	ssize_t length;

	fd = mkstemp(target);
	assert(fd >= 0);
	assert(write(fd, "keep", 4) == 4);
	assert(bb_pidfile_stat_is_safe(&(struct stat){0}, geteuid()) == -1);
	assert(errno == EINVAL);
	assert(bb_pidfile_stat_is_safe((fstat(fd, &st) == 0) ? &st : NULL,
								 geteuid()) == 0);

	assert(fchmod(fd, 0660) == 0);
	assert(fstat(fd, &st) == 0);
	assert(bb_pidfile_stat_is_safe(&st, geteuid()) == -1);
	assert(errno == EPERM);
	assert(fchmod(fd, 0644) == 0);
	assert(fstat(fd, &st) == 0);

	other_owner = geteuid() == (uid_t)0 ? (uid_t)1 : (uid_t)0;
	assert(bb_pidfile_stat_is_safe(&st, other_owner) == -1);
	assert(errno == EPERM);

	temp_fd = mkstemp(hard_path);
	assert(temp_fd >= 0);
	assert(close(temp_fd) == 0);
	assert(unlink(hard_path) == 0);
	assert(link(target, hard_path) == 0);
	assert(fstat(fd, &st) == 0);
	assert(bb_pidfile_stat_is_safe(&st, geteuid()) == -1);
	assert(errno == EPERM);
	assert(unlink(hard_path) == 0);
	assert(fstat(fd, &st) == 0);
	assert(bb_pidfile_stat_is_safe(&st, geteuid()) == 0);
	assert(close(fd) == 0);

	temp_fd = mkstemp(link_path);
	assert(temp_fd >= 0);
	assert(close(temp_fd) == 0);
	assert(unlink(link_path) == 0);
	assert(symlink(target, link_path) == 0);
	errno = 0;
	link_fd = open(link_path, bb_pidfile_open_flags(), 0666);
	assert(link_fd == -1 && errno == ELOOP);
	assert(unlink(link_path) == 0);

	temp_fd = mkstemp(fifo_path);
	assert(temp_fd >= 0);
	assert(close(temp_fd) == 0);
	assert(unlink(fifo_path) == 0);
	assert(mkfifo(fifo_path, 0600) == 0);
	errno = 0;
	fd = open(fifo_path, bb_pidfile_open_flags(), 0666);
	assert(fd == -1 && errno == ENXIO);
	assert(unlink(fifo_path) == 0);

	fd = open("/dev/null", bb_pidfile_open_flags(), 0666);
	assert(fd >= 0);
	assert(fstat(fd, &st) == 0);
	assert(bb_pidfile_stat_is_safe(&st, geteuid()) == -1);
	assert(errno == EINVAL);
	assert(close(fd) == 0);

	fd = open(target, O_RDONLY);
	assert(fd >= 0);
	length = read(fd, contents, sizeof(contents));
	assert(length == 4 && memcmp(contents, "keep", 4) == 0);
	assert(close(fd) == 0);
	assert(unlink(target) == 0);
}

static void test_path_identity_cleanup(void)
{
	char path[] = "/tmp/busybox-pidfile-cleanup-XXXXXX";
	char replacement_path[] = "/tmp/busybox-pidfile-replacement-XXXXXX";
	char contents[16] = { 0 };
	struct stat original, replacement;
	int fd, replacement_fd;
	ssize_t length;

	fd = mkstemp(path);
	assert(fd >= 0);
	assert(fstat(fd, &original) == 0);
	assert(bb_pidfile_path_is_same(path, original.st_dev, original.st_ino) == 0);
	assert(bb_pidfile_unlink_if_same(path, original.st_dev, original.st_ino) == 0);
	errno = 0;
	assert(access(path, F_OK) == -1 && errno == ENOENT);
	assert(close(fd) == 0);

	fd = mkstemp(replacement_path);
	assert(fd >= 0);
	assert(fstat(fd, &original) == 0);
	assert(unlink(replacement_path) == 0);
	replacement_fd = open(replacement_path, O_WRONLY | O_CREAT | O_EXCL, 0600);
	assert(replacement_fd >= 0);
	assert(write(replacement_fd, "keep", 4) == 4);
	assert(fstat(replacement_fd, &replacement) == 0);
	assert(close(replacement_fd) == 0);

	errno = 0;
	assert(bb_pidfile_unlink_if_same(replacement_path, original.st_dev,
									 original.st_ino) == -1);
	assert(errno == ESTALE);
	replacement_fd = open(replacement_path, O_RDONLY);
	assert(replacement_fd >= 0);
	length = read(replacement_fd, contents, sizeof(contents));
	assert(length == 4 && memcmp(contents, "keep", 4) == 0);
	assert(close(replacement_fd) == 0);
	assert(bb_pidfile_unlink_if_same(replacement_path, replacement.st_dev,
									 replacement.st_ino) == 0);
	assert(close(fd) == 0);
}

static void test_complete_write(void)
{
	static const char record[] = "12345\n";

	memset(&writer, 0, sizeof(writer));
	writer.interrupted = 1;
	assert(bb_pidfile_write_all(4, record, sizeof(record) - 1, mock_write) == 0);
	assert(writer.used == sizeof(record) - 1);
	assert(memcmp(writer.buffer, record, sizeof(record) - 1) == 0);
	assert(writer.calls == 4);
}

static void test_write_failure_propagation(void)
{
	static const char record[] = "12345\n";

	memset(&writer, 0, sizeof(writer));
	writer.fail_after_first = 1;
	errno = 0;
	assert(bb_pidfile_write_all(4, record, sizeof(record) - 1, mock_write) == -1);
	assert(errno == EIO);
	assert(writer.used == 2);

	memset(&writer, 0, sizeof(writer));
	writer.zero_after_first = 1;
	errno = 0;
	assert(bb_pidfile_write_all(4, record, sizeof(record) - 1, mock_write) == -1);
	assert(errno == EIO);
	assert(writer.used == 2);

	memset(&writer, 0, sizeof(writer));
	writer.interrupted = BB_PIDFILE_MAX_EINTR + 1;
	errno = 0;
	assert(bb_pidfile_write_all(4, record, sizeof(record) - 1, mock_write) == -1);
	assert(errno == EINTR);
	assert(writer.calls == BB_PIDFILE_MAX_EINTR + 1);
}

int main(void)
{
	test_open_flags();
	test_target_validation();
	test_path_identity_cleanup();
	test_complete_write();
	test_write_failure_propagation();
	puts("BusyBox generic PID-file target and write policy: PASS");
	return 0;
}
