/* GNU89 regression for exact-child, EINTR-safe module-loader waits. */
#include <assert.h>
#include <errno.h>
#include <signal.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>

#include "../ebtables_wait_policy.h"

struct wait_step {
    pid_t result;
    int error;
    int status;
};

static struct {
    pid_t expected_child;
    int expected_options;
    struct wait_step steps[4];
    size_t step_count;
    size_t step_index;
    unsigned int calls;
} fake;

static void
reset_fake(void)
{
    memset(&fake, 0, sizeof(fake));
    fake.expected_child = (pid_t)2468;
}

static pid_t
fake_waitpid(pid_t child, int *status, int options)
{
    struct wait_step *step;

    assert(child == fake.expected_child);
    assert(status != NULL);
    assert(options == fake.expected_options);
    assert(fake.step_index < fake.step_count);

    step = &fake.steps[fake.step_index++];
    ++fake.calls;
    if (step->result < 0)
        errno = step->error;
    else
        *status = step->status;
    return step->result;
}

static void
test_exact_child_success(void)
{
    int status = -1;

    reset_fake();
    fake.step_count = 1;
    fake.steps[0].result = (pid_t)2468;
    fake.steps[0].status = 0;

    assert(ebtables_wait_for_child((pid_t)2468, &status, fake_waitpid) == 0);
    assert(fake.calls == 1);
    assert(fake.step_index == 1);
    assert(status == 0);
}

static void
test_retries_eintr_until_exact_child_exits(void)
{
    int status = -1;

    reset_fake();
    fake.step_count = 3;
    fake.steps[0].result = (pid_t)-1;
    fake.steps[0].error = EINTR;
    fake.steps[1].result = (pid_t)-1;
    fake.steps[1].error = EINTR;
    fake.steps[2].result = (pid_t)2468;
    fake.steps[2].status = 0;

    assert(ebtables_wait_for_child((pid_t)2468, &status, fake_waitpid) == 0);
    assert(fake.calls == 3);
    assert(fake.step_index == 3);
}

static void
test_nonzero_exit_is_failure(void)
{
    int status = -1;

    reset_fake();
    fake.step_count = 1;
    fake.steps[0].result = (pid_t)2468;
    fake.steps[0].status = (1 << 8);
    errno = 0;

    assert(ebtables_wait_for_child((pid_t)2468, &status, fake_waitpid) == -1);
    assert(errno == EIO);
    assert(fake.calls == 1);
}

static void
test_signal_terminated_child_is_failure(void)
{
    int status = -1;

    reset_fake();
    fake.step_count = 1;
    fake.steps[0].result = (pid_t)2468;
    fake.steps[0].status = SIGTERM;
    errno = 0;

    assert(ebtables_wait_for_child((pid_t)2468, &status, fake_waitpid) == -1);
    assert(errno == EIO);
}

static void
test_wait_error_is_preserved(void)
{
    int status = -1;

    reset_fake();
    fake.step_count = 1;
    fake.steps[0].result = (pid_t)-1;
    fake.steps[0].error = EACCES;
    errno = 0;

    assert(ebtables_wait_for_child((pid_t)2468, &status, fake_waitpid) == -1);
    assert(errno == EACCES);
    assert(fake.calls == 1);
}

static void
test_unexpected_pid_is_rejected(void)
{
    int status = 0;

    reset_fake();
    fake.step_count = 1;
    fake.steps[0].result = (pid_t)9876;
    fake.steps[0].status = 0;
    errno = 0;

    assert(ebtables_wait_for_child((pid_t)2468, &status, fake_waitpid) == -1);
    assert(errno == ECHILD);
}

static void
test_invalid_inputs_fail_closed(void)
{
    int status = 0;

    reset_fake();
    errno = 0;
    assert(ebtables_wait_for_child((pid_t)0, &status, fake_waitpid) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(ebtables_wait_for_child((pid_t)2468, NULL, fake_waitpid) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(ebtables_wait_for_child((pid_t)2468, &status, NULL) == -1);
    assert(errno == EINVAL);
    assert(fake.calls == 0);
}

int
main(void)
{
    test_exact_child_success();
    test_retries_eintr_until_exact_child_exits();
    test_nonzero_exit_is_failure();
    test_signal_terminated_child_is_failure();
    test_wait_error_is_preserved();
    test_unexpected_pid_is_rejected();
    test_invalid_inputs_fail_closed();
    puts("ebtables exact-child modprobe wait regression: PASS");
    return 0;
}
