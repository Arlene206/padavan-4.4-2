#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "flash_mtd_ioctl_retry_policy.h"

struct fake_ioctl {
    int calls;
    int interrupted_calls;
    int failure_errno;
    int result;
    int fd;
    unsigned long request;
    void *argument;
    int clean_errno_calls;
};

static int
fake_ioctl_call(int fd, unsigned long request, void *argument, void *context)
{
    struct fake_ioctl *fake = (struct fake_ioctl *)context;

    ++fake->calls;
    if (errno == 0)
        ++fake->clean_errno_calls;
    fake->fd = fd;
    fake->request = request;
    fake->argument = argument;
    if (fake->calls <= fake->interrupted_calls) {
        errno = EINTR;
        return -1;
    }
    if (fake->failure_errno) {
        errno = fake->failure_errno;
        return -1;
    }
    return fake->result;
}

static void
test_success_without_retry(void)
{
    struct fake_ioctl fake = { 0, 0, 0, 0, 0, 0, NULL, 0 };
    int argument = 7;

    errno = EBUSY;
    assert(flash_mtd_readonly_ioctl_with_retry(
        13, 0x1234UL, &argument, fake_ioctl_call, &fake) == 0);
    assert(fake.calls == 1);
    assert(fake.fd == 13 && fake.request == 0x1234UL);
    assert(fake.argument == &argument);
    assert(fake.clean_errno_calls == 1);
    assert(errno == 0);
}

static void
test_transient_interruptions_are_retried(void)
{
    struct fake_ioctl fake = { 0, 3, 0, 1, 0, 0, NULL, 0 };

    assert(flash_mtd_readonly_ioctl_with_retry(
        5, 0x5678UL, NULL, fake_ioctl_call, &fake) == 1);
    assert(fake.calls == 4);
    assert(fake.clean_errno_calls == 4);
}

static void
test_retry_budget_is_bounded(void)
{
    struct fake_ioctl fake = { 0, 99, 0, 0, 0, 0, NULL, 0 };

    errno = EBUSY;
    assert(flash_mtd_readonly_ioctl_with_retry(
        9, 0x9abcUL, NULL, fake_ioctl_call, &fake) == -1);
    assert(fake.calls == FLASH_MTD_IOCTL_MAX_EINTR_RETRIES + 1U);
    assert(errno == EINTR);
}

static void
test_hard_error_is_not_retried(void)
{
    struct fake_ioctl fake = { 0, 0, EIO, 0, 0, 0, NULL, 0 };

    assert(flash_mtd_readonly_ioctl_with_retry(
        2, 0x4321UL, NULL, fake_ioctl_call, &fake) == -1);
    assert(fake.calls == 1);
    assert(errno == EIO);
}

static void
test_missing_callback_is_rejected(void)
{
    errno = 0;
    assert(flash_mtd_readonly_ioctl_with_retry(
        2, 0x4321UL, NULL, NULL, NULL) == -1);
    assert(errno == EINVAL);
}

int
main(void)
{
    test_success_without_retry();
    test_transient_interruptions_are_retried();
    test_retry_budget_is_bounded();
    test_hard_error_is_not_retried();
    test_missing_callback_is_rejected();
    puts("flash MTD read-only ioctl bounded EINTR retry regression: PASS");
    return 0;
}
