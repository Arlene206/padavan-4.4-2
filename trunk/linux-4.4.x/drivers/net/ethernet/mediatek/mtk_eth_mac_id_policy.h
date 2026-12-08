#ifndef MTK_ETH_MAC_ID_POLICY_H
#define MTK_ETH_MAC_ID_POLICY_H

/*
 * Device-tree MAC IDs originate in an unsigned 32-bit cell. Keep validation
 * unsigned so values with the high bit set cannot become negative indices.
 */
static inline int
mtk_eth_mac_id_is_valid(unsigned int id, unsigned int mac_count)
{
	return id < mac_count;
}

#endif
