/*
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of
 * the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston,
 * MA 02111-1307 USA
 *
 */

#include <linux/init.h>
#include <linux/version.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/mutex.h>
#include <linux/fs.h>
#include <linux/delay.h>
#include <linux/slab.h>
#include <linux/string.h>

#include "../raether.h"
#include "../ra_switch.h"

#include "ioctl.h"
//#include "ioctl_igmp.h"
#include "ioctl_mt762x.h"
#include "link_mode_policy.h"
#include "storm_rate_policy.h"
#include "igmp_transaction_policy.h"
#include "mib_snapshot_policy.h"

////////////////////////////////////////////////////////////////////////////////////

static DEFINE_MUTEX(esw_access_mutex);
static DECLARE_BITMAP(g_vlan_pool, 4096);


static u32 g_wan_bridge_mode                     = SWAPI_WAN_BRIDGE_DISABLE;
static u32 g_wan_bwan_isolation                  = SWAPI_WAN_BWAN_ISOLATION_NONE;

static u32 g_led_phy_mode                        = SWAPI_LED_LINK_ACT;
static int g_led_mode_applied                    = 0;

static u32 g_jumbo_frames_enabled                = ESW_DEFAULT_JUMBO_FRAMES;

#if defined (CONFIG_RAETH_ESW_IGMP_SNOOP_HW)
static u32 g_igmp_snooping_enabled               = ESW_DEFAULT_IGMP_SNOOPING;
static u32 g_igmp_static_ports                   = 0;
static int g_igmp_config_dirty                   = 0;
#endif

static u32 g_storm_rate_limit                    = ESW_DEFAULT_STORM_RATE;

static u32 g_port_link_mode[ESW_EPHY_ID_MAX+1]         = {0, 0, 0, 0, 0};
static u32 g_port_link_mode_applied[ESW_EPHY_ID_MAX+1] = {0, 0, 0, 0, 0};
static u32 g_port_phy_power[ESW_EPHY_ID_MAX+1]         = {0, 0, 0, 0, 0};

static int
mtk_esw_link_mode_mdio_read(void *context, unsigned int phy_addr,
			    unsigned int reg, unsigned int *value)
{
	(void)context;
	return mii_mgr_read(phy_addr, reg, value) ? 0 : -EIO;
}

static int
mtk_esw_link_mode_mdio_write(void *context, unsigned int phy_addr,
			     unsigned int reg, unsigned int value)
{
	(void)context;
	return mii_mgr_write(phy_addr, reg, value) ? 0 : -EIO;
}

static void
mtk_esw_link_mode_delay(void *context, unsigned int milliseconds)
{
	(void)context;
	msleep(milliseconds);
}

static void
mtk_esw_link_mode_delay_us(void *context, unsigned int microseconds)
{
	(void)context;
	udelay(microseconds);
}

static const struct mtk_esw_link_mode_io mtk_esw_link_mode_io = {
	mtk_esw_link_mode_mdio_read,
	mtk_esw_link_mode_mdio_write,
	mtk_esw_link_mode_delay,
	mtk_esw_link_mode_delay_us
};


static u32 g_vlan_rule[SWAPI_VLAN_RULE_NUM]      = {0x0, 0x0, 0x0, 0x0, 0x0, 0x0};
static u32 g_vlan_rule_user[SWAPI_VLAN_RULE_NUM] = {0x0, 0x0, 0x0, 0x0, 0x0, 0x0};

////////////////////////////////////////////////////////////////////////////////////

static atomic_t g_switch_inited                  = ATOMIC_INIT(0);
static atomic_t g_switch_allow_irq               = ATOMIC_INIT(0);
static atomic_t g_port_link_change_sequence      = ATOMIC_INIT(0);
static atomic_t g_port_link_change_acknowledged  = ATOMIC_INIT(0);

static bwan_member_t g_bwan_member[SWAPI_WAN_BRIDGE_NUM][ESW_EPHY_ID_MAX+1];

/*
 * Map each supported WAN-bridge mode to its physical LAN members and VLAN
 * rule. The disable and disable-WAN modes intentionally keep an empty row.
 */
static void
esw_fill_bridge_members(void)
{
#if defined (CONFIG_MT7530_GSW)
	set_bit(1, g_vlan_pool);
	set_bit(2, g_vlan_pool); /* VID 2 is preloaded by U-Boot. */
#endif
	memset(g_bwan_member, 0, sizeof(g_bwan_member));

	g_bwan_member[SWAPI_WAN_BRIDGE_LAN1][LAN_PORT_1].bwan = 1;
	g_bwan_member[SWAPI_WAN_BRIDGE_LAN1][LAN_PORT_1].rule = SWAPI_VLAN_RULE_WAN_LAN1;

	g_bwan_member[SWAPI_WAN_BRIDGE_LAN2][LAN_PORT_2].bwan = 1;
	g_bwan_member[SWAPI_WAN_BRIDGE_LAN2][LAN_PORT_2].rule = SWAPI_VLAN_RULE_WAN_LAN2;

	g_bwan_member[SWAPI_WAN_BRIDGE_LAN3][LAN_PORT_3].bwan = 1;
	g_bwan_member[SWAPI_WAN_BRIDGE_LAN3][LAN_PORT_3].rule = SWAPI_VLAN_RULE_WAN_LAN3;

	g_bwan_member[SWAPI_WAN_BRIDGE_LAN4][LAN_PORT_4].bwan = 1;
	g_bwan_member[SWAPI_WAN_BRIDGE_LAN4][LAN_PORT_4].rule = SWAPI_VLAN_RULE_WAN_LAN4;

	g_bwan_member[SWAPI_WAN_BRIDGE_LAN3_LAN4][LAN_PORT_3].bwan = 1;
	g_bwan_member[SWAPI_WAN_BRIDGE_LAN3_LAN4][LAN_PORT_3].rule = SWAPI_VLAN_RULE_WAN_LAN3;
	g_bwan_member[SWAPI_WAN_BRIDGE_LAN3_LAN4][LAN_PORT_4].bwan = 1;
	g_bwan_member[SWAPI_WAN_BRIDGE_LAN3_LAN4][LAN_PORT_4].rule = SWAPI_VLAN_RULE_WAN_LAN4;

	g_bwan_member[SWAPI_WAN_BRIDGE_LAN1_LAN2][LAN_PORT_1].bwan = 1;
	g_bwan_member[SWAPI_WAN_BRIDGE_LAN1_LAN2][LAN_PORT_1].rule = SWAPI_VLAN_RULE_WAN_LAN1;
	g_bwan_member[SWAPI_WAN_BRIDGE_LAN1_LAN2][LAN_PORT_2].bwan = 1;
	g_bwan_member[SWAPI_WAN_BRIDGE_LAN1_LAN2][LAN_PORT_2].rule = SWAPI_VLAN_RULE_WAN_LAN2;

	g_bwan_member[SWAPI_WAN_BRIDGE_LAN1_LAN2_LAN3][LAN_PORT_1].bwan = 1;
	g_bwan_member[SWAPI_WAN_BRIDGE_LAN1_LAN2_LAN3][LAN_PORT_1].rule = SWAPI_VLAN_RULE_WAN_LAN1;
	g_bwan_member[SWAPI_WAN_BRIDGE_LAN1_LAN2_LAN3][LAN_PORT_2].bwan = 1;
	g_bwan_member[SWAPI_WAN_BRIDGE_LAN1_LAN2_LAN3][LAN_PORT_2].rule = SWAPI_VLAN_RULE_WAN_LAN2;
	g_bwan_member[SWAPI_WAN_BRIDGE_LAN1_LAN2_LAN3][LAN_PORT_3].bwan = 1;
	g_bwan_member[SWAPI_WAN_BRIDGE_LAN1_LAN2_LAN3][LAN_PORT_3].rule = SWAPI_VLAN_RULE_WAN_LAN3;
}

static u32 g_vlan_pvid_wan_untagged              = 2;

////////////////////////////////////////////////////////////////////////////////////
u32 esw_reg_get(u32 addr)
{
	u32 data = 0;
	if (mii_mgr_read(0x1f, addr, &data))
		return data;
	printk("%s: FAILED at read from 0x%08X!\n", __FUNCTION__, addr);
	return 0;

}

void esw_reg_set(u32 addr, u32 data)
{
	if (!mii_mgr_write(0x1f, addr, data))
		printk("%s: FAILED at write to 0x%08X!\n", __FUNCTION__, addr);
}

static int esw_reg_read_checked(u32 addr, u32 *value)
{
	return mtk_esw_register_read(0x1f, addr, value,
				     &mtk_esw_link_mode_io, NULL);
}

static int esw_mib_register_read(void *context, unsigned int reg,
				    unsigned int *value)
{
	(void)context;
	return esw_reg_read_checked(reg, value);
}

static int esw_reg_write_checked(u32 addr, u32 data)
{
	return mtk_esw_register_write(0x1f, addr, data,
				      &mtk_esw_link_mode_io, NULL);
}

static
int mt7530_gsw_mac_table_clear(int static_only)
{
	int status;

	status = mtk_esw_mac_table_clear(static_only, &mtk_esw_link_mode_io, NULL);
	if (status != 0)
		printk("%s: MAC table clear failed (status=%d)\n",
		       __FUNCTION__, status);
	return status;
}

static
int esw_get_port_mib_rgoc(u32 port_id, ULARGE_INTEGER *mib_value)
{
	u32 low_part, high_part;
	int status;

	if (!mib_value)
		return -EINVAL;
	status = esw_reg_read_checked(0x40A8 + 0x100*port_id, &low_part);
	if (status != 0)
		return status;
	status = esw_reg_read_checked(0x40AC + 0x100*port_id, &high_part);
	if (status != 0)
		return status;
	mib_value->u.LowPart = low_part;
	mib_value->u.HighPart = high_part;
	return 0;
}

static
int esw_get_port_mib_tgoc(u32 port_id, ULARGE_INTEGER *mib_value)
{
	u32 low_part, high_part;
	int status;

	if (!mib_value)
		return -EINVAL;
	status = esw_reg_read_checked(0x4048 + 0x100*port_id, &low_part);
	if (status != 0)
		return status;
	status = esw_reg_read_checked(0x404C + 0x100*port_id, &high_part);
	if (status != 0)
		return status;
	mib_value->u.LowPart = low_part;
	mib_value->u.HighPart = high_part;
	return 0;
}

u32 get_ports_mask_lan(u32 include_cpu, int is_phy_id)
{
	u32 i, wan_bridge_mode, portmask_lan;

	wan_bridge_mode = g_wan_bridge_mode;

	portmask_lan = MASK_LAN_PORTS_ALL;
	if (include_cpu)
		portmask_lan |= MASK_LAN_PORT_CPU;

	for (i = 0; i <= ESW_EPHY_ID_MAX; i++) {
		if (g_bwan_member[wan_bridge_mode][i].bwan)
			portmask_lan &= ~(1u << i);
	}

	if (wan_bridge_mode == SWAPI_WAN_BRIDGE_DISABLE_WAN) {
		if (is_phy_id)
			portmask_lan |= (1u << WAN_PORT_X);
		else
			portmask_lan |= MASK_WAN_PORT_X;
	}

	return portmask_lan;
}

static u32 get_ports_mask_wan(u32 include_cpu, int is_phy_id)
{
	u32 i, wan_bridge_mode, portmask_wan;

	wan_bridge_mode = g_wan_bridge_mode;
	if (wan_bridge_mode == SWAPI_WAN_BRIDGE_DISABLE_WAN)
		return 0;

	if (is_phy_id)
		portmask_wan = (1u << WAN_PORT_X);
	else
		portmask_wan = MASK_WAN_PORT_X;

	if (include_cpu)
		portmask_wan |= MASK_WAN_PORT_CPU;

	for (i = 0; i <= ESW_EPHY_ID_MAX; i++) {
		if (g_bwan_member[wan_bridge_mode][i].bwan)
			portmask_wan |= (1u << i);
	}

	return portmask_wan;
}

static u32 get_ports_mask_from_uapi(u32 port_mask_uapi, int is_phy_id)
{
	u32 gsw_ports_mask = 0;

	if (port_mask_uapi & SWAPI_PORTMASK_WAN) {
		if (is_phy_id)
			gsw_ports_mask |= (1u << WAN_PORT_X);
		else
			gsw_ports_mask |= MASK_WAN_PORT_X;
	}
	if (port_mask_uapi & SWAPI_PORTMASK_LAN1)
		gsw_ports_mask |= MASK_LAN_PORT_1;
	if (port_mask_uapi & SWAPI_PORTMASK_LAN2)
		gsw_ports_mask |= MASK_LAN_PORT_2;
	if (port_mask_uapi & SWAPI_PORTMASK_LAN3)
		gsw_ports_mask |= MASK_LAN_PORT_3;
	if (port_mask_uapi & SWAPI_PORTMASK_LAN4)
		gsw_ports_mask |= MASK_LAN_PORT_4;
	if (port_mask_uapi & SWAPI_PORTMASK_LAN5)
		gsw_ports_mask |= MASK_LAN_PORT_5;
	if (port_mask_uapi & SWAPI_PORTMASK_CPU_LAN)
		gsw_ports_mask |= MASK_LAN_PORT_CPU;
	if (port_mask_uapi & SWAPI_PORTMASK_CPU_WAN)
		gsw_ports_mask |= MASK_WAN_PORT_CPU;

	return gsw_ports_mask;
}

static u32 get_port_from_uapi(u32 port_id_uapi)
{
	switch (port_id_uapi)
	{
	case SWAPI_PORT_WAN:
		return WAN_PORT_X;
	case SWAPI_PORT_LAN1:
		return LAN_PORT_1;
	case SWAPI_PORT_LAN2:
		return LAN_PORT_2;
	case SWAPI_PORT_LAN3:
		return LAN_PORT_3;
	case SWAPI_PORT_LAN4:
		return LAN_PORT_4;
#if defined (LAN_PORT_5)
	case SWAPI_PORT_LAN5:
		return LAN_PORT_5;
#endif
	case SWAPI_PORT_CPU_LAN:
		return LAN_PORT_CPU;
	case SWAPI_PORT_CPU_WAN:
		return WAN_PORT_CPU;
	}

	return ESW_PORT_ID_MAX+1;
}

static const char* get_port_desc(u32 port_id)
{
	const char *port_desc;

	switch (port_id)
	{
	case WAN_PORT_X:
		port_desc = "WAN";
		break;
	case LAN_PORT_1:
		port_desc = "LAN1";
		break;
	case LAN_PORT_2:
		port_desc = "LAN2";
		break;
	case LAN_PORT_3:
		port_desc = "LAN3";
		break;
	case LAN_PORT_4:
		port_desc = "LAN4";
		break;
#if defined (LAN_PORT_5)
	case LAN_PORT_5:
		port_desc = "LAN5";
		break;
#endif
	case LAN_PORT_CPU:
	default:
		port_desc = "CPU";
		break;
	}

	return port_desc;
}

static void esw_show_bridge_partitions(u32 wan_bridge_mode)
{
	const char *wanl, *wanr;
	char lans[8];

	wanl = "W|";
	wanr = "";

	switch (wan_bridge_mode)
	{
	case SWAPI_WAN_BRIDGE_LAN1:
		strcpy(lans, "WLLL");
		break;
	case SWAPI_WAN_BRIDGE_LAN2:
		strcpy(lans, "LWLL");
		break;
	case SWAPI_WAN_BRIDGE_LAN3:
		strcpy(lans, "LLWL");
		break;
	case SWAPI_WAN_BRIDGE_LAN4:
		strcpy(lans, "LLLW");
		break;
	case SWAPI_WAN_BRIDGE_LAN3_LAN4:
		strcpy(lans, "LLWW");
		break;
	case SWAPI_WAN_BRIDGE_LAN1_LAN2:
		strcpy(lans, "WWLL");
		break;
	case SWAPI_WAN_BRIDGE_LAN1_LAN2_LAN3:
		strcpy(lans, "WWWL");
		break;
	case SWAPI_WAN_BRIDGE_DISABLE_WAN:
		strcpy(lans, "LLLL");
		wanl = "L";
		wanr = "";
		break;
	default:
		strcpy(lans, "LLLL");
		break;
	}

#if defined (LAN_PORT_5)
	strcat(lans, "L");
#endif

	printk("%s - %s: %s%s%s\n", MTK_ESW_DEVNAME, "hw bridge", wanl, lans, wanr);
}

static int esw_port_matrix_set(u32 port_id, u32 fwd_mask, u32 pvlan_ingress_mode)
{
	if (port_id > ESW_PORT_ID_MAX)
		return -EINVAL;
	return mtk_esw_register_update_bits(0x1f,
		REG_ESW_PORT_PCR_P0 + 0x100*port_id,
		(0xFFu << 16) | 0x03u,
		((fwd_mask & 0xFFu) << 16) | (pvlan_ingress_mode & 0x03u),
		&mtk_esw_link_mode_io, NULL);
}

static int esw_port_ingress_mode_set(u32 port_id, u32 pvlan_ingress_mode)
{
	if (port_id > ESW_PORT_ID_MAX)
		return -EINVAL;
	return mtk_esw_register_update_bits(0x1f,
		REG_ESW_PORT_PCR_P0 + 0x100*port_id,
		0x03u, pvlan_ingress_mode & 0x03u,
		&mtk_esw_link_mode_io, NULL);
}

static int esw_port_attrib_set(u32 port_id, u32 port_attribute)
{
	if (port_id > ESW_PORT_ID_MAX)
		return -EINVAL;
	return mtk_esw_register_update_bits(0x1f,
		REG_ESW_PORT_PVC_P0 + 0x100*port_id,
		~0x0000FF3Fu, 0x81000000u | ((port_attribute & 0x03u) << 6),
		&mtk_esw_link_mode_io, NULL);
}

static int esw_port_accept_set(u32 port_id, u32 accept_frames)
{
	if (port_id > ESW_PORT_ID_MAX)
		return -EINVAL;
	return mtk_esw_register_update_bits(0x1f,
		REG_ESW_PORT_PVC_P0 + 0x100*port_id,
		0x03u, accept_frames & 0x03u,
		&mtk_esw_link_mode_io, NULL);
}

static int esw_vlan_pvid_set(u32 port_id, u32 pvid, u32 prio)
{
	u32 reg_ppbv = (1u << 16) | ((prio & 0x7) << 13) | (pvid & 0xfff);

	if (port_id > ESW_PORT_ID_MAX)
		return -EINVAL;
	return esw_reg_write_checked(REG_ESW_PORT_PPBV1_P0 + 0x100*port_id,
				     reg_ppbv);
}

#if !defined (CONFIG_RAETH_ESW_IGMP_SNOOP_OFF)
int esw_igmp_flood_to_cpu(int flood_to_cpu)
{
	u32 set_mask = 0;

	/* Note: TO_CPU applied to P5 port too and IGMP/MLD P5->WAN will be dropped */
#if !defined (CONFIG_P4_RGMII_TO_MT7530_GMAC_P5) && !defined (CONFIG_GE2_INTERNAL_GMAC_P5)
	if (flood_to_cpu)
		set_mask = (0x6u << 28) | (0x6u << 12);
#endif
	return mtk_esw_register_update_bits(0x1f, REG_ESW_IMC,
		(0x7u << 28) | (0x7u << 12), set_mask,
		&mtk_esw_link_mode_io, NULL);
}
#endif

#if defined (CONFIG_RAETH_ESW_IGMP_SNOOP_HW)
static int esw_igmp_ports_config(u32 wan_bridge_mode)
{
	u32 i, mask_no_learn;
	int status, first_error = 0;

	mask_no_learn = 0;
	if (wan_bridge_mode != SWAPI_WAN_BRIDGE_DISABLE_WAN) {
		mask_no_learn = get_ports_mask_wan(0, 0);
		for (i = 0; i <= ESW_EPHY_ID_MAX; i++) {
			if (!((mask_no_learn >> i) & 0x1))
				continue;
			status = esw_reg_write_checked(
				REG_ESW_PORT_PIC_P0 + 0x100*i, 0x8000);
			first_error = mtk_esw_first_error(first_error, status);
		}
	}

	/* make CPU ports always static */
	mask_no_learn |= MASK_WAN_PORT_CPU;
	mask_no_learn |= MASK_LAN_PORT_CPU;
	if (g_igmp_snooping_enabled)
		mask_no_learn |= g_igmp_static_ports;
	else
		mask_no_learn |= get_ports_mask_lan(0, 0);

	/* Preserve unrelated ISC fields and fail closed on an MDIO read error. */
	status = mtk_esw_register_update_bits(0x1f, REG_ESW_ISC, 0xFF1C00FFu,
		mask_no_learn | (g_igmp_static_ports ?
			((1u << 19) | (1u << 18)) : 0u),
		&mtk_esw_link_mode_io, NULL);
	return mtk_esw_first_error(first_error, status);
}

static int esw_igmp_mld_snooping(u32 enable_igmp, u32 enable_mld)
{
	u32 i, mask_lan, dst_igmp, src_join, reg_pic, reg_pic_lan;
	u32 mask_static = g_igmp_static_ports;
	int status, first_error = 0;

	dst_igmp = 0;
	src_join = 0;
	reg_pic = (2u << 14);			// Robustness = 2

	if (enable_mld) {
		dst_igmp |= (1u << 9);		// IPM_33
		src_join |= (1u << 13);		// MLD_HW_LEAVE
		src_join |= (1u << 7);		// MLD2_JOIN_EN
		src_join |= (1u << 5);		// MLD_JOIN_EN
	}
	if (enable_igmp) {
		dst_igmp |= (1u << 8);		// IPM_01
		src_join |= (1u << 12);		// IGMP_HW_LEAVE
		src_join |= (1u << 6);		// IGMP3_JOIN_EN
		src_join |= (1u << 4);		// IGMP_JOIN_EN
	}

	mask_lan = get_ports_mask_lan(0, 0);
	for (i = 0; i <= ESW_EPHY_ID_MAX; i++) {
		if (!((mask_lan >> i) & 0x1))
			continue;
		reg_pic_lan = reg_pic;
		if ((mask_static >> i) & 0x1)
			reg_pic_lan |= dst_igmp;
		else
			reg_pic_lan |= src_join;
		status = esw_reg_write_checked(
			REG_ESW_PORT_PIC_P0 + 0x100*i, reg_pic_lan);
		first_error = mtk_esw_first_error(first_error, status);
	}

	/* make CPU port always static */
	status = esw_reg_write_checked(
		REG_ESW_PORT_PIC_P0 + 0x100*LAN_PORT_CPU, reg_pic | dst_igmp);
	return mtk_esw_first_error(first_error, status);
}

/*
 * Apply the full IGMP/MLD register set for the currently selected software
 * state. Callers use this both for the requested state and for rollback.
 */
static int esw_igmp_apply_configuration(void *context)
{
	int status;

	(void)context;
	status = esw_igmp_ports_config(g_wan_bridge_mode);
#if !defined (CONFIG_RAETH_ESW_IGMP_SNOOP_OFF)
	if (status == 0)
		status = esw_igmp_flood_to_cpu(
			g_igmp_snooping_enabled && !g_igmp_static_ports);
#endif
	if (status == 0)
		status = esw_igmp_mld_snooping(
			g_igmp_snooping_enabled, g_igmp_snooping_enabled);
	return status;
}
#endif


static int esw_mac_table_clear(void)
{
	int status;
#if defined (CONFIG_P4_MAC_TO_MT7530_GPHY_P0) || defined (CONFIG_P4_RGMII_TO_MT7530_GMAC_P5) || \
    defined (CONFIG_P4_MAC_TO_MT7530_GPHY_P4)
	int secondary_status;
#endif
	status = mt7530_gsw_mac_table_clear(0);
#if defined (CONFIG_P4_MAC_TO_MT7530_GPHY_P0) || defined (CONFIG_P4_RGMII_TO_MT7530_GMAC_P5) || \
    defined (CONFIG_P4_MAC_TO_MT7530_GPHY_P4)
	secondary_status = mt7620_esw_mac_table_clear(0);
	status = mtk_esw_first_error(status, secondary_status);
#endif
	return status;
}

static int esw_write_vtcr(u32 vtcr_cmd, u32 vtcr_val)
{
	int status;

	status = mtk_esw_vlan_table_write(REG_ESW_VLAN_VTCR,
					  vtcr_cmd, vtcr_val,
					  &mtk_esw_link_mode_io, NULL);
	if (status != 0)
		pr_err("%s: VLAN table command failed (cmd=%u vid=%u status=%d)\\n",
		       MTK_ESW_DEVNAME, vtcr_cmd, vtcr_val, status);
	return status;
}

static int esw_vlan_set(u32 cvid, u32 svid, u32 mask_member, u32 mask_untag,
			u32 mask_swap, u32 fid)
{
	u32 i, reg_val, reg_val2;
	int status;

	cvid &= 0xfff;
	svid &= 0xfff;
	mask_member &= 0x7f;
	mask_untag &= 0x7f;
	mask_swap &= 0x7f;
	fid &= 0x7;

	reg_val2 = 0;
	reg_val = 1;
#if !ESW_USE_IVL_MODE
	if (fid > 0)
		reg_val |= (fid << 1);
	else
#endif
		reg_val |= (1u << 30);
	reg_val |= (svid << 4);
	reg_val |= (mask_member << 16);
	if (svid)
		reg_val |= (1u << 27);
	reg_val |= (1u << 28);

	for (i = 0; i < 7; i++) {
		if (!(mask_member & (1u << i)))
			continue;
		if (!(mask_untag & (1u << i))) {
			if (mask_swap & (1u << i))
				reg_val2 |= (0x1u << (i*2));
			else
				reg_val2 |= (0x2u << (i*2));
		}
	}

	status = mtk_esw_vlan_entry_apply(
		REG_ESW_VLAN_VAWD1, REG_ESW_VLAN_VAWD2,
		REG_ESW_VLAN_VTCR, cvid, reg_val, reg_val2,
		&mtk_esw_link_mode_io, NULL);
	if (status != 0)
		return status;

	set_bit(cvid, g_vlan_pool);
	return 0;
}

static int esw_vlan_reset_table(void)
{
	u32 i;
	int status, first_error = 0;

	/* Keep failed entries in the pool so the next reset can retry them. */
	for (i = 2; i < 4096; i++) {
		if (!test_bit(i, g_vlan_pool))
			continue;
		status = esw_write_vtcr(2, i);
		if (status != 0) {
			if (!first_error)
				first_error = status;
			continue;
		}
		clear_bit(i, g_vlan_pool);
	}

	return first_error;
}

#define VLAN_ENTRY_ID_MAX	(15)

static u32 find_vlan_slot(vlan_entry_t *vlan_entry, u32 start_idx, u32 cvid)
{
	u32 i;

	for (i = start_idx; i <= VLAN_ENTRY_ID_MAX; i++) {
		if (!vlan_entry[i].valid || vlan_entry[i].cvid == cvid)
			return i;
	}
	return VLAN_ENTRY_ID_MAX + 1;
}

/* Pick the first available VID without unbounded recursion. */
static u32 find_free_min_pvid(u32 *pvid_list, u32 vid)
{
	u32 candidate, i;
	int used;

	for (candidate = vid; candidate <= 4094; candidate++) {
		used = 0;
		for (i = 0; i < SWAPI_VLAN_RULE_NUM; i++) {
			if (pvid_list[i] == candidate) {
				used = 1;
				break;
			}
		}
		if (!used)
			return candidate;
	}

	return 4095;
}

static int is_vlan_rule_included(u32 wan_bridge_mode, u32 rule_id)
{
	u32 i;

	if (rule_id == SWAPI_VLAN_RULE_WAN_INET ||
	    rule_id == SWAPI_VLAN_RULE_WAN_IPTV)
		return 1;

	for (i = 0; i <= ESW_EPHY_ID_MAX; i++) {
		if (g_bwan_member[wan_bridge_mode][i].bwan &&
		    g_bwan_member[wan_bridge_mode][i].rule == (u8)rule_id)
			return 1;
	}

	return 0;
}

static int is_wan_vid_valid(u32 vid)
{
	return (vid == 2 || vid >= MIN_EXT_VLAN_VID) ? 1 : 0;
}

static int esw_vlan_apply_rules(u32 wan_bridge_mode, u32 wan_bwan_isolation)
{
	vlan_entry_t vlan_entry[VLAN_ENTRY_ID_MAX+1];
	pvlan_member_t pvlan_member[ESW_EPHY_ID_MAX+1];
	u32 pvid[SWAPI_VLAN_RULE_NUM] = {0};
	u32 prio[SWAPI_VLAN_RULE_NUM] = {0};
	u32 tagg[SWAPI_VLAN_RULE_NUM] = {0};
	u32 i, cvid, next_fid, untg_vid, vlan_idx, vlan_filter_on;
	int status;

#if defined (CONFIG_P4_RGMII_TO_MT7530_GMAC_P5) || defined (CONFIG_GE2_INTERNAL_GMAC_P5)
	pvlan_member_t pvlan_member_cpu_wan;
#endif

	untg_vid = 2;	// default PVID for untagged WAN traffic
	next_fid = 3;
	vlan_filter_on = 0;

	memset(vlan_entry, 0, sizeof(vlan_entry));
	memset(pvlan_member, 0, sizeof(pvlan_member));

	for (i = 0; i < SWAPI_VLAN_RULE_NUM; i++) {
		if (!is_vlan_rule_included(wan_bridge_mode, i))
			continue;
		pvid[i] =  (g_vlan_rule_user[i] & 0xFFF);
		prio[i] = ((g_vlan_rule_user[i] >> 16) & 0x7);
		tagg[i] = ((g_vlan_rule_user[i] >> 24) & 0x1);
		if (is_wan_vid_valid(pvid[i]))
			vlan_filter_on = 1;
	}

	/* find minimal unused VID, when VID=2 is used */
	if (vlan_filter_on) {
		untg_vid = find_free_min_pvid(pvid, 2);
		if (untg_vid > 4094)
			return -ENOSPC;
	}

	if (!is_wan_vid_valid(pvid[SWAPI_VLAN_RULE_WAN_INET])) {
		pvid[SWAPI_VLAN_RULE_WAN_INET] = untg_vid; // VID 2
		prio[SWAPI_VLAN_RULE_WAN_INET] = 0;
		tagg[SWAPI_VLAN_RULE_WAN_INET] = 0;
	} else {
		tagg[SWAPI_VLAN_RULE_WAN_INET] = 1;
	}

	if (!is_wan_vid_valid(pvid[SWAPI_VLAN_RULE_WAN_IPTV])) {
		pvid[SWAPI_VLAN_RULE_WAN_IPTV] = untg_vid; // VID 2
		prio[SWAPI_VLAN_RULE_WAN_IPTV] = 0;
		tagg[SWAPI_VLAN_RULE_WAN_IPTV] = 0;
	} else {
		tagg[SWAPI_VLAN_RULE_WAN_IPTV] = 1;
	}

	/* fill WAN port (use PVID 2 for handle untagged traffic -> VID2) */
	pvlan_member[WAN_PORT_X].pvid = untg_vid;

#if defined (CONFIG_P4_RGMII_TO_MT7530_GMAC_P5) || defined (CONFIG_GE2_INTERNAL_GMAC_P5)
	/* fill CPU WAN port (use PVID 2 for handle untagged traffic -> VID2) */
	pvlan_member_cpu_wan.pvid = untg_vid;
	pvlan_member_cpu_wan.prio = 0;
	pvlan_member_cpu_wan.tagg = 0;
#endif

	/* VID #1 */
	vlan_entry[0].valid = 1;
	vlan_entry[0].fid = 1;
	vlan_entry[0].cvid = 1;
	vlan_entry[0].port_member |= MASK_LAN_PORT_CPU;
#if defined (MT7530_P6_UNTAGGED)
	vlan_entry[0].port_untag  |= MASK_LAN_PORT_CPU;
#endif

	/* VID #2 */
	vlan_entry[1].valid = 1;
	vlan_entry[1].fid = 2;
	vlan_entry[1].cvid = untg_vid;
	vlan_entry[1].port_member |= (MASK_WAN_PORT_X | MASK_WAN_PORT_CPU);
	vlan_entry[1].port_untag  |=  MASK_WAN_PORT_X;

#if defined (CONFIG_P4_MAC_TO_MT7530_GPHY_P0) || defined (CONFIG_P4_RGMII_TO_MT7530_GMAC_P5) || \
    defined (CONFIG_P4_MAC_TO_MT7530_GPHY_P4)
	/* clear vlan members on MT7620 ESW (slot idx 2..3) */
	status = mt7620_esw_vlan_clear_idx(2);
	if (status != 0)
		return status;
	status = mt7620_esw_vlan_clear_idx(3);
	if (status != 0)
		return status;

	/* update VID=2 members (P7|P6|P4) */
	status = mt7620_esw_vlan_set_idx(1, untg_vid, 0xd0);
	if (status != 0)
		return status;

	/* set P4 PVID */
	mt7620_esw_pvid_set(4, untg_vid, 0);
#endif

	/* check IPTV tagged */
	if (tagg[SWAPI_VLAN_RULE_WAN_IPTV]) {
		cvid = pvid[SWAPI_VLAN_RULE_WAN_IPTV];
		vlan_idx = find_vlan_slot(vlan_entry, 2, cvid);
		if (vlan_idx <= VLAN_ENTRY_ID_MAX) {
			if (!vlan_entry[vlan_idx].valid) {
				vlan_entry[vlan_idx].valid = 1;
				vlan_entry[vlan_idx].fid = next_fid++;
				vlan_entry[vlan_idx].cvid = cvid;
				
#if defined (CONFIG_P4_MAC_TO_MT7530_GPHY_P0) || defined (CONFIG_P4_RGMII_TO_MT7530_GMAC_P5) || \
    defined (CONFIG_P4_MAC_TO_MT7530_GPHY_P4)
				/* need add vlan members on MT7620 ESW P4 (ESW members P7|P6|P4) */
				status = mt7620_esw_vlan_set_idx(2, cvid, 0xd0);
				if (status != 0)
					return status;
#endif
			}
			vlan_entry[vlan_idx].port_member |= (MASK_WAN_PORT_X | MASK_WAN_PORT_CPU);
			pvlan_member[WAN_PORT_X].tagg = 1;
		}
	}

	/* check INET tagged */
	if (tagg[SWAPI_VLAN_RULE_WAN_INET]) {
		cvid = pvid[SWAPI_VLAN_RULE_WAN_INET];
		vlan_idx = find_vlan_slot(vlan_entry, 2, cvid);
		if (vlan_idx <= VLAN_ENTRY_ID_MAX) {
			if (!vlan_entry[vlan_idx].valid) {
				vlan_entry[vlan_idx].valid = 1;
				vlan_entry[vlan_idx].fid = next_fid++;
				vlan_entry[vlan_idx].cvid = cvid;
				
#if defined (CONFIG_P4_MAC_TO_MT7530_GPHY_P0) || defined (CONFIG_P4_RGMII_TO_MT7530_GMAC_P5) || \
    defined (CONFIG_P4_MAC_TO_MT7530_GPHY_P4)
				/* need add vlan members on MT7620 ESW P4 (ESW members P7|P6|P4) */
				status = mt7620_esw_vlan_set_idx(3, cvid, 0xd0);
				if (status != 0)
					return status;
#endif
			}
			vlan_entry[vlan_idx].port_member |= (MASK_WAN_PORT_X | MASK_WAN_PORT_CPU);
			pvlan_member[WAN_PORT_X].tagg = 1;
		}
	}

#if defined (CONFIG_P4_RGMII_TO_MT7530_GMAC_P5) || defined (CONFIG_GE2_INTERNAL_GMAC_P5)
	/* if INET and IPTV tagged with common VID, untag WAN_CPU + use PVID */
	if (tagg[SWAPI_VLAN_RULE_WAN_INET] && pvid[SWAPI_VLAN_RULE_WAN_INET] == pvid[SWAPI_VLAN_RULE_WAN_IPTV]) {
		/* update VID #2 members (do not forward untagged packets to WAN_CPU) */
		vlan_entry[1].port_member &= ~(MASK_WAN_PORT_CPU);
		cvid = pvid[SWAPI_VLAN_RULE_WAN_INET];
		vlan_idx = find_vlan_slot(vlan_entry, 2, cvid);
		if (vlan_idx <= VLAN_ENTRY_ID_MAX && vlan_entry[vlan_idx].valid)
			vlan_entry[vlan_idx].port_untag |= MASK_WAN_PORT_CPU;
		pvlan_member_cpu_wan.pvid = cvid;
		pvlan_member_cpu_wan.prio = prio[SWAPI_VLAN_RULE_WAN_IPTV];
	} else if (!tagg[SWAPI_VLAN_RULE_WAN_INET] && !tagg[SWAPI_VLAN_RULE_WAN_IPTV]) {
		/* update VID #2 untag members */
		vlan_entry[1].port_untag |= MASK_WAN_PORT_CPU;
	} else {
		/* mark CPU WAN as tagged */
		pvlan_member_cpu_wan.tagg = 1;
	}
#endif

	/* fill physical LAN ports */
	for (i = 0; i <= ESW_EPHY_ID_MAX; i++) {
		int rule_id;
		
		if (i == WAN_PORT_X)
			continue;
		
		if ((1u << i) & ESW_MASK_EXCLUDE)
			continue;
		
		if (!g_bwan_member[wan_bridge_mode][i].bwan) {
			pvlan_member[i].pvid = 1;
			
			/* VID #1 */
			vlan_entry[0].port_member |= (1u << i);
			vlan_entry[0].port_untag  |= (1u << i);
			
			continue;
		}
		
		rule_id = g_bwan_member[wan_bridge_mode][i].rule;
		if (!is_wan_vid_valid(pvid[rule_id])) {
			pvlan_member[i].pvid = untg_vid;
			
			/* VID #2 */
			vlan_entry[1].port_member |= (1u << i);
			vlan_entry[1].port_untag  |= (1u << i);
		} else {
			cvid = pvid[rule_id];
			vlan_idx = find_vlan_slot(vlan_entry, 2, cvid);
			if (vlan_idx <= VLAN_ENTRY_ID_MAX) {
				if (!vlan_entry[vlan_idx].valid) {
					vlan_entry[vlan_idx].valid = 1;
					vlan_entry[vlan_idx].fid = next_fid++;
					vlan_entry[vlan_idx].cvid = cvid;
				}
				vlan_entry[vlan_idx].port_member |= ((1u << i) | MASK_WAN_PORT_X);
#if !defined (RAETH_GE2_MAC_TO_GPHY)
				if (wan_bwan_isolation != SWAPI_WAN_BWAN_ISOLATION_FROM_CPU)
#endif
				{
					vlan_entry[vlan_idx].port_member |= MASK_WAN_PORT_CPU;
#if defined (CONFIG_P4_RGMII_TO_MT7530_GMAC_P5) || defined (CONFIG_GE2_INTERNAL_GMAC_P5)
					/* mark CPU WAN as tagged */
					pvlan_member_cpu_wan.tagg = 1;
#endif
				}
				if (!tagg[rule_id])
					vlan_entry[vlan_idx].port_untag |= (1u << i);
				
				pvlan_member[i].pvid = cvid;
				pvlan_member[i].prio = prio[rule_id];
				pvlan_member[i].tagg = tagg[rule_id];
				
				pvlan_member[WAN_PORT_X].tagg = 1;
			} else {
				pvlan_member[i].pvid = untg_vid;
				
				/* VID #2 */
				vlan_entry[1].port_member |= (1u << i);
				vlan_entry[1].port_untag  |= (1u << i);
			}
		}
	}

#if defined (RAETH_GE2_MAC_TO_GPHY)
	for (i = 0; i <= VLAN_ENTRY_ID_MAX; i++) {
		if (!vlan_entry[i].valid)
			continue;
		if (!vlan_entry[i].port_member)
			continue;
		if (wan_bridge_mode != SWAPI_WAN_BRIDGE_DISABLE) {
			vlan_entry[i].port_member |= MASK_LAN_PORT_CPU;
			vlan_entry[i].port_untag &= ~MASK_LAN_PORT_CPU;
		}
	}
#endif

#if defined (ESW_PORT_PPE)
	/* add PPE port to members with CPU port */
	for (i = 0; i <= VLAN_ENTRY_ID_MAX; i++) {
		if (!vlan_entry[i].valid)
			continue;
		if (vlan_entry[i].port_member & (1u << ESW_PORT_CPU))
			vlan_entry[i].port_member |= (1u << ESW_PORT_PPE);
		if (vlan_entry[i].port_swap & (1u << ESW_PORT_CPU))
			vlan_entry[i].port_swap |= (1u << ESW_PORT_PPE);
	}
#endif

	/* Do not modify port state until the old VLAN table is fully reset. */
	status = esw_vlan_reset_table();
	if (status != 0)
		return status;

	/* fill VLAN table */
	for (i = 0; i <= VLAN_ENTRY_ID_MAX; i++) {
		if (!vlan_entry[i].valid)
			continue;
		if (!vlan_entry[i].port_member)
			continue;
		status = esw_vlan_set(vlan_entry[i].cvid, vlan_entry[i].svid,
				      vlan_entry[i].port_member,
				      vlan_entry[i].port_untag, 0,
				      vlan_entry[i].fid);
		if (status != 0)
			return status;
	}


	/* configure physical LAN/WAN ports */
	for (i = 0; i <= ESW_EPHY_ID_MAX; i++) {
		if ((1u << i) & ESW_MASK_EXCLUDE)
			continue;
		status = esw_vlan_pvid_set(i, pvlan_member[i].pvid, pvlan_member[i].prio);
		if (status != 0)
			return status;
		if (!pvlan_member[i].tagg) {
			status = esw_port_attrib_set(i, PORT_ATTRIBUTE_TRANSPARENT);
			if (status != 0)
				return status;
			status = esw_port_accept_set(i, PORT_ACCEPT_FRAMES_UNTAGGED);
		} else {
			status = esw_port_attrib_set(i, PORT_ATTRIBUTE_USER);
			if (status != 0)
				return status;
			status = esw_port_accept_set(i, PORT_ACCEPT_FRAMES_ALL);
		}
		if (status != 0)
			return status;
	}

	/* configure CPU LAN port */
	status = esw_vlan_pvid_set(LAN_PORT_CPU, 1, 0);
	if (status != 0)
		return status;
	status = esw_port_accept_set(LAN_PORT_CPU, PORT_ACCEPT_FRAMES_ALL);
	if (status != 0)
		return status;
#if defined (RAETH_GE2_MAC_TO_GPHY)
	status = esw_port_attrib_set(LAN_PORT_CPU, (wan_bridge_mode != SWAPI_WAN_BRIDGE_DISABLE) ? PORT_ATTRIBUTE_USER : PORT_ATTRIBUTE_TRANSPARENT);
#elif defined (MT7530_P6_UNTAGGED)
	status = esw_port_attrib_set(LAN_PORT_CPU, PORT_ATTRIBUTE_TRANSPARENT);
#else
	status = esw_port_attrib_set(LAN_PORT_CPU, PORT_ATTRIBUTE_USER);
#endif
	if (status != 0)
		return status;
	status = esw_port_ingress_mode_set(LAN_PORT_CPU, PVLAN_INGRESS_MODE_SECURITY);
	if (status != 0)
		return status;

	/* configure CPU WAN port */
#if defined (CONFIG_P4_RGMII_TO_MT7530_GMAC_P5) || defined (CONFIG_GE2_INTERNAL_GMAC_P5)
	/* [MT7620 P4 -> MT7530 P5] or [MT7621 GE2 -> MT7530 P5] */
	status = esw_vlan_pvid_set(WAN_PORT_CPU, pvlan_member_cpu_wan.pvid, pvlan_member_cpu_wan.prio);
	if (status != 0)
		return status;
	status = esw_port_accept_set(WAN_PORT_CPU, PORT_ACCEPT_FRAMES_ALL);
	if (status != 0)
		return status;
	status = esw_port_attrib_set(WAN_PORT_CPU, (pvlan_member_cpu_wan.pvid != untg_vid || pvlan_member_cpu_wan.tagg) ? PORT_ATTRIBUTE_USER : PORT_ATTRIBUTE_TRANSPARENT);
	if (status != 0)
		return status;
	status = esw_port_ingress_mode_set(WAN_PORT_CPU, PVLAN_INGRESS_MODE_SECURITY);
	if (status != 0)
		return status;
#endif

	status = mtk_esw_applied_value_commit(
		status, untg_vid, &g_vlan_pvid_wan_untagged);
	if (status != 0)
		return status;

	return 0;
}
static int esw_vlan_init_vid1(void)
{
	u32 i, port_member, port_untag;
	int status;

	port_member = 0xFF;
	port_member &= ~(ESW_MASK_EXCLUDE);
	port_untag = port_member;
#if defined (ESW_PORT_PPE)
	port_untag &= ~(1u << ESW_PORT_PPE);
#endif

	/* Do not modify port state until the old VLAN table is fully reset. */
	status = esw_vlan_reset_table();
	if (status != 0)
		return status;

#if defined (CONFIG_RALINK_MT7620) && !defined (MT7530_P5_ENABLED)
	port_untag &= ~(MASK_LAN_PORT_CPU);
#endif
	status = esw_vlan_set(1, 0, port_member, port_untag, 0, 1);
	if (status != 0)
		return status;

	/* configure physical LAN ports */
	for (i = 0; i <= ESW_EPHY_ID_MAX; i++) {
		if ((1u << i) & ESW_MASK_EXCLUDE)
			continue;
		status = esw_vlan_pvid_set(i, 1, 0);
		if (status != 0)
			return status;
		status = esw_port_attrib_set(i, PORT_ATTRIBUTE_TRANSPARENT);
		if (status != 0)
			return status;
		status = esw_port_accept_set(i, PORT_ACCEPT_FRAMES_UNTAGGED);
		if (status != 0)
			return status;
	}
	/* configure CPU port */
	status = esw_vlan_pvid_set(LAN_PORT_CPU, 1, 0);
	if (status != 0)
		return status;
	status = esw_port_accept_set(LAN_PORT_CPU, PORT_ACCEPT_FRAMES_ALL);
	if (status != 0)
		return status;
#if defined (CONFIG_RALINK_MT7620) && !defined (MT7530_P5_ENABLED)
	status = esw_port_attrib_set(LAN_PORT_CPU, PORT_ATTRIBUTE_USER);
#else
	status = esw_port_attrib_set(LAN_PORT_CPU, PORT_ATTRIBUTE_TRANSPARENT);
#endif
	if (status != 0)
		return status;
	status = esw_port_ingress_mode_set(LAN_PORT_CPU, PVLAN_INGRESS_MODE_SECURITY);
	if (status != 0)
		return status;
	return 0;
}

static int esw_mask_bridge_isolate(u32 wan_bridge_mode, u32 wan_bwan_isolation)
{
	u32 i;
	u32 fwd_mask_bwan_lan;
	u32 fwd_mask_lan, fwd_mask_wan, fwd_mask;
	int status, first_error = 0;

	fwd_mask_lan = get_ports_mask_lan(1, 0);

	/* LAN forward mask */
	for (i = 0; i <= ESW_PORT_ID_MAX; i++) {
		if ((fwd_mask_lan >> i) & 0x1) {
			fwd_mask = fwd_mask_lan;
			/* set all port ingress to security mode (VLAN + fwd_mask) */
			status = esw_port_matrix_set(i, fwd_mask, PVLAN_INGRESS_MODE_SECURITY);
			first_error = mtk_esw_first_error(first_error, status);
		}
	}

	/* clear forward mask for P5 */
#if (MASK_WAN_PORT_CPU == 0)
	status = esw_port_matrix_set(5, 0, PVLAN_INGRESS_MODE_SECURITY);
	first_error = mtk_esw_first_error(first_error, status);
#endif

	/* clear forward mask for P4/P0 */
#if (MASK_WAN_PORT_X == 0 && WAN_PORT_X < 5)
	status = esw_port_matrix_set(WAN_PORT_X, 0, PVLAN_INGRESS_MODE_SECURITY);
	first_error = mtk_esw_first_error(first_error, status);
#endif

	if (wan_bridge_mode == SWAPI_WAN_BRIDGE_DISABLE_WAN)
		return first_error;

	fwd_mask_wan = get_ports_mask_wan(1, 0);
	fwd_mask_bwan_lan = fwd_mask_wan & ~(MASK_WAN_PORT_X|MASK_WAN_PORT_CPU);

#if defined (RAETH_GE2_MAC_TO_GPHY)
	if (wan_bridge_mode != SWAPI_WAN_BRIDGE_DISABLE)
		fwd_mask_wan |= MASK_LAN_PORT_CPU;
#endif

	/* WAN forward mask */
	for (i = 0; i <= ESW_PORT_ID_MAX; i++) {
		if ((fwd_mask_wan >> i) & 0x1) {
			fwd_mask = fwd_mask_wan;
#if defined (RAETH_GE2_MAC_TO_GPHY)
			/* force add all LAN ports to forward from CPU */
			if (i == LAN_PORT_CPU)
				fwd_mask |= MASK_LAN_PORTS_ALL;
#else
#if !defined (MT7530_P6_UNTAGGED)
			/* force add all LAN ports to forward from CPU */
			if (i == WAN_PORT_CPU)
				fwd_mask |= MASK_LAN_PORTS_ALL;
#endif
			if (wan_bwan_isolation == SWAPI_WAN_BWAN_ISOLATION_FROM_CPU) {
				if (i == WAN_PORT_CPU)
					fwd_mask &= ~fwd_mask_bwan_lan;
				else if ((1u << i) & MASK_LAN_PORTS_ALL)
					fwd_mask &= ~MASK_WAN_PORT_CPU;
			} else
#endif
			if (wan_bwan_isolation == SWAPI_WAN_BWAN_ISOLATION_BETWEEN) {
				if (i <= ESW_EPHY_ID_MAX) {
					fwd_mask &= ~(MASK_WAN_PORT_X|MASK_LAN_PORTS_ALL);
					fwd_mask |= (1u << i);
				}
			}
			
			/* set all port ingress to security mode (VLAN + fwd_mask) */
			status = esw_port_matrix_set(i, fwd_mask, PVLAN_INGRESS_MODE_SECURITY);
			first_error = mtk_esw_first_error(first_error, status);
		}
	}
	return first_error;
}

static int esw_vlan_bridge_isolate(u32 wan_bridge_mode, u32 wan_bwan_isolation, int bridge_changed, int br_iso_changed, int vlan_rule_changed)
{
	int status;
	if (wan_bridge_mode == SWAPI_WAN_BRIDGE_DISABLE_WAN) {
		if (!bridge_changed)
			return 0;

		status = esw_vlan_init_vid1();
		if (status != 0)
			return status;
	} else {
		if (!bridge_changed && !br_iso_changed && !vlan_rule_changed)
			return 0;

		status = esw_vlan_apply_rules(wan_bridge_mode, wan_bwan_isolation);
		if (status != 0)
			return status;
	}

	if (bridge_changed) {
#if defined (CONFIG_RAETH_ESW_IGMP_SNOOP_HW)
		/*
		 * Reapply the complete IGMP/MLD state. These register writes may
		 * partially succeed; remember incomplete state so later controls
		 * cannot incorrectly treat the cached selector as applied.
		 */
		status = esw_igmp_apply_configuration(NULL);
		if (status != 0) {
			g_igmp_config_dirty = 1;
			return status;
		}
		g_igmp_config_dirty = 0;
#endif
		esw_show_bridge_partitions(wan_bridge_mode);
	}

	status = esw_mac_table_clear();
	if (wan_bridge_mode == SWAPI_WAN_BRIDGE_DISABLE_WAN)
		return status;

	return mtk_esw_vlan_rules_commit(status, SWAPI_VLAN_RULE_NUM,
					 g_vlan_rule_user, g_vlan_rule);
}

static int esw_mac_to_phy_enable(void)
{
	u32 i, mac_mask, reg_pmcr;
	int status, first_error = 0;

	/* full AN */
	reg_pmcr = 0x00056330;
	mac_mask = MASK_WAN_PORT_X | MASK_LAN_PORTS_ALL;
	for (i = 0; i <= ESW_EPHY_ID_MAX; i++) {
		if (!((mac_mask >> i) & 0x1))
			continue;
		status = esw_reg_write_checked(REG_ESW_MAC_PMCR_P0 + 0x100*i,
					       reg_pmcr);
		first_error = mtk_esw_first_error(first_error, status);
	}
	return first_error;
}

static int esw_port_phy_power(u32 phy_port_id, u32 power_on, int is_force,
			      int *power_changed)
{
	u32 phy_mdio_addr = phy_port_id;
	u32 i_port_speed;
	int status;

	if (!power_changed)
		return -EINVAL;
	*power_changed = 0;
	if (phy_port_id > ESW_EPHY_ID_MAX ||
	    !mtk_esw_boolean_selector_is_valid(power_on) ||
	    !mtk_esw_boolean_selector_is_valid((unsigned int)is_force))
		return -EINVAL;

	/* external GigaPHY */
#if defined (CONFIG_P4_MAC_TO_PHY_MODE)
	if (phy_port_id == 4)
		phy_mdio_addr = CONFIG_MAC_TO_GIGAPHY_MODE_ADDR2;
#endif
#if defined (CONFIG_P5_MAC_TO_PHY_MODE)
	if (phy_port_id == 5)
		phy_mdio_addr = CONFIG_MAC_TO_GIGAPHY_MODE_ADDR;
#elif defined (CONFIG_GE2_RGMII_AN)
	if (phy_port_id == 5)
		phy_mdio_addr = CONFIG_MAC_TO_GIGAPHY_MODE_ADDR2;
#endif

	i_port_speed = g_port_link_mode_applied[phy_port_id] ?
		(g_port_link_mode[phy_port_id] & 0x0F) :
		SWAPI_LINK_SPEED_MODE_AUTO;
	if (i_port_speed == SWAPI_LINK_SPEED_MODE_FORCE_POWER_OFF)
		power_on = 0;

	status = mtk_esw_phy_power_set(phy_mdio_addr, !!power_on, !!is_force,
				       (i_port_speed < SWAPI_LINK_SPEED_MODE_FORCE_100_FD),
				       &mtk_esw_link_mode_io, NULL, power_changed);
	if (status != 0) {
		printk("%s: PHY %u power change failed (status=%d)\n",
		       __FUNCTION__, phy_port_id, status);
		return status;
	}

	g_port_phy_power[phy_port_id] = power_on ? 1 : 0;
	return 0;
}

static int esw_storm_control(int set_bcast, int set_mcast, int set_ucast,
			     u32 rate_mbps)
{
	u32 reg_bsr = 0;
	u32 rate_unit_1000;
	u32 rate_unit_100;
	u32 rate_unit_10;

	if (rate_mbps > 0) {
		if (rate_mbps > (0xff * 4))
			rate_mbps = (0xff * 4);

		rate_unit_1000 = rate_mbps;
		rate_unit_100 = (rate_mbps < 90) ? rate_mbps : 90;
		rate_unit_10 = (rate_mbps < 9) ? rate_mbps : 9;

		reg_bsr |= BIT(31);
		if (set_bcast)
			reg_bsr |= BIT(30);
		if (set_mcast)
			reg_bsr |= BIT(29);
		if (set_ucast)
			reg_bsr |= BIT(28);

		if (rate_mbps > 0xff) {
			rate_unit_1000 >>= 2;
			rate_unit_100 >>= 2;
			rate_unit_10 >>= 2;
			reg_bsr |= (3u << 24);
		} else {
			reg_bsr |= (2u << 24);
		}

		reg_bsr |= (rate_unit_1000 << 16);
		reg_bsr |= (rate_unit_100 << 8);
		reg_bsr |= rate_unit_10;
	}

	return mtk_esw_register_write_ports(
		MTK_ESW_MAC_TABLE_PHY, REG_ESW_PORT_BSR_P0, 0x100U,
		ESW_EPHY_ID_MAX + 1U, ~ESW_MASK_EXCLUDE, reg_bsr,
		&mtk_esw_link_mode_io, NULL);
}

static int esw_jumbo_control(u32 jumbo_frames_enabled)
{
	return mtk_esw_jumbo_frames_apply(REG_ESW_MAC_GMACCR,
					  jumbo_frames_enabled ? 1 : 0,
					  &mtk_esw_link_mode_io, NULL);
}

static int esw_led_mode(u32 led_mode)
{
	return mtk_esw_register_update_bits(
		MTK_ESW_MAC_TABLE_PHY, 0x7d00U, 0x77777U,
		(led_mode == SWAPI_LED_OFF) ? 0U : 0x77777U,
		&mtk_esw_link_mode_io, NULL);
}

static int esw_status_link_port(u32 port_id, u32 *link)
{
	u32 reg_pmsr;
	int status;

	if (!link)
		return -EINVAL;
	*link = 0;
#if defined (RAETH_GE2_MAC_TO_GPHY)
	if (port_id == WAN_PORT_X)
		reg_pmsr = sysRegRead(REG_ETH_GE2_MAC_STATUS);	// read state from GE2
	else
#elif defined (CONFIG_P4_MAC_TO_MT7530_GPHY_P0) || defined (CONFIG_P4_MAC_TO_MT7530_GPHY_P4)
	if (port_id == WAN_PORT_X)
		reg_pmsr = sysRegRead(RALINK_ETH_SW_BASE+REG_ESW_MAC_PMSR_P0 + 0x100*4);	// read state from P4
	else
#endif
	{
		status = esw_reg_read_checked(
			REG_ESW_MAC_PMSR_P0 + 0x100*port_id, &reg_pmsr);
		if (status != 0)
			return status;
	}

	*link = reg_pmsr & 0x1;
	return 0;
}

static int esw_status_speed_port_uapi(u32 port_id_uapi, u32 *result)
{
	u32 port_link, port_duplex, port_speed;
	u32 port_eee, port_fc_rx, port_fc_tx;
	u32 reg_pmsr;
	u32 port_id = get_port_from_uapi(port_id_uapi);
	int status;

	if (!result)
		return -EINVAL;
	*result = 0;
	if (!mtk_esw_port_id_is_valid(port_id, ESW_PORT_ID_MAX))
		return -EINVAL;
	if (port_id > ESW_EPHY_ID_MAX)
		return 0;

#if defined (RAETH_GE2_MAC_TO_GPHY)
	if (port_id == WAN_PORT_X) {
		reg_pmsr = sysRegRead(REG_ETH_GE2_MAC_STATUS);	// read state from GE2
#if defined (CONFIG_GE2_RGMII_AN)
		reg_pmsr |= ext_gphy_fill_pmsr(CONFIG_MAC_TO_GIGAPHY_MODE_ADDR2);
#endif
	} else
#elif defined (CONFIG_P4_MAC_TO_MT7530_GPHY_P0) || defined (CONFIG_P4_MAC_TO_MT7530_GPHY_P4)
	if (port_id == WAN_PORT_X)
		reg_pmsr = sysRegRead(RALINK_ETH_SW_BASE+REG_ESW_MAC_PMSR_P0 + 0x100*4);	// read state from P4
	else
#endif
	{
		status = esw_reg_read_checked(
			REG_ESW_MAC_PMSR_P0 + 0x100*port_id, &reg_pmsr);
		if (status != 0)
			return status;
	}

	port_link = reg_pmsr & 0x1;
	if (!port_link)
		return 0;

	port_duplex = (reg_pmsr >> 1) & 0x1;
	port_speed  = (reg_pmsr >> 2) & 0x3;
	port_fc_tx  = (reg_pmsr >> 4) & 0x1;
	port_fc_rx  = (reg_pmsr >> 5) & 0x1;
	port_eee    = (reg_pmsr >> 6) & 0x3;

	*result = ((port_link << 16) | (port_eee << 11) | (port_fc_rx << 10) |
		   (port_fc_tx << 9) | (port_duplex << 8) | port_speed);
	return 0;
}

static int esw_status_link_port_uapi(u32 port_id_uapi, u32 *link)
{
	u32 port_id = get_port_from_uapi(port_id_uapi);

	if (!link)
		return -EINVAL;
	*link = 0;
	if (!mtk_esw_port_id_is_valid(port_id, ESW_PORT_ID_MAX))
		return -EINVAL;
	if (port_id > ESW_EPHY_ID_MAX)
		return 0;
	return esw_status_link_port(port_id, link);
}

static int esw_status_link_ports(int is_wan_ports, u32 *link)
{
	int status;
	u32 i, port_link = 0;
	u32 portmask;

	if (!link)
		return -EINVAL;
	*link = 0;
	if (is_wan_ports)
		portmask = get_ports_mask_wan(0, 1);
	else
		portmask = get_ports_mask_lan(0, 1);

	for (i = 0; i <= ESW_EPHY_ID_MAX; i++) {
		if (!((portmask >> i) & 0x1))
			continue;
		status = esw_status_link_port(i, &port_link);
		if (status != 0)
			return status;
		if (port_link) {
			*link = port_link;
			break;
		}
	}
	return 0;
}

static u32 esw_status_link_changed(int *snapshot_generation)
{
	int generation;

	if (!snapshot_generation)
		return 0;

	generation = atomic_read(&g_port_link_change_sequence);
	*snapshot_generation = generation;

	return mtk_esw_link_change_pending(
		(unsigned int)generation,
		(unsigned int)atomic_read(&g_port_link_change_acknowledged));
}

static void esw_status_link_changed_ack(int snapshot_generation)
{
	atomic_set(&g_port_link_change_acknowledged, snapshot_generation);
}

#if defined (RAETH_GE2_MAC_TO_GPHY)
extern int VirtualIF_get_bytes(port_bytes_t *pb);
#endif

static int esw_status_mib_port_uapi(u32 port_id_uapi, esw_mib_counters_t *mibc)
{
	struct mtk_esw_mib_snapshot mib_snapshot;
	esw_mib_counters_t snapshot;
	port_bytes_t bytes;
	u32 port_id = get_port_from_uapi(port_id_uapi);
	int status;

	if (!mibc)
		return -EINVAL;
	if (port_id > ESW_PORT_ID_MAX)
		return -EINVAL;
	memset(&snapshot, 0, sizeof(snapshot));

#if defined (RAETH_GE2_MAC_TO_GPHY)
	if (port_id == WAN_PORT_X || port_id == WAN_PORT_CPU) {
		status = VirtualIF_get_bytes(&bytes);
		if (status != 0)
			return mtk_esw_link_mode_io_error(status);
		snapshot.TxGoodOctets = bytes.TX;
		snapshot.RxGoodOctets = bytes.RX;
		*mibc = snapshot;
		return 0;
	}
#endif

	status = mtk_esw_mib_snapshot_read(port_id * 0x100U,
					    esw_mib_register_read, NULL,
					    &mib_snapshot);
	if (status != 0)
		return status;

	snapshot.TxGoodOctets = mib_snapshot.tx_good_octets;
	snapshot.TxUcastFrames = mib_snapshot.tx_unicast_frames;
	snapshot.TxMcastFrames = mib_snapshot.tx_multicast_frames;
	snapshot.TxBcastFrames = mib_snapshot.tx_broadcast_frames;
	snapshot.TxDropFrames = mib_snapshot.tx_drop_frames;
	snapshot.TxPauseFrames = mib_snapshot.tx_pause_frames;
	snapshot.TxCollision = mib_snapshot.tx_collision;
	snapshot.TxCRCError = mib_snapshot.tx_crc_error;
	snapshot.RxGoodOctets = mib_snapshot.rx_good_octets;
	snapshot.RxUcastFrames = mib_snapshot.rx_unicast_frames;
	snapshot.RxMcastFrames = mib_snapshot.rx_multicast_frames;
	snapshot.RxBcastFrames = mib_snapshot.rx_broadcast_frames;
	snapshot.RxDropFrames = mib_snapshot.rx_drop_frames;
	snapshot.RxPauseFrames = mib_snapshot.rx_pause_frames;
	snapshot.RxFilterFrames = mib_snapshot.rx_filter_frames;
	snapshot.RxCRCError = mib_snapshot.rx_crc_error;
	snapshot.RxAligmentError = mib_snapshot.rx_alignment_error;

	*mibc = snapshot;
	return 0;
}

static int esw_status_bytes_port_uapi(u32 port_id_uapi, port_bytes_t *pb)
{
	ULARGE_INTEGER rx_goct, tx_goct;
	port_bytes_t snapshot;
	u32 port_id = get_port_from_uapi(port_id_uapi);
	int status;

	if (!pb)
		return -EINVAL;
	if (port_id > ESW_PORT_ID_MAX)
		return -EINVAL;

#if defined (RAETH_GE2_MAC_TO_GPHY)
	if (port_id == WAN_PORT_X || port_id == WAN_PORT_CPU) {
		status = VirtualIF_get_bytes(&snapshot);
		if (status != 0)
			return mtk_esw_link_mode_io_error(status);
		*pb = snapshot;
		return 0;
	}
#endif

	status = esw_get_port_mib_rgoc(port_id, &rx_goct);
	if (status != 0)
		return status;
	status = esw_get_port_mib_tgoc(port_id, &tx_goct);
	if (status != 0)
		return status;
	snapshot.RX = rx_goct.QuadPart;
	snapshot.TX = tx_goct.QuadPart;
	*pb = snapshot;
	return 0;
}

static int change_ports_power(u32 power_on, u32 ports_mask)
{
	int status, first_error = 0, power_changed;
	u32 i;

	if (!mtk_esw_boolean_selector_is_valid(power_on))
		return -EINVAL;
	if (!mtk_esw_port_mask_is_valid(ports_mask, SWAPI_PORTMASK_VALID))
		return -EINVAL;

	ports_mask = get_ports_mask_from_uapi(ports_mask, 1);

	for (i = 0; i <= ESW_EPHY_ID_MAX; i++) {
		if (!((ports_mask >> i) & 0x1))
			continue;

		status = esw_port_phy_power(i, power_on, 0, &power_changed);
		if (status != 0) {
			printk("%s: PHY %u power request failed (status=%d)\n",
			       __FUNCTION__, i, status);
			first_error = mtk_esw_first_error(first_error, status);
			continue;
		}
	}

	return first_error;
}

static int change_wan_lan_ports_power(u32 power_on, u32 is_wan,
				       int *any_power_changed)
{
	int status, first_error = 0, port_power_changed;
	u32 i, ports_mask;

	if (!any_power_changed)
		return -EINVAL;
	*any_power_changed = 0;
	if (!mtk_esw_boolean_selector_is_valid(power_on) ||
	    !mtk_esw_boolean_selector_is_valid(is_wan))
		return -EINVAL;

	if (is_wan)
		ports_mask = get_ports_mask_wan(0, 1);
	else
		ports_mask = get_ports_mask_lan(0, 1);

	for (i = 0; i <= ESW_EPHY_ID_MAX; i++) {
		if (!((ports_mask >> i) & 0x1))
			continue;

		status = esw_port_phy_power(i, power_on, 0, &port_power_changed);
		if (status != 0) {
			printk("%s: WAN/LAN PHY %u power request failed (status=%d)\n",
			       __FUNCTION__, i, status);
			first_error = mtk_esw_first_error(first_error, status);
			continue;
		}
		*any_power_changed |= port_power_changed;
	}

	return first_error;
}


/*
 * Reapply the last committed bridge/VLAN policy after a partial hardware
 * update. Restore requested VLAN rules on every path so a failed request
 * remains dirty and can be retried by the caller.
 */
static int esw_bridge_restore_previous_state(u32 previous_bridge_mode,
					     u32 previous_bwan_isolation)
{
	u32 pending_vlan_rules[SWAPI_VLAN_RULE_NUM];
	int rollback_status = 0;
	int status;

	status = mtk_esw_vlan_rollback_rules_prepare(
		SWAPI_VLAN_RULE_NUM, g_vlan_rule, g_vlan_rule_user,
		pending_vlan_rules);
	if (status != 0)
		return status;

	g_wan_bridge_mode = previous_bridge_mode;
	g_wan_bwan_isolation = previous_bwan_isolation;

	/* Attempt both restoration stages, retaining the first hardware error. */
	status = esw_mask_bridge_isolate(previous_bridge_mode,
					 previous_bwan_isolation);
	rollback_status = mtk_esw_first_error(rollback_status, status);

	/* Force a complete VLAN/IGMP/MLD re-application of the old mode. */
	status = esw_vlan_bridge_isolate(previous_bridge_mode,
					previous_bwan_isolation, 1, 1, 1);
	rollback_status = mtk_esw_first_error(rollback_status, status);

	status = mtk_esw_vlan_rollback_rules_finish(
		SWAPI_VLAN_RULE_NUM, g_vlan_rule_user, pending_vlan_rules);
	rollback_status = mtk_esw_first_error(rollback_status, status);

	return rollback_status;
}

static int change_bridge_mode(u32 wan_bwan_isolation, u32 wan_bridge_mode)
{
	int i, bridge_changed, br_iso_changed, vlan_rule_changed, power_changed;
	int isolation_attempted = 0;
	int rollback_status = 0;
	int isolation_status, power_status = 0, restore_status, restore_changed = 0;
	u32 previous_bridge_mode = g_wan_bridge_mode;
	u32 previous_bwan_isolation = g_wan_bwan_isolation;

	if (wan_bridge_mode > SWAPI_WAN_BRIDGE_DISABLE_WAN)
		return -EINVAL;

	if (wan_bwan_isolation > SWAPI_WAN_BWAN_ISOLATION_BETWEEN)
		return -EINVAL;

	if (wan_bridge_mode == SWAPI_WAN_BRIDGE_DISABLE)
		wan_bwan_isolation = SWAPI_WAN_BWAN_ISOLATION_NONE;

	bridge_changed = (g_wan_bridge_mode != wan_bridge_mode) ? 1 : 0;
	br_iso_changed = (g_wan_bwan_isolation != wan_bwan_isolation) ? 1 : 0;
	vlan_rule_changed = 0;
	for (i = 0; i <= SWAPI_VLAN_RULE_WAN_LAN4; i++) {
		if (g_vlan_rule[i] != g_vlan_rule_user[i]) {
			vlan_rule_changed = 1;
			break;
		}
	}

	// set global bridge_mode first
	g_wan_bridge_mode = wan_bridge_mode;
	g_wan_bwan_isolation = wan_bwan_isolation;

	if (atomic_read(&g_switch_inited) == 0)
		return 0;

	power_changed = 0;
	if (bridge_changed || br_iso_changed || vlan_rule_changed) {
		power_status = change_wan_lan_ports_power(0, 1, &power_changed);
		if (power_status == 0 && power_changed) {
			/* Wait for the successfully powered-down PHY links. */
			msleep(500);
		}
	}

	if (power_status == 0) {
		/*
		 * From this point onward bridge/VLAN writes can partially change the
		 * forwarding topology. Keep WAN PHYs down if any later stage fails.
		 */
		isolation_attempted = 1;
		isolation_status = 0;
		if (bridge_changed || br_iso_changed)
			isolation_status = esw_mask_bridge_isolate(
				wan_bridge_mode, wan_bwan_isolation);
		if (isolation_status == 0)
			isolation_status = esw_vlan_bridge_isolate(
				wan_bridge_mode, wan_bwan_isolation, bridge_changed,
				br_iso_changed, vlan_rule_changed);
	} else {
		isolation_status = power_status;
	}

	/*
	 * If any topology stage failed, replay the last committed masks, VLAN
	 * rules and IGMP/MLD mode before deciding whether WAN links can return.
	 */
	if (isolation_status != 0 && isolation_attempted) {
		rollback_status = esw_bridge_restore_previous_state(
			previous_bridge_mode, previous_bwan_isolation);
		if (rollback_status != 0)
			pr_err("%s: previous bridge/VLAN rollback failed (status=%d); WAN PHYs remain quiesced\n",
			       MTK_ESW_DEVNAME, rollback_status);
		else
			pr_info("%s: previous bridge/VLAN policy restored; requested transition remains retryable\n",
				MTK_ESW_DEVNAME);
	}

	/*
	 * A failed power-down happens before topology writes and can be unwound.
	 * After isolation writes start, re-enable WAN PHYs only after a successful
	 * original apply or a complete replay of the previous committed policy.
	 */
	if (power_changed || power_status != 0) {
		if (mtk_esw_bridge_wan_power_restore_allowed(
				isolation_attempted, isolation_status, rollback_status)) {
			restore_status = change_wan_lan_ports_power(1, 1, &restore_changed);
			if (isolation_status == 0 && restore_status != 0)
				isolation_status = restore_status;
			else if (restore_status != 0)
				printk("%s: PHY power restore failed (status=%d)\n",
				       __FUNCTION__, restore_status);
		} else {
			printk("%s: keeping WAN PHYs powered down after incomplete bridge transition (status=%d)\n",
			       __FUNCTION__, isolation_status);
		}
	}

	if (isolation_status != 0) {
		/* Leave the requested transition retryable after partial HW updates. */
		g_wan_bridge_mode = previous_bridge_mode;
		g_wan_bwan_isolation = previous_bwan_isolation;
		return isolation_status;
	}

	return 0;
}

static int vlan_accept_port_mode(u32 accept_mode, u32 port_mask)
{
	u32 i, admit_frames = PORT_ACCEPT_FRAMES_ALL;
	int status, first_error = 0;

	/* Unknown selectors must not silently fall back to permissive ALL mode. */
	if (!mtk_esw_vlan_accept_mode_is_valid(accept_mode))
		return -EINVAL;
	if (!mtk_esw_port_mask_is_valid(port_mask, SWAPI_PORTMASK_VALID))
		return -EINVAL;

	switch (accept_mode)
	{
	case SWAPI_VLAN_ACCEPT_FRAMES_ALL:
		admit_frames = PORT_ACCEPT_FRAMES_ALL;
		break;
	case SWAPI_VLAN_ACCEPT_FRAMES_UNTAG_ONLY:
		admit_frames = PORT_ACCEPT_FRAMES_UNTAGGED;
		break;
	case SWAPI_VLAN_ACCEPT_FRAMES_TAG_ONLY:
		admit_frames = PORT_ACCEPT_FRAMES_TAGGED;
		break;
	default:
		return -EINVAL;
	}
	port_mask = get_ports_mask_from_uapi(port_mask, 0);
	for (i = 0; i <= ESW_PORT_ID_MAX; i++) {
		if (!((port_mask >> i) & 0x1))
			continue;
		status = esw_port_accept_set(i, admit_frames);
		first_error = mtk_esw_first_error(first_error, status);
	}
	return first_error;
}

struct esw_vlan_create_port_snapshot {
	u32 port_id;
	u32 pvid;
	u32 pvc;
};

struct esw_vlan_create_context {
	u32 vid;
	u32 priority;
	u32 fid;
	u32 member_mask;
	u32 untag_mask;
	int set_port_vid;
	int pool_was_set;
	u32 previous_vawd1;
	u32 previous_vawd2;
	int previous_vlan_valid;
	u32 port_count;
	struct esw_vlan_create_port_snapshot ports[ESW_PORT_ID_MAX + 1];
};

static int esw_vlan_create_snapshot(void *context)
{
	struct esw_vlan_create_context *snapshot = context;
	struct esw_vlan_create_port_snapshot *port;
	u32 i;
	int status;

	status = mtk_esw_vlan_entry_snapshot(
		REG_ESW_VLAN_VAWD1, REG_ESW_VLAN_VAWD2, REG_ESW_VLAN_VTCR,
		snapshot->vid, &snapshot->previous_vawd1,
		&snapshot->previous_vawd2, &snapshot->previous_vlan_valid,
		&mtk_esw_link_mode_io, NULL);
	if (status != 0)
		return status;

	snapshot->pool_was_set = test_bit(snapshot->vid, g_vlan_pool) ? 1 : 0;
	snapshot->port_count = 0;
	for (i = 0; i <= ESW_PORT_ID_MAX; ++i) {
		if (!(snapshot->member_mask & (1U << i)))
			continue;

		port = &snapshot->ports[snapshot->port_count];
		port->port_id = i;
		if (snapshot->set_port_vid) {
			status = esw_reg_read_checked(
				REG_ESW_PORT_PPBV1_P0 + 0x100U * i,
				&port->pvid);
			if (status != 0)
				return status;
		}
		status = esw_reg_read_checked(
			REG_ESW_PORT_PVC_P0 + 0x100U * i, &port->pvc);
		if (status != 0)
			return status;
		snapshot->port_count++;
	}

	return 0;
}

static int esw_vlan_create_apply_vlan(void *context)
{
	struct esw_vlan_create_context *snapshot = context;

	return esw_vlan_set(snapshot->vid, 0, snapshot->member_mask,
			    snapshot->untag_mask, 0, snapshot->fid);
}

static int esw_vlan_create_apply_ports(void *context)
{
	struct esw_vlan_create_context *snapshot = context;
	struct esw_vlan_create_port_snapshot *port;
	u32 index;
	int status;

	for (index = 0; index < snapshot->port_count; ++index) {
		port = &snapshot->ports[index];
		if (!(snapshot->untag_mask & (1U << port->port_id))) {
			status = esw_port_attrib_set(
				port->port_id, PORT_ATTRIBUTE_USER);
		} else {
			if (snapshot->set_port_vid) {
				status = esw_vlan_pvid_set(
					port->port_id, snapshot->vid,
					snapshot->priority);
				if (status != 0)
					return status;
			}
			status = esw_port_attrib_set(
				port->port_id, PORT_ATTRIBUTE_TRANSPARENT);
		}
		if (status != 0)
			return status;
	}

	return 0;
}

static int esw_vlan_create_restore_ports(void *context)
{
	struct esw_vlan_create_context *snapshot = context;
	struct esw_vlan_create_port_snapshot *port;
	u32 index;
	int status;
	int first_error = 0;

	for (index = snapshot->port_count; index > 0; --index) {
		port = &snapshot->ports[index - 1U];
		if (snapshot->set_port_vid) {
			status = esw_reg_write_checked(
				REG_ESW_PORT_PPBV1_P0 + 0x100U * port->port_id,
				port->pvid);
			first_error = mtk_esw_first_error(first_error, status);
		}
		status = esw_reg_write_checked(
			REG_ESW_PORT_PVC_P0 + 0x100U * port->port_id,
			port->pvc);
		first_error = mtk_esw_first_error(first_error, status);
	}

	return first_error;
}

static int esw_vlan_create_restore_vlan(void *context)
{
	struct esw_vlan_create_context *snapshot = context;
	int status;

	if (snapshot->previous_vlan_valid) {
		status = mtk_esw_vlan_entry_apply(
			REG_ESW_VLAN_VAWD1, REG_ESW_VLAN_VAWD2,
			REG_ESW_VLAN_VTCR, snapshot->vid,
			snapshot->previous_vawd1, snapshot->previous_vawd2,
			&mtk_esw_link_mode_io, NULL);
	} else {
		status = esw_write_vtcr(2U, snapshot->vid);
	}

	if (status != 0) {
		/* Keep the VID visible for follow-up cleanup; VID 1 is reserved from bulk reset. */
		set_bit(snapshot->vid, g_vlan_pool);
		return status;
	}

	if (snapshot->pool_was_set)
		set_bit(snapshot->vid, g_vlan_pool);
	else
		clear_bit(snapshot->vid, g_vlan_pool);

	return 0;
}

static void esw_vlan_create_rollback_failed(void *context, int port_status,
				int vlan_status)
{
	struct esw_vlan_create_context *snapshot = context;

	if (mtk_esw_vlan_restore_needs_cleanup(vlan_status)) {
		set_bit(snapshot->vid, g_vlan_pool);
		pr_err("%s: VLAN create rollback incomplete (vid=%u, ports=%d, table=%d); retaining VID in the software pool for follow-up cleanup\n",
		       MTK_ESW_DEVNAME, snapshot->vid, port_status, vlan_status);
	} else {
		pr_err("%s: VLAN create port rollback incomplete (vid=%u, ports=%d); VLAN row restored and pool bookkeeping preserved\n",
		       MTK_ESW_DEVNAME, snapshot->vid, port_status);
	}
}

static const struct mtk_esw_vlan_create_transaction_io
esw_vlan_create_transaction_ops = {
	esw_vlan_create_snapshot,
	esw_vlan_create_apply_vlan,
	esw_vlan_create_apply_ports,
	esw_vlan_create_restore_ports,
	esw_vlan_create_restore_vlan,
	esw_vlan_create_rollback_failed
};

static int vlan_create_entry(u32 vlan4k_info, u32 vlan4k_mask, int set_port_vid)
{
	struct esw_vlan_create_context snapshot;
	u32 cvid, prio, fid;
	u32 mask_member, mask_untag;
	int status;

	if (!mtk_esw_vlan_entry_info_is_valid(vlan4k_info) ||
	    !mtk_esw_vlan_port_masks_are_valid(
		    vlan4k_mask & 0xFFFFU,
		    (vlan4k_mask >> 16) & 0xFFFFU,
		    SWAPI_PORTMASK_VALID))
		return -EINVAL;

	cvid = (vlan4k_info & 0x0FFF);
	prio = ((vlan4k_info >> 12) & 0x7);
	fid  = ((vlan4k_info >> 16) & 0xFF);
	mask_member = get_ports_mask_from_uapi((vlan4k_mask & 0xFFFF), 0);
	mask_untag  = get_ports_mask_from_uapi((vlan4k_mask >> 16) & 0xFFFF, 0);
#if defined (ESW_PORT_PPE)
	if (mask_member & (1u << ESW_PORT_CPU))
		mask_member |= (1u << ESW_PORT_PPE);
#endif
	if (cvid < 1)
		cvid = 1;

	memset(&snapshot, 0, sizeof(snapshot));
	snapshot.vid = cvid;
	snapshot.priority = prio;
	snapshot.fid = fid;
	snapshot.member_mask = mask_member;
	snapshot.untag_mask = mask_untag;
	snapshot.set_port_vid = set_port_vid;

	status = mtk_esw_vlan_create_transaction(
		&esw_vlan_create_transaction_ops, &snapshot);
	if (status != 0)
		return status;

	printk("%s - create vlan %s: vid=[%d], prio=[%d], member=[0x%02X], untag=[0x%02X], fid=[%d]\n",
			MTK_ESW_DEVNAME, (set_port_vid) ? "ports" : "entry", cvid, prio, mask_member, mask_untag, fid);
	return 0;
}

static int change_port_link_mode_uapi(u32 port_id_uapi, u32 port_link_mode)
{
	const char *link_desc = "Auto", *flow_desc = "ON";
	u32 i_port_speed, i_port_flowc, i_port_power;
	u32 esw_phy_ana = 0x05e1;
	u32 esw_phy_mcr = 0x3100; /* 100 FD + auto-negotiation */
	int program_status;
	u32 phy_mdio_addr;
	u32 port_id = get_port_from_uapi(port_id_uapi);

	if (port_id > ESW_EPHY_ID_MAX)
		return -EINVAL;

	if (!mtk_esw_link_mode_is_valid(port_link_mode))
		return -EINVAL;

	if (mtk_esw_link_mode_cache_matches(
		    g_port_link_mode_applied[port_id],
		    g_port_link_mode[port_id], port_link_mode))
		return 0;

	phy_mdio_addr = port_id;

	i_port_speed =  (port_link_mode & 0x0F);
	i_port_flowc = ((port_link_mode >> 8) & 0x03);
	i_port_power = (i_port_speed == SWAPI_LINK_SPEED_MODE_FORCE_POWER_OFF) ? 0 : 1;

	if (!i_port_power)
		i_port_speed = SWAPI_LINK_SPEED_MODE_AUTO;

	switch (i_port_speed)
	{
	case SWAPI_LINK_SPEED_MODE_AUTO_100_FD:
		link_desc = "100FD [AN]";
		/* disable ability 100 HD, 10 FD, 10 HD */
		esw_phy_ana &= ~((1<<7)|(1<<6)|(1<<5));
		break;
	case SWAPI_LINK_SPEED_MODE_AUTO_100_HD:
		link_desc = "100HD [AN]";
		/* disable ability 100 FD, 10 FD, 10 HD */
		esw_phy_ana &= ~((1<<8)|(1<<6)|(1<<5));
		/* disable FD */
		esw_phy_mcr &= ~((1<<8));
		break;
	case SWAPI_LINK_SPEED_MODE_AUTO_10_FD:
		link_desc = "10FD [AN]";
		/* disable ability 100 FD, 100 HD, 10 HD */
		esw_phy_ana &= ~((1<<8)|(1<<7)|(1<<5));
		/* set 10Mbps */
		esw_phy_mcr &= ~((1<<13));
		break;
	case SWAPI_LINK_SPEED_MODE_AUTO_10_HD:
		link_desc = "10HD [AN]";
		/* disable ability 100 FD, 100 HD, 10 FD */
		esw_phy_ana &= ~((1<<8)|(1<<7)|(1<<6));
		/* set 10Mbps, disable FD */
		esw_phy_mcr &= ~((1<<13)|(1<<8));
		break;
	case SWAPI_LINK_SPEED_MODE_FORCE_100_FD:
		link_desc = "100FD [Force]";
		/* disable ability 100 HD, 10 FD, 10 HD */
		esw_phy_ana &= ~((1<<7)|(1<<6)|(1<<5));
		/* disable auto-negotiation */
		esw_phy_mcr &= ~((1<<12));
		break;
	case SWAPI_LINK_SPEED_MODE_FORCE_100_HD:
		link_desc = "100HD [Force]";
		/* disable ability 100 FD, 10 FD, 10 HD */
		esw_phy_ana &= ~((1<<8)|(1<<6)|(1<<5));
		/* disable auto-negotiation, disable FD */
		esw_phy_mcr &= ~((1<<12)|(1<<8));
		break;
	case SWAPI_LINK_SPEED_MODE_FORCE_10_FD:
		link_desc = "10FD [Force]";
		/* disable ability 100 FD, 100 HD, 10 HD */
		esw_phy_ana &= ~((1<<8)|(1<<7)|(1<<5));
		/* disable auto-negotiation, set 10Mbps */
		esw_phy_mcr &= ~((1<<13)|(1<<12));
		break;
	case SWAPI_LINK_SPEED_MODE_FORCE_10_HD:
		link_desc = "10HD [Force]";
		/* disable ability 100 FD, 100 HD, 10 FD */
		esw_phy_ana &= ~((1<<8)|(1<<7)|(1<<6));
		/* disable auto-negotiation, set 10Mbps, disable FD */
		esw_phy_mcr &= ~((1<<13)|(1<<12)|(1<<8));
		break;
	}

	switch (i_port_flowc)
	{
	case SWAPI_LINK_FLOW_CONTROL_TX_ASYNC:
	case SWAPI_LINK_FLOW_CONTROL_DISABLE:
		flow_desc = "OFF";
		/* disable pause ability (A6,A5) */
		esw_phy_ana &= ~((1<<11)|(1<<10));
		break;
	}

	/* external GigaPHY */
#if defined (CONFIG_P4_MAC_TO_PHY_MODE)
	if (port_id == 4)
		phy_mdio_addr = CONFIG_MAC_TO_GIGAPHY_MODE_ADDR2;
#endif
#if defined (CONFIG_P5_MAC_TO_PHY_MODE)
	if (port_id == 5)
		phy_mdio_addr = CONFIG_MAC_TO_GIGAPHY_MODE_ADDR;
#elif defined (CONFIG_GE2_RGMII_AN)
	if (port_id == 5)
		phy_mdio_addr = CONFIG_MAC_TO_GIGAPHY_MODE_ADDR2;
#endif

	/* MT7621/MT7530 GSW or external GigaPHY */
	/* set MII control register [6,13] */
	if (i_port_speed <= SWAPI_LINK_SPEED_MODE_AUTO_1000_FD) {
		/* set 1000 Mbps */
		esw_phy_mcr &= ~(1<<13);
		esw_phy_mcr |=  (1<<6);
	}

	/* set auto-negotiation advertisement register [5,6,7,8] */
	if (i_port_speed == SWAPI_LINK_SPEED_MODE_AUTO_1000_FD) {
		/* disable ability 100 FD, 100 HD, 10 FD, 10 HD */
		esw_phy_ana &= ~((1<<8)|(1<<7)|(1<<6)|(1<<5));
		link_desc = "1000FD [AN]";
	}

	/* set auto-negotiation advertisement register [11] */
	if (i_port_speed <= SWAPI_LINK_SPEED_MODE_AUTO_1000_FD &&
	    i_port_flowc == SWAPI_LINK_FLOW_CONTROL_TX_ASYNC) {
		/* enable asymmetric pause ability (A6) */
		esw_phy_ana |= (1<<11);
		flow_desc = "TX Asy";
	}

	program_status = mtk_esw_link_mode_program(
		phy_mdio_addr, esw_phy_ana, esw_phy_mcr,
		(i_port_speed <= SWAPI_LINK_SPEED_MODE_AUTO_1000_FD),
		i_port_power, &mtk_esw_link_mode_io, NULL);
	if (program_status != 0) {
		/* A partial MDIO sequence leaves the hardware state unknown. */
		g_port_link_mode_applied[port_id] = 0;
		pr_err("%s - %s PHY link-mode programming failed (status=%d)\n",
		       MTK_ESW_DEVNAME, get_port_desc(port_id), program_status);
		return program_status;
	}

	if (!i_port_power) {
		link_desc = "Power OFF";
		flow_desc = "N/A";
	}

	g_port_link_mode[port_id] = port_link_mode;
	g_port_link_mode_applied[port_id] = 1;

	if (!i_port_power) {
		link_desc = "Power OFF";
		flow_desc = "N/A";
	}

	printk("%s - %s link speed: %s, flow control: %s\n",
		MTK_ESW_DEVNAME, get_port_desc(port_id), link_desc, flow_desc);

	return 0;
}

static int change_storm_control_broadcast(u32 control_rate_mbps)
{
	char rate_desc[16];
	int status;

	if (!mtk_esw_storm_rate_is_valid(control_rate_mbps))
		return -EINVAL;

	if (g_storm_rate_limit == control_rate_mbps)
		return 0;

	status = esw_storm_control(1, 0, 0, control_rate_mbps);
	if (status != 0) {
		pr_err("%s: broadcast storm-control update failed (status=%d)\n",
		       MTK_ESW_DEVNAME, status);
		return status;
	}

	g_storm_rate_limit = control_rate_mbps;
	if (control_rate_mbps > 0)
		snprintf(rate_desc, sizeof(rate_desc), "%u mbps", control_rate_mbps);
	else
		strcpy(rate_desc, "off");

	printk("%s - set broadcast storm control rate as: %s\n",
	       MTK_ESW_DEVNAME, rate_desc);
	return 0;
}

static int change_jumbo_frames_accept(u32 jumbo_frames_enabled)
{
	int status;

	if (!mtk_esw_boolean_selector_is_valid(jumbo_frames_enabled))
		return -EINVAL;

	if (jumbo_frames_enabled)
		jumbo_frames_enabled = 1;

	if (g_jumbo_frames_enabled == jumbo_frames_enabled)
		return 0;

	status = esw_jumbo_control(jumbo_frames_enabled);
	if (status != 0) {
		pr_err("%s: jumbo-frame register update failed (status=%d)\n",
		       MTK_ESW_DEVNAME, status);
		return status;
	}

	g_jumbo_frames_enabled = jumbo_frames_enabled;
	printk("%s - jumbo frames accept: %d bytes\\n", MTK_ESW_DEVNAME,
	       jumbo_frames_enabled ? 9000 : 1536);
	return 0;
}

static int change_igmp_static_ports(u32 ports_mask)
{
#if defined (CONFIG_RAETH_ESW_IGMP_SNOOP_HW)
	int status;
#endif

	if (!mtk_esw_port_mask_is_valid(ports_mask, SWAPI_PORTMASK_VALID))
		return -EINVAL;
	ports_mask = get_ports_mask_from_uapi(ports_mask, 0);

#if defined (CONFIG_RAETH_ESW_IGMP_SNOOP_HW)
	/* Preserve cache-only behavior while snooping is disabled and clean. */
	if (!g_igmp_snooping_enabled && !g_igmp_config_dirty) {
		g_igmp_static_ports = ports_mask;
		return 0;
	}

	status = mtk_esw_igmp_apply_transaction(
		&g_igmp_static_ports, ports_mask, &g_igmp_config_dirty,
		esw_igmp_apply_configuration, NULL);
	if (status != 0) {
		if (g_igmp_config_dirty)
			pr_err("%s: IGMP static-port update failed; hardware recovery incomplete (status=%d)\n",
			       MTK_ESW_DEVNAME, status);
		else
			pr_err("%s: IGMP static-port update failed; previous hardware state restored (status=%d)\n",
			       MTK_ESW_DEVNAME, status);
		return status;
	}
#endif
	return 0;
}

static int change_igmp_snooping_control(u32 igmp_snooping_enabled)
{
#if defined (CONFIG_RAETH_ESW_IGMP_SNOOP_HW)
	int status;
#endif

	if (!mtk_esw_boolean_selector_is_valid(igmp_snooping_enabled))
		return -EINVAL;

#if defined (CONFIG_RAETH_ESW_IGMP_SNOOP_HW)
	if (g_igmp_snooping_enabled != igmp_snooping_enabled ||
	    g_igmp_config_dirty)
		printk("%s - hardware IGMP/MLD snooping: %s\n", MTK_ESW_DEVNAME,
		       igmp_snooping_enabled ? "on" : "off");

	status = mtk_esw_igmp_apply_transaction(
		&g_igmp_snooping_enabled, igmp_snooping_enabled,
		&g_igmp_config_dirty, esw_igmp_apply_configuration, NULL);
	if (status != 0) {
		if (g_igmp_config_dirty)
			pr_err("%s: IGMP/MLD snooping update failed; hardware recovery incomplete (status=%d)\n",
			       MTK_ESW_DEVNAME, status);
		else
			pr_err("%s: IGMP/MLD snooping update failed; previous hardware state restored (status=%d)\n",
			       MTK_ESW_DEVNAME, status);
		return status;
	}
#endif
	return 0;
}

static int change_led_mode(u32 led_mode)
{
	int status;

	if (led_mode != SWAPI_LED_OFF)
		led_mode = SWAPI_LED_LINK_ACT;

	if (g_led_mode_applied && g_led_phy_mode == led_mode)
		return 0;

	status = esw_led_mode(led_mode);
	if (status != 0) {
		pr_err("%s: LED mode register update failed (status=%d)\\n",
		       MTK_ESW_DEVNAME, status);
		return status;
	}

	g_led_phy_mode = led_mode;
	g_led_mode_applied = 1;
	return 0;
}

static int change_vlan_rule(u32 vlan_rule_id, u32 vlan_rule)
{
	if (vlan_rule_id > SWAPI_VLAN_RULE_WAN_LAN4)
		return -EINVAL;

	if (!mtk_esw_vlan_rule_is_valid(vlan_rule))
		return -EINVAL;

	g_vlan_rule_user[vlan_rule_id] = vlan_rule;
	return 0;
}

static void esw_link_status_changed_state(u32 port_id, int port_link)
{
	const char *port_state;
	u32 wan_ports_mask;

	if (port_id <= ESW_EPHY_ID_MAX)
		atomic_inc(&g_port_link_change_sequence);

	/* only printk wan link change */
	wan_ports_mask = get_ports_mask_wan(0, 1);
	if (!(wan_ports_mask & (1u << port_id)))
		return;

	port_state = (port_link) ? "Up" : "Down";
	printk("%s: Link Status Changed - Port %s Link %s\n",
	       MTK_ESW_DEVNAME, get_port_desc(port_id), port_state);
}

int esw_ioctl_init_post(void)
{
	int status;

	/* Populate every bridge-mode row before masks and VLAN rules use it. */
	esw_fill_bridge_members();

	/* configure bridge isolation mode via forwards mask */
	status = esw_mask_bridge_isolate(g_wan_bridge_mode, g_wan_bwan_isolation);
	if (status != 0)
		return status;

	/* enable MAC for all PHY ports */
	status = esw_mac_to_phy_enable();
	if (status != 0)
		return status;

	/* configure bridge isolation mode via VLAN */
	status = esw_vlan_bridge_isolate(g_wan_bridge_mode, g_wan_bwan_isolation, 1, 1, 1);
	if (status != 0)
		return status;

#if defined (CONFIG_RAETH_ESW_IGMP_SNOOP_HW)
	/* configure igmp/mld snooping */
#if !defined (CONFIG_RAETH_ESW_IGMP_SNOOP_OFF)
	status = esw_igmp_flood_to_cpu(
		g_igmp_snooping_enabled && !g_igmp_static_ports);
	if (status != 0) {
		g_igmp_config_dirty = 1;
		return status;
	}
#endif
	status = esw_igmp_mld_snooping(
		g_igmp_snooping_enabled, g_igmp_snooping_enabled);
	if (status != 0) {
		g_igmp_config_dirty = 1;
		return status;
	}
	g_igmp_config_dirty = 0;
#endif

	/* Keep the mode retryable if the initial hardware update fails. */
	{
		int led_status = esw_led_mode(g_led_phy_mode);

		if (led_status == 0) {
			g_led_mode_applied = 1;
		} else {
			pr_err("%s: initial LED mode programming failed (status=%d)\\n",
			       MTK_ESW_DEVNAME, led_status);
		}
	}

	atomic_set(&g_switch_inited, 1);
	atomic_set(&g_switch_allow_irq, 1);

	return 0;
}

#if defined (CONFIG_RA_HW_NAT) || defined (CONFIG_RA_HW_NAT_MODULE)
#if !defined (CONFIG_RAETH_BOTH_GMAC)
int esw_get_traffic_port_wan(struct rtnl_link_stats64 *stats)
{
	ULARGE_INTEGER rx_goct, tx_goct;
	int status;

	if (!stats)
		return -EINVAL;

	status = esw_get_port_mib_rgoc(WAN_PORT_X, &rx_goct);
	if (status != 0)
		return status;
	status = esw_get_port_mib_tgoc(WAN_PORT_X, &tx_goct);
	if (status != 0)
		return status;

	stats->rx_packets = esw_get_port_mib_rgpc(WAN_PORT_X);
	stats->tx_packets = esw_get_port_mib_tgpc(WAN_PORT_X);
	stats->rx_bytes = rx_goct.QuadPart;
	stats->tx_bytes = tx_goct.QuadPart;

	return 0;
}
EXPORT_SYMBOL(esw_get_traffic_port_wan);
#endif
#endif

////////////////////////////////////////////////////////////////////////////////////
#include "ioctl.c"
////////////////////////////////////////////////////////////////////////////////////

