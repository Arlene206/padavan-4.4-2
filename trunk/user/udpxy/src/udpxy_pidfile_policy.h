/* PID-file descriptor cleanup policy for UDPXY. */
#ifndef UDPXY_PIDFILE_POLICY_H
#define UDPXY_PIDFILE_POLICY_H

#include <stddef.h>

static inline int
udpxy_pidfile_close_on_error(int status, int fd)
{
    return status != 0 && fd >= 0;
}

static inline int
udpxy_pidfile_path_fits(int formatted_length, size_t capacity)
{
    return formatted_length >= 0 && (size_t)formatted_length < capacity;
}

#endif /* UDPXY_PIDFILE_POLICY_H */
