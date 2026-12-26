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
#include <stdarg.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <unistd.h>
#include <signal.h>
#include <string.h>
#include <syslog.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <sys/ioctl.h>

#include <netinet/ip.h>
#include <netinet/tcp.h>

#include <net/if.h>
#include <net/if_arp.h>
#include <net/ethernet.h>

#include <linux/sockios.h>
#include <linux/if_vlan.h>
#include <linux/if_bridge.h>

#include <ifaddrs.h>

#include "nvram_linux.h"
#include "ap_mode_read_policy.h"
#include "usb_modem_wan_policy.h"
#include "netutils.h"
#include "netutils_errno_cleanup_policy.h"
#include "net_ipv6_prefix_policy.h"
#include "shutils.h"
#include "process_io_retry_policy.h"
#include "bridge_membership_policy.h"
#include "net_ifstats_policy.h"
#include "net_hwaddr_query_policy.h"
#include "interface_mtu_policy.h"
#include "interface_flags_policy.h"
#include "interface_irq_errno_policy.h"
#include "ifconfig_ipv4_policy.h"
#include "ifconfig_ioctl_policy.h"
#include "ifname_descriptor_policy.h"
#include "ipv6_service_type_policy.h"

static int
copy_ifname(char *dest, size_t dest_size, const char *ifname)
{
	size_t len;

	if (!dest || !ifname) {
		errno = EINVAL;
		return -1;
	}
	len = strnlen(ifname, IFNAMSIZ);
	if (len == 0 || len >= IFNAMSIZ || len >= dest_size) {
		errno = EINVAL;
		return -1;
	}
	memcpy(dest, ifname, len + 1);
	return 0;
}

static int
is_safe_path_component(const char *value)
{
	const unsigned char *p;

	if (!value || !*value || !strcmp(value, ".") || !strcmp(value, ".."))
		return 0;
	for (p = (const unsigned char *)value; *p; ++p) {
		if (*p < 0x20 || *p == 0x7f || *p == '/' || *p == '\\')
			return 0;
	}
	return 1;
}

static const struct ifname_desc_t {
	const char *ifname;
	const char *ifdesc;
	unsigned char is_dynamic;
	unsigned char is_ap_mode;
	unsigned char is_router_mode;
	unsigned char wan_no;
} ifname_descs[] = {
	/*IFNAME             IFDESC           DY AM RM WAN*/
	{ IFNAME_WAN,        IFDESC_WAN,       0, 0, 1, 1 },
#if defined(USE_SINGLE_MAC) && !defined(AP_MODE_LAN_TAGGED)
	{ IFNAME_LAN,        IFDESC_LAN,       0, 0, 1, 0 },
	{ IFNAME_MAC,        IFDESC_LAN,       0, 1, 0, 0 },
#else
	{ IFNAME_LAN,        IFDESC_LAN,       0, 0, 0, 0 },
#endif
#if defined(USE_RT3352_MII)
	{ IFNAME_2G_MAIN,    IFDESC_WLAN2_MII, 0, 0, 0, 0 },
#else
	{ IFNAME_2G_MAIN,    IFDESC_WLAN2_AP0, 0, 0, 0, 0 },
	{ IFNAME_2G_GUEST,   IFDESC_WLAN2_AP1, 0, 0, 0, 0 },
	{ IFNAME_2G_APCLI,   IFDESC_WLAN2_APC, 0, 0, 0, 2 },
	{ IFNAME_2G_WDS0,    IFDESC_WLAN2_WDS, 0, 0, 0, 0 },
#endif
#if BOARD_HAS_5G_RADIO
	{ IFNAME_5G_MAIN,    IFDESC_WLAN5_AP0, 0, 0, 0, 0 },
	{ IFNAME_5G_GUEST,   IFDESC_WLAN5_AP1, 0, 0, 0, 0 },
	{ IFNAME_5G_APCLI,   IFDESC_WLAN5_APC, 0, 0, 0, 2 },
	{ IFNAME_5G_WDS0,    IFDESC_WLAN5_WDS, 0, 0, 0, 0 },
#endif
#if defined(USE_USB_SUPPORT)
	{ IFNAME_RAS,        IFDESC_WWAN,      1, 0, 1, 3 },
	{ IFNAME_USBNET1,    IFDESC_WWAN,      1, 0, 1, 3 },
	{ IFNAME_USBNET2,    IFDESC_WWAN,      1, 0, 1, 3 },
#endif
	{ IFNAME_CLIENT_PPP, IFDESC_VPNC,      1, 0, 1, 0 },
	{ IFNAME_CLIENT_TAP, IFDESC_VPNC,      1, 0, 1, 0 },
	{ IFNAME_CLIENT_TUN, IFDESC_VPNC,      1, 0, 1, 0 },

	{ NULL, NULL, 0, 0, 0, 0 }
};

const char*
get_ifname_descriptor(const char* ifname, int ap_mode, int *ifindex, int *wan_no)
{
	int status;

	struct ifname_desc_t *ifd;

	status = ifname_descriptor_query_prepare(ifname, ifindex, wan_no);
	if (status != 0)
		return NULL;

	for (ifd = (struct ifname_desc_t *)&ifname_descs[0]; ifd->ifname; ifd++) {
		if (ap_mode && ifd->is_router_mode)
			continue;
		if (!ap_mode && ifd->is_ap_mode)
			continue;
		if (strcmp(ifname, ifd->ifname) == 0) {
			if (wan_no)
				*wan_no = (int)ifd->wan_no;
			if (ifd->is_dynamic)
				*ifindex = get_interface_index(ifname);
			else
				*ifindex = 0;
			return ifd->ifdesc;
		}
	}

	return NULL;
}

int is_usbnet_interface(const char *ifname)
{
	if (!ifname)
		return 0;
	if(!strncmp(ifname, "weth", 4))
		return 1;
	if(!strncmp(ifname, "wwan", 4))
		return 1;
	return 0;
}

static int
get_ifstats_counter_status(const char *ifname, const char *cnt_name,
                           uint64_t *cnt_val64)
{
	FILE *fp;
	char cnt_path[64];
	int path_status, status = 0;

	if (cnt_val64 == NULL) {
		errno = EINVAL;
		return EINVAL;
	}
	*cnt_val64 = 0;

	path_status = net_ifstats_build_path(cnt_path, sizeof(cnt_path), ifname, cnt_name);
	if (path_status != 0) {
		errno = path_status;
		return path_status;
	}

	errno = 0;
	fp = fopen(cnt_path, "r");
	if (fp == NULL) {
		status = errno > 0 ? errno : EIO;
		errno = status;
		return status;
	}

	status = net_ifstats_read_counter_stream(fp, cnt_val64);
	if (fclose(fp) != 0 && status == 0)
		status = errno > 0 ? errno : EIO;

	if (status != 0) {
		*cnt_val64 = 0;
		errno = status;
	}
	return status;
}

int
get_ifstats_bytes_status(const char *ifname,
                         uint64_t *rx_bytes, uint64_t *tx_bytes)
{
	int rx_status, tx_status, status;

	if (rx_bytes == NULL || tx_bytes == NULL || rx_bytes == tx_bytes) {
		if (rx_bytes != NULL)
			*rx_bytes = 0;
		if (tx_bytes != NULL)
			*tx_bytes = 0;
		errno = EINVAL;
		return EINVAL;
	}
	*rx_bytes = 0;
	*tx_bytes = 0;

	rx_status = get_ifstats_counter_status(ifname, "rx_bytes", rx_bytes);
	tx_status = get_ifstats_counter_status(ifname, "tx_bytes", tx_bytes);
	status = net_ifstats_pair_result(rx_status, tx_status, rx_bytes, tx_bytes);
	if (status != 0)
		errno = status;
	return status;
}

int
get_ifstats_counter_delta_status(uint64_t current, const char *baseline_text,
                                 uint64_t *delta)
{
	int status;

	errno = 0;
	status = net_ifstats_counter_delta(current, baseline_text, delta);
	if (status != 0)
		errno = status;
	return status;
}

uint64_t
get_ifstats_bytes_rx(const char *ifname)
{
	uint64_t value = 0;

	(void)get_ifstats_counter_status(ifname, "rx_bytes", &value);
	return value;
}

uint64_t
get_ifstats_bytes_tx(const char *ifname)
{
	uint64_t value = 0;

	(void)get_ifstats_counter_status(ifname, "tx_bytes", &value);
	return value;
}

static int
is_invalid_char_for_hostname(char c)
{
	int ret = 0;

	if (c < 0x20)
		ret = 1;
	else if (c >= 0x21 && c <= 0x2c)
		ret = 1;
	else if (c >= 0x2e && c <= 0x2f)
		ret = 1;
	else if (c >= 0x3a && c <= 0x40)
		ret = 1;
	else if (c >= 0x5b && c <= 0x5e)
		ret = 1;
	else if (c == 0x60)
		ret = 1;
	else if (c >= 0x7b)
		ret = 1;

	return ret;
}

int
is_valid_hostname(const char *hname)
{
	int len, i;

	if (!hname)
		return 0;
	len = strlen(hname);
	if (len < 1)
		return 0;

	for (i = 0; i < len; i++) {
		if (is_invalid_char_for_hostname(hname[i]))
			return 0;
	}

	return 1;
}

in_addr_t
inet_addr_safe(const char *cp)
{
	struct in_addr a;

	if (!cp)
		return INADDR_ANY;

	if (!inet_aton(cp, &a))
		return INADDR_ANY;
	else
		return a.s_addr;
}

int
is_valid_ipv4(const char *cp)
{
	return (inet_addr_safe(cp) != INADDR_ANY) ? 1 : 0;
}

int
is_man_wisp(const char *ifname)
{
	if (!ifname)
		return 0;
	if (strcmp(ifname, IFNAME_2G_APCLI) == 0
#if BOARD_HAS_5G_RADIO
	 || strcmp(ifname, IFNAME_5G_APCLI) == 0
#endif
	   )
		return 1;
	return 0;
}

int
get_ap_mode_status(int *is_ap_mode)
{
	char *route_mode = NULL;
	int api_result, saved_errno;

	if (!is_ap_mode)
		return EINVAL;

	errno = 0;
	api_result = nvram_get_checked("wan_route_x", &route_mode);
	saved_errno = errno;
	return rc_ap_mode_read_status(api_result, saved_errno, route_mode,
				      is_ap_mode);
}

int
get_ap_mode(void)
{
	int is_ap_mode = 0;
	int status;

	/*
	 * Legacy callers have no error channel. Unknown mode must never enable
	 * router-only actions, so conservatively fall back to AP/bridge mode.
	 */
	status = get_ap_mode_status(&is_ap_mode);
	return rc_ap_mode_read_legacy_fallback(status, is_ap_mode);
}

int
get_wan_proto(int unit)
{
	char tmp[32], prefix[16], *proto;

	snprintf(prefix, sizeof(prefix), "wan%d_", unit);
	proto = nvram_safe_get(strcat_r(prefix, "proto", tmp));

	if (strcmp(proto, "pppoe") == 0)
		return IPV4_WAN_PROTO_PPPOE;
	if (strcmp(proto, "pptp") == 0)
		return IPV4_WAN_PROTO_PPTP;
	if (strcmp(proto, "l2tp") == 0)
		return IPV4_WAN_PROTO_L2TP;
	if (strcmp(proto, "dhcp") == 0)
		return IPV4_WAN_PROTO_IPOE_DHCP;
	if (strcmp(proto, "static") == 0)
		return IPV4_WAN_PROTO_IPOE_STATIC;
	return -1;
}

char*
get_man_ifname(int unit)
{
	char tmp[32], prefix[16];

	snprintf(prefix, sizeof(prefix), "wan%d_", unit);
	return nvram_safe_get(strcat_r(prefix, "ifname", tmp));
}

int
get_usb_modem_wan_status(int unit, int *is_modem)
{
	char key[32], *value = NULL;
	int status, api_result, saved_errno, devnum = 0;

	if (!is_modem) {
		errno = EINVAL;
		return EINVAL;
	}
	*is_modem = 0;
	status = usb_modem_wan_format_nvram_key(unit, key, sizeof(key));
	if (status != 0) {
		errno = status;
		return status;
	}

	errno = 0;
	api_result = nvram_get_checked(key, &value);
	saved_errno = errno;
	status = usb_modem_wan_parse_devnum_status(
		api_result, saved_errno, value, &devnum);
	if (status != 0) {
		errno = status;
		return status;
	}

	*is_modem = (devnum != 0);
	return 0;
}

/* Compatibility wrapper: failed identity reads take the conservative
 * modem branch. Callers that can propagate errors must use the status API.
 */
int
get_usb_modem_wan(int unit)
{
	int is_modem = 0;
	int status;

	status = get_usb_modem_wan_status(unit, &is_modem);
	return usb_modem_wan_legacy_boolean(status, is_modem);
}

int
get_usb_modem_dev_wan_status(int unit, int devnum, int *is_selected)
{
	char key[32], *value = NULL;
	int status, api_result, saved_errno;

	if (!is_selected) {
		errno = EINVAL;
		return EINVAL;
	}
	*is_selected = 0;

	status = usb_modem_wan_format_nvram_key(unit, key, sizeof(key));
	if (status != 0) {
		errno = status;
		return status;
	}

	errno = 0;
	api_result = nvram_get_checked(key, &value);
	saved_errno = errno;
	status = usb_modem_wan_devnum_matches_status(
		api_result, saved_errno, value, devnum, is_selected);
	if (status != 0)
		errno = status;
	return status;
}

/* Legacy boolean wrapper. Callers that can report errors must use the
 * status-bearing API above so an unknown identity is not reported as absent.
 */
int
get_usb_modem_dev_wan(int unit, int devnum)
{
	int is_selected = 0;
	int status;

	status = get_usb_modem_dev_wan_status(unit, devnum, &is_selected);
	return status == 0 ? is_selected : 0;
}

static int
usb_modem_wan_set_temp_int(void *context, const char *name, int value)
{
	(void)context;
	return nvram_set_int_temp(name, value);
}

int
set_usb_modem_dev_wan(int unit, int devnum)
{
	int status;

	status = usb_modem_wan_publish_nvram(
		unit, devnum, usb_modem_wan_set_temp_int, NULL);
	if (status != 0)
		errno = status;
	return status;
}

int
get_wan_ether_link_cached(void)
{
	return (nvram_get_int("link_wan") == 1) ? 1 : 0;
}

int
get_internet_state_cached(void)
{
	return (nvram_get_int("link_internet") == 1) ? 1 : 0;
}

int
ifconfig(const char *ifname, int flags, const char *addr, const char *mask)
{
	int sockfd, ret = 0, saved_errno = 0;
	struct ifreq ifr;
	struct in_addr addr_in, mask_in;

	/* Open a socket to the kernel */
	/*
	 * Keep the legacy empty-string behavior (clear the address / skip mask),
	 * but reject malformed non-empty values before changing interface flags.
	 */
	if (addr && net_ifconfig_ipv4_input_validate(addr) != 0) {
		errno = EINVAL;
		return EINVAL;
	}
	if (mask && net_ifconfig_ipv4_input_validate(mask) != 0) {
		errno = EINVAL;
		return EINVAL;
	}

	if ((sockfd = socket(AF_INET, SOCK_RAW, IPPROTO_RAW)) < 0)
		return -1;

	/* Set interface name */
	memset(&ifr, 0, sizeof(ifr));
	if (copy_ifname(ifr.ifr_name, sizeof(ifr.ifr_name), ifname) < 0) {
		saved_errno = errno > 0 ? errno : EIO;
		close(sockfd);
		errno = netutils_errno_after_close(-1, saved_errno);
		return -1;
	}

	/* Get interface flags */
	errno = 0;
	if (ioctl(sockfd, SIOCGIFFLAGS, &ifr) < 0) {
		ret = netutils_ifconfig_ioctl_status(-1, errno);
		goto err;
	}

	/* Set interface flags */
	if (!flags)
		ifr.ifr_flags &= ~(IFF_UP);
	else
		ifr.ifr_flags |= flags;

	errno = 0;
	if (ioctl(sockfd, SIOCSIFFLAGS, &ifr) < 0) {
		ret = netutils_ifconfig_ioctl_status(-1, errno);
		goto err;
	}

	/* Set IP address */
	if (addr) {
		if (!inet_aton(addr, &addr_in))
			addr_in.s_addr = INADDR_ANY;
		sin_addr(&ifr.ifr_addr).s_addr = addr_in.s_addr;
		ifr.ifr_addr.sa_family = AF_INET;
		errno = 0;
		if (ioctl(sockfd, SIOCSIFADDR, &ifr) < 0) {
			ret = netutils_ifconfig_ioctl_status(-1, errno);
			goto err;
		}
	}

	/* Set IP netmask and broadcast */
	if (addr && mask) {
		if (!inet_aton(mask, &mask_in))
			mask_in.s_addr = INADDR_ANY;
		if (addr_in.s_addr != INADDR_ANY && mask_in.s_addr != INADDR_ANY) {
			sin_addr(&ifr.ifr_netmask).s_addr = mask_in.s_addr;
			ifr.ifr_netmask.sa_family = AF_INET;
			errno = 0;
			if (ioctl(sockfd, SIOCSIFNETMASK, &ifr) < 0) {
				ret = netutils_ifconfig_ioctl_status(-1, errno);
				goto err;
			}
			
			sin_addr(&ifr.ifr_broadaddr).s_addr = htonl((ntohl(addr_in.s_addr) & ntohl(mask_in.s_addr)) | ~(ntohl(mask_in.s_addr)));
			ifr.ifr_broadaddr.sa_family = AF_INET;
			errno = 0;
			if (ioctl(sockfd, SIOCSIFBRDADDR, &ifr) < 0) {
				ret = netutils_ifconfig_ioctl_status(-1, errno);
				goto err;
			}
		}
	}

err:
	if (ret != 0)
		saved_errno = ret > 0 ? ret : (errno > 0 ? errno : EIO);
	close(sockfd);
	if (ret != 0)
		errno = netutils_errno_status_after_close(ret, saved_errno);

	return ret;
}

int
is_interface_exist(const char *ifname)
{
	if (get_interface_flags(ifname) < 0)
		return 0;

	return 1;
}

int
is_interface_up(const char *ifname)
{
	int iflags = get_interface_flags(ifname);
	if (iflags < 0)
		return 0;

	if (iflags & IFF_UP)
		return 1;

	return 0;
}

int
get_interface_flags(const char *ifname)
{
	struct ifreq ifr;
	int sockfd, iflags, saved_errno = 0;

	if ((sockfd = socket(AF_INET, SOCK_RAW, IPPROTO_RAW)) < 0)
		return -1;

	memset(&ifr, 0, sizeof(ifr));
	if (copy_ifname(ifr.ifr_name, sizeof(ifr.ifr_name), ifname) < 0) {
		saved_errno = errno > 0 ? errno : EIO;
		close(sockfd);
		errno = netutils_errno_after_close(-1, saved_errno);
		return -1;
	}
	errno = 0;
	if (ioctl(sockfd, SIOCGIFFLAGS, &ifr) < 0) {
		saved_errno = interface_probe_ioctl_errno_status(-1, errno);
		iflags = -1;
	} else {
		/* ifr_flags is a signed short; preserve IFF_DYNAMIC (bit 15). */
		iflags = interface_flags_policy_value(ifr.ifr_flags);
	}

	close(sockfd);
	if (iflags == -1)
		errno = netutils_errno_after_close(iflags, saved_errno);

	return iflags;
}

int
get_interface_index(const char *ifname)
{
	struct ifreq ifr;
	int sockfd, ifindex, saved_errno = 0;

	if ((sockfd = socket(AF_INET, SOCK_RAW, IPPROTO_RAW)) < 0)
		return -1;

	memset(&ifr, 0, sizeof(ifr));
	if (copy_ifname(ifr.ifr_name, sizeof(ifr.ifr_name), ifname) < 0) {
		saved_errno = errno > 0 ? errno : EIO;
		close(sockfd);
		errno = saved_errno;
		return -1;
	}
	errno = 0;
	if (ioctl(sockfd, SIOCGIFINDEX, &ifr) < 0) {
		saved_errno = interface_probe_ioctl_errno_status(-1, errno);
		ifindex = -1;
	} else {
		ifindex = ifr.ifr_ifindex;
	}

	close(sockfd);
	if (ifindex < 0)
		errno = saved_errno;

	return ifindex;
}

int
get_interface_irq(const char *ifname)
{
	struct ifreq ifr;
	int sockfd, irq, saved_errno = 0;

	if ((sockfd = socket(AF_INET, SOCK_RAW, IPPROTO_RAW)) < 0)
		return -1;

	memset(&ifr, 0, sizeof(ifr));
	if (copy_ifname(ifr.ifr_name, sizeof(ifr.ifr_name), ifname) < 0) {
		saved_errno = errno;
		close(sockfd);
		errno = interface_irq_errno_after_close(-1, saved_errno);
		return -1;
	}
	errno = 0;
	if (ioctl(sockfd, SIOCGIFMAP, &ifr) < 0) {
		saved_errno = interface_probe_ioctl_errno_status(-1, errno);
		irq = -1;
	} else {
		irq = ifr.ifr_map.irq;
	}

	close(sockfd);
	if (irq < 0)
		errno = interface_irq_errno_after_close(irq, saved_errno);

	return irq;
}

int
get_interface_mtu(const char *ifname)
{
	int sockfd, ioctl_result, ioctl_status, saved_errno = 0;
	struct ifreq ifr;
	int imtu = 1500;

	if ((sockfd = socket(AF_INET, SOCK_RAW, IPPROTO_RAW)) < 0)
		return INADDR_ANY;

	memset(&ifr, 0, sizeof(ifr));
	if (copy_ifname(ifr.ifr_name, sizeof(ifr.ifr_name), ifname) < 0) {
		saved_errno = errno > 0 ? errno : EIO;
		close(sockfd);
		errno = netutils_errno_after_close(-1, saved_errno);
		return INADDR_ANY;
	}

	/* Get MTU. Keep the historical 1500-byte fallback, but expose failure. */
	errno = 0;
	ioctl_result = ioctl(sockfd, SIOCGIFMTU, &ifr);
	ioctl_status = interface_mtu_legacy_ioctl_status(ioctl_result, errno);
	if (ioctl_result == 0)
		imtu = ifr.ifr_mtu;

	close(sockfd);
	if (ioctl_status != 0)
		errno = ioctl_status;

	return imtu;
}

int
get_interface_mtu_status(const char *ifname, int *mtu)
{
	int sockfd, status = 0;
	struct ifreq ifr;

 	status = interface_mtu_query_prepare(ifname, mtu);
	if (status != 0)
		return status;
	sockfd = socket(AF_INET, SOCK_RAW, IPPROTO_RAW);
	if (sockfd < 0)
		return errno ? errno : EIO;
	memset(&ifr, 0, sizeof(ifr));
	if (copy_ifname(ifr.ifr_name, sizeof(ifr.ifr_name), ifname) < 0)
		status = errno ? errno : EINVAL;
	else {
		errno = 0;
		if (ioctl(sockfd, SIOCGIFMTU, &ifr) < 0)
			status = interface_probe_ioctl_errno_status(-1, errno);
	}
	if (close(sockfd) != 0 && status == 0)
		status = errno ? errno : EIO;
	if (status == 0)
		*mtu = ifr.ifr_mtu;
	return status;
}

int
set_interface_mtu(const char *ifname, int mtu)
{
	struct ifreq ifr;
	int sockfd, ret, saved_errno = 0;

	if ((sockfd = socket(AF_INET, SOCK_RAW, IPPROTO_RAW)) < 0)
		return -1;

	memset(&ifr, 0, sizeof(ifr));
	if (copy_ifname(ifr.ifr_name, sizeof(ifr.ifr_name), ifname) < 0) {
		saved_errno = errno;
		close(sockfd);
		errno = netutils_errno_after_close(-1, saved_errno);
		return -1;
	}
	ifr.ifr_mtu = mtu;

	errno = 0;
	ret = ioctl(sockfd, SIOCSIFMTU, &ifr);
	if (ret < 0)
		saved_errno = errno;

	close(sockfd);
	if (ret < 0)
		errno = netutils_errno_after_close(ret, saved_errno);

	return ret;
}

int
get_interface_hwaddr(const char *ifname, unsigned char mac[6])
{
	int status;

	status = get_interface_hwaddr_status(ifname, mac);
	if (status != 0) {
		errno = status;
		return -1;
	}
	return 0;
}

int
get_interface_hwaddr_status(const char *ifname, unsigned char mac[6])
{
	int sockfd, status = 0;
	struct ifreq ifr;

	status = net_hwaddr_query_prepare(ifname, mac);
	if (status != 0)
		return status;
	sockfd = socket(AF_INET, SOCK_RAW, IPPROTO_RAW);
	if (sockfd < 0)
		return errno ? errno : EIO;
	memset(&ifr, 0, sizeof(ifr));
	if (copy_ifname(ifr.ifr_name, sizeof(ifr.ifr_name), ifname) < 0)
		status = errno ? errno : EINVAL;
	else {
		errno = 0;
		if (ioctl(sockfd, SIOCGIFHWADDR, &ifr) < 0)
			status = interface_probe_ioctl_errno_status(-1, errno);
	}
	if (close(sockfd) != 0 && status == 0)
		status = errno ? errno : EIO;
	if (status == 0)
		memcpy(mac, ifr.ifr_hwaddr.sa_data, 6);
	return status;
}

int
set_interface_hwaddr(const char *ifname, const char *mac_str)
{
	struct ifreq ifr;
	int sockfd, ret, saved_errno = 0;

	if (!mac_str) {
		errno = EINVAL;
		return -1;
	}
	if ((sockfd = socket(AF_INET, SOCK_RAW, IPPROTO_RAW)) < 0)
		return -1;

	memset(&ifr, 0, sizeof(ifr));
	if (copy_ifname(ifr.ifr_name, sizeof(ifr.ifr_name), ifname) < 0) {
		saved_errno = errno;
		close(sockfd);
		errno = netutils_errno_after_close(-1, saved_errno);
		return -1;
	}
	ifr.ifr_hwaddr.sa_family = ARPHRD_ETHER;
	if (!ether_atoe(mac_str, (unsigned char *)ifr.ifr_hwaddr.sa_data)) {
		saved_errno = EINVAL;
		close(sockfd);
		errno = netutils_errno_after_close(-1, saved_errno);
		return -1;
	}

	errno = 0;
	ret = ioctl(sockfd, SIOCSIFHWADDR, &ifr);
	if (ret < 0)
		saved_errno = errno;

	close(sockfd);
	if (ret < 0)
		errno = netutils_errno_after_close(ret, saved_errno);

	return ret;
}

in_addr_t
get_interface_addr4(const char *ifname)
{
	int sockfd, saved_errno = 0;
	int lookup_error = 0;
	struct ifreq ifr;
	in_addr_t ipv4_addr = INADDR_ANY;

	if ((sockfd = socket(AF_INET, SOCK_RAW, IPPROTO_RAW)) < 0)
		return INADDR_ANY;

	memset(&ifr, 0, sizeof(ifr));
	if (copy_ifname(ifr.ifr_name, sizeof(ifr.ifr_name), ifname) < 0) {
		saved_errno = errno > 0 ? errno : EIO;
		close(sockfd);
		errno = netutils_errno_after_close(-1, saved_errno);
		return INADDR_ANY;
	}

	/* Get IPv4 address; retain ioctl/close failures across descriptor cleanup. */
	errno = 0;
	if (ioctl(sockfd, SIOCGIFADDR, &ifr) == 0) {
		struct sockaddr_in *ipv4_inaddr = (struct sockaddr_in *)&ifr.ifr_addr;
		if (ipv4_inaddr->sin_addr.s_addr != INADDR_ANY &&
		    ipv4_inaddr->sin_addr.s_addr != INADDR_NONE)
			ipv4_addr = ipv4_inaddr->sin_addr.s_addr;
	} else {
		lookup_error = interface_probe_ioctl_errno_status(-1, errno);
	}

	if (close(sockfd) != 0 && lookup_error == 0)
		lookup_error = errno ? errno : EIO;
	if (ipv4_addr == INADDR_ANY && lookup_error != 0)
		errno = lookup_error;

	return ipv4_addr;
}

int
set_interface_conf_int(const char *ver, const char *ifname, const char *param, int value)
{
	char conf_path[80];
	int path_len;

	if (!is_safe_path_component(ver) ||
	    !is_safe_path_component(ifname) ||
	    !is_safe_path_component(param)) {
		errno = EINVAL;
		return -1;
	}
	path_len = snprintf(conf_path, sizeof(conf_path), "/proc/sys/net/%s/conf/%s/%s", ver, ifname, param);
	if (path_len < 0) {
		errno = EIO;
		return -1;
	}
	if (path_len >= (int)sizeof(conf_path)) {
		errno = ENAMETOOLONG;
		return -1;
	}
	return fput_int(conf_path, value);
}

int
vconfig_add_if(const char *ifname, unsigned int vid)
{
	int sockfd, ret, saved_errno = 0;
	struct vlan_ioctl_args ifr;

	if (vid > 4095) {
		errno = EINVAL;
		return -1;
	}

	if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0)
		return -1;

	memset(&ifr, 0, sizeof(ifr));
	if (copy_ifname(ifr.device1, sizeof(ifr.device1), ifname) < 0) {
		saved_errno = errno;
		close(sockfd);
		errno = netutils_errno_after_close(-1, saved_errno);
		return -1;
	}
	ifr.cmd = ADD_VLAN_CMD;
	ifr.u.VID = vid;

	errno = 0;
	ret = ioctl(sockfd, SIOCSIFVLAN, &ifr);
	if (ret < 0)
		saved_errno = errno;

	close(sockfd);
	if (ret < 0)
		errno = netutils_errno_after_close(ret, saved_errno);

	return ret;
}

int
vconfig_egress_map(const char *vifname, int skb_prio, int qos_prio)
{
	int sockfd, ret, saved_errno = 0;
	struct vlan_ioctl_args ifr;

	if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0)
		return -1;

	memset(&ifr, 0, sizeof(ifr));
	if (copy_ifname(ifr.device1, sizeof(ifr.device1), vifname) < 0) {
		saved_errno = errno;
		close(sockfd);
		errno = netutils_errno_after_close(-1, saved_errno);
		return -1;
	}
	ifr.cmd = SET_VLAN_EGRESS_PRIORITY_CMD;
	ifr.u.skb_priority = skb_prio;
	ifr.vlan_qos = qos_prio;

	errno = 0;
	ret = ioctl(sockfd, SIOCSIFVLAN, &ifr);
	if (ret < 0)
		saved_errno = errno;

	close(sockfd);
	if (ret < 0)
		errno = netutils_errno_after_close(ret, saved_errno);

	return ret;
}

int
vconfig_del_if(const char *vifname)
{
	int sockfd, ret, saved_errno = 0;
	struct vlan_ioctl_args ifr;

	if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0)
		return -1;

	memset(&ifr, 0, sizeof(ifr));
	if (copy_ifname(ifr.device1, sizeof(ifr.device1), vifname) < 0) {
		saved_errno = errno;
		close(sockfd);
		errno = netutils_errno_after_close(-1, saved_errno);
		return -1;
	}
	ifr.cmd = DEL_VLAN_CMD;

	errno = 0;
	ret = ioctl(sockfd, SIOCSIFVLAN, &ifr);
	if (ret < 0)
		saved_errno = errno;

	close(sockfd);
	if (ret < 0)
		errno = netutils_errno_after_close(ret, saved_errno);

	return ret;
}

int
br_add_del_bridge(const char *brname, int is_add)
{
	int sockfd, ret, saved_errno = 0;
	char bridge_name[IFNAMSIZ];

	if (copy_ifname(bridge_name, sizeof(bridge_name), brname) < 0)
		return -1;
	if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0)
		return -1;

	errno = 0;
	ret = ioctl(sockfd, (is_add) ? SIOCBRADDBR : SIOCBRDELBR, bridge_name);
	saved_errno = ret < 0 ? (errno > 0 ? errno : EIO) : 0;

	close(sockfd);

	if (ret < 0)
		errno = netutils_errno_after_close(ret, saved_errno);
	return ret;
}

/*
 * Return 1 when the interface is already a port of this bridge, 0 when it is
 * not, and -1 when the kernel cannot provide a reliable membership snapshot.
 * Linux 4.4 caps BRCTL_GET_PORT_LIST at BR_MAX_PORTS (1024).
 */
static int
bridge_has_ifindex(int sockfd, const char *brname, int ifindex)
{
	struct ifreq bridge_ifr;
	int ifindices[BRIDGE_PORT_LIST_CAPACITY] = {0};
	unsigned long args[4] = {
		BRCTL_GET_PORT_LIST,
		(unsigned long)ifindices,
		BRIDGE_PORT_LIST_CAPACITY,
		0
	};

	memset(&bridge_ifr, 0, sizeof(bridge_ifr));
	if (copy_ifname(bridge_ifr.ifr_name, sizeof(bridge_ifr.ifr_name), brname) < 0) {
		if (errno <= 0)
			errno = EIO;
		return -1;
	}
	bridge_ifr.ifr_data = (char *)args;
	errno = 0;
	if (ioctl(sockfd, SIOCDEVPRIVATE, &bridge_ifr) < 0)
		return -1;

	return bridge_port_list_contains(ifindices, BRIDGE_PORT_LIST_CAPACITY, ifindex);
}

int
br_bridge_is_empty(const char *brname)
{
	struct ifreq bridge_ifr;
	int ifindices[BRIDGE_PORT_LIST_CAPACITY] = {0};
	unsigned long args[4] = {
		BRCTL_GET_PORT_LIST,
		(unsigned long)ifindices,
		BRIDGE_PORT_LIST_CAPACITY,
		0
	};
	int sockfd, ret, saved_errno = 0;

	memset(&bridge_ifr, 0, sizeof(bridge_ifr));
	if (copy_ifname(bridge_ifr.ifr_name, sizeof(bridge_ifr.ifr_name), brname) < 0) {
		if (errno <= 0)
			errno = EIO;
		return -1;
	}
	if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0)
		return -1;

	bridge_ifr.ifr_data = (char *)&args;
	errno = 0;
	ret = ioctl(sockfd, SIOCDEVPRIVATE, &bridge_ifr);
	saved_errno = ret < 0 ? (errno > 0 ? errno : EIO) : 0;
	close(sockfd);
	if (ret < 0) {
		errno = netutils_errno_after_close(ret, saved_errno);
		return -1;
	}

	return bridge_port_list_is_empty(ifindices, BRIDGE_PORT_LIST_CAPACITY);
}

static int
br_add_del_if_internal(const char *brname, const char *ifname, int is_add,
		       int *changed_out)
{
	int sockfd, ret, membership, saved_errno = 0;
	struct ifreq ifr;

	if (changed_out)
		*changed_out = 0;
	if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0)
		return -1;

	memset(&ifr, 0, sizeof(ifr));
	if (copy_ifname(ifr.ifr_name, sizeof(ifr.ifr_name), ifname) < 0) {
		saved_errno = errno > 0 ? errno : EIO;
		close(sockfd);
		errno = netutils_errno_after_close(-1, saved_errno);
		return -1;
	}
	errno = 0;
	ret = ioctl(sockfd, SIOCGIFINDEX, &ifr);
	if (ret < 0) {
		saved_errno = errno > 0 ? errno : EIO;
		close(sockfd);
		errno = saved_errno;
		return bridge_ifindex_lookup_status(ret, saved_errno);
	}

	if (copy_ifname(ifr.ifr_name, sizeof(ifr.ifr_name), brname) < 0) {
		saved_errno = errno > 0 ? errno : EIO;
		close(sockfd);
		errno = netutils_errno_after_close(-1, saved_errno);
		return -1;
	}

	/*
	 * Treat an already-satisfied request as success for both add and delete.
	 * A complete inventory is required: do not guess when the bridge query
	 * fails, and never detach a port from a different bridge.
	 */
	membership = bridge_has_ifindex(sockfd, brname, ifr.ifr_ifindex);
	if (membership < 0) {
		saved_errno = errno > 0 ? errno : EIO;
		close(sockfd);
		errno = netutils_errno_after_close(-1, saved_errno);
		return -1;
	}
	if (bridge_membership_request_satisfied(is_add, membership)) {
		close(sockfd);
		return 0;
	}

	errno = 0;
	ret = ioctl(sockfd, (is_add) ? SIOCBRADDIF : SIOCBRDELIF, &ifr);
	saved_errno = ret < 0 ? (errno > 0 ? errno : EIO) : 0;
	if (ret == 0 && changed_out)
		*changed_out = bridge_membership_operation_changed(is_add, membership, ret);
	if (ret < 0 && bridge_membership_race_is_idempotent(is_add, errno)) {
		/* A concurrent caller may have completed the same operation. */
		saved_errno = errno;
		membership = bridge_has_ifindex(sockfd, brname, ifr.ifr_ifindex);
		if (membership >= 0 &&
		    bridge_membership_request_satisfied(is_add, membership))
			ret = 0;
		else {
			saved_errno = bridge_membership_retry_errno(
				membership, saved_errno, errno);
			errno = saved_errno;
		}
	}

	close(sockfd);
	if (ret < 0)
		errno = netutils_errno_after_close(ret, saved_errno);

	return ret;
}

int
br_add_del_if(const char *brname, const char *ifname, int is_add)
{
	return br_add_del_if_internal(brname, ifname, is_add, NULL);
}

int
br_add_del_if_tracked(const char *brname, const char *ifname, int is_add,
		      int *changed_out)
{
	if (!changed_out) {
		errno = EINVAL;
		return -1;
	}
	return br_add_del_if_internal(brname, ifname, is_add, changed_out);
}

int
br_del_all_ifs(const char *brname, int do_if_down, int do_if_rem)
{
	struct ifreq ifr;
	int i, sockfd, ret, status = 0, saved_errno = 0;
	int operation_errno, membership_errno, membership;
	int ifindices[BRIDGE_PORT_LIST_CAPACITY] = {0};
	unsigned char detached[BRIDGE_PORT_LIST_CAPACITY] = {0};
	unsigned long args[4] = {
		BRCTL_GET_PORT_LIST,
		(unsigned long)ifindices,
		BRIDGE_PORT_LIST_CAPACITY,
		0
	};

	if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0)
		return -1;

	memset(&ifr, 0, sizeof(ifr));
	if (copy_ifname(ifr.ifr_name, sizeof(ifr.ifr_name), brname) < 0) {
		saved_errno = errno;
		close(sockfd);
		errno = netutils_errno_after_close(-1, saved_errno);
		return -1;
	}
	ifr.ifr_data = (char *)&args;
	errno = 0;
	if (ioctl(sockfd, SIOCDEVPRIVATE, &ifr) < 0) {
		saved_errno = errno > 0 ? errno : EIO;
		close(sockfd);
		errno = netutils_errno_after_close(-1, saved_errno);
		return -1;
	}

	for (i = 0; i < BRIDGE_PORT_LIST_CAPACITY; i++) {
		if (!ifindices[i])
			continue;
		ifr.ifr_data = NULL;
		ifr.ifr_ifindex = ifindices[i];
		errno = 0;
		ret = ioctl(sockfd, SIOCBRDELIF, &ifr);
		if (bridge_cleanup_detach_was_performed(ret))
			detached[i] = 1;
		if (ret < 0) {
			operation_errno = errno > 0 ? errno : EIO;
			/*
			 * Another teardown may detach this port after the snapshot.
			 * Linux 4.4 returns EINVAL for a stale ifindex; reconcile
			 * membership before deciding that teardown failed.
			 */
			if (bridge_membership_race_is_idempotent(0, operation_errno)) {
				errno = 0;
				membership = bridge_has_ifindex(sockfd, brname, ifindices[i]);
				membership_errno = errno > 0 ? errno : 0;
				if (membership == 0)
					ret = 0;
				else
					operation_errno = bridge_membership_retry_errno(
						membership, operation_errno, membership_errno);
			}
			if (ret < 0) {
				errno = operation_errno;
				if (status == 0)
					saved_errno = operation_errno;
			}
		}
		status = bridge_cleanup_status_update(status, ret);
		if (ret < 0)
			continue;
	}

	if (do_if_down || do_if_rem) {
		for (i = 0; i < BRIDGE_PORT_LIST_CAPACITY; i++) {
			if (!detached[i])
				continue;
			memset(&ifr, 0, sizeof(ifr));
			ifr.ifr_ifindex = ifindices[i];
			errno = 0;
			ret = ioctl(sockfd, SIOCGIFNAME, &ifr);
			if (ret < 0) {
				operation_errno = errno > 0 ? errno : EIO;
				if (bridge_cleanup_missing_interface_is_success(ret, operation_errno)) {
					errno = 0;
					continue;
				}
				if (status == 0)
					saved_errno = operation_errno;
				errno = operation_errno;
			}
			status = bridge_cleanup_status_update(status, ret);
			if (ret < 0)
				continue;
			if (do_if_down) {
				errno = 0;
				ret = ioctl(sockfd, SIOCGIFFLAGS, &ifr);
				if (ret < 0) {
					operation_errno = errno > 0 ? errno : EIO;
					if (bridge_cleanup_missing_interface_is_success(ret, operation_errno)) {
						errno = 0;
						continue;
					}
					if (status == 0)
						saved_errno = operation_errno;
					errno = operation_errno;
				}
				status = bridge_cleanup_status_update(status, ret);
				if (ret < 0)
					continue;
				if (bridge_cleanup_should_set_interface_down(
						do_if_down, (ifr.ifr_flags & IFF_UP) != 0)) {
					ifr.ifr_flags &= ~(IFF_UP);
					errno = 0;
					ret = ioctl(sockfd, SIOCSIFFLAGS, &ifr);
					if (ret < 0) {
						operation_errno = errno > 0 ? errno : EIO;
						if (bridge_cleanup_missing_interface_is_success(ret, operation_errno)) {
							errno = 0;
							continue;
						}
						if (status == 0)
							saved_errno = operation_errno;
						errno = operation_errno;
					}
					status = bridge_cleanup_status_update(status, ret);
					if (ret < 0)
						continue;
				}
			}
			if (bridge_cleanup_should_remove_vlan(do_if_rem, ifr.ifr_name, IFNAME_LAN)) {
				ret = vconfig_del_if(ifr.ifr_name);
				if (ret < 0) {
					operation_errno = errno > 0 ? errno : EIO;
					if (bridge_cleanup_missing_interface_is_success(ret, operation_errno)) {
						errno = 0;
						continue;
					}
					if (status == 0)
						saved_errno = operation_errno;
					errno = operation_errno;
				}
				status = bridge_cleanup_status_update(status, ret);
			}
		}
	}

	close(sockfd);
	if (status < 0)
		errno = netutils_errno_after_close(status, saved_errno);

	return status;
}

int
br_set_param_int(const char *brname, const char *param, int value)
{
	char bridge_path[80];
	int path_len;

	if (!is_safe_path_component(brname) || !is_safe_path_component(param)) {
		errno = EINVAL;
		return -1;
	}
	path_len = snprintf(bridge_path, sizeof(bridge_path), "/sys/class/net/%s/bridge/%s", brname, param);
	if (path_len < 0 || path_len >= (int)sizeof(bridge_path)) {
		errno = ENAMETOOLONG;
		return -1;
	}
	return fput_int(bridge_path, value);
}

int
br_set_stp(const char *brname, int stp_state)
{
	return br_set_param_int(brname, "stp_state", stp_state);
}

int
br_set_fd(const char *brname, int delay_sec)
{
	if (delay_sec < 0 || delay_sec > INT_MAX / 100) {
		errno = EINVAL;
		return -1;
	}
	return br_set_param_int(brname, "forward_delay", delay_sec * 100);
}

int
brport_set_param_int(const char *ifname, const char *param, int value)
{
	char brport_path[80];
	int path_len;

	if (!is_safe_path_component(ifname) || !is_safe_path_component(param)) {
		errno = EINVAL;
		return -1;
	}
	path_len = snprintf(brport_path, sizeof(brport_path), "/sys/class/net/%s/brport/%s", ifname, param);
	if (path_len < 0 || path_len >= (int)sizeof(brport_path)) {
		errno = ENAMETOOLONG;
		return -1;
	}
	return fput_int(brport_path, value);
}


static int
brport_get_param_int(const char *ifname, const char *param, int *value)
{
	char path[80], buffer[32], *end;
	int fd, status = 0;
	ssize_t bytes;
	long parsed;
	int path_len;

	if (!value) {
		errno = EINVAL;
		return -1;
	}
	*value = 0;
	if (!is_safe_path_component(ifname) ||
	    !is_safe_path_component(param)) {
		errno = EINVAL;
		return -1;
	}
	path_len = snprintf(path, sizeof(path),
			    "/sys/class/net/%s/brport/%s", ifname, param);
	if (path_len < 0 || path_len >= (int)sizeof(path)) {
		errno = ENAMETOOLONG;
		return -1;
	}
	fd = process_io_open_with_retry(path, O_RDONLY,
					 process_io_system_open, NULL);
	if (fd < 0)
		return -1;
	bytes = process_io_read(fd, buffer, sizeof(buffer) - 1);
	if (bytes < 0)
		status = errno ? errno : EIO;
	else if (bytes == 0 || bytes >= (ssize_t)(sizeof(buffer) - 1))
		status = EIO;
	if (close(fd) != 0 && status == 0)
		status = errno ? errno : EIO;
	if (status != 0) {
		errno = status;
		return -1;
	}

	buffer[bytes] = '\0';
	errno = 0;
	parsed = strtol(buffer, &end, 10);
	if (errno != 0 || end == buffer || parsed < INT_MIN || parsed > INT_MAX) {
		errno = EINVAL;
		return -1;
	}
	while (*end == ' ' || *end == '\t' || *end == '\r' || *end == '\n')
		++end;
	if (*end != '\0') {
		errno = EINVAL;
		return -1;
	}
	*value = (int)parsed;
	return 0;
}

static int
brport_m2u_set_param(const char *ifname, const char *param, int value)
{
	int status;

	errno = 0;
	status = brport_set_param_int(ifname, param, value);
	if (status == 0)
		return 0;
	if (status > 0)
		errno = status;
	else if (errno == 0)
		errno = EIO;
	return -1;
}

int
brport_set_m2u(const char *ifname, int m2u_on)
{
	static const bridge_port_m2u_ops_t ops = {
		brport_get_param_int, brport_m2u_set_param
	};
	int rollback_status = 0, rollback_errno = 0;
	int ret;

	ret = bridge_port_m2u_apply_with_ops(
		ifname, m2u_on ? 1 : 0, &ops,
		&rollback_status, &rollback_errno);
	if (ret != 0 && rollback_status != 0)
		syslog(LOG_ERR,
		       "bridge M2U rollback incomplete on %s (status=%d errno=%d; primary errno=%d)",
		       ifname ? ifname : "(null)", rollback_status,
		       rollback_errno, errno);
	return ret;
}

int get_ipv6_type_status(int *ipv6_type)
{
#if defined (USE_IPV6)
	static const char *const service_names[] = {
		"static", "dhcp6", "6in4", "6to4", "6rd"
	};
	char *service_value = NULL;
	int api_result, saved_errno;

	if (!ipv6_type)
		return EINVAL;
	*ipv6_type = IPV6_DISABLED;
	errno = 0;
	api_result = nvram_get_checked("ip6_service", &service_value);
	saved_errno = errno;
	return ipv6_service_type_parse_status(
		api_result, saved_errno, service_value, service_names,
		(unsigned int)(sizeof(service_names) / sizeof(service_names[0])),
		IPV6_DISABLED, IPV6_NATIVE_STATIC, ipv6_type);
#else
	if (!ipv6_type)
		return EINVAL;
	*ipv6_type = IPV6_DISABLED;
	return 0;
#endif
}

/* Legacy wrapper: state-changing code must use get_ipv6_type_status(). */
int get_ipv6_type(void)
{
	int ipv6_type = IPV6_DISABLED;
	int status = get_ipv6_type_status(&ipv6_type);

	if (status != 0) {
		errno = status;
		return IPV6_DISABLED;
	}
	return ipv6_type;
}

#if defined (USE_IPV6)
int is_valid_ipv6(const char *cp)
{
	struct in6_addr a6;

	if (!cp)
		return 0;

	if (inet_pton(AF_INET6, cp, &a6) != 1)
		return 0;

	return 1;
}

static int get_prefix6_len(struct sockaddr_in6 *mask6)
{
	if (!mask6)
		return -1;
	return net_ipv6_prefix_length(
		(const unsigned char *)&mask6->sin6_addr);
}

char *get_ifaddr6(const char *ifname, int linklocal, char *p_addr6s)
{
	char *ret = NULL;
	int prefix;
	struct ifaddrs *ifap, *ife;
	const struct sockaddr_in6 *addr6;

	if (!ifname || !p_addr6s)
		return NULL;
	if (getifaddrs(&ifap) < 0)
		return NULL;

	for (ife = ifap; ife; ife = ife->ifa_next)
	{
		if (strcmp(ifname, ife->ifa_name) != 0)
			continue;
		if (ife->ifa_addr == NULL || ife->ifa_netmask == NULL)
			continue;
		if (ife->ifa_addr->sa_family == AF_INET6)
		{
			addr6 = (const struct sockaddr_in6 *)ife->ifa_addr;
			if (IN6_IS_ADDR_LINKLOCAL(&addr6->sin6_addr) ^ linklocal)
				continue;
			if (inet_ntop(ife->ifa_addr->sa_family, &addr6->sin6_addr, p_addr6s, INET6_ADDRSTRLEN) != NULL) {
				prefix = get_prefix6_len((struct sockaddr_in6 *)ife->ifa_netmask);
				if (prefix > 0 && prefix < 128)
					sprintf(p_addr6s + strlen(p_addr6s), "/%d", prefix);
				ret = p_addr6s;
				break;
			}
		}
	}
	freeifaddrs(ifap);
	return ret;
}
#endif


