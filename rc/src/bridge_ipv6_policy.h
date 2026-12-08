#ifndef BRIDGE_IPV6_POLICY_H
#define BRIDGE_IPV6_POLICY_H

#include <errno.h>
#include <stddef.h>

typedef int (*bridge_ipv6_control_fn)(const char *ifname, int enable);

/* Validate the entire member list before sysctl writes; stop on first error. */
static inline int
bridge_ipv6_disable_interfaces(const char *const *ifnames, size_t count,
                               bridge_ipv6_control_fn control)
{
    size_t i;
    int status;

    if (count == 0)
        return 0;
    if (!ifnames || !control)
        return EINVAL;
    for (i = 0; i < count; i++) {
        if (!ifnames[i] || !ifnames[i][0])
            return EINVAL;
    }
    for (i = 0; i < count; i++) {
        status = control(ifnames[i], 0);
        if (status != 0)
            return status;
    }
    return 0;
}

#endif
