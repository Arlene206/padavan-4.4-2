#ifndef XL2TPD_LNS_RELOAD_POLICY_H
#define XL2TPD_LNS_RELOAD_POLICY_H

#include <errno.h>
#include <stdlib.h>

struct lns;

struct xl2tpd_lns_retired_config {
	struct xl2tpd_lns_retired_config *next;
	struct lns *config;
};

/* Existing tunnels hold raw pointers; retain replaced objects until exit. */
static inline int
xl2tpd_lns_reload_publish(struct lns **active,
			  struct xl2tpd_lns_retired_config **retired,
			  struct lns *candidate)
{
	struct xl2tpd_lns_retired_config *entry;

	if (!active || !retired) {
		errno = EINVAL;
		return EINVAL;
	}
	if (*active == candidate) {
		errno = 0;
		return 0;
	}
	if (*active) {
		entry = malloc(sizeof(*entry));
		if (!entry) {
			errno = ENOMEM;
			return ENOMEM;
		}
		entry->config = *active;
		entry->next = *retired;
		*retired = entry;
	}
	*active = candidate;
	errno = 0;
	return 0;
}

#endif
