#include <net/if_arp.h>
#include <netpacket/packet.h>
#include <sys/ioctl.h>
#include <netinet/in.h>

#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>
#include <poll.h>
#include <errno.h>
#include <netinet/in.h>
#include <string.h>
#include <signal.h>
#include <time.h>
#include <syslog.h>
#include <stdarg.h>
#include <sys/types.h>
#include <sys/socket.h>

#include <linux/if.h>			/* for IFNAMSIZ and co... */
#include <linux/wireless.h>

#include "rtdot1x.h"
#include "eloop.h"
#include "ieee802_1x.h"
#include "eapol_sm.h"
#include "ap.h"
#include "sta_info.h"
#include "radius_client.h"
#include "config.h"
#include "auth_startup_handshake.h"
#include "auth_config_reload_policy.h"
#include "auth_prefix_name_policy.h"
#include "rtdot1x_frame_bounds_policy.h"

static pid_t
auth_startup_waitpid_system(pid_t child, int *status, int options,
                            void *context)
{
	(void)context;
	return waitpid(child, status, options);
}

struct hapd_interfaces {
	int count;
	rtapd **rtapd;
};

u32  RTDebugLevel = RT_DEBUG_ERROR;

/*
	========================================================================
	
	Routine Description:
		Compare two memory block

	Arguments:
		Adapter						Pointer to our adapter

	Return Value:
		0:			memory is equal
		1:			pSrc1 memory is larger
		2:			pSrc2 memory is larger

	Note:
		
	========================================================================
*/
u16 RTMPCompareMemory(void *pSrc1,void *pSrc2, u16 Length)
{
	char *pMem1;
	char *pMem2;
	u16 Index = 0;

	pMem1 = (char*) pSrc1;
	pMem2 = (char*) pSrc2;

	for (Index = 0; Index < Length; Index++)
	{
		if (pMem1[Index] > pMem2[Index])
			return (1);
		else if (pMem1[Index] < pMem2[Index])
			return (2);
	}

	// Equal
	return (0);
}

int RT_ioctl(
		int 			sid, 
		int 			param, 
		char  			*data, 
		int 			data_len, 
		char 			*prefix_name, 
		unsigned char 	apidx, 
		int 			flags)
{
	int ret = 1;
	struct iwreq wrq;

	if (auth_startup_format_interface_name(wrq.ifr_name,
					       sizeof(wrq.ifr_name), prefix_name,
					       (unsigned int)apidx) != 0)
		return -1;

	wrq.u.data.flags = flags;
	wrq.u.data.length = data_len;
	wrq.u.data.pointer = (caddr_t) data;

	ret = ioctl(sid, param, &wrq);

	return ret;
}

void dot1x_set_IdleTimeoutAction(
		rtapd *rtapd,
		struct sta_info *sta,
		u32		idle_timeout)
{
	DOT1X_IDLE_TIMEOUT dot1x_idle_time;

	memset(&dot1x_idle_time, 0, sizeof(DOT1X_IDLE_TIMEOUT));
	memcpy(dot1x_idle_time.StaAddr, sta->addr, MAC_ADDR_LEN);

	dot1x_idle_time.idle_timeout = 
		((idle_timeout < DEFAULT_IDLE_INTERVAL) ? DEFAULT_IDLE_INTERVAL : idle_timeout);

	if (RT_ioctl(rtapd->ioctl_sock, 
				 RT_PRIV_IOCTL, 
				 (char *)&dot1x_idle_time, 
				 sizeof(DOT1X_IDLE_TIMEOUT), 
				 rtapd->prefix_wlan_name, sta->ApIdx, 
				 RT_OID_802_DOT1X_IDLE_TIMEOUT))
	{
		DBGPRINT(RT_DEBUG_ERROR,"Failed to RT_OID_802_DOT1X_IDLE_TIMEOUT\n");
		return;
	}
}

static int
auth_reload_configuration(rtapd *rtapd, struct rtapd_config *newconf);

static void Handle_reload_config(
	rtapd *rtapd)
{
	struct rtapd_config *newconf;
	int reload_status;

	DBGPRINT(RT_DEBUG_TRACE, "Reloading configuration\\n");

	/* Read a candidate without disturbing the active RADIUS client. */
	newconf = Config_read(rtapd->ioctl_sock, rtapd->prefix_wlan_name);
	if (newconf == NULL) {
		DBGPRINT(RT_DEBUG_ERROR,
			 "Failed to read new configuration file - continuing with old.\\n");
		return;
	}

	/* Driver-originated and signal-driven reloads share one ownership path. */
	reload_status = auth_reload_configuration(rtapd, newconf);
	if (reload_status == AUTH_CONFIG_RELOAD_INVALID) {
		if (newconf != rtapd->conf)
			Config_free(newconf);
		DBGPRINT(RT_DEBUG_ERROR,
			 "Rejected invalid RADIUS configuration reload.\\n");
		return;
	}
	if (reload_status != AUTH_CONFIG_RELOAD_CANDIDATE_ACTIVE)
		return;

#ifdef MULTIPLE_RADIUS
	{
		int ssid_index;

		for (ssid_index = 0; ssid_index < rtapd->conf->SsidNum; ssid_index++)
			DBGPRINT(RT_DEBUG_TRACE, "auth_serv_sock[%d] = %d\\n",
				 ssid_index, rtapd->radius->mbss_auth_serv_sock[ssid_index]);
	}
#else
	DBGPRINT(RT_DEBUG_TRACE, "rtapd->radius->auth_serv_sock = %d\\n",
		 rtapd->radius->auth_serv_sock);
#endif
}

static void Handle_read(int sock, void *eloop_ctx, void *sock_ctx)
{
	rtapd *rtapd = eloop_ctx;
	int len;
	unsigned char buf[3000];
	u8 *sa, *da, *pos, *pos_vlan, apidx=0, isVlanTag=0;
	u16 ethertype,i;
	priv_rec *rec;
	size_t left;
	int frame_status;
	u8 RalinkIe[9] = {221, 7, 0x00, 0x0c, 0x43, 0x00, 0x00, 0x00, 0x00};

	len = recv(sock, buf, sizeof(buf), 0);
	if (len < 0)
	{
		perror("recv");
		Handle_term(15,eloop_ctx,sock_ctx);
		return;
	}

	rec = (priv_rec*)buf;
	/* sizeof(priv_rec) includes xframe[1]; subtract that byte to obtain
	 * the offset of xframe, and reject short datagrams before size_t math. */
	frame_status = rtdot1x_frame_payload_length(
		len, sizeof(*rec) - 1U, &left);
	if (frame_status != 0)
	{
		DBGPRINT(RT_DEBUG_ERROR," too short recv (length=%d, status=%d)\n",
			 len, frame_status);
		return;
	}

	sa = rec->saddr;
	da = rec->daddr;
	ethertype = rec->ethtype[0] << 8;
	ethertype |= rec->ethtype[1];

#ifdef ETH_P_VLAN
	if(ethertype == ETH_P_VLAN)
	{
		pos_vlan = rec->xframe;

		if(left >= 4)
		{
			ethertype = *(pos_vlan+2) << 8;
			ethertype |= *(pos_vlan+3);
		}
		
		if((ethertype == ETH_P_PRE_AUTH) || (ethertype == ETH_P_PAE))
		{
			isVlanTag = 1;
			DBGPRINT(RT_DEBUG_TRACE,"Recv vlan tag for 802.1x. (%02x %02x)\n", *(pos_vlan), *(pos_vlan+1));
		}
	}
#endif

	if ((ethertype == ETH_P_PRE_AUTH) || (ethertype == ETH_P_PAE))
	{
		// search this packet is coming from which interface
		for (i = 0; i < rtapd->conf->SsidNum; i++)
		{
			if (memcmp(da, rtapd->own_addr[i], 6) == 0)
			{
				apidx = i;
				break;
			}
		}
		
		if(i >= rtapd->conf->SsidNum)
		{
			DBGPRINT(RT_DEBUG_WARN, "Receive unexpected DA (%02x:%02x:%02x:%02x:%02x:%02x)\n",
					MAC2STR(da));
			return;
		}
		
		if (ethertype == ETH_P_PRE_AUTH)
		{
			DBGPRINT(RT_DEBUG_TRACE, "Receive WPA2 pre-auth packet for %s%d\n", rtapd->prefix_wlan_name, apidx);
		}
		else
		{
			DBGPRINT(RT_DEBUG_TRACE, "Receive EAP packet for %s%d\n", rtapd->prefix_wlan_name, apidx);
		}
	}
	else
	{
		DBGPRINT(RT_DEBUG_ERROR, "Receive unexpected ethertype 0x%04X!!!\n", ethertype);
		return;
	}

	pos = rec->xframe;

	//strip 4 bytes for valn tag
	if(isVlanTag)
	{
		pos += 4;
		left -= 4;
	}

//	DBGPRINT(RT_DEBUG_INFO, "Received %02x %02x %02x %02x %02x %02x (left=%d)\n", pos[0], pos[1], pos[2], pos[3], pos[4], pos[5], left);

	/* Check if this is a internal command or not */
	if (left >= sizeof(RalinkIe) && // iNIC_mii received 46 bytes of RalinkIe
		RTMPCompareMemory(pos, RalinkIe, 5) == 0)
	{
		u8 icmd = *(pos + 5);
		
		switch(icmd)
		{
			case DOT1X_DISCONNECT_ENTRY:
			{
				struct sta_info *s;
				
				s = rtapd->sta_hash[STA_HASH(sa)];
				while (s != NULL && memcmp(s->addr, sa, 6) != 0)
				s = s->hnext;
				
				DBGPRINT(RT_DEBUG_TRACE, "Receive discard-notification form wireless driver.\n");
				if (s)
				{
					DBGPRINT(RT_DEBUG_TRACE,"This station(%02x:%02x:%02x:%02x:%02x:%02x) is removed.\n", MAC2STR(sa));
					Ap_free_sta(rtapd, s);
				}
				else
				{
					DBGPRINT(RT_DEBUG_INFO, "This station(%02x:%02x:%02x:%02x:%02x:%02x) doesn't exist.\n", MAC2STR(sa));
				}
			}
			break;
			
			case DOT1X_RELOAD_CONFIG:
				Handle_reload_config(rtapd);
			break;
			
			default:
				DBGPRINT(RT_DEBUG_ERROR, "Unknown internal command(%d)!!!\n", icmd);
			break;
		}
	}
	else
	{
		/* Process the general EAP packet */
		ieee802_1x_receive(rtapd, sa, &apidx, pos, left, ethertype, sock);
	}
}

int Apd_init_sockets(rtapd *rtapd)
{
	struct ifreq ifr;
	struct sockaddr_ll addr;
	int i;

	// 1. init ethernet interface socket for pre-auth
	for (i = 0; i < rtapd->conf->num_preauth_if; i++)
	{
		rtapd->eth_sock[i] = socket(PF_PACKET, SOCK_RAW, htons(ETH_P_PRE_AUTH));
		if (rtapd->eth_sock[i] < 0)
		{
			perror("socket[PF_PACKET,SOCK_RAW](eth_sock)");
			return -1;
		}
		
		if (eloop_register_read_sock(rtapd->eth_sock[i], Handle_read, rtapd, NULL))
		{
			DBGPRINT(RT_DEBUG_ERROR,"Could not register read socket(eth_sock)\n");
			return -1;
		}
		
		memset(&ifr, 0, sizeof(ifr));
		memcpy(ifr.ifr_name, rtapd->conf->preauth_if_name[i], sizeof(ifr.ifr_name));
		DBGPRINT(RT_DEBUG_TRACE,"Register pre-auth interface as (%s)\n", ifr.ifr_name);
		
		if (ioctl(rtapd->eth_sock[i], SIOCGIFINDEX, &ifr) != 0)
		{
			perror("ioctl(SIOCGIFHWADDR)(eth_sock)");
			return -1;
		}
		
		memset(&addr, 0, sizeof(addr));
		addr.sll_family = AF_PACKET;
		addr.sll_ifindex = ifr.ifr_ifindex;
		if (bind(rtapd->eth_sock[i], (struct sockaddr *) &addr, sizeof(addr)) < 0)
		{
			perror("bind");
			return -1;
		}
		DBGPRINT(RT_DEBUG_TRACE,"Pre-auth raw packet socket binding on %s(socknum=%d,ifindex=%d)\n", 
				ifr.ifr_name, rtapd->eth_sock[i], addr.sll_ifindex);
	}

	// 2. init wireless interface socket for EAP negotiation
	for (i = 0; i < rtapd->conf->num_eap_if; i++)
	{
		rtapd->wlan_sock[i] = socket(PF_PACKET, SOCK_RAW, htons(ETH_P_PAE));
		if (rtapd->wlan_sock[i] < 0)
		{
			perror("socket[PF_PACKET,SOCK_RAW]");
			return -1;
		}
		
		if (eloop_register_read_sock(rtapd->wlan_sock[i], Handle_read, rtapd, NULL))
		{
			DBGPRINT(RT_DEBUG_ERROR,"Could not register read socket\n");
			return -1;
		}
		
		memset(&ifr, 0, sizeof(ifr));
		memcpy(ifr.ifr_name, rtapd->conf->eap_if_name[i], sizeof(ifr.ifr_name));
		DBGPRINT(RT_DEBUG_TRACE,"Register EAP interface as (%s)\n", ifr.ifr_name);
		
		if (ioctl(rtapd->wlan_sock[i], SIOCGIFINDEX, &ifr) != 0)
		{
			perror("ioctl(SIOCGIFHWADDR)");
			return -1;
		}
		
		memset(&addr, 0, sizeof(addr));
		addr.sll_family = AF_PACKET;
		addr.sll_ifindex = ifr.ifr_ifindex;
		
		if (bind(rtapd->wlan_sock[i], (struct sockaddr *) &addr, sizeof(addr)) < 0)
		{
			perror("bind");
			return -1;
		}
		DBGPRINT(RT_DEBUG_TRACE, "EAP raw packet socket binding on %s (socknum=%d,ifindex=%d)\n",
				ifr.ifr_name, rtapd->wlan_sock[i], addr.sll_ifindex);
	}

	// 3. Get wireless interface MAC address
	for(i = 0; i < rtapd->conf->SsidNum; i++)
	{
		int s = -1;
		
		s = socket(AF_INET, SOCK_DGRAM, 0);
		if (s < 0)
		{
			perror("socket[AF_INET,SOCK_DGRAM]");
			return -1;
		}
		
		memset(&ifr, 0, sizeof(ifr));
		if (auth_startup_format_interface_name(ifr.ifr_name,
						       sizeof(ifr.ifr_name),
						       rtapd->prefix_wlan_name,
						       (unsigned int)i) != 0)
		{
			DBGPRINT(RT_DEBUG_ERROR, "invalid wireless interface name for SSID %d (errno=%d)\n",
				 i, errno);
			close(s);
			return -1;
		}
		
		// Get MAC address
		if (ioctl(s, SIOCGIFHWADDR, &ifr) != 0)
		{
			perror("ioctl(SIOCGIFHWADDR)");
			close(s);
			return -1;
		}
		
		DBGPRINT(RT_DEBUG_INFO," Device %s has ifr.ifr_hwaddr.sa_family %d\n",ifr.ifr_name, ifr.ifr_hwaddr.sa_family);
		if (ifr.ifr_hwaddr.sa_family != ARPHRD_ETHER)
		{
			DBGPRINT(RT_DEBUG_ERROR,"IF-%s : Invalid HW-addr family 0x%04x\n", ifr.ifr_name, ifr.ifr_hwaddr.sa_family);
			close(s);
			return -1;
		}
		
		memcpy(rtapd->own_addr[i], ifr.ifr_hwaddr.sa_data, ETH_ALEN);
		DBGPRINT(RT_DEBUG_TRACE, "IF-%s MAC Address = " MACSTR "\n", ifr.ifr_name, MAC2STR(rtapd->own_addr[i]));
		
		close(s);
	}

	return 0;
}

static void Apd_cleanup(rtapd *rtapd)
{
	int i;

	for (i = 0; i < MAX_MBSSID_NUM; i++)
	{
		if (rtapd->wlan_sock[i] >= 0)
			close(rtapd->wlan_sock[i]);
		if (rtapd->eth_sock[i] >= 0)
			close(rtapd->eth_sock[i]);
	}

	if (rtapd->ioctl_sock >= 0)
		close(rtapd->ioctl_sock);

	Radius_client_deinit(rtapd);

	Config_free(rtapd->conf);
	rtapd->conf = NULL;

	free(rtapd->prefix_wlan_name);
}

static int Apd_setup_interface(rtapd *rtapd)
{
#ifdef MULTIPLE_RADIUS
	int i;
#endif

	if (Apd_init_sockets(rtapd))
		return -1;

	if (Radius_client_init(rtapd))
	{
		Radius_client_clear(rtapd);
		DBGPRINT(RT_DEBUG_ERROR,"RADIUS client initialization failed.\n");
		return -1;
	}

	if (ieee802_1x_init(rtapd))
	{
		DBGPRINT(RT_DEBUG_ERROR,"IEEE 802.1X initialization failed.\n");
		return -1;
	}

#ifdef MULTIPLE_RADIUS
	for (i = 0; i < rtapd->conf->SsidNum; i++)
		DBGPRINT(RT_DEBUG_TRACE,"auth_serv_sock[%d] = %d\n", i, rtapd->radius->mbss_auth_serv_sock[i]);
#else
	DBGPRINT(RT_DEBUG_TRACE,"rtapd->radius->auth_serv_sock = %d\n",rtapd->radius->auth_serv_sock);
#endif

	return 0;
}

static void usage(char *app)
{
	printf("USAGE : %s [optional commands]\n", app);
	printf("[optional commands] : \n");
	printf("  -i <ifname> : set first AP interface name (e.g. rai0)\n");
	printf("  -d <debug_level> : set debug level\n");

	exit(1);
}

static rtapd * Apd_init(const char *prefix_name)
{
	rtapd *rtapd;
	int i;

	rtapd = malloc(sizeof(*rtapd));
	if (rtapd == NULL)
	{
		DBGPRINT(RT_DEBUG_ERROR,"Could not allocate memory for rtapd data\n");
		goto fail;
	}
	memset(rtapd, 0, sizeof(*rtapd));

	rtapd->prefix_wlan_name = strdup(prefix_name);
	if (rtapd->prefix_wlan_name == NULL)
	{
		DBGPRINT(RT_DEBUG_ERROR,"Could not allocate memory for prefix_wlan_name\n");
		goto fail;
	}

	// init ioctl socket
	rtapd->ioctl_sock = socket(PF_INET, SOCK_DGRAM, 0);
	if (rtapd->ioctl_sock < 0)
	{
		DBGPRINT(RT_DEBUG_ERROR,"Could not init ioctl socket \n");
		goto fail;
	}

	rtapd->conf = Config_read(rtapd->ioctl_sock, rtapd->prefix_wlan_name);
	if (rtapd->conf == NULL)
	{
		DBGPRINT(RT_DEBUG_ERROR,"Could not allocate memory for rtapd->conf \n");
		goto fail;
	}

	for (i = 0; i < MAX_MBSSID_NUM; i++)
	{
		rtapd->wlan_sock[i] = -1;
		rtapd->eth_sock[i] = -1;
	}

	return rtapd;

fail:
	if (rtapd) {
		if (rtapd->conf)
			Config_free(rtapd->conf);
		
		if (rtapd->prefix_wlan_name)
			free(rtapd->prefix_wlan_name);
		
		free(rtapd);
	}
	return NULL;

}

static volatile sig_atomic_t auth_fatal_rollback_failure;

static void
auth_reload_clear_radius(void *context)
{
	Radius_client_clear((rtapd *)context);
}

static void
auth_reload_free_stations(void *context)
{
	Apd_free_stas((rtapd *)context);
}

static void
auth_reload_set_config(void *context, void *config)
{
	((rtapd *)context)->conf = (struct rtapd_config *)config;
}

static int
auth_reload_init_radius(void *context)
{
	return Radius_client_init((rtapd *)context);
}

static void
auth_reload_free_config(void *context, void *config)
{
	(void)context;
	Config_free((struct rtapd_config *)config);
}

static const struct auth_config_reload_ops auth_config_reload_ops = {
	auth_reload_clear_radius,
	auth_reload_free_stations,
	auth_reload_set_config,
	auth_reload_init_radius,
	auth_reload_free_config
};

static int
auth_reload_configuration(rtapd *rtapd, struct rtapd_config *newconf)
{
	int candidate_error = 0;
	int restore_error = 0;
	int status;

	if (!rtapd || !rtapd->conf || !newconf) {
		errno = EINVAL;
		return AUTH_CONFIG_RELOAD_INVALID;
	}

	status = auth_config_reload_with_rollback(
		rtapd->conf, newconf, &auth_config_reload_ops, rtapd,
		&candidate_error, &restore_error);
	if (status == AUTH_CONFIG_RELOAD_CANDIDATE_ACTIVE)
		return status;

	if (status == AUTH_CONFIG_RELOAD_PREVIOUS_RESTORED) {
		DBGPRINT(RT_DEBUG_ERROR,
			 "New RADIUS configuration failed (status=%d); previous configuration restored.\n",
			 candidate_error);
		errno = candidate_error;
		return status;
	}

	if (status == AUTH_CONFIG_RELOAD_ROLLBACK_FAILED) {
		DBGPRINT(RT_DEBUG_ERROR,
			 "New RADIUS configuration failed (status=%d) and previous configuration could not be restored (status=%d); stopping authenticator.\n",
			 candidate_error, restore_error);
		auth_fatal_rollback_failure = 1;
		eloop_terminate();
		errno = candidate_error;
		return status;
	}

	return status;
}

static void Handle_usr1(int sig, void *eloop_ctx, void *signal_ctx)
{
	struct hapd_interfaces *rtapds = (struct hapd_interfaces *)eloop_ctx;
	struct rtapd_config *newconf;
	int i;
	int reload_status;

	(void)sig;
	(void)signal_ctx;
	DBGPRINT(RT_DEBUG_TRACE, "Reloading configuration\n");
	for (i = 0; i < rtapds->count; i++) {
		rtapd *rtapd = rtapds->rtapd[i];

		newconf = Config_read(rtapd->ioctl_sock, rtapd->prefix_wlan_name);
		if (newconf == NULL) {
			DBGPRINT(RT_DEBUG_ERROR,
				 "Failed to read new configuration file - continuing with old.\n");
			continue;
		}

		/* Station state and outstanding RADIUS requests are invalidated by
		 * either configuration. Keep the old config object until its RADIUS
		 * sockets/timer can be restored if the candidate cannot initialize. */
		reload_status = auth_reload_configuration(rtapd, newconf);
		if (reload_status == AUTH_CONFIG_RELOAD_INVALID) {
			if (newconf != rtapd->conf)
				Config_free(newconf);
			DBGPRINT(RT_DEBUG_ERROR,
				 "Rejected invalid RADIUS configuration reload.\n");
			continue;
		}
		if (reload_status == AUTH_CONFIG_RELOAD_ROLLBACK_FAILED)
			return;
		if (reload_status == AUTH_CONFIG_RELOAD_PREVIOUS_RESTORED)
			continue;

#ifdef MULTIPLE_RADIUS
		{
			int ssid_index;

			for (ssid_index = 0; ssid_index < rtapd->conf->SsidNum; ssid_index++)
				DBGPRINT(RT_DEBUG_TRACE, "auth_serv_sock[%d] = %d\n",
					 ssid_index, rtapd->radius->mbss_auth_serv_sock[ssid_index]);
		}
#else
		DBGPRINT(RT_DEBUG_TRACE, "rtapd->radius->auth_serv_sock = %d\n",
			 rtapd->radius->auth_serv_sock);
#endif
	}
}

void Handle_term(int sig, void *eloop_ctx, void *signal_ctx)
{
	DBGPRINT(RT_DEBUG_ERROR,"Signal %d received - terminating\n", sig);

	eloop_terminate();
}

#define AUTH_STARTUP_READY_TIMEOUT_SECONDS 15U
#define AUTH_STARTUP_READY_MAX_INTERRUPTS 8U

static int
wait_for_authenticator_ready(int startup_fd, unsigned char *startup_result)
{
	struct pollfd startup_poll;
	unsigned int waited_seconds = 0;
	unsigned int interruptions = 0;

	if (startup_fd < 0 || !startup_result) {
		errno = EINVAL;
		return -1;
	}

	startup_poll.fd = startup_fd;
	startup_poll.events = POLLIN | POLLHUP | POLLERR;
	while (waited_seconds < AUTH_STARTUP_READY_TIMEOUT_SECONDS) {
		int poll_status;

		startup_poll.revents = 0;
		poll_status = poll(&startup_poll, 1, 1000);
		if (poll_status < 0) {
			if (errno == EINTR &&
			    interruptions < AUTH_STARTUP_READY_MAX_INTERRUPTS) {
				++interruptions;
				continue;
			}
			if (errno == 0)
				errno = EIO;
			return -1;
		}
		if (poll_status == 0) {
			++waited_seconds;
			continue;
		}
		if (startup_poll.revents & (POLLIN | POLLHUP | POLLERR))
			return auth_startup_read_result(startup_fd, startup_result);
		errno = EIO;
		return -1;
	}

	errno = ETIMEDOUT;
	return -1;
}

static int
auth_register_event_loop_signals(void)
{
	if (eloop_register_signal(SIGINT, Handle_term, NULL) != 0)
		return -1;
	if (eloop_register_signal(SIGTERM, Handle_term, NULL) != 0)
		return -1;
	if (eloop_register_signal(SIGUSR1, Handle_usr1, NULL) != 0)
		return -1;
	if (eloop_register_signal(SIGHUP, Handle_usr1, NULL) != 0)
		return -1;
	return 0;
}

int main(int argc, char *argv[])
{
	struct hapd_interfaces interfaces;
	pid_t child_pid;
	int ret = 1, i;
	int c;
	pid_t auth_pid;
	int startup_pipe[2];
	char prefix_name[IFNAMSIZ+1] = {0};

	for (;;)
	{
		c = getopt(argc, argv, "d:i:h");
		if (c < 0)
			break;
		
		switch (c)
		{
		case 'd': 
			/* 	set Debug level -
					RT_DEBUG_OFF		0
					RT_DEBUG_ERROR		1
					RT_DEBUG_WARN		2
					RT_DEBUG_TRACE		3
					RT_DEBUG_INFO		4
			*/
			RTDebugLevel = (int)strtol(optarg, 0, 10);
			printf("Set debug level as %d\n", RTDebugLevel);
			break;
		case 'i':
			// Assign the wireless interface when support multiple cards
			snprintf(prefix_name, sizeof(prefix_name), "%s", optarg);
			break;
		case 'h':
		default:
			usage(argv[0]);
			break;
		}
	}

	c = (int)strlen(prefix_name);
	if (c > 1)
	{
		if (auth_prefix_last_byte_is_ascii_digit((unsigned char)prefix_name[c-1]))
			prefix_name[c-1] = '\0';
	}
	else
		strcpy(prefix_name, "ra");

	printf("Ralink DOT1X daemon, version = '%s', prefix_name = '%s'\n", dot1x_version, prefix_name);

	if (pipe(startup_pipe) != 0) {
		perror("Ralink 802.1X startup pipe");
		return 1;
	}

	child_pid = fork();
	if (child_pid < 0) {
		int fork_error = errno;
		close(startup_pipe[0]);
		close(startup_pipe[1]);
		errno = fork_error;
		perror("Ralink 802.1X fork");
		return 1;
	}

	if (child_pid == 0)
	{
		int startup_reported = 0;
		int eloop_initialized = 0;

		close(startup_pipe[0]);
		auth_pid = getpid();
		DBGPRINT(RT_DEBUG_TRACE, "Porcess ID = %d\n", auth_pid);
		openlog(argv[0], 0, LOG_DAEMON);

		interfaces.count = 1;
		interfaces.rtapd = malloc(sizeof(rtapd *));
		if (interfaces.rtapd == NULL) {
			DBGPRINT(RT_DEBUG_ERROR, "malloc failed\n");
			goto out;
		}
		interfaces.rtapd[0] = NULL;

		eloop_init(&interfaces);
		eloop_initialized = 1;
		if (auth_register_event_loop_signals() != 0) {
			perror("Ralink 802.1X signal registration");
			goto out;
		}

		interfaces.rtapd[0] = Apd_init(prefix_name);
		if (!interfaces.rtapd[0])
			goto out;
		if (Apd_setup_interface(interfaces.rtapd[0]) != 0)
			goto out;

		/* Register with the driver before publishing startup readiness. */
		if (RT_ioctl(interfaces.rtapd[0]->ioctl_sock, RT_PRIV_IOCTL,
			     (char *)&auth_pid, sizeof(int), prefix_name, 0,
			     RT_SET_APD_PID | OID_GET_SET_TOGGLE) != 0)
			goto out;
		if (auth_startup_write_result(startup_pipe[1], 0) != 0)
			goto out;
		startup_reported = 1;
		close(startup_pipe[1]);

		eloop_run();
		Apd_free_stas(interfaces.rtapd[0]);
		ret = auth_fatal_rollback_failure ? 1 : 0;

out:
		if (interfaces.rtapd) {
			for (i = 0; i < interfaces.count; i++) {
				if (!interfaces.rtapd[i])
					continue;
				Apd_cleanup(interfaces.rtapd[i]);
				free(interfaces.rtapd[i]);
			}
			free(interfaces.rtapd);
		}
		if (eloop_initialized)
			eloop_destroy();
		if (!startup_reported) {
			(void)auth_startup_write_result(startup_pipe[1], 1);
			close(startup_pipe[1]);
		}
		closelog();
		return ret;
	}

	/* The short-lived launcher succeeds only after the daemon child is ready. */
	{
		unsigned char startup_result = 1;
		int startup_status;
		int child_status;
		pid_t waited;

		close(startup_pipe[1]);
		startup_status = wait_for_authenticator_ready(
			startup_pipe[0], &startup_result);
		close(startup_pipe[0]);
		if (startup_status != 0) {
			int startup_error = errno;
			(void)kill(child_pid, SIGKILL);
			waited = auth_startup_waitpid_with_retry(
				child_pid, &child_status, 0,
				auth_startup_waitpid_system, NULL);
			if (waited != child_pid)
				perror("Ralink 802.1X child reap");
			errno = startup_error;
			perror("Ralink 802.1X child readiness");
			return 1;
		}
		if (startup_result != 0) {
			waited = auth_startup_waitpid_with_retry(
				child_pid, &child_status, 0,
				auth_startup_waitpid_system, NULL);
			if (waited != child_pid)
				perror("Ralink 802.1X child reap");
			return 1;
		}
	}

	return 0;
}

