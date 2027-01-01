#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <unistd.h>
#include <signal.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/if_ether.h>
#include <linux/if_packet.h>
#include <net/if.h>
#include <net/if_arp.h>
#include <netdb.h>
#include <stdint.h>
#include <ibox.h>

#include <shutils.h>
#include <netutils.h>
#include <nvram_linux.h>
#include <bin_sem_asus.h>

#include "networkmap.h"
#include "networkmap_packet_buffer_policy.h"
#include "networkmap_lease_file_policy.h"
#include "networkmap_signal_policy.h"
#include "networkmap_arp_policy.h"
#include "networkmap_arp_nvram_snapshot_policy.h"
#include "networkmap_output_file_policy.h"
#include "networkmap_pid_file_policy.h"

#define MAX_SUBNET_SCAN		(24) /* 23..24 */
#define NUM_CLIENTS_SCAN	(1U << (32U - MAX_SUBNET_SCAN))
#define MAX_CLIENT_ITEMS	4096

static NET_CLIENT_LIST net_clients;
static unsigned char my_hwaddr[8];
static struct in_addr my_ipaddr;
static struct in_addr my_ipmask;

unsigned int scan_now = 0;
static unsigned int scan_max = NUM_CLIENTS_SCAN - 1;
static unsigned int scan_net = 0xC0A80A00;
static uint32_t scan_rfc3021_peer;
static int scan_rfc3021_peer_valid;
static volatile int scan_block = 0;
static int networkmap_fullscan = 1;
static volatile sig_atomic_t daemon_exit = 0;
static volatile sig_atomic_t networkmap_refresh_requested = 0;
static int networkmap_snapshot_update_pending = 0;
static struct networkmap_pid_file_identity networkmap_pid_identity;

/******** Build ARP Socket Function *********/
static int arp_sockfd = -1;
static struct sockaddr_ll src_sockll, dst_sockll;

static int
iface_get_id(int fd, const char *device)
{
	struct ifreq ifr;
	size_t device_length;
	int saved_errno;

	if (!networkmap_arp_interface_name_is_valid(device,
					     sizeof(ifr.ifr_name))) {
		errno = EINVAL;
		return -1;
	}
	device_length = strlen(device);
	memset(&ifr, 0, sizeof(ifr));
	memcpy(ifr.ifr_name, device, device_length + 1U);

	if (ioctl(fd, SIOCGIFINDEX, &ifr) == -1) {
		saved_errno = errno ? errno : EIO;
		errno = saved_errno;
		perror("iface_get_id ERR:\n");
		errno = saved_errno;
		return -1;
	}
	if (!networkmap_arp_interface_index_is_valid(ifr.ifr_ifindex)) {
		errno = ENODEV;
		return -1;
	}

	return ifr.ifr_ifindex;
}

/*
 *  Bind the socket associated with FD to the given device.
 */
static int
iface_bind(int fd, int ifindex)
{
	int err = -1, flags, alen;
	socklen_t errlen = sizeof(err);

	memset(&src_sockll, 0, sizeof(src_sockll));
	src_sockll.sll_family = AF_PACKET;
	src_sockll.sll_ifindex = ifindex;
	src_sockll.sll_protocol = htons(ETH_P_ARP);

	flags = 1;
	setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, (char*)&flags, sizeof(flags));

	if (bind(fd, (struct sockaddr *) &src_sockll, sizeof(src_sockll)) == -1) {
		perror("bind device ERR:");
		return -1;
	}

	/* Any pending errors, e.g., network is down? */
	if (getsockopt(fd, SOL_SOCKET, SO_ERROR, &err, &errlen) == -1) {
		perror("getsockopt");
		return -2;
	}

	if (networkmap_arp_socket_error_status(
		    err, (size_t)errlen, sizeof(err)) < 0)
		return -2;

	alen = sizeof(src_sockll);
	if (getsockname(fd, (struct sockaddr*)&src_sockll, &alen) == -1) {
		perror("getsockname");
		return -2;
	}

	if (networkmap_arp_socket_link_address_status(
		    src_sockll.sll_halen) < 0) {
		printf("Interface is not ARPable (no ll address)\n");
		return -2;
	}

	dst_sockll = src_sockll;

	memset(dst_sockll.sll_addr, 0xFF, sizeof(dst_sockll.sll_addr));

	return 0;
}

static int
create_socket(const char *device)
{
	/* create socket */
	int sock_fd, device_id;

	sock_fd = socket(PF_PACKET, SOCK_DGRAM, 0);
	if(sock_fd < 0) {
		perror("create socket ERR:");
		return -1;
	}

	device_id = iface_get_id(sock_fd, device);
	if (!networkmap_arp_interface_index_is_valid(device_id)) {
		int saved_errno = errno ? errno : ENODEV;

		close(sock_fd);
		errno = saved_errno;
		return -1;
	}
	if (iface_bind(sock_fd, device_id) < 0) {
		int saved_errno = errno ? errno : EIO;

		close(sock_fd);
		errno = saved_errno;
		return -1;
	}

	/*
	 * main() daemonizes after opening this socket. Keep it above the three
	 * standard descriptors because daemon(0, 0) redirects stdin/stdout/stderr
	 * to /dev/null and would otherwise replace a valid socket returned as 0-2.
	 */
	if (networkmap_arp_socket_fd_needs_duplication(sock_fd)) {
		int duplicate_fd = fcntl(sock_fd, F_DUPFD, 3);
		int saved_errno = errno;

		if (duplicate_fd < 0) {
			if (saved_errno <= 0)
				saved_errno = EIO;
			close(sock_fd);
			errno = saved_errno;
			return -1;
		}
		close(sock_fd);
		sock_fd = duplicate_fd;
	}

	return sock_fd;
}

static int
sent_arppacket(int raw_sockfd, struct in_addr *dst_ip)
{
	NETWORKMAP_ARP_PACKET_BUFFER packet_buffer;
	ARP_HEADER* arp;

	memset(dst_sockll.sll_addr, 0xFF, sizeof(dst_sockll.sll_addr));  // set dmac addr FF:FF:FF:FF:FF:FF
	bzero(packet_buffer.data, sizeof(packet_buffer.data));

	/*
	 * Use the aligned union for the same padded AF_PACKET payload. A plain
	 * char array does not guarantee the alignment required by ARP_HEADER on
	 * strict-alignment MIPS targets.
	 */
	arp = (ARP_HEADER *)packet_buffer.data;
	arp->hardware_type = htons(ARPHRD_ETHER);
	arp->protocol_type = htons(ETH_P_IP);
	arp->hwaddr_len = 6;
	arp->ipaddr_len = 4;
	arp->message_type = htons(ARPOP_REQUEST);

	// My hardware address and IP addresses
	memcpy(arp->source_hwaddr, my_hwaddr, 6);
	memcpy(arp->source_ipaddr, &my_ipaddr, 4);

	// Destination hwaddr and dest IP addr
	memset(arp->dest_hwaddr, 0xFF, 6);
	memcpy(arp->dest_ipaddr, dst_ip, 4);

	if (networkmap_arp_sendto_exact(
		raw_sockfd, packet_buffer.data, NETWORKMAP_ARP_PACKET_SEND_SIZE,
		(struct sockaddr *)&dst_sockll, sizeof(dst_sockll)) < 0) {
		int saved_errno = errno > 0 ? errno : EIO;

		perror("sendto");
		errno = saved_errno;
		return 1;
	}

	NMP_DEBUG("sent_arppacket --> %s\n", inet_ntoa(*dst_ip));

	return 0;
}

/*
 * A full scan must not advance past a probe that was never transmitted.
 * Match sent_arppacket's 0/1 contract and preserve the kernel's send errno.
 */
static int
networkmap_send_scan_probe(struct in_addr *dst_ip)
{
	int send_status, saved_errno, status;

	errno = 0;
	send_status = sent_arppacket(arp_sockfd, dst_ip);
	saved_errno = errno;
	status = networkmap_arp_scan_send_status(send_status, saved_errno);
	if (status != 0) {
		errno = status;
		return -1;
	}
	return 0;
}

/******* End of Build ARP Socket Function ********/

static void
net_clients_release(void)
{
	NET_CLIENT *item, *next;

	SLIST_FOREACH_SAFE(item, &net_clients.head, entry, next) {
		free(item);
	}

	SLIST_INIT(&net_clients.head);
	net_clients.count = 0;
}

static void
clear_resources(void)
{
	int saved_errno = errno;

	if (networkmap_arp_socket_fd_is_valid(arp_sockfd)) {
		close(arp_sockfd);
		arp_sockfd = -1;
	}

	net_clients_release();

	nvram_set_int_temp("networkmap_fullscan", 0);
	if (networkmap_pid_file_remove("/var/run/networkmap.pid",
				       &networkmap_pid_identity) < 0)
		perror("networkmap PID file cleanup");

	/* Cleanup helpers and NVRAM I/O must not overwrite the caller's failure. */
	errno = saved_errno;
}

/*********** Signal functions **************/

static void
sig_refresh(int sig)
{
	networkmap_signal_record(&networkmap_refresh_requested, &daemon_exit, sig);
}

static void
sig_exit(int sig)
{
	networkmap_signal_record(&networkmap_refresh_requested, &daemon_exit, sig);
}


/* /tmp is shared: stage exclusively and rename, never follow final symlinks. */
static int
networkmap_write_text_file(const char *path, const char *text)
{
	char temp_path[PATH_MAX];
	FILE *fp;
	int saved_errno;

	if (!text) {
		errno = EINVAL;
		return -1;
	}
	if (networkmap_output_file_open(path, temp_path, sizeof(temp_path),
					0644, &fp) < 0)
		return -1;
	if (fputs(text, fp) == EOF) {
		saved_errno = errno ? errno : EIO;
		networkmap_output_file_abort(fp, temp_path);
		errno = saved_errno;
		return -1;
	}
	return networkmap_output_file_publish(fp, temp_path, path);
}

static int
networkmap_write_client_table(unsigned int *valid_count)
{
	char temp_path[PATH_MAX];
	FILE *fp;
	NET_CLIENT *item;

	if (!valid_count) {
		errno = EINVAL;
		return -1;
	}
	*valid_count = 0;
	if (networkmap_output_file_open("/tmp/static_ip.inf", temp_path,
					sizeof(temp_path), 0644, &fp) < 0)
		return -1;
	SLIST_FOREACH(item, &net_clients.head, entry) {
		struct in_addr in;

		if (!item->macval)
			continue;
		in.s_addr = item->ip_addr;
		if (!item->staled)
			(*valid_count)++;
		if (fprintf(fp, "%s,%02X:%02X:%02X:%02X:%02X:%02X,%s,%d,%d,%d\n",
			    inet_ntoa(in), item->mac_addr[0], item->mac_addr[1],
			    item->mac_addr[2], item->mac_addr[3],
			    item->mac_addr[4], item->mac_addr[5],
			    item->device_name, item->type, item->http,
			    item->staled) < 0)
			break;
	}
	return networkmap_output_file_publish(fp, temp_path,
					      "/tmp/static_ip.inf");
}

static int
net_clients_reset(void)
{
	int lock, lock_errno, status, saved_errno = 0;

	errno = 0;
	lock = file_lock("networkmap");
	lock_errno = errno;
	status = networkmap_output_file_lock_status(lock, lock_errno);
	if (status != 0) {
		NMP_DEBUG("networkmap snapshot lock acquisition failed during reset: %d\n",
			  status);
		errno = status;
		return -1;
	}

	status = networkmap_write_text_file("/tmp/static_ip.inf", "");
	if (status == 0)
		status = networkmap_write_text_file("/tmp/static_ip.num", "0");
	if (status != 0) {
		saved_errno = errno > 0 ? errno : EIO;
		NMP_DEBUG("networkmap reset snapshot publication failed: %d\n",
			  saved_errno);
	}
	networkmap_snapshot_update_pending = networkmap_output_file_publication_pending(status);
	file_unlock(lock);
	nvram_set_int_temp("networkmap_fullscan", 1);
	if (saved_errno != 0)
		errno = saved_errno;
	return 0;
}

static int
net_clients_update(void)
{
	int lock, lock_errno, status, saved_errno = 0;
	char count_text[16];
	int count_length;
	unsigned int valid_count;

	errno = 0;
	lock = file_lock("networkmap");
	lock_errno = errno;
	status = networkmap_output_file_lock_status(lock, lock_errno);
	if (status != 0) {
		NMP_DEBUG("networkmap snapshot lock acquisition failed during update: %d\n",
			  status);
		errno = status;
		return -1;
	}

	status = networkmap_write_client_table(&valid_count);
	if (status == 0) {
		count_length = snprintf(count_text, sizeof(count_text), "%u",
					valid_count);
		if (count_length < 0 ||
		    (size_t)count_length >= sizeof(count_text)) {
			errno = EOVERFLOW;
			status = -1;
		} else {
			status = networkmap_write_text_file("/tmp/static_ip.num",
						    count_text);
		}
	}
	if (status != 0)
		saved_errno = errno > 0 ? errno : EIO;
	file_unlock(lock);
	if (status != 0) {
		NMP_DEBUG("networkmap snapshot publication failed: %d\n",
			  saved_errno);
		errno = saved_errno;
		return -1;
	}
	return 0;
}
static int
is_same_subnet(struct in_addr *ip1, struct in_addr *ip2, struct in_addr *msk)
{
	unsigned int mask = ntohl(msk->s_addr);

	return ((ntohl(ip1->s_addr) & mask) == (ntohl(ip2->s_addr) & mask)) ? 1 : 0;
}

static NET_CLIENT *
lookup_client(unsigned int ip_addr)
{
	NET_CLIENT *item;

	SLIST_FOREACH(item, &net_clients.head, entry) {
		if (item->ip_addr == ip_addr)
			return item;
	}

	item = NULL;

	/* item not found, try create */
	if (net_clients.count < MAX_CLIENT_ITEMS) {
		item = malloc(sizeof(*item));
		if (item) {
			memset(item, 0, sizeof(*item));
			item->ip_addr = ip_addr;
			SLIST_INSERT_HEAD(&net_clients.head, item, entry);
			net_clients.count++;
		}
	}

	return item;
}

static void
lookup_dhcp_list(struct in_addr *dst_ip, NET_CLIENT* pnet_client){
	FILE *fp = NULL;
	char buff[256], dh_lease[33], dh_mac[65], dh_ip[65], dh_host[65];
	int line_status;
#if defined (USE_IPV6)
	struct in6_addr addr6;
#endif
	struct in_addr src_ip;

	if (!(fp = networkmap_open_regular_file_nofollow("/tmp/dnsmasq.leases")))
		return;

	while ((line_status = networkmap_lease_read_line(fp, buff,
						 sizeof(buff))) !=
	       NETWORKMAP_LEASE_LINE_EOF) {
		if (line_status == NETWORKMAP_LEASE_LINE_IO_ERROR) {
			NMP_DEBUG("networkmap: dnsmasq lease read failed: %d\n", errno);
			break;
		}
		if (line_status == NETWORKMAP_LEASE_LINE_TOO_LONG) {
			NMP_DEBUG("networkmap: skipping overlong dnsmasq lease row\n");
			continue;
		}
		if (line_status != NETWORKMAP_LEASE_LINE_OK)
			continue;
		if (sscanf(buff, "%32s %64s %64s %64s %*s",
			   dh_lease, dh_mac, dh_ip, dh_host) != 4)
			continue;
		/* Never accept a field that exactly filled its scan width. */
		if (strlen(dh_lease) >= sizeof(dh_lease) - 1U ||
		    strlen(dh_mac) >= sizeof(dh_mac) - 1U ||
		    strlen(dh_ip) >= sizeof(dh_ip) - 1U ||
		    strlen(dh_host) >= sizeof(dh_host) - 1U)
			continue;

		if (strcmp(dh_lease, "duid") == 0)
			continue;

#if defined (USE_IPV6)
		if (inet_pton(AF_INET6, dh_ip, &addr6) != 0)
			continue;
#endif
		if (!inet_aton(dh_ip, &src_ip))
			continue;

		if (src_ip.s_addr == dst_ip->s_addr && is_valid_hostname(dh_host)) {
			strncpy(pnet_client->device_name, dh_host, 18);
			pnet_client->device_name[18] = 0;
			break;
		}
	}
	if (fclose(fp) != 0)
		NMP_DEBUG("networkmap: dnsmasq lease close failed: %d\n", errno);
}

static void
lookup_static_dhcp_list(struct in_addr *dst_ip, NET_CLIENT* pnet_client)
{
	int i, i_max;
	struct in_addr src_ip;
	char nvram_ip[32], nvram_name[32], *sname;

	if (nvram_get_int("dhcp_static_x") != 1)
		return;

	i_max  = nvram_get_int("dhcp_staticnum_x");
	if (i_max > 64) i_max = 64;

	for (i = 0; i < i_max; i++) {
		sprintf(nvram_ip, "dhcp_staticip_x%d", i);
		if (!inet_aton(nvram_safe_get(nvram_ip), &src_ip))
			continue;
		
		sprintf(nvram_name, "dhcp_staticname_x%d", i);
		sname = nvram_safe_get(nvram_name);
		if (src_ip.s_addr == dst_ip->s_addr && is_valid_hostname(sname)) {
			strncpy(pnet_client->device_name, sname, 32);
			pnet_client->device_name[32] = 0;
			break;
		}
	}
}

static void
fixup_hostname(NET_CLIENT* pnet_client)
{
	int i;
	char *hname = (char *)pnet_client->device_name;
	char *p = hname;

	for (i = 0; i < 32; i++) {
		if (*p < 0x20)
			*p = 0x0;
		p++;
	}

	hname[32] = '\0';
	trim_r(hname);
}

static int
resolve_hostname(struct in_addr *dst_ip, NET_CLIENT *pnet_client)
{
	struct sockaddr_in dst_saddr;
	char hname[NI_MAXHOST];

	memset(&dst_saddr, 0, sizeof(dst_saddr));
	memcpy(&dst_saddr.sin_addr, dst_ip, sizeof(struct in_addr));
	dst_saddr.sin_family = AF_INET;

	bzero(hname, sizeof(hname));
	if (getnameinfo((struct sockaddr *)&dst_saddr, sizeof(dst_saddr),
			 hname, sizeof(hname), NULL, 0, NI_NAMEREQD|NI_NOFQDN) != 0)
		return -1;

	strncpy(pnet_client->device_name, hname, 32);
	fixup_hostname(pnet_client);

	if (!pnet_client->device_name[0])
		return -1;

	return 0;
}

static int
arp_proc_fetch(void)
{
	FILE *fp;
	NET_CLIENT *item;
	char buffer[256], arp_ip[16], arp_if[16];
	struct in_addr src_addr;
	unsigned int arp_flags;
	int header_status = 0, read_status = 0, close_status;
	int saved_errno = 0, status;

	/*
	 * Larger subnets rely on /proc/net/arp instead of active full scans.
	 * Never turn a missing, truncated or unreadable inventory into an empty
	 * successful client list.
	 */
	errno = 0;
	fp = fopen("/proc/net/arp", "r");
	if (!fp) {
		status = networkmap_arp_proc_table_result(-1, 0, 0, 0, errno);
		errno = status;
		return -1;
	}

	errno = 0;
	if (fgets(buffer, sizeof(buffer), fp)) {
		header_status = 1;
	} else if (ferror(fp)) {
		header_status = -1;
		saved_errno = errno > 0 ? errno : EIO;
	}

	while (header_status > 0) {
		errno = 0;
		if (!fgets(buffer, sizeof(buffer), fp)) {
			if (ferror(fp)) {
				read_status = -1;
				saved_errno = errno > 0 ? errno : EIO;
			}
			break;
		}

		arp_flags = 0;
		if (sscanf(buffer, "%15s %*s 0x%x %*s %*s %15s", arp_ip, &arp_flags, arp_if) == 3) {
			if ((arp_flags & 0x02) && strcmp(arp_if, IFNAME_BR) == 0 && inet_aton(arp_ip, &src_addr)) {
				if (src_addr.s_addr != my_ipaddr.s_addr && is_same_subnet(&src_addr, &my_ipaddr, &my_ipmask)) {
					item = lookup_client(src_addr.s_addr);
					if (item) {
						item->macval = 0;
						item->staled = 0;
						item->probed = 1;
						item->pending = 0;
						item->skip_ping = 255; // next ping after ~2s
					}
				}
			}
		}
	}

	close_status = fclose(fp);
	if (close_status != 0 && saved_errno == 0)
		saved_errno = errno > 0 ? errno : EIO;
	status = networkmap_arp_proc_table_result(
		0, header_status, read_status, close_status, saved_errno);
	if (status != 0) {
		errno = status;
		return -1;
	}
	return 0;
}

static int
networkmap_set_receive_timeout(const struct timeval *timeout)
{
	int option_status, saved_errno, status;

	if (!timeout) {
		errno = EINVAL;
		return -1;
	}

	errno = 0;
	option_status = setsockopt(
		arp_sockfd, SOL_SOCKET, SO_RCVTIMEO, timeout, sizeof(*timeout));
	saved_errno = errno;
	status = networkmap_arp_receive_timeout_error(
		option_status, saved_errno);
	if (status != 0) {
		errno = status;
		return -1;
	}
	return 0;
}

static int
networkmap_restore_receive_timeout(void)
{
	struct timeval timeout;
	unsigned int timeout_usec;

	timeout_usec = networkmap_output_file_receive_timeout_usec(
		networkmap_fullscan, scan_block);
	timeout.tv_sec = timeout_usec / 1000000U;
	timeout.tv_usec = timeout_usec % 1000000U;
	return networkmap_set_receive_timeout(&timeout);
}
static int
networkmap_arp_nvram_snapshot_begin(void *context)
{
	if (!context) {
		errno = EINVAL;
		return -1;
	}
	return nvram_transaction_begin((struct nvram_transaction *)context);
}

static int
networkmap_arp_nvram_snapshot_get(void *context, const char *name,
				  char **value)
{
	if (!context) {
		errno = EINVAL;
		return -1;
	}
	return nvram_transaction_get((struct nvram_transaction *)context,
				     name, value);
}

static int
networkmap_arp_nvram_snapshot_end(void *context)
{
	if (!context) {
		errno = EINVAL;
		return -1;
	}
	return nvram_transaction_end((struct nvram_transaction *)context);
}

static const struct networkmap_arp_nvram_snapshot_ops
networkmap_arp_nvram_snapshot_ops = {
	networkmap_arp_nvram_snapshot_begin,
	networkmap_arp_nvram_snapshot_get,
	networkmap_arp_nvram_snapshot_end
};

static int
nmap_init(void)
{
	unsigned int lan_pool;
	int hardware_address_valid, ipv4_address_valid, netmask_valid;
	int init_status, peer_status, snapshot_status;
	struct nvram_transaction transaction;
	struct networkmap_arp_nvram_snapshot config_snapshot;
	struct timeval arp_timeout = {2, 0};

	scan_rfc3021_peer = 0;
	scan_rfc3021_peer_valid = 0;
	scan_block = 1;
	snapshot_status = networkmap_arp_nvram_snapshot_read(
		&networkmap_arp_nvram_snapshot_ops, &transaction,
		&config_snapshot);
	if (snapshot_status != 0) {
		errno = snapshot_status;
		return -1;
	}
	hardware_address_valid =
		ether_atoe(config_snapshot.hardware_address, my_hwaddr) ? 1 : 0;
	if (hardware_address_valid)
		hardware_address_valid =
			networkmap_arp_sender_mac_is_valid(my_hwaddr);
	ipv4_address_valid = hardware_address_valid &&
		inet_aton(config_snapshot.ipv4_address, &my_ipaddr) ? 1 : 0;
	netmask_valid = ipv4_address_valid &&
		inet_aton(config_snapshot.netmask, &my_ipmask) ? 1 : 0;
	if (netmask_valid)
		netmask_valid =
			networkmap_arp_netmask_is_contiguous(ntohl(my_ipmask.s_addr));
	init_status = networkmap_arp_init_config_status(
		hardware_address_valid, ipv4_address_valid, netmask_valid);
	if (init_status != 0) {
		errno = init_status;
		return -1;
	}

	scan_net = ntohl(my_ipaddr.s_addr) & ntohl(my_ipmask.s_addr);
	lan_pool = ~(ntohl(my_ipmask.s_addr));
	peer_status = networkmap_arp_scan_rfc3021_peer(
		scan_net, lan_pool, ntohl(my_ipaddr.s_addr),
		&scan_rfc3021_peer);
	if (peer_status < 0)
		return -1;
	scan_rfc3021_peer_valid = (peer_status > 0);

	if (lan_pool < NUM_CLIENTS_SCAN) {
		scan_max = lan_pool;
		scan_block = 0;
		arp_timeout.tv_sec = 0;
		arp_timeout.tv_usec = 60000;
	}

	return networkmap_set_receive_timeout(&arp_timeout);
}

static int
nmap_ping_hosts_again(void)
{
	NET_CLIENT *item;
	int need_update_file = 0;
	int send_status;
	unsigned char next_pending, next_skip_ping;
	struct in_addr in;

	SLIST_FOREACH(item, &net_clients.head, entry) {
		if (item->staled)
			continue;
		
		in.s_addr = item->ip_addr;
		if (!is_same_subnet(&in, &my_ipaddr, &my_ipmask))
			continue;
		
		if (item->pending > 2) {
			NMP_DEBUG("address: %s is expired!!!\n", inet_ntoa(in));
			
			item->staled = 1;
			item->probed = 0;
			item->pending = 0;
			item->skip_ping = 0;
			need_update_file = 1;
			continue;
		}
		
		item->skip_ping++;
		
		if (!item->skip_ping) {
			send_status = sent_arppacket(arp_sockfd, &in);
			if (networkmap_probe_record_send_result(
				    send_status, item->pending,
				    &next_pending, &next_skip_ping) < 0)
				continue;
			item->pending = next_pending;
			item->skip_ping = next_skip_ping;
		}
	}

	return need_update_file;
}

static int
nmap_receive_arp(void)
{
	NETWORKMAP_ARP_PACKET_BUFFER packet_buffer;
	struct in_addr src_addr;
	int arp_count, nmap_changed, need_update_file;
	int receive_error = 0;
	struct timeval retry_timeout = {2, 0};
	NET_CLIENT *item;
	ARP_HEADER *arp_ptr;

	arp_count = 0;
	need_update_file = networkmap_snapshot_update_pending;

	while (!daemon_exit)
	{
		int recvsize;
		nmap_changed = 0;
		
		memset(packet_buffer.data, 0, sizeof(packet_buffer.data));
		recvsize = recvfrom(arp_sockfd, packet_buffer.data, sizeof(packet_buffer.data), MSG_TRUNC, NULL, NULL);
		if (recvsize < 0) {
			int saved_errno = errno ? errno : EIO;

			if (networkmap_arp_receive_error_is_retryable(saved_errno))
				break;
			receive_error = saved_errno;
			break;
		}

		/* Count every datagram so malformed traffic cannot bypass the cap. */
		arp_count++;
		if (arp_count > 1024) {
			usleep(10000);
			break;
		}

		/*
		 * MSG_TRUNC makes packet sockets report the original datagram length.
		 * Do not parse a prefix of an oversized ARP payload as a complete frame.
		 */
		if (!networkmap_arp_datagram_fits((size_t)recvsize, sizeof(packet_buffer.data)))
			continue;

		/* Discard malformed short frames while continuing to drain the queue. */
		if (recvsize < (int)sizeof(ARP_HEADER))
			continue;
		
		arp_ptr = (ARP_HEADER*)packet_buffer.data;

		/* Reject malformed or unrelated ARP payloads before using addresses. */
		if (!networkmap_arp_frame_is_supported(
				arp_ptr->hardware_type, arp_ptr->protocol_type,
				arp_ptr->hwaddr_len, arp_ptr->ipaddr_len,
				arp_ptr->message_type))
			continue;
		if (!networkmap_arp_sender_mac_is_valid(arp_ptr->source_hwaddr))
			continue;
		
		NMP_DEBUG("Receive ARP (%d)! Type: %X, HLEN: %d, PLEN: %d, SPA: %d.%d.%d.%d, SHA: %02X:%02X:%02X:%02X:%02X:%02X, TPA: %d.%d.%d.%d, THA: %02X:%02X:%02X:%02X:%02X:%02X\n",
			recvsize,
			ntohs(arp_ptr->message_type),
			arp_ptr->hwaddr_len,
			arp_ptr->ipaddr_len,
			arp_ptr->source_ipaddr[0],arp_ptr->source_ipaddr[1],
			arp_ptr->source_ipaddr[2],arp_ptr->source_ipaddr[3],
			arp_ptr->source_hwaddr[0],arp_ptr->source_hwaddr[1],
			arp_ptr->source_hwaddr[2],arp_ptr->source_hwaddr[3],
			arp_ptr->source_hwaddr[4],arp_ptr->source_hwaddr[5],
			arp_ptr->dest_ipaddr[0],arp_ptr->dest_ipaddr[1],
			arp_ptr->dest_ipaddr[2],arp_ptr->dest_ipaddr[3],
			arp_ptr->dest_hwaddr[0],arp_ptr->dest_hwaddr[1],
			arp_ptr->dest_hwaddr[2],arp_ptr->dest_hwaddr[3],
			arp_ptr->dest_hwaddr[4],arp_ptr->dest_hwaddr[5]
			);
		
		memcpy(&src_addr, arp_ptr->source_ipaddr, 4);
		
		/*
		 * Ignore the router's own address, unspecified/limited-broadcast
		 * sources, and the subnet network/directed-broadcast addresses.
		 * /31 links retain both usable host addresses.
		 */
		if (!networkmap_arp_sender_ipv4_is_usable(
			    ntohl(src_addr.s_addr), ntohl(my_ipaddr.s_addr),
			    ntohl(my_ipmask.s_addr)))
			continue;
		
		// Check ARP packet if source ip and router ip at the same network
		if (!is_same_subnet(&src_addr, &my_ipaddr, &my_ipmask))
			continue;
		
		// ARP Response packet to router
		if( ntohs(arp_ptr->message_type) == ARPOP_REPLY &&
			!memcmp(arp_ptr->dest_ipaddr, &my_ipaddr, 4) &&	// dest IP
			!memcmp(arp_ptr->dest_hwaddr, my_hwaddr, 6) )	// dest MAC
		{
			NMP_DEBUG("   It's ARP Response Packet!\n");
			
			item = lookup_client(src_addr.s_addr);
			if (!item)
				continue;
			
			item->pending = 0;
			item->skip_ping = (unsigned char)(random() % 31);
			
			if (memcmp(arp_ptr->source_hwaddr, item->mac_addr, 6)) {
				memcpy(item->mac_addr, arp_ptr->source_hwaddr, 6);
				item->macval = 1;
				nmap_changed = 1;
			}
			
			if (item->probed) {
				item->probed = 0;
				nmap_changed = 1;
			}
			
			if (item->staled) {
				item->staled = 0;
				nmap_changed = 1;
			}
			
			if (nmap_changed || !item->device_name[0]) {
				if (resolve_hostname(&src_addr, item) == 0)
					need_update_file |= 1;
			}
			
			if (nmap_changed) {
				// Set unknown type
				item->type = 6;
				item->http = 0;
				
				// Find all application
				find_all_app(&my_ipaddr, &src_addr, item);
				fixup_hostname(item);
				if (!item->device_name[0]) {
					lookup_dhcp_list(&src_addr, item);
					lookup_static_dhcp_list(&src_addr, item);
				}
				
				need_update_file |= 1;
			}
			
		} else if (!networkmap_fullscan) {
			// Find a new IP! Send an ARP request to it
			
			item = lookup_client(src_addr.s_addr);
			if (!item)
				continue;
			
			if (!item->macval || item->staled) {
				NMP_DEBUG("   New IP: %s\n", inet_ntoa(src_addr));
				item->staled = 0;
				item->probed = 1;
				item->pending = 0;
				item->skip_ping = 254; // next ping after ~4s
			}
		}
	}

	if (!daemon_exit && !networkmap_fullscan)
		need_update_file |= nmap_ping_hosts_again();

	if (!daemon_exit && need_update_file) {
		int update_error, update_status;

		update_status = net_clients_update();
		update_error = update_status < 0 ?
			(errno > 0 ? errno : EIO) : 0;
		networkmap_snapshot_update_pending =
			networkmap_output_file_publication_pending(update_status);
		if (update_status < 0) {
			NMP_DEBUG("networkmap snapshot publication deferred: %d\n",
				  update_error);
			if (networkmap_set_receive_timeout(&retry_timeout) < 0)
				return -1;
			errno = update_error;
		} else if (networkmap_restore_receive_timeout() < 0) {
			return -1;
		}
	}

	if (receive_error != 0) {
		errno = receive_error;
		return -1;
	}
	return 0;
}

static int
nmap_iterate(void)
{
	if (networkmap_fullscan) {
		unsigned int scan_addr;
		
		if (scan_now == 0) {
			if (nmap_init() < 0)
				return -1;
			net_clients_release();
			if (scan_block && arp_proc_fetch() < 0)
				return -1;
			if (net_clients_reset() < 0)
				return -1;
		}
		
		if (scan_rfc3021_peer_valid) {
			if (scan_now == 0) {
				struct in_addr peer;
				scan_now = 1;
				peer.s_addr = htonl(scan_rfc3021_peer);
				if (networkmap_send_scan_probe(&peer) < 0)
					return -1;
			} else {
				struct timeval arp_timeout = {2, 0};
				scan_now = 2;
				if (networkmap_set_receive_timeout(&arp_timeout) < 0)
					return -1;
				networkmap_fullscan = 0;
				nvram_set_int_temp("networkmap_fullscan", 0);
				NMP_DEBUG("fullscan complete!\n");
			}
		} else {
			scan_now++;
			scan_addr = scan_net | scan_now;
			
			// Skip our address
			if (scan_addr == ntohl(my_ipaddr.s_addr)) {
				scan_now++;
				scan_addr = scan_net | scan_now;
			}
			
			if (scan_now < scan_max && !scan_block) {
				struct in_addr in;
				
				in.s_addr = htonl(scan_addr);
				if (networkmap_send_scan_probe(&in) < 0)
					return -1;
			} else {
				struct timeval arp_timeout = {2, 0};
				if (networkmap_set_receive_timeout(&arp_timeout) < 0)
					return -1;
				
				networkmap_fullscan = 0;
				
				nvram_set_int_temp("networkmap_fullscan", 0);
				
				if (!scan_block) {
					NMP_DEBUG("fullscan complete!\n");
				}
			}
		}
	}

	return nmap_receive_arp();
}

/******************************************/

int main(int argc, char *argv[])
{
	int c, no_daemon = 0, do_wait = 0, exit_status = 0;

	SLIST_INIT(&net_clients.head);
	net_clients.count = 0;

	// usage: networkmap [-w] [-b]
	if (argc) {
		while ((c = getopt(argc, argv, "bw")) != -1) {
			switch (c) {
			case 'b':
				no_daemon = 1;
				break;
			case 'w':
				do_wait = 1;
				break;
			}
		}
	}

	// create UDP socket and bind to "br0" to get ARP packet//
	arp_sockfd = create_socket(IFNAME_BR);
	if (arp_sockfd < 0) {
		clear_resources();
		exit(errno);
	}

	if (networkmap_signal_install_handlers(sig_refresh, sig_exit) < 0) {
		exit_status = errno ? errno : EIO;
		perror("networkmap signal setup");
		clear_resources();
		return exit_status;
	}

	if (!no_daemon) {
		if (daemon(0, 0) < 0) {
			perror("daemon");
			clear_resources();
			exit(errno);
		}
	}

	if (networkmap_pid_file_publish("/var/run/networkmap.pid", getpid(),
					 &networkmap_pid_identity) < 0) {
		exit_status = networkmap_pid_file_publish_error(errno);
		errno = exit_status;
		perror("networkmap PID file publication");
		clear_resources();
		return exit_status;
	}

	scan_now = 0;
	networkmap_fullscan = 1;

	if (do_wait)
		sleep(5);

	if (nmap_init() < 0) {
		exit_status = errno ? errno : EIO;
		perror("networkmap receive timeout");
		clear_resources();
		return exit_status;
	}

	while (!daemon_exit) {
		int refresh = networkmap_signal_take_refresh(&networkmap_refresh_requested);

		if (refresh < 0) {
			perror("networkmap signal mask");
			exit_status = 1;
			break;
		}

		if (refresh) {
			networkmap_fullscan = 1;
			scan_now = 0;
		}

		if (!daemon_exit && nmap_iterate() < 0) {
			exit_status = errno ? errno : EIO;
			perror("networkmap ARP receive");
			break;
		}
	}

	clear_resources();

	return exit_status;
}

