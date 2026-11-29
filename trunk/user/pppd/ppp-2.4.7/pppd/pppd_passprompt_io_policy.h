#ifndef PADAVAN_PPPD_PASSPROMPT_IO_POLICY_H
#define PADAVAN_PPPD_PASSPROMPT_IO_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <sys/types.h>

#define PPPD_PASSPROMPT_IO_MAX_EINTR_RETRIES 8U

typedef ssize_t (*pppd_passprompt_read_callback)(int fd, void *buffer,
                                                  size_t length, void *context);

/* Bound consecutive pipe-read interruptions without discarding partial data. */
static inline ssize_t
pppd_passprompt_read_with_retry(int fd, void *buffer, size_t length,
                                pppd_passprompt_read_callback read_fn,
                                void *context)
{
    unsigned int interruptions = 0;
    ssize_t result;

    if (!read_fn || (length != 0 && !buffer)) {
        errno = EINVAL;
        return -1;
    }

    for (;;) {
        result = read_fn(fd, buffer, length, context);
        if (result >= 0)
            return result;
        if (errno != EINTR)
            return -1;
        if (interruptions >= PPPD_PASSPROMPT_IO_MAX_EINTR_RETRIES) {
            errno = EINTR;
            return -1;
        }
        ++interruptions;
    }
}

#endif /* PADAVAN_PPPD_PASSPROMPT_IO_POLICY_H */
