#ifndef MTK_MDIO_CLAUSE45_POLICY_H
#define MTK_MDIO_CLAUSE45_POLICY_H

#ifdef __KERNEL__
#include <linux/errno.h>
#else
#include <errno.h>
#endif

struct mtk_mdio_clause45_ops {
	int (*read)(void *context, unsigned int port, unsigned int reg,
		    unsigned int *value);
	int (*write)(void *context, unsigned int port, unsigned int reg,
		     unsigned int value);
};

/*
 * A Clause 45 indirect access is one indivisible sequence on the Clause 22
 * management bus. Stop at the first failed phase and publish read data only
 * after the final data-register access succeeds.
 */
static inline int
mtk_mdio_clause45_indirect_read(unsigned int port, unsigned int devad,
				unsigned int reg,
				unsigned int control_reg,
				unsigned int data_reg,
				unsigned int data_mode,
				const struct mtk_mdio_clause45_ops *ops,
				void *context, unsigned int *value)
{
	unsigned int sample = 0;
	int status;

	if (!ops || !ops->read || !ops->write || !value)
		return -EINVAL;
	*value = 0;

	status = ops->write(context, port, control_reg, devad);
	if (status != 0)
		return status;
	status = ops->write(context, port, data_reg, reg);
	if (status != 0)
		return status;
	status = ops->write(context, port, control_reg, data_mode | devad);
	if (status != 0)
		return status;
	status = ops->read(context, port, data_reg, &sample);
	if (status != 0)
		return status;

	*value = sample;
	return 0;
}

static inline int
mtk_mdio_clause45_indirect_write(unsigned int port, unsigned int devad,
				 unsigned int reg, unsigned int value,
				 unsigned int control_reg,
				 unsigned int data_reg,
				 unsigned int data_mode,
				 const struct mtk_mdio_clause45_ops *ops,
				 void *context)
{
	int status;

	if (!ops || !ops->read || !ops->write)
		return -EINVAL;

	status = ops->write(context, port, control_reg, devad);
	if (status != 0)
		return status;
	status = ops->write(context, port, data_reg, reg);
	if (status != 0)
		return status;
	status = ops->write(context, port, control_reg, data_mode | devad);
	if (status != 0)
		return status;
	return ops->write(context, port, data_reg, value);
}

#endif
