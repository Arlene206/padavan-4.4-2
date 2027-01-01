#ifndef BRIDGE_IPV6_POLICY_H
#define BRIDGE_IPV6_POLICY_H

#include <errno.h>
#include <stddef.h>

#define BRIDGE_IPV6_READ_EINTR_RETRY_LIMIT 8U

/* Bound interruptions while reading a single IPv6 sysctl snapshot. */
static inline int
bridge_ipv6_read_retry_eintr(int saved_errno, unsigned int *retry_count)
{
    if (!retry_count || saved_errno != EINTR ||
        *retry_count >= BRIDGE_IPV6_READ_EINTR_RETRY_LIMIT)
        return 0;

    ++*retry_count;
    return 1;
}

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


enum {
    BRIDGE_IPV6_RESTORE_WAN_MEMBER = 1u << 0,
    BRIDGE_IPV6_RESTORE_BWAN_MEMBER = 1u << 1,
    BRIDGE_IPV6_RESTORE_BRIDGE = 1u << 2
};

/*
 * Select only sysctls that can safely be restored after topology rollback.
 * Ambiguous members remain IPv6-disabled; removed interfaces and new bridges
 * have no prior kernel object to restore.
 */
static inline unsigned int
bridge_ipv6_rollback_restore_mask(int snapshot_valid,
                                  int members_disable_attempted,
                                  int wan_detached_safe,
                                  int wan_iface_removed,
                                  int bwan_detached_safe,
                                  int bwan_iface_removed,
                                  int bridge_disable_attempted,
                                  int bridge_created,
                                  int bridge_existed,
                                  int bridge_membership_safe)
{
    unsigned int mask = 0;

    if ((snapshot_valid != 0 && snapshot_valid != 1) ||
        (members_disable_attempted != 0 && members_disable_attempted != 1) ||
        (wan_detached_safe != 0 && wan_detached_safe != 1) ||
        (wan_iface_removed != 0 && wan_iface_removed != 1) ||
        (bwan_detached_safe != 0 && bwan_detached_safe != 1) ||
        (bwan_iface_removed != 0 && bwan_iface_removed != 1) ||
        (bridge_disable_attempted != 0 && bridge_disable_attempted != 1) ||
        (bridge_created != 0 && bridge_created != 1) ||
        (bridge_existed != 0 && bridge_existed != 1) ||
        (bridge_membership_safe != 0 && bridge_membership_safe != 1))
        return 0;

    if (!snapshot_valid)
        return 0;

    if (members_disable_attempted) {
        if (wan_detached_safe && !wan_iface_removed)
            mask |= BRIDGE_IPV6_RESTORE_WAN_MEMBER;
        if (bwan_detached_safe && !bwan_iface_removed)
            mask |= BRIDGE_IPV6_RESTORE_BWAN_MEMBER;
    }

    if (bridge_disable_attempted && !bridge_created && bridge_existed &&
        bridge_membership_safe)
        mask |= BRIDGE_IPV6_RESTORE_BRIDGE;

    return mask;
}

#endif
