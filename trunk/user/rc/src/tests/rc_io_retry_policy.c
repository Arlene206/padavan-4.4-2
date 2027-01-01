#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include "rc_io_retry_policy.h"
#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL %s:%d: %s (errno=%d)\n", \
                __FILE__, __LINE__, #condition, errno); \
        return 1; \
    } \
} while (0)
static int
test_eintr_budget_is_bounded(void)
{
    unsigned int retries = 0, i;
    for (i = 0; i < RC_IO_MAX_EINTR_RETRIES; i++)
        CHECK(rc_io_retry_on_eintr(EINTR, &retries));
    CHECK(retries == RC_IO_MAX_EINTR_RETRIES);
    CHECK(!rc_io_retry_on_eintr(EINTR, &retries));
    CHECK(retries == RC_IO_MAX_EINTR_RETRIES);
    return 0;
}
static int
test_progress_and_non_eintr_reset_budget(void)
{
    unsigned int retries = 0, i;
    for (i = 0; i < RC_IO_MAX_EINTR_RETRIES; i++)
        CHECK(rc_io_retry_on_eintr(EINTR, &retries));
    rc_io_retry_progress(&retries);
    CHECK(retries == 0);
    CHECK(rc_io_retry_on_eintr(EINTR, &retries));
    CHECK(retries == 1);
    CHECK(!rc_io_retry_on_eintr(EIO, &retries));
    CHECK(retries == 0);
    CHECK(!rc_io_retry_on_eintr(EAGAIN, &retries));
    CHECK(retries == 0);
    return 0;
}
static int
test_null_counter_never_requests_retry(void)
{
    CHECK(!rc_io_retry_on_eintr(EINTR, NULL));
    rc_io_retry_progress(NULL);
    return 0;
}

struct fake_open_context {
    unsigned int failures_remaining;
    int failure_errno;
    int calls;
    int result_fd;
    int expected_flags;
};

static int
fake_open(const char *path, int flags, void *context)
{
    struct fake_open_context *fake = (struct fake_open_context *)context;

    CHECK(path != NULL && path[0] != '\0');
    CHECK(flags == fake->expected_flags);
    fake->calls++;
    if (fake->failures_remaining > 0) {
        fake->failures_remaining--;
        errno = fake->failure_errno;
        return -1;
    }
    return fake->result_fd;
}

static int
test_open_retries_transient_eintr(void)
{
    struct fake_open_context fake = { 3, EINTR, 0, 37, O_RDONLY };

    CHECK(rc_io_open_with_retry("/proc/sys/example", O_RDONLY,
                                fake_open, &fake) == 37);
    CHECK(fake.calls == 4);
    return 0;
}

static int
test_open_retries_eintr_without_dropping_security_flags(void)
{
    struct fake_open_context fake = {
        2, EINTR, 0, 41, O_RDONLY | O_NOFOLLOW
    };

    CHECK(rc_io_open_with_retry("/tmp/vpn-server-lease",
                                O_RDONLY | O_NOFOLLOW,
                                fake_open, &fake) == 41);
    CHECK(fake.calls == 3);
    return 0;
}

static int
test_open_eintr_retry_budget_is_bounded(void)
{
    struct fake_open_context fake = {
        RC_IO_MAX_EINTR_RETRIES + 2, EINTR, 0, 37, O_RDONLY
    };

    errno = 0;
    CHECK(rc_io_open_with_retry("/proc/sys/example", O_RDONLY,
                                fake_open, &fake) == -1);
    CHECK(fake.calls == RC_IO_MAX_EINTR_RETRIES + 1);
    CHECK(errno == EINTR);
    return 0;
}

static int
test_open_does_not_retry_non_eintr_errors(void)
{
    struct fake_open_context fake = { 5, EACCES, 0, 37, O_RDONLY };

    errno = 0;
    CHECK(rc_io_open_with_retry("/proc/sys/example", O_RDONLY,
                                fake_open, &fake) == -1);
    CHECK(fake.calls == 1);
    CHECK(errno == EACCES);
    return 0;
}

struct fake_open_mode_context {
    unsigned int failures_remaining;
    int failure_errno;
    int calls;
    int result_fd;
    int expected_flags;
    mode_t expected_mode;
};

static int
fake_open_with_mode(const char *path, int flags, mode_t mode, void *context)
{
    struct fake_open_mode_context *fake =
        (struct fake_open_mode_context *)context;

    CHECK(path != NULL && path[0] != '\0');
    CHECK(flags == fake->expected_flags);
    CHECK(mode == fake->expected_mode);
    fake->calls++;
    if (fake->failures_remaining > 0) {
        fake->failures_remaining--;
        errno = fake->failure_errno;
        return -1;
    }
    return fake->result_fd;
}

static int
test_open_with_mode_retries_eintr_and_preserves_create_flags(void)
{
    struct fake_open_mode_context fake = {
        2, EINTR, 0, 41, O_WRONLY | O_CREAT | O_NOFOLLOW, (mode_t)0600
    };

    CHECK(rc_io_open_with_mode_retry("/tmp/vpn-lease", fake.expected_flags,
                                     fake.expected_mode,
                                     fake_open_with_mode, &fake) == 41);
    CHECK(fake.calls == 3);
    return 0;
}

static int
test_open_with_mode_retry_budget_is_bounded(void)
{
    struct fake_open_mode_context fake = {
        RC_IO_MAX_EINTR_RETRIES + 2U, EINTR, 0, 41,
        O_RDWR | O_CREAT | O_NOFOLLOW, (mode_t)0600
    };

    errno = 0;
    CHECK(rc_io_open_with_mode_retry("/tmp/vpn-lease", fake.expected_flags,
                                     fake.expected_mode,
                                     fake_open_with_mode, &fake) == -1);
    CHECK(fake.calls == RC_IO_MAX_EINTR_RETRIES + 1U);
    CHECK(errno == EINTR);
    return 0;
}

static int
test_open_rejects_invalid_arguments(void)
{
    CHECK(rc_io_open_with_retry(NULL, O_RDONLY, fake_open, NULL) == -1);
    CHECK(errno == EINVAL);
    CHECK(rc_io_open_with_retry("/proc/sys/example", O_RDONLY, NULL, NULL) == -1);
    CHECK(errno == EINVAL);
    return 0;
}

int
main(void)
{
    CHECK(test_eintr_budget_is_bounded() == 0);
    CHECK(test_progress_and_non_eintr_reset_budget() == 0);
    CHECK(test_null_counter_never_requests_retry() == 0);
    CHECK(test_open_retries_transient_eintr() == 0);
    CHECK(test_open_retries_eintr_without_dropping_security_flags() == 0);
    CHECK(test_open_eintr_retry_budget_is_bounded() == 0);
    CHECK(test_open_does_not_retry_non_eintr_errors() == 0);
    CHECK(test_open_with_mode_retries_eintr_and_preserves_create_flags() == 0);
    CHECK(test_open_with_mode_retry_budget_is_bounded() == 0);
    CHECK(test_open_rejects_invalid_arguments() == 0);
    puts("RC bounded EINTR retry policy: PASS");
    return 0;
}
