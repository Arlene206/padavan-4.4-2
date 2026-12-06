#ifndef MTK_ETH_PATH_REGMAP_POLICY_H
#define MTK_ETH_PATH_REGMAP_POLICY_H

#ifdef __KERNEL__
#include <linux/errno.h>
#else
#include <errno.h>

static inline int
mtk_eth_path_regmap_write_checked(const struct mtk_eth_path_regmap_ops *ops,
				  void *context, unsigned int reg,
				  unsigned int value)
{
	if (!ops || !ops->write)
		return -EINVAL;
	return ops->write(context, reg, value);
}

#endif

struct mtk_eth_path_regmap_ops {
	int (*read)(void *context, unsigned int reg, unsigned int *value);
	int (*write)(void *context, unsigned int reg, unsigned int value);
	int (*update_bits)(void *context, unsigned int reg,
			   unsigned int mask, unsigned int value);
};


static inline int
mtk_eth_path_regmap_read_checked(const struct mtk_eth_path_regmap_ops *ops,
				 void *context, unsigned int reg,
				 unsigned int *value)
{
	if (!ops || !ops->read || !value)
		return -EINVAL;
	return ops->read(context, reg, value);
}

static inline int
mtk_eth_path_regmap_update_bits_checked(
				const struct mtk_eth_path_regmap_ops *ops,
				void *context, unsigned int reg,
				unsigned int mask, unsigned int value)
{
	if (!ops || !ops->update_bits)
		return -EINVAL;
	return ops->update_bits(context, reg, mask, value);
}

#endif
