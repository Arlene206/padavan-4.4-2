#ifndef PADAVAN_DHCP_LEASE_POLICY_H
#define PADAVAN_DHCP_LEASE_POLICY_H

#include <arpa/inet.h>
#include <errno.h>
#include <stddef.h>
#include <string.h>
#include "wan_ipv4_endpoint_policy.h"

/* Check canonical dotted-quad syntax, including the all-zero route prefix. */
static inline int
dhcp_lease_ipv4_text_is_valid(const char *value)
{
	struct in_addr address;

	return value && inet_pton(AF_INET, value, &address) == 1;
}

/* Match the existing RC is_valid_ipv4() contract: 0.0.0.0 is not a host. */
static inline int
dhcp_lease_ipv4_is_valid(const char *value)
{
	return dhcp_lease_ipv4_text_is_valid(value) &&
	       strcmp(value, "0.0.0.0") != 0;
}

/* A configured DHCP next hop must be a canonical, usable unicast literal. */
static inline int
dhcp_lease_ipv4_gateway_is_valid(const char *value)
{
	return wan_ipv4_literal_is_usable_unicast(value);
}

/*
 * The route backend still parses with inet_aton(). Remove a gateway committed
 * by older firmware even when it used shorthand/octal text, but never mistake
 * the zero-address on-link default sentinel for a gateway to delete. This
 * permissive parser is teardown-only; new lease values remain canonical.
 */
static inline int
dhcp_lease_legacy_gateway_is_valid_for_cleanup(const char *gateway)
{
	struct in_addr address;

	return gateway && gateway[0] &&
		inet_aton(gateway, &address) != 0 &&
		address.s_addr != INADDR_ANY;
}

/* RFC3442 uses 0.0.0.0 to identify a destination directly attached to
 * the link. It is valid for any classless prefix, including /0; it is not
 * a usable Router option or a legacy option-33 next hop. */
static inline int
dhcp_lease_classless_route_next_hop_is_valid(const char *gateway,
                                             unsigned int prefix_length)
{
	if (gateway && strcmp(gateway, "0.0.0.0") == 0)
		return prefix_length <= 32U;
	return dhcp_lease_ipv4_gateway_is_valid(gateway);
}

/* Reject truncation of corrupt prior lease values into other IPv4 addresses. */
static inline int
dhcp_lease_text_fits_buffer(const char *value, size_t buffer_size)
{
	return value != NULL && buffer_size > 0 && strlen(value) < buffer_size;
}

/* RFC classless routes permit 0.0.0.0 only for the /0 default route. */
static inline int
dhcp_lease_route_destination_is_valid(const char *address,
                                      unsigned int prefix_length)
{
	if (prefix_length > 32U)
		return 0;
	if (prefix_length == 0U)
		return address && strcmp(address, "0.0.0.0") == 0;

	return dhcp_lease_ipv4_is_valid(address);
}

/* RFC3442 destinations are network prefixes, not arbitrary host addresses. */
static inline int
dhcp_lease_route_destination_normalize(const char *address,
                                       unsigned int prefix_length,
                                       char *destination,
                                       size_t destination_size)
{
	struct in_addr network;
	unsigned int mask;

	if (!destination || destination_size == 0)
		return EINVAL;
	/* Parse before touching destination: callers may use one buffer for both. */
	if (!dhcp_lease_route_destination_is_valid(address, prefix_length) ||
	    inet_pton(AF_INET, address, &network) != 1) {
		destination[0] = '\0';
		return EINVAL;
	}

	mask = prefix_length == 0U ? 0U :
		0xffffffffU << (32U - prefix_length);
	network.s_addr = htonl(ntohl(network.s_addr) & mask);
	destination[0] = '\0';
	if (!inet_ntop(AF_INET, &network, destination, destination_size)) {
		int status = errno ? errno : ENOSPC;

		destination[0] = '\0';
		return status;
	}
	return 0;
}

/* The LAN default route remains owned by dhcp_lease_bound_apply(). */
static inline int
dhcp_lease_classless_route_is_lan_default(const char *owner,
                                          unsigned int prefix_length,
                                          const char *next_hop)
{
	/* A unicast /0 is installed by the LAN gateway transaction. An on-link
	 * /0 has no gateway to publish there and remains in the owner manifest. */
	return owner && strcmp(owner, "lanv_") == 0 &&
		prefix_length == 0U && next_hop &&
		strcmp(next_hop, "0.0.0.0") != 0;
}

/* A netmask must be non-zero and contain one contiguous run of leading ones. */
static inline int
dhcp_lease_netmask_is_valid(const char *value)
{
	struct in_addr address;
	unsigned int mask, inverse;

	if (!value || inet_pton(AF_INET, value, &address) != 1)
		return 0;

	mask = ntohl(address.s_addr);
	if (mask == 0)
		return 0;

	inverse = ~mask;
	return (inverse & (inverse + 1U)) == 0;
}

/*
 * Validate a DHCP-assigned host against its subnet, not just dotted-quad
 * syntax. Exclude the subnet/network and directed-broadcast endpoints for
 * ordinary prefixes, while preserving both RFC 3021 /31 endpoints and /32
 * point-to-point host addresses. The limited broadcast remains invalid.
 */
static inline int
dhcp_lease_ipv4_host_is_valid(const char *address, const char *netmask)
{
	struct in_addr host_address, mask_address;
	unsigned int host, mask, host_mask, network, broadcast;

	if (!wan_ipv4_literal_is_usable_unicast(address) ||
	    !dhcp_lease_netmask_is_valid(netmask) ||
	    inet_pton(AF_INET, address, &host_address) != 1 ||
	    inet_pton(AF_INET, netmask, &mask_address) != 1)
		return 0;

	host = ntohl(host_address.s_addr);
	mask = ntohl(mask_address.s_addr);
	if (host == 0xffffffffU)
		return 0;

	host_mask = ~mask;
	if (host_mask <= 1U)
		return 1;

	network = host & mask;
	broadcast = network | host_mask;
	return host != network && host != broadcast;
}

/* Validate a whitespace-separated list of IPv4 addresses with explicit bounds. */
static inline int
dhcp_lease_ipv4_list_is_valid(const char *value, size_t max_length,
                              unsigned int max_items, int allow_empty)
{
	const unsigned char *p;
	unsigned int items = 0;
	size_t length;

	if (!value)
		return allow_empty ? 1 : 0;

	length = strlen(value);
	if (length > max_length)
		return 0;

	p = (const unsigned char *)value;
	while (*p) {
		char address[INET_ADDRSTRLEN];
		const unsigned char *start;
		size_t token_length;

		while (*p == ' ' || *p == '\t')
			++p;
		if (!*p)
			break;

		start = p;
		while (*p && *p != ' ' && *p != '\t')
			++p;
		token_length = (size_t)(p - start);
		if (token_length == 0 || token_length >= sizeof(address))
			return 0;
		if (++items > max_items)
			return 0;

		memcpy(address, start, token_length);
		address[token_length] = '\0';
		if (!dhcp_lease_ipv4_is_valid(address))
			return 0;
	}

	return items > 0 || allow_empty;
}
 
/*
 * Router option 3 is a list of next hops, not merely a list of IPv4 strings.
 * Validate every item so a malformed later router cannot be stored for a
 * future renewal or bypass the first-router selection.
 */
static inline int
dhcp_lease_ipv4_gateway_list_is_valid(const char *value, size_t max_length,
				     unsigned int max_items, int allow_empty)
{
	const unsigned char *p;
	unsigned int items = 0;

	if (!dhcp_lease_ipv4_list_is_valid(value, max_length,
					   max_items, allow_empty))
		return 0;
	if (!value)
		return 1;

	p = (const unsigned char *)value;
	while (*p) {
		char gateway[INET_ADDRSTRLEN];
		const unsigned char *start;
		size_t token_length;

		while (*p == ' ' || *p == '\t')
			++p;
		if (!*p)
			break;

		start = p;
		while (*p && *p != ' ' && *p != '\t')
			++p;
		token_length = (size_t)(p - start);
		if (token_length == 0 || token_length >= sizeof(gateway))
			return 0;
		memcpy(gateway, start, token_length);
		gateway[token_length] = '\0';
		if (!dhcp_lease_ipv4_gateway_is_valid(gateway))
			return 0;
		if (++items > max_items)
			return 0;
	}
	return items > 0 || allow_empty;
}

/* Optional DHCP values distinguish withdrawal from malformed input: an absent
 * or valid-empty option withdraws the value; a malformed option retains only
 * a previously validated value.
 */
static inline const char *
dhcp_lease_optional_value_select(const char *candidate,
				 const char *previous,
				 int candidate_valid,
				 int previous_valid)
{
	if (!candidate)
		return "";
	if (candidate_valid)
		return candidate;
	if (previous && previous_valid)
		return previous;
	return "";
}


/* Return 1 for a first address, 0 for an empty list and -1 for invalid input. */
static inline int
dhcp_lease_ipv4_list_first(const char *value, char *out, size_t out_size)
{
	const unsigned char *p;
	const unsigned char *start;
	size_t token_length;

	if (!out || out_size == 0)
		return -1;
	out[0] = '\0';

	if (!dhcp_lease_ipv4_list_is_valid(value, 255, 16, 1))
		return -1;
	if (!value)
		return 0;

	p = (const unsigned char *)value;
	while (*p == ' ' || *p == '\t')
		++p;
	if (!*p)
		return 0;

	start = p;
	while (*p && *p != ' ' && *p != '\t')
		++p;
	token_length = (size_t)(p - start);
	if (token_length >= out_size)
		return -1;

	memcpy(out, start, token_length);
	out[token_length] = '\0';
	return 1;
}

/* Parse the complete optional Router option before the caller changes routes.
 * Missing/empty is a valid withdrawal; malformed or oversized input is fatal.
 * Outputs are cleared on error so no partially parsed gateway can escape. */
static inline int
dhcp_lease_router_option_parse(const char *router_option, char *gateway,
			       size_t gateway_size, int *has_gateway)
{
	int parsed;

	if (!gateway || gateway_size == 0 || !has_gateway)
		return EINVAL;
	gateway[0] = '\0';
	*has_gateway = 0;
	if (!dhcp_lease_ipv4_gateway_list_is_valid(
			router_option, 255, 16, 1))
		return EINVAL;
	parsed = dhcp_lease_ipv4_list_first(router_option, gateway, gateway_size);
	if (parsed < 0) {
		gateway[0] = '\0';
		return EINVAL;
	}
	*has_gateway = parsed > 0;
	return 0;
}

/* A missing or withdrawn DHCP router option is equivalent to an empty
 * gateway. Compare the normalized first router against the stored lease so
 * renewal callbacks do not preserve a gateway that the server removed. */
static inline int
dhcp_lease_router_is_changed(const char *stored_gateway,
                             const char *router_option,
                             char *next_gateway, size_t next_gateway_size)
{
	/* An unusable output buffer cannot safely normalize a Router option. */
	if (!next_gateway || next_gateway_size == 0)
		return 1;

	if (!dhcp_lease_ipv4_gateway_list_is_valid(
			router_option, 255, 16, 1) ||
	    dhcp_lease_ipv4_list_first(router_option,
				       next_gateway, next_gateway_size) < 0) {
		next_gateway[0] = '\0';
		return 1;
	}

	return strcmp(stored_gateway ? stored_gateway : "", next_gateway) != 0;
}

/*
 * Mandatory address options must not be mistaken for an unchanged lease
 * when an event omits them. A missing option always requires full bound
 * processing; optional DHCP options continue to use their own defaults.
 */
static inline int
dhcp_lease_required_option_is_missing_or_changed(const char *stored_value,
                                                 const char *option_value)
{
	if (!option_value)
		return 1;
	return strcmp(stored_value ? stored_value : "", option_value) != 0;
}

/* A missing old default route is harmless during lease reconciliation;
 * other delete errors must stop publication of the replacement lease. */
static inline int
dhcp_lease_route_delete_is_ok(int status)
{
	return status == 0 || status == ESRCH;
}

/* Static host files may be restored once the old route is absent and the
 * interface accepted its persistent static address. Resolver publication is
 * checked independently so a resolver retry does not leave stale host files. */
static inline int
dhcp_lease_deconfig_address_ready(int route_status, int ifconfig_status)
{
	return dhcp_lease_route_delete_is_ok(route_status) && ifconfig_status == 0;
}

/* The resolver represents the restored static LAN state. Do not publish it
 * until both the old DHCP route is absent and the configured static gateway
 * route is installed; otherwise DECONFIG must retry without replacing DNS. */
static inline int
dhcp_lease_deconfig_resolver_ready(int route_status, int ifconfig_status,
				   int static_gateway_status)
{
	return dhcp_lease_deconfig_address_ready(route_status, ifconfig_status) &&
	       static_gateway_status == 0;
}

/* Deconfig may publish static LAN state only after the old DHCP route is
 * absent, the static interface and gateway are restored, and resolver
 * cleanup has completed. */
/* Convert a callback status into its errno side channel without losing raw
 * -1/errno failures or allowing a stale errno to override positive statuses. */
static inline int
dhcp_lease_status_errno(int status, int operation_errno)
{
	if (status > 0)
		return status;
	return operation_errno > 0 ? operation_errno : EIO;
}

static inline int
dhcp_lease_deconfig_status(int route_status, int ifconfig_status,
			   int static_gateway_status, int resolver_status)
{
	if (!dhcp_lease_route_delete_is_ok(route_status))
		return route_status;
	if (ifconfig_status != 0)
		return ifconfig_status;
	if (static_gateway_status != 0)
		return static_gateway_status;
	return resolver_status;
}

/* Use the configured gateway as DNS only when neither static nameserver
 * produced a usable address. */
static inline int
dhcp_lease_static_resolver_uses_gateway(int use_static_dns, int dns_count,
					int gateway_valid)
{
	return (!use_static_dns || dns_count == 0) && gateway_valid;
}

/* LAN DNS mode is a two-state UI selector (0 = static, 1 = DHCP).
 * Reject corrupt numeric values rather than interpreting every nonzero
 * value as permission to replace the resolver with DHCP-provided data. */
static inline int
dhcp_lease_binary_selector_is_valid(int value)
{
	return value == 0 || value == 1;
}


/* Route creation can report EEXIST when the desired default route is already
 * installed. Treat that as an idempotent success, but do not later delete a
 * route that this transaction did not create. */
static inline int
dhcp_lease_route_add_is_ok(int status)
{
	return status == 0 || status == EEXIST;
}

typedef int (*dhcp_lease_route_operation)(void *context, const char *gateway);
typedef int (*dhcp_lease_clear_address_operation)(void *context);
typedef int (*dhcp_lease_set_address_operation)(void *context,
						const char *ipaddr,
						const char *netmask);
typedef int (*dhcp_lease_publish_resolver_operation)(void *context);

struct dhcp_lease_bound_ops {
	dhcp_lease_route_operation delete_route;
	dhcp_lease_clear_address_operation clear_address;
	dhcp_lease_set_address_operation set_address;
	dhcp_lease_route_operation add_route;
	dhcp_lease_publish_resolver_operation publish_resolver;
};

/* Apply address, gateway and resolver changes as one recoverable LAN DHCP
 * transition. The resolver callback must publish atomically. Roll back all
 * network changes on failure: BusyBox does not commit a new DHCP lease when
 * the bound/renew callback fails. An initial bind is deconfigured before
 * rediscovery, while a failed renewal preserves the old lease and its original
 * T2/expiry deadlines. */
static inline int
dhcp_lease_bound_apply(const char *old_ipaddr, const char *old_netmask,
		       const char *old_gateway, const char *new_ipaddr,
		       const char *new_netmask, const char *new_gateway,
		       int apply_address, int clear_address, int apply_gateway,
		       const struct dhcp_lease_bound_ops *ops, void *context,
		       int *rollback_status)
{
	int status = 0, rollback = 0;
	int caller_errno = errno, operation_errno = 0;
	int gateway_changed, old_route_deleted = 0;
	int address_touched = 0, new_route_added = 0;

	if (rollback_status)
		*rollback_status = 0;
	if (!old_ipaddr || !old_netmask || !old_gateway ||
	    !new_ipaddr || !new_netmask || !new_gateway || !ops ||
	    !ops->delete_route || !ops->clear_address || !ops->set_address ||
	    !ops->add_route || !ops->publish_resolver ||
	    (clear_address && !apply_address))
		return EINVAL;

	if (apply_address &&
	    (!dhcp_lease_ipv4_is_valid(old_ipaddr) ||
	     !dhcp_lease_netmask_is_valid(old_netmask) ||
	     !dhcp_lease_ipv4_is_valid(new_ipaddr) ||
	     !dhcp_lease_netmask_is_valid(new_netmask)))
		return EINVAL;

	/* Empty/zero withdraws the option; configured next hops must be unicast. */
	if (new_gateway[0] && strcmp(new_gateway, "0.0.0.0") != 0 &&
	    !dhcp_lease_ipv4_gateway_is_valid(new_gateway))
		return EINVAL;

	gateway_changed = strcmp(old_gateway, new_gateway) != 0;
	if (gateway_changed &&
	    dhcp_lease_legacy_gateway_is_valid_for_cleanup(old_gateway)) {
		errno = 0;
		status = ops->delete_route(context, old_gateway);
		if (!dhcp_lease_route_delete_is_ok(status)) {
			operation_errno = status > 0 ? status :
				(errno > 0 ? errno : EIO);
			errno = operation_errno;
			return status;
		}
		old_route_deleted = (status == 0);
	}

	if (apply_address) {
		address_touched = 1;
		if (clear_address) {
			errno = 0;
			status = ops->clear_address(context);
			if (status != 0) {
				operation_errno = status > 0 ? status :
					(errno > 0 ? errno : EIO);
				goto rollback;
			}
		}
		errno = 0;
		status = ops->set_address(context, new_ipaddr, new_netmask);
		if (status != 0) {
			operation_errno = status > 0 ? status :
				(errno > 0 ? errno : EIO);
			goto rollback;
		}
	}

	if ((gateway_changed || apply_gateway) &&
	    dhcp_lease_ipv4_gateway_is_valid(new_gateway)) {
		errno = 0;
		status = ops->add_route(context, new_gateway);
		if (!dhcp_lease_route_add_is_ok(status)) {
			operation_errno = status > 0 ? status :
				(errno > 0 ? errno : EIO);
			goto rollback;
		}
		new_route_added = (status == 0);
	}

	errno = 0;
	status = ops->publish_resolver(context);
	if (status != 0) {
		operation_errno = status > 0 ? status :
			(errno > 0 ? errno : EIO);
		goto rollback;
	}

	errno = caller_errno;
	return 0;

rollback:
	/* Attempt every compensating action even if an earlier rollback fails.
	 * Keep the original operation error as the function result and expose the
	 * first rollback error separately for diagnostics and the next handoff. */
	if (new_route_added) {
		int cleanup_status = ops->delete_route(context, new_gateway);
		if (!dhcp_lease_route_delete_is_ok(cleanup_status) && !rollback)
			rollback = cleanup_status;
	}
	if (address_touched) {
		int cleanup_status = ops->set_address(context, old_ipaddr,
						       old_netmask);
		if (cleanup_status != 0 && !rollback)
			rollback = cleanup_status;
	}
	if (old_route_deleted) {
		int cleanup_status = ops->add_route(context, old_gateway);
		if (!dhcp_lease_route_add_is_ok(cleanup_status) && !rollback)
			rollback = cleanup_status;
	}
	if (rollback_status)
		*rollback_status = rollback;
	/* Rollback callbacks may alter errno; return the original failure cause. */
	errno = operation_errno;
	return status;
}

/*
 * Publish related temporary NVRAM lease keys as one compensatable group.
 * The caller owns the NVRAM transaction lock for the complete operation.
 * Restore the failing key too: its ioctl may have succeeded even if close
 * subsequently reported an error.
 */
struct dhcp_lease_nvram_value {
	const char *name;
	const char *value;
	const char *previous_value;
};

/*
 * Build the inverse of a prepared lease publication. The operation is
 * validate-first so malformed input never leaves a partially-written output
 * tuple; callers use a separate destination vector.
 */
static inline int
dhcp_lease_nvram_reverse_snapshot(
	const struct dhcp_lease_nvram_value *values, size_t count,
	struct dhcp_lease_nvram_value *reversed)
{
	size_t i;

	if (!values || !reversed || count == 0 || values == reversed)
		return EINVAL;
	for (i = 0; i < count; ++i) {
		if (!values[i].name || !values[i].name[0] ||
		    !values[i].value || !values[i].previous_value)
			return EINVAL;
	}
	for (i = 0; i < count; ++i) {
		reversed[i].name = values[i].name;
		reversed[i].value = values[i].previous_value;
		reversed[i].previous_value = values[i].value;
	}
	return 0;
}

typedef int (*dhcp_lease_nvram_set_operation)(void *context,
					      const char *name,
					      const char *value);

static inline int
dhcp_lease_nvram_publish(const struct dhcp_lease_nvram_value *values,
			 size_t count,
			 dhcp_lease_nvram_set_operation set_value,
			 void *context, int *rollback_status)
{
	size_t i, j;
	int status, first_status = 0, rollback = 0;

	if (rollback_status)
		*rollback_status = 0;
	if (!values || count == 0 || !set_value)
		return EINVAL;
	/* Validate the complete vector before changing the first value. */
	for (i = 0; i < count; ++i) {
		if (!values[i].name || !*values[i].name ||
		    !values[i].value || !values[i].previous_value)
			return EINVAL;
	}

	/* A failed close/ioctl may still have applied; attempt every candidate. */
	for (i = 0; i < count; ++i) {
		status = set_value(context, values[i].name, values[i].value);
		if (status != 0 && first_status == 0)
			first_status = status;
	}
	if (first_status == 0)
		return 0;

	/* Restore the whole last-known-good tuple, including later fields. */
	for (j = count; j > 0; --j) {
		status = set_value(context, values[j - 1].name,
				   values[j - 1].previous_value);
		if (status != 0 && rollback == 0)
			rollback = status;
	}
	if (rollback_status)
		*rollback_status = rollback;
	return first_status;
}


/*
 * Guard a delayed lease publication against a newer callback that committed
 * after the caller captured its rollback tuple. The caller must hold the same
 * exclusive NVRAM transaction for this comparison and the subsequent writes.
 * A NULL current value represents a missing key, whose legacy value is "".
 */
typedef int (*dhcp_lease_nvram_get_operation)(void *context,
                                               const char *name,
                                               const char **value);

static inline int
dhcp_lease_nvram_snapshot_matches(
	const struct dhcp_lease_nvram_value *values, size_t count,
	dhcp_lease_nvram_get_operation get_value, void *context)
{
	const char *current_value;
	size_t i;
	int status;

	if (!values || count == 0 || !get_value)
		return EINVAL;
	for (i = 0; i < count; ++i) {
		if (!values[i].name || !values[i].name[0] ||
		    !values[i].value || !values[i].previous_value)
			return EINVAL;
	}

	for (i = 0; i < count; ++i) {
		current_value = NULL;
		status = get_value(context, values[i].name, &current_value);
		if (status != 0)
			return status;
		if (!current_value)
			current_value = "";
		if (strcmp(current_value, values[i].previous_value) != 0)
			return EAGAIN;
	}
	return 0;
}

/*
 * Compare-and-publish a lease tuple while a transaction lock is held. The
 * attempted flag distinguishes stale/read-failed preflight from a write or
 * commit failure, so callers never roll a concurrent writer back to stale
 * values when no publication was attempted.
 */
static inline int
dhcp_lease_nvram_publish_if_current(
	const struct dhcp_lease_nvram_value *values, size_t count,
	dhcp_lease_nvram_get_operation get_value,
	dhcp_lease_nvram_set_operation set_value, void *context,
	int *publish_attempted, int *rollback_status)
{
	int status;

	if (!publish_attempted)
		return EINVAL;
	*publish_attempted = 0;
	if (rollback_status)
		*rollback_status = 0;

	status = dhcp_lease_nvram_snapshot_matches(
		values, count, get_value, context);
	if (status != 0)
		return status;

	*publish_attempted = 1;
	return dhcp_lease_nvram_publish(
		values, count, set_value, context, rollback_status);
}

/*
 * Best-effort restoration is intentionally different from publish rollback:
 * it attempts every old tuple even if one setter reports an error. It must
 * never compensate a failed restore by re-applying the candidate lease.
 */
static inline int
dhcp_lease_nvram_restore(const struct dhcp_lease_nvram_value *values,
			 size_t count,
			 dhcp_lease_nvram_set_operation set_value,
			 void *context, int *restore_status)
{
	size_t i;
	int status, first_status = 0;

	if (restore_status)
		*restore_status = 0;
	if (!values || count == 0 || !set_value)
		return EINVAL;

	for (i = 0; i < count; ++i) {
		if (!values[i].name || !*values[i].name ||
		    !values[i].previous_value)
			return EINVAL;
	}

	for (i = count; i > 0; --i) {
		status = set_value(context, values[i - 1].name,
				   values[i - 1].previous_value);
		if (status != 0 && first_status == 0)
			first_status = status;
	}

	if (restore_status)
		*restore_status = first_status;
	return first_status;
}

/*
 * Copy the exact tuple left by a failed publication while its transaction
 * lock is still held. Each row in storage has stride bytes; returned pointers
 * refer to those rows and remain valid for the caller's recovery attempt.
 */
static inline int
dhcp_lease_nvram_snapshot_copy(
	const struct dhcp_lease_nvram_value *values, size_t count,
	dhcp_lease_nvram_get_operation get_value, void *context,
	char *storage, size_t stride, const char **snapshot_values)
{
	const char *current_value;
	size_t i, length;
	int status;

	if (!values || count == 0 || !get_value || !storage || stride == 0 ||
	    !snapshot_values || count > ((size_t)-1) / stride)
		return EINVAL;
	for (i = 0; i < count; ++i) {
		if (!values[i].name || !values[i].name[0])
			return EINVAL;
	}
	for (i = 0; i < count; ++i) {
		snapshot_values[i] = NULL;
		storage[i * stride] = '\0';
	}
	for (i = 0; i < count; ++i) {
		current_value = NULL;
		status = get_value(context, values[i].name, &current_value);
		if (status != 0)
			goto fail;
		if (!current_value)
			current_value = "";
		length = strlen(current_value);
		if (length >= stride) {
			status = ENOSPC;
			goto fail;
		}
		memcpy(storage + (i * stride), current_value, length + 1);
		snapshot_values[i] = storage + (i * stride);
	}
	return 0;

fail:
	for (i = 0; i < count; ++i)
		snapshot_values[i] = NULL;
	return status;
}

/*
 * Restore a failed tuple only when the complete current NVRAM tuple still
 * equals the exact snapshot captured before the original transaction ended.
 * Per-key candidate/prior allowlists are insufficient: a newer valid lease
 * can legitimately overlap those values and otherwise be mistaken for a
 * partial rollback. The caller holds the recovery transaction lock here.
 */
static inline int
dhcp_lease_nvram_restore_if_current(
	const struct dhcp_lease_nvram_value *values, size_t count,
	const char *const *expected_current_values,
	dhcp_lease_nvram_get_operation get_value,
	dhcp_lease_nvram_set_operation set_value, void *context,
	int *restore_attempted, int *restore_status)
{
	const char *current_value;
	size_t i;
	int status;

	if (!restore_attempted)
		return EINVAL;
	*restore_attempted = 0;
	if (restore_status)
		*restore_status = 0;
	if (!values || count == 0 || !expected_current_values ||
	    !get_value || !set_value)
		return EINVAL;

	for (i = 0; i < count; ++i) {
		if (!values[i].name || !values[i].name[0] ||
		    !values[i].value || !values[i].previous_value ||
		    !expected_current_values[i])
			return EINVAL;
	}

	for (i = 0; i < count; ++i) {
		current_value = NULL;
		status = get_value(context, values[i].name, &current_value);
		if (status != 0)
			return status;
		if (!current_value)
			current_value = "";
		if (strcmp(current_value, expected_current_values[i]) != 0)
			return EAGAIN;
	}

	*restore_attempted = 1;
	return dhcp_lease_nvram_restore(values, count, set_value,
					context, restore_status);
}

/* Strict decimal parser: no signs, whitespace, suffixes or overflow. */
static inline int
dhcp_lease_decimal_is_valid(const char *value, unsigned int minimum,
                            unsigned int maximum, unsigned int *result)
{
	const unsigned char *p = (const unsigned char *)value;
	unsigned int number = 0;

	if (!p || !*p || minimum > maximum)
		return 0;

	for (; *p; ++p) {
		unsigned int digit;

		if (*p < '0' || *p > '9')
			return 0;
		digit = (unsigned int)(*p - '0');
		if (number > maximum / 10U ||
		    (number == maximum / 10U && digit > maximum % 10U))
			return 0;
		number = number * 10U + digit;
	}

	if (number < minimum)
		return 0;
	if (result)
		*result = number;
	return 1;
}

/*
 * DHCPv4 lease duration is optional. BusyBox uses one hour when option 51 is
 * absent and rejects values outside its supported 16..0x0fffffff range.
 * Event scripts receive no "lease" variable when the option is absent, so
 * callbacks must apply the same effective value rather than retain stale NVRAM.
 */
#define DHCP_LEASE_DEFAULT_DURATION_SECONDS 3600U
#define DHCP_LEASE_MIN_DURATION_SECONDS 16U
#define DHCP_LEASE_MAX_DURATION_SECONDS 0x0fffffffU

static inline int
dhcp_lease_effective_duration_seconds(const char *option,
				      unsigned int *seconds)
{
	unsigned int parsed;

	if (!seconds)
		return EINVAL;
	*seconds = DHCP_LEASE_DEFAULT_DURATION_SECONDS;
	if (!option)
		return 0;
	if (!dhcp_lease_decimal_is_valid(option,
					 DHCP_LEASE_MIN_DURATION_SECONDS,
					 DHCP_LEASE_MAX_DURATION_SECONDS,
					 &parsed))
		return EINVAL;
	*seconds = parsed;
	return 0;
}

#define DHCP_LEASE_DEFAULT_MTU 1500

/*
 * BusyBox exports a known DHCP option only when the packet contains it.
 * Withdrawing option 26 must therefore restore the Ethernet default instead
 * of retaining a reduced MTU from the previous lease.
 */
static inline int
dhcp_lease_mtu_option_value(const char *option, int *mtu, int *supported)
{
	unsigned int parsed_value;

	if (!mtu || !supported)
		return EINVAL;
	if (!option) {
		*mtu = DHCP_LEASE_DEFAULT_MTU;
		*supported = 1;
		return 0;
	}
	if (!dhcp_lease_decimal_is_valid(option, 576U, 1500U,
					 &parsed_value)) {
		*mtu = 0;
		*supported = 0;
		return 0;
	}
	*mtu = (int)parsed_value;
	*supported = 1;
	return 0;
}

/* Empty prior snapshots represent the default MTU already established at WAN startup. */
static inline int
dhcp_lease_mtu_should_reapply(int previous_mtu, int previous_known,
			     int next_mtu, int *should_reapply)
{
	if (!should_reapply || (previous_known != 0 && previous_known != 1))
		return EINVAL;
	if (!previous_known)
		previous_mtu = DHCP_LEASE_DEFAULT_MTU;
	*should_reapply = previous_mtu != next_mtu;
	return 0;
}

/* Route options are parsed as data, never as shell commands. Bound their size
 * and alphabet before storing them for the route-table parser. */
#define DHCP_LEASE_ROUTE_TEXT_MAX 2048U

static inline int
dhcp_lease_route_text_is_safe(const char *value)
{
	const unsigned char *p = (const unsigned char *)value;
	size_t length;

	if (!p)
		return 0;
	length = strlen(value);
	if (length > DHCP_LEASE_ROUTE_TEXT_MAX)
		return 0;

	for (; *p; ++p) {
		if (!((*p >= '0' && *p <= '9') || *p == '.' ||
		      *p == '/' || *p == ' ' || *p == '\t'))
			return 0;
	}

	return 1;
}

/* The route apply path tokenizes on one literal space, not arbitrary
 * whitespace. Reject separators it cannot consume without silently skipping
 * entries (tabs, leading spaces and repeated spaces). A single trailing
 * space is harmless to its existing strsep loop. */
static inline int
dhcp_lease_route_separators_are_valid(const char *value)
{
	const unsigned char *p = (const unsigned char *)value;
	int previous_space = 0;

	if (!p || *p == ' ')
		return 0;
	for (; *p; ++p) {
		if (*p == '\t')
			return 0;
		if (*p == ' ') {
			if (previous_space)
				return 0;
			previous_space = 1;
		} else {
			previous_space = 0;
		}
	}
	return 1;
}

/* Read one bounded space-separated route token without truncation. */
static inline int
dhcp_lease_route_token_next(const unsigned char **cursor,
			    char *token, size_t token_size)
{
	const unsigned char *p, *start;
	size_t length;

	if (!cursor || !*cursor || !token || token_size == 0)
		return -1;
	p = *cursor;
	while (*p == ' ')
		++p;
	if (!*p) {
		*cursor = p;
		token[0] = '\0';
		return 0;
	}
	start = p;
	while (*p && *p != ' ')
		++p;
	length = (size_t)(p - start);
	if (length == 0 || length >= token_size)
		return -1;
	memcpy(token, start, length);
	token[length] = '\0';
	*cursor = p;
	return 1;
}

/* Legacy DHCP option 33 is a whitespace-separated list of destination/gateway
 * pairs. Validate the whole list before either installation or deletion. */
static inline int
dhcp_lease_legacy_route_list_is_valid(const char *value,
				     unsigned int max_routes,
				     int allow_empty)
{
	const unsigned char *cursor;
	char token[INET_ADDRSTRLEN * 2 + 2];
	char *separator;
	unsigned int count = 0;
	int status;

	if (!dhcp_lease_route_text_is_safe(value) ||
	    !dhcp_lease_route_separators_are_valid(value))
		return 0;
	cursor = (const unsigned char *)value;
	while ((status = dhcp_lease_route_token_next(
			&cursor, token, sizeof(token))) > 0) {
		separator = strchr(token, '/');
		if (!separator || strchr(separator + 1, '/'))
			return 0;
		*separator++ = '\0';
		if (!dhcp_lease_ipv4_is_valid(token) ||
		    !dhcp_lease_ipv4_gateway_is_valid(separator))
			return 0;
		if (++count > max_routes)
			return 0;
	}
	if (status < 0)
		return 0;
	return count > 0 || allow_empty;
}

/* RFC3442/249 route lists are destination/prefix, gateway token pairs. */
static inline int
dhcp_lease_classless_route_list_is_valid(const char *value,
					unsigned int max_routes,
					int allow_empty)
{
	const unsigned char *cursor;
	char destination_prefix[INET_ADDRSTRLEN + 4];
	char gateway[INET_ADDRSTRLEN];
	char *separator, *prefix;
	unsigned int count = 0, bits;
	int status, digit;

	if (!dhcp_lease_route_text_is_safe(value) ||
	    !dhcp_lease_route_separators_are_valid(value))
		return 0;
	cursor = (const unsigned char *)value;
	while ((status = dhcp_lease_route_token_next(
			&cursor, destination_prefix, sizeof(destination_prefix))) > 0) {
		separator = strchr(destination_prefix, '/');
		if (!separator || strchr(separator + 1, '/'))
			return 0;
		*separator++ = '\0';
		prefix = separator;
		if (!*prefix)
			return 0;
		bits = 0;
		while (*prefix) {
			if (*prefix < '0' || *prefix > '9')
				return 0;
			digit = *prefix++ - '0';
			/* Check before multiplying: unsigned overflow could otherwise
			 * wrap a huge server-supplied prefix into the valid 0..32 range. */
			if (bits > (32U - (unsigned int)digit) / 10U)
				return 0;
			bits = bits * 10U + (unsigned int)digit;
		}
		status = dhcp_lease_route_token_next(
			&cursor, gateway, sizeof(gateway));
		if (status != 1 ||
		    !dhcp_lease_route_destination_is_valid(destination_prefix, bits) ||
		    !dhcp_lease_classless_route_next_hop_is_valid(gateway, bits))
			return 0;
		if (++count > max_routes)
			return 0;
	}
	if (status < 0)
		return 0;
	return count > 0 || allow_empty;
}


/*
 * Return the next hop for the default route in a validated RFC3442/249 list.
 * A present classless list with no default route intentionally returns an
 * empty gateway; callers must not fall back to DHCP Router option 3.
 */
static inline int
dhcp_lease_classless_default_gateway(const char *route_list, char *gateway,
                                     size_t gateway_size)
{
	const unsigned char *cursor;
	char destination_prefix[INET_ADDRSTRLEN + 4];
	char next_hop[INET_ADDRSTRLEN];
	char *separator, *prefix;
	size_t next_hop_length;
	int status;

	if (!route_list || !gateway || gateway_size == 0)
		return EINVAL;
	gateway[0] = '\0';
	if (!dhcp_lease_classless_route_list_is_valid(route_list, 128U, 1))
		return EINVAL;

	cursor = (const unsigned char *)route_list;
	while ((status = dhcp_lease_route_token_next(
			&cursor, destination_prefix, sizeof(destination_prefix))) > 0) {
		if (dhcp_lease_route_token_next(
				&cursor, next_hop, sizeof(next_hop)) != 1)
			return EINVAL;
		separator = strchr(destination_prefix, '/');
		if (!separator)
			return EINVAL;
		*separator++ = '\0';
		prefix = separator;
		while (*prefix == '0')
			++prefix;
		if (!*prefix && strcmp(destination_prefix, "0.0.0.0") == 0) {
			next_hop_length = strlen(next_hop);
			if (next_hop_length >= gateway_size)
				return ENOSPC;
			memcpy(gateway, next_hop, next_hop_length + 1);
			return 0;
		}
	}
	if (status < 0) {
		gateway[0] = '\0';
		return EINVAL;
	}
	return 0;
}

/*
 * Return the Microsoft option-249 list only when RFC3442 option 121 is absent.
 * The returned string is the effective list stored for route installation;
 * a present-but-empty option 121 must suppress option 249 as well.
 */
/*
 * RFC3442 option 121 and Microsoft option 249 are classless route lists.
 * Either present option supersedes legacy Static Routes option 33, including
 * when the selected classless list is empty.
 */
/*
 * BOUND stores route option text after trim_r(), while BusyBox RENEW may
 * append one harmless trailing separator. Compare the same effective text so
 * formatting-only changes do not tear down and rebuild an otherwise stable
 * lease and its routes.
 */
static inline int
dhcp_lease_route_text_snapshot_matches(const char *snapshot,
					 const char *option)
{
	size_t snapshot_length, option_length;

	if (!snapshot || !option)
		return 0;
	snapshot_length = strlen(snapshot);
	option_length = strlen(option);
	while (snapshot_length > 0 && snapshot[snapshot_length - 1] == ' ')
		--snapshot_length;
	while (option_length > 0 && option[option_length - 1] == ' ')
		--option_length;
	return snapshot_length == option_length &&
		memcmp(snapshot, option, snapshot_length) == 0;
}

static inline char *
dhcp_lease_effective_legacy_route_list(int classless_routes_present, char *routes)
{
	if (classless_routes_present)
		return "";
	return routes ? routes : "";
}


static inline char *
dhcp_lease_effective_ms_route_list(int routes_rfc_present, char *routes_ms)
{
	if (routes_rfc_present)
		return "";
	return routes_ms ? routes_ms : "";
}


/*
 * A non-NULL option pointer means that classless routing was supplied,
 * including a present-but-empty option. RFC3442 option 121 supersedes
 * Router option 3. Option 249 is the compatible fallback when 121 is absent.
 */
static inline int
dhcp_lease_gateway_option_select(const char *router_option,
                                 const char *routes_rfc,
                                 const char *routes_ms,
                                 char *gateway, size_t gateway_size)
{
	int has_gateway;

	if (!gateway || gateway_size == 0)
		return EINVAL;
	gateway[0] = '\0';
	if (routes_rfc)
		return dhcp_lease_classless_default_gateway(
			routes_rfc, gateway, gateway_size);
	if (routes_ms)
		return dhcp_lease_classless_default_gateway(
			routes_ms, gateway, gateway_size);
	return dhcp_lease_router_option_parse(
		router_option, gateway, gateway_size, &has_gateway);
}



/* Clear a withdrawn IPTV lease address and delete its old routes even if
 * either operation fails. Keep lease identity until both are complete so
 * BusyBox can retry DECONFIG_PENDING without resurrecting a revoked address. */
typedef int (*dhcp_lease_viptv_deconfig_operation)(void *context);
typedef int (*dhcp_lease_viptv_deconfig_publish_operation)(void *context);

struct dhcp_lease_viptv_deconfig_ops {
	dhcp_lease_viptv_deconfig_operation clear_address;
	dhcp_lease_viptv_deconfig_operation delete_routes;
	dhcp_lease_viptv_deconfig_publish_operation publish_empty_address;
};

static inline int
dhcp_lease_viptv_deconfig_apply(
	const struct dhcp_lease_viptv_deconfig_ops *ops, void *context)
{
	int interface_status, route_status, status;
	int interface_errno = 0, route_errno = 0;

	if (!ops || !ops->clear_address || !ops->delete_routes ||
	    !ops->publish_empty_address)
		return EINVAL;

	/*
	 * Address clearing and route deletion are independent. A raw -1 from
	 * ifconfig() must retain its errno while route cleanup still runs.
	 */
	errno = 0;
	interface_status = ops->clear_address(context);
	if (interface_status < 0 && errno > 0)
		interface_errno = errno;

	errno = 0;
	route_status = ops->delete_routes(context);
	if (route_status < 0 && errno > 0)
		route_errno = errno;

	status = dhcp_lease_deconfig_status(route_status, interface_status, 0, 0);
	if (status != 0) {
		/*
		 * dhcp_lease_deconfig_status() gives a non-idempotent route error
		 * precedence over address clear. Restore errno from the operation
		 * whose negative status is actually returned.
		 */
		if (status < 0) {
			if (!dhcp_lease_route_delete_is_ok(route_status) &&
			    route_status < 0)
				errno = route_errno;
			else if (interface_status < 0)
				errno = interface_errno;
		}
		return status;
	}

	/* A failed NVRAM metadata publication is the returned primary result. */
	errno = 0;
	return ops->publish_empty_address(context);
}

/*
 * A validated lease snapshot and successful NVRAM publication are the safe
 * boundary for resolver reconciliation. Reconcile on unchanged DNS too:
 * the prior renewal may have committed NVRAM but failed to publish/reload
 * resolv.conf, and the next identical lease must retry that side effect.
 */
static inline int
dhcp_lease_resolver_refresh_required(int snapshot_status,
				     int publish_status)
{
	return snapshot_status == 0 && publish_status == 0;
}


#endif /* PADAVAN_DHCP_LEASE_POLICY_H */
