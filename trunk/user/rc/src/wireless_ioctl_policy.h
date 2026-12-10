#ifndef WIRELESS_IOCTL_POLICY_H
#define WIRELESS_IOCTL_POLICY_H

#include <errno.h>
#include <limits.h>
#include <stddef.h>

/*
 * Convert libc socket/ioctl/close failures into the negative-errno convention
 * used by RC callers. A missing errno is reported as EIO rather than success.
 */
static inline int
wireless_ioctl_error_status(int error_number)
{
    return (error_number > 0) ? -error_number : -EIO;
}

/*
 * Prefer the operation error over a later close error. A close failure is
 * still surfaced when the ioctl itself succeeded.
 */
static inline int
wireless_ioctl_status(int ioctl_result, int ioctl_errno,
                      int close_result, int close_errno)
{
    if (ioctl_result < 0)
        return wireless_ioctl_error_status(ioctl_errno);

    if (close_result < 0)
        return wireless_ioctl_error_status(close_errno);

    return ioctl_result;
}

/*
 * Resolve an AP-client association query without collapsing ioctl errors into
 * a disconnected result. wl_ioctl() uses negative errno for failures, while
 * a successful SIOCGIWAP returns the six-byte peer MAC (all zero means down).
 */
static inline int
wireless_apcli_connected_status(int ioctl_result,
                                const unsigned char *ap_address,
                                size_t address_length,
                                int *connected)
{
    size_t i;

    if (!connected)
        return EINVAL;
    *connected = 0;
    if (ioctl_result < 0) {
        if (ioctl_result == INT_MIN)
            return EIO;
        return -ioctl_result;
    }
    if (!ap_address || address_length != 6)
        return EINVAL;

    for (i = 0; i < address_length; ++i) {
        if (ap_address[i] != 0) {
            *connected = 1;
            break;
        }
    }
    return 0;
}

#endif /* WIRELESS_IOCTL_POLICY_H */
