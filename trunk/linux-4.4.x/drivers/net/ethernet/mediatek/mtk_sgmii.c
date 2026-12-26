/*
 *   Copyright (C) 2018 MediaTek Inc.
 *
 *   This program is free software; you can redistribute it and/or modify
 *   it under the terms of the GNU General Public License as published by
 *   the Free Software Foundation; version 2 of the License
 *
 *   This program is distributed in the hope that it will be useful,
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *   GNU General Public License for more details.
 *
 *   Copyright (C) 2018 Sean Wang <sean.wang@mediatek.com>
 */

#include <linux/mfd/syscon.h>
#include <linux/of.h>
#include <linux/regmap.h>

#include "mtk_eth_soc.h"
#include "mtk_eth_path_regmap_policy.h"

static int
mtk_sgmii_regmap_read(void *context, unsigned int reg, unsigned int *value)
{
	return regmap_read((struct regmap *)context, reg, value);
}

static int
mtk_sgmii_regmap_write(void *context, unsigned int reg, unsigned int value)
{
	return regmap_write((struct regmap *)context, reg, value);
}

static int
mtk_sgmii_regmap_update_bits(void *context, unsigned int reg,
			     unsigned int mask, unsigned int value)
{
	return regmap_update_bits((struct regmap *)context, reg, mask, value);
}

static const struct mtk_eth_path_regmap_ops mtk_sgmii_regmap_ops = {
	.read = mtk_sgmii_regmap_read,
	.write = mtk_sgmii_regmap_write,
	.update_bits = mtk_sgmii_regmap_update_bits,
};

int mtk_sgmii_init(struct mtk_sgmii *ss, struct device_node *r, u32 ana_rgc3)
{
	struct device_node *np;
	const char *str;
	int i, err;

	if (!ss || !r)
		return -EINVAL;

	ss->ana_rgc3 = ana_rgc3;

	for (i = 0; i < MTK_MAX_DEVS; i++) {
		np = of_parse_phandle(r, "mediatek,sgmiisys", i);
		if (!np)
			break;

		ss->regmap[i] = syscon_node_to_regmap(np);
		if (IS_ERR(ss->regmap[i])) {
			err = PTR_ERR(ss->regmap[i]);
			of_node_put(np);
			return err;
		}

		err = of_property_read_string(np, "mediatek,physpeed", &str);
		if (!err) {
			if (!strcmp(str, "2500"))
				ss->flags[i] |= MTK_SGMII_PHYSPEED_2500;
			else if (!strcmp(str, "1000"))
				ss->flags[i] |= MTK_SGMII_PHYSPEED_1000;
			else if (!strcmp(str, "auto"))
				ss->flags[i] |= MTK_SGMII_PHYSPEED_AN;
			else
				err = -EINVAL;
		}

		of_node_put(np);
		if (err)
			return err;
	}

	return 0;
}


int mtk_sgmii_setup_mode_an(struct mtk_sgmii *ss, int id)
{
	unsigned int val;
	int ret;

	if (!ss || id < 0 || id >= MTK_MAX_DEVS || !ss->regmap[id])
		return -EINVAL;

	/* Setup the link timer and QPHY power up inside SGMIISYS. */
	ret = mtk_eth_path_regmap_write_checked(
		&mtk_sgmii_regmap_ops, ss->regmap[id],
		SGMSYS_PCS_LINK_TIMER, SGMII_LINK_TIMER_DEFAULT);
	if (ret)
		return ret;

	ret = mtk_eth_path_regmap_read_checked(
		&mtk_sgmii_regmap_ops, ss->regmap[id],
		SGMSYS_SGMII_MODE, &val);
	if (ret)
		return ret;
	val |= SGMII_REMOTE_FAULT_DIS;
	ret = mtk_eth_path_regmap_write_checked(
		&mtk_sgmii_regmap_ops, ss->regmap[id], SGMSYS_SGMII_MODE, val);
	if (ret)
		return ret;

	ret = mtk_eth_path_regmap_read_checked(
		&mtk_sgmii_regmap_ops, ss->regmap[id],
		SGMSYS_PCS_CONTROL_1, &val);
	if (ret)
		return ret;
	val |= SGMII_AN_RESTART;
	ret = mtk_eth_path_regmap_write_checked(
		&mtk_sgmii_regmap_ops, ss->regmap[id],
		SGMSYS_PCS_CONTROL_1, val);
	if (ret)
		return ret;

	ret = mtk_eth_path_regmap_read_checked(
		&mtk_sgmii_regmap_ops, ss->regmap[id],
		SGMSYS_QPHY_PWR_STATE_CTRL, &val);
	if (ret)
		return ret;
	val &= ~SGMII_PHYA_PWD;
	return mtk_eth_path_regmap_write_checked(
		&mtk_sgmii_regmap_ops, ss->regmap[id],
		SGMSYS_QPHY_PWR_STATE_CTRL, val);
}


int mtk_sgmii_setup_mode_force(struct mtk_sgmii *ss, int id)
{
	unsigned int val;
	int mode, ret;

	if (!ss || id < 0 || id >= MTK_MAX_DEVS || !ss->regmap[id])
		return -EINVAL;

	ret = mtk_eth_path_regmap_read_checked(
		&mtk_sgmii_regmap_ops, ss->regmap[id], ss->ana_rgc3, &val);
	if (ret)
		return ret;
	val &= ~GENMASK(3, 2);
	mode = ss->flags[id] & MTK_SGMII_PHYSPEED_MASK;
	val |= (mode == MTK_SGMII_PHYSPEED_1000) ? 0 : BIT(2);
	ret = mtk_eth_path_regmap_write_checked(
		&mtk_sgmii_regmap_ops, ss->regmap[id], ss->ana_rgc3, val);
	if (ret)
		return ret;

	/* Disable SGMII AN. */
	ret = mtk_eth_path_regmap_read_checked(
		&mtk_sgmii_regmap_ops, ss->regmap[id],
		SGMSYS_PCS_CONTROL_1, &val);
	if (ret)
		return ret;
	val &= ~BIT(12);
	ret = mtk_eth_path_regmap_write_checked(
		&mtk_sgmii_regmap_ops, ss->regmap[id],
		SGMSYS_PCS_CONTROL_1, val);
	if (ret)
		return ret;

	/* SGMII force mode setting. */
	ret = mtk_eth_path_regmap_write_checked(
		&mtk_sgmii_regmap_ops, ss->regmap[id],
		SGMSYS_SGMII_MODE, 0x31120019);
	if (ret)
		return ret;

	/* Release PHYA power down state. */
	ret = mtk_eth_path_regmap_read_checked(
		&mtk_sgmii_regmap_ops, ss->regmap[id],
		SGMSYS_QPHY_PWR_STATE_CTRL, &val);
	if (ret)
		return ret;
	val &= ~SGMII_PHYA_PWD;
	return mtk_eth_path_regmap_write_checked(
		&mtk_sgmii_regmap_ops, ss->regmap[id],
		SGMSYS_QPHY_PWR_STATE_CTRL, val);
}

