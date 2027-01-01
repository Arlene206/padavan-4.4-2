#ifndef DHCP_WAN_ROUTE_TRANSITION_POLICY_H
#define DHCP_WAN_ROUTE_TRANSITION_POLICY_H

#include <errno.h>
#include <string.h>
#include "dhcp_lease_policy.h"
#include "service_start_status.h"

typedef int (*dhcp_wan_route_transition_operation)(void *context);
typedef int (*dhcp_wan_route_snapshot_restore_operation)(
	void *context, const char *prefix, const char *routes,
	const char *routes_rfc, const char *routes_ms);

/*
 * Replay the immutable route strings captured before a lease transition.
 * The live NVRAM tuple may be only partially restored after a transaction
 * failure, so rollback must not re-read route strings from NVRAM.
 */
static inline int
dhcp_wan_route_transition_restore_dhcp_snapshot(
	const char *prefix, const char *routes, const char *routes_rfc,
	const char *routes_ms,
	dhcp_wan_route_snapshot_restore_operation restore, void *context)
{
	if (!prefix || !routes || !routes_rfc || !routes_ms ||
	    !restore || !context)
		return EINVAL;
	return restore(context, prefix, routes, routes_rfc, routes_ms);
}


struct dhcp_wan_route_transition_ops {
	dhcp_wan_route_transition_operation delete_host_route;
	dhcp_wan_route_transition_operation delete_default_route;
	dhcp_wan_route_transition_operation delete_dhcp_routes;
	dhcp_wan_route_transition_operation restore_old_address;
	dhcp_wan_route_transition_operation restore_old_routes;
};

/*
 * Previous lease metadata may contain inet_aton() aliases from earlier
 * firmware. Accept them only for route teardown/rollback, while continuing
 * to reject malformed, loopback, multicast and reserved gateway addresses.
 */
static inline int
dhcp_wan_route_transition_old_gateway_is_valid(const char *gateway)
{
	return wan_ipv4_legacy_literal_is_usable_unicast(gateway);
}

/*
 * RFC3442 permits 0.0.0.0 as an on-link next hop. The IPTV callback installs
 * that exact sentinel as a direct default route, so its teardown/rollback must
 * recognize it without weakening persisted-gateway checks for normal WAN.
 */
static inline int
dhcp_wan_route_transition_old_gateway_is_valid_or_direct(const char *gateway)
{
	return (gateway && strcmp(gateway, "0.0.0.0") == 0) ||
		dhcp_wan_route_transition_old_gateway_is_valid(gateway);
}

/*
 * A persisted empty gateway means that no legacy default was installed.
 * The exact 0.0.0.0 sentinel is also valid for DHCP classless direct defaults,
 * whose routes are removed through the owner manifest. Reject every other
 * malformed non-empty value: silently skipping its legacy route and clearing
 * the snapshot would destroy the only information available for safe retry.
 */
static inline int
dhcp_wan_route_transition_old_gateway_snapshot_status(
	const char *gateway, int allow_direct)
{
	if (!gateway || (allow_direct != 0 && allow_direct != 1))
		return EINVAL;
	if (!gateway[0])
		return 0;
	if (allow_direct && strcmp(gateway, "0.0.0.0") == 0)
		return 0;
	return dhcp_wan_route_transition_old_gateway_is_valid(gateway) ?
		0 : EINVAL;
}

/*
 * A usable MAN unicast gateway may also own a host route and DNS host routes.
 * They can be removed only when the same persisted address/netmask tuple
 * that authorized their installation is still available. Empty/direct
 * gateways do not use that legacy gateway-route path; their DHCP default
 * remains owned by the route manifest.
 */
static inline int
dhcp_wan_route_transition_man_gateway_snapshot_status(
	const char *gateway, int allow_direct,
	int address_is_valid, int netmask_is_valid)
{
	int status;

	if ((address_is_valid != 0 && address_is_valid != 1) ||
	    (netmask_is_valid != 0 && netmask_is_valid != 1))
		return EINVAL;
	status = dhcp_wan_route_transition_old_gateway_snapshot_status(
		gateway, allow_direct);
	if (status != 0 || !gateway[0] ||
	    (allow_direct && strcmp(gateway, "0.0.0.0") == 0))
		return status;
	return address_is_valid && netmask_is_valid ? 0 : EINVAL;
}

/*
 * ZeroConf must not replace a previous DHCP lease tuple while its gateway,
 * DNS host routes or DHCP route inventory may still own kernel routes. A
 * failed DHCP teardown leaves this metadata as the only retry identity; make
 * the next address transition stop before touching the interface.
 */
static inline int
dhcp_wan_route_transition_zero_conf_previous_state_status(
	const char *gateway, const char *dns, const char *routes,
	const char *routes_ms, const char *routes_rfc)
{
	if (!gateway || !dns || !routes || !routes_ms || !routes_rfc)
		return EINVAL;
	if (gateway[0] || dns[0] || routes[0] || routes_ms[0] || routes_rfc[0])
		return EBUSY;
	return 0;
}

/*
 * A direct classless /0 is installed only through the DHCP route manifest:
 * the gateway helper intentionally does not add a second default for the
 * exact 0.0.0.0 next-hop sentinel. Do not delete or recreate that absent
 * legacy route during transition rollback.
 *
 * A unicast classless /0 may coexist with a separate legacy gateway default
 * at the interface metric (WAN/MAN/IPTV). That route differs from the metric-0
 * manifest entry and must retain its normal delete/restore lifecycle.
 */
static inline int
dhcp_wan_route_transition_old_default_is_manifest_direct(
	const char *old_gateway, const char *routes_rfc, const char *routes_ms)
{
	const char *routes;
	char classless_gateway[INET_ADDRSTRLEN];

	if (!old_gateway || strcmp(old_gateway, "0.0.0.0") != 0)
		return 0;
	/* Match control_dhcp_routes(): non-empty RFC3442 takes precedence. */
	routes = (routes_rfc && routes_rfc[0]) ? routes_rfc :
		((routes_ms && routes_ms[0]) ? routes_ms : NULL);
	if (!routes ||
	    dhcp_lease_classless_default_gateway(
		    routes, classless_gateway, sizeof(classless_gateway)) != 0)
		return 0;
	return strcmp(classless_gateway, "0.0.0.0") == 0;
}


/*
 * Restore the old interface address and its route inventory. Both independent
 * recovery operations are attempted and the first error is retained.
 */
static inline int
dhcp_wan_route_transition_restore_old(
	const struct dhcp_wan_route_transition_ops *ops, void *context,
	int *rollback_status)
{
	int status = 0, operation_status;

	if (rollback_status)
		*rollback_status = 0;
	if (!ops || !ops->restore_old_address || !ops->restore_old_routes)
		return EINVAL;

	operation_status = ops->restore_old_address(context);
	if (operation_status != 0)
		status = operation_status;
	operation_status = ops->restore_old_routes(context);
	if (operation_status != 0 && status == 0)
		status = operation_status;
	if (rollback_status)
		*rollback_status = status;
	return status;
}

/*
 * Abort a lease transition after its NVRAM snapshot failed. Keep the snapshot
 * error primary while attempting both network rollback operations.
 */
static inline int
dhcp_wan_route_transition_abort_snapshot(
	int snapshot_status, const struct dhcp_wan_route_transition_ops *ops,
	void *context, int *rollback_status)
{
	if (rollback_status)
		*rollback_status = 0;
	if (snapshot_status == 0)
		return 0;
	(void)dhcp_wan_route_transition_restore_old(ops, context,
						    rollback_status);
	return snapshot_status;
}

/* Only a successful delete confirms that this transition removed a route.
 * ESRCH is acceptable for idempotent teardown, but must not trigger a route
 * add during rollback when the route was already absent.
 */
static inline int
dhcp_wan_route_transition_delete_removed(int operation_status)
{
	return operation_status == 0;
}

/*
 * Remove the previous lease's route inventory before publishing a replacement.
 * Every requested delete is attempted. A failed delete causes the old address
 * and route inventory to be restored; rollback attempts are never short-cut.
 * ESRCH is harmless for deletes because the requested route is already absent.
 */
static inline int
dhcp_wan_route_transition_apply(int remove_host_route,
				int remove_default_route,
				int remove_dhcp_routes,
				const struct dhcp_wan_route_transition_ops *ops,
				void *context, int *rollback_status)
{
	int status = 0, rollback = 0, operation_status;

	if (rollback_status)
		*rollback_status = 0;
	if ((remove_host_route != 0 && remove_host_route != 1) ||
	    (remove_default_route != 0 && remove_default_route != 1) ||
	    (remove_dhcp_routes != 0 && remove_dhcp_routes != 1) ||
	    !ops || !ops->restore_old_address || !ops->restore_old_routes ||
	    (remove_host_route && !ops->delete_host_route) ||
	    (remove_default_route && !ops->delete_default_route) ||
	    (remove_dhcp_routes && !ops->delete_dhcp_routes))
		return EINVAL;

	if (remove_host_route) {
		operation_status = ops->delete_host_route(context);
		if (!dhcp_lease_route_delete_is_ok(operation_status))
			status = operation_status;
	}
	if (remove_default_route) {
		operation_status = ops->delete_default_route(context);
		if (!dhcp_lease_route_delete_is_ok(operation_status) && !status)
			status = operation_status;
	}
	if (remove_dhcp_routes) {
		operation_status = ops->delete_dhcp_routes(context);
		if (!dhcp_lease_route_delete_is_ok(operation_status) && !status)
			status = operation_status;
	}
	if (status == 0)
		return 0;

	/* Restore both parts of the old lease even if the first rollback fails. */
	rollback = dhcp_wan_route_transition_restore_old(
		ops, context, rollback_status);
	if (rollback_status)
		*rollback_status = rollback;

	return status;
}

/* Ancillary service startup must not make a successfully configured DHCP
 * address/route tuple look like a rejected DHCP ACK to udhcpc. */
static inline int
dhcp_bound_callback_status(int route_setup_status, int mtu_status)
{
	if (route_setup_status != 0)
		return route_setup_status;
	return mtu_status;
}

static inline int
dhcp_bound_callback_errno(int route_setup_status, int route_setup_errno,
			  int mtu_status, int mtu_errno,
			  int publish_status, int publish_errno)
{
	if (route_setup_status != 0)
		return rc_service_start_status_errno(
			route_setup_status, route_setup_errno);
	if (mtu_status != 0)
		return rc_service_start_status_errno(mtu_status, mtu_errno);
	return rc_service_start_status_errno(publish_status, publish_errno);
}

static inline int
dhcp_wan_route_setup_retry_required(int route_setup_status)
{
	return route_setup_status != 0;
}

/* Retry the complete lease application after address/lease failure as well
 * as route failure, even if the DHCP server renews an unchanged tuple. */
static inline int
dhcp_wan_bound_retry_required(int lease_error, int route_setup_status,
			      int mtu_setup_status)
{
	return lease_error != 0 ||
		dhcp_wan_route_setup_retry_required(route_setup_status) ||
		mtu_setup_status != 0;
}

/*
 * Preserve a conflicting RENEW only when the prior lease is proven safe.
 * previous_overlaps_lan is tri-state: only 0 means a valid old tuple was
 * checked and did not overlap. A positive value or UNKNOWN (-1) must take
 * the full BOUND path so an unsafe or unverifiable live address is not kept.
 */
static inline int
dhcp_wan_bound_overlap_is_rejected_renewal(int overlaps_lan, int is_renew_mode,
					  int previous_overlaps_lan)
{
	return overlaps_lan != 0 && is_renew_mode != 0 &&
		previous_overlaps_lan == 0;
}

/* Never convert an unreadable previous status field to the healthy value 0.
 * A complete checked tuple is required before renewal can skip a full rebind. */
static inline int
dhcp_wan_bound_retry_decide(int lease_read_status, int route_read_status,
			    int mtu_read_status, int lease_error,
			    int route_setup_status, int mtu_setup_status,
			    int *retry_required)
{
	if (!retry_required)
		return EINVAL;
	*retry_required = 0;
	if (lease_read_status != 0)
		return lease_read_status;
	if (route_read_status != 0)
		return route_read_status;
	if (mtu_read_status != 0)
		return mtu_read_status;

	*retry_required = dhcp_wan_bound_retry_required(
		lease_error, route_setup_status, mtu_setup_status);
	return 0;
}


enum {
	DHCP_WAN_RETRY_MARKER_LEASE = 0,
	DHCP_WAN_RETRY_MARKER_ROUTE,
	DHCP_WAN_RETRY_MARKER_MTU,
	DHCP_WAN_RETRY_MARKER_COUNT
};

typedef int (*dhcp_wan_retry_marker_writer)(void *context,
					   unsigned int marker, int value);

/*
 * Publish all three retry indicators. If any write fails, best-effort latch
 * every indicator nonzero so a later unchanged DHCP ACK cannot mistake a
 * partially published retry tuple for a healthy lease. The caller still
 * returns the original publication error to udhcpc.
 */
static inline int
dhcp_wan_bound_retry_markers_publish(
	int lease_error, int route_error, int mtu_error,
	dhcp_wan_retry_marker_writer writer, void *context)
{
	const int values[DHCP_WAN_RETRY_MARKER_COUNT] = {
		lease_error, route_error, mtu_error
	};
	unsigned int marker;
	int status, first_status = 0;

	if (!writer)
		return EINVAL;

	for (marker = 0; marker < DHCP_WAN_RETRY_MARKER_COUNT; ++marker) {
		status = writer(context, marker, values[marker]);
		if (status != 0 && first_status == 0)
			first_status = status;
	}

	if (first_status != 0) {
		for (marker = 0; marker < DHCP_WAN_RETRY_MARKER_COUNT; ++marker)
			(void)writer(context, marker, 1);
	}

	return first_status;
}

/*
 * Before changing an accepted lease, mark every retry dimension pending.
 * If any marker cannot be published, the caller must abort before network
 * mutations; otherwise a later unchanged RENEW could skip incomplete work.
 */
static inline int
dhcp_wan_bound_retry_markers_prepare(
	dhcp_wan_retry_marker_writer writer, void *context)
{
	return dhcp_wan_bound_retry_markers_publish(1, 1, 1, writer, context);
}

#endif /* DHCP_WAN_ROUTE_TRANSITION_POLICY_H */
