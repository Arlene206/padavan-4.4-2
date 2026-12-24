#define _GNU_SOURCE

#include <assert.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "samba_child_wait_policy.h"

typedef struct fake_wait_context {
    unsigned int interrupt_before_real_wait;
    unsigned int wait_calls;
    unsigned int kill_calls;
    unsigned int block_calls;
    unsigned int restore_calls;
} fake_wait_context_t;

static pid_t
fake_waitpid(pid_t child, int *status, int options, void *context)
{
    fake_wait_context_t *fake = (fake_wait_context_t *)context;

    fake->wait_calls++;
    if (fake->wait_calls <= fake->interrupt_before_real_wait) {
        errno = EINTR;
        return -1;
    }
    return waitpid(child, status, options);
}

static int
fake_kill(pid_t child, int signal_number, void *context)
{
    fake_wait_context_t *fake = (fake_wait_context_t *)context;

    fake->kill_calls++;
    return kill(child, signal_number);
}

static int
fake_sigprocmask(int how, const sigset_t *set, sigset_t *old_set,
                 void *context)
{
    fake_wait_context_t *fake = (fake_wait_context_t *)context;

    if (how == SIG_BLOCK)
        fake->block_calls++;
    else if (how == SIG_SETMASK)
        fake->restore_calls++;
    return sigprocmask(how, set, old_set);
}

static struct samba_child_wait_ops
fake_ops(void)
{
    struct samba_child_wait_ops ops;

    ops.waitpid_fn = fake_waitpid;
    ops.kill_fn = fake_kill;
    ops.sigprocmask_fn = fake_sigprocmask;
    return ops;
}

static void
test_wait_retries_below_limit(void)
{
    fake_wait_context_t fake = { RC_IO_MAX_EINTR_RETRIES - 1U, 0, 0, 0, 0 };
    struct samba_child_wait_ops ops = fake_ops();
    pid_t child;
    int status = 0;

    child = fork();
    assert(child >= 0);
    if (child == 0)
        _exit(23);

    assert(samba_child_wait_for_exit(child, &status, &ops, &fake) == 0);
    assert(fake.wait_calls == RC_IO_MAX_EINTR_RETRIES);
    assert(fake.kill_calls == 0);
    assert(fake.block_calls == 0);
    assert(fake.restore_calls == 0);
    assert(WIFEXITED(status));
    assert(WEXITSTATUS(status) == 23);
}

static void
test_wait_exhaustion_kills_and_reaps_exact_child(void)
{
    fake_wait_context_t fake = { RC_IO_MAX_EINTR_RETRIES + 1U, 0, 0, 0, 0 };
    struct samba_child_wait_ops ops = fake_ops();
    pid_t child;
    int status = 0;

    child = fork();
    assert(child >= 0);
    if (child == 0) {
        for (;;)
            pause();
    }

    errno = 0;
    assert(samba_child_wait_for_exit(child, &status, &ops, &fake) == -1);
    assert(errno == EINTR);
    assert(fake.wait_calls == RC_IO_MAX_EINTR_RETRIES + 3U);
    assert(fake.kill_calls == 1);
    assert(fake.block_calls == 1);
    assert(fake.restore_calls == 1);
    assert(WIFSIGNALED(status));
    assert(WTERMSIG(status) == SIGKILL);

    /* The child was reaped; a second wait must not find a zombie. */
    errno = 0;
    assert(waitpid(child, &status, WNOHANG) == -1);
    assert(errno == ECHILD);
}

static void
test_non_eintr_wait_error_does_not_kill_an_unowned_process(void)
{
    fake_wait_context_t fake = { 0, 0, 0, 0, 0 };
    struct samba_child_wait_ops ops = fake_ops();
    int status = 0;

    errno = 0;
    assert(samba_child_wait_for_exit((pid_t)99999999, &status,
                                    &ops, &fake) == -1);
    assert(errno == ECHILD);
    assert(fake.wait_calls == 1);
    assert(fake.kill_calls == 0);
    assert(fake.block_calls == 0);
    assert(fake.restore_calls == 0);
}

static volatile sig_atomic_t global_reaper_calls;
static volatile sig_atomic_t global_reaped_children;

static void
test_global_sigchld_reaper(int signal_number)
{
	int saved_errno = errno;
	pid_t child;

	(void)signal_number;
	++global_reaper_calls;
	for (;;) {
		child = waitpid(-1, NULL, WNOHANG);
		if (child > 0) {
			++global_reaped_children;
			continue;
		}
		if (child < 0 && errno == EINTR)
			continue;
		break;
	}
	errno = saved_errno;
}

static void
test_sleep_milliseconds(long milliseconds)
{
	struct timespec delay;

	delay.tv_sec = milliseconds / 1000L;
	delay.tv_nsec = (milliseconds % 1000L) * 1000000L;
	while (nanosleep(&delay, &delay) != 0 && errno == EINTR)
		;
}

/*
 * Reproduce PID 1's global waitpid(-1) SIGCHLD handler. When the parent
 * blocks SIGCHLD before fork, it must retain ownership of the exact child
 * until samba_child_wait_for_exit() collects it; the pending handler then
 * runs harmlessly after the child is already gone.
 */
static void
test_block_sigchld_before_fork_prevents_global_reaper_race(void)
{
	fake_wait_context_t fake = { 0, 0, 0, 0, 0 };
	struct samba_child_wait_ops ops = fake_ops();
	struct sigaction action, old_action;
	sigset_t child_mask, old_mask, current_mask;
	siginfo_t child_info;
	pid_t child;
	int status = 0, attempt;

	global_reaper_calls = 0;
	global_reaped_children = 0;
	memset(&action, 0, sizeof(action));
	action.sa_handler = test_global_sigchld_reaper;
	assert(sigemptyset(&action.sa_mask) == 0);
	assert(sigaction(SIGCHLD, &action, &old_action) == 0);
	assert(sigemptyset(&child_mask) == 0);
	assert(sigaddset(&child_mask, SIGCHLD) == 0);
	assert(sigprocmask(SIG_BLOCK, &child_mask, &old_mask) == 0);
	assert(sigismember(&old_mask, SIGCHLD) == 0);

	child = fork();
	assert(child >= 0);
	if (child == 0) {
		/* Match the production child path: restore the old mask before exec. */
		if (sigprocmask(SIG_SETMASK, &old_mask, NULL) != 0)
			_exit(126);
		_exit(29);
	}

	memset(&child_info, 0, sizeof(child_info));
	for (attempt = 0; attempt < 100; ++attempt) {
		assert(waitid(P_PID, (id_t)child, &child_info,
			      WEXITED | WNOHANG | WNOWAIT) == 0);
		if (child_info.si_pid == child)
			break;
		test_sleep_milliseconds(10L);
	}
	assert(child_info.si_pid == child);
	assert(sigprocmask(SIG_SETMASK, NULL, &current_mask) == 0);
	assert(sigismember(&current_mask, SIGCHLD) == 1);
	assert(global_reaped_children == 0);

	assert(samba_child_wait_for_exit(child, &status, &ops, &fake) == 0);
	assert(WIFEXITED(status) && WEXITSTATUS(status) == 29);
	assert(fake.wait_calls == 1);
	assert(fake.kill_calls == 0);

	/* Deliver the pending signal only after the exact PID is safely reaped. */
	assert(sigprocmask(SIG_SETMASK, &old_mask, NULL) == 0);
	assert(global_reaper_calls == 1);
	assert(global_reaped_children == 0);
	assert(sigaction(SIGCHLD, &old_action, NULL) == 0);
}


int
main(void)
{
    test_wait_retries_below_limit();
    test_wait_exhaustion_kills_and_reaps_exact_child();
    test_non_eintr_wait_error_does_not_kill_an_unowned_process();
    test_block_sigchld_before_fork_prevents_global_reaper_race();
    puts("Samba child wait bounded EINTR and cleanup policy: PASS");
    return 0;
}
