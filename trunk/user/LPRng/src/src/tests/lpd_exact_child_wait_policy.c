#include <assert.h>
#include <errno.h>
#include <stddef.h>
#include <sys/types.h>

#include "lpd_exact_child_wait_policy.h"

struct wait_step {
    pid_t result;
    int error_number;
    int status;
};

struct fake_wait_context {
    pid_t expected_child;
    struct wait_step *steps;
    size_t step_count;
    size_t calls;
};

static pid_t
fake_waitpid(pid_t child, void *status_buffer, int options, void *opaque)
{
    struct fake_wait_context *context =
        (struct fake_wait_context *)opaque;
    int *status = (int *)status_buffer;
    struct wait_step step;

    assert(context != NULL);
    assert(child == context->expected_child);
    assert(status != NULL);
    assert(options == 0);
    assert(context->calls < context->step_count);
    step = context->steps[context->calls++];
    errno = step.error_number;
    if (step.result == child)
        *status = step.status;
    return step.result;
}

static void
test_exact_child_retries_eintr_and_preserves_status(void)
{
    struct wait_step steps[] = {
        { (pid_t)-1, EINTR, 0 },
        { (pid_t)-1, EINTR, 0 },
        { (pid_t)4321, EBUSY, 0x51 }
    };
    struct fake_wait_context context = {
        (pid_t)4321, steps, sizeof(steps) / sizeof(steps[0]), 0
    };
    int status = 0;

    assert(lpd_wait_exact_child_with_retry(context.expected_child, &status,
                                           fake_waitpid, &context) ==
           context.expected_child);
    assert(context.calls == 3);
    assert(status == 0x51);
}

static void
test_exact_retry_budget_allows_eight_interruptions(void)
{
    struct wait_step steps[LPD_EXACT_CHILD_WAIT_MAX_EINTR_RETRIES + 1U];
    struct fake_wait_context context;
    unsigned int i;
    int status = 0;

    for (i = 0; i < LPD_EXACT_CHILD_WAIT_MAX_EINTR_RETRIES; ++i) {
        steps[i].result = (pid_t)-1;
        steps[i].error_number = EINTR;
        steps[i].status = 0;
    }
    steps[LPD_EXACT_CHILD_WAIT_MAX_EINTR_RETRIES].result = (pid_t)4321;
    steps[LPD_EXACT_CHILD_WAIT_MAX_EINTR_RETRIES].error_number = 0;
    steps[LPD_EXACT_CHILD_WAIT_MAX_EINTR_RETRIES].status = 0x42;
    context.expected_child = (pid_t)4321;
    context.steps = steps;
    context.step_count = sizeof(steps) / sizeof(steps[0]);
    context.calls = 0;

    assert(lpd_wait_exact_child_with_retry(context.expected_child, &status,
                                           fake_waitpid, &context) ==
           context.expected_child);
    assert(context.calls == LPD_EXACT_CHILD_WAIT_MAX_EINTR_RETRIES + 1U);
    assert(status == 0x42);
}

static void
test_exact_retry_exhaustion_returns_eintr(void)
{
    struct wait_step steps[LPD_EXACT_CHILD_WAIT_MAX_EINTR_RETRIES + 1U];
    struct fake_wait_context context;
    unsigned int i;
    int status = 0;

    for (i = 0; i < LPD_EXACT_CHILD_WAIT_MAX_EINTR_RETRIES + 1U; ++i) {
        steps[i].result = (pid_t)-1;
        steps[i].error_number = EINTR;
        steps[i].status = 0;
    }
    context.expected_child = (pid_t)4321;
    context.steps = steps;
    context.step_count = sizeof(steps) / sizeof(steps[0]);
    context.calls = 0;

    errno = EBUSY;
    assert(lpd_wait_exact_child_with_retry(context.expected_child, &status,
                                           fake_waitpid, &context) ==
           (pid_t)-1);
    assert(context.calls == LPD_EXACT_CHILD_WAIT_MAX_EINTR_RETRIES + 1U);
    assert(errno == EINTR);
}

static void
test_exact_wait_fails_fast_for_non_eintr_errors(void)
{
    struct wait_step steps[] = { { (pid_t)-1, ECHILD, 0 } };
    struct fake_wait_context context = {
        (pid_t)4321, steps, sizeof(steps) / sizeof(steps[0]), 0
    };
    int status = 0;

    assert(lpd_wait_exact_child_with_retry(context.expected_child, &status,
                                           fake_waitpid, &context) ==
           (pid_t)-1);
    assert(context.calls == 1);
    assert(errno == ECHILD);
}

static void
test_exact_wait_rejects_invalid_inputs_and_unexpected_results(void)
{
    struct wait_step steps[] = { { (pid_t)0, 0, 0 } };
    struct fake_wait_context context = {
        (pid_t)4321, steps, sizeof(steps) / sizeof(steps[0]), 0
    };
    int status = 0;

    assert(lpd_wait_exact_child_with_retry(0, &status, fake_waitpid,
                                           &context) == (pid_t)-1);
    assert(errno == EINVAL);
    assert(lpd_wait_exact_child_with_retry(context.expected_child, NULL,
                                           fake_waitpid, &context) ==
           (pid_t)-1);
    assert(errno == EINVAL);
    assert(lpd_wait_exact_child_with_retry(context.expected_child, &status,
                                           NULL, &context) == (pid_t)-1);
    assert(errno == EINVAL);
    assert(lpd_wait_exact_child_with_retry(context.expected_child, &status,
                                           fake_waitpid, &context) ==
           (pid_t)-1);
    assert(context.calls == 1);
    assert(errno == ECHILD);
}

int
main(void)
{
    test_exact_child_retries_eintr_and_preserves_status();
    test_exact_retry_budget_allows_eight_interruptions();
    test_exact_retry_exhaustion_returns_eintr();
    test_exact_wait_fails_fast_for_non_eintr_errors();
    test_exact_wait_rejects_invalid_inputs_and_unexpected_results();
    return 0;
}
