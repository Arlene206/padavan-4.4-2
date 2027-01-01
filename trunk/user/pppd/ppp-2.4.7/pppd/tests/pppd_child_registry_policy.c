#include <assert.h>
#include <errno.h>
#include <signal.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>

#include "pppd_child_registry_policy.h"

typedef struct fake_registry_context {
    pid_t expected_child;
    unsigned int kill_interruptions_before_result;
    unsigned int kill_calls;
    int kill_result;
    int kill_error;
    unsigned int wait_interruptions_before_result;
    unsigned int wait_calls;
    pid_t wait_result;
    int wait_error;
    int observed_signal;
} fake_registry_context_t;

static int
fake_kill(pid_t child, int signal_number, void *context)
{
    fake_registry_context_t *fake = (fake_registry_context_t *)context;

    assert(child == fake->expected_child);
    fake->observed_signal = signal_number;
    ++fake->kill_calls;
    if (fake->kill_calls <= fake->kill_interruptions_before_result) {
        errno = EINTR;
        return -1;
    }
    if (fake->kill_result < 0) {
        errno = fake->kill_error;
        return -1;
    }
    return fake->kill_result;
}

static pid_t
fake_waitpid(pid_t child, int *status, int options, void *context)
{
    fake_registry_context_t *fake = (fake_registry_context_t *)context;

    assert(child == fake->expected_child);
    assert(options == 0);
    ++fake->wait_calls;
    if (fake->wait_calls <= fake->wait_interruptions_before_result) {
        errno = EINTR;
        return -1;
    }
    if (fake->wait_result < 0) {
        errno = fake->wait_error;
        return -1;
    }
    if (status)
        *status = 0;
    return fake->wait_result;
}

static void
init_fake(fake_registry_context_t *fake)
{
    memset(fake, 0, sizeof(*fake));
    fake->expected_child = 4242;
    fake->wait_result = fake->expected_child;
}

static void
test_kill_and_exact_wait_retry_eintr(void)
{
    fake_registry_context_t fake;

    init_fake(&fake);
    fake.kill_interruptions_before_result = 1;
    fake.wait_interruptions_before_result = 1;
    assert(pppd_child_registry_terminate_untracked(fake.expected_child,
               fake_kill, fake_waitpid, &fake) == 0);
    assert(fake.observed_signal == SIGKILL);
    assert(fake.kill_calls == 2U);
    assert(fake.wait_calls == 2U);
}

static void
test_esrch_and_echild_mean_child_is_already_gone(void)
{
    fake_registry_context_t fake;

    init_fake(&fake);
    fake.kill_result = -1;
    fake.kill_error = ESRCH;
    fake.wait_result = -1;
    fake.wait_error = ECHILD;
    assert(pppd_child_registry_terminate_untracked(fake.expected_child,
               fake_kill, fake_waitpid, &fake) == 0);
    assert(fake.kill_calls == 1U);
    assert(fake.wait_calls == 1U);
}

static void
test_kill_failure_does_not_wait_on_a_live_child(void)
{
    fake_registry_context_t fake;

    init_fake(&fake);
    fake.kill_result = -1;
    fake.kill_error = EPERM;
    errno = 0;
    assert(pppd_child_registry_terminate_untracked(fake.expected_child,
               fake_kill, fake_waitpid, &fake) == -1);
    assert(errno == EPERM);
    assert(fake.wait_calls == 0U);
}

static void
test_wait_error_is_preserved(void)
{
    fake_registry_context_t fake;

    init_fake(&fake);
    fake.wait_result = -1;
    fake.wait_error = EIO;
    errno = 0;
    assert(pppd_child_registry_terminate_untracked(fake.expected_child,
               fake_kill, fake_waitpid, &fake) == -1);
    assert(errno == EIO);
    assert(fake.kill_calls == 1U);
    assert(fake.wait_calls == 1U);
}

static void
test_wait_eintr_budget_is_bounded(void)
{
    fake_registry_context_t fake;

    init_fake(&fake);
    fake.wait_interruptions_before_result =
        PPPD_WAIT_MAX_EINTR_RETRIES + 1U;
    errno = 0;
    assert(pppd_child_registry_terminate_untracked(fake.expected_child,
               fake_kill, fake_waitpid, &fake) == -1);
    assert(errno == EINTR);
    assert(fake.wait_calls == PPPD_WAIT_MAX_EINTR_RETRIES + 1U);
}

static void
test_kill_eintr_budget_is_bounded(void)
{
    fake_registry_context_t fake;

    init_fake(&fake);
    fake.kill_interruptions_before_result =
        PPPD_WAIT_MAX_EINTR_RETRIES + 1U;
    errno = 0;
    assert(pppd_child_registry_terminate_untracked(fake.expected_child,
               fake_kill, fake_waitpid, &fake) == -1);
    assert(errno == EINTR);
    assert(fake.kill_calls == PPPD_WAIT_MAX_EINTR_RETRIES + 1U);
    assert(fake.wait_calls == 0U);
}

static void
test_unexpected_wait_pid_is_rejected(void)
{
    fake_registry_context_t fake;

    init_fake(&fake);
    fake.wait_result = fake.expected_child + 1;
    errno = 0;
    assert(pppd_child_registry_terminate_untracked(fake.expected_child,
               fake_kill, fake_waitpid, &fake) == -1);
    assert(errno == ECHILD);
}

static void
test_invalid_arguments_are_rejected(void)
{
    fake_registry_context_t fake;

    init_fake(&fake);
    errno = 0;
    assert(pppd_child_registry_terminate_untracked(0, fake_kill,
               fake_waitpid, &fake) == -1);
    assert(errno == EINVAL);
    assert(fake.kill_calls == 0U);
    assert(fake.wait_calls == 0U);
    errno = 0;
    assert(pppd_child_registry_terminate_untracked(fake.expected_child,
               NULL, fake_waitpid, &fake) == -1);
    assert(errno == EINVAL);
}

int
main(void)
{
    test_kill_and_exact_wait_retry_eintr();
    test_esrch_and_echild_mean_child_is_already_gone();
    test_kill_failure_does_not_wait_on_a_live_child();
    test_wait_error_is_preserved();
    test_wait_eintr_budget_is_bounded();
    test_kill_eintr_budget_is_bounded();
    test_unexpected_wait_pid_is_rejected();
    test_invalid_arguments_are_rejected();
    return 0;
}
