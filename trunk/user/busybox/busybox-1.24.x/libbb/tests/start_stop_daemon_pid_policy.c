#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include "start_stop_daemon_pid_policy.h"
#include "start_stop_daemon_pid_policy.h"

static void expect_pidfile_invalid(const char *value, size_t length, int error)
{
	unsigned int pid = 77;

	assert(start_stop_daemon_pidfile_parse(value, length, &pid) == -1);
	assert(errno == error);
	assert(pid == 77);
}

static void test_pidfile_parser_boundaries(void)
{
	unsigned int pid = 0;
	const char embedded_nul[] = { '1', '2', '\0', '3' };
	char too_large[32];

	assert(start_stop_daemon_pidfile_parse("123\n", 4, &pid) == 0);
	assert(pid == 123 && errno == 0);
	assert(start_stop_daemon_pidfile_parse(" \t123 \r\n", 8, &pid) == 0);
	assert(pid == 123 && errno == 0);
	assert(start_stop_daemon_pidfile_parse("123", 3, &pid) == 0);
	assert(pid == 123 && errno == 0);
	expect_pidfile_invalid("", 0, EINVAL);
	expect_pidfile_invalid(" \t\r\n", 4, EINVAL);
	expect_pidfile_invalid("0\n", 2, EINVAL);
	expect_pidfile_invalid("-1\n", 3, EINVAL);
	expect_pidfile_invalid("+1\n", 3, EINVAL);
	expect_pidfile_invalid("abc\n", 4, EINVAL);
	expect_pidfile_invalid("123garbage\n", 11, EINVAL);
	expect_pidfile_invalid("123 456\n", 8, EINVAL);
	expect_pidfile_invalid(embedded_nul, sizeof(embedded_nul), EINVAL);
	snprintf(too_large, sizeof(too_large), "%u0", (unsigned int)INT_MAX);
	expect_pidfile_invalid(too_large, strlen(too_large), ERANGE);
	assert(start_stop_daemon_pidfile_parse(NULL, 1, &pid) == -1);
	assert(errno == EINVAL);
	assert(start_stop_daemon_pidfile_parse("1", 1, NULL) == -1);
	assert(errno == EINVAL);
}


static void test_getpriority_error_classification(void)
{
	assert(start_stop_daemon_getpriority_error(-1, 0) == 0);
	assert(start_stop_daemon_getpriority_error(-1, EACCES) == EACCES);
	assert(start_stop_daemon_getpriority_error(-1, EPERM) == EPERM);
	assert(start_stop_daemon_getpriority_error(-1, EIO) == EIO);
	assert(start_stop_daemon_getpriority_error(0, EACCES) == 0);
	assert(start_stop_daemon_getpriority_error(7, 0) == 0);
}


static void test_pidfile_file_type_result(void)
{
	assert(start_stop_daemon_pidfile_file_result(1, 0) == 0);
	assert(errno == 0);
	assert(start_stop_daemon_pidfile_file_result(0, 0) == 1);
	assert(errno == 0);
	assert(start_stop_daemon_pidfile_file_result(0, EACCES) == -1);
	assert(errno == EACCES);
}

static void test_pidfile_open_policy(void)
{
	char target[] = "/tmp/start-stop-daemon-pidfile-target-XXXXXX";
	char link_path[] = "/tmp/start-stop-daemon-pidfile-link-XXXXXX";
	char fifo_path[] = "/tmp/start-stop-daemon-pidfile-fifo-XXXXXX";
	char contents[8];
	struct stat sb;
	int flags, read_flags, fd;

	flags = start_stop_daemon_pidfile_open_flags();
	read_flags = start_stop_daemon_pidfile_read_flags();
	assert((flags & O_NOFOLLOW) != 0);
	assert((flags & O_NOCTTY) != 0);
	assert((read_flags & O_NOCTTY) != 0);
	assert((read_flags & O_NOFOLLOW) != 0);
	assert((read_flags & O_NONBLOCK) != 0);
	assert((read_flags & O_RDONLY) == O_RDONLY);
	assert((read_flags & O_WRONLY) == 0);
	assert((flags & O_NONBLOCK) != 0);
	assert((flags & O_TRUNC) == 0);

	fd = mkstemp(target);
	assert(fd >= 0);
	assert(write(fd, "keep", 4) == 4);
	assert(close(fd) == 0);

	fd = mkstemp(link_path);
	assert(fd >= 0);
	assert(close(fd) == 0);
	assert(unlink(link_path) == 0);
	assert(symlink(target, link_path) == 0);

	errno = 0;
	fd = open(link_path, flags, 0666);
	assert(fd == -1);
	assert(errno == ELOOP);
	errno = 0;
	fd = open(link_path, read_flags);
	assert(fd == -1);
	assert(errno == ELOOP);

	fd = open(target, O_RDONLY);
	assert(fd >= 0);
	memset(contents, 0, sizeof(contents));
	assert(read(fd, contents, 4) == 4);
	assert(strcmp(contents, "keep") == 0);
	assert(close(fd) == 0);

	fd = mkstemp(fifo_path);
	assert(fd >= 0);
	assert(close(fd) == 0);
	assert(unlink(fifo_path) == 0);
	assert(mkfifo(fifo_path, 0600) == 0);
	errno = 0;
	fd = open(fifo_path, flags, 0666);
	assert(fd == -1);
	assert(errno == ENXIO);
	fd = open(fifo_path, read_flags);
	assert(fd >= 0);
	assert(fstat(fd, &sb) == 0);
	assert(!S_ISREG(sb.st_mode));
	assert(close(fd) == 0);
	assert(unlink(fifo_path) == 0);

	fd = open("/dev/null", flags, 0666);
	assert(fd >= 0);
	assert(fstat(fd, &sb) == 0);
	assert(!S_ISREG(sb.st_mode));
	assert(close(fd) == 0);
	fd = open("/dev/null", read_flags);
	assert(fd >= 0);
	assert(fstat(fd, &sb) == 0);
	assert(!S_ISREG(sb.st_mode));
	assert(close(fd) == 0);

	assert(unlink(link_path) == 0);
	assert(unlink(target) == 0);
}


static void test_pidfile_write_target_policy(void)
{
	assert(start_stop_daemon_pidfile_write_target_result(0, 0, 0, 0) == 1);
	assert(errno == 0);
	assert(start_stop_daemon_pidfile_write_target_result(1, 1, 1, 0) == 0);
	assert(errno == 0);
	assert(start_stop_daemon_pidfile_write_target_result(1, 0, 1, 0) == -1);
	assert(errno == EPERM);
	assert(start_stop_daemon_pidfile_write_target_result(1, 1, 0, 0) == -1);
	assert(errno == EPERM);
	assert(start_stop_daemon_pidfile_write_target_result(1, 1, 1, 1) == -1);
	assert(errno == EPERM);
}

static void test_pidfile_write_result(void)
{
	assert(start_stop_daemon_pidfile_write_result(4, 4, 0) == 0);
	assert(errno == 0);
	assert(start_stop_daemon_pidfile_write_result(3, 4, 0) == -1);
	assert(errno == EIO);
	assert(start_stop_daemon_pidfile_write_result(-1, 4, ENOSPC) == -1);
	assert(errno == ENOSPC);
}

static void test_metadata_error_classification(void)
{
	assert(start_stop_daemon_pid_metadata_result(0) == 1);
	assert(start_stop_daemon_pid_metadata_result(ENOENT) == 0);
	assert(start_stop_daemon_pid_metadata_result(ESRCH) == 0);
	assert(start_stop_daemon_pid_metadata_result(EACCES) == -1);
	assert(start_stop_daemon_pid_metadata_result(EPERM) == -1);
	assert(start_stop_daemon_pid_metadata_result(EIO) == -1);
	assert(start_stop_daemon_pid_metadata_result(EINTR) == -1);
	assert(start_stop_daemon_pid_metadata_result(EPROTO) == -1);
	assert(start_stop_daemon_pid_metadata_result(EOVERFLOW) == -1);
}

static void test_match_result_classification(void)
{
	errno = EIO;
	assert(start_stop_daemon_match_result(1, 0) == 1);
	assert(errno == 0);

	errno = EIO;
	assert(start_stop_daemon_match_result(0, 0) == 0);
	assert(errno == 0);

	assert(start_stop_daemon_match_result(-1, EACCES) == -1);
	assert(errno == EACCES);

	assert(start_stop_daemon_match_result(-1, 0) == -1);
	assert(errno == EIO);
}


static int scripted_option_match(int result, int error)
{
	errno = error;
	return result;
}

static void test_match_errno_is_captured_after_predicate(void)
{
	int match_status, result;

	errno = 0;
	match_status = scripted_option_match(-1, EACCES);
	result = start_stop_daemon_match_result(match_status, errno);
	assert(result == -1);
	assert(errno == EACCES);

	errno = 0;
	match_status = scripted_option_match(-1, EIO);
	result = start_stop_daemon_match_result(match_status, errno);
	assert(result == -1);
	assert(errno == EIO);
}


static void test_generation_error_classification(void)
{
	assert(start_stop_daemon_pid_generation_result(1, 0) == 1);
	assert(start_stop_daemon_pid_generation_result(0, 0) == 0);
	assert(start_stop_daemon_pid_generation_result(-1, EAGAIN) == 0);
	assert(start_stop_daemon_pid_generation_result(-1, ENOENT) == 0);
	assert(start_stop_daemon_pid_generation_result(-1, ESRCH) == 0);
	assert(start_stop_daemon_pid_generation_result(-1, EACCES) == -1);
	assert(start_stop_daemon_pid_generation_result(-1, EIO) == -1);
	assert(start_stop_daemon_pid_generation_result(-1, EINTR) == -1);
	assert(start_stop_daemon_pid_generation_result(-2, EAGAIN) == -1);
}

static void test_generation_result_clears_expected_races(void)
{
	errno = EAGAIN;
	assert(start_stop_daemon_pid_generation_result(-1, EAGAIN) == 0);
	assert(errno == 0);

	errno = EIO;
	assert(start_stop_daemon_pid_generation_result(0, 0) == 0);
	assert(errno == 0);

	errno = EIO;
	assert(start_stop_daemon_pid_generation_result(1, 0) == 1);
	assert(errno == 0);

	errno = 0;
	assert(start_stop_daemon_pid_generation_result(-1, 0) == -1);
	assert(errno == EIO);
}

int main(void)
{
	test_pidfile_parser_boundaries();
	test_getpriority_error_classification();
	test_pidfile_open_policy();
	test_pidfile_write_result();
	test_pidfile_write_target_policy();
	test_pidfile_file_type_result();
	test_metadata_error_classification();
	test_match_result_classification();
	test_match_errno_is_captured_after_predicate();
	test_generation_error_classification();
	test_generation_result_clears_expected_races();
	puts("BusyBox start-stop-daemon PID identity policy regression: PASS");
	return 0;
}
