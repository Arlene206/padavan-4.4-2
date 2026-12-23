#ifndef MINIUPNPD_NFTNL_RULE_POLICY_H
#define MINIUPNPD_NFTNL_RULE_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

/* NFT_RULE_ATTR_USERDATA is a length-delimited byte string, not owned text. */
static inline int
miniupnpd_nft_userdata_dup(const void *data, size_t length, char **copy_out)
{
	char *copy;

	if (copy_out == NULL) {
		errno = EINVAL;
		return -1;
	}
	*copy_out = NULL;
	if (data == NULL && length != 0) {
		errno = EINVAL;
		return -1;
	}
	if (length == 0)
		return 0;
	if (length == (size_t)-1) {
		errno = EOVERFLOW;
		return -1;
	}

	copy = malloc(length + 1);
	if (copy == NULL)
		return -1;
	memcpy(copy, data, length);
	copy[length] = '\0';
	*copy_out = copy;
	return 0;
}

#endif /* MINIUPNPD_NFTNL_RULE_POLICY_H */
