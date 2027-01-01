#ifndef PADAVAN_WAN_MTU_SETUP_POLICY_H
#define PADAVAN_WAN_MTU_SETUP_POLICY_H

/*
 * Static IPoE applies a valid custom MTU in its address transaction.
 * Avoid a redundant default-MTU ioctl in that case; all other WAN modes
 * still attempt the common 1500-byte physical-interface setup.
 */
static inline int
wan_default_mtu_should_be_set(int is_static_ipoe, int configured_mtu)
{
	return !(is_static_ipoe && configured_mtu >= 1300 && configured_mtu < 1500);
}

/*
 * A failed custom MTU must prevent static MAN address/route activation.
 * Zero also represents the unchanged/default MTU path where no ioctl is needed.
 */
static inline int
wan_static_man_address_setup_allowed(int mtu_status)
{
	return mtu_status == 0;
}

/*
 * A physical MTU failure blocks native IPv6 on that interface. PPP IPv6
 * is independent because it uses the PPP link MTU.
 */
static inline int
wan_static_ipv6_setup_allowed(int physical_mtu_status, int ipv6_is_ppp)
{
	return ipv6_is_ppp || physical_mtu_status == 0;
}

/*
 * DHCP option 26 specifies the interface MTU. The DHCP parser in this
 * firmware accepts 576..1500; explicit 1500 restores Ethernet default after
 * a smaller lease MTU. This is separate from the narrower static/UI policy.
 */
static inline int
wan_dhcp_mtu_is_supported(int dhcp_mtu)
{
	return dhcp_mtu >= 576 && dhcp_mtu <= 1500;
}

#endif /* PADAVAN_WAN_MTU_SETUP_POLICY_H */
