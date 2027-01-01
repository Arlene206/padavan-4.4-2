#include <assert.h>
#include <signal.h>
#include <errno.h>
#include <string.h>

#include "pid1_signal_policy.h"
#include "service_start_status.h"
#include "service_wait_policy.h"

static int fake_empty_result;
static int fake_empty_errno;
static int fake_empty_calls;
static int fake_add_result;
static int fake_add_errno;
static int fake_add_calls;
static int fake_add_signal;

static int
fake_signal_empty(sigset_t *set)
{
	fake_empty_calls++;
	if (fake_empty_result < 0) {
		errno = fake_empty_errno;
		return -1;
	}
	return sigemptyset(set);
}

static int
fake_signal_add(sigset_t *set, int signal_number)
{
	fake_add_calls++;
	fake_add_signal = signal_number;
	if (fake_add_result < 0) {
		errno = fake_add_errno;
		return -1;
	}
	return sigaddset(set, signal_number);
}

static int
test_pid1_signal_set_initialization_reports_failures(void)
{
	sigset_t set;

	if (pid1_signal_empty_set(NULL, &set) != EINVAL ||
	    pid1_signal_empty_set(fake_signal_empty, NULL) != EINVAL ||
	    pid1_signal_add_set(NULL, &set, SIGUSR1) != EINVAL ||
	    pid1_signal_add_set(fake_signal_add, NULL, SIGUSR1) != EINVAL)
		return 1;

	fake_empty_result = 0;
	fake_empty_errno = EBUSY;
	fake_empty_calls = 0;
	sigemptyset(&set);
	sigaddset(&set, SIGUSR1);
	errno = EINTR;
	if (pid1_signal_empty_set(fake_signal_empty, &set) != 0 ||
	    fake_empty_calls != 1 || sigismember(&set, SIGUSR1) != 0 ||
	    errno != 0)
		return 1;

	fake_empty_result = -1;
	fake_empty_errno = EACCES;
	if (pid1_signal_empty_set(fake_signal_empty, &set) != EACCES)
		return 1;
	fake_empty_errno = 0;
	if (pid1_signal_empty_set(fake_signal_empty, &set) != EIO)
		return 1;

	fake_add_result = 0;
	fake_add_errno = EBUSY;
	fake_add_calls = 0;
	errno = EINTR;
	if (pid1_signal_add_set(fake_signal_add, &set, SIGUSR2) != 0 ||
	    fake_add_calls != 1 || fake_add_signal != SIGUSR2 ||
	    sigismember(&set, SIGUSR2) != 1 || errno != 0)
		return 1;

	/* SIGCHLD must be part of PID 1's blocked wait mask before sigsuspend. */
	fake_add_calls = 0;
	if (pid1_signal_add_set(fake_signal_add, &set, SIGCHLD) != 0 ||
	    fake_add_calls != 1 || fake_add_signal != SIGCHLD ||
	    sigismember(&set, SIGCHLD) != 1)
		return 1;

	fake_add_result = -1;
	fake_add_errno = ERANGE;
	if (pid1_signal_add_set(fake_signal_add, &set, SIGTERM) != ERANGE)
		return 1;
	fake_add_errno = 0;
	if (pid1_signal_add_set(fake_signal_add, &set, SIGTERM) != EIO)
		return 1;

	return 0;
}

static int fake_mask_how;
static int fake_mask_result;
static int fake_mask_errno;
static int fake_mask_saw_sigusr1;
static int fake_mask_saw_sigalrm;
static int fake_mask_old_written;

static int
fake_sigprocmask(int how, const sigset_t *set, sigset_t *old_set)
{
	fake_mask_how = how;
	fake_mask_saw_sigusr1 = sigismember(set, SIGUSR1);
	fake_mask_saw_sigalrm = sigismember(set, SIGALRM);
	fake_mask_old_written = 0;
	if (old_set) {
		sigemptyset(old_set);
		sigaddset(old_set, SIGCHLD);
		fake_mask_old_written = 1;
	}
	if (fake_mask_result < 0) {
		errno = fake_mask_errno;
		return -1;
	}
	return 0;
}

static int fake_child_mask_calls;
static int fake_child_mask_how[2];
static int fake_child_mask_result[2];
static int fake_child_mask_errno[2];

static int
fake_child_mask_update(int how, const sigset_t *set, sigset_t *old_set)
{
	int call = fake_child_mask_calls++;

	(void)set;
	if (old_set)
		sigemptyset(old_set);
	if (call >= 2) {
		errno = EOVERFLOW;
		return -1;
	}
	fake_child_mask_how[call] = how;
	if (fake_child_mask_result[call] < 0) {
		errno = fake_child_mask_errno[call];
		return -1;
	}
	return 0;
}

static int
test_pid1_child_mask_restore_falls_back_and_reports_persistent_failure(void)
{
	sigset_t saved_mask;
	sigset_t child_mask;
	int restore_status;
	int unblock_status;
	int status;

	sigemptyset(&saved_mask);
	sigaddset(&saved_mask, SIGUSR1);
	sigemptyset(&child_mask);
	sigaddset(&child_mask, SIGCHLD);

	/* A normal restore is one operation and does not alter SIGCHLD alone. */
	fake_child_mask_calls = 0;
	fake_child_mask_result[0] = 0;
	fake_child_mask_result[1] = 0;
	restore_status = -1;
	unblock_status = -1;
	status = pid1_signal_restore_child_mask_with_ops(
		fake_child_mask_update, &saved_mask, &child_mask,
		&restore_status, &unblock_status);
	if (status != 0 || restore_status != 0 || unblock_status != 0 ||
	    fake_child_mask_calls != 1 || fake_child_mask_how[0] != SIG_SETMASK)
		return 1;

	/* If restoring the full mask fails, a successful SIGCHLD unblock suffices. */
	fake_child_mask_calls = 0;
	fake_child_mask_result[0] = -1;
	fake_child_mask_errno[0] = EACCES;
	fake_child_mask_result[1] = 0;
	restore_status = -1;
	unblock_status = -1;
	status = pid1_signal_restore_child_mask_with_ops(
		fake_child_mask_update, &saved_mask, &child_mask,
		&restore_status, &unblock_status);
	if (status != 0 || restore_status != EACCES || unblock_status != 0 ||
	    fake_child_mask_calls != 2 ||
	    fake_child_mask_how[0] != SIG_SETMASK ||
	    fake_child_mask_how[1] != SIG_UNBLOCK)
		return 1;

	/* Two failed operations must retain the first error for the caller. */
	fake_child_mask_calls = 0;
	fake_child_mask_result[0] = -1;
	fake_child_mask_errno[0] = EACCES;
	fake_child_mask_result[1] = -1;
	fake_child_mask_errno[1] = EBUSY;
	restore_status = -1;
	unblock_status = -1;
	status = pid1_signal_restore_child_mask_with_ops(
		fake_child_mask_update, &saved_mask, &child_mask,
		&restore_status, &unblock_status);
	if (status != EACCES || restore_status != EACCES ||
	    unblock_status != EBUSY || fake_child_mask_calls != 2)
		return 1;

	return pid1_signal_restore_child_mask_with_ops(
		       fake_child_mask_update, NULL, &child_mask,
		       &restore_status, &unblock_status) != EINVAL ||
	       pid1_signal_restore_child_mask_with_ops(
		       NULL, &saved_mask, &child_mask,
		       &restore_status, &unblock_status) != EINVAL;
}

static int
test_pid1_signal_mask_update_reports_failures(void)
{
	sigset_t set;
	sigset_t old_set;

	sigemptyset(&set);
	sigaddset(&set, SIGUSR1);
	if (pid1_signal_update_mask(NULL, SIG_BLOCK, &set, NULL) != EINVAL ||
	    pid1_signal_update_mask(fake_sigprocmask, SIG_BLOCK, NULL, NULL) != EINVAL)
		return 1;

	fake_mask_result = 0;
	fake_mask_errno = EBUSY;
	fake_mask_how = -1;
	fake_mask_saw_sigusr1 = 0;
	fake_mask_old_written = 0;
	errno = EINTR;
	if (pid1_signal_update_mask(fake_sigprocmask, SIG_BLOCK, &set, &old_set) != 0 ||
	    fake_mask_how != SIG_BLOCK || fake_mask_saw_sigusr1 != 1 ||
	    !fake_mask_old_written || sigismember(&old_set, SIGCHLD) != 1 ||
	    errno != 0)
		return 1;

	/* The old-mask output is optional for transitions that do not need it. */
	sigemptyset(&set);
	sigaddset(&set, SIGALRM);
	errno = EINTR;
	if (pid1_signal_update_mask(fake_sigprocmask, SIG_UNBLOCK, &set, NULL) != 0 ||
	    fake_mask_how != SIG_UNBLOCK || fake_mask_saw_sigalrm != 1 ||
	    fake_mask_old_written || errno != 0)
		return 1;

	fake_mask_result = -1;
	fake_mask_errno = EBUSY;
	if (pid1_signal_update_mask(fake_sigprocmask, SIG_SETMASK, &set, NULL) != EBUSY)
		return 1;

	fake_mask_errno = 0;
	if (pid1_signal_update_mask(fake_sigprocmask, SIG_UNBLOCK, &set, NULL) != EIO)
		return 1;

	return pid1_signal_status_merge(0, EBUSY) != EBUSY ||
	       pid1_signal_status_merge(EBUSY, 0) != EBUSY ||
	       pid1_signal_status_merge(EBUSY, EIO) != EBUSY;
}

static void
test_pid1_mask_recovery_retries_before_normal_wait(void)
{
	assert(pid1_signal_mask_recovery_retry_required(1, EIO, 0) == 1);
	assert(pid1_signal_mask_recovery_retry_required(1, EBUSY, 0) == 1);
	assert(pid1_signal_mask_recovery_retry_required(1, 0, 0) == 0);
	assert(pid1_signal_mask_recovery_retry_required(0, EIO, 0) == 0);
	assert(pid1_signal_mask_recovery_retry_required(0, 0, 0) == 0);

	/* Do not defer terminal shutdown processing for a queued-work mask retry. */
	assert(pid1_signal_mask_recovery_retry_required(1, EIO, 1) == 0);
}

static int fake_signal_number;
static int fake_signal_result;
static int fake_signal_errno;
static void (*fake_signal_handler)(int);

static int
fake_sigaction(int signal_number, const struct sigaction *action,
	       struct sigaction *old_action)
{
	(void)old_action;
	fake_signal_number = signal_number;
	fake_signal_handler = action ? action->sa_handler : NULL;
	if (fake_signal_result < 0) {
		errno = fake_signal_errno;
		return -1;
	}
	return 0;
}

static void
test_signal_handler(int signal_number)
{
	(void)signal_number;
}


static int
test_pid1_broken_pipe_disposition_is_scoped(void)
{
	fake_signal_result = 0;
	fake_signal_errno = EBUSY;
	fake_signal_number = 0;
	fake_signal_handler = NULL;
	errno = EINTR;
	if (pid1_signal_ignore_broken_pipe_with_ops(
		    fake_sigaction, sigemptyset) != 0 ||
	    fake_signal_number != SIGPIPE ||
	    fake_signal_handler != SIG_IGN ||
	    errno != 0)
		return 1;

	/* The ignored disposition must not leak into an exec'd recovery shell. */
	fake_signal_number = 0;
	fake_signal_handler = NULL;
	if (pid1_signal_reset_broken_pipe_with_ops(
		    fake_sigaction, sigemptyset) != 0 ||
	    fake_signal_number != SIGPIPE ||
	    fake_signal_handler != SIG_DFL ||
	    errno != 0)
		return 1;

	fake_signal_result = -1;
	fake_signal_errno = EACCES;
	if (pid1_signal_ignore_broken_pipe_with_ops(
		    fake_sigaction, sigemptyset) != EACCES)
		return 1;
	fake_signal_errno = 0;
	if (pid1_signal_reset_broken_pipe_with_ops(
		    fake_sigaction, sigemptyset) != EIO)
		return 1;

	return pid1_signal_ignore_broken_pipe_with_ops(NULL, sigemptyset) != EINVAL ||
	       pid1_signal_reset_broken_pipe_with_ops(fake_sigaction, NULL) != EINVAL;
}

static int
test_pid1_signal_installation_reports_failures(void)
{
	struct sigaction action;

	memset(&action, 0, sizeof(action));
	action.sa_handler = test_signal_handler;
	if (pid1_signal_install_action(NULL, SIGTERM, &action) != EINVAL ||
	    pid1_signal_install_action(fake_sigaction, SIGTERM, NULL) != EINVAL)
		return 1;

	fake_signal_result = 0;
	/* A stale caller errno must not be reported after successful install. */
	fake_signal_errno = EBUSY;
	errno = EINTR;
	fake_signal_number = 0;
	fake_signal_handler = NULL;
	if (pid1_signal_install_action(fake_sigaction, SIGTERM, &action) != 0 ||
	    fake_signal_number != SIGTERM ||
	    fake_signal_handler != test_signal_handler ||
	    errno != 0)
		return 1;

	fake_signal_result = -1;
	fake_signal_errno = EACCES;
	if (pid1_signal_install_action(fake_sigaction, SIGCHLD, &action) != EACCES)
		return 1;

	/* A failed libc call without errno still fails closed as EIO. */
	fake_signal_errno = 0;
	if (pid1_signal_install_action(fake_sigaction, SIGALRM, &action) != EIO)
		return 1;

	return pid1_signal_status_merge(0, EACCES) != EACCES ||
	       pid1_signal_status_merge(EACCES, 0) != EACCES ||
	       pid1_signal_status_merge(EACCES, EIO) != EACCES;
}


struct fake_waitpid_step {
	pid_t result;
	int error_number;
};

static struct fake_waitpid_step fake_waitpid_steps[PID1_SIGNAL_REAP_MAX_CHILDREN + PID1_SIGNAL_REAP_MAX_EINTR_RETRIES + 3U];
static int fake_waitpid_step_count;
static int fake_waitpid_step_index;

static pid_t
fake_pid1_waitpid(pid_t pid, int *status, int options)
{
	struct fake_waitpid_step step;

	assert(pid == -1);
	assert(status == NULL);
	assert(options == WNOHANG);
	assert(fake_waitpid_step_index < fake_waitpid_step_count);
	step = fake_waitpid_steps[fake_waitpid_step_index++];
	errno = step.error_number;
	return step.result;
}

static void
test_pid1_signal_reaper_preserves_errno(void)
{
	pid1_signal_state_t state = { 0, 0, 0, 0, 0, 0, 0 };

	pid1_signal_record_console_shell(&state, (sig_atomic_t)4321);
	fake_waitpid_steps[0].result = (pid_t)9876;
	fake_waitpid_steps[0].error_number = ENOTTY;
	fake_waitpid_steps[1].result = (pid_t)-1;
	fake_waitpid_steps[1].error_number = EINTR;
	fake_waitpid_steps[2].result = (pid_t)4321;
	fake_waitpid_steps[2].error_number = EBUSY;
	fake_waitpid_steps[3].result = (pid_t)-1;
	fake_waitpid_steps[3].error_number = ECHILD;
	fake_waitpid_step_count = 4;
	fake_waitpid_step_index = 0;
	errno = EACCES;

	pid1_signal_reap_available_children(&state, fake_pid1_waitpid);

	assert(fake_waitpid_step_index == 4);
	assert(state.console_shell_pid == 0);
	assert(state.reap_pending == 0);
	assert(errno == EACCES);
}

static void
test_pid1_signal_reaper_retries_unexpected_wait_errors(void)
{
	pid1_signal_state_t state = { 0, 0, 0, 0, 0, 0, 0 };

	pid1_signal_record_console_shell(&state, (sig_atomic_t)4321);
	fake_waitpid_step_count = 1;
	fake_waitpid_step_index = 0;
	fake_waitpid_steps[0].result = (pid_t)-1;
	fake_waitpid_steps[0].error_number = EIO;
	errno = EBUSY;
	pid1_signal_reap_available_children(&state, fake_pid1_waitpid);
	assert(fake_waitpid_step_index == 1);
	assert(state.reap_pending == 1);
	assert(state.console_shell_pid == (sig_atomic_t)4321);
	assert(errno == EBUSY);

	/* PID 1 retries in main context and reaps the exact child once available. */
	fake_waitpid_step_count = 2;
	fake_waitpid_step_index = 0;
	fake_waitpid_steps[0].result = (pid_t)4321;
	fake_waitpid_steps[0].error_number = 0;
	fake_waitpid_steps[1].result = (pid_t)-1;
	fake_waitpid_steps[1].error_number = ECHILD;
	errno = EACCES;
	pid1_signal_reap_available_children(&state, fake_pid1_waitpid);
	assert(fake_waitpid_step_index == 2);
	assert(state.reap_pending == 0);
	assert(state.console_shell_pid == 0);
	assert(state.console_shell_reaped == 1);
	assert(errno == EACCES);

	/* An unexpected failure without errno must also remain retryable. */
	memset(&state, 0, sizeof(state));
	fake_waitpid_step_count = 1;
	fake_waitpid_step_index = 0;
	fake_waitpid_steps[0].result = (pid_t)-1;
	fake_waitpid_steps[0].error_number = 0;
	pid1_signal_reap_available_children(&state, fake_pid1_waitpid);
	assert(state.reap_pending == 1);
}

static void
test_pid1_signal_reaper_bounds_and_resumes(void)
{
	pid1_signal_state_t state = { 0, 0, 0, 0, 0, 0, 0 };
	unsigned int i;

	pid1_signal_record_console_shell(&state, (sig_atomic_t)4321);
	fake_waitpid_step_count = PID1_SIGNAL_REAP_MAX_EINTR_RETRIES + 1U;
	fake_waitpid_step_index = 0;
	for (i = 0; i < PID1_SIGNAL_REAP_MAX_EINTR_RETRIES + 1U; i++) {
		fake_waitpid_steps[i].result = (pid_t)-1;
		fake_waitpid_steps[i].error_number = EINTR;
	}
	errno = EBUSY;
	pid1_signal_reap_available_children(&state, fake_pid1_waitpid);

	assert(fake_waitpid_step_index ==
	       (int)(PID1_SIGNAL_REAP_MAX_EINTR_RETRIES + 1U));
	assert(state.reap_pending == 1);
	assert(state.console_shell_pid == (sig_atomic_t)4321);
	assert(errno == EBUSY);

	/* Main-context retry drains the exact child after the handler deferred. */
	fake_waitpid_step_count = 2;
	fake_waitpid_step_index = 0;
	fake_waitpid_steps[0].result = (pid_t)4321;
	fake_waitpid_steps[0].error_number = 0;
	fake_waitpid_steps[1].result = (pid_t)-1;
	fake_waitpid_steps[1].error_number = ECHILD;
	errno = EACCES;
	pid1_signal_reap_available_children(&state, fake_pid1_waitpid);

	assert(fake_waitpid_step_index == 2);
	assert(state.reap_pending == 0);
	assert(state.console_shell_pid == 0);
	assert(state.console_shell_reaped == 1);
	assert(errno == EACCES);

	/* Exactly eight interruptions remain retryable within one drain pass. */
	memset(&state, 0, sizeof(state));
	fake_waitpid_step_count = PID1_SIGNAL_REAP_MAX_EINTR_RETRIES + 2U;
	fake_waitpid_step_index = 0;
	for (i = 0; i < PID1_SIGNAL_REAP_MAX_EINTR_RETRIES; i++) {
		fake_waitpid_steps[i].result = (pid_t)-1;
		fake_waitpid_steps[i].error_number = EINTR;
	}
	fake_waitpid_steps[PID1_SIGNAL_REAP_MAX_EINTR_RETRIES].result = (pid_t)7654;
	fake_waitpid_steps[PID1_SIGNAL_REAP_MAX_EINTR_RETRIES].error_number = 0;
	fake_waitpid_steps[PID1_SIGNAL_REAP_MAX_EINTR_RETRIES + 1U].result = 0;
	fake_waitpid_steps[PID1_SIGNAL_REAP_MAX_EINTR_RETRIES + 1U].error_number = 0;
	pid1_signal_reap_available_children(&state, fake_pid1_waitpid);
	assert(fake_waitpid_step_index ==
	       (int)(PID1_SIGNAL_REAP_MAX_EINTR_RETRIES + 2U));
	assert(state.reap_pending == 0);
}

static void
test_pid1_signal_reaper_bounds_child_storm_and_resumes(void)
{
	pid1_signal_state_t state = { 0, 0, 0, 0, 0, 0, 0 };
	unsigned int i;

	pid1_signal_record_console_shell(&state, (sig_atomic_t)4321);
	fake_waitpid_step_count = (int)PID1_SIGNAL_REAP_MAX_CHILDREN;
	fake_waitpid_step_index = 0;
	for (i = 0; i < PID1_SIGNAL_REAP_MAX_CHILDREN; i++) {
		fake_waitpid_steps[i].result = (pid_t)(10000U + i);
		fake_waitpid_steps[i].error_number = 0;
	}

	errno = EBUSY;
	pid1_signal_reap_available_children(&state, fake_pid1_waitpid);

	assert(fake_waitpid_step_index == (int)PID1_SIGNAL_REAP_MAX_CHILDREN);
	assert(state.reap_pending == 1);
	assert(state.console_shell_pid == (sig_atomic_t)4321);
	assert(errno == EBUSY);

	/* The main-loop drain resumes after the signal-context child budget. */
	fake_waitpid_step_count = 2;
	fake_waitpid_step_index = 0;
	fake_waitpid_steps[0].result = (pid_t)4321;
	fake_waitpid_steps[0].error_number = 0;
	fake_waitpid_steps[1].result = 0;
	fake_waitpid_steps[1].error_number = 0;
	pid1_signal_reap_available_children(&state, fake_pid1_waitpid);

	assert(fake_waitpid_step_index == 2);
	assert(state.reap_pending == 0);
	assert(state.console_shell_pid == 0);
	assert(state.console_shell_reaped == 1);
	assert(errno == EBUSY);
}

static void
test_pid1_signal_shutdown_quiescence(void)
{
	assert(pid1_signal_shutdown_quiesce_required(0, 0) == 0);
	assert(pid1_signal_shutdown_quiesce_required(0, 1) == 0);
	assert(pid1_signal_shutdown_quiesce_required(1, 0) == 0);
	assert(pid1_signal_shutdown_quiesce_required(1, 1) == 1);
}

struct pid1_emergency_shutdown_fixture {
	int block_status;
	int terminate_status;
	int wait_status;
	int calls;
	int order[3];
};

static int
fake_emergency_shutdown_block(void *opaque)
{
	struct pid1_emergency_shutdown_fixture *fixture =
		(struct pid1_emergency_shutdown_fixture *)opaque;

	fixture->order[fixture->calls] = 1;
	fixture->calls++;
	return fixture->block_status;
}

static int
fake_emergency_shutdown_terminate(void *opaque)
{
	struct pid1_emergency_shutdown_fixture *fixture =
		(struct pid1_emergency_shutdown_fixture *)opaque;

	fixture->order[fixture->calls] = 2;
	fixture->calls++;
	return fixture->terminate_status;
}

static int
fake_emergency_shutdown_wait(void *opaque)
{
	struct pid1_emergency_shutdown_fixture *fixture =
		(struct pid1_emergency_shutdown_fixture *)opaque;

	fixture->order[fixture->calls] = 3;
	fixture->calls++;
	return fixture->wait_status;
}

static void
test_pid1_emergency_shutdown_blocks_then_terminates_then_waits(void)
{
	struct pid1_emergency_shutdown_fixture fixture;

	memset(&fixture, 0, sizeof(fixture));
	assert(pid1_signal_emergency_shutdown_grace_wait(
		fake_emergency_shutdown_block, fake_emergency_shutdown_terminate,
		fake_emergency_shutdown_wait, &fixture) == 0);
	assert(fixture.calls == 3);
	assert(fixture.order[0] == 1);
	assert(fixture.order[1] == 2);
	assert(fixture.order[2] == 3);

	/* A failed mask operation must not skip terminating children or waiting. */
	memset(&fixture, 0, sizeof(fixture));
	fixture.block_status = EACCES;
	assert(pid1_signal_emergency_shutdown_grace_wait(
		fake_emergency_shutdown_block, fake_emergency_shutdown_terminate,
		fake_emergency_shutdown_wait, &fixture) == EACCES);
	assert(fixture.calls == 3);
	assert(fixture.order[0] == 1 && fixture.order[1] == 2 &&
	       fixture.order[2] == 3);

	/* A wait failure is reported when preparation and termination succeed. */
	memset(&fixture, 0, sizeof(fixture));
	fixture.wait_status = EINTR;
	assert(pid1_signal_emergency_shutdown_grace_wait(
		fake_emergency_shutdown_block, fake_emergency_shutdown_terminate,
		fake_emergency_shutdown_wait, &fixture) == EINTR);
	assert(fixture.calls == 3);

	/* Earlier errors are preserved while every shutdown step still runs. */
	memset(&fixture, 0, sizeof(fixture));
	fixture.block_status = EACCES;
	fixture.terminate_status = EPERM;
	fixture.wait_status = EINTR;
	assert(pid1_signal_emergency_shutdown_grace_wait(
		fake_emergency_shutdown_block, fake_emergency_shutdown_terminate,
		fake_emergency_shutdown_wait, &fixture) == EACCES);
	assert(fixture.calls == 3);
	assert(pid1_signal_emergency_shutdown_grace_wait(
		NULL, fake_emergency_shutdown_terminate,
		fake_emergency_shutdown_wait, &fixture) == EINVAL);
}

static void
test_sigchld_failure_requires_persistent_reap_polling(void)
{
	assert(pid1_signal_reap_polling_required(0) == 0);
	assert(pid1_signal_reap_polling_required(EIO) == 1);
	assert(pid1_signal_reap_polling_required(EACCES) == 1);
	/* The fallback authorizes child supervision without a SIGCHLD handler. */
	assert(pid1_signal_console_shell_async_allowed(
		       EIO, pid1_signal_reap_polling_required(EIO)) == 1);

	/* Unblocking SIGCHLD cannot restore an action that was never installed. */
	assert(pid1_signal_reap_polling_can_resume(0, 0) == 1);
	assert(pid1_signal_reap_polling_can_resume(0, EBUSY) == 0);
	assert(pid1_signal_reap_polling_can_resume(EIO, 0) == 0);
	assert(pid1_signal_reap_polling_can_resume(EACCES, EBUSY) == 0);
}

static void
test_reap_polling_preserves_interactive_console_restart_path(void)
{
	assert(pid1_signal_reap_polling_should_yield(1, 1, 0) == 1);
	assert(pid1_signal_reap_polling_should_yield(1, 0, 1234) == 1);
	assert(pid1_signal_reap_polling_should_yield(1, 0, 0) == 0);
	assert(pid1_signal_reap_polling_should_yield(0, 0, 1234) == 0);
}

static void
test_failed_recovery_shell_start_yields_to_child_reaper(void)
{
	assert(pid1_signal_reap_polling_after_shell_start_failure_should_yield(1, 0) == 1);
	assert(pid1_signal_reap_polling_after_shell_start_failure_should_yield(1, -1) == 1);
	assert(pid1_signal_reap_polling_after_shell_start_failure_should_yield(1, 1234) == 0);
	assert(pid1_signal_reap_polling_after_shell_start_failure_should_yield(0, 0) == 0);
}

static void
test_wait_mask_failure_keeps_interactive_console_recovery_available(void)
{
	assert(pid1_signal_console_shell_recovery_start_allowed(EIO, 0, 0, 0) == 1);
	assert(pid1_signal_console_shell_recovery_start_allowed(0, 0, 0, 0) == 0);
	assert(pid1_signal_console_shell_recovery_start_allowed(EIO, 1, 0, 0) == 0);
	assert(pid1_signal_console_shell_recovery_start_allowed(EIO, 0, 1, 0) == 0);
	assert(pid1_signal_console_shell_recovery_start_allowed(EIO, 0, 0, 1234) == 0);
}

static void
test_console_shell_async_mode_uses_handler_or_polling(void)
{
	assert(pid1_signal_console_shell_async_allowed(0, 0) == 1);
	assert(pid1_signal_console_shell_async_allowed(0, 1) == 1);
	assert(pid1_signal_console_shell_async_allowed(EIO, 0) == 0);
	assert(pid1_signal_console_shell_async_allowed(EACCES, 0) == 0);
	assert(pid1_signal_console_shell_async_allowed(EIO, 1) == 1);
	assert(pid1_signal_console_shell_async_allowed(EACCES, 1) == 1);
}

static void
test_console_shell_sigchld_mask_is_required_only_with_handler(void)
{
	assert(pid1_signal_console_shell_sigchld_mask_required(0) == 1);
	assert(pid1_signal_console_shell_sigchld_mask_required(EIO) == 0);
	assert(pid1_signal_console_shell_sigchld_mask_required(EACCES) == 0);
}

static void
test_console_shell_fork_failure_errno_survives_perror(void)
{
	int failure_errno;

	assert(pid1_signal_console_shell_fork_failure_errno(ENOSPC, 0) == ENOSPC);
	assert(pid1_signal_console_shell_fork_failure_errno(ENOSPC, EBUSY) == EBUSY);
	assert(pid1_signal_console_shell_fork_failure_errno(0, 0) == EIO);

	/* perror() can change errno; the selected failure must still be restored. */
	failure_errno = pid1_signal_console_shell_fork_failure_errno(ENOSPC, 0);
	errno = EACCES;
	rc_service_lifecycle_restore_errno(failure_errno);
	assert(errno == ENOSPC);

	failure_errno = pid1_signal_console_shell_fork_failure_errno(ENOSPC, EBUSY);
	errno = ENOSPC;
	rc_service_lifecycle_restore_errno(failure_errno);
	assert(errno == EBUSY);
}


static volatile sig_atomic_t fake_sighup_handler_calls;

static void
fake_sighup_event_handler(int signal_number)
{
	(void)signal_number;
	fake_sighup_handler_calls++;
}

static void
test_sighup_uses_ignore_disposition(void)
{
	struct sigaction action, old_action;

	memset(&action, 0, sizeof(action));
	action.sa_handler = pid1_signal_event_disposition(
		SIGHUP, fake_sighup_event_handler);
	assert(action.sa_handler == SIG_IGN);
	assert(sigemptyset(&action.sa_mask) == 0);
	assert(sigaction(SIGHUP, &action, &old_action) == 0);

	fake_sighup_handler_calls = 0;
	assert(raise(SIGHUP) == 0);
	assert(fake_sighup_handler_calls == 0);

	assert(sigaction(SIGHUP, &old_action, NULL) == 0);
	assert(pid1_signal_event_disposition(
		SIGUSR1, fake_sighup_event_handler) == fake_sighup_event_handler);
	assert(pid1_signal_event_disposition(
		SIGUSR2, fake_sighup_event_handler) == fake_sighup_event_handler);
	assert(pid1_signal_event_disposition(
		SIGALRM, fake_sighup_event_handler) == fake_sighup_event_handler);
}

static void
test_optional_event_signal_failure_classification(void)
{
	assert(pid1_signal_event_failure_is_optional(SIGHUP));
	assert(pid1_signal_event_failure_is_optional(SIGUSR2));
	assert(!pid1_signal_event_failure_is_optional(SIGUSR1));
	assert(!pid1_signal_event_failure_is_optional(SIGALRM));
	assert(!pid1_signal_event_failure_is_optional(SIGTERM));
}

static void
test_sigusr2_requires_handler_or_successful_block(void)
{
	assert(pid1_signal_reserved_event_safety_status(0, 0) == 0);
	assert(pid1_signal_reserved_event_safety_status(EIO, 0) == 0);
	assert(pid1_signal_reserved_event_safety_status(0, EBUSY) == 0);
	assert(pid1_signal_reserved_event_safety_status(EIO, EBUSY) == EIO);
	assert(pid1_signal_reserved_event_safety_status(ENOSYS, EACCES) == ENOSYS);

	/* The startup gate must treat simultaneous loss of both protections as fatal. */
	assert(pid1_signal_status_merge(0,
		pid1_signal_reserved_event_safety_status(EIO, EBUSY)) == EIO);
}



static struct itimerval fake_pid1_alarm_timer;
static int fake_pid1_get_status;
static int fake_pid1_get_errno;
static int fake_pid1_set_status;
static int fake_pid1_set_errno;
static int fake_pid1_get_calls;
static int fake_pid1_set_calls;

static int
fake_pid1_getitimer(int which, struct itimerval *value)
{
	assert(which == ITIMER_REAL);
	fake_pid1_get_calls++;
	if (fake_pid1_get_status < 0) {
		errno = fake_pid1_get_errno;
		return -1;
	}
	*value = fake_pid1_alarm_timer;
	return 0;
}

static int
fake_pid1_setitimer(int which, const struct itimerval *value,
		    struct itimerval *old_value)
{
	assert(which == ITIMER_REAL);
	fake_pid1_set_calls++;
	if (old_value)
		*old_value = fake_pid1_alarm_timer;
	if (fake_pid1_set_status < 0) {
		errno = fake_pid1_set_errno;
		return -1;
	}
	fake_pid1_alarm_timer = *value;
	return 0;
}

static void
fake_pid1_alarm_reset(void)
{
	memset(&fake_pid1_alarm_timer, 0, sizeof(fake_pid1_alarm_timer));
	fake_pid1_get_status = 0;
	fake_pid1_get_errno = 0;
	fake_pid1_set_status = 0;
	fake_pid1_set_errno = 0;
	fake_pid1_get_calls = 0;
	fake_pid1_set_calls = 0;
}

static void
fake_pid1_alarm_set_value(time_t seconds, suseconds_t microseconds)
{
	fake_pid1_alarm_timer.it_value.tv_sec = seconds;
	fake_pid1_alarm_timer.it_value.tv_usec = microseconds;
}

static void
test_pid1_alarm_schedule_uses_precise_deadlines(void)
{
	int status;

	fake_pid1_alarm_reset();
	status = pid1_signal_alarm_schedule_earliest_with_ops(
		5U, fake_pid1_getitimer, fake_pid1_setitimer);
	assert(status == 0);
	assert(fake_pid1_get_calls == 1 && fake_pid1_set_calls == 1);
	assert(fake_pid1_alarm_timer.it_value.tv_sec == 5);
	assert(fake_pid1_alarm_timer.it_value.tv_usec == 0);
	assert(fake_pid1_alarm_timer.it_interval.tv_sec == 0);
	assert(fake_pid1_alarm_timer.it_interval.tv_usec == 0);

	fake_pid1_alarm_reset();
	fake_pid1_alarm_set_value(4, 999999);
	status = pid1_signal_alarm_schedule_earliest_with_ops(
		5U, fake_pid1_getitimer, fake_pid1_setitimer);
	assert(status == 0);
	assert(fake_pid1_get_calls == 1 && fake_pid1_set_calls == 0);
	assert(fake_pid1_alarm_timer.it_value.tv_sec == 4);
	assert(fake_pid1_alarm_timer.it_value.tv_usec == 999999);

	fake_pid1_alarm_reset();
	fake_pid1_alarm_set_value(5, 0);
	status = pid1_signal_alarm_schedule_earliest_with_ops(
		5U, fake_pid1_getitimer, fake_pid1_setitimer);
	assert(status == 0);
	assert(fake_pid1_get_calls == 1 && fake_pid1_set_calls == 0);

	fake_pid1_alarm_reset();
	fake_pid1_alarm_set_value(5, 1);
	status = pid1_signal_alarm_schedule_earliest_with_ops(
		5U, fake_pid1_getitimer, fake_pid1_setitimer);
	assert(status == 0);
	assert(fake_pid1_set_calls == 1);
	assert(fake_pid1_alarm_timer.it_value.tv_sec == 5);
	assert(fake_pid1_alarm_timer.it_value.tv_usec == 0);

	fake_pid1_alarm_reset();
	fake_pid1_alarm_set_value(10, 0);
	status = pid1_signal_alarm_schedule_earliest_with_ops(
		5U, fake_pid1_getitimer, fake_pid1_setitimer);
	assert(status == 0);
	assert(fake_pid1_alarm_timer.it_value.tv_sec == 5);
	assert(fake_pid1_alarm_timer.it_value.tv_usec == 0);

	fake_pid1_alarm_reset();
	fake_pid1_alarm_set_value(1, 500000);
	status = pid1_signal_alarm_schedule_earliest_with_ops(
		5U, fake_pid1_getitimer, fake_pid1_setitimer);
	assert(status == 0 && fake_pid1_set_calls == 0);
	assert(fake_pid1_alarm_timer.it_value.tv_sec == 1);
	assert(fake_pid1_alarm_timer.it_value.tv_usec == 500000);

	fake_pid1_alarm_reset();
	fake_pid1_alarm_set_value(4, 500000);
	status = pid1_signal_alarm_schedule_earliest_with_ops(
		1U, fake_pid1_getitimer, fake_pid1_setitimer);
	assert(status == 0 && fake_pid1_set_calls == 1);
	assert(fake_pid1_alarm_timer.it_value.tv_sec == 1);
	assert(fake_pid1_alarm_timer.it_value.tv_usec == 0);

	fake_pid1_alarm_reset();
	status = pid1_signal_alarm_schedule_earliest_with_ops(
		0U, NULL, NULL);
	assert(status == 0 && fake_pid1_get_calls == 0 && fake_pid1_set_calls == 0);
	status = pid1_signal_alarm_schedule_earliest_with_ops(
		5U, NULL, fake_pid1_setitimer);
	assert(status == EINVAL);

	fake_pid1_alarm_reset();
	fake_pid1_get_status = -1;
	fake_pid1_get_errno = EACCES;
	status = pid1_signal_alarm_schedule_earliest_with_ops(
		5U, fake_pid1_getitimer, fake_pid1_setitimer);
	assert(status == EACCES && fake_pid1_set_calls == 0);

	fake_pid1_alarm_reset();
	fake_pid1_get_status = -1;
	fake_pid1_get_errno = 0;
	status = pid1_signal_alarm_schedule_earliest_with_ops(
		5U, fake_pid1_getitimer, fake_pid1_setitimer);
	assert(status == EIO && fake_pid1_set_calls == 0);

	fake_pid1_alarm_reset();
	fake_pid1_alarm_set_value(10, 0);
	fake_pid1_set_status = -1;
	fake_pid1_set_errno = EPERM;
	status = pid1_signal_alarm_schedule_earliest_with_ops(
		5U, fake_pid1_getitimer, fake_pid1_setitimer);
	assert(status == EPERM && fake_pid1_set_calls == 1);

	fake_pid1_alarm_reset();
	fake_pid1_alarm_set_value(10, 0);
	fake_pid1_set_status = -1;
	fake_pid1_set_errno = 0;
	status = pid1_signal_alarm_schedule_earliest_with_ops(
		5U, fake_pid1_getitimer, fake_pid1_setitimer);
	assert(status == EIO && fake_pid1_set_calls == 1);
}

static void
test_pid1_alarm_scheduler_failure_preserves_interrupted_remainder(void)
{
	pid1_signal_alarm_fallback_state_t state = { { 0, 0L } };
	struct timespec remaining;

	assert(pid1_signal_alarm_fallback_record_failure(NULL, 5U) == EINVAL);
	assert(pid1_signal_alarm_fallback_record_failure(&state, 0U) == 0);
	assert(state.remaining.tv_sec == 0 && state.remaining.tv_nsec == 0L);
	assert(pid1_signal_alarm_fallback_record_failure(&state, 60U) == 0);
	assert(state.remaining.tv_sec == (time_t)60 && state.remaining.tv_nsec == 0L);

	/* EINTR returns the actual remainder, including its fractional second. */
	remaining.tv_sec = (time_t)54;
	remaining.tv_nsec = 750000000L;
	assert(pid1_signal_alarm_fallback_update_remaining(&state, &remaining) == 0);
	assert(state.remaining.tv_sec == (time_t)54);
	assert(state.remaining.tv_nsec == 750000000L);

	/* A later, longer failure cannot extend the outstanding retry deadline. */
	assert(pid1_signal_alarm_fallback_record_failure(&state, 90U) == 0);
	assert(state.remaining.tv_sec == (time_t)54);
	assert(state.remaining.tv_nsec == 750000000L);
	/* An exact-second request is earlier than a fractional remainder. */
	assert(pid1_signal_alarm_fallback_record_failure(&state, 54U) == 0);
	assert(state.remaining.tv_sec == (time_t)54);
	assert(state.remaining.tv_nsec == 0L);
	assert(pid1_signal_alarm_fallback_record_failure(&state, 30U) == 0);
	assert(state.remaining.tv_sec == (time_t)30);
	assert(state.remaining.tv_nsec == 0L);

	remaining.tv_sec = (time_t)29;
	remaining.tv_nsec = 250000000L;
	assert(pid1_signal_alarm_fallback_update_remaining(&state, &remaining) == 0);
	remaining.tv_sec = (time_t)28;
	remaining.tv_nsec = 500000000L;
	assert(pid1_signal_alarm_fallback_update_remaining(&state, &remaining) == 0);
	assert(state.remaining.tv_sec == (time_t)28);
	assert(state.remaining.tv_nsec == 500000000L);

	/* Repeated interruptions retain sub-second progress rather than restarting. */
	remaining.tv_sec = 0;
	remaining.tv_nsec = 250000000L;
	assert(pid1_signal_alarm_fallback_update_remaining(&state, &remaining) == 0);
	assert(pid1_signal_alarm_fallback_record_failure(&state, 1U) == 0);
	assert(state.remaining.tv_sec == 0);
	assert(state.remaining.tv_nsec == 250000000L);

	/* A malformed libc remainder is rejected without corrupting the deadline. */
	remaining.tv_nsec = 1000000000L;
	errno = 0;
	assert(pid1_signal_alarm_fallback_update_remaining(&state, &remaining) == EINVAL);
	assert(errno == EINVAL);
	assert(state.remaining.tv_sec == 0);
	assert(state.remaining.tv_nsec == 250000000L);

	remaining.tv_sec = 0;
	remaining.tv_nsec = 0L;
	assert(pid1_signal_alarm_fallback_update_remaining(&state, &remaining) == 0);
	assert(state.remaining.tv_sec == 0 && state.remaining.tv_nsec == 0L);
	assert(pid1_signal_alarm_fallback_record_failure(&state, 5U) == 0);
	pid1_signal_alarm_fallback_clear(&state);
	assert(state.remaining.tv_sec == 0 && state.remaining.tv_nsec == 0L);
	pid1_signal_alarm_fallback_clear(NULL);
}

static void
test_pid1_alarm_scheduler_fallback_is_armed_for_notification_retries(void)
{
	pid1_signal_alarm_fallback_state_t state = { { 0, 0L } };
	int fallback_status = -1;
	int status;

	fake_pid1_alarm_reset();
	fake_pid1_get_status = -1;
	fake_pid1_get_errno = EACCES;
	status = pid1_signal_alarm_schedule_earliest_with_fallback_ops(
		&state, 5U, fake_pid1_getitimer, fake_pid1_setitimer,
		&fallback_status);
	assert(status == EACCES);
	assert(fallback_status == 0);
	assert(fake_pid1_get_calls == 1 && fake_pid1_set_calls == 0);
	assert(state.remaining.tv_sec == (time_t)5);
	assert(state.remaining.tv_nsec == 0L);

	/* A later, longer failed request must not postpone the queued retry. */
	fake_pid1_get_errno = EIO;
	status = pid1_signal_alarm_schedule_earliest_with_fallback_ops(
		&state, 10U, fake_pid1_getitimer, fake_pid1_setitimer,
		&fallback_status);
	assert(status == EIO && fallback_status == 0);
	assert(state.remaining.tv_sec == (time_t)5);
	assert(state.remaining.tv_nsec == 0L);

	/* A failure to arm an inspected timer also enters PID 1 fallback. */
	memset(&state, 0, sizeof(state));
	fake_pid1_alarm_reset();
	fake_pid1_set_status = -1;
	fake_pid1_set_errno = EPERM;
	status = pid1_signal_alarm_schedule_earliest_with_fallback_ops(
		&state, 5U, fake_pid1_getitimer, fake_pid1_setitimer,
		&fallback_status);
	assert(status == EPERM && fallback_status == 0);
	assert(fake_pid1_get_calls == 1 && fake_pid1_set_calls == 1);
	assert(state.remaining.tv_sec == (time_t)5);
	assert(state.remaining.tv_nsec == 0L);
}


static void
test_pid1_alarm_fallback_expiry_after_interruption(void)
{
	struct timespec remaining;

	assert(!pid1_signal_alarm_fallback_remaining_expired(NULL));
	remaining.tv_sec = (time_t)1;
	remaining.tv_nsec = 0L;
	assert(!pid1_signal_alarm_fallback_remaining_expired(&remaining));
	remaining.tv_sec = (time_t)0;
	remaining.tv_nsec = 1L;
	assert(!pid1_signal_alarm_fallback_remaining_expired(&remaining));
	remaining.tv_nsec = 0L;
	assert(pid1_signal_alarm_fallback_remaining_expired(&remaining));
}



struct fake_pid1_alarm_fallback_mask {
	int calls;
	int fail_call;
	int fail_errno;
	int fail_call_2;
	int fail_errno_2;
	int how[8];
	sigset_t sets[8];
	sigset_t current;
};

static struct fake_pid1_alarm_fallback_mask fake_alarm_fallback_mask;

static int
fake_pid1_alarm_fallback_mask_update(int how, const sigset_t *set,
				     sigset_t *old_set)
{
	static const int tracked_signals[] = {
		SIGHUP, SIGUSR1, SIGUSR2, SIGALRM, SIGCHLD,
		SIGTERM, SIGQUIT, SIGPWR
	};
	size_t i;
	int call_number = ++fake_alarm_fallback_mask.calls;

	if (old_set)
		*old_set = fake_alarm_fallback_mask.current;
	if (call_number <= 8) {
		fake_alarm_fallback_mask.how[call_number - 1] = how;
		fake_alarm_fallback_mask.sets[call_number - 1] = *set;
	}
	if (fake_alarm_fallback_mask.fail_call == call_number ||
	    fake_alarm_fallback_mask.fail_call_2 == call_number) {
		errno = fake_alarm_fallback_mask.fail_call == call_number ?
			fake_alarm_fallback_mask.fail_errno :
			fake_alarm_fallback_mask.fail_errno_2;
		return -1;
	}
	if (!set) {
		errno = EINVAL;
		return -1;
	}
	if (how == SIG_SETMASK) {
		fake_alarm_fallback_mask.current = *set;
		return 0;
	}
	if (how != SIG_BLOCK && how != SIG_UNBLOCK) {
		errno = EINVAL;
		return -1;
	}
	for (i = 0; i < sizeof(tracked_signals) / sizeof(tracked_signals[0]); ++i) {
		int member = sigismember(set, tracked_signals[i]);

		if (member < 0)
			return -1;
		if (member == 1) {
			if (how == SIG_BLOCK)
				(void)sigaddset(&fake_alarm_fallback_mask.current,
						tracked_signals[i]);
			else
				(void)sigdelset(&fake_alarm_fallback_mask.current,
					tracked_signals[i]);
		}
	}
	return 0;
}

static void
test_pid1_alarm_fallback_unblocks_and_reblocks_work_signals(void)
{
	sigset_t original_mask, wait_mask;
	int fallback_status;

	memset(&fake_alarm_fallback_mask, 0,
	       sizeof(fake_alarm_fallback_mask));
	assert(sigemptyset(&original_mask) == 0);
	assert(sigaddset(&original_mask, SIGUSR2) == 0);
	assert(sigemptyset(&wait_mask) == 0);
	assert(sigaddset(&wait_mask, SIGUSR1) == 0);
	assert(sigaddset(&wait_mask, SIGALRM) == 0);
	assert(sigaddset(&wait_mask, SIGCHLD) == 0);
	assert(sigaddset(&wait_mask, SIGTERM) == 0);
	assert(sigaddset(&wait_mask, SIGQUIT) == 0);
	assert(sigaddset(&wait_mask, SIGPWR) == 0);
	fake_alarm_fallback_mask.current = wait_mask;

	/* If setup never captured a mask, the helper leaves the process untouched. */
	fallback_status = EIO;
	assert(pid1_signal_alarm_fallback_wait_restore_mask(
		       0, NULL, NULL, NULL, &fallback_status) == 0);
	assert(fallback_status == 0);
	assert(pid1_signal_alarm_fallback_wait_block_mask(
		       0, NULL, NULL) == 0);
	assert(fake_alarm_fallback_mask.calls == 0);

	/* The original mask normally restores the delivery policy in one operation. */
	assert(pid1_signal_alarm_fallback_wait_restore_mask(
		       1, &original_mask, &wait_mask,
		       fake_pid1_alarm_fallback_mask_update, &fallback_status) == 0);
	assert(fallback_status == 0);
	assert(fake_alarm_fallback_mask.calls == 1);
	assert(fake_alarm_fallback_mask.how[0] == SIG_SETMASK);
	assert(sigismember(&fake_alarm_fallback_mask.current, SIGTERM) == 0);
	assert(sigismember(&fake_alarm_fallback_mask.current, SIGQUIT) == 0);
	assert(sigismember(&fake_alarm_fallback_mask.current, SIGUSR1) == 0);
	assert(sigismember(&fake_alarm_fallback_mask.current, SIGALRM) == 0);
	assert(sigismember(&fake_alarm_fallback_mask.current, SIGCHLD) == 0);
	assert(sigismember(&fake_alarm_fallback_mask.current, SIGUSR2) == 1);

	assert(pid1_signal_alarm_fallback_wait_block_mask(
		       1, &wait_mask, fake_pid1_alarm_fallback_mask_update) == 0);
	assert(fake_alarm_fallback_mask.calls == 2);
	assert(fake_alarm_fallback_mask.how[1] == SIG_BLOCK);
	assert(sigismember(&fake_alarm_fallback_mask.current, SIGTERM) == 1);
	assert(sigismember(&fake_alarm_fallback_mask.current, SIGQUIT) == 1);
	assert(sigismember(&fake_alarm_fallback_mask.current, SIGUSR1) == 1);
	assert(sigismember(&fake_alarm_fallback_mask.current, SIGALRM) == 1);
	assert(sigismember(&fake_alarm_fallback_mask.current, SIGCHLD) == 1);

	/* A failed saved-mask restore falls back to unblocking the complete work set. */
	fake_alarm_fallback_mask.fail_call = 3;
	fake_alarm_fallback_mask.fail_errno = EPERM;
	errno = 0;
	assert(pid1_signal_alarm_fallback_wait_restore_mask(
		       1, &original_mask, &wait_mask,
		       fake_pid1_alarm_fallback_mask_update, &fallback_status) == EPERM);
	assert(errno == EPERM && fallback_status == 0);
	assert(fake_alarm_fallback_mask.calls == 4);
	assert(fake_alarm_fallback_mask.how[2] == SIG_SETMASK);
	assert(fake_alarm_fallback_mask.how[3] == SIG_UNBLOCK);
	assert(sigismember(&fake_alarm_fallback_mask.current, SIGUSR1) == 0);
	assert(sigismember(&fake_alarm_fallback_mask.current, SIGALRM) == 0);
	assert(sigismember(&fake_alarm_fallback_mask.current, SIGCHLD) == 0);
	assert(sigismember(&fake_alarm_fallback_mask.current, SIGTERM) == 0);
	assert(sigismember(&fake_alarm_fallback_mask.current, SIGQUIT) == 0);
	assert(sigismember(&fake_alarm_fallback_mask.current, SIGUSR2) == 1);

	/* When both syscalls fail, retain the original restore error and fallback error. */
	fake_alarm_fallback_mask.current = wait_mask;
	fake_alarm_fallback_mask.fail_call = 5;
	fake_alarm_fallback_mask.fail_errno = EPERM;
	fake_alarm_fallback_mask.fail_call_2 = 6;
	fake_alarm_fallback_mask.fail_errno_2 = EBUSY;
	errno = 0;
	assert(pid1_signal_alarm_fallback_wait_restore_mask(
		       1, &original_mask, &wait_mask,
		       fake_pid1_alarm_fallback_mask_update, &fallback_status) == EPERM);
	assert(errno == EPERM && fallback_status == EBUSY);
	assert(fake_alarm_fallback_mask.calls == 6);
	assert(fake_alarm_fallback_mask.how[4] == SIG_SETMASK);
	assert(fake_alarm_fallback_mask.how[5] == SIG_UNBLOCK);
	assert(sigismember(&fake_alarm_fallback_mask.current, SIGUSR1) == 1);
	assert(sigismember(&fake_alarm_fallback_mask.current, SIGALRM) == 1);
	assert(sigismember(&fake_alarm_fallback_mask.current, SIGCHLD) == 1);
}

static void
test_pid1_alarm_fallback_deadline_advances_in_bounded_slices(void)
{
	pid1_signal_alarm_fallback_state_t state = { { 5, 250000000L } };
	struct timespec request, interrupted_remainder;

	assert(PID1_SIGNAL_ALARM_FALLBACK_POLL_SECONDS == 1U);
	assert(pid1_signal_alarm_fallback_wait_slice(&state, &request) == 0);
	assert(request.tv_sec == 1 && request.tv_nsec == 0L);

	/* 750ms elapsed from the one-second slice; 4.5s remain overall. */
	interrupted_remainder.tv_sec = 0;
	interrupted_remainder.tv_nsec = 250000000L;
	assert(pid1_signal_alarm_fallback_advance(
		       &state, &request, &interrupted_remainder) == 0);
	assert(state.remaining.tv_sec == 4);
	assert(state.remaining.tv_nsec == 500000000L);

	/* A completed one-second slice advances the same absolute deadline. */
	interrupted_remainder.tv_sec = 0;
	interrupted_remainder.tv_nsec = 0L;
	assert(pid1_signal_alarm_fallback_advance(
		       &state, &request, &interrupted_remainder) == 0);
	assert(state.remaining.tv_sec == 3);
	assert(state.remaining.tv_nsec == 500000000L);

	/* The final sub-second slice is not rounded up. */
	state.remaining.tv_sec = 0;
	state.remaining.tv_nsec = 750000000L;
	assert(pid1_signal_alarm_fallback_wait_slice(&state, &request) == 0);
	assert(request.tv_sec == 0 && request.tv_nsec == 750000000L);
	interrupted_remainder.tv_sec = 0;
	interrupted_remainder.tv_nsec = 250000000L;
	assert(pid1_signal_alarm_fallback_advance(
		       &state, &request, &interrupted_remainder) == 0);
	assert(state.remaining.tv_sec == 0);
	assert(state.remaining.tv_nsec == 250000000L);
	interrupted_remainder.tv_nsec = 800000000L;
	errno = 0;
	assert(pid1_signal_alarm_fallback_advance(
		       &state, &request, &interrupted_remainder) == EINVAL);
	assert(errno == EINVAL);
	assert(state.remaining.tv_nsec == 250000000L);
}



struct fake_pid1_sync_wait_sleep {
	unsigned int calls;
};

static unsigned int
fake_pid1_sync_wait_interrupted_sleep(unsigned int seconds, void *opaque)
{
	struct fake_pid1_sync_wait_sleep *fake =
		(struct fake_pid1_sync_wait_sleep *)opaque;

	assert(seconds > 0);
	fake->calls++;
	/* Model each sleep(2) being interrupted before it makes progress. */
	return seconds;
}

static void
test_pid1_synchronous_child_wait_backoff_is_bounded(void)
{
	struct fake_pid1_sync_wait_sleep fake;
	int status;

	fake.calls = 0;
	errno = 0;
	status = service_wait_seconds_with(
		1U, fake_pid1_sync_wait_interrupted_sleep, &fake);
	assert(status == -1);
	assert(errno == EINTR);
	assert(fake.calls == SERVICE_WAIT_MAX_INTERRUPTS + 1U);
}

static void
test_usr1_unblock_failure_is_a_router_startup_error(void)
{
	assert(pid1_signal_usr1_unblock_status(0, 0, 0) == 0);
	assert(pid1_signal_usr1_unblock_status(0, 0, EIO) == EIO);
	assert(pid1_signal_usr1_unblock_status(EACCES, 0, EIO) == EACCES);
	assert(pid1_signal_usr1_unblock_status(0, EBUSY, EIO) == EBUSY);
	assert(pid1_signal_usr1_unblock_status(EACCES, EBUSY, EIO) == EACCES);

	/* The startup gate consumes this status before calling init_router(). */
	assert(pid1_signal_status_merge(0,
		pid1_signal_usr1_unblock_status(0, 0, EIO)) == EIO);
}


int
main(void)
{
	assert(pid1_signal_usr1_unblock_allowed(0, 0) == 1);
	assert(pid1_signal_usr1_unblock_allowed(EIO, 0) == 0);
	assert(pid1_signal_usr1_unblock_allowed(0, EACCES) == 0);
	assert(pid1_signal_usr1_unblock_allowed(EIO, EACCES) == 0);
	test_usr1_unblock_failure_is_a_router_startup_error();
	test_pid1_mask_recovery_retries_before_normal_wait();
	test_sigchld_failure_requires_persistent_reap_polling();
	test_reap_polling_preserves_interactive_console_restart_path();
	test_failed_recovery_shell_start_yields_to_child_reaper();
	test_wait_mask_failure_keeps_interactive_console_recovery_available();
	test_console_shell_async_mode_uses_handler_or_polling();
	test_console_shell_sigchld_mask_is_required_only_with_handler();
	test_console_shell_fork_failure_errno_survives_perror();
	test_sighup_uses_ignore_disposition();
	test_optional_event_signal_failure_classification();
	test_sigusr2_requires_handler_or_successful_block();
	test_pid1_emergency_shutdown_blocks_then_terminates_then_waits();
	test_pid1_alarm_schedule_uses_precise_deadlines();
	test_pid1_alarm_scheduler_failure_preserves_interrupted_remainder();
	test_pid1_alarm_scheduler_fallback_is_armed_for_notification_retries();
	test_pid1_alarm_fallback_expiry_after_interruption();
	test_pid1_alarm_fallback_unblocks_and_reblocks_work_signals();
	test_pid1_alarm_fallback_deadline_advances_in_bounded_slices();
	test_pid1_signal_shutdown_quiescence();
	assert(test_pid1_signal_set_initialization_reports_failures() == 0);
	assert(test_pid1_signal_installation_reports_failures() == 0);
	assert(test_pid1_broken_pipe_disposition_is_scoped() == 0);
	assert(test_pid1_signal_mask_update_reports_failures() == 0);
	assert(test_pid1_child_mask_restore_falls_back_and_reports_persistent_failure() == 0);
	test_pid1_signal_reaper_preserves_errno();
	test_pid1_signal_reaper_retries_unexpected_wait_errors();
	test_pid1_signal_reaper_bounds_and_resumes();
	test_pid1_signal_reaper_bounds_child_storm_and_resumes();
	test_pid1_synchronous_child_wait_backoff_is_bounded();
	pid1_signal_state_t state = { 0, 0, 0, 0, 0, 0, 0 };

	pid1_signal_record_event(&state, SIGUSR1);
	assert(state.usr1_pending == 1);
	assert(state.alarm_pending == 0);

	pid1_signal_record_event(&state, SIGALRM);
	assert(state.usr1_pending == 1);
	assert(state.alarm_pending == 1);

	pid1_signal_record_shutdown(&state, SIGTERM);
	assert(state.shutdown_pending == 1);
	assert(state.shutdown_signal == SIGTERM);
	assert(state.usr1_pending == 0);
	assert(state.alarm_pending == 0);

	/* Repeated shutdown requests preserve the first selected action. */
	pid1_signal_record_shutdown(&state, SIGQUIT);
	assert(state.shutdown_signal == SIGTERM);

	/* Events arriving after shutdown cannot restart deferred work. */
	pid1_signal_record_event(&state, SIGUSR1);
	pid1_signal_record_event(&state, SIGALRM);
	assert(state.usr1_pending == 0);
	assert(state.alarm_pending == 0);

	/* Reaping another daemon must not clear the tracked console shell. */
	pid1_signal_record_console_shell(&state, (sig_atomic_t)1234);
	assert(state.console_shell_pid == (sig_atomic_t)1234);
	assert(pid1_signal_record_child_reaped(&state, (sig_atomic_t)5678) == 0);
	assert(state.console_shell_pid == (sig_atomic_t)1234);
	assert(pid1_signal_take_console_shell_reaped(&state) == 0);

	/* Reaping the exact child publishes one completion for main context. */
	assert(pid1_signal_record_child_reaped(&state, (sig_atomic_t)1234) == 1);
	assert(state.console_shell_pid == 0);
	assert(state.console_shell_reaped == 1);
	assert(pid1_signal_take_console_shell_reaped(&state) == 1);
	assert(state.console_shell_reaped == 0);
	assert(pid1_signal_take_console_shell_reaped(&state) == 0);

	/* A later recovery shell can be tracked without stale state. */
	pid1_signal_record_console_shell(&state, (sig_atomic_t)2345);
	assert(state.console_shell_pid == (sig_atomic_t)2345);
	assert(pid1_signal_record_child_reaped(&state, (sig_atomic_t)2345) == 1);
	assert(state.console_shell_pid == 0);
	assert(pid1_signal_take_console_shell_reaped(&state) == 1);

	return 0;
}
