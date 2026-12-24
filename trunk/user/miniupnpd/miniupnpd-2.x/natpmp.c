/* $Id: natpmp.c,v 1.53 2015/09/22 10:10:54 nanard Exp $ */
/* MiniUPnP project
 * (c) 2007-2015 Thomas Bernard
 * http://miniupnp.free.fr/ or http://miniupnp.tuxfamily.org/
 * This software is subject to the conditions detailed
 * in the LICENCE file provided within the distribution */
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <syslog.h>
#include <errno.h>
#include <limits.h>
#include <time.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/uio.h>

#include "macros.h"
#include "config.h"
#include "natpmp.h"
#include "upnpglobalvars.h"
#include "getifaddr.h"
#include "upnpredirect.h"
#include "commonrdr.h"
#include "upnputils.h"
#include "asyncsendto.h"
#include "miniupnpd_udp_receive_policy.h"
#include "miniupnpd_lease_time_policy.h"
#include "miniupnpd_natpmp_policy.h"
#include "miniupnpd_redirect_query_policy.h"

#ifdef ENABLE_NATPMP

int OpenAndConfNATPMPSocket(in_addr_t addr)
{
	int snatpmp;
	int i = 1;
	snatpmp = socket(PF_INET, SOCK_DGRAM, 0/*IPPROTO_UDP*/);
	if(snatpmp<0)
	{
		syslog(LOG_ERR, "%s: socket(): %m",
		       "OpenAndConfNATPMPSocket");
		return -1;
	}
	if(setsockopt(snatpmp, SOL_SOCKET, SO_REUSEADDR, &i, sizeof(i)) < 0)
	{
		syslog(LOG_WARNING, "%s: setsockopt(SO_REUSEADDR): %m",
		       "OpenAndConfNATPMPSocket");
	}
	if(!set_non_blocking(snatpmp))
	{
		syslog(LOG_WARNING, "%s: set_non_blocking(): %m",
		       "OpenAndConfNATPMPSocket");
	}
	{
		struct sockaddr_in natpmp_addr;
		memset(&natpmp_addr, 0, sizeof(natpmp_addr));
		natpmp_addr.sin_family = AF_INET;
		natpmp_addr.sin_port = htons(NATPMP_PORT);
		/*natpmp_addr.sin_addr.s_addr = INADDR_ANY; */
		natpmp_addr.sin_addr.s_addr = addr;
		if(bind(snatpmp, (struct sockaddr *)&natpmp_addr, sizeof(natpmp_addr)) < 0)
		{
			syslog(LOG_ERR, "%s: bind(): %m",
			       "OpenAndConfNATPMPSocket");
			close(snatpmp);
			return -1;
		}
	}
	return snatpmp;
}

int OpenAndConfNATPMPSockets(int * sockets)
{
	int i;
	struct lan_addr_s * lan_addr;
	for(i = 0, lan_addr = lan_addrs.lh_first;
	    lan_addr != NULL;
	    lan_addr = lan_addr->list.le_next)
	{
		sockets[i] = OpenAndConfNATPMPSocket(lan_addr->addr.s_addr);
		if(sockets[i] < 0)
			goto error;
		i++;
	}
	return 0;
error:
	while(--i >= 0)
	{
		close(sockets[i]);
		sockets[i] = -1;
	}
	return -1;
}

static void FillPublicAddressResponse(unsigned char * resp, in_addr_t senderaddr)
{
#ifndef MULTIPLE_EXTERNAL_IP
	struct in_addr external_addr;
#else
	struct lan_addr_s * lan_addr;
	int found = 0;
#endif
	/* The notification path reuses one response buffer for multiple LANs. */
	resp[3] = 0;
#ifndef MULTIPLE_EXTERNAL_IP
	UNUSED(senderaddr);
	memset(&external_addr, 0, sizeof(external_addr));

	if (use_ext_ip_addr) {
		if (inet_pton(AF_INET, use_ext_ip_addr, &external_addr) != 1 ||
		    external_addr.s_addr == INADDR_ANY) {
			syslog(LOG_ERR, "Invalid NAT-PMP external IPv4 address");
			resp[3] = 3;	/* Network Failure */
			memset(resp + 8, 0, sizeof(external_addr));
		} else {
			memcpy(resp + 8, &external_addr, sizeof(external_addr));
		}
	} else if (!ext_if_name || ext_if_name[0] == '\0') {
		resp[3] = 3;	/* Network Failure */
		memset(resp + 8, 0, sizeof(external_addr));
	} else if (getifaddr(ext_if_name, NULL, 0, &external_addr, NULL) < 0 ||
		   external_addr.s_addr == INADDR_ANY) {
		syslog(LOG_DEBUG, "Failed to get IPv4 address for interface %s", ext_if_name);
		resp[3] = 3;	/* Network Failure */
		memset(resp + 8, 0, sizeof(external_addr));
	} else {
		memcpy(resp + 8, &external_addr, sizeof(external_addr));
	}
#else
	for(lan_addr = lan_addrs.lh_first; lan_addr != NULL;
	    lan_addr = lan_addr->list.le_next) {
		if((senderaddr & lan_addr->mask.s_addr) ==
		   (lan_addr->addr.s_addr & lan_addr->mask.s_addr)) {
			found = 1;
			if (lan_addr->ext_ip_addr.s_addr == INADDR_ANY) {
				syslog(LOG_ERR,
				       "Invalid NAT-PMP external IPv4 address for matching LAN subnet");
				resp[3] = 3;	/* Network Failure */
				memset(resp + 8, 0, sizeof(struct in_addr));
			} else {
				memcpy(resp + 8, &lan_addr->ext_ip_addr,
				       sizeof(lan_addr->ext_ip_addr));
			}
			break;
		}
	}
	if (!found) {
		resp[3] = 3;	/* Network Failure: no matching LAN external address */
		memset(resp + 8, 0, sizeof(struct in_addr));
	}
#endif
}

/*
 * Receives NATPMP and PCP packets and stores them in msg_buff.
 * The sender information is stored in senderaddr.
 * Returns number of bytes recevied, even if number is negative.
 */
int ReceiveNATPMPOrPCPPacket(int s, struct sockaddr * senderaddr,
                             socklen_t * senderaddrlen,
                             struct sockaddr_in6 * receiveraddr,
                             unsigned char * msg_buff, size_t msg_buff_size)
{
#ifdef IPV6_PKTINFO
	struct iovec iov;
	union {
		struct cmsghdr align;
		unsigned char bytes[1000];
	} control;
	struct msghdr msg;
	int n;
	struct cmsghdr *h;

	iov.iov_base = msg_buff;
	iov.iov_len = msg_buff_size;
	memset(&msg, 0, sizeof(msg));
	msg.msg_iov = &iov;
	msg.msg_iovlen = 1;
	msg.msg_name = senderaddr;
	msg.msg_namelen = *senderaddrlen;
	msg.msg_control = control.bytes;
	msg.msg_controllen = sizeof(control.bytes);

	n = recvmsg(s, &msg, 0);
	if(n < 0) {
		/* EAGAIN, EWOULDBLOCK, EINTR : silently ignore (retry next time)
		 * other errors : log to LOG_ERR */
		if(errno != EAGAIN &&
		   errno != EWOULDBLOCK &&
		   errno != EINTR) {
			syslog(LOG_ERR, "recvmsg(natpmp): %m");
		}
		return n;
	}

	*senderaddrlen = msg.msg_namelen;
	if(!miniupnpd_udp_receive_is_complete(n, msg_buff_size, msg.msg_flags)) {
		syslog(LOG_WARNING, "%s: dropping truncated UDP datagram",
		       "ReceiveNATPMPOrPCPPacket");
		return -1;
	}

	if(receiveraddr) {
		memset(receiveraddr, 0, sizeof(struct sockaddr_in6));
	}
	for(h = CMSG_FIRSTHDR(&msg); h;
	    h = CMSG_NXTHDR(&msg, h)) {
		if(h->cmsg_level == IPPROTO_IPV6 && h->cmsg_type == IPV6_PKTINFO) {
			struct in6_pktinfo *ipi6;
			char tmp[INET6_ADDRSTRLEN];

			if(h->cmsg_len < CMSG_LEN(sizeof(*ipi6))) {
				errno = EMSGSIZE;
				syslog(LOG_WARNING, "%s: short IPV6_PKTINFO control message",
				       "ReceiveNATPMPOrPCPPacket");
				return -1;
			}
			ipi6 = (struct in6_pktinfo *)CMSG_DATA(h);
			syslog(LOG_DEBUG, "%s: packet destination: %s scope_id=%u",
			       "ReceiveNATPMPOrPCPPacket",
			       inet_ntop(AF_INET6, &ipi6->ipi6_addr, tmp, sizeof(tmp)),
			       ipi6->ipi6_ifindex);
			if(receiveraddr) {
				receiveraddr->sin6_addr = ipi6->ipi6_addr;
				receiveraddr->sin6_scope_id = ipi6->ipi6_ifindex;
				receiveraddr->sin6_family = AF_INET6;
				receiveraddr->sin6_port = htons(NATPMP_PORT);
			}
		}
	}
#else /* IPV6_PKTINFO */
	struct iovec iov;
	struct msghdr msg;
	int n;

	iov.iov_base = msg_buff;
	iov.iov_len = msg_buff_size;
	memset(&msg, 0, sizeof(msg));
	msg.msg_iov = &iov;
	msg.msg_iovlen = 1;
	msg.msg_name = senderaddr;
	msg.msg_namelen = *senderaddrlen;

	n = recvmsg(s, &msg, 0);
	if(n < 0) {
		/* EAGAIN, EWOULDBLOCK, EINTR : silently ignore (retry next time)
		 * other errors : log to LOG_ERR */
		if(errno != EAGAIN &&
		   errno != EWOULDBLOCK &&
		   errno != EINTR) {
			syslog(LOG_ERR, "recvmsg(natpmp): %m");
		}
		return n;
	}
	*senderaddrlen = msg.msg_namelen;
	if(!miniupnpd_udp_receive_is_complete(n, msg_buff_size, msg.msg_flags)) {
		syslog(LOG_WARNING, "%s: dropping truncated UDP datagram",
		       "ReceiveNATPMPOrPCPPacket");
		return -1;
	}
#endif /* IPV6_PKTINFO */

	return n;
}

static int
natpmp_delete_mapping_callback(void *context, unsigned short eport,
                               int proto)
{
	int result;
	int saved_errno;

	(void)context;
	errno = 0;
	result = _upnp_delete_redir(eport, proto);
	if (result < 0) {
		saved_errno = errno ? errno : EIO;
		syslog(LOG_ERR,
		       "NAT-PMP delete: failed to remove mapping eport %hu, protocol %s: %s",
		       eport, (proto == IPPROTO_TCP) ? "TCP" : "UDP",
		       strerror(saved_errno));
		errno = saved_errno;
		return -1;
	}
	syslog(LOG_INFO, "NAT-PMP %s port %hu mapping removed",
	       (proto == IPPROTO_TCP) ? "TCP" : "UDP", eport);
	return 0;
}

/** read the request from the socket, process it and then send the
 * response back.
 */
void ProcessIncomingNATPMPPacket(int s, unsigned char *msg_buff, int len,
		struct sockaddr_in *senderaddr)
{
	unsigned char *req=msg_buff;	/* request udp packet */
	unsigned char resp[32];	/* response udp packet */
	int resplen;
	int n = len;
	int address_errno;
	char senderaddrstr[16] = { 0 };

	if(!inet_ntop(AF_INET, &senderaddr->sin_addr,
			senderaddrstr, sizeof(senderaddrstr))) {
		address_errno = errno ? errno : EIO;
		syslog(LOG_ERR, "inet_ntop(natpmp): %s", strerror(address_errno));
		errno = address_errno;
		return;
	}

	syslog(LOG_INFO, "NAT-PMP request received from %s:%hu %dbytes",
	       senderaddrstr, ntohs(senderaddr->sin_port), n);

	if(n<2 || ((((req[1]-1)&~1)==0) && n<12)) {
		syslog(LOG_WARNING, "discarding NAT-PMP request (too short) %dBytes",
		       n);
		return;
	}
	if(req[1] & 128) {
		/* discarding NAT-PMP responses silently */
		return;
	}
	memset(resp, 0, sizeof(resp));
	resplen = 8;
	resp[1] = 128 + req[1];	/* response OPCODE is request OPCODE + 128 */
	/* setting response TIME STAMP :
	 * time elapsed since its port mapping table was initialized on
	 * startup or reset for any other reason */
	WRITENU32(resp+4, time(NULL) - startup_time);
	if(req[0] > 0) {
		/* invalid version */
		syslog(LOG_WARNING, "unsupported NAT-PMP version : %u",
		       (unsigned)req[0]);
		resp[3] = 1;	/* unsupported version */
	} else switch(req[1]) {
	case 0:	/* Public address request */
		syslog(LOG_INFO, "NAT-PMP public address request");
		FillPublicAddressResponse(resp, senderaddr->sin_addr.s_addr);
		resplen = 12;
		break;
	case 1:	/* UDP port mapping request */
	case 2:	/* TCP port mapping request */
		{
			unsigned short iport;	/* private port */
			unsigned short eport;	/* public port */
			uint32_t lifetime; 		/* lifetime=0 => remove port mapping */
			int r;
			int proto;
			unsigned int timestamp;

			iport = READNU16(req+4);
			eport = READNU16(req+6);
			lifetime = READNU32(req+8);
			proto = (req[1]==1)?IPPROTO_UDP:IPPROTO_TCP;
			syslog(LOG_INFO, "NAT-PMP port mapping request : "
			                 "%hu->%s:%hu %s lifetime=%us",
			                 eport, senderaddrstr, iport,
			                 (req[1]==1)?"udp":"tcp", lifetime);
			/* TODO: accept port mapping if iport ok but eport not ok
			 * (and set eport correctly) */
			if(lifetime == 0) {
				/* remove the mapping */
				/* RFC6886 :
				 * A client MAY also send an explicit packet to request deletion of a
				 * mapping that is no longer needed. A client requests explicit
				 * deletion of a mapping by sending a message to the NAT gateway
				 * requesting the mapping, with the Requested Lifetime in Seconds set to
				 * zero. The Suggested External Port MUST be set to zero by the client
				 * on sending, and MUST be ignored by the gateway on reception. */
				int index = 0;
				int snapshot_complete = 1;
				int unauthorized_mapping = 0;
				size_t delete_failures;
				unsigned short eport2, iport2;
				char iaddr2[16];
				int proto2;
				char desc[64];
				struct miniupnpd_natpmp_delete_plan delete_plan;
				miniupnpd_natpmp_delete_plan_init(&delete_plan);
				eport = 0; /* to indicate correct removing of port mapping */

				/*
				 * Stage the complete delete set before changing firewall state.
				 * An nft cache refresh or indexed listing can fail after returning
				 * earlier rows; deleting while scanning would partially apply a
				 * lifetime-zero request against an incomplete table snapshot.
				 */
				for (;;) {
					int lookup_result;
					desc[0] = '\0';
					errno = 0;
					lookup_result = get_redirect_rule_by_index(index, 0,
					          &eport2, iaddr2, sizeof(iaddr2),
						  &iport2, &proto2,
						  desc, sizeof(desc),
				          0, 0, &timestamp, 0, 0);
					if (lookup_result < 0) {
						if (miniupnpd_redirect_query_is_backend_error(lookup_result, errno)) {
							syslog(LOG_ERR, "NAT-PMP delete: failed to read mapping table: %s",
							       strerror(errno));
							resp[3] = 3; /* Network failure */
							snapshot_complete = 0;
						}
						break;
					}
					syslog(LOG_DEBUG, "%d %d %hu->'%s':%hu '%s'",
					       index, proto2, eport2, iaddr2, iport2, desc);
					{
						int client_matches = (0 == strcmp(iaddr2, senderaddrstr));
						int natpmp_mapping = miniupnpd_natpmp_description_is_owned(desc);

						if (miniupnpd_natpmp_delete_mapping_matches(
							    proto2, iport2, proto, iport)) {
							if (miniupnpd_natpmp_delete_mapping_is_owned(
								    client_matches, natpmp_mapping)) {
								if (miniupnpd_natpmp_delete_plan_append(
									    &delete_plan, eport2, proto2) < 0) {
							syslog(LOG_ERR, "NAT-PMP delete: could not stage mapping list: %s",
							       strerror(errno ? errno : ENOMEM));
							resp[3] = 3; /* Network failure */
								snapshot_complete = 0;
								break;
								}
							} else if (client_matches) {
								/* Leave non-NAT-PMP mappings untouched and report refused. */
								unauthorized_mapping = 1;
							}
						}
					}
					if (index == INT_MAX) {
						errno = EOVERFLOW;
						syslog(LOG_ERR, "NAT-PMP delete: mapping table index overflow");
						resp[3] = 3; /* Network failure */
						snapshot_complete = 0;
						break;
					}
					index++;
				}

				/* A failed or partial snapshot must never trigger firewall deletes. */
				if (snapshot_complete && resp[3] == 0) {
					if (miniupnpd_natpmp_delete_plan_apply(
						    &delete_plan, natpmp_delete_mapping_callback,
						    NULL, &delete_failures) < 0) {
						syslog(LOG_ERR,
						       "NAT-PMP delete: %lu mapping(s) could not be removed",
						       (unsigned long)delete_failures);
						resp[3] = 3; /* Network failure */
					}
					if (unauthorized_mapping && resp[3] == 0)
						resp[3] = 2; /* Not Authorized/Refused */
				}
				miniupnpd_natpmp_delete_plan_reset(&delete_plan);
			} else if(iport==0) {
				resp[3] = 2;	/* Not Authorized/Refused */
			} else { /* iport > 0 && lifetime > 0 */
				unsigned short eport_first = 0;
				int any_eport_allowed = 0;
				int existing_mapping_found = 0;
				int existing_mapping_owned = 0;
				unsigned int existing_mapping_lifetime = 0;
				int mapping_index = 0;
				int mapping_lookup_result;
				int mapping_lookup_errno;
				unsigned short mapping_eport, mapping_iport;
				int mapping_proto;
				char mapping_iaddr[16];
				char mapping_desc[128];
				char mapping_rhost[16];
				char desc[64];

				/*
				 * A client may retransmit its initial suggested port after
				 * the gateway's alternate-port response was lost. Recover the
				 * actual assigned port before attempting another allocation.
				 */
				for (;;) {
					mapping_iaddr[0] = '\0';
					mapping_desc[0] = '\0';
					mapping_rhost[0] = '\0';
					timestamp = 0;
					errno = 0;
					mapping_lookup_result = get_redirect_rule_by_index(
						mapping_index, 0, &mapping_eport,
						mapping_iaddr, sizeof(mapping_iaddr),
						&mapping_iport, &mapping_proto,
						mapping_desc, sizeof(mapping_desc),
						mapping_rhost, sizeof(mapping_rhost),
						&timestamp, 0, 0);
					mapping_lookup_errno = errno;
					if (mapping_lookup_result < 0) {
						if (miniupnpd_redirect_query_is_backend_error(
							    mapping_lookup_result, mapping_lookup_errno)) {
							if (mapping_lookup_errno == 0)
								mapping_lookup_errno = EIO;
							syslog(LOG_ERR,
							       "NAT-PMP retry: could not inspect existing mapping table: %s",
							       strerror(mapping_lookup_errno));
							errno = mapping_lookup_errno;
							resp[3] = 3; /* Network Failure */
						}
						break;
					}
					mapping_iaddr[sizeof(mapping_iaddr) - 1] = '\0';
					mapping_desc[sizeof(mapping_desc) - 1] = '\0';
					mapping_rhost[sizeof(mapping_rhost) - 1] = '\0';
					if (miniupnpd_natpmp_existing_mapping_matches(
						    mapping_iaddr, senderaddrstr,
						    mapping_proto, mapping_iport,
						    proto, iport, mapping_rhost)) {
						existing_mapping_found = 1;
						existing_mapping_owned =
							miniupnpd_natpmp_description_is_owned(mapping_desc);
						eport = mapping_eport;
						break;
					}
					if (mapping_index == INT_MAX) {
						errno = EOVERFLOW;
						syslog(LOG_ERR,
						       "NAT-PMP retry: mapping table index overflow");
						resp[3] = 3; /* Network Failure */
						break;
					}
					mapping_index++;
				}

				if (existing_mapping_found) {
					/* Re-check current permissions before acknowledging it. */
					if (!check_upnp_rule_against_permissions(
						    upnppermlist, num_upnpperm, eport,
						    senderaddr->sin_addr, iport)) {
						syslog(LOG_INFO,
						       "NAT-PMP retry denied by permissions for port %hu",
						       eport);
						resp[3] = 2; /* Not Authorized/Refused */
					} else if (existing_mapping_owned) {
						/*
						 * Preserve both the existing description and its
						 * backend-specific wildcard remote-host spelling.
						 */
						errno = 0;
						r = upnp_redirect(
							mapping_rhost[0] ? mapping_rhost : NULL,
							eport, senderaddrstr, iport,
							(proto==IPPROTO_TCP)?"TCP":"UDP",
							mapping_desc, lifetime);
						if (r == -3) {
							resp[3] = 2; /* Not Authorized/Refused */
						} else if (r < 0) {
							if (errno == 0)
								errno = EIO;
							syslog(LOG_ERR,
							       "Failed to renew existing NAT-PMP mapping %hu %s->%s:%hu: %s",
							       eport, (proto==IPPROTO_TCP)?"tcp":"udp",
							       senderaddrstr, iport, strerror(errno));
							resp[3] = 3; /* Network Failure */
						}
					} else if (timestamp != 0) {
						/*
						 * Do not claim a longer NAT-PMP lease than a finite
						 * UPnP-created or otherwise unowned mapping actually has.
						 */
						if (miniupnpd_natpmp_existing_mapping_lifetime(
							    lifetime, timestamp,
							    &existing_mapping_lifetime) != 0) {
							int saved_errno = errno ? errno : EIO;
							syslog(LOG_ERR,
							       "NAT-PMP retry: could not calculate existing mapping lifetime: %s",
							       strerror(saved_errno));
							errno = saved_errno;
							resp[3] = 3; /* Network Failure */
						} else {
							lifetime = existing_mapping_lifetime;
						}
					}
				} else if (resp[3] == 0) {
				if(eport==0)	/* if no suggested external port, use same a internal port */
					eport = iport;
				while(resp[3] == 0) {
					if(eport_first == 0) { /* first time in loop */
						eport_first = eport;
					} else if(eport == eport_first) { /* no eport available */
						if(any_eport_allowed == 0) { /* all eports rejected by permissions */
							syslog(LOG_ERR, "No allowed eport for NAT-PMP %hu %s->%s:%hu",
							       eport, (proto==IPPROTO_TCP)?"tcp":"udp", senderaddrstr, iport);
							resp[3] = 2;	/* Not Authorized/Refused */
						} else { /* at least one eport allowed (but none available) */
							syslog(LOG_ERR, "Failed to find available eport for NAT-PMP %hu %s->%s:%hu",
							       eport, (proto==IPPROTO_TCP)?"tcp":"udp", senderaddrstr, iport);
							resp[3] = 4;	/* Out of resources */
						}
						break;
					}
					if(!check_upnp_rule_against_permissions(upnppermlist, num_upnpperm, eport, senderaddr->sin_addr, iport)) {
						eport++;
						if(eport == 0) eport++; /* skip port zero */
						continue;
					}
					any_eport_allowed = 1;	/* at least one eport is allowed */
					snprintf(desc, sizeof(desc), "NAT-PMP %hu %s",
					         eport, (proto==IPPROTO_TCP)?"tcp":"udp");
					errno = 0;
					r = upnp_redirect(NULL, eport, senderaddrstr, iport,
					                  (proto==IPPROTO_TCP)?"TCP":"UDP",
					                  desc, lifetime);
					if (miniupnpd_natpmp_redirect_result_is_retryable(r)) {
						syslog(LOG_INFO, "NAT-PMP external port %hu is occupied; trying next port",
						       eport);
						eport++;
						if(eport == 0) eport++; /* skip port zero */
						continue;
					}
					if (r == -3) {
						syslog(LOG_ERR, "NAT-PMP mapping permission check failed for port %hu",
						       eport);
						resp[3] = 2; /* Not Authorized/Refused */
					} else if (r < 0) {
						if (errno == 0)
							errno = EIO;
						syslog(LOG_ERR, "Failed to add or renew NAT-PMP %hu %s->%s:%hu: %s",
						       eport, (proto==IPPROTO_TCP)?"tcp":"udp",
						       senderaddrstr, iport, strerror(errno));
						resp[3] = 3; /* Network failure */
					}
					break;
				}
				}
			}
			miniupnpd_natpmp_clear_failed_mapping_fields(resp[3], &eport, &lifetime);
WRITENU16(resp+8, iport);	/* private port */
			WRITENU16(resp+10, eport);	/* public port */
			WRITENU32(resp+12, lifetime);	/* Port Mapping lifetime */
		}
		resplen = 16;
		break;
	default:
		resp[3] = 5;	/* Unsupported OPCODE */
	}
	n = sendto_or_schedule(s, resp, resplen, 0,
	           (struct sockaddr *)senderaddr, sizeof(*senderaddr));
	if(n<0) {
		syslog(LOG_DEBUG, "sendto(natpmp): %m");
	} else if(n<resplen) {
		syslog(LOG_ERR, "sendto(natpmp): sent only %d bytes out of %d",
		       n, resplen);
	}
}

/* SendNATPMPPublicAddressChangeNotification()
 * should be called when the public IP address changed */
void SendNATPMPPublicAddressChangeNotification(int * sockets, int n_sockets)
{
	struct sockaddr_in sockname;
	unsigned char notif[12];
	int j, n;

	notif[0] = 0;	/* vers */
	notif[1] = 128;	/* OP code */
	notif[2] = 0;	/* result code */
	notif[3] = 0;	/* result code */
	/* seconds since "start of epoch" :
	 * time elapsed since the port mapping table was initialized on
	 * startup or reset for any other reason */
	WRITENU32(notif+4, time(NULL) - startup_time);
#ifndef MULTIPLE_EXTERNAL_IP
	FillPublicAddressResponse(notif, 0);
	if(notif[3])
	{
		syslog(LOG_WARNING, "%s: cannot get public IP address, stopping",
		       "SendNATPMPPublicAddressChangeNotification");
		return;
	}
#endif
	memset(&sockname, 0, sizeof(struct sockaddr_in));
    sockname.sin_family = AF_INET;
    sockname.sin_addr.s_addr = inet_addr(NATPMP_NOTIF_ADDR);

	for(j=0; j<n_sockets; j++)
	{
		if(sockets[j] < 0)
			continue;
#ifdef MULTIPLE_EXTERNAL_IP
		{
			struct lan_addr_s * lan_addr = lan_addrs.lh_first;
			int i;
			for(i=0; i<j; i++)
				lan_addr = lan_addr->list.le_next;
			FillPublicAddressResponse(notif, lan_addr->addr.s_addr);
		}
#endif
		/* Port to use in 2006 version of the NAT-PMP specification */
    	sockname.sin_port = htons(NATPMP_PORT);
		n = sendto_or_schedule(sockets[j], notif, 12, 0,
		           (struct sockaddr *)&sockname, sizeof(struct sockaddr_in));
		if(n < 0)
		{
			syslog(LOG_ERR, "%s: sendto(s_udp=%d): %m",
			       "SendNATPMPPublicAddressChangeNotification", sockets[j]);
			return;
		}
		/* Port to use in 2008 version of the NAT-PMP specification */
    	sockname.sin_port = htons(NATPMP_NOTIF_PORT);
		n = sendto_or_schedule(sockets[j], notif, 12, 0,
		           (struct sockaddr *)&sockname, sizeof(struct sockaddr_in));
		if(n < 0)
		{
			syslog(LOG_ERR, "%s: sendto(s_udp=%d): %m",
			       "SendNATPMPPublicAddressChangeNotification", sockets[j]);
			return;
		}
	}
}

#endif /* ENABLE_NATPMP */
