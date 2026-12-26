/* GNU89 regression for cleanup after SIGCHLD ownership registration fails. */
#include <assert.h>
#include <errno.h>
#include <signal.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>

#include "../rp_l2tp_child_registration_policy.h"

struct fake_context {
    pid_t expected_child;
    int expected_signal;
    int expected_options;
    int kill_result;
    int kill_error;
    pid_t wait_results[4];
    int wait_errors[4];
    size_t wait_count;
    size_t wait_index;
    unsigned int kill_calls;
    unsigned int wait_calls;
};

static struct fake_context fake;

static void
reset_fake(void)
{
    memset(&fake, 0, sizeof(fake));
    fake.expected_child = (pid_t)4321;
    fake.expected_signal = SIGKILL;
    fake.expected_options = 0;
}

static int
fake_kill(pid_t child, int signal_number)
{
    assert(child == fake.expected_child);
    assert(signal_number == fake.expected_signal);
    ++fake.kill_calls;
    if (fake.kill_result != 0)
        errno = fake.kill_error;
    return fake.kill_result;
}

static pid_t
fake_waitpid(pid_t child, int *status, int options)
{
    pid_t result;
    size_t index;

    assert(child == fake.expected_child);
    assert(options == fake.expected_options);
    assert(status != NULL);
    assert(fake.wait_index < fake.wait_count);
    index = fake.wait_index++;
    ++fake.wait_calls;
    result = fake.wait_results[index];
    if (result < 0)
        errno = fake.wait_errors[index];
    else
        *status = 0x2300;
    return result;
}

static void
test_unregistered_child_is_killed_and_reaped(void)
{
    reset_fake();
    fake.wait_count = 1;
    fake.wait_results[0] = (pid_t)4321;

    assert(rp_l2tp_abort_unregistered_child((pid_t)4321,
                                             fake_kill, fake_waitpid) == 0);
    assert(fake.kill_calls == 1);
    assert(fake.wait_calls == 1);
    assert(fake.wait_index == 1);
}

static void
test_already_exited_child_is_still_reaped(void)
{
    reset_fake();
    fake.kill_result = -1;
    fake.kill_error = ESRCH;
    fake.wait_count = 1;
    fake.wait_results[0] = (pid_t)4321;

    assert(rp_l2tp_abort_unregistered_child((pid_t)4321,
                                             fake_kill, fake_waitpid) == 0);
    assert(fake.kill_calls == 1);
    assert(fake.wait_calls == 1);
}

static void
test_repeated_eintr_does_not_abandon_child(void)
{
    reset_fake();
    fake.wait_count = 3;
    fake.wait_results[0] = (pid_t)-1;
    fake.wait_errors[0] = EINTR;
    fake.wait_results[1] = (pid_t)-1;
    fake.wait_errors[1] = EINTR;
    fake.wait_results[2] = (pid_t)4321;

    assert(rp_l2tp_abort_unregistered_child((pid_t)4321,
                                             fake_kill, fake_waitpid) == 0);
    assert(fake.kill_calls == 1);
    assert(fake.wait_calls == 3);
}

static void
test_already_reaped_child_is_accepted(void)
{
    reset_fake();
    fake.wait_count = 1;
    fake.wait_results[0] = (pid_t)-1;
    fake.wait_errors[0] = ECHILD;

    assert(rp_l2tp_abort_unregistered_child((pid_t)4321,
                                             fake_kill, fake_waitpid) == 0);
    assert(fake.kill_calls == 1);
    assert(fake.wait_calls == 1);
}

static void
test_kill_failure_does_not_enter_a_potentially_blocking_wait(void)
{
    reset_fake();
    fake.kill_result = -1;
    fake.kill_error = EPERM;
    errno = 0;

    assert(rp_l2tp_abort_unregistered_child((pid_t)4321,
                                             fake_kill, fake_waitpid) == -1);
    assert(errno == EPERM);
    assert(fake.kill_calls == 1);
    assert(fake.wait_calls == 0);
}

static void
test_invalid_child_and_callbacks_fail_closed(void)
{
    reset_fake();
    errno = 0;
    assert(rp_l2tp_abort_unregistered_child((pid_t)0,
                                             fake_kill, fake_waitpid) == -1);
    assert(errno == EINVAL);
    assert(fake.kill_calls == 0);

    errno = 0;
    assert(rp_l2tp_abort_unregistered_child((pid_t)4321,
                                             NULL, fake_waitpid) == -1);
    assert(errno == EINVAL);
    assert(fake.kill_calls == 0);

    errno = 0;
    assert(rp_l2tp_abort_unregistered_child((pid_t)4321,
                                             fake_kill, NULL) == -1);
    assert(errno == EINVAL);
    assert(fake.kill_calls == 0);
}

int
main(void)
{
    test_unregistered_child_is_killed_and_reaped();
    test_already_exited_child_is_still_reaped();
    test_repeated_eintr_does_not_abandon_child();
    test_already_reaped_child_is_accepted();
    test_kill_failure_does_not_enter_a_potentially_blocking_wait();
    test_invalid_child_and_callbacks_fail_closed();
    puts("rp-l2tp unregistered pppd child cleanup regression: PASS");
    return 0;
}
