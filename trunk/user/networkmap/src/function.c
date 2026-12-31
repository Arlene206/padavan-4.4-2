#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdarg.h>
#include <errno.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <netinet/in.h>

#include <netutils.h>
#include <ibox.h>

#include "networkmap.h"
#include "networkmap_packet_buffer_policy.h"
#include "networkmap_packet_string_policy.h"
#include "networkmap_peer_policy.h"
#include "networkmap_socket_timeout_policy.h"
#include "networkmap_http_status_policy.h"

extern unsigned int scan_now;


/***** ASUS routers detect function *****/
static int
asus_dd_query(struct in_addr *dst_ip, NET_CLIENT *pnet_client)
{
	NETWORKMAP_IBOX_PACKET_BUFFER packet_buffer;
	struct sockaddr_in own_saddr, dst_saddr, peer_addr;
	socklen_t peer_addr_len;
	struct timeval timeout;
	int sock_dd, recvlen, retry, dd_result, flag_one, socket_error;
	IBOX_COMM_PKT_HDR_EX dd_hdr;

	sock_dd = socket(AF_INET, SOCK_DGRAM, 0);
	if (sock_dd < 0)
	{
		NMP_DEBUG("DD: socket error.\n");
		return -1;
	}

	flag_one = 1;
	setsockopt(sock_dd, SOL_SOCKET, SO_REUSEADDR, (char *)&flag_one, sizeof(flag_one));

	memset(&own_saddr, 0, sizeof(own_saddr));
	own_saddr.sin_family = AF_INET;
	own_saddr.sin_port = htons(IBOX_CLI_PORT);
	own_saddr.sin_addr.s_addr = htonl(INADDR_ANY);
	if (bind(sock_dd, (struct sockaddr *)&own_saddr, sizeof(own_saddr)) < 0) {
		close(sock_dd);
		NMP_DEBUG_M("DD: bind error!\n");
		return -1;
	}

	timeout.tv_sec = 0;
	timeout.tv_usec = 500000;
	if (networkmap_socket_set_timeouts_with(setsockopt, sock_dd, &timeout) < 0) {
		socket_error = errno;
		close(sock_dd);
		errno = socket_error;
		NMP_DEBUG_M("DD: socket timeout setup failed: %s\n", strerror(errno));
		return -1;
	}

	/* initialize value in dest */
	memset(&dst_saddr, 0, sizeof(dst_saddr));
	memcpy(&dst_saddr.sin_addr, dst_ip, sizeof(struct in_addr));
	dst_saddr.sin_family = AF_INET;
	dst_saddr.sin_port = htons(IBOX_SRV_PORT);

	/* fill discovery header */
	memset(&dd_hdr, 0, sizeof(dd_hdr));
	dd_hdr.ServiceID = NET_SERVICE_ID_IBOX_INFO;
	dd_hdr.PacketType = NET_PACKET_TYPE_CMD;
	dd_hdr.OpCode = NET_CMD_ID_GETINFO;

	dd_result = 0;

	for (retry = 0; retry < 2; retry++) {
		if (networkmap_socket_sendto_exact(
			sock_dd, (char *)&dd_hdr, sizeof(dd_hdr),
			(struct sockaddr *)&dst_saddr, sizeof(dst_saddr)) < 0) {
			NMP_DEBUG_M("DD: send error!\n");
			break;
		}
		
		bzero(packet_buffer.data, sizeof(packet_buffer.data));
		memset(&peer_addr, 0, sizeof(peer_addr));
		peer_addr_len = (socklen_t)sizeof(peer_addr);
		recvlen = recvfrom(sock_dd, packet_buffer.data, sizeof(packet_buffer.data), MSG_TRUNC,
				   (struct sockaddr *)&peer_addr, &peer_addr_len);
		if (recvlen >= (int)(sizeof(IBOX_COMM_PKT_RES)+sizeof(PKT_GET_INFO)) &&
		    networkmap_discovery_datagram_fits((size_t)recvlen, sizeof(packet_buffer.data)) &&
		    networkmap_discovery_peer_matches(
			    &peer_addr, peer_addr_len, &dst_saddr)) {
			IBOX_COMM_PKT_RES_EX *dd_res = (IBOX_COMM_PKT_RES_EX *)packet_buffer.data;
			
			if (dd_res->ServiceID == NET_SERVICE_ID_IBOX_INFO &&
			    dd_res->PacketType == NET_PACKET_TYPE_RES &&
			    dd_res->OpCode == NET_CMD_ID_GETINFO) {
				PKT_GET_INFO *dd_info = (PKT_GET_INFO *)(packet_buffer.data+sizeof(IBOX_COMM_PKT_RES));
				
				dd_result = 1;
				
				pnet_client->type = 3; // ASUS AP
				
				NMP_DEBUG_M("DD: productID=%.*s\n",
			(int)sizeof(dd_info->ProductID), dd_info->ProductID);
				if (!pnet_client->device_name[0] &&
			    networkmap_fixed_field_is_nul_terminated(
				    dd_info->ProductID, sizeof(dd_info->ProductID)) &&
			    is_valid_hostname((const char *)dd_info->ProductID)) {
					memcpy(pnet_client->device_name, dd_info->ProductID, 18);
					pnet_client->device_name[18] = 0;
				}
				
				break;
			}
		}
		
		usleep(100000);
	}

	close(sock_dd);

	if (!dd_result) {
		NMP_DEBUG_M("DD timeout...\n");
		return -1;
	}

	return 0;
}

/***** HTTP Server detect function *****/
static int
http_query(struct in_addr *dst_ip, NET_CLIENT *pnet_client)
{
	int sock_http, recvlen, socket_error;
	size_t request_length;
	struct sockaddr_in dst_saddr;
	struct timeval timeout = {1, 0};
	char buffer[128] = {0};
	char response[NETWORKMAP_HTTP_STATUS_PREFIX_LENGTH + 1U] = {0};

	/* create socket */
	sock_http = socket(AF_INET, SOCK_STREAM, 0);
	if (sock_http < 0)
	{
		NMP_DEBUG("HTTP: socket error.\n");
		return -1;
	}

	/* initialize value in dest */
	memset(&dst_saddr, 0, sizeof(dst_saddr));
	memcpy(&dst_saddr.sin_addr, dst_ip, sizeof(struct in_addr));
	dst_saddr.sin_family = AF_INET;
	dst_saddr.sin_port = htons(HTTP_PORT);

	if (networkmap_socket_set_timeouts_with(setsockopt, sock_http, &timeout) < 0) {
		socket_error = errno;
		close(sock_http);
		errno = socket_error;
		NMP_DEBUG_M("HTTP: socket timeout setup failed: %s\n", strerror(errno));
		return -1;
	}

	/*
	 * SO_RCVTIMEO/SO_SNDTIMEO do not bound a blocking connect(). Use a
	 * nonblocking connect plus a finite writable wait, then restore the
	 * socket's original flags before the request/response exchange.
	 */
	if (networkmap_socket_connect_with_timeout(
		    sock_http, (const struct sockaddr *)&dst_saddr,
		    (socklen_t)sizeof(dst_saddr), &timeout,
		    fcntl, connect, select, getsockopt) < 0) {
		socket_error = errno > 0 ? errno : EIO;
		close(sock_http);
		errno = socket_error;
		NMP_DEBUG_M("HTTP: connect error: %s\n", strerror(errno));
		return -1;
	}

	if (networkmap_http_request_format(
		    buffer, sizeof(buffer), inet_ntoa(dst_saddr.sin_addr),
		    &request_length) < 0) {
		socket_error = errno > 0 ? errno : EIO;
		close(sock_http);
		errno = socket_error;
		NMP_DEBUG_M("HTTP: request formatting failed: %s\n", strerror(errno));
		return -1;
	}
	if (networkmap_socket_send_all_with(send, sock_http, buffer,
					    request_length, 0) < 0) {
		socket_error = errno;
		close(sock_http);
		errno = socket_error;
		NMP_DEBUG_M("HTTP: send request failed: %s\n", strerror(errno));
		return -1;
	}

	/*
	 * TCP recv() may return a short prefix even when the peer is sending a
	 * valid status line in several segments. MSG_WAITALL collects the fixed
	 * 13-byte status prefix; SO_RCVTIMEO still bounds the wait to one second.
	 */
	recvlen = recv(sock_http, response,
		     NETWORKMAP_HTTP_STATUS_PREFIX_LENGTH, MSG_WAITALL);
	if (networkmap_http_status_is_supported(response, (size_t)(recvlen > 0 ? recvlen : 0))) {
		NMP_DEBUG_M("Check http response: %s\n", response);
		NMP_DEBUG("Found HTTP!\n");
		pnet_client->http = 1;
	}

	close(sock_http);

	return 0;
}

/***** NBNS Name Query function *****/
static int
nbns_query(struct in_addr *src_ip, struct in_addr *dst_ip, NET_CLIENT *pnet_client)
{
	struct sockaddr_in own_saddr, dst_saddr, other_addr2;
	int sock_nbns, recvlen, retry, nbns_result, flag_one, socket_error;
	socklen_t other_addr_len2;
	struct timeval timeout;
	NETWORKMAP_NBNS_PACKET_BUFFER packet_buffer;
	char device_name[18];
	char sendbuf[50] = {0x87, 0x96, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00,
			    0x00, 0x00, 0x00, 0x00, 0x20, 0x43, 0x4b, 0x41,
			    0x41, 0x41, 0x41, 0x41, 0x41, 0x41, 0x41, 0x41,
			    0x41, 0x41, 0x41, 0x41, 0x41, 0x41, 0x41, 0x41,
			    0x41, 0x41, 0x41, 0x41, 0x41, 0x41, 0x41, 0x41,
			    0x41, 0x41, 0x41, 0x41, 0x41, 0x00, 0x00, 0x21,
			    0x00, 0x01};

	sock_nbns = socket(AF_INET, SOCK_DGRAM, 0);
	if (sock_nbns < 0)
	{
		NMP_DEBUG_M("NBNS: socket error.\n");
		return -1;
	}

	flag_one = 1;
	setsockopt(sock_nbns, SOL_SOCKET, SO_REUSEADDR, (char*)&flag_one, sizeof(flag_one));

	memset(&own_saddr, 0, sizeof(own_saddr));
	memcpy(&own_saddr.sin_addr, src_ip, sizeof(struct in_addr));
	own_saddr.sin_family = AF_INET;
	own_saddr.sin_port = htons(NBNS_PORT);

	if (bind(sock_nbns, (struct sockaddr *)&own_saddr, sizeof(own_saddr)) < 0)
	{
		NMP_DEBUG_M("NBNS: bind error.\n");
		close(sock_nbns);
		return -1;
	}

	timeout.tv_sec = 0;
	timeout.tv_usec = 500000;
	if (networkmap_socket_set_timeouts_with(setsockopt, sock_nbns, &timeout) < 0) {
		socket_error = errno;
		close(sock_nbns);
		errno = socket_error;
		NMP_DEBUG_M("NBNS: socket timeout setup failed: %s\n", strerror(errno));
		return -1;
	}

	memset(&dst_saddr, 0, sizeof(dst_saddr));
	memcpy(&dst_saddr.sin_addr, dst_ip, sizeof(struct in_addr));
	dst_saddr.sin_family = AF_INET;
	dst_saddr.sin_port = htons(NBNS_PORT);

	nbns_result = 0;
	bzero(device_name, sizeof(device_name));

	for (retry = 0; retry < 3; retry++)
	{
		if (networkmap_socket_sendto_exact(
			sock_nbns, sendbuf, sizeof(sendbuf),
			(struct sockaddr *)&dst_saddr, sizeof(dst_saddr)) < 0) {
			NMP_DEBUG_M("NBNS: send error!\n");
			break;
		}
		
		other_addr_len2 = sizeof(other_addr2);
		memset(&other_addr2, 0, sizeof(other_addr2));
		bzero(packet_buffer.data, sizeof(packet_buffer.data));
		recvlen = recvfrom(sock_nbns, packet_buffer.data, sizeof(packet_buffer.data), MSG_TRUNC, (struct sockaddr *)&other_addr2, &other_addr_len2);
		if (recvlen >= (int)offsetof(NBNS_RESPONSE, device_name1) &&
		    networkmap_discovery_datagram_fits((size_t)recvlen, sizeof(packet_buffer.data)))
		{
			NBNS_RESPONSE *nbns_rsp = (NBNS_RESPONSE *)packet_buffer.data;
			unsigned int complete_name_count = networkmap_nbns_complete_name_count(
				(size_t)recvlen, offsetof(NBNS_RESPONSE, device_name1),
				sizeof(nbns_rsp->device_name1) + sizeof(nbns_rsp->name_flags1),
				nbns_rsp->number_of_names, 4U);
			if (networkmap_discovery_peer_matches(
				    &other_addr2, other_addr_len2, &dst_saddr) &&
			    networkmap_nbns_response_header_matches(
				    nbns_rsp->transaction_id, nbns_rsp->flags,
				    sizeof(nbns_rsp->flags)) &&
			    (complete_name_count > 0U))
			{
				nbns_result = 1;
				
				// check Group indicator (0x80)
				if ( !(nbns_rsp->name_flags1[0] & 0x80) )
					memcpy(device_name, nbns_rsp->device_name1, 16);
				else if ( complete_name_count > 1U && !(nbns_rsp->name_flags2[0] & 0x80) )
					memcpy(device_name, nbns_rsp->device_name2, 16);
				else if ( complete_name_count > 2U && !(nbns_rsp->name_flags3[0] & 0x80) )
					memcpy(device_name, nbns_rsp->device_name3, 16);
				else if ( complete_name_count > 3U && !(nbns_rsp->name_flags4[0] & 0x80) )
					memcpy(device_name, nbns_rsp->device_name4, 16);
				
				break;
			}
		}
		
		usleep(100000);
	}

	close(sock_nbns);

	if (!nbns_result) {
		NMP_DEBUG_M("NBNS timeout...\n");
		return -1;
	}

	if (pnet_client->type == 6)
		pnet_client->type = 1; // PC

	if (device_name[0]) {
		device_name[17] = 0;
		NMP_DEBUG("NBNS Name: %s\n", device_name);
		if (!pnet_client->device_name[0] && is_valid_hostname(device_name))
			memcpy(pnet_client->device_name, device_name, 18);
	} else {
		NMP_DEBUG("NBNS: NO hostname!\n");
	}

	return 0;
}

void
find_all_app(struct in_addr *src_ip, struct in_addr *dst_ip, NET_CLIENT *pnet_client)
{
	/* check ASUS AP */
	asus_dd_query(dst_ip, pnet_client);

	if (scan_now == 0)
		return;

	/* check SMB server */
	if (pnet_client->type == 6 || !pnet_client->device_name[0])
		nbns_query(src_ip, dst_ip, pnet_client);

	if (scan_now == 0)
		return;

	/* check http server */
	http_query(dst_ip, pnet_client);
}

