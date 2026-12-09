#ifndef RP_L2TP_SELECT_RETRY_POLICY_H
#define RP_L2TP_SELECT_RETRY_POLICY_H
#include <errno.h>
#include <sys/select.h>
#include <sys/time.h>
typedef int (*rp_l2tp_select_fn)(int, fd_set *, fd_set *, struct timeval *, void *);
typedef int (*rp_l2tp_clock_fn)(struct timeval *, void *);
static inline int
rp_l2tp_remaining_timeout(struct timeval *left, const struct timeval *deadline,
                          const struct timeval *now)
{
    if (left == NULL || deadline == NULL || now == NULL) {
        errno = EINVAL;
        return -1;
    }
    left->tv_sec = deadline->tv_sec - now->tv_sec;
    left->tv_usec = deadline->tv_usec - now->tv_usec;
    if (left->tv_usec < 0) {
        left->tv_usec += 1000000;
        left->tv_sec--;
    }
    if (left->tv_sec < 0) {
        left->tv_sec = 0;
        left->tv_usec = 0;
    }
    return 0;
}
static inline int
rp_l2tp_select_retry_with(int nfds, const fd_set *read_template,
                          const fd_set *write_template,
                          const struct timeval *deadline, fd_set *read_result,
                          fd_set *write_result, rp_l2tp_select_fn select_fn,
                          rp_l2tp_clock_fn clock_fn, void *context)
{
    fd_set read_snapshot, write_snapshot;
    struct timeval now, timeout;
    struct timeval *timeout_ptr;
    int result;
    if (nfds < 0 || select_fn == NULL ||
        (read_template != NULL && read_result == NULL) ||
        (write_template != NULL && write_result == NULL) ||
        (deadline != NULL && clock_fn == NULL)) {
        errno = EINVAL;
        return -1;
    }

    /*
     * Snapshot caller templates before select can touch the result sets.
     * This also makes the API safe when a caller intentionally aliases a
     * template with its result buffer.
     */
    if (read_template != NULL)
        read_snapshot = *read_template;
    if (write_template != NULL)
        write_snapshot = *write_template;

    for (;;) {
        /* select() may modify fd_sets and timeout even when interrupted. */
        if (read_template != NULL)
            *read_result = read_snapshot;
        if (write_template != NULL)
            *write_result = write_snapshot;
        timeout_ptr = NULL;
        if (deadline != NULL) {
            if (clock_fn(&now, context) < 0)
                return -1;
            if (rp_l2tp_remaining_timeout(&timeout, deadline, &now) < 0)
                return -1;
            timeout_ptr = &timeout;
        }
        result = select_fn(nfds, read_template ? read_result : NULL,
                           write_template ? write_result : NULL,
                           timeout_ptr, context);
        if (result < 0 && errno == EINTR)
            continue;
        return result;
    }
}
static inline int
rp_l2tp_real_select(int nfds, fd_set *readfds, fd_set *writefds,
                    struct timeval *timeout, void *context)
{
    (void)context;
    return select(nfds, readfds, writefds, NULL, timeout);
}
static inline int
rp_l2tp_real_clock(struct timeval *now, void *context)
{
    (void)context;
    return gettimeofday(now, NULL);
}
static inline int
rp_l2tp_select_retry(int nfds, const fd_set *read_template,
                     const fd_set *write_template, const struct timeval *deadline,
                     fd_set *read_result, fd_set *write_result)
{
    return rp_l2tp_select_retry_with(nfds, read_template, write_template,
                                     deadline, read_result, write_result,
                                     rp_l2tp_real_select, rp_l2tp_real_clock, NULL);
}
#endif
