#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static const char *backup_mkstemp_failure_path;
static int backup_mkstemp_failure_enabled;
static int dnsmasq_test_backup_mkstemp(char *path);
#define DNSMASQ_FILE_BACKUP_MKSTEMP(path) dnsmasq_test_backup_mkstemp(path)

static const char *backup_cleanup_failure_prefix;
static unsigned int backup_cleanup_failures_remaining;
static unsigned int backup_cleanup_failure_calls;
static int dnsmasq_test_backup_unlink(const char *path);
static int dnsmasq_test_snapshot_set_discard_retry(
	const char **destinations, char **backup_paths, size_t count);
#define DNSMASQ_FILE_SNAPSHOT_SET_DISCARD_RETRY(destinations, backup_paths, count) \
	dnsmasq_test_snapshot_set_discard_retry(destinations, backup_paths, count)

static int abort_close_call_count;
static int abort_close_fail_call;
static int abort_close_fail_errno;
static int dnsmasq_test_abort_close(FILE *fp);
#define DNSMASQ_FILE_ABORT_CLOSE(fp) dnsmasq_test_abort_close(fp)

/* Inject EINTR through the helper's narrow fsync seam, without linker wrapping. */
static int fsync_interrupt_call = -1;
static int fsync_interrupt_remaining;
static int fsync_fail_call = -1;
static int fsync_call_count;
static unsigned int directory_open_interrupt_remaining;
static unsigned int directory_open_call_count;
static int dnsmasq_test_open_directory(const char *path, int flags,
				       void *context);
#define DNSMASQ_FILE_DIRECTORY_OPEN dnsmasq_test_open_directory

static int
dnsmasq_test_fsync(int fd)
{
	fsync_call_count++;
	if (fsync_interrupt_remaining > 0) {
		fsync_interrupt_remaining--;
		errno = EINTR;
		return -1;
	}
	if (fsync_call_count == fsync_interrupt_call) {
		errno = EINTR;
		return -1;
	}
	if (fsync_call_count == fsync_fail_call) {
		errno = EIO;
		return -1;
	}
	return fsync(fd);
}

#define DNSMASQ_FILE_FSYNC(fd) dnsmasq_test_fsync(fd)
#include "dnsmasq_file.h"

static int
dnsmasq_test_backup_unlink(const char *path)
{
	if (backup_cleanup_failure_prefix &&
	    strncmp(path, backup_cleanup_failure_prefix,
		    strlen(backup_cleanup_failure_prefix)) == 0) {
		backup_cleanup_failure_calls++;
		if (backup_cleanup_failures_remaining > 0) {
			backup_cleanup_failures_remaining--;
			errno = EACCES;
			return -1;
		}
	}
	return unlink(path);
}

static int
dnsmasq_test_snapshot_set_discard_retry(
	const char **destinations, char **backup_paths, size_t count)
{
	return dnsmasq_file_snapshot_set_discard_retry_with_unlink(
		destinations, backup_paths, count, dnsmasq_test_backup_unlink);
}

static int
dnsmasq_test_abort_close(FILE *fp)
{
    int status = fclose(fp);

    abort_close_call_count++;
    if (abort_close_call_count == abort_close_fail_call) {
        errno = abort_close_fail_errno;
        return EOF;
    }
    return status;
}


static int
dnsmasq_test_open_directory(const char *path, int flags, void *context)
{
	(void)context;
	directory_open_call_count++;
	if (directory_open_interrupt_remaining > 0) {
		directory_open_interrupt_remaining--;
		errno = EINTR;
		return -1;
	}
	return open(path, flags);
}

static int
dnsmasq_test_backup_mkstemp(char *path)
{
	if (backup_mkstemp_failure_enabled) {
		strcpy(path, backup_mkstemp_failure_path);
		backup_mkstemp_failure_enabled = 0;
		errno = EEXIST;
		return -1;
	}
	return mkstemp(path);
}

static int discard_mock_result;
static int discard_mock_error;
static int discard_mock_calls;
static int discard_mock_eintr_count;
static const char *discard_mock_expected_path = "/tmp/dnsmasq-discard-test.stage";

static int
mock_discard_unlink(const char *path)
{
	assert(strcmp(path, discard_mock_expected_path) == 0);
	discard_mock_calls++;
	if (discard_mock_eintr_count > 0) {
		discard_mock_eintr_count--;
		errno = EINTR;
		return -1;
	}
	if (discard_mock_result != 0) {
		errno = discard_mock_error;
		return -1;
	}
	return 0;
}

static void
test_discard_preserves_path_when_unlink_fails(void)
{
	char stage[] = "/tmp/dnsmasq-discard-test.stage";

	discard_mock_result = -1;
	discard_mock_error = EACCES;
	discard_mock_calls = 0;
	errno = 0;
	assert(dnsmasq_file_discard_with_unlink(stage, mock_discard_unlink) == -1);
	assert(errno == EACCES);
	assert(strcmp(stage, "/tmp/dnsmasq-discard-test.stage") == 0);
	assert(discard_mock_calls == 1);

	/* A caller can retry because the failed unlink did not erase the path. */
	discard_mock_result = 0;
	assert(dnsmasq_file_discard_with_unlink(stage, mock_discard_unlink) == 0);
	assert(stage[0] == '\0');
	assert(discard_mock_calls == 2);

	/* ENOENT means the requested cleanup state already holds. */
	strcpy(stage, "/tmp/dnsmasq-discard-test.stage");
	discard_mock_result = -1;
	discard_mock_error = ENOENT;
	assert(dnsmasq_file_discard_with_unlink(stage, mock_discard_unlink) == 0);
	assert(stage[0] == '\0');
	assert(discard_mock_calls == 3);

	/* Rollback snapshot cleanup exposes the same retryable error contract. */
	strcpy(stage, "/tmp/dnsmasq-discard-test.stage");
	discard_mock_result = -1;
	discard_mock_error = EACCES;
	assert(dnsmasq_file_backup_discard_with_unlink(stage, mock_discard_unlink) == -1);
	assert(errno == EACCES);
	assert(strcmp(stage, "/tmp/dnsmasq-discard-test.stage") == 0);
	discard_mock_result = 0;
	assert(dnsmasq_file_backup_discard_with_unlink(stage, mock_discard_unlink) == 0);
	assert(stage[0] == '\0');

	strcpy(stage, "/tmp/dnsmasq-discard-test.stage");
	assert(dnsmasq_file_discard_with_unlink(stage, NULL) == -1);
	assert(errno == EINVAL);
	assert(strcmp(stage, "/tmp/dnsmasq-discard-test.stage") == 0);
}

static const char *snapshot_discard_mock_paths[3];
static unsigned int snapshot_discard_mock_failures[3];
static unsigned int snapshot_discard_mock_calls[3];

static int
mock_snapshot_discard_unlink(const char *path)
{
	size_t i;

	for (i = 0; i < 3; ++i) {
		if (strcmp(path, snapshot_discard_mock_paths[i]) == 0) {
			snapshot_discard_mock_calls[i]++;
			if (snapshot_discard_mock_failures[i] > 0) {
				snapshot_discard_mock_failures[i]--;
				errno = EACCES;
				return -1;
			}
			return 0;
		}
	}
	assert(0);
	errno = EINVAL;
	return -1;
}

static void
test_snapshot_set_discard_retries_transient_unlink(void)
{
	char first[] = "/tmp/dnsmasq-snapshot-cleanup-first.rollback";
	char second[] = "/tmp/dnsmasq-snapshot-cleanup-second.rollback";
	char third[] = "/tmp/dnsmasq-snapshot-cleanup-third.rollback";
	char *backups[3];
	const char *destinations[3];

	destinations[0] = "/tmp/dnsmasq-snapshot-cleanup-first";
	destinations[1] = "/tmp/dnsmasq-snapshot-cleanup-second";
	destinations[2] = "/tmp/dnsmasq-snapshot-cleanup-third";
	backups[0] = first;
	backups[1] = second;
	backups[2] = third;
	snapshot_discard_mock_paths[0] = first;
	snapshot_discard_mock_paths[1] = second;
	snapshot_discard_mock_paths[2] = third;
	memset(snapshot_discard_mock_failures, 0,
	       sizeof(snapshot_discard_mock_failures));
	memset(snapshot_discard_mock_calls, 0,
	       sizeof(snapshot_discard_mock_calls));

	/* One transient EACCES is retried, without re-unlinking completed members. */
	snapshot_discard_mock_failures[1] = 1;
	assert(dnsmasq_file_snapshot_set_discard_retry_with_unlink(
		destinations, backups, 3, mock_snapshot_discard_unlink) == 0);
	assert(first[0] == '\0' && second[0] == '\0' && third[0] == '\0');
	assert(snapshot_discard_mock_calls[0] == 1);
	assert(snapshot_discard_mock_calls[1] == 2);
	assert(snapshot_discard_mock_calls[2] == 1);

	/* Persistent failure preserves only the failed member for a later retry. */
	strcpy(first, "/tmp/dnsmasq-snapshot-cleanup-first.rollback");
	strcpy(second, "/tmp/dnsmasq-snapshot-cleanup-second.rollback");
	strcpy(third, "/tmp/dnsmasq-snapshot-cleanup-third.rollback");
	memset(snapshot_discard_mock_calls, 0,
	       sizeof(snapshot_discard_mock_calls));
	snapshot_discard_mock_failures[1] = 2;
	errno = 0;
	assert(dnsmasq_file_snapshot_set_discard_retry_with_unlink(
		destinations, backups, 3, mock_snapshot_discard_unlink) == -1);
	assert(errno == EACCES);
	assert(first[0] == '\0' && second[0] != '\0' && third[0] == '\0');
	assert(snapshot_discard_mock_calls[0] == 1);
	assert(snapshot_discard_mock_calls[1] == 2);
	assert(snapshot_discard_mock_calls[2] == 1);

	snapshot_discard_mock_failures[1] = 0;
	assert(dnsmasq_file_snapshot_set_discard_retry_with_unlink(
		destinations, backups, 3, mock_snapshot_discard_unlink) == 0);
	assert(second[0] == '\0');
}

static FILE *
mock_fdopen_failure(int fd, const char *mode)
{
	(void)fd;
	(void)mode;
	errno = ENOMEM;
	return NULL;
}

static void
test_open_failure_retains_path_for_retry(const char *directory)
{
	char stage[256];

	assert(snprintf(stage, sizeof(stage), "%s/fdopen-fail.XXXXXX", directory) > 0);
	discard_mock_expected_path = stage;
	discard_mock_result = -1;
	discard_mock_error = EACCES;
	discard_mock_eintr_count = 0;
	discard_mock_calls = 0;
	errno = 0;
	assert(dnsmasq_file_open_with_ops(stage, mock_fdopen_failure, close,
					 mock_discard_unlink) == NULL);
	assert(errno == ENOMEM);
	assert(stage[0] != '\0');
	assert(access(stage, F_OK) == 0);
	assert(discard_mock_calls == 1);

	/* A later caller retry has the original unique pathname. */
	assert(dnsmasq_file_discard(stage) == 0);
	assert(stage[0] == '\0');
	assert(access(stage, F_OK) != 0);
	discard_mock_expected_path = "/tmp/dnsmasq-discard-test.stage";
}

static void
test_discard_retries_interrupted_unlink(void)
{
	char stage[] = "/tmp/dnsmasq-discard-test.stage";

	discard_mock_result = 0;
	discard_mock_eintr_count = 1;
	discard_mock_calls = 0;
	assert(dnsmasq_file_discard_with_unlink(stage, mock_discard_unlink) == 0);
	assert(stage[0] == '\0');
	assert(discard_mock_calls == 2);

	/* Persistent EINTR is bounded and retains the pathname for a later retry. */
	strcpy(stage, discard_mock_expected_path);
	discard_mock_eintr_count = RC_IO_MAX_EINTR_RETRIES + 1;
	discard_mock_calls = 0;
	errno = 0;
	assert(dnsmasq_file_discard_with_unlink(stage, mock_discard_unlink) == -1);
	assert(errno == EINTR);
	assert(strcmp(stage, discard_mock_expected_path) == 0);
	assert(discard_mock_calls == RC_IO_MAX_EINTR_RETRIES + 1);
	discard_mock_eintr_count = 0;
}

static void
read_exact(const char *path, const char *expected)
{
	char buf[128];
	FILE *fp = fopen(path, "r");
	assert(fp != NULL);
	assert(fgets(buf, sizeof(buf), fp) != NULL);
	assert(strcmp(buf, expected) == 0);
	assert(fclose(fp) == 0);
}



static void
test_publish_rejects_persistent_fsync_eintr(const char *directory,
					    const char *destination)
{
	char stage[256], staged_path[256];
	FILE *fp;

	assert(snprintf(stage, sizeof(stage), "%s/persistent-fsync.XXXXXX",
			directory) > 0);
	fp = dnsmasq_file_open(stage);
	assert(fp != NULL);
	assert(snprintf(staged_path, sizeof(staged_path), "%s", stage) > 0);
	assert(fputs("must-not-publish\n", fp) >= 0);

	fsync_call_count = 0;
	fsync_interrupt_call = -1;
	fsync_interrupt_remaining = RC_IO_MAX_EINTR_RETRIES + 1;
	errno = 0;
	assert(dnsmasq_file_publish(fp, stage, destination, 0644) == -1);
	assert(errno == EINTR);
	assert(fsync_call_count == RC_IO_MAX_EINTR_RETRIES + 1);
	assert(stage[0] == '\0');
	assert(access(staged_path, F_OK) != 0 && errno == ENOENT);
	fsync_interrupt_remaining = 0;
	read_exact(destination, "server=/example.test/192.0.2.53\n");
}


static int
mock_publish_after_rename_failure(FILE *fp, char *path,
				  const char *destination, mode_t mode,
				  int *rename_completed)
{
	int saved_errno;

	if (rename_completed)
		*rename_completed = 0;
	if (!fp || !path || !destination) {
		if (fp)
			(void)fclose(fp);
		errno = EINVAL;
		return -1;
	}
	if (fflush(fp) != 0 || ferror(fp) ||
	    (mode != DNSMASQ_FILE_PRESERVE_MODE &&
	     fchmod(fileno(fp), mode) != 0)) {
		saved_errno = errno ? errno : EIO;
		(void)fclose(fp);
		(void)dnsmasq_file_discard(path);
		errno = saved_errno;
		return -1;
	}
	if (fclose(fp) != 0) {
		saved_errno = errno ? errno : EIO;
		(void)dnsmasq_file_discard(path);
		errno = saved_errno;
		return -1;
	}
	if (rename(path, destination) != 0) {
		saved_errno = errno ? errno : EIO;
		(void)dnsmasq_file_discard(path);
		errno = saved_errno;
		return -1;
	}
	path[0] = '\0';
	if (rename_completed)
		*rename_completed = 1;
	errno = EIO;
	return -1;
}

static int mock_publish_call_count;
static int mock_publish_fail_call;
static int mock_publish_inject_rollback_fsync_failure;

static int
mock_publish_failure_after_selected_rename(FILE *fp, char *path,
                                            const char *destination,
                                            mode_t mode, int *rename_completed)
{
    int status;

    mock_publish_call_count++;
    status = dnsmasq_file_publish_internal(fp, path, destination, mode,
                                           rename_completed);
    if (status != 0)
        return status;
    if (mock_publish_call_count == mock_publish_fail_call) {
        if (mock_publish_inject_rollback_fsync_failure) {
            mock_publish_inject_rollback_fsync_failure = 0;
            fsync_fail_call = fsync_call_count + 1;
        }
        errno = EIO;
        return -1;
    }
    return 0;
}

static void
test_backup_mkstemp_failure_does_not_unlink_collision(void)
{
	char directory[] = "/tmp/dnsmasq-backup-mkstemp.XXXXXX";
	char destination[256], stage[320], created_stage[320];
	char backup[320], collision[256];
	FILE *fp;
	int recovery_status = -1;

	assert(mkdtemp(directory) != NULL);
	assert(snprintf(destination, sizeof(destination),
			"%s/destination", directory) > 0);
	assert(snprintf(stage, sizeof(stage),
			"%s/stage.XXXXXX", directory) > 0);
	assert(snprintf(backup, sizeof(backup),
			"%s/backup.XXXXXX", directory) > 0);
	assert(snprintf(collision, sizeof(collision),
			"%s/collision", directory) > 0);

	fp = fopen(destination, "w");
	assert(fp != NULL && fputs("old-dnsmasq\n", fp) >= 0);
	assert(fclose(fp) == 0);
	fp = fopen(collision, "w");
	assert(fp != NULL && fputs("preserve-collision-target\n", fp) >= 0);
	assert(fclose(fp) == 0);
	fp = dnsmasq_file_open(stage);
	assert(fp != NULL && fputs("new-dnsmasq\n", fp) >= 0);
	strcpy(created_stage, stage);

	backup_mkstemp_failure_path = collision;
	backup_mkstemp_failure_enabled = 1;
	errno = 0;
	assert(dnsmasq_file_publish_with_rollback_ops(
		fp, stage, destination, backup, 0644, &recovery_status,
		mock_publish_after_rename_failure) == -1);
	assert(errno == EEXIST);
	assert(backup_mkstemp_failure_enabled == 0);
	assert(recovery_status == 0);
	assert(stage[0] == '\0' && backup[0] == '\0');
	assert(access(created_stage, F_OK) != 0 && errno == ENOENT);
	read_exact(destination, "old-dnsmasq\n");
	read_exact(collision, "preserve-collision-target\n");

	assert(unlink(destination) == 0);
	assert(unlink(collision) == 0);
	assert(rmdir(directory) == 0);
}

static void
test_publish_failure_after_rename_restores_destination(const char *directory)
{
	char destination[256], stage[320], backup[320];
	char absent_destination[256], absent_stage[320], absent_backup[320];
	FILE *fp;
	int recovery_status = -1;

	assert(snprintf(destination, sizeof(destination),
			"%s/rollback-resolver", directory) > 0);
	assert(snprintf(stage, sizeof(stage),
			"%s/rollback-resolver.stage.XXXXXX", directory) > 0);
	assert(snprintf(backup, sizeof(backup),
			"%s/rollback-resolver.backup.XXXXXX", directory) > 0);
	fp = fopen(destination, "w");
	assert(fp != NULL && fputs("old-resolver\n", fp) >= 0);
	assert(fclose(fp) == 0);
	fp = dnsmasq_file_open(stage);
	assert(fp != NULL && fputs("new-resolver\n", fp) >= 0);
	errno = 0;
	assert(dnsmasq_file_publish_with_rollback_ops(
		fp, stage, destination, backup, 0644, &recovery_status,
		mock_publish_after_rename_failure) == -1);
	assert(errno == EIO);
	assert(recovery_status == 0);
	assert(stage[0] == '\0' && backup[0] == '\0');
	read_exact(destination, "old-resolver\n");
	assert(unlink(destination) == 0);

	/* An originally absent destination must be removed after a late error. */
	assert(snprintf(absent_destination, sizeof(absent_destination),
			"%s/rollback-resolver-absent", directory) > 0);
	assert(snprintf(absent_stage, sizeof(absent_stage),
			"%s/rollback-resolver-absent.stage.XXXXXX", directory) > 0);
	assert(snprintf(absent_backup, sizeof(absent_backup),
			"%s/rollback-resolver-absent.backup.XXXXXX", directory) > 0);
	fp = dnsmasq_file_open(absent_stage);
	assert(fp != NULL && fputs("new-resolver\n", fp) >= 0);
	recovery_status = -1;
	assert(dnsmasq_file_publish_with_rollback_ops(
		fp, absent_stage, absent_destination, absent_backup, 0644,
		&recovery_status, mock_publish_after_rename_failure) == -1);
	assert(errno == EIO);
	assert(recovery_status == 0);
	assert(absent_stage[0] == '\0' && absent_backup[0] == '\0');
	assert(access(absent_destination, F_OK) != 0 && errno == ENOENT);
}

static void
replace_file_contents(const char *destination, const char *contents)
{
	char stage[320];
	FILE *fp;

	assert(snprintf(stage, sizeof(stage), "%s.stage.XXXXXX", destination) > 0);
	fp = dnsmasq_file_open(stage);
	assert(fp != NULL);
	assert(fputs(contents, fp) >= 0);
	assert(dnsmasq_file_publish(fp, stage, destination, 0644) == 0);
}

static void
test_snapshot_set_restore_and_commit(const char *directory)
{
	char first[256], second[256], third[256];
	char first_backup[320], second_backup[320], third_backup[320];
	char *backups[3];
	const char *destinations[3];
	unsigned char restore_states[3];
	FILE *fp;

	assert(snprintf(first, sizeof(first), "%s/snapshot-first", directory) > 0);
	assert(snprintf(second, sizeof(second), "%s/snapshot-second", directory) > 0);
	assert(snprintf(third, sizeof(third), "%s/snapshot-third", directory) > 0);
	assert(snprintf(first_backup, sizeof(first_backup),
			"%s/snapshot-first.rollback.XXXXXX", directory) > 0);
	assert(snprintf(second_backup, sizeof(second_backup),
			"%s/snapshot-second.rollback.XXXXXX", directory) > 0);
	assert(snprintf(third_backup, sizeof(third_backup),
			"%s/snapshot-third.rollback.XXXXXX", directory) > 0);
	destinations[0] = first;
	destinations[1] = second;
	destinations[2] = third;
	backups[0] = first_backup;
	backups[1] = second_backup;
	backups[2] = third_backup;

	fp = fopen(first, "w");
	assert(fp != NULL && fputs("old-first\n", fp) >= 0 && fclose(fp) == 0);
	fp = fopen(third, "w");
	assert(fp != NULL && fputs("old-third\n", fp) >= 0 && fclose(fp) == 0);

	/* Rollback restores both old files and removes a formerly absent output. */
	assert(dnsmasq_file_snapshot_set_create(destinations, backups,
					       restore_states, 3) == 0);
	assert(first_backup[0] != '\0' && second_backup[0] == '\0' &&
	       third_backup[0] != '\0');
	replace_file_contents(first, "new-first\n");
	replace_file_contents(second, "new-second\n");
	replace_file_contents(third, "new-third\n");
	assert(dnsmasq_file_snapshot_set_restore(destinations, backups,
					      restore_states, 3) == 0);
	read_exact(first, "old-first\n");
	read_exact(third, "old-third\n");
	assert(access(second, F_OK) != 0 && errno == ENOENT);
	assert(first_backup[0] == '\0' && second_backup[0] == '\0' &&
	       third_backup[0] == '\0');

	/* Restore the unique-name templates before taking the second snapshot. */
	assert(snprintf(first_backup, sizeof(first_backup),
			"%s/snapshot-first.rollback.XXXXXX", directory) > 0);
	assert(snprintf(second_backup, sizeof(second_backup),
			"%s/snapshot-second.rollback.XXXXXX", directory) > 0);
	assert(snprintf(third_backup, sizeof(third_backup),
			"%s/snapshot-third.rollback.XXXXXX", directory) > 0);

	/* Commit discards rollback links but retains every replacement file. */
	assert(dnsmasq_file_snapshot_set_create(destinations, backups,
					       restore_states, 3) == 0);
	replace_file_contents(first, "committed-first\n");
	replace_file_contents(second, "committed-second\n");
	replace_file_contents(third, "committed-third\n");
	assert(dnsmasq_file_snapshot_set_discard(destinations, backups, 3) == 0);
	assert(first_backup[0] == '\0' && second_backup[0] == '\0' &&
	       third_backup[0] == '\0');
	read_exact(first, "committed-first\n");
	read_exact(second, "committed-second\n");
	read_exact(third, "committed-third\n");

	assert(unlink(first) == 0 && unlink(second) == 0 && unlink(third) == 0);
}


static void
test_snapshot_set_supports_five_generated_outputs(const char *directory)
{
	char path_storage[5][256], backup_storage[5][320];
	char expected[32];
	char *backups[5];
	const char *destinations[5];
	unsigned char restore_states[5];
	FILE *fp;
	unsigned int i;

	for (i = 0; i < 5; ++i) {
		assert(snprintf(path_storage[i], sizeof(path_storage[i]),
				"%s/generated-output-%u", directory, i) > 0);
		assert(snprintf(backup_storage[i], sizeof(backup_storage[i]),
				"%s/generated-output-%u.rollback.XXXXXX",
				directory, i) > 0);
		destinations[i] = path_storage[i];
		backups[i] = backup_storage[i];
		fp = fopen(path_storage[i], "w");
		assert(fp != NULL);
		assert(fprintf(fp, "old-generation-%u\n", i) > 0);
		assert(fclose(fp) == 0);
	}

	assert(dnsmasq_file_snapshot_set_create(
		destinations, backups, restore_states, 5) == 0);
	for (i = 0; i < 5; ++i) {
		assert(backups[i][0] != '\0');
		replace_file_contents(path_storage[i], "new-generation\n");
	}
	assert(dnsmasq_file_snapshot_set_restore_retry(
		destinations, backups, restore_states, 5) == 0);
	for (i = 0; i < 5; ++i) {
		assert(backups[i][0] == '\0');
		assert(snprintf(expected, sizeof(expected),
				"old-generation-%u\n", i) > 0);
		read_exact(path_storage[i], expected);
		assert(unlink(path_storage[i]) == 0);
		assert(restore_states[i] == DNSMASQ_FILE_SNAPSHOT_RESTORE_COMPLETE);
	}
}


static void
test_snapshot_set_restore_retry_recovers_transient_sync_failure(const char *directory)
{
	char first[256], second[256], third[256];
	char first_backup[320], second_backup[320], third_backup[320];
	char *backups[3];
	const char *destinations[3];
	unsigned char restore_states[3];

	assert(snprintf(first, sizeof(first), "%s/auto-retry-first", directory) > 0);
	assert(snprintf(second, sizeof(second), "%s/auto-retry-second", directory) > 0);
	assert(snprintf(third, sizeof(third), "%s/auto-retry-third", directory) > 0);
	assert(snprintf(first_backup, sizeof(first_backup),
			"%s/auto-retry-first.rollback.XXXXXX", directory) > 0);
	assert(snprintf(second_backup, sizeof(second_backup),
			"%s/auto-retry-second.rollback.XXXXXX", directory) > 0);
	assert(snprintf(third_backup, sizeof(third_backup),
			"%s/auto-retry-third.rollback.XXXXXX", directory) > 0);

	destinations[0] = first;
	destinations[1] = second;
	destinations[2] = third;
	backups[0] = first_backup;
	backups[1] = second_backup;
	backups[2] = third_backup;

	{
		FILE *fp = fopen(first, "w");
		assert(fp != NULL && fputs("old-first\\n", fp) >= 0 && fclose(fp) == 0);
		fp = fopen(second, "w");
		assert(fp != NULL && fputs("old-second\\n", fp) >= 0 && fclose(fp) == 0);
		fp = fopen(third, "w");
		assert(fp != NULL && fputs("old-third\\n", fp) >= 0 && fclose(fp) == 0);
	}
	assert(dnsmasq_file_snapshot_set_create(
		destinations, backups, restore_states, 3) == 0);
	replace_file_contents(first, "new-first\\n");
	replace_file_contents(second, "new-second\\n");
	replace_file_contents(third, "new-third\\n");

	/* The first restore's directory sync fails once; the retry must finish it. */
	fsync_fail_call = fsync_call_count + 1;
	assert(dnsmasq_file_snapshot_set_restore_retry(
		destinations, backups, restore_states, 3) == 0);
	fsync_fail_call = -1;
	assert(restore_states[0] == DNSMASQ_FILE_SNAPSHOT_RESTORE_COMPLETE);
	assert(restore_states[1] == DNSMASQ_FILE_SNAPSHOT_RESTORE_COMPLETE);
	assert(restore_states[2] == DNSMASQ_FILE_SNAPSHOT_RESTORE_COMPLETE);
	read_exact(first, "old-first\\n");
	read_exact(second, "old-second\\n");
	read_exact(third, "old-third\\n");

	assert(unlink(first) == 0);
	assert(unlink(second) == 0);
	assert(unlink(third) == 0);
}

static void
test_snapshot_set_restore_retry_preserves_completed_paths(const char *directory)
{
	char first[256], second[256], third[256];
	char first_backup[320], second_backup[320], third_backup[320];
	char *backups[3];
	const char *destinations[3];
	unsigned char restore_states[3];
	FILE *fp;
	int status;

	assert(snprintf(first, sizeof(first), "%s/retry-first", directory) > 0);
	assert(snprintf(second, sizeof(second), "%s/retry-absent", directory) > 0);
	assert(snprintf(third, sizeof(third), "%s/retry-third", directory) > 0);
	assert(snprintf(first_backup, sizeof(first_backup),
			"%s/retry-first.rollback.XXXXXX", directory) > 0);
	assert(snprintf(second_backup, sizeof(second_backup),
			"%s/retry-absent.rollback.XXXXXX", directory) > 0);
	assert(snprintf(third_backup, sizeof(third_backup),
			"%s/retry-third.rollback.XXXXXX", directory) > 0);

	destinations[0] = first;
	destinations[1] = second;
	destinations[2] = third;
	backups[0] = first_backup;
	backups[1] = second_backup;
	backups[2] = third_backup;

	fp = fopen(first, "w");
	assert(fp != NULL && fputs("old-first\n", fp) >= 0 && fclose(fp) == 0);
	fp = fopen(third, "w");
	assert(fp != NULL && fputs("old-third\n", fp) >= 0 && fclose(fp) == 0);

	/* The middle destination did not exist when the rollback set was taken. */
	assert(dnsmasq_file_snapshot_set_create(
		destinations, backups, restore_states, 3) == 0);
	assert(restore_states[0] == DNSMASQ_FILE_SNAPSHOT_RESTORE_BACKUP_PENDING);
	assert(restore_states[1] == DNSMASQ_FILE_SNAPSHOT_RESTORE_ABSENT_PENDING);
	assert(restore_states[2] == DNSMASQ_FILE_SNAPSHOT_RESTORE_BACKUP_PENDING);

	replace_file_contents(first, "new-first\n");
	replace_file_contents(second, "new-absent\n");
	replace_file_contents(third, "new-third\n");

	/*
	 * Reverse-order restore renames the third file, then its directory fsync
	 * fails. The helper must still restore the absent middle path and first file.
	 */
	fsync_fail_call = fsync_call_count + 1;
	errno = 0;
	status = dnsmasq_file_snapshot_set_restore(
		destinations, backups, restore_states, 3);
	fsync_fail_call = -1;
	assert(status == -1 && errno == EIO);
	assert(restore_states[2] ==
	       DNSMASQ_FILE_SNAPSHOT_RESTORE_BACKUP_SYNC_PENDING);
	assert(restore_states[1] == DNSMASQ_FILE_SNAPSHOT_RESTORE_COMPLETE);
	assert(restore_states[0] == DNSMASQ_FILE_SNAPSHOT_RESTORE_COMPLETE);
	read_exact(first, "old-first\n");
	read_exact(third, "old-third\n");
	assert(access(second, F_OK) != 0 && errno == ENOENT);

	/*
	 * A later retry must only repeat the pending sync, not unlink the files
	 * already restored or a path that was originally absent.
	 */
	fp = fopen(second, "w");
	assert(fp != NULL && fputs("created-after-restore\n", fp) >= 0);
	assert(fclose(fp) == 0);
	assert(dnsmasq_file_snapshot_set_restore(
		destinations, backups, restore_states, 3) == 0);
	assert(restore_states[0] == DNSMASQ_FILE_SNAPSHOT_RESTORE_COMPLETE);
	assert(restore_states[1] == DNSMASQ_FILE_SNAPSHOT_RESTORE_COMPLETE);
	assert(restore_states[2] == DNSMASQ_FILE_SNAPSHOT_RESTORE_COMPLETE);
	read_exact(first, "old-first\n");
	read_exact(third, "old-third\n");
	read_exact(second, "created-after-restore\n");

	assert(unlink(first) == 0);
	assert(unlink(second) == 0);
	assert(unlink(third) == 0);
}

static int
test_xupnpd_pair_preserves_modes_and_rolls_back(void)
{
	char directory[] = "/tmp/dnsmasq-pair-XXXXXX";
	char first[160], second[160];
	char first_stage[192], second_stage[192];
	char first_backup[224], second_backup[224];
	FILE *first_fp, *second_fp;
	struct stat st;

	assert(mkdtemp(directory) != NULL);
	assert(snprintf(first, sizeof(first), "%s/common.lua", directory) > 0);
	assert(snprintf(second, sizeof(second), "%s/xupnpd.lua", directory) > 0);

	/* A successful pair commit preserves both destination modes. */
	first_fp = fopen(first, "w");
	assert(first_fp != NULL && fputs("old-common\n", first_fp) >= 0);
	assert(fclose(first_fp) == 0);
	second_fp = fopen(second, "w");
	assert(second_fp != NULL && fputs("old-runtime\n", second_fp) >= 0);
	assert(fclose(second_fp) == 0);
	assert(chmod(first, 0600) == 0 && chmod(second, 0640) == 0);

	assert(snprintf(first_stage, sizeof(first_stage), "%s/common.stage.XXXXXX", directory) > 0);
	assert(snprintf(second_stage, sizeof(second_stage), "%s/runtime.stage.XXXXXX", directory) > 0);
	assert(snprintf(first_backup, sizeof(first_backup), "%s/common.rollback.XXXXXX", directory) > 0);
	assert(snprintf(second_backup, sizeof(second_backup), "%s/runtime.rollback.XXXXXX", directory) > 0);
	first_fp = dnsmasq_file_open(first_stage);
	second_fp = dnsmasq_file_open(second_stage);
	assert(first_fp != NULL && second_fp != NULL);
	assert(fchmod(fileno(first_fp), 0600) == 0);
	assert(fchmod(fileno(second_fp), 0640) == 0);
	assert(fputs("new-common\n", first_fp) >= 0);
	assert(fputs("new-runtime\n", second_fp) >= 0);
	assert(dnsmasq_file_publish_pair(first_fp, first_stage, first, first_backup,
					 second_fp, second_stage, second, second_backup,
					 DNSMASQ_FILE_PRESERVE_MODE) == 0);
	read_exact(first, "new-common\n");
	read_exact(second, "new-runtime\n");
	assert(stat(first, &st) == 0 && (st.st_mode & 0777) == 0600);
	assert(stat(second, &st) == 0 && (st.st_mode & 0777) == 0640);
	assert(first_stage[0] == '\0' && second_stage[0] == '\0');
	assert(first_backup[0] == '\0' && second_backup[0] == '\0');

	/* A real second rename failure must restore both old files and modes. */
	first_fp = fopen(first, "w");
	assert(first_fp != NULL && fputs("rollback-common\n", first_fp) >= 0);
	assert(fclose(first_fp) == 0);
	second_fp = fopen(second, "w");
	assert(second_fp != NULL && fputs("rollback-runtime\n", second_fp) >= 0);
	assert(fclose(second_fp) == 0);
	assert(chmod(first, 0600) == 0 && chmod(second, 0640) == 0);

	assert(snprintf(first_stage, sizeof(first_stage), "%s/common.rollback-stage.XXXXXX", directory) > 0);
	assert(snprintf(second_stage, sizeof(second_stage), "%s/runtime.rollback-stage.XXXXXX", directory) > 0);
	assert(snprintf(first_backup, sizeof(first_backup), "%s/common.rollback.XXXXXX", directory) > 0);
	assert(snprintf(second_backup, sizeof(second_backup), "%s/runtime.rollback.XXXXXX", directory) > 0);
	first_fp = dnsmasq_file_open(first_stage);
	second_fp = dnsmasq_file_open(second_stage);
	assert(first_fp != NULL && second_fp != NULL);
	assert(fchmod(fileno(first_fp), 0600) == 0);
	assert(fchmod(fileno(second_fp), 0640) == 0);
	assert(fputs("not-committed-common\n", first_fp) >= 0);
	assert(fputs("not-committed-runtime\n", second_fp) >= 0);
	assert(unlink(second_stage) == 0);
	errno = 0;
	assert(dnsmasq_file_publish_pair(first_fp, first_stage, first, first_backup,
					 second_fp, second_stage, second, second_backup,
					 DNSMASQ_FILE_PRESERVE_MODE) == -1);
	assert(errno == ENOENT);
	read_exact(first, "rollback-common\n");
	read_exact(second, "rollback-runtime\n");
	assert(stat(first, &st) == 0 && (st.st_mode & 0777) == 0600);
	assert(stat(second, &st) == 0 && (st.st_mode & 0777) == 0640);
	assert(first_stage[0] == '\0' && second_stage[0] == '\0');
	assert(first_backup[0] == '\0' && second_backup[0] == '\0');

	assert(unlink(first) == 0 && unlink(second) == 0);
	assert(rmdir(directory) == 0);
	return 0;
}

static void
test_xupnpd_pair_reports_post_commit_backup_cleanup_failure(void)
{
	char directory[] = "/tmp/dnsmasq-pair-cleanup-XXXXXX";
	char first[192], second[192], first_stage[224], second_stage[224];
	char first_backup[256], second_backup[256], failure_prefix[256];
	FILE *first_fp, *second_fp;
	int cleanup_status = 0;

	assert(mkdtemp(directory) != NULL);
	assert(snprintf(first, sizeof(first), "%s/common.lua", directory) > 0);
	assert(snprintf(second, sizeof(second), "%s/xupnpd.lua", directory) > 0);
	assert(snprintf(first_stage, sizeof(first_stage),
			"%s/common.stage.XXXXXX", directory) > 0);
	assert(snprintf(second_stage, sizeof(second_stage),
			"%s/runtime.stage.XXXXXX", directory) > 0);
	assert(snprintf(first_backup, sizeof(first_backup),
			"%s/common.rollback.XXXXXX", directory) > 0);
	assert(snprintf(second_backup, sizeof(second_backup),
			"%s/runtime.rollback.XXXXXX", directory) > 0);
	assert(snprintf(failure_prefix, sizeof(failure_prefix),
			"%s/common.rollback.", directory) > 0);

	first_fp = fopen(first, "w");
	assert(first_fp != NULL && fputs("old-common\n", first_fp) >= 0);
	assert(fclose(first_fp) == 0);
	second_fp = fopen(second, "w");
	assert(second_fp != NULL && fputs("old-runtime\n", second_fp) >= 0);
	assert(fclose(second_fp) == 0);

	first_fp = dnsmasq_file_open(first_stage);
	second_fp = dnsmasq_file_open(second_stage);
	assert(first_fp != NULL && second_fp != NULL);
	assert(fputs("new-common\n", first_fp) >= 0);
	assert(fputs("new-runtime\n", second_fp) >= 0);

	backup_cleanup_failure_prefix = failure_prefix;
	backup_cleanup_failures_remaining = DNSMASQ_FILE_SNAPSHOT_SET_DISCARD_ATTEMPTS;
	backup_cleanup_failure_calls = 0;
	assert(dnsmasq_file_publish_pair_with_cleanup_status(
		first_fp, first_stage, first, first_backup,
		second_fp, second_stage, second, second_backup,
		DNSMASQ_FILE_PRESERVE_MODE, &cleanup_status) == 0);

	/* Committed destinations stay successful; stale backup path is surfaced. */
	assert(cleanup_status == EACCES);
	assert(backup_cleanup_failure_calls == DNSMASQ_FILE_SNAPSHOT_SET_DISCARD_ATTEMPTS);
	assert(first_backup[0] != '\0' && second_backup[0] == '\0');
	assert(access(first_backup, F_OK) == 0);
	read_exact(first, "new-common\n");
	read_exact(second, "new-runtime\n");
	read_exact(first_backup, "old-common\n");
	assert(first_stage[0] == '\0' && second_stage[0] == '\0');

	backup_cleanup_failure_prefix = NULL;
	backup_cleanup_failures_remaining = 0;
	assert(unlink(first_backup) == 0);
	assert(unlink(first) == 0 && unlink(second) == 0);
	assert(rmdir(directory) == 0);
}

static void
test_dnsmasq_file_directory_sync_helpers(const char *directory)
{
	char regular[256], directory_link[256], linked_child[320];
	char missing_child[320];
	FILE *fp;

	directory_open_call_count = 0;
	directory_open_interrupt_remaining = 1;
	assert(dnsmasq_file_sync_directory(directory) == 0);
	assert(directory_open_call_count == 2);
	directory_open_interrupt_remaining = 0;

	directory_open_call_count = 0;
	directory_open_interrupt_remaining = RC_IO_MAX_EINTR_RETRIES + 1;
	errno = 0;
	assert(dnsmasq_file_sync_directory(directory) == -1);
	assert(errno == EINTR);
	assert(directory_open_call_count == RC_IO_MAX_EINTR_RETRIES + 1);
	directory_open_interrupt_remaining = 0;

	fsync_call_count = 0;
	fsync_interrupt_call = 1;
	assert(dnsmasq_file_sync_directory(directory) == 0);
	assert(fsync_call_count == 2);
	fsync_interrupt_call = -1;

	/* A continuing signal storm must stop after the shared retry budget. */
	fsync_call_count = 0;
	fsync_interrupt_remaining = RC_IO_MAX_EINTR_RETRIES + 1;
	errno = 0;
	assert(dnsmasq_file_sync_directory(directory) == -1);
	assert(errno == EINTR);
	assert(fsync_call_count == RC_IO_MAX_EINTR_RETRIES + 1);
	fsync_interrupt_remaining = 0;

	assert(dnsmasq_file_sync_parent(directory) == 0);

	assert(snprintf(regular, sizeof(regular), "%s/sync-file", directory) > 0);
	fp = fopen(regular, "w");
	assert(fp != NULL);
	assert(fputs("sync-parent\n", fp) >= 0);
	assert(fclose(fp) == 0);
	assert(dnsmasq_file_sync_parent(regular) == 0);
	errno = 0;
	assert(dnsmasq_file_sync_directory(regular) == -1);
	assert(errno == ENOTDIR || errno == EINVAL);

	assert(snprintf(directory_link, sizeof(directory_link),
			"%s/sync-directory-link", directory) > 0);
	assert(symlink(directory, directory_link) == 0);
	assert(snprintf(linked_child, sizeof(linked_child),
			"%s/child", directory_link) > 0);
	errno = 0;
	assert(dnsmasq_file_sync_parent(linked_child) == -1);
	assert(errno == ELOOP || errno == ENOTDIR);

	assert(snprintf(missing_child, sizeof(missing_child),
			"%s/missing/child", directory) > 0);
	errno = 0;
	assert(dnsmasq_file_sync_parent(missing_child) == -1);
	assert(errno == ENOENT);

	assert(unlink(directory_link) == 0);
	assert(unlink(regular) == 0);
}

static void
test_publish_pair_first_rename_failure_restores_destination(const char *directory)
{
    char first[256], second[256], first_stage[320], second_stage[320];
    char first_backup[320], second_backup[320];
    FILE *first_fp, *second_fp;

    assert(snprintf(first, sizeof(first), "%s/pair-first-fsync", directory) > 0);
    assert(snprintf(second, sizeof(second), "%s/pair-second-fsync", directory) > 0);
    assert(snprintf(first_stage, sizeof(first_stage),
                    "%s/pair-first-stage.XXXXXX", directory) > 0);
    assert(snprintf(second_stage, sizeof(second_stage),
                    "%s/pair-second-stage.XXXXXX", directory) > 0);
    assert(snprintf(first_backup, sizeof(first_backup),
                    "%s/pair-first-backup.XXXXXX", directory) > 0);
    assert(snprintf(second_backup, sizeof(second_backup),
                    "%s/pair-second-backup.XXXXXX", directory) > 0);

    first_fp = fopen(first, "w");
    second_fp = fopen(second, "w");
    assert(first_fp != NULL && second_fp != NULL);
    assert(fputs("old-first\n", first_fp) >= 0 && fclose(first_fp) == 0);
    assert(fputs("old-second\n", second_fp) >= 0 && fclose(second_fp) == 0);

    first_fp = dnsmasq_file_open(first_stage);
    second_fp = dnsmasq_file_open(second_stage);
    assert(first_fp != NULL && second_fp != NULL);
    assert(fputs("new-first\n", first_fp) >= 0);
    assert(fputs("new-second\n", second_fp) >= 0);

    mock_publish_call_count = 0;
    mock_publish_fail_call = 1;
    errno = 0;
    assert(dnsmasq_file_publish_pair_with_ops(
        first_fp, first_stage, first, first_backup,
        second_fp, second_stage, second, second_backup, 0644,
        mock_publish_failure_after_selected_rename) == -1);
    assert(errno == EIO);
    read_exact(first, "old-first\n");
    read_exact(second, "old-second\n");
    assert(first_stage[0] == '\0' && second_stage[0] == '\0');
    assert(first_backup[0] == '\0' && second_backup[0] == '\0');

    assert(unlink(first) == 0 && unlink(second) == 0);
}

static void
test_publish_set_second_rename_failure_restores_all_published_paths(
    const char *directory)
{
    char first[256], second[256], third[256];
    char first_stage[320], second_stage[320], third_stage[320];
    char first_backup[320], second_backup[320], third_backup[320];
    FILE *staged_files[3];
    char *staged_paths[3];
    const char *destinations[3];
    char *backup_paths[3];
    FILE *fp;
    int fsync_calls_before;

    assert(snprintf(first, sizeof(first), "%s/set-first-fsync", directory) > 0);
    assert(snprintf(second, sizeof(second), "%s/set-second-fsync", directory) > 0);
    assert(snprintf(third, sizeof(third), "%s/set-third-fsync", directory) > 0);
    assert(snprintf(first_stage, sizeof(first_stage),
                    "%s/set-first-stage.XXXXXX", directory) > 0);
    assert(snprintf(second_stage, sizeof(second_stage),
                    "%s/set-second-stage.XXXXXX", directory) > 0);
    assert(snprintf(third_stage, sizeof(third_stage),
                    "%s/set-third-stage.XXXXXX", directory) > 0);
    assert(snprintf(first_backup, sizeof(first_backup),
                    "%s/set-first-backup.XXXXXX", directory) > 0);
    assert(snprintf(second_backup, sizeof(second_backup),
                    "%s/set-second-backup.XXXXXX", directory) > 0);
    assert(snprintf(third_backup, sizeof(third_backup),
                    "%s/set-third-backup.XXXXXX", directory) > 0);

    fp = fopen(first, "w");
    assert(fp != NULL && fputs("old-first\n", fp) >= 0 && fclose(fp) == 0);
    fp = fopen(second, "w");
    assert(fp != NULL && fputs("old-second\n", fp) >= 0 && fclose(fp) == 0);
    fp = fopen(third, "w");
    assert(fp != NULL && fputs("old-third\n", fp) >= 0 && fclose(fp) == 0);

    staged_files[0] = dnsmasq_file_open(first_stage);
    staged_files[1] = dnsmasq_file_open(second_stage);
    staged_files[2] = dnsmasq_file_open(third_stage);
    assert(staged_files[0] != NULL && staged_files[1] != NULL &&
           staged_files[2] != NULL);
    assert(fputs("new-first\n", staged_files[0]) >= 0);
    assert(fputs("new-second\n", staged_files[1]) >= 0);
    assert(fputs("new-third\n", staged_files[2]) >= 0);

    staged_paths[0] = first_stage;
    staged_paths[1] = second_stage;
    staged_paths[2] = third_stage;
    destinations[0] = first;
    destinations[1] = second;
    destinations[2] = third;
    backup_paths[0] = first_backup;
    backup_paths[1] = second_backup;
    backup_paths[2] = third_backup;

    mock_publish_call_count = 0;
    mock_publish_fail_call = 2;
    mock_publish_inject_rollback_fsync_failure = 1;
    fsync_calls_before = fsync_call_count;
    errno = 0;
    assert(dnsmasq_file_publish_set_with_ops(
        staged_files, staged_paths, destinations, backup_paths, 3, 0644,
        mock_publish_failure_after_selected_rename) == -1);
    fsync_fail_call = -1;
    assert(mock_publish_inject_rollback_fsync_failure == 0);
    assert(fsync_call_count == fsync_calls_before + 18);
    assert(errno == EIO);
    read_exact(first, "old-first\n");
    read_exact(second, "old-second\n");
    read_exact(third, "old-third\n");
    assert(first_stage[0] == '\0' && second_stage[0] == '\0' &&
           third_stage[0] == '\0');
    assert(first_backup[0] == '\0' && second_backup[0] == '\0' &&
           third_backup[0] == '\0');

    assert(unlink(first) == 0 && unlink(second) == 0 && unlink(third) == 0);
}

static void
test_publish_set_reports_unprocessed_stream_close_failure(const char *directory)
{
    char first[256], second[256];
    char first_stage[320], second_stage[320], second_created_stage[320];
    char first_backup[320], second_backup[320];
    FILE *staged_files[2];
    char *staged_paths[2];
    const char *destinations[2];
    char *backup_paths[2];
    int cleanup_status = 0;

    assert(snprintf(first, sizeof(first), "%s/publish-close-first", directory) > 0);
    assert(snprintf(second, sizeof(second), "%s/publish-close-second", directory) > 0);
    assert(snprintf(first_stage, sizeof(first_stage),
                    "%s/publish-close-first.XXXXXX", directory) > 0);
    assert(snprintf(second_stage, sizeof(second_stage),
                    "%s/publish-close-second.XXXXXX", directory) > 0);
    assert(snprintf(first_backup, sizeof(first_backup),
                    "%s/publish-close-first.rollback.XXXXXX", directory) > 0);
    assert(snprintf(second_backup, sizeof(second_backup),
                    "%s/publish-close-second.rollback.XXXXXX", directory) > 0);

    staged_files[0] = dnsmasq_file_open(first_stage);
    staged_files[1] = dnsmasq_file_open(second_stage);
    assert(staged_files[0] != NULL && staged_files[1] != NULL);
    assert(snprintf(second_created_stage, sizeof(second_created_stage),
                    "%s", second_stage) > 0);
    assert(fputs("new-first\n", staged_files[0]) >= 0);
    assert(fputs("new-second\n", staged_files[1]) >= 0);

    staged_paths[0] = first_stage;
    staged_paths[1] = second_stage;
    destinations[0] = first;
    destinations[1] = second;
    backup_paths[0] = first_backup;
    backup_paths[1] = second_backup;

    mock_publish_call_count = 0;
    mock_publish_fail_call = 1;
    mock_publish_inject_rollback_fsync_failure = 0;
    abort_close_call_count = 0;
    abort_close_fail_call = 1;
    abort_close_fail_errno = EACCES;
    errno = 0;
    assert(dnsmasq_file_publish_set_with_cleanup_status_ops(
        staged_files, staged_paths, destinations, backup_paths, 2, 0644,
        mock_publish_failure_after_selected_rename, &cleanup_status) == -1);
    abort_close_fail_call = 0;

    /* The primary publication error remains errno; close failure is separate. */
    assert(errno == EIO);
    assert(cleanup_status == EACCES);
    assert(abort_close_call_count == 1);
    assert(staged_files[0] == NULL && staged_files[1] == NULL);
    assert(first_stage[0] == '\0' && second_stage[0] == '\0');
    assert(first_backup[0] == '\0' && second_backup[0] == '\0');
    errno = 0;
    assert(access(first, F_OK) != 0 && errno == ENOENT);
    errno = 0;
    assert(access(second, F_OK) != 0 && errno == ENOENT);
    errno = 0;
    assert(access(second_created_stage, F_OK) != 0 && errno == ENOENT);
}

static void
test_publish_pair_reports_unprocessed_stream_close_failure(const char *directory)
{
    char first[256], second[256];
    char first_stage[320], second_stage[320], second_created_stage[320];
    char first_backup[320], second_backup[320];
    FILE *first_fp, *second_fp;
    int cleanup_status = 0;

    assert(snprintf(first, sizeof(first), "%s/publish-pair-close-first", directory) > 0);
    assert(snprintf(second, sizeof(second), "%s/publish-pair-close-second", directory) > 0);
    assert(snprintf(first_stage, sizeof(first_stage),
                    "%s/publish-pair-close-first.XXXXXX", directory) > 0);
    assert(snprintf(second_stage, sizeof(second_stage),
                    "%s/publish-pair-close-second.XXXXXX", directory) > 0);
    assert(snprintf(first_backup, sizeof(first_backup),
                    "%s/publish-pair-close-first.rollback.XXXXXX", directory) > 0);
    assert(snprintf(second_backup, sizeof(second_backup),
                    "%s/publish-pair-close-second.rollback.XXXXXX", directory) > 0);

    first_fp = dnsmasq_file_open(first_stage);
    second_fp = dnsmasq_file_open(second_stage);
    assert(first_fp != NULL && second_fp != NULL);
    assert(snprintf(second_created_stage, sizeof(second_created_stage),
                    "%s", second_stage) > 0);
    assert(fputs("new-first\n", first_fp) >= 0);
    assert(fputs("new-second\n", second_fp) >= 0);

    mock_publish_call_count = 0;
    mock_publish_fail_call = 1;
    mock_publish_inject_rollback_fsync_failure = 0;
    abort_close_call_count = 0;
    abort_close_fail_call = 1;
    abort_close_fail_errno = EACCES;
    errno = 0;
    assert(dnsmasq_file_publish_pair_with_cleanup_status_ops(
        first_fp, first_stage, first, first_backup,
        second_fp, second_stage, second, second_backup, 0644,
        mock_publish_failure_after_selected_rename, &cleanup_status) == -1);
    abort_close_fail_call = 0;

    assert(errno == EIO);
    assert(cleanup_status == EACCES);
    assert(abort_close_call_count == 1);
    assert(first_stage[0] == '\0' && second_stage[0] == '\0');
    assert(first_backup[0] == '\0' && second_backup[0] == '\0');
    errno = 0;
    assert(access(first, F_OK) != 0 && errno == ENOENT);
    errno = 0;
    assert(access(second, F_OK) != 0 && errno == ENOENT);
    errno = 0;
    assert(access(second_created_stage, F_OK) != 0 && errno == ENOENT);
}

int
main(void)
{
	assert(test_xupnpd_pair_preserves_modes_and_rolls_back() == 0);
	char directory[] = "/tmp/dnsmasq-file-test.XXXXXX";
	char sentinel[256], destination[256], template[256], staged[256];
	char fail_template[256], fail_path[256], rename_fail_template[256], rename_fail_path[256], lease_path[256];
	char config_destination[256], config_template[256];
	char config_fail_template[256], config_fail_path[256];
	char resolv_destination[256], resolv_same_template[256], resolv_diff_template[256];
	char resolv_symlink[256], resolv_link_template[256];
	char symlink_lease[256], hardlink_lease[256], fifo_lease[256], private_lease[256];
	char unsafe_read[256];
	char pair_first[256], pair_second[256], pair_bad_second[256], pair_sentinel[256];
	char pair_first_stage[256], pair_second_stage[256];
	char pair_first_backup[256], pair_second_backup[256];
	char pair_absent_first[256], pair_absent_stage[256], pair_absent_backup[256];
	char set_first[256], set_second[256], set_third[256], set_bad_third[256];
	char set_stage_one[256], set_stage_two[256], set_stage_three[256];
	char set_backup_one[256], set_backup_two[256], set_backup_three[256];
	char *set_stages[3], *set_backups[3];
	const char *set_destinations[3];
	FILE *set_files[3];
	struct stat pair_stat;
	FILE *fp, *pair_fp;
	struct stat st;
	int saved_errno;

	test_discard_preserves_path_when_unlink_fails();
	test_snapshot_set_discard_retries_transient_unlink();
	test_backup_mkstemp_failure_does_not_unlink_collision();

	test_xupnpd_pair_reports_post_commit_backup_cleanup_failure();

	assert(dnsmasq_valid_server_domain("example.com"));
	assert(dnsmasq_valid_server_domain("sub-domain.example.co"));
	assert(dnsmasq_valid_server_domain("router"));
	assert(dnsmasq_valid_server_domain("example.com."));
	assert(!dnsmasq_valid_server_domain(NULL));
	assert(!dnsmasq_valid_server_domain(""));
	assert(!dnsmasq_valid_server_domain(".example.com"));
	assert(!dnsmasq_valid_server_domain("example..com"));
	assert(!dnsmasq_valid_server_domain("-bad.example"));
	assert(!dnsmasq_valid_server_domain("bad-.example"));
	assert(!dnsmasq_valid_server_domain("bad domain"));
	assert(!dnsmasq_valid_server_domain("example.com/8.8.8.8"));
	assert(!dnsmasq_valid_server_domain("evil.example\nserver=//203.0.113.9#"));
	assert(!dnsmasq_valid_server_domain("evil.example\raddress=/blocked.test/127.0.0.1"));

	/* DNS-only and RA-only modes do not use the lease database. */
	assert(!dnsmasq_lease_file_required(0));
	assert(!dnsmasq_lease_file_required(DNSMASQ_DHCP_FEATURE_RA));
	assert(dnsmasq_lease_file_required(DNSMASQ_DHCP_FEATURE_LEASES));
	assert(dnsmasq_lease_file_required(DNSMASQ_DHCP_FEATURE_LEASES |
					 DNSMASQ_DHCP_FEATURE_RA));

	assert(mkdtemp(directory) != NULL);
	test_dnsmasq_file_directory_sync_helpers(directory);
	test_snapshot_set_restore_and_commit(directory);
	test_snapshot_set_supports_five_generated_outputs(directory);
	test_snapshot_set_restore_retry_preserves_completed_paths(directory);
	test_snapshot_set_restore_retry_recovers_transient_sync_failure(directory);
	test_publish_failure_after_rename_restores_destination(directory);
	test_publish_pair_first_rename_failure_restores_destination(directory);
	test_publish_set_second_rename_failure_restores_all_published_paths(directory);
	test_publish_set_reports_unprocessed_stream_close_failure(directory);
	test_publish_pair_reports_unprocessed_stream_close_failure(directory);
	test_open_failure_retains_path_for_retry(directory);
	test_discard_retries_interrupted_unlink();
	assert(snprintf(sentinel, sizeof(sentinel), "%s/sentinel", directory) > 0);
	assert(snprintf(destination, sizeof(destination), "%s/dnsmasq.servers", directory) > 0);
	assert(snprintf(template, sizeof(template), "%s/dnsmasq.servers.XXXXXX", directory) > 0);
	assert(snprintf(fail_template, sizeof(fail_template), "%s/failed.XXXXXX", directory) > 0);
	assert(snprintf(rename_fail_template, sizeof(rename_fail_template), "%s/rename-fail.XXXXXX", directory) > 0);
	assert(snprintf(lease_path, sizeof(lease_path), "%s/dnsmasq.leases", directory) > 0);
	assert(snprintf(symlink_lease, sizeof(symlink_lease), "%s/symlink.leases", directory) > 0);
	assert(snprintf(hardlink_lease, sizeof(hardlink_lease), "%s/hardlink.leases", directory) > 0);
	assert(snprintf(fifo_lease, sizeof(fifo_lease), "%s/fifo.leases", directory) > 0);
	assert(snprintf(private_lease, sizeof(private_lease), "%s/private.leases", directory) > 0);
	assert(snprintf(unsafe_read, sizeof(unsafe_read), "%s/unsafe-readable", directory) > 0);
	assert(snprintf(pair_first, sizeof(pair_first), "%s/pair.hostname", directory) > 0);
	assert(snprintf(pair_second, sizeof(pair_second), "%s/pair.hosts", directory) > 0);
	assert(snprintf(pair_bad_second, sizeof(pair_bad_second), "%s/missing/hosts", directory) > 0);
	assert(snprintf(pair_sentinel, sizeof(pair_sentinel), "%s/pair-sentinel", directory) > 0);
	assert(snprintf(pair_first_stage, sizeof(pair_first_stage), "%s/pair.hostname.XXXXXX", directory) > 0);
	assert(snprintf(pair_second_stage, sizeof(pair_second_stage), "%s/pair.hosts.XXXXXX", directory) > 0);
	assert(snprintf(pair_first_backup, sizeof(pair_first_backup), "%s/pair.hostname.rollback.XXXXXX", directory) > 0);
	assert(snprintf(pair_second_backup, sizeof(pair_second_backup), "%s/pair.hosts.rollback.XXXXXX", directory) > 0);
	assert(snprintf(pair_absent_first, sizeof(pair_absent_first), "%s/pair.absent", directory) > 0);
	assert(snprintf(pair_absent_stage, sizeof(pair_absent_stage), "%s/pair.absent.XXXXXX", directory) > 0);
	assert(snprintf(pair_absent_backup, sizeof(pair_absent_backup), "%s/pair.absent.rollback.XXXXXX", directory) > 0);
	assert(snprintf(set_first, sizeof(set_first), "%s/set-one", directory) > 0);
	assert(snprintf(set_second, sizeof(set_second), "%s/set-two", directory) > 0);
	assert(snprintf(set_third, sizeof(set_third), "%s/set-three", directory) > 0);
	assert(snprintf(set_bad_third, sizeof(set_bad_third), "%s/missing/set-three", directory) > 0);
	assert(snprintf(set_stage_one, sizeof(set_stage_one), "%s/set-one.XXXXXX", directory) > 0);
	assert(snprintf(set_stage_two, sizeof(set_stage_two), "%s/set-two.XXXXXX", directory) > 0);
	assert(snprintf(set_stage_three, sizeof(set_stage_three), "%s/set-three.XXXXXX", directory) > 0);
	assert(snprintf(set_backup_one, sizeof(set_backup_one), "%s/set-one.rollback.XXXXXX", directory) > 0);
	assert(snprintf(set_backup_two, sizeof(set_backup_two), "%s/set-two.rollback.XXXXXX", directory) > 0);
	assert(snprintf(set_backup_three, sizeof(set_backup_three), "%s/set-three.rollback.XXXXXX", directory) > 0);
	set_stages[0] = set_stage_one;
	set_stages[1] = set_stage_two;
	set_stages[2] = set_stage_three;
	set_backups[0] = set_backup_one;
	set_backups[1] = set_backup_two;
	set_backups[2] = set_backup_three;
	set_destinations[0] = set_first;
	set_destinations[1] = set_second;
	set_destinations[2] = set_third;
	assert(snprintf(config_destination, sizeof(config_destination), "%s/dnsmasq.conf", directory) > 0);
	assert(snprintf(config_template, sizeof(config_template), "%s/dnsmasq.conf.XXXXXX", directory) > 0);
	assert(snprintf(config_fail_template, sizeof(config_fail_template), "%s/dnsmasq.conf.failed.XXXXXX", directory) > 0);
	assert(snprintf(resolv_destination, sizeof(resolv_destination), "%s/resolv.conf", directory) > 0);
	assert(snprintf(resolv_same_template, sizeof(resolv_same_template), "%s/resolv.same.XXXXXX", directory) > 0);
	assert(snprintf(resolv_diff_template, sizeof(resolv_diff_template), "%s/resolv.diff.XXXXXX", directory) > 0);
	assert(snprintf(resolv_symlink, sizeof(resolv_symlink), "%s/resolv.link", directory) > 0);
	assert(snprintf(resolv_link_template, sizeof(resolv_link_template), "%s/resolv.link.XXXXXX", directory) > 0);

	fp = fopen(sentinel, "w");
	assert(fp != NULL);
	assert(fputs("preserve-me\n", fp) >= 0);
	assert(fclose(fp) == 0);
	assert(chmod(sentinel, 0644) == 0);

	/* Safe input is opened and checked on the file descriptor actually read. */
	fp = dnsmasq_file_open_safe_read(sentinel);
	assert(fp != NULL);
	{
		char line[32];
		assert(fgets(line, sizeof(line), fp) != NULL);
		assert(strcmp(line, "preserve-me\n") == 0);
	}
	assert(fclose(fp) == 0);

	/* Publishing over a planted symlink replaces the link, not its target. */
	assert(symlink(sentinel, destination) == 0);
	assert(dnsmasq_file_is_safe_regular(destination) == -1);
	fp = dnsmasq_file_open(template);
	assert(fp != NULL);
	assert(snprintf(staged, sizeof(staged), "%s", template) > 0);
	assert(stat(staged, &st) == 0);
	assert((st.st_mode & 0777) == 0600);
	assert(fputs("server=/example.test/192.0.2.53\n", fp) >= 0);
	fsync_call_count = 0;
	fsync_interrupt_call = 1;
	assert(dnsmasq_file_publish(fp, template, destination, 0644) == 0);
	assert(fsync_call_count == 4);
	fsync_interrupt_call = -1;
	assert(template[0] == '\0');
	assert(lstat(destination, &st) == 0 && S_ISREG(st.st_mode));
	assert(st.st_uid == geteuid() && st.st_nlink == 1);
	assert((st.st_mode & 0777) == 0644);
	assert(dnsmasq_file_is_safe_regular(destination) == 0);
	test_publish_rejects_persistent_fsync_eintr(directory, destination);
	assert(chmod(destination, 0666) == 0);
	assert(dnsmasq_file_is_safe_regular(destination) == -1);
	assert(chmod(destination, 0644) == 0);
	read_exact(destination, "server=/example.test/192.0.2.53\n");
	read_exact(sentinel, "preserve-me\n");

	/* Resolver comparison must distinguish equal/different content and reject links. */
	fp = fopen(resolv_destination, "w");
	assert(fp != NULL);
	assert(fputs("nameserver 127.0.0.1\n", fp) >= 0);
	assert(fclose(fp) == 0);
	assert(chmod(resolv_destination, 0644) == 0);
	fp = dnsmasq_file_open(resolv_same_template);
	assert(fp != NULL);
	assert(fputs("nameserver 127.0.0.1\n", fp) >= 0);
	assert(fflush(fp) == 0);
	assert(dnsmasq_file_contents_equal(resolv_destination, resolv_same_template) == 1);
	assert(fclose(fp) == 0);
	assert(dnsmasq_file_discard(resolv_same_template) == 0);

	fp = dnsmasq_file_open(resolv_diff_template);
	assert(fp != NULL);
	assert(fputs("nameserver 192.0.2.53\n", fp) >= 0);
	assert(fflush(fp) == 0);
	assert(dnsmasq_file_contents_equal(resolv_destination, resolv_diff_template) == 0);
	assert(fclose(fp) == 0);
	assert(dnsmasq_file_discard(resolv_diff_template) == 0);

	assert(symlink(sentinel, resolv_symlink) == 0);
	fp = dnsmasq_file_open(resolv_link_template);
	assert(fp != NULL);
	assert(fputs("preserve-me\n", fp) >= 0);
	assert(fflush(fp) == 0);
	assert(dnsmasq_file_contents_equal(resolv_symlink, resolv_link_template) == 0);
	assert(fclose(fp) == 0);
	assert(dnsmasq_file_discard(resolv_link_template) == 0);
	read_exact(sentinel, "preserve-me\n");

	/* Finalization errors retain errno, unlink staging and preserve old output. */
	fp = dnsmasq_file_open(fail_template);
	assert(fp != NULL);
	assert(snprintf(fail_path, sizeof(fail_path), "%s", fail_template) > 0);
	assert(fputs("partial\n", fp) >= 0);
	assert(close(fileno(fp)) == 0);
	errno = 0;
	assert(dnsmasq_file_publish(fp, fail_template, destination, 0644) == -1);
	saved_errno = errno;
	assert(saved_errno != 0);
	assert(fail_template[0] == '\0');
	assert(access(fail_path, F_OK) != 0 && errno == ENOENT);
	read_exact(destination, "server=/example.test/192.0.2.53\n");

	/* A rename failure must discard staging and preserve the last-good file. */
	fp = dnsmasq_file_open(rename_fail_template);
	assert(fp != NULL);
	assert(snprintf(rename_fail_path, sizeof(rename_fail_path), "%s", rename_fail_template) > 0);
	assert(fputs("replacement\n", fp) >= 0);
	errno = 0;
	assert(dnsmasq_file_publish(fp, rename_fail_template, directory, 0644) == -1);
	saved_errno = errno;
	assert(saved_errno != 0);
	assert(rename_fail_template[0] == '\0');
	assert(access(rename_fail_path, F_OK) != 0 && errno == ENOENT);
	read_exact(destination, "server=/example.test/192.0.2.53\n");

	/* The main service config is also staged and atomically published. */
	fp = fopen(config_destination, "w");
	assert(fp != NULL);
	assert(fputs("last-known-good\n", fp) >= 0);
	assert(fclose(fp) == 0);
	assert(chmod(config_destination, 0644) == 0);
	fp = dnsmasq_file_open(config_template);
	assert(fp != NULL);
	assert(fputs("generated-config\n", fp) >= 0);
	assert(dnsmasq_file_publish(fp, config_template, config_destination, 0644) == 0);
	read_exact(config_destination, "generated-config\n");
	assert(stat(config_destination, &st) == 0 && (st.st_mode & 0777) == 0644);

	/* A late flush/close error must preserve the previous service config. */
	fp = dnsmasq_file_open(config_fail_template);
	assert(fp != NULL);
	assert(snprintf(config_fail_path, sizeof(config_fail_path), "%s", config_fail_template) > 0);
	assert(fputs("partial-config\n", fp) >= 0);
	assert(close(fileno(fp)) == 0);
	errno = 0;
	assert(dnsmasq_file_publish(fp, config_fail_template, config_destination, 0644) == -1);
	saved_errno = errno;
	assert(saved_errno != 0);
	assert(config_fail_template[0] == '\0');
	assert(access(config_fail_path, F_OK) != 0 && errno == ENOENT);
	read_exact(config_destination, "generated-config\n");

	
	/* A failed second publish restores the original first destination. */
	fp = fopen(pair_first, "w");
	assert(fp != NULL && fputs("old-hostname\n", fp) >= 0 && fclose(fp) == 0);
	fp = dnsmasq_file_open(pair_first_stage);
	pair_fp = dnsmasq_file_open(pair_second_stage);
	assert(fp != NULL && pair_fp != NULL);
	assert(fputs("new-hostname\n", fp) >= 0 && fputs("new-hosts\n", pair_fp) >= 0);
	errno = 0;
	assert(dnsmasq_file_publish_pair(fp, pair_first_stage, pair_first, pair_first_backup,
					 pair_fp, pair_second_stage, pair_bad_second,
					 pair_second_backup, 0644) == -1);
	assert(errno == ENOENT);
	read_exact(pair_first, "old-hostname\n");
	assert(access(pair_bad_second, F_OK) != 0 && errno == ENOENT);
	assert(pair_first_stage[0] == '\0' && pair_second_stage[0] == '\0');
	assert(pair_first_backup[0] == '\0' && pair_second_backup[0] == '\0');

	/* An absent first destination is removed when second publication fails. */
	assert(snprintf(pair_absent_stage, sizeof(pair_absent_stage), "%s/pair.absent.XXXXXX", directory) > 0);
	assert(snprintf(pair_second_stage, sizeof(pair_second_stage), "%s/pair.hosts.fail.XXXXXX", directory) > 0);
	assert(snprintf(pair_absent_backup, sizeof(pair_absent_backup), "%s/pair.absent.rollback.XXXXXX", directory) > 0);
	assert(snprintf(pair_second_backup, sizeof(pair_second_backup), "%s/pair.hosts.fail.rollback.XXXXXX", directory) > 0);
	fp = dnsmasq_file_open(pair_absent_stage);
	pair_fp = dnsmasq_file_open(pair_second_stage);
	assert(fp != NULL && pair_fp != NULL);
	assert(fputs("new-absent\n", fp) >= 0 && fputs("new-hosts\n", pair_fp) >= 0);
	assert(dnsmasq_file_publish_pair(fp, pair_absent_stage, pair_absent_first,
					 pair_absent_backup, pair_fp, pair_second_stage,
					 pair_bad_second, pair_second_backup, 0644) == -1);
	assert(errno == ENOENT);
	assert(access(pair_absent_first, F_OK) != 0 && errno == ENOENT);
	assert(pair_absent_backup[0] == '\0' && pair_second_backup[0] == '\0');

	assert(unlink(pair_first) == 0);
	/* Restore the symlink entry itself, never its referenced target. */
	fp = fopen(pair_sentinel, "w");
	assert(fp != NULL && fputs("sentinel\n", fp) >= 0 && fclose(fp) == 0);
	assert(symlink(pair_sentinel, pair_first) == 0);
	assert(snprintf(pair_first_stage, sizeof(pair_first_stage), "%s/pair.hostname.XXXXXX", directory) > 0);
	assert(snprintf(pair_second_stage, sizeof(pair_second_stage), "%s/pair.hosts.symlink.XXXXXX", directory) > 0);
	assert(snprintf(pair_first_backup, sizeof(pair_first_backup), "%s/pair.hostname.rollback.XXXXXX", directory) > 0);
	assert(snprintf(pair_second_backup, sizeof(pair_second_backup), "%s/pair.hosts.symlink.rollback.XXXXXX", directory) > 0);
	fp = dnsmasq_file_open(pair_first_stage);
	pair_fp = dnsmasq_file_open(pair_second_stage);
	assert(fp != NULL && pair_fp != NULL);
	assert(fputs("new-hostname\n", fp) >= 0 && fputs("new-hosts\n", pair_fp) >= 0);
	assert(dnsmasq_file_publish_pair(fp, pair_first_stage, pair_first, pair_first_backup,
					 pair_fp, pair_second_stage, pair_bad_second,
					 pair_second_backup, 0644) == -1);
	assert(errno == ENOENT);
	assert(lstat(pair_first, &pair_stat) == 0 && S_ISLNK(pair_stat.st_mode));
	read_exact(pair_sentinel, "sentinel\n");
	assert(unlink(pair_first) == 0 && unlink(pair_sentinel) == 0);

	/* Successful publication replaces both files and removes snapshots. */
	fp = fopen(pair_first, "w");
	assert(fp != NULL && fputs("old-hostname\n", fp) >= 0 && fclose(fp) == 0);
	fp = fopen(pair_second, "w");
	assert(fp != NULL && fputs("old-hosts\n", fp) >= 0 && fclose(fp) == 0);
	assert(snprintf(pair_first_stage, sizeof(pair_first_stage), "%s/pair.hostname.XXXXXX", directory) > 0);
	assert(snprintf(pair_second_stage, sizeof(pair_second_stage), "%s/pair.hosts.XXXXXX", directory) > 0);
	assert(snprintf(pair_first_backup, sizeof(pair_first_backup), "%s/pair.hostname.rollback.XXXXXX", directory) > 0);
	assert(snprintf(pair_second_backup, sizeof(pair_second_backup), "%s/pair.hosts.rollback.XXXXXX", directory) > 0);
	fp = dnsmasq_file_open(pair_first_stage);
	pair_fp = dnsmasq_file_open(pair_second_stage);
	assert(fp != NULL && pair_fp != NULL);
	assert(fputs("committed-hostname\n", fp) >= 0 && fputs("committed-hosts\n", pair_fp) >= 0);
	assert(dnsmasq_file_publish_pair(fp, pair_first_stage, pair_first, pair_first_backup,
					 pair_fp, pair_second_stage, pair_second, pair_second_backup,
					 0644) == 0);
	assert(pair_first_backup[0] == '\0' && pair_second_backup[0] == '\0');
	read_exact(pair_first, "committed-hostname\n");
	read_exact(pair_second, "committed-hosts\n");
	assert(unlink(pair_first) == 0 && unlink(pair_second) == 0);


	/* A third rename failure rolls back both earlier replacements in reverse order. */
	fp = fopen(set_first, "w");
	assert(fp != NULL && fputs("old-one\n", fp) >= 0 && fclose(fp) == 0);
	fp = fopen(set_second, "w");
	assert(fp != NULL && fputs("old-two\n", fp) >= 0 && fclose(fp) == 0);
	set_destinations[2] = set_bad_third;
	set_files[0] = dnsmasq_file_open(set_stages[0]);
	set_files[1] = dnsmasq_file_open(set_stages[1]);
	set_files[2] = dnsmasq_file_open(set_stages[2]);
	assert(set_files[0] != NULL && set_files[1] != NULL && set_files[2] != NULL);
	assert(fputs("new-one\n", set_files[0]) >= 0);
	assert(fputs("new-two\n", set_files[1]) >= 0);
	assert(fputs("new-three\n", set_files[2]) >= 0);
	errno = 0;
	assert(dnsmasq_file_publish_set(set_files, set_stages, set_destinations,
					set_backups, 3, 0644) == -1);
	assert(errno == ENOENT);
	read_exact(set_first, "old-one\n");
	read_exact(set_second, "old-two\n");
	assert(access(set_bad_third, F_OK) != 0 && errno == ENOENT);
	assert(set_stage_one[0] == '\0' && set_stage_two[0] == '\0' && set_stage_three[0] == '\0');
	assert(set_backup_one[0] == '\0' && set_backup_two[0] == '\0' && set_backup_three[0] == '\0');

	/* The same helper commits all three complete outputs when every rename works. */
	set_destinations[2] = set_third;
	fp = fopen(set_third, "w");
	assert(fp != NULL && fputs("old-three\n", fp) >= 0 && fclose(fp) == 0);
	assert(snprintf(set_stage_one, sizeof(set_stage_one), "%s/set-one.XXXXXX", directory) > 0);
	assert(snprintf(set_stage_two, sizeof(set_stage_two), "%s/set-two.XXXXXX", directory) > 0);
	assert(snprintf(set_stage_three, sizeof(set_stage_three), "%s/set-three.XXXXXX", directory) > 0);
	assert(snprintf(set_backup_one, sizeof(set_backup_one), "%s/set-one.rollback.XXXXXX", directory) > 0);
	assert(snprintf(set_backup_two, sizeof(set_backup_two), "%s/set-two.rollback.XXXXXX", directory) > 0);
	assert(snprintf(set_backup_three, sizeof(set_backup_three), "%s/set-three.rollback.XXXXXX", directory) > 0);
	set_files[0] = dnsmasq_file_open(set_stages[0]);
	set_files[1] = dnsmasq_file_open(set_stages[1]);
	set_files[2] = dnsmasq_file_open(set_stages[2]);
	assert(set_files[0] != NULL && set_files[1] != NULL && set_files[2] != NULL);
	assert(fputs("commit-one\n", set_files[0]) >= 0);
	assert(fputs("commit-two\n", set_files[1]) >= 0);
	assert(fputs("commit-three\n", set_files[2]) >= 0);
	assert(dnsmasq_file_publish_set(set_files, set_stages, set_destinations,
					set_backups, 3, 0644) == 0);
	assert(set_stage_one[0] == '\0' && set_stage_two[0] == '\0' && set_stage_three[0] == '\0');
	assert(set_backup_one[0] == '\0' && set_backup_two[0] == '\0' && set_backup_three[0] == '\0');
	read_exact(set_first, "commit-one\n");
	read_exact(set_second, "commit-two\n");
	read_exact(set_third, "commit-three\n");
	assert(unlink(set_first) == 0 && unlink(set_second) == 0 && unlink(set_third) == 0);

/* Lease file initialization must reject a symlink without touching target. */
	assert(symlink(sentinel, symlink_lease) == 0);
	errno = 0;
	assert(dnsmasq_file_open_safe_read(symlink_lease) == NULL);
	assert(errno == ELOOP || errno == EMLINK || errno == EACCES);
	assert(dnsmasq_lease_file_ensure(symlink_lease) == -1);
	assert(lstat(symlink_lease, &st) == 0 && S_ISLNK(st.st_mode));
	read_exact(sentinel, "preserve-me\n");

	/* Existing regular lease files are preserved and normalized to safe mode. */
	fp = fopen(lease_path, "w");
	assert(fp != NULL);
	assert(fputs("lease-record\n", fp) >= 0);
	assert(fclose(fp) == 0);
	assert(chmod(lease_path, 0666) == 0);
	assert(dnsmasq_lease_file_ensure(lease_path) == 0);
	assert(stat(lease_path, &st) == 0 && S_ISREG(st.st_mode));
	assert(st.st_uid == geteuid() && st.st_nlink == 1);
	assert((st.st_mode & 0777) == 0644);
	read_exact(lease_path, "lease-record\n");

	/* A stricter pre-existing mode must not be widened during validation. */
	fp = fopen(private_lease, "w");
	assert(fp != NULL);
	assert(fputs("private-lease\n", fp) >= 0);
	assert(fclose(fp) == 0);
	assert(chmod(private_lease, 0600) == 0);
	assert(dnsmasq_lease_file_ensure(private_lease) == 0);
	assert(stat(private_lease, &st) == 0 && (st.st_mode & 0777) == 0600);
	read_exact(private_lease, "private-lease\n");

	fp = fopen(unsafe_read, "w");
	assert(fp != NULL);
	assert(fputs("untrusted\n", fp) >= 0);
	assert(fclose(fp) == 0);
	assert(chmod(unsafe_read, 0666) == 0);
	errno = 0;
	assert(dnsmasq_file_open_safe_read(unsafe_read) == NULL);
	assert(errno == EPERM);
	assert(chmod(unsafe_read, 0600) == 0);
	fp = dnsmasq_file_open_safe_read(unsafe_read);
	assert(fp != NULL);
	assert(fclose(fp) == 0);

	/* Do not chmod a hard-linked victim or block while opening a FIFO. */
	assert(link(sentinel, hardlink_lease) == 0);
	errno = 0;
	assert(dnsmasq_file_open_safe_read(hardlink_lease) == NULL);
	assert(errno == EMLINK);
	assert(dnsmasq_file_is_safe_regular(hardlink_lease) == -1);
	assert(dnsmasq_lease_file_ensure(hardlink_lease) == -1);
	assert(stat(sentinel, &st) == 0 && (st.st_mode & 0777) == 0644);
	assert(mkfifo(fifo_lease, 0600) == 0);
	errno = 0;
	assert(dnsmasq_file_open_safe_read(fifo_lease) == NULL);
	assert(errno == EINVAL);
	assert(dnsmasq_file_is_safe_regular(fifo_lease) == -1);
	assert(dnsmasq_lease_file_ensure(fifo_lease) == -1);
	assert(lstat(fifo_lease, &st) == 0 && S_ISFIFO(st.st_mode));
	read_exact(sentinel, "preserve-me\n");

	assert(unlink(hardlink_lease) == 0);
	assert(unlink(fifo_lease) == 0);
	assert(unlink(symlink_lease) == 0);
	assert(unlink(private_lease) == 0);
	assert(unlink(unsafe_read) == 0);
	assert(unlink(lease_path) == 0);
	assert(unlink(destination) == 0);
	assert(unlink(config_destination) == 0);
	assert(unlink(resolv_symlink) == 0);
	assert(unlink(resolv_destination) == 0);
	assert(unlink(sentinel) == 0);
	assert(rmdir(directory) == 0);
	return 0;
}
