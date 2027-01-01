#include <linux/kernel.h>
#include <linux/delay.h>
#include  "./include/rtk_switch.h"
#include  "./include/vlan.h"
#include  "./include/port.h"
#include  "./include/rate.h"
#include  "./include/rtk_hal.h"
#include "rtl8367c_vlan_apply_policy.h"
#include "rtl8367c_vlan_mode_policy.h"
#include "rtl8367c_status_steps_policy.h"
#include  "./include/l2.h"
#include  "./include/stat.h"
#include  "./include/igmp.h"
#include  "./include/trap.h"
#include  "./include/leaky.h"
#include  "./include/mirror.h"
#include  "./include/rtl8367c_asicdrv_port.h"
#include  "./include/rtl8367c_asicdrv_mib.h"
#include  "./include/smi.h"
#include  "./include/qos.h"
#include  "./include/trunk.h"

int rtk_hal_switch_init(void)
{
	int status;

	status = rtk_switch_init();
	if (status != RT_ERR_OK) {
		printk("rtk_switch_init failed: %d\n", status);
		return status;
	}

	mdelay(500);

	status = rtk_vlan_init();
	if (status != RT_ERR_OK) {
		printk("rtk_vlan_init failed: %d\n", status);
		return status;
	}

	return RT_ERR_OK;
}

int rtk_hal_dump_full_mib(void)
{
	rtk_port_t port;
	rtk_stat_counter_t Cntr;
	rtk_stat_port_type_t cntr_idx;
	rtk_api_ret_t status;

	for (port = UTP_PORT0; port < (UTP_PORT0 + 5); port++) {
		printk("\nPort%d\n", port);
		for (cntr_idx = STAT_IfInOctets; cntr_idx < STAT_PORT_CNTR_END; cntr_idx++) {
			status = rtk_stat_port_get(port, cntr_idx, &Cntr);
			if (status != RT_ERR_OK) {
				printk("rtk_stat_port_get(port=%u, counter=%u) failed: %d\n",
				       port, cntr_idx, status);
				return status;
			}
			printk("%8llu ", Cntr);
			if (((cntr_idx % 10) == 9))
				printk("\n");
		}
	}

	for (port = EXT_PORT0; port < (EXT_PORT0 + 2); port++) {
		printk("\nPort%d\n", port);
		for (cntr_idx = STAT_IfInOctets; cntr_idx < STAT_PORT_CNTR_END; cntr_idx++) {
			status = rtk_stat_port_get(port, cntr_idx, &Cntr);
			if (status != RT_ERR_OK) {
				printk("rtk_stat_port_get(port=%u, counter=%u) failed: %d\n",
				       port, cntr_idx, status);
				return status;
			}
			printk("%8llu ", Cntr);
			if (((cntr_idx % 10) == 9))
				printk("\n");
		}
	}

	/* Keep counters intact when any read fails; reset only a complete dump. */
	status = rtk_stat_global_reset();
	if (status != RT_ERR_OK)
		printk("rtk_stat_global_reset failed: %d\n", status);
	return status;
}
int rtk_dump_mib_type(rtk_stat_port_type_t cntr_idx)
{
	rtk_port_t port;
	rtk_stat_counter_t Cntr;
	rtk_api_ret_t status;

	for (port = UTP_PORT0; port < (UTP_PORT0 + 5); port++) {
		status = rtk_stat_port_get(port, cntr_idx, &Cntr);
		if (status != RT_ERR_OK) {
			printk("rtk_stat_port_get(port=%u, counter=%u) failed: %d\n",
			       port, cntr_idx, status);
			return status;
		}
		printk("%8llu", Cntr);
	}
	for (port = EXT_PORT0; port < (EXT_PORT0 + 2); port++) {
		status = rtk_stat_port_get(port, cntr_idx, &Cntr);
		if (status != RT_ERR_OK) {
			printk("rtk_stat_port_get(port=%u, counter=%u) failed: %d\n",
			       port, cntr_idx, status);
			return status;
		}
		printk("%8llu", Cntr);
	}
	printk("\n");
	return RT_ERR_OK;
}

int rtk_hal_dump_mib(void)
{
	rtk_api_ret_t status;

	printk("==================%8s%8s%8s%8s%8s%8s%8s\n",
	       "Port0", "Port1", "Port2", "Port3", "Port4", "Port16", "Port17");
	printk("TX Unicast Pkts  :");
	status = rtk_dump_mib_type(STAT_IfOutUcastPkts);
	if (status != RT_ERR_OK) return status;
	printk("TX Multicast Pkts:");
	status = rtk_dump_mib_type(STAT_IfOutMulticastPkts);
	if (status != RT_ERR_OK) return status;
	printk("TX BroadCast Pkts:");
	status = rtk_dump_mib_type(STAT_IfOutBroadcastPkts);
	if (status != RT_ERR_OK) return status;
	printk("TX Pause Frames  :");
	status = rtk_dump_mib_type(STAT_Dot3OutPauseFrames);
	if (status != RT_ERR_OK) return status;
	printk("RX Unicast Pkts  :");
	status = rtk_dump_mib_type(STAT_IfInUcastPkts);
	if (status != RT_ERR_OK) return status;
	printk("RX Multicast Pkts:");
	status = rtk_dump_mib_type(STAT_IfInMulticastPkts);
	if (status != RT_ERR_OK) return status;
	printk("RX Broadcast Pkts:");
	status = rtk_dump_mib_type(STAT_IfInBroadcastPkts);
	if (status != RT_ERR_OK) return status;
	printk("RX FCS Errors    :");
	status = rtk_dump_mib_type(STAT_Dot3StatsFCSErrors);
	if (status != RT_ERR_OK) return status;
	printk("RX Undersize Pkts:");
	status = rtk_dump_mib_type(STAT_EtherStatsUnderSizePkts);
	if (status != RT_ERR_OK) return status;
	printk("RX Discard Pkts  :");
	status = rtk_dump_mib_type(STAT_Dot1dTpPortInDiscards);
	if (status != RT_ERR_OK) return status;
	printk("RX Fragments     :");
	status = rtk_dump_mib_type(STAT_EtherStatsFragments);
	if (status != RT_ERR_OK) return status;
	printk("RX Oversize Pkts :");
	status = rtk_dump_mib_type(STAT_EtherOversizeStats);
	if (status != RT_ERR_OK) return status;
	printk("RX Jabbers       :");
	status = rtk_dump_mib_type(STAT_EtherStatsJabbers);
	if (status != RT_ERR_OK) return status;
	printk("RX Pause Frames  :");
	status = rtk_dump_mib_type(STAT_Dot3InPauseFrames);
	if (status != RT_ERR_OK) return status;

	status = rtk_stat_global_reset();
	if (status != RT_ERR_OK)
		printk("rtk_stat_global_reset failed: %d\n", status);
	return status;
}
EXPORT_SYMBOL(rtk_hal_dump_mib);

int rtk_hal_dump_vlan(void)
{
	rtk_vlan_cfg_t vlan;
	rtk_api_ret_t status;
	int i;

	printk("vid    portmap\n");
	for (i = 0; i < RTK_SW_VID_RANGE; i++) {
		status = rtk_vlan_get((rtk_vlan_t)i, &vlan);
		if (status != RT_ERR_OK) {
			printk("rtk_vlan_get(%d) failed: %d\n", i, status);
			return status;
		}
		printk("%3d    ", i);
		printk("%c",
		       RTK_PORTMASK_IS_PORT_SET(vlan.mbr,
						UTP_PORT0) ? '1' : '-');
		printk("%c",
		       RTK_PORTMASK_IS_PORT_SET(vlan.mbr,
						UTP_PORT1) ? '1' : '-');
		printk("%c",
		       RTK_PORTMASK_IS_PORT_SET(vlan.mbr,
						UTP_PORT2) ? '1' : '-');
		printk("%c",
		       RTK_PORTMASK_IS_PORT_SET(vlan.mbr,
						UTP_PORT3) ? '1' : '-');
		printk("%c",
		       RTK_PORTMASK_IS_PORT_SET(vlan.mbr,
						UTP_PORT4) ? '1' : '-');
		printk("%c",
		       RTK_PORTMASK_IS_PORT_SET(vlan.mbr,
						EXT_PORT0) ? '1' : '-');
		printk("%c",
		       RTK_PORTMASK_IS_PORT_SET(vlan.mbr,
						EXT_PORT1) ? '1' : '-');
		printk("\n");
	}
	return RT_ERR_OK;
}

int rtk_hal_clear_vlan(void)
{
	return rtk_vlan_reset();
}

static int
rtl8367c_clear_vlan(void *context, unsigned int vid)
{
	rtk_vlan_cfg_t empty;

	(void)context;
	memset(&empty, 0, sizeof(empty));
	RTK_PORTMASK_CLEAR(empty.mbr);
	RTK_PORTMASK_CLEAR(empty.untag);
	return rtk_vlan_set((rtk_vlan_t)vid, &empty);
}

static int
rtl8367c_set_vlan_pvid(void *context, unsigned int port, unsigned int vid)
{
	(void)context;
	return rtk_vlan_portPvid_set((rtk_port_t)port, (rtk_vlan_t)vid, 0);
}

static int
rtl8367c_publish_vlan(void *context, unsigned int vid)
{
	rtk_vlan_cfg_t *vlan = (rtk_vlan_cfg_t *)context;

	if (!vlan)
		return RT_ERR_NULL_POINTER;
	return rtk_vlan_set((rtk_vlan_t)vid, vlan);
}

struct rtl8367c_vlan_mode_context {
	rtk_vlan_cfg_t vlan1;
	rtk_vlan_cfg_t vlan2;
};

static rtk_vlan_cfg_t *
rtl8367c_vlan_mode_entry(struct rtl8367c_vlan_mode_context *context,
			 unsigned int vid)
{
	if (!context)
		return NULL;
	if (vid == 1U)
		return &context->vlan1;
	if (vid == 2U)
		return &context->vlan2;
	return NULL;
}

static int
rtl8367c_vlan_mode_get(void *context, unsigned int vid)
{
	rtk_vlan_cfg_t *vlan = rtl8367c_vlan_mode_entry(
		(struct rtl8367c_vlan_mode_context *)context, vid);

	if (!vlan)
		return RT_ERR_INPUT;
	return rtk_vlan_get((rtk_vlan_t)vid, vlan);
}

static int
rtl8367c_vlan_mode_set(void *context, unsigned int vid,
		       unsigned int ivl_enable, unsigned int fid_msti)
{
	rtk_vlan_cfg_t *vlan = rtl8367c_vlan_mode_entry(
		(struct rtl8367c_vlan_mode_context *)context, vid);

	if (!vlan)
		return RT_ERR_INPUT;
	vlan->ivl_en = (rtk_enable_t)ivl_enable;
	vlan->fid_msti = (rtk_fid_t)fid_msti;
	return rtk_vlan_set((rtk_vlan_t)vid, vlan);
}

int rtk_hal_set_vlan(struct ra_switch_ioctl_data *data)
{
	rtk_vlan_cfg_t vlan;
	int i;

	if (!data)
		return RT_ERR_NULL_POINTER;

	memset(&vlan, 0x00, sizeof(rtk_vlan_cfg_t));
	for (i = 0; i < 5; i++) {
		if (data->port_map & (1 << i)) {
			RTK_PORTMASK_PORT_SET(vlan.mbr, i);
			RTK_PORTMASK_PORT_SET(vlan.untag, i);
		}
	}
	for (i = 0; i < 2; i++) {
		if (data->port_map & (1 << (i + 5))) {
			RTK_PORTMASK_PORT_SET(vlan.mbr, (i + EXT_PORT0));
			RTK_PORTMASK_PORT_SET(vlan.untag, (i + EXT_PORT0));
		}
	}
	vlan.ivl_en = 1;

	return rtl8367c_vlan_apply_status(
		(unsigned int)data->vid, (unsigned int)data->port_map,
		(unsigned int)EXT_PORT0, &vlan,
		rtl8367c_clear_vlan, rtl8367c_set_vlan_pvid,
		rtl8367c_publish_vlan);
}

int rtk_hal_vlan_portpvid_set(rtk_port_t port, rtk_vlan_t pvid, rtk_pri_t priority)
{
	return rtk_vlan_portPvid_set(port, pvid, priority);
}

int rtk_hal_set_ingress_rate(struct ra_switch_ioctl_data *data)
{
	rtk_api_ret_t ret;

	if (!data)
		return RT_ERR_NULL_POINTER;

	if (data->on_off == 1)
		ret =
		    rtk_rate_igrBandwidthCtrlRate_set(data->port, data->bw, 0,
						      1);
	else
		ret =
		    rtk_rate_igrBandwidthCtrlRate_set(data->port, 1048568, 0,
						      1);

	return ret;
}

int rtk_hal_set_egress_rate(struct ra_switch_ioctl_data *data)
{
	rtk_api_ret_t ret;

	if (!data)
		return RT_ERR_NULL_POINTER;

	if (data->on_off == 1)
		ret =
		    rtk_rate_egrBandwidthCtrlRate_set(data->port, data->bw, 1);
	else
		ret = rtk_rate_egrBandwidthCtrlRate_set(data->port, 1048568, 1);

	return ret;
}

int rtk_hal_dump_table(void)
{
	rtk_uint32 i;
	rtk_uint32 address = 0;
	rtk_l2_ucastAddr_t l2_data;
	rtk_l2_ipMcastAddr_t ipMcastAddr;
	rtk_api_ret_t status;

	printk("hash  port(0:17)   fid   vid  mac-address\\n");
	while (1) {
		status = rtk_l2_addr_next_get(
			READMETHOD_NEXT_L2UC, UTP_PORT0, &address, &l2_data);
		if (status == RT_ERR_L2_ENTRY_NOTFOUND)
			break;
		if (status != RT_ERR_OK) {
			printk("rtk_l2_addr_next_get failed: %d\\n", status);
			return status;
		}

		printk("%03x   ", l2_data.address);
		for (i = 0; i < 5; i++)
			printk("%c", l2_data.port == i ? '1' : '-');
		for (i = 16; i < 18; i++)
			printk("%c", l2_data.port == i ? '1' : '-');
		printk("      %2d", l2_data.fid);
		printk("  %4d", l2_data.cvid);
		printk("  %02x%02x%02x%02x%02x%02x\\n",
		       l2_data.mac.octet[0], l2_data.mac.octet[1],
		       l2_data.mac.octet[2], l2_data.mac.octet[3],
		       l2_data.mac.octet[4], l2_data.mac.octet[5]);
		address++;
	}

	address = 0;
	while (1) {
		status = rtk_l2_ipMcastAddr_next_get(&address, &ipMcastAddr);
		if (status == RT_ERR_L2_ENTRY_NOTFOUND)
			break;
		if (status != RT_ERR_OK) {
			printk("rtk_l2_ipMcastAddr_next_get failed: %d\\n",
			       status);
			return status;
		}

		printk("%03x   ", ipMcastAddr.address);
		for (i = 0; i < 5; i++)
			printk("%c", RTK_PORTMASK_IS_PORT_SET(
				ipMcastAddr.portmask, i) ? '1' : '-');
		for (i = 16; i < 18; i++)
			printk("%c", RTK_PORTMASK_IS_PORT_SET(
				ipMcastAddr.portmask, i) ? '1' : '-');
		printk("                ");
		printk("01005E%06x\\n", (ipMcastAddr.dip & 0xefffff));
		address++;
	}

	return RT_ERR_OK;
}

int rtk_hal_clear_table(void)
{
	rtk_api_ret_t status;

	status = rtk_l2_table_clear();
	if (status != RT_ERR_OK)
		printk("rtk_l2_table_clear failed: %d\n", status);
	return status;
}

int rtk_hal_add_table(struct ra_switch_ioctl_data *data)
{
	rtk_api_ret_t status;
	rtk_l2_ucastAddr_t l2_entry;
	rtk_mac_t mac;

	if (!data)
		return RT_ERR_NULL_POINTER;

	mac.octet[0] = data->mac[0];
	mac.octet[1] = data->mac[1];
	mac.octet[2] = data->mac[2];
	mac.octet[3] = data->mac[3];
	mac.octet[4] = data->mac[4];
	mac.octet[5] = data->mac[5];

	memset(&l2_entry, 0x00, sizeof(rtk_l2_ucastAddr_t));
	l2_entry.port = data->port;
	l2_entry.ivl = 1;
	l2_entry.cvid = data->vid;
	l2_entry.fid = 0;
	l2_entry.efid = 0;
	l2_entry.is_static = 1;
	status = rtk_l2_addr_add(&mac, &l2_entry);
	if (status != RT_ERR_OK)
		printk("rtk_l2_addr_add failed: %d\n", status);
	return status;
}

int rtk_hal_del_table(struct ra_switch_ioctl_data *data)
{
	rtk_api_ret_t status;
	rtk_l2_ucastAddr_t l2_entry;
	rtk_mac_t mac;

	if (!data)
		return RT_ERR_NULL_POINTER;

	mac.octet[0] = data->mac[0];
	mac.octet[1] = data->mac[1];
	mac.octet[2] = data->mac[2];
	mac.octet[3] = data->mac[3];
	mac.octet[4] = data->mac[4];
	mac.octet[5] = data->mac[5];

	memset(&l2_entry, 0x00, sizeof(rtk_l2_ucastAddr_t));
	l2_entry.port = data->port;
	l2_entry.ivl = 1;
	l2_entry.cvid = data->vid;
	l2_entry.fid = 0;
	l2_entry.efid = 0;
	status = rtk_l2_addr_del(&mac, &l2_entry);
	if (status != RT_ERR_OK)
		printk("rtk_l2_addr_del failed: %d\n", status);
	return status;
}
int rtk_hal_get_phy_status(struct ra_switch_ioctl_data *data)
{
	rtk_port_linkStatus_t linkStatus;
	rtk_port_speed_t speed;
	rtk_port_duplex_t duplex;
	rtk_api_ret_t status;

	if (!data)
		return RT_ERR_NULL_POINTER;

	status = rtk_port_phyStatus_get(data->port, &linkStatus, &speed,
					&duplex);
	if (status != RT_ERR_OK) {
		printk("rtk_port_phyStatus_get(port=%u) failed: %d\n",
		       data->port, status);
		return status;
	}

	printk("Port%d Status:\n", data->port);
	if (linkStatus == 1) {
		printk("Link Up");
		if (speed == 0)
			printk(" 10M");
		else if (speed == 1)
			printk(" 100M");
		else if (speed == 2)
			printk(" 1000M");
		if (duplex == 0)
			printk(" Half Duplex\n");
		else
			printk(" Full Duplex\n");
	} else {
		printk("Link Down\n");
	}

	return RT_ERR_OK;
}

int rtk_hal_set_port_mirror(struct ra_switch_ioctl_data *data)
{
	rtk_portmask_t rx_portmask;
	rtk_portmask_t tx_portmask;
	rtk_api_ret_t status;
	int i;

	if (!data)
		return RT_ERR_NULL_POINTER;

	status = rtk_mirror_portIso_set(ENABLED);
	if (status != RT_ERR_OK) {
		printk("rtk_mirror_portIso_set failed: %d\n", status);
		return status;
	}

	RTK_PORTMASK_CLEAR(rx_portmask);
	RTK_PORTMASK_CLEAR(tx_portmask);
	for (i = 0; i < 5; i++)
		if (data->rx_port_map & (1 << i))
			RTK_PORTMASK_PORT_SET(rx_portmask, i);
	for (i = 0; i < 2; i++)
		if (data->rx_port_map & (1 << (i + 5)))
			RTK_PORTMASK_PORT_SET(rx_portmask, (i + EXT_PORT0));

	for (i = 0; i < 5; i++)
		if (data->tx_port_map & (1 << i))
			RTK_PORTMASK_PORT_SET(tx_portmask, i);
	for (i = 0; i < 2; i++)
		if (data->tx_port_map & (1 << (i + 5)))
			RTK_PORTMASK_PORT_SET(tx_portmask, (i + EXT_PORT0));

	status = rtk_mirror_portBased_set(data->port, &rx_portmask, &tx_portmask);
	if (status != RT_ERR_OK)
		printk("rtk_mirror_portBased_set failed: %d\n", status);
	else
		printk("rtk_mirror_portBased_set success\n");
	return status;
}

int rtk_hal_read_reg(struct ra_switch_ioctl_data *data)
{
	ret_t retVal;
	rtk_uint32 value;

	if (!data)
		return RT_ERR_NULL_POINTER;

	retVal = smi_read(data->reg_addr, &value);
	if (retVal != RT_ERR_OK) {
		printk("switch reg read failed: %d\n", retVal);
		return retVal;
	}

	/* Do not publish an undefined/partial value after a failed SMI read. */
	data->reg_val = value;
	printk("reg0x%x = 0x%x\n", data->reg_addr, data->reg_val);
	return retVal;
}

int rtk_hal_write_reg(struct ra_switch_ioctl_data *data)
{
	ret_t retVal;

	if (!data)
		return RT_ERR_NULL_POINTER;

	retVal = smi_write(data->reg_addr, data->reg_val);
	if (retVal != RT_ERR_OK) {
		printk("switch reg write failed: %d\n", retVal);
		return retVal;
	}
	printk("write switch reg0x%x 0x%x success\n",
	       data->reg_addr, data->reg_val);
	return retVal;
}

int rtk_hal_get_phy_reg(struct ra_switch_ioctl_data *data)
{
	rtk_api_ret_t status;
	rtk_port_phy_data_t value;

	if (!data)
		return RT_ERR_NULL_POINTER;

	status = rtk_port_phyReg_get(data->port, data->reg_addr, &value);
	if (status != RT_ERR_OK) {
		printk("read phy[%d].reg[%d] failed: %d\n",
		       data->port, data->reg_addr, status);
		return status;
	}
	/* Publish only a successfully read PHY register value to the ioctl caller. */
	data->reg_val = value;
	printk("Get: phy[%d].reg[%d] = 0x%04x\n",
	       data->port, data->reg_addr, data->reg_val);
	return RT_ERR_OK;
}

int rtk_hal_set_phy_reg(struct ra_switch_ioctl_data *data)
{
	rtk_api_ret_t status;

	if (!data)
		return RT_ERR_NULL_POINTER;

	status = rtk_port_phyReg_set(data->port, data->reg_addr, data->reg_val);
	if (status != RT_ERR_OK) {
		printk("write phy[%d].reg[%d] failed: %d\n",
		       data->port, data->reg_addr, status);
		return status;
	}
	printk("Set: phy[%d].reg[%d] = 0x%04x\n",
	       data->port, data->reg_addr, data->reg_val);
	return RT_ERR_OK;
}
int rtk_hal_qos_en(struct ra_switch_ioctl_data *data)
{
	rtk_api_ret_t status;
	if (!data) return RT_ERR_NULL_POINTER;
	if (data->on_off != 0 && data->on_off != 1) return RT_ERR_INPUT;
	status = rtk_qos_init(data->on_off == 1 ? 8 : 1);
	if (status != RT_ERR_OK) printk("rtk_qos_init failed: %d\n", status);
	return status;
}

int rtk_hal_qos_set_table2type(struct ra_switch_ioctl_data *data)
{
	rtk_api_ret_t status;
	rtk_priority_select_t PriDec;
	if (!data) return RT_ERR_NULL_POINTER;
	if ((unsigned int)data->qos_type >= 8U || (unsigned int)data->qos_table_idx > 1U)
		return RT_ERR_INPUT;
	memset(&PriDec, 0, sizeof(PriDec));
	if (data->qos_type == 0) PriDec.port_pri = 1;
	else if (data->qos_type == 1) PriDec.dot1q_pri = 1;
	else if (data->qos_type == 2) PriDec.acl_pri = 1;
	else if (data->qos_type == 3) PriDec.dscp_pri = 1;
	else if (data->qos_type == 4) PriDec.cvlan_pri = 1;
	else if (data->qos_type == 5) PriDec.svlan_pri = 1;
	else if (data->qos_type == 6) PriDec.dmac_pri = 1;
	else PriDec.smac_pri = 1;
	status = rtk_qos_priSel_set(
		data->qos_table_idx == 0 ? PRIDECTBL_IDX0 : PRIDECTBL_IDX1,
		&PriDec);
	if (status != RT_ERR_OK) printk("rtk_qos_priSel_set failed: %d\n", status);
	return status;
}

int rtk_hal_qos_get_table2type(struct ra_switch_ioctl_data *data)
{
	rtk_api_ret_t status;
	rtk_priority_select_t PriDec;
	if (!data) return RT_ERR_NULL_POINTER;
	if ((unsigned int)data->qos_table_idx > 1U) return RT_ERR_INPUT;
	status = rtk_qos_priSel_get(
		data->qos_table_idx == 0 ? PRIDECTBL_IDX0 : PRIDECTBL_IDX1,
		&PriDec);
	if (status != RT_ERR_OK) {
		printk("rtk_qos_priSel_get failed: %d\n", status);
		return status;
	}
	printk("port_pri  = %d\n", PriDec.port_pri);
	printk("dot1q_pri = %d\n", PriDec.dot1q_pri);
	printk("acl_pri   = %d\n", PriDec.acl_pri);
	printk("dscp_pri  = %d\n", PriDec.dscp_pri);
	printk("cvlan_pri = %d\n", PriDec.cvlan_pri);
	printk("svlan_pri = %d\n", PriDec.svlan_pri);
	printk("dmac_pri  = %d\n", PriDec.dmac_pri);
	printk("smac_pri  = %d\n", PriDec.smac_pri);
	return RT_ERR_OK;
}

int rtk_hal_qos_set_port2table(struct ra_switch_ioctl_data *data)
{
	rtk_api_ret_t status;
	if (!data) return RT_ERR_NULL_POINTER;
	if ((unsigned int)data->qos_table_idx > 1U) return RT_ERR_INPUT;
	status = rtk_qos_portPriSelIndex_set(data->port, data->qos_table_idx);
	if (status != RT_ERR_OK) printk("rtk_qos_portPriSelIndex_set failed: %d\n", status);
	return status;
}

int rtk_hal_qos_get_port2table(struct ra_switch_ioctl_data *data)
{
	rtk_api_ret_t status;
	rtk_qos_priDecTbl_t index;
	if (!data) return RT_ERR_NULL_POINTER;
	status = rtk_qos_portPriSelIndex_get(data->port, &index);
	if (status != RT_ERR_OK) {
		printk("rtk_qos_portPriSelIndex_get failed: %d\n", status);
		return status;
	}
	printk("port%d belongs to table%d\n", data->port, index);
	return RT_ERR_OK;
}

int rtk_hal_qos_set_port2pri(struct ra_switch_ioctl_data *data)
{
	rtk_api_ret_t status;
	if (!data) return RT_ERR_NULL_POINTER;
	status = rtk_qos_portPri_set(data->port, data->qos_pri);
	if (status != RT_ERR_OK) printk("rtk_qos_portPri_set failed: %d\n", status);
	return status;
}

int rtk_hal_qos_get_port2pri(struct ra_switch_ioctl_data *data)
{
	rtk_api_ret_t status;
	rtk_pri_t priority;
	if (!data) return RT_ERR_NULL_POINTER;
	status = rtk_qos_portPri_get(data->port, &priority);
	if (status != RT_ERR_OK) {
		printk("rtk_qos_portPri_get failed: %d\n", status);
		return status;
	}
	printk("port%d priority = %d\n", data->port, priority);
	return RT_ERR_OK;
}

int rtk_hal_qos_set_dscp2pri(struct ra_switch_ioctl_data *data)
{
	rtk_api_ret_t status;
	if (!data) return RT_ERR_NULL_POINTER;
	status = rtk_qos_dscpPriRemap_set(data->qos_dscp, data->qos_pri);
	if (status != RT_ERR_OK) printk("rtk_qos_dscpPriRemap_set failed: %d\n", status);
	return status;
}

int rtk_hal_qos_get_dscp2pri(struct ra_switch_ioctl_data *data)
{
	rtk_api_ret_t status;
	rtk_pri_t priority;
	if (!data) return RT_ERR_NULL_POINTER;
	status = rtk_qos_dscpPriRemap_get(data->qos_dscp, &priority);
	if (status != RT_ERR_OK) {
		printk("rtk_qos_dscpPriRemap_get failed: %d\n", status);
		return status;
	}
	printk("dscp%d priority is %d\n", data->qos_dscp, priority);
	return RT_ERR_OK;
}

int rtk_hal_qos_set_pri2queue(struct ra_switch_ioctl_data *data)
{
	rtk_api_ret_t status;
	rtk_qos_pri2queue_t pri2qid;

	if (!data)
		return RT_ERR_NULL_POINTER;
	if ((unsigned int)data->qos_queue_num >= 8U)
		return RT_ERR_INPUT;

	status = rtk_qos_priMap_get(8, &pri2qid);
	if (status != RT_ERR_OK) {
		printk("rtk_qos_priMap_get failed: %d\n", status);
		return status;
	}
	pri2qid.pri2queue[data->qos_queue_num] = data->qos_pri;
	status = rtk_qos_priMap_set(8, &pri2qid);
	if (status != RT_ERR_OK)
		printk("rtk_qos_priMap_set failed: %d\n", status);
	return status;
}

int rtk_hal_qos_get_pri2queue(struct ra_switch_ioctl_data *data)
{
	int i;
	rtk_api_ret_t status;
	rtk_qos_pri2queue_t pri2qid;
	if (!data) return RT_ERR_NULL_POINTER;
	status = rtk_qos_priMap_get(8, &pri2qid);
	if (status != RT_ERR_OK) {
		printk("rtk_qos_priMap_get failed: %d\n", status);
		return status;
	}
	for (i = 0; i < 8; i++)
		printk("pri2qid.pri2queue[%d] = %d\n", i, pri2qid.pri2queue[i]);
	return RT_ERR_OK;
}

int rtk_hal_qos_set_queue_weight(struct ra_switch_ioctl_data *data)
{
	rtk_api_ret_t status;
	rtk_qos_queue_weights_t qweights;

	if (!data)
		return RT_ERR_NULL_POINTER;
	if ((unsigned int)data->qos_queue_num >= 8U)
		return RT_ERR_INPUT;

	status = rtk_qos_schedulingQueue_get(data->port, &qweights);
	if (status != RT_ERR_OK) {
		printk("rtk_qos_schedulingQueue_get failed: %d\n", status);
		return status;
	}
	qweights.weights[data->qos_queue_num] = data->qos_weight;
	status = rtk_qos_schedulingQueue_set(data->port, &qweights);
	if (status != RT_ERR_OK)
		printk("rtk_qos_schedulingQueue_set failed: %d\n", status);
	return status;
}

int rtk_hal_qos_get_queue_weight(struct ra_switch_ioctl_data *data)
{
	int i;
	rtk_api_ret_t status;
	rtk_qos_queue_weights_t qweights;
	if (!data) return RT_ERR_NULL_POINTER;
	status = rtk_qos_schedulingQueue_get(data->port, &qweights);
	if (status != RT_ERR_OK) {
		printk("rtk_qos_schedulingQueue_get failed: %d\n", status);
		return status;
	}
	printk("=== Port%d queue weight ===\n", data->port);
	for (i = 0; i < 8; i++)
		printk("qweights.weights[%d] = %d\n", i, qweights.weights[i]);
	return RT_ERR_OK;
}

struct rtl8367c_igmp_step_context {
	rtk_portmask_t router_ports;
	int enable;
};

static int
rtl8367c_igmp_apply_step(void *context, unsigned int step)
{
	struct rtl8367c_igmp_step_context *igmp =
		(struct rtl8367c_igmp_step_context *)context;

	if (!igmp)
		return RT_ERR_NULL_POINTER;

	if (igmp->enable) {
		switch (step) {
		case 0:
			return rtk_igmp_init();
		case 1:
			return rtk_igmp_static_router_port_set(&igmp->router_ports);
		case 2:
			return rtk_igmp_protocol_set(UTP_PORT4, PROTOCOL_IGMPv1, IGMP_ACTION_FORWARD);
		case 3:
			return rtk_igmp_protocol_set(UTP_PORT4, PROTOCOL_IGMPv2, IGMP_ACTION_FORWARD);
		case 4:
			return rtk_igmp_protocol_set(UTP_PORT4, PROTOCOL_MLDv1, IGMP_ACTION_FORWARD);
		case 5:
			return rtk_igmp_protocol_set(EXT_PORT1, PROTOCOL_IGMPv1, IGMP_ACTION_FORWARD);
		case 6:
			return rtk_igmp_protocol_set(EXT_PORT1, PROTOCOL_IGMPv2, IGMP_ACTION_FORWARD);
		case 7:
			return rtk_igmp_protocol_set(EXT_PORT1, PROTOCOL_MLDv1, IGMP_ACTION_FORWARD);
		case 8:
			return rtk_igmp_protocol_set(UTP_PORT0, PROTOCOL_IGMPv3, IGMP_ACTION_ASIC);
		case 9:
			return rtk_igmp_protocol_set(UTP_PORT1, PROTOCOL_IGMPv3, IGMP_ACTION_ASIC);
		case 10:
			return rtk_igmp_protocol_set(UTP_PORT2, PROTOCOL_IGMPv3, IGMP_ACTION_ASIC);
		case 11:
			return rtk_igmp_protocol_set(UTP_PORT3, PROTOCOL_IGMPv3, IGMP_ACTION_ASIC);
		case 12:
			return rtk_igmp_protocol_set(EXT_PORT0, PROTOCOL_IGMPv3, IGMP_ACTION_ASIC);
		case 13:
			return rtk_leaky_vlan_set(LEAKY_IPMULTICAST, ENABLED);
		case 14:
			return rtk_l2_ipMcastForwardRouterPort_set(DISABLED);
		default:
			return RT_ERR_INPUT;
		}
	}

	switch (step) {
	case 0:
		return rtk_igmp_init();
	case 1:
		return rtk_igmp_protocol_set(UTP_PORT0, PROTOCOL_IGMPv3, IGMP_ACTION_ASIC);
	case 2:
		return rtk_igmp_protocol_set(UTP_PORT1, PROTOCOL_IGMPv3, IGMP_ACTION_ASIC);
	case 3:
		return rtk_igmp_protocol_set(UTP_PORT2, PROTOCOL_IGMPv3, IGMP_ACTION_ASIC);
	case 4:
		return rtk_igmp_protocol_set(UTP_PORT3, PROTOCOL_IGMPv3, IGMP_ACTION_ASIC);
	case 5:
		return rtk_igmp_protocol_set(EXT_PORT0, PROTOCOL_IGMPv3, IGMP_ACTION_ASIC);
	case 6:
		return rtk_igmp_static_router_port_set(&igmp->router_ports);
	default:
		return RT_ERR_INPUT;
	}
}

static int
rtl8367c_trunk_apply_step(void *context, unsigned int step)
{
	rtk_portmask_t *member = (rtk_portmask_t *)context;

	if (!member)
		return RT_ERR_NULL_POINTER;

	switch (step) {
	case 0:
		return rtk_trunk_port_set(TRUNK_GROUP0, member);
	case 1:
		return rtk_trunk_distributionAlgorithm_set(RTK_WHOLE_SYSTEM, 0x7F);
	default:
		return RT_ERR_INPUT;
	}
}

int rtk_hal_enable_igmpsnoop(struct ra_switch_ioctl_data *data)
{
	struct rtl8367c_igmp_step_context context;
	unsigned int step_count;
	int status;

	if (!data)
		return RT_ERR_NULL_POINTER;
	if (data->on_off != 0 && data->on_off != 1)
		return RT_ERR_INPUT;

	context.enable = data->on_off;
	RTK_PORTMASK_CLEAR(context.router_ports);
	RTK_PORTMASK_PORT_SET(context.router_ports, EXT_PORT0);
	if (!context.enable)
		RTK_PORTMASK_PORT_SET(context.router_ports, EXT_PORT1);

	/* Preserve the original configuration order, but stop on first failure. */
	step_count = context.enable ? 15U : 7U;
	status = rtl8367c_apply_steps_status(
		&context, step_count, rtl8367c_igmp_apply_step);
	if (status != RT_ERR_OK)
		printk("configure switch IGMP snooping failed: %d\n", status);
	return status;
}

int rtk_hal_disable_igmpsnoop(void)
{
	int status;

	status = rtk_igmp_state_set(DISABLED);
	if (status != RT_ERR_OK)
		printk("Disable IGMP SNOOPING failed: %d\n", status);
	return status;
}

rtk_api_ret_t rtk_port_phyTestMode_set(rtk_port_t port, rtk_port_phy_test_mode_t mode)
{
    rtk_uint32          data, regData, i;
    rtk_api_ret_t       retVal;

    RTK_CHK_PORT_IS_UTP(port);

    if(mode >= PHY_TEST_MODE_END)
        return RT_ERR_INPUT;

    if( (mode == PHY_TEST_MODE_2) || (mode == PHY_TEST_MODE_3) )
        return RT_ERR_INPUT;

    if (PHY_TEST_MODE_NORMAL != mode)
    {
        /* Other port should be Normal mode */
        RTK_SCAN_ALL_LOG_PORT(i)
        {
            if(rtk_switch_isUtpPort(i) == RT_ERR_OK)
            {
                if(i != port)
                {
                    if ((retVal = rtl8367c_getAsicPHYReg(rtk_switch_port_L2P_get(i), 9, &data)) != RT_ERR_OK)
                        return retVal;

                    if((data & 0xE000) != 0)
                        return RT_ERR_NOT_ALLOWED;
                }
            }
        }
    }

    if ((retVal = rtl8367c_getAsicPHYReg(rtk_switch_port_L2P_get(port), 9, &data)) != RT_ERR_OK)
        return retVal;

    data &= ~0xE000;
    data |= (mode << 13);
    if ((retVal = rtl8367c_setAsicPHYReg(rtk_switch_port_L2P_get(port), 9, data)) != RT_ERR_OK)
        return retVal;

    if (PHY_TEST_MODE_4 == mode)
    {
        if((retVal = rtl8367c_setAsicReg(0x13C2, 0x0249)) != RT_ERR_OK)
            return retVal;

        if((retVal = rtl8367c_getAsicReg(0x1300, &regData)) != RT_ERR_OK)
            return retVal;

        if( (regData == 0x0276) || (regData == 0x0597) )
        {
            if ((retVal = rtl8367c_setAsicPHYOCPReg(rtk_switch_port_L2P_get(port), 0xbcc2, 0xF4F4)) != RT_ERR_OK)
                return retVal;
        }

        if( (regData == 0x6367) )
        {
            if ((retVal = rtl8367c_setAsicPHYOCPReg(rtk_switch_port_L2P_get(port), 0xa436, 0x80c1)) != RT_ERR_OK)
                return retVal;

            if ((retVal = rtl8367c_setAsicPHYOCPReg(rtk_switch_port_L2P_get(port), 0xa438, 0xfe00)) != RT_ERR_OK)
                return retVal;
        }
    }

    return RT_ERR_OK;
}

int rtk_hal_set_phy_test_mode(struct ra_switch_ioctl_data *data)
{
	rtk_api_ret_t status;

	if (!data)
		return RT_ERR_NULL_POINTER;

	status = rtk_port_phyTestMode_set(data->port, data->mode);
	if (status != RT_ERR_OK) {
		printk("rtk_port_phyTestMode_set failed: %d\n", status);
		return status;
	}
	printk("set port%d in test mode %d.\n", data->port, data->mode);
	return RT_ERR_OK;
}

int rtk_hal_set_port_trunk(struct ra_switch_ioctl_data *data)
{
	rtk_portmask_t member;
	int i;
	int status;

	if (!data)
		return RT_ERR_NULL_POINTER;

	RTK_PORTMASK_CLEAR(member);
	for (i = 0; i < 4; i++) {
		if (data->port_map & (1 << i))
			RTK_PORTMASK_PORT_SET(member, i);
	}

	status = rtl8367c_apply_steps_status(
		&member, 2U, rtl8367c_trunk_apply_step);
	if (status != RT_ERR_OK)
		printk("configure switch trunk failed: %d\n", status);
	return status;
}

int rtk_hal_vlan_tag(struct ra_switch_ioctl_data *data)
{
	rtk_api_ret_t status;
	rtk_vlan_cfg_t vlan;

	if (!data)
		return RT_ERR_NULL_POINTER;

	status = rtk_vlan_get(data->vid, &vlan);
	if (status != RT_ERR_OK) {
		printk("rtk_vlan_get failed: %d\n", status);
		return status;
	}

	if (data->on_off == 0)
		RTK_PORTMASK_PORT_SET(vlan.untag, data->port);
	else
		RTK_PORTMASK_PORT_CLEAR(vlan.untag, data->port);

	status = rtk_vlan_set(data->vid, &vlan);
	if (status != RT_ERR_OK)
		printk("rtk_vlan_set failed: %d\n", status);
	return status;
}

int rtk_hal_vlan_mode(struct ra_switch_ioctl_data *data)
{
	struct rtl8367c_vlan_mode_context context;

	if (!data)
		return RT_ERR_NULL_POINTER;

	return rtl8367c_vlan_mode_apply((unsigned int)data->mode,
		&context, rtl8367c_vlan_mode_get, rtl8367c_vlan_mode_set,
		RT_ERR_INPUT);
}
