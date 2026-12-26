/* Descriptor bounds for UDPXY's select/pselect server loop. */
#ifndef UDPXY_SELECT_FD_POLICY_H
#define UDPXY_SELECT_FD_POLICY_H

#include <sys/select.h>

/* fd_set macros are only defined for descriptors in [0, FD_SETSIZE). */
static inline int
udpxy_select_fd_is_valid(int fd)
{
    return fd >= 0 && fd < FD_SETSIZE;
}

#endif /* UDPXY_SELECT_FD_POLICY_H */
