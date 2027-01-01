#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "pppd_pidfile_io_retry_policy.h"

typedef struct fake_io {
    unsigned int interruptions_before_result;
    unsigned int calls;
    ssize_t result;
    int error_number;
    unsigned char fill;
    char captured[8];
} fake_io_t;

static ssize_t
fake_read(int fd, void *buffer, size_t count, void *context)
{
    fake_io_t *fake = (fake_io_t *)context;

    assert(fd == 17);
    assert(buffer != NULL || count == 0U);
    ++fake->calls;
    if (fake->calls <= fake->interruptions_before_result) {
        errno = EINTR;
        return -1;
    }
    if (fake->result < 0) {
        errno = fake->error_number;
        return -1;
    }
    assert((size_t)fake->result <= count);
    if (fake->result > 0)
        memset(buffer, fake->fill, (size_t)fake->result);
    return fake->result;
}

static ssize_t
fake_write(int fd, const void *buffer, size_t count, void *context)
{
    fake_io_t *fake = (fake_io_t *)context;

    assert(fd == 17);
    assert(buffer != NULL || count == 0U);
    ++fake->calls;
    if (fake->calls <= fake->interruptions_before_result) {
        errno = EINTR;
        return -1;
    }
    if (fake->result < 0) {
        errno = fake->error_number;
        return -1;
    }
    assert((size_t)fake->result <= count);
    if (fake->result > 0) {
        assert((size_t)fake->result <= sizeof(fake->captured));
        memcpy(fake->captured, buffer, (size_t)fake->result);
    }
    return fake->result;
}

static void
reset_fake(fake_io_t *fake, unsigned int interruptions,
           ssize_t result, int error_number)
{
    memset(fake, 0, sizeof(*fake));
    fake->interruptions_before_result = interruptions;
    fake->result = result;
    fake->error_number = error_number;
    fake->fill = 0x5a;
}

static void
test_read_retries_through_budget_and_preserves_partial_result(void)
{
    fake_io_t fake;
    unsigned char buffer[4] = { 0, 0, 0, 0 };

    reset_fake(&fake, PPPD_PIDFILE_IO_MAX_EINTR_RETRIES, 3, 0);
    assert(pppd_pidfile_read_with_retry(17, buffer, sizeof(buffer),
                                        fake_read, &fake) == 3);
    assert(fake.calls == PPPD_PIDFILE_IO_MAX_EINTR_RETRIES + 1U);
    assert(buffer[0] == 0x5a && buffer[1] == 0x5a && buffer[2] == 0x5a);
    assert(buffer[3] == 0);
}

static void
test_read_stops_after_eintr_budget_is_exhausted(void)
{
    fake_io_t fake;
    unsigned char buffer[4];

    reset_fake(&fake, PPPD_PIDFILE_IO_MAX_EINTR_RETRIES + 1U, 1, 0);
    errno = 0;
    assert(pppd_pidfile_read_with_retry(17, buffer, sizeof(buffer),
                                        fake_read, &fake) == -1);
    assert(errno == EINTR);
    assert(fake.calls == PPPD_PIDFILE_IO_MAX_EINTR_RETRIES + 1U);
}

static void
test_read_preserves_hard_errors_and_eof(void)
{
    fake_io_t fake;
    unsigned char buffer[4];

    reset_fake(&fake, 0U, -1, EIO);
    errno = 0;
    assert(pppd_pidfile_read_with_retry(17, buffer, sizeof(buffer),
                                        fake_read, &fake) == -1);
    assert(errno == EIO && fake.calls == 1U);

    reset_fake(&fake, 0U, 0, 0);
    assert(pppd_pidfile_read_with_retry(17, buffer, sizeof(buffer),
                                        fake_read, &fake) == 0);
    assert(fake.calls == 1U);
}

static void
test_write_retries_through_budget_and_preserves_short_write(void)
{
    fake_io_t fake;
    const char payload[] = "data";

    reset_fake(&fake, PPPD_PIDFILE_IO_MAX_EINTR_RETRIES, 2, 0);
    assert(pppd_pidfile_write_with_retry(17, payload, sizeof(payload) - 1U,
                                         fake_write, &fake) == 2);
    assert(fake.calls == PPPD_PIDFILE_IO_MAX_EINTR_RETRIES + 1U);
    assert(memcmp(fake.captured, "da", 2U) == 0);
}

static void
test_write_stops_after_eintr_budget_is_exhausted(void)
{
    fake_io_t fake;
    const char payload[] = "data";

    reset_fake(&fake, PPPD_PIDFILE_IO_MAX_EINTR_RETRIES + 1U, 1, 0);
    errno = 0;
    assert(pppd_pidfile_write_with_retry(17, payload, sizeof(payload) - 1U,
                                         fake_write, &fake) == -1);
    assert(errno == EINTR);
    assert(fake.calls == PPPD_PIDFILE_IO_MAX_EINTR_RETRIES + 1U);
}

static void
test_write_zero_progress_is_returned_without_retry(void)
{
    fake_io_t fake;
    const char payload[] = "data";

    reset_fake(&fake, 0U, 0, 0);
    assert(pppd_pidfile_write_with_retry(17, payload, sizeof(payload) - 1U,
                                         fake_write, &fake) == 0);
    assert(fake.calls == 1U);
}

static void
test_write_preserves_hard_errors(void)
{
    fake_io_t fake;
    const char payload[] = "data";

    reset_fake(&fake, 0U, -1, ENOSPC);
    errno = 0;
    assert(pppd_pidfile_write_with_retry(17, payload, sizeof(payload) - 1U,
                                         fake_write, &fake) == -1);
    assert(errno == ENOSPC);
    assert(fake.calls == 1U);
}

static void
test_missing_callbacks_are_rejected(void)
{
    unsigned char buffer[1];
    const char payload[] = "x";

    errno = 0;
    assert(pppd_pidfile_read_with_retry(17, buffer, sizeof(buffer),
                                        NULL, NULL) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(pppd_pidfile_write_with_retry(17, payload, 1U, NULL, NULL) == -1);
    assert(errno == EINVAL);
}

int
main(void)
{
    test_read_retries_through_budget_and_preserves_partial_result();
    test_read_stops_after_eintr_budget_is_exhausted();
    test_read_preserves_hard_errors_and_eof();
    test_write_retries_through_budget_and_preserves_short_write();
    test_write_stops_after_eintr_budget_is_exhausted();
    test_write_zero_progress_is_returned_without_retry();
    test_write_preserves_hard_errors();
    test_missing_callbacks_are_rejected();
    puts("PPPD bounded PID-file I/O retry policy: PASS");
    return 0;
}
