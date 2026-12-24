#ifndef MINIUPNPD_REDIRECT_QUERY_POLICY_H
#define MINIUPNPD_REDIRECT_QUERY_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "miniupnpd_lease_time_policy.h"

#define MINIUPNPD_PORT_PROBE_UNKNOWN   (-1)
#define MINIUPNPD_PORT_PROBE_AVAILABLE 0
#define MINIUPNPD_PORT_PROBE_OCCUPIED  1

static inline int
miniupnpd_port_probe_status(int result)
{
	if (result < 0)
		return MINIUPNPD_PORT_PROBE_UNKNOWN;
	if (result > 0)
		return MINIUPNPD_PORT_PROBE_OCCUPIED;
	return MINIUPNPD_PORT_PROBE_AVAILABLE;
}

/* Only ENOENT proves a completed lookup miss; errno==0 is ambiguous. */
static inline int
miniupnpd_redirect_query_is_backend_error(int result, int query_errno)
{
	return result < 0 && query_errno != ENOENT;
}

/* A conflicting mapping or an occupied socket means try the next port. */
static inline int
miniupnpd_natpmp_redirect_result_is_retryable(int result)
{
	return result == -2 || result == -4;
}

/*
 * RFC 6886 section 3.4: a zero internal port deletes all mappings belonging
 * to the requester for the requested opcode's protocol. It must never cross
 * the UDP/TCP boundary. A nonzero internal port selects that exact mapping.
 */
static inline int
miniupnpd_natpmp_delete_mapping_matches(int mapping_proto,
                                        unsigned short mapping_iport,
                                        int requested_proto,
                                        unsigned short requested_iport)
{
	return mapping_proto == requested_proto &&
	       (requested_iport == 0 || mapping_iport == requested_iport);
}

/*
 * A matching mapping which is not marked as NAT-PMP-owned cannot be removed
 * through this protocol (for example, an administrator-managed mapping).
 */
static inline int
miniupnpd_natpmp_delete_mapping_is_owned(int client_address_matches,
                                         int natpmp_mapping)
{
	return client_address_matches && natpmp_mapping;
}

/*
 * Port-mapping descriptions are optional in some firewall backends. Treat a
 * missing or empty description as non-NAT-PMP and never read beyond its NUL.
 */
static inline int
miniupnpd_natpmp_description_is_owned(const char *description)
{
	return description != NULL &&
	       strncmp(description, "NAT-PMP", sizeof("NAT-PMP") - 1) == 0;
}



/*
 * RFC 6886 section 3.3: a failed mapping response did not assign a public
 * port or lifetime. Never echo the client's suggestion as if it succeeded.
 */
static inline void
miniupnpd_natpmp_clear_failed_mapping_fields(int result_code,
                                              unsigned short *external_port,
                                              unsigned int *lifetime)
{
	if (result_code == 0)
		return;
	if (external_port != NULL)
		*external_port = 0;
	if (lifetime != NULL)
		*lifetime = 0;
}

/*
 * RFC 6886 section 3.3: if a mapping already exists for this internal
 * endpoint, a retransmission must receive the assigned external port even
 * when it carries the original (now different) suggested port. A restricted
 * remote-host rule is not equivalent to an unrestricted NAT-PMP mapping.
 */
/*
 * Backends serialize an unrestricted IPv4 remote host differently:
 * iptables uses an empty string while nftables formats INADDR_ANY as
 * "0.0.0.0". Treat both (and the common "*" wildcard) identically.
 */
static inline int
miniupnpd_redirect_remote_host_is_unrestricted(const char *remote_host)
{
	return remote_host == NULL || remote_host[0] == '\0' ||
	       strcmp(remote_host, "0.0.0.0") == 0 ||
	       strcmp(remote_host, "*") == 0;
}

static inline int
miniupnpd_natpmp_existing_mapping_matches(
	const char *mapping_iaddr, const char *requested_iaddr,
	int mapping_proto, unsigned short mapping_iport,
	int requested_proto, unsigned short requested_iport,
	const char *remote_host)
{
	return mapping_iaddr != NULL && requested_iaddr != NULL &&
	       strcmp(mapping_iaddr, requested_iaddr) == 0 &&
	       mapping_proto == requested_proto &&
	       mapping_iport == requested_iport &&
	       miniupnpd_redirect_remote_host_is_unrestricted(remote_host);
}


/*
 * A NAT-PMP retry may find a mapping created by another control protocol.
 * Report its actual remaining lease, capped at the lifetime requested by the
 * retrying client. A permanent mapping (expiry zero) has no finite lease to
 * cap against and retains the requested lifetime.
 */
static inline int
miniupnpd_natpmp_existing_mapping_lifetime_at(
	unsigned int requested_lifetime, unsigned int expiry, time_t now,
	unsigned int *response_lifetime)
{
	unsigned int remaining;

	if (response_lifetime == NULL) {
		errno = EINVAL;
		return -1;
	}
	if (expiry == 0) {
		*response_lifetime = requested_lifetime;
		return 0;
	}
	if (miniupnpd_lease_remaining_from_time(now, expiry, &remaining) != 0)
		return -1;
	if (remaining == 0) {
		errno = ENOENT;
		return -1;
	}
	*response_lifetime = remaining < requested_lifetime
	                     ? remaining : requested_lifetime;
	return 0;
}

/* Wall-clock wrapper used by the NAT-PMP request path. */
static inline int
miniupnpd_natpmp_existing_mapping_lifetime(
	unsigned int requested_lifetime, unsigned int expiry,
	unsigned int *response_lifetime)
{
	time_t now;

	if (expiry == 0)
		return miniupnpd_natpmp_existing_mapping_lifetime_at(
			requested_lifetime, expiry, (time_t)0, response_lifetime);
	errno = 0;
	now = time(NULL);
	return miniupnpd_natpmp_existing_mapping_lifetime_at(
		requested_lifetime, expiry, now, response_lifetime);
}

/* Two-phase NAT-PMP lifetime-zero deletion plan. */
struct miniupnpd_natpmp_delete_entry
{
	unsigned short eport;
	int proto;
};

struct miniupnpd_natpmp_delete_plan
{
	struct miniupnpd_natpmp_delete_entry *entries;
	size_t count;
	size_t capacity;
};

static inline void
miniupnpd_natpmp_delete_plan_init(struct miniupnpd_natpmp_delete_plan *plan)
{
	plan->entries = NULL;
	plan->count = 0;
	plan->capacity = 0;
}

static inline void
miniupnpd_natpmp_delete_plan_reset(struct miniupnpd_natpmp_delete_plan *plan)
{
	free(plan->entries);
	miniupnpd_natpmp_delete_plan_init(plan);
}

static inline int
miniupnpd_natpmp_delete_plan_append(struct miniupnpd_natpmp_delete_plan *plan,
                                    unsigned short eport, int proto)
{
	size_t max_capacity = (size_t)-1 / sizeof(*plan->entries);
	size_t new_capacity;
	struct miniupnpd_natpmp_delete_entry *new_entries;

	if (!plan || plan->count > plan->capacity) {
		errno = EINVAL;
		return -1;
	}
	if (plan->count == plan->capacity) {
		if (plan->capacity >= max_capacity) {
			errno = ENOMEM;
			return -1;
		}
		if (plan->capacity == 0)
			new_capacity = max_capacity < 8 ? max_capacity : 8;
		else if (plan->capacity > max_capacity / 2)
			new_capacity = max_capacity;
		else
			new_capacity = plan->capacity * 2;
		if (new_capacity > max_capacity)
			new_capacity = max_capacity;
		if (new_capacity <= plan->count) {
			errno = ENOMEM;
			return -1;
		}
		new_entries = (struct miniupnpd_natpmp_delete_entry *)
			realloc(plan->entries, new_capacity * sizeof(*plan->entries));
		if (!new_entries) {
			if (errno == 0)
				errno = ENOMEM;
			return -1;
		}
		plan->entries = new_entries;
		plan->capacity = new_capacity;
	}
	plan->entries[plan->count].eport = eport;
	plan->entries[plan->count].proto = proto;
	plan->count++;
	return 0;
}

typedef int (*miniupnpd_natpmp_delete_callback)(void *context,
                                                unsigned short eport,
                                                int proto);

/*
 * RFC 6886 section 3.4 requires deleting as many mappings as possible.
 * Do not stop at the first backend failure; return the first failure only
 * after every staged entry has been attempted.
 */
static inline int
miniupnpd_natpmp_delete_plan_apply(
	const struct miniupnpd_natpmp_delete_plan *plan,
	miniupnpd_natpmp_delete_callback callback,
	void *context, size_t *failure_count)
{
	size_t i;
	size_t failures = 0;
	int first_errno = 0;

	if (failure_count)
		*failure_count = 0;
	if (!plan || !callback || !failure_count ||
	    plan->count > plan->capacity ||
	    (plan->count != 0 && !plan->entries)) {
		errno = EINVAL;
		return -1;
	}
	for (i = 0; i < plan->count; i++) {
		int callback_status;

		errno = 0;
		callback_status = callback(context, plan->entries[i].eport,
		                           plan->entries[i].proto);
		if (callback_status < 0) {
			int callback_errno = errno ? errno : EIO;

			if (first_errno == 0)
				first_errno = callback_errno;
			failures++;
		}
	}
	*failure_count = failures;
	if (failures != 0) {
		errno = first_errno;
		return -1;
	}
	return 0;
}

#endif /* MINIUPNPD_REDIRECT_QUERY_POLICY_H */
