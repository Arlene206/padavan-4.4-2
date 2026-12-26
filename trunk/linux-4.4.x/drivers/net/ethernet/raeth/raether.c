/* Copyright  2016 MediaTek Inc.
 * Author: Nelson Chang <nelson.chang@mediatek.com>
 * Author: Carlos Huang <carlos.huang@mediatek.com>
 * Author: Harry Huang <harry.huang@mediatek.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */
#include "raether.h"
#include <linux/rtnetlink.h>
#include <linux/pm_runtime.h>
#include <linux/capability.h>
#include "ra_mac.h"
#include "ra_ioctl.h"
#include "ra_switch.h"
#include "ra_switch_mdio_policy.h"
#include "mii_mgr_phy_address_policy.h"
#include "ra_desc_policy.h"
#include "raeth_irq_policy.h"
#include "raeth_pdma_rx_target_policy.h"
#include "raeth_pdma_rx_length_policy.h"
#include "raeth_rx_budget_policy.h"
#include "raeth_private_ioctl_access_policy.h"
#include "raeth_mdio_ioctl_status_policy.h"
#include "raeth_mdio_cl45_address_policy.h"
#include "raeth_lan_ip_ioctl_policy.h"
#include "raeth_esw_rate_ioctl_policy.h"
#include "raeth_esw_reg_offset_policy.h"
#include "raether_hwlro.h"
#include "ra_ethtool.h"

void __iomem *ethdma_sysctl_base;
#if defined(CONFIG_RA_HW_NAT)  || defined(CONFIG_RA_HW_NAT_MODULE)
EXPORT_SYMBOL(ethdma_sysctl_base);
#endif
void __iomem *ethdma_frame_engine_base;
#if defined(CONFIG_RA_HW_NAT)  || defined(CONFIG_RA_HW_NAT_MODULE)
EXPORT_SYMBOL(ethdma_frame_engine_base);
#endif
struct net_device *dev_raether;
#if defined(CONFIG_RA_HW_NAT)  || defined(CONFIG_RA_HW_NAT_MODULE)
EXPORT_SYMBOL(dev_raether);
#endif
void __iomem *ethdma_mac_base;

static int pending_recv;

/* LRO support */
unsigned int lan_ip;
struct lro_para_struct lro_para;
int lro_flush_needed;
u32 gmac1_txq_num;
EXPORT_SYMBOL(gmac1_txq_num);
u32 gmac1_txq_txd_num;
EXPORT_SYMBOL(gmac1_txq_txd_num);
u32 gmac1_txd_num;
EXPORT_SYMBOL(gmac1_txd_num);
u32 gmac2_txq_num;
EXPORT_SYMBOL(gmac2_txq_num);
u32 gmac2_txq_txd_num;
EXPORT_SYMBOL(gmac2_txq_txd_num);
u32 gmac2_txd_num;
EXPORT_SYMBOL(gmac2_txd_num);
u32 num_rx_desc;
EXPORT_SYMBOL(num_rx_desc);
u32 num_tx_max_process;
EXPORT_SYMBOL(num_tx_max_process);
u32 num_tx_desc;
EXPORT_SYMBOL(num_tx_desc);
u32 total_txq_num;
EXPORT_SYMBOL(total_txq_num);

static const char *const mtk_clks_source_name[] = {
	"ethif", "esw", "gp0", "gp1", "gp2",
	"sgmii_tx250m", "sgmii_rx250m", "sgmii_cdr_ref", "sgmii_cdr_fb",
	"sgmii1_tx250m", "sgmii1_rx250m", "sgmii1_cdr_ref", "sgmii1_cdr_fb",
	"trgpll", "sgmipll", "eth1pll", "eth2pll", "eth", "sgmiitop"
};

/* reset frame engine */
static void fe_reset(void)
{
	u32 val = 0;

	val = sys_reg_read(RSTCTRL);
	val = val | RALINK_FE_RST | RALINK_PPE_RST;
	sys_reg_write(RSTCTRL, val);
	udelay(10);

	val = val & ~(RALINK_FE_RST | RALINK_PPE_RST);
	sys_reg_write(RSTCTRL, val);
	udelay(1000);
}

static void fe_gmac_reset(void)
{
	u32 val = 0;

	val = sys_reg_read(RSTCTRL);
	val |= RALINK_ETH_RST;
	sys_reg_write(RSTCTRL, val);
	udelay(10);

	val &= ~(RALINK_ETH_RST);
	sys_reg_write(RSTCTRL, val);
	udelay(1000);
}

/* Set the hardware MAC address. */
static int ei_set_mac_addr(struct net_device *dev, void *p)
{
	struct sockaddr *addr = p;

	if (!is_valid_ether_addr(addr->sa_data))
		return -EADDRNOTAVAIL;

	memcpy(dev->dev_addr, addr->sa_data, dev->addr_len);
	if (netif_running(dev))
		return -EBUSY;

	set_mac_address(dev->dev_addr);

	return 0;
}

static int ei_set_mac2_addr(struct net_device *dev, void *p)
{
	struct sockaddr *addr = p;

	if (!is_valid_ether_addr(addr->sa_data))
		return -EADDRNOTAVAIL;

	memcpy(dev->dev_addr, addr->sa_data, dev->addr_len);
	if (netif_running(dev))
		return -EBUSY;

	set_mac2_address(dev->dev_addr);

	return 0;
}

static int rt_get_skb_header(struct sk_buff *skb, void **iphdr, void **tcph,
			     u64 *hdr_flags, void *priv)
{
	struct iphdr *iph = NULL;
	int vhdr_len = 0;

	/* Make sure that this packet is Ethernet II, is not VLAN
	 * tagged, is IPv4, has a valid IP header, and is TCP.
	 */
	if (skb->protocol == 0x0081)
		vhdr_len = VLAN_HLEN;

	iph = (struct iphdr *)(skb->data + vhdr_len);
	if (iph->daddr != lro_para.lan_ip1)
		return -1;
	if (iph->protocol != IPPROTO_TCP)
		return -1;

	*iphdr = iph;
	*tcph = skb->data + (iph->ihl << 2) + vhdr_len;
	*hdr_flags = LRO_IPV4 | LRO_TCP;

	lro_flush_needed = 1;
	return 0;
}

static void ei_sw_lro_init(struct net_device *dev)
{
	struct END_DEVICE *ei_local = netdev_priv(dev);

	ei_local->lro_mgr.dev = dev;
	memset(&ei_local->lro_mgr.stats, 0, sizeof(ei_local->lro_mgr.stats));
	ei_local->lro_mgr.features = LRO_F_NAPI;
	ei_local->lro_mgr.ip_summed = CHECKSUM_UNNECESSARY;
	ei_local->lro_mgr.ip_summed_aggr = CHECKSUM_UNNECESSARY;
	ei_local->lro_mgr.max_desc = ARRAY_SIZE(ei_local->lro_arr);
	ei_local->lro_mgr.max_aggr = 64;
	ei_local->lro_mgr.frag_align_pad = 0;
	ei_local->lro_mgr.lro_arr = ei_local->lro_arr;
	ei_local->lro_mgr.get_skb_header = rt_get_skb_header;
	lro_flush_needed = 0;
}

static void ei_reset_statistics(struct END_DEVICE *ei_local)
{
	ei_local->stat.tx_packets = 0;
	ei_local->stat.tx_bytes = 0;
	ei_local->stat.tx_dropped = 0;
	ei_local->stat.tx_errors = 0;
	ei_local->stat.tx_aborted_errors = 0;
	ei_local->stat.tx_carrier_errors = 0;
	ei_local->stat.tx_fifo_errors = 0;
	ei_local->stat.tx_heartbeat_errors = 0;
	ei_local->stat.tx_window_errors = 0;

	ei_local->stat.rx_packets = 0;
	ei_local->stat.rx_bytes = 0;
	ei_local->stat.rx_dropped = 0;
	ei_local->stat.rx_errors = 0;
	ei_local->stat.rx_length_errors = 0;
	ei_local->stat.rx_over_errors = 0;
	ei_local->stat.rx_crc_errors = 0;
	ei_local->stat.rx_frame_errors = 0;
	ei_local->stat.rx_fifo_errors = 0;
	ei_local->stat.rx_missed_errors = 0;

	ei_local->stat.collisions = 0;
}

static inline void fe_rx_desc_init(struct PDMA_rxdesc *rx_ring,
				   dma_addr_t dma_addr)
{
	rx_ring->rxd_info1.PDP0 = dma_addr;
	rx_ring->rxd_info2.PLEN0 = MAX_RX_LENGTH;
	rx_ring->rxd_info2.LS0 = 0;
	rx_ring->rxd_info2.DDONE_bit = 0;
}

static int rt2880_eth_recv(struct net_device *dev,
			   struct napi_struct *napi, int budget)
{
	struct END_DEVICE *ei_local = netdev_priv(dev);
	struct net_device *pseudo_dev;
	struct sk_buff *rx_skb;
	unsigned int length = 0;
	int rx_processed = 0;
	struct PDMA_rxdesc *rx_ring, *rx_ring_next;
	unsigned int rx_dma_owner_idx, rx_next_idx;
	void *rx_data, *rx_data_next, *new_data;
	unsigned int skb_size;

#ifdef CONFIG_RAETH_RW_PDMAPTR_FROM_VAR
	rx_dma_owner_idx = (ei_local->rx_calc_idx[0] + 1) % num_rx_desc;
#else
	rx_dma_owner_idx = (sys_reg_read(RAETH_RX_CALC_IDX0) + 1) % num_rx_desc;
#endif
	rx_ring = &ei_local->rx_ring[0][rx_dma_owner_idx];
	rx_data = ei_local->netrx_skb_data[0][rx_dma_owner_idx];

	skb_size = SKB_DATA_ALIGN(MAX_RX_LENGTH + NET_IP_ALIGN + NET_SKB_PAD) +
	    SKB_DATA_ALIGN(sizeof(struct skb_shared_info));

	for (;;) {
		dma_addr_t dma_addr;

		if (raeth_rx_budget_exhausted(rx_processed, budget) ||
		    (rx_ring->rxd_info2.DDONE_bit == 0))
			break;
		rx_processed++;

		rx_next_idx = (rx_dma_owner_idx + 1) % num_rx_desc;
		rx_ring_next = &ei_local->rx_ring[0][rx_next_idx];
		rx_data_next = ei_local->netrx_skb_data[0][rx_next_idx];
		prefetch(rx_ring_next);

		/* We have to check the free memory size is big enough
		 * before pass the packet to cpu
		 */
		new_data = raeth_alloc_skb_data(skb_size, GFP_ATOMIC);

		if (unlikely(!new_data)) {
			pr_err("skb not available...\n");
			goto skb_err;
		}

		dma_addr = dma_map_single(dev->dev.parent,
					  new_data + NET_SKB_PAD,
					  MAX_RX_LENGTH, DMA_FROM_DEVICE);

		if (unlikely(dma_mapping_error(dev->dev.parent, dma_addr))) {
			pr_err("[%s]dma_map_single() failed...\n", __func__);
			raeth_free_skb_data(new_data);
			goto skb_err;
		}

		rx_skb = raeth_build_skb(rx_data, skb_size);

		if (unlikely(!rx_skb)) {
			dma_unmap_single(dev->dev.parent,
					 dma_addr,
					 MAX_RX_LENGTH, DMA_FROM_DEVICE);
			raeth_free_skb_data(new_data);
			pr_err("build_skb failed\n");
			goto skb_err;
		}
		skb_reserve(rx_skb, NET_SKB_PAD + NET_IP_ALIGN);

		length = rx_ring->rxd_info2.PLEN0;
		dma_unmap_single(dev->dev.parent,
				 rx_ring->rxd_info1.PDP0,
				 MAX_RX_LENGTH, DMA_FROM_DEVICE);

		prefetch(rx_skb->data);

		/* Reject unrouteable GE2 frames before touching the packet payload. */
		pseudo_dev = ei_local->pseudo_dev;
		if (unlikely(!raeth_pdma_rx_target_valid(
				rx_ring->rxd_info4.SP, pseudo_dev != NULL))) {
			pr_info("dropping GE2 packet: pseudo interface unavailable\n");
			dev_kfree_skb_any(rx_skb);
			ei_local->stat.rx_dropped++;
			goto rx_recycle;
		}

		/* Never let an RX descriptor extend skb tail beyond its DMA mapping. */
		if (unlikely(!raeth_pdma_rx_length_valid(length, MAX_RX_LENGTH, ETH_HLEN))) {
			pr_err_ratelimited("dropping RX frame with invalid length %u (mapped %u)\n",
					   length, MAX_RX_LENGTH);
			dev_kfree_skb_any(rx_skb);
			if (rx_ring->rxd_info4.SP == 2) {
				struct PSEUDO_ADAPTER *p_ad = netdev_priv(pseudo_dev);

				p_ad->stat.rx_dropped++;
				p_ad->stat.rx_length_errors++;
			} else {
				ei_local->stat.rx_dropped++;
				ei_local->stat.rx_length_errors++;
			}
			goto rx_recycle;
		}

		/* skb processing */
		skb_put(rx_skb, length);

		if (rx_ring->rxd_info4.SP == 2) {
			rx_skb->dev = pseudo_dev;
			rx_skb->protocol = eth_type_trans(rx_skb, pseudo_dev);
		} else {
			rx_skb->dev = dev;
			rx_skb->protocol = eth_type_trans(rx_skb, dev);
		}

		/* rx checksum offload */
		if (rx_ring->rxd_info4.L4VLD)
			rx_skb->ip_summed = CHECKSUM_UNNECESSARY;
		else
			rx_skb->ip_summed = CHECKSUM_NONE;

#if defined(CONFIG_RA_HW_NAT)  || defined(CONFIG_RA_HW_NAT_MODULE)
		if (ra_sw_nat_hook_rx) {
			if (IS_SPACE_AVAILABLE_HEAD(rx_skb)) {
				*(uint32_t *)(FOE_INFO_START_ADDR_HEAD(rx_skb)) =
					*(uint32_t *)&rx_ring->rxd_info4;
				FOE_ALG_HEAD(rx_skb) = 0;
				FOE_MAGIC_TAG_HEAD(rx_skb) = FOE_MAGIC_GE;
				FOE_TAG_PROTECT_HEAD(rx_skb) = TAG_PROTECT;
			}
			if (IS_SPACE_AVAILABLE_TAIL(rx_skb)) {
				*(uint32_t *)(FOE_INFO_START_ADDR_TAIL(rx_skb) + 2) =
					*(uint32_t *)&rx_ring->rxd_info4;
				FOE_ALG_TAIL(rx_skb) = 0;
				FOE_MAGIC_TAG_TAIL(rx_skb) = FOE_MAGIC_GE;
				FOE_TAG_PROTECT_TAIL(rx_skb) = TAG_PROTECT;
			}
		}
#endif

	if (ei_local->features & FE_HW_VLAN_RX) {
		if (rx_ring->rxd_info2.TAG)
			__vlan_hwaccel_put_tag(rx_skb,
					       htons(ETH_P_8021Q),
					       rx_ring->rxd_info3.VID);
	}

/* ra_sw_nat_hook_rx return 1 --> continue
 * ra_sw_nat_hook_rx return 0 --> FWD & without netif_rx
 */
#if defined(CONFIG_RA_HW_NAT)  || defined(CONFIG_RA_HW_NAT_MODULE)
		if ((!ra_sw_nat_hook_rx) ||
		    (ra_sw_nat_hook_rx && ra_sw_nat_hook_rx(rx_skb))) {
#endif
			if (!(ei_local->features & FE_SW_LRO)) {
				if (ei_local->features & FE_INT_NAPI)
					/* napi_gro_receive(napi, rx_skb); */
					netif_receive_skb(rx_skb);
				else
					netif_rx(rx_skb);

			} else {
				if (likely(rx_skb->ip_summed ==
					   CHECKSUM_UNNECESSARY)) {
					lro_receive_skb(&ei_local->lro_mgr,
							rx_skb, NULL);
				} else {
					if (ei_local->features & FE_INT_NAPI)
						/* napi_gro_receive(napi, rx_skb); */
						netif_receive_skb(rx_skb);
					else
						netif_rx(rx_skb);
				}
			}
#if defined(CONFIG_RA_HW_NAT)  || defined(CONFIG_RA_HW_NAT_MODULE)
		}
#endif

		if (rx_ring->rxd_info4.SP == 2) {
			struct PSEUDO_ADAPTER *p_ad = netdev_priv(pseudo_dev);

			p_ad->stat.rx_packets++;
			p_ad->stat.rx_bytes += length;
		} else {
			ei_local->stat.rx_packets++;
			ei_local->stat.rx_bytes += length;
		}

rx_recycle:
		/* init RX desc. */
		fe_rx_desc_init(rx_ring, dma_addr);
		ei_local->netrx_skb_data[0][rx_dma_owner_idx] = new_data;

		/* make sure that all changes to the dma ring are flushed before
		 * we continue
		 */
		wmb();

		sys_reg_write(RAETH_RX_CALC_IDX0, rx_dma_owner_idx);
#ifdef CONFIG_RAETH_RW_PDMAPTR_FROM_VAR
		ei_local->rx_calc_idx[0] = rx_dma_owner_idx;
#endif

		/* Update to Next packet point that was received.
		 */
#ifdef CONFIG_RAETH_RW_PDMAPTR_FROM_VAR
		rx_dma_owner_idx = rx_next_idx;
#else
		rx_dma_owner_idx =
		    (sys_reg_read(RAETH_RX_CALC_IDX0) + 1) % num_rx_desc;
#endif

		/* use prefetched variable */
		rx_ring = rx_ring_next;
		rx_data = rx_data_next;
	}			/* for */

	if (lro_flush_needed) {
		ei_lro_flush_all(&ei_local->lro_mgr);
		lro_flush_needed = 0;
	}

	return rx_processed;

skb_err:
	/* Use GE1 statistics if GE2 has no registered pseudo interface. */
	pseudo_dev = ei_local->pseudo_dev;
	if (rx_ring->rxd_info4.SP == 2 && pseudo_dev) {
		struct PSEUDO_ADAPTER *p_ad = netdev_priv(pseudo_dev);

		p_ad->stat.rx_dropped++;
	} else {
		ei_local->stat.rx_dropped++;
	}

	/* Discard the rx packet */
	fe_rx_desc_init(rx_ring, rx_ring->rxd_info1.PDP0);

	/* make sure that all changes to the dma ring
	 * are flushed before we continue
	 */
	wmb();

	sys_reg_write(RAETH_RX_CALC_IDX0, rx_dma_owner_idx);
#ifdef CONFIG_RAETH_RW_PDMAPTR_FROM_VAR
	ei_local->rx_calc_idx[0] = rx_dma_owner_idx;
#endif

	return (budget + 1);
}

static int raeth_poll_full(struct napi_struct *napi, int budget)
{
	struct END_DEVICE *ei_local =
	    container_of(napi, struct END_DEVICE, napi);
	struct net_device *netdev = ei_local->netdev;
	unsigned long reg_int_val_rx, reg_int_val_tx;
	unsigned long reg_int_mask_rx, reg_int_mask_tx;
	unsigned long flags;
	int tx_done = 0, rx_done = 0;

	reg_int_val_tx = sys_reg_read(ei_local->fe_tx_int_status);
	reg_int_val_rx = sys_reg_read(ei_local->fe_rx_int_status);

	if (reg_int_val_tx & ei_local->tx_mask) {
		/* Clear TX interrupt status */
		sys_reg_write(ei_local->fe_tx_int_status, (TX_DLY_INT | TX_DONE_INT0));
		tx_done = ei_local->ei_xmit_housekeeping(netdev,
							 num_tx_max_process);
	}

	if (reg_int_val_rx & ei_local->rx_mask) {
		/* Clear RX interrupt status */
		sys_reg_write(ei_local->fe_rx_int_status, RX_INT_ALL);
		rx_done = ei_local->ei_eth_recv(netdev, napi, budget);
	}

	if (rx_done >= budget)
		return budget;

	napi_complete(napi);

	spin_lock_irqsave(&ei_local->irq_lock, flags);

	/* Enable TX/RX interrupts */
	reg_int_mask_tx = sys_reg_read(ei_local->fe_tx_int_enable);
	sys_reg_write(ei_local->fe_tx_int_enable,
		      reg_int_mask_tx | ei_local->tx_mask);
	reg_int_mask_rx = sys_reg_read(ei_local->fe_rx_int_enable);
	sys_reg_write(ei_local->fe_rx_int_enable,
		      reg_int_mask_rx | ei_local->rx_mask);

	spin_unlock_irqrestore(&ei_local->irq_lock, flags);

	return rx_done;
}

static int raeth_poll_rx_rss0(struct napi_struct *napi, int budget)
{
	struct END_DEVICE *ei_local =
	    container_of(napi, struct END_DEVICE, napi_rx_rss0);
	struct net_device *netdev = ei_local->netdev;
	unsigned long reg_int_mask_rx;
	unsigned long flags;
	int rx_done = 0;

	rx_done = ei_local->ei_eth_recv_rss0(netdev, napi, budget);
	if (rx_done >= budget)
		return budget;

	napi_complete(napi);

	spin_lock_irqsave(&ei_local->irq_lock, flags);

	/* Enable RX interrupt */
	reg_int_mask_rx = sys_reg_read(ei_local->fe_rx_int_enable);
	sys_reg_write(ei_local->fe_rx_int_enable,
		      (reg_int_mask_rx | RING0_RX_DLY_INT));

	spin_unlock_irqrestore(&ei_local->irq_lock, flags);

	return rx_done;
}

static int raeth_poll_rx_rss1(struct napi_struct *napi, int budget)
{
	struct END_DEVICE *ei_local =
	    container_of(napi, struct END_DEVICE, napi_rx_rss1);
	struct net_device *netdev = ei_local->netdev;
	unsigned long reg_int_mask_rx;
	unsigned long flags;
	int rx_done = 0;

	rx_done = ei_local->ei_eth_recv_rss1(netdev, napi, budget);
	if (rx_done >= budget)
		return budget;

	napi_complete(napi);

	spin_lock_irqsave(&ei_local->irq_lock, flags);

	/* Enable RX interrupt */
	reg_int_mask_rx = sys_reg_read(ei_local->fe_rx_int_enable);
	sys_reg_write(ei_local->fe_rx_int_enable,
		      (reg_int_mask_rx | RING1_RX_DLY_INT));

	spin_unlock_irqrestore(&ei_local->irq_lock, flags);

	return rx_done;
}

static int raeth_poll_rx_rss2(struct napi_struct *napi, int budget)
{
	struct END_DEVICE *ei_local =
	    container_of(napi, struct END_DEVICE, napi_rx_rss2);
	struct net_device *netdev = ei_local->netdev;
	unsigned long reg_int_mask_rx;
	unsigned long flags;
	int rx_done = 0;

	rx_done = ei_local->ei_eth_recv_rss2(netdev, napi, budget);
	if (rx_done >= budget)
		return budget;

	napi_complete(napi);

	spin_lock_irqsave(&ei_local->irq_lock, flags);

	/* Enable RX interrupt */
	reg_int_mask_rx = sys_reg_read(ei_local->fe_rx_int_enable);
	sys_reg_write(ei_local->fe_rx_int_enable,
		      (reg_int_mask_rx | RING2_RX_DLY_INT));

	spin_unlock_irqrestore(&ei_local->irq_lock, flags);

	return rx_done;
}

static int raeth_poll_rx_rss3(struct napi_struct *napi, int budget)
{
	struct END_DEVICE *ei_local =
	    container_of(napi, struct END_DEVICE, napi_rx_rss3);
	struct net_device *netdev = ei_local->netdev;
	unsigned long reg_int_mask_rx;
	unsigned long flags;
	int rx_done = 0;

	rx_done = ei_local->ei_eth_recv_rss3(netdev, napi, budget);
	if (rx_done >= budget)
		return budget;

	napi_complete(napi);

	spin_lock_irqsave(&ei_local->irq_lock, flags);

	/* Enable RX interrupt */
	reg_int_mask_rx = sys_reg_read(ei_local->fe_rx_int_enable);
	sys_reg_write(ei_local->fe_rx_int_enable,
		      (reg_int_mask_rx | RING3_RX_DLY_INT));

	spin_unlock_irqrestore(&ei_local->irq_lock, flags);

	return rx_done;
}

static int raeth_poll_rx(struct napi_struct *napi, int budget)
{
	struct END_DEVICE *ei_local =
	    container_of(napi, struct END_DEVICE, napi_rx);
	struct net_device *netdev = ei_local->netdev;
	unsigned long reg_int_mask_rx;
	unsigned long flags;
	int rx_done = 0;

	rx_done = ei_local->ei_eth_recv(netdev, napi, budget);
	if (rx_done >= budget)
		return budget;

	napi_complete(napi);

	spin_lock_irqsave(&ei_local->irq_lock, flags);

	/* Enable RX interrupt */
	reg_int_mask_rx = sys_reg_read(ei_local->fe_rx_int_enable);
	sys_reg_write(ei_local->fe_rx_int_enable,
		      (reg_int_mask_rx | ei_local->rx_mask));

	spin_unlock_irqrestore(&ei_local->irq_lock, flags);

	return rx_done;
}

static int raeth_poll_tx(struct napi_struct *napi, int budget)
{
	struct END_DEVICE *ei_local =
	    container_of(napi, struct END_DEVICE, napi_tx);
	struct net_device *netdev = ei_local->netdev;
	unsigned long reg_int_val_tx;
	unsigned long reg_int_mask_tx;
	unsigned long flags;
	int tx_done = 0;

	reg_int_val_tx = sys_reg_read(ei_local->fe_tx_int_status);

	if (reg_int_val_tx & ei_local->tx_mask) {
		/* Clear TX interrupt status */
		sys_reg_write(ei_local->fe_tx_int_status, TX_INT_ALL);
		tx_done = ei_local->ei_xmit_housekeeping(netdev,
							 num_tx_max_process);
	}

	napi_complete(napi);

	spin_lock_irqsave(&ei_local->irq_lock, flags);
	/* Enable TX interrupts */
	reg_int_mask_tx = sys_reg_read(ei_local->fe_tx_int_enable);
	sys_reg_write(ei_local->fe_tx_int_enable,
		      reg_int_mask_tx | ei_local->tx_mask);

	spin_unlock_irqrestore(&ei_local->irq_lock, flags);

	return 1;
}

static void ei_func_register(struct END_DEVICE *ei_local)
{
	/* TX handling */
	if (ei_local->features & FE_QDMA_TX) {
		ei_local->ei_start_xmit = ei_qdma_start_xmit;
		ei_local->ei_xmit_housekeeping = ei_qdma_xmit_housekeeping;
		ei_local->fe_tx_int_status = (void __iomem *)QFE_INT_STATUS;
		ei_local->fe_tx_int_enable = (void __iomem *)QFE_INT_ENABLE;
	} else {
		ei_local->ei_start_xmit = ei_pdma_start_xmit;
		ei_local->ei_xmit_housekeeping = ei_pdma_xmit_housekeeping;
		ei_local->fe_tx_int_status =
		    (void __iomem *)RAETH_FE_INT_STATUS;
		ei_local->fe_tx_int_enable =
		    (void __iomem *)RAETH_FE_INT_ENABLE;
	}

	/* RX handling */
	if (ei_local->features & FE_QDMA_RX) {
		ei_local->fe_rx_int_status = (void __iomem *)QFE_INT_STATUS;
		ei_local->fe_rx_int_enable = (void __iomem *)QFE_INT_ENABLE;
	} else {
		ei_local->fe_rx_int_status =
		    (void __iomem *)RAETH_FE_INT_STATUS;
		ei_local->fe_rx_int_enable =
		    (void __iomem *)RAETH_FE_INT_ENABLE;
	}

	/* HW LRO handling */
	if (ei_local->features & FE_HW_LRO) {
		ei_local->ei_eth_recv = fe_hw_lro_recv;
	} else if (ei_local->features & FE_RSS_4RING) {
		ei_local->ei_eth_recv_rss0 = fe_rss0_recv;
		ei_local->ei_eth_recv_rss1 = fe_rss1_recv;
		ei_local->ei_eth_recv_rss2 = fe_rss2_recv;
		ei_local->ei_eth_recv_rss3 = fe_rss3_recv;
	} else if (ei_local->features & FE_RSS_2RING) {
		ei_local->ei_eth_recv_rss0 = fe_rss0_recv;
		ei_local->ei_eth_recv_rss1 = fe_rss1_recv;
	} else {
		ei_local->ei_eth_recv = rt2880_eth_recv;
	}

	/* HW NAT handling */
#if defined(CONFIG_RA_HW_NAT)  || defined(CONFIG_RA_HW_NAT_MODULE)
	if (!(ei_local->features & FE_HW_NAT)) {
		ra_sw_nat_hook_rx = NULL;
		ra_sw_nat_hook_tx = NULL;
	}
#endif
}

static int __init ei_init(struct net_device *dev)
{
	struct END_DEVICE *ei_local = netdev_priv(dev);
	int err;

	fe_reset();

	if (ei_local->features & FE_INT_NAPI) {
		/* we run 2 devices on the same DMA ring */
		/* so we need a dummy device for NAPI to work */
		init_dummy_netdev(&ei_local->dummy_dev);

		if (ei_local->features & FE_INT_NAPI_TX_RX) {
			netif_napi_add(&ei_local->dummy_dev, &ei_local->napi_rx,
				       raeth_poll_rx, MTK_NAPI_WEIGHT);
			netif_napi_add(&ei_local->dummy_dev, &ei_local->napi_tx,
				       raeth_poll_tx, MTK_NAPI_WEIGHT);

		} else if (ei_local->features & FE_INT_NAPI_RX_ONLY) {
			if (ei_local->features & FE_RSS_4RING) {
				netif_napi_add(&ei_local->dummy_dev,
					       &ei_local->napi_rx_rss0,
					       raeth_poll_rx_rss0, MTK_NAPI_WEIGHT);
				netif_napi_add(&ei_local->dummy_dev,
					       &ei_local->napi_rx_rss1,
					       raeth_poll_rx_rss1, MTK_NAPI_WEIGHT);
				netif_napi_add(&ei_local->dummy_dev,
					       &ei_local->napi_rx_rss2,
					       raeth_poll_rx_rss2, MTK_NAPI_WEIGHT);
				netif_napi_add(&ei_local->dummy_dev,
					       &ei_local->napi_rx_rss3,
					       raeth_poll_rx_rss3, MTK_NAPI_WEIGHT);
			} else if (ei_local->features & FE_RSS_2RING) {
				netif_napi_add(&ei_local->dummy_dev,
					       &ei_local->napi_rx_rss0,
					       raeth_poll_rx_rss0, MTK_NAPI_WEIGHT);
				netif_napi_add(&ei_local->dummy_dev,
					       &ei_local->napi_rx_rss1,
					       raeth_poll_rx_rss1, MTK_NAPI_WEIGHT);
			} else {
				netif_napi_add(&ei_local->dummy_dev,
					       &ei_local->napi_rx,
					       raeth_poll_rx, MTK_NAPI_WEIGHT);
			}
		} else {
			netif_napi_add(&ei_local->dummy_dev, &ei_local->napi,
				       raeth_poll_full, MTK_NAPI_WEIGHT);
		}
	}

	spin_lock_init(&ei_local->page_lock);
	spin_lock_init(&ei_local->irq_lock);
	spin_lock_init(&ei_local->mdio_lock);
	ether_setup(dev);

	if (ei_local->features & FE_SW_LRO)
		ei_sw_lro_init(dev);

	ei_func_register(ei_local);

	/* init  my IP */
	strncpy(ei_local->lan_ip4_addr, FE_DEFAULT_LAN_IP, IP4_ADDR_LEN);

	if (ei_local->chip_name == MT7621_FE) {
		fe_gmac_reset();
		err = fe_sw_init();
		if (err)
			return err;
	}

	return 0;
}

static void ei_uninit(struct net_device *dev)
{
	struct END_DEVICE *ei_local = netdev_priv(dev);

	/*
	 * ndo_uninit runs as part of the core's unregister/free lifecycle.
	 * Remove NAPI instances registered on the embedded dummy device here;
	 * ndo_stop has already disabled them when the interface was running.
	 */
	if (ei_local->features & FE_INT_NAPI) {
		if (ei_local->features & FE_INT_NAPI_TX_RX) {
			netif_napi_del(&ei_local->napi_rx);
			netif_napi_del(&ei_local->napi_tx);
		} else if (ei_local->features & FE_INT_NAPI_RX_ONLY) {
			if (ei_local->features & FE_RSS_4RING) {
				netif_napi_del(&ei_local->napi_rx_rss0);
				netif_napi_del(&ei_local->napi_rx_rss1);
				netif_napi_del(&ei_local->napi_rx_rss2);
				netif_napi_del(&ei_local->napi_rx_rss3);
			} else if (ei_local->features & FE_RSS_2RING) {
				netif_napi_del(&ei_local->napi_rx_rss0);
				netif_napi_del(&ei_local->napi_rx_rss1);
			} else {
				netif_napi_del(&ei_local->napi_rx);
			}
		} else {
			netif_napi_del(&ei_local->napi);
		}
	}

	/*
	 * Dependent pseudo netdev teardown is done by raether_remove() before
	 * unregistering the primary device. ndo_uninit runs with RTNL held;
	 * unregister_netdev() here would recursively acquire RTNL and deadlock.
	 */

	pr_info("Free ei_local and unregister netdev...\n");
	debug_proc_exit();

	if (ei_local->switch_np) {
		of_node_put(ei_local->switch_np);
		ei_local->switch_np = NULL;
	}

}

static void ei_mac_addr_setting(struct net_device *dev)
{
	/* If the mac address is invalid, use random mac address  */
	if (!is_valid_ether_addr(dev->dev_addr)) {
		random_ether_addr(dev->dev_addr);
		dev->addr_assign_type = NET_ADDR_RANDOM;
	}

	ei_set_mac_addr(dev, dev->dev_addr);
}

static void ei_mac2_addr_setting(struct net_device *dev)
{
	/* If the mac address is invalid, use random mac address  */
	if (!is_valid_ether_addr(dev->dev_addr)) {
		random_ether_addr(dev->dev_addr);
		dev->addr_assign_type = NET_ADDR_RANDOM;
	}
}

#ifdef CONFIG_RAETH_RW_PDMAPTR_FROM_VAR
static void fe_dma_rx_cal_idx_init(struct END_DEVICE *ei_local)
{
	if (unlikely(ei_local->features & FE_QDMA_RX)) {
		ei_local->rx_calc_idx[0] = sys_reg_read(QRX_CRX_IDX_0);
	} else {		/* PDMA RX */
		ei_local->rx_calc_idx[0] = sys_reg_read(RX_CALC_IDX0);
		if (ei_local->features & (FE_HW_LRO | FE_RSS_4RING)) {
			ei_local->rx_calc_idx[1] = sys_reg_read(RX_CALC_IDX1);
			ei_local->rx_calc_idx[2] = sys_reg_read(RX_CALC_IDX2);
			ei_local->rx_calc_idx[3] = sys_reg_read(RX_CALC_IDX3);
		} else if (ei_local->features & FE_RSS_2RING) {
			ei_local->rx_calc_idx[1] = sys_reg_read(RX_CALC_IDX1);
		}
	}
}
#endif

static inline int ei_init_ptx_prx(struct net_device *dev)
{
	int err;
	struct END_DEVICE *ei_local = netdev_priv(dev);

	err = fe_pdma_wait_dma_idle();
	if (err)
		return err;

	err = fe_pdma_rx_dma_init(dev);
	if (err)
		return err;

	if (ei_local->features & FE_HW_LRO) {
		err = fe_hw_lro_init(dev);
		if (err)
			goto fail_pdma_rx;
	} else if (ei_local->features & FE_RSS_4RING) {
		err = fe_rss_4ring_init(dev);
		if (err)
			goto fail_pdma_rx;
	} else if (ei_local->features & FE_RSS_2RING) {
		err = fe_rss_2ring_init(dev);
		if (err)
			goto fail_pdma_rx;
	}
#ifdef CONFIG_RAETH_RW_PDMAPTR_FROM_VAR
	fe_dma_rx_cal_idx_init(ei_local);
#endif

	err = fe_pdma_tx_dma_init(dev);
	if (err)
		goto fail_accel;

	set_fe_pdma_glo_cfg();

	/* enable RXD prefetch of ADMA */
	SET_PDMA_LRO_RXD_PREFETCH_EN(ADMA_RXD_PREFETCH_EN |
				     ADMA_MULTI_RXD_PREFETCH_EN);

	return 0;

fail_accel:
	if (ei_local->features & FE_HW_LRO)
		fe_hw_lro_deinit(dev);
	else if (ei_local->features & FE_RSS_4RING)
		fe_rss_4ring_deinit(dev);
	else if (ei_local->features & FE_RSS_2RING)
		fe_rss_2ring_deinit(dev);
fail_pdma_rx:
	fe_pdma_rx_dma_deinit(dev);
	return err;
}

int ei_init_qtx_prx(struct net_device *dev)
{
	int err;
	struct END_DEVICE *ei_local = netdev_priv(dev);

	err = fe_pdma_wait_dma_idle();
	if (err)
		return err;

	err = fe_qdma_wait_dma_idle();
	if (err)
		return err;

	err = fe_qdma_rx_dma_init(dev);
	if (err)
		return err;

	err = fe_pdma_rx_dma_init(dev);
	if (err)
		goto fail_qdma_rx;

	if (ei_local->features & FE_HW_LRO) {
		err = fe_hw_lro_init(dev);
		if (err)
			goto fail_pdma_rx;
	} else if (ei_local->features & FE_RSS_4RING) {
		err = fe_rss_4ring_init(dev);
		if (err)
			goto fail_pdma_rx;
	} else if (ei_local->features & FE_RSS_2RING) {
		err = fe_rss_2ring_init(dev);
		if (err)
			goto fail_pdma_rx;
	}
#ifdef CONFIG_RAETH_RW_PDMAPTR_FROM_VAR
	fe_dma_rx_cal_idx_init(ei_local);
#endif

	err = fe_qdma_tx_dma_init(dev);
	if (err)
		goto fail_accel;

	set_fe_pdma_glo_cfg();
	set_fe_qdma_glo_cfg();

	/* enable RXD prefetch of ADMA */
	SET_PDMA_LRO_RXD_PREFETCH_EN(ADMA_RXD_PREFETCH_EN |
				     ADMA_MULTI_RXD_PREFETCH_EN);

	return 0;

fail_accel:
	if (ei_local->features & FE_HW_LRO)
		fe_hw_lro_deinit(dev);
	else if (ei_local->features & FE_RSS_4RING)
		fe_rss_4ring_deinit(dev);
	else if (ei_local->features & FE_RSS_2RING)
		fe_rss_2ring_deinit(dev);
fail_pdma_rx:
	fe_pdma_rx_dma_deinit(dev);
fail_qdma_rx:
	fe_qdma_rx_dma_deinit(dev);
	return err;
}

int ei_init_qtx_qrx(struct net_device *dev)
{
	int err;
	struct END_DEVICE *ei_local = netdev_priv(dev);

	err = fe_qdma_wait_dma_idle();
	if (err)
		return err;

	err = fe_qdma_rx_dma_init(dev);
	if (err)
		return err;

#ifdef CONFIG_RAETH_RW_PDMAPTR_FROM_VAR
	fe_dma_rx_cal_idx_init(ei_local);
#endif

	err = fe_qdma_tx_dma_init(dev);
	if (err)
		goto fail_qdma_rx;

	set_fe_qdma_glo_cfg();

	return 0;

fail_qdma_rx:
	fe_qdma_rx_dma_deinit(dev);
	return err;
}

int ei_init_dma(struct net_device *dev)
{
	struct END_DEVICE *ei_local = netdev_priv(dev);

	if ((ei_local->features & FE_QDMA_TX) &&
	    (ei_local->features & FE_QDMA_RX))
		return ei_init_qtx_qrx(dev);

	if (ei_local->features & FE_QDMA_TX)
		return ei_init_qtx_prx(dev);
	else
		return ei_init_ptx_prx(dev);
}

static void ei_deinit_dma(struct net_device *dev)
{
	struct END_DEVICE *ei_local = netdev_priv(dev);

	if (ei_local->features & FE_QDMA_TX) {
		fe_qdma_tx_dma_deinit(dev);
		fe_qdma_rx_dma_deinit(dev);
	} else {
		fe_pdma_tx_dma_deinit(dev);
	}

	if (!(ei_local->features & FE_QDMA_RX))
		fe_pdma_rx_dma_deinit(dev);

	if (ei_local->features & FE_HW_LRO)
		fe_hw_lro_deinit(dev);
	else if (ei_local->features & FE_RSS_4RING)
		fe_rss_4ring_deinit(dev);
	else if (ei_local->features & FE_RSS_2RING)
		fe_rss_2ring_deinit(dev);

	pr_info("Free TX/RX Ring Memory!\n");
}

/* MT7623 PSE reset workaround to do PSE reset */
void fe_do_reset(void)
{
	u32 adma_rx_dbg0_r = 0;
	u32 dbg_rx_curr_state, rx_fifo_wcnt;
	u32 dbg_cdm_lro_rinf_afifo_rempty, dbg_cdm_eof_rdy_afifo_empty;
	u32 reg_tmp, loop_count;
	unsigned long flags;
	struct END_DEVICE *ei_local = netdev_priv(dev_raether);

	ei_local->fe_reset_times++;
	/* do CDM/PDMA reset */
	pr_crit("[%s] CDM/PDMA reset (%d times)!!!\n", __func__,
		ei_local->fe_reset_times);
	spin_lock_irqsave(&ei_local->page_lock, flags);
	reg_tmp = sys_reg_read(FE_GLO_MISC);
	reg_tmp |= 0x1;
	sys_reg_write(FE_GLO_MISC, reg_tmp);
	mdelay(10);
	reg_tmp = sys_reg_read(ADMA_LRO_CTRL_DW3);
	reg_tmp |= (0x1 << 14);
	sys_reg_write(ADMA_LRO_CTRL_DW3, reg_tmp);
	loop_count = 0;
	do {
		adma_rx_dbg0_r = sys_reg_read(ADMA_RX_DBG0);
		dbg_rx_curr_state = (adma_rx_dbg0_r >> 16) & 0x7f;
		rx_fifo_wcnt = (adma_rx_dbg0_r >> 8) & 0x3f;
		dbg_cdm_lro_rinf_afifo_rempty = (adma_rx_dbg0_r >> 7) & 0x1;
		dbg_cdm_eof_rdy_afifo_empty = (adma_rx_dbg0_r >> 6) & 0x1;
		loop_count++;
		if (loop_count >= 100) {
			pr_err("[%s] loop_count timeout!!!\n", __func__);
			break;
		}
		mdelay(10);
	} while (((dbg_rx_curr_state != 0x17) && (dbg_rx_curr_state != 0x00)) ||
		 (rx_fifo_wcnt != 0) ||
		 (!dbg_cdm_lro_rinf_afifo_rempty) ||
		 (!dbg_cdm_eof_rdy_afifo_empty));
	reg_tmp = sys_reg_read(ADMA_LRO_CTRL_DW3);
	reg_tmp &= 0xffffbfff;
	sys_reg_write(ADMA_LRO_CTRL_DW3, reg_tmp);
	reg_tmp = sys_reg_read(FE_GLO_MISC);
	reg_tmp &= 0xfffffffe;
	sys_reg_write(FE_GLO_MISC, reg_tmp);
	spin_unlock_irqrestore(&ei_local->page_lock, flags);
}

/* MT7623 PSE reset workaround to poll if PSE hang */
static int fe_reset_thread(void *data)
{
	u32 adma_rx_dbg0_r = 0;
	u32 dbg_rx_curr_state, rx_fifo_wcnt;
	u32 dbg_cdm_lro_rinf_afifo_rempty, dbg_cdm_eof_rdy_afifo_empty;

	pr_info("%s called\n", __func__);

	for (;;) {
		adma_rx_dbg0_r = sys_reg_read(ADMA_RX_DBG0);
		dbg_rx_curr_state = (adma_rx_dbg0_r >> 16) & 0x7f;
		rx_fifo_wcnt = (adma_rx_dbg0_r >> 8) & 0x3f;
		dbg_cdm_lro_rinf_afifo_rempty = (adma_rx_dbg0_r >> 7) & 0x1;
		dbg_cdm_eof_rdy_afifo_empty = (adma_rx_dbg0_r >> 6) & 0x1;

		/* check if PSE P0 hang */
		if (dbg_cdm_lro_rinf_afifo_rempty &&
		    dbg_cdm_eof_rdy_afifo_empty &&
		    (rx_fifo_wcnt & 0x20) &&
		    ((dbg_rx_curr_state == 0x17) ||
		     (dbg_rx_curr_state == 0x00))) {
			fe_do_reset();
		}

		msleep_interruptible(FE_RESET_POLLING_MS);
		if (kthread_should_stop())
			break;
	}

	pr_info("%s leaved\n", __func__);
	return 0;
}

static int raether_phy_poll_read_c22(void *context, unsigned int port,
				      unsigned int reg, unsigned int *value)
{
	(void)context;
	return mii_mgr_read(port, reg, value) ? 0 : -EIO;
}

static int raether_phy_poll_read_cl45(void *context, unsigned int port,
					 unsigned int dev, unsigned int reg,
					 unsigned int *value)
{
	(void)context;
	return mii_mgr_read_cl45(port, dev, reg, value) ? 0 : -EIO;
}

static int phy_polling_thread(void *data)
{
	struct ra_switch_mdio_phy_link_snapshot snapshot;
	unsigned int val_tmp = 1;
	int status;

	pr_info("%s called\n", __func__);
	for (;;) {
		status = ra_switch_mdio_read_phy_link_snapshot(0U,
						      raether_phy_poll_read_c22,
						      raether_phy_poll_read_cl45,
						      NULL, &snapshot);
		if (status != 0) {
			/* Keep the last programmed link state on an incomplete sample. */
			pr_err_ratelimited("%s: PHY link poll MDIO read failed (status=%d)\n",
					   __func__, status);
		} else if (snapshot.link_up) {
			val_tmp = ra_switch_mdio_update_ge2_mac_value(
				val_tmp, snapshot.fc_phy, snapshot.fc_lp,
				snapshot.link_speed, snapshot.local_eee,
				snapshot.lp_eee);
			sys_reg_write(ETHDMASYS_ETH_MAC_BASE + 0x200,
				      0x2105e300 | val_tmp);
		} else {
			/* A successful down sample is different from an MDIO error. */
			set_ge2_force_link_down();
		}

		msleep_interruptible(PHY_POLLING_MS);
		if (kthread_should_stop())
			break;
	}

	pr_info("%s leaved\n", __func__);
	return 0;
}
static irqreturn_t ei_interrupt_napi_rx_only(int irq, void *dev_id)
{
	struct net_device *dev = (struct net_device *)dev_id;
	struct END_DEVICE *ei_local = netdev_priv(dev);
	unsigned int reg_int_mask;
	unsigned long flags;

	if (likely(napi_schedule_prep(&ei_local->napi_rx))) {
		spin_lock_irqsave(&ei_local->irq_lock, flags);

		/* Clear RX interrupt status */
		sys_reg_write(ei_local->fe_rx_int_status, RX_INT_ALL);

		/* Disable RX interrupt */
		reg_int_mask = sys_reg_read(ei_local->fe_rx_int_enable);
		sys_reg_write(ei_local->fe_rx_int_enable,
			      reg_int_mask & ~(RX_INT_ALL));

		spin_unlock_irqrestore(&ei_local->irq_lock, flags);

		__napi_schedule(&ei_local->napi_rx);
	}

	return IRQ_HANDLED;
}

static irqreturn_t ei_interrupt_napi(int irq, void *dev_id)
{
	struct net_device *dev = (struct net_device *)dev_id;
	struct END_DEVICE *ei_local = netdev_priv(dev);
	unsigned long flags;

	if (likely(napi_schedule_prep(&ei_local->napi))) {
		spin_lock_irqsave(&ei_local->irq_lock, flags);

		/* Disable TX interrupt */
		sys_reg_write(ei_local->fe_tx_int_enable, 0);
		/* Disable RX interrupt */
		sys_reg_write(ei_local->fe_rx_int_enable, 0);

		spin_unlock_irqrestore(&ei_local->irq_lock, flags);

		__napi_schedule(&ei_local->napi);
	}

	return IRQ_HANDLED;
}

static irqreturn_t ei_interrupt_napi_sep(int irq, void *dev_id)
{
	struct net_device *dev = (struct net_device *)dev_id;
	struct END_DEVICE *ei_local = netdev_priv(dev);
	unsigned int reg_int_mask;
	unsigned long flags;

	if (likely(napi_schedule_prep(&ei_local->napi_tx))) {
		spin_lock_irqsave(&ei_local->irq_lock, flags);

		/* Disable TX interrupt */
		reg_int_mask = sys_reg_read(ei_local->fe_tx_int_enable);
		sys_reg_write(ei_local->fe_tx_int_enable,
			      reg_int_mask & ~(TX_INT_ALL));

		spin_unlock_irqrestore(&ei_local->irq_lock, flags);

		__napi_schedule(&ei_local->napi_tx);
	}

	if (likely(napi_schedule_prep(&ei_local->napi_rx))) {
		spin_lock_irqsave(&ei_local->irq_lock, flags);

		/* Disable RX interrupt */
		reg_int_mask = sys_reg_read(ei_local->fe_rx_int_enable);
		sys_reg_write(ei_local->fe_rx_int_enable,
			      reg_int_mask & ~(RX_INT_ALL));

		spin_unlock_irqrestore(&ei_local->irq_lock, flags);

		__napi_schedule(&ei_local->napi_rx);
	}

	return IRQ_HANDLED;
}

static irqreturn_t ei_interrupt(int irq, void *dev_id)
{
	unsigned long reg_int_val = 0;
	unsigned long reg_int_val_p = 0;
	unsigned long reg_int_val_q = 0;
	unsigned long reg_int_mask = 0;
	unsigned int recv = 0;

	unsigned int transmit __maybe_unused = 0;
	unsigned long flags;

	struct net_device *dev = (struct net_device *)dev_id;
	struct END_DEVICE *ei_local = netdev_priv(dev);

	if (!dev) {
		pr_err("net_interrupt(): irq %x for unknown device.\n",
		       IRQ_ENET0);
		return IRQ_NONE;
	}

	spin_lock_irqsave(&ei_local->irq_lock, flags);
	reg_int_val_p = sys_reg_read(RAETH_FE_INT_STATUS);

	if (ei_local->features & FE_QDMA)
		reg_int_val_q = sys_reg_read(QFE_INT_STATUS);
	reg_int_val = reg_int_val_p | reg_int_val_q;

	if (reg_int_val & ei_local->rx_mask)
		recv = 1;
	if (reg_int_val & ei_local->tx_mask)
		transmit = 1;
	if (ei_local->features & FE_QDMA)
		sys_reg_write(QFE_INT_STATUS, reg_int_val_q);

	ei_local->ei_xmit_housekeeping(dev, num_tx_max_process);

	/* QWERT */
	sys_reg_write(RAETH_FE_INT_STATUS, reg_int_val_p);

	if (((recv == 1) || (pending_recv == 1)) &&
	    (ei_local->tx_ring_full == 0)) {
		reg_int_mask = sys_reg_read(RAETH_FE_INT_ENABLE);

		sys_reg_write(RAETH_FE_INT_ENABLE,
			      reg_int_mask & ~(ei_local->rx_mask));
		/*QDMA RX*/
		if (ei_local->features & FE_QDMA) {
			reg_int_mask = sys_reg_read(QFE_INT_ENABLE);
			if (ei_local->features & FE_DLY_INT)
				sys_reg_write(QFE_INT_ENABLE,
					      reg_int_mask & ~(RX_DLY_INT));
			else
				sys_reg_write(QFE_INT_ENABLE,
					      reg_int_mask & ~(RX_DONE_INT0 |
							       RX_DONE_INT1 |
							       RX_DONE_INT2 |
							       RX_DONE_INT3));
		}

		pending_recv = 0;

		if (ei_local->features & FE_INT_WORKQ)
			schedule_work(&ei_local->rx_wq);
		else
			tasklet_hi_schedule(&ei_local->rx_tasklet);
	} else if (recv == 1 && ei_local->tx_ring_full == 1) {
		pending_recv = 1;
	}
	spin_unlock_irqrestore(&ei_local->irq_lock, flags);

	return IRQ_HANDLED;
}

static irqreturn_t ei_rx_interrupt_napi(int irq, void *dev_id)
{
	struct net_device *netdev = (struct net_device *)dev_id;
	struct END_DEVICE *ei_local;
	unsigned int reg_int_val;
	unsigned long flags;

	if (unlikely(!netdev)) {
		pr_info("net_interrupt(): irq %x for unknown device.\n", irq);
		return IRQ_NONE;
	}
	ei_local = netdev_priv(netdev);

	reg_int_val = sys_reg_read(ei_local->fe_rx_int_status);
	if (likely(reg_int_val & RX_INT_ALL)) {
		if (likely(napi_schedule_prep(&ei_local->napi))) {
			spin_lock_irqsave(&ei_local->irq_lock, flags);

			/* Disable RX interrupt */
			sys_reg_write(ei_local->fe_rx_int_enable, 0);
			/* Disable TX interrupt */
			sys_reg_write(ei_local->fe_tx_int_enable, 0);

			spin_unlock_irqrestore(&ei_local->irq_lock, flags);

			__napi_schedule(&ei_local->napi);
		}
	} else {
		spin_lock_irqsave(&ei_local->irq_lock, flags);

		/* Ack other interrupt status except TX irqs */
		reg_int_val &= ~(TX_INT_ALL);
		sys_reg_write(ei_local->fe_rx_int_status, reg_int_val);

		spin_unlock_irqrestore(&ei_local->irq_lock, flags);
	}

	return IRQ_HANDLED;
}

static irqreturn_t ei_rx_interrupt_napi_g0(int irq, void *dev_id)
{
	struct net_device *netdev = (struct net_device *)dev_id;
	struct END_DEVICE *ei_local;
	unsigned int reg_int_val, reg_int_val_0, reg_int_val_1, reg_int_mask;
	unsigned long flags;

	if (unlikely(!netdev)) {
		pr_info("net_interrupt(): irq %x for unknown device.\n", irq);
		return IRQ_NONE;
	}
	ei_local = netdev_priv(netdev);

	reg_int_val = sys_reg_read(ei_local->fe_rx_int_status);
	reg_int_val_0 = reg_int_val & RSS_RX_RING0;
	reg_int_val_1 = reg_int_val & RSS_RX_RING1;
	if (likely(reg_int_val_0)) {
		spin_lock_irqsave(&ei_local->irq_lock, flags);
		/* Disable RX interrupt */
		reg_int_mask = sys_reg_read(ei_local->fe_rx_int_enable);
		sys_reg_write(ei_local->fe_rx_int_enable, reg_int_mask & ~(RSS_RX_RING0));
		/* Clear RX interrupt status */
		sys_reg_write(ei_local->fe_rx_int_status, RSS_RX_RING0);

		spin_unlock_irqrestore(&ei_local->irq_lock, flags);
	}
	if (likely(reg_int_val_1)) {
		spin_lock_irqsave(&ei_local->irq_lock, flags);
		/* Disable RX interrupt */
		reg_int_mask = sys_reg_read(ei_local->fe_rx_int_enable);
		sys_reg_write(ei_local->fe_rx_int_enable, reg_int_mask & ~(RSS_RX_RING1));
		/* Clear RX interrupt status */
		sys_reg_write(ei_local->fe_rx_int_status, RSS_RX_RING1);
		spin_unlock_irqrestore(&ei_local->irq_lock, flags);
	}
	if (likely(reg_int_val_0)) {
		if (likely(napi_schedule_prep(&ei_local->napi_rx_rss0)))
			__napi_schedule(&ei_local->napi_rx_rss0);
	}

	if (likely(reg_int_val_1)) {
		if (likely(napi_schedule_prep(&ei_local->napi_rx_rss1)))
			__napi_schedule(&ei_local->napi_rx_rss1);
	}

	return IRQ_HANDLED;
}

static irqreturn_t ei_rx_interrupt_napi_rss0(int irq, void *dev_id)
{
	struct net_device *netdev = (struct net_device *)dev_id;
	struct END_DEVICE *ei_local;
	unsigned int reg_int_val, reg_int_val_0, reg_int_mask;
	unsigned long flags;

	if (unlikely(!netdev)) {
		pr_info("net_interrupt(): irq %x for unknown device.\n", irq);
		return IRQ_NONE;
	}
	ei_local = netdev_priv(netdev);

	reg_int_val = sys_reg_read(ei_local->fe_rx_int_status);
	reg_int_val_0 = reg_int_val & RSS_RX_RING0;
	if (likely(reg_int_val_0)) {
		spin_lock_irqsave(&ei_local->irq_lock, flags);
		/* Disable RX interrupt */
		reg_int_mask = sys_reg_read(ei_local->fe_rx_int_enable);
		sys_reg_write(ei_local->fe_rx_int_enable, reg_int_mask & ~(RSS_RX_RING0));
		/* Clear RX interrupt status */
		sys_reg_write(ei_local->fe_rx_int_status, RSS_RX_RING0);

		spin_unlock_irqrestore(&ei_local->irq_lock, flags);
	}
	if (likely(reg_int_val_0)) {
		if (likely(napi_schedule_prep(&ei_local->napi_rx_rss0)))
			__napi_schedule(&ei_local->napi_rx_rss0);
	}

	return IRQ_HANDLED;
}

static irqreturn_t ei_rx_interrupt_napi_rss1(int irq, void *dev_id)
{
	struct net_device *netdev = (struct net_device *)dev_id;
	struct END_DEVICE *ei_local;
	unsigned int reg_int_val, reg_int_val_1, reg_int_mask;
	unsigned long flags;

	if (unlikely(!netdev)) {
		pr_info("net_interrupt(): irq %x for unknown device.\n", irq);
		return IRQ_NONE;
	}
	ei_local = netdev_priv(netdev);

	reg_int_val = sys_reg_read(ei_local->fe_rx_int_status);
	reg_int_val_1 = reg_int_val & RSS_RX_RING1;

	if (likely(reg_int_val_1)) {
		spin_lock_irqsave(&ei_local->irq_lock, flags);
		/* Disable RX interrupt */
		reg_int_mask = sys_reg_read(ei_local->fe_rx_int_enable);
		sys_reg_write(ei_local->fe_rx_int_enable, reg_int_mask & ~(RSS_RX_RING1));
		/* Clear RX interrupt status */
		sys_reg_write(ei_local->fe_rx_int_status, RSS_RX_RING1);
		spin_unlock_irqrestore(&ei_local->irq_lock, flags);
	}

	if (likely(reg_int_val_1)) {
		if (likely(napi_schedule_prep(&ei_local->napi_rx_rss1)))
			__napi_schedule(&ei_local->napi_rx_rss1);
	}

	return IRQ_HANDLED;
}

static irqreturn_t ei_rx_interrupt_napi_g1(int irq, void *dev_id)
{
	struct net_device *netdev = (struct net_device *)dev_id;
	struct END_DEVICE *ei_local;
	unsigned int reg_int_val, reg_int_val_0, reg_int_val_1, reg_int_mask;
	unsigned long flags;

	if (unlikely(!netdev)) {
		pr_info("net_interrupt(): irq %x for unknown device.\n", irq);
		return IRQ_NONE;
	}
	ei_local = netdev_priv(netdev);

	reg_int_val = sys_reg_read(ei_local->fe_rx_int_status);
	reg_int_val_0 = reg_int_val & RSS_RX_RING2;
	reg_int_val_1 = reg_int_val & RSS_RX_RING3;
	if (likely(reg_int_val_0)) {
		spin_lock_irqsave(&ei_local->irq_lock, flags);
		/* Disable RX interrupt */
		reg_int_mask = sys_reg_read(ei_local->fe_rx_int_enable);
		sys_reg_write(ei_local->fe_rx_int_enable, reg_int_mask & ~(RSS_RX_RING2));
		/* Clear RX interrupt status */
		sys_reg_write(ei_local->fe_rx_int_status, RSS_RX_RING2);
		spin_unlock_irqrestore(&ei_local->irq_lock, flags);
	}
	if (likely(reg_int_val_1)) {
		spin_lock_irqsave(&ei_local->irq_lock, flags);
		/* Disable RX interrupt */
		reg_int_mask = sys_reg_read(ei_local->fe_rx_int_enable);
		sys_reg_write(ei_local->fe_rx_int_enable, reg_int_mask & ~(RSS_RX_RING3));
		/* Clear RX interrupt status */
		sys_reg_write(ei_local->fe_rx_int_status, RSS_RX_RING3);
		spin_unlock_irqrestore(&ei_local->irq_lock, flags);
	}
	if (likely(reg_int_val_0)) {
		if (likely(napi_schedule_prep(&ei_local->napi_rx_rss2)))
			__napi_schedule(&ei_local->napi_rx_rss2);
	}

	if (likely(reg_int_val_1)) {
		if (likely(napi_schedule_prep(&ei_local->napi_rx_rss3)))
			__napi_schedule(&ei_local->napi_rx_rss3);
	}

	return IRQ_HANDLED;
}

static irqreturn_t ei_rx_interrupt_napi_sep(int irq, void *dev_id)
{
	struct net_device *netdev = (struct net_device *)dev_id;
	struct END_DEVICE *ei_local;
	unsigned int reg_int_val, reg_int_mask;
	unsigned long flags;

	if (unlikely(!netdev)) {
		pr_info("net_interrupt(): irq %x for unknown device.\n", irq);
		return IRQ_NONE;
	}
	ei_local = netdev_priv(netdev);

	reg_int_val = sys_reg_read(ei_local->fe_rx_int_status);
	if (likely(reg_int_val & RX_INT_ALL)) {
		if (likely(napi_schedule_prep(&ei_local->napi_rx))) {
			spin_lock_irqsave(&ei_local->irq_lock, flags);

			/* Clear RX interrupt status */
			sys_reg_write(ei_local->fe_rx_int_status, RX_INT_ALL);

			/* Disable RX interrupt */
			reg_int_mask = sys_reg_read(ei_local->fe_rx_int_enable);
			sys_reg_write(ei_local->fe_rx_int_enable,
				      reg_int_mask & ~(RX_INT_ALL));

			spin_unlock_irqrestore(&ei_local->irq_lock, flags);

			__napi_schedule(&ei_local->napi_rx);
		}
	} else {
		spin_lock_irqsave(&ei_local->irq_lock, flags);

		/* Ack other interrupt status except TX irqs */
		reg_int_val &= ~(TX_INT_ALL);
		sys_reg_write(ei_local->fe_rx_int_status, reg_int_val);

		spin_unlock_irqrestore(&ei_local->irq_lock, flags);
	}

	return IRQ_HANDLED;
}

static irqreturn_t ei_rx_interrupt(int irq, void *dev_id)
{
	unsigned long reg_int_val;
	unsigned long reg_int_mask;
	unsigned int recv = 0;
	unsigned long flags;

	struct net_device *netdev = (struct net_device *)dev_id;
	struct END_DEVICE *ei_local;

	if (unlikely(!netdev)) {
		pr_info("net_interrupt(): irq %x for unknown device.\n", irq);
		return IRQ_NONE;
	}
	ei_local = netdev_priv(netdev);

	spin_lock_irqsave(&ei_local->irq_lock, flags);

	reg_int_val = sys_reg_read(ei_local->fe_rx_int_status);
	if (reg_int_val & RX_INT_ALL)
		recv = 1;

	/* Clear RX interrupt status */
	sys_reg_write(ei_local->fe_rx_int_status, RX_INT_ALL);

	if (likely(((recv == 1) || (pending_recv == 1)) &&
		   (ei_local->tx_ring_full == 0))) {
		reg_int_mask = sys_reg_read(ei_local->fe_rx_int_enable);
		/* Disable RX interrupt */
		sys_reg_write(ei_local->fe_rx_int_enable,
			      reg_int_mask & ~(RX_INT_ALL));
		pending_recv = 0;

		if (likely(ei_local->features & FE_INT_TASKLET))
			tasklet_hi_schedule(&ei_local->rx_tasklet);
		else
			schedule_work(&ei_local->rx_wq);
	} else if (recv == 1 && ei_local->tx_ring_full == 1) {
		pending_recv = 1;
	}

	spin_unlock_irqrestore(&ei_local->irq_lock, flags);

	return IRQ_HANDLED;
}

static irqreturn_t ei_tx_interrupt_napi(int irq, void *dev_id)
{
	struct net_device *netdev = (struct net_device *)dev_id;
	struct END_DEVICE *ei_local;
	unsigned long flags;
	unsigned int reg_int_val;

	if (unlikely(!netdev)) {
		pr_info("net_interrupt(): irq %x for unknown device.\n", irq);
		return IRQ_NONE;
	}
	ei_local = netdev_priv(netdev);

	reg_int_val = sys_reg_read(ei_local->fe_tx_int_status);
	if (likely(reg_int_val & TX_INT_ALL)) {
		if (likely(napi_schedule_prep(&ei_local->napi))) {
			spin_lock_irqsave(&ei_local->irq_lock, flags);

			/* Disable TX interrupt */
			sys_reg_write(ei_local->fe_tx_int_enable, 0);
			/* Disable RX interrupt */
			sys_reg_write(ei_local->fe_rx_int_enable, 0);

			spin_unlock_irqrestore(&ei_local->irq_lock, flags);

			__napi_schedule(&ei_local->napi);
		}
	} else {
		spin_lock_irqsave(&ei_local->irq_lock, flags);

		/* Ack other interrupt status except RX irqs */
		reg_int_val &= ~(RX_INT_ALL);
		sys_reg_write(ei_local->fe_tx_int_status, reg_int_val);

		spin_unlock_irqrestore(&ei_local->irq_lock, flags);
	}

	return IRQ_HANDLED;
}

static irqreturn_t ei_tx_interrupt_napi_sep(int irq, void *dev_id)
{
	struct net_device *netdev = (struct net_device *)dev_id;
	struct END_DEVICE *ei_local;
	unsigned long flags;
	unsigned int reg_int_val, reg_int_mask;

	if (unlikely(!netdev)) {
		pr_info("net_interrupt(): irq %x for unknown device.\n", irq);
		return IRQ_NONE;
	}
	ei_local = netdev_priv(netdev);

	reg_int_val = sys_reg_read(ei_local->fe_tx_int_status);
	if (likely(reg_int_val & TX_INT_ALL)) {
		if (likely(napi_schedule_prep(&ei_local->napi_tx))) {
			spin_lock_irqsave(&ei_local->irq_lock, flags);

			/* Disable TX interrupt */
			reg_int_mask = sys_reg_read(ei_local->fe_tx_int_enable);
			sys_reg_write(ei_local->fe_tx_int_enable,
				      reg_int_mask & ~(TX_INT_ALL));

			spin_unlock_irqrestore(&ei_local->irq_lock, flags);

			__napi_schedule(&ei_local->napi_tx);
		}
	} else {
		spin_lock_irqsave(&ei_local->irq_lock, flags);

		/* Ack other interrupt status except RX irqs */
		reg_int_val &= ~(RX_INT_ALL);
		sys_reg_write(ei_local->fe_tx_int_status, reg_int_val);

		spin_unlock_irqrestore(&ei_local->irq_lock, flags);
	}

	return IRQ_HANDLED;
}

static irqreturn_t ei_tx_interrupt(int irq, void *dev_id)
{
	struct net_device *netdev = (struct net_device *)dev_id;
	struct END_DEVICE *ei_local;
	unsigned long flags;
	unsigned long reg_int_val, reg_int_mask;

	if (unlikely(!netdev)) {
		pr_info("net_interrupt(): irq %x for unknown device.\n", irq);
		return IRQ_NONE;
	}
	ei_local = netdev_priv(netdev);

	spin_lock_irqsave(&ei_local->irq_lock, flags);

	reg_int_val = sys_reg_read(ei_local->fe_tx_int_status);

	if (likely(reg_int_val & TX_INT_ALL)) {
		/* Disable TX interrupt */
		reg_int_mask = sys_reg_read(ei_local->fe_tx_int_enable);
		sys_reg_write(ei_local->fe_tx_int_enable,
			      reg_int_mask & ~(TX_INT_ALL));
		/* Clear TX interrupt status */
		sys_reg_write(ei_local->fe_tx_int_status, TX_INT_ALL);
		ei_local->ei_xmit_housekeeping(netdev, num_tx_max_process);

		/* Enable TX interrupt */
		reg_int_mask = sys_reg_read(ei_local->fe_tx_int_enable);
		sys_reg_write(ei_local->fe_tx_int_enable,
			      reg_int_mask | ei_local->tx_mask);
	}

	spin_unlock_irqrestore(&ei_local->irq_lock, flags);

	return IRQ_HANDLED;
}

static irqreturn_t ei_fe_interrupt(int irq, void *dev_id)
{
	struct net_device *netdev = (struct net_device *)dev_id;
	struct END_DEVICE *ei_local;
	unsigned long flags;
	unsigned int reg_val;
	unsigned int speed_mode;

	if (unlikely(!netdev)) {
		pr_info("net_interrupt(): irq %x for unknown device.\n", irq);
		return IRQ_NONE;
	}
	ei_local = netdev_priv(netdev);

	spin_lock_irqsave(&ei_local->irq_lock, flags);

	/* not to apply SGMII FC ECO for 100/10 */
	if (ei_local->architecture & GE1_SGMII_AN) {
		/* disable fe int */
		sys_reg_write(FE_INT_ENABLE2, 0);
		sys_reg_write(FE_INT_STATUS2, MAC1_LINK);
		reg_val = sys_reg_read(ethdma_mac_base + 0x108);
		if (reg_val & 0x1) {
			speed_mode = (reg_val & 0x8) >> 3;
			/* speed_mode: 0 for 100/10; 1 for else */
			reg_val = sys_reg_read(ethdma_mac_base + 0x8);
			if (speed_mode == 0)
				reg_val |= 1 << 7;
			else if (speed_mode == 1)
				reg_val &= ~(1 << 7);
			sys_reg_write(ethdma_mac_base + 0x8, reg_val);
		}
		sys_reg_write(FE_INT_ENABLE2, MAC1_LINK);
	} else if (ei_local->architecture & GE2_SGMII_AN) {
		/* disable fe int */
		sys_reg_write(FE_INT_ENABLE2, 0);
		sys_reg_write(FE_INT_STATUS2, MAC2_LINK);
		reg_val = sys_reg_read(ethdma_mac_base + 0x208);
		if (reg_val & 0x1) {
			speed_mode = (reg_val & 0x8) >> 3;
			/* speed_mode: 0 for 100/10; 1 for else */
			reg_val = sys_reg_read(ethdma_mac_base + 0x8);
			if (speed_mode == 0)
				reg_val |= 1 << 7;
			else if (speed_mode == 1)
				reg_val &= ~(1 << 7);
			sys_reg_write(ethdma_mac_base + 0x8, reg_val);
		}
		sys_reg_write(FE_INT_ENABLE2, MAC2_LINK);
	}
		spin_unlock_irqrestore(&ei_local->irq_lock, flags);

	return IRQ_HANDLED;
}

static inline void ei_receive(void)
{
	struct net_device *dev = dev_raether;
	struct END_DEVICE *ei_local = netdev_priv(dev);
	unsigned long reg_int_mask;
	int rx_processed;
	unsigned long flags;

	if (ei_local->tx_ring_full == 0) {
		rx_processed = ei_local->ei_eth_recv(dev, NULL,
						     NUM_RX_MAX_PROCESS);
		if (rx_processed > NUM_RX_MAX_PROCESS) {
			if (likely(ei_local->features & FE_INT_TASKLET))
				tasklet_hi_schedule(&ei_local->rx_tasklet);
			else
				schedule_work(&ei_local->rx_wq);
		} else {
			spin_lock_irqsave(&ei_local->irq_lock, flags);
			/* Enable RX interrupt */
			reg_int_mask = sys_reg_read(ei_local->fe_rx_int_enable);
			sys_reg_write(ei_local->fe_rx_int_enable,
				      reg_int_mask | ei_local->rx_mask);
			spin_unlock_irqrestore(&ei_local->irq_lock, flags);
		}
	} else {
		if (likely(ei_local->features & FE_INT_TASKLET))
			tasklet_schedule(&ei_local->rx_tasklet);
		else
			schedule_work(&ei_local->rx_wq);
	}
}

static void ei_receive_tasklet(unsigned long unused)
{
	ei_receive();
}

static void ei_receive_workq(struct work_struct *work)
{
	ei_receive();
}

#define RAETH_IRQ_REQ_IRQ0	(1U << 0)
#define RAETH_IRQ_REQ_IRQ1	(1U << 1)
#define RAETH_IRQ_REQ_IRQ2	(1U << 2)
#define RAETH_IRQ_REQ_IRQ3	(1U << 3)
#define RAETH_IRQ_REQ_ESW	(1U << 4)
#define RAETH_IRQ_REQ_GSW	(1U << 5)

static int fe_int_free_requested_irqs(struct net_device *dev)
{
	struct END_DEVICE *ei_local = netdev_priv(dev);
	unsigned int requested = ei_local->irq_requested;
	int status = 0, cleanup_status;

	if (requested & RAETH_IRQ_REQ_ESW)
		free_irq(ei_local->esw_irq, dev);
	if (requested & RAETH_IRQ_REQ_GSW) {
		/* Stop link-change sources before releasing their handler. */
		cleanup_status = ra_switch_mdio_legacy_bool_status(
			mii_mgr_write(31, 0x7008, 0));
		if (cleanup_status != 0) {
			/*
			 * If the chip-side mask cannot be cleared, disable the
			 * parent IRQ before releasing its only registered handler.
			 */
			disable_irq(ei_local->gsw_irq);
			if (status == 0)
				status = cleanup_status;
		}
		free_irq(ei_local->gsw_irq, NULL);
	}
	if (requested & RAETH_IRQ_REQ_IRQ3)
		free_irq(ei_local->irq3, dev);
	if (requested & RAETH_IRQ_REQ_IRQ2)
		free_irq(ei_local->irq2, dev);
	if (requested & RAETH_IRQ_REQ_IRQ1)
		free_irq(ei_local->irq1, dev);
	if (requested & RAETH_IRQ_REQ_IRQ0)
		free_irq(ei_local->irq0, dev);

	ei_local->irq_requested = 0;
	ei_local->gsw_irq = 0;
	return status;
}

static int fe_int_enable(struct net_device *dev)
{
	struct END_DEVICE *ei_local = netdev_priv(dev);
	struct device_node *np = ei_local->switch_np;
	struct platform_device *pdev;
	int err0 = 0, err1 = 0, err2 = 0, err3 = 0;
	int err, cleanup_status;
	struct mtk_gsw *gsw;
	unsigned int reg_val = 0;
	unsigned long flags;

	if (ei_local->irq_requested)
		return -EBUSY;

	if (ei_local->architecture & (GE1_SGMII_AN | GE2_SGMII_AN)) {
		err0 = request_irq(ei_local->irq0, ei_fe_interrupt,
				   MT_TRIGGER_LOW, dev->name, dev);
	} else if (ei_local->features & FE_INT_NAPI) {
		if (ei_local->features & FE_INT_NAPI_TX_RX)
			err0 =
			    request_irq(ei_local->irq0, ei_interrupt_napi_sep,
					MT_TRIGGER_LOW, dev->name, dev);
		else if (ei_local->features & FE_INT_NAPI_RX_ONLY)
			err0 =
			    request_irq(ei_local->irq0, ei_interrupt_napi_rx_only,
					MT_TRIGGER_LOW, dev->name, dev);
		else
			err0 =
			    request_irq(ei_local->irq0, ei_interrupt_napi,
					MT_TRIGGER_LOW, dev->name, dev);
	} else
		err0 =
		    request_irq(ei_local->irq0, ei_interrupt, MT_TRIGGER_LOW,
				dev->name, dev);

	if (ei_local->features & FE_IRQ_SEPARATE) {
		if (ei_local->features & FE_INT_NAPI) {
			if (ei_local->features & FE_INT_NAPI_TX_RX) {
				err1 =
				    request_irq(ei_local->irq1,
						ei_tx_interrupt_napi_sep,
						MT_TRIGGER_LOW,
						"eth_tx", dev);
				err2 =
				    request_irq(ei_local->irq2,
						ei_rx_interrupt_napi_sep,
						MT_TRIGGER_LOW,
						"eth_rx", dev);
			} else if (ei_local->features & FE_INT_NAPI_RX_ONLY) {
				err1 =
				    request_irq(ei_local->irq1,
						ei_tx_interrupt,
						MT_TRIGGER_LOW,
						"eth_tx", dev);
				if (ei_local->features & FE_RSS_4RING) {
					err2 =
					    request_irq(ei_local->irq2,
							ei_rx_interrupt_napi_g0,
							MT_TRIGGER_LOW,
							"eth_rx_g0", dev);
					err3 =
					    request_irq(ei_local->irq3,
							ei_rx_interrupt_napi_g1,
							MT_TRIGGER_LOW,
							"eth_rx_g1", dev);
				} else if (ei_local->features & FE_RSS_2RING) {
					err2 =
					    request_irq(ei_local->irq2,
							ei_rx_interrupt_napi_rss0,
							MT_TRIGGER_LOW,
							"eth_rx_0", dev);
					err3 =
					    request_irq(ei_local->irq3,
							ei_rx_interrupt_napi_rss1,
							MT_TRIGGER_LOW,
							"eth_rx_1", dev);
				} else {
					err2 =
					    request_irq(ei_local->irq2,
							ei_rx_interrupt_napi_sep,
							MT_TRIGGER_LOW,
							"eth_rx", dev);
				}
			} else {
				err1 =
				    request_irq(ei_local->irq1,
						ei_tx_interrupt_napi,
						MT_TRIGGER_LOW,
						"eth_tx", dev);
				err2 =
				    request_irq(ei_local->irq2,
						ei_rx_interrupt_napi,
						MT_TRIGGER_LOW,
						"eth_rx", dev);
			}
		} else {
			err1 =
			    request_irq(ei_local->irq1, ei_tx_interrupt,
					MT_TRIGGER_LOW, "eth_tx", dev);
			err2 =
			    request_irq(ei_local->irq2, ei_rx_interrupt,
					MT_TRIGGER_LOW, "eth_rx", dev);
		}
	}
	if (!err0)
		ei_local->irq_requested |= RAETH_IRQ_REQ_IRQ0;
	if (ei_local->features & FE_IRQ_SEPARATE) {
		if (!err1)
			ei_local->irq_requested |= RAETH_IRQ_REQ_IRQ1;
		if (!err2)
			ei_local->irq_requested |= RAETH_IRQ_REQ_IRQ2;
	}
	if (raeth_irq3_was_requested(
		    !!(ei_local->features & FE_IRQ_SEPARATE),
		    !!(ei_local->features & FE_INT_NAPI),
		    !!(ei_local->features & FE_INT_NAPI_TX_RX),
		    !!(ei_local->features & FE_INT_NAPI_RX_ONLY),
		    !!(ei_local->features & (FE_RSS_4RING | FE_RSS_2RING)),
		    err3))
		ei_local->irq_requested |= RAETH_IRQ_REQ_IRQ3;

	err = err0 ? err0 : (err1 ? err1 : (err2 ? err2 : err3));
	if (err)
		goto fail_irqs;

	if (ei_local->chip_name == MT7623_FE) {
		pdev = of_find_device_by_node(np);
		if (!pdev) {
			err = -ENODEV;
			goto fail_irqs;
		}
		gsw = platform_get_drvdata(pdev);
		if (!gsw) {
			put_device(&pdev->dev);
			err = -ENODEV;
			goto fail_irqs;
		}
		ei_local->gsw_irq = gsw->irq;
		put_device(&pdev->dev);
		err = request_threaded_irq(ei_local->gsw_irq,
					   gsw_interrupt, NULL, 0,
					   "gsw", NULL);
		if (err)
			goto fail_irqs;
		ei_local->irq_requested |= RAETH_IRQ_REQ_GSW;

		/* enable switch link change intr */
		err = ra_switch_mdio_legacy_bool_status(
			mii_mgr_write(31, 0x7008, 0x1f));
		if (err)
			goto fail_irqs;
	} else if (ei_local->chip_name == MT7621_FE) {
		ei_local->gsw_irq = ei_local->esw_irq;
		err = request_threaded_irq(ei_local->gsw_irq,
					   gsw_interrupt, NULL, 0,
					   "gsw", NULL);
		if (err)
			goto fail_irqs;
		ei_local->irq_requested |= RAETH_IRQ_REQ_GSW;

		err = ra_switch_mdio_legacy_bool_status(
			mii_mgr_write(31, 0x7008, 0x1f));
		if (err)
			goto fail_irqs;
	}

	if (ei_local->architecture & RAETH_ESW) {
		err = request_irq(ei_local->esw_irq, esw_interrupt,
				  MT_TRIGGER_LOW, "esw", dev);
		if (err)
			goto fail_irqs;
		ei_local->irq_requested |= RAETH_IRQ_REQ_ESW;
	}

	spin_lock_irqsave(&ei_local->irq_lock, flags);

	if (ei_local->features & FE_DLY_INT) {
		ei_local->tx_mask = RLS_DLY_INT;

		if (ei_local->features & FE_RSS_4RING)
			ei_local->rx_mask = RSS_RX_DLY_INT;
		else if (ei_local->features & FE_RSS_2RING)
			ei_local->rx_mask = RSS_RX_DLY_INT0;
		else
			ei_local->rx_mask = RX_DLY_INT;
	} else {
		ei_local->tx_mask = TX_DONE_INT0;
		ei_local->rx_mask = RX_DONE_INT0 | RX_DONE_INT1 | RX_DONE_INT2 | RX_DONE_INT3;
	}

	/* Enable PDMA interrupts */
	if (ei_local->features & FE_DLY_INT) {
		sys_reg_write(RAETH_DLY_INT_CFG, DELAY_INT_INIT);
		if (ei_local->features & FE_RSS_4RING) {
			sys_reg_write(LRO_RX1_DLY_INT, DELAY_INT_INIT);
			sys_reg_write(LRO_RX2_DLY_INT, DELAY_INT_INIT);
			sys_reg_write(LRO_RX3_DLY_INT, DELAY_INT_INIT);
			sys_reg_write(RAETH_FE_INT_ENABLE, RSS_INT_DLY_INT);
		} else if (ei_local->features & FE_RSS_2RING) {
			sys_reg_write(LRO_RX1_DLY_INT, DELAY_INT_INIT);
			sys_reg_write(RAETH_FE_INT_ENABLE, RSS_INT_DLY_INT_2RING);
		} else {
			sys_reg_write(RAETH_FE_INT_ENABLE, RAETH_FE_INT_DLY_INIT);
		}
	} else {
		sys_reg_write(RAETH_FE_INT_ENABLE, RAETH_FE_INT_ALL);
	}

	/* Enable QDMA interrupts */
	if (ei_local->features & FE_QDMA) {
		if (ei_local->features & FE_DLY_INT) {
			sys_reg_write(QDMA_DELAY_INT, DELAY_INT_INIT);
			sys_reg_write(QFE_INT_ENABLE, QFE_INT_DLY_INIT);
		} else {
			sys_reg_write(QFE_INT_ENABLE, QFE_INT_ALL);
		}
	}

	if (ei_local->chip_name == MT7622_FE || ei_local->chip_name == LEOPARD_FE) {
		if (ei_local->architecture & GE1_SGMII_AN)
			sys_reg_write(FE_INT_ENABLE2, MAC1_LINK);
		else if (ei_local->architecture & GE2_SGMII_AN)
			sys_reg_write(FE_INT_ENABLE2, MAC2_LINK);
	}

	/* IRQ separation settings */
	if (ei_local->features & FE_IRQ_SEPARATE) {
		if (ei_local->features & FE_DLY_INT) {
			/* PDMA setting */
			sys_reg_write(PDMA_INT_GRP1, TX_DLY_INT);

			if (ei_local->features & FE_RSS_4RING) {
				/* Enable multipe rx ring delay interrupt */
				reg_val = sys_reg_read(ADMA_LRO_CTRL_DW0);
				reg_val |= PDMA_LRO_DLY_INT_EN;
				sys_reg_write(ADMA_LRO_CTRL_DW0, reg_val);
				sys_reg_write(PDMA_INT_GRP2, (RING0_RX_DLY_INT | RING1_RX_DLY_INT));
				sys_reg_write(PDMA_INT_GRP3, (RING2_RX_DLY_INT | RING3_RX_DLY_INT));

			} else if (ei_local->features & FE_RSS_2RING) {
				reg_val = sys_reg_read(ADMA_LRO_CTRL_DW0);
				reg_val |= PDMA_LRO_DLY_INT_EN;
				sys_reg_write(ADMA_LRO_CTRL_DW0, reg_val);
				sys_reg_write(PDMA_INT_GRP2, RING0_RX_DLY_INT);
				sys_reg_write(PDMA_INT_GRP3, RING1_RX_DLY_INT);
			} else {
				sys_reg_write(PDMA_INT_GRP2, RX_DLY_INT);
			}
			/* QDMA setting */
			sys_reg_write(QDMA_INT_GRP1, RLS_DLY_INT);
			sys_reg_write(QDMA_INT_GRP2, RX_DLY_INT);
		} else {
			/* PDMA setting */
			sys_reg_write(PDMA_INT_GRP1, TX_DONE_INT0);

			/* QDMA setting */
			sys_reg_write(QDMA_INT_GRP1, RLS_DONE_INT);
			sys_reg_write(QDMA_INT_GRP2, RX_DONE_INT0 | RX_DONE_INT1);

			if (ei_local->features & FE_RSS_4RING) {
				sys_reg_write(PDMA_INT_GRP2, (RX_DONE_INT0 | RX_DONE_INT1));
				sys_reg_write(PDMA_INT_GRP3, (RX_DONE_INT2 | RX_DONE_INT3));
			} else if (ei_local->features & FE_RSS_2RING) {
				sys_reg_write(PDMA_INT_GRP2, RX_DONE_INT0);
				sys_reg_write(PDMA_INT_GRP3, RX_DONE_INT1);
			} else {
				sys_reg_write(PDMA_INT_GRP2, RX_DONE_INT0 | RX_DONE_INT1 |
					      RX_DONE_INT2 | RX_DONE_INT3);
			}
		}
		/*leopard fe_int[0~3][223,224,225,219]*/
		if (ei_local->features & (FE_RSS_4RING | FE_RSS_2RING))
			sys_reg_write(FE_INT_GRP, 0x21021030);
		else
			sys_reg_write(FE_INT_GRP, 0x21021000);
	}

	if (ei_local->features & FE_INT_TASKLET) {
		tasklet_init(&ei_local->rx_tasklet, ei_receive_tasklet, 0);
	} else if (ei_local->features & FE_INT_WORKQ) {
		INIT_WORK(&ei_local->rx_wq, ei_receive_workq);
	} else {
		if (ei_local->features & FE_INT_NAPI_TX_RX) {
			napi_enable(&ei_local->napi_tx);
			napi_enable(&ei_local->napi_rx);
		} else if (ei_local->features & FE_INT_NAPI_RX_ONLY) {
			if (ei_local->features & FE_RSS_4RING) {
				napi_enable(&ei_local->napi_rx_rss0);
				napi_enable(&ei_local->napi_rx_rss1);
				napi_enable(&ei_local->napi_rx_rss2);
				napi_enable(&ei_local->napi_rx_rss3);
			} else if (ei_local->features & FE_RSS_2RING) {
				napi_enable(&ei_local->napi_rx_rss0);
				napi_enable(&ei_local->napi_rx_rss1);
			} else {
				napi_enable(&ei_local->napi_rx);
			}
		} else {
			napi_enable(&ei_local->napi);
		}
	}

	spin_unlock_irqrestore(&ei_local->irq_lock, flags);

	return 0;

fail_irqs:
	cleanup_status = fe_int_free_requested_irqs(dev);
	if (err == 0)
		err = cleanup_status;
	return err;
}

static int fe_int_disable(struct net_device *dev)
{
	struct END_DEVICE *ei_local = netdev_priv(dev);
	int status;

	status = fe_int_free_requested_irqs(dev);


	if (ei_local->features & FE_INT_WORKQ)
		cancel_work_sync(&ei_local->rx_wq);
	else if (ei_local->features & FE_INT_TASKLET)
		tasklet_kill(&ei_local->rx_tasklet);

	if (ei_local->features & FE_INT_NAPI) {
		if (ei_local->features & FE_INT_NAPI_TX_RX) {
			napi_disable(&ei_local->napi_tx);
			napi_disable(&ei_local->napi_rx);
		} else if (ei_local->features & FE_INT_NAPI_RX_ONLY) {
			if (ei_local->features & FE_RSS_4RING) {
				napi_disable(&ei_local->napi_rx_rss0);
				napi_disable(&ei_local->napi_rx_rss1);
				napi_disable(&ei_local->napi_rx_rss2);
				napi_disable(&ei_local->napi_rx_rss3);
			} else if (ei_local->features & FE_RSS_2RING) {
				napi_disable(&ei_local->napi_rx_rss0);
				napi_disable(&ei_local->napi_rx_rss1);
			} else {
				napi_disable(&ei_local->napi_rx);
			}
		} else {
			napi_disable(&ei_local->napi);
		}
	}

	return status;
}

int forward_config(struct net_device *dev)
{
	unsigned int reg_val, reg_csg;
	struct END_DEVICE *ei_local = netdev_priv(dev);
	unsigned int reg_val2 = 0;

	if (ei_local->features & FE_HW_VLAN_TX) {
		/*VLAN_IDX 0 = VLAN_ID 0
		 * .........
		 * VLAN_IDX 15 = VLAN ID 15
		 *
		 */
		/* frame engine will push VLAN tag
		 * regarding to VIDX feild in Tx desc.
		 */
		sys_reg_write(RALINK_FRAME_ENGINE_BASE + 0xa8, 0x00010000);
		sys_reg_write(RALINK_FRAME_ENGINE_BASE + 0xac, 0x00030002);
		sys_reg_write(RALINK_FRAME_ENGINE_BASE + 0xb0, 0x00050004);
		sys_reg_write(RALINK_FRAME_ENGINE_BASE + 0xb4, 0x00070006);
		sys_reg_write(RALINK_FRAME_ENGINE_BASE + 0xb8, 0x00090008);
		sys_reg_write(RALINK_FRAME_ENGINE_BASE + 0xbc, 0x000b000a);
		sys_reg_write(RALINK_FRAME_ENGINE_BASE + 0xc0, 0x000d000c);
		sys_reg_write(RALINK_FRAME_ENGINE_BASE + 0xc4, 0x000f000e);
	}

	reg_val = sys_reg_read(GDMA1_FWD_CFG);
	reg_csg = sys_reg_read(CDMA_CSG_CFG);

	if (ei_local->features & FE_GE2_SUPPORT)
		reg_val2 = sys_reg_read(GDMA2_FWD_CFG);

	/* set unicast/multicast/broadcast frame to cpu */
	reg_val &= ~0xFFFF;
	reg_val |= GDMA1_FWD_PORT;
	reg_csg &= ~0x7;

	if (ei_local->features & FE_HW_VLAN_TX)
		dev->features |= NETIF_F_HW_VLAN_CTAG_TX;

	if (ei_local->features & FE_HW_VLAN_RX) {
		dev->features |= NETIF_F_HW_VLAN_CTAG_RX;
		/* enable HW VLAN RX */
		sys_reg_write(CDMP_EG_CTRL, 1);
	}
	if (ei_local->features & FE_CSUM_OFFLOAD) {
		/* enable ipv4 header checksum check */
		reg_val |= GDM1_ICS_EN;
		reg_csg |= ICS_GEN_EN;

		/* enable tcp checksum check */
		reg_val |= GDM1_TCS_EN;
		reg_csg |= TCS_GEN_EN;

		/* enable udp checksum check */
		reg_val |= GDM1_UCS_EN;
		reg_csg |= UCS_GEN_EN;

		if (ei_local->features & FE_GE2_SUPPORT) {
			reg_val2 &= ~0xFFFF;
			reg_val2 |= GDMA2_FWD_PORT;
			reg_val2 |= GDM1_ICS_EN;
			reg_val2 |= GDM1_TCS_EN;
			reg_val2 |= GDM1_UCS_EN;
		}

		if (ei_local->features & FE_HW_LRO)
			dev->features |= NETIF_F_HW_CSUM;
		else
			/* Can checksum TCP/UDP over IPv4 */
			dev->features |= NETIF_F_IP_CSUM;

		if (ei_local->features & FE_TSO) {
			dev->features |= NETIF_F_SG;
			dev->features |= NETIF_F_TSO;
		}

		if (ei_local->features & FE_TSO_V6) {
			dev->features |= NETIF_F_TSO6;
			/* Can checksum TCP/UDP over IPv6 */
			dev->features |= NETIF_F_IPV6_CSUM;
		}
	} else {		/* Checksum offload disabled */
		/* disable ipv4 header checksum check */
		reg_val &= ~GDM1_ICS_EN;
		reg_csg &= ~ICS_GEN_EN;

		/* disable tcp checksum check */
		reg_val &= ~GDM1_TCS_EN;
		reg_csg &= ~TCS_GEN_EN;

		/* disable udp checksum check */
		reg_val &= ~GDM1_UCS_EN;
		reg_csg &= ~UCS_GEN_EN;

		if (ei_local->features & FE_GE2_SUPPORT) {
			reg_val2 &= ~GDM1_ICS_EN;
			reg_val2 &= ~GDM1_TCS_EN;
			reg_val2 &= ~GDM1_UCS_EN;
		}

		/* disable checksum TCP/UDP over IPv4 */
		dev->features &= ~NETIF_F_IP_CSUM;
	}

	sys_reg_write(GDMA1_FWD_CFG, reg_val);
	sys_reg_write(CDMA_CSG_CFG, reg_csg);
	if (ei_local->features & FE_GE2_SUPPORT)
		sys_reg_write(GDMA2_FWD_CFG, reg_val2);

	dev->vlan_features = dev->features;

	/*FE_RST_GLO register definition -
	 *Bit 0: PSE Rest
	 *Reset PSE after re-programming PSE_FQ_CFG.
	 */
	reg_val = 0x1;
	sys_reg_write(FE_RST_GL, reg_val);
	sys_reg_write(FE_RST_GL, 0);	/* update for RSTCTL issue */

	reg_csg = sys_reg_read(CDMA_CSG_CFG);
	reg_val = sys_reg_read(GDMA1_FWD_CFG);

	if (ei_local->features & FE_GE2_SUPPORT)
		reg_val = sys_reg_read(GDMA2_FWD_CFG);

	return 1;
}

void virtif_setup_statistics(struct PSEUDO_ADAPTER *p_ad)
{
	p_ad->stat.tx_packets = 0;
	p_ad->stat.tx_bytes = 0;
	p_ad->stat.tx_dropped = 0;
	p_ad->stat.tx_errors = 0;
	p_ad->stat.tx_aborted_errors = 0;
	p_ad->stat.tx_carrier_errors = 0;
	p_ad->stat.tx_fifo_errors = 0;
	p_ad->stat.tx_heartbeat_errors = 0;
	p_ad->stat.tx_window_errors = 0;

	p_ad->stat.rx_packets = 0;
	p_ad->stat.rx_bytes = 0;
	p_ad->stat.rx_dropped = 0;
	p_ad->stat.rx_errors = 0;
	p_ad->stat.rx_length_errors = 0;
	p_ad->stat.rx_over_errors = 0;
	p_ad->stat.rx_crc_errors = 0;
	p_ad->stat.rx_frame_errors = 0;
	p_ad->stat.rx_fifo_errors = 0;
	p_ad->stat.rx_missed_errors = 0;

	p_ad->stat.collisions = 0;
}

int virtualif_open(struct net_device *dev)
{
	struct PSEUDO_ADAPTER *p_pseudo_ad = netdev_priv(dev);
	struct END_DEVICE *ei_local = netdev_priv(p_pseudo_ad->raeth_dev);

	pr_info("%s: ===> virtualif_open\n", dev->name);

	virtif_setup_statistics(p_pseudo_ad);

	if (ei_local->features & FE_HW_VLAN_TX)
		dev->features |= NETIF_F_HW_VLAN_CTAG_TX;

	if (ei_local->features & FE_HW_VLAN_RX)
		dev->features |= NETIF_F_HW_VLAN_CTAG_RX;

	netif_start_queue(p_pseudo_ad->pseudo_dev);

	return 0;
}

int virtualif_close(struct net_device *dev)
{
	struct PSEUDO_ADAPTER *p_pseudo_ad = netdev_priv(dev);

	pr_info("%s: ===> virtualif_close\n", dev->name);

	netif_stop_queue(p_pseudo_ad->pseudo_dev);

	return 0;
}

int virtualif_send_packets(struct sk_buff *p_skb, struct net_device *dev)
{
	struct PSEUDO_ADAPTER *p_pseudo_ad = netdev_priv(dev);
	struct END_DEVICE *ei_local;

	if (!(p_pseudo_ad->raeth_dev->flags & IFF_UP)) {
		dev_kfree_skb_any(p_skb);
		return 0;
	}
	/* p_skb->cb[40]=0x5a; */
	p_skb->dev = p_pseudo_ad->pseudo_dev;
	ei_local = netdev_priv(p_pseudo_ad->raeth_dev);
	ei_local->ei_start_xmit(p_skb, p_pseudo_ad->raeth_dev, 2);
	return 0;
}

struct net_device_stats *virtualif_get_stats(struct net_device *dev)
{
	struct PSEUDO_ADAPTER *p_ad = netdev_priv(dev);

	return &p_ad->stat;
}

int virtualif_ioctl(struct net_device *net_dev, struct ifreq *ifr, int cmd)
{
	struct ra_mii_ioctl_data mii;
	int access_status;

	if (!ifr || !ifr->ifr_data)
		return -EFAULT;

	access_status = raeth_private_ioctl_access_status(capable(CAP_NET_ADMIN));
	if (access_status != 0)
		return access_status;

	switch (cmd) {
	case RAETH_MII_READ:
		if (copy_from_user(&mii, ifr->ifr_data, sizeof(mii)))
			return -EFAULT;
		if (!mii_mgr_read(mii.phy_id, mii.reg_num, &mii.val_out))
			return -EIO;
		if (copy_to_user(ifr->ifr_data, &mii, sizeof(mii)))
			return -EFAULT;
		break;

	case RAETH_MII_WRITE:
		if (copy_from_user(&mii, ifr->ifr_data, sizeof(mii)))
			return -EFAULT;
		if (!mii_mgr_write(mii.phy_id, mii.reg_num, mii.val_in))
			return -EIO;
		break;
	default:
		return -EOPNOTSUPP;
	}

	return 0;
}

static int ei_change_mtu(struct net_device *dev, int new_mtu)
{
	struct END_DEVICE *ei_local = netdev_priv(dev);

	if (!ei_local) {
		pr_emerg
		    ("%s: %s passed a non-existent private pointer from net_dev!\n",
		     dev->name, __func__);
		return -ENXIO;
	}

	if ((new_mtu > 4096) || (new_mtu < 64))
		return -EINVAL;

	if (new_mtu > 1500)
		return -EINVAL;

	dev->mtu = new_mtu;

	return 0;
}

static int ei_clock_prepare_enable(struct END_DEVICE *ei_local,
				    enum mtk_clks_map clk_id)
{
	struct clk *clk;
	unsigned long mask;
	int ret;

	if (clk_id >= MTK_CLK_MAX)
		return -EINVAL;

	mask = 1UL << clk_id;
	if (ei_local->clk_enabled_mask & mask)
		return 0;

	clk = ei_local->clks[clk_id];
	/* MT7621 intentionally has no common clock-provider handles. */
	if (!clk)
		return 0;
	if (IS_ERR(clk))
		return PTR_ERR(clk);

	ret = clk_prepare_enable(clk);
	if (ret)
		return ret;

	ei_local->clk_enabled_mask |= mask;
	return 0;
}

static void ei_clock_disable_one(struct END_DEVICE *ei_local,
				 enum mtk_clks_map clk_id)
{
	unsigned long mask = 1UL << clk_id;

	if (!(ei_local->clk_enabled_mask & mask))
		return;

	clk_disable_unprepare(ei_local->clks[clk_id]);
	ei_local->clk_enabled_mask &= ~mask;
}

static int ei_clock_disable(struct END_DEVICE *ei_local)
{
	/* Release only clocks whose prepare/enable operation succeeded. */
	ei_clock_disable_one(ei_local, MTK_CLK_SGMII1_CDR_FB);
	ei_clock_disable_one(ei_local, MTK_CLK_SGMII1_CDR_REF);
	ei_clock_disable_one(ei_local, MTK_CLK_SGMII1_RX250M);
	ei_clock_disable_one(ei_local, MTK_CLK_SGMII1_TX250M);
	ei_clock_disable_one(ei_local, MTK_CLK_SGMII_CDR_FB);
	ei_clock_disable_one(ei_local, MTK_CLK_SGMII_CDR_REF);
	ei_clock_disable_one(ei_local, MTK_CLK_SGMII_RX250M);
	ei_clock_disable_one(ei_local, MTK_CLK_SGMII_TX250M);
	ei_clock_disable_one(ei_local, MTK_CLK_SGMIPLL);
	ei_clock_disable_one(ei_local, MTK_CLK_SGMII_TOP);
	ei_clock_disable_one(ei_local, MTK_CLK_TRGPLL);
	ei_clock_disable_one(ei_local, MTK_CLK_GP0);
	ei_clock_disable_one(ei_local, MTK_CLK_FE);
	ei_clock_disable_one(ei_local, MTK_CLK_GP2);
	ei_clock_disable_one(ei_local, MTK_CLK_GP1);
	ei_clock_disable_one(ei_local, MTK_CLK_ESW);
	ei_clock_disable_one(ei_local, MTK_CLK_ETHIF);
	ei_clock_disable_one(ei_local, MTK_CLK_ETH2PLL);
	ei_clock_disable_one(ei_local, MTK_CLK_ETH1PLL);

	if (ei_local->pm_runtime_active) {
		pm_runtime_put_sync(ei_local->dev);
		ei_local->pm_runtime_active = 0;
	}
	if (ei_local->pm_runtime_enabled) {
		pm_runtime_disable(ei_local->dev);
		ei_local->pm_runtime_enabled = 0;
	}

	return 0;
}

static int ei_clock_enable(struct END_DEVICE *ei_local)
{
	unsigned long rate;
	int ret;
	void __iomem *clk_virt_base;
	unsigned int reg_value;

	if (ei_local->architecture & GE2_RAETH_SGMII) {
		clk_virt_base = ioremap(0x102100C0, 0x10);
		if (!clk_virt_base)
			return -ENOMEM;
		reg_value = sys_reg_read(clk_virt_base);
		reg_value &= ~0x8000;	/* [bit15] = 0 */
		sys_reg_write(clk_virt_base, reg_value);
		iounmap(clk_virt_base);
	}

	pm_runtime_enable(ei_local->dev);
	ei_local->pm_runtime_enabled = 1;
	ret = pm_runtime_get_sync(ei_local->dev);
	if (ret < 0) {
		/* get_sync increments the usage counter even on a failed resume. */
		pm_runtime_put_noidle(ei_local->dev);
		ei_clock_disable(ei_local);
		return ret;
	}
	ei_local->pm_runtime_active = 1;

#define ENABLE_RAETH_CLOCK(_id) do { \
	ret = ei_clock_prepare_enable(ei_local, (_id)); \
	if (ret) \
		goto fail; \
} while (0)

	ENABLE_RAETH_CLOCK(MTK_CLK_ETH1PLL);
	ENABLE_RAETH_CLOCK(MTK_CLK_ETH2PLL);
	ENABLE_RAETH_CLOCK(MTK_CLK_ETHIF);
	ENABLE_RAETH_CLOCK(MTK_CLK_ESW);
	ENABLE_RAETH_CLOCK(MTK_CLK_GP1);
	ENABLE_RAETH_CLOCK(MTK_CLK_GP2);

	if (ei_local->chip_name == LEOPARD_FE)
		ENABLE_RAETH_CLOCK(MTK_CLK_FE);

	if (ei_local->architecture & RAETH_ESW)
		ENABLE_RAETH_CLOCK(MTK_CLK_GP0);

	if (ei_local->architecture &
	    (GE1_TRGMII_FORCE_2000 | GE1_TRGMII_FORCE_2600)) {
		if (IS_ERR_OR_NULL(ei_local->clks[MTK_CLK_TRGPLL])) {
			ret = ei_local->clks[MTK_CLK_TRGPLL] ?
			      PTR_ERR(ei_local->clks[MTK_CLK_TRGPLL]) : -ENOENT;
			goto fail;
		}
		ret = clk_set_rate(ei_local->clks[MTK_CLK_TRGPLL], 500000000);
		if (ret) {
			pr_err("Failed to set mt7530 trgmii pll: %d\n", ret);
			goto fail;
		}
		rate = clk_get_rate(ei_local->clks[MTK_CLK_TRGPLL]);
		pr_info("TRGMII_PLL rate = %ld\n", rate);
		ENABLE_RAETH_CLOCK(MTK_CLK_TRGPLL);
	}

	if (ei_local->architecture & RAETH_SGMII) {
		if (ei_local->chip_name == LEOPARD_FE)
			ENABLE_RAETH_CLOCK(MTK_CLK_SGMII_TOP);
		ENABLE_RAETH_CLOCK(MTK_CLK_SGMIPLL);
		ENABLE_RAETH_CLOCK(MTK_CLK_SGMII_TX250M);
		ENABLE_RAETH_CLOCK(MTK_CLK_SGMII_RX250M);
		ENABLE_RAETH_CLOCK(MTK_CLK_SGMII_CDR_REF);
		ENABLE_RAETH_CLOCK(MTK_CLK_SGMII_CDR_FB);
	}

	if (ei_local->architecture & GE2_RAETH_SGMII) {
		/* The SGMII PLL may already be enabled for GE1. */
		ENABLE_RAETH_CLOCK(MTK_CLK_SGMIPLL);
		ENABLE_RAETH_CLOCK(MTK_CLK_SGMII1_TX250M);
		ENABLE_RAETH_CLOCK(MTK_CLK_SGMII1_RX250M);
		ENABLE_RAETH_CLOCK(MTK_CLK_SGMII1_CDR_REF);
		ENABLE_RAETH_CLOCK(MTK_CLK_SGMII1_CDR_FB);
	}

#undef ENABLE_RAETH_CLOCK
	return 0;

fail:
	ei_clock_disable(ei_local);
	return ret;
}

static struct ethtool_ops ra_ethtool_ops = {
	.get_settings = et_get_settings,
	.get_link = et_get_link,
};

static struct ethtool_ops ra_virt_ethtool_ops = {
	.get_settings = et_virt_get_settings,
	.get_link = et_virt_get_link,
};

static const struct net_device_ops virtualif_netdev_ops = {
	.ndo_open = virtualif_open,
	.ndo_stop = virtualif_close,
	.ndo_start_xmit = virtualif_send_packets,
	.ndo_get_stats = virtualif_get_stats,
	.ndo_set_mac_address = ei_set_mac2_addr,
	.ndo_change_mtu = ei_change_mtu,
	.ndo_do_ioctl = virtualif_ioctl,
	.ndo_validate_addr = eth_validate_addr,
};

void raeth_init_pseudo(struct END_DEVICE *p_ad, struct net_device *net_dev)
{
	int index;
	int err;
	struct net_device *dev;
	struct PSEUDO_ADAPTER *p_pseudo_ad;
	struct END_DEVICE *ei_local = netdev_priv(net_dev);

	for (index = 0; index < MAX_PSEUDO_ENTRY; index++) {
		dev = alloc_etherdev_mqs(sizeof(struct PSEUDO_ADAPTER),
					 gmac2_txq_num, 1);
		if (!dev) {
			pr_err("alloc_etherdev for PSEUDO_ADAPTER failed.\n");
			return;
		}
		strncpy(dev->name, DEV2_NAME, sizeof(dev->name) - 1);
		netif_set_real_num_tx_queues(dev, gmac2_txq_num);
		netif_set_real_num_rx_queues(dev, 1);

		ei_mac2_addr_setting(dev);
		/*set my mac*/
		set_mac2_address(dev->dev_addr);
		ether_setup(dev);
		p_pseudo_ad = netdev_priv(dev);

		p_pseudo_ad->pseudo_dev = dev;
		p_pseudo_ad->raeth_dev = net_dev;
		p_ad->pseudo_dev = dev;

		dev->netdev_ops = &virtualif_netdev_ops;

		if (ei_local->features & FE_HW_LRO)
			dev->features |= NETIF_F_HW_CSUM;
		else
			/* Can checksum TCP/UDP over IPv4 */
			dev->features |= NETIF_F_IP_CSUM;

		if (ei_local->features & FE_TSO) {
			dev->features |= NETIF_F_SG;
			dev->features |= NETIF_F_TSO;
		}

		if (ei_local->features & FE_TSO_V6) {
			dev->features |= NETIF_F_TSO6;
			/* Can checksum TCP/UDP over IPv6 */
			dev->features |= NETIF_F_IPV6_CSUM;
		}

		dev->vlan_features = dev->features;

		if (ei_local->features & FE_ETHTOOL) {
			dev->ethtool_ops = &ra_virt_ethtool_ops;
			ethtool_virt_init(dev);
		}

		/* Publish only successfully registered pseudo interfaces. */
		err = register_netdev(dev);
		if (err) {
			p_ad->pseudo_dev = NULL;
			pr_err("register pseudo interface %s failed: %d\n",
			       DEV2_NAME, err);
			free_netdev(dev);
			return;
		}
	}
}

int fe_set_sw_lro_my_ip(char *lan_ip_addr)
{
	int err;

	err = str_to_ip(&lan_ip, lan_ip_addr);
	if (err) {
		pr_err("%s: invalid LAN IPv4 address\n", __func__);
		return err;
	}
	lan_ip = htonl(lan_ip);
	lro_para.lan_ip1 = lan_ip;

	pr_info("[%s]lan_ip_addr = %s (lan_ip = 0x%x)\n",
		__func__, lan_ip_addr, lan_ip);
	return 0;
}

int ei_open(struct net_device *dev)
{
	int err;
	struct END_DEVICE *ei_local;

	ei_local = netdev_priv(dev);

	if (!ei_local) {
		pr_err("%s: ei_open passed a non-existent device!\n",
		       dev->name);
		return -ENXIO;
	}

	if (!try_module_get(THIS_MODULE)) {
		pr_err("%s: Cannot reserve module\n", __func__);
		return -1;
	}

	ei_local->kreset_task = NULL;
	ei_local->kphy_poll_task = NULL;

	pr_info("Raeth %s (", RAETH_VERSION);
	if (ei_local->features & FE_INT_NAPI)
		pr_info("NAPI\n");
	else if (ei_local->features & FE_INT_TASKLET)
		pr_info("Tasklet");
	else if (ei_local->features & FE_INT_WORKQ)
		pr_info("Workqueue");
	pr_info(")\n");

	ei_reset_statistics(ei_local);

	err = ei_init_dma(dev);
	if (err) {
		module_put(THIS_MODULE);
		return err;
	}

	if (ei_local->chip_name != MT7621_FE) {
		fe_gmac_reset();
		err = fe_sw_init();
		if (err) {
			fe_reset();
			ei_deinit_dma(dev);
			if (ei_local->chip_name == MT7622_FE)
				fe_sw_deinit(ei_local);
			module_put(THIS_MODULE);
			return err;
		}
	}

	/* initialize fe and switch register */
	if (ei_local->chip_name == MT7622_FE) {
		err = fe_sw_preinit(ei_local);
		if (err) {
			fe_reset();
			ei_deinit_dma(dev);
			fe_sw_deinit(ei_local);
			module_put(THIS_MODULE);
			return err;
		}
	}

	if (ei_local->features & FE_SW_LRO) {
		err = fe_set_sw_lro_my_ip(ei_local->lan_ip4_addr);
		if (err)
			goto fail_open;
	}

#if defined (CONFIG_RAETH_ESW_CONTROL)
	err = esw_ioctl_init_post();
	if (err)
		goto fail_open;
#endif
	forward_config(dev);

	if ((ei_local->chip_name == MT7623_FE) &&
	    (ei_local->features & FE_HW_LRO)) {
		ei_local->kreset_task =
		    kthread_create(fe_reset_thread, NULL, "FE_reset_kthread");
		if (IS_ERR(ei_local->kreset_task)) {
			err = PTR_ERR(ei_local->kreset_task);
			ei_local->kreset_task = NULL;
			goto fail_open;
		}
		wake_up_process(ei_local->kreset_task);
	}

	/*set hw my mac address*/
	set_mac_address(dev->dev_addr);
	if (ei_local->chip_name == LEOPARD_FE) {
		/*phy led enable*/
		mii_mgr_write_cl45(0, 0x1f, 0x21, 0x8008);
		mii_mgr_write_cl45(0, 0x1f, 0x24, 0x8007);
		mii_mgr_write_cl45(0, 0x1f, 0x25, 0x3f);
		if ((ei_local->architecture & GE2_RGMII_AN)) {
			/* Autonegotiation is required; a failed MDIO write must not
			 * leave the interface running with an unconfigured PHY.
			 */
			err = ra_switch_mdio_legacy_bool_status(
				mii_mgr_write(0, 9, 0x200));
			if (err)
				goto fail_open;
			err = ra_switch_mdio_legacy_bool_status(
				mii_mgr_write(0, 0, 0x1340));
			if (err)
				goto fail_open;
			if (mac_to_gigaphy_mode_addr2 == 0) {
				ei_local->kphy_poll_task =
				    kthread_create(phy_polling_thread, NULL, "phy_polling_kthread");
				if (IS_ERR(ei_local->kphy_poll_task)) {
					err = PTR_ERR(ei_local->kphy_poll_task);
					ei_local->kphy_poll_task = NULL;
					goto fail_open;
				}
				wake_up_process(ei_local->kphy_poll_task);
			}
		} else if (ei_local->architecture & LEOPARD_EPHY_GMII) {
			err = ra_switch_mdio_legacy_bool_status(
				mii_mgr_write(0, 9, 0x200));
			if (err)
				goto fail_open;
			err = ra_switch_mdio_legacy_bool_status(
				mii_mgr_write(0, 0, 0x1340));
			if (err)
				goto fail_open;
		}
	}

	netif_start_queue(dev);

	err = fe_int_enable(dev);
	if (err)
		goto fail_open;

	return 0;

fail_open:
	netif_stop_queue(dev);
	if (!IS_ERR_OR_NULL(ei_local->kphy_poll_task)) {
		kthread_stop(ei_local->kphy_poll_task);
		ei_local->kphy_poll_task = NULL;
	}
	if (!IS_ERR_OR_NULL(ei_local->kreset_task)) {
		kthread_stop(ei_local->kreset_task);
		ei_local->kreset_task = NULL;
	}
	fe_reset();
	ei_deinit_dma(dev);
	if (ei_local->chip_name == MT7622_FE)
		fe_sw_deinit(ei_local);
	module_put(THIS_MODULE);
	return err;
}

int ei_close(struct net_device *dev)
{
	struct END_DEVICE *ei_local = netdev_priv(dev);
	int irq_status;

	/*
	 * Stop background workers and new TX before resetting registers;
	 * both worker threads can access FE/PHY registers asynchronously.
	 */
	if ((ei_local->chip_name == MT7623_FE) &&
	    (ei_local->features & FE_HW_LRO) &&
	    !IS_ERR_OR_NULL(ei_local->kreset_task)) {
		kthread_stop(ei_local->kreset_task);
		ei_local->kreset_task = NULL;
	}

	if (ei_local->chip_name == LEOPARD_FE &&
	    (ei_local->architecture & GE2_RGMII_AN) &&
	    !IS_ERR_OR_NULL(ei_local->kphy_poll_task)) {
		kthread_stop(ei_local->kphy_poll_task);
		ei_local->kphy_poll_task = NULL;
	}

	netif_stop_queue(dev);
	ra2880stop(ei_local);
	irq_status = fe_int_disable(dev);

	/* No IRQ/NAPI worker may touch FE registers during the reset. */
	fe_reset();

	if ((ei_local->features & FE_GE2_SUPPORT) && ei_local->pseudo_dev)
		virtualif_close(ei_local->pseudo_dev);

	ei_deinit_dma(dev);

	if (ei_local->chip_name == MT7622_FE)
		fe_sw_deinit(ei_local);

	module_put(THIS_MODULE);

	return irq_status;
}

static int ei_start_xmit_fake(struct sk_buff *skb, struct net_device *dev)
{
	struct END_DEVICE *ei_local = netdev_priv(dev);

	return ei_local->ei_start_xmit(skb, dev, 1);
}

struct net_device_stats *ra_get_stats(struct net_device *dev)
{
	struct END_DEVICE *ei_local = netdev_priv(dev);

	return &ei_local->stat;
}

int dump_phy_reg(int port_no, int from, int to, int is_local, int page_no)
{
	u32 i;
	u32 temp = 0;
	int status;

	if (port_no < 0 || port_no > 31 || page_no < 0 || page_no > 7 ||
	    (is_local != 0 && is_local != 1) ||
	    from < 0 || to > 31 || from > to)
		return -EINVAL;

	if (is_local == 0) {
		pr_info("\n\nGlobal Register Page %d\n", page_no);
		pr_info("===============");
	} else {
		pr_info("\n\nLocal Register Port %d Page %d\n", port_no,
			page_no);
		pr_info("===============");
	}

	for (i = (u32)from; i <= (u32)to; i++) {
		if (i % 8 == 0)
			pr_info("\n");
		status = ra_switch_phy_read_page_reg_checked(
			(u8)port_no, (u8)page_no, (u8)i, is_local, &temp);
		if (status != 0)
			return status;
		pr_info("%02d: %04X ", i, temp);
	}
	pr_info("\n");
	return 0;
}

int ei_ioctl(struct net_device *dev, struct ifreq *ifr, int cmd)
{
	struct esw_reg reg;
	struct esw_rate ratelimit;
	struct ra_switch_ioctl_data ioctl_data;
	struct qdma_ioctl_data qdma_data;
	struct ephy_ioctl_data ephy_data;

	unsigned int offset = 0;
	unsigned int value = 0;
	int ret = 0;
	int access_status;
	struct END_DEVICE *ei_local = netdev_priv(dev);
	struct ra_mii_ioctl_data mii;
	char ip_tmp[IP4_ADDR_LEN];

	if (!ifr || !ifr->ifr_data)
		return -EFAULT;

	access_status = raeth_private_ioctl_access_status(capable(CAP_NET_ADMIN));
	if (access_status != 0)
		return access_status;

	spin_lock_irq(&ei_local->page_lock);

	switch (cmd) {
	case RAETH_MII_READ:
		spin_unlock_irq(&ei_local->page_lock);
		if (copy_from_user(&mii, ifr->ifr_data, sizeof(mii))) {
			spin_lock_irq(&ei_local->page_lock);
			ret = -EFAULT;
			break;
		}
		spin_lock_irq(&ei_local->page_lock);
		if (!mii_mgr_read(mii.phy_id, mii.reg_num, &mii.val_out)) {
			ret = -EIO;
			break;
		}
		spin_unlock_irq(&ei_local->page_lock);
		if (copy_to_user(ifr->ifr_data, &mii, sizeof(mii))) {
			spin_lock_irq(&ei_local->page_lock);
			ret = -EFAULT;
			break;
		}
		spin_lock_irq(&ei_local->page_lock);
		break;

	case RAETH_MII_WRITE:
		spin_unlock_irq(&ei_local->page_lock);
		if (copy_from_user(&mii, ifr->ifr_data, sizeof(mii))) {
			spin_lock_irq(&ei_local->page_lock);
			ret = -EFAULT;
			break;
		}
		spin_lock_irq(&ei_local->page_lock);
		if (!mii_mgr_write(mii.phy_id, mii.reg_num, mii.val_in))
			ret = -EIO;
		break;
	case RAETH_MII_READ_CL45:
		spin_unlock_irq(&ei_local->page_lock);
		if (copy_from_user(&mii, ifr->ifr_data, sizeof(mii))) {
			spin_lock_irq(&ei_local->page_lock);
			ret = -EFAULT;
			break;
		}
		spin_lock_irq(&ei_local->page_lock);
		ret = raeth_mdio_cl45_address_status(
			mii.port_num, mii.dev_addr, mii.reg_addr);
		if (ret != 0)
			break;
		ret = raeth_mdio_ioctl_status(
			mii_mgr_read_cl45(mii.port_num, mii.dev_addr, mii.reg_addr,
					  &mii.val_out));
		if (ret != 0)
			break;
		spin_unlock_irq(&ei_local->page_lock);
		if (copy_to_user(ifr->ifr_data, &mii, sizeof(mii))) {
			spin_lock_irq(&ei_local->page_lock);
			ret = -EFAULT;
			break;
		}
		spin_lock_irq(&ei_local->page_lock);
		break;
	case RAETH_MII_WRITE_CL45:
		spin_unlock_irq(&ei_local->page_lock);
		if (copy_from_user(&mii, ifr->ifr_data, sizeof(mii))) {
			spin_lock_irq(&ei_local->page_lock);
			ret = -EFAULT;
			break;
		}
		spin_lock_irq(&ei_local->page_lock);
		ret = raeth_mdio_cl45_address_status(
			mii.port_num, mii.dev_addr, mii.reg_addr);
		if (ret != 0)
			break;
		ret = raeth_mdio_ioctl_status(
			mii_mgr_write_cl45(mii.port_num, mii.dev_addr, mii.reg_addr,
					   mii.val_in));
		break;
	case RAETH_ESW_REG_READ:
		spin_unlock_irq(&ei_local->page_lock);
		if (copy_from_user(&reg, ifr->ifr_data, sizeof(reg))) {
			spin_lock_irq(&ei_local->page_lock);
			ret = -EFAULT;
			break;
		}
		spin_lock_irq(&ei_local->page_lock);
		if (raeth_esw_reg_offset_status(reg.off, REG_ESW_MAX) != 0) {
			ret = -EINVAL;
			break;
		}
		reg.val = sys_reg_read(RALINK_ETH_SW_BASE + reg.off);
		spin_unlock_irq(&ei_local->page_lock);
		if (copy_to_user(ifr->ifr_data, &reg, sizeof(reg))) {
			spin_lock_irq(&ei_local->page_lock);
			ret = -EFAULT;
			break;
		}
		spin_lock_irq(&ei_local->page_lock);
		break;
	case RAETH_ESW_REG_WRITE:
		spin_unlock_irq(&ei_local->page_lock);
		if (copy_from_user(&reg, ifr->ifr_data, sizeof(reg))) {
			spin_lock_irq(&ei_local->page_lock);
			ret = -EFAULT;
			break;
		}
		spin_lock_irq(&ei_local->page_lock);
		if (raeth_esw_reg_offset_status(reg.off, REG_ESW_MAX) != 0) {
			ret = -EINVAL;
			break;
		}
		sys_reg_write(RALINK_ETH_SW_BASE + reg.off, reg.val);
		break;
	case RAETH_ESW_PHY_DUMP:
		spin_unlock_irq(&ei_local->page_lock);
		if (copy_from_user(&reg, ifr->ifr_data, sizeof(reg))) {
			spin_lock_irq(&ei_local->page_lock);
			ret = -EFAULT;
			break;
		}
		spin_lock_irq(&ei_local->page_lock);
		if (reg.val > 4 && reg.val != 32) {
			ret = -EINVAL;
			break;
		}
		/* SPEC defined Register 0~15
		 * Global Register 16~31 for each page
		 * Local Register 16~31 for each page
		 */
		pr_info("SPEC defined Register");
		if (reg.val == 32) {
			int i = 0;

			for (i = 0; i < 5; i++) {
				pr_info("\n[Port %d]===============", i);
				for (offset = 0; offset < 16; offset++) {
					if (offset % 8 == 0)
						pr_info("\n");
					if (!mii_mgr_read(i, offset, &value)) {
						ret = -EIO;
						goto phy_dump_done;
					}
					pr_info("%02d: %04X ", offset, value);
				}
			}
		} else {
			pr_info("\n[Port %d]===============", reg.val);
			for (offset = 0; offset < 16; offset++) {
				if (offset % 8 == 0)
					pr_info("\n");
				if (!mii_mgr_read(reg.val, offset, &value)) {
					ret = -EIO;
					goto phy_dump_done;
				}
				pr_info("%02d: %04X ", offset, value);
			}
		}

		for (offset = 0; offset < 5; offset++) {
			if (reg.val == 32) {
				if (dump_phy_reg(0, 16, 31, 0, offset) != 0) {
					ret = -EIO;
					goto phy_dump_done;
				}
			} else if (dump_phy_reg(reg.val, 16, 31, 0, offset) != 0) {
				ret = -EIO;
				goto phy_dump_done;
			}
		}

		if (reg.val == 32) {
			for (offset = 0; offset < 5; offset++) {
				if (dump_phy_reg(offset, 16, 31, 1, 0) != 0 ||
				    dump_phy_reg(offset, 16, 31, 1, 1) != 0 ||
				    dump_phy_reg(offset, 16, 31, 1, 2) != 0 ||
				    dump_phy_reg(offset, 16, 31, 1, 3) != 0) {
					ret = -EIO;
					goto phy_dump_done;
				}
			}
		} else if (dump_phy_reg(reg.val, 16, 31, 1, 0) != 0 ||
			   dump_phy_reg(reg.val, 16, 31, 1, 1) != 0 ||
			   dump_phy_reg(reg.val, 16, 31, 1, 2) != 0 ||
			   dump_phy_reg(reg.val, 16, 31, 1, 3) != 0) {
			ret = -EIO;
			goto phy_dump_done;
		}

phy_dump_done:
		break;

	case RAETH_ESW_INGRESS_RATE:
		spin_unlock_irq(&ei_local->page_lock);
		if (copy_from_user(&ratelimit, ifr->ifr_data, sizeof(ratelimit))) {
			spin_lock_irq(&ei_local->page_lock);
			ret = -EFAULT;
			break;
		}
		spin_lock_irq(&ei_local->page_lock);
		ret = raeth_esw_rate_ioctl_status(ratelimit.on_off,
						  ratelimit.port,
						  ratelimit.bw);
		if (ret != 0)
			break;
		offset = 0x1800 + (0x100 * ratelimit.port);
		value = sys_reg_read(RALINK_ETH_SW_BASE + offset);

		value &= 0xffff0000;
		if (ratelimit.on_off == 1) {
			value |= (ratelimit.on_off << 15);
			if (ratelimit.bw < 100) {
				value |= (0x0 << 8);
				value |= ratelimit.bw;
			} else if (ratelimit.bw < 1000) {
				value |= (0x1 << 8);
				value |= ratelimit.bw / 10;
			} else if (ratelimit.bw < 10000) {
				value |= (0x2 << 8);
				value |= ratelimit.bw / 100;
			} else if (ratelimit.bw < 100000) {
				value |= (0x3 << 8);
				value |= ratelimit.bw / 1000;
			} else {
				value |= (0x4 << 8);
				value |= ratelimit.bw / 10000;
			}
		}
		pr_info("offset = 0x%4x value=0x%x\n\r", offset, value);
		ret = raeth_mdio_ioctl_status(mii_mgr_write(0x1f, offset, value));
		break;

	case RAETH_ESW_EGRESS_RATE:
		spin_unlock_irq(&ei_local->page_lock);
		if (copy_from_user(&ratelimit, ifr->ifr_data, sizeof(ratelimit))) {
			spin_lock_irq(&ei_local->page_lock);
			ret = -EFAULT;
			break;
		}
		spin_lock_irq(&ei_local->page_lock);
		ret = raeth_esw_rate_ioctl_status(ratelimit.on_off,
						  ratelimit.port,
						  ratelimit.bw);
		if (ret != 0)
			break;
		offset = 0x1040 + (0x100 * ratelimit.port);
		value = sys_reg_read(RALINK_ETH_SW_BASE + offset);

		value &= 0xffff0000;
		if (ratelimit.on_off == 1) {
			value |= (ratelimit.on_off << 15);
			if (ratelimit.bw < 100) {
				value |= (0x0 << 8);
				value |= ratelimit.bw;
			} else if (ratelimit.bw < 1000) {
				value |= (0x1 << 8);
				value |= ratelimit.bw / 10;
			} else if (ratelimit.bw < 10000) {
				value |= (0x2 << 8);
				value |= ratelimit.bw / 100;
			} else if (ratelimit.bw < 100000) {
				value |= (0x3 << 8);
				value |= ratelimit.bw / 1000;
			} else {
				value |= (0x4 << 8);
				value |= ratelimit.bw / 10000;
			}
		}
		pr_info("offset = 0x%4x value=0x%x\n\r", offset, value);
		ret = raeth_mdio_ioctl_status(mii_mgr_write(0x1f, offset, value));
		break;

	case RAETH_SET_LAN_IP:
		spin_unlock_irq(&ei_local->page_lock);
		if (copy_from_user(ip_tmp, ifr->ifr_data, IP4_ADDR_LEN)) {
			spin_lock_irq(&ei_local->page_lock);
			ret = -EFAULT;
			break;
		}
		ret = raeth_lan_ip_ioctl_status(ip_tmp, sizeof(ip_tmp));
		/* Restore the lock before the common epilogue, even on bad input. */
		spin_lock_irq(&ei_local->page_lock);
		if (ret != 0)
			break;
		if (ei_local->features & FE_SW_LRO) {
			ret = fe_set_sw_lro_my_ip(ip_tmp);
			if (ret != 0)
				break;
		}
		strlcpy(ei_local->lan_ip4_addr, ip_tmp,
			sizeof(ei_local->lan_ip4_addr));
		pr_info("RAETH_SET_LAN_IP: %s\n", ei_local->lan_ip4_addr);

		if (ei_local->features & FE_HW_LRO)
			fe_set_hw_lro_my_ip(ei_local->lan_ip4_addr);
		break;

	case RAETH_SW_IOCTL:
		spin_unlock_irq(&ei_local->page_lock);
		if (copy_from_user(&ioctl_data, ifr->ifr_data, sizeof(ioctl_data))) {
			spin_lock_irq(&ei_local->page_lock);
			ret = -EFAULT;
			break;
		}
		spin_lock_irq(&ei_local->page_lock);
		ret = sw_ioctl(&ioctl_data);
		if (ret == 0 && (ioctl_data.cmd == SW_IOCTL_READ_REG ||
			 ioctl_data.cmd == SW_IOCTL_GET_PHY_REG)) {
			/* copy_to_user may sleep; do not hold the driver's IRQ spinlock. */
			spin_unlock_irq(&ei_local->page_lock);
			if (copy_to_user(ifr->ifr_data, &ioctl_data,
					 sizeof(ioctl_data)))
				ret = -EFAULT;
			spin_lock_irq(&ei_local->page_lock);
		}
		break;

	case RAETH_QDMA_IOCTL:

		spin_unlock_irq(&ei_local->page_lock);
		if (copy_from_user(&qdma_data, ifr->ifr_data, sizeof(qdma_data))) {
			spin_lock_irq(&ei_local->page_lock);
			ret = -EFAULT;
			break;
		}
		spin_lock_irq(&ei_local->page_lock);
		ret = ei_qdma_ioctl(dev, ifr, &qdma_data);

		break;

	case RAETH_EPHY_IOCTL:

		spin_unlock_irq(&ei_local->page_lock);
		if (copy_from_user(&ephy_data, ifr->ifr_data, sizeof(ephy_data))) {
			spin_lock_irq(&ei_local->page_lock);
			ret = -EFAULT;
			break;
		}
		/* PHY calibration polls MDIO for long periods; keep IRQs enabled. */
		ret = ephy_ioctl(dev, ifr, &ephy_data);
		spin_lock_irq(&ei_local->page_lock);

		break;

	default:
		ret = -EOPNOTSUPP;
		break;
	}

	spin_unlock_irq(&ei_local->page_lock);
	return ret;
}

static const struct net_device_ops ei_netdev_ops = {
	.ndo_init = ei_init,
	.ndo_uninit = ei_uninit,
	.ndo_open = ei_open,
	.ndo_stop = ei_close,
	.ndo_start_xmit = ei_start_xmit_fake,
	.ndo_get_stats = ra_get_stats,
	.ndo_set_mac_address = ei_set_mac_addr,
	.ndo_change_mtu = ei_change_mtu,
	.ndo_do_ioctl = ei_ioctl,
	.ndo_validate_addr = eth_validate_addr,
#ifdef CONFIG_NET_POLL_CONTROLLER
	.ndo_poll_controller = raeth_poll_full,
#endif
};

void raeth_setup_dev_fptable(struct net_device *dev)
{
	struct END_DEVICE *ei_local = netdev_priv(dev);

	dev->netdev_ops = &ei_netdev_ops;

	if (ei_local->features & FE_ETHTOOL)
		dev->ethtool_ops = &ra_ethtool_ops;

#define TX_TIMEOUT (5 * HZ)
	dev->watchdog_timeo = TX_TIMEOUT;
}

int ei_ioc_setting(struct platform_device *pdev, struct END_DEVICE *ei_local)
{
	void __iomem *reg_virt;
	/* unsigned int reg_val; */

	if (ei_local->features & FE_HW_IOCOHERENT) {
		pr_info("[Raether] HW IO coherent is enabled !\n");
		/* enable S4 coherence function */
		reg_virt = ioremap(0x10395000, 0x10);
		if (!reg_virt)
			return -ENOMEM;
		sys_reg_write(reg_virt, 0x00000003);

		/* Enable ETHSYS io coherence path */
		/*reg_virt = ioremap(HW_IOC_BASE, 0x10);*/
		/*reg_virt += IOC_OFFSET;*/
		/*reg_val = sys_reg_read(reg_virt);*/

		/*if (ei_local->features & FE_QDMA_FQOS)*/
		/*	reg_val |= IOC_ETH_PDMA;*/
		/*else*/
		/*	reg_val |= IOC_ETH_PDMA | IOC_ETH_QDMA;*/

		/*sys_reg_write(reg_virt, reg_val);*/
		/*reg_virt -= IOC_OFFSET;*/
		iounmap(reg_virt);

		arch_setup_dma_ops(&pdev->dev, 0, 0, NULL, TRUE);

		if (ei_local->features & FE_QDMA_FQOS)
			arch_setup_dma_ops(&ei_local->qdma_pdev->dev,
					   0, 0, NULL, FALSE);
		else
			arch_setup_dma_ops(&ei_local->qdma_pdev->dev,
					   0, 0, NULL, TRUE);
	} else {
		pr_info("[Raether] HW IO coherent is disabled !\n");
		arch_setup_dma_ops(&pdev->dev, 0, 0, NULL, FALSE);
		arch_setup_dma_ops(&ei_local->qdma_pdev->dev,
				   0, 0, NULL, FALSE);
	}

	return 0;
}

static int fe_chip_name_config(struct END_DEVICE *ei_local, struct platform_device *pdev)
{
	const char *pm;
	int ret;

	ret = of_property_read_string(pdev->dev.of_node, "compatible", &pm);
	if (ret) {
		dev_err(&pdev->dev, "failed to read Ethernet compatible property: %d\n", ret);
		return ret;
	}

	if (!strcasecmp(pm, "mediatek,mt7621-eth")) {
		ei_local->chip_name = MT7621_FE;
		pr_info("CHIP_ID = MT7621\n");
	} else if (!strcasecmp(pm, "mediatek,mt7622-raeth")) {
		ei_local->chip_name = MT7622_FE;
		pr_info("CHIP_ID = MT7622\n");
	} else if (!strcasecmp(pm, "mediatek,mt7623-eth")) {
		ei_local->chip_name = MT7623_FE;
		pr_info("CHIP_ID = MT7623\n");
	} else if (!strcasecmp(pm, "mediatek,leopard-eth")) {
		ei_local->chip_name = LEOPARD_FE;
		pr_info("CHIP_ID = LEOPARD_FE\n");
	} else {
		dev_err(&pdev->dev, "unsupported Ethernet compatible: %s\n", pm);
		return -EINVAL;
	}

	return 0;
}
void raeth_set_wol(bool enable)
{
	unsigned int reg_value = 0;

	if (enable) {
		reg_value = sys_reg_read(MAC1_WOL);
		reg_value |= (WOL_INT_CLR | WOL_INT_EN | WOL_EN);
		sys_reg_write(MAC1_WOL, reg_value);

	} else {
		reg_value = sys_reg_read(MAC1_WOL);
		reg_value &= ~(WOL_INT_EN | WOL_EN);
		sys_reg_write(MAC1_WOL, reg_value);
	}
}

#if (0)
static int raeth_resume(struct device *dev)
{
	raeth_set_wol(false);
	return 0;
}

static int raeth_suspend(struct device *dev)
{
	raeth_set_wol(true);
	return 0;
}
#endif
u32 mac_to_gigaphy_mode_addr;
u32 mac_to_gigaphy_mode_addr2;
static int
raeth_of_phy_address_read(void *context, const char *property,
			  unsigned int *value)
{
	struct device_node *node = (struct device_node *)context;

	if (!node || !property || !value)
		return -EINVAL;
	return of_property_read_u32(node, property, value);
}

static int
raeth_resolve_phy_address(struct platform_device *pdev, const char *property,
			  u32 *address)
{
	unsigned int resolved;
	int ret;

	if (!pdev || !property || !address)
		return -EINVAL;
	ret = mii_mgr_phy_address_resolve_status(
		raeth_of_phy_address_read, pdev->dev.of_node, property, &resolved);
	if (ret) {
		dev_err(&pdev->dev,
			"required PHY address property %s is missing or invalid: %d\n",
			property, ret);
		return ret;
	}
	*address = resolved;
	return 0;
}

int raeth_arch_setting(struct END_DEVICE *ei_local, struct platform_device *pdev)
{
	const char *pm;
	int ret;

	mac_to_gigaphy_mode_addr = 0;
	mac_to_gigaphy_mode_addr2 = 0;
	ret = of_property_read_string(pdev->dev.of_node, "wan_at", &pm);
	if (!ret) {
		ei_local->architecture |= LAN_WAN_SUPPORT;
		if (!ret && !strcasecmp(pm, "p4")) {
			ei_local->architecture |= WAN_AT_P4;
			pr_info("WAN at P4\n");
		} else if (!ret && !strcasecmp(pm, "p0")) {
			ei_local->architecture |= WAN_AT_P0;
			pr_info("WAN at P0\n");
		}
	}
	ret = of_property_read_string(pdev->dev.of_node, "gmac1-support", &pm);
	if (!ret && !strcasecmp(pm, "sgmii-1")) {
		ei_local->architecture |= RAETH_SGMII;
		pr_info("GMAC1 support SGMII\n");
		ret = of_property_read_string(pdev->dev.of_node, "sgmii-mode-1", &pm);
		if (!ret && !strcasecmp(pm, "force-2500")) {
			pr_info("GE1_SGMII_FORCE_2500\n");
			ei_local->architecture |= GE1_SGMII_FORCE_2500;
		} else if (!ret && !strcasecmp(pm, "an")) {
			pr_info("GE1_SGMII_AN\n");
			ei_local->architecture |= GE1_SGMII_AN;
			ret = raeth_resolve_phy_address(pdev, "gmac1-phy-address",
						 &mac_to_gigaphy_mode_addr);
			if (ret)
				return ret;
			pr_info("mac_to_gigaphy_mode_addr = 0x%x\n", mac_to_gigaphy_mode_addr);
		}
	} else if (!ret && !strcasecmp(pm, "rgmii-1")) {
		pr_info("GMAC1 support rgmii\n");
		ret = of_property_read_string(pdev->dev.of_node, "rgmii-mode-1", &pm);
		if (!ret && !strcasecmp(pm, "force-1000")) {
			pr_info("GE1_RGMII_FORCE_1000\n");
			ei_local->architecture |= GE1_RGMII_FORCE_1000;
		} else if (!ret && !strcasecmp(pm, "an")) {
			pr_info("GE1_RGMII_AN\n");
			ret = raeth_resolve_phy_address(pdev, "gmac1-phy-address",
						 &mac_to_gigaphy_mode_addr);
			if (ret)
				return ret;
			ei_local->architecture |= GE1_RGMII_AN;
			pr_info("mac_to_gigaphy_mode_addr = 0x%x\n", mac_to_gigaphy_mode_addr);
		} else if (!ret && !strcasecmp(pm, "one-ephy")) {
			pr_info("GE1_RGMII_ONE_EPHY\n");
			ei_local->architecture |= GE1_RGMII_ONE_EPHY;
		}

	} else if (!ret && !strcasecmp(pm, "esw")) {
		pr_info("Embedded 5-Port Switch\n");
		ei_local->architecture |= RAETH_ESW;
		if (ei_local->chip_name == MT7622_FE) {
			ei_local->architecture |= MT7622_EPHY;
		} else if (ei_local->chip_name == LEOPARD_FE) {
			ret = of_property_read_string(pdev->dev.of_node, "gmac0", &pm);
			if (!ret && !strcasecmp(pm, "gmii"))
				ei_local->architecture |= LEOPARD_EPHY_GMII;
			ei_local->architecture |= LEOPARD_EPHY;
		}
	} else if (!ret && !strcasecmp(pm, "none")) {
		pr_info("GE1_RGMII_NONE\n");
		ei_local->architecture |= GE1_RGMII_NONE;
	}  else {
		pr_info("GE1 dts parsing error\n");
	}

	ret = of_property_read_string(pdev->dev.of_node, "gmac2-support", &pm);
	if (!ret) {
		ei_local->architecture |= GMAC2;
		ei_local->features |= FE_GE2_SUPPORT;
	}
	if (!ret && !strcasecmp(pm, "sgmii-2")) {
		ei_local->architecture |= GE2_RAETH_SGMII;
		pr_info("GMAC2 support SGMII\n");
		ret = of_property_read_string(pdev->dev.of_node, "sgmii-mode-2", &pm);
		if (!ret && !strcasecmp(pm, "force-2500")) {
			pr_info("GE2_SGMII_FORCE_2500\n");
			ei_local->architecture |= GE2_SGMII_FORCE_2500;
			ret = of_property_read_string(pdev->dev.of_node, "gmac2-force", &pm);
			if (!ret && !strcasecmp(pm, "sgmii-switch")) {
				ei_local->architecture |= SGMII_SWITCH;
				pr_info("GE2_SGMII_FORCE LINK SWITCH\n");
			}
		} else if (!ret && !strcasecmp(pm, "an")) {
			pr_info("GE2_SGMII_AN\n");
			ei_local->architecture |= GE2_SGMII_AN;
			ret = raeth_resolve_phy_address(pdev, "gmac2-phy-address",
						 &mac_to_gigaphy_mode_addr2);
			if (ret)
				return ret;
		}
	} else if (!ret && !strcasecmp(pm, "rgmii-2")) {
		pr_info("GMAC2 support rgmii\n");
		ret = of_property_read_string(pdev->dev.of_node, "rgmii-mode-2", &pm);
		if (!ret && !strcasecmp(pm, "force-1000")) {
			pr_info("GE2_RGMII_FORCE_1000\n");
			ei_local->architecture |= GE2_RGMII_FORCE_1000;
		} else if (!ret && !strcasecmp(pm, "an")) {
			pr_info("RGMII_AN (External GigaPhy)\n");
			ret = raeth_resolve_phy_address(pdev, "gmac2-phy-address",
						 &mac_to_gigaphy_mode_addr2);
			if (ret)
				return ret;
			pr_info("mac_to_gigaphy_mode_addr2 = 0x%x\n", mac_to_gigaphy_mode_addr2);
			ei_local->architecture |= GE2_RGMII_AN;
		} else if (!ret && !strcasecmp(pm, "an-internal")) {
			pr_info("RGMII_AN (Internal GigaPhy)\n");
			ei_local->architecture |= GE2_INTERNAL_GPHY;
		}
	} else {
		pr_info("GE2 no connect\n");
	}
	return 0;
}

static void fe_tx_rx_dec_release(struct END_DEVICE *ei_local)
{
	unsigned int i;

	kfree(ei_local->free_skb);
	ei_local->free_skb = NULL;
	kfree(ei_local->free_txd_num);
	ei_local->free_txd_num = NULL;
	kfree(ei_local->free_txd_head);
	ei_local->free_txd_head = NULL;
	kfree(ei_local->free_txd_tail);
	ei_local->free_txd_tail = NULL;
	kfree(ei_local->txd_pool_info);
	ei_local->txd_pool_info = NULL;
	kfree(ei_local->skb_free);
	ei_local->skb_free = NULL;
	kfree(ei_local->rls_cnt);
	ei_local->rls_cnt = NULL;
	for (i = 0; i < MAX_RX_RING_NUM; i++) {
		kfree(ei_local->netrx_skb_data[i]);
		ei_local->netrx_skb_data[i] = NULL;
	}
	kfree(ei_local->netrx0_skb_data);
	ei_local->netrx0_skb_data = NULL;

	gmac1_txq_num = 0;
	gmac1_txq_txd_num = 0;
	gmac1_txd_num = 0;
	gmac2_txq_num = 0;
	gmac2_txq_txd_num = 0;
	gmac2_txd_num = 0;
	num_rx_desc = 0;
	num_tx_max_process = 0;
	num_tx_desc = 0;
	total_txq_num = 0;
}

static int fe_tx_rx_dec(struct END_DEVICE *ei_local, struct platform_device *pdev)
{
	struct device_node *node = pdev->dev.of_node;
	struct property *gmac2_queue_property;
	struct property *gmac2_desc_property;
	u32 txq1_num;
	u32 txq1_desc_num;
	u32 txq2_num = 0;
	u32 txq2_desc_num = 0;
	u32 rx_desc_num;
	u32 txd1_num;
	u32 txd2_num;
	u32 tx_desc_count;
	u32 tx_queue_count;
	unsigned int i;
	int ret;

	ret = of_property_read_u32(node, "gmac1_txq_num", &txq1_num);
	if (ret) {
		dev_err(&pdev->dev, "failed to read gmac1_txq_num: %d\n", ret);
		return ret;
	}
	ret = of_property_read_u32(node, "gmac1_txq_txd_num", &txq1_desc_num);
	if (ret) {
		dev_err(&pdev->dev, "failed to read gmac1_txq_txd_num: %d\n", ret);
		return ret;
	}
	ret = of_property_read_u32(node, "num_rx_desc", &rx_desc_num);
	if (ret) {
		dev_err(&pdev->dev, "failed to read num_rx_desc: %d\n", ret);
		return ret;
	}

	gmac2_queue_property = of_find_property(node, "gmac2_txq_num", NULL);
	gmac2_desc_property = of_find_property(node, "gmac2_txq_txd_num", NULL);
	if (!!gmac2_queue_property != !!gmac2_desc_property ||
	    ((ei_local->features & FE_GE2_SUPPORT) &&
	     (!gmac2_queue_property || !gmac2_desc_property))) {
		dev_err(&pdev->dev,
			"GMAC2 descriptor properties must be supplied as a pair\n");
		return -EINVAL;
	}
	if (gmac2_queue_property) {
		ret = of_property_read_u32(node, "gmac2_txq_num", &txq2_num);
		if (ret) {
			dev_err(&pdev->dev, "failed to read gmac2_txq_num: %d\n", ret);
			return ret;
		}
		ret = of_property_read_u32(node, "gmac2_txq_txd_num",
					   &txq2_desc_num);
		if (ret) {
			dev_err(&pdev->dev,
				"failed to read gmac2_txq_txd_num: %d\n", ret);
			return ret;
		}
	}

	ret = raeth_desc_policy_calculate(txq1_num, txq1_desc_num,
					  txq2_num, txq2_desc_num,
					  rx_desc_num,
					  !!(ei_local->features & FE_GE2_SUPPORT),
					  &txd1_num, &txd2_num,
					  &tx_desc_count, &tx_queue_count);
	if (ret) {
		dev_err(&pdev->dev,
			"invalid Ethernet descriptor configuration: %d\n", ret);
		return ret;
	}

	/* Publish shared descriptor counts only after all DT values validate. */
	gmac1_txq_num = txq1_num;
	gmac1_txq_txd_num = txq1_desc_num;
	gmac1_txd_num = txd1_num;
	gmac2_txq_num = txq2_num;
	gmac2_txq_txd_num = txq2_desc_num;
	gmac2_txd_num = txd2_num;
	num_rx_desc = rx_desc_num;
	num_tx_desc = tx_desc_count;
	total_txq_num = tx_queue_count;
	num_tx_max_process = tx_desc_count;

	ei_local->free_skb = kmalloc_array(tx_desc_count,
					   sizeof(struct sk_buff *), GFP_KERNEL);
	if (!ei_local->free_skb)
		goto no_memory;
	ei_local->free_txd_num = kmalloc_array(tx_queue_count,
					       sizeof(atomic_t), GFP_KERNEL);
	if (!ei_local->free_txd_num)
		goto no_memory;
	ei_local->free_txd_head = kmalloc_array(tx_queue_count,
						sizeof(unsigned int), GFP_KERNEL);
	if (!ei_local->free_txd_head)
		goto no_memory;
	ei_local->free_txd_tail = kmalloc_array(tx_queue_count,
						sizeof(unsigned int), GFP_KERNEL);
	if (!ei_local->free_txd_tail)
		goto no_memory;
	ei_local->txd_pool_info = kmalloc_array(tx_desc_count,
						sizeof(unsigned int), GFP_KERNEL);
	if (!ei_local->txd_pool_info)
		goto no_memory;
	ei_local->skb_free = kmalloc_array(tx_desc_count,
					   sizeof(struct sk_buff *), GFP_KERNEL);
	if (!ei_local->skb_free)
		goto no_memory;
	ei_local->rls_cnt = kmalloc_array(tx_queue_count,
					  sizeof(unsigned int), GFP_KERNEL);
	if (!ei_local->rls_cnt)
		goto no_memory;
	for (i = 0; i < MAX_RX_RING_NUM; i++) {
		ei_local->netrx_skb_data[i] =
			kmalloc_array(rx_desc_num, sizeof(void *), GFP_KERNEL);
		if (!ei_local->netrx_skb_data[i])
			goto no_memory;
	}
	ei_local->netrx0_skb_data =
		kmalloc_array(rx_desc_num, sizeof(void *), GFP_KERNEL);
	if (!ei_local->netrx0_skb_data)
		goto no_memory;

	return 0;

no_memory:
	dev_err(&pdev->dev,
		"failed to allocate Ethernet descriptor bookkeeping arrays\n");
	fe_tx_rx_dec_release(ei_local);
	return -ENOMEM;
}


static int raeth_get_irq(struct platform_device *pdev,
			 unsigned int index, unsigned int *irq)
{
	int irq_number;
	int status;

	if (!pdev || !irq)
		return -EINVAL;

	irq_number = platform_get_irq(pdev, index);
	status = raeth_irq_resolve_status(irq_number, irq);
	if (status != 0)
		dev_err(&pdev->dev, "failed to get Ethernet IRQ %u: %d\n",
			index, status);
	return status;
}

static int rather_probe(struct platform_device *pdev)
{
	struct resource *res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	struct END_DEVICE *ei_local;
	struct net_device *netdev;
	struct device_node *node;
	const char *mac_addr;
	int ret;
	int i;
	int clocks_enabled = 0;
	int desc_initialized = 0;
	int debug_proc_initialized = 0;
#if defined (CONFIG_RAETH_ESW_CONTROL)
	int esw_control_initialized = 0;
#endif

	netdev = alloc_etherdev_mqs(sizeof(struct END_DEVICE),
				    1, 1);
	if (!netdev)
		return -ENOMEM;

	SET_NETDEV_DEV(netdev, &pdev->dev);

	dev_raether = netdev;
	ei_local = netdev_priv(netdev);
	ei_local->dev = &pdev->dev;
	ei_local->netdev = netdev;
	fe_features_config(ei_local);
	fe_architecture_config(ei_local);
	ret = fe_chip_name_config(ei_local, pdev);
	if (ret)
		goto err_free_dev;
	ret = raeth_arch_setting(ei_local, pdev);
	if (ret)
		goto err_free_dev;
	ret = fe_tx_rx_dec(ei_local, pdev);
	if (ret)
		goto err_free_dev;
	desc_initialized = 1;

	ret = of_property_read_bool(pdev->dev.of_node, "dma-coherent");
	if (ret)
		ei_local->features |= FE_HW_IOCOHERENT;

	if ((ei_local->features & FE_HW_IOCOHERENT) &&
	    (ei_local->features & FE_QDMA_FQOS)) {
		ei_local->qdma_pdev =
			platform_device_alloc("QDMA", PLATFORM_DEVID_AUTO);
		if (!ei_local->qdma_pdev) {
			dev_err(&pdev->dev,
				"QDMA platform device allocate fail!\n");
			ret = -ENOMEM;
			goto err_free_dev;
		}

		ei_local->qdma_pdev->dev.coherent_dma_mask = DMA_BIT_MASK(32);
		ei_local->qdma_pdev->dev.dma_mask =
			&ei_local->qdma_pdev->dev.coherent_dma_mask;
	} else {
		ei_local->qdma_pdev = pdev;
	}

	/* iomap registers */
	node = of_parse_phandle(pdev->dev.of_node, "mediatek,ethsys", 0);
	if (!node) {
		dev_err(&pdev->dev, "no ethsys device-tree node found\n");
		ret = -ENODEV;
		goto err_free_dev;
	}
	ethdma_sysctl_base = of_iomap(node, 0);
	of_node_put(node);
	if (!ethdma_sysctl_base) {
		dev_err(&pdev->dev, "failed to map ethdma_sysctl_base\n");
		ret = -ENOMEM;
		goto err_free_dev;
	}

	ethdma_frame_engine_base = devm_ioremap_resource(&pdev->dev, res);
	if (IS_ERR(ethdma_frame_engine_base)) {
		ret = PTR_ERR(ethdma_frame_engine_base);
		dev_err(&pdev->dev, "no ethdma_frame_engine_base found: %d\n", ret);
		goto err_free_dev;
	}

	ethdma_mac_base = ioremap(0x1b110000, 0x300);
	if (!ethdma_mac_base) {
		dev_err(&pdev->dev, "failed to map ethdma_mac_base\n");
		ret = -ENOMEM;
		goto err_free_dev;
	}

	/* get clock ctrl */
	if (ei_local->chip_name != MT7621_FE) {
		for (i = 0; i < ARRAY_SIZE(ei_local->clks); i++) {
			ei_local->clks[i] = devm_clk_get(&pdev->dev,
							 mtk_clks_source_name[i]);
			if (IS_ERR(ei_local->clks[i])) {
				if (PTR_ERR(ei_local->clks[i]) == -EPROBE_DEFER)
					pr_info("!!!!!EPROBE_DEFER!!!!!\n");
				pr_info("!!!!ENODEV!!!!! clks = %s\n", mtk_clks_source_name[i]);
			}
		}
	}

	/* get gsw device node */
	ei_local->switch_np = of_parse_phandle(pdev->dev.of_node,
					       "mediatek,switch", 0);

	/* get MAC address */
	mac_addr = of_get_mac_address(pdev->dev.of_node);
	if (mac_addr)
		ether_addr_copy(netdev->dev_addr, mac_addr);

	/* Resolve required IRQs before storing them in unsigned fields. */
	ret = raeth_get_irq(pdev, 0, &ei_local->irq0);
	if (ret)
		goto err_free_dev;

	if (ei_local->chip_name != MT7621_FE &&
	    (ei_local->features & FE_IRQ_SEPARATE)) {
		ret = raeth_get_irq(pdev, 1, &ei_local->irq1);
		if (ret)
			goto err_free_dev;
		ret = raeth_get_irq(pdev, 2, &ei_local->irq2);
		if (ret)
			goto err_free_dev;
	}
	if (raeth_irq3_is_required(
		    !!(ei_local->features & FE_IRQ_SEPARATE),
		    !!(ei_local->features & FE_INT_NAPI),
		    !!(ei_local->features & FE_INT_NAPI_TX_RX),
		    !!(ei_local->features & FE_INT_NAPI_RX_ONLY),
		    !!(ei_local->features & (FE_RSS_4RING | FE_RSS_2RING)))) {
		ret = raeth_get_irq(pdev, 3, &ei_local->irq3);
		if (ret)
			goto err_free_dev;
	}

	/* MT7621 exposes the frame-engine and switch IRQs as resources 0 and 1. */
	if (ei_local->chip_name == MT7621_FE) {
		ret = raeth_get_irq(pdev, 1, &ei_local->esw_irq);
		if (ret)
			goto err_free_dev;
	} else if (ei_local->architecture & RAETH_ESW) {
		if (ei_local->architecture & MT7622_EPHY) {
			ret = raeth_get_irq(pdev, 3, &ei_local->esw_irq);
			if (ret)
				goto err_free_dev;
		} else if (ei_local->architecture & LEOPARD_EPHY) {
			ret = raeth_get_irq(pdev, 4, &ei_local->esw_irq);
			if (ret)
				goto err_free_dev;
		}
		pr_info("ei_local->esw_irq = %d\n", ei_local->esw_irq);
	}

	ret = ei_clock_enable(ei_local);
	if (ret) {
		dev_err(&pdev->dev, "failed to enable Ethernet clocks: %d\n", ret);
		goto err_free_dev;
	}
	clocks_enabled = 1;

	if (ei_local->chip_name == MT7622_FE || ei_local->chip_name == LEOPARD_FE) {
		ret = ei_ioc_setting(pdev, ei_local);
		if (ret) {
			dev_err(&pdev->dev, "failed to configure DMA coherence: %d\n", ret);
			goto err_free_dev;
		}
	}

	raeth_setup_dev_fptable(netdev);
	ei_mac_addr_setting(netdev);

	strncpy(netdev->name, DEV_NAME, sizeof(netdev->name) - 1);

	netif_set_real_num_tx_queues(netdev, gmac1_txq_num);
	netif_set_real_num_rx_queues(netdev, 1);

	netdev->addr_len = 6;
	netdev->base_addr = (unsigned long)RALINK_FRAME_ENGINE_BASE;

	/* net_device structure Init */
	pr_info
	    ("%s  %d rx/%d tx descriptors allocated, mtu = %d!\n",
	     RAETH_VERSION, num_rx_desc, num_tx_desc, netdev->mtu);

	if (ei_local->features & FE_ETHTOOL)
		ethtool_init(netdev);

	ret = debug_proc_init();
	if (ret) {
		dev_err(&pdev->dev, "error set debug proc\n");
		goto err_free_dev;
	}
	debug_proc_initialized = 1;

#if defined (CONFIG_RAETH_ESW_CONTROL)
	ret = esw_ioctl_init();
	if (ret) {
		dev_err(&pdev->dev,
			"failed to initialize switch control interface: %d\n",
			ret);
		goto err_free_dev;
	}
	esw_control_initialized = 1;
#endif

	/* Register net device for the driver */
	ret = register_netdev(netdev);
	if (ret) {
		dev_err(&pdev->dev, "error bringing up device\n");
		goto err_free_dev;
	}
	platform_set_drvdata(pdev, netdev);

	/*keep ethsys power domain on*/
	device_init_wakeup(&pdev->dev, true);

	if (ei_local->features & FE_GE2_SUPPORT) {
		if (!ei_local->pseudo_dev)
			raeth_init_pseudo(ei_local, netdev);

		if (!ei_local->pseudo_dev)
			pr_info("Open pseudo_dev failed.\n");
		else
			virtualif_open(ei_local->pseudo_dev);
	}
	return 0;

err_free_dev:
#if defined (CONFIG_RAETH_ESW_CONTROL)
	if (esw_control_initialized)
		esw_ioctl_uninit();
#endif
	if (debug_proc_initialized)
		debug_proc_exit();
	if (ei_local->switch_np) {
		of_node_put(ei_local->switch_np);
		ei_local->switch_np = NULL;
	}
	if (desc_initialized)
		fe_tx_rx_dec_release(ei_local);
	if (ei_local->qdma_pdev && ei_local->qdma_pdev != pdev) {
		platform_device_put(ei_local->qdma_pdev);
		ei_local->qdma_pdev = NULL;
	}
	if (dev_raether == netdev)
		dev_raether = NULL;
	if (clocks_enabled)
		ei_clock_disable(ei_local);
	if (ethdma_mac_base) {
		iounmap(ethdma_mac_base);
		ethdma_mac_base = NULL;
	}
	if (ethdma_sysctl_base) {
		iounmap(ethdma_sysctl_base);
		ethdma_sysctl_base = NULL;
	}
	free_netdev(netdev);
	return ret;
}

/*
 * Unregister GE2 before the primary interface. The kernel invokes ndo_uninit
 * from rollback_registered_many() with RTNL held, so dependent netdevs must
 * be removed here rather than recursively through unregister_netdev() in
 * ei_uninit(). Closing the primary first quiesces RX/NAPI and GE2 TX before
 * the pseudo netdev pointer is detached and its storage is released.
 */
static struct net_device *raeth_unregister_devices(struct net_device *netdev)
{
	struct END_DEVICE *ei_local = netdev_priv(netdev);
	struct net_device *pseudo_dev;

	rtnl_lock();
	dev_close(netdev);
	pseudo_dev = ei_local->pseudo_dev;
	ei_local->pseudo_dev = NULL;
	if (pseudo_dev)
		unregister_netdevice(pseudo_dev);
	unregister_netdevice(netdev);
	rtnl_unlock();

	return pseudo_dev;
}

static int raether_remove(struct platform_device *pdev)
{
	struct net_device *netdev = platform_get_drvdata(pdev);
	struct net_device *pseudo_dev;
	struct END_DEVICE *ei_local;

	if (!netdev)
		return 0;

	ei_local = netdev_priv(netdev);
	pseudo_dev = raeth_unregister_devices(netdev);
	if (pseudo_dev)
		free_netdev(pseudo_dev);

#if defined (CONFIG_RAETH_ESW_CONTROL)
	esw_ioctl_uninit();
#endif
	fe_tx_rx_dec_release(ei_local);
	if ((ei_local->features & FE_QDMA_FQOS) &&
	    ei_local->qdma_pdev && ei_local->qdma_pdev != pdev) {
		platform_device_put(ei_local->qdma_pdev);
		ei_local->qdma_pdev = NULL;
	}

	ei_clock_disable(ei_local);

	if (ethdma_mac_base) {
		iounmap(ethdma_mac_base);
		ethdma_mac_base = NULL;
	}
	if (ethdma_sysctl_base) {
		iounmap(ethdma_sysctl_base);
		ethdma_sysctl_base = NULL;
	}
	device_init_wakeup(&pdev->dev, false);
	platform_set_drvdata(pdev, NULL);
	if (dev_raether == netdev)
		dev_raether = NULL;
	free_netdev(netdev);

	return 0;
}

#if (0)
static const struct dev_pm_ops raeth_pm_ops = {
	SET_SYSTEM_SLEEP_PM_OPS(raeth_suspend, raeth_resume)
};
#endif
static const char raeth_string[] = "RAETH_DRV";

static const struct of_device_id raether_of_ids[] = {
	{.compatible = "mediatek,mt7623-eth"},
	{.compatible = "mediatek,mt7622-raeth"},
	{.compatible = "mediatek,mt7621-eth"},
	{.compatible = "mediatek,leopard-eth"},
	{},
};

static struct platform_driver raeth_driver = {
	.probe = rather_probe,
	.remove = raether_remove,
	.driver = {
		   .name = raeth_string,
		   .owner = THIS_MODULE,
		   .of_match_table = raether_of_ids,
		   /* .pm = &raeth_pm_ops, */
		   },
};

module_platform_driver(raeth_driver);
MODULE_LICENSE("GPL");
