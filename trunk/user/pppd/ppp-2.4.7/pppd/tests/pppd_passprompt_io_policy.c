#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>

#include "pppd_passprompt_io_policy.h"

typedef struct fake_read_context {
    unsigned int interruptions_before_result;
    unsigned int calls;
    ssize_t result;
    int error_number;
    const char *payload;
} fake_read_context_t;

static ssize_t
fake_read(int fd, void *buffer, size_t length, void *context)
{
    fake_read_context_t *fake = (fake_read_context_t *)context;
    (void)fd;
    ++fake->calls;

    if (fake->calls <= fake->interruptions_before_result) {
        errno = EINTR;
        return -1;
    }
    if (fake->result < 0) {
        errno = fake->error_number;
        return -1;
    }
    if (fake->result > 0) {
        assert((size_t)fake->result <= length);
        memcpy(buffer, fake->payload, (size_t)fake->result);
    }
    return fake->result;
}

static void
test_read_retries_through_budget_then_returns_data(void)
{
    fake_read_context_t fake;
    char buffer[8] = {0};

    memset(&fake, 0, sizeof(fake));
    fake.interruptions_before_result = PPPD_PASSPROMPT_IO_MAX_EINTR_RETRIES;
    fake.result = 4;
    fake.payload = "pass";

    assert(pppd_passprompt_read_with_retry(3, buffer, sizeof(buffer),
            fake_read, &fake) == 4);
    assert(fake.calls == PPPD_PASSPROMPT_IO_MAX_EINTR_RETRIES + 1U);
    assert(memcmp(buffer, "pass", 4) == 0);
}

static void
test_read_exhaustion_is_bounded_and_fails(void)
{
    fake_read_context_t fake;
    char buffer[8];

    memset(&fake, 0, sizeof(fake));
    fake.interruptions_before_result =
        PPPD_PASSPROMPT_IO_MAX_EINTR_RETRIES + 1U;
    fake.result = 4;
    fake.payload = "pass";
    errno = 0;

    assert(pppd_passprompt_read_with_retry(3, buffer, sizeof(buffer),
            fake_read, &fake) == -1);
    assert(errno == EINTR);
    assert(fake.calls == PPPD_PASSPROMPT_IO_MAX_EINTR_RETRIES + 1U);
}

static void
test_non_interrupt_error_is_not_retried(void)
{
    fake_read_context_t fake;
    char buffer[8];

    memset(&fake, 0, sizeof(fake));
    fake.result = -1;
    fake.error_number = EIO;

    assert(pppd_passprompt_read_with_retry(3, buffer, sizeof(buffer),
            fake_read, &fake) == -1);
    assert(errno == EIO);
    assert(fake.calls == 1U);
}

static void
test_eof_is_returned_without_retry(void)
{
    fake_read_context_t fake;

    memset(&fake, 0, sizeof(fake));
    fake.result = 0;

    assert(pppd_passprompt_read_with_retry(3, NULL, 0,
            fake_read, &fake) == 0);
    assert(fake.calls == 1U);
}

static void
test_missing_callback_is_rejected(void)
{
    errno = 0;
    assert(pppd_passprompt_read_with_retry(3, NULL, 0,
            NULL, NULL) == -1);
    assert(errno == EINVAL);
}

static void
test_missing_buffer_is_rejected_before_read(void)
{
    fake_read_context_t fake;

    memset(&fake, 0, sizeof(fake));
    errno = 0;
    assert(pppd_passprompt_read_with_retry(3, NULL, 1,
            fake_read, &fake) == -1);
    assert(errno == EINVAL);
    assert(fake.calls == 0U);
}

int
main(void)
{
    test_read_retries_through_budget_then_returns_data();
    test_read_exhaustion_is_bounded_and_fails();
    test_non_interrupt_error_is_not_retried();
    test_eof_is_returned_without_retry();
    test_missing_callback_is_rejected();
    test_missing_buffer_is_rejected_before_read();
    puts("PPPD passprompt bounded pipe-read EINTR policy: PASS");
    return 0;
}
