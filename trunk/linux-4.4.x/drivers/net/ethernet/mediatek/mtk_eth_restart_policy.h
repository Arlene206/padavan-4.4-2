#ifndef MTK_ETH_RESTART_POLICY_H
#define MTK_ETH_RESTART_POLICY_H

#ifdef __KERNEL__
#include <linux/errno.h>
#else
#include <errno.h>
#endif

/*
 * A reset worker must only balance ndo_stop/ndo_open for registered devices
 * that were administratively running before the reset.
 */
static inline int
mtk_eth_restart_eligible(int netdev_present, int interface_running)
{
	return netdev_present && interface_running;
}

static inline int
mtk_eth_dma_refcnt_release_eligible(int refcnt_held)
{
	return refcnt_held != 0;
}

/* Preserve the earliest failure while independent interfaces are recovered. */
static inline int
mtk_eth_restart_record_error(int first_error, int status)
{
	return first_error ? first_error : status;
}

/* Reopen only an originally active interface with a present, initialized PHY. */
static inline int
mtk_eth_restart_phy_ready(int restart_requested, int phy_present,
			  int phy_init_status)
{
	return restart_requested && phy_present && phy_init_status == 0;
}

/* A PHY-dependent callback must fail safely after a runtime reconnect error. */
static inline int
mtk_eth_phy_device_status(int phy_present)
{
	return phy_present ? 0 : -ENODEV;
}

/* Manual open retries a PHY init failed during reset before starting DMA. */
static inline int
mtk_eth_phy_open_status(int phy_present, int retry_pending, int retry_status)
{
	if (!phy_present)
		return -ENODEV;
	return retry_pending ? retry_status : 0;
}

/* A reset may leave the shared MAC/PHY engine deinitialized after failure. */
static inline int
mtk_eth_hw_init_required(int hw_init_complete)
{
	return !hw_init_complete;
}

/* Do not release DMA descriptor memory until both engines are confirmed idle. */
static inline int
mtk_eth_dma_resources_can_release(int qdma_stop_status, int pdma_stop_status,
				  int recovery_wait_status)
{
	return (!qdma_stop_status && !pdma_stop_status) ||
	       !recovery_wait_status;
}

/* Retained rings are reusable only after the hardware has become quiescent. */
static inline int
mtk_eth_dma_resources_reusable(int resources_allocated, int quiesce_status)
{
	return !resources_allocated || quiesce_status == 0;
}

#endif
