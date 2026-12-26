#ifndef PADAVAN_PPP_DEMAND_ADDRESS_POLICY_H
#define PADAVAN_PPP_DEMAND_ADDRESS_POLICY_H

#include <errno.h>

/*
 * Linux 4.4 devinet_ioctl() reports EADDRNOTAVAIL when a PPP interface exists
 * but IPCP has not published its local IPv4 address yet. No other failed
 * SIOCGIFADDR result is evidence that the address is merely not ready.
 */
static inline int
ppp_demand_local_address_status(int ioctl_result, int ioctl_errno,
                                int *address_present)
{
    if (!address_present)
        return EINVAL;

    *address_present = 0;
    if (ioctl_result == 0) {
        *address_present = 1;
        return 0;
    }
    if (ioctl_errno == EADDRNOTAVAIL)
        return 0;
    return ioctl_errno > 0 ? ioctl_errno : EIO;
}

/* Once the local address exists, a peer-address lookup failure is UNKNOWN. */
static inline int
ppp_demand_peer_address_status(int ioctl_result, int ioctl_errno)
{
    if (ioctl_result == 0)
        return 0;
    return ioctl_errno > 0 ? ioctl_errno : EIO;
}

#endif /* PADAVAN_PPP_DEMAND_ADDRESS_POLICY_H */
