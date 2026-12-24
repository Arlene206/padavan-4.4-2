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

struct fake_waitpid_context {
	unsigned int interruptions_remaining;
	unsigned int calls;
	int error;
	pid_t result_pid;
	int result_status;
	pid_t process_group;
	int getpgid_error;
	unsigned int getpgid_calls;
	int kill_result;
	int kill_error;
	unsigned int kill_calls;
	pid_t kill_target;
	int kill_signal;
};

static pid_t
fake_sync_waitpid(pid_t child_pid, int *status, int options, void *opaque)
{
	struct fake_waitpid_context *context =
		(struct fake_waitpid_context *)opaque;

	assert(child_pid == (pid_t)1234);
	assert(options == 0);
	context->calls++;
	if (context->interruptions_remaining > 0) {
		context->interruptions_remaining--;
		errno = EINTR;
		return (pid_t)-1;
	}
	if (context->error) {
		errno = context->error;
		return (pid_t)-1;
	}
	*status = context->result_status;
	return context->result_pid;
}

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

static int
test_waitpid_retries_after_eintr_and_bounds_failures(void)
{
	struct fake_waitpid_context context;
	int status = 0;
	pid_t waited;

	memset(&context, 0, sizeof(context));
	context.interruptions_remaining = PROCESS_IO_MAX_INTERRUPTS;
	context.result_pid = (pid_t)1234;
	context.result_status = 0x1234;
	waited = shutils_sync_waitpid_with_retry(
		(pid_t)1234, &status, fake_sync_waitpid, &context);
	CHECK(waited == (pid_t)1234);
	CHECK(context.calls == PROCESS_IO_MAX_INTERRUPTS + 1);
	CHECK(status == 0x1234);

	memset(&context, 0, sizeof(context));
	context.interruptions_remaining = PROCESS_IO_MAX_INTERRUPTS + 1;
	errno = 0;
	CHECK(shutils_sync_waitpid_with_retry(
		      (pid_t)1234, &status, fake_sync_waitpid, &context) ==
	      (pid_t)-1);
	CHECK(context.calls == PROCESS_IO_MAX_INTERRUPTS + 1);
	CHECK(errno == EINTR);

	memset(&context, 0, sizeof(context));
	context.error = ECHILD;
	errno = 0;
	CHECK(shutils_sync_waitpid_with_retry(
		      (pid_t)1234, &status, fake_sync_waitpid, &context) ==
	      (pid_t)-1);
	CHECK(context.calls == 1);
	CHECK(errno == ECHILD);

	errno = 0;
	CHECK(shutils_sync_waitpid_with_retry(
		      (pid_t)0, &status, fake_sync_waitpid, &context) ==
	      (pid_t)-1);
	CHECK(errno == EINVAL);
	errno = 0;
	CHECK(shutils_sync_waitpid_with_retry(
		      (pid_t)1234, NULL, fake_sync_waitpid, &context) ==
	      (pid_t)-1);
	CHECK(errno == EINVAL);
	errno = 0;
	CHECK(shutils_sync_waitpid_with_retry(
		      (pid_t)1234, &status, NULL, &context) ==
	      (pid_t)-1);
	CHECK(errno == EINVAL);
	return 0;
}


static pid_t
fake_getpgid(pid_t child_pid, void *opaque)
{
	struct fake_waitpid_context *context =
		(struct fake_waitpid_context *)opaque;

	assert(child_pid == (pid_t)1234);
	context->getpgid_calls++;
	if (context->getpgid_error != 0) {
		errno = context->getpgid_error;
		return (pid_t)-1;
	}
	return context->process_group;
}

static int
fake_kill(pid_t target, int signal_number, void *opaque)
{
	struct fake_waitpid_context *context =
		(struct fake_waitpid_context *)opaque;

	context->kill_calls++;
	context->kill_target = target;
	context->kill_signal = signal_number;
	if (context->kill_result < 0) {
		errno = context->kill_error;
		return -1;
	}
	return context->kill_result;
}

static int
test_cancel_targets_private_group_and_reaps_exact_child(void)
{
	struct fake_waitpid_context context;
	int status = 0;

	memset(&context, 0, sizeof(context));
	context.process_group = (pid_t)1234;
	context.result_pid = (pid_t)1234;
	context.result_status = 0x5678;
	CHECK(shutils_sync_wait_cancel_child_with_ops(
		      (pid_t)1234, &status, fake_getpgid, fake_kill,
		      fake_sync_waitpid, &context) == 0);
	CHECK(context.getpgid_calls == 1);
	CHECK(context.kill_calls == 1);
	CHECK(context.kill_target == (pid_t)-1234);
	CHECK(context.kill_signal == SIGKILL);
	CHECK(context.calls == 1);
	CHECK(status == 0x5678);
	return 0;
}

static int
test_cancel_targets_only_child_outside_private_group(void)
{
	struct fake_waitpid_context context;
	int status = 0;

	memset(&context, 0, sizeof(context));
	context.process_group = (pid_t)77;
	context.result_pid = (pid_t)1234;
	CHECK(shutils_sync_wait_cancel_child_with_ops(
		      (pid_t)1234, &status, fake_getpgid, fake_kill,
		      fake_sync_waitpid, &context) == 0);
	CHECK(context.kill_calls == 1);
	CHECK(context.kill_target == (pid_t)1234);
	CHECK(context.kill_signal == SIGKILL);
	return 0;
}

static int
test_cancel_skips_signal_when_child_is_already_gone(void)
{
	struct fake_waitpid_context context;
	int status = 0;

	memset(&context, 0, sizeof(context));
	context.getpgid_error = ESRCH;
	context.error = ECHILD;
	CHECK(shutils_sync_wait_cancel_child_with_ops(
		      (pid_t)1234, &status, fake_getpgid, fake_kill,
		      fake_sync_waitpid, &context) == 0);
	CHECK(context.kill_calls == 0);
	CHECK(context.calls == 1);
	return 0;
}

static int
test_cancel_falls_back_to_exact_child_on_group_lookup_error(void)
{
	struct fake_waitpid_context context;
	int status = 0;

	memset(&context, 0, sizeof(context));
	context.getpgid_error = EACCES;
	context.result_pid = (pid_t)1234;
	CHECK(shutils_sync_wait_cancel_child_with_ops(
		      (pid_t)1234, &status, fake_getpgid, fake_kill,
		      fake_sync_waitpid, &context) == 0);
	CHECK(context.kill_target == (pid_t)1234);
	CHECK(context.kill_signal == SIGKILL);
	return 0;
}

static int
test_cancel_retries_exact_reap_after_eintr(void)
{
	struct fake_waitpid_context context;
	int status = 0;

	memset(&context, 0, sizeof(context));
	context.process_group = (pid_t)1234;
	context.interruptions_remaining = 4;
	context.result_pid = (pid_t)1234;
	CHECK(shutils_sync_wait_cancel_child_with_ops(
		      (pid_t)1234, &status, fake_getpgid, fake_kill,
		      fake_sync_waitpid, &context) == 0);
	CHECK(context.kill_calls == 1);
	CHECK(context.calls == 5);
	return 0;
}

static int
test_cancel_wait_interruptions_are_bounded(void)
{
	struct fake_waitpid_context context;
	int status = 0;

	memset(&context, 0, sizeof(context));
	context.process_group = (pid_t)1234;
	context.interruptions_remaining = PROCESS_IO_MAX_INTERRUPTS + 2U;
	errno = 0;
	CHECK(shutils_sync_wait_cancel_child_with_ops(
		      (pid_t)1234, &status, fake_getpgid, fake_kill,
		      fake_sync_waitpid, &context) == EINTR);
	CHECK(errno == EINTR);
	CHECK(context.kill_calls == 1);
	CHECK(context.calls == PROCESS_IO_MAX_INTERRUPTS + 1U);
	CHECK(context.interruptions_remaining == 1U);
	return 0;
}

static int
test_cancel_reports_signal_failure_without_waiting(void)
{
	struct fake_waitpid_context context;
	int status = 0;

	memset(&context, 0, sizeof(context));
	context.process_group = (pid_t)1234;
	context.kill_result = -1;
	context.kill_error = EPERM;
	errno = 0;
	CHECK(shutils_sync_wait_cancel_child_with_ops(
		      (pid_t)1234, &status, fake_getpgid, fake_kill,
		      fake_sync_waitpid, &context) == EPERM);
	CHECK(errno == EPERM);
	CHECK(context.kill_calls == 1);
	CHECK(context.calls == 0);
	return 0;
}

static int
test_cancel_rejects_invalid_arguments(void)
{
	struct fake_waitpid_context context;
	int status = 0;

	memset(&context, 0, sizeof(context));
	CHECK(shutils_sync_wait_cancel_child_with_ops(
		      0, &status, fake_getpgid, fake_kill,
		      fake_sync_waitpid, &context) == EINVAL);
	CHECK(shutils_sync_wait_cancel_child_with_ops(
		      (pid_t)1234, NULL, fake_getpgid, fake_kill,
		      fake_sync_waitpid, &context) == EINVAL);
	CHECK(shutils_sync_wait_cancel_child_with_ops(
		      (pid_t)1234, &status, NULL, fake_kill,
		      fake_sync_waitpid, &context) == EINVAL);
	CHECK(shutils_sync_wait_cancel_child_with_ops(
		      (pid_t)1234, &status, fake_getpgid, NULL,
		      fake_sync_waitpid, &context) == EINVAL);
	CHECK(shutils_sync_wait_cancel_child_with_ops(
		      (pid_t)1234, &status, fake_getpgid, fake_kill,
		      NULL, &context) == EINVAL);
	return 0;
}


static pid_t
real_getpgid(pid_t child_pid, void *context)
{
	(void)context;
	return getpgid(child_pid);
}

static int
real_kill(pid_t target, int signal_number, void *context)
{
	(void)context;
	return kill(target, signal_number);
}

static pid_t
real_waitpid(pid_t child_pid, int *status, int options, void *context)
{
	(void)context;
	return waitpid(child_pid, status, options);
}

/* Exercise the same getpgid/kill/waitpid adapters used by production _eval(). */
static int
test_cancel_private_group_with_real_child(void)
{
	int ready_pipe[2];
	char ready = '\0';
	sigset_t blocked, original_mask;
	pid_t child, waited;
	int status = 0;

	CHECK(sigemptyset(&blocked) == 0);
	CHECK(sigaddset(&blocked, SIGCHLD) == 0);
	CHECK(sigprocmask(SIG_BLOCK, &blocked, &original_mask) == 0);
	CHECK(pipe(ready_pipe) == 0);
	child = fork();
	CHECK(child >= 0);
	if (child == 0) {
		sigset_t empty;

		close(ready_pipe[0]);
		sigemptyset(&empty);
		sigprocmask(SIG_SETMASK, &empty, NULL);
		if (setsid() < 0)
			_exit(90);
		if (write(ready_pipe[1], "R", 1) != 1)
			_exit(91);
		close(ready_pipe[1]);
		for (;;)
			pause();
	}
	close(ready_pipe[1]);
	do {
		waited = read(ready_pipe[0], &ready, 1);
	} while (waited < 0 && errno == EINTR);
	close(ready_pipe[0]);
	CHECK(waited == 1 && ready == 'R');
	CHECK(getpgid(child) == child);

	CHECK(shutils_sync_wait_cancel_child_with_ops(
		      child, &status, real_getpgid, real_kill,
		      real_waitpid, NULL) == 0);
	CHECK(WIFSIGNALED(status));
	CHECK(WTERMSIG(status) == SIGKILL);
	CHECK(sigprocmask(SIG_SETMASK, &original_mask, NULL) == 0);
	return 0;
}

static int
test_cancel_nonleader_with_real_child(void)
{
	int ready_pipe[2];
	char ready = '\0';
	sigset_t blocked, original_mask;
	pid_t child, waited;
	int status = 0;

	CHECK(sigemptyset(&blocked) == 0);
	CHECK(sigaddset(&blocked, SIGCHLD) == 0);
	CHECK(sigprocmask(SIG_BLOCK, &blocked, &original_mask) == 0);
	CHECK(pipe(ready_pipe) == 0);
	child = fork();
	CHECK(child >= 0);
	if (child == 0) {
		close(ready_pipe[0]);
		if (write(ready_pipe[1], "R", 1) != 1)
			_exit(92);
		close(ready_pipe[1]);
		for (;;)
			pause();
	}
	close(ready_pipe[1]);
	do {
		waited = read(ready_pipe[0], &ready, 1);
	} while (waited < 0 && errno == EINTR);
	close(ready_pipe[0]);
	CHECK(waited == 1 && ready == 'R');
	CHECK(getpgid(child) != child);

	CHECK(shutils_sync_wait_cancel_child_with_ops(
		      child, &status, real_getpgid, real_kill,
		      real_waitpid, NULL) == 0);
	CHECK(WIFSIGNALED(status));
	CHECK(WTERMSIG(status) == SIGKILL);
	CHECK(sigprocmask(SIG_SETMASK, &original_mask, NULL) == 0);
	return 0;
}

int
main(void)
{
	assert(test_waitpid_retries_after_eintr_and_bounds_failures() == 0);
	assert(test_mask_helpers_reject_invalid_inputs_and_report_failures() == 0);
	assert(test_sigchld_reaper_cannot_steal_synchronous_child() == 0);
	assert(test_cancel_targets_private_group_and_reaps_exact_child() == 0);
	assert(test_cancel_targets_only_child_outside_private_group() == 0);
	assert(test_cancel_skips_signal_when_child_is_already_gone() == 0);
	assert(test_cancel_falls_back_to_exact_child_on_group_lookup_error() == 0);
	assert(test_cancel_retries_exact_reap_after_eintr() == 0);
	assert(test_cancel_wait_interruptions_are_bounded() == 0);
	assert(test_cancel_reports_signal_failure_without_waiting() == 0);
	assert(test_cancel_rejects_invalid_arguments() == 0);
	assert(test_cancel_private_group_with_real_child() == 0);
	assert(test_cancel_nonleader_with_real_child() == 0);
	puts("synchronous _eval wait cleanup regression: PASS");
	return 0;
}
