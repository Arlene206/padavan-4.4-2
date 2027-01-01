#ifndef WAN_TEARDOWN_POLICY_H
#define WAN_TEARDOWN_POLICY_H

#include <errno.h>
#include <string.h>

/*
 * A failed multi-key MAN snapshot may have copied earlier fields before the
 * later read or transaction close failed. Do not expose any member of that
 * incomplete tuple to route cleanup.
 */
static inline void
wan_teardown_invalidate_man_gateway_snapshot(char *gateway, char *address,
					     char *netmask, char *dns_servers)
{
	if (gateway)
		gateway[0] = '\0';
	if (address)
		address[0] = '\0';
	if (netmask)
		netmask[0] = '\0';
	if (dns_servers)
		dns_servers[0] = '\0';
}


/*
 * Static/DHCP IPoE clears its indexed lease DNS on both wired and NDIS WANs.
 * A RAS modem is PPP and uses the shared MAN DNS snapshot decision instead.
 */
static inline int
wan_teardown_force_clear_dns_snapshot(int modem_status, int modem_unit_id,
				      int protocol_status,
				      int is_static_ipoe, int is_dhcp_ipoe)
{
	return modem_status == 0 &&
		(modem_unit_id == 0 || modem_unit_id == 2) && protocol_status == 0 &&
		(is_static_ipoe || is_dhcp_ipoe);
}

/*
 * Other WAN modes clear their indexed DNS snapshot only when a checked global
 * MAN DNS snapshot proves one is present. A failed read preserves PPP state.
 */
static inline int
wan_teardown_should_clear_dns_snapshot(int force_clear, int read_status,
				       const char *global_dns,
				       int *clear_dns)
{
	if (!clear_dns)
		return EINVAL;
	*clear_dns = 0;
	if (force_clear) {
		*clear_dns = 1;
		return 0;
	}
	if (read_status != 0)
		return read_status;
	if (!global_dns)
		return EINVAL;
	*clear_dns = strlen(global_dns) > 6;
	return 0;
}

/*
 * A WAN gateway /32 route is removed only when the checked gateway, address
 * and netmask snapshot is complete. On a read error, keep the host route
 * rather than guessing whether it is an off-subnet route installed by WAN-up.
 */
/*
 * Legacy SIOCDELRT supplies an output device and gateway. This repository's
 * Linux 4.4 fib_nh_match() compares that pair only with fib_nh[0], then
 * fib_table_delete() removes the whole alias. Do not use that ioctl to remove
 * one PPP peer from a PPPoE-MWAN multipath default. Unknown enable state also
 * fails closed for PPP links.
 */
static inline int
wan_teardown_legacy_default_route_delete_allowed(int ppp_index,
						 int pppoemwan_read_status,
						 int pppoemwan_enabled)
{
	if (ppp_index < 0)
		return 1;
	return pppoemwan_read_status == 0 && !pppoemwan_enabled;
}
static inline int
wan_teardown_gateway_host_route_required(int gateway_read_status,
					 int address_read_status,
					 int netmask_read_status,
					 int gateway_valid,
					 int address_valid,
					 int netmask_valid,
					 int ppp_index,
					 int gateway_off_subnet)
{
	return gateway_read_status == 0 && address_read_status == 0 &&
		netmask_read_status == 0 && gateway_valid &&
		address_valid && netmask_valid &&
		ppp_index < 0 && gateway_off_subnet;
}

/*
 * Resolve MAN DNS-route policy from values copied in the gateway snapshot.
 * Unknown modem ownership suppresses additions; unknown DNS mode is treated
 * as manual DNS. A failed protocol read cannot enable the PPPoE route path.
 */
static inline int
wan_teardown_man_dns_route_options_resolve(
	int proto_status, int configured_proto,
	int modem_status, int modem_active,
	int dns_mode_status, int dns_mode,
	int *wan_proto, int *is_modem_active, int *is_man_dns_auto)
{
	if (!wan_proto || !is_modem_active || !is_man_dns_auto)
		return EINVAL;

	*wan_proto = 0;
	*is_modem_active = 1;
	*is_man_dns_auto = 0;

	if (proto_status == 0)
		*wan_proto = configured_proto;
	if (modem_status == 0) {
		if (modem_active != 0 && modem_active != 1)
			return EINVAL;
		*is_modem_active = modem_active;
	}
	if (dns_mode_status == 0)
		*is_man_dns_auto = dns_mode > 0;

	return 0;
}

/* Unknown WAN protocol must never trigger optional MAN DNS-route creation. */
static inline int
wan_man_dns_route_add_allowed(int protocol_status, int is_pppoe,
			      int dns_auto, int modem_active)
{
	return protocol_status == 0 && dns_auto && !modem_active && !is_pppoe;
}

/*
 * Resolve cleanup selectors independently from route-add selectors:
 * unknown protocol must not preserve a stale PPPoE value, and unknown modem
 * or DNS ownership permits idempotent removal of stale scoped DNS routes.
 */
static inline int
wan_teardown_man_dns_route_remove_options_resolve(
	int proto_status, int configured_proto,
	int modem_status, int modem_active,
	int dns_mode_status, int dns_auto,
	int *wan_proto, int *is_modem_active, int *is_man_dns_auto)
{
	if (!wan_proto || !is_modem_active || !is_man_dns_auto)
		return EINVAL;

	*wan_proto = 0;
	*is_modem_active = 0;
	*is_man_dns_auto = 1;

	if (proto_status == 0)
		*wan_proto = configured_proto;
	if (modem_status == 0) {
		if (modem_active != 0 && modem_active != 1)
			return EINVAL;
		*is_modem_active = modem_active;
	}
	if (dns_mode_status == 0)
		*is_man_dns_auto = dns_auto != 0;

	return 0;
}

/* On teardown, unknown protocol permits idempotent removal of scoped DNS routes. */
static inline int
wan_man_dns_route_remove_allowed(int protocol_status, int is_pppoe,
				 int dns_auto, int modem_active)
{
	return dns_auto && !modem_active && (protocol_status != 0 || !is_pppoe);
}

/* Preserve an earlier protocol error while all independent teardown steps run. */
static inline int
wan_teardown_first_error_status(int stop_status, int protocol_status,
				int ifdown_status, int callback_status)
{
	if (stop_status != 0)
		return stop_status;
	if (protocol_status != 0)
		return protocol_status;
	if (ifdown_status != 0)
		return ifdown_status;
	return callback_status;
}

/*
 * Select static-route and USB network teardown targets from one checked
 * transport-interface snapshot. A failed read must not silently erase the
 * name and skip cleanup; empty configuration remains a valid no-interface
 * result. Returned USB names borrow the caller's validated snapshot buffer.
 */
static inline int
wan_teardown_select_interfaces(int snapshot_status,
			       const char *management_ifname,
			       const char *transport_ifname,
			       int is_usb_modem, int is_ndis_modem,
			       int *management_uses_transport,
			       const char **usbnet_ifname)
{
	if (!management_uses_transport || !usbnet_ifname)
		return EINVAL;
	*management_uses_transport = 0;
	*usbnet_ifname = NULL;
	if (snapshot_status != 0)
		return snapshot_status;
	if (!management_ifname || !transport_ifname)
		return EINVAL;

	if (transport_ifname[0] &&
	    strcmp(management_ifname, transport_ifname) == 0)
		*management_uses_transport = 1;
	if (is_usb_modem && is_ndis_modem && transport_ifname[0])
		*usbnet_ifname = transport_ifname;
	return 0;
}

struct wan_teardown_interface_ops {
	int (*ifdown)(void *context, const char *ifname);
};

/*
 * Network helpers use both ioctl-style (-1) and errno-valued failures.
 * Any nonzero operation status means the teardown is incomplete.
 */
/*
 * WAN bridge names are optional, but only ENODEV proves a bridge is absent.
 * Socket, permission and transient lookup errors must not be mistaken for an
 * absent bridge or silently skip cleanup.
 *
 * Return 1 when the bridge exists, 0 when it is absent, and -1 when the
 * existence check failed for any other reason.
 */
static inline int
wan_teardown_bridge_lookup_status(int ifindex, int lookup_errno)
{
	if (ifindex > 0)
		return 1;

	return (ifindex < 0 && lookup_errno == ENODEV) ? 0 : -1;
}

static inline int
wan_teardown_status_update(int current_status, int operation_status)
{
	return (operation_status != 0) ? -1 : current_status;
}

/* Keep the initiating teardown error; otherwise report a failed monitor resume. */
static inline int
wan_teardown_abort_status(int operation_status, int resume_status)
{
	if (operation_status != 0)
		return operation_status;
	if (resume_status != 0)
		return resume_status;
	return -1;
}

/* Preserve the first errno while continuing independent teardown operations. */
static inline int
wan_teardown_first_error_errno(int first_errno, int operation_status,
			       int operation_errno)
{
	if (first_errno > 0 || operation_status == 0)
		return first_errno > 0 ? first_errno : 0;
	if (operation_errno > 0)
		return operation_errno;
	if (operation_status > 0)
		return operation_status;
	return EIO;
}

/* Compensating monitor recovery must not overwrite the initiating failure. */
static inline int
wan_teardown_abort_errno(int operation_status, int operation_errno,
			 int resume_status, int resume_errno)
{
	if (operation_status != 0)
		return wan_teardown_first_error_errno(0, operation_status,
						      operation_errno);
	if (resume_status != 0)
		return wan_teardown_first_error_errno(0, resume_status,
						      resume_errno);
	return EIO;
}

/*
 * Attempt every distinct interface even after an earlier failure. Callers
 * must not publish WAN-down state unless the complete teardown succeeds.
 * The manual management interface may be empty when WAN is unconfigured;
 * the canonical WAN interface is always required. USB networking is optional.
 */
static inline int
wan_teardown_ifdown_interfaces(const char *management_ifname,
			       const char *wan_ifname,
			       const char *usbnet_ifname,
			       const struct wan_teardown_interface_ops *ops,
			       void *context)
{
	const char *ifnames[3];
	int i, j, result = 0, operation_status, first_errno = 0;

	if (!wan_ifname || !*wan_ifname || !ops || !ops->ifdown)
		return -1;

	ifnames[0] = management_ifname;
	ifnames[1] = wan_ifname;
	ifnames[2] = usbnet_ifname;

	for (i = 0; i < 3; i++) {
		if (!ifnames[i] || !*ifnames[i])
			continue;
		for (j = 0; j < i; j++) {
			if (ifnames[j] && strcmp(ifnames[j], ifnames[i]) == 0)
				break;
		}
		if (j != i)
			continue;
		errno = 0;
		operation_status = ops->ifdown(context, ifnames[i]);
		if (operation_status != 0) {
			first_errno = wan_teardown_first_error_errno(
				first_errno, operation_status, errno);
			result = -1;
		}
	}

	if (result != 0)
		errno = first_errno > 0 ? first_errno : EIO;
	return result;
}

/*
 * Wired EAPOL and Kabinet authentication are tied to the WAN endpoint. Keep
 * them running until every managed WAN interface is confirmed down; a failed
 * ifdown means at least one endpoint may still be active.
 */
static inline int
wan_teardown_authenticator_stop_allowed(int ifdown_status)
{
	return ifdown_status == 0;
}

/*
 * wpa_cli uses SCRIPT_WPACLI_WAN as its -a event handler. Do not unlink
 * the callback while interface shutdown or EAPOL-pair shutdown is unknown.
 */
static inline int
wan_teardown_wpacli_callback_remove_allowed(int ifdown_status,
					    int eapol_stop_status)
{
	return ifdown_status == 0 && eapol_stop_status == 0;
}

/*
 * Route teardown inside stop_wan_locked() is preliminary. Its Kabinet auth
 * cleanup waits for the later checked all-WAN ifdown; normal lease-down
 * callbacks keep the existing immediate cleanup behavior.
 */
static inline int
wan_teardown_route_authenticator_stop_allowed(int defer_until_ifdown,
					       int auth_required)
{
	return !defer_until_ifdown && auth_required;
}

#endif
