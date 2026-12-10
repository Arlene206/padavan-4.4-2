/* Bound consecutive signal interruptions in UDPXY's select loops. */
#ifndef UDPXY_SELECT_EINTR_POLICY_H
#define UDPXY_SELECT_EINTR_POLICY_H

#include <errno.h>

#define UDPXY_SELECT_EINTR_RETRY_LIMIT 8U

/* Retry only a bounded run of consecutive EINTR results. */
static inline int
udpxy_select_retry_on_error(int error_code, unsigned int *retry_count)
{
    if (!retry_count)
        return 0;
    if (error_code != EINTR) {
        *retry_count = 0;
        return 0;
    }
    if (*retry_count >= UDPXY_SELECT_EINTR_RETRY_LIMIT)
        return 0;
    (*retry_count)++;
    return 1;
}

static inline void
udpxy_select_retry_progress(unsigned int *retry_count)
{
    if (retry_count)
        *retry_count = 0;
}

#endif /* UDPXY_SELECT_EINTR_POLICY_H */
