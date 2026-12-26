#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <unistd.h>

#include "lpd_lock_policy.h"

struct lock_script {
	unsigned int interruptions_remaining;
	unsigned int calls;
	int final_error;
	int fail_without_errno;
	int expected_fd;
	int expected_operation;
};

static int
scripted_lock_apply(int fd, int operation, void *context)
{
	struct lock_script *script = (struct lock_script *)context;

	assert(script != NULL);
	assert(fd == script->expected_fd);
	assert(operation == script->expected_operation);
	++script->calls;

	if (script->interruptions_remaining > 0) {
		--script->interruptions_remaining;
		errno = EINTR;
		return -1;
	}
	if (script->final_error != 0) {
		errno = script->final_error;
		return -1;
	}
	if (script->fail_without_errno) {
		errno = 0;
		return -1;
	}
	return 0;
}

static void
test_lock_error_classifies_only_real_contention(void)
{
	assert(lpd_lock_error_is_contention(EACCES));
	assert(lpd_lock_error_is_contention(EAGAIN));
	assert(lpd_lock_error_is_contention(EWOULDBLOCK));
	assert(!lpd_lock_error_is_contention(EINTR));
	assert(!lpd_lock_error_is_contention(EIO));
	assert(!lpd_lock_error_is_contention(EBADF));
	assert(!lpd_lock_error_is_contention(0));
}

static void
test_lock_device_fallback_errno_replaces_tioc_excl_error(void)
{
	int saved_errno = ENOTTY;

	assert(lpd_lock_device_result_with_errno(-1, EWOULDBLOCK,
						 &saved_errno) == -1);
	assert(saved_errno == EWOULDBLOCK);

	saved_errno = ENOTTY;
	assert(lpd_lock_device_result_with_errno(0, EWOULDBLOCK,
						 &saved_errno) == 0);
	assert(saved_errno == 0);

	saved_errno = ENOTTY;
	assert(lpd_lock_device_result_with_errno(-1, 0,
						 &saved_errno) == -1);
	assert(saved_errno == EIO);

	errno = 0;
	assert(lpd_lock_device_result_with_errno(-1, EACCES, NULL) == -1);
	assert(errno == EINVAL);
}

static void
test_flock_unlock_releases_the_exclusive_lock(void)
{
	char path[] = "/tmp/lpd-flock-unlock-XXXXXX";
	int fd, observer;

	fd = mkstemp(path);
	assert(fd >= 0);
	observer = open(path, O_RDWR);
	assert(observer >= 0);
	assert(unlink(path) == 0);

	assert(flock(fd, LOCK_EX) == 0);
	assert(flock(fd, LOCK_UN) == 0);
	assert(flock(observer, LOCK_EX | LOCK_NB) == 0);
	assert(flock(observer, LOCK_UN) == 0);

	assert(close(observer) == 0);
	assert(close(fd) == 0);
}

static void
test_lock_acquisition_succeeds_after_eight_eintr(void)
{
	struct lock_script script;
	memset(&script, 0, sizeof(script));
	script.interruptions_remaining = LPD_LOCK_EINTR_RETRY_LIMIT;
	script.expected_fd = 7;
	script.expected_operation = LOCK_EX;

	assert(lpd_lock_apply_with_retry(7, LOCK_EX, scripted_lock_apply,
					 &script) == 0);
	assert(script.calls == LPD_LOCK_EINTR_RETRY_LIMIT + 1U);
}

static void
test_persistent_eintr_is_bounded_and_preserved(void)
{
	struct lock_script script;
	memset(&script, 0, sizeof(script));
	script.interruptions_remaining = LPD_LOCK_EINTR_RETRY_LIMIT + 1U;
	script.expected_fd = 8;
	script.expected_operation = LOCK_EX;
	errno = 0;

	assert(lpd_lock_apply_with_retry(8, LOCK_EX, scripted_lock_apply,
					 &script) == -1);
	assert(errno == EINTR);
	assert(script.calls == LPD_LOCK_EINTR_RETRY_LIMIT + 1U);
}

static void
test_non_eintr_lock_error_is_not_retried(void)
{
	struct lock_script script;
	memset(&script, 0, sizeof(script));
	script.final_error = EWOULDBLOCK;
	script.expected_fd = 9;
	script.expected_operation = LOCK_EX | LOCK_NB;
	errno = 0;

	assert(lpd_lock_apply_with_retry(9, LOCK_EX | LOCK_NB,
					 scripted_lock_apply, &script) == -1);
	assert(errno == EWOULDBLOCK);
	assert(script.calls == 1U);
}

static void
test_missing_errno_is_normalized_to_eio(void)
{
	struct lock_script script;
	memset(&script, 0, sizeof(script));
	script.fail_without_errno = 1;
	script.expected_fd = 10;
	script.expected_operation = LOCK_EX;
	errno = 0;

	assert(lpd_lock_apply_with_retry(10, LOCK_EX, scripted_lock_apply,
					 &script) == -1);
	assert(errno == EIO);
	assert(script.calls == 1U);
}

static void
test_invalid_arguments_fail_before_calling_lock(void)
{
	struct lock_script script;
	memset(&script, 0, sizeof(script));
	script.expected_fd = 11;
	script.expected_operation = LOCK_EX;
	errno = 0;
	assert(lpd_lock_apply_with_retry(-1, LOCK_EX, scripted_lock_apply,
					 &script) == -1);
	assert(errno == EINVAL);
	assert(script.calls == 0U);

	errno = 0;
	assert(lpd_lock_apply_with_retry(11, LOCK_EX, NULL, &script) == -1);
	assert(errno == EINVAL);
	assert(script.calls == 0U);
}

int
main(void)
{
	test_lock_error_classifies_only_real_contention();
	test_lock_device_fallback_errno_replaces_tioc_excl_error();
	test_flock_unlock_releases_the_exclusive_lock();
	test_lock_acquisition_succeeds_after_eight_eintr();
	test_persistent_eintr_is_bounded_and_preserved();
	test_non_eintr_lock_error_is_not_retried();
	test_missing_errno_is_normalized_to_eio();
	test_invalid_arguments_fail_before_calling_lock();
	puts("LPRng LockDevice fallback errno regression: PASS");
	puts("LPRng flock unlock operation regression: PASS");
	puts("LPRng bounded lock acquisition EINTR regression: PASS");
	return 0;
}
