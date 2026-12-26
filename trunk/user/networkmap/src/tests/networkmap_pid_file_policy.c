#define _GNU_SOURCE 1
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

static const int *test_write_script;
static size_t test_write_script_length;
static size_t test_write_script_position;

static ssize_t
test_pid_file_write(int fd, const void *buffer, size_t length)
{
	if (test_write_script && test_write_script_position < test_write_script_length) {
		int action = test_write_script[test_write_script_position++];

		if (action < 0) {
			errno = EINTR;
			return -1;
		}
		if (action > 0) {
			size_t amount = (size_t)action;
			if (amount > length)
				amount = length;
			return write(fd, buffer, amount);
		}
	}
	return write(fd, buffer, length);
}

struct test_flock_script {
	unsigned int interruptions_remaining;
	unsigned int calls;
	int final_error;
	int enabled;
};
static struct test_flock_script test_lock_script;

static int
test_pid_file_flock(int fd, int operation)
{
	if (operation == LOCK_EX && test_lock_script.enabled) {
		++test_lock_script.calls;
		if (test_lock_script.interruptions_remaining > 0) {
			--test_lock_script.interruptions_remaining;
			errno = EINTR;
			return -1;
		}
		if (test_lock_script.final_error != 0) {
			errno = test_lock_script.final_error;
			return -1;
		}
	}
	return flock(fd, operation);
}

#define NETWORKMAP_PID_FILE_WRITE test_pid_file_write
#define NETWORKMAP_PID_FILE_FLOCK test_pid_file_flock
#include "networkmap_pid_file_policy.h"

static void
write_file(const char *path, const char *content)
{
	int fd = open(path, O_CREAT | O_WRONLY | O_TRUNC, 0600);
	size_t length = strlen(content), written = 0;

	assert(fd >= 0);
	while (written < length) {
		ssize_t count = write(fd, content + written, length - written);
		assert(count > 0);
		written += (size_t)count;
	}
	assert(close(fd) == 0);
}

static void
assert_directory_empty(const char *path)
{
	DIR *directory = opendir(path);
	struct dirent *entry;
	unsigned int unexpected_entries = 0;

	assert(directory != NULL);
	while ((entry = readdir(directory)) != NULL) {
		if (strcmp(entry->d_name, ".") != 0 &&
		    strcmp(entry->d_name, "..") != 0)
			++unexpected_entries;
	}
	assert(closedir(directory) == 0);
	assert(unexpected_entries == 0);
}

static void
assert_file_contents(const char *path, const char *expected)
{
	char content[64];
	int fd = open(path, O_RDONLY);
	ssize_t count;

	assert(fd >= 0);
	count = read(fd, content, sizeof(content) - 1);
	assert(count >= 0);
	content[count] = '\0';
	assert(close(fd) == 0);
	assert(strcmp(content, expected) == 0);
}

int
main(void)
{
	char directory[] = "/tmp/networkmap-pid-policy.XXXXXX";
	char *dir;
	char path[PATH_MAX], target[PATH_MAX], lock_path[PATH_MAX];
	char blocked_path[PATH_MAX], blocked_lock[PATH_MAX], replacement[PATH_MAX];
	char interrupted_path[PATH_MAX], interrupted_lock[PATH_MAX];
	char progress_path[PATH_MAX], progress_lock[PATH_MAX];
	char lock_retry_path[PATH_MAX], lock_retry_lock[PATH_MAX];
	char lock_interrupted_path[PATH_MAX], lock_interrupted_file[PATH_MAX];
	char lock_error_path[PATH_MAX], lock_error_file[PATH_MAX];
	struct networkmap_pid_file_identity old_identity, new_identity, failed_identity;
	struct stat st;

	dir = mkdtemp(directory);
	assert(dir != NULL);
	assert(snprintf(path, sizeof(path), "%s/networkmap.pid", dir) > 0);
	assert(snprintf(target, sizeof(target), "%s/target", dir) > 0);
	assert(snprintf(lock_path, sizeof(lock_path), "%s.lock", path) > 0);
	assert(snprintf(blocked_path, sizeof(blocked_path), "%s/blocked.pid", dir) > 0);
	assert(snprintf(blocked_lock, sizeof(blocked_lock), "%s.lock", blocked_path) > 0);
	assert(snprintf(replacement, sizeof(replacement), "%s/replacement", dir) > 0);
	assert(snprintf(interrupted_path, sizeof(interrupted_path), "%s/interrupted.pid", dir) > 0);
	assert(snprintf(interrupted_lock, sizeof(interrupted_lock), "%s.lock", interrupted_path) > 0);
	assert(snprintf(progress_path, sizeof(progress_path), "%s/progress.pid", dir) > 0);
	assert(snprintf(progress_lock, sizeof(progress_lock), "%s.lock", progress_path) > 0);
	assert(snprintf(lock_retry_path, sizeof(lock_retry_path), "%s/lock-retry.pid", dir) > 0);
	assert(snprintf(lock_retry_lock, sizeof(lock_retry_lock), "%s.lock", lock_retry_path) > 0);
	assert(snprintf(lock_interrupted_path, sizeof(lock_interrupted_path), "%s/lock-interrupted.pid", dir) > 0);
	assert(snprintf(lock_interrupted_file, sizeof(lock_interrupted_file), "%s.lock", lock_interrupted_path) > 0);
	assert(snprintf(lock_error_path, sizeof(lock_error_path), "%s/lock-error.pid", dir) > 0);
	assert(snprintf(lock_error_file, sizeof(lock_error_file), "%s.lock", lock_error_path) > 0);
	memset(&old_identity, 0, sizeof(old_identity));
	memset(&new_identity, 0, sizeof(new_identity));
	memset(&failed_identity, 0, sizeof(failed_identity));
	assert(networkmap_pid_file_publish_error(EACCES) == EACCES);
	assert(networkmap_pid_file_publish_error(0) == EIO);
	assert(networkmap_pid_file_publish_error(-1) == EIO);

	/*
	 * Nine consecutive EINTR failures must be bounded and remove the staged
	 * temporary inode. No destination or lock file may be published.
	 */
	{
		static const int persistent_interruptions[] = {
			-1, -1, -1, -1, -1, -1, -1, -1, -1
		};
		test_write_script = persistent_interruptions;
		test_write_script_length =
			sizeof(persistent_interruptions) / sizeof(persistent_interruptions[0]);
		test_write_script_position = 0;
		errno = 0;
		assert(networkmap_pid_file_publish(interrupted_path, 707,
						   &failed_identity) == -1);
		assert(errno == EINTR);
		assert(!failed_identity.valid);
		assert(access(interrupted_path, F_OK) != 0 && errno == ENOENT);
		assert(access(interrupted_lock, F_OK) != 0 && errno == ENOENT);
		assert_directory_empty(dir);
		assert(test_write_script_position == NETWORKMAP_PID_FILE_MAX_INTERRUPTS + 1U);
		test_write_script = NULL;
	}

	/*
	 * Progress resets the consecutive-interruption budget: two EINTRs, one
	 * byte of progress, eight more EINTRs, then the remaining bytes succeed.
	 */
	{
		static const int progress_resets_budget[] = {
			-1, -1, 1,
			-1, -1, -1, -1, -1, -1, -1, -1,
			0
		};
		test_write_script = progress_resets_budget;
		test_write_script_length =
			sizeof(progress_resets_budget) / sizeof(progress_resets_budget[0]);
		test_write_script_position = 0;
		memset(&failed_identity, 0, sizeof(failed_identity));
		assert(networkmap_pid_file_publish(progress_path, 708,
						   &failed_identity) == 0);
		assert(failed_identity.valid);
		assert(test_write_script_position ==
		       sizeof(progress_resets_budget) / sizeof(progress_resets_budget[0]));
		test_write_script = NULL;
		assert_file_contents(progress_path, "708\n");
		assert(networkmap_pid_file_remove(progress_path, &failed_identity) == 0);
		assert(!failed_identity.valid);
		assert(access(progress_path, F_OK) != 0 && errno == ENOENT);
		assert(unlink(progress_lock) == 0);
	}

	/*
	 * Eight interrupted lock acquisitions are retried; the next call obtains
	 * the real exclusive lock and the PID file is published successfully.
	 */
	memset(&test_lock_script, 0, sizeof(test_lock_script));
	test_lock_script.enabled = 1;
	test_lock_script.interruptions_remaining =
		NETWORKMAP_PID_FILE_LOCK_MAX_INTERRUPTS;
	memset(&new_identity, 0, sizeof(new_identity));
	assert(networkmap_pid_file_publish(lock_retry_path, 709,
					   &new_identity) == 0);
	assert(new_identity.valid);
	assert(test_lock_script.calls ==
	       NETWORKMAP_PID_FILE_LOCK_MAX_INTERRUPTS + 1U);
	assert_file_contents(lock_retry_path, "709\n");
	test_lock_script.enabled = 0;
	assert(networkmap_pid_file_remove(lock_retry_path, &new_identity) == 0);
	assert(unlink(lock_retry_lock) == 0);

	/*
	 * A ninth consecutive EINTR fails closed, preserves errno and removes the
	 * staged PID file instead of publishing an unlocked pathname.
	 */
	memset(&test_lock_script, 0, sizeof(test_lock_script));
	test_lock_script.enabled = 1;
	test_lock_script.interruptions_remaining =
		NETWORKMAP_PID_FILE_LOCK_MAX_INTERRUPTS + 1U;
	memset(&failed_identity, 0, sizeof(failed_identity));
	errno = 0;
	assert(networkmap_pid_file_publish(lock_interrupted_path, 710,
					   &failed_identity) == -1);
	assert(errno == EINTR);
	assert(!failed_identity.valid);
	assert(test_lock_script.calls ==
	       NETWORKMAP_PID_FILE_LOCK_MAX_INTERRUPTS + 1U);
	assert(access(lock_interrupted_path, F_OK) != 0 && errno == ENOENT);
	assert(access(lock_interrupted_file, F_OK) == 0);
	assert(unlink(lock_interrupted_file) == 0);
	test_lock_script.enabled = 0;
	assert_directory_empty(dir);

	/* Non-EINTR lock failures return immediately with the original errno. */
	memset(&test_lock_script, 0, sizeof(test_lock_script));
	test_lock_script.enabled = 1;
	test_lock_script.final_error = EACCES;
	errno = 0;
	assert(networkmap_pid_file_publish(lock_error_path, 711,
					   &failed_identity) == -1);
	assert(errno == EACCES);
	assert(test_lock_script.calls == 1U);
	assert(access(lock_error_path, F_OK) != 0 && errno == ENOENT);
	assert(access(lock_error_file, F_OK) == 0);
	assert(unlink(lock_error_file) == 0);
	test_lock_script.enabled = 0;
	assert_directory_empty(dir);

	/* Invalid lock-retry inputs fail before invoking the syscall adapter. */
	errno = 0;
	assert(networkmap_pid_file_flock_with_retry(
		-1, LOCK_EX, test_pid_file_flock) == -1);
	assert(errno == EINVAL);

	/* Existing destination symlinks are replaced, never followed/truncated. */
	write_file(target, "target must remain unchanged\n");
	assert(symlink(target, path) == 0);
	assert(networkmap_pid_file_publish(path, 101, &old_identity) == 0);
	assert(old_identity.valid);
	assert(lstat(path, &st) == 0 && S_ISREG(st.st_mode));
	assert((st.st_mode & 0777) == 0644);
	assert_file_contents(path, "101\n");
	assert_file_contents(target, "target must remain unchanged\n");

	/* A new daemon's publication must survive cleanup by the old daemon. */
	assert(networkmap_pid_file_publish(path, 202, &new_identity) == 0);
	assert(new_identity.valid);
	assert(old_identity.device != new_identity.device ||
	       old_identity.inode != new_identity.inode);
	assert(networkmap_pid_file_remove(path, &old_identity) == 0);
	assert(!old_identity.valid);
	assert_file_contents(path, "202\n");
	assert(networkmap_pid_file_remove(path, &new_identity) == 0);
	assert(!new_identity.valid);
	assert(access(path, F_OK) != 0 && errno == ENOENT);

	/* Cleanup must also leave a later unrelated replacement untouched. */
	assert(networkmap_pid_file_publish(path, 303, &old_identity) == 0);
	write_file(replacement, "external replacement\n");
	assert(rename(replacement, path) == 0);
	assert(networkmap_pid_file_remove(path, &old_identity) == 0);
	assert(!old_identity.valid);
	assert_file_contents(path, "external replacement\n");

	/* A failed republish must retain the caller's previous inode identity. */
	assert(networkmap_pid_file_publish(path, 404, &old_identity) == 0);
	write_file(target, "lock target must remain unchanged\n");
	assert(symlink(target, blocked_lock) == 0);
	errno = 0;
	assert(networkmap_pid_file_publish(blocked_path, 505, &old_identity) == -1);
	assert(networkmap_pid_file_publish_error(errno) != 0);
	assert(old_identity.valid);
	errno = 0;
	assert(networkmap_pid_file_publish(blocked_path, 506, &failed_identity) == -1);
	assert(!failed_identity.valid);
	assert(networkmap_pid_file_publish_error(errno) != 0);
	assert_file_contents(path, "404\n");
	assert_file_contents(target, "lock target must remain unchanged\n");
	assert(access(blocked_path, F_OK) != 0 && errno == ENOENT);
	assert(networkmap_pid_file_remove(path, &old_identity) == 0);
	assert(access(path, F_OK) != 0 && errno == ENOENT);

	assert(unlink(lock_path) == 0);
	assert(unlink(target) == 0);
	assert(unlink(blocked_lock) == 0);
	assert(rmdir(dir) == 0);

	puts("networkmap PID file atomic publish, symlink rejection and inode-owned cleanup: PASS");
	return 0;
}
