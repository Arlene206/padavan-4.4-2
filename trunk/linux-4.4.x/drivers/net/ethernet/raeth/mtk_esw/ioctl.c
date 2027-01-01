/*
 * switch control IOCTL implementation (common code)
 */

#include <linux/capability.h>
#include "ioctl_access_policy.h"

////////////////////////////////////////////////////////////////////////////////////

extern void (*esw_link_status_hook)(u32 port_id, int port_link);

static int g_bwan_member_initialized;

static void fill_bridge_members(void)
{
	mutex_lock(&esw_access_mutex);
	if (g_bwan_member_initialized)
		goto out;

#if defined (CONFIG_MT7530_GSW)
	set_bit(1, g_vlan_pool);
	set_bit(2, g_vlan_pool); // VID2 filled on U-Boot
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

	g_bwan_member_initialized = 1;
out:
	mutex_unlock(&esw_access_mutex);
}

////////////////////////////////////////////////////////////////////////////////////

static long mtk_esw_ioctl(struct file *file, unsigned int req, unsigned long arg)
{
	int ioctl_result = 0;
	int access_status;
	int power_changed = 0;
	u32 uint_value = 0;
	u32 uint_result = 0;
	port_bytes_t port_bytes = {0};
	esw_mib_counters_t port_counters = {0};

	unsigned int uint_param = (req >> MTK_ESW_IOCTL_CMD_LENGTH_BITS);
	req &= ((1u << MTK_ESW_IOCTL_CMD_LENGTH_BITS)-1);

	access_status = mtk_esw_ioctl_access_status(capable(CAP_NET_ADMIN));
	if (access_status != 0)
		return access_status;

	mutex_lock(&esw_access_mutex);

	switch(req)
	{
	case MTK_ESW_IOCTL_STATUS_LINK_PORT: /* used by rc */
		ioctl_result = esw_status_link_port_uapi(uint_param, &uint_result);
		if (ioctl_result != 0)
			break;
		if (put_user(uint_result, (unsigned int __user *)arg)) {
			ioctl_result = -EFAULT;
			break;
		}
		break;
	case MTK_ESW_IOCTL_STATUS_LINK_PORTS_WAN: /* used by rc */
		ioctl_result = esw_status_link_ports(1, &uint_result);
		if (ioctl_result != 0)
			break;
		if (put_user(uint_result, (unsigned int __user *)arg)) {
			ioctl_result = -EFAULT;
			break;
		}
		break;
	case MTK_ESW_IOCTL_STATUS_LINK_PORTS_LAN: /* used by rc */
		ioctl_result = esw_status_link_ports(0, &uint_result);
		if (ioctl_result != 0)
			break;
		if (put_user(uint_result, (unsigned int __user *)arg)) {
			ioctl_result = -EFAULT;
			break;
		}
		break;
	case MTK_ESW_IOCTL_STATUS_LINK_CHANGED: /* used by rc */
	{
		int snapshot_generation;

		uint_result = esw_status_link_changed(&snapshot_generation);
		if (put_user(uint_result, (unsigned int __user *)arg)) {
			ioctl_result = -EFAULT;
			break;
		}
		if (uint_result)
			esw_status_link_changed_ack(snapshot_generation);
		break;
	}

	case MTK_ESW_IOCTL_STATUS_SPEED_PORT: /* used by rc */
		ioctl_result = esw_status_speed_port_uapi(uint_param, &uint_result);
		if (ioctl_result != 0)
			break;
		if (put_user(uint_result, (unsigned int __user *)arg)) {
			ioctl_result = -EFAULT;
			break;
		}
		break;

	case MTK_ESW_IOCTL_STATUS_BYTES_PORT: /* used by rc */
		ioctl_result = esw_status_bytes_port_uapi(uint_param, &port_bytes);
		if (ioctl_result != 0)
			break;
		if (copy_to_user((port_bytes_t __user *)arg, &port_bytes, sizeof(port_bytes_t))) {
			ioctl_result = -EFAULT;
			break;
		}
		break;

	case MTK_ESW_IOCTL_STATUS_MIB_PORT: /* used by rc */
		ioctl_result = esw_status_mib_port_uapi(uint_param, &port_counters);
		if (ioctl_result != 0)
			break;
		if (copy_to_user((esw_mib_counters_t __user *)arg, &port_counters, sizeof(esw_mib_counters_t))) {
			ioctl_result = -EFAULT;
			break;
		}
		break;

	case MTK_ESW_IOCTL_PORTS_POWER: /* used by rc */
		if (copy_from_user(&uint_value, (int __user *)arg, sizeof(int))) {
			ioctl_result = -EFAULT;
			break;
		}
		ioctl_result = change_ports_power(uint_param, uint_value);
		break;

	case MTK_ESW_IOCTL_PORTS_WAN_LAN_POWER: /* used by rc */
		if (copy_from_user(&uint_value, (int __user *)arg, sizeof(int))) {
			ioctl_result = -EFAULT;
			break;
		}
		ioctl_result = change_wan_lan_ports_power(uint_param, uint_value, &power_changed);
		break;
	case MTK_ESW_IOCTL_MAC_TABLE_CLEAR: /* used by rc */
		ioctl_result = esw_mac_table_clear();
		break;

	case MTK_ESW_IOCTL_BRIDGE_MODE: /* used by rc */
		if (copy_from_user(&uint_value, (int __user *)arg, sizeof(int))) {
			ioctl_result = -EFAULT;
			break;
		}
		ioctl_result = change_bridge_mode(uint_param, uint_value);
		break;

	case MTK_ESW_IOCTL_VLAN_RESET_TABLE: /* used by rc */
		ioctl_result = esw_vlan_reset_table();
		break;
	case MTK_ESW_IOCTL_VLAN_PVID_WAN_GET: /* used by rc */
		uint_result = g_vlan_pvid_wan_untagged;
		if (put_user(uint_result, (unsigned int __user *)arg)) {
			ioctl_result = -EFAULT;
			break;
		}
		break;
	case MTK_ESW_IOCTL_VLAN_ACCEPT_PORT_MODE:  /* used by rc */
		if (copy_from_user(&uint_value, (int __user *)arg, sizeof(int))) {
			ioctl_result = -EFAULT;
			break;
		}
		ioctl_result = vlan_accept_port_mode(uint_param, uint_value);
		break;
	case MTK_ESW_IOCTL_VLAN_CREATE_PORT_VID: /* used by rc */
		if (copy_from_user(&uint_value, (int __user *)arg, sizeof(int))) {
			ioctl_result = -EFAULT;
			break;
		}
		ioctl_result = vlan_create_entry(uint_param, uint_value, 1);
		break;
	case MTK_ESW_IOCTL_VLAN_CREATE_ENTRY: /* used by rc */
		if (copy_from_user(&uint_value, (int __user *)arg, sizeof(int))) {
			ioctl_result = -EFAULT;
			break;
		}
		ioctl_result = vlan_create_entry(uint_param, uint_value, 0);
		break;
	case MTK_ESW_IOCTL_VLAN_RULE_SET: /* used by rc */
		if (copy_from_user(&uint_value, (int __user *)arg, sizeof(int))) {
			ioctl_result = -EFAULT;
			break;
		}
		ioctl_result = change_vlan_rule(uint_param, uint_value);
		break;

	case MTK_ESW_IOCTL_STORM_BROADCAST:  /* used by rc */
		if (copy_from_user(&uint_value, (int __user *)arg, sizeof(int))) {
			ioctl_result = -EFAULT;
			break;
		}
		ioctl_result = change_storm_control_broadcast(uint_value);
		break;

	case MTK_ESW_IOCTL_JUMBO_FRAMES: /* used by rc */
		if (copy_from_user(&uint_value, (int __user *)arg, sizeof(int))) {
			ioctl_result = -EFAULT;
			break;
		}
		ioctl_result = change_jumbo_frames_accept(uint_value);
		break;

	case MTK_ESW_IOCTL_IGMP_SNOOPING: /* used by rc */
		if (copy_from_user(&uint_value, (int __user *)arg, sizeof(int))) {
			ioctl_result = -EFAULT;
			break;
		}
		ioctl_result = change_igmp_snooping_control(uint_value);
		break;

	case MTK_ESW_IOCTL_IGMP_STATIC_PORTS: /* used by rc */
		if (copy_from_user(&uint_value, (int __user *)arg, sizeof(int))) {
			ioctl_result = -EFAULT;
			break;
		}
		ioctl_result = change_igmp_static_ports(uint_value);
		break;

	case MTK_ESW_IOCTL_LED_MODE: /* used by rc */
		if (copy_from_user(&uint_value, (int __user *)arg, sizeof(int))) {
			ioctl_result = -EFAULT;
			break;
		}
		ioctl_result = change_led_mode(uint_value);
		break;

	case MTK_ESW_IOCTL_SPEED_PORT: /* used by rc */
		if (copy_from_user(&uint_value, (int __user *)arg, sizeof(int))) {
			ioctl_result = -EFAULT;
			break;
		}
		ioctl_result = change_port_link_mode_uapi(uint_param, uint_value);
		break;

	default:
		ioctl_result = -ENOIOCTLCMD;
	}

	mutex_unlock(&esw_access_mutex);

	return ioctl_result;
}

////////////////////////////////////////////////////////////////////////////////////

static int mtk_esw_open(struct inode *inode, struct file *file)
{
	try_module_get(THIS_MODULE);
	return 0;
}

////////////////////////////////////////////////////////////////////////////////////

static int mtk_esw_release(struct inode *inode, struct file *file)
{
	module_put(THIS_MODULE);
	return 0;
}

////////////////////////////////////////////////////////////////////////////////////

static const struct file_operations mtk_esw_fops =
{
	.owner		= THIS_MODULE,
	.unlocked_ioctl	= mtk_esw_ioctl,
	.open		= mtk_esw_open,
	.release	= mtk_esw_release,
};

////////////////////////////////////////////////////////////////////////////////////

int esw_ioctl_init(void)
{
	int r;

	fill_bridge_members();

	r = register_chrdev(MTK_ESW_DEVMAJOR, MTK_ESW_DEVNAME, &mtk_esw_fops);
	if (r < 0) {
		printk(KERN_ERR MTK_ESW_DEVNAME ": unable to register character device\n");
		mutex_lock(&esw_access_mutex);
		g_bwan_member_initialized = 0;
		mutex_unlock(&esw_access_mutex);
		return r;
	}

	esw_link_status_hook = esw_link_status_changed_state;

#if defined (CONFIG_RAETH_ESW_IGMP_SNOOP_SW)
	igmp_sn_init();
#endif

	return 0;
}

////////////////////////////////////////////////////////////////////////////////////

void esw_ioctl_uninit(void)
{
	esw_link_status_hook = NULL;
	mutex_lock(&esw_access_mutex);
	g_bwan_member_initialized = 0;
	/* A platform unbind keeps this module's static state alive. */
	atomic_set(&g_switch_allow_irq, 0);
	atomic_set(&g_switch_inited, 0);
	mutex_unlock(&esw_access_mutex);

#if defined (CONFIG_RAETH_ESW_IGMP_SNOOP_SW)
	igmp_sn_uninit();
#endif

	unregister_chrdev(MTK_ESW_DEVMAJOR, MTK_ESW_DEVNAME);
}

