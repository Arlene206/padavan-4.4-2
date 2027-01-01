#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>

#include "pppd_wait_retry_policy.h"

typedef struct fake_wait_context {
    unsigned int interruptions_before_result;
    unsigned int calls;
    pid_t expected_child;
    int expected_options;
    pid_t result;
    int error_number;
    int result_status;
} fake_wait_context_t;

static pid_t
fake_waitpid(pid_t child, int *status, int options, void *context)
{
    fake_wait_context_t *fake = (fake_wait_context_t *)context;

    assert(child == fake->expected_child);
    assert(options == fake->expected_options);
    fake->calls++;
    if (fake->calls <= fake->interruptions_before_result) {
        errno = EINTR;
        return -1;
    }
    if (fake->result < 0) {
        errno = fake->error_number;
        return -1;
    }
    if (status)
        *status = fake->result_status;
    return fake->result;
}

static void
test_retries_through_the_configured_budget(void)
{
    fake_wait_context_t fake;
    int status = 0;
    pid_t waited;

    memset(&fake, 0, sizeof(fake));
    fake.expected_child = -1;
    fake.expected_options = WNOHANG;
    fake.interruptions_before_result = PPPD_WAIT_MAX_EINTR_RETRIES;
    fake.result = 42;
    fake.result_status = 0x4321;

    waited = pppd_waitpid_with_retry(-1, &status, WNOHANG,
                                     fake_waitpid, &fake);
    assert(waited == 42);
    assert(fake.calls == PPPD_WAIT_MAX_EINTR_RETRIES + 1U);
    assert(status == 0x4321);
}

static void
test_exhaustion_returns_eintr_without_spinning_forever(void)
{
    fake_wait_context_t fake;
    int status = 0;
    pid_t waited;

    memset(&fake, 0, sizeof(fake));
    fake.expected_child = -1;
    fake.expected_options = WNOHANG;
    fake.interruptions_before_result = PPPD_WAIT_MAX_EINTR_RETRIES + 1U;
    fake.result = 42;

    errno = 0;
    waited = pppd_waitpid_with_retry(-1, &status, WNOHANG,
                                     fake_waitpid, &fake);
    assert(waited == -1);
    assert(errno == EINTR);
    assert(fake.calls == PPPD_WAIT_MAX_EINTR_RETRIES + 1U);
}

static void
test_non_interrupt_error_is_not_retried(void)
{
    fake_wait_context_t fake;
    int status = 0;

    memset(&fake, 0, sizeof(fake));
    fake.expected_child = -1;
    fake.expected_options = WNOHANG;
    fake.result = -1;
    fake.error_number = ECHILD;

    errno = 0;
    assert(pppd_waitpid_with_retry(-1, &status, WNOHANG,
                                  fake_waitpid, &fake) == -1);
    assert(errno == ECHILD);
    assert(fake.calls == 1U);
}

static void
test_no_ready_child_is_returned_without_retry(void)
{
    fake_wait_context_t fake;

    memset(&fake, 0, sizeof(fake));
    fake.expected_child = -1;
    fake.expected_options = WNOHANG;
    fake.result = 0;

    assert(pppd_waitpid_with_retry(-1, NULL, WNOHANG,
                                  fake_waitpid, &fake) == 0);
    assert(fake.calls == 1U);
}

static void
test_exact_child_wait_forwards_pid_and_blocking_options(void)
{
    fake_wait_context_t fake;
    int status = 0;
    pid_t waited;

    memset(&fake, 0, sizeof(fake));
    fake.expected_child = 4321;
    fake.expected_options = 0;
    fake.interruptions_before_result = 2;
    fake.result = 4321;
    fake.result_status = 0x1234;

    waited = pppd_waitpid_with_retry(4321, &status, 0,
                                     fake_waitpid, &fake);
    assert(waited == 4321);
    assert(fake.calls == 3U);
    assert(status == 0x1234);
}

static void
test_missing_callback_is_rejected(void)
{
    errno = 0;
    assert(pppd_waitpid_with_retry(-1, NULL, WNOHANG, NULL, NULL) == -1);
    assert(errno == EINVAL);
}

int
main(void)
{
    test_retries_through_the_configured_budget();
    test_exhaustion_returns_eintr_without_spinning_forever();
    test_non_interrupt_error_is_not_retried();
    test_no_ready_child_is_returned_without_retry();
    test_exact_child_wait_forwards_pid_and_blocking_options();
    test_missing_callback_is_rejected();
    puts("PPPD bounded waitpid retry policy: PASS");
    return 0;
}
