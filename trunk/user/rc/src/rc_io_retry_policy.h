#ifndef RC_IO_RETRY_POLICY_H
#define RC_IO_RETRY_POLICY_H
#include <errno.h>
#define RC_IO_MAX_EINTR_RETRIES 8U
/* Retry only a bounded run of consecutive EINTR failures. */
static inline int
rc_io_retry_on_eintr(int error_code, unsigned int *retry_count)
{
    if (!retry_count)
        return 0;
    if (error_code != EINTR) {
        *retry_count = 0;
        return 0;
    }
    if (*retry_count >= RC_IO_MAX_EINTR_RETRIES)
        return 0;
    (*retry_count)++;
    return 1;
}
static inline void
rc_io_retry_progress(unsigned int *retry_count)
{
    if (retry_count)
        *retry_count = 0;
}
#endif /* RC_IO_RETRY_POLICY_H */
