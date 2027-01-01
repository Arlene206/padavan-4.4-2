#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "dhcp6c_callback_generation_policy.h"

static void callback_test_cleanup_session_files(const char *path);

static void callback_test_cleanup_session_files(const char *path);

static int callback_test_owner_lock_calls;
static int callback_test_owner_lock_result = 73;
static unsigned long callback_test_owner_lock_generation = 41UL;

static int
callback_test_owner_lock(const char *path, unsigned long *generation,
			 int allow_empty)
{
	assert(path && path[0]);
	assert(generation != NULL);
	assert(allow_empty == 1);
	callback_test_owner_lock_calls++;
	*generation = callback_test_owner_lock_generation;
	errno = ERANGE;
	return callback_test_owner_lock_result;
}

static void
test_owner_lock_reuses_retained_fd_and_rejects_unowned_poison(void)
{
	unsigned long generation;
	int fd;

	generation = 0UL;
	callback_test_owner_lock_calls = 0;
	errno = EDOM;
	fd = dhcp6c_callback_session_owner_lock_with(
		91, 17UL, 1, "/tmp/dhcp6c-owner-test.state", &generation, 1,
		callback_test_owner_lock);
	assert(fd == 91 && generation == 17UL);
	assert(callback_test_owner_lock_calls == 0);
	assert(errno == 0);

	generation = 0UL;
	errno = 0;
	assert(dhcp6c_callback_session_owner_lock_with(
		-1, 0UL, 1, "/tmp/dhcp6c-owner-test.state", &generation, 1,
		callback_test_owner_lock) == -1);
	assert(errno == EBUSY);
	assert(callback_test_owner_lock_calls == 0);

	generation = 0UL;
	errno = EDOM;
	assert(dhcp6c_callback_session_owner_lock_with(
		-1, 0UL, 0, "/tmp/dhcp6c-owner-test.state", &generation, 1,
		callback_test_owner_lock) == callback_test_owner_lock_result);
	assert(generation == callback_test_owner_lock_generation);
	assert(callback_test_owner_lock_calls == 1);
	assert(errno == 0);

	errno = 0;
	assert(dhcp6c_callback_session_owner_lock_with(
		-1, 0UL, 0, NULL, &generation, 1,
		callback_test_owner_lock) == -1);
	assert(errno == EINVAL);
}

static void
test_start_rollback_only_owns_a_live_client_from_this_attempt(void)
{
	assert(dhcp6c_callback_start_owns_client(0, 0, 0) == 1);
	assert(dhcp6c_callback_start_owns_client(0, 1, 0) == 0);
	assert(dhcp6c_callback_start_owns_client(0, 1, EIO) == 1);
	assert(dhcp6c_callback_start_owns_client(-1, 0, 0) == 0);
	assert(dhcp6c_callback_start_owns_client(-1, 1, EIO) == 0);
	assert(dhcp6c_callback_start_owns_client(0, 2, EIO) == 0);
}

static void
test_start_preflight_requires_a_proven_absent_client(void){
	assert(dhcp6c_start_presence_status(1, 0, 0) == 0);
	assert(dhcp6c_start_presence_status(0, 1, 0) == EBUSY);
	assert(dhcp6c_start_presence_status(0, 0, EACCES) == EACCES);
	assert(dhcp6c_start_presence_status(0, 0, 0) == EIO);
	assert(dhcp6c_start_presence_status(1, 1, 0) == EINVAL);
}

static void
test_strict_generation_parsing_and_interface_identity(void){
	unsigned long generation;

	assert(dhcp6c_callback_generation_parse("1", &generation) == 0);
	assert(generation == 1);
	assert(dhcp6c_callback_generation_parse("184467440737095516160", &generation) == -1);
	assert(dhcp6c_callback_generation_parse("", &generation) == -1);
	assert(dhcp6c_callback_generation_parse("0", &generation) == -1);
	assert(dhcp6c_callback_generation_parse("01", &generation) == -1);
	assert(dhcp6c_callback_generation_parse("+1", &generation) == -1);
	assert(dhcp6c_callback_generation_parse("-1", &generation) == -1);
	assert(dhcp6c_callback_generation_parse("1x", &generation) == -1);

	assert(dhcp6c_callback_generation_matches("7", 7, "eth0", "eth0"));
	assert(!dhcp6c_callback_generation_matches("6", 7, "eth0", "eth0"));
	assert(!dhcp6c_callback_generation_matches("7", 7, "eth0", "eth1"));
	assert(!dhcp6c_callback_generation_matches("7", 7, NULL, "eth0"));
	assert(!dhcp6c_callback_generation_matches("7", 0, "eth0", "eth0"));
}

static void
test_generation_overflow_and_format(void)
{
	unsigned long next;
	char text[sizeof(unsigned long) * CHAR_BIT + 2];

	assert(dhcp6c_callback_generation_next(0, &next) == 0 && next == 1);
	assert(dhcp6c_callback_generation_next(ULONG_MAX, &next) == -1);
	assert(dhcp6c_callback_generation_format(42, text, sizeof(text)) == 0);
	assert(strcmp(text, "42") == 0);
	assert(dhcp6c_callback_generation_format(0, text, sizeof(text)) == -1);
}

static void
test_primary_operation_errno_survives_cleanup_failure(void)
{
	assert(dhcp6c_callback_primary_errno(EBUSY, EIO) == EBUSY);
	assert(dhcp6c_callback_primary_errno(0, EIO) == EIO);
	assert(dhcp6c_callback_primary_errno(0, 0) == EIO);
	assert(dhcp6c_callback_primary_errno(EPERM, 0) == EPERM);
}

static void
test_negative_status_errno_uses_operation_errno_or_eio(void)
{
	assert(dhcp6c_callback_negative_status_errno(-1, ENOSPC) == ENOSPC);
	assert(dhcp6c_callback_negative_status_errno(-1, 0) == EIO);
	assert(dhcp6c_callback_negative_status_errno(-7, EACCES) == EACCES);
	/* Positive status and success use the status return, not errno. */
	assert(dhcp6c_callback_negative_status_errno(EBUSY, ENOSPC) == 0);
	assert(dhcp6c_callback_negative_status_errno(0, ENOSPC) == 0);
}

static int fake_unsetenv_calls;

static int
fake_unsetenv_failure(const char *name)
{
	fake_unsetenv_calls++;
	if (strcmp(name, "CALLBACK_IFNAME") == 0) {
		errno = EBUSY;
		return -1;
	}
	if (strcmp(name, "CALLBACK_GENERATION") == 0) {
		errno = EIO;
		return -1;
	}
	errno = EINVAL;
	return -1;
}

static int
fake_unsetenv_success_with_errno(const char *name)
{
	fake_unsetenv_calls++;
	if (strcmp(name, "CALLBACK_IFNAME") == 0)
		errno = ERANGE;
	else {
		assert(strcmp(name, "CALLBACK_GENERATION") == 0);
		errno = EACCES;
	}
	return 0;
}

static void
test_environment_cleanup_success_discards_callback_errno(void)
{
	fake_unsetenv_calls = 0;
	errno = EDOM;
	assert(dhcp6c_callback_environment_clear(
		"CALLBACK_IFNAME", "CALLBACK_GENERATION",
		fake_unsetenv_success_with_errno) == 0);
	assert(fake_unsetenv_calls == 2);
	assert(errno == 0);
}

static void
test_environment_cleanup_attempts_both_and_preserves_first_error(void)
{
	fake_unsetenv_calls = 0;
	errno = 0;
	assert(dhcp6c_callback_environment_clear(
		"CALLBACK_IFNAME", "CALLBACK_GENERATION",
		fake_unsetenv_failure) == -1);
	assert(fake_unsetenv_calls == 2);
	assert(errno == EBUSY);
}

static void
test_environment_cleanup_success(void)
{
	assert(setenv("PADAVAN_DHCP6C_TEST_IFNAME", "wan0", 1) == 0);
	assert(setenv("PADAVAN_DHCP6C_TEST_GENERATION", "7", 1) == 0);
	assert(dhcp6c_callback_environment_clear(
		"PADAVAN_DHCP6C_TEST_IFNAME", "PADAVAN_DHCP6C_TEST_GENERATION",
		unsetenv) == 0);
	assert(getenv("PADAVAN_DHCP6C_TEST_IFNAME") == NULL);
	assert(getenv("PADAVAN_DHCP6C_TEST_GENERATION") == NULL);
}

static void
test_successful_start_with_environment_cleanup_failure_requires_stop(void)
{
	assert(dhcp6c_callback_start_requires_stop(0, -1));
	assert(dhcp6c_callback_start_requires_stop(0, EIO));
	assert(!dhcp6c_callback_start_requires_stop(0, 0));
	assert(!dhcp6c_callback_start_requires_stop(-1, EIO));
	assert(!dhcp6c_callback_start_requires_stop(-1, 0));
}

static void
test_start_errno_uses_cleanup_error_after_successful_launch(void)
{
	/* errno may be stale after a successful eval()/launch. */
	assert(dhcp6c_callback_start_errno(0, EBUSY, -1, EIO) == EIO);
	assert(dhcp6c_callback_start_errno(0, EBUSY, 0, 0) == 0);
	/* Preserve a real launch error ahead of a secondary cleanup error. */
	assert(dhcp6c_callback_start_errno(-1, ENOENT, -1, EIO) == ENOENT);
	assert(dhcp6c_callback_start_errno(-1, 0, -1, EIO) == EIO);
	assert(dhcp6c_callback_start_errno(-1, 0, 0, 0) == EIO);
}

static void
test_callback_does_not_create_missing_generation_file(void)
{
	char path[] = "/tmp/dhcp6c-callback-missing-XXXXXX";
	unsigned long generation;
	int fd;

	fd = mkstemp(path);
	assert(fd >= 0);
	assert(close(fd) == 0);
	assert(unlink(path) == 0);

	errno = 0;
	assert(dhcp6c_callback_session_lock(path, &generation, 0) == -1);
	assert(errno == ENOENT);
	assert(access(path, F_OK) == -1 && errno == ENOENT);
	callback_test_cleanup_session_files(path);
}

static void
test_symlink_session_lock_file_is_rejected(void)
{
	char path[] = "/tmp/dhcp6c-callback-lock-path-XXXXXX";
	char target[] = "/tmp/dhcp6c-callback-lock-target-XXXXXX";
	char lock_path[512];
	unsigned long generation;
	int fd, length;

	fd = mkstemp(path);
	assert(fd >= 0);
	assert(close(fd) == 0);
	assert(unlink(path) == 0);
	fd = mkstemp(target);
	assert(fd >= 0);
	assert(close(fd) == 0);
	length = snprintf(lock_path, sizeof(lock_path), "%s.lock", path);
	assert(length > 0 && (size_t)length < sizeof(lock_path));
	assert(symlink(target, lock_path) == 0);

	errno = 0;
	assert(dhcp6c_callback_session_lock(path, &generation, 1) == -1);
	assert(errno == ELOOP);
	assert(access(target, F_OK) == 0);
	assert(unlink(lock_path) == 0);
	assert(unlink(target) == 0);
}

static void
test_symlink_state_file_is_rejected(void)
{
	char target[] = "/tmp/dhcp6c-callback-target-XXXXXX";
	char path[] = "/tmp/dhcp6c-callback-link-XXXXXX";
	unsigned long generation;
	int fd;

	fd = mkstemp(target);
	assert(fd >= 0);
	assert(write(fd, "1\n", 2) == 2);
	assert(close(fd) == 0);
	fd = mkstemp(path);
	assert(fd >= 0);
	assert(close(fd) == 0);
	assert(unlink(path) == 0);
	assert(symlink(target, path) == 0);

	assert(dhcp6c_callback_session_lock(path, &generation, 1) == -1);
	assert(access(target, F_OK) == 0);
	callback_test_cleanup_session_files(path);
	assert(unlink(target) == 0);
}

struct callback_observation {
	unsigned long generation;
	int accepted;
	int status;
};

static void
run_stop_fencing_case(int stop_status, int expected_accept,
		      unsigned long expected_generation)
{
	char path[] = "/tmp/dhcp6c-callback-policy-XXXXXX";
	unsigned long generation, next;
	int fd, ready_pipe[2], result_pipe[2], started, child_status;
	struct callback_observation observed;
	pid_t child;
	ssize_t count;

	fd = mkstemp(path);
	assert(fd >= 0);
	assert(close(fd) == 0);
	assert(unlink(path) == 0);

	fd = dhcp6c_callback_session_lock(path, &generation, 1);
	assert(fd >= 0 && generation == 0);
	assert(dhcp6c_callback_generation_next(generation, &next) == 0);
	assert(dhcp6c_callback_session_write(path, fd, next) == 0);
	assert(dhcp6c_callback_session_unlock(fd) == 0);

	/* Hold the same lock stop_dhcp6c() keeps across kill_services(). */
	fd = dhcp6c_callback_session_lock(path, &generation, 0);
	assert(fd >= 0 && generation == 1);
	assert(pipe(ready_pipe) == 0);
	assert(pipe(result_pipe) == 0);
	child = fork();
	assert(child >= 0);
	if (child == 0) {
		int child_fd;
		unsigned long child_generation;

		close(ready_pipe[0]);
		close(result_pipe[0]);
		close(fd);
		started = 1;
		if (write(ready_pipe[1], &started, sizeof(started)) !=
		    (ssize_t)sizeof(started))
			_exit(2);
		close(ready_pipe[1]);
		observed.generation = 0;
		observed.accepted = 0;
		observed.status = 0;
		child_fd = dhcp6c_callback_session_lock(path, &child_generation, 0);
		if (child_fd < 0) {
			observed.status = 1;
		} else {
			observed.generation = child_generation;
			observed.accepted = dhcp6c_callback_generation_matches(
				"1", child_generation, "eth0", "eth0");
			if (dhcp6c_callback_session_unlock(child_fd) != 0)
				observed.status = 2;
		}
		if (write(result_pipe[1], &observed, sizeof(observed)) !=
		    (ssize_t)sizeof(observed))
			_exit(3);
		close(result_pipe[1]);
		_exit(observed.status == 0 ? 0 : 4);
	}

	close(ready_pipe[1]);
	close(result_pipe[1]);
	assert(read(ready_pipe[0], &started, sizeof(started)) ==
	       (ssize_t)sizeof(started));
	close(ready_pipe[0]);
	/* Let the child reach its fcntl() attempt while the parent owns the lock. */
	usleep(20000);

	/* A failed kill leaves the prior generation intact; success fences it. */
	if (stop_status == 0) {
		assert(dhcp6c_callback_generation_next(generation, &next) == 0);
		assert(dhcp6c_callback_session_write(path, fd, next) == 0);
	}
	assert(dhcp6c_callback_session_unlock(fd) == 0);

	count = read(result_pipe[0], &observed, sizeof(observed));
	close(result_pipe[0]);
	assert(count == (ssize_t)sizeof(observed));
	assert(waitpid(child, &child_status, 0) == child);
	assert(WIFEXITED(child_status) && WEXITSTATUS(child_status) == 0);
	assert(observed.status == 0);
	assert(observed.accepted == expected_accept);
	assert(observed.generation == expected_generation);

	fd = dhcp6c_callback_session_lock(path, &generation, 0);
	assert(fd >= 0 && generation == expected_generation);
	assert(dhcp6c_callback_session_unlock(fd) == 0);
	callback_test_cleanup_session_files(path);
}



static unsigned int callback_test_read_interruptions;
static unsigned int callback_test_read_interruptions_per_chunk;
static size_t callback_test_read_chunk_limit;
static unsigned int callback_test_write_interruptions;
static unsigned int callback_test_write_interruptions_per_chunk;
static size_t callback_test_write_chunk_limit;

static ssize_t
callback_test_read_with_interruptions(int fd, void *buffer, size_t length)
{
	ssize_t count;

	if (callback_test_read_interruptions > 0U) {
		--callback_test_read_interruptions;
		errno = EINTR;
		return -1;
	}
	if (callback_test_read_chunk_limit > 0U &&
	    length > callback_test_read_chunk_limit)
		length = callback_test_read_chunk_limit;
	count = read(fd, buffer, length);
	if (count > 0)
		callback_test_read_interruptions =
			callback_test_read_interruptions_per_chunk;
	return count;
}

static ssize_t
callback_test_write_with_interruptions(int fd, const void *buffer,
				       size_t length)
{
	ssize_t count;

	if (callback_test_write_interruptions > 0U) {
		--callback_test_write_interruptions;
		errno = EINTR;
		return -1;
	}
	if (callback_test_write_chunk_limit > 0U &&
	    length > callback_test_write_chunk_limit)
		length = callback_test_write_chunk_limit;
	count = write(fd, buffer, length);
	if (count > 0)
		callback_test_write_interruptions =
			callback_test_write_interruptions_per_chunk;
	return count;
}

static void
callback_test_create_state_file(char *path, const char *contents)
{
	int fd;
	size_t length;

	fd = mkstemp(path);
	assert(fd >= 0);
	length = strlen(contents);
	assert(write(fd, contents, length) == (ssize_t)length);
	assert(close(fd) == 0);
}

static void
test_poison_marker_survives_owner_process_exit_and_owner_recovery(void)
{
	char path[] = "/tmp/dhcp6c-callback-poison-XXXXXX";
	unsigned long generation, callback_generation;
	int fd, callback_fd, poisoned, child_status, retain_lock;
	pid_t poison_owner, callback_child;

	callback_test_create_state_file(path, "31\n");

	/* The PPP rc applet exits without unlocking its poisoned owner fd. */
	poison_owner = fork();
	assert(poison_owner >= 0);
	if (poison_owner == 0) {
		fd = dhcp6c_callback_session_lock(path, &generation, 0);
		if (fd < 0 || generation != 31UL)
			_exit(2);
		if (dhcp6c_callback_session_lock_mark_poisoned(fd, 1) != 0)
			_exit(3);
		_exit(0);
	}
	assert(waitpid(poison_owner, &child_status, 0) == poison_owner);
	assert(WIFEXITED(child_status) && WEXITSTATUS(child_status) == 0);

	/* A callback in a different process still sees poison after lock release. */
	callback_child = fork();
	assert(callback_child >= 0);
	if (callback_child == 0) {
		callback_fd = dhcp6c_callback_session_lock(path, &callback_generation, 0);
		if (callback_fd < 0)
			_exit(4);
		if (callback_generation != 31UL ||
		    dhcp6c_callback_session_lock_is_poisoned(callback_fd, &poisoned) != 0 ||
		    poisoned != 1)
			_exit(5);
		if (dhcp6c_callback_session_unlock(callback_fd) != 0)
			_exit(6);
		_exit(0);
	}
	assert(waitpid(callback_child, &child_status, 0) == callback_child);
	assert(WIFEXITED(child_status) && WEXITSTATUS(child_status) == 0);

	/* A later WAN owner publishes a fresh token before clearing poison. */
	fd = dhcp6c_callback_session_lock(path, &generation, 0);
	assert(fd >= 0 && generation == 31UL);
	assert(dhcp6c_callback_session_lock_is_poisoned(fd, &poisoned) == 0);
	assert(poisoned == 1);
	assert(dhcp6c_start_presence_status(0, 1, 0) == EBUSY);
	assert(dhcp6c_callback_session_lock_is_poisoned(fd, &poisoned) == 0);
	assert(poisoned == 1);
	assert(dhcp6c_start_presence_status(0, 0, EACCES) == EACCES);
	assert(dhcp6c_callback_session_lock_is_poisoned(fd, &poisoned) == 0);
	assert(poisoned == 1);
	retain_lock = 0;
	assert(dhcp6c_callback_session_advance_with(
		path, fd, &generation, dhcp6c_callback_session_write,
		dhcp6c_callback_session_invalidate, &retain_lock) == 0);
	assert(generation == 32UL && retain_lock == 0);
	assert(dhcp6c_callback_session_lock_mark_poisoned(fd, 0) == 0);
	assert(dhcp6c_callback_session_lock_is_poisoned(fd, &poisoned) == 0);
	assert(poisoned == 0);
	assert(dhcp6c_callback_session_unlock(fd) == 0);

	fd = dhcp6c_callback_session_lock(path, &generation, 0);
	assert(fd >= 0 && generation == 32UL);
	assert(dhcp6c_callback_session_lock_is_poisoned(fd, &poisoned) == 0);
	assert(poisoned == 0);
	assert(!dhcp6c_callback_generation_matches("31", generation, "wan0", "wan0"));
	assert(dhcp6c_callback_session_unlock(fd) == 0);
	callback_test_cleanup_session_files(path);
}


static void
callback_test_cleanup_session_files(const char *path)
{
	char lock_path[512];
	int length;

	length = snprintf(lock_path, sizeof(lock_path), "%s.lock", path);
	assert(length > 0 && (size_t)length < sizeof(lock_path));
	if (unlink(path) != 0)
		assert(errno == ENOENT);
	if (unlink(lock_path) != 0)
		assert(errno == ENOENT);
}

static ssize_t
callback_test_read_failure_with_errno(int fd, void *buffer, size_t length)
{
	(void)fd;
	(void)buffer;
	(void)length;
	errno = ENOSPC;
	return -1;
}

static void
test_session_lock_read_failure_errno_survives_unlock_cleanup(void)
{
	char path[] = "/tmp/dhcp6c-callback-read-failure-XXXXXX";
	unsigned long generation;
	int fd;

	callback_test_create_state_file(path, "23\n");
	errno = 0;
	fd = dhcp6c_callback_session_lock_with(
		path, &generation, 0, callback_test_read_failure_with_errno);
	assert(fd == -1);
	assert(errno == ENOSPC);
	callback_test_cleanup_session_files(path);
}

static void
test_callback_state_read_eintr_budget_exhaustion(void)
{
	char path[] = "/tmp/dhcp6c-callback-read-eintr-XXXXXX";
	unsigned long generation;
	int fd;

	callback_test_create_state_file(path, "17\n");
	callback_test_read_interruptions = DHCP6C_CALLBACK_IO_EINTR_RETRIES;
	callback_test_read_interruptions_per_chunk = 0;
	callback_test_read_chunk_limit = 0;
	errno = 0;
	assert(dhcp6c_callback_session_lock_with(
		path, &generation, 0,
		callback_test_read_with_interruptions) == -1);
	assert(errno == EINTR);

	/* The failed reader must release its lock and preserve the record. */
	fd = dhcp6c_callback_session_lock(path, &generation, 0);
	assert(fd >= 0 && generation == 17UL);
	assert(dhcp6c_callback_session_unlock(fd) == 0);
	callback_test_cleanup_session_files(path);
}

static void
test_callback_state_read_progress_resets_eintr_budget(void)
{
	char path[] = "/tmp/dhcp6c-callback-read-progress-XXXXXX";
	unsigned long generation;
	int fd;

	callback_test_create_state_file(path, "42\n");
	/* Seven EINTRs before each one-byte read: progress resets the budget. */
	callback_test_read_interruptions = 7U;
	callback_test_read_interruptions_per_chunk = 7U;
	callback_test_read_chunk_limit = 1U;
	fd = dhcp6c_callback_session_lock_with(
		path, &generation, 0,
		callback_test_read_with_interruptions);
	assert(fd >= 0 && generation == 42UL);
	assert(dhcp6c_callback_session_unlock(fd) == 0);
	callback_test_cleanup_session_files(path);
}

static void
test_callback_state_write_eintr_budget_exhaustion(void)
{
	char path[] = "/tmp/dhcp6c-callback-write-eintr-XXXXXX";
	unsigned long generation;
	int fd;

	errno = EDOM;
	fd = dhcp6c_callback_session_lock(path, &generation, 1);
	assert(fd >= 0 && generation == 0UL);
	assert(errno == 0);
	callback_test_write_interruptions = DHCP6C_CALLBACK_IO_EINTR_RETRIES;
	callback_test_write_interruptions_per_chunk = 0;
	callback_test_write_chunk_limit = 0;
	errno = 0;
	assert(dhcp6c_callback_session_write_with(
		path, fd, 9UL, callback_test_write_with_interruptions) == -1);
	assert(errno == EINTR);
	assert(dhcp6c_callback_session_unlock(fd) == 0);
	callback_test_cleanup_session_files(path);
}

static unsigned int callback_test_write_calls;
static unsigned int callback_test_write_fail_after;
static int callback_test_write_failure_errno;

static ssize_t
callback_test_write_partial_then_fail(int fd, const void *buffer, size_t length)
{
	if (callback_test_write_calls >= callback_test_write_fail_after) {
		errno = callback_test_write_failure_errno;
		return -1;
	}
	++callback_test_write_calls;
	if (length > 1U)
		length = 1U;
	return write(fd, buffer, length);
}

static void
test_session_state_write_first_publication_clears_expected_enoent(void)
{
	char path[] = "/tmp/dhcp6c-callback-first-write-XXXXXX";
	unsigned long generation;
	int seed_fd, fd;

	seed_fd = mkstemp(path);
	assert(seed_fd >= 0);
	assert(close(seed_fd) == 0);
	assert(unlink(path) == 0);
	fd = dhcp6c_callback_session_lock(path, &generation, 1);
	assert(fd >= 0 && generation == 0UL);
	errno = EDOM;
	assert(dhcp6c_callback_session_write_with(path, fd, 24UL, write) == 0);
	assert(errno == 0);
	assert(dhcp6c_callback_session_unlock(fd) == 0);
	callback_test_cleanup_session_files(path);
}

static void
test_callback_state_partial_write_failure_preserves_previous_generation(void)
{
	char path[] = "/tmp/dhcp6c-callback-write-atomic-XXXXXX";
	unsigned long generation;
	int fd;

	callback_test_create_state_file(path, "17\n");
	fd = dhcp6c_callback_session_lock(path, &generation, 0);
	assert(fd >= 0 && generation == 17UL);
	callback_test_write_calls = 0;
	callback_test_write_fail_after = 1U;
	callback_test_write_failure_errno = EIO;
	errno = 0;
	assert(dhcp6c_callback_session_write_with(
		path, fd, 18UL, callback_test_write_partial_then_fail) == -1);
	assert(errno == EIO);
	assert(dhcp6c_callback_session_unlock(fd) == 0);

	fd = dhcp6c_callback_session_lock(path, &generation, 0);
	assert(fd >= 0 && generation == 17UL);
	assert(dhcp6c_callback_session_unlock(fd) == 0);
	callback_test_cleanup_session_files(path);
}

static void
test_callback_state_write_progress_resets_eintr_budget(void)
{
	char path[] = "/tmp/dhcp6c-callback-write-progress-XXXXXX";
	unsigned long generation;
	int fd;

	fd = dhcp6c_callback_session_lock(path, &generation, 1);
	assert(fd >= 0 && generation == 0UL);
	/* Partial one-byte writes are preceded by seven EINTRs each. */
	callback_test_write_interruptions = 7U;
	callback_test_write_interruptions_per_chunk = 7U;
	callback_test_write_chunk_limit = 1U;
	assert(dhcp6c_callback_session_write_with(
		path, fd, 42UL, callback_test_write_with_interruptions) == 0);
	assert(dhcp6c_callback_session_unlock(fd) == 0);
	fd = dhcp6c_callback_session_lock(path, &generation, 0);
	assert(fd >= 0 && generation == 42UL);
	assert(dhcp6c_callback_session_unlock(fd) == 0);
	callback_test_cleanup_session_files(path);
}


static unsigned int callback_test_errno_retry_calls;

static ssize_t
callback_test_read_failure_without_errno(int fd, void *buffer, size_t length)
{
	(void)fd;
	(void)buffer;
	(void)length;
	callback_test_errno_retry_calls++;
	return -1;
}

static ssize_t
callback_test_write_failure_without_errno(int fd, const void *buffer,
					  size_t length)
{
	(void)fd;
	(void)buffer;
	(void)length;
	callback_test_errno_retry_calls++;
	return -1;
}

static ssize_t
callback_test_read_success_with_errno(int fd, void *buffer, size_t length)
{
	(void)fd;
	(void)buffer;
	(void)length;
	errno = EBUSY;
	return 0;
}

static ssize_t
callback_test_write_success_with_errno(int fd, const void *buffer,
				       size_t length)
{
	(void)fd;
	(void)buffer;
	errno = EACCES;
	return (ssize_t)length;
}

static void
test_retry_callbacks_do_not_reuse_stale_errno(void)
{
	char byte[1];

	callback_test_errno_retry_calls = 0;
	errno = EINTR;
	assert(dhcp6c_callback_read_retry_with(
		callback_test_read_failure_without_errno, -1, byte,
		sizeof(byte)) == -1);
	assert(callback_test_errno_retry_calls == 1);
	assert(errno == EIO);

	callback_test_errno_retry_calls = 0;
	errno = EINTR;
	assert(dhcp6c_callback_write_retry_with(
		callback_test_write_failure_without_errno, -1, byte,
		sizeof(byte)) == -1);
	assert(callback_test_errno_retry_calls == 1);
	assert(errno == EIO);

	errno = EDOM;
	assert(dhcp6c_callback_read_retry_with(
		callback_test_read_success_with_errno, -1, byte,
		sizeof(byte)) == 0);
	assert(errno == 0);

	errno = EDOM;
	assert(dhcp6c_callback_write_retry_with(
		callback_test_write_success_with_errno, -1, byte,
		sizeof(byte)) == (ssize_t)sizeof(byte));
	assert(errno == 0);
}

static void
test_callback_io_retry_rejects_invalid_arguments(void)
{
	char buffer[1];

	errno = 0;
	assert(dhcp6c_callback_read_retry_with(
		NULL, -1, buffer, sizeof(buffer)) == -1);
	assert(errno == EINVAL);

	errno = 0;
	assert(dhcp6c_callback_read_retry_with(
		callback_test_read_with_interruptions, -1, NULL, 1U) == -1);
	assert(errno == EINVAL);

	errno = 0;
	assert(dhcp6c_callback_write_retry_with(
		NULL, -1, buffer, sizeof(buffer)) == -1);
	assert(errno == EINVAL);

	errno = 0;
	assert(dhcp6c_callback_write_retry_with(
		callback_test_write_with_interruptions, -1, NULL, 1U) == -1);
	assert(errno == EINVAL);
}

static void
test_session_unlock_success_clears_errno(void)
{
	char path[] = "/tmp/dhcp6c-callback-unlock-XXXXXX";
	int fd;

	fd = mkstemp(path);
	assert(fd >= 0);
	errno = EDOM;
	assert(dhcp6c_callback_session_unlock(fd) == 0);
	assert(errno == 0);
	assert(unlink(path) == 0);
}

static void
test_failed_stop_preserves_waiting_old_callback_generation(void)
{
	run_stop_fencing_case(EBUSY, 1, 1);
}

static void
test_successful_stop_invalidates_waiting_old_callback_generation(void)
{
	run_stop_fencing_case(0, 0, 2);
}

static int
callback_test_write_generation_failure(const char *path, int fd,
				       unsigned long generation)
{
	(void)path;
	(void)fd;
	(void)generation;
	errno = ENOSPC;
	return -1;
}

static unsigned int callback_test_generation_write_calls;
static unsigned int callback_test_generation_unlink_calls;

static int
callback_test_write_generation_failure_without_errno(
	const char *path, int fd, unsigned long generation)
{
	(void)path;
	(void)fd;
	(void)generation;
	callback_test_generation_write_calls++;
	return -1;
}

static int
callback_test_write_generation_success_with_errno(
	const char *path, int fd, unsigned long generation)
{
	(void)path;
	(void)fd;
	(void)generation;
	callback_test_generation_write_calls++;
	errno = ERANGE;
	return 0;
}

static int
callback_test_unlink_success_with_errno(const char *path)
{
	(void)path;
	callback_test_generation_unlink_calls++;
	errno = EACCES;
	return 0;
}

static void
test_generation_advance_isolates_callback_errno(void)
{
	unsigned long generation = 7UL;
	int retain_lock = -1;

	callback_test_generation_write_calls = 0;
	callback_test_generation_unlink_calls = 0;
	errno = EDOM;
	assert(dhcp6c_callback_session_advance_with(
		"unused-session", 9, &generation,
		callback_test_write_generation_success_with_errno,
		callback_test_unlink_success_with_errno, &retain_lock) == 0);
	assert(generation == 8UL);
	assert(retain_lock == 0);
	assert(callback_test_generation_write_calls == 1);
	assert(callback_test_generation_unlink_calls == 0);
	assert(errno == 0);

	generation = 8UL;
	retain_lock = -1;
	callback_test_generation_write_calls = 0;
	callback_test_generation_unlink_calls = 0;
	errno = EINTR;
	assert(dhcp6c_callback_session_advance_with(
		"unused-session", 9, &generation,
		callback_test_write_generation_failure_without_errno,
		callback_test_unlink_success_with_errno, &retain_lock) == -1);
	assert(generation == 8UL);
	assert(retain_lock == 0);
	assert(callback_test_generation_write_calls == 1);
	assert(callback_test_generation_unlink_calls == 1);
	assert(errno == EIO);
}

static int
callback_test_unlink_failure(const char *path)
{
	(void)path;
	errno = EACCES;
	return -1;
}

static unsigned int callback_test_unlink_interruptions;
static unsigned int callback_test_unlink_calls;

static int
callback_test_unlink_with_interruptions(const char *path)
{
	callback_test_unlink_calls++;
	if (callback_test_unlink_interruptions > 0U) {
		--callback_test_unlink_interruptions;
		errno = EINTR;
		return -1;
	}
	return unlink(path);
}

static void
test_generation_publish_failure_removes_old_callback_authority(void)
{
	char path[] = "/tmp/dhcp6c-callback-invalidate-XXXXXX";
	unsigned long generation;
	int fd, retain_lock;

	callback_test_create_state_file(path, "17\n");
	fd = dhcp6c_callback_session_lock(path, &generation, 0);
	assert(fd >= 0 && generation == 17UL);
	retain_lock = -1;
	errno = 0;
	assert(dhcp6c_callback_session_advance_with(
		path, fd, &generation, callback_test_write_generation_failure,
		dhcp6c_callback_session_invalidate, &retain_lock) == -1);
	assert(errno == ENOSPC);
	assert(retain_lock == 0);
	assert(access(path, F_OK) == -1 && errno == ENOENT);
	assert(dhcp6c_callback_session_unlock(fd) == 0);

	/* A delayed callback cannot read the removed authority. */
	errno = 0;
	assert(dhcp6c_callback_session_lock(path, &generation, 0) == -1);
	assert(errno == ENOENT);

	/* A later start can safely recreate the session from generation zero. */
	fd = dhcp6c_callback_session_lock(path, &generation, 1);
	assert(fd >= 0 && generation == 0UL);
	assert(dhcp6c_callback_session_advance_with(
		path, fd, &generation, dhcp6c_callback_session_write,
		dhcp6c_callback_session_invalidate, &retain_lock) == 0);
	assert(generation == 1UL && retain_lock == 0);
	assert(dhcp6c_callback_session_unlock(fd) == 0);
	fd = dhcp6c_callback_session_lock(path, &generation, 0);
	assert(fd >= 0 && generation == 1UL);
	assert(dhcp6c_callback_session_unlock(fd) == 0);
	callback_test_cleanup_session_files(path);
}

static void
test_generation_invalidation_retries_eintr_with_a_bound(void)
{
	char path[] = "/tmp/dhcp6c-callback-unlink-eintr-XXXXXX";
	int fd;

	callback_test_create_state_file(path, "23\n");
	callback_test_unlink_calls = 0;
	callback_test_unlink_interruptions =
		DHCP6C_CALLBACK_IO_EINTR_RETRIES - 1U;
	assert(dhcp6c_callback_session_invalidate_with(
		path, callback_test_unlink_with_interruptions) == 0);
	assert(callback_test_unlink_calls == DHCP6C_CALLBACK_IO_EINTR_RETRIES);
	assert(access(path, F_OK) == -1 && errno == ENOENT);

	fd = open(path, O_WRONLY | O_CREAT | O_EXCL, 0600);
	assert(fd >= 0);
	assert(close(fd) == 0);
	callback_test_unlink_calls = 0;
	callback_test_unlink_interruptions = DHCP6C_CALLBACK_IO_EINTR_RETRIES;
	errno = 0;
	assert(dhcp6c_callback_session_invalidate_with(
		path, callback_test_unlink_with_interruptions) == -1);
	assert(errno == EINTR);
	assert(callback_test_unlink_calls == DHCP6C_CALLBACK_IO_EINTR_RETRIES);
	assert(access(path, F_OK) == 0);
	assert(unlink(path) == 0);
}

static void
test_unlink_failure_retains_lock_against_waiting_callbacks(void)
{
	char path[] = "/tmp/dhcp6c-callback-lock-retained-XXXXXX";
	char lock_path[512];
	struct flock file_lock;
	unsigned long generation, reused_generation;
	pid_t child;
	int fd, reused_fd, retain_lock, path_length, child_status;

	callback_test_create_state_file(path, "31\n");
	fd = dhcp6c_callback_session_lock(path, &generation, 0);
	assert(fd >= 0 && generation == 31UL);
	retain_lock = 0;
	errno = 0;
	assert(dhcp6c_callback_session_advance_with(
		path, fd, &generation, callback_test_write_generation_failure,
		callback_test_unlink_failure, &retain_lock) == -1);
	assert(errno == ENOSPC);
	assert(retain_lock == 1);
	assert(access(path, F_OK) == 0);

	/*
	 * The actual owner-lock policy must reuse this descriptor, not open a
	 * second descriptor for the same inode and accidentally drop the lock.
	 */
	reused_generation = 0UL;
	reused_fd = dhcp6c_callback_session_owner_lock_with(
		fd, generation, 1, path, &reused_generation, 1,
		dhcp6c_callback_session_lock);
	assert(reused_fd == fd);
	assert(reused_generation == generation);

	path_length = snprintf(lock_path, sizeof(lock_path), "%s.lock", path);
	assert(path_length > 0 && (size_t)path_length < sizeof(lock_path));
	child = fork();
	assert(child >= 0);
	if (child == 0) {
		int child_fd, lock_status, lock_errno;

		child_fd = open(lock_path, O_RDWR | O_NOFOLLOW | O_NONBLOCK);
		if (child_fd < 0)
			_exit(2);
		memset(&file_lock, 0, sizeof(file_lock));
		file_lock.l_type = F_WRLCK;
		file_lock.l_whence = SEEK_SET;
		lock_status = fcntl(child_fd, F_SETLK, &file_lock);
		lock_errno = errno;
		(void)close(child_fd);
		_exit(lock_status == -1 &&
		      (lock_errno == EACCES || lock_errno == EAGAIN) ? 0 : 3);
	}
	assert(waitpid(child, &child_status, 0) == child);
	assert(WIFEXITED(child_status) && WEXITSTATUS(child_status) == 0);

	/* The test releases the descriptor; production intentionally retains it. */
	assert(dhcp6c_callback_session_unlock(fd) == 0);
	callback_test_cleanup_session_files(path);
}

int main(void)
{
	test_owner_lock_reuses_retained_fd_and_rejects_unowned_poison();
	test_start_rollback_only_owns_a_live_client_from_this_attempt();
	test_start_preflight_requires_a_proven_absent_client();
	test_strict_generation_parsing_and_interface_identity();
	test_generation_overflow_and_format();
	test_primary_operation_errno_survives_cleanup_failure();
	test_negative_status_errno_uses_operation_errno_or_eio();
	test_environment_cleanup_attempts_both_and_preserves_first_error();
	test_environment_cleanup_success_discards_callback_errno();
	test_environment_cleanup_success();
	test_successful_start_with_environment_cleanup_failure_requires_stop();
	test_start_errno_uses_cleanup_error_after_successful_launch();
	test_callback_does_not_create_missing_generation_file();
	test_symlink_state_file_is_rejected();
	test_symlink_session_lock_file_is_rejected();
	test_session_lock_read_failure_errno_survives_unlock_cleanup();
	test_callback_state_read_eintr_budget_exhaustion();
	test_callback_state_read_progress_resets_eintr_budget();
	test_callback_state_write_eintr_budget_exhaustion();
	test_session_state_write_first_publication_clears_expected_enoent();
	test_callback_state_partial_write_failure_preserves_previous_generation();
	test_callback_state_write_progress_resets_eintr_budget();
	test_retry_callbacks_do_not_reuse_stale_errno();
	test_callback_io_retry_rejects_invalid_arguments();
	test_generation_advance_isolates_callback_errno();
	test_generation_publish_failure_removes_old_callback_authority();
	test_generation_invalidation_retries_eintr_with_a_bound();
	test_unlink_failure_retains_lock_against_waiting_callbacks();
	test_poison_marker_survives_owner_process_exit_and_owner_recovery();
	test_session_unlock_success_clears_errno();
	test_failed_stop_preserves_waiting_old_callback_generation();
	test_successful_stop_invalidates_waiting_old_callback_generation();
	puts("DHCPv6 callback generation/stop fencing regression: PASS");
	return 0;
}
