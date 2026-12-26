#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "detached_exec_start.h"
#include "service_start_status.h"

/* A failed child may exit 127 or be killed by the parent's rollback. */
static int wait_for_child_exit_or_sigkill(pid_t child);

static int
wait_for_child(pid_t child, int expected_exit)
{
	int status;
	pid_t result;

	do {
		result = waitpid(child, &status, 0);
	} while (result < 0 && errno == EINTR);
	assert(result == child);
	assert(WIFEXITED(status));
	assert(WEXITSTATUS(status) == expected_exit);
	return 0;
}

static int
make_script(char path[], const char *contents, mode_t mode)
{
	int fd;
	int status = 0;
	size_t length = strlen(contents);
	size_t written = 0;
	ssize_t count;

	strcpy(path, "/tmp/rc-detached-exec-XXXXXX");
	fd = mkstemp(path);
	if (fd < 0)
		return -1;
	while (written < length) {
		count = write(fd, contents + written, length - written);
		if (count < 0 && errno == EINTR)
			continue;
		if (count <= 0) {
			status = errno ? errno : EIO;
			break;
		}
		written += (size_t)count;
	}
	if (status == 0 && fchmod(fd, mode) != 0)
		status = errno ? errno : EIO;
	if (close(fd) != 0 && status == 0)
		status = errno ? errno : EIO;
	if (status != 0) {
		unlink(path);
		errno = status;
		return -1;
	}
	return 0;
}

static int
test_handshake_result_precedes_later_mask_recovery_error(void)
{
	assert(rc_detached_exec_handshake_status(0, 0, 0) == 0);
	assert(rc_detached_exec_handshake_status(0, sizeof(int), ENOENT) ==
	       ENOENT);
	assert(rc_detached_exec_handshake_status(0, sizeof(int), 0) == EIO);
	assert(rc_detached_exec_handshake_status(0, sizeof(int) - 1, ENOENT) ==
	       EIO);
	assert(rc_detached_exec_handshake_status(EINTR, sizeof(int), ENOENT) ==
	       EINTR);
	assert(rc_detached_exec_primary_status(ENOENT, EPERM) == ENOENT);
	assert(rc_detached_exec_primary_status(EIO, EPERM) == EIO);
	assert(rc_detached_exec_primary_status(EAGAIN, EPERM) == EAGAIN);
	assert(rc_detached_exec_primary_status(0, EPERM) == EPERM);
	assert(rc_detached_exec_first_cleanup_status(EPERM, EIO) == EPERM);
	assert(rc_detached_exec_first_cleanup_status(0, EIO) == EIO);
	return 0;
}

static int
test_detached_script_status_aggregates_launch_and_cleanup(void)
{
	assert(rc_first_service_start_status(0, 0) == 0);
	assert(rc_first_service_start_status(EINTR, EPERM) == EINTR);
	assert(rc_first_service_start_status(0, EPERM) == EPERM);
	assert(rc_first_service_start_status(-1, EBUSY) == -1);
	return 0;
}

static int
test_high_inherited_descriptors_are_closed(void)
{
	char command[128];
	char *argv[4];
	pid_t child = (pid_t)-1;
	int base_fd;
	int inherited_fd;
	int length;

	base_fd = open("/dev/null", O_RDONLY);
	assert(base_fd >= 0);
	inherited_fd = fcntl(base_fd, F_DUPFD, 256);
	assert(inherited_fd >= 256);
	assert(close(base_fd) == 0);

	length = snprintf(command, sizeof(command),
			  "test ! -e /proc/self/fd/%d", inherited_fd);
	assert(length > 0 && (size_t)length < sizeof(command));
	argv[0] = "/bin/sh";
	argv[1] = "-c";
	argv[2] = command;
	argv[3] = NULL;

	assert(rc_detached_exec_start(argv, &child) == 0);
	assert(child > 0);
	assert(wait_for_child(child, 0) == 0);
	assert(close(inherited_fd) == 0);
	return 0;
}

static int
test_exec_success_returns_while_worker_is_running(void)
{
	char *argv[] = { "/bin/sleep", "2", NULL };
	pid_t child = (pid_t)-1;

	assert(rc_detached_exec_start(argv, &child) == 0);
	assert(child > 0);
	assert(kill(child, 0) == 0);
	/* A successful launch must detach into its own session/process group. */
	assert(getsid(child) == child);
	assert(getpgid(child) == child);
	return wait_for_child(child, 0);
}

static int
test_missing_executable_reports_enoent(void)
{
	char *argv[] = { "/definitely/missing/rc-update-worker", "force", NULL };
	pid_t child = (pid_t)-1;

	errno = 0;
	assert(rc_detached_exec_start(argv, &child) == ENOENT);
	assert(errno == ENOENT);
	assert(child > 0);
	return wait_for_child_exit_or_sigkill(child);
}

static int
test_non_executable_file_reports_eacces(void)
{
	char path[] = "/tmp/rc-detached-exec-XXXXXX";
	char *argv[2];
	pid_t child = (pid_t)-1;
	int fd;

	fd = mkstemp(path);
	assert(fd >= 0);
	assert(close(fd) == 0);
	assert(chmod(path, 0600) == 0);
	argv[0] = path;
	argv[1] = NULL;

	errno = 0;
	assert(rc_detached_exec_start(argv, &child) == EACCES);
	assert(errno == EACCES);
	assert(child > 0);
	assert(wait_for_child_exit_or_sigkill(child) == 0);
	assert(unlink(path) == 0);
	return 0;
}

static int
test_missing_script_interpreter_reports_enoent(void)
{
	char path[] = "/tmp/rc-detached-exec-XXXXXX";
	char *argv[2];
	pid_t child = (pid_t)-1;

	assert(make_script(path, "#!/definitely/missing/rc-interpreter\nexit 0\n",
			   0700) == 0);
	argv[0] = path;
	argv[1] = NULL;

	errno = 0;
	assert(rc_detached_exec_start(argv, &child) == ENOENT);
	assert(errno == ENOENT);
	assert(child > 0);
	assert(wait_for_child_exit_or_sigkill(child) == 0);
	assert(unlink(path) == 0);
	return 0;
}

static int
test_executable_script_without_shebang_uses_shell_fallback(void)
{
	char path[] = "/tmp/rc-detached-exec-XXXXXX";
	char marker[] = "/tmp/rc-detached-marker-XXXXXX";
	char contents[512];
	char *argv[2];
	int marker_fd;
	int length;
	pid_t child = (pid_t)-1;

	marker_fd = mkstemp(marker);
	assert(marker_fd >= 0);
	assert(close(marker_fd) == 0);
	assert(unlink(marker) == 0);

	length = snprintf(contents, sizeof(contents), ": > '%s'\n", marker);
	assert(length > 0 && (size_t)length < sizeof(contents));
	assert(make_script(path, contents, 0700) == 0);
	argv[0] = path;
	argv[1] = NULL;

	assert(rc_detached_exec_start(argv, &child) == 0);
	assert(child > 0);
	assert(wait_for_child(child, 0) == 0);
	assert(access(marker, F_OK) == 0);
	assert(unlink(marker) == 0);
	assert(unlink(path) == 0);
	return 0;
}

static int
test_invalid_arguments_fail_closed(void)
{
	char *empty[] = { "", NULL };
	pid_t child = (pid_t)-1;

	errno = 0;
	assert(rc_detached_exec_start(NULL, &child) == EINVAL);
	assert(errno == EINVAL && child == (pid_t)-1);
	errno = 0;
	assert(rc_detached_exec_start(empty, &child) == EINVAL);
	assert(errno == EINVAL && child == (pid_t)-1);
	return 0;
}

static unsigned int injected_read_interruptions;
static int injected_read_saw_exec_eof;
static pid_t injected_stop_pid;
static int injected_stop_signal;

static ssize_t
read_exec_eof_then_interrupt(int fd, void *buffer, size_t length)
{
	ssize_t count;

	if (!injected_read_saw_exec_eof) {
		do {
			count = read(fd, buffer, length);
		} while (count < 0 && errno == EINTR);
		if (count != 0)
			return count;
		injected_read_saw_exec_eof = 1;
	}

	++injected_read_interruptions;
	errno = EINTR;
	return -1;
}

static int
record_and_kill_child(pid_t child, int signal_number)
{
	injected_stop_pid = child;
	injected_stop_signal = signal_number;
	return kill(child, signal_number);
}

static pid_t
fail_session_creation(void)
{
	errno = EPERM;
	return (pid_t)-1;
}

static int
test_session_creation_failure_is_reported_before_exec(void)
{
	char *argv[] = { "/bin/true", NULL };
	pid_t child = (pid_t)-1;
	int status;

	injected_stop_pid = (pid_t)-1;
	injected_stop_signal = 0;
	errno = 0;
	status = rc_detached_exec_start_with_session_ops(
		argv, &child, read, record_and_kill_child, fail_session_creation);
	assert(status == EPERM);
	assert(errno == EPERM);
	assert(child > 0);
	assert(injected_stop_pid == child);
	assert(injected_stop_signal == SIGKILL);
	return wait_for_child_exit_or_sigkill(child);
}

static int
wait_for_child_signal(pid_t child, int expected_signal)
{
	int status;
	pid_t result;

	do {
		result = waitpid(child, &status, 0);
	} while (result < 0 && errno == EINTR);
	assert(result == child);
	assert(WIFSIGNALED(status));
	assert(WTERMSIG(status) == expected_signal);
	return 0;
}

/*
 * A child-side setup or exec error is reported before the child exits. Once
 * the parent reads the error frame, rollback can race the child's normal
 * exit(127): either the requested SIGKILL wins, or the child exits first.
 */
static int
wait_for_child_exit_or_sigkill(pid_t child)
{
	int status;
	pid_t result;

	do {
		result = waitpid(child, &status, 0);
	} while (result < 0 && errno == EINTR);
	assert(result == child);
	assert((WIFEXITED(status) && WEXITSTATUS(status) == 127) ||
	       (WIFSIGNALED(status) && WTERMSIG(status) == SIGKILL));
	return 0;
}

static int
test_interrupted_exec_handshake_kills_launched_worker(void)
{
	char *argv[] = { "/bin/sleep", "30", NULL };
	pid_t child = (pid_t)-1;
	int status;
	sigset_t before_mask, after_mask;

	assert(sigprocmask(SIG_SETMASK, NULL, &before_mask) == 0);
	injected_read_interruptions = 0;
	injected_read_saw_exec_eof = 0;
	injected_stop_pid = (pid_t)-1;
	injected_stop_signal = 0;

	errno = 0;
	status = rc_detached_exec_start_with_ops(
		argv, &child, read_exec_eof_then_interrupt, record_and_kill_child);
	assert(status == EINTR);
	assert(errno == EINTR);
	assert(child > 0);
	/* The fake reader waited for CLOEXEC EOF, proving exec had already won. */
	assert(injected_read_saw_exec_eof == 1);
	assert(injected_read_interruptions ==
	       RC_DETACHED_EXEC_MAX_EINTR_RETRIES + 1U);
	assert(injected_stop_pid == child);
	assert(injected_stop_signal == SIGKILL);
	assert(sigprocmask(SIG_SETMASK, NULL, &after_mask) == 0);
	assert(sigismember(&after_mask, SIGCHLD) ==
	       sigismember(&before_mask, SIGCHLD));
	return wait_for_child_signal(child, SIGKILL);
}

static int
record_failed_child_stop(pid_t child, int signal_number)
{
	injected_stop_pid = child;
	injected_stop_signal = signal_number;
	errno = EPERM;
	return -1;
}

static int
test_exec_handshake_error_remains_primary_when_rollback_fails(void)
{
	char *argv[] = { "/bin/sleep", "30", NULL };
	pid_t child = (pid_t)-1;
	int cleanup_status = 0;
	int status;
	sigset_t before_mask, after_mask;

	assert(sigprocmask(SIG_SETMASK, NULL, &before_mask) == 0);
	injected_read_interruptions = 0;
	injected_read_saw_exec_eof = 0;
	injected_stop_pid = (pid_t)-1;
	injected_stop_signal = 0;

	errno = 0;
	status = rc_detached_exec_start_with_ops_report_cleanup(
		argv, &child, read_exec_eof_then_interrupt,
		record_failed_child_stop, &cleanup_status);
	assert(status == EINTR);
	assert(errno == EINTR);
	assert(cleanup_status == EPERM);
	assert(child > 0);
	assert(injected_read_saw_exec_eof == 1);
	assert(injected_stop_pid == child);
	assert(injected_stop_signal == SIGKILL);
	assert(sigprocmask(SIG_SETMASK, NULL, &after_mask) == 0);
	assert(sigismember(&after_mask, SIGCHLD) ==
	       sigismember(&before_mask, SIGCHLD));

	/* This injected failure leaves the test worker untouched; reap it here. */
	assert(kill(child, SIGKILL) == 0);
	return wait_for_child_signal(child, SIGKILL);
}

static int
test_sigchld_fallback_preserves_original_mask(void)
{
	sigset_t original_mask, blocked_mask;

	assert(sigemptyset(&original_mask) == 0);
	assert(sigemptyset(&blocked_mask) == 0);
	assert(sigaddset(&blocked_mask, SIGCHLD) == 0);
	assert(rc_detached_exec_original_mask_has_sigchld(&original_mask) == 0);
	assert(sigaddset(&original_mask, SIGCHLD) == 0);
	assert(rc_detached_exec_original_mask_has_sigchld(&original_mask) == 1);
	assert(rc_detached_exec_fallback_restore_sigchld(
		&original_mask, &blocked_mask) == 0);
	assert(rc_detached_exec_original_mask_has_sigchld(NULL) == EINVAL);
	assert(rc_detached_exec_fallback_restore_sigchld(
		NULL, &blocked_mask) == EINVAL);
	return 0;
}


static int injected_partial_frame_seen;
static pid_t injected_partial_stop_pid;
static int injected_partial_stop_signal;

static ssize_t
read_exec_error_frame_truncated(int fd, void *buffer, size_t length)
{
	ssize_t count;

	if (injected_partial_frame_seen)
		return 0;

	count = read(fd, buffer, length > 1 ? 1 : length);
	if (count <= 0)
		return count;

	injected_partial_frame_seen = 1;
	for (;;) {
		char discard[sizeof(int)];
		ssize_t discarded = read(fd, discard, sizeof(discard));

		if (discarded > 0)
			continue;
		if (discarded < 0 && errno == EINTR)
			continue;
		break;
	}
	return count;
}

static int
record_truncated_frame_stop(pid_t child, int signal_number)
{
	injected_partial_stop_pid = child;
	injected_partial_stop_signal = signal_number;
	return kill(child, signal_number);
}

static int
test_truncated_exec_error_frame_rolls_back_unverified_child(void)
{
	char *argv[] = { "/definitely/missing/rc-truncated-error-frame", NULL };
	pid_t child = (pid_t)-1;
	int status;

	injected_partial_frame_seen = 0;
	injected_partial_stop_pid = (pid_t)-1;
	injected_partial_stop_signal = 0;
	errno = 0;
	status = rc_detached_exec_start_with_ops(
		argv, &child, read_exec_error_frame_truncated,
		record_truncated_frame_stop);
	assert(status == EIO);
	assert(errno == EIO);
	assert(child > 0);
	assert(injected_partial_frame_seen == 1);
	assert(injected_partial_stop_pid == child);
	assert(injected_partial_stop_signal == SIGKILL);
	return wait_for_child_exit_or_sigkill(child);
}


int
main(void)
{
	assert(test_handshake_result_precedes_later_mask_recovery_error() == 0);
	assert(test_detached_script_status_aggregates_launch_and_cleanup() == 0);
	assert(test_high_inherited_descriptors_are_closed() == 0);
	assert(test_exec_success_returns_while_worker_is_running() == 0);
	assert(test_interrupted_exec_handshake_kills_launched_worker() == 0);
	assert(test_exec_handshake_error_remains_primary_when_rollback_fails() == 0);
	assert(test_truncated_exec_error_frame_rolls_back_unverified_child() == 0);
	assert(test_session_creation_failure_is_reported_before_exec() == 0);
	assert(test_sigchld_fallback_preserves_original_mask() == 0);
	assert(test_missing_executable_reports_enoent() == 0);
	assert(test_non_executable_file_reports_eacces() == 0);
	assert(test_missing_script_interpreter_reports_enoent() == 0);
	assert(test_executable_script_without_shebang_uses_shell_fallback() == 0);
	assert(test_invalid_arguments_fail_closed() == 0);
	puts("Detached worker exec-status handshake and failure rollback: PASS");
	return 0;
}
