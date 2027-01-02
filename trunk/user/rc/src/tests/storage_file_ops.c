#define _GNU_SOURCE 1
#define STORAGE_FILE_OPS_TEST 1
#define STORAGE_FILE_OPS_TEST_IO 1
#include "storage_file_ops.h"
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>

static int replace_before_open;
static int replace_before_publish;
static char outside_path[PATH_MAX];
static unsigned int injected_read_eintr;
static unsigned int injected_write_eintr;
static unsigned int observed_read_eintr;
static unsigned int observed_write_eintr;
static unsigned int injected_unlinkat_eintr;
static unsigned int observed_unlinkat_eintr;
static unsigned int injected_unlinkat_eio;
static unsigned int observed_unlinkat_eio;
static unsigned int injected_directory_fsync_eintr;
static unsigned int observed_directory_fsync_eintr;
static unsigned int observed_directory_fsync_calls;
static unsigned int directory_fsync_fail_on_call;
static unsigned int injected_file_fsync_eintr;
static unsigned int observed_file_fsync_eintr;
static unsigned int observed_file_fsync_calls;
static int injected_file_fsync_error;
static int injected_directory_fsync_error;
static unsigned int observed_directory_fsync_error;
static size_t test_write_chunk_limit;
static unsigned int observed_partial_writes;
static int rearm_write_eintr_after_first_partial;
static int inject_execvp_reuse_closed_fd;
static int execvp_reused_fd = -1;

ssize_t storage_file_ops_test_read(int fd, void *buffer, size_t count)
{
	if (injected_read_eintr != 0) {
		--injected_read_eintr;
		++observed_read_eintr;
		errno = EINTR;
		return -1;
	}
	return read(fd, buffer, count);
}

ssize_t storage_file_ops_test_write(int fd, const void *buffer, size_t count)
{
	if (injected_write_eintr != 0) {
		--injected_write_eintr;
		++observed_write_eintr;
		errno = EINTR;
		return -1;
	}
	{
		size_t requested = count;
		ssize_t written;
		if (test_write_chunk_limit != 0 && count > test_write_chunk_limit)
			count = test_write_chunk_limit;
		written = write(fd, buffer, count);
		if (written > 0 && (size_t)written < requested) {
			++observed_partial_writes;
			if (rearm_write_eintr_after_first_partial) {
				rearm_write_eintr_after_first_partial = 0;
				injected_write_eintr = STORAGE_FILE_OPS_IO_RETRY_LIMIT;
			}
		}
		return written;
	}
}

int storage_file_ops_test_unlinkat(int parent_fd, const char *name, int flags)
{
	if (injected_unlinkat_eintr != 0) {
		--injected_unlinkat_eintr;
		++observed_unlinkat_eintr;
		errno = EINTR;
		return -1;
	}
	if (injected_unlinkat_eio != 0) {
		--injected_unlinkat_eio;
		++observed_unlinkat_eio;
		errno = EIO;
		return -1;
	}
	return unlinkat(parent_fd, name, flags);
}

int storage_file_ops_test_fsync(int fd)
{
	struct stat status;

	if (fstat(fd, &status) != 0)
		return -1;
	if (S_ISDIR(status.st_mode)) {
		++observed_directory_fsync_calls;
		if (injected_directory_fsync_eintr != 0) {
			--injected_directory_fsync_eintr;
			++observed_directory_fsync_eintr;
			errno = EINTR;
			return -1;
		}
		if (injected_directory_fsync_error != 0 &&
		    (directory_fsync_fail_on_call == 0 ||
		     observed_directory_fsync_calls == directory_fsync_fail_on_call)) {
			++observed_directory_fsync_error;
			errno = injected_directory_fsync_error;
			return -1;
		}
	} else if (S_ISREG(status.st_mode)) {
		++observed_file_fsync_calls;
		if (injected_file_fsync_eintr != 0) {
			--injected_file_fsync_eintr;
			++observed_file_fsync_eintr;
			errno = EINTR;
			return -1;
		}
		if (injected_file_fsync_error != 0) {
			errno = injected_file_fsync_error;
			return -1;
		}
	}
	return fsync(fd);
}

int storage_file_ops_test_execvp(const char *file, char *const argv[])
{
	int temporary_fd;

	if (!inject_execvp_reuse_closed_fd)
		return execvp(file, argv);
	temporary_fd = open("/dev/null", O_RDONLY | O_CLOEXEC);
	if (temporary_fd < 0)
		return -1;
	execvp_reused_fd = fcntl(temporary_fd, F_DUPFD_CLOEXEC, 32);
	if (close(temporary_fd) != 0 || execvp_reused_fd < 0)
		return -1;
	errno = ENOENT;
	return -1;
}

void storage_file_ops_test_before_open(int parent_fd, const char *name)
{
	if (replace_before_open && strcmp(name, "open-race") == 0) {
		replace_before_open = 0;
		(void)unlinkat(parent_fd, name, 0);
		(void)symlinkat(outside_path, parent_fd, name);
	}
}

void storage_file_ops_test_before_publish(int parent_fd, const char *name)
{
	if (replace_before_publish && strcmp(name, "publish-race") == 0) {
		replace_before_publish = 0;
		(void)unlinkat(parent_fd, name, 0);
		(void)symlinkat(outside_path, parent_fd, name);
	}
}

static int feed_stdin(const char *text)
{
	int descriptors[2];
	size_t length = strlen(text);
	if (pipe(descriptors) != 0)
		return -1;
	if (write(descriptors[1], text, length) != (ssize_t)length) {
		close(descriptors[0]);
		close(descriptors[1]);
		return -1;
	}
	if (close(descriptors[1]) != 0 || dup2(descriptors[0], STDIN_FILENO) < 0) {
		close(descriptors[0]);
		return -1;
	}
	return close(descriptors[0]);
}

static int write_text_at(int dir_fd, const char *name, const char *value)
{
	int fd = openat(dir_fd, name, O_WRONLY | O_CREAT | O_EXCL, 0600);
	size_t length = strlen(value);
	ssize_t written;
	if (fd < 0)
		return -1;
	written = write(fd, value, length);
	if (written != (ssize_t)length) {
		int saved_errno = errno ? errno : EIO;
		close(fd);
		errno = saved_errno;
		return -1;
	}
	return close(fd);
}

static int file_equals_at(int dir_fd, const char *name, const char *expected)
{
	char buffer[128];
	ssize_t count;
	int fd = openat(dir_fd, name, O_RDONLY | O_NOFOLLOW);
	if (fd < 0)
		return 0;
	count = read(fd, buffer, sizeof(buffer) - 1);
	close(fd);
	if (count < 0)
		return 0;
	buffer[count] = '\0';
	return strcmp(buffer, expected) == 0;
}

static int remove_test_tree(const char *path)
{
	char command[PATH_MAX + 32];
	int length = snprintf(command, sizeof(command), "rm -rf -- '%s'", path);
	return length > 0 && (size_t)length < sizeof(command) ? system(command) : -1;
}

static int
storage_file_ops_copy_fd_eintr_case(int root_fd, const char *name,
				    unsigned int read_eintr,
				    unsigned int write_eintr,
				    unsigned int expected_read_eintr,
				    unsigned int expected_write_eintr,
				    int expect_success)
{
	static const char payload[] = "copy-data";
	int input[2] = { -1, -1 };
	int output = -1;
	int result;
	int saved_errno;
	int close_result = 0;

	if (pipe(input) != 0)
		return -1;
	if (write(input[1], payload, sizeof(payload) - 1) !=
	    (ssize_t)(sizeof(payload) - 1)) {
		close(input[0]);
		close(input[1]);
		return -1;
	}
	if (close(input[1]) != 0) {
		close(input[0]);
		return -1;
	}
	input[1] = -1;
	output = openat(root_fd, name,
			O_WRONLY | O_CREAT | O_TRUNC | O_NOFOLLOW | O_CLOEXEC, 0600);
	if (output < 0) {
		close(input[0]);
		return -1;
	}

	injected_read_eintr = read_eintr;
	injected_write_eintr = write_eintr;
	observed_read_eintr = 0;
	observed_write_eintr = 0;
	errno = 0;
	result = storage_file_ops_copy_fd(input[0], output);
	saved_errno = errno;
	if (close(input[0]) != 0)
		close_result = -1;
	if (close(output) != 0)
		close_result = -1;
	if (close_result != 0 || injected_read_eintr != 0 ||
	    injected_write_eintr != 0 ||
	    observed_read_eintr != expected_read_eintr ||
	    observed_write_eintr != expected_write_eintr)
		return -1;

	if (expect_success)
		return result == 0 && file_equals_at(root_fd, name, payload) ? 0 : -1;
	return result < 0 && saved_errno == EINTR &&
	       file_equals_at(root_fd, name, "") ? 0 : -1;
}

static int
storage_file_ops_copy_fd_eintr_test(int root_fd)
{
	if (storage_file_ops_copy_fd_eintr_case(
		    root_fd, "copy-read-retry", STORAGE_FILE_OPS_IO_RETRY_LIMIT, 0,
		    STORAGE_FILE_OPS_IO_RETRY_LIMIT, 0, 1) != 0 ||
	    storage_file_ops_copy_fd_eintr_case(
		    root_fd, "copy-read-exhausted", STORAGE_FILE_OPS_IO_RETRY_LIMIT + 1U, 0,
		    STORAGE_FILE_OPS_IO_RETRY_LIMIT + 1U, 0, 0) != 0 ||
	    storage_file_ops_copy_fd_eintr_case(
		    root_fd, "copy-write-retry", 0, STORAGE_FILE_OPS_IO_RETRY_LIMIT,
		    0, STORAGE_FILE_OPS_IO_RETRY_LIMIT, 1) != 0 ||
	    storage_file_ops_copy_fd_eintr_case(
		    root_fd, "copy-write-exhausted", 0, STORAGE_FILE_OPS_IO_RETRY_LIMIT + 1U,
		    0, STORAGE_FILE_OPS_IO_RETRY_LIMIT + 1U, 0) != 0)
		return -1;
	return 0;
}

static int
storage_file_ops_read_partial_write_test(int root_fd)
{
	int output[2] = { -1, -1 };
	char buffer[64];
	size_t used = 0;
	ssize_t count;
	int result;
	int close_result = 0;

	if (pipe(output) != 0)
		return -1;
	test_write_chunk_limit = 3U;
	observed_partial_writes = 0;
	injected_write_eintr = STORAGE_FILE_OPS_IO_RETRY_LIMIT;
	observed_write_eintr = 0;
	rearm_write_eintr_after_first_partial = 1;
	result = storage_file_ops_read(root_fd, "input", output[1], 0, 0);
	test_write_chunk_limit = 0;
	if (close(output[1]) != 0)
		close_result = -1;
	output[1] = -1;
	while (used < sizeof(buffer) - 1U) {
		count = read(output[0], buffer + used, sizeof(buffer) - 1U - used);
		if (count < 0) {
			if (errno == EINTR)
				continue;
			close_result = -1;
			break;
		}
		if (count == 0)
			break;
		used += (size_t)count;
	}
	if (close(output[0]) != 0)
		close_result = -1;
	buffer[used] = '\0';
	return result == 0 && close_result == 0 && injected_write_eintr == 0 &&
	       observed_write_eintr == 2U * STORAGE_FILE_OPS_IO_RETRY_LIMIT &&
	       rearm_write_eintr_after_first_partial == 0 &&
	       observed_partial_writes >= 2U && strcmp(buffer, "original\n") == 0 ? 0 : -1;
}

static int
storage_file_ops_stage_cleanup_eintr_test(int root_fd)
{
	char temporary[STORAGE_FILE_OPS_TEMP_NAME_MAX];
	struct stat status;
	int result;
	int saved_errno;

	if (write_text_at(root_fd, "rollback-config", "stable-config") != 0 ||
	    feed_stdin("unpublished-config") != 0 ||
	    snprintf(temporary, sizeof(temporary), ".storage-file-%ld-0.tmp",
		     (long)getpid()) >= (int)sizeof(temporary))
		return -1;

	injected_read_eintr = STORAGE_FILE_OPS_IO_RETRY_LIMIT + 1U;
	injected_unlinkat_eintr = 2U;
	observed_unlinkat_eintr = 0;
	errno = 0;
	result = storage_file_ops_stage(root_fd, "rollback-config", 0600, 1);
	saved_errno = errno;
	if (result == 0 || saved_errno != EINTR || injected_read_eintr != 0 ||
	    injected_unlinkat_eintr != 0 || observed_unlinkat_eintr != 2U ||
	    !file_equals_at(root_fd, "rollback-config", "stable-config"))
		return -1;
	errno = 0;
	if (fstatat(root_fd, temporary, &status, AT_SYMLINK_NOFOLLOW) == 0 ||
	    errno != ENOENT)
		return -1;
	return 0;
}

static int
storage_file_ops_stage_publish_unlink_eintr_test(int root_fd)
{
	char temporary[STORAGE_FILE_OPS_TEMP_NAME_MAX];
	struct stat status;

	if (feed_stdin("published-config") != 0 ||
	    snprintf(temporary, sizeof(temporary), ".storage-file-%ld-0.tmp",
		     (long)getpid()) >= (int)sizeof(temporary))
		return -1;

	injected_unlinkat_eintr = 2U;
	observed_unlinkat_eintr = 0;
	if (storage_file_ops_stage(root_fd, "created-config", 0600, 0) != 0 ||
	    injected_unlinkat_eintr != 0 || observed_unlinkat_eintr != 2U ||
	    !file_equals_at(root_fd, "created-config", "published-config"))
		return -1;
	errno = 0;
	if (fstatat(root_fd, temporary, &status, AT_SYMLINK_NOFOLLOW) == 0 ||
	    errno != ENOENT)
		return -1;
	return 0;
}

static int
storage_file_ops_stage_publish_unlink_error_test(int root_fd)
{
	char temporary[STORAGE_FILE_OPS_TEMP_NAME_MAX];
	struct stat destination_status;
	struct stat temporary_status;
	int result;
	int saved_errno;

	if (feed_stdin("visible-after-unlink-eio") != 0 ||
	    snprintf(temporary, sizeof(temporary), ".storage-file-%ld-0.tmp",
		     (long)getpid()) >= (int)sizeof(temporary))
		return -1;

	/*
	 * The first unlink follows successful linkat(); the second is the
	 * best-effort cleanup in storage_file_ops_stage(). Keep both failing
	 * to model a persistent filesystem error rather than transient EINTR.
	 */
	injected_unlinkat_eio = 2U;
	observed_unlinkat_eio = 0;
	errno = 0;
	result = storage_file_ops_stage(root_fd, "created-config-unlink-eio",
					0600, 0);
	saved_errno = errno;
	injected_unlinkat_eio = 0;
	if (result == 0 || saved_errno != EIO ||
	    observed_unlinkat_eio != 2U ||
	    !file_equals_at(root_fd, "created-config-unlink-eio",
			    "visible-after-unlink-eio") ||
	    fstatat(root_fd, "created-config-unlink-eio", &destination_status,
		    AT_SYMLINK_NOFOLLOW) != 0 ||
	    fstatat(root_fd, temporary, &temporary_status,
		    AT_SYMLINK_NOFOLLOW) != 0 ||
	    !S_ISREG(destination_status.st_mode) ||
	    !S_ISREG(temporary_status.st_mode) ||
	    destination_status.st_dev != temporary_status.st_dev ||
	    destination_status.st_ino != temporary_status.st_ino ||
	    destination_status.st_nlink != 2 || temporary_status.st_nlink != 2)
		return -1;

	/* The multiply-linked visible leaf must not be accepted as safe. */
	errno = 0;
	if (storage_file_ops_exists(root_fd, "created-config-unlink-eio") == 0 ||
	    errno != EMLINK)
		return -1;

	/* Remove the injected fault, then prove the retained alias is recoverable. */
	if (unlinkat(root_fd, temporary, 0) != 0 ||
	    storage_file_ops_exists(root_fd, "created-config-unlink-eio") != 0 ||
	    !file_equals_at(root_fd, "created-config-unlink-eio",
			    "visible-after-unlink-eio") ||
	    unlinkat(root_fd, "created-config-unlink-eio", 0) != 0)
		return -1;
	return 0;
}

static int
storage_file_ops_stage_exists_cleanup_error_test(int root_fd)
{
	char temporary[STORAGE_FILE_OPS_TEMP_NAME_MAX];
	struct stat destination_status;
	struct stat temporary_status;
	int result;
	int saved_errno;

	if (feed_stdin("losing-stage-content") != 0 ||
	    snprintf(temporary, sizeof(temporary), ".storage-file-%ld-0.tmp",
		     (long)getpid()) >= (int)sizeof(temporary))
		return -1;

	/*
	 * Simulate a concurrent publisher winning after the initial absent-leaf
	 * check. linkat() then reports EEXIST, but the private stage also fails
	 * its cleanup with EIO. Returning EEXIST here would let callers accept
	 * the winner while silently leaking our staging file.
	 */
	replace_before_publish = 1;
	injected_unlinkat_eio = 1U;
	observed_unlinkat_eio = 0;
	errno = 0;
	result = storage_file_ops_stage(root_fd, "publish-race", 0600, 0);
	saved_errno = errno;
	injected_unlinkat_eio = 0;
	if (result == 0 || saved_errno != EIO ||
	    observed_unlinkat_eio != 1U ||
	    !file_equals_at(AT_FDCWD, outside_path, "outside") ||
	    fstatat(root_fd, "publish-race", &destination_status,
		    AT_SYMLINK_NOFOLLOW) != 0 ||
	    fstatat(root_fd, temporary, &temporary_status,
		    AT_SYMLINK_NOFOLLOW) != 0 ||
	    !S_ISLNK(destination_status.st_mode) ||
	    !S_ISREG(temporary_status.st_mode) ||
	    temporary_status.st_nlink != 1)
		return -1;

	/* The foreign symlink winner remains rejected; it was not followed. */
	errno = 0;
	if (storage_file_ops_exists(root_fd, "publish-race") == 0 ||
	    errno != ELOOP)
		return -1;

	if (unlinkat(root_fd, temporary, 0) != 0 ||
	    unlinkat(root_fd, "publish-race", 0) != 0 ||
	    !file_equals_at(AT_FDCWD, outside_path, "outside"))
		return -1;
	return 0;
}
static int
storage_file_ops_stage_directory_fsync_case(int root_fd, const char *name,
					    int publish,
					    unsigned int interruptions,
					    int expect_success)
{
	static const char payload[] = "directory-synced-content";
	char temporary[STORAGE_FILE_OPS_TEMP_NAME_MAX];
	struct stat status;
	int result;
	int saved_errno;

	if ((publish && write_text_at(root_fd, name, "previous-content") != 0) ||
	    feed_stdin(payload) != 0 ||
	    snprintf(temporary, sizeof(temporary), ".storage-file-%ld-0.tmp",
		     (long)getpid()) >= (int)sizeof(temporary))
		return -1;

	injected_directory_fsync_eintr = interruptions;
	observed_directory_fsync_eintr = 0;
	errno = 0;
	result = storage_file_ops_stage(root_fd, name, 0600, publish);
	saved_errno = errno;
	if (injected_directory_fsync_eintr != 0 ||
	    observed_directory_fsync_eintr != interruptions)
		return -1;
	if (expect_success) {
		if (result != 0)
			return -1;
	} else if (result == 0 || saved_errno != EINTR) {
		return -1;
	}

	/*
	 * A failed directory fsync is reported after publication has become
	 * visible. The caller must treat durability as unknown, not as rollback.
	 */
	if (!file_equals_at(root_fd, name, payload))
		return -1;
	errno = 0;
	if (fstatat(root_fd, temporary, &status, AT_SYMLINK_NOFOLLOW) == 0 ||
	    errno != ENOENT)
		return -1;
	return 0;
}

static int
storage_file_ops_ensure_fsync_test(int root_fd)
{
	struct stat status;
	int result;
	int saved_errno;

	injected_file_fsync_eintr = 2U;
	observed_file_fsync_eintr = 0;
	observed_file_fsync_calls = 0;
	injected_directory_fsync_eintr = 2U;
	observed_directory_fsync_eintr = 0;
	observed_directory_fsync_calls = 0;
	if (storage_file_ops_ensure(root_fd, "ensure-sync-file", 0600) != 0 ||
	    injected_file_fsync_eintr != 0 ||
	    observed_file_fsync_eintr != 2U || observed_file_fsync_calls != 3U ||
	    injected_directory_fsync_eintr != 0 ||
	    observed_directory_fsync_eintr != 2U ||
	    observed_directory_fsync_calls != 3U ||
	    fstatat(root_fd, "ensure-sync-file", &status, AT_SYMLINK_NOFOLLOW) != 0 ||
	    !S_ISREG(status.st_mode))
		return -1;

	observed_file_fsync_calls = 0;
	observed_directory_fsync_calls = 0;
	if (storage_file_ops_ensure(root_fd, "ensure-sync-file", 0600) != 0 ||
	    observed_file_fsync_calls != 1U ||
	    observed_directory_fsync_calls != 1U)
		return -1;

	/* A failed file fsync leaves the name visible but never reports success;
	 * calling ensure again re-syncs the already-created inode. */
	injected_file_fsync_error = EIO;
	errno = 0;
	result = storage_file_ops_ensure(root_fd, "ensure-file-eio", 0600);
	saved_errno = errno;
	injected_file_fsync_error = 0;
	if (result == 0 || saved_errno != EIO ||
	    fstatat(root_fd, "ensure-file-eio", &status, AT_SYMLINK_NOFOLLOW) != 0 ||
	    !S_ISREG(status.st_mode) ||
	    storage_file_ops_ensure(root_fd, "ensure-file-eio", 0600) != 0)
		return -1;

	observed_directory_fsync_calls = 0;
	injected_directory_fsync_error = EIO;
	directory_fsync_fail_on_call = 1U;
	errno = 0;
	result = storage_file_ops_ensure(root_fd, "ensure-sync-file", 0600);
	saved_errno = errno;
	injected_directory_fsync_error = 0;
	directory_fsync_fail_on_call = 0;
	if (result == 0 || saved_errno != EIO ||
	    observed_directory_fsync_calls != 1U ||
	    fstatat(root_fd, "ensure-sync-file", &status, AT_SYMLINK_NOFOLLOW) != 0 ||
	    storage_file_ops_ensure(root_fd, "ensure-sync-file", 0600) != 0)
		return -1;
	return 0;
}

static int
storage_file_ops_ensure_dir_fsync_test(int root_fd)
{
	struct stat status;
	int result;
	int saved_errno;

	injected_directory_fsync_eintr = 2U;
	observed_directory_fsync_eintr = 0;
	observed_directory_fsync_calls = 0;
	if (storage_file_ops_ensure_dir(root_fd, "ensure-sync-directory", 0700) != 0 ||
	    injected_directory_fsync_eintr != 0 ||
	    observed_directory_fsync_eintr != 2U ||
	    observed_directory_fsync_calls != 4U ||
	    fstatat(root_fd, "ensure-sync-directory", &status, AT_SYMLINK_NOFOLLOW) != 0 ||
	    !S_ISDIR(status.st_mode) || (status.st_mode & 0777) != 0700)
		return -1;

	observed_directory_fsync_calls = 0;
	if (storage_file_ops_ensure_dir(root_fd, "ensure-sync-directory", 0700) != 0 ||
	    observed_directory_fsync_calls != 2U)
		return -1;

	observed_directory_fsync_calls = 0;
	injected_directory_fsync_error = EIO;
	directory_fsync_fail_on_call = 2U;
	errno = 0;
	result = storage_file_ops_ensure_dir(root_fd, "ensure-sync-directory", 0700);
	saved_errno = errno;
	injected_directory_fsync_error = 0;
	directory_fsync_fail_on_call = 0;
	if (result == 0 || saved_errno != EIO ||
	    observed_directory_fsync_calls != 2U ||
	    fstatat(root_fd, "ensure-sync-directory", &status, AT_SYMLINK_NOFOLLOW) != 0 ||
	    !S_ISDIR(status.st_mode) ||
	    storage_file_ops_ensure_dir(root_fd, "ensure-sync-directory", 0700) != 0)
		return -1;
	return 0;
}

static int
storage_file_ops_stage_directory_fsync_test(int root_fd)
{
	if (storage_file_ops_stage_directory_fsync_case(
		    root_fd, "dirsync-link-retry", 0,
		    STORAGE_FILE_OPS_IO_RETRY_LIMIT, 1) != 0 ||
	    storage_file_ops_stage_directory_fsync_case(
		    root_fd, "dirsync-rename-retry", 1,
		    STORAGE_FILE_OPS_IO_RETRY_LIMIT, 1) != 0 ||
	    storage_file_ops_stage_directory_fsync_case(
		    root_fd, "dirsync-link-exhausted", 0,
		    STORAGE_FILE_OPS_IO_RETRY_LIMIT + 1U, 0) != 0 ||
	    storage_file_ops_stage_directory_fsync_case(
		    root_fd, "dirsync-rename-exhausted", 1,
		    STORAGE_FILE_OPS_IO_RETRY_LIMIT + 1U, 0) != 0)
		return -1;
	return 0;
}

static int
storage_file_ops_stage_directory_fsync_error_case(int root_fd,
						 const char *name,
						 int publish,
						 int injected_error,
						 int expect_success)
{
	static const char payload[] = "directory-sync-error-content";
	char temporary[STORAGE_FILE_OPS_TEMP_NAME_MAX];
	struct stat status;
	int result;
	int saved_errno;

	if ((publish && write_text_at(root_fd, name, "previous-content") != 0) ||
	    feed_stdin(payload) != 0 ||
	    snprintf(temporary, sizeof(temporary), ".storage-file-%ld-0.tmp",
		     (long)getpid()) >= (int)sizeof(temporary))
		return -1;

	injected_directory_fsync_error = injected_error;
	observed_directory_fsync_error = 0;
	errno = 0;
	result = storage_file_ops_stage(root_fd, name, 0600, publish);
	saved_errno = errno;
	injected_directory_fsync_error = 0;
	if (observed_directory_fsync_error != 1)
		return -1;
	if (expect_success) {
		if (result != 0)
			return -1;
	} else if (result == 0 || saved_errno != injected_error) {
		return -1;
	}

	/* Publication is visible even when a real directory I/O error is reported. */
	if (!file_equals_at(root_fd, name, payload))
		return -1;
	errno = 0;
	if (fstatat(root_fd, temporary, &status, AT_SYMLINK_NOFOLLOW) == 0 ||
	    errno != ENOENT)
		return -1;
	return 0;
}

static int
storage_file_ops_stage_directory_fsync_error_test(int root_fd)
{
	if (storage_file_ops_stage_directory_fsync_error_case(
		    root_fd, "dirsync-link-einval", 0, EINVAL, 1) != 0 ||
	    storage_file_ops_stage_directory_fsync_error_case(
		    root_fd, "dirsync-rename-enosys", 1, ENOSYS, 1) != 0 ||
	    storage_file_ops_stage_directory_fsync_error_case(
		    root_fd, "dirsync-link-eopnotsupp", 0, EOPNOTSUPP, 1) != 0 ||
	    storage_file_ops_stage_directory_fsync_error_case(
		    root_fd, "dirsync-rename-eio", 1, EIO, 0) != 0)
		return -1;
	return 0;
}


static int
storage_file_ops_path_api_test(int root_fd, const char *root_path,
			       const char *temporary)
{
	char target[PATH_MAX];
	char parent_link[PATH_MAX];
	char parent_link_target[PATH_MAX];
	char symlink_target[PATH_MAX];
	char hardlink_target[PATH_MAX];
	struct stat status;
	int result;
	int saved_errno;

	if (snprintf(target, sizeof(target), "%s/path-api-file", root_path) >=
	    (int)sizeof(target) ||
	    snprintf(parent_link, sizeof(parent_link), "%s/root-link", temporary) >=
	    (int)sizeof(parent_link) ||
	    snprintf(parent_link_target, sizeof(parent_link_target), "%s/escaped",
		     parent_link) >= (int)sizeof(parent_link_target) ||
	    snprintf(symlink_target, sizeof(symlink_target), "%s/path-api-symlink",
		     root_path) >= (int)sizeof(symlink_target) ||
	    snprintf(hardlink_target, sizeof(hardlink_target), "%s/path-api-hardlink",
		     root_path) >= (int)sizeof(hardlink_target))
		return -1;

	if (feed_stdin("path-api-created") != 0 ||
	    storage_file_ops_stage_path(target, 0600, 0) != 0 ||
	    !file_equals_at(root_fd, "path-api-file", "path-api-created"))
		return -1;
	if (fstatat(root_fd, "path-api-file", &status, AT_SYMLINK_NOFOLLOW) != 0 ||
	    !S_ISREG(status.st_mode) || status.st_nlink != 1 ||
	    (status.st_mode & 0777) != 0600)
		return -1;

	/* Create is no-replace; publish replaces the single-link regular leaf. */
	errno = 0;
	if (storage_file_ops_stage_path(target, 0600, 0) == 0 ||
	    errno != EEXIST ||
	    !file_equals_at(root_fd, "path-api-file", "path-api-created"))
		return -1;
	injected_directory_fsync_eintr = STORAGE_FILE_OPS_IO_RETRY_LIMIT;
	observed_directory_fsync_eintr = 0;
	if (feed_stdin("path-api-published") != 0 ||
	    storage_file_ops_stage_path(target, 0600, 1) != 0 ||
	    injected_directory_fsync_eintr != 0 ||
	    observed_directory_fsync_eintr != STORAGE_FILE_OPS_IO_RETRY_LIMIT ||
	    !file_equals_at(root_fd, "path-api-file", "path-api-published"))
		return -1;

	/* Parent components are pinned with O_NOFOLLOW, not resolved via symlinks. */
	if (symlink(root_path, parent_link) != 0)
		return -1;
	if (storage_file_ops_stage_path(parent_link_target, 0600, 0) == 0 ||
	    fstatat(root_fd, "escaped", &status, AT_SYMLINK_NOFOLLOW) == 0 ||
	    errno != ENOENT)
		return -1;

	/* Neither publication nor delete may follow or consume unsafe leaves. */
	if (symlink(outside_path, symlink_target) != 0)
		return -1;
	errno = 0;
	if (storage_file_ops_stage_path(symlink_target, 0600, 1) == 0 ||
	    errno == 0 || !file_equals_at(AT_FDCWD, outside_path, "outside") ||
	    fstatat(root_fd, "path-api-symlink", &status, AT_SYMLINK_NOFOLLOW) != 0 ||
	    !S_ISLNK(status.st_mode))
		return -1;
	errno = 0;
	if (storage_file_ops_delete_path(symlink_target) == 0 ||
	    errno == 0 ||
	    fstatat(root_fd, "path-api-symlink", &status, AT_SYMLINK_NOFOLLOW) != 0 ||
	    !S_ISLNK(status.st_mode))
		return -1;

	if (link(outside_path, hardlink_target) != 0)
		return -1;
	errno = 0;
	if (storage_file_ops_stage_path(hardlink_target, 0600, 1) == 0 ||
	    errno == 0 ||
	    storage_file_ops_delete_path(hardlink_target) == 0 ||
	    errno == 0 ||
	    !file_equals_at(AT_FDCWD, outside_path, "outside") ||
	    fstatat(root_fd, "path-api-hardlink", &status, AT_SYMLINK_NOFOLLOW) != 0 ||
	    status.st_nlink != 2)
		return -1;

	/* A failed directory fsync is reported after unlink; retry is idempotent. */
	if (write_text_at(root_fd, "path-api-delete", "delete-me") != 0)
		return -1;
	injected_directory_fsync_error = EIO;
	observed_directory_fsync_error = 0;
	observed_directory_fsync_calls = 0;
	errno = 0;
	result = storage_file_ops_delete_path(
		/* Resolve a direct-child path through the same pinned parent walker. */
		({ static char delete_path[PATH_MAX]; snprintf(delete_path, sizeof(delete_path),
		   "%s/path-api-delete", root_path) >= (int)sizeof(delete_path) ? "" : delete_path; }));
	saved_errno = errno;
	injected_directory_fsync_error = 0;
	if (result == 0 || saved_errno != EIO ||
	    observed_directory_fsync_error != 1 ||
	    fstatat(root_fd, "path-api-delete", &status, AT_SYMLINK_NOFOLLOW) == 0 ||
	    errno != ENOENT)
		return -1;
	{
		char delete_path[PATH_MAX];
		if (snprintf(delete_path, sizeof(delete_path), "%s/path-api-delete",
			     root_path) >= (int)sizeof(delete_path) ||
		    storage_file_ops_delete_path(delete_path) != 0)
			return -1;
	}
	if (unlinkat(root_fd, "path-api-file", 0) != 0 ||
	    unlinkat(root_fd, "path-api-symlink", 0) != 0 ||
	    unlinkat(root_fd, "path-api-hardlink", 0) != 0 ||
	    unlink(parent_link) != 0)
		return -1;
	return 0;
}

static int
storage_file_ops_exec_leaf_restore_case(int root_fd, int fd3_was_open)
{
	pid_t child = fork();
	int child_status;

	if (child < 0)
		return -1;
	if (child == 0) {
		int parent_copy = fcntl(root_fd, F_DUPFD_CLOEXEC, 10);
		int verify_fd = -1;
		int original_flags = -1;
		int result;
		int saved_errno;
		struct stat expected;
		struct stat actual;
		char *command[] = {
			"/storage-file-ops-no-such-executable",
			NULL
		};

		if (parent_copy < 0)
			_exit(81);
		/* The test passes a separate pinned parent, allowing fd 3 to model
		 * either an unrelated inherited descriptor or an originally closed slot. */
		if (close(3) != 0 && errno != EBADF)
			_exit(82);
		if (fd3_was_open) {
			int original_fd = open("/dev/null", O_RDONLY | O_CLOEXEC);
			if (original_fd < 0)
				_exit(83);
			verify_fd = fcntl(original_fd, F_DUPFD_CLOEXEC, 64);
			if (verify_fd < 0 || dup2(original_fd, 3) < 0) {
				(void)close(original_fd);
				_exit(84);
			}
			if (original_fd != 3)
				(void)close(original_fd);
			original_flags = fcntl(3, F_GETFD);
			if (original_flags < 0 ||
			    fcntl(3, F_SETFD, original_flags | FD_CLOEXEC) != 0 ||
			    fstat(verify_fd, &expected) != 0)
				_exit(85);
			original_flags = fcntl(3, F_GETFD);
			if (original_flags < 0)
				_exit(86);
		}
		inject_execvp_reuse_closed_fd = 1;
		execvp_reused_fd = -1;
		result = storage_file_ops_exec_leaf(
			parent_copy, "single-log-exec-fail", 0, command);
		inject_execvp_reuse_closed_fd = 0;
		saved_errno = errno;
		if (result != -1 || saved_errno != ENOENT)
			_exit(87);
		if (fd3_was_open) {
			if (fstat(3, &actual) != 0 ||
			    actual.st_dev != expected.st_dev ||
			    actual.st_ino != expected.st_ino ||
			    fcntl(3, F_GETFD) != original_flags)
				_exit(88);
			(void)close(verify_fd);
		} else {
			errno = 0;
			if (fcntl(3, F_GETFD) >= 0 || errno != EBADF)
				_exit(89);
		}
		if (execvp_reused_fd < 0 ||
		    fcntl(execvp_reused_fd, F_GETFD) < 0)
			_exit(90);
		if (close(execvp_reused_fd) != 0 || close(parent_copy) != 0)
			_exit(91);
		_exit(0);
	}
	if (waitpid(child, &child_status, 0) != child ||
	    !WIFEXITED(child_status) || WEXITSTATUS(child_status) != 0)
		return -1;
	return 0;
}

static int
storage_file_ops_exec_leaf_restore_test(int root_fd)
{
	if (storage_file_ops_exec_leaf_restore_case(root_fd, 1) != 0 ||
	    storage_file_ops_exec_leaf_restore_case(root_fd, 0) != 0)
		return -1;
	return 0;
}

static int
storage_file_ops_exec_slots_restore_case(int root_fd, int has_log)
{
	pid_t child = fork();
	int child_status;

	if (child < 0)
		return -1;
	if (child == 0) {
		static const char *const originals[3] = {
			"input", "tls-cert", "tls-key"
		};
		int parent_copy = fcntl(root_fd, F_DUPFD_CLOEXEC, 10);
		int verify_fd[3] = { -1, -1, -1 };
		int original_flags[3] = {
			FD_CLOEXEC, 0, FD_CLOEXEC
		};
		struct stat expected[3];
		char *command[] = {
			"/storage-file-ops-no-such-executable",
			NULL
		};
		int result;
		int saved_errno;
		int index;

		if (parent_copy < 0)
			_exit(92);
		for (index = 3; index <= 5; ++index) {
			if (close(index) != 0 && errno != EBADF)
				_exit(93);
		}
		for (index = 0; index < 3; ++index) {
			int original_fd = openat(parent_copy, originals[index],
						O_RDONLY | O_CLOEXEC);
			int target_fd = index + 3;
			if (original_fd < 0)
				_exit(94);
			verify_fd[index] = fcntl(
				original_fd, F_DUPFD_CLOEXEC, 64 + index * 4);
			if (verify_fd[index] < 0 ||
			    dup2(original_fd, target_fd) < 0) {
				(void)close(original_fd);
				_exit(95);
			}
			if (original_fd != target_fd)
				(void)close(original_fd);
			if (fcntl(target_fd, F_SETFD, original_flags[index]) != 0 ||
			    fstat(verify_fd[index], &expected[index]) != 0)
				_exit(96);
		}
		inject_execvp_reuse_closed_fd = 1;
		execvp_reused_fd = -1;
		result = storage_file_ops_exec(
			parent_copy, "input", "exec-slot-session-fail",
			has_log ? "exec-slot-log-fail" : "-", 0, 0, command);
		inject_execvp_reuse_closed_fd = 0;
		saved_errno = errno;
		if (result != -1 || saved_errno != ENOENT)
			_exit(97);
		for (index = 0; index < 3; ++index) {
			struct stat actual;
			if (fstat(index + 3, &actual) != 0 ||
			    actual.st_dev != expected[index].st_dev ||
			    actual.st_ino != expected[index].st_ino ||
			    fcntl(index + 3, F_GETFD) != original_flags[index])
				_exit(98);
			(void)close(verify_fd[index]);
		}
		if (execvp_reused_fd < 0 ||
		    fcntl(execvp_reused_fd, F_GETFD) < 0 ||
		    close(execvp_reused_fd) != 0 ||
		    close(parent_copy) != 0)
			_exit(99);
		_exit(0);
	}
	if (waitpid(child, &child_status, 0) != child ||
	    !WIFEXITED(child_status) || WEXITSTATUS(child_status) != 0)
		return -1;
	return 0;
}

static int
storage_file_ops_exec_slots_restore_test(int root_fd)
{
	if (storage_file_ops_exec_slots_restore_case(root_fd, 1) != 0 ||
	    storage_file_ops_exec_slots_restore_case(root_fd, 0) != 0)
		return -1;
	return 0;
}

static int
storage_file_ops_tls_flags_restore_case(int root_fd, int fail_before_exec)
{
	pid_t child = fork();
	int child_status;

	if (child < 0)
		return -1;
	if (child == 0) {
		int cert_fd = -1;
		int key_fd = -1;
		int cert_stable_fd = -1;
		int key_stable_fd = -1;
		int cert_flags;
		int key_flags;
		int saved_errno;
		int result;
		char *command[] = {
			"/storage-file-ops-no-such-executable",
			NULL
		};

		cert_fd = openat(root_fd, "tls-cert", O_RDONLY | O_CLOEXEC);
		key_fd = openat(root_fd, "tls-key", O_RDONLY | O_CLOEXEC);
		if (cert_fd < 0 || key_fd < 0)
			_exit(71);
		cert_stable_fd = fcntl(cert_fd, F_DUPFD_CLOEXEC, 32);
		key_stable_fd = fcntl(key_fd, F_DUPFD_CLOEXEC, 32);
		close(cert_fd);
		close(key_fd);
		if (cert_stable_fd < 0 || key_stable_fd < 0)
			_exit(72);
		if (dup2(cert_stable_fd, 5) < 0 ||
		    dup2(key_stable_fd, 6) < 0) {
			close(cert_stable_fd);
			close(key_stable_fd);
			_exit(73);
		}
		close(cert_stable_fd);
		close(key_stable_fd);

		cert_flags = fcntl(5, F_GETFD);
		key_flags = fcntl(6, F_GETFD);
		if (cert_flags < 0 || key_flags < 0 ||
		    fcntl(5, F_SETFD, cert_flags | FD_CLOEXEC) != 0 ||
		    fcntl(6, F_SETFD, key_flags | FD_CLOEXEC) != 0)
			_exit(74);
		cert_flags = fcntl(5, F_GETFD);
		key_flags = fcntl(6, F_GETFD);
		if (cert_flags < 0 || key_flags < 0 ||
		    (cert_flags & FD_CLOEXEC) == 0 ||
		    (key_flags & FD_CLOEXEC) == 0)
			_exit(75);

		execvp_reused_fd = -1;
		inject_execvp_reuse_closed_fd = !fail_before_exec;
		if (fail_before_exec) {
			result = storage_file_ops_exec(
				root_fd, "missing-tls-config", "session-tls-fail",
				"-", 0, 1, command);
		} else {
			result = storage_file_ops_exec(
				root_fd, "input", "session-tls-exec-fail", "-",
				0, 1, command);
		}
		inject_execvp_reuse_closed_fd = 0;
		saved_errno = errno;
		if (result != -1 || saved_errno != ENOENT)
			_exit(76);
		if (fcntl(5, F_GETFD) != cert_flags ||
		    fcntl(6, F_GETFD) != key_flags)
			_exit(77);
		if (!fail_before_exec) {
			if (execvp_reused_fd < 0 ||
			    fcntl(execvp_reused_fd, F_GETFD) < 0)
				_exit(78);
			if (close(execvp_reused_fd) != 0)
				_exit(79);
		}
		_exit(0);
	}
	if (waitpid(child, &child_status, 0) != child ||
	    !WIFEXITED(child_status) || WEXITSTATUS(child_status) != 0)
		return -1;
	return 0;
}

static int
storage_file_ops_tls_flags_restore_test(int root_fd)
{
	if (storage_file_ops_tls_flags_restore_case(root_fd, 1) != 0 ||
	    storage_file_ops_tls_flags_restore_case(root_fd, 0) != 0)
		return -1;
	return 0;
}

int main(void)
{
	char temporary[] = "/tmp/storage-file-ops.XXXXXX";
	char root[PATH_MAX], outside[PATH_MAX];
	struct stat status;
	int root_fd = -1, saved_stdin = -1, result = 1;
	pid_t child;
	int child_status;

	if (!mkdtemp(temporary))
		return 1;
	if (snprintf(root, sizeof(root), "%s/root", temporary) >= (int)sizeof(root) ||
	    snprintf(outside, sizeof(outside), "%s/outside", temporary) >= (int)sizeof(outside))
		goto out;
	if (mkdir(root, 0700) != 0 ||
	    write_text_at(AT_FDCWD, outside, "outside") != 0)
		goto out;
	root_fd = open(root, O_RDONLY | O_DIRECTORY);
	if (root_fd < 0 || write_text_at(root_fd, "input", "original\n") != 0)
		goto out;
	if (snprintf(outside_path, sizeof(outside_path), "%s", outside) >= (int)sizeof(outside_path))
		goto out;
	saved_stdin = dup(STDIN_FILENO);
	if (saved_stdin < 0 ||
	    storage_file_ops_path_api_test(root_fd, root, temporary) != 0 ||
	    storage_file_ops_copy_fd_eintr_test(root_fd) != 0 ||
	    storage_file_ops_read_partial_write_test(root_fd) != 0 ||
	    storage_file_ops_ensure_fsync_test(root_fd) != 0 ||
	    storage_file_ops_ensure_dir_fsync_test(root_fd) != 0 ||
	    storage_file_ops_stage_cleanup_eintr_test(root_fd) != 0 ||
	    storage_file_ops_stage_publish_unlink_eintr_test(root_fd) != 0 ||
	    storage_file_ops_stage_publish_unlink_error_test(root_fd) != 0 ||
	    storage_file_ops_stage_exists_cleanup_error_test(root_fd) != 0 ||
	    storage_file_ops_stage_directory_fsync_test(root_fd) != 0 ||
	    storage_file_ops_stage_directory_fsync_error_test(root_fd) != 0)
		goto out;

	if (storage_file_ops_exists(root_fd, "missing") != 1 ||
	    storage_file_ops_read(root_fd, "input", STDOUT_FILENO, 0, 0) != 0)
		goto out;
	if (symlinkat(outside, root_fd, "link") != 0)
		goto out;
	errno = 0;
	if (storage_file_ops_read(root_fd, "link", STDOUT_FILENO, 0, 0) == 0 ||
	    errno != ELOOP || !file_equals_at(AT_FDCWD, outside, "outside"))
		goto out;
	errno = 0;
	if (storage_file_ops_ensure(root_fd, "link", 0600) == 0 || errno != ELOOP)
		goto out;

	if (linkat(AT_FDCWD, outside, root_fd, "hardlink", 0) != 0)
		goto out;
	errno = 0;
	if (storage_file_ops_read(root_fd, "hardlink", STDOUT_FILENO, 0, 0) == 0 ||
	    errno != EMLINK)
		goto out;

	if (storage_file_ops_ensure(root_fd, "incomplete.lst", 0666) != 0 ||
	    storage_file_ops_exists(root_fd, "incomplete.lst") != 0)
		goto out;
	{
		struct stat parent_status;
		if (storage_file_ops_ensure_dir(root_fd, "resume", 0700) != 0 ||
		    fstatat(root_fd, "resume", &status, AT_SYMLINK_NOFOLLOW) != 0 ||
		    fstat(root_fd, &parent_status) != 0 ||
		    !S_ISDIR(status.st_mode) || (status.st_mode & 07777) != 0700 ||
		    status.st_dev != parent_status.st_dev)
			goto out;
	}
	{
		int directory_fd = openat(root_fd, "resume", O_RDONLY | O_DIRECTORY);
		if (directory_fd < 0 || fchmod(directory_fd, 0777) != 0 ||
		    close(directory_fd) != 0 ||
		    storage_file_ops_ensure_dir(root_fd, "resume", 0700) != 0 ||
		    fstatat(root_fd, "resume", &status, AT_SYMLINK_NOFOLLOW) != 0 ||
		    (status.st_mode & 07777) != 0700)
			goto out;
	}
	if (symlinkat(".", root_fd, "resume-link") != 0)
		goto out;
	errno = 0;
	if (storage_file_ops_ensure_dir(root_fd, "resume-link", 0700) == 0 ||
	    fstatat(root_fd, "resume-link", &status, AT_SYMLINK_NOFOLLOW) != 0 ||
	    !S_ISLNK(status.st_mode))
		goto out;
	if (storage_file_ops_ensure_dir(root_fd, "input", 0700) == 0 ||
	    storage_file_ops_ensure_dir(root_fd, "../escape", 0700) == 0 ||
	    storage_file_ops_ensure_dir(root_fd, "unsafe-mode", 0755) == 0 ||
	    fstatat(root_fd, "unsafe-mode", &status, AT_SYMLINK_NOFOLLOW) == 0)
		goto out;

	if (feed_stdin("token\n") != 0 ||
	    storage_file_ops_stage(root_fd, "rpc-secret", 0600, 0) != 0 ||
	    !file_equals_at(root_fd, "rpc-secret", "token\n"))
		goto out;
	if (fstatat(root_fd, "rpc-secret", &status, AT_SYMLINK_NOFOLLOW) != 0 ||
	    (status.st_mode & 0777) != 0600)
		goto out;
	if (feed_stdin("replace\n") != 0) {
		goto out;
	}
	errno = 0;
	if (storage_file_ops_stage(root_fd, "rpc-secret", 0600, 0) == 0 ||
	    errno != EEXIST || !file_equals_at(root_fd, "rpc-secret", "token\n"))
		goto out;

	if (feed_stdin("new-config\n") != 0 ||
	    storage_file_ops_stage(root_fd, "input", 0600, 1) != 0 ||
	    !file_equals_at(root_fd, "input", "new-config\n"))
		goto out;

	if (write_text_at(root_fd, "publish-race", "old") != 0)
		goto out;
	replace_before_publish = 1;
	if (feed_stdin("safe-replace") != 0 ||
	    storage_file_ops_stage(root_fd, "publish-race", 0600, 1) != 0 ||
	    replace_before_publish ||
	    !file_equals_at(AT_FDCWD, outside, "outside") ||
	    !file_equals_at(root_fd, "publish-race", "safe-replace"))
		goto out;

	if (write_text_at(root_fd, "open-race", "regular") != 0)
		goto out;
	replace_before_open = 1;
	errno = 0;
	if (storage_file_ops_read(root_fd, "open-race", STDOUT_FILENO, 0, 0) == 0 ||
	    replace_before_open || errno != ELOOP ||
	    !file_equals_at(AT_FDCWD, outside, "outside"))
		goto out;

	/* The daemon must inherit pinned config/session/log file objects.
	 * Root-mode launches must keep the caller's ownership unchanged. */
	child = fork();
	if (child < 0)
		goto out;
	if (child == 0) {
		char *command[] = {
			"sh", "-c",
			"IFS= read -r config <&3 || exit 21; "
			"[ \"$config\" = \"new-config\" ] || exit 22; "
			"printf session-write >&4 || exit 23; "
			"printf log-write >&5 || exit 24",
			NULL
		};
		(void)storage_file_ops_exec(root_fd, "input", "session", "log",
					    0, 0, command);
		_exit(127);
	}
	if (waitpid(child, &child_status, 0) != child ||
	    !WIFEXITED(child_status) || WEXITSTATUS(child_status) != 0 ||
	    !file_equals_at(root_fd, "session", "session-write") ||
	    !file_equals_at(root_fd, "log", "log-write") ||
	    fstatat(root_fd, "session", &status, AT_SYMLINK_NOFOLLOW) != 0 ||
	    status.st_uid != geteuid() || status.st_gid != getegid() ||
	    (status.st_mode & 0777) != 0600 ||
	    fstatat(root_fd, "log", &status, AT_SYMLINK_NOFOLLOW) != 0 ||
	    status.st_uid != geteuid() || status.st_gid != getegid() ||
	    (status.st_mode & 0777) != 0600)
		goto out;

	/* Aria2 also inherits pinned config/download directory descriptors in
	 * slots 7 and 9. Its SessionSerializer creates <name>__temp and renames
	 * it, so preserving fd 7 must support both child creation and rename. */
	child = fork();
	if (child < 0)
		goto out;
	if (child == 0) {
		char *command[] = {
			"sh", "-c",
			"[ -d /proc/self/fd/7 ] || exit 51; "
			"[ -d /proc/self/fd/9 ] || exit 52; "
			"printf saved-session >/proc/self/fd/7/session-save__temp || exit 53; "
			"mv /proc/self/fd/7/session-save__temp /proc/self/fd/7/session-save || exit 54; "
			"printf download-data >/proc/self/fd/9/download-file || exit 55",
			NULL
		};
		if (dup2(root_fd, 7) < 0 || dup2(root_fd, 9) < 0)
			_exit(127);
		(void)storage_file_ops_exec(root_fd, "input", "session-dir-fd",
					    "log-dir-fd", 0, 0, command);
		_exit(127);
	}
	if (waitpid(child, &child_status, 0) != child ||
	    !WIFEXITED(child_status) || WEXITSTATUS(child_status) != 0 ||
	    !file_equals_at(root_fd, "session-save", "saved-session") ||
	    !file_equals_at(root_fd, "download-file", "download-data"))
		goto out;

	/* A custom log path is handled by aria2 itself; the helper must not
	 * reserve or leak descriptor 5 when the caller passes the "-" sentinel. */
	child = fork();
	if (child < 0)
		goto out;
	if (child == 0) {
		char *command[] = {
			"sh", "-c",
			"IFS= read -r config <&3 || exit 31; "
			"[ \"$config\" = \"new-config\" ] || exit 32; "
			"printf session-no-log >&4 || exit 33; "
			"[ ! -e /proc/self/fd/5 ] || exit 34",
			NULL
		};
		(void)storage_file_ops_exec(root_fd, "input", "session-no-log", "-",
					    0, 0, command);
		_exit(127);
	}
	if (waitpid(child, &child_status, 0) != child ||
	    !WIFEXITED(child_status) || WEXITSTATUS(child_status) != 0 ||
	    !file_equals_at(root_fd, "session-no-log", "session-no-log") ||
	    fstatat(root_fd, "session-no-log", &status, AT_SYMLINK_NOFOLLOW) != 0 ||
	    status.st_uid != geteuid() || status.st_gid != getegid())
		goto out;

	/* HTTPS Aria2 reserves fd 5/6 for root-opened TLS files. The
	 * helper must preserve them and clear close-on-exec while installing
	 * config/session on fd 3/4. */
	if (write_text_at(root_fd, "tls-cert", "certificate-content\n") != 0 ||
	    write_text_at(root_fd, "tls-key", "private-key-content\n") != 0 ||
	    storage_file_ops_tls_flags_restore_test(root_fd) != 0)
		goto out;
	child = fork();
	if (child < 0)
		goto out;
	if (child == 0) {
		int cert_fd = openat(root_fd, "tls-cert", O_RDONLY | O_CLOEXEC);
		int key_fd = openat(root_fd, "tls-key", O_RDONLY | O_CLOEXEC);
		int cert_stable_fd = cert_fd >= 0 ?
			fcntl(cert_fd, F_DUPFD_CLOEXEC, 32) : -1;
		int key_stable_fd = key_fd >= 0 ?
			fcntl(key_fd, F_DUPFD_CLOEXEC, 32) : -1;
		char *command[] = {
			"sh", "-c",
			"IFS= read -r cert <&5 || exit 41; "
			"[ \"$cert\" = certificate-content ] || exit 42; "
			"IFS= read -r key <&6 || exit 43; "
			"[ \"$key\" = private-key-content ] || exit 44; "
			"IFS= read -r config <&3 || exit 45; "
			"[ \"$config\" = new-config ] || exit 46; "
			"printf tls-session-write >&4",
			NULL
		};
		if (cert_fd < 0 || key_fd < 0 ||
		    cert_stable_fd < 0 || key_stable_fd < 0)
			_exit(127);
		close(cert_fd);
		close(key_fd);
		if (dup2(cert_stable_fd, 5) < 0 || dup2(key_stable_fd, 6) < 0 ||
		    fcntl(5, F_SETFD, FD_CLOEXEC) != 0 ||
		    fcntl(6, F_SETFD, FD_CLOEXEC) != 0)
			_exit(127);
		close(cert_stable_fd);
		close(key_stable_fd);
		(void)storage_file_ops_exec(root_fd, "input", "session-tls", "-",
					    0, 1, command);
		_exit(127);
	}
	if (waitpid(child, &child_status, 0) != child ||
	    !WIFEXITED(child_status) || WEXITSTATUS(child_status) != 0 ||
	    !file_equals_at(root_fd, "session-tls", "tls-session-write"))
		goto out;

	/* The Transmission daemon log is outside its config directory.
	 * Pin the leaf itself and verify that the helper rejects link aliases. */
	child = fork();
	if (child < 0)
		goto out;
	if (child == 0) {
		char *command[] = { "sh", "-c", "printf leaf-log-write >&3", NULL };
		(void)storage_file_ops_exec_leaf(root_fd, "single-log", 0, command);
		_exit(127);
	}
	if (waitpid(child, &child_status, 0) != child ||
	    !WIFEXITED(child_status) || WEXITSTATUS(child_status) != 0 ||
	    !file_equals_at(root_fd, "single-log", "leaf-log-write") ||
	    fstatat(root_fd, "single-log", &status, AT_SYMLINK_NOFOLLOW) != 0 ||
	    status.st_uid != geteuid() || status.st_gid != getegid() ||
	    (status.st_mode & 0777) != 0600)
		goto out;

	if (storage_file_ops_exec_leaf_restore_test(root_fd) != 0 ||
	    storage_file_ops_exec_slots_restore_test(root_fd) != 0)
		goto out;

	if (symlinkat(outside, root_fd, "single-log-link") != 0)
		goto out;
	child = fork();
	if (child < 0)
		goto out;
	if (child == 0) {
		char *command[] = {
			"sh", "-c", "printf escaped-log-write >&3", NULL
		};
		if (storage_file_ops_exec_leaf(root_fd, "single-log-link", 0,
					       command) < 0 && errno == ELOOP)
			_exit(0);
		_exit(127);
	}
	if (waitpid(child, &child_status, 0) != child ||
	    !WIFEXITED(child_status) || WEXITSTATUS(child_status) != 0 ||
	    !file_equals_at(AT_FDCWD, outside, "outside"))
		goto out;

	if (linkat(AT_FDCWD, outside, root_fd, "single-log-hardlink", 0) != 0)
		goto out;
	child = fork();
	if (child < 0)
		goto out;
	if (child == 0) {
		char *command[] = { "sh", "-c", "exit 42", NULL };
		if (storage_file_ops_exec_leaf(root_fd, "single-log-hardlink", 0,
					       command) < 0 && errno == EMLINK)
			_exit(0);
		_exit(127);
	}
	if (waitpid(child, &child_status, 0) != child ||
	    !WIFEXITED(child_status) || WEXITSTATUS(child_status) != 0 ||
	    !file_equals_at(AT_FDCWD, outside, "outside"))
		goto out;

	/* Test the owner policy used by the ordinary unprivileged service. */
	if (geteuid() == 0) {
		struct passwd *account = getpwnam("nobody");
		if (!account)
			goto out;
		child = fork();
		if (child < 0)
			goto out;
		if (child == 0) {
			char *command[] = { "sh", "-c", "printf nobody-log-write >&3", NULL };
			(void)storage_file_ops_exec_leaf(root_fd, "single-log-nobody", 1, command);
			_exit(127);
		}
		if (waitpid(child, &child_status, 0) != child ||
		    !WIFEXITED(child_status) || WEXITSTATUS(child_status) != 0 ||
		    fstatat(root_fd, "single-log-nobody", &status, AT_SYMLINK_NOFOLLOW) != 0 ||
		    status.st_uid != account->pw_uid || status.st_gid != account->pw_gid ||
		    (status.st_mode & 0777) != 0600)
			goto out;
	}

	/* Exercise the explicit unprivileged-service ownership path where the
	 * test host has root and a resolvable nobody account. */
	if (geteuid() == 0) {
		struct passwd *account = getpwnam("nobody");
		if (!account)
			goto out;
		child = fork();
		if (child < 0)
			goto out;
		if (child == 0) {
			char *command[] = {
				"sh", "-c", "printf nobody-session >&4; printf nobody-log >&5",
				NULL
			};
			(void)storage_file_ops_exec(root_fd, "input", "session-nobody",
						    "log-nobody", 1, 0, command);
			_exit(127);
		}
		if (waitpid(child, &child_status, 0) != child ||
		    !WIFEXITED(child_status) || WEXITSTATUS(child_status) != 0 ||
		    fstatat(root_fd, "session-nobody", &status, AT_SYMLINK_NOFOLLOW) != 0 ||
		    status.st_uid != account->pw_uid || status.st_gid != account->pw_gid ||
		    fstatat(root_fd, "log-nobody", &status, AT_SYMLINK_NOFOLLOW) != 0 ||
		    status.st_uid != account->pw_uid || status.st_gid != account->pw_gid)
			goto out;
	}

	puts("storage file leaf no-follow and atomic publication regression: PASS");
	result = 0;
out:
	if (saved_stdin >= 0)
		(void)dup2(saved_stdin, STDIN_FILENO);
	if (saved_stdin >= 0)
		close(saved_stdin);
	if (root_fd >= 0)
		close(root_fd);
	(void)remove_test_tree(temporary);
	return result;
}
