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


typedef int (*bridge_ipv6_state_read_fn)(const char *ifname,
                                         int *disable_ipv6);

/* Capture every prior sysctl value before a topology transaction mutates it. */
static inline int
bridge_ipv6_snapshot_disable_state(const char *const *ifnames, size_t count,
                                   bridge_ipv6_state_read_fn read_state,
                                   int *disable_ipv6)
{
    size_t i;
    int status, value;

    if (count == 0)
        return 0;
    if (!ifnames || !read_state || !disable_ipv6)
        return EINVAL;
    for (i = 0; i < count; i++) {
        if (!ifnames[i] || !ifnames[i][0])
            return EINVAL;
    }
    for (i = 0; i < count; i++) {
        value = -1;
        status = read_state(ifnames[i], &value);
        if (status != 0)
            return status;
        if (value != 0 && value != 1)
            return EINVAL;
        disable_ipv6[i] = value;
    }
    return 0;
}

/* Restore the exact previous disable_ipv6 values, stopping on first error. */
static inline int
bridge_ipv6_restore_disable_state(const char *const *ifnames, size_t count,
                                  const int *disable_ipv6,
                                  bridge_ipv6_control_fn control)
{
    size_t i;
    int status;

    if (count == 0)
        return 0;
    if (!ifnames || !disable_ipv6 || !control)
        return EINVAL;
    for (i = 0; i < count; i++) {
        if (!ifnames[i] || !ifnames[i][0] ||
            (disable_ipv6[i] != 0 && disable_ipv6[i] != 1))
            return EINVAL;
    }
    for (i = 0; i < count; i++) {
        status = control(ifnames[i], disable_ipv6[i] ? 0 : 1);
        if (status != 0)
            return status;
    }
    return 0;
}

#endif
