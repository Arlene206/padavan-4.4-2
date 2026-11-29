#ifndef IGMPPROXY_SELECT_FD_POLICY_H
#define IGMPPROXY_SELECT_FD_POLICY_H
#include <sys/select.h>
/* fd_set macros only accept descriptors in [0, FD_SETSIZE). */
static int
igmpproxy_select_fd_is_valid(int fd)
{
    return fd >= 0 && fd < FD_SETSIZE;
}
#endif /* IGMPPROXY_SELECT_FD_POLICY_H */
