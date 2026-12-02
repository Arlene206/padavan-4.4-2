#include "JFileInternal.h"
#include "../jfile/JFileSyncPolicy.h"
#include <errno.h>
#include <limits.h>
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

#ifdef JFILE_TEST_LINK_WRAP
static FILE *jfile_failure_stream;
static unsigned int jfile_fail_fwrite_call;
static int jfile_fail_fflush_once;
static FILE *jfile_ftell_failure_stream;
static int jfile_fail_ftell_once;
static FILE *jfile_fseek_failure_stream;
static int jfile_fail_fseek_once;
static int jfile_sync_failure_fd = -1;
static unsigned int jfile_sync_interruptions;
static unsigned int jfile_sync_calls;

size_t __real_fwrite(const void *ptr, size_t size, size_t count, FILE *stream);
int __real_fflush(FILE *stream);
long __real_ftell(FILE *stream);
int __real_fseek(FILE *stream, long offset, int whence);
int __real_fsync(int fd);

int __wrap_fseek(FILE *stream, long offset, int whence)
{
	if (stream == jfile_fseek_failure_stream && jfile_fail_fseek_once) {
		jfile_fail_fseek_once = 0;
		errno = EIO;
		return -1;
	}
	return __real_fseek(stream, offset, whence);
}

size_t __wrap_fwrite(const void *ptr, size_t size, size_t count, FILE *stream)
{
	if (stream == jfile_failure_stream && jfile_fail_fwrite_call > 0 &&
		--jfile_fail_fwrite_call == 0) {
		errno = EIO;
		return 0;
	}
	return __real_fwrite(ptr, size, count, stream);
}

int __wrap_fflush(FILE *stream)
{
	if (stream == jfile_failure_stream && jfile_fail_fflush_once) {
		jfile_fail_fflush_once = 0;
		errno = EIO;
		return EOF;
	}
	return __real_fflush(stream);
}

long __wrap_ftell(FILE *stream)
{
	if (stream == jfile_ftell_failure_stream && jfile_fail_ftell_once) {
		jfile_fail_ftell_once = 0;
		errno = EIO;
		return -1;
	}
	return __real_ftell(stream);
}

int __wrap_fsync(int fd)
{
	if (fd == jfile_sync_failure_fd) {
		++jfile_sync_calls;
		if (jfile_sync_interruptions > 0) {
			--jfile_sync_interruptions;
			errno = EINTR;
			return -1;
		}
	}
	return __real_fsync(fd);
}

#endif

static int file_contains(JFile *file, long offset, const char *expected)
{
	char actual[128];
	size_t size = strlen(expected) + 1;
	if (NULL == file || NULL == file->file || size > sizeof(actual) ||
		fseek(file->file, offset, SEEK_SET) != 0 ||
		fread(actual, 1, size, file->file) != size)
		return 0;
	return memcmp(actual, expected, size) == 0;
}

static int file_is_private_owned_regular(const char *path)
{
	struct stat file_stat;

	return path != NULL && lstat(path, &file_stat) == 0 &&
		S_ISREG(file_stat.st_mode) && file_stat.st_uid == geteuid() &&
		(file_stat.st_mode & 0777) == 0600;
}


static int test_path_setter_aliases(void)
{
	JFile *paths = JFile_new();
	int passed = 0;
	if (NULL == paths)
		return 0;

	JFile_setPath_(paths, "jfile_path_parent/record");
	if (NULL == paths->path || NULL == paths->logPath ||
		strcmp(paths->path, "jfile_path_parent/record") != 0 ||
		strcmp(paths->logPath, "jfile_path_parent/record.log") != 0)
		goto done;

	JFile_setLogPath_(paths, paths->path);
	if (NULL == paths->logPath ||
		strcmp(paths->logPath, "jfile_path_parent/record/record.log") != 0)
		goto done;

	JFile_setPath_withExtension_(paths, paths->path, "db");
	if (NULL == paths->path ||
		strcmp(paths->path, "jfile_path_parent/record.db") != 0)
		goto done;

	JFile_setLogPath_(paths, paths->path);
	if (NULL == paths->logPath ||
		strcmp(paths->logPath, "jfile_path_parent/record.db/record.db.log") != 0)
		goto done;
	passed = 1;
done:
	JFile_free(paths);
	return passed;
}

static int test_path_setters_reject_open_streams(void)
{
	JFile *file = JFile_new();
	const char payload[] = "live-path-must-not-change";
	char old_path[128], old_log_path[160];
	char new_path[128], new_log_dir[128], expected_log_path[256];
	int path_len, log_len, new_len, dir_len, expected_len, passed = 0;

	if (NULL == file)
		return 0;
	path_len = snprintf(old_path, sizeof(old_path),
		"jfile_open_path_setter_test_%ld", (long)getpid());
	log_len = snprintf(old_log_path, sizeof(old_log_path), "%s.log", old_path);
	new_len = snprintf(new_path, sizeof(new_path),
		"jfile_reconfigured_path_setter_test_%ld", (long)getpid());
	dir_len = snprintf(new_log_dir, sizeof(new_log_dir),
		"jfile_reconfigured_log_setter_test_%ld", (long)getpid());
	if (path_len < 0 || (size_t)path_len >= sizeof(old_path) ||
		log_len < 0 || (size_t)log_len >= sizeof(old_log_path) ||
		new_len < 0 || (size_t)new_len >= sizeof(new_path) ||
		dir_len < 0 || (size_t)dir_len >= sizeof(new_log_dir))
		goto done;

	JFile_setPath_(file, old_path);
	JFile_remove(file);
	JFile_open(file);
	if (file->file == NULL || file->log == NULL ||
		strcmp(file->path, old_path) != 0 ||
		strcmp(file->logPath, old_log_path) != 0)
		goto done;

	/* A live stream must not be rebound by changing its future open paths. */
	JFile_setPath_(file, new_path);
	JFile_setPath_withExtension_(file, new_path, "db");
	JFile_setLogPath_(file, new_log_dir);
	if (strcmp(file->path, old_path) != 0 ||
		strcmp(file->logPath, old_log_path) != 0) {
		fprintf(stderr, "JFile path setter changed a live stream's path metadata\n");
		goto done;
	}
	if (JFile_fwrite(file, (void *)payload, sizeof(payload), 1) != 1)
		goto done;
	JFile_commitToFile(file);
	if (file->file == NULL || file->log == NULL ||
		!file_contains(file, 0, payload))
		goto done;
	JFile_close(file);
	JFile_open(file);
	if (file->file == NULL || file->log == NULL ||
		!file_contains(file, 0, payload))
		goto done;
	JFile_close(file);
	JFile_remove(file);

	/* A closed instance remains reconfigurable, including its log directory. */
	JFile_setPath_(file, new_path);
	expected_len = snprintf(expected_log_path, sizeof(expected_log_path),
		"%s.log", new_path);
	if (expected_len < 0 || (size_t)expected_len >= sizeof(expected_log_path) ||
		strcmp(file->path, new_path) != 0 ||
		strcmp(file->logPath, expected_log_path) != 0) {
		fprintf(stderr, "JFile path setter rejected a closed instance\n");
		goto done;
	}
	JFile_setLogPath_(file, new_log_dir);
	expected_len = snprintf(expected_log_path, sizeof(expected_log_path),
		"%s/%s.log", new_log_dir, new_path);
	if (expected_len < 0 || (size_t)expected_len >= sizeof(expected_log_path) ||
		strcmp(file->logPath, expected_log_path) != 0) {
		fprintf(stderr, "JFile log-path setter rejected a closed instance\n");
		goto done;
	}
	passed = 1;

done:
	JFile_remove(file);
	JFile_free(file);
	return passed;
}

static int append_crash_tail(const char *path)
{
	const unsigned char tail = 0x5a;
	int fd = open(path, O_WRONLY | O_APPEND | O_CLOEXEC);
	int result = 0;

	if (fd < 0)
		return -1;
	if (write(fd, &tail, sizeof(tail)) != (ssize_t)sizeof(tail) ||
		fsync(fd) != 0)
		result = -1;
	if (close(fd) != 0)
		result = -1;
	return result;
}


static int test_journaling_mode_transition(void)
{
	JFile *mode_file = NULL;
	const char committed[] = "old-value";
	const char replacement[] = "new-value";
	const char direct_write[] = "off-value";
	char path[128];
	int path_len;
	int passed = 0;

	mode_file = JFile_new();
	if (NULL == mode_file)
		return 0;
	path_len = snprintf(path, sizeof(path), "jfile_mode_test_%ld", (long)getpid());
	if (path_len < 0 || (size_t)path_len >= sizeof(path))
		goto done;
	JFile_setPath_(mode_file, path);
	JFile_remove(mode_file);
	JFile_open(mode_file);
	if (NULL == mode_file->file || NULL == mode_file->log ||
		!mode_file->journalingOn)
		goto done;

	if (JFile_fwrite(mode_file, (void *)committed, sizeof(committed), 1) != 1)
		goto done;
	JFile_commitToLog(mode_file);
	if (!JFile_verifyLog(mode_file))
		goto done;

	/* A mode change must not bypass an already committed, unapplied journal. */
	JFile_setJournalingOn_(mode_file, 0);
	if (!mode_file->journalingOn)
		goto done;
	JFile_setPosition_(mode_file, 0);
	if (JFile_fwrite(mode_file, (void *)replacement, sizeof(replacement), 1) != 1)
		goto done;
	JFile_commitToFile(mode_file);
	if (NULL == mode_file->file || NULL == mode_file->log ||
		JFile_logSize(mode_file) != 0 ||
		!file_contains(mode_file, 0, replacement))
		goto done;

	/* Once closed, changing the mode is safe and remains supported. */
	JFile_close(mode_file);
	JFile_setJournalingOn_(mode_file, 0);
	if (mode_file->journalingOn)
		goto done;
	JFile_open(mode_file);
	if (NULL == mode_file->file || NULL == mode_file->log)
		goto done;
	JFile_setPosition_(mode_file, 0);
	if (JFile_fwrite(mode_file, (void *)direct_write, sizeof(direct_write), 1) != 1)
		goto done;
	JFile_commitToFile(mode_file);
	if (NULL == mode_file->file || NULL == mode_file->log ||
		JFile_logSize(mode_file) != 0 ||
		!file_contains(mode_file, 0, direct_write))
		goto done;

	JFile_close(mode_file);
	JFile_open(mode_file);
	if (NULL == mode_file->file || NULL == mode_file->log ||
		!file_contains(mode_file, 0, direct_write))
		goto done;
	passed = 1;

done:
	JFile_remove(mode_file);
	JFile_free(mode_file);
	return passed;
}

static int test_truncate_commits_pending_journal_once(void)
{
	JFile *truncate_file = JFile_new();
	const char before[] = "pending-before-truncate";
	const char after[] = "write-after-truncate";
	char path[128];
	int path_len;
	int passed = 0;

	if (NULL == truncate_file)
		return 0;
	path_len = snprintf(path, sizeof(path), "jfile_truncate_test_%ld",
		(long)getpid());
	if (path_len < 0 || (size_t)path_len >= sizeof(path))
		goto done;
	JFile_setPath_(truncate_file, path);
	JFile_remove(truncate_file);
	JFile_open(truncate_file);
	if (NULL == truncate_file->file || NULL == truncate_file->log ||
		JFile_fwrite(truncate_file, (void *)before, sizeof(before), 1) != 1 ||
		JFile_logSize(truncate_file) == 0)
		goto done;

	/* Truncate must replay the pending journal without double-committing it. */
	JFile_truncate_(truncate_file, 0);
	if (NULL == truncate_file->file || NULL == truncate_file->log ||
		truncate_file->maxPos != 0 || JFile_logSize(truncate_file) != 0 ||
		fseek(truncate_file->file, 0, SEEK_END) != 0 ||
		ftell(truncate_file->file) != 0)
		goto done;

	if (JFile_fwrite(truncate_file, (void *)after, sizeof(after), 1) != 1)
		goto done;
	JFile_commitToFile(truncate_file);
	if (NULL == truncate_file->file || NULL == truncate_file->log ||
		JFile_logSize(truncate_file) != 0 ||
		!file_contains(truncate_file, 0, after))
		goto done;
	passed = 1;

done:
	JFile_remove(truncate_file);
	JFile_free(truncate_file);
	return passed;
}

#ifdef JFILE_TEST_LINK_WRAP
static int test_hard_sync_retries_are_bounded(void)
{
	JFile *file = NULL;
	char path[128];
	int path_len, fd, result, passed = 0;

	file = JFile_new();
	if (file == NULL)
		return 0;
	path_len = snprintf(path, sizeof(path), "jfile_sync_eintr_test_%ld",
		(long)getpid());
	if (path_len < 0 || (size_t)path_len >= sizeof(path))
		goto done;
	JFile_setPath_(file, path);
	JFile_remove(file);
	JFile_open(file);
	if (file->file == NULL || file->log == NULL)
		goto done;
	fd = fileno(file->file);
	if (fd < 0)
		goto done;

	jfile_sync_failure_fd = fd;
	jfile_sync_interruptions = JFILE_SYNC_MAX_INTERRUPTS + 1;
	jfile_sync_calls = 0;
	errno = 0;
	result = JFile_hardSyncFileDescriptor_(file, fd);
	if (result != -1 || errno != EINTR ||
		jfile_sync_calls != JFILE_SYNC_MAX_INTERRUPTS + 1) {
		fprintf(stderr, "persistent fsync EINTR was not bounded at the hard-sync API\n");
		goto done;
	}

	/* Eight interrupted attempts may be retried; the ninth can succeed. */
	jfile_sync_interruptions = JFILE_SYNC_MAX_INTERRUPTS;
	jfile_sync_calls = 0;
	errno = 0;
	result = JFile_hardSyncFileDescriptor_(file, fd);
	if (result != 0 ||
		jfile_sync_calls != JFILE_SYNC_MAX_INTERRUPTS + 1) {
		fprintf(stderr, "hard-sync retry did not reach success after bounded EINTR\n");
		goto done;
	}
	passed = 1;

done:
	jfile_sync_failure_fd = -1;
	jfile_sync_interruptions = 0;
	jfile_sync_calls = 0;
	JFile_remove(file);
	JFile_free(file);
	return passed;
}

static int test_failed_journal_rollback_flush_closes_stream(void)
{
	JFile *file = JFile_new();
	const char committed[] = "durable-before-failed-write";
	const char partial[] = "must-not-become-a-journal-record";
	char path[128];
	int path_len, passed = 0;

	if (NULL == file)
		return 0;
	path_len = snprintf(path, sizeof(path), "jfile_rollback_flush_test_%ld",
		(long)getpid());
	if (path_len < 0 || (size_t)path_len >= sizeof(path))
		goto done;
	JFile_setPath_(file, path);
	JFile_remove(file);
	JFile_open(file);
	if (NULL == file->file || NULL == file->log)
		goto done;
	if (JFile_fwrite(file, (void *)committed, sizeof(committed), 1) != 1)
		goto done;
	JFile_commitToFile(file);
	if (NULL == file->file || NULL == file->log ||
		!file_contains(file, 0, committed) ||
		file->maxPos != (long)sizeof(committed))
		goto done;

	JFile_setPosition_(file, file->maxPos);
	jfile_failure_stream = file->log;
	jfile_fail_fwrite_call = 3; /* Fail payload after the two journal fields. */
	jfile_fail_fflush_once = 1;
	if (JFile_fwrite(file, (void *)partial, sizeof(partial), 1) != 0)
		goto done;
	jfile_failure_stream = NULL;
	jfile_fail_fwrite_call = 0;
	if (file->log != NULL || NULL == file->file) {
		fprintf(stderr, "failed rollback flush left an inconsistent stream pair open\n");
		goto done;
	}
	errno = 0;
	if (!JFile_needsSync(file) || errno != EIO) {
		fprintf(stderr, "dirty-state query treated a missing journal as clean\n");
		goto done;
	}
	errno = 0;
	if (JFile_logSize(file) != (size_t)-1 || errno != EIO) {
		fprintf(stderr, "journal-size query treated a missing journal as empty\n");
		goto done;
	}
	JFile_writeLogToFileIfNeeded(file);
	if (file->file != NULL || file->log != NULL || errno != EIO) {
		fprintf(stderr, "replay helper left the data stream open without its journal\n");
		goto done;
	}

	/* Closing/reopening must trim any incomplete bytes emitted on close. */
	JFile_close(file);
	JFile_open(file);
	if (NULL == file->file || NULL == file->log ||
		JFile_logSize(file) != 0 ||
		file->maxPos != (long)sizeof(committed) ||
		!file_contains(file, 0, committed)) {
		fprintf(stderr, "reopen did not discard the failed-write journal tail\n");
		goto done;
	}
	passed = 1;

done:
	jfile_failure_stream = NULL;
	jfile_fail_fwrite_call = 0;
	jfile_fail_fflush_once = 0;
	JFile_remove(file);
	JFile_free(file);
	return passed;
}
#endif

#ifdef JFILE_TEST_LINK_WRAP
static int test_needs_sync_reports_ftell_failure(void)
{
	JFile *file = JFile_new();
	const char pending[] = "pending-journal-record";
	char path[128];
	int path_len, passed = 0;

	if (NULL == file)
		return 0;
	path_len = snprintf(path, sizeof(path), "jfile_needs_sync_test_%ld",
		(long)getpid());
	if (path_len < 0 || (size_t)path_len >= sizeof(path))
		goto done;
	JFile_setPath_(file, path);
	JFile_remove(file);
	JFile_open(file);
	if (NULL == file->file || NULL == file->log ||
		JFile_fwrite(file, (void *)pending, sizeof(pending), 1) != 1 ||
		JFile_logSize(file) == 0)
		goto done;

	jfile_ftell_failure_stream = file->log;
	jfile_fail_ftell_once = 1;
	errno = 0;
	if (JFile_logSize(file) != (size_t)-1 || errno != EIO) {
		fprintf(stderr, "JFile_logSize returned zero after ftell failure\n");
		goto done;
	}
	jfile_ftell_failure_stream = NULL;
	jfile_fail_ftell_once = 0;

	jfile_ftell_failure_stream = file->log;
	jfile_fail_ftell_once = 1;
	errno = 0;
	if (!JFile_needsSync(file)) {
		fprintf(stderr, "JFile_needsSync reported clean state after ftell failure\n");
		goto done;
	}
	jfile_ftell_failure_stream = NULL;
	jfile_fail_ftell_once = 0;

	JFile_commitToFile(file);
	if (NULL == file->file || NULL == file->log ||
		JFile_logSize(file) != 0)
		goto done;
	passed = 1;

done:
	jfile_ftell_failure_stream = NULL;
	jfile_fail_ftell_once = 0;
	jfile_fseek_failure_stream = NULL;
	jfile_fail_fseek_once = 0;
	JFile_remove(file);
	JFile_free(file);
	return passed;
}
static int test_write_log_if_needed_fails_closed_on_ftell_error(void)
{
	JFile *file = JFile_new();
	const char committed[] = "write-log-if-needed-durable-value";
	char path[128];
	int path_len, passed = 0;

	if (NULL == file)
		return 0;
	path_len = snprintf(path, sizeof(path), "jfile_write_log_if_needed_test_%ld",
		(long)getpid());
	if (path_len < 0 || (size_t)path_len >= sizeof(path))
		goto done;
	JFile_setPath_(file, path);
	JFile_remove(file);
	JFile_open(file);
	if (NULL == file->file || NULL == file->log ||
		JFile_fwrite(file, (void *)committed, sizeof(committed), 1) != 1)
		goto done;

	/* Commit the journal record before forcing the helper's position query to fail. */
	JFile_syncLogWritesToDisk(file);
	if (NULL == file->file || NULL == file->log || JFile_logSize(file) == 0)
		goto done;

	jfile_ftell_failure_stream = file->log;
	jfile_fail_ftell_once = 1;
	errno = 0;
	JFile_writeLogToFileIfNeeded(file);
	if (jfile_fail_ftell_once || errno != EIO ||
		file->file != NULL || file->log != NULL) {
		fprintf(stderr, "write-log-if-needed ignored an ftell failure or left streams open\n");
		goto done;
	}
	jfile_ftell_failure_stream = NULL;

	/* Startup must replay the intact durable journal after the fail-closed path. */
	JFile_open(file);
	if (NULL == file->file || NULL == file->log ||
		JFile_logSize(file) != 0 || !file_contains(file, 0, committed)) {
		fprintf(stderr, "committed journal was not recovered after helper ftell failure\n");
		goto done;
	}
	passed = 1;

done:
	jfile_ftell_failure_stream = NULL;
	jfile_fail_ftell_once = 0;
	JFile_remove(file);
	JFile_free(file);
	return passed;
}





static int test_journal_write_rollback_failure_closes_pair_(int fail_flush)
{
	JFile *file = JFile_new();
	const char committed[] = "durable-before-journal-write-failure";
	const char rejected[] = "must-not-survive-failed-journal-rollback";
	char path[128];
	int path_len, passed = 0;
	size_t result;

	if (NULL == file)
		return 0;
	path_len = snprintf(path, sizeof(path), "jfile_write_rollback_%d_%ld",
		fail_flush, (long)getpid());
	if (path_len < 0 || (size_t)path_len >= sizeof(path))
		goto done;
	JFile_setPath_(file, path);
	JFile_remove(file);
	JFile_open(file);
	if (NULL == file->file || NULL == file->log ||
		JFile_fwrite(file, (void *)committed, sizeof(committed), 1) != 1)
		goto done;
	JFile_commitToFile(file);
	if (NULL == file->file || NULL == file->log ||
		JFile_logSize(file) != 0 || !file_contains(file, 0, committed))
		goto done;

	/* Fail the first journal record write, then fail its recovery step. */
	jfile_failure_stream = file->log;
	jfile_fail_fwrite_call = 1;
	if (fail_flush) {
		jfile_fail_fflush_once = 1;
	} else {
		jfile_fseek_failure_stream = file->log;
		jfile_fail_fseek_once = 1;
	}
	errno = 0;
	result = JFile_fwrite(file, (void *)rejected, sizeof(rejected), 1);
	jfile_failure_stream = NULL;
	jfile_fail_fwrite_call = 0;
	jfile_fail_fflush_once = 0;
	jfile_fseek_failure_stream = NULL;
	jfile_fail_fseek_once = 0;
	if (result != 0 || file->file != NULL || file->log != NULL ||
		errno != EIO) {
		fprintf(stderr, "failed journal rollback left the data/journal pair open\n");
		goto done;
	}

	JFile_open(file);
	if (NULL == file->file || NULL == file->log ||
		JFile_logSize(file) != 0 ||
		file->maxPos != (long)sizeof(committed) ||
		!file_contains(file, 0, committed) ||
		file_contains(file, 0, rejected)) {
		fprintf(stderr, "failed journal rollback damaged committed data or retained rejected bytes\n");
		goto done;
	}
	passed = 1;

done:
	jfile_failure_stream = NULL;
	jfile_fail_fwrite_call = 0;
	jfile_fail_fflush_once = 0;
	jfile_fseek_failure_stream = NULL;
	jfile_fail_fseek_once = 0;
	JFile_remove(file);
	JFile_free(file);
	return passed;
}

static int test_journal_write_rollback_failures_close_pair(void)
{
	return test_journal_write_rollback_failure_closes_pair_(1) &&
		test_journal_write_rollback_failure_closes_pair_(0);
}

static int test_maintenance_persistence_failure_closes_pair_(int truncate_data)
{
	JFile *file = JFile_new();
	const char committed[] = "durable-before-maintenance-failure";
	char path[128];
	int path_len, passed = 0;

	if (NULL == file)
		return 0;
	path_len = snprintf(path, sizeof(path), "jfile_maintenance_failure_%d_%ld",
		truncate_data, (long)getpid());
	if (path_len < 0 || (size_t)path_len >= sizeof(path))
		goto done;
	JFile_setPath_(file, path);
	JFile_remove(file);
	JFile_open(file);
	if (NULL == file->file || NULL == file->log ||
		JFile_fwrite(file, (void *)committed, sizeof(committed), 1) != 1)
		goto done;
	JFile_commitToFile(file);
	if (NULL == file->file || NULL == file->log ||
		JFile_logSize(file) != 0 || !file_contains(file, 0, committed))
		goto done;

	/* Fail the next maintenance flush after the initial commit is durable. */
	jfile_failure_stream = truncate_data ? file->file : file->log;
	jfile_fail_fflush_once = 1;
	errno = 0;
	if (truncate_data)
		JFile_truncate_(file, 0);
	else if (JFile_clipLog(file) == 0)
		goto invalid_pair;
	jfile_failure_stream = NULL;
	jfile_fail_fflush_once = 0;
	if (file->file != NULL || file->log != NULL || errno != EIO)
		goto invalid_pair;

	JFile_open(file);
	if (NULL == file->file || NULL == file->log ||
		JFile_logSize(file) != 0 ||
		file->maxPos != (long)sizeof(committed) ||
		!file_contains(file, 0, committed)) {
		fprintf(stderr, "maintenance failure damaged committed data or journal state\n");
		goto done;
	}
	passed = 1;
	goto done;

invalid_pair:
	fprintf(stderr, "JFile maintenance failure left a partial stream pair open\n");

done:
	jfile_failure_stream = NULL;
	jfile_fail_fflush_once = 0;
	JFile_remove(file);
	JFile_free(file);
	return passed;
}

static int test_maintenance_persistence_failures_close_both_streams(void)
{
	return test_maintenance_persistence_failure_closes_pair_(0) &&
		test_maintenance_persistence_failure_closes_pair_(1);
}


static int test_sync_persistence_failure_closes_pair_(int sync_log)
{
	JFile *file = JFile_new();
	const char committed[] = "durable-before-sync-failure";
	char path[128];
	int path_len, passed = 0;

	if (NULL == file)
		return 0;
	path_len = snprintf(path, sizeof(path), "jfile_sync_failure_%d_%ld",
		sync_log, (long)getpid());
	if (path_len < 0 || (size_t)path_len >= sizeof(path))
		goto done;
	JFile_setPath_(file, path);
	JFile_remove(file);
	JFile_open(file);
	if (NULL == file->file || NULL == file->log ||
		JFile_fwrite(file, (void *)committed, sizeof(committed), 1) != 1)
		goto done;
	JFile_commitToFile(file);
	if (NULL == file->file || NULL == file->log ||
		JFile_logSize(file) != 0 || !file_contains(file, 0, committed))
		goto done;

	/* Inject a durability-flush failure through each low-level sync API. */
	jfile_failure_stream = sync_log ? file->log : file->file;
	jfile_fail_fflush_once = 1;
	errno = 0;
	if (sync_log)
		JFile_syncLogWritesToDisk(file);
	else
		JFile_syncFileWritesToDisk(file);
	jfile_failure_stream = NULL;
	jfile_fail_fflush_once = 0;
	if (file->file != NULL || file->log != NULL || errno != EIO) {
		fprintf(stderr, "sync failure left a partial stream pair open\n");
		goto done;
	}

	JFile_open(file);
	if (NULL == file->file || NULL == file->log ||
		JFile_logSize(file) != 0 || !file_contains(file, 0, committed)) {
		fprintf(stderr, "sync failure damaged committed data or journal state\n");
		goto done;
	}
	passed = 1;

done:
	jfile_failure_stream = NULL;
	jfile_fail_fflush_once = 0;
	JFile_remove(file);
	JFile_free(file);
	return passed;
}

static int test_sync_persistence_failures_close_both_streams(void)
{
	return test_sync_persistence_failure_closes_pair_(0) &&
		test_sync_persistence_failure_closes_pair_(1);
}

static int test_journal_metadata_api_rejects_incomplete_pair_(
	int missing_data, int operation)
{
	JFile *file = JFile_new();
	const char committed[] = "committed-before-journal-metadata-api";
	char path[128];
	FILE *stream;
	int path_len, passed = 0;

	if (NULL == file)
		return 0;
	path_len = snprintf(path, sizeof(path), "jfile_metadata_pair_%d_%d_%ld",
		missing_data, operation, (long)getpid());
	if (path_len < 0 || (size_t)path_len >= sizeof(path))
		goto done;
	JFile_setPath_(file, path);
	JFile_remove(file);
	JFile_open(file);
	if (NULL == file->file || NULL == file->log ||
		JFile_fwrite(file, (void *)committed, sizeof(committed), 1) != 1)
		goto done;
	JFile_commitToFile(file);
	if (NULL == file->file || NULL == file->log ||
		!file_contains(file, 0, committed))
		goto done;

	stream = missing_data ? file->file : file->log;
	if (missing_data)
		file->file = NULL;
	else
		file->log = NULL;
	if (fclose(stream) != 0)
		goto done;

	errno = 0;
	switch (operation) {
	case 0:
		if (JFile_lastCommitPosition(file) != -1)
			goto invalid_pair;
		break;
	case 1:
		if (JFile_verifyLog(file))
			goto invalid_pair;
		break;
	case 2:
		JFile_clipLogToLastCompletedTransaction(file);
		break;
	case 3:
		JFile_truncate_(file, 0);
		break;
	case 4:
		if (JFile_clipLog(file) != -1)
			goto invalid_pair;
		break;
	default:
		goto done;
	}
	if (file->file != NULL || file->log != NULL || errno != EIO)
		goto invalid_pair;

	JFile_open(file);
	if (NULL == file->file || NULL == file->log ||
		JFile_logSize(file) != 0 ||
		file->maxPos != (long)sizeof(committed) ||
		!file_contains(file, 0, committed))
		goto done;
	passed = 1;
	goto done;

invalid_pair:
	fprintf(stderr, "JFile journal metadata API %d accepted an incomplete stream pair\n",
		operation);

done:
	JFile_remove(file);
	JFile_free(file);
	return passed;
}

static int test_journal_metadata_apis_reject_incomplete_pairs(void)
{
	int missing_data, operation;

	for (missing_data = 0; missing_data <= 1; ++missing_data) {
		for (operation = 0; operation < 5; ++operation) {
			if (!test_journal_metadata_api_rejects_incomplete_pair_(
					missing_data, operation))
				return 0;
		}
	}
	return 1;
}

static int test_io_entry_point_rejects_incomplete_stream_pair_(
	int missing_data, int use_read)
{
	JFile *file = JFile_new();
	const char committed[] = "durable-before-incomplete-io";
	const char rejected[] = "must-not-touch-incomplete-pair";
	char readback[sizeof(committed)];
	char path[128];
	FILE *stream;
	int path_len, passed = 0;
	size_t io_result;

	if (NULL == file)
		return 0;
	path_len = snprintf(path, sizeof(path), "jfile_incomplete_io_%d_%d_%ld",
		missing_data, use_read, (long)getpid());
	if (path_len < 0 || (size_t)path_len >= sizeof(path))
		goto done;
	JFile_setPath_(file, path);
	JFile_remove(file);
	JFile_open(file);
	if (NULL == file->file || NULL == file->log ||
		JFile_fwrite(file, (void *)committed, sizeof(committed), 1) != 1)
		goto done;
	JFile_commitToFile(file);
	if (NULL == file->file || NULL == file->log ||
		!file_contains(file, 0, committed))
		goto done;

	file->pos = use_read ? 0 : file->maxPos;
	stream = missing_data ? file->file : file->log;
	if (missing_data)
		file->file = NULL;
	else
		file->log = NULL;
	if (fclose(stream) != 0)
		goto done;

	errno = 0;
	if (use_read)
		io_result = JFile_fread(file, readback, sizeof(committed), 1);
	else
		io_result = JFile_fwrite(file, (void *)rejected, sizeof(rejected), 1);
	if (io_result != 0 || file->file != NULL || file->log != NULL ||
		errno != EIO) {
		fprintf(stderr, "JFile %s accepted an incomplete journal stream pair\n",
			use_read ? "fread" : "fwrite");
		goto done;
	}

	JFile_open(file);
	if (NULL == file->file || NULL == file->log ||
		JFile_logSize(file) != 0 || file->maxPos != (long)sizeof(committed) ||
		!file_contains(file, 0, committed)) {
		fprintf(stderr, "incomplete-pair %s changed committed data or journal state\n",
			use_read ? "read" : "write");
		goto done;
	}
	passed = 1;

done:
	JFile_remove(file);
	JFile_free(file);
	return passed;
}

static int test_jfile_io_entry_points_reject_incomplete_stream_pair(void)
{
	return test_io_entry_point_rejects_incomplete_stream_pair_(0, 0) &&
		test_io_entry_point_rejects_incomplete_stream_pair_(0, 1) &&
		test_io_entry_point_rejects_incomplete_stream_pair_(1, 0) &&
		test_io_entry_point_rejects_incomplete_stream_pair_(1, 1);
}

static int test_missing_journal_commit_fails_closed_(int use_file_commit)
{
	JFile *file = JFile_new();
	const char committed[] = "durable-before-missing-journal-commit";
	const char partial[] = "uncommittable-after-journal-stream-loss";
	char path[128];
	int path_len, passed = 0;

	if (NULL == file)
		return 0;
	path_len = snprintf(path, sizeof(path), "jfile_missing_journal_commit_%d_%ld",
		use_file_commit, (long)getpid());
	if (path_len < 0 || (size_t)path_len >= sizeof(path))
		goto done;
	JFile_setPath_(file, path);
	JFile_remove(file);
	JFile_open(file);
	if (NULL == file->file || NULL == file->log ||
		JFile_fwrite(file, (void *)committed, sizeof(committed), 1) != 1)
		goto done;
	JFile_commitToFile(file);
	if (NULL == file->file || NULL == file->log ||
		!file_contains(file, 0, committed))
		goto done;

	JFile_setPosition_(file, file->maxPos);
	jfile_failure_stream = file->log;
	jfile_fail_fwrite_call = 3;
	jfile_fail_fflush_once = 1;
	if (JFile_fwrite(file, (void *)partial, sizeof(partial), 1) != 0)
		goto done;
	jfile_failure_stream = NULL;
	jfile_fail_fwrite_call = 0;
	if (NULL == file->file || NULL != file->log)
		goto done;

	errno = 0;
	if (use_file_commit)
		JFile_commitToFile(file);
	else
		JFile_commitToLog(file);
	if (NULL != file->file || NULL != file->log || errno != EIO) {
		fprintf(stderr, "commit API kept an open stream after journal loss\n");
		goto done;
	}

	JFile_open(file);
	if (NULL == file->file || NULL == file->log ||
		JFile_logSize(file) != 0 || !file_contains(file, 0, committed)) {
		fprintf(stderr, "committed data was lost after fail-closed commit\n");
		goto done;
	}
	passed = 1;

done:
	jfile_failure_stream = NULL;
	jfile_fail_fwrite_call = 0;
	jfile_fail_fflush_once = 0;
	JFile_remove(file);
	JFile_free(file);
	return passed;
}


static int test_missing_data_commit_fails_closed_(int use_file_commit)
{
	JFile *file = JFile_new();
	const char committed[] = "durable-before-missing-data-commit";
	char path[128];
	int path_len, passed = 0;
	FILE *stream;

	if (NULL == file)
		return 0;
	path_len = snprintf(path, sizeof(path), "jfile_missing_data_commit_%d_%ld",
		use_file_commit, (long)getpid());
	if (path_len < 0 || (size_t)path_len >= sizeof(path))
		goto done;
	JFile_setPath_(file, path);
	JFile_remove(file);
	JFile_open(file);
	if (NULL == file->file || NULL == file->log ||
		JFile_fwrite(file, (void *)committed, sizeof(committed), 1) != 1)
		goto done;
	JFile_commitToFile(file);
	if (NULL == file->file || NULL == file->log ||
		!file_contains(file, 0, committed))
		goto done;

	/* A missing data FILE must not leave an orphaned journal after commit. */
	stream = file->file;
	file->file = NULL;
	if (fclose(stream) != 0)
		goto done;
	errno = 0;
	if (use_file_commit)
		JFile_commitToFile(file);
	else
		JFile_commitToLog(file);
	if (NULL != file->file || NULL != file->log || errno != EIO) {
		fprintf(stderr, "commit API kept an open journal after data loss\n");
		goto done;
	}

	JFile_open(file);
	if (NULL == file->file || NULL == file->log ||
		JFile_logSize(file) != 0 || !file_contains(file, 0, committed)) {
		fprintf(stderr, "committed data was lost after fail-closed data commit\n");
		goto done;
	}
	passed = 1;

done:
	JFile_remove(file);
	JFile_free(file);
	return passed;
}

static int test_missing_journal_commit_methods_fail_closed(void)
{
	return test_missing_journal_commit_fails_closed_(1) &&
		test_missing_journal_commit_fails_closed_(0) &&
		test_missing_data_commit_fails_closed_(1) &&
		test_missing_data_commit_fails_closed_(0);
}


static int test_metadata_query_closes_incomplete_pair_(
	int missing_data, int query_size)
{
	JFile *file = JFile_new();
	const char committed[] = "durable-before-metadata-query";
	char path[144];
	FILE *stream;
	int path_len, passed = 0;

	if (NULL == file)
		return 0;
	path_len = snprintf(path, sizeof(path), "jfile_metadata_query_%d_%d_%ld",
		missing_data, query_size, (long)getpid());
	if (path_len < 0 || (size_t)path_len >= sizeof(path))
		goto done;
	JFile_setPath_(file, path);
	JFile_remove(file);
	JFile_open(file);
	if (NULL == file->file || NULL == file->log ||
		JFile_fwrite(file, (void *)committed, sizeof(committed), 1) != 1)
		goto done;
	JFile_commitToFile(file);
	if (NULL == file->file || NULL == file->log ||
		!file_contains(file, 0, committed))
		goto done;

	/* Lose either half of the active journaled stream pair. */
	stream = missing_data ? file->file : file->log;
	if (missing_data)
		file->file = NULL;
	else
		file->log = NULL;
	if (fclose(stream) != 0)
		goto done;

	errno = 0;
	if (query_size) {
		if (JFile_logSize(file) != (size_t)-1 || errno != EIO) {
			fprintf(stderr, "journal-size query accepted an incomplete stream pair\n");
			goto done;
		}
	} else if (!JFile_needsSync(file) || errno != EIO) {
		fprintf(stderr, "dirty-state query accepted an incomplete stream pair\n");
		goto done;
	}
	if (file->file != NULL || file->log != NULL) {
		fprintf(stderr, "metadata query left a partial persistence pair open\n");
		goto done;
	}

	JFile_open(file);
	if (NULL == file->file || NULL == file->log ||
		JFile_logSize(file) != 0 || file->maxPos != (long)sizeof(committed) ||
		!file_contains(file, 0, committed)) {
		fprintf(stderr, "metadata query failure damaged committed data\n");
		goto done;
	}
	passed = 1;

done:
	JFile_remove(file);
	JFile_free(file);
	return passed;
}

static int test_metadata_queries_close_incomplete_pairs(void)
{
	int missing_data, query_size;

	for (missing_data = 0; missing_data <= 1; ++missing_data) {
		for (query_size = 0; query_size <= 1; ++query_size) {
			if (!test_metadata_query_closes_incomplete_pair_(
					missing_data, query_size))
				return 0;
		}
	}
	return 1;
}

static int test_missing_data_stream_fails_closed(void)
{
	JFile *file = JFile_new();
	const char committed[] = "durable-before-missing-data-stream";
	char path[128];
	int path_len, passed = 0;

	if (NULL == file)
		return 0;
	path_len = snprintf(path, sizeof(path), "jfile_missing_data_stream_%ld",
		(long)getpid());
	if (path_len < 0 || (size_t)path_len >= sizeof(path))
		goto done;
	JFile_setPath_(file, path);
	JFile_remove(file);
	JFile_open(file);
	if (NULL == file->file || NULL == file->log ||
		JFile_fwrite(file, (void *)committed, sizeof(committed), 1) != 1)
		goto done;
	JFile_commitToFile(file);
	if (NULL == file->file || NULL == file->log ||
		!file_contains(file, 0, committed))
		goto done;
	if (fclose(file->file) != 0)
		goto done;
	file->file = NULL;

	errno = 0;
	JFile_writeLogToFileIfNeeded(file);
	if (file->file != NULL || file->log != NULL || errno != EIO) {
		fprintf(stderr, "replay helper kept journal open without its data stream\n");
		goto done;
	}

	JFile_open(file);
	if (NULL == file->file || NULL == file->log ||
		JFile_logSize(file) != 0 || !file_contains(file, 0, committed)) {
		fprintf(stderr, "committed data was lost after missing stream recovery\n");
		goto done;
	}
	passed = 1;

done:
	JFile_remove(file);
	JFile_free(file);
	return passed;
}


static int test_file_position_failure_closes_streams(void)
{
	JFile *file = JFile_new();
	const char initial[] = "direct-file-position";
	const char replacement[] = "replacement-content";
	char readback[sizeof(initial)];
	char path[128];
	int path_len, passed = 0;

	if (NULL == file)
		return 0;
	path_len = snprintf(path, sizeof(path), "jfile_position_failure_test_%ld",
		(long)getpid());
	if (path_len < 0 || (size_t)path_len >= sizeof(path))
		goto done;
	JFile_setPath_(file, path);
	JFile_remove(file);

	/* A failed tell before the first journal append must also fail closed. */
	JFile_open(file);
	if (NULL == file->file || NULL == file->log)
		goto done;
	jfile_ftell_failure_stream = file->log;
	jfile_fail_ftell_once = 1;
	errno = 0;
	if (JFile_fwrite(file, (void *)initial, sizeof(initial), 1) != 0 ||
		file->file != NULL || file->log != NULL || errno != EIO) {
		fprintf(stderr, "journal ftell failure left streams open or lost its error\n");
		goto done;
	}
	JFile_open(file);
	if (NULL == file->file || NULL == file->log || file->maxPos != 0) {
		fprintf(stderr, "journal ftell failure left an unexpected committed write\n");
		goto done;
	}
	JFile_close(file);
	JFile_setJournalingOn_(file, 0);
	JFile_open(file);
	if (NULL == file->file || NULL == file->log ||
		JFile_fwrite(file, (void *)initial, sizeof(initial), 1) != 1)
		goto done;
	JFile_commitToFile(file);
	if (NULL == file->file || NULL == file->log)
		goto done;

	/*
	 * A direct write whose fseek fails must close both streams. The failed
	 * seek cannot be treated like a harmless short write because the physical
	 * stream position is no longer a trustworthy continuation point.
	 */
	JFile_setPosition_(file, 0);
	jfile_fseek_failure_stream = file->file;
	jfile_fail_fseek_once = 1;
	errno = 0;
	if (JFile_fwrite(file, (void *)replacement, sizeof(replacement), 1) != 0 ||
		file->file != NULL || file->log != NULL || errno != EIO) {
		fprintf(stderr, "direct fwrite fseek failure left an open stream or lost its error\n");
		goto done;
	}
	jfile_fseek_failure_stream = NULL;

	/* The rejected write did not alter the previously committed bytes. */
	JFile_open(file);
	if (NULL == file->file || NULL == file->log ||
		!file_contains(file, 0, initial)) {
		fprintf(stderr, "direct fwrite fseek failure changed committed file data\n");
		goto done;
	}

	/* A failed tell after fread leaves the stream cursor ahead of self->pos. */
	JFile_setPosition_(file, 0);
	jfile_ftell_failure_stream = file->file;
	jfile_fail_ftell_once = 1;
	errno = 0;
	if (JFile_fread(file, readback, sizeof(readback), 1) != 0 ||
		file->file != NULL || file->log != NULL || errno != EIO) {
		fprintf(stderr, "fread ftell failure left an open stream or stale cursor\n");
		goto done;
	}

	/* Reopen, then inject the same failure after a direct write. */
	JFile_open(file);
	if (NULL == file->file || NULL == file->log)
		goto done;
	JFile_setPosition_(file, 0);
	jfile_ftell_failure_stream = file->file;
	jfile_fail_ftell_once = 1;
	errno = 0;
	if (JFile_fwrite(file, (void *)replacement, sizeof(replacement), 1) != 0 ||
		file->file != NULL || file->log != NULL || errno != EIO) {
		fprintf(stderr, "fwrite ftell failure left an open stream or stale cursor\n");
		goto done;
	}
	passed = 1;

done:
	jfile_ftell_failure_stream = NULL;
	jfile_fail_ftell_once = 0;
	JFile_remove(file);
	JFile_free(file);
	return passed;
}

static int test_journal_failures_close_both_streams(void)
{
	JFile *file = JFile_new();
	const char payload[] = "journal-replay-must-recover";
	const char pending[] = "journal-position-must-fail-closed";
	char path[160];
	int path_len, passed = 0;

	if (NULL == file)
		return 0;

	path_len = snprintf(path, sizeof(path), "jfile_replay_failure_test_%ld",
		(long)getpid());
	if (path_len < 0 || (size_t)path_len >= sizeof(path))
		goto done;
	JFile_setPath_(file, path);
	JFile_remove(file);
	JFile_open(file);
	if (NULL == file->file || NULL == file->log ||
		JFile_fwrite(file, (void *)payload, sizeof(payload), 1) != 1)
		goto done;
	JFile_commitToLog(file);
	if (NULL == file->file || NULL == file->log || !JFile_verifyLog(file))
		goto done;

	/* A failed replay write must close both streams but retain its journal. */
	jfile_failure_stream = file->file;
	jfile_fail_fwrite_call = 1;
	errno = 0;
	if (JFile_applyLogToFile(file) != 0 ||
		file->file != NULL || file->log != NULL || errno != EIO) {
		fprintf(stderr, "journal replay failure left a partially applied database open\n");
		goto done;
	}
	jfile_failure_stream = NULL;
	jfile_fail_fwrite_call = 0;
	JFile_open(file);
	if (NULL == file->file || NULL == file->log ||
		!file_contains(file, 0, payload) || JFile_logSize(file) != 0) {
		fprintf(stderr, "recovered journal was not replayed after transient failure\n");
		goto done;
	}
	JFile_close(file);

	/* ftell failure while committing must close the data stream too. */
	path_len = snprintf(path, sizeof(path), "jfile_commit_position_test_%ld",
		(long)getpid());
	if (path_len < 0 || (size_t)path_len >= sizeof(path))
		goto done;
	JFile_setPath_(file, path);
	JFile_remove(file);
	JFile_open(file);
	if (NULL == file->file || NULL == file->log ||
		JFile_fwrite(file, (void *)pending, sizeof(pending), 1) != 1)
		goto done;
	jfile_ftell_failure_stream = file->log;
	jfile_fail_ftell_once = 1;
	errno = 0;
	JFile_commitToLog(file);
	if (file->file != NULL || file->log != NULL || errno != EIO) {
		fprintf(stderr, "journal commit position failure left a database stream open\n");
		goto done;
	}
	jfile_ftell_failure_stream = NULL;
	jfile_fail_ftell_once = 0;
	JFile_open(file);
	if (NULL == file->file || NULL == file->log ||
		file->maxPos != 0 || JFile_logSize(file) != 0) {
		fprintf(stderr, "uncommitted journal tail survived failed commit recovery\n");
		goto done;
	}
	JFile_close(file);

	/* An unreadable journal scan must not leave its data stream usable. */
	path_len = snprintf(path, sizeof(path), "jfile_clip_position_test_%ld",
		(long)getpid());
	if (path_len < 0 || (size_t)path_len >= sizeof(path))
		goto done;
	JFile_setPath_(file, path);
	JFile_remove(file);
	JFile_open(file);
	if (NULL == file->file || NULL == file->log ||
		JFile_fwrite(file, (void *)pending, sizeof(pending), 1) != 1)
		goto done;
	jfile_ftell_failure_stream = file->log;
	jfile_fail_ftell_once = 1;
	errno = 0;
	JFile_clipLogToLastCompletedTransaction(file);
	if (file->file != NULL || file->log != NULL || errno != EIO) {
		fprintf(stderr, "journal clipping failure left a database stream open\n");
		goto done;
	}
	jfile_ftell_failure_stream = NULL;
	jfile_fail_ftell_once = 0;
	JFile_open(file);
	if (NULL == file->file || NULL == file->log ||
		file->maxPos != 0 || JFile_logSize(file) != 0) {
		fprintf(stderr, "incomplete journal was not discarded after failed clipping\n");
		goto done;
	}
	JFile_close(file);

	/* A failed journal flush must close the data stream after log teardown. */
	path_len = snprintf(path, sizeof(path), "jfile_log_sync_failure_test_%ld",
		(long)getpid());
	if (path_len < 0 || (size_t)path_len >= sizeof(path))
		goto done;
	JFile_setPath_(file, path);
	JFile_remove(file);
	JFile_open(file);
	if (NULL == file->file || NULL == file->log ||
		JFile_fwrite(file, (void *)pending, sizeof(pending), 1) != 1)
		goto done;
	jfile_failure_stream = file->log;
	jfile_fail_fflush_once = 1;
	errno = 0;
	JFile_commitToLog(file);
	if (file->file != NULL || file->log != NULL || errno != EIO) {
		fprintf(stderr, "journal flush failure left the data stream open\n");
		goto done;
	}
	jfile_failure_stream = NULL;
	jfile_fail_fflush_once = 0;
	JFile_open(file);
	if (NULL == file->file || NULL == file->log ||
		file->maxPos != 0 || JFile_logSize(file) != 0) {
		fprintf(stderr, "failed journal flush left an incomplete transaction\n");
		goto done;
	}
	JFile_close(file);

	/* Direct-write durability failure must not leave the companion log open. */
	path_len = snprintf(path, sizeof(path), "jfile_data_sync_failure_test_%ld",
		(long)getpid());
	if (path_len < 0 || (size_t)path_len >= sizeof(path))
		goto done;
	JFile_setPath_(file, path);
	JFile_remove(file);
	JFile_setJournalingOn_(file, 0);
	JFile_open(file);
	if (NULL == file->file || NULL == file->log ||
		JFile_fwrite(file, (void *)payload, sizeof(payload), 1) != 1)
		goto done;
	jfile_failure_stream = file->file;
	jfile_fail_fflush_once = 1;
	errno = 0;
	JFile_commitToLog(file);
	if (file->file != NULL || file->log != NULL || errno != EIO) {
		fprintf(stderr, "direct-write durability failure left the journal stream open\n");
		goto done;
	}
	jfile_failure_stream = NULL;
	jfile_fail_fflush_once = 0;

	passed = 1;

done:
	jfile_failure_stream = NULL;
	jfile_fail_fwrite_call = 0;
	jfile_ftell_failure_stream = NULL;
	jfile_fail_ftell_once = 0;
	JFile_remove(file);
	JFile_free(file);
	return passed;
}

#endif

int main(void)
{
	JFile *file = NULL;
	JFile *linked_file = NULL;
	const char *first = "first-committed-value";
	const char *second = "second-committed-value";
	const char *pending = "uncommitted-tail";
	size_t first_size = strlen(first) + 1;
	size_t second_size = strlen(second) + 1;
	char path[128];
	char link_path[128] = {0};
	long committed_log_end;
	int path_len;
	int result = EXIT_FAILURE;

	if (!test_journaling_mode_transition()) {
		fprintf(stderr, "mid-open journaling-mode change corrupted journal replay\n");
		goto done;
	}
	if (!test_truncate_commits_pending_journal_once()) {
		fprintf(stderr, "truncate closed streams while a journal commit was pending\n");
		goto done;
	}
#ifdef JFILE_TEST_LINK_WRAP
	if (!test_failed_journal_rollback_flush_closes_stream()) {
		fprintf(stderr, "failed journal rollback flush did not fail closed\n");
		goto done;
	}
	if (!test_needs_sync_reports_ftell_failure()) {
		fprintf(stderr, "JFile dirty-state query ignored ftell failure\n");
		goto done;
	}
	if (!test_write_log_if_needed_fails_closed_on_ftell_error()) {
		fprintf(stderr, "JFile log replay helper ignored a failed position query\n");
		goto done;
	}
	if (!test_jfile_io_entry_points_reject_incomplete_stream_pair()) {
		fprintf(stderr, "JFile read/write APIs accepted an incomplete journal pair\n");
		goto done;
	}
	if (!test_journal_metadata_apis_reject_incomplete_pairs()) {
		fprintf(stderr, "JFile journal metadata APIs accepted an incomplete stream pair\n");
		goto done;
	}
	if (!test_maintenance_persistence_failures_close_both_streams()) {
		fprintf(stderr, "JFile maintenance failure left a partial stream pair open\n");
		goto done;
	}
	if (!test_journal_write_rollback_failures_close_pair()) {
		fprintf(stderr, "journal write rollback failure left a partial stream pair open\n");
		goto done;
	}
	if (!test_sync_persistence_failures_close_both_streams()) {
		fprintf(stderr, "JFile sync failure left a partial stream pair open\n");
		goto done;
	}
	if (!test_missing_journal_commit_methods_fail_closed()) {
		fprintf(stderr, "commit APIs did not fail closed after journal loss\n");
		goto done;
	}
	if (!test_metadata_queries_close_incomplete_pairs()) {
		fprintf(stderr, "JFile metadata queries did not close incomplete stream pairs\n");
		goto done;
	}
	if (!test_missing_data_stream_fails_closed()) {
		fprintf(stderr, "JFile APIs did not fail closed after data stream loss\n");
		goto done;
	}
	if (!test_file_position_failure_closes_streams()) {
		fprintf(stderr, "JFile data position query failure did not fail closed\n");
		goto done;
	}
	if (!test_journal_failures_close_both_streams()) {
		fprintf(stderr, "JFile journal failure did not close both streams and recover safely\n");
		goto done;
	}
	if (!test_hard_sync_retries_are_bounded()) {
		fprintf(stderr, "JFile hard-sync EINTR retry regression failed\n");
		goto done;
	}
#endif

	file = JFile_new();
	if (NULL == file) {
		fprintf(stderr, "JFile_new failed\n");
		return EXIT_FAILURE;
	}
	if (!test_path_setter_aliases()) {
		fprintf(stderr, "JFile path setters did not preserve aliased source storage\n");
		goto done;
	}
	if (!test_path_setters_reject_open_streams()) {
		fprintf(stderr, "JFile path setters mutated a live stream or rejected a closed instance\n");
		goto done;
	}
	errno = 0;
	if (JFile_hardSyncFileDescriptor_(file, -1) != -1 || errno != EBADF) {
		fprintf(stderr, "invalid sync descriptor did not report EBADF\n");
		goto done;
	}
	path_len = snprintf(path, sizeof(path), "jfile_journal_test_%ld", (long)getpid());
	if (path_len < 0 || (size_t)path_len >= sizeof(path)) {
		fprintf(stderr, "unable to construct journal test path\n");
		goto done;
	}
	path_len = snprintf(link_path, sizeof(link_path), "%s.link", path);
	if (path_len < 0 || (size_t)path_len >= sizeof(link_path)) {
		fprintf(stderr, "unable to construct symlink test path\n");
		goto done;
	}
	JFile_setPath_(file, path);
	JFile_remove(file);
	JFile_open(file);
	if (NULL == file->file || NULL == file->log) {
		fprintf(stderr, "journal fixture failed to open\n");
		goto done;
	}
	if (JFile_hardSyncFileDescriptor_(file, fileno(file->file)) != 0) {
		fprintf(stderr, "valid sync descriptor did not report success\n");
		goto done;
	}
	if (!file_is_private_owned_regular(file->path) ||
		!file_is_private_owned_regular(file->logPath)) {
		fprintf(stderr, "managed data or journal file is not private and owned\n");
		goto done;
	}

	/*
	 * Reject impossible byte spans before touching the underlying stream.
	 * Offsets beyond EOF make these probes safe even on the unfixed code.
	 */
	{
		unsigned char read_probe = 0;
		size_t too_large = (size_t)LONG_MAX + (size_t)1;
		long saved_logical_pos = file->pos;
		long saved_stream_pos = ftell(file->file);

		if (saved_stream_pos < 0) {
			fprintf(stderr, "unable to capture stream position for fread bounds test\n");
			goto done;
		}
		file->pos = LONG_MAX;
		if (JFile_fread(file, &read_probe, too_large, 1) != 0 ||
			ftell(file->file) != saved_stream_pos ||
			file->pos != LONG_MAX) {
			fprintf(stderr, "oversized fread changed stream or logical position\n");
			goto done;
		}
		file->pos = LONG_MAX - 1;
		if (JFile_fread(file, &read_probe, 2, 1) != 0 ||
			ftell(file->file) != saved_stream_pos ||
			file->pos != LONG_MAX - 1) {
			fprintf(stderr, "overflowing fread span changed stream or logical position\n");
			goto done;
		}
		file->pos = saved_logical_pos;
		if (fseek(file->file, saved_stream_pos, SEEK_SET) != 0) {
			fprintf(stderr, "unable to restore stream after fread bounds test\n");
			goto done;
		}
	}

	/* Both managed data files and journals must be single-link files. */
	if (link(path, link_path) != 0) {
		fprintf(stderr, "unable to create hard-linked data-file fixture\n");
		goto done;
	}
	linked_file = JFile_new();
	if (NULL == linked_file) {
		fprintf(stderr, "unable to allocate hard-linked data-file fixture\n");
		goto done;
	}
	JFile_setPath_(linked_file, link_path);
	JFile_open(linked_file);
	if (linked_file->file != NULL || linked_file->log != NULL) {
		fprintf(stderr, "managed file open accepted a hard-linked data file\n");
		goto done;
	}
	JFile_close(linked_file);
	JFile_free(linked_file);
	linked_file = NULL;
	if (unlink(link_path) != 0) {
		fprintf(stderr, "unable to remove hard-linked data-file fixture\n");
		goto done;
	}

	if (link(file->logPath, link_path) != 0) {
		fprintf(stderr, "unable to create hard-linked journal fixture\n");
		goto done;
	}
	linked_file = JFile_new();
	if (NULL == linked_file) {
		fprintf(stderr, "unable to allocate hard-linked journal fixture\n");
		goto done;
	}
	JFile_setPath_(linked_file, path);
	JFile_open(linked_file);
	if (linked_file->file != NULL || linked_file->log != NULL) {
		fprintf(stderr, "managed file open accepted a hard-linked journal\n");
		goto done;
	}
	JFile_close(linked_file);
	JFile_free(linked_file);
	linked_file = NULL;
	if (unlink(link_path) != 0) {
		fprintf(stderr, "unable to remove hard-linked journal fixture\n");
		goto done;
	}

	/* A pre-existing symlink must never be followed as a managed data file. */
	if (symlink(path, link_path) != 0) {
		fprintf(stderr, "unable to create managed-file symlink fixture\n");
		goto done;
	}
	linked_file = JFile_new();
	if (NULL == linked_file) {
		fprintf(stderr, "unable to allocate symlink rejection fixture\n");
		goto done;
	}
	JFile_setPath_(linked_file, link_path);
	JFile_open(linked_file);
	if (linked_file->file != NULL || linked_file->log != NULL) {
		fprintf(stderr, "managed file open followed a symlink\n");
		goto done;
	}
	JFile_remove(linked_file);
	JFile_free(linked_file);
	linked_file = NULL;

	if (JFile_fwrite(file, (void *)first, first_size, 1) != 1) {
		fprintf(stderr, "failed to append the first journal record\n");
		goto done;
	}
	JFile_commitToLog(file);
	if (!JFile_verifyLog(file)) {
		fprintf(stderr, "committed journal failed structural verification\n");
		goto done;
	}
	if (fseek(file->file, 0, SEEK_END) != 0 || ftell(file->file) != 0) {
		fprintf(stderr, "journal commit modified the data file before replay\n");
		goto done;
	}
	if (!JFile_applyLogToFile(file) || !file_contains(file, 0, first) ||
		!JFile_verifyLog(file)) {
		fprintf(stderr, "committed journal did not replay while retaining evidence\n");
		goto done;
	}
	if (!JFile_applyLogToFile(file) || !file_contains(file, 0, first)) {
		fprintf(stderr, "replaying the same committed journal was not idempotent\n");
		goto done;
	}
	if (JFile_clipLog(file) != 0 || JFile_logSize(file) != 0) {
		fprintf(stderr, "applied journal could not be safely clipped\n");
		goto done;
	}

	JFile_setPosition_(file, (long)first_size);
	if (JFile_fwrite(file, (void *)second, second_size, 1) != 1) {
		fprintf(stderr, "failed to append the second journal record\n");
		goto done;
	}
	JFile_commitToLog(file);
	if (!JFile_verifyLog(file)) {
		fprintf(stderr, "second committed journal failed verification\n");
		goto done;
	}
	committed_log_end = (long)JFile_logSize(file);
	if (committed_log_end <= 0) {
		fprintf(stderr, "committed journal has an invalid physical length\n");
		goto done;
	}

	/* Keep a complete uncommitted item after the last durable transaction. */
	JFile_setPosition_(file, (long)(first_size + second_size));
	if (JFile_fwrite(file, (void *)pending, strlen(pending) + 1, 1) != 1 ||
		JFile_lastCommitPosition(file) != committed_log_end) {
		fprintf(stderr, "scanner did not preserve the prior committed boundary\n");
		goto done;
	}
	if (JFile_verifyLog(file)) {
		fprintf(stderr, "journal with an uncommitted item was accepted as committed\n");
		goto done;
	}

	/* Reproduce a torn header after closing stdio, like a power-loss tail. */
	JFile_close(file);
	if (append_crash_tail(file->logPath) != 0) {
		fprintf(stderr, "failed to append and sync the interrupted journal byte\n");
		goto done;
	}
	JFile_open(file);
	if (NULL == file->file || NULL == file->log ||
		!file_contains(file, 0, first) ||
		!file_contains(file, (long)first_size, second)) {
		fprintf(stderr, "startup recovery did not replay complete transactions\n");
		goto done;
	}
	if (fseek(file->file, 0, SEEK_END) != 0 ||
		ftell(file->file) != (long)(first_size + second_size) ||
		JFile_logSize(file) != 0) {
		fprintf(stderr, "startup recovery retained an interrupted journal tail\n");
		goto done;
	}
	/* Zero-length records are not emitted by JFile_fwrite and must not verify. */
	JFile_close(file);
	{
		long zero_position = 0;
		size_t zero_payload = 0;
		unsigned char terminator = JFILE_END_TRANSACTION;
		int fd = open(file->logPath, O_WRONLY | O_TRUNC | O_CLOEXEC);
		int write_failed = 0;

		if (fd < 0 ||
			write(fd, &zero_position, sizeof(zero_position)) !=
				(ssize_t)sizeof(zero_position) ||
			write(fd, &zero_payload, sizeof(zero_payload)) !=
				(ssize_t)sizeof(zero_payload) ||
			write(fd, &terminator, sizeof(terminator)) !=
				(ssize_t)sizeof(terminator) ||
			fsync(fd) != 0)
			write_failed = 1;
		if (fd >= 0 && close(fd) != 0)
			write_failed = 1;
		if (write_failed) {
			fprintf(stderr, "unable to create zero-length journal fixture\n");
			goto done;
		}
	}
	file->log = JFile_openManagedFile_(file->logPath, NULL);
	if (NULL == file->log || JFile_verifyLog(file)) {
		fprintf(stderr, "zero-length journal record was accepted\n");
		goto done;
	}

	result = EXIT_SUCCESS;

done:
	if (linked_file) {
		JFile_close(linked_file);
		JFile_free(linked_file);
	}
	if (link_path[0])
		unlink(link_path);
	JFile_remove(file);
	JFile_free(file);
	return result;
}
