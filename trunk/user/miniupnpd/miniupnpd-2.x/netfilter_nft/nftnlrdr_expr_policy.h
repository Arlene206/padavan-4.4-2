#ifndef MINIUPNPD_NFTNL_EXPR_POLICY_H
#define MINIUPNPD_NFTNL_EXPR_POLICY_H

#include <string.h>

/* Reject unsupported expressions instead of publishing a partial rule view. */
static inline int
miniupnpd_nft_expr_name_is_valid(const char *name)
{
	if (name == NULL)
		return 0;

	return strcmp(name, "cmp") == 0 ||
	       strcmp(name, "nat") == 0 ||
	       strcmp(name, "meta") == 0 ||
	       strcmp(name, "counter") == 0 ||
	       strcmp(name, "payload") == 0 ||
	       strcmp(name, "immediate") == 0;
}

#endif /* MINIUPNPD_NFTNL_EXPR_POLICY_H */
