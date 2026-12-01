#define _GNU_SOURCE
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

/* Inject EINTR into file sync and directory-descriptor close. */
static int qmi_test_fsync_interrupt_call = -1;
static int qmi_test_fsync_call_count;
static int qmi_test_close_interrupt_call = -1;
static int qmi_test_close_call_count;
static char qmi_test_closed_directory[PATH_MAX];
static unsigned int qmi_test_write_interrupts_remaining;
static unsigned int qmi_test_write_call_count;
static char qmi_test_write_file_path[PATH_MAX];
static unsigned int qmi_test_unlink_interrupts_remaining;
static unsigned int qmi_test_unlink_call_count;

static int
qmi_test_close(int fd)
{
	char descriptor_path[64];
	ssize_t length;
	int status;

	qmi_test_close_call_count++;
	if (qmi_test_close_call_count != qmi_test_close_interrupt_call)
		return close(fd);

	snprintf(descriptor_path, sizeof(descriptor_path),
		 "/proc/self/fd/%d", fd);
	length = readlink(descriptor_path, qmi_test_closed_directory,
			  sizeof(qmi_test_closed_directory) - 1);
	if (length > 0 && (size_t)length < sizeof(qmi_test_closed_directory))
		qmi_test_closed_directory[length] = '\0';
	else
		qmi_test_closed_directory[0] = '\0';

	status = close(fd);
	if (status == 0) {
		errno = EINTR;
		return -1;
	}
	return status;
}

static int
qmi_test_fsync(int fd)
{
	qmi_test_fsync_call_count++;
	if (qmi_test_fsync_call_count == qmi_test_fsync_interrupt_call) {
		errno = EINTR;
		return -1;
	}
	return fsync(fd);
}

static ssize_t
qmi_test_write(int fd, const void *buffer, size_t length)
{
	char descriptor_path[64];
	ssize_t path_length;

	qmi_test_write_call_count++;
	if (qmi_test_write_file_path[0] == '\0') {
		snprintf(descriptor_path, sizeof(descriptor_path),
			 "/proc/self/fd/%d", fd);
		path_length = readlink(descriptor_path, qmi_test_write_file_path,
				       sizeof(qmi_test_write_file_path) - 1);
		if (path_length > 0 &&
		    (size_t)path_length < sizeof(qmi_test_write_file_path))
			qmi_test_write_file_path[path_length] = '\0';
		else
			qmi_test_write_file_path[0] = '\0';
	}
	if (qmi_test_write_interrupts_remaining > 0) {
		qmi_test_write_interrupts_remaining--;
		errno = EINTR;
		return -1;
	}
	return write(fd, buffer, length);
}

static int
qmi_test_unlinkat(int directory_fd, const char *name, int flags)
{
	qmi_test_unlink_call_count++;
	if (qmi_test_unlink_interrupts_remaining > 0) {
		qmi_test_unlink_interrupts_remaining--;
		errno = EINTR;
		return -1;
	}
	return unlinkat(directory_fd, name, flags);
}

#define CONFIG_FILE_SYNC_FSYNC(fd) qmi_test_fsync(fd)
#define CONFIG_FILE_SYNC_UNLINKAT(directory_fd, name, flags) qmi_test_unlinkat(directory_fd, name, flags)
#define MODEM_QMI_CREDENTIALS_CLOSE(fd) qmi_test_close(fd)
#define MODEM_QMI_CREDENTIALS_WRITE(fd, buffer, length) qmi_test_write(fd, buffer, length)
#include "../modem_qmi_credentials_file.h"
#include "../../../uqmi/uqmi-private-credentials.h"

static void
test_credentials_write_retries_transient_eintr(void)
{
	struct modem_qmi_credentials_file file;

	qmi_test_write_interrupts_remaining = 1;
	qmi_test_write_call_count = 0;
	qmi_test_write_file_path[0] = '\0';
	assert(modem_qmi_credentials_file_create(NULL, "alice", "secret", &file) == 0);
	assert(qmi_test_write_call_count == 2);
	assert(qmi_test_write_file_path[0] != '\0');
	assert(access(qmi_test_write_file_path, F_OK) == 0);
	assert(modem_qmi_credentials_file_cleanup(&file) == 0);
	assert(access(qmi_test_write_file_path, F_OK) == -1 && errno == ENOENT);
	qmi_test_write_interrupts_remaining = 0;
}

static void
test_credentials_write_bounds_persistent_eintr(void)
{
	struct modem_qmi_credentials_file file;

	qmi_test_write_interrupts_remaining =
		MODEM_QMI_CREDENTIALS_WRITE_MAX_EINTR_RETRIES + 4U;
	qmi_test_write_call_count = 0;
	qmi_test_write_file_path[0] = '\0';
	errno = 0;
	assert(modem_qmi_credentials_file_create(NULL, "alice", "secret", &file) == -1);
	assert(errno == EINTR);
	assert(qmi_test_write_call_count ==
	       MODEM_QMI_CREDENTIALS_WRITE_MAX_EINTR_RETRIES + 1U);
	assert(qmi_test_write_file_path[0] != '\0');
	assert(access(qmi_test_write_file_path, F_OK) == -1 && errno == ENOENT);
	assert(file.directory[0] == '\0');
	assert(file.path[0] == '\0');
	qmi_test_write_interrupts_remaining = 0;
}

static void
test_credentials_cleanup_retries_unlink_eintr(void)
{
	struct modem_qmi_credentials_file file;
	char directory[PATH_MAX], path[PATH_MAX];
	int length;

	qmi_test_write_interrupts_remaining = 0;
	qmi_test_write_file_path[0] = '\0';
	assert(modem_qmi_credentials_file_create(NULL, "alice", "secret", &file) == 0);
	length = snprintf(directory, sizeof(directory), "%s", file.directory);
	assert(length > 0 && (size_t)length < sizeof(directory));
	length = snprintf(path, sizeof(path), "%s", file.path);
	assert(length > 0 && (size_t)length < sizeof(path));

	qmi_test_unlink_interrupts_remaining = 3;
	qmi_test_unlink_call_count = 0;
	assert(modem_qmi_credentials_file_cleanup(&file) == 0);
	assert(qmi_test_unlink_call_count == 4);
	assert(access(path, F_OK) == -1 && errno == ENOENT);
	assert(access(directory, F_OK) == -1 && errno == ENOENT);
	qmi_test_unlink_interrupts_remaining = 0;
}

static void
test_credentials_cleanup_bounds_persistent_unlink_eintr(void)
{
	struct modem_qmi_credentials_file file;
	char directory[PATH_MAX], path[PATH_MAX];
	int length;

	assert(modem_qmi_credentials_file_create(NULL, "alice", "secret", &file) == 0);
	length = snprintf(directory, sizeof(directory), "%s", file.directory);
	assert(length > 0 && (size_t)length < sizeof(directory));
	length = snprintf(path, sizeof(path), "%s", file.path);
	assert(length > 0 && (size_t)length < sizeof(path));

	qmi_test_unlink_interrupts_remaining = 32;
	qmi_test_unlink_call_count = 0;
	errno = 0;
	assert(modem_qmi_credentials_file_cleanup(&file) == EINTR);
	assert(errno == EINTR);
	assert(qmi_test_unlink_call_count ==
	       CONFIG_FILE_SYNC_MAX_UNLINK_EINTR_RETRIES + 1U);
	assert(access(path, F_OK) == 0);
	assert(access(directory, F_OK) == 0);

	qmi_test_unlink_interrupts_remaining = 0;
	qmi_test_unlink_call_count = 0;
	assert(modem_qmi_credentials_file_cleanup(&file) == 0);
	assert(qmi_test_unlink_call_count == 1);
	assert(access(path, F_OK) == -1 && errno == ENOENT);
	assert(access(directory, F_OK) == -1 && errno == ENOENT);
}

static void
test_credentials_fsync_retries_eintr(void)
{
	struct modem_qmi_credentials_file file;

	qmi_test_fsync_call_count = 0;
	qmi_test_fsync_interrupt_call = 1;
	assert(modem_qmi_credentials_file_create(NULL, "alice", "secret", &file) == 0);
	qmi_test_fsync_interrupt_call = -1;
	assert(qmi_test_fsync_call_count == 2);
	assert(modem_qmi_credentials_file_cleanup(&file) == 0);
}

static void
test_directory_close_eintr_cleans_staged_credentials(void)
{
	struct modem_qmi_credentials_file file;
	struct stat directory_stat;

	qmi_test_close_call_count = 0;
	qmi_test_close_interrupt_call = 2;
	qmi_test_closed_directory[0] = '\0';
	errno = 0;
	assert(modem_qmi_credentials_file_create(NULL, "alice", "secret",
						 &file) == -1);
	assert(errno == EINTR);
	qmi_test_close_interrupt_call = -1;
	/* File close, injected directory close, and cleanup's retry close. */
	assert(qmi_test_close_call_count == 3);
	assert(qmi_test_closed_directory[0] != '\0');
	assert(stat(qmi_test_closed_directory, &directory_stat) == -1);
	assert(errno == ENOENT);
	assert(file.directory[0] == '\0');
}

static void
test_cleanup_retry_recovers_after_transient_close_error(void)
{
	struct modem_qmi_credentials_file file;
	struct stat directory_stat;
	char directory[PATH_MAX];

	assert(modem_qmi_credentials_file_create(NULL, "alice", "secret",
						 &file) == 0);
	snprintf(directory, sizeof(directory), "%s", file.directory);
	qmi_test_close_call_count = 0;
	qmi_test_close_interrupt_call = 1;
	assert(modem_qmi_credentials_file_cleanup_retry(&file) == 0);
	qmi_test_close_interrupt_call = -1;
	assert(qmi_test_close_call_count == 2);
	assert(stat(directory, &directory_stat) == -1);
	assert(errno == ENOENT);
	assert(file.directory[0] == '\0');
}

static void
test_private_qmi_credentials_round_trip_and_cleanup(void)
{
	struct modem_qmi_credentials_file file;
	struct uqmi_private_credentials credentials;
	struct stat directory_stat, file_stat;
	char directory[PATH_MAX];

	assert(modem_qmi_credentials_file_create(NULL, "alice", "secret",
						 &file) == 0);
	assert(file.directory[0] && file.path[0]);
	snprintf(directory, sizeof(directory), "%s", file.directory);
	assert(stat(file.directory, &directory_stat) == 0);
	assert(S_ISDIR(directory_stat.st_mode));
	assert(directory_stat.st_uid == geteuid());
	assert((directory_stat.st_mode & 07777) == 0700);
	assert(stat(file.path, &file_stat) == 0);
	assert(S_ISREG(file_stat.st_mode));
	assert(file_stat.st_uid == geteuid());
	assert((file_stat.st_mode & 07777) == 0600);
	assert(file_stat.st_nlink == 1);

	assert(uqmi_private_credentials_load(file.path, &credentials) == 0);
	assert(!credentials.has_pin);
	assert(credentials.has_username && strcmp(credentials.username, "alice") == 0);
	assert(credentials.has_password && strcmp(credentials.password, "secret") == 0);
	assert(access(file.path, F_OK) == -1 && errno == ENOENT);
	uqmi_private_credentials_clear(&credentials);
	assert(modem_qmi_credentials_file_cleanup(&file) == 0);
	assert(access(directory, F_OK) == -1 && errno == ENOENT);
}

static void
test_pin_only_and_auth_only_files(void)
{
	struct modem_qmi_credentials_file file;
	struct uqmi_private_credentials credentials;

	assert(modem_qmi_credentials_file_create("4321", NULL, NULL, &file) == 0);
	assert(uqmi_private_credentials_load(file.path, &credentials) == 0);
	assert(credentials.has_pin && !credentials.has_username && !credentials.has_password);
	uqmi_private_credentials_clear(&credentials);
	assert(modem_qmi_credentials_file_cleanup(&file) == 0);

	assert(modem_qmi_credentials_file_create(NULL, "bob", "pass", &file) == 0);
	assert(uqmi_private_credentials_load(file.path, &credentials) == 0);
	assert(!credentials.has_pin && credentials.has_username && credentials.has_password);
	assert(strcmp(credentials.username, "bob") == 0);
	assert(strcmp(credentials.password, "pass") == 0);
	uqmi_private_credentials_clear(&credentials);
	assert(modem_qmi_credentials_file_cleanup(&file) == 0);
}

static void
test_injection_and_incomplete_pairs_are_rejected(void)
{
	struct modem_qmi_credentials_file file;

	assert(modem_qmi_credentials_file_create("1234\n--reset-dms", NULL, NULL,
						 &file) == -1);
	assert(errno == EINVAL);
	assert(modem_qmi_credentials_file_create(NULL, "alice\r--reset-dms", "secret",
						 &file) == -1);
	assert(errno == EINVAL);
	assert(modem_qmi_credentials_file_create(NULL, "alice", NULL, &file) == -1);
	assert(errno == EINVAL);
	assert(modem_qmi_credentials_file_create(NULL, NULL, NULL, &file) == -1);
	assert(errno == EINVAL);
}

static void
test_cleanup_removes_unconsumed_file(void)
{
	struct modem_qmi_credentials_file file;
	char directory[PATH_MAX];

	assert(modem_qmi_credentials_file_create(NULL, "alice", "secret", &file) == 0);
	snprintf(directory, sizeof(directory), "%s", file.directory);
	assert(access(file.path, F_OK) == 0);
	assert(modem_qmi_credentials_file_cleanup(&file) == 0);
	assert(access(directory, F_OK) == -1 && errno == ENOENT);
}

static void
test_cleanup_refuses_replacement_inode(void)
{
	struct modem_qmi_credentials_file file;
	struct stat original_stat, replacement_stat;
	char directory[PATH_MAX];
	char contents[32] = {0};
	int original_fd, replacement_fd;

	assert(modem_qmi_credentials_file_create(NULL, "alice", "secret", &file) == 0);
	snprintf(directory, sizeof(directory), "%s", file.directory);
	original_fd = open(file.path, O_RDONLY | O_NOFOLLOW);
	assert(original_fd >= 0);
	assert(fstat(original_fd, &original_stat) == 0);

	/* Model uqmi consuming the original path, followed by a path replacement. */
	assert(unlink(file.path) == 0);
	replacement_fd = open(file.path,
			      O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0600);
	assert(replacement_fd >= 0);
	assert(write(replacement_fd, "replacement", 11) == 11);
	assert(fsync(replacement_fd) == 0);
	assert(close(replacement_fd) == 0);
	assert(stat(file.path, &replacement_stat) == 0);
	assert(original_stat.st_dev != replacement_stat.st_dev ||
	       original_stat.st_ino != replacement_stat.st_ino);

	assert(modem_qmi_credentials_file_cleanup(&file) == EPERM);
	assert(errno == EPERM);
	assert(access(directory, F_OK) == 0);
	replacement_fd = open(file.path, O_RDONLY | O_NOFOLLOW);
	assert(replacement_fd >= 0);
	assert(read(replacement_fd, contents, sizeof(contents) - 1) == 11);
	assert(strcmp(contents, "replacement") == 0);
	assert(close(replacement_fd) == 0);

	assert(close(original_fd) == 0);
	assert(unlink(file.path) == 0);
	assert(rmdir(directory) == 0);
}

int
main(void)
{
\ttest_credentials_cleanup_retries_unlink_eintr();
\ttest_credentials_cleanup_bounds_persistent_unlink_eintr();
	test_credentials_fsync_retries_eintr();
	test_credentials_write_retries_transient_eintr();
	test_credentials_write_bounds_persistent_eintr();
	test_directory_close_eintr_cleans_staged_credentials();
	test_cleanup_retry_recovers_after_transient_close_error();
	test_private_qmi_credentials_round_trip_and_cleanup();
	test_pin_only_and_auth_only_files();
	test_injection_and_incomplete_pairs_are_rejected();
	test_cleanup_removes_unconsumed_file();
	test_cleanup_refuses_replacement_inode();
	puts("modem QMI private credential staging and parser integration: PASS");
	return 0;
}
