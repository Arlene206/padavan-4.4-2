#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "networkmap_output_file_policy.h"

static int write_text(const char *path, const char *text)
{
	FILE *fp = fopen(path, "w");
	if (!fp) return -1;
	if (fputs(text, fp) == EOF) { fclose(fp); return -1; }
	return fclose(fp);
}
static int read_text(const char *path, char *buf, size_t size)
{
	FILE *fp = fopen(path, "r");
	size_t n;
	if (!fp) return -1;
	n = fread(buf, 1, size - 1, fp);
	if (ferror(fp)) { fclose(fp); return -1; }
	buf[n] = '\0';
	return fclose(fp);
}
static void test_symlink_target_is_never_opened_or_truncated(const char *dir)
{
	char dst[256], sentinel[256], tmp[320], buf[128];
	FILE *fp;
	struct stat st;
	snprintf(dst, sizeof(dst), "%s/static_ip.inf", dir);
	snprintf(sentinel, sizeof(sentinel), "%s/sentinel", dir);
	assert(write_text(sentinel, "must survive") == 0);
	assert(symlink(sentinel, dst) == 0);
	assert(networkmap_output_file_open(dst, tmp, sizeof(tmp), 0644, &fp) == 0);
	assert(strcmp(tmp, dst) != 0);
	assert(fputs("fresh snapshot\n", fp) >= 0);
	assert(networkmap_output_file_publish(fp, tmp, dst) == 0);
	assert(lstat(dst, &st) == 0 && S_ISREG(st.st_mode));
	assert((st.st_mode & 0777) == 0644);
	assert(read_text(dst, buf, sizeof(buf)) == 0);
	assert(strcmp(buf, "fresh snapshot\n") == 0);
	assert(read_text(sentinel, buf, sizeof(buf)) == 0);
	assert(strcmp(buf, "must survive") == 0);
}
static void test_aborted_snapshot_preserves_previous_file(const char *dir)
{
	char dst[256], tmp[320], buf[128];
	FILE *fp;
	snprintf(dst, sizeof(dst), "%s/static_ip.num", dir);
	assert(write_text(dst, "7") == 0);
	assert(networkmap_output_file_open(dst, tmp, sizeof(tmp), 0644, &fp) == 0);
	assert(fputs("99", fp) >= 0);
	networkmap_output_file_abort(fp, tmp);
	assert(access(tmp, F_OK) != 0);
	assert(read_text(dst, buf, sizeof(buf)) == 0);
	assert(strcmp(buf, "7") == 0);
}
static void test_failed_rename_removes_staging_file(const char *dir)
{
	char dst[256], tmp[320];
	FILE *fp;
	struct stat st;
	snprintf(dst, sizeof(dst), "%s/target_directory", dir);
	assert(mkdir(dst, 0700) == 0);
	assert(networkmap_output_file_open(dst, tmp, sizeof(tmp), 0644, &fp) == 0);
	assert(fputs("not published", fp) >= 0);
	assert(networkmap_output_file_publish(fp, tmp, dst) == -1);
	assert(access(tmp, F_OK) != 0);
	assert(stat(dst, &st) == 0 && S_ISDIR(st.st_mode));
	assert(rmdir(dst) == 0);
}
static void test_temp_path_bounds_are_checked(const char *dir)
{
	char dst[256], tmp[4];
	FILE *fp = NULL;
	snprintf(dst, sizeof(dst), "%s/too-long", dir);
	errno = 0;
	assert(networkmap_output_file_open(dst, tmp, sizeof(tmp), 0644, &fp) == -1);
	assert(errno == ENAMETOOLONG && fp == NULL);
}
static void test_snapshot_lock_status_rejects_unlocked_writes(void)
{
	/* Descriptor zero is valid; only negative descriptors mean lock failure. */
	assert(networkmap_output_file_lock_status(0, 0) == 0);
	assert(networkmap_output_file_lock_status(3, EBUSY) == 0);
	assert(networkmap_output_file_lock_status(-1, EACCES) == EACCES);
	assert(networkmap_output_file_lock_status(-1, 0) == EIO);
	assert(networkmap_output_file_lock_status(-2, -1) == EIO);
}

static void test_snapshot_publish_failure_remains_pending(void)
{
	assert(networkmap_output_file_publication_pending(0) == 0);
	assert(networkmap_output_file_publication_pending(-1) == 1);
	assert(networkmap_output_file_publication_pending(EIO) == 1);
}

static void test_snapshot_retry_restores_receive_cadence(void)
{
	assert(networkmap_output_file_receive_timeout_usec(1, 0) == 60000U);
	assert(networkmap_output_file_receive_timeout_usec(1, 1) == 2000000U);
	assert(networkmap_output_file_receive_timeout_usec(0, 0) == 2000000U);
	assert(networkmap_output_file_receive_timeout_usec(0, 1) == 2000000U);
}

int main(void)
{
	char dir_template[] = "/tmp/networkmap-output.XXXXXX";
	char *dir = mkdtemp(dir_template);
	char path[256];
	assert(dir != NULL);
	test_symlink_target_is_never_opened_or_truncated(dir);
	test_aborted_snapshot_preserves_previous_file(dir);
	test_failed_rename_removes_staging_file(dir);
	test_temp_path_bounds_are_checked(dir);
	test_snapshot_lock_status_rejects_unlocked_writes();
	test_snapshot_publish_failure_remains_pending();
	test_snapshot_retry_restores_receive_cadence();
	snprintf(path, sizeof(path), "%s/static_ip.inf", dir); unlink(path);
	snprintf(path, sizeof(path), "%s/static_ip.num", dir); unlink(path);
	snprintf(path, sizeof(path), "%s/sentinel", dir); unlink(path);
	assert(rmdir(dir) == 0);
	puts("networkmap static-IP snapshot locking, symlink and atomic-publication policy: PASS");
	return 0;
}
