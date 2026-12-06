#ifndef MTK_ETH_RESTART_POLICY_H
#define MTK_ETH_RESTART_POLICY_H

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

#endif
