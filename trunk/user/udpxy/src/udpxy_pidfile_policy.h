/* PID-file descriptor cleanup policy for UDPXY. */
#ifndef UDPXY_PIDFILE_POLICY_H
#define UDPXY_PIDFILE_POLICY_H

static inline int
udpxy_pidfile_close_on_error(int status, int fd)
{
    return status != 0 && fd >= 0;
}

#endif /* UDPXY_PIDFILE_POLICY_H */
