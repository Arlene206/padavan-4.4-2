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
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <sys/sysmacros.h>
#include <ctype.h>

#include "rc.h"
#include "switch_device_node_policy.h"
#include "switch.h"
#include "switch_status_policy.h"
#include "switch_cli_parse_policy.h"
#include "switch_mtk_esw_link_mode_policy.h"
#include "switch_mtk_esw_vlan_policy.h"
#include "inic_switch_backend_policy.h"

////////////////////////////////////////////////////////////////////////////////
// MIB COUNTERS
////////////////////////////////////////////////////////////////////////////////

#if defined (USE_MTK_GSW)
typedef struct esw_mib_counters_s
{
	uint64_t TxGoodOctets;
	uint32_t TxUcastFrames;
	uint32_t TxMcastFrames;
	uint32_t TxBcastFrames;
	uint32_t TxDropFrames;
	uint32_t TxPauseFrames;
	uint32_t TxCollisions;
	uint32_t TxCRCError;
	uint64_t RxGoodOctets;
	uint32_t RxUcastFrames;
	uint32_t RxMcastFrames;
	uint32_t RxBcastFrames;
	uint32_t RxDropFrames;
	uint32_t RxPauseFrames;
	uint32_t RxFilterFrames;
	uint32_t RxCRCError;
	uint32_t RxAligmentError;
} esw_mib_counters_t;
#elif defined (CONFIG_RALINK_MT7620)
typedef struct esw_mib_counters_s
{
	uint64_t TxGoodOctets;
	uint32_t TxGoodFrames;
	uint32_t TxBadOctets;
	uint32_t TxBadFrames;
	uint32_t TxDropFrames;
	uint64_t RxGoodOctets;
	uint32_t RxGoodFrames;
	uint32_t RxBadOctets;
	uint32_t RxBadFrames;
	uint32_t RxDropFramesFilter;
	uint32_t RxDropFramesErr;
} esw_mib_counters_t;
#else
#define ESW_RT3X5X
typedef struct esw_mib_counters_s
{
	uint32_t TxGoodFrames;
	uint32_t TxBadFrames;
	uint32_t RxGoodFrames;
	uint32_t RxBadFrames;
} esw_mib_counters_t;
#endif

////////////////////////////////////////////////////////////////////////////////
// IOCTL
////////////////////////////////////////////////////////////////////////////////

static int
mtk_esw_ioctl(unsigned int cmd, unsigned int par, unsigned int *value)
{
	int fd, retVal = 0;
	unsigned int ioctl_command;
	int pack_status;

	pack_status = switch_status_pack_ioctl_command(
		cmd, par, MTK_ESW_IOCTL_CMD_LENGTH_BITS, &ioctl_command);
	if (pack_status != 0) {
		errno = pack_status;
		return pack_status;
	}

	fd = open(MTK_ESW_DEVPATH, O_RDONLY);
	if (fd < 0)
	{
		perror(MTK_ESW_DEVPATH);
		return errno;
	}

	if (ioctl(fd, ioctl_command, value) < 0) {
		perror("ioctl");
		retVal = errno;
	}

	if (close(fd) < 0 && retVal == 0) {
		perror("close");
		retVal = errno;
	}

	return retVal;
}

////////////////////////////////////////////////////////////////////////////////
// ESW STATUS
////////////////////////////////////////////////////////////////////////////////

static const char *get_port_name(unsigned int port_id);

int phy_status_port_link(int port_id_uapi, unsigned int *p_link_on)
{
	if (!get_port_name((unsigned int)port_id_uapi))
		return -EINVAL;

	return mtk_esw_ioctl(MTK_ESW_IOCTL_STATUS_LINK_PORT, port_id_uapi, p_link_on);
}

int phy_status_port_link_wan_all(unsigned int *p_link_on)
{
	return mtk_esw_ioctl(MTK_ESW_IOCTL_STATUS_LINK_PORTS_WAN, 0, p_link_on);
}

int phy_status_port_link_lan_all(unsigned int *p_link_on)
{
	return mtk_esw_ioctl(MTK_ESW_IOCTL_STATUS_LINK_PORTS_LAN, 0, p_link_on);
}

int phy_status_port_link_changed(unsigned int *p_link_changed)
{
	return mtk_esw_ioctl(MTK_ESW_IOCTL_STATUS_LINK_CHANGED, 0, p_link_changed);
}

////////////////////////////////////////////////////////////////////////////////

int phy_status_port_speed(int port_id_uapi, unsigned int *p_speed_mode)
{
	if (!get_port_name((unsigned int)port_id_uapi))
		return -EINVAL;

	return mtk_esw_ioctl(MTK_ESW_IOCTL_STATUS_SPEED_PORT, port_id_uapi, p_speed_mode);
}

////////////////////////////////////////////////////////////////////////////////

int phy_set_link_port(int port_id_uapi, unsigned int link_mode, unsigned int flow_mode)
{
	unsigned int port_control;

	if (!get_port_name((unsigned int)port_id_uapi))
		return -EINVAL;

	/* Validate before the flow-mode shift can truncate high bits. */
	if (!switch_mtk_esw_link_mode_args_are_valid(link_mode, flow_mode))
		return -EINVAL;

	port_control = (flow_mode << 8) | link_mode;
	return mtk_esw_ioctl(MTK_ESW_IOCTL_SPEED_PORT, port_id_uapi, &port_control);
}

////////////////////////////////////////////////////////////////////////////////

int phy_status_port_bytes(int port_id_uapi, uint64_t *rx, uint64_t *tx)
{
	port_bytes_t pb;
	int ioctl_result;

	if (!rx || !tx)
		return -EINVAL;
	if (!get_port_name((unsigned int)port_id_uapi))
		return -EINVAL;

	memset(&pb, 0, sizeof(pb));
	ioctl_result = mtk_esw_ioctl(MTK_ESW_IOCTL_STATUS_BYTES_PORT, port_id_uapi, (unsigned int *)&pb);

	return switch_status_publish_port_bytes(ioctl_result, pb.RX, pb.TX, rx, tx);
}

////////////////////////////////////////////////////////////////////////////////

inline int phy_storm_unicast_unknown(unsigned int storm_rate_mbps)
{
	// N.A.
	return 0;
}

inline int phy_storm_multicast_unknown(unsigned int storm_rate_mbps)
{
	// N.A.
	return 0;
}

inline int phy_storm_multicast(unsigned int storm_rate_mbps)
{
	// N.A.
	return 0;
}

int phy_storm_broadcast(unsigned int storm_rate_mbps)
{
	return mtk_esw_ioctl(MTK_ESW_IOCTL_STORM_BROADCAST, 0, &storm_rate_mbps);
}

////////////////////////////////////////////////////////////////////////////////

int phy_led_mode_green(unsigned int led_green)
{
	return mtk_esw_ioctl(MTK_ESW_IOCTL_LED_MODE, 0, &led_green);
}

inline int phy_led_mode_yellow(unsigned int led_yellow)
{
	// N.A.
	return 0;
}

////////////////////////////////////////////////////////////////////////////////

inline int phy_green_ethernet(unsigned int green_ethernet_on)
{
	// N.A.
	return 0;
}

int phy_eee_lpi(unsigned int eee_lpi_on)
{
	return 0;
}

int phy_jumbo_frames(unsigned int jumbo_frames_on)
{
	return mtk_esw_ioctl(MTK_ESW_IOCTL_JUMBO_FRAMES, 0, &jumbo_frames_on);
}

int phy_igmp_static_port(int static_port)
{
	unsigned int ports_mask = 0;
	int status;

	status = switch_status_igmp_static_port_mask(static_port, 5U,
						     &ports_mask);
	if (status != 0) {
		errno = status;
		return status;
	}

	return mtk_esw_ioctl(MTK_ESW_IOCTL_IGMP_STATIC_PORTS, 0, &ports_mask);
}

int phy_igmp_snooping(unsigned int igmp_snooping_on)
{
	return mtk_esw_ioctl(MTK_ESW_IOCTL_IGMP_SNOOPING, 0, &igmp_snooping_on);
}

////////////////////////////////////////////////////////////////////////////////

int phy_ports_power(int power_on)
{
	unsigned int ports_mask = (SWAPI_PORTMASK_LAN1 |
				   SWAPI_PORTMASK_LAN2 |
				   SWAPI_PORTMASK_LAN3 |
				   SWAPI_PORTMASK_LAN4 |
				   SWAPI_PORTMASK_LAN5 |
				   SWAPI_PORTMASK_WAN);
	return mtk_esw_ioctl(MTK_ESW_IOCTL_PORTS_POWER, power_on, &ports_mask);
}

int phy_ports_wan_power(int power_on)
{
	unsigned int ports_wan = 1;
	return mtk_esw_ioctl(MTK_ESW_IOCTL_PORTS_WAN_LAN_POWER, power_on, &ports_wan);
}

int phy_ports_lan_power(int power_on)
{
	unsigned int ports_wan = 0;
	return mtk_esw_ioctl(MTK_ESW_IOCTL_PORTS_WAN_LAN_POWER, power_on, &ports_wan);
}

////////////////////////////////////////////////////////////////////////////////

int phy_bridge_mode(unsigned int bridge_mode, int isolated_mode)
{
	return mtk_esw_ioctl(MTK_ESW_IOCTL_BRIDGE_MODE, isolated_mode, &bridge_mode);
}

inline int phy_isolate_inic(unsigned int inic_isolated)
{
	(void)inic_isolated;
	return inic_switch_backend_unsupported();
}

inline int phy_disable_inic(unsigned int inic_disabled)
{
	(void)inic_disabled;
	return inic_switch_backend_unsupported();
}

int phy_clear_mac_table(void)
{
	unsigned int unused = 0;
	return mtk_esw_ioctl(MTK_ESW_IOCTL_MAC_TABLE_CLEAR, 0, &unused);
}

int phy_vlan_reset_table(void)
{
	unsigned int unused = 0;
	return mtk_esw_ioctl(MTK_ESW_IOCTL_VLAN_RESET_TABLE, 0, &unused);
}

int phy_vlan_pvid_wan_get(void)
{
	unsigned int pvid = 2;
	int ioctl_result;

	ioctl_result = mtk_esw_ioctl(MTK_ESW_IOCTL_VLAN_PVID_WAN_GET, 0, &pvid);
	return switch_status_read_vlan_pvid(ioctl_result, pvid);
}

int phy_vlan_accept_port_mode(int accept_mode, unsigned int port_pask)
{
	return mtk_esw_ioctl(MTK_ESW_IOCTL_VLAN_ACCEPT_PORT_MODE, accept_mode, &port_pask);
}

int phy_vlan_create_port_vid(int pvid, int priority, unsigned int member, unsigned int untag, int fid)
{
	unsigned int vlan4k_info;
	unsigned int vlan4k_mask;

	if (!switch_mtk_esw_vlan_port_vid_args_are_valid(
		    pvid, priority, member, untag, fid, SWAPI_PORTMASK_VALID))
		return -EINVAL;

	vlan4k_info = (((unsigned int)fid << 16) |
		       ((unsigned int)priority << 12) | (unsigned int)pvid);
	vlan4k_mask = (untag << 16) | member;

	return mtk_esw_ioctl(MTK_ESW_IOCTL_VLAN_CREATE_PORT_VID, vlan4k_info, &vlan4k_mask);
}

int phy_vlan_create_entry(int vid, unsigned int member, unsigned int untag, int fid)
{
	unsigned int vlan4k_info;
	unsigned int vlan4k_mask;

	if (!switch_mtk_esw_vlan_entry_args_are_valid(
		    vid, member, untag, fid, SWAPI_PORTMASK_VALID))
		return -EINVAL;

	vlan4k_info = (((unsigned int)fid << 16) | (unsigned int)vid);
	vlan4k_mask = (untag << 16) | member;

	return mtk_esw_ioctl(MTK_ESW_IOCTL_VLAN_CREATE_ENTRY, vlan4k_info, &vlan4k_mask);
}

int phy_vlan_rule_set(unsigned int rule_id, int vid, int priority, int tagged)
{
	unsigned int vlan_rule;

	if (!switch_mtk_esw_vlan_rule_args_are_valid(
		    rule_id, vid, priority, tagged, SWAPI_VLAN_RULE_NUM))
		return -EINVAL;

	vlan_rule = (((unsigned int)tagged << 24) |
		     ((unsigned int)priority << 16) | (unsigned int)vid);

	return mtk_esw_ioctl(MTK_ESW_IOCTL_VLAN_RULE_SET, rule_id, &vlan_rule);
}

////////////////////////////////////////////////////////////////////////////////
// STATUS
////////////////////////////////////////////////////////////////////////////////

static int show_usage(char *cmd)
{
	printf("Usage: %s COMMAND [ARG1] [ARG2]\n"
	" COMMAND:\n"
	"   10 [PORT]        Show port link status\n"
	"   11               Show WAN ports link status\n"
	"   12               Show LAN ports link status\n"
	"\n"
	"   20 [PORT]        Show port speed status\n"
	"\n"
	"   30 [PORT]        Show port MIB counters\n"
	"   38               Reset all ports MIB counters\n"
	"\n"
	"   40 [0x25252525]  Full reset and reinit switch\n"
	"   41 [MASK] [0|1]  Set power off/on for ports mask\n"
	"   42 [W|L]  [0|1]  Set power off/on for WAN or LAN ports\n"
	"   43               Clear switch L2 MAC table\n"
	"\n"
	"   50 [0..8] [0..3] Config WAN bridge mode and isolation\n"
#if defined (USE_MTK_GSW)
	"   55 [MASK] [PORT] Override port matrix mask\n"
#endif
	"\n"
	"   60               Reset VLAN table and init VLAN1\n"
	"   61               Show untagged WAN PVID\n"
	"   62 [MASK] [0..2] Set VLAN accept mode for ports mask\n"
	"   63 [MASK] [DATA] Create port-based VLAN entry\n"
	"   64 [MASK] [DATA] Create VLAN entry\n"
	"\n"
	"   73 [0..1000]     Set Broadcast storm rate limit for all PHY ports\n"
#if !defined (ESW_RT3X5X)
	"   75 [1|0]         Set Jumbo Frames accept on/off\n"
#endif
	"   77 [1|0]         Set 802.3az EEE on/off\n"
	"\n"
	"   78 [1|0]         Set IGMP/MLD snooping on/off\n"
	"   79 [MASK]        Set IGMP/MLD static ports mask\n"
	"\n"
	"   80 [7,11]        Set EPHY LED action\n"
	"\n"
	"   90 [MODE] [PORT] Set port link mode (fc|link)\n"
	, cmd);

	return 1;
}

static const char *get_port_name(unsigned int port_id)
{
	static const unsigned int supported_ports[] = {
		SWAPI_PORT_WAN,
		SWAPI_PORT_LAN1,
		SWAPI_PORT_LAN2,
		SWAPI_PORT_LAN3,
		SWAPI_PORT_LAN4,
		SWAPI_PORT_LAN5,
		SWAPI_PORT_CPU_LAN,
		SWAPI_PORT_CPU_WAN
	};

	if (!switch_status_port_id_is_supported(
		    port_id, supported_ports,
		    sizeof(supported_ports) / sizeof(supported_ports[0])))
		return NULL;

	switch (port_id)
	{
	case SWAPI_PORT_WAN:
		return "WAN";
	case SWAPI_PORT_LAN1:
		return "LAN1";
	case SWAPI_PORT_LAN2:
		return "LAN2";
	case SWAPI_PORT_LAN3:
		return "LAN3";
	case SWAPI_PORT_LAN4:
		return "LAN4";
	case SWAPI_PORT_LAN5:
		return "LAN5";
	case SWAPI_PORT_CPU_LAN:
		return "CPU LAN";
	case SWAPI_PORT_CPU_WAN:
		return "CPU WAN";
	}

	return NULL;
}

static int show_status_link(unsigned int cmd, unsigned int port_id)
{
	int retVal;
	unsigned int link_value = 0;
	const char *portname = NULL;

	switch (cmd)
	{
	case MTK_ESW_IOCTL_STATUS_LINK_PORT:
		portname = get_port_name(port_id);
		if (!portname)
			return -EINVAL;
		break;
	case MTK_ESW_IOCTL_STATUS_LINK_PORTS_WAN:
		portname = "WAN ports";
		break;
	case MTK_ESW_IOCTL_STATUS_LINK_PORTS_LAN:
		portname = "LAN ports";
		break;
	default:
		return -EINVAL;
	}

	/* Never send an unrecognized port ID to the switch driver. */
	retVal = mtk_esw_ioctl(cmd, port_id, &link_value);
	if (retVal != 0)
		return retVal;

	printf("%s link state: %u\n", portname, link_value);

	return retVal;
}

static int show_status_speed(unsigned int port_id)
{
	int retVal;
	unsigned int link_value = 0;
	const char *portname;
	char linkstate[32];

	portname = get_port_name(port_id);
	if (!portname)
		return -EINVAL;

	retVal = mtk_esw_ioctl(MTK_ESW_IOCTL_STATUS_SPEED_PORT, port_id, &link_value);
	if (retVal != 0)
		return retVal;

	if ((link_value >> 16) & 0x01) {
		int lspeed;
		const char *text_fc = "";
		const char *text_dup = "HD";
		const char *text_eee = "";
		
		switch (link_value & 0x03)
		{
		case 3:
		case 2:
			lspeed = 1000;
			break;
		case 1:
			lspeed = 100;
			break;
		default:
			lspeed = 10;
			break;
		}
		
		if ((link_value >> 8) & 0x01) {
			unsigned int link_fc = (link_value >> 9) & 0x03;
			if (link_fc)
				text_fc = ", FC";
			text_dup = "FD";
		}
		
		if ((link_value >> 11) & 0x03)
			text_eee = ", EEE";
		
		/* 1000FD, FC, EEE */
		snprintf(linkstate, sizeof(linkstate), "%d%s%s%s", lspeed, text_dup, text_fc, text_eee);
	} else
		strcpy(linkstate, "NO");

	printf("%s link: %s\n", portname, linkstate);

	return retVal;
}

static int show_mib_counters(unsigned int port_id)
{
	int retVal;
	esw_mib_counters_t mibc;
	const char *portname;

	portname = get_port_name(port_id);
	if (!portname)
		return -EINVAL;

	memset(&mibc, 0, sizeof(esw_mib_counters_t));
	retVal = mtk_esw_ioctl(MTK_ESW_IOCTL_STATUS_MIB_PORT, port_id, (unsigned int *)&mibc);
	if (retVal != 0)
		return retVal;

#if defined (USE_MTK_GSW)
		printf("%s MIB counters:\n"
			"  TxGoodOctets: %llu\n"
			"  TxUcastFrames: %u\n"
			"  TxMcastFrames: %u\n"
			"  TxBcastFrames: %u\n"
			"  TxDropFrames: %u\n"
			"  TxPauseFrames: %u\n"
			"  TxCollisions: %u\n"
			"  TxCRCError: %u\n"
			"  RxGoodOctets: %llu\n"
			"  RxUcastFrames: %u\n"
			"  RxMcastFrames: %u\n"
			"  RxBcastFrames: %u\n"
			"  RxDropFrames: %u\n"
			"  RxPauseFrames: %u\n"
			"  RxFilterFrames: %u\n"
			"  RxCRCError: %u\n"
			"  RxAligmentError: %u\n"
			,
			portname,
			mibc.TxGoodOctets,
			mibc.TxUcastFrames,
			mibc.TxMcastFrames,
			mibc.TxBcastFrames,
			mibc.TxDropFrames,
			mibc.TxPauseFrames,
			mibc.TxCollisions,
			mibc.TxCRCError,
			mibc.RxGoodOctets,
			mibc.RxUcastFrames,
			mibc.RxMcastFrames,
			mibc.RxBcastFrames,
			mibc.RxDropFrames,
			mibc.RxPauseFrames,
			mibc.RxFilterFrames,
			mibc.RxCRCError,
			mibc.RxAligmentError
			);
#elif !defined (ESW_RT3X5X)
		printf("%s MIB counters:\n"
			"  TxGoodOctets: %llu\n"
			"  TxGoodFrames: %u\n"
			"  TxBadOctets: %u\n"
			"  TxBadFrames: %u\n"
			"  TxDropFrames: %u\n"
			"  RxGoodOctets: %llu\n"
			"  RxGoodFrames: %u\n"
			"  RxBadOctets: %u\n"
			"  RxBadFrames: %u\n"
			"  RxDropFramesFilter: %u\n"
			"  RxDropFramesErr: %u\n"
			,
			portname,
			mibc.TxGoodOctets,
			mibc.TxGoodFrames,
			mibc.TxBadOctets,
			mibc.TxBadFrames,
			mibc.TxDropFrames,
			mibc.RxGoodOctets,
			mibc.RxGoodFrames,
			mibc.RxBadOctets,
			mibc.RxBadFrames,
			mibc.RxDropFramesFilter,
			mibc.RxDropFramesErr
			);
#else
		printf("%s MIB counters:\n"
			"  TxGoodFrames: %u\n"
			"  TxBadFrames: %u\n"
			"  RxGoodFrames: %u\n"
			"  RxBadFrames: %u\n"
			,
			portname,
			mibc.TxGoodFrames,
			mibc.TxBadFrames,
			mibc.RxGoodFrames,
			mibc.RxBadFrames
			);
#endif

	return retVal;
}

static int show_vlan_pvid_wan(void)
{
	int retVal;
	unsigned int arg = 2;

	retVal = mtk_esw_ioctl(MTK_ESW_IOCTL_VLAN_PVID_WAN_GET, 0, &arg);
	if (retVal != 0)
		return retVal;

	printf("%u\n", arg);

	return 0;
}

////////////////////////////////////////////////////////////////////////////////
// MTK_ESW PROCESS
////////////////////////////////////////////////////////////////////////////////

int mtk_esw_node(void){
	return rc_switch_device_node_ensure(MTK_ESW_DEVPATH, S_IFCHR | 0600, makedev(MTK_ESW_DEVMAJOR, 0));
}

int
mtk_esw_node_status(void)
{
	return rc_switch_device_node_ensure(MTK_ESW_DEVPATH, S_IFCHR | 0600, makedev(MTK_ESW_DEVMAJOR, 0));
}

static int
mtk_esw_command_uses_packed_argument(unsigned int cmd)
{
	switch (cmd)
	{
	case MTK_ESW_IOCTL_STATUS_LINK_PORT:
	case MTK_ESW_IOCTL_STATUS_LINK_PORTS_WAN:
	case MTK_ESW_IOCTL_STATUS_LINK_PORTS_LAN:
	case MTK_ESW_IOCTL_STATUS_SPEED_PORT:
	case MTK_ESW_IOCTL_STATUS_MIB_PORT:
		return 1;
	default:
		return 0;
	}
}

int mtk_esw_main(int argc, char **argv)
{
	unsigned int cmd, par = 0, arg = 0;

	if (argc < 2 || argc > 4)
		return show_usage(argv[0]);

	if (switch_cli_parse_ioctl_command(argv[1], MTK_ESW_IOCTL_CMD_LENGTH_BITS, &cmd) != 0)
		return show_usage(argv[0]);

	if (argc > 2) {
		if (mtk_esw_command_uses_packed_argument(cmd)) {
			if (switch_cli_parse_ioctl_parameter(argv[2], MTK_ESW_IOCTL_CMD_LENGTH_BITS, 1, &arg) != 0)
				return show_usage(argv[0]);
		} else if (switch_cli_parse_uint(argv[2], 1, &arg) != 0)
			return show_usage(argv[0]);
	}
	if (argc > 3 && switch_cli_parse_ioctl_parameter(argv[3], MTK_ESW_IOCTL_CMD_LENGTH_BITS, 1, &par) != 0)
		return show_usage(argv[0]);

	switch (cmd)
	{
	case MTK_ESW_IOCTL_STATUS_BYTES_PORT:
		return 1;
	
	case MTK_ESW_IOCTL_STATUS_LINK_PORT:
	case MTK_ESW_IOCTL_STATUS_LINK_PORTS_WAN:
	case MTK_ESW_IOCTL_STATUS_LINK_PORTS_LAN:
		return show_status_link(cmd, arg);
	
	case MTK_ESW_IOCTL_STATUS_SPEED_PORT:
		return show_status_speed(arg);
	
	case MTK_ESW_IOCTL_STATUS_MIB_PORT:
		return show_mib_counters(arg);
	
	case MTK_ESW_IOCTL_VLAN_PVID_WAN_GET:
		return show_vlan_pvid_wan();
	}

	return mtk_esw_ioctl(cmd, par, &arg);
}

