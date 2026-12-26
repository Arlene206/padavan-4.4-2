#include <assert.h>
#include <errno.h>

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

static void
test_phy_reinitialization_gates_only_requested_interfaces(void)
{
	assert(!mtk_eth_restart_phy_ready(0, 1, 0));
	assert(!mtk_eth_restart_phy_ready(1, 0, 0));
	assert(mtk_eth_restart_phy_ready(1, 1, 0));
	assert(!mtk_eth_restart_phy_ready(1, 1, -EIO));
	assert(!mtk_eth_restart_phy_ready(1, 1, -ETIMEDOUT));
}

static void
test_missing_phy_device_returns_enodev(void)
{
	assert(mtk_eth_phy_device_status(1) == 0);
	assert(mtk_eth_phy_device_status(0) == -ENODEV);
}

static void
test_restart_first_error_keeps_the_first_failure(void)
{
	assert(mtk_eth_restart_record_error(0, -EIO) == -EIO);
	assert(mtk_eth_restart_record_error(-EIO, -ETIMEDOUT) == -EIO);
	assert(mtk_eth_restart_record_error(-EIO, 0) == -EIO);
	assert(mtk_eth_restart_record_error(0, 0) == 0);
}
static void
test_manual_open_retries_failed_phy_initialization_before_dma(void)
{
	assert(mtk_eth_phy_open_status(0, 0, 0) == -ENODEV);
	assert(mtk_eth_phy_open_status(0, 1, -EIO) == -ENODEV);
	assert(mtk_eth_phy_open_status(1, 0, -EIO) == 0);
	assert(mtk_eth_phy_open_status(1, 1, -EIO) == -EIO);
	assert(mtk_eth_phy_open_status(1, 1, 0) == 0);
}
static void
test_manual_open_retries_failed_hardware_initialization_before_dma(void)
{
	assert(mtk_eth_hw_init_required(0));
	assert(!mtk_eth_hw_init_required(1));
}

static void
test_dma_ring_release_requires_both_engines_to_be_idle(void)
{
	assert(mtk_eth_dma_resources_can_release(0, 0, -EBUSY));
	assert(mtk_eth_dma_resources_can_release(-ETIMEDOUT, 0, 0));
	assert(mtk_eth_dma_resources_can_release(0, -ETIMEDOUT, 0));
	assert(!mtk_eth_dma_resources_can_release(-ETIMEDOUT, -ETIMEDOUT,
						  -EBUSY));
}

static void
test_retained_dma_rings_are_reused_only_after_quiescence(void)
{
	assert(mtk_eth_dma_resources_reusable(0, -EBUSY));
	assert(mtk_eth_dma_resources_reusable(1, 0));
	assert(!mtk_eth_dma_resources_reusable(1, -EBUSY));
}
int
main(void)
{
	test_missing_or_administratively_down_interfaces_are_not_restarted();
	test_only_present_running_interfaces_are_restarted();
	test_phy_reinitialization_gates_only_requested_interfaces();
	test_missing_phy_device_returns_enodev();
	test_manual_open_retries_failed_phy_initialization_before_dma();
	test_manual_open_retries_failed_hardware_initialization_before_dma();
	test_dma_ring_release_requires_both_engines_to_be_idle();
	test_retained_dma_rings_are_reused_only_after_quiescence();
	test_restart_first_error_keeps_the_first_failure();
	return 0;
}
