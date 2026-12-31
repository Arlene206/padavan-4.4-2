#ifndef RAETH_MII_MGR_PHY_ADDRESS_POLICY_H
#define RAETH_MII_MGR_PHY_ADDRESS_POLICY_H

#ifdef __KERNEL__
#include <linux/errno.h>
#else
#include <errno.h>
#endif

#define RAETH_MII_PHY_ADDRESS_MAX 31U
#define RAETH_MII_PHY_REGISTER_MAX 31U
#define RAETH_MII_PHY_WRITE_DATA_MAX 0xffffU
#define RAETH_MII_INDIRECT_REGISTER_MAX 0xffffU

/* Clause 22/45 MDIO PHY/port addresses are five-bit fields. */
static inline int
mii_mgr_phy_address_status(unsigned int phy_addr)
{
	return phy_addr <= RAETH_MII_PHY_ADDRESS_MAX ? 0 : -EINVAL;
}

/*
 * Resolve a required Device Tree PHY address without consuming an
 * uninitialized value when the property is absent or malformed.
 */
typedef int (*mii_mgr_phy_address_reader_fn)(void *context,
					     const char *property,
					     unsigned int *value);

static inline int
mii_mgr_phy_address_resolve_status(mii_mgr_phy_address_reader_fn reader,
				   void *context, const char *property,
				   unsigned int *resolved)
{
	unsigned int candidate = 0;
	int status;

	if (!reader || !property || !property[0] || !resolved)
		return -EINVAL;
	status = reader(context, property, &candidate);
	if (status != 0)
		return status;
	status = mii_mgr_phy_address_status(candidate);
	if (status != 0)
		return status;
	*resolved = candidate;
	return 0;
}

/*
 * These indirect MMD windows expose 32-bit byte-addressed registers. The
 * page/data selector uses bits [15:2], so accepting low-bit noise would
 * silently alias an unaligned request to a different register.
 */
static inline int
mii_mgr_indirect_register_status(unsigned int phy_register)
{
	return phy_register <= RAETH_MII_INDIRECT_REGISTER_MAX &&
	       (phy_register & 0x3U) == 0U ? 0 : -EINVAL;
}

static inline int
mii_mgr_phy_register_status(unsigned int phy_register)
{
	return phy_register <= RAETH_MII_PHY_REGISTER_MAX ? 0 : -EINVAL;
}

static inline int
mii_mgr_phy_write_data_status(unsigned int write_data)
{
	return write_data <= RAETH_MII_PHY_WRITE_DATA_MAX ? 0 : -EINVAL;
}

#endif /* RAETH_MII_MGR_PHY_ADDRESS_POLICY_H */
