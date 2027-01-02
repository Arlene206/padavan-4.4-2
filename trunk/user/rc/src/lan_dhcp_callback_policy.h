#ifndef PADAVAN_LAN_DHCP_CALLBACK_POLICY_H
#define PADAVAN_LAN_DHCP_CALLBACK_POLICY_H

#include <errno.h>
#include <string.h>

#include "dhcp_lease_policy.h"

/* Four runtime identity keys are published as one compensatable tuple. */
#define LAN_DHCP_STATUS_METADATA_COUNT 4

static inline void
lan_dhcp_status_metadata_prepare(
	struct dhcp_lease_nvram_value values[LAN_DHCP_STATUS_METADATA_COUNT],
	const char *address, const char *netmask, const char *domain,
	const char *gateway, const char *previous_address,
	const char *previous_netmask, const char *previous_domain,
	const char *previous_gateway)
{
	values[0].name = "lan_ipaddr_t";
	values[0].value = address;
	values[0].previous_value = previous_address;
	values[1].name = "lan_netmask_t";
	values[1].value = netmask;
	values[1].previous_value = previous_netmask;
	values[2].name = "lan_domain_t";
	values[2].value = domain;
	values[2].previous_value = previous_domain;
	values[3].name = "lan_gateway_t";
	values[3].value = gateway;
	values[3].previous_value = previous_gateway;
}

/*
 * The LAN route-owner manifest removes classless routes before the legacy
 * gateway cleanup runs. A direct classless /0 may still be installed because
 * another owner references it; never raw-delete its 0.0.0.0 next-hop tuple.
 *
 * Keep the legacy IPv4 validity result supplied by the caller so deconfig can
 * still clean up older firmware's inet_aton()-accepted gateway spellings.
 */
static inline int
lan_dhcp_deconfig_legacy_gateway_delete_required(const char *gateway,
						 int legacy_ipv4_valid)
{
	if (!legacy_ipv4_valid || !gateway || !gateway[0])
		return 0;
	return strcmp(gateway, "0.0.0.0") != 0;
}

/*
 * DECONFIG_PENDING may retry after the static tuple has been committed but
 * update_hosts_ap() failed. In that state lan_gateway_t already contains the
 * static gateway; deleting it as an old DHCP gateway would tear down the
 * restored default route on every retry. Require the complete static tuple
 * and empty DHCP-only fields before recognizing this post-commit state.
 */
static inline int
lan_dhcp_deconfig_metadata_is_static(
	const char *static_address, const char *static_netmask,
	const char *static_gateway, const char *static_domain,
	const char *lease_address, const char *lease_netmask,
	const char *lease_gateway, const char *lease_domain,
	const char *lease_dns, const char *lease_wins, const char *lease_duration,
	const char *legacy_routes, const char *rfc_routes, const char *ms_routes)
{
	return dhcp_lease_ipv4_gateway_is_valid(static_gateway) &&
		static_address && lease_address &&
		strcmp(static_address, lease_address) == 0 &&
		static_netmask && lease_netmask &&
		strcmp(static_netmask, lease_netmask) == 0 &&
		static_gateway && lease_gateway &&
		strcmp(static_gateway, lease_gateway) == 0 &&
		static_domain && lease_domain &&
		strcmp(static_domain, lease_domain) == 0 &&
		lease_dns && !lease_dns[0] &&
		lease_wins && !lease_wins[0] &&
		lease_duration && !lease_duration[0] &&
		legacy_routes && !legacy_routes[0] &&
		rfc_routes && !rfc_routes[0] &&
		ms_routes && !ms_routes[0];
}

/* Static LAN values are passed to legacy ifconfig(); require a usable host
 * address in the configured subnet before any interface mutation. */
static inline int
lan_dhcp_static_interface_tuple_is_valid(const char *address,
                                         const char *netmask)
{
	return dhcp_lease_ipv4_host_is_valid(address, netmask);
}

/* The static LAN identity and DHCP-only options form one deconfig commit. */
#define LAN_DHCP_DECONFIG_METADATA_COUNT 10

static inline void
lan_dhcp_deconfig_metadata_prepare(
	struct dhcp_lease_nvram_value values[LAN_DHCP_DECONFIG_METADATA_COUNT],
	const char *address, const char *netmask, const char *gateway,
	const char *domain, const char *previous_address,
	const char *previous_netmask, const char *previous_gateway,
	const char *previous_domain, const char *previous_dns,
	const char *previous_wins, const char *previous_lease,
	const char *previous_routes, const char *previous_routes_rfc,
	const char *previous_routes_ms)
{
	values[0].name = "lan_ipaddr_t";
	values[0].value = address;
	values[0].previous_value = previous_address;
	values[1].name = "lan_netmask_t";
	values[1].value = netmask;
	values[1].previous_value = previous_netmask;
	values[2].name = "lan_gateway_t";
	values[2].value = gateway;
	values[2].previous_value = previous_gateway;
	values[3].name = "lan_domain_t";
	values[3].value = domain;
	values[3].previous_value = previous_domain;
	values[4].name = "lan_dns_t";
	values[4].value = "";
	values[4].previous_value = previous_dns;
	values[5].name = "lan_wins_t";
	values[5].value = "";
	values[5].previous_value = previous_wins;
	values[6].name = "lan_lease_t";
	values[6].value = "";
	values[6].previous_value = previous_lease;
	values[7].name = "lanv_routes";
	values[7].value = "";
	values[7].previous_value = previous_routes;
	values[8].name = "lanv_routes_rfc";
	values[8].value = "";
	values[8].previous_value = previous_routes_rfc;
	values[9].name = "lanv_routes_ms";
	values[9].value = "";
	values[9].previous_value = previous_routes_ms;
}

/*
 * udhcpc exports the normalized lease timer value to event scripts. A missing
 * option is not exported, so retain BusyBox's one-hour fallback here. Any
 * present value must already satisfy the exact client-side lease bounds.
 */
#define LAN_DHCP_DEFAULT_LEASE_SECONDS DHCP_LEASE_DEFAULT_DURATION_SECONDS
#define LAN_DHCP_MIN_LEASE_SECONDS DHCP_LEASE_MIN_DURATION_SECONDS
#define LAN_DHCP_MAX_LEASE_SECONDS DHCP_LEASE_MAX_DURATION_SECONDS

static inline int
lan_dhcp_effective_lease_seconds(const char *option,
				 unsigned int *lease_seconds)
{
	return dhcp_lease_effective_duration_seconds(option, lease_seconds);
}

/*
 * BusyBox commits its internal DHCP lease only when the bound/renew script
 * exits successfully. The address, route, resolver and NVRAM transaction
 * has already committed before ancillary host, watchdog, Internet-monitor,
 * IAPP and networkmap refreshes run. Failures of those optional follow-up
 * operations are logged by the caller, but must not make BusyBox retain an old
 * lease while the router uses the new one.
 */
/*
 * Refresh after a changed/new lease, on every AP renewal, or whenever a
 * previous hostname-file publication failed. Router mode needs the durable
 * marker because an unchanged renewal otherwise skips the file refresh.
 */
static inline int
lan_dhcp_hosts_refresh_required(int lease_changed, int is_renew,
				int is_ap_mode, int retry_pending)
{
	return lease_changed || !is_renew || is_ap_mode || retry_pending;
}

/*
 * The queue marker is authoritative when readable. A volatile NVRAM fallback
 * protects retries when the notification directory cannot be updated; any
 * unreadable or malformed state is conservatively treated as pending.
 */
#define LAN_DHCP_HOSTS_RETRY_NVRAM_KEY "lan_hosts_publish_retry"

static inline int
lan_dhcp_hosts_retry_required(int probe_status, int fallback_read_status,
			      const char *fallback_value)
{
	if (probe_status != 0 || fallback_read_status < 0 ||
	    fallback_read_status > 1)
		return 1;
	if (fallback_read_status == 0)
		return 0;
	return !fallback_value || strcmp(fallback_value, "0") != 0;
}

static inline int
lan_dhcp_hosts_retry_fallback_update_status(int api_status, int saved_errno)
{
	if (api_status == 0)
		return 0;
	return api_status > 0 ? api_status :
		(saved_errno > 0 ? saved_errno : EIO);
}

typedef int (*lan_dhcp_hosts_publish_operation_fn)(void *context);
typedef int (*lan_dhcp_hosts_retry_marker_operation_fn)(void *context,
							int retry_pending);

/*
 * Latch both retry records before replacing host files. This closes the
 * callback-exit window and makes either record sufficient for a later
 * unchanged router renewal. Clear both only after a successful publication;
 * on failure, reassert both and preserve the publication error.
 */
static inline int
lan_dhcp_hosts_publish_with_retry_markers(
	lan_dhcp_hosts_publish_operation_fn publish_operation,
	lan_dhcp_hosts_retry_marker_operation_fn queue_marker_operation,
	lan_dhcp_hosts_retry_marker_operation_fn fallback_marker_operation,
	void *context, int *marker_status)
{
	int publish_status, publish_errno, operation_status;
	int operation_errno, operation_code, first_marker_status = 0;

	if (marker_status)
		*marker_status = 0;
	if (!publish_operation || !queue_marker_operation ||
	    !fallback_marker_operation) {
		if (marker_status)
			*marker_status = EINVAL;
		errno = EINVAL;
		return EINVAL;
	}

	/*
	 * Pre-latch both independent records before filesystem publication.
	 * Either durable record is sufficient, but if both fail there is no
	 * recovery signal after a process exit during a partial host-file update.
	 */
	errno = 0;
	operation_status = queue_marker_operation(context, 1);
	operation_errno = errno;
	{
		int queue_latch_error = lan_dhcp_hosts_retry_fallback_update_status(
			operation_status, operation_errno);
		int fallback_latch_status, fallback_latch_errno;
		int fallback_latch_error;

		errno = 0;
		fallback_latch_status = fallback_marker_operation(context, 1);
		fallback_latch_errno = errno;
		fallback_latch_error = lan_dhcp_hosts_retry_fallback_update_status(
			fallback_latch_status, fallback_latch_errno);

		if (operation_status != 0 && fallback_latch_status != 0) {
			first_marker_status = queue_latch_error ?
				queue_latch_error : fallback_latch_error;
			if (marker_status)
				*marker_status = first_marker_status;
			errno = first_marker_status;
			return first_marker_status;
		}
	}

	errno = 0;
	publish_status = publish_operation(context);
	publish_errno = errno;

	/* A successful publication clears; a failed one leaves both latched. */
	errno = 0;
	operation_status = queue_marker_operation(context, publish_status != 0);
	operation_errno = errno;
	if (operation_status != 0) {
		operation_code = operation_status > 0 ? operation_status :
			(operation_errno > 0 ? operation_errno : EIO);
		first_marker_status = operation_code;
	}

	errno = 0;
	operation_status = fallback_marker_operation(context, publish_status != 0);
	operation_errno = errno;
	if (operation_status != 0 && first_marker_status == 0) {
		operation_code = operation_status > 0 ? operation_status :
			(operation_errno > 0 ? operation_errno : EIO);
		first_marker_status = operation_code;
	}

	if (marker_status)
		*marker_status = first_marker_status;
	if (publish_status != 0) {
		errno = publish_errno > 0 ? publish_errno :
			(publish_status > 0 ? publish_status : EIO);
		return publish_status;
	}
	errno = first_marker_status;
	return 0;
}

/* Re-scan on initial BOUND and whenever RENEW changes the LAN subnet. */
static inline int
lan_dhcp_networkmap_refresh_required(int address_changed, int is_renew)
{
	return address_changed || !is_renew;
}

#define LAN_DHCP_NETWORKMAP_RETRY_NVRAM_KEY "lan_networkmap_retry"

/* Either independently maintained retry record is enough to requeue work. */
static inline int
lan_dhcp_retry_records_pending(int probe_status, int fallback_read_status,
			       const char *fallback_value)
{
	if (probe_status != 0 || fallback_read_status < 0 ||
	    fallback_read_status > 1)
		return 1;
	if (fallback_read_status == 0)
		return 0;
	return !fallback_value || strcmp(fallback_value, "0") != 0;
}

static inline int
lan_dhcp_networkmap_retry_required(int probe_status,
				   int fallback_read_status,
				   const char *fallback_value)
{
	return lan_dhcp_retry_records_pending(
		probe_status, fallback_read_status, fallback_value);
}

/* Retry a previously failed scan request even when this lease is unchanged. */
static inline int
lan_dhcp_networkmap_request_required(int address_changed, int is_renew,
				     int retry_pending)
{
	return retry_pending ||
		lan_dhcp_networkmap_refresh_required(address_changed, is_renew);
}

/*
 * The queue marker is primary; a temporary NVRAM bit preserves the retry
 * intent if marker creation/cleanup fails. An unreadable or malformed source
 * is conservatively pending, while a positively absent NVRAM key is clear.
 */
#define LAN_DHCP_IAPP_RESTART_RETRY_NVRAM_KEY "lan_iapp_restart_retry"

static inline int
lan_dhcp_iapp_restart_retry_required(int probe_status,
				     int fallback_read_status,
				     const char *fallback_value)
{
	return lan_dhcp_retry_records_pending(
		probe_status, fallback_read_status, fallback_value);
}

static inline int
lan_dhcp_retry_fallback_update_status(int api_status,
						   int saved_errno)
{
	if (api_status == 0)
		return 0;
	return api_status > 0 ? api_status :
		(saved_errno > 0 ? saved_errno : EIO);
}

typedef int (*lan_dhcp_retry_marker_operation_fn)(void *context,
							 int retry_pending);

static inline int
lan_dhcp_retry_markers_update_with_ops(
	int restart_status,
	lan_dhcp_retry_marker_operation_fn queue_marker_operation,
	lan_dhcp_retry_marker_operation_fn fallback_marker_operation,
	void *context, int *marker_status)
{
	int queue_status, queue_errno, fallback_status, fallback_errno;
	int queue_error, fallback_error, first_error = 0;
	int retry_pending = restart_status != 0;

	if (marker_status)
		*marker_status = 0;
	if (!queue_marker_operation || !fallback_marker_operation) {
		if (marker_status)
			*marker_status = EINVAL;
		errno = EINVAL;
		return EINVAL;
	}

	errno = 0;
	queue_status = queue_marker_operation(context, retry_pending);
	queue_errno = errno;
	queue_error = lan_dhcp_retry_fallback_update_status(
		queue_status, queue_errno);

	errno = 0;
	fallback_status = fallback_marker_operation(context, retry_pending);
	fallback_errno = errno;
	fallback_error = lan_dhcp_retry_fallback_update_status(
		fallback_status, fallback_errno);

	if (queue_error != 0)
		first_error = queue_error;
	else if (fallback_error != 0)
		first_error = fallback_error;

	if (marker_status)
		*marker_status = first_error;
	errno = first_error;
	return first_error;
}

/* Retain the established BOUND/changed-lease restart and include retries. */
static inline int
lan_dhcp_iapp_restart_required(int lease_changed, int routes_changed,
			       int is_renew, int retry_pending)
{
	return retry_pending || lease_changed || routes_changed || !is_renew;
}

/*
 * Use a separate retry marker rather than the event's incomplete marker:
 * PID 1 removes the latter when an in-flight event completes, so reusing it
 * can lose a later failed enqueue. The dedicated marker is cleared only after
 * a subsequent notification is accepted.
 */
#define LAN_DHCP_NETWORKMAP_RETRY_MARKER "lan_dhcp_networkmap_retry"
#define LAN_DHCP_HOSTS_RETRY_MARKER "lan_dhcp_hosts_retry"
#define LAN_DHCP_IAPP_RESTART_RETRY_MARKER "lan_dhcp_iapp_restart_retry"

typedef int (*lan_dhcp_networkmap_retry_operation_fn)(void *context);

static inline int
lan_dhcp_networkmap_retry_marker_update_with_ops(
	int queue_status,
	lan_dhcp_networkmap_retry_operation_fn lock_operation,
	lan_dhcp_networkmap_retry_operation_fn marker_create_operation,
	lan_dhcp_networkmap_retry_operation_fn marker_clear_operation,
	lan_dhcp_networkmap_retry_operation_fn unlock_operation,
	void *context)
{
	int status, marker_errno, saved_errno, unlock_status;

	if (!lock_operation || !marker_create_operation ||
	    !marker_clear_operation || !unlock_operation) {
		errno = EINVAL;
		return EINVAL;
	}

	errno = 0;
	status = lock_operation(context);
	if (status != 0) {
		saved_errno = status > 0 ? status : (errno > 0 ? errno : EIO);
		errno = saved_errno;
		return saved_errno;
	}

	errno = 0;
	status = queue_status == 0 ?
		marker_clear_operation(context) :
		marker_create_operation(context);
	marker_errno = errno;
	errno = 0;
	unlock_status = unlock_operation(context);

	if (status != 0) {
		saved_errno = status > 0 ? status :
			(marker_errno > 0 ? marker_errno : EIO);
		errno = saved_errno;
		return saved_errno;
	}
	if (unlock_status != 0) {
		saved_errno = unlock_status > 0 ? unlock_status :
			(errno > 0 ? errno : EIO);
		errno = saved_errno;
		return saved_errno;
	}

	errno = 0;
	return 0;
}

static inline int
lan_dhcp_bound_callback_status(int transaction_status, int ancillary_status)
{
	(void)ancillary_status;
	return transaction_status;
}

/*
 * AP LAN must distinguish a disabled DHCP client from an unreadable protocol
 * selector. On read failure neither DHCP nor manual/static setup is safe.
 */
/*
 * A LAN udhcpc process can survive briefly across an AP/router or AP DHCP
 * protocol change. Only the current bridged + DHCP-enabled configuration may
 * accept BOUND/RENEW; DECONFIG is deliberately exempt so the old lease can be
 * removed during the transition.
 */
static inline int
lan_dhcp_bound_callback_mode_status(const char *route_mode,
				    const char *lan_proto)
{
	if (!route_mode || !lan_proto)
		return EINVAL;
	if (strcmp(route_mode, "IP_Bridged") != 0 ||
	    strcmp(lan_proto, "1") != 0)
		return ENODEV;
	return 0;
}

/*
 * AP LAN must distinguish a disabled DHCP client from an unreadable protocol
 * selector. On read failure neither DHCP nor manual/static setup is safe.
 */
static inline int
lan_dhcp_ap_mode_resolve(int read_status, int matches, int *use_dhcp)
{
	if (!use_dhcp)
		return EINVAL;
	*use_dhcp = 0;
	if (read_status != 0)
		return read_status;
	*use_dhcp = matches != 0;
	return 0;
}

/*
 * Unknown AP/router mode must prefer an AP host refresh: skipping it could
 * leave stale leases in hosts after an AP RENEW. The caller logs the returned
 * read error while retaining the conservative output for its retry path.
 */
static inline int
lan_dhcp_hosts_refresh_ap_mode_resolve(int mode_status, int is_ap_mode,
				       int *refresh_as_ap)
{
	if (!refresh_as_ap)
		return EINVAL;
	*refresh_as_ap = 1;
	if (mode_status != 0)
		return mode_status;
	*refresh_as_ap = is_ap_mode != 0;
	return 0;
}

/*
 * Runtime LAN gateway publication must not treat an unreadable DHCP selector
 * as "DHCP disabled". On AP mode, retain its independent AP gateway source;
 * on router mode, propagate an unknown selector without selecting static data.
 */
/*
 * Resolve AP/router mode and the router DHCP selector from the same bounded
 * NVRAM snapshot as the LAN address/gateway tuple. The DHCP flag deliberately
 * matches nvram_match(key, "1"): only the exact string "1" enables it.
 */
static inline int
lan_dhcp_runtime_mode_resolve(int mode_read_status, int mode_value,
                              const char *dhcp_enabled_value,
                              int *is_ap_mode, int *dhcpd_enabled)
{
	if (!is_ap_mode || !dhcpd_enabled)
		return EINVAL;
	*is_ap_mode = 0;
	*dhcpd_enabled = 0;
	if (mode_read_status != 0)
		return mode_read_status;
	if (mode_value != 0 && mode_value != 1)
		return EINVAL;

	*is_ap_mode = mode_value;
	if (mode_value)
		return 0;
	if (!dhcp_enabled_value)
		return EINVAL;

	*dhcpd_enabled = strcmp(dhcp_enabled_value, "1") == 0;
	return 0;
}

/*
 * Runtime metadata is consumed by route/readiness decisions as well as the
 * callback itself. Empty and 0.0.0.0 mean "no configured next hop"; any
 * supplied address must be canonical usable unicast, not an inet_aton alias
 * or a loopback/multicast/broadcast value from corrupted NVRAM.
 */
static inline int
lan_dhcp_runtime_gateway_value_is_valid(const char *gateway)
{
	return gateway &&
		(!gateway[0] || strcmp(gateway, "0.0.0.0") == 0 ||
		 dhcp_lease_ipv4_gateway_is_valid(gateway));
}

static inline int
lan_dhcp_runtime_gateway_resolve(int is_ap_mode, int dhcp_read_status,
				 int dhcpd_enabled, const char *ap_gateway,
				 const char *dhcp_gateway, const char *static_gateway,
				 const char **gateway)
{
	if (!gateway)
		return EINVAL;
	*gateway = NULL;

	if (is_ap_mode) {
		if (!ap_gateway)
			return EINVAL;
		*gateway = ap_gateway;
	} else {
		if (dhcp_read_status != 0)
			return dhcp_read_status;
		if (!dhcp_gateway || !static_gateway)
			return EINVAL;

		*gateway = (dhcpd_enabled && dhcp_gateway[0]) ?
			dhcp_gateway : static_gateway;
	}

	if (!lan_dhcp_runtime_gateway_value_is_valid(*gateway)) {
		*gateway = NULL;
		return EINVAL;
	}
	return 0;
}

static inline int
lan_dhcp_route_transition_required(int routes_changed, int is_renew,
                                   int *required)
{
	if (!required)
		return EINVAL;
	*required = 0;
	if ((routes_changed != 0 && routes_changed != 1) ||
	    (is_renew != 0 && is_renew != 1))
		return EINVAL;
	*required = routes_changed || !is_renew;
	return 0;
}

/*
 * A unicast DHCP default route is managed by the bound transaction rather
 * than the classless-route ownership manifest. Reconcile it on every RENEW
 * with a valid gateway, even when the lease tuple itself is unchanged.
 */
static inline int
lan_dhcp_bound_network_apply_required(int lease_changed, int is_renew,
                                      int valid_default_gateway,
                                      int *required)
{
	if (!required)
		return EINVAL;
	*required = 0;
	if ((lease_changed != 0 && lease_changed != 1) ||
	    (is_renew != 0 && is_renew != 1) ||
	    (valid_default_gateway != 0 && valid_default_gateway != 1))
		return EINVAL;
	*required = lease_changed || !is_renew || valid_default_gateway;
	return 0;
}

/*
 * The LAN event script is launched only for the LAN bridge. Do not let a
 * misrouted or forged udhcpc event apply a WAN/USB interface lease to global
 * LAN routes, resolver state, or NVRAM.
 */
static inline int
lan_dhcp_callback_interface_matches(const char *actual_interface,
				    const char *expected_interface)
{
	return actual_interface && actual_interface[0] &&
		expected_interface && expected_interface[0] &&
		strcmp(actual_interface, expected_interface) == 0;
}


/*
 * start_lan() configures br0 from an earlier NVRAM snapshot, then refreshes
 * published runtime identity from a new snapshot. Refuse to publish a
 * different address/mask/route generation over the interface already set up.
 * Callers without an expected tuple retain the legacy refresh behavior.
 */
static inline int
lan_dhcp_runtime_snapshot_failure_requires_startup_identity(
	const char *startup_address, const char *startup_netmask,
	const char *startup_route_mode)
{
	return startup_address || startup_netmask || startup_route_mode;
}


static inline int
lan_dhcp_runtime_snapshot_matches_startup_interface(
	const char *startup_address, const char *startup_netmask,
	const char *startup_route_mode, const char *snapshot_address,
	const char *snapshot_netmask, const char *snapshot_route_mode)
{
	if (!startup_address && !startup_netmask && !startup_route_mode)
		return 0;

	if (!startup_address || !startup_address[0] ||
	    !startup_netmask || !startup_netmask[0] ||
	    !startup_route_mode || !startup_route_mode[0] ||
	    !snapshot_address || !snapshot_address[0] ||
	    !snapshot_netmask || !snapshot_netmask[0] ||
	    !snapshot_route_mode || !snapshot_route_mode[0])
		return EINVAL;

	if (strcmp(startup_address, snapshot_address) != 0 ||
	    strcmp(startup_netmask, snapshot_netmask) != 0 ||
	    strcmp(startup_route_mode, snapshot_route_mode) != 0)
		return EAGAIN;

	return 0;
}

#endif /* PADAVAN_LAN_DHCP_CALLBACK_POLICY_H */
