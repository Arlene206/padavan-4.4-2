#ifndef DHCP_WAN_INTERFACE_POLICY_H
#define DHCP_WAN_INTERFACE_POLICY_H

#include <errno.h>

#include "dhcp_lease_policy.h"

/*
 * A WAN DHCP script may outlive a WAN reconfiguration. Never let an old
 * client callback fall through get_wan_unit()'s legacy unit-0 fallback and
 * apply its lease to the current WAN namespace. The current logical/manual
 * interface and transport interface are both valid launch identities.
 */
static inline int
dhcp_wan_callback_interface_matches(const char *actual_ifname,
				   const char *configured_ifname,
				   const char *configured_transport_ifname)
{
	if (!actual_ifname || !actual_ifname[0])
		return 0;
	if (configured_ifname && configured_ifname[0] &&
	    strcmp(actual_ifname, configured_ifname) == 0)
		return 1;
	return configured_transport_ifname && configured_transport_ifname[0] &&
		strcmp(actual_ifname, configured_transport_ifname) == 0;
}

/*
 * IPTV uses a separately published interface (VLAN or bridge), not the
 * ordinary WAN's ifname/ifname_t pair. A stale IPTV client must be fenced
 * against that exact published identity before dispatching its event.
 */
static inline int
dhcp_viptv_callback_interface_matches(const char *actual_ifname,
				      const char *published_ifname)
{
	return dhcp_wan_callback_interface_matches(
		actual_ifname, published_ifname, NULL);
}

/*
 * IPTV mode is part of the callback identity: 0=DHCP, 1=ZeroConf, 2=static.
 * Dynamic callbacks must not overwrite a newer configuration on the same VLAN.
 */
static inline int
dhcp_viptv_callback_mode_matches(int configured_mode, int required_mode)
{
	return configured_mode >= 0 && configured_mode <= 2 &&
		required_mode >= 0 && required_mode <= 1 &&
		configured_mode == required_mode;
}

/*
 * MAN address mode must use the same canonical IPv4 contract as the static
 * endpoint apply path. is_valid_ipv4() is inet_aton()-based and accepts
 * abbreviated/octal aliases, which must not suppress the DHCP fallback.
 */
static inline int
dhcp_wan_manual_endpoint_address_is_valid(const char *address)
{
	return wan_ipv4_literal_is_usable_unicast(address);
}

/*
 * A static MAN endpoint is an address/netmask tuple, not just an IPv4
 * literal. Reject subnet network and directed-broadcast addresses before
 * publishing or applying the configured WAN address. /31 and /32 semantics
 * are inherited from the shared DHCP host-address validator.
 */
static inline int
dhcp_wan_manual_endpoint_tuple_is_valid(const char *address,
					const char *netmask)
{
	return dhcp_lease_ipv4_host_is_valid(address, netmask);
}

/*
 * The pppoe_man selector has no meaning for PPTP/L2TP. A missing legacy
 * PPPoE-only key must not prevent those protocols' independent MAN checks.
 */
static inline int
dhcp_wan_callback_manual_selector_required(const char *configured_proto)
{
	return configured_proto != NULL &&
		strcmp(configured_proto, "pppoe") == 0;
}

/*
 * Current WAN protocol and manual underlay mode determine which detached
 * address client is still authorized to publish. Mode 0 is DHCP; mode 1 is
 * ZeroConf. Static IPoE and static MAN settings have no dynamic callback.
 */
static inline int
dhcp_wan_callback_mode_matches(const char *configured_proto,
			       int pppoe_manual_mode,
			       int manual_address_valid,
			       int required_mode)
{
	if (!configured_proto ||
	    (manual_address_valid != 0 && manual_address_valid != 1) ||
	    required_mode < 0 || required_mode > 1)
		return 0;

	if (strcmp(configured_proto, "dhcp") == 0)
		return required_mode == 0;
	if (strcmp(configured_proto, "pppoe") == 0) {
		if (pppoe_manual_mode == 1)
			return required_mode == 0 && !manual_address_valid;
		if (pppoe_manual_mode == 2)
			return required_mode == 1;
		return 0;
	}
	if (strcmp(configured_proto, "pptp") == 0 ||
	    strcmp(configured_proto, "l2tp") == 0)
		return required_mode == 0 && !manual_address_valid;
	return 0;
}

/* safe_getenv() may return NULL; never pass it to strlen() unguarded. */
static inline int
dhcp_wan_interface_name_is_valid(const char *ifname)
{
	return ifname != NULL && ifname[0] != '\0';
}

struct dhcp_wan_interface_ops {
	int (*clear_address)(void *context);
	int (*set_address)(void *context, const char *ipaddr, const char *netmask);
};

/*
 * Restore the previous interface state after a later lease-publication step
 * fails. A first ZeroConf lease has no valid address to set, so it must clear
 * the newly configured address instead of attempting to apply an empty value.
 */
static inline int
dhcp_wan_interface_restore_previous(
	const char *old_ipaddr, const char *old_netmask,
	const struct dhcp_wan_interface_ops *ops, void *context)
{
	if (!ops || !ops->clear_address || !ops->set_address)
		return EINVAL;

	if (wan_ipv4_legacy_literal_is_usable_unicast(old_ipaddr) &&
	    dhcp_lease_netmask_is_valid(old_netmask))
		return ops->set_address(context, old_ipaddr, old_netmask);
	return ops->clear_address(context);
}


/*
 * Configure a DHCP WAN address before the caller publishes lease state or
 * removes old routes. On any failed ioctl, best-effort restore the previous
 * address (or clear the interface when no previous lease was valid).
 */
static inline int
dhcp_wan_interface_apply(const char *old_ipaddr, const char *old_netmask,
			 const char *new_ipaddr, const char *new_netmask,
			 int clear_before_set,
			 const struct dhcp_wan_interface_ops *ops, void *context,
			 int *rollback_status)
{
	int status, rollback = 0;
	int old_address_valid, first_failure_errno = 0;

	if (rollback_status)
		*rollback_status = 0;
	if (!new_ipaddr || !new_netmask ||
	    !dhcp_lease_ipv4_is_valid(new_ipaddr) ||
	    !dhcp_lease_netmask_is_valid(new_netmask) ||
	    !ops || !ops->clear_address || !ops->set_address ||
	    (clear_before_set != 0 && clear_before_set != 1))
		return EINVAL;

	old_address_valid = wan_ipv4_legacy_literal_is_usable_unicast(old_ipaddr) &&
		dhcp_lease_netmask_is_valid(old_netmask);

	if (clear_before_set) {
		/* ifconfig() may return raw -1 before reaching an ioctl. */
		errno = 0;
		status = ops->clear_address(context);
		if (status != 0) {
			if (status < 0 && errno > 0)
				first_failure_errno = errno;
			goto rollback;
		}
	}

	/* Do not mistake a stale errno for the cause of a raw -1 return. */
	errno = 0;
	status = ops->set_address(context, new_ipaddr, new_netmask);
	if (status == 0)
		return 0;
	if (status < 0 && errno > 0)
		first_failure_errno = errno;

rollback:
	/* Rollback is best-effort and must not replace the primary failure. */
	errno = 0;
	if (old_address_valid)
		rollback = ops->set_address(context, old_ipaddr, old_netmask);
	else
		rollback = ops->clear_address(context);

	if (rollback_status)
		*rollback_status = rollback;
	if (status < 0 && first_failure_errno > 0)
		errno = first_failure_errno;
	return status;
}

#endif /* DHCP_WAN_INTERFACE_POLICY_H */
