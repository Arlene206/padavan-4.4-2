#include "wireless_ioctl_policy.h"

#include <stdio.h>

static int
test_socket_errno_is_normalized(void)
{
    if (wireless_ioctl_error_status(EACCES) != -EACCES)
        return 1;
    if (wireless_ioctl_error_status(0) != -EIO)
        return 1;
    return 0;
}

static int
test_ioctl_failure_wins_over_close_failure(void)
{
    return wireless_ioctl_status(-1, EBUSY, -1, EBADF) != -EBUSY;
}

static int
test_ioctl_failure_without_errno_fails_closed(void)
{
    return wireless_ioctl_status(-1, 0, 0, 0) != -EIO;
}

static int
test_close_failure_is_reported_after_successful_ioctl(void)
{
    if (wireless_ioctl_status(0, 0, -1, EBADF) != -EBADF)
        return 1;
    if (wireless_ioctl_status(0, 0, -1, 0) != -EIO)
        return 1;
    return 0;
}

static int
test_successful_ioctl_and_close_preserve_result(void)
{
    if (wireless_ioctl_status(0, 0, 0, 0) != 0)
        return 1;
    if (wireless_ioctl_status(1, 0, 0, 0) != 1)
        return 1;
    return 0;
}

static int
test_apcli_status_preserves_ioctl_failures(void)
{
    unsigned char address[6] = { 0, 0, 0, 0, 0, 0 };
    int connected = 9;

    if (wireless_apcli_connected_status(0, address, sizeof(address),
                                        &connected) != 0 || connected != 0)
        return 1;

    address[4] = 0x01;
    if (wireless_apcli_connected_status(0, address, sizeof(address),
                                        &connected) != 0 || connected != 1)
        return 1;

    connected = 9;
    if (wireless_apcli_connected_status(-ENODEV, address, sizeof(address),
                                         &connected) != ENODEV || connected != 0)
        return 1;
    if (wireless_apcli_connected_status(-EACCES, address, sizeof(address),
                                         &connected) != EACCES || connected != 0)
        return 1;
    if (wireless_apcli_connected_status(-1, address, sizeof(address),
                                         &connected) != 1 || connected != 0)
        return 1;
    if (wireless_apcli_connected_status(INT_MIN, address, sizeof(address),
                                         &connected) != EIO || connected != 0)
        return 1;
    if (wireless_apcli_connected_status(0, NULL, sizeof(address),
                                         &connected) != EINVAL || connected != 0)
        return 1;
    if (wireless_apcli_connected_status(0, address, 5,
                                         &connected) != EINVAL || connected != 0)
        return 1;
    if (wireless_apcli_connected_status(0, address, sizeof(address),
                                         NULL) != EINVAL)
        return 1;
    return 0;
}

int
main(void)
{
    if (test_socket_errno_is_normalized() ||
        test_ioctl_failure_wins_over_close_failure() ||
        test_ioctl_failure_without_errno_fails_closed() ||
        test_close_failure_is_reported_after_successful_ioctl() ||
        test_successful_ioctl_and_close_preserve_result() ||
        test_apcli_status_preserves_ioctl_failures()) {
        fprintf(stderr, "Ralink wireless ioctl/AP-client status policy: FAIL\n");
        return 1;
    }

    printf("Ralink wireless ioctl errors preserve operation failure, close failure and AP-client association status: PASS\n");
    return 0;
}
