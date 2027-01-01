#ifndef RAETH_RX_2B_OFFSET_POLICY_H
#define RAETH_RX_2B_OFFSET_POLICY_H

/*
 * The PDMA hardware shifts received data by exactly two bytes. Enable that
 * offset only when the software skb headroom requests the same alignment.
 */
static inline int
raeth_rx_2b_offset_enabled(unsigned int net_ip_align)
{
	return net_ip_align == 2U;
}

#endif
