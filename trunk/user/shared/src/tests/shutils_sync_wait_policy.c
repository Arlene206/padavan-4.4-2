#include <assert.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "shutils_sync_wait_policy.h"

#define CHECK(condition) do { \
	if (!(condition)) { \
		fprintf(stderr, "check failed at %s:%d: %s (errno=%d)\n", \
			__FILE__, __LINE__, #condition, errno); \
		return 1; \
	} \
} while (0)

static volatile sig_atomic_t reaper_calls;
static volatile sig_atomic_t reaped_children;

static void
catch_sigchld(int signal_number)
{
	int saved_errno = errno;
	pid_t child;

	(void)signal_number;
	reaper_calls++;
	for (;;) {
		child = waitpid(-1, NULL, WNOHANG);
		if (child > 0) {
			reaped_children++;
			continue;
		}
		if (child < 0 && errno == EINTR)
			continue;
		break;
	}
	errno = saved_errno;
}

static int
fake_sigprocmask_failure(int how, const sigset_t *set, sigset_t *old_set)
{
	(void)how;
	(void)set;
	(void)old_set;
	errno = EACCES;
	return -1;
}

static int
test_mask_helpers_reject_invalid_inputs_and_report_failures(void)
{
	sigset_t previous_mask;

	CHECK(shutils_sync_wait_block_sigchld(NULL, sigprocmask) == EINVAL);
	CHECK(shutils_sync_wait_block_sigchld(&previous_mask, NULL) == EINVAL);
	CHECK(shutils_sync_wait_restore_mask(NULL, sigprocmask) == EINVAL);
	CHECK(shutils_sync_wait_restore_mask(&previous_mask, NULL) == EINVAL);

	errno = 0;
	CHECK(shutils_sync_wait_block_sigchld(
		      &previous_mask, fake_sigprocmask_failure) == EACCES);
	CHECK(errno == EACCES);
	errno = 0;
	CHECK(shutils_sync_wait_restore_mask(
		      &previous_mask, fake_sigprocmask_failure) == EACCES);
	CHECK(errno == EACCES);
	return 0;
}

static int
test_sigchld_reaper_cannot_steal_synchronous_child(void)
{
	sigset_t original_mask;
	sigset_t test_mask;
	sigset_t current_mask;
	struct sigaction action;
	struct sigaction previous_action;
	int pipe_fds[2];
	int child_status;
	int wait_error;
	char ready;
	pid_t child;
	pid_t waited;

	CHECK(sigprocmask(SIG_SETMASK, NULL, &original_mask) == 0);
	test_mask = original_mask;
	CHECK(sigdelset(&test_mask, SIGCHLD) == 0);
	CHECK(sigprocmask(SIG_SETMASK, &test_mask, NULL) == 0);

	memset(&action, 0, sizeof(action));
	action.sa_handler = catch_sigchld;
	CHECK(sigemptyset(&action.sa_mask) == 0);
	CHECK(sigaction(SIGCHLD, &action, &previous_action) == 0);
	reaper_calls = 0;
	reaped_children = 0;

	CHECK(pipe(pipe_fds) == 0);
	CHECK(shutils_sync_wait_block_sigchld(&current_mask, sigprocmask) == 0);
	CHECK(sigprocmask(SIG_SETMASK, NULL, &test_mask) == 0);
	CHECK(sigismember(&test_mask, SIGCHLD) == 1);

	child = fork();
	CHECK(child >= 0);
	if (child == 0) {
		close(pipe_fds[0]);
		if (write(pipe_fds[1], "x", 1) != 1)
			_exit(90);
		close(pipe_fds[1]);
		_exit(37);
	}

	close(pipe_fds[1]);
	do {
		wait_error = (int)read(pipe_fds[0], &ready, 1);
	} while (wait_error < 0 && errno == EINTR);
	close(pipe_fds[0]);
	CHECK(wait_error == 1 && ready == 'x');

	do {
		waited = waitpid(child, &child_status, 0);
	} while (waited < 0 && errno == EINTR);
	CHECK(waited == child);
	CHECK(WIFEXITED(child_status));
	CHECK(WEXITSTATUS(child_status) == 37);

	/* Unblocking delivers SIGCHLD only after the exact child is already reaped. */
	CHECK(shutils_sync_wait_restore_mask(&current_mask, sigprocmask) == 0);
	CHECK(reaper_calls > 0);
	CHECK(reaped_children == 0);
	CHECK(waitpid(child, NULL, WNOHANG) < 0 && errno == ECHILD);

	CHECK(sigaction(SIGCHLD, &previous_action, NULL) == 0);
	CHECK(sigprocmask(SIG_SETMASK, &original_mask, NULL) == 0);
	return 0;
}

int
main(void)
{
	assert(test_mask_helpers_reject_invalid_inputs_and_report_failures() == 0);
	assert(test_sigchld_reaper_cannot_steal_synchronous_child() == 0);
	return 0;
}
