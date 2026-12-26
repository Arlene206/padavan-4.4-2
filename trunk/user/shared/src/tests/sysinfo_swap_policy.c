#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <sys/sysinfo.h>

#include "sysinfo_swap_policy.h"

static int
fake_sysinfo_failure(struct sysinfo *info)
{
	(void)info;
	return -1;
}

static int
fake_sysinfo_with_swap(struct sysinfo *info)
{
	memset(info, 0, sizeof(*info));
	info->totalswap = 4096;
	return 0;
}

static int
fake_sysinfo_without_swap(struct sysinfo *info)
{
	memset(info, 0, sizeof(*info));
	return 0;
}

int
main(void)
{
	assert(shutils_sysinfo_swap_size(fake_sysinfo_failure) == 0);
	assert(shutils_sysinfo_swap_size(fake_sysinfo_with_swap) == 4096);
	assert(shutils_sysinfo_swap_size(fake_sysinfo_without_swap) == 0);
	assert(shutils_sysinfo_swap_size(NULL) == 0);
	puts("sysinfo swap-size failure and value policy regression: PASS");
	return 0;
}
