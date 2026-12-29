#define _GNU_SOURCE
#include <errno.h>
#include <stdio.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

static char test_notify_dir[512];
static char test_incomplete_dir[512];
static int test_openat_create_failure_on;
static int test_openat_create_calls;
static int test_unlinkat_eintr_remaining;
static int test_unlinkat_calls;
static int test_fstat_calls;
static int test_fstat_eintr_start_call;
static int test_fstat_eintr_remaining;
static int test_sleep_calls;
static int test_sleep_eintr_remaining;
static int test_fprintf_clobber_errno;

static int notify_rc_status_test_fprintf(FILE *stream, const char *format, ...);
static int notify_rc_status_test_openat(int dir_fd, const char *name,
					int flags, mode_t mode);
static int notify_rc_status_test_unlinkat(int dir_fd, const char *name,
						  int flags);
static int notify_rc_status_test_fstat(int fd, struct stat *st);
static unsigned int notify_rc_status_test_sleep(unsigned int seconds);

#define DIR_RC_NOTIFY test_notify_dir
#define DIR_RC_INCOMPLETE test_incomplete_dir
#define RC_NOTIFY_OWNER geteuid()
#define RC_NOTIFY_QUEUE_OPENAT notify_rc_status_test_openat
#define RC_NOTIFY_QUEUE_UNLINKAT notify_rc_status_test_unlinkat
#define RC_NOTIFY_QUEUE_FSTAT notify_rc_status_test_fstat
#define RC_NOTIFY_SLEEP notify_rc_status_test_sleep
#define kill notify_rc_status_test_kill
#define fprintf notify_rc_status_test_fprintf
#include "../notify_rc.c"
#undef fprintf
#undef kill
#undef RC_NOTIFY_QUEUE_OPENAT
#undef RC_NOTIFY_QUEUE_UNLINKAT
#undef RC_NOTIFY_QUEUE_FSTAT
#undef RC_NOTIFY_SLEEP

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

static int test_kill_calls;
static int test_kill_failure;

static int
notify_rc_status_test_openat(int dir_fd, const char *name, int flags, mode_t mode)
{
	if (flags & O_CREAT) {
		++test_openat_create_calls;
		if (test_openat_create_failure_on > 0 &&
		    test_openat_create_calls == test_openat_create_failure_on) {
			errno = EIO;
			return -1;
		}
	}
	return openat(dir_fd, name, flags, mode);
}

static int
notify_rc_status_test_unlinkat(int dir_fd, const char *name, int flags)
{
	++test_unlinkat_calls;
	if (test_unlinkat_eintr_remaining > 0) {
		--test_unlinkat_eintr_remaining;
		errno = EINTR;
		return -1;
	}
	return unlinkat(dir_fd, name, flags);
}

static int
notify_rc_status_test_fstat(int fd, struct stat *st)
{
	++test_fstat_calls;
	if (test_fstat_eintr_remaining > 0 &&
	    test_fstat_calls >= test_fstat_eintr_start_call) {
		--test_fstat_eintr_remaining;
		errno = EINTR;
		return -1;
	}
	return fstat(fd, st);
}

static unsigned int
notify_rc_status_test_sleep(unsigned int seconds)
{
	assert(seconds == 1);
	++test_sleep_calls;
	if (test_sleep_eintr_remaining > 0) {
		--test_sleep_eintr_remaining;
		return seconds;
	}
	return 0;
}

static int
notify_rc_status_test_fprintf(FILE *stream, const char *format, ...)
{
	(void)stream;
	(void)format;
	if (test_fprintf_clobber_errno)
		errno = EIO;
	return 0;
}

int
notify_rc_status_test_kill(pid_t pid, int signal_number)
{
	assert(pid == 1);
	assert(signal_number == SIGUSR1);
	++test_kill_calls;
	if (test_kill_failure) {
		errno = EPERM;
		return -1;
	}
	return 0;
}

static void
remove_marker(const char *directory, const char *name)
{
	char path[1024];
	int length = snprintf(path, sizeof(path), "%s/%s", directory, name);
	assert(length > 0 && length < (int)sizeof(path));
	(void)unlink(path);
}

static void
assert_marker(const char *directory, const char *name)
{
	char path[1024];
	struct stat st;
	int length = snprintf(path, sizeof(path), "%s/%s", directory, name);
	assert(length > 0 && length < (int)sizeof(path));
	assert(lstat(path, &st) == 0);
	assert(S_ISREG(st.st_mode));
	assert(st.st_uid == geteuid());
	assert(st.st_nlink == 1);
	assert((st.st_mode & 0777) == 0600);
}

static void
assert_marker_absent(const char *directory, const char *name)
{
	char path[1024];
	struct stat st;
	int length = snprintf(path, sizeof(path), "%s/%s", directory, name);
	assert(length > 0 && length < (int)sizeof(path));
	errno = 0;
	assert(lstat(path, &st) < 0 && errno == ENOENT);
}

static void
test_queue_failure_is_reported(void)
{
	assert(mkdir(DIR_RC_NOTIFY, 0700) == 0);
	errno = 0;
	test_fprintf_clobber_errno = 1;
	assert(notify_rc_status("restart_firewall") == -1);
	test_fprintf_clobber_errno = 0;
	assert(errno == ENOENT);
	assert(test_kill_calls == 0);
}

static void
test_success_and_duplicate_queue_are_reported(void)
{
	assert(mkdir(DIR_RC_INCOMPLETE, 0700) == 0);
	assert(notify_rc_status("restart_firewall") == 0);
	assert_marker(DIR_RC_NOTIFY, "restart_firewall");
	assert_marker(DIR_RC_INCOMPLETE, "restart_firewall");
	assert(test_kill_calls == 1);

	assert(notify_rc_status("restart_firewall") == 0);
	assert(test_kill_calls == 2);
}

static void
test_failed_enqueue_retries_incomplete_rollback(void)
{
	test_openat_create_failure_on = 3;
	test_openat_create_calls = 0;
	test_unlinkat_eintr_remaining = 2;
	test_unlinkat_calls = 0;
	errno = 0;
	assert(notify_rc_status("retry_cleanup") == -1);
	assert(errno == EIO);
	assert(test_openat_create_calls == 3);
	assert(test_unlinkat_calls == 3);
	assert(test_unlinkat_eintr_remaining == 0);
	assert_marker_absent(DIR_RC_INCOMPLETE, "retry_cleanup");
	assert(test_kill_calls == 2);
	test_openat_create_failure_on = 0;
}

static void
test_signal_failure_keeps_queued_status_successful(void)
{
	test_kill_failure = 1;
	assert(notify_rc_status("restart_dns") == 0);
	assert_marker(DIR_RC_NOTIFY, "restart_dns");
	assert_marker(DIR_RC_INCOMPLETE, "restart_dns");
	assert(test_kill_calls == 3);
	test_kill_failure = 0;
}

static void
test_wait_retries_after_transient_probe_error(void)
{
	/*
	 * Five setup fstats (two directories, lock inode and two markers)
	 * precede the first completion-marker probe. Force that probe through
	 * its bounded EINTR budget; the next poll succeeds.
	 */
	test_fstat_calls = 0;
	test_fstat_eintr_start_call = 6;
	test_fstat_eintr_remaining = 9;
	test_sleep_calls = 0;
	notify_rc_and_wait("wait_retry", 2);
	assert(test_fstat_calls == 15);
	assert(test_fstat_eintr_remaining == 0);
	assert(test_sleep_calls == 2);
	assert_marker(DIR_RC_NOTIFY, "wait_retry");
	assert_marker(DIR_RC_INCOMPLETE, "wait_retry");
	assert(test_kill_calls == 4);

	remove_marker(DIR_RC_NOTIFY, "wait_retry");
	remove_marker(DIR_RC_INCOMPLETE, "wait_retry");
	test_fstat_eintr_start_call = 0;
}

static void
test_wait_retries_after_interrupted_sleep(void)
{
	/* One interrupted one-second sleep must be completed before advancing. */
	test_sleep_calls = 0;
	test_sleep_eintr_remaining = 1;
	notify_rc_and_wait("sleep_retry", 2);
	assert(test_sleep_calls == 3);
	assert(test_sleep_eintr_remaining == 0);
	assert_marker(DIR_RC_NOTIFY, "sleep_retry");
	assert_marker(DIR_RC_INCOMPLETE, "sleep_retry");
	assert(test_kill_calls == 5);

	remove_marker(DIR_RC_NOTIFY, "sleep_retry");
	remove_marker(DIR_RC_INCOMPLETE, "sleep_retry");
}

static void
test_wait_stops_after_repeated_sleep_interruptions(void)
{
	/* An ongoing signal storm must not trap this caller in an unbounded wait. */
	test_sleep_calls = 0;
	test_sleep_eintr_remaining = RC_NOTIFY_SLEEP_MAX_EINTR_RETRIES + 2;
	notify_rc_and_wait("sleep_retry_exhausted", 1);
	assert(test_sleep_calls == RC_NOTIFY_SLEEP_MAX_EINTR_RETRIES + 1);
	assert(test_sleep_eintr_remaining == 1);
	assert_marker(DIR_RC_NOTIFY, "sleep_retry_exhausted");
	assert_marker(DIR_RC_INCOMPLETE, "sleep_retry_exhausted");
	assert(test_kill_calls == 6);

	remove_marker(DIR_RC_NOTIFY, "sleep_retry_exhausted");
	remove_marker(DIR_RC_INCOMPLETE, "sleep_retry_exhausted");
}

static void
test_invalid_or_unsafe_queue_is_rejected(void)
{
	errno = 0;
	test_fprintf_clobber_errno = 1;
	assert(notify_rc_status("../restart_firewall") == -1);
	test_fprintf_clobber_errno = 0;
	assert(errno == EINVAL);

	remove_marker(DIR_RC_INCOMPLETE, "restart_firewall");
	remove_marker(DIR_RC_INCOMPLETE, "restart_dns");
	remove_marker(DIR_RC_INCOMPLETE, RC_NOTIFY_QUEUE_LOCK_NAME);
	assert(rmdir(DIR_RC_INCOMPLETE) == 0);
	assert(mkdir(DIR_RC_INCOMPLETE, 0777) == 0);
	assert(chmod(DIR_RC_INCOMPLETE, 0777) == 0);
	errno = 0;
	assert(notify_rc_status("restart_upnp") == -1);
	assert(errno == EPERM);
	assert(test_kill_calls == 6);

	remove_marker(DIR_RC_NOTIFY, "restart_firewall");
	remove_marker(DIR_RC_NOTIFY, "restart_dns");
	assert(rmdir(DIR_RC_NOTIFY) == 0);
	assert(rmdir(DIR_RC_INCOMPLETE) == 0);
}

int
main(void)
{
	char root[] = "/tmp/rc-notify-status.XXXXXX";
	int length;

	assert(mkdtemp(root) != NULL);
	length = snprintf(test_notify_dir, sizeof(test_notify_dir), "%s/queue", root);
	assert(length > 0 && length < (int)sizeof(test_notify_dir));
	length = snprintf(test_incomplete_dir, sizeof(test_incomplete_dir), "%s/incomplete", root);
	assert(length > 0 && length < (int)sizeof(test_incomplete_dir));

	test_queue_failure_is_reported();
	test_success_and_duplicate_queue_are_reported();
	test_failed_enqueue_retries_incomplete_rollback();
	test_signal_failure_keeps_queued_status_successful();
	test_wait_retries_after_transient_probe_error();
	test_wait_retries_after_interrupted_sleep();
	test_wait_stops_after_repeated_sleep_interruptions();
	test_invalid_or_unsafe_queue_is_rejected();
	assert(rmdir(root) == 0);
	puts("RC notification enqueue status regression: PASS");
	return 0;
}
