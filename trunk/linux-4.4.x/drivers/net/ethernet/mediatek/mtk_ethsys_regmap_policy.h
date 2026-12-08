#ifndef MTK_ETHSYS_REGMAP_POLICY_H
#define MTK_ETHSYS_REGMAP_POLICY_H

#ifdef __KERNEL__
#include <linux/errno.h>
#else
#include <errno.h>
#endif

struct mtk_ethsys_regmap_ops {
	int (*update_bits)(void *context, unsigned int reg,
			   unsigned int mask, unsigned int value);
};

/* Forward one atomic register-map field update and preserve its exact status. */
static inline int
mtk_ethsys_regmap_update_bits_checked(unsigned int reg,
				      unsigned int mask,
				      unsigned int value,
				      const struct mtk_ethsys_regmap_ops *ops,
				      void *context)
{
	if (!ops || !ops->update_bits)
		return -EINVAL;
	return ops->update_bits(context, reg, mask, value);
}

#endif
