#ifndef RC_BRIDGE_CONFIG_POLICY_H
#define RC_BRIDGE_CONFIG_POLICY_H
#include <errno.h>
#include <limits.h>

typedef struct {
    int (*set_bridge_param)(const char *, const char *, int);
    int (*set_bridge_port_m2u)(const char *, int);
    int (*set_phy_igmp_static_port)(int);
    int (*set_phy_igmp_snooping)(unsigned int);
} rc_bridge_config_ops_t;

/*
 * Normalize mixed callback ABIs before recording or returning an error.
 * -1 is reserved for errno-style APIs; negative errno values are unambiguous
 * only below -1 because EPERM is 1 on Linux.
 */
static inline int
rc_bridge_config_operation_status(int operation_status, int operation_errno)
{
    if (operation_status >= 0)
        return operation_status;
    /* INT_MIN has no representable positive magnitude to normalize. */
    if (operation_status == INT_MIN)
        return EIO;
    if (operation_status < -1)
        return -operation_status;
    return operation_errno > 0 ? operation_errno : EIO;
}

/*
 * Validate the persisted WebUI multicast selectors before any bridge or
 * switch operation. Values outside the advertised enum must not silently
 * degrade to "disabled" through the caller's boolean comparisons.
 */
static inline int
rc_bridge_config_m2u_selectors_status(int igmp_snoop, int wired_m2u,
                                      int *multicast_to_unicast,
                                      int *hardware_igmp_snooping)
{
    int bridge_m2u;
    int hardware_snooping;

    if (!multicast_to_unicast || !hardware_igmp_snooping ||
        (igmp_snoop != 0 && igmp_snoop != 1) ||
        wired_m2u < 0 || wired_m2u > 2)
        return EINVAL;

    bridge_m2u = (igmp_snoop && wired_m2u == 1) ? 1 : 0;
    hardware_snooping = (igmp_snoop && wired_m2u == 2) ? 1 : 0;
    *multicast_to_unicast = bridge_m2u;
    *hardware_igmp_snooping = hardware_snooping;
    return 0;
}

static inline void
rc_bridge_config_record_failure(int operation_status, const char *operation,
                                int *first_status, int *failure_count,
                                const char **first_failure)
{
    if (operation_status == 0)
        return;
    if (*first_status == 0) {
        *first_status = operation_status;
        if (first_failure)
            *first_failure = operation;
    }
    (*failure_count)++;
}

/* Attempt every independent bridge/switch setting and preserve the first error. */
static inline int
rc_bridge_config_apply(const rc_bridge_config_ops_t *ops,
                       const char *bridge_ifname, const char *wired_ifname,
                       int multicast_router, int multicast_querier,
                       int multicast_query_use_ifaddr, int multicast_snooping,
                       int multicast_to_unicast, int static_port,
                       unsigned int phy_snooping, int *failure_count,
                       const char **first_failure)
{
    int first_status = 0;
    int failures = 0;
    int status;
    int operation_errno;

    if (failure_count)
        *failure_count = 0;
    if (first_failure)
        *first_failure = NULL;
    if (!ops || !ops->set_bridge_param || !ops->set_bridge_port_m2u ||
        !ops->set_phy_igmp_static_port || !ops->set_phy_igmp_snooping ||
        !bridge_ifname || !*bridge_ifname || !wired_ifname || !*wired_ifname) {
        errno = EINVAL;
        return EINVAL;
    }

    errno = 0;
    status = ops->set_bridge_param(bridge_ifname, "multicast_router", multicast_router);
    operation_errno = errno;
    status = rc_bridge_config_operation_status(status, operation_errno);
    rc_bridge_config_record_failure(status, "multicast_router", &first_status, &failures, first_failure);
    errno = 0;
    status = ops->set_bridge_param(bridge_ifname, "multicast_querier", multicast_querier);
    operation_errno = errno;
    status = rc_bridge_config_operation_status(status, operation_errno);
    rc_bridge_config_record_failure(status, "multicast_querier", &first_status, &failures, first_failure);
    errno = 0;
    status = ops->set_bridge_param(bridge_ifname, "multicast_query_use_ifaddr", multicast_query_use_ifaddr);
    operation_errno = errno;
    status = rc_bridge_config_operation_status(status, operation_errno);
    rc_bridge_config_record_failure(status, "multicast_query_use_ifaddr", &first_status, &failures, first_failure);
    errno = 0;
    status = ops->set_bridge_param(bridge_ifname, "multicast_snooping", multicast_snooping);
    operation_errno = errno;
    status = rc_bridge_config_operation_status(status, operation_errno);
    rc_bridge_config_record_failure(status, "multicast_snooping", &first_status, &failures, first_failure);
    errno = 0;
    status = ops->set_bridge_port_m2u(wired_ifname, multicast_to_unicast);
    operation_errno = errno;
    status = rc_bridge_config_operation_status(status, operation_errno);
    rc_bridge_config_record_failure(status, "multicast_to_unicast", &first_status, &failures, first_failure);
    errno = 0;
    status = ops->set_phy_igmp_static_port(static_port);
    operation_errno = errno;
    status = rc_bridge_config_operation_status(status, operation_errno);
    rc_bridge_config_record_failure(status, "phy_igmp_static_port", &first_status, &failures, first_failure);
    errno = 0;
    status = ops->set_phy_igmp_snooping(phy_snooping);
    operation_errno = errno;
    status = rc_bridge_config_operation_status(status, operation_errno);
    rc_bridge_config_record_failure(status, "phy_igmp_snooping", &first_status, &failures, first_failure);

    if (failure_count)
        *failure_count = failures;
    if (first_status != 0)
        errno = first_status;
    return first_status;
}

#endif /* RC_BRIDGE_CONFIG_POLICY_H */
