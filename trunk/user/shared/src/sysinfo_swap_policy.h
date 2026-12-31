#ifndef PADAVAN_SYSINFO_SWAP_POLICY_H
#define PADAVAN_SYSINFO_SWAP_POLICY_H

#include <stddef.h>
#include <sys/sysinfo.h>

typedef int (*shutils_sysinfo_get_fn)(struct sysinfo *info);

/* A failed sysinfo() call leaves its output undefined; never inspect it. */
static inline unsigned long
shutils_sysinfo_swap_size(shutils_sysinfo_get_fn get_info)
{
	struct sysinfo info;

	if (get_info == NULL || get_info(&info) != 0)
		return 0;
	return info.totalswap > 0 ? (unsigned long)info.totalswap : 0;
}

#endif /* PADAVAN_SYSINFO_SWAP_POLICY_H */
