/* GNU89 regression for interrupted UDPXY child-reaping waits. */
#include <assert.h>
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>

#include "udpxy_waitpid_retry_policy.h"
#include "udpxy_wait_children_policy.h"

struct fake_waitpid_context {
    pid_t results[8];
    int errors[8];
    int statuses[8];
    size_t count;
    size_t index;
    unsigned int calls;
    pid_t expected_child;
    int expected_options;
};

static pid_t
fake_waitpid(pid_t child, int *status, int options, void *opaque)
{
    struct fake_waitpid_context *context =
        (struct fake_waitpid_context *)opaque;
    size_t index;

    assert(context != NULL);
    assert(child == context->expected_child);
    assert(options == context->expected_options);
    assert(context->index < context->count);
    index = context->index++;
    ++context->calls;
    *status = context->statuses[index];
    if (context->results[index] < 0)
        errno = context->errors[index];
    return context->results[index];
}

static void
reset_context(struct fake_waitpid_context *context, int options)
{
    memset(context, 0, sizeof(*context));
    context->expected_child = (pid_t)-1;
    context->expected_options = options;
}

static void
test_eintr_is_retried_until_a_child_is_reaped(void)
{
    struct fake_waitpid_context context;
    int status = 0;
    pid_t result;

    reset_context(&context, 0);
    context.count = 3;
    context.results[0] = (pid_t)-1;
    context.errors[0] = EINTR;
    context.results[1] = (pid_t)-1;
    context.errors[1] = EINTR;
    context.results[2] = (pid_t)4321;
    context.statuses[2] = 0x2a00;

    result = udpxy_waitpid_with_retry((pid_t)-1, &status, 0,
                                      fake_waitpid, &context);
    assert(result == (pid_t)4321);
    assert(status == 0x2a00);
    assert(context.calls == 3);
    assert(context.index == 3);
}

static void
test_wnohang_no_child_result_is_returned_without_retry(void)
{
    struct fake_waitpid_context context;
    int status = 0;

    reset_context(&context, 1);
    context.count = 1;
    context.results[0] = 0;
    errno = EINTR;
    assert(udpxy_waitpid_with_retry((pid_t)-1, &status, 1,
                                    fake_waitpid, &context) == 0);
    assert(context.calls == 1);
}

static void
test_non_eintr_failure_is_returned_immediately(void)
{
    struct fake_waitpid_context context;
    int status = 0;

    reset_context(&context, 0);
    context.count = 1;
    context.results[0] = (pid_t)-1;
    context.errors[0] = ECHILD;
    errno = 0;
    assert(udpxy_waitpid_with_retry((pid_t)-1, &status, 0,
                                    fake_waitpid, &context) == (pid_t)-1);
    assert(errno == ECHILD);
    assert(context.calls == 1);
}

static void
test_invalid_arguments_fail_closed(void)
{
    struct fake_waitpid_context context;
    int status = 0;

    reset_context(&context, 0);
    errno = 0;
    assert(udpxy_waitpid_with_retry((pid_t)-1, &status, 0, NULL,
                                    &context) == (pid_t)-1);
    assert(errno == EINVAL);
    errno = 0;
    assert(udpxy_waitpid_with_retry((pid_t)-1, NULL, 0, fake_waitpid,
                                    &context) == (pid_t)-1);
    assert(errno == EINVAL);
    assert(context.calls == 0);
}

static void
test_nonblocking_poll_skips_only_without_a_pending_sigchld(void)
{
    assert(udpxy_wait_children_skip_poll(0, WNOHANG));
    assert(!udpxy_wait_children_skip_poll(0, 0));
    assert(!udpxy_wait_children_skip_poll(1, WNOHANG));
    assert(!udpxy_wait_children_skip_poll(1, 0));
}

int
main(void)
{
    test_eintr_is_retried_until_a_child_is_reaped();
    test_wnohang_no_child_result_is_returned_without_retry();
    test_non_eintr_failure_is_returned_immediately();
    test_invalid_arguments_fail_closed();
    test_nonblocking_poll_skips_only_without_a_pending_sigchld();
    puts("UDPXY waitpid EINTR retry regression: PASS");
    return 0;
}
