/* Bounded retry policy for UDPXY utility read/write operations. */
#ifndef UDPXY_IO_RETRY_POLICY_H
#define UDPXY_IO_RETRY_POLICY_H

#include <errno.h>

#define UDPXY_IO_EINTR_RETRY_LIMIT 8U

/* Retry only a bounded run of consecutive EINTR results. */
static inline int
udpxy_io_retry_on_error(int error_code, unsigned int *retry_count)
{
    if (!retry_count)
        return 0;
    if (error_code != EINTR) {
        *retry_count = 0;
        return 0;
    }
    if (*retry_count >= UDPXY_IO_EINTR_RETRY_LIMIT)
        return 0;
    (*retry_count)++;
    return 1;
}

static inline void
udpxy_io_retry_progress(unsigned int *retry_count)
{
    if (retry_count)
        *retry_count = 0;
}

#endif /* UDPXY_IO_RETRY_POLICY_H */
