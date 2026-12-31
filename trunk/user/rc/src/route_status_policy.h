/*
 * Aggregate route operation errors without short-circuiting later cleanup.
 */
#ifndef ROUTE_STATUS_POLICY_H
#define ROUTE_STATUS_POLICY_H

#include <errno.h>
static inline int
route_status_accumulate(int current_status, int operation_status)
{
	return current_status ? current_status : operation_status;
}

/* A callback must not report success when its session lock release failed. */
static inline int
route_status_finish(int operation_status, int unlock_status)
{
	return unlock_status ? unlock_status : operation_status;
}

/*
 * SIOCADDRT reports EEXIST when this exact route is already installed.
 * Managed route setup can run at PPP preseed, disconnect and reconnect
 * boundaries, so an identical existing route already satisfies the request.
 * Call this only for add operations; missing-route delete errors stay visible.
 */
static inline int
route_status_idempotent_add(int operation_status)
{
	return operation_status == EEXIST ? 0 : operation_status;
}

/* Demand PPP is ready for traffic only after its complete preset route set. */
/* SIOCDELRT reports ESRCH when the requested route is already absent. */
static inline int
route_status_idempotent_delete(int operation_status)
{
	return operation_status == ESRCH ? 0 : operation_status;
}

/* Never infer subnet ownership from malformed or missing IPv4 state. */
static inline int
route_status_gateway_host_route_required(int gateway_valid,
					 int address_valid,
					 int netmask_valid,
					 int gateway_off_subnet)
{
	return gateway_valid && address_valid && netmask_valid &&
		gateway_off_subnet;
}

/* WAN host routes are only needed on non-PPP interfaces. */
static inline int
route_status_wan_gateway_host_route_required(int gateway_valid,
					     int address_valid,
					     int netmask_valid,
					     int ppp_index,
					     int gateway_off_subnet)
{
	return ppp_index < 0 &&
		route_status_gateway_host_route_required(
			gateway_valid, address_valid, netmask_valid,
			gateway_off_subnet);
}

/* An unreadable selector or failed WAN start must not launch the L2TP server. */
static inline int
route_status_l2tp_server_start_requested(int selector_status, int enabled)
{
	return selector_status == 0 && enabled;
}

/* Gate remote-facing L2TP on verified WAN route readiness, not diagnostics. */
static inline int
route_status_l2tp_server_start_allowed(int remote_service_status,
                                       int selector_status, int enabled)
{
	return remote_service_status == 0 &&
		route_status_l2tp_server_start_requested(selector_status, enabled);
}

/* Keep WAN/config failures first; xl2tpd uses 1 as an already-running success. */
static inline int
route_status_l2tp_server_start_result(int wan_status, int selector_status,
				      int daemon_status)
{
	int status = route_status_accumulate(wan_status, selector_status);

	if (status == 0 && daemon_status < 0)
		status = daemon_status;
	return status;
}


/* Preserve the errno belonging to the first negative WAN/L2TP startup stage. */
static inline int
route_status_l2tp_server_start_failure_errno(int result_status,
					     int wan_status, int wan_errno,
					     int selector_status, int selector_errno,
					     int daemon_status, int daemon_errno)
{
	if (result_status >= 0)
		return 0;
	if (wan_status < 0)
		return wan_errno > 0 ? wan_errno : EIO;
	if (selector_status < 0)
		return selector_errno > 0 ? selector_errno : EIO;
	if (daemon_status < 0)
		return daemon_errno > 0 ? daemon_errno : EIO;
	return EIO;
}

static inline int
route_status_demand_ready(int route_status)
{
	return route_status == 0;
}
/* Static IPoE's per-unit error marker follows the core route phase only. */
static inline int
route_status_static_wan_error(int configuration_error, int route_status)
{
	return configuration_error != 0 || route_status != 0;
}

/* Optional post-route service failures must not suppress UPnP on a ready WAN. */
static inline int
route_status_static_wan_upnp_start_allowed(int configuration_error, int route_status)
{
	return !route_status_static_wan_error(configuration_error, route_status);
}

/*
 * A legacy empty WAN interface is a successful startup no-op, not proof of
 * WAN readiness. Keep aggregate startup status unchanged while failing closed
 * for remote-facing listeners when no configured interface was validated.
 */
static inline int
route_status_wan_remote_service_status(int wan_start_status,
                                       int wan_interface_configured)
{
	if (wan_start_status != 0)
		return wan_start_status;
	return wan_interface_configured ? 0 : ENODEV;
}

/*
 * Static IPoE remote listeners need a verified IPv4 configuration and core
 * route phase. pre_route_status is reserved for mandatory prerequisites only;
 * it must not be copied from the aggregate WAN diagnostic status, which also
 * contains best-effort IPTV/NAT, conntrack, IGMP and monitor operations.
 * start_wan() still returns those diagnostics so PID 1 can report DEGRADED
 * readiness independently of an otherwise usable IPv4 route.
 */
static inline int
route_status_static_wan_remote_service_status(int pre_route_status,
                                               int configuration_error,
                                               int route_status)
{
	int status = pre_route_status;

	if (configuration_error && status == 0)
		status = EIO;
	return route_status_accumulate(status, route_status);
}

/*
 * Dynamic IPoE starts udhcpc in the background before a lease is available.
 * Once the configured interface, firewall and EAPOL prerequisites have passed,
 * a verified DHCP-client launch is sufficient for deferred WAN listener
 * startup. Do not copy aggregate WAN diagnostics here: best-effort IPTV, NAT,
 * resolver, conntrack, IGMP and monitor failures do not invalidate this path.
 */
static inline int
route_status_dynamic_wan_remote_service_status(int wan_interface_configured,
                                               int wan_error,
                                               int dhcp_client_status)
{
	if (!wan_interface_configured)
		return ENODEV;
	if (dhcp_client_status != 0)
		return dhcp_client_status;
	return wan_error ? EIO : 0;
}

/*
 * PPPoE-MWAN owns the shared main-table default route. The per-peer PPP
 * teardown callback must not recreate a legacy default through a link that
 * has already gone down; an unreadable enable setting is fail-closed too.
 */
static inline int
route_status_legacy_ppp_default_route_add_allowed(int pppoemwan_read_status,
						   int pppoemwan_enabled)
{
	return pppoemwan_read_status == 0 && !pppoemwan_enabled;
}

#endif
