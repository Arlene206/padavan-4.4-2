#include <assert.h>
#include <errno.h>
#include <stddef.h>
#include <sys/types.h>
#include <sys/wait.h>

#include "crond_child_wait_policy.h"

struct wait_step {
    pid_t result;
    int error_number;
};

struct fake_wait_context {
    pid_t expected_child;
    struct wait_step *steps;
    size_t step_count;
    size_t calls;
};

static pid_t
fake_waitpid(pid_t child, int options, void *opaque)
{
    struct fake_wait_context *context =
        (struct fake_wait_context *)opaque;
    struct wait_step step;

    assert(context != NULL);
    assert(child == context->expected_child);
    assert(options == WNOHANG);
    assert(context->calls < context->step_count);
    step = context->steps[context->calls++];
    errno = step.error_number;
    return step.result;
}

static void
test_running_child_is_not_reaped(void)
{
    struct wait_step steps[] = { { 0, 0 } };
    struct fake_wait_context context = {
        (pid_t)4321, steps, sizeof(steps) / sizeof(steps[0]), 0
    };

    assert(crond_poll_child(context.expected_child, fake_waitpid,
                            &context) == CROND_CHILD_WAIT_RUNNING);
    assert(context.calls == 1);
}

static void
test_exact_child_exit_is_reported(void)
{
    struct wait_step steps[] = { { (pid_t)4321, 0 } };
    struct fake_wait_context context = {
        (pid_t)4321, steps, sizeof(steps) / sizeof(steps[0]), 0
    };

    assert(crond_poll_child(context.expected_child, fake_waitpid,
                            &context) == CROND_CHILD_WAIT_FINISHED);
    assert(context.calls == 1);
}

static void
test_already_reaped_child_is_reported_finished(void)
{
    struct wait_step steps[] = { { (pid_t)-1, ECHILD } };
    struct fake_wait_context context = {
        (pid_t)4321, steps, sizeof(steps) / sizeof(steps[0]), 0
    };

    assert(crond_poll_child(context.expected_child, fake_waitpid,
                            &context) == CROND_CHILD_WAIT_FINISHED);
    assert(context.calls == 1);
}

static void
test_eintr_retries_exact_child_and_options(void)
{
    struct wait_step steps[] = {
        { (pid_t)-1, EINTR },
        { (pid_t)-1, EINTR },
        { (pid_t)4321, 0 }
    };
    struct fake_wait_context context = {
        (pid_t)4321, steps, sizeof(steps) / sizeof(steps[0]), 0
    };

    assert(crond_poll_child(context.expected_child, fake_waitpid,
                            &context) == CROND_CHILD_WAIT_FINISHED);
    assert(context.calls == 3);
}

static void
test_eintr_exhaustion_preserves_unknown_state(void)
{
    struct wait_step steps[CROND_WAIT_MAX_EINTR_RETRIES + 1U];
    struct fake_wait_context context;
    unsigned int i;

    for (i = 0; i < CROND_WAIT_MAX_EINTR_RETRIES + 1U; ++i) {
        steps[i].result = (pid_t)-1;
        steps[i].error_number = EINTR;
    }
    context.expected_child = (pid_t)4321;
    context.steps = steps;
    context.step_count = sizeof(steps) / sizeof(steps[0]);
    context.calls = 0;

    errno = EIO;
    assert(crond_poll_child(context.expected_child, fake_waitpid,
                            &context) == CROND_CHILD_WAIT_UNKNOWN);
    assert(context.calls == CROND_WAIT_MAX_EINTR_RETRIES + 1U);
    assert(errno == EINTR);
}

static void
test_non_eintr_errors_preserve_unknown_state(void)
{
    struct wait_step steps[] = { { (pid_t)-1, EIO } };
    struct fake_wait_context context = {
        (pid_t)4321, steps, sizeof(steps) / sizeof(steps[0]), 0
    };

    assert(crond_poll_child(context.expected_child, fake_waitpid,
                            &context) == CROND_CHILD_WAIT_UNKNOWN);
    assert(context.calls == 1);
    assert(errno == EIO);
}

static void
test_invalid_inputs_are_rejected(void)
{
    struct wait_step steps[] = { { 0, 0 } };
    struct fake_wait_context context = {
        (pid_t)4321, steps, sizeof(steps) / sizeof(steps[0]), 0
    };

    assert(crond_poll_child(0, fake_waitpid, &context) ==
           CROND_CHILD_WAIT_UNKNOWN);
    assert(errno == EINVAL);
    assert(crond_poll_child(context.expected_child, NULL, &context) ==
           CROND_CHILD_WAIT_UNKNOWN);
    assert(errno == EINVAL);
    assert(context.calls == 0);
}

static void
test_deleted_cronfile_reclamation_waits_for_last_child(void)
{
    assert(crond_cronfile_should_reclaim(0, 0) == 0);
    assert(crond_cronfile_should_reclaim(0, 1) == 0);
    assert(crond_cronfile_should_reclaim(1, 1) == 0);
    assert(crond_cronfile_should_reclaim(1, 0) == 1);
}

static void
test_retired_matching_job_blocks_duplicate_restart(void)
{
    assert(crond_retired_job_blocks_restart(1, (pid_t)4321, 1, 1, 1, 1));
    assert(!crond_retired_job_blocks_restart(0, (pid_t)4321, 1, 1, 1, 1));
    assert(!crond_retired_job_blocks_restart(1, (pid_t)0, 1, 1, 1, 1));
    assert(!crond_retired_job_blocks_restart(1, (pid_t)-1, 1, 1, 1, 1));
    assert(!crond_retired_job_blocks_restart(1, (pid_t)4321, 0, 1, 1, 1));
    assert(!crond_retired_job_blocks_restart(1, (pid_t)4321, 1, 0, 1, 1));
    assert(!crond_retired_job_blocks_restart(1, (pid_t)4321, 1, 1, 0, 1));
    assert(!crond_retired_job_blocks_restart(1, (pid_t)4321, 1, 1, 1, 0));
}

int
main(void)
{
    test_running_child_is_not_reaped();
    test_exact_child_exit_is_reported();
    test_already_reaped_child_is_reported_finished();
    test_eintr_retries_exact_child_and_options();
    test_eintr_exhaustion_preserves_unknown_state();
    test_non_eintr_errors_preserve_unknown_state();
    test_invalid_inputs_are_rejected();
    test_deleted_cronfile_reclamation_waits_for_last_child();
    test_retired_matching_job_blocks_duplicate_restart();
    return 0;
}
