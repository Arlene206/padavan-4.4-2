#ifndef FLASH_MTD_UNLOCK_POLICY_H
#define FLASH_MTD_UNLOCK_POLICY_H

#include <errno.h>

/*
 * Some MTD devices have no unlock callback; the kernel reports that as
 * EOPNOTSUPP and erase may still be supported. Any other unlock failure
 * means the erase precondition was not established and must fail closed.
 */
static inline int
flash_mtd_optional_unlock_status(int ioctl_result, int operation_errno)
{
    if (ioctl_result >= 0 || operation_errno == EOPNOTSUPP) {
        errno = 0;
        return 0;
    }

    errno = operation_errno > 0 ? operation_errno : EIO;
    return -1;
}

#endif /* FLASH_MTD_UNLOCK_POLICY_H */
