/* SPDX-License-Identifier: GPL-2.0 */
#ifndef PADAVAN_WAN6_NATIVE_ROUTE_POLICY_H
#define PADAVAN_WAN6_NATIVE_ROUTE_POLICY_H

#include <errno.h>
#include "service_start_status.h"

enum wan6_native_route_kind {
	WAN6_NATIVE_ROUTE_STATIC_GATEWAY = 0,
	WAN6_NATIVE_ROUTE_STATIC_DEFAULT,
	WAN6_NATIVE_ROUTE_DHCP_FALLBACK,
	WAN6_NATIVE_ROUTE_COUNT
};

struct wan6_native_route_state {
	unsigned char added[WAN6_NATIVE_ROUTE_COUNT];
};

typedef int (*wan6_native_route_delete_fn)(
	void *context, enum wan6_native_route_kind kind);

/*
 * Only a successful add is owned by this attempt. In particular, EEXIST or
 * another add failure must never authorize rollback to delete a pre-existing
 * route that belongs to RA or another network component.
 */
static inline int
wan6_native_route_note_add(struct wan6_native_route_state *state,
			   enum wan6_native_route_kind kind, int add_status)
{
	if (!state || kind < WAN6_NATIVE_ROUTE_STATIC_GATEWAY ||
	    kind >= WAN6_NATIVE_ROUTE_COUNT)
		return EINVAL;
	if (add_status == 0)
		state->added[kind] = 1;
	return add_status;
}

/*
 * Undo only routes installed by this startup attempt, in reverse publication
 * order. Continue independent deletes after an error and retain failed entries
 * in the state so a caller can safely retry the incomplete cleanup.
 */
static inline int
wan6_native_route_rollback(struct wan6_native_route_state *state,
			   wan6_native_route_delete_fn delete_route,
			   void *context, int *rollback_status)
{
	static const enum wan6_native_route_kind rollback_order[] = {
		WAN6_NATIVE_ROUTE_DHCP_FALLBACK,
		WAN6_NATIVE_ROUTE_STATIC_DEFAULT,
		WAN6_NATIVE_ROUTE_STATIC_GATEWAY
	};
	unsigned int i;
	int status, first_status = 0, first_errno = 0;
	enum wan6_native_route_kind kind;

	if (rollback_status)
		*rollback_status = 0;
	if (!state || !delete_route)
		return EINVAL;

	for (i = 0; i < sizeof(rollback_order) / sizeof(rollback_order[0]); ++i) {
		kind = rollback_order[i];
		if (!state->added[kind])
			continue;
		errno = 0;
		status = delete_route(context, kind);
		if (status == 0)
			state->added[kind] = 0;
		else if (first_status == 0) {
			first_status = status;
			first_errno = rc_service_start_status_errno(status, errno);
		}
	}
	if (rollback_status)
		*rollback_status = first_status;
	if (first_status != 0)
		errno = first_errno > 0 ? first_errno : EIO;
	return first_status;
}

#endif /* PADAVAN_WAN6_NATIVE_ROUTE_POLICY_H */
