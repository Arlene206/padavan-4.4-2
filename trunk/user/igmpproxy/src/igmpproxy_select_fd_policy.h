#ifndef IGMPPROXY_SELECT_FD_POLICY_H
#define IGMPPROXY_SELECT_FD_POLICY_H
#include <sys/select.h>
#include <limits.h>
#include <stddef.h>
/* fd_set macros only accept descriptors in [0, FD_SETSIZE). */
static int
igmpproxy_select_fd_is_valid(int fd)
{
    return fd >= 0 && fd < FD_SETSIZE;
}

/* Return a VIF array index only when it is in range and representable. */
static int
igmpproxy_vif_slot_index(size_t slot_index, size_t slot_count)
{
    if (slot_index >= slot_count || slot_index > (size_t)INT_MAX)
        return -1;
    return (int)slot_index;
}

/*
 * SIOCGIFCONF can leave ifc_len unchanged on failure and can fill the
 * supplied buffer without proving the inventory was complete. Reject a
 * full buffer so callers never walk a possibly truncated interface list.
 */
static int
igmpproxy_ifconf_length_is_valid(int returned_length, size_t buffer_size)
{
    return returned_length >= 0 && (size_t)returned_length < buffer_size;
}

/* A valid multicast proxy configuration requires an upstream VIF. */
static int
igmpproxy_has_upstream_vif(size_t upstream_count)
{
    return upstream_count > 0U;
}

#endif /* IGMPPROXY_SELECT_FD_POLICY_H */
