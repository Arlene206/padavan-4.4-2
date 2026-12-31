#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

static int injected_file_fsync(int fd);
static int injected_parent_sync(const char *target_path);
static int injected_stage_unlink(const char *path);
static FILE *injected_stage_fdopen(int fd, const char *mode);
#define CONFIG_FILE_SYNC_FSYNC(fd) injected_file_fsync(fd)
#define CONFIG_FILE_SYNC_UNLINK(path) injected_stage_unlink(path)
#define DHCP6C_CONFIG_FILE_FDOPEN(fd, mode) injected_stage_fdopen((fd), (mode))
#define DHCP6C_CONFIG_FILE_SYNC_PARENT(path) injected_parent_sync(path)
#include "dhcp6c_config_file.h"

static int file_fsync_calls;
static int file_fsync_interruptions_remaining;
static int file_fsync_always_eintr;
static int file_fsync_error;
static int parent_sync_calls;
static int parent_sync_error;
static int stage_unlink_calls;
static int stage_unlink_eintr_remaining;
static int stage_unlink_error;
static int stage_fdopen_calls;
static int stage_fdopen_error;
static int stage_fdopen_last_fd = -1;

static int
injected_file_fsync(int fd)
{
	file_fsync_calls++;
	if (file_fsync_always_eintr || file_fsync_interruptions_remaining > 0) {
		if (file_fsync_interruptions_remaining > 0)
			file_fsync_interruptions_remaining--;
		errno = EINTR;
		return -1;
	}
	if (file_fsync_error != 0) {
		errno = file_fsync_error;
		return -1;
	}
	return fsync(fd);
}

static int
injected_parent_sync(const char *target_path)
{
	parent_sync_calls++;
	if (parent_sync_error != 0) {
		errno = parent_sync_error;
		return -1;
	}
	return config_file_sync_parent(target_path);
}

static int
injected_stage_unlink(const char *path)
{
	stage_unlink_calls++;
	if (stage_unlink_eintr_remaining > 0) {
		stage_unlink_eintr_remaining--;
		errno = EINTR;
		return -1;
	}
	if (stage_unlink_error != 0) {
		errno = stage_unlink_error;
		return -1;
	}
	return unlink(path);
}

static FILE *
injected_stage_fdopen(int fd, const char *mode)
{
	stage_fdopen_calls++;
	stage_fdopen_last_fd = fd;
	if (stage_fdopen_error != 0) {
		errno = stage_fdopen_error;
		return NULL;
	}
	return fdopen(fd, mode);
}

static void
test_staged_open_fdopen_failure_retries_cleanup(void)
{
	char directory[] = "/tmp/dhcp6c-config-fdopen.XXXXXX";
	char staged[256];
	FILE *stream = NULL;
	int unlink_calls_before;

	assert(mkdtemp(directory) != NULL);
	assert(snprintf(staged, sizeof(staged),
			"%s/.dhcp6c-stage.XXXXXX", directory) > 0);
	stage_fdopen_error = ENOMEM;
	stage_unlink_eintr_remaining = 2;
	unlink_calls_before = stage_unlink_calls;
	errno = 0;
	assert(dhcp6c_config_file_open_staged(staged, &stream) == -1);
	assert(errno == ENOMEM);
	assert(stream == NULL);
	assert(stage_fdopen_calls == 1);
	assert(stage_unlink_calls - unlink_calls_before == 3);
	errno = 0;
	assert(stage_fdopen_last_fd >= 0);
	assert(fcntl(stage_fdopen_last_fd, F_GETFD) == -1 && errno == EBADF);
	assert(access(staged, F_OK) == -1 && errno == ENOENT);
	stage_fdopen_error = 0;
	stage_fdopen_last_fd = -1;
	assert(rmdir(directory) == 0);
}

static void
test_publish_failure_preserves_primary_on_staged_unlink_error(void)
{
	char directory[] = "/tmp/dhcp6c-config-unlink.XXXXXX";
	char staged[256];
	char target[256];
	FILE *stream = NULL;
	int unlink_calls_before;

	assert(mkdtemp(directory) != NULL);
	assert(snprintf(staged, sizeof(staged),
			"%s/.dhcp6c-stage.XXXXXX", directory) > 0);
	assert(snprintf(target, sizeof(target), "%s/config", directory) > 0);
	assert(dhcp6c_config_file_open_staged(staged, &stream) == 0);
	assert(fputs("not-published\n", stream) >= 0);
	file_fsync_error = EIO;
	stage_unlink_error = EACCES;
	unlink_calls_before = stage_unlink_calls;
	errno = 0;
	assert(dhcp6c_config_file_publish(stream, staged, target) == -1);
	assert(errno == EIO);
	assert(stage_unlink_calls - unlink_calls_before == 1);
	assert(access(staged, F_OK) == 0);
	file_fsync_error = 0;
	stage_unlink_error = 0;
	assert(unlink(staged) == 0);
	assert(rmdir(directory) == 0);
}
static void
test_staged_unlink_stops_after_bounded_eintr_retries(void)
{
	char directory[] = "/tmp/dhcp6c-config-unlink-eintr.XXXXXX";
	char staged[256];
	int staged_fd;
	int unlink_calls_before;

	assert(mkdtemp(directory) != NULL);
	assert(snprintf(staged, sizeof(staged),
			"%s/.dhcp6c-stage.XXXXXX", directory) > 0);
	staged_fd = mkstemp(staged);
	assert(staged_fd >= 0);
	assert(close(staged_fd) == 0);
	stage_unlink_eintr_remaining =
		(int)CONFIG_FILE_SYNC_MAX_UNLINK_EINTR_RETRIES + 2;
	unlink_calls_before = stage_unlink_calls;
	errno = 0;
	assert(config_file_unlink_staged(staged) == -1);
	assert(errno == EINTR);
	assert(stage_unlink_calls - unlink_calls_before ==
	       (int)CONFIG_FILE_SYNC_MAX_UNLINK_EINTR_RETRIES + 1);
	assert(access(staged, F_OK) == 0);

	stage_unlink_eintr_remaining = 0;
	assert(config_file_unlink_staged(staged) == 0);
	errno = 0;
	assert(access(staged, F_OK) == -1 && errno == ENOENT);
	assert(rmdir(directory) == 0);
}

static void
test_duid_reset_removes_previous_identity_and_accepts_missing_file(void)
{
	char directory[] = "/tmp/dhcp6c-duid-reset.XXXXXX";
	char duid_path[256];
	static const char stale_duid[] = "previous WAN DUID";
	int fd;

	assert(mkdtemp(directory) != NULL);
	assert(snprintf(duid_path, sizeof(duid_path), "%s/dhcp6c_duid",
			directory) > 0);
	fd = open(duid_path, O_WRONLY | O_CREAT | O_EXCL, 0600);
	assert(fd >= 0);
	assert(write(fd, stale_duid, sizeof(stale_duid)) ==
	       (ssize_t)sizeof(stale_duid));
	assert(close(fd) == 0);

	/* A prior WAN identity must not survive a start with no MAC override. */
	assert(config_file_unlink_staged(duid_path) == 0);
	errno = 0;
	assert(access(duid_path, F_OK) == -1 && errno == ENOENT);

	/* The same preparation step is also valid on first boot/no existing DUID. */
	assert(config_file_unlink_staged(duid_path) == 0);
	errno = 0;
	assert(access(duid_path, F_OK) == -1 && errno == ENOENT);
	assert(rmdir(directory) == 0);
}


int
main(void)
{
	char directory[] = "/tmp/dhcp6c-config-test.XXXXXX";
	char target[256], staged[256], failed_stage[256], bad_stage[256];
	char failed_sync_stage[256], directory_sync_stage[256], interrupted_stage[256];
	char missing_parent_target[256], symlink_parent[256], symlink_target[256];
	char buffer[128];
	FILE *stream = NULL;
	struct stat st;
	mode_t saved_umask;
	int fd;
	size_t length;

	assert(mkdtemp(directory) != NULL);
	assert(snprintf(target, sizeof(target), "%s/dhcp6c.conf", directory) > 0);
	assert(snprintf(staged, sizeof(staged), "%s/.dhcp6c.conf.XXXXXX", directory) > 0);
	assert(snprintf(failed_stage, sizeof(failed_stage),
			"%s/.dhcp6c-failed.XXXXXX", directory) > 0);
	assert(snprintf(bad_stage, sizeof(bad_stage),
			"%s/missing/.dhcp6c.conf.XXXXXX", directory) > 0);
	assert(snprintf(failed_sync_stage, sizeof(failed_sync_stage),
			"%s/.dhcp6c-fsync.XXXXXX", directory) > 0);
	assert(snprintf(directory_sync_stage, sizeof(directory_sync_stage),
			"%s/.dhcp6c-dirsync.XXXXXX", directory) > 0);
	assert(snprintf(interrupted_stage, sizeof(interrupted_stage),
			"%s/.dhcp6c-eintr.XXXXXX", directory) > 0);
	assert(snprintf(missing_parent_target, sizeof(missing_parent_target),
			"%s/missing/dhcp6c.conf", directory) > 0);
	assert(snprintf(symlink_parent, sizeof(symlink_parent),
			"%s/parent-link", directory) > 0);
	assert(snprintf(symlink_target, sizeof(symlink_target),
			"%s/dhcp6c.conf", symlink_parent) > 0);

	test_staged_open_fdopen_failure_retries_cleanup();
	test_publish_failure_preserves_primary_on_staged_unlink_error();
	test_staged_unlink_stops_after_bounded_eintr_retries();
	test_duid_reset_removes_previous_identity_and_accepts_missing_file();

	/* Even a permissive PPP callback umask must not expose the new config. */
	saved_umask = umask(0000);
	fd = open(target, O_WRONLY | O_CREAT | O_EXCL, 0600);
	assert(fd >= 0);
	assert(write(fd, "old configuration\n", 18) == 18);
	assert(close(fd) == 0);

	assert(dhcp6c_config_file_open_staged(staged, &stream) == 0);
	assert(stream != NULL);
	assert(lstat(staged, &st) == 0);
	assert(S_ISREG(st.st_mode));
	assert((st.st_mode & 0777) == 0600);
	assert(fputs("new configuration\n", stream) >= 0);
	file_fsync_interruptions_remaining = 2;
	{
		int calls_before = file_fsync_calls;
		assert(dhcp6c_config_file_publish(stream, staged, target) == 0);
		/* Two EINTR retries, staged-file sync, and parent-directory sync. */
		assert(file_fsync_calls - calls_before == 4);
	}
	stream = NULL;
	assert(file_fsync_interruptions_remaining == 0);
	assert(parent_sync_calls == 1);

	assert(lstat(target, &st) == 0);
	assert(S_ISREG(st.st_mode));
	assert((st.st_mode & 0777) == 0600);
	assert(access(staged, F_OK) != 0 && errno == ENOENT);
	stream = fopen(target, "r");
	assert(stream != NULL);
	length = fread(buffer, 1, sizeof(buffer) - 1, stream);
	assert(!ferror(stream));
	assert(fclose(stream) == 0);
	buffer[length] = '\0';
	assert(strcmp(buffer, "new configuration\n") == 0);

	/* Persistent EINTR must not trap a DHCPv6 callback in an endless loop. */
	assert(dhcp6c_config_file_open_staged(interrupted_stage, &stream) == 0);
	assert(fputs("must-not-publish-on-eintr\n", stream) >= 0);
	file_fsync_always_eintr = 1;
	{
		int calls_before = file_fsync_calls;
		errno = 0;
		assert(dhcp6c_config_file_publish(stream, interrupted_stage, target) == -1);
		assert(errno == EINTR);
		assert(file_fsync_calls - calls_before ==
		       CONFIG_FILE_SYNC_MAX_EINTR_RETRIES + 1U);
	}
	file_fsync_always_eintr = 0;
	stream = NULL;
	assert(parent_sync_calls == 1);
	assert(access(interrupted_stage, F_OK) != 0 && errno == ENOENT);
	stream = fopen(target, "r");
	assert(stream != NULL);
	length = fread(buffer, 1, sizeof(buffer) - 1, stream);
	assert(!ferror(stream));
	assert(fclose(stream) == 0);
	buffer[length] = '\0';
	assert(strcmp(buffer, "new configuration\n") == 0);

	/* A file fsync error must keep the old active configuration. */
	assert(dhcp6c_config_file_open_staged(failed_sync_stage, &stream) == 0);
	assert(fputs("must-not-publish\n", stream) >= 0);
	file_fsync_error = EIO;
	stage_unlink_eintr_remaining = 2;
	{
		int calls_before = stage_unlink_calls;
		errno = 0;
		assert(dhcp6c_config_file_publish(stream, failed_sync_stage, target) == -1);
		assert(errno == EIO);
		assert(stage_unlink_calls - calls_before == 3);
	}
	file_fsync_error = 0;
	stream = NULL;
	assert(parent_sync_calls == 1);
	assert(access(failed_sync_stage, F_OK) != 0 && errno == ENOENT);
	stream = fopen(target, "r");
	assert(stream != NULL);
	length = fread(buffer, 1, sizeof(buffer) - 1, stream);
	assert(!ferror(stream));
	assert(fclose(stream) == 0);
	buffer[length] = '\0';
	assert(strcmp(buffer, "new configuration\n") == 0);

	/* A directory fsync error is reported after rename; do not start on it. */
	assert(dhcp6c_config_file_open_staged(directory_sync_stage, &stream) == 0);
	assert(fputs("directory-sync-error\n", stream) >= 0);
	parent_sync_error = EIO;
	errno = 0;
	assert(dhcp6c_config_file_publish(stream, directory_sync_stage, target) == -1);
	assert(errno == EIO);
	parent_sync_error = 0;
	stream = NULL;
	assert(parent_sync_calls == 2);
	assert(access(directory_sync_stage, F_OK) != 0 && errno == ENOENT);
	stream = fopen(target, "r");
	assert(stream != NULL);
	length = fread(buffer, 1, sizeof(buffer) - 1, stream);
	assert(!ferror(stream));
	assert(fclose(stream) == 0);
	buffer[length] = '\0';
	assert(strcmp(buffer, "directory-sync-error\n") == 0);

	/* The shared barrier rejects missing and symlinked parent directories. */
	assert(config_file_sync_parent(missing_parent_target) == -1);
	assert(symlink(directory, symlink_parent) == 0);
	assert(config_file_sync_parent(symlink_target) == -1);
	assert(unlink(symlink_parent) == 0);

	/* A failed rename must discard the staged file, not the active config. */
	assert(dhcp6c_config_file_open_staged(failed_stage, &stream) == 0);
	assert(fputs("unpublished configuration\n", stream) >= 0);
	stage_unlink_eintr_remaining = 1;
	{
		int calls_before = stage_unlink_calls;
		assert(dhcp6c_config_file_publish(stream, failed_stage, directory) == -1);
		assert(stage_unlink_calls - calls_before == 2);
	}
	stream = NULL;
	assert(access(failed_stage, F_OK) != 0 && errno == ENOENT);
	stream = fopen(target, "r");
	assert(stream != NULL);
	length = fread(buffer, 1, sizeof(buffer) - 1, stream);
	assert(!ferror(stream));
	assert(fclose(stream) == 0);
	buffer[length] = '\0';
	assert(strcmp(buffer, "directory-sync-error\n") == 0);

	/* Invalid staged locations fail before publishing anything. */
	assert(dhcp6c_config_file_open_staged(bad_stage, &stream) == -1);
	assert(stream == NULL);

	assert(unlink(target) == 0);
	assert(rmdir(directory) == 0);
	umask(saved_umask);

	assert(parent_sync_calls == 2);
	puts("DHCPv6 config private staging, atomic replacement, file/directory fsync and no-follow parent barrier: PASS");
	return 0;
}
