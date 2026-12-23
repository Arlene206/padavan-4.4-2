#ifndef MINIUPNPD_REDIRECT_QUERY_POLICY_H
#define MINIUPNPD_REDIRECT_QUERY_POLICY_H

#include <errno.h>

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

/* A miss is distinct from an unavailable firewall/cache backend. */
static inline int
miniupnpd_redirect_query_is_backend_error(int result, int query_errno)
{
	return result < 0 && query_errno != 0 && query_errno != ENOENT;
}

#endif /* MINIUPNPD_REDIRECT_QUERY_POLICY_H */
