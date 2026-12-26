#ifndef FLASH_MTD_IOCTL_RETRY_POLICY_H
#define FLASH_MTD_IOCTL_RETRY_POLICY_H

#include <errno.h>
#include <sys/ioctl.h>

/* Read-only metadata probes are idempotent and may be retried after EINTR. */
#define FLASH_MTD_IOCTL_MAX_EINTR_RETRIES 4U

typedef int (*flash_mtd_ioctl_callback_t)(int fd, unsigned long request,
                                         void *argument, void *context);

static inline int
flash_mtd_readonly_ioctl_with_retry(int fd, unsigned long request,
                                    void *argument,
                                    flash_mtd_ioctl_callback_t callback,
                                    void *context)
{
    unsigned int interruptions = 0;

    if (!callback) {
        errno = EINVAL;
        return -1;
    }

    for (;;) {
        int result;

        errno = 0;
        result = callback(fd, request, argument, context);
        if (result >= 0)
            return result;
        if (errno != EINTR) {
            if (errno == 0)
                errno = EIO;
            return -1;
        }
        if (interruptions >= FLASH_MTD_IOCTL_MAX_EINTR_RETRIES) {
            errno = EINTR;
            return -1;
        }
        ++interruptions;
    }
}

static inline int
flash_mtd_system_readonly_ioctl(int fd, unsigned long request,
                                void *argument, void *context)
{
    (void)context;
    return ioctl(fd, request, argument);
}

static inline int
flash_mtd_readonly_ioctl(int fd, unsigned long request, void *argument)
{
    return flash_mtd_readonly_ioctl_with_retry(
        fd, request, argument, flash_mtd_system_readonly_ioctl, NULL);
}

#endif /* FLASH_MTD_IOCTL_RETRY_POLICY_H */
