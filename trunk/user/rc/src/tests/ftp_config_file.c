#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static int ftp_config_test_fsync(int fd);
static int ftp_config_test_unlinkat(int directory_fd, const char *name, int flags);
static int ftp_config_test_open_directory(const char *path, int flags,
					  void *context);
static unsigned int ftp_config_test_open_directory_calls;
static unsigned int ftp_config_test_open_eintr_remaining;
static int ftp_config_test_open_always_eintr;
static unsigned int ftp_config_test_unlink_failures;
static unsigned int ftp_config_test_unlink_calls;
static unsigned int ftp_config_test_unlink_eintr_remaining;
static int ftp_config_test_unlink_always_eintr;
static unsigned int ftp_config_test_fsync_calls;
static unsigned int ftp_config_test_fsync_fail_call;
static int ftp_config_test_fsync_fail_errno;
static unsigned int ftp_config_test_fsync_eintr_remaining;
static int ftp_config_test_fsync_always_eintr;

#define CONFIG_FILE_SYNC_FSYNC(fd) ftp_config_test_fsync(fd)
#define FTP_CONFIG_FILE_UNLINKAT ftp_config_test_unlinkat
#define FTP_CONFIG_FILE_OPEN_DIRECTORY ftp_config_test_open_directory
#include "../ftp_config_file.h"

static int
ftp_config_test_open_directory(const char *path, int flags, void *context)
{
	(void)context;
	assert(path != NULL && path[0] != '\0');
	assert(flags == (O_RDONLY | O_DIRECTORY | O_NOFOLLOW));
	++ftp_config_test_open_directory_calls;
	if (ftp_config_test_open_always_eintr ||
	    ftp_config_test_open_eintr_remaining > 0U) {
		if (ftp_config_test_open_eintr_remaining > 0U)
			--ftp_config_test_open_eintr_remaining;
		errno = EINTR;
		return -1;
	}
	return open(path, flags);
}

static int
ftp_config_test_unlinkat(int directory_fd, const char *name, int flags)
{
	assert(flags == 0);
	++ftp_config_test_unlink_calls;
	if (ftp_config_test_unlink_always_eintr ||
	    ftp_config_test_unlink_eintr_remaining > 0U) {
		if (ftp_config_test_unlink_eintr_remaining > 0U)
			--ftp_config_test_unlink_eintr_remaining;
		errno = EINTR;
		return -1;
	}
	if (ftp_config_test_unlink_failures > 0U) {
		--ftp_config_test_unlink_failures;
		errno = EACCES;
		return -1;
	}
	return unlinkat(directory_fd, name, flags);
}

static int
ftp_config_test_fsync(int fd)
{
	++ftp_config_test_fsync_calls;
	if (ftp_config_test_fsync_fail_call != 0U &&
	    ftp_config_test_fsync_calls == ftp_config_test_fsync_fail_call) {
		ftp_config_test_fsync_fail_call = 0U;
		errno = ftp_config_test_fsync_fail_errno > 0 ?
			ftp_config_test_fsync_fail_errno : EIO;
		return -1;
	}
	if (ftp_config_test_fsync_always_eintr ||
	    ftp_config_test_fsync_eintr_remaining > 0U) {
		if (ftp_config_test_fsync_eintr_remaining > 0U)
			--ftp_config_test_fsync_eintr_remaining;
		errno = EINTR;
		return -1;
	}
	return fsync(fd);
}

static void
read_text_file(const char *path, char *buffer, size_t buffer_size)
{
	FILE *fp;
	size_t length;

	assert(buffer_size > 0);
	fp = fopen(path, "r");
	assert(fp != NULL);
	length = fread(buffer, 1, buffer_size - 1, fp);
	assert(!ferror(fp));
	buffer[length] = '\0';
	assert(fclose(fp) == 0);
}

static void
build_stage_path(const char *parent,
		 const struct ftp_config_file_stage *stage,
		 char *path, size_t path_size)
{
	int length;

	assert(parent != NULL && stage != NULL && stage->stage_name[0] != '\0');
	length = snprintf(path, path_size, "%s/%s", parent, stage->stage_name);
	assert(length > 0 && (size_t)length < path_size);
}

int
main(void)
{
	char dir[] = "/tmp/ftp-config-file.XXXXXX";
	char target[512];
	char missing_target[512];
	char symlink_parent[512];
	char symlink_target[512];
	char rename_target[512];
	struct ftp_config_file_stage staged;
	char retry_path[512];
	char pinned_parent[512], moved_parent[512], attacker_parent[512];
	char pinned_target[512], attacker_target[512];
	char contents[128];
	FILE *fp;
	struct stat st;
	int path_len;

	assert(mkdtemp(dir) != NULL);
	path_len = snprintf(target, sizeof(target), "%s/vsftpd.conf", dir);
	assert(path_len > 0 && (size_t)path_len < sizeof(target));

	fp = fopen(target, "w");
	assert(fp != NULL);
	assert(fputs("old configuration\n", fp) >= 0);
	assert(fclose(fp) == 0);

	/* A complete new file replaces the old configuration atomically. */
	assert(ftp_config_file_open(target, &staged, &fp) == 0);
	assert(fp != NULL);
	assert(staged.directory_fd >= 0 && staged.stage_name[0] != '\0');
	assert(fputs("listen=YES\n", fp) >= 0);
	ftp_config_test_fsync_calls = 0U;
	ftp_config_test_fsync_eintr_remaining = 2U;
	assert(ftp_config_file_publish(&fp, &staged) == 0);
	assert(ftp_config_test_fsync_eintr_remaining == 0U);
	/* Two EINTRs, successful file fsync, and successful parent fsync. */
	assert(ftp_config_test_fsync_calls == 4U);
	assert(fp == NULL);
	assert(staged.directory_fd == -1 && staged.stage_name[0] == '\0');
	read_text_file(target, contents, sizeof(contents));
	assert(strcmp(contents, "listen=YES\n") == 0);
	assert(stat(target, &st) == 0);
	assert((st.st_mode & 0777) == 0644);
	assert(ftp_config_file_sync_parent(target) == 0);

	/* Parent-directory open retries transient EINTR without dropping
	 * O_DIRECTORY or O_NOFOLLOW from the durability barrier. */
	ftp_config_test_open_directory_calls = 0U;
	ftp_config_test_open_eintr_remaining = 3U;
	assert(ftp_config_file_sync_parent(target) == 0);
	assert(ftp_config_test_open_eintr_remaining == 0U);
	assert(ftp_config_test_open_directory_calls == 4U);

	/* Persistent interruption is bounded and remains a durability failure. */
	ftp_config_test_open_directory_calls = 0U;
	ftp_config_test_open_always_eintr = 1;
	errno = 0;
	assert(ftp_config_file_sync_parent(target) != 0);
	ftp_config_test_open_always_eintr = 0;
	assert(errno == EINTR);
	assert(ftp_config_test_open_directory_calls ==
	       RC_IO_MAX_EINTR_RETRIES + 1U);

	/* A persistent signal storm is bounded and cannot publish its candidate. */
	assert(ftp_config_file_open(target, &staged, &fp) == 0);
	assert(fputs("must-not-replace-last-good\n", fp) >= 0);
	ftp_config_test_fsync_calls = 0U;
	ftp_config_test_fsync_always_eintr = 1;
	errno = 0;
	assert(ftp_config_file_publish(&fp, &staged) != 0);
	ftp_config_test_fsync_always_eintr = 0;
	assert(errno == EINTR);
	assert(ftp_config_test_fsync_calls ==
	       CONFIG_FILE_SYNC_MAX_EINTR_RETRIES + 1U);
	assert(fp == NULL);
	assert(staged.directory_fd == -1 && staged.stage_name[0] == '\0');
	read_text_file(target, contents, sizeof(contents));
	assert(strcmp(contents, "listen=YES\n") == 0);

	/* Transient unlink interruptions are retried within the shared budget. */
	assert(ftp_config_file_open(target, &staged, &fp) == 0);
	assert(fclose(fp) == 0);
	ftp_config_test_unlink_calls = 0U;
	ftp_config_test_unlink_eintr_remaining = 2U;
	assert(ftp_config_file_remove(&staged) == 0);
	assert(ftp_config_test_unlink_calls == 3U);
	assert(staged.directory_fd == -1 && staged.stage_name[0] == '\0');

	/* Persistent EINTR is bounded and leaves the caller's retry path intact. */
	assert(ftp_config_file_open(target, &staged, &fp) == 0);
	assert(fclose(fp) == 0);
	ftp_config_test_unlink_calls = 0U;
	ftp_config_test_unlink_always_eintr = 1;
	errno = 0;
	assert(ftp_config_file_remove(&staged) != 0);
	ftp_config_test_unlink_always_eintr = 0;
	assert(errno == EINTR);
	assert(ftp_config_test_unlink_calls ==
	       CONFIG_FILE_SYNC_MAX_UNLINK_EINTR_RETRIES + 1U);
	assert(staged.directory_fd >= 0 && staged.stage_name[0] != '\0');
	build_stage_path(dir, &staged, retry_path, sizeof(retry_path));
	assert(access(retry_path, F_OK) == 0);
	assert(ftp_config_file_remove(&staged) == 0);
	assert(staged.directory_fd == -1 && staged.stage_name[0] == '\0');

	/* A failed stage unlink retains the name for a caller-owned retry. */
	assert(ftp_config_file_open(target, &staged, &fp) == 0);
	assert(fputs("candidate that must not publish\n", fp) >= 0);
	assert(fclose(fp) == 0);
	build_stage_path(dir, &staged, retry_path, sizeof(retry_path));
	fp = fopen("/dev/full", "w");
	assert(fp != NULL);
	(void)fputs("injected write failure\n", fp);
	ftp_config_test_unlink_failures = 1U;
	errno = 0;
	assert(ftp_config_file_publish(&fp, &staged) != 0);
	assert(fp == NULL);
	assert(staged.directory_fd >= 0 && staged.stage_name[0] != '\0');
	
	assert(access(retry_path, F_OK) == 0);
	assert(ftp_config_file_remove(&staged) == 0);
	assert(staged.directory_fd == -1 && staged.stage_name[0] == '\0');
	assert(access(retry_path, F_OK) != 0 && errno == ENOENT);

	/* A buffered write error must not replace the last-known-good file. */
	assert(ftp_config_file_open(target, &staged, &fp) == 0);
	assert(fclose(fp) == 0);
	fp = fopen("/dev/full", "w");
	assert(fp != NULL);
	(void)fputs("injected write failure\n", fp);
	assert(ftp_config_file_publish(&fp, &staged) != 0);
	assert(fp == NULL);
	assert(staged.directory_fd == -1 && staged.stage_name[0] == '\0');
	read_text_file(target, contents, sizeof(contents));
	assert(strcmp(contents, "listen=YES\n") == 0);

	/* A failed staging open leaves the existing destination untouched. */
	path_len = snprintf(missing_target, sizeof(missing_target),
			    "%s/missing/vsftpd.conf", dir);
	assert(path_len > 0 && (size_t)path_len < sizeof(missing_target));
	assert(ftp_config_file_open(missing_target, &staged, &fp) != 0);
	assert(fp == NULL);
	errno = 0;
	assert(ftp_config_file_sync_parent(missing_target) != 0);
	assert(errno == ENOENT);
	read_text_file(target, contents, sizeof(contents));
	assert(strcmp(contents, "listen=YES\n") == 0);

	/* Parent-directory sync must not follow a symlinked directory. */
	path_len = snprintf(symlink_parent, sizeof(symlink_parent),
			    "%s/parent-link", dir);
	assert(path_len > 0 && (size_t)path_len < sizeof(symlink_parent));
	path_len = snprintf(symlink_target, sizeof(symlink_target),
			    "%s/vsftpd.conf", symlink_parent);
	assert(path_len > 0 && (size_t)path_len < sizeof(symlink_target));
	assert(symlink(dir, symlink_parent) == 0);
	errno = 0;
	assert(ftp_config_file_sync_parent(symlink_target) != 0);
	assert(unlink(symlink_parent) == 0);

	/* Reject a symlinked parent before creating any temporary file. */
	assert(ftp_config_file_open(symlink_target, &staged, &fp) != 0);
	assert(fp == NULL);
	assert(staged.directory_fd == -1 && staged.stage_name[0] == '\0');
	assert(errno == ELOOP || errno == ENOTDIR);

	/*
	 * Replacing the configured parent path after staging must not redirect
	 * publication into the symlink target. The pinned descriptor still names
	 * the original directory after it is renamed elsewhere.
	 */
	assert(snprintf(pinned_parent, sizeof(pinned_parent), "%s/pinned-parent", dir) > 0);
	assert(snprintf(moved_parent, sizeof(moved_parent), "%s/moved-parent", dir) > 0);
	assert(snprintf(attacker_parent, sizeof(attacker_parent), "%s/attacker-parent", dir) > 0);
	assert(mkdir(pinned_parent, 0700) == 0);
	assert(mkdir(attacker_parent, 0700) == 0);
	assert(snprintf(pinned_target, sizeof(pinned_target), "%s/vsftpd.conf", pinned_parent) > 0);
	assert(snprintf(attacker_target, sizeof(attacker_target), "%s/vsftpd.conf", attacker_parent) > 0);
	fp = fopen(attacker_target, "w");
	assert(fp != NULL);
	assert(fputs("attacker-owned configuration\\n", fp) >= 0);
	assert(fclose(fp) == 0);
	assert(ftp_config_file_open(pinned_target, &staged, &fp) == 0);
	assert(fputs("published through pinned directory\\n", fp) >= 0);
	assert(rename(pinned_parent, moved_parent) == 0);
	assert(symlink(attacker_parent, pinned_parent) == 0);
	assert(ftp_config_file_publish(&fp, &staged) == 0);
	read_text_file(attacker_target, contents, sizeof(contents));
	assert(strcmp(contents, "attacker-owned configuration\\n") == 0);
	assert(snprintf(pinned_target, sizeof(pinned_target), "%s/vsftpd.conf", moved_parent) > 0);
	read_text_file(pinned_target, contents, sizeof(contents));
	assert(strcmp(contents, "published through pinned directory\\n") == 0);
	assert(unlink(pinned_parent) == 0);
	assert(unlink(pinned_target) == 0);
	assert(unlink(attacker_target) == 0);
	assert(rmdir(moved_parent) == 0);
	assert(rmdir(attacker_parent) == 0);

	/* A parent-directory fsync failure occurs after atomic rename. The
	 * caller must still receive failure, even though the complete candidate
	 * is already visible and its temporary pathname has been consumed. */
	assert(ftp_config_file_open(target, &staged, &fp) == 0);
	assert(fputs("visible-but-not-durable\n", fp) >= 0);
	build_stage_path(dir, &staged, retry_path, sizeof(retry_path));
	ftp_config_test_fsync_calls = 0U;
	ftp_config_test_fsync_fail_call = 2U;
	ftp_config_test_fsync_fail_errno = EIO;
	errno = 0;
	assert(ftp_config_file_publish(&fp, &staged) != 0);
	assert(errno == EIO);
	assert(ftp_config_test_fsync_calls == 2U);
	assert(fp == NULL);
	assert(staged.directory_fd == -1 && staged.stage_name[0] == '\0');
	errno = 0;
	assert(access(retry_path, F_OK) != 0 && errno == ENOENT);
	read_text_file(target, contents, sizeof(contents));
	assert(strcmp(contents, "visible-but-not-durable\n") == 0);
	ftp_config_test_fsync_fail_call = 0U;
	ftp_config_test_fsync_fail_errno = 0;

	/* A rename failure must preserve the destination and remove the stage. */
	path_len = snprintf(rename_target, sizeof(rename_target),
			    "%s/rename-target", dir);
	assert(path_len > 0 && (size_t)path_len < sizeof(rename_target));
	assert(ftp_config_file_open(rename_target, &staged, &fp) == 0);
	assert(fputs("candidate that must not publish\\n", fp) >= 0);
	build_stage_path(dir, &staged, retry_path, sizeof(retry_path));
	assert(mkdir(rename_target, 0700) == 0);
	errno = 0;
	assert(ftp_config_file_publish(&fp, &staged) != 0);
	assert(errno == EISDIR);
	assert(fp == NULL);
	assert(staged.directory_fd == -1 && staged.stage_name[0] == '\0');
	errno = 0;
	assert(access(retry_path, F_OK) != 0 && errno == ENOENT);
	assert(stat(rename_target, &st) == 0 && S_ISDIR(st.st_mode));
	assert(rmdir(rename_target) == 0);

	assert(unlink(target) == 0);
	assert(rmdir(dir) == 0);
	puts("vsftpd configuration atomic-publication regression: PASS");
	return 0;
}
