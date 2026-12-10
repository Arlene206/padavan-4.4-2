#ifndef UDPXY_FD_PRESENCE_POLICY_H
#define UDPXY_FD_PRESENCE_POLICY_H

/*
 * UDPXY uses -1 for an absent/unowned descriptor. Descriptor 0 is a valid
 * POSIX file descriptor and must not be confused with the absence sentinel.
 */
static inline int
udpxy_fd_is_present(int fd)
{
    return fd >= 0;
}

#endif /* UDPXY_FD_PRESENCE_POLICY_H */
