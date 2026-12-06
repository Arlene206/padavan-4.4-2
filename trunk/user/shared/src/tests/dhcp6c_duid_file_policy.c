#define _GNU_SOURCE

#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/uio.h>
#include <unistd.h>

#include "../dhcp6c_duid_file_policy.h"

static void make_path(char *out, size_t out_size, const char *dir, const char *name)
{
	int written = snprintf(out, out_size, "%s/%s", dir, name);
	assert(written > 0 && (size_t)written < out_size);
}

static void write_file(const char *path, const char *value)
{
	int fd = open(path, O_WRONLY | O_CREAT | O_EXCL, 0600);
	assert(fd >= 0);
	assert(write(fd, value, strlen(value)) == (ssize_t)strlen(value));
	assert(close(fd) == 0);
}

static void expect_file_contents(const char *path, const char *expected)
{
	char actual[64];
	int fd = open(path, O_RDONLY);
	ssize_t count;

	assert(fd >= 0);
	count = read(fd, actual, sizeof(actual));
	assert(count == (ssize_t)strlen(expected));
	assert(memcmp(actual, expected, (size_t)count) == 0);
	assert(close(fd) == 0);
}


#define DUID_WRITEV_SCRIPT_CAPACITY 32

struct duid_writev_script {
	int actions[DUID_WRITEV_SCRIPT_CAPACITY];
	int action_count;
	int calls;
	char output[64];
	size_t output_len;
};

static struct duid_writev_script duid_script;

static void
duid_writev_script_set(const int *actions, int action_count)
{
	assert(action_count >= 0 &&
	       action_count <= DUID_WRITEV_SCRIPT_CAPACITY);
	memset(&duid_script, 0, sizeof(duid_script));
	if (action_count > 0)
		memcpy(duid_script.actions, actions,
		       (size_t)action_count * sizeof(actions[0]));
	duid_script.action_count = action_count;
}

static ssize_t
duid_writev_scripted(int fd, const struct iovec *iov, int iovcnt)
{
	int action, i;
	size_t limit, copied = 0, chunk;

	(void)fd;
	if (duid_script.calls >= duid_script.action_count) {
		errno = EIO;
		return -1;
	}
	action = duid_script.actions[duid_script.calls++];
	if (action < 0) {
		errno = -action;
		return -1;
	}
	if (action == 0)
		return 0;

	limit = (size_t)action;
	for (i = 0; i < iovcnt && copied < limit; ++i) {
		chunk = iov[i].iov_len;
		if (chunk > limit - copied)
			chunk = limit - copied;
		if (chunk > sizeof(duid_script.output) - duid_script.output_len) {
			errno = EOVERFLOW;
			return -1;
		}
		if (chunk > 0) {
			memcpy(duid_script.output + duid_script.output_len,
			       iov[i].iov_base, chunk);
			duid_script.output_len += chunk;
			copied += chunk;
		}
	}
	return (ssize_t)copied;
}

static void
test_duid_writev_all_partial_progress_and_bounded_eintr(void)
{
	char first[] = "abc";
	char second[] = "defgh";
	struct iovec iov[2];
	int actions[DUID_WRITEV_SCRIPT_CAPACITY];
	int count = 0, i;

	for (i = 0; i < 8; ++i)
		actions[count++] = -EINTR;
	actions[count++] = 4;
	for (i = 0; i < 8; ++i)
		actions[count++] = -EINTR;
	actions[count++] = 64;
	iov[0].iov_base = first;
	iov[0].iov_len = sizeof(first) - 1;
	iov[1].iov_base = second;
	iov[1].iov_len = sizeof(second) - 1;
	duid_writev_script_set(actions, count);
	assert(dhcp6c_duid_writev_all(7, iov, 2, duid_writev_scripted) == 0);
	assert(duid_script.calls == count);
	assert(duid_script.output_len == 8);
	assert(memcmp(duid_script.output, "abcdefgh", 8) == 0);
}

static void
test_duid_writev_all_stops_after_eintr_budget(void)
{
	char data[] = "payload";
	struct iovec iov;
	int actions[9];
	int i;

	for (i = 0; i < 9; ++i)
		actions[i] = -EINTR;
	iov.iov_base = data;
	iov.iov_len = sizeof(data) - 1;
	duid_writev_script_set(actions, 9);
	errno = 0;
	assert(dhcp6c_duid_writev_all(7, &iov, 1, duid_writev_scripted) == -1);
	assert(errno == EINTR);
	assert(duid_script.calls == 9);
	assert(duid_script.output_len == 0);
}

static void
test_duid_writev_all_preserves_hard_error_and_rejects_zero_progress(void)
{
	char data[] = "payload";
	struct iovec iov;
	int error_action[] = { -ENOSPC };
	int zero_action[] = { 0 };

	iov.iov_base = data;
	iov.iov_len = sizeof(data) - 1;
	duid_writev_script_set(error_action, 1);
	errno = 0;
	assert(dhcp6c_duid_writev_all(7, &iov, 1, duid_writev_scripted) == -1);
	assert(errno == ENOSPC);
	duid_writev_script_set(zero_action, 1);
	errno = 0;
	assert(dhcp6c_duid_writev_all(7, &iov, 1, duid_writev_scripted) == -1);
	assert(errno == EIO);
}

static void
test_duid_writev_all_rejects_unsupported_vector_count(void)
{
	char data[] = "x";
	struct iovec iov[3];
	int i;

	for (i = 0; i < 3; ++i) {
		iov[i].iov_base = data;
		iov[i].iov_len = 1;
	}
	errno = 0;
	assert(dhcp6c_duid_writev_all(7, iov, 3, duid_writev_scripted) == -1);
	assert(errno == EINVAL);
}

static void test_duid_length_bounds(void)
{
	assert(!dhcp6c_duid_length_valid(0U));
	assert(!dhcp6c_duid_length_valid(1U));
	assert(!dhcp6c_duid_length_valid(2U));
	assert(dhcp6c_duid_length_valid(3U));
	assert(dhcp6c_duid_length_valid(130U));
	assert(!dhcp6c_duid_length_valid(131U));
	assert(!dhcp6c_duid_length_valid(65535U));
}

static void test_duid_open_existing_size_boundaries(void)
{
	char dir[] = "/tmp/dhcp6c-duid-size.XXXXXX";
	char short_path[256];
	char max_path[256];
	uint16_t short_length = 2U;
	uint16_t max_length = DHCP6C_DUID_MAX_LENGTH;
	unsigned char short_file[sizeof(short_length) + 2U];
	unsigned char max_file[sizeof(max_length) + DHCP6C_DUID_MAX_LENGTH];
	int fd;

	assert(mkdtemp(dir) != NULL);
	make_path(short_path, sizeof(short_path), dir, "short");
	make_path(max_path, sizeof(max_path), dir, "maximum");

	/* A two-octet DUID is shorter than type-code plus one identifier octet. */
	memcpy(short_file, &short_length, sizeof(short_length));
	short_file[sizeof(short_length)] = 0;
	short_file[sizeof(short_length) + 1U] = 3;
	fd = dhcp6c_duid_open_create(short_path);
	assert(fd >= 0);
	assert(write(fd, short_file, sizeof(short_file)) == (ssize_t)sizeof(short_file));
	assert(close(fd) == 0);
	errno = 0;
	fd = dhcp6c_duid_open_existing(short_path);
	assert(fd < 0 && errno == EPERM);
	assert(unlink(short_path) == 0);

	/* 130 octets total (type + 128-octet identifier) is valid. */
	memcpy(max_file, &max_length, sizeof(max_length));
	max_file[sizeof(max_length)] = 0;
	max_file[sizeof(max_length) + 1U] = 3;
	memset(max_file + sizeof(max_length) + 2U, 0x5a,
	       DHCP6C_DUID_MAX_LENGTH - 2U);
	fd = dhcp6c_duid_open_create(max_path);
	assert(fd >= 0);
	assert(write(fd, max_file, sizeof(max_file)) == (ssize_t)sizeof(max_file));
	assert(close(fd) == 0);
	fd = dhcp6c_duid_open_existing(max_path);
	assert(fd >= 0);
	assert(close(fd) == 0);

	/* A payload one octet above the RFC maximum is rejected at open time. */
	fd = open(max_path, O_WRONLY | O_APPEND);
	assert(fd >= 0);
	assert(write(fd, "x", 1) == 1);
	assert(close(fd) == 0);
	errno = 0;
	fd = dhcp6c_duid_open_existing(max_path);
	assert(fd < 0 && errno == EPERM);
	assert(unlink(max_path) == 0);
	assert(rmdir(dir) == 0);
}

int main(void)
{
	char dir[] = "/tmp/dhcp6c-duid-policy.XXXXXX";
	char path[256];
	char target[256];
	char alias[256];
	char fifo_path[256];
	struct stat st;
	int fd;

	test_duid_writev_all_partial_progress_and_bounded_eintr();
	test_duid_writev_all_stops_after_eintr_budget();
	test_duid_writev_all_preserves_hard_error_and_rejects_zero_progress();
	test_duid_writev_all_rejects_unsupported_vector_count();
	test_duid_length_bounds();
	test_duid_open_existing_size_boundaries();

	assert(mkdtemp(dir) != NULL);
	make_path(path, sizeof(path), dir, "duid");
	make_path(target, sizeof(target), dir, "target");
	make_path(alias, sizeof(alias), dir, "alias");
	make_path(fifo_path, sizeof(fifo_path), dir, "fifo");

	/* New DUID files are exclusive, private regular files. */
	fd = dhcp6c_duid_open_create(path);
	assert(fd >= 0);
	assert(fstat(fd, &st) == 0);
	assert(S_ISREG(st.st_mode));
	assert(st.st_uid == geteuid());
	assert(st.st_nlink == 1);
	assert((st.st_mode & 0077) == 0);
	assert(write(fd, "duid!", 5) == 5);
	assert(close(fd) == 0);

	/* A second create must never truncate the existing DUID. */
	fd = dhcp6c_duid_open_create(path);
	assert(fd < 0 && errno == EEXIST);
	expect_file_contents(path, "duid!");

	/* Existing private and legacy owner-readable files remain readable. */
	fd = dhcp6c_duid_open_existing(path);
	assert(fd >= 0);
	assert(close(fd) == 0);
	assert(chmod(path, 0644) == 0);
	fd = dhcp6c_duid_open_existing(path);
	assert(fd >= 0);
	assert(close(fd) == 0);

	/* Group/world-writable files are rejected. */
	assert(chmod(path, 0666) == 0);
	fd = dhcp6c_duid_open_existing(path);
	assert(fd < 0 && errno == EPERM);
	assert(chmod(path, 0600) == 0);

	/* Hard-linked DUID aliases are rejected. */
	assert(link(path, alias) == 0);
	fd = dhcp6c_duid_open_existing(path);
	assert(fd < 0 && errno == EPERM);
	assert(unlink(alias) == 0);
	fd = dhcp6c_duid_open_existing(path);
	assert(fd >= 0);
	assert(close(fd) == 0);

	/* Symlink reads fail and exclusive creation never follows the link. */
	write_file(target, "sentinel");
	assert(symlink(target, alias) == 0);
	fd = dhcp6c_duid_open_existing(alias);
	assert(fd < 0);
	fd = dhcp6c_duid_open_create(alias);
	assert(fd < 0 && errno == EEXIST);
	expect_file_contents(target, "sentinel");
	assert(unlink(alias) == 0);

	/* A FIFO cannot block the reader and is rejected as non-regular. */
	assert(mkfifo(fifo_path, 0600) == 0);
	fd = dhcp6c_duid_open_existing(fifo_path);
	assert(fd < 0 && errno == EPERM);
	assert(unlink(fifo_path) == 0);

	/* Retain the first write error if stream close fails as well. */
	assert(dhcp6c_duid_file_write_status(-1, ENOSPC, -1, EIO) == ENOSPC);
	assert(dhcp6c_duid_file_write_status(-1, 0, -1, EIO) == EIO);
	assert(dhcp6c_duid_file_write_status(0, 0, -1, ENOSPC) == ENOSPC);
	assert(dhcp6c_duid_file_write_status(0, 0, -1, 0) == EIO);
	assert(dhcp6c_duid_file_write_status(0, 0, 0, EIO) == 0);

	/* Failure cleanup must preserve the operation's original errno. */
	assert(dhcp6c_duid_failure_errno(ENOSPC, -1, EIO, -1, EACCES) == ENOSPC);
	assert(dhcp6c_duid_failure_errno(0, -1, EIO, -1, EACCES) == EIO);
	assert(dhcp6c_duid_failure_errno(0, 0, 0, -1, EACCES) == EACCES);
	assert(dhcp6c_duid_failure_errno(0, 0, 0, -1, 0) == EIO);
	assert(dhcp6c_duid_failure_errno(0, 0, 0, 0, 0) == EIO);

	/* A DUID that cannot be persisted must not be silently used ephemerally. */
	assert(dhcp6c_duid_create_failure_errno(ENOSPC) == ENOSPC);
	assert(dhcp6c_duid_create_failure_errno(EEXIST) == EEXIST);
	assert(dhcp6c_duid_create_failure_errno(0) == EIO);

	assert(unlink(path) == 0);
	assert(unlink(target) == 0);
	assert(rmdir(dir) == 0);
	puts("DHCPv6 DUID safe file and bounded writev policy: PASS");
	return 0;
}
