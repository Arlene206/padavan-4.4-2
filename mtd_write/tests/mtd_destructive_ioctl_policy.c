#include <errno.h>
#include <stdio.h>

#include "mtd_io_retry_policy.h"

static int fake_calls;
static int fake_result;
static int fake_errno;

static int
fake_ioctl(int fd, unsigned long request, ...)
{
    (void)fd;
    (void)request;
    ++fake_calls;
    if (fake_result < 0 && fake_errno != 0)
        errno = fake_errno;
    return fake_result;
}

static void
fake_reset(int result, int error)
{
    fake_calls = 0;
    fake_result = result;
    fake_errno = error;
}

static int
test_errno_less_failure_does_not_reuse_stale_errno(void)
{
    int argument = 0;
    int result;

    fake_reset(-1, 0);
    errno = EOPNOTSUPP;
    result = mtd_io_ioctl_no_retry(fake_ioctl, 3, 0x1234UL, &argument);
    return result == -1 && errno == EIO && fake_calls == 1;
}

static int
test_kernel_errno_is_preserved(void)
{
    int argument = 0;
    int result;

    fake_reset(-1, ENOSPC);
    result = mtd_io_ioctl_no_retry(fake_ioctl, 3, 0x1234UL, &argument);
    return result == -1 && errno == ENOSPC && fake_calls == 1;
}

static int
test_eintr_is_not_retried(void)
{
    int argument = 0;
    int result;

    fake_reset(-1, EINTR);
    result = mtd_io_ioctl_no_retry(fake_ioctl, 3, 0x1234UL, &argument);
    return result == -1 && errno == EINTR && fake_calls == 1;
}

static int
test_success_clears_stale_errno(void)
{
    int argument = 0;
    int result;

    fake_reset(0, 0);
    errno = EBUSY;
    result = mtd_io_ioctl_no_retry(fake_ioctl, 3, 0x1234UL, &argument);
    return result == 0 && errno == 0 && fake_calls == 1;
}

static int
test_invalid_arguments_fail_before_ioctl(void)
{
    int argument = 0;
    int result;

    fake_reset(0, 0);
    result = mtd_io_ioctl_no_retry(fake_ioctl, -1, 0x1234UL, &argument);
    if (result != -1 || errno != EINVAL || fake_calls != 0)
        return 0;

    result = mtd_io_ioctl_no_retry(NULL, 3, 0x1234UL, &argument);
    return result == -1 && errno == EINVAL && fake_calls == 0;
}

int
main(void)
{
    if (!test_errno_less_failure_does_not_reuse_stale_errno()) {
        fputs("errno-less MEMERASE failure reused stale errno\n", stderr);
        return 1;
    }
    if (!test_kernel_errno_is_preserved()) {
        fputs("MEMERASE did not preserve the kernel errno\n", stderr);
        return 1;
    }
    if (!test_eintr_is_not_retried()) {
        fputs("destructive MEMERASE was retried after EINTR\n", stderr);
        return 1;
    }
    if (!test_success_clears_stale_errno()) {
        fputs("successful MEMERASE retained stale errno\n", stderr);
        return 1;
    }
    if (!test_invalid_arguments_fail_before_ioctl()) {
        fputs("invalid destructive ioctl arguments were accepted\n", stderr);
        return 1;
    }

    puts("MTD destructive ioctl no-retry errno regression: PASS");
    return 0;
}
