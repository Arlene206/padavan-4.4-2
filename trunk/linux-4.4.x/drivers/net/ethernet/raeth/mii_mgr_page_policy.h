#ifndef MII_MGR_PAGE_POLICY_H
#define MII_MGR_PAGE_POLICY_H

#include "mii_mgr_phy_address_policy.h"

/* These callbacks call the lock-held Clause 22 primitives and return 1/0. */
typedef unsigned int (*mii_mgr_page_read_fn)(void *context,
					     unsigned int phy_addr,
					     unsigned int phy_register,
					     unsigned int *read_data);
typedef unsigned int (*mii_mgr_page_write_fn)(void *context,
					      unsigned int phy_addr,
					      unsigned int phy_register,
					      unsigned int write_data);

/*
 * Page selection and access must execute inside one MDIO-bus critical section.
 * The caller owns END_DEVICE::mdio_lock while invoking the operations below.
 */
static inline int
mii_mgr_page_arguments_status(unsigned int phy_addr, unsigned int page,
			      unsigned int phy_register, unsigned int local)
{
	if (mii_mgr_phy_address_status(phy_addr) != 0 || phy_addr == 31U ||
	    page > 7U ||
	    mii_mgr_phy_register_status(phy_register) != 0 ||
	    local > 1U)
		return -EINVAL;
	return 0;
}

/* Read one paged register without allowing another MDIO client to change the page. */
static inline int
mii_mgr_page_read_locked(unsigned int phy_addr, unsigned int page,
			 unsigned int phy_register, unsigned int local,
			 mii_mgr_page_read_fn read,
			 mii_mgr_page_write_fn write, void *context,
			 unsigned int *read_data)
{
	unsigned int page_select;
	unsigned int sample = 0U;
	int status;

	if (!read_data)
		return -EINVAL;
	*read_data = 0U;
	if (!read || !write)
		return -EINVAL;
	status = mii_mgr_page_arguments_status(phy_addr, page,
					       phy_register, local);
	if (status != 0)
		return status;

	page_select = (local << 15) | (page << 12);
	if (write(context, phy_addr, 31U, page_select) != 1U)
		return -EIO;
	if (read(context, phy_addr, phy_register, &sample) != 1U)
		return -EIO;
	*read_data = sample;
	return 0;
}

/* Write one paged register with the same shared-bus atomicity as a read. */
static inline int
mii_mgr_page_write_locked(unsigned int phy_addr, unsigned int page,
			  unsigned int phy_register, unsigned int local,
			  unsigned int write_data,
			  mii_mgr_page_write_fn write, void *context)
{
	unsigned int page_select;
	int status;

	if (!write)
		return -EINVAL;
	status = mii_mgr_page_arguments_status(phy_addr, page,
					       phy_register, local);
	if (status != 0)
		return status;
	status = mii_mgr_phy_write_data_status(write_data);
	if (status != 0)
		return status;

	page_select = (local << 15) | (page << 12);
	if (write(context, phy_addr, 31U, page_select) != 1U)
		return -EIO;
	if (write(context, phy_addr, phy_register, write_data) != 1U)
		return -EIO;
	return 0;
}

#endif /* MII_MGR_PAGE_POLICY_H */
