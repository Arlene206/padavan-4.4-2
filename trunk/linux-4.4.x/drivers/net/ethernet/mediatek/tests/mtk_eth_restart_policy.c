#include <assert.h>

#include "../mtk_eth_restart_policy.h"

static void
test_missing_or_administratively_down_interfaces_are_not_restarted(void)
{
	assert(!mtk_eth_restart_eligible(0, 0));
	assert(!mtk_eth_restart_eligible(0, 1));
	assert(!mtk_eth_restart_eligible(1, 0));
}

static void
test_only_present_running_interfaces_are_restarted(void)
{
	assert(mtk_eth_restart_eligible(1, 1));
	assert(!mtk_eth_dma_refcnt_release_eligible(0));
	assert(mtk_eth_dma_refcnt_release_eligible(1));
}

int
main(void)
{
	test_missing_or_administratively_down_interfaces_are_not_restarted();
	test_only_present_running_interfaces_are_restarted();
	return 0;
}
