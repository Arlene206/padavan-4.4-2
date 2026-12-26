#include <unistd.h>
#include <stdlib.h>
#include <fcntl.h>
#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>

#include "lldt_pidfile_policy.h"

static void
expect_valid(const char *text, size_t length, pid_t expected)
{
	pid_t actual = (pid_t)-1;

	errno = 0;
	assert(lldt_pidfile_parse_pid(text, length, &actual) == 0);
	assert(actual == expected);
}

static void
expect_invalid(const char *text, size_t length, int expected_errno)
{
	pid_t actual = (pid_t)123;

	errno = 0;
	assert(lldt_pidfile_parse_pid(text, length, &actual) == -1);
	assert(errno == expected_errno);
	assert(actual == (pid_t)0);
}


static void
test_interface_name_and_pidfile_path_identity(void)
{
	char path_a[80];
	char path_b[80];
	char too_small[8];
	const char *same_prefix_a = "abcdefghij0";
	const char *same_prefix_b = "abcdefghij1";
	const char *max_interface = "abcdefghijklmno";
	const char *too_long_interface = "abcdefghijklmnop";

	assert(lldt_validate_interface_name("br0") == 0);
	assert(lldt_validate_interface_name(max_interface) == 0);
	errno = 0;
	assert(lldt_validate_interface_name(too_long_interface) == -1);
	assert(errno == ENAMETOOLONG);
	errno = 0;
	assert(lldt_validate_interface_name("") == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(lldt_validate_interface_name("br0/../../tmp") == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(lldt_validate_interface_name(NULL) == -1);
	assert(errno == EINVAL);

	assert(lldt_pidfile_format_path(path_a, sizeof(path_a), "lld2d", same_prefix_a) == 0);
	assert(lldt_pidfile_format_path(path_b, sizeof(path_b), "lld2d", same_prefix_b) == 0);
	assert(strcmp(path_a, path_b) != 0);
	assert(strcmp(path_a, "/tmp/lld2d-abcdefghij0.pid") == 0);
	assert(strcmp(path_b, "/tmp/lld2d-abcdefghij1.pid") == 0);
	{
		char sidecar_lock[112];
		int length = snprintf(sidecar_lock, sizeof(sidecar_lock), "%s.lock", path_a);

		assert(length > 0 && (size_t)length < sizeof(sidecar_lock));
		assert(strcmp(sidecar_lock, "/tmp/lld2d-abcdefghij0.pid.lock") == 0);
	}
	assert(lldt_pidfile_format_path(path_a, sizeof(path_a), "lld2d", max_interface) == 0);
	errno = 0;
	assert(lldt_pidfile_format_path(path_a, sizeof(path_a), "lld2d", too_long_interface) == -1);
	assert(errno == ENAMETOOLONG);
	errno = 0;
	assert(lldt_pidfile_format_path(path_a, sizeof(path_a), "/tmp/lld2d", "br0") == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(lldt_pidfile_format_path(too_small, sizeof(too_small), "lld2d", "br0") == -1);
	assert(errno == ENAMETOOLONG);
}
static void
test_pidfile_descriptor_validation(void)
{
	struct stat st;
	uid_t expected_uid = (uid_t)1000;

	memset(&st, 0, sizeof(st));
	st.st_mode = S_IFREG | 0644;
	st.st_uid = expected_uid;
	st.st_nlink = 1;
	errno = 0;
	assert(lldt_pidfile_validate_regular_file(&st, expected_uid) == 0);

	st.st_mode = S_IFDIR | 0755;
	errno = 0;
	assert(lldt_pidfile_validate_regular_file(&st, expected_uid) == -1);
	assert(errno == EPERM);

	st.st_mode = S_IFREG | 0644;
	st.st_uid = (uid_t)1001;
	errno = 0;
	assert(lldt_pidfile_validate_regular_file(&st, expected_uid) == -1);
	assert(errno == EPERM);

	st.st_uid = expected_uid;
	st.st_nlink = 2;
	errno = 0;
	assert(lldt_pidfile_validate_regular_file(&st, expected_uid) == -1);
	assert(errno == EPERM);

	st.st_nlink = 1;
	st.st_mode = S_IFREG | 0664;
	errno = 0;
	assert(lldt_pidfile_validate_regular_file(&st, expected_uid) == -1);
	assert(errno == EPERM);

	st.st_mode = S_IFREG | 0666;
	errno = 0;
	assert(lldt_pidfile_validate_regular_file(&st, expected_uid) == -1);
	assert(errno == EPERM);

	errno = 0;
	assert(lldt_pidfile_validate_regular_file(NULL, expected_uid) == -1);
	assert(errno == EPERM);
}
static void
test_stale_pid_reuse_does_not_block_lltd_start(void)
{
	/* A different live process can reuse a stale pid without being lld2d. */
	errno = 0;
	assert(lldt_pidfile_existing_pid_is_running(1, 0) == 0);
	assert(lldt_pidfile_existing_pid_is_running(0, 0) == 0);
	assert(lldt_pidfile_existing_pid_is_running(1, 1) == 1);

	errno = EACCES;
	assert(lldt_pidfile_existing_pid_is_running(-1, 0) == -1);
	assert(errno == EACCES);
	errno = 0;
	assert(lldt_pidfile_existing_pid_is_running(2, 0) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(lldt_pidfile_existing_pid_is_running(0, 1) == -1);
	assert(errno == EIO);
}


static int
test_pidfile_lock_serializes_competing_open(void)
{
	char lock_path[] = "/tmp/lldt-pidfile-lock.XXXXXX";
	int first_fd = -1, second_fd = -1;
	int result = 1;

	first_fd = mkstemp(lock_path);
	if (first_fd < 0)
		return 1;
	if (lldt_pidfile_try_exclusive_lock(first_fd) != 0)
		goto out;
	second_fd = open(lock_path, O_RDWR);
	if (second_fd < 0)
		goto out;
	errno = 0;
	if (lldt_pidfile_try_exclusive_lock(second_fd) == 0)
		goto out;
	if (errno == EWOULDBLOCK || errno == EAGAIN)
		result = 0;
out:
	if (second_fd >= 0)
		close(second_fd);
	if (first_fd >= 0)
		close(first_fd);
	unlink(lock_path);
	return result;
}


int
main(void)
{
	static const char no_nul[] = { '4', '2' };
	static const char embedded_nul[] = { '4', '2', '\0', '3' };
	static const char overflow[] = "2147483648";
	static const char maximum[] = "2147483647\n";
	static const char too_many_digits[] = "00000000001";
	static const char too_long[] = "123456789012";
	pid_t actual = 0;

	expect_valid("1", 1, (pid_t)1);
	expect_valid("42\n", 3, (pid_t)42);
	expect_valid("00042", 5, (pid_t)42);
	expect_valid(no_nul, sizeof(no_nul), (pid_t)42);
	expect_valid(maximum, sizeof(maximum) - 1, (pid_t)INT_MAX);

	expect_invalid(NULL, 1, EINVAL);
	expect_invalid("", 0, EINVAL);
	expect_invalid("\n", 1, EINVAL);
	expect_invalid("0", 1, EINVAL);
	expect_invalid("-1", 2, EINVAL);
	expect_invalid("+1", 2, EINVAL);
	expect_invalid(" 1", 2, EINVAL);
	expect_invalid("1x", 2, EINVAL);
	expect_invalid("1\n\n", 3, EINVAL);
	expect_invalid("1\r\n", 3, EINVAL);
	expect_invalid(embedded_nul, sizeof(embedded_nul), EINVAL);
	expect_invalid(overflow, sizeof(overflow) - 1, ERANGE);
	expect_invalid(too_many_digits, sizeof(too_many_digits) - 1, EINVAL);
	expect_invalid(too_long, sizeof(too_long) - 1, EINVAL);
	expect_invalid("2147483647\n\n", 12, EINVAL);

	errno = 0;
	assert(lldt_pidfile_parse_pid("1", 1, NULL) == -1);
	assert(errno == EINVAL);
	assert(lldt_pidfile_parse_pid(NULL, 0, &actual) == -1);
	assert(errno == EINVAL);

test_interface_name_and_pidfile_path_identity();
	puts("LLTD full interface-name/PID-path identity regression: PASS");
	test_stale_pid_reuse_does_not_block_lltd_start();
	puts("LLTD PID reuse and tri-state legacy identity regression: PASS");
	test_pidfile_descriptor_validation();
	puts("LLTD PID-file descriptor ownership/mode/hard-link regression: PASS");
	puts("LLTD bounded PID-file parser regression: PASS");
	if (test_pidfile_lock_serializes_competing_open() != 0)
		return 1;
	return 0;
}
