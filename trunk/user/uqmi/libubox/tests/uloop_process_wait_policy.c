#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>

#include "uloop_process_wait_policy.h"

typedef struct fake_wait_context {
    unsigned int interruptions_before_result;
    unsigned int calls;
    pid_t result;
    int error_number;
    int status_value;
} fake_wait_context_t;

static pid_t
fake_waitpid(pid_t child, int *status, int options, void *context)
{
    fake_wait_context_t *fake = (fake_wait_context_t *)context;
    (void)child;
    (void)options;
    ++fake->calls;
    if (fake->calls <= fake->interruptions_before_result) {
        errno = EINTR;
        return -1;
    }
    if (fake->result < 0) {
        errno = fake->error_number;
        return -1;
    }
    if (status)
        *status = fake->status_value;
    return fake->result;
}

static void
test_retries_through_budget_then_returns_child(void)
{
    fake_wait_context_t fake;
    int status = 0, exhausted = -1;
    memset(&fake, 0, sizeof(fake));
    fake.interruptions_before_result = ULOOP_PROCESS_WAIT_MAX_EINTR_RETRIES;
    fake.result = 41;
    fake.status_value = 0x4321;
    assert(uloop_process_waitpid_with_retry(-1, &status, WNOHANG,
            fake_waitpid, &fake, &exhausted) == 41);
    assert(fake.calls == ULOOP_PROCESS_WAIT_MAX_EINTR_RETRIES + 1U);
    assert(status == 0x4321 && exhausted == 0);
}

static void
test_exhaustion_is_reported_after_bounded_calls(void)
{
    fake_wait_context_t fake;
    int status = 0, exhausted = 0;
    memset(&fake, 0, sizeof(fake));
    fake.interruptions_before_result = ULOOP_PROCESS_WAIT_MAX_EINTR_RETRIES + 1U;
    fake.result = 41;
    errno = 0;
    assert(uloop_process_waitpid_with_retry(-1, &status, WNOHANG,
            fake_waitpid, &fake, &exhausted) == -1);
    assert(errno == EINTR && exhausted == 1);
    assert(fake.calls == ULOOP_PROCESS_WAIT_MAX_EINTR_RETRIES + 1U);
}

static void
test_non_eintr_error_is_not_retried(void)
{
    fake_wait_context_t fake;
    int exhausted = 0;
    memset(&fake, 0, sizeof(fake));
    fake.result = -1;
    fake.error_number = ECHILD;
    assert(uloop_process_waitpid_with_retry(-1, NULL, WNOHANG,
            fake_waitpid, &fake, &exhausted) == -1);
    assert(errno == ECHILD && exhausted == 0 && fake.calls == 1U);
}

static void
test_no_ready_child_is_preserved(void)
{
    fake_wait_context_t fake;
    int exhausted = 0;
    memset(&fake, 0, sizeof(fake));
    fake.result = 0;
    assert(uloop_process_waitpid_with_retry(-1, NULL, WNOHANG,
            fake_waitpid, &fake, &exhausted) == 0);
    assert(exhausted == 0 && fake.calls == 1U);
}

static void
test_missing_callback_is_rejected(void)
{
    int exhausted = 1;
    errno = 0;
    assert(uloop_process_waitpid_with_retry(-1, NULL, WNOHANG,
            NULL, NULL, &exhausted) == -1);
    assert(errno == EINVAL && exhausted == 0);
}

int
main(void)
{
    test_retries_through_budget_then_returns_child();
    test_exhaustion_is_reported_after_bounded_calls();
    test_non_eintr_error_is_not_retried();
    test_no_ready_child_is_preserved();
    test_missing_callback_is_rejected();
    puts("uloop bounded child wait policy: PASS");
    return 0;
}
