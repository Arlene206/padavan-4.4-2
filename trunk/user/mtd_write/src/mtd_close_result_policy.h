#ifndef MTD_CLOSE_RESULT_POLICY_H
#define MTD_CLOSE_RESULT_POLICY_H
#include <errno.h>

/* Preserve the original operation failure over a secondary close failure. */
static int
mtd_close_result(int operation_status, int operation_errno,
                 int close_status, int close_errno, int *result_errno)
{
    if (!result_errno) {
        errno = EINVAL;
        return -1;
    }
    if (operation_status < 0) {
        *result_errno = operation_errno ? operation_errno : EIO;
        return -1;
    }
    if (close_status < 0) {
        *result_errno = close_errno ? close_errno : EIO;
        return -1;
    }
    *result_errno = 0;
    return 0;
}
#endif
