#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "optional_daemon_policy.h"
#include "service_start_status.h"

static int start_failure_log_calls;
static int start_failure_logged_errno;
static char start_failure_logged_service[32];

static void fake_start_failure_logger(const char *service_name, int failure_errno)
{
	start_failure_log_calls++;
	start_failure_logged_errno = failure_errno;
	snprintf(start_failure_logged_service,
		 sizeof(start_failure_logged_service), "%s", service_name);
	/* Logging may perform I/O and change errno. */
	errno = EBADF;
}

static void test_start_failure_errno_survives_logging(void)
{
	start_failure_log_calls = 0;
	start_failure_logged_errno = 0;
	start_failure_logged_service[0] = '\0';
	errno = 0;
	assert(optional_daemon_start_failure_status(
		EACCES, "crond", fake_start_failure_logger) == -1);
	assert(errno == EACCES);
	assert(start_failure_log_calls == 1);
	assert(start_failure_logged_errno == EACCES);
	assert(strcmp(start_failure_logged_service, "crond") == 0);

	start_failure_log_calls = 0;
	start_failure_logged_errno = 0;
	start_failure_logged_service[0] = '\0';
	errno = 0;
	assert(optional_daemon_start_failure_status(
		0, "dnsmasq", fake_start_failure_logger) == -1);
	assert(errno == EIO);
	assert(start_failure_log_calls == 1);
	assert(start_failure_logged_errno == EIO);
	assert(strcmp(start_failure_logged_service, "dnsmasq") == 0);

	assert(optional_daemon_start_failure_status(
		EACCES, NULL, fake_start_failure_logger) == -EINVAL);
	assert(optional_daemon_start_failure_status(
		EACCES, "crond", NULL) == -EINVAL);
}

static void test_restart_after_stop_error_requires_confirmed_absence(void)
{
	/* The stop command is diagnostic only after a complete ABSENT scan. */
	assert(optional_daemon_restart_can_start(0, PROCESS_PRESENCE_ABSENT));
	assert(optional_daemon_restart_can_start(-1, PROCESS_PRESENCE_ABSENT));
	assert(optional_daemon_restart_can_start(EPERM, PROCESS_PRESENCE_ABSENT));
	assert(!optional_daemon_restart_can_start(0, PROCESS_PRESENCE_RUNNING));
	assert(!optional_daemon_restart_can_start(-1, PROCESS_PRESENCE_RUNNING));
	assert(!optional_daemon_restart_can_start(0, PROCESS_PRESENCE_UNKNOWN));
	assert(!optional_daemon_restart_can_start(EPERM, PROCESS_PRESENCE_UNKNOWN));
	assert(!optional_daemon_restart_can_start(0, (enum process_presence)9));
}

static void
test_stop_launcher_wait_status_is_normalized_before_postcondition(void)
{
	const int child_exit_statuses[] = { 1, 37, 127, 255 };
	int command_status;
	int i;

	/* eval() returns a child exit status, not an errno-style service status. */
	for (i = 0; i < (int)(sizeof(child_exit_statuses) /
			     sizeof(child_exit_statuses[0])); i++) {
		errno = 0;
		command_status = rc_service_eval_failure_errno(
			child_exit_statuses[i], errno);
		assert(command_status == EIO);
		assert(optional_daemon_stop_complete(
			command_status, PROCESS_PRESENCE_ABSENT) == EIO);
		errno = command_status;
		assert(optional_daemon_stop_failure_errno(
			command_status, errno, PROCESS_PRESENCE_UNKNOWN,
			EACCES) == EIO);
	}

	/* A real eval() execution error keeps its captured syscall errno. */
	errno = ENOENT;
	command_status = rc_service_eval_failure_errno(-1, errno);
	assert(command_status == ENOENT);
	assert(optional_daemon_stop_complete(
		command_status, PROCESS_PRESENCE_ABSENT) == ENOENT);

	/* A successful stop stays successful regardless of a stale errno value. */
	command_status = rc_service_eval_failure_errno(0, EBADF);
	assert(command_status == 0);
	assert(optional_daemon_stop_complete(
		command_status, PROCESS_PRESENCE_ABSENT) == 0);
}

static void test_stop_failure_preserves_primary_errno(void)
{
	/* A secondary UNKNOWN scan must not overwrite the stop command's error. */
	assert(optional_daemon_stop_failure_errno(
		-1, EPERM, PROCESS_PRESENCE_UNKNOWN, EACCES) == EPERM);
	assert(optional_daemon_stop_failure_errno(
		-1, 0, PROCESS_PRESENCE_UNKNOWN, EACCES) == EIO);
	assert(optional_daemon_stop_failure_errno(
		0, 0, PROCESS_PRESENCE_UNKNOWN, EACCES) == EACCES);
	assert(optional_daemon_stop_failure_errno(
		0, 0, PROCESS_PRESENCE_RUNNING, 0) == EBUSY);
	assert(optional_daemon_stop_failure_errno(
		0, 0, (enum process_presence)9, 0) == EIO);
}

int main(void)
{
	assert(optional_daemon_start_allowed(PROCESS_PRESENCE_ABSENT));
	test_start_failure_errno_survives_logging();
	test_stop_failure_preserves_primary_errno();
	test_stop_launcher_wait_status_is_normalized_before_postcondition();
	test_restart_after_stop_error_requires_confirmed_absence();
	assert(!optional_daemon_start_allowed(PROCESS_PRESENCE_RUNNING));
	assert(!optional_daemon_start_allowed(PROCESS_PRESENCE_UNKNOWN));
	assert(!optional_daemon_start_allowed((enum process_presence)9));

	assert(optional_daemon_stop_complete(0, PROCESS_PRESENCE_ABSENT) == 0);
	assert(optional_daemon_stop_complete(-1, PROCESS_PRESENCE_ABSENT) == -1);
	assert(optional_daemon_stop_complete(-7, PROCESS_PRESENCE_RUNNING) == -7);
	assert(optional_daemon_stop_complete(0, PROCESS_PRESENCE_RUNNING) == -1);
	assert(optional_daemon_stop_complete(0, PROCESS_PRESENCE_UNKNOWN) == -1);
	assert(optional_daemon_stop_complete(0, (enum process_presence)9) == -1);

	assert(!optional_daemon_failed_start_may_survive(PROCESS_PRESENCE_ABSENT));
	assert(optional_daemon_failed_start_may_survive(PROCESS_PRESENCE_RUNNING));
	assert(optional_daemon_failed_start_may_survive(PROCESS_PRESENCE_UNKNOWN));
	assert(optional_daemon_failed_start_may_survive((enum process_presence)9));
	puts("optional daemon tri-state start/stop postcondition policy: PASS");
	return 0;
}
