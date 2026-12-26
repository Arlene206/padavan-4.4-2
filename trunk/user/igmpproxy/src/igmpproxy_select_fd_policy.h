#ifndef IGMPPROXY_SELECT_FD_POLICY_H
#define IGMPPROXY_SELECT_FD_POLICY_H
#include <sys/select.h>
#include <limits.h>
#include <errno.h>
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

/* Return whether an interface descriptor slot remains before writing it. */
static int
igmpproxy_ifdesc_slot_is_valid(size_t used_slots, size_t slot_capacity)
{
    return used_slots < slot_capacity;
}

/*
 * Convert a failed ioctl into a stable positive errno before diagnostics or
 * descriptor cleanup can overwrite the system-call failure. Successful
 * ioctls ignore stale errno left by an earlier operation.
 */
static int
igmpproxy_ioctl_error_code(int result, int saved_errno)
{
    if (result >= 0)
        return 0;
    return saved_errno > 0 ? saved_errno : EIO;
}

/* A valid multicast proxy configuration requires an upstream VIF. */
static int
igmpproxy_has_upstream_vif(size_t upstream_count)
{
    return upstream_count > 0U;
}

#endif /* IGMPPROXY_SELECT_FD_POLICY_H */
