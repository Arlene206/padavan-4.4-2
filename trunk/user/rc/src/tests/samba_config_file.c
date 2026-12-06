#define _GNU_SOURCE

#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* Inject EINTR into sync and staged-file unlink operations. */
static int fsync_interrupt_call = -1;
static int fsync_call_count;
static unsigned int unlink_eintr_remaining;
static unsigned int unlink_call_count;
static int force_stream_error;

static int
samba_file_test_unlink(const char *path)
{
	unlink_call_count++;
	if (unlink_eintr_remaining != 0) {
		unlink_eintr_remaining--;
		errno = EINTR;
		return -1;
	}
	return unlink(path);
}

static int
samba_file_test_fsync(int fd)
{
	fsync_call_count++;
	if (fsync_call_count == fsync_interrupt_call) {
		errno = EINTR;
		return -1;
	}
	return fsync(fd);
}

static int
samba_file_test_ferror(FILE *stream)
{
	if (force_stream_error)
		return 1;
	return ferror(stream);
}

#define CONFIG_FILE_SYNC_FSYNC(fd) samba_file_test_fsync(fd)
#define SAMBA_CONFIG_FILE_UNLINK(path) samba_file_test_unlink(path)
#define SAMBA_CONFIG_FILE_FERROR(stream) samba_file_test_ferror(stream)
#include "../samba_config_file.h"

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

int
main(void)
{
	char dir[] = "/tmp/samba-config-file.XXXXXX";
	char target[512], missing_target[512], directory_target[512];
	char link_parent[512], linked_target[512];
	char staged[512], staged_copy[512], short_staged[4], contents[128];
	FILE *fp;
	struct stat st;
	int path_len;

	assert(mkdtemp(dir) != NULL);
	path_len = snprintf(target, sizeof(target), "%s/smb.conf", dir);
	assert(path_len > 0 && (size_t)path_len < sizeof(target));
	fsync_interrupt_call = 1;
	fsync_call_count = 0;
	assert(samba_config_file_sync_parent(target) == 0);
	fsync_interrupt_call = -1;
	assert(fsync_call_count == 2);
	errno = 0;
	assert(samba_config_file_sync_parent(NULL) == -1);
	assert(errno == EINVAL);

	/* Final parent components are pinned as directories, not followed links. */
	path_len = snprintf(link_parent, sizeof(link_parent), "%s/directory-link", dir);
	assert(path_len > 0 && (size_t)path_len < sizeof(link_parent));
	assert(symlink(dir, link_parent) == 0);
	path_len = snprintf(linked_target, sizeof(linked_target), "%s/smb.conf", link_parent);
	assert(path_len > 0 && (size_t)path_len < sizeof(linked_target));
	assert(samba_config_file_sync_parent(linked_target) == -1);
	assert(unlink(link_parent) == 0);

	fp = fopen(target, "w");
	assert(fp != NULL);
	assert(fputs("old configuration\n", fp) >= 0);
	assert(fclose(fp) == 0);

	/* test_segment_close_preserves_prior_stream_error */
	/*
	 * A failed formatted write is recorded in the stream error indicator.
	 * Closing that segment may itself succeed; do not forget the earlier
	 * error before the caller reopens the staging file in append mode.
	 */
	assert(samba_config_file_open(target, staged, sizeof(staged), &fp) == 0);
	assert(fputs("incomplete share section\n", fp) >= 0);
	force_stream_error = 1;
	errno = 0;
	assert(samba_config_file_close_segment(&fp) != 0);
	force_stream_error = 0;
	assert(fp == NULL);
	assert(errno == EIO);
	assert(samba_config_file_discard(&fp, staged) == 0);
	assert(staged[0] == '\\0');
	read_text_file(target, contents, sizeof(contents));
	assert(strcmp(contents, "old configuration\n") == 0);

	/* A complete staged file atomically replaces the old configuration. */
	assert(samba_config_file_open(target, staged, sizeof(staged), &fp) == 0);
	assert(fp != NULL);
	assert(strncmp(staged, target, strlen(target)) == 0);
	assert(fputs("new configuration\n", fp) >= 0);
	read_text_file(target, contents, sizeof(contents));
	assert(strcmp(contents, "old configuration\n") == 0);
	fsync_interrupt_call = 1;
	fsync_call_count = 0;
	assert(samba_config_file_publish(&fp, staged, target) == 0);
	fsync_interrupt_call = -1;
	assert(fsync_call_count == 3);
	assert(fp == NULL);
	assert(staged[0] == '\0');
	read_text_file(target, contents, sizeof(contents));
	assert(strcmp(contents, "new configuration\n") == 0);
	assert(stat(target, &st) == 0);
	assert((st.st_mode & 0777) == 0644);

	/* A buffered ENOSPC error retries a transient EINTR while unlinking. */
	assert(samba_config_file_open(target, staged, sizeof(staged), &fp) == 0);
	assert(fclose(fp) == 0);
	fp = fopen("/dev/full", "w");
	assert(fp != NULL);
	assert(fputs("injected write failure\n", fp) >= 0);
	unlink_eintr_remaining = 1;
	unlink_call_count = 0;
	errno = 0;
	assert(samba_config_file_publish(&fp, staged, target) != 0);
	assert(fp == NULL);
	assert(unlink_call_count == 2U);
	unlink_eintr_remaining = 0;
	assert(staged[0] == '\0');
	assert(errno == ENOSPC);
	read_text_file(target, contents, sizeof(contents));
	assert(strcmp(contents, "new configuration\n") == 0);

	/*
	 * Exhausted cleanup remains observable: do not clear the only staging
	 * pathname while the failed candidate still exists on disk.
	 */
	assert(samba_config_file_open(target, staged, sizeof(staged), &fp) == 0);
	assert(fclose(fp) == 0);
	fp = fopen("/dev/full", "w");
	assert(fp != NULL);
	assert(fputs("second injected write failure\n", fp) >= 0);
	snprintf(staged_copy, sizeof(staged_copy), "%s", staged);
	unlink_eintr_remaining =
		SAMBA_CONFIG_FILE_MAX_UNLINK_EINTR_RETRIES + 1U;
	unlink_call_count = 0;
	errno = 0;
	assert(samba_config_file_publish(&fp, staged, target) != 0);
	assert(fp == NULL);
	assert(unlink_call_count ==
	       SAMBA_CONFIG_FILE_MAX_UNLINK_EINTR_RETRIES + 1U);
	assert(staged[0] != '\0');
	assert(errno == EINTR);
	assert(access(staged_copy, F_OK) == 0);

	/* A later explicit discard can complete cleanup once unlink recovers. */
	unlink_eintr_remaining = 0;
	assert(samba_config_file_discard(&fp, staged) == 0);
	assert(staged[0] == '\0');
	assert(access(staged_copy, F_OK) != 0 && errno == ENOENT);
	read_text_file(target, contents, sizeof(contents));
	assert(strcmp(contents, "new configuration\n") == 0);

	/* A failed rename discards the candidate and keeps the active file. */
	path_len = snprintf(directory_target, sizeof(directory_target),
			    "%s/not-a-file", dir);
	assert(path_len > 0 && (size_t)path_len < sizeof(directory_target));
	assert(mkdir(directory_target, 0700) == 0);
	assert(samba_config_file_open(target, staged, sizeof(staged), &fp) == 0);
	assert(fputs("must-not-publish\n", fp) >= 0);
	assert(samba_config_file_publish(&fp, staged, directory_target) != 0);
	assert(fp == NULL);
	assert(staged[0] == '\0');
	read_text_file(target, contents, sizeof(contents));
	assert(strcmp(contents, "new configuration\n") == 0);
	assert(rmdir(directory_target) == 0);

	/* Explicit discard also retries an interrupted unlink. */
	assert(samba_config_file_open(target, staged, sizeof(staged), &fp) == 0);
	assert(fputs("discard me\n", fp) >= 0);
	unlink_eintr_remaining = 1;
	unlink_call_count = 0;
	assert(samba_config_file_discard(&fp, staged) == 0);
	unlink_eintr_remaining = 0;
	assert(unlink_call_count == 2U);
	assert(fp == NULL);
	assert(staged[0] == '\0');
	read_text_file(target, contents, sizeof(contents));
	assert(strcmp(contents, "new configuration\n") == 0);

	/* Missing parent and a short staging buffer fail without truncation. */
	path_len = snprintf(missing_target, sizeof(missing_target),
			    "%s/missing/smb.conf", dir);
	assert(path_len > 0 && (size_t)path_len < sizeof(missing_target));
	assert(samba_config_file_open(missing_target, staged,
				      sizeof(staged), &fp) != 0);
	assert(fp == NULL);
	assert(samba_config_file_open(target, short_staged,
				      sizeof(short_staged), &fp) != 0);
	assert(fp == NULL);
	assert(short_staged[0] == '\0');
	read_text_file(target, contents, sizeof(contents));
	assert(strcmp(contents, "new configuration\n") == 0);

	assert(unlink(target) == 0);
	assert(rmdir(dir) == 0);
	puts("Samba config atomic-publication and fail-closed I/O: PASS");
	return 0;
}
