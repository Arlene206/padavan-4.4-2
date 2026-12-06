#ifndef MTK_ETHSYS_REGMAP_POLICY_H
#define MTK_ETHSYS_REGMAP_POLICY_H

#ifdef __KERNEL__
#include <linux/errno.h>
#else
#include <errno.h>
#endif

struct mtk_ethsys_regmap_ops {
	int (*read)(void *context, unsigned int reg, unsigned int *value);
	int (*write)(void *context, unsigned int reg, unsigned int value);
};

/*
 * Update one register field from a checked snapshot. A failed read must not
 * trigger a write based on an undefined value; the write error is returned.
 */
static inline int
mtk_ethsys_regmap_update_bits_checked(unsigned int reg,
				      unsigned int mask,
				      unsigned int value,
				      const struct mtk_ethsys_regmap_ops *ops,
				      void *context)
{
	unsigned int previous = 0;
	int status;

	if (!ops || !ops->read || !ops->write)
		return -EINVAL;
	status = ops->read(context, reg, &previous);
	if (status != 0)
		return status;

	previous = (previous & ~mask) | (value & mask);
	return ops->write(context, reg, previous);
}

#endif
