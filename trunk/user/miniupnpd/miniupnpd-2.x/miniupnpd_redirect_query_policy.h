#ifndef MINIUPNPD_REDIRECT_QUERY_POLICY_H
#define MINIUPNPD_REDIRECT_QUERY_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <stdlib.h>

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

#endif /* MINIUPNPD_REDIRECT_QUERY_POLICY_H */
