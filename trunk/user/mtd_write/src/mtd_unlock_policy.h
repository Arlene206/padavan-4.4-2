#ifndef MTD_UNLOCK_POLICY_H
#define MTD_UNLOCK_POLICY_H
#include <errno.h>
typedef int (*mtd_unlock_ioctl_fn)(int, void *);
typedef int (*mtd_unlock_close_fn)(int);
/* An unlock request succeeds only when both MEMUNLOCK and close succeed. */
static int
mtd_unlock_and_close(mtd_unlock_ioctl_fn unlock_ioctl,
                     mtd_unlock_close_fn close_file, int fd, void *lock_info)
{
    int status = 0;
    int saved_errno = 0;
    if (!unlock_ioctl || !close_file || !lock_info) {
        errno = EINVAL;
        return -1;
    }
    if (unlock_ioctl(fd, lock_info) < 0) {
        status = -1;
        saved_errno = errno ? errno : EIO;
    }
    if (close_file(fd) < 0 && status == 0) {
        status = -1;
        saved_errno = errno ? errno : EIO;
    }
    if (status < 0)
        errno = saved_errno;
    return status;
}
#endif
