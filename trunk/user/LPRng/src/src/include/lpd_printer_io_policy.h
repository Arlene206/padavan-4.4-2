#ifndef LPD_PRINTER_IO_POLICY_H
#define LPD_PRINTER_IO_POLICY_H
#include <errno.h>

typedef int (*lpd_printer_status_callback)(int fd, int *status, void *context);

/* A failed status ioctl must never leave a caller's zero/ready default intact. */
static inline int
lpd_printer_status_with(int fd, int *status,
                        lpd_printer_status_callback status_fn, void *context)
{
    int result, saved_errno;
    if (fd < 0 || !status || !status_fn) {
        errno = EINVAL;
        return -1;
    }
    *status = 0;
    errno = 0;
    result = status_fn(fd, status, context);
    saved_errno = errno;
    if (result == 0)
        return 0;
    errno = result < 0 && saved_errno > 0 ? saved_errno : EIO;
    return -1;
}

/* Validate the kernel's byte count before it is used for pointer arithmetic. */
static inline int
lpd_printer_write_progress(int requested, int *completed, int result)
{
    if (requested <= 0 || !completed ||
        *completed < 0 || *completed > requested) {
        errno = EINVAL;
        return -1;
    }
    if (result < 0) {
        if (errno == 0)
            errno = EIO;
        return -1;
    }
    if (result > requested - *completed) {
        errno = EIO;
        return -1;
    }
    *completed += result;
    return 0;
}

/* LPREADDATA may return zero, but negative or over-length counts are errors. */
static inline int
lpd_printer_read_count(int requested, int result, int *read_count)
{
    if (requested < 0 || !read_count) {
        errno = EINVAL;
        return -1;
    }
    *read_count = 0;
    if (result < 0) {
        if (errno == 0)
            errno = EIO;
        return -1;
    }
    if (result > requested) {
        errno = EIO;
        return -1;
    }
    *read_count = result;
    return 0;
}
#endif /* LPD_PRINTER_IO_POLICY_H */
