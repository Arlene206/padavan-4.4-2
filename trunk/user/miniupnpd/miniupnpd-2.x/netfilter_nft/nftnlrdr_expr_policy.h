#ifndef MINIUPNPD_NFTNL_EXPR_POLICY_H
#define MINIUPNPD_NFTNL_EXPR_POLICY_H

/* libnftnl can return NULL for a missing expression-name attribute. */
static inline int
miniupnpd_nft_expr_name_is_valid(const char *name)
{
	return name != NULL && name[0] != '\0';
}

#endif /* MINIUPNPD_NFTNL_EXPR_POLICY_H */
