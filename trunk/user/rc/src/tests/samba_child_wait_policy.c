#define _GNU_SOURCE

#include <assert.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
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

int
main(void)
{
    test_wait_retries_below_limit();
    test_wait_exhaustion_kills_and_reaps_exact_child();
    test_non_eintr_wait_error_does_not_kill_an_unowned_process();
    puts("Samba child wait bounded EINTR and cleanup policy: PASS");
    return 0;
}
