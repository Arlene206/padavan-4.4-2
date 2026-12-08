#ifndef PPTPD_SELECT_FD_POLICY_H
#define PPTPD_SELECT_FD_POLICY_H

#include <sys/select.h>

/* FD_SET/FD_ISSET index a fixed-size bitset; reject descriptors outside it. */
static inline int
pptpd_select_fd_is_safe(int fd)
{
        return fd >= 0 && fd < FD_SETSIZE;
}

#endif
