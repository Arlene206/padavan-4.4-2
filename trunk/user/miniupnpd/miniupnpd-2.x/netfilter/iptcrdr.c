/* $Id: iptcrdr.c,v 1.59 2016/03/08 09:23:52 nanard Exp $ */
/* MiniUPnP project
 * http://miniupnp.free.fr/ or http://miniupnp.tuxfamily.org/
 * (c) 2006-2016 Thomas Bernard
 * This software is subject to the conditions detailed
 * in the LICENCE file provided within the distribution */
#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <syslog.h>
#include <sys/errno.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <dlfcn.h>
#ifdef IPTABLES_143
#include <xtables.h>
#endif
#include <linux/netfilter/xt_DSCP.h>
#include <libiptc/libiptc.h>

#include <linux/version.h>

#ifdef IPTABLES_143
/* IPTABLES API version >= 1.4.3 */

/* added in order to compile on gentoo :
 * http://miniupnp.tuxfamily.org/forum/viewtopic.php?p=2183 */
#define BUILD_BUG_ON_ZERO(e) (sizeof(struct { int:-!!(e); }))
#define __must_be_array(a) \
	BUILD_BUG_ON_ZERO(__builtin_types_compatible_p(typeof(a), typeof(&a[0])))
#define ARRAY_SIZE(arr) (sizeof(arr) / sizeof((arr)[0]) + __must_be_array(arr))
#define LIST_POISON2  ((void *) 0x00200200 )

#if 0
#include <linux/netfilter/nf_nat.h>
#else
#include "tiny_nf_nat.h"
#endif
#define ip_nat_multi_range	nf_nat_multi_range
#define ip_nat_range		nf_nat_range
#define IPTC_HANDLE		struct iptc_handle *
#else
/* IPTABLES API version < 1.4.3 */
#if LINUX_VERSION_CODE < KERNEL_VERSION(2,6,22)
#include <linux/netfilter/nf_nat.h>
#else
#if 0
#include <linux/netfilter/nf_nat.h>
#else
#include "tiny_nf_nat.h"
#endif
#endif
#define IPTC_HANDLE		iptc_handle_t
#endif

/* IPT_ALIGN was renamed XT_ALIGN in iptables-1.4.11 */
#ifndef IPT_ALIGN
#define IPT_ALIGN XT_ALIGN
#endif

#include "../macros.h"
#include "../config.h"
#include "iptcrdr.h"
#include "iptcrdr_allocation_policy.h"
#include "iptcrdr_capacity_policy.h"
#include "iptcrdr_update_policy.h"
#include "miniupnpd_redirect_desc_policy.h"
#include "../upnpglobalvars.h"
#include "../miniupnpd_redirect_cleanup_policy.h"
#include "../miniupnpd_peer_metadata_policy.h"
#include "ipt_tcp_match_policy.h"

/* local functions declarations */
static int
addnatrule(int proto, unsigned short eport,
           const char * iaddr, unsigned short iport,
           const char * rhost);

static int
add_filter_rule(int proto, const char * rhost,
                const char * iaddr, unsigned short iport);

#ifdef ENABLE_PORT_TRIGGERING
static int
addmasqueraderule(int proto,
           unsigned short eport,
           const char * iaddr, unsigned short iport,
           const char * rhost/*, const char * extif*/);
#endif /* ENABLE_PORT_TRIGGERING */

static int
addpeernatrule(int proto,
           const char * eaddr, unsigned short eport,
           const char * iaddr, unsigned short iport,
           const char * rhost, unsigned short rport);

static int
addpeerdscprule(int proto, unsigned char dscp,
           const char * iaddr, unsigned short iport,
           const char * rhost, unsigned short rport);

/* dummy init and shutdown functions
 * Only test iptc_init() */
static struct miniupnpd_peer_metadata *peer_metadata_list;

static int
miniupnpd_clear_stale_peer_rules(void)
{
	unsigned short eport, iport, rport;
	int proto;
	struct miniupnpd_peer_rule_key peer_key;
	int result;
	int saved_errno;

	for (;;) {
		errno = 0;
		result = get_peer_rule_by_index(
			0, NULL, &eport, NULL, 0, &iport, &proto,
			NULL, 0, NULL, 0, &rport, NULL, NULL, NULL, &peer_key);
		if (result < 0) {
			if (errno == ENOENT)
				return 0;
			saved_errno = errno ? errno : EIO;
			syslog(LOG_ERR,
			       "could not enumerate stale PCP PEER rules during initialization: %s",
			       strerror(saved_errno));
			errno = saved_errno;
			return -1;
		}
		if (delete_peer_redirect_rule_ex(&peer_key) != 0) {
			saved_errno = errno ? errno : EIO;
			syslog(LOG_ERR,
			       "could not remove stale PCP PEER mapping %hu/%d: %s",
			       eport, proto, strerror(saved_errno));
			errno = saved_errno;
			return -1;
		}
	}
}

int init_redirect(void)
{
	IPTC_HANDLE h;

	miniupnpd_peer_metadata_clear(&peer_metadata_list);
	h = iptc_init("nat");
	if(!h) {
		syslog(LOG_ERR, "iptc_init() failed : %s",
		       iptc_strerror(errno));
		return -1;
	}
#ifdef IPTABLES_143
	iptc_free(h);
#else
	iptc_free(&h);
#endif
	/*
	 * PCP PEER descriptions and expiry timestamps are process-local sidecar
	 * data. Kernel SNAT rules left by a previous daemon instance cannot be
	 * safely treated as permanent after that metadata has disappeared.
	 */
	return miniupnpd_clear_stale_peer_rules();
}

void shutdown_redirect(void)
{
	miniupnpd_peer_metadata_clear(&peer_metadata_list);
}

/* convert an ip address to string */
static int snprintip(char * dst, size_t size, uint32_t ip)
{
	return snprintf(dst, size,
	       "%u.%u.%u.%u", ip >> 24, (ip >> 16) & 0xff,
	       (ip >> 8) & 0xff, ip & 0xff);
}

/* netfilter cannot store redirection descriptions, so we use our
 * own structure to store them */
struct rdr_desc {
	struct rdr_desc * next;
	unsigned int timestamp;
	unsigned short eport;
	short proto;
	char str[];
};

/* pointer to the chained list where descriptions are stored */
static struct rdr_desc * rdr_desc_list = 0;

/* Allocate mapping metadata before touching the firewall tables. */
static struct rdr_desc *
prepare_redirect_desc(unsigned short eport, int proto,
                      const char * desc, unsigned int timestamp)
{
	struct rdr_desc * p;
	size_t l;
	int saved_errno;

	if(!desc)
		desc = "miniupnpd";
	l = strlen(desc) + 1;
	p = miniupnpd_redirect_desc_allocate(sizeof(*p), l, malloc);
	if(!p)
	{
		saved_errno = errno ? errno : ENOMEM;
		syslog(LOG_ERR, "prepare_redirect_desc(): allocation failed");
		errno = saved_errno;
		return NULL;
	}
	p->next = NULL;
	p->timestamp = timestamp;
	p->eport = eport;
	p->proto = (short)proto;
	memcpy(p->str, desc, l);
	return p;
}

/* delete a description from the list */
static void
del_redirect_desc(unsigned short eport, int proto)
{
	struct rdr_desc * p, * last;
	p = rdr_desc_list;
	last = 0;
	while(p)
	{
		if(p->eport == eport && p->proto == proto)
		{
			if(!last)
				rdr_desc_list = p->next;
			else
				last->next = p->next;
			free(p);
			return;
		}
		last = p;
		p = p->next;
	}
}

/* Publication cannot fail after the matching firewall update commits. */
static void
publish_redirect_desc(struct rdr_desc * p)
{
	if(!p)
		return;
	p->next = rdr_desc_list;
	rdr_desc_list = p;
}

static void
replace_redirect_desc(unsigned short eport, int proto, struct rdr_desc * p)
{
	del_redirect_desc(eport, proto);
	publish_redirect_desc(p);
}

/* go through the list to find the description */
static void
get_redirect_desc(unsigned short eport, int proto,
                  char * desc, int desclen,
                  unsigned int * timestamp)
{
	struct rdr_desc * p;
	for(p = rdr_desc_list; p; p = p->next)
	{
		if(p->eport == eport && p->proto == (short)proto)
		{
			if (desc && desclen > 0)
				(void)miniupnpd_redirect_desc_copy_bounded(
					desc, (size_t)desclen, p->str);
			if(timestamp)
				*timestamp = p->timestamp;
			return;
		}
	}
	/* if no description was found, return miniupnpd as default */
	if (desc && desclen > 0)
		(void)miniupnpd_redirect_desc_copy_bounded(
			desc, (size_t)desclen, "miniupnpd");
	if(timestamp)
		*timestamp = 0;
}

/* add_redirect_rule2() */
int
add_redirect_rule2(const char * ifname,
                   const char * rhost, unsigned short eport,
                   const char * iaddr, unsigned short iport, int proto,
				   const char * desc, unsigned int timestamp)
{
	int r;
	struct rdr_desc * desc_entry;
	UNUSED(ifname);

	desc_entry = prepare_redirect_desc(eport, proto, desc, timestamp);
	if(!desc_entry)
		return -1;

	r = addnatrule(proto, eport, iaddr, iport, rhost);
	if(r >= 0) {
		publish_redirect_desc(desc_entry);
		desc_entry = NULL;
#ifdef ENABLE_PORT_TRIGGERING
		/* http://www.netfilter.org/documentation/HOWTO/NAT-HOWTO-6.html#ss6.3
		 * The default behavior is to alter the connection as little
		 * as possible, within the constraints of the rule given by
		 * the user.
		 * This means we won't remap ports unless we have to. */
		if(iport != eport) {
			/* TODO : check if this should be done only with UDP */
			r = addmasqueraderule(proto, eport, iaddr, iport, rhost/*, ifname*/);
			if(r < 0) {
				syslog(LOG_NOTICE, "add_redirect_rule2(): addmasqueraderule returned %d", r);
			}
		}
#endif /* ENABLE_PORT_TRIGGERING */
	}
	free(desc_entry);
	return r;
}

/* add_peer_redirect_rule2() */
int
add_peer_redirect_rule2(const char * ifname,
                   const char * rhost, unsigned short rport,
                   const char * eaddr, unsigned short eport,
                   const char * iaddr, unsigned short iport, int proto,
                   const char * desc, unsigned int timestamp)
{
	int r;
	struct in_addr external_address, internal_address, remote_address;
	struct miniupnpd_peer_rule_key peer_key;
	struct miniupnpd_peer_metadata *metadata;
	UNUSED(ifname);

	if ((proto != IPPROTO_TCP && proto != IPPROTO_UDP) ||
	    eaddr == NULL || iaddr == NULL || rhost == NULL ||
	    inet_aton(eaddr, &external_address) == 0 ||
	    inet_aton(iaddr, &internal_address) == 0 ||
	    inet_aton(rhost, &remote_address) == 0) {
		errno = EINVAL;
		return -1;
	}
	peer_key.eaddr = external_address.s_addr;
	peer_key.iaddr = internal_address.s_addr;
	peer_key.rhost = remote_address.s_addr;
	peer_key.eport = eport;
	peer_key.iport = iport;
	peer_key.rport = rport;
	peer_key.proto = (uint8_t)proto;
	if (!miniupnpd_peer_rule_key_is_usable(&peer_key)) {
		errno = EINVAL;
		return -1;
	}
	metadata = miniupnpd_peer_metadata_prepare(&peer_key, desc, timestamp);
	if (metadata == NULL)
		return -1;

	r = addpeernatrule(proto, eaddr, eport, iaddr, iport, rhost, rport);
	if (r >= 0) {
		miniupnpd_peer_metadata_publish(&peer_metadata_list, metadata);
		metadata = NULL;
	}
	free(metadata);
	return r;
}

int
add_peer_dscp_rule2(const char * ifname,
                   const char * rhost, unsigned short rport,
                   unsigned char dscp,
                   const char * iaddr, unsigned short iport, int proto,
                   const char * desc, unsigned int timestamp)
{
	int r;
	UNUSED(ifname);
	UNUSED(desc);
	UNUSED(timestamp);

	r = addpeerdscprule(proto, dscp, iaddr, iport, rhost, rport);
/* Peer DSCP rules do not own a redirect description record. */
	return r;
}

int
add_filter_rule2(const char * ifname,
                 const char * rhost, const char * iaddr,
                 unsigned short eport, unsigned short iport,
                 int proto, const char * desc)
{
	UNUSED(ifname);
	UNUSED(eport);
	UNUSED(desc);

	return add_filter_rule(proto, rhost, iaddr, iport);
}

/* get_redirect_rule()
 * returns -1 if the rule is not found */
int
get_redirect_rule(const char * ifname, unsigned short eport, int proto,
                  char * iaddr, int iaddrlen, unsigned short * iport,
                  char * desc, int desclen,
                  char * rhost, int rhostlen,
                  unsigned int * timestamp,
                  u_int64_t * packets, u_int64_t * bytes)
{
	return get_nat_redirect_rule(miniupnpd_nat_chain,
	                             ifname, eport, proto,
	                             iaddr, iaddrlen, iport,
	                             desc, desclen,
	                             rhost, rhostlen,
	                             timestamp, packets, bytes);
}

int
get_nat_redirect_rule(const char * nat_chain_name, const char * ifname, unsigned short eport, int proto,
                  char * iaddr, int iaddrlen, unsigned short * iport,
                  char * desc, int desclen,
                  char * rhost, int rhostlen,
                  unsigned int * timestamp,
                  u_int64_t * packets, u_int64_t * bytes)
{
	int r = -1;
	IPTC_HANDLE h;
	const struct ipt_entry * e;
	const struct ipt_entry_target * target;
	const struct ip_nat_multi_range * mr;
	const struct ipt_entry_match *match;
	UNUSED(ifname);

	errno = 0;
	h = iptc_init("nat");
	if(!h)
	{
		syslog(LOG_ERR, "%s() : iptc_init() failed : %s",
		       "get_nat_redirect_rule", iptc_strerror(errno));
		if (errno == 0)
			errno = EIO;
		return -1;
	}
	if(!iptc_is_chain(nat_chain_name, h))
	{
		syslog(LOG_ERR, "chain %s not found", nat_chain_name);
	}
	else
	{
#ifdef IPTABLES_143
		for(e = iptc_first_rule(nat_chain_name, h);
		    e;
			e = iptc_next_rule(e, h))
#else
		for(e = iptc_first_rule(nat_chain_name, &h);
		    e;
			e = iptc_next_rule(e, &h))
#endif
		{
			if(proto==e->ip.proto)
			{
				match = (const struct ipt_entry_match *)&e->elems;
				if(0 == strncmp(match->u.user.name, "tcp", IPT_FUNCTION_MAXNAMELEN))
				{
					const struct ipt_tcp * info;
					info = (const struct ipt_tcp *)match->data;
					if(eport != info->dpts[0])
						continue;
				}
				else
				{
					const struct ipt_udp * info;
					info = (const struct ipt_udp *)match->data;
					if(eport != info->dpts[0])
						continue;
				}
				target = (void *)e + e->target_offset;
				/* target = ipt_get_target(e); */
				mr = (const struct ip_nat_multi_range *)&target->data[0];
				snprintip(iaddr, iaddrlen, ntohl(mr->range[0].min_ip));
				*iport = ntohs(mr->range[0].min.all);
				get_redirect_desc(eport, proto, desc, desclen, timestamp);
				if(packets)
					*packets = e->counters.pcnt;
				if(bytes)
					*bytes = e->counters.bcnt;
				/* rhost */
				if(e->ip.src.s_addr && rhost) {
					snprintip(rhost, rhostlen, ntohl(e->ip.src.s_addr));
				}
				r = 0;
				break;
			}
		}
	}
	if(h)
#ifdef IPTABLES_143
		iptc_free(h);
#else
		iptc_free(&h);
#endif
	if (r < 0 && errno == 0)
		errno = ENOENT;
	return r;
}

/* get_redirect_rule_by_index()
 * return -1 when the rule was not found */
int
get_redirect_rule_by_index(int index,
                           char * ifname, unsigned short * eport,
                           char * iaddr, int iaddrlen, unsigned short * iport,
                           int * proto, char * desc, int desclen,
                           char * rhost, int rhostlen,
                           unsigned int * timestamp,
                           u_int64_t * packets, u_int64_t * bytes)
{
	int r = -1;
	int i = 0;
	int lookup_errno = 0;
	IPTC_HANDLE h;
	const struct ipt_entry * e;
	const struct ipt_entry_target * target;
	const struct ip_nat_multi_range * mr;
	const struct ipt_entry_match *match;
	UNUSED(ifname);

	/* Save backend failures before diagnostics and handle release clobber errno. */
	errno = 0;
	h = iptc_init("nat");
	if(!h)
	{
		lookup_errno = errno ? errno : EIO;
		syslog(LOG_ERR, "%s() : iptc_init() failed : %s",
		       "get_redirect_rule_by_index", iptc_strerror(lookup_errno));
		errno = lookup_errno;
		return -1;
	}

	errno = 0;
	if(!iptc_is_chain(miniupnpd_nat_chain, h))
	{
		lookup_errno = errno ? errno : ENOENT;
		syslog(LOG_ERR, "chain %s not found", miniupnpd_nat_chain);
	}
	else
	{
		errno = 0;
#ifdef IPTABLES_143
		e = iptc_first_rule(miniupnpd_nat_chain, h);
#else
		e = iptc_first_rule(miniupnpd_nat_chain, &h);
#endif
		while(e)
		{
			if(i == index)
			{
				*proto = e->ip.proto;
				match = (const struct ipt_entry_match *)&e->elems;
				if(0 == strncmp(match->u.user.name, "tcp", IPT_FUNCTION_MAXNAMELEN))
				{
					const struct ipt_tcp * info;
					info = (const struct ipt_tcp *)match->data;
					*eport = info->dpts[0];
				}
				else
				{
					const struct ipt_udp * info;
					info = (const struct ipt_udp *)match->data;
					*eport = info->dpts[0];
				}
				target = (void *)e + e->target_offset;
				mr = (const struct ip_nat_multi_range *)&target->data[0];
				snprintip(iaddr, iaddrlen, ntohl(mr->range[0].min_ip));
				*iport = ntohs(mr->range[0].min.all);
				get_redirect_desc(*eport, *proto, desc, desclen, timestamp);
				if(packets)
					*packets = e->counters.pcnt;
				if(bytes)
					*bytes = e->counters.bcnt;
				/* rhost */
				if(rhost && rhostlen > 0) {
					if(e->ip.src.s_addr) {
						snprintip(rhost, rhostlen, ntohl(e->ip.src.s_addr));
					} else {
						rhost[0] = '\0';
					}
				}
				r = 0;
				break;
			}
			i++;
			/* Ignore errno from formatting; classify the next iterator call. */
			errno = 0;
#ifdef IPTABLES_143
			e = iptc_next_rule(e, h);
#else
			e = iptc_next_rule(e, &h);
#endif
		}
		if(r < 0)
			lookup_errno = errno ? errno : ENOENT;
	}

	if(h)
#ifdef IPTABLES_143
		iptc_free(h);
#else
		iptc_free(&h);
#endif
	if(r < 0)
		errno = lookup_errno ? lookup_errno : ENOENT;
	return r;
}

/* get_peer_rule_by_index()
 * return -1 when the rule was not found */
int
get_peer_rule_by_index(int index,
                       char * ifname, unsigned short * eport,
                       char * iaddr, int iaddrlen, unsigned short * iport,
                       int * proto, char * desc, int desclen,
                       char * rhost, int rhostlen, unsigned short * rport,
                       unsigned int * timestamp,
                       u_int64_t * packets, u_int64_t * bytes,
                       struct miniupnpd_peer_rule_key *peer_key)
{
	int result = -1;
	int peer_index = 0;
	int lookup_errno = 0;
	IPTC_HANDLE h;
	const struct ipt_entry *e;
	const struct ipt_entry_target *target;
	const struct ip_nat_multi_range *mr;
	const struct ipt_entry_match *match;
	struct miniupnpd_peer_rule_key current_peer_key;
	const struct miniupnpd_peer_metadata *peer_metadata;
	unsigned short peer_internal_port;
	unsigned short peer_remote_port;
	int has_non_port_constraints;

	UNUSED(ifname);
	if (index < 0 || eport == NULL || proto == NULL) {
		errno = EINVAL;
		return -1;
	}

	errno = 0;
	h = iptc_init("nat");
	if (h == NULL) {
		lookup_errno = errno ? errno : EIO;
		syslog(LOG_ERR, "%s() : iptc_init() failed : %s",
		       "get_peer_rule_by_index", iptc_strerror(lookup_errno));
		errno = lookup_errno;
		return -1;
	}
	errno = 0;
	if (!iptc_is_chain(miniupnpd_nat_postrouting_chain, h)) {
		lookup_errno = errno ? errno : ENOENT;
		syslog(LOG_ERR, "chain %s not found", miniupnpd_nat_postrouting_chain);
	} else {
		errno = 0;
#ifdef IPTABLES_143
		e = iptc_first_rule(miniupnpd_nat_postrouting_chain, h);
#else
		e = iptc_first_rule(miniupnpd_nat_postrouting_chain, &h);
#endif
		while (e != NULL) {
			/*
			 * upnp-post is shared with other helpers. Accept only exact
			 * IPv4 PCP PEER tuples; all other rules are skipped, not indexed.
			 * Exact masks are required because delete_peer_redirect_rule_ex()
			 * uses the same tuple shape during expiry and startup cleanup.
			 */
			if (e->target_offset < offsetof(struct ipt_entry, elems) ||
			    e->target_offset > e->next_offset ||
			    e->next_offset - e->target_offset <
				    sizeof(struct ipt_entry_target))
				goto next_entry;
			match = (const struct ipt_entry_match *)&e->elems;
			if (match->u.user.match_size <
				    sizeof(struct ipt_entry_match) ||
			    match->u.user.match_size !=
				    e->target_offset - offsetof(struct ipt_entry, elems))
				goto next_entry;
			target = (const struct ipt_entry_target *)
				((const char *)e + e->target_offset);
			if (target->u.user.target_size <
				    sizeof(struct ipt_entry_target) +
				    sizeof(struct ip_nat_multi_range) ||
			    target->u.user.target_size !=
				    e->next_offset - e->target_offset ||
			    strncmp(target->u.user.name, "SNAT",
				    IPT_FUNCTION_MAXNAMELEN) != 0)
				goto next_entry;
			if ((e->ip.proto != IPPROTO_TCP &&
			     e->ip.proto != IPPROTO_UDP) ||
			    e->ip.flags != 0 || e->ip.invflags != 0 ||
			    e->ip.smsk.s_addr != INADDR_NONE ||
			    e->ip.dmsk.s_addr != INADDR_NONE)
				goto next_entry;

			mr = (const struct ip_nat_multi_range *)&target->data[0];
			if (mr->rangesize != 1)
				goto next_entry;

			has_non_port_constraints = 0;
			if (e->ip.proto == IPPROTO_TCP) {
				const struct ipt_tcp *info;
				if (strncmp(match->u.user.name, "tcp",
					    IPT_FUNCTION_MAXNAMELEN) != 0 ||
				    match->u.user.match_size <
					    sizeof(struct ipt_entry_match) +
					    sizeof(struct ipt_tcp))
					goto next_entry;
				info = (const struct ipt_tcp *)match->data;
				peer_internal_port = info->spts[0];
				peer_remote_port = info->dpts[0];
				has_non_port_constraints =
					(info->option != 0 || info->flg_mask != 0 ||
					 info->flg_cmp != 0 || info->invflags != 0) ||
					info->spts[0] != info->spts[1] ||
					info->dpts[0] != info->dpts[1];
			} else {
				const struct ipt_udp *info;
				if (strncmp(match->u.user.name, "udp",
					    IPT_FUNCTION_MAXNAMELEN) != 0 ||
				    match->u.user.match_size <
					    sizeof(struct ipt_entry_match) +
					    sizeof(struct ipt_udp))
					goto next_entry;
				info = (const struct ipt_udp *)match->data;
				peer_internal_port = info->spts[0];
				peer_remote_port = info->dpts[0];
				has_non_port_constraints =
					info->invflags != 0 ||
					info->spts[0] != info->spts[1] ||
					info->dpts[0] != info->dpts[1];
			}
			if (!miniupnpd_peer_rule_is_exact_snat(
				    e->ip.proto, 1, e->ip.proto, 1,
				    mr->range[0].min_ip, mr->range[0].max_ip,
				    mr->range[0].min.all, mr->range[0].max.all,
				    peer_internal_port, peer_internal_port,
				    peer_remote_port, peer_remote_port,
				    has_non_port_constraints))
				goto next_entry;

			if (peer_index == index) {
				*proto = e->ip.proto;
				*eport = ntohs(mr->range[0].min.all);
				current_peer_key.eaddr = mr->range[0].min_ip;
				current_peer_key.iaddr = e->ip.src.s_addr;
				current_peer_key.rhost = e->ip.dst.s_addr;
				current_peer_key.eport = *eport;
				current_peer_key.iport = peer_internal_port;
				current_peer_key.rport = peer_remote_port;
				current_peer_key.proto = (uint8_t)e->ip.proto;
				if (peer_key != NULL)
					*peer_key = current_peer_key;
				if (iport != NULL)
					*iport = peer_internal_port;
				if (rport != NULL)
					*rport = peer_remote_port;
				peer_metadata = miniupnpd_peer_metadata_find(
					peer_metadata_list, &current_peer_key);
				if (peer_metadata != NULL) {
					if (desc != NULL && desclen > 0)
						(void)miniupnpd_redirect_desc_copy_bounded(
							desc, (size_t)desclen,
							peer_metadata->description);
					if (timestamp != NULL)
						*timestamp = peer_metadata->timestamp;
				} else {
					if (desc != NULL && desclen > 0)
						(void)miniupnpd_redirect_desc_copy_bounded(
							desc, (size_t)desclen, "miniupnpd");
					if (timestamp != NULL)
						*timestamp = 0;
				}
				if (packets != NULL)
					*packets = e->counters.pcnt;
				if (bytes != NULL)
					*bytes = e->counters.bcnt;
				if (rhost != NULL && rhostlen > 0)
					snprintip(rhost, rhostlen, ntohl(e->ip.dst.s_addr));
				if (iaddr != NULL && iaddrlen > 0)
					snprintip(iaddr, iaddrlen, ntohl(e->ip.src.s_addr));
				result = 0;
				break;
			}
			peer_index++;

next_entry:
			/* Ignore local filtering state and retain iterator backend errors. */
			errno = 0;
#ifdef IPTABLES_143
			e = iptc_next_rule(e, h);
#else
			e = iptc_next_rule(e, &h);
#endif
		}
		if (result < 0)
			lookup_errno = errno ? errno : ENOENT;
	}
#ifdef IPTABLES_143
	iptc_free(h);
#else
	iptc_free(&h);
#endif
	if (result < 0)
		errno = lookup_errno ? lookup_errno : ENOENT;
	return result;
}

/* delete_rule_and_commit() :
 * subfunction used in delete_redirect_and_filter_rules() */
static int
delete_rule_and_commit(unsigned int index, IPTC_HANDLE h,
                       const char * miniupnpd_chain,
                       const char * logcaller)
{
	int r = 0;
	int failure_errno = 0;
#ifdef IPTABLES_143
	if(!iptc_delete_num_entry(miniupnpd_chain, index, h))
#else
	if(!iptc_delete_num_entry(miniupnpd_chain, index, &h))
#endif
	{
		failure_errno = errno;
		syslog(LOG_ERR, "%s() : iptc_delete_num_entry(): %s\n",
	    	   logcaller, iptc_strerror(failure_errno));
		r = -1;
	}
#ifdef IPTABLES_143
	else if(!iptc_commit(h))
#else
	else if(!iptc_commit(&h))
#endif
	{
		failure_errno = errno;
		syslog(LOG_ERR, "%s() : iptc_commit(): %s\n",
	    	   logcaller, iptc_strerror(failure_errno));
		r = -1;
	}
	if(h)
#ifdef IPTABLES_143
		iptc_free(h);
#else
		iptc_free(&h);
#endif
	return miniupnpd_restore_errno_on_failure(r, failure_errno);
}

/* insert_rule_and_commit(): restore a previously deleted rule. */
static int
insert_rule_and_commit(unsigned int index, const struct ipt_entry *entry,
                       const char *table, const char *chain,
                       const char *logcaller)
{
	IPTC_HANDLE h;
	int r = 0;
	int failure_errno = 0;

	h = iptc_init(table);
	if (!h) {
		failure_errno = errno;
		syslog(LOG_ERR, "%s() : iptc_init(%s) failed : %s",
		       logcaller, table, iptc_strerror(failure_errno));
		return miniupnpd_restore_errno_on_failure(-1, failure_errno);
	}
#ifdef IPTABLES_143
	if (!iptc_insert_entry(chain, entry, index, h))
#else
	if (!iptc_insert_entry(chain, entry, index, &h))
#endif
	{
		failure_errno = errno;
		syslog(LOG_ERR, "%s() : iptc_insert_entry(): %s",
		       logcaller, iptc_strerror(failure_errno));
		r = -1;
	}
#ifdef IPTABLES_143
	else if (!iptc_commit(h))
#else
	else if (!iptc_commit(&h))
#endif
	{
		failure_errno = errno;
		syslog(LOG_ERR, "%s() : iptc_commit() while restoring rule: %s",
		       logcaller, iptc_strerror(failure_errno));
		r = -1;
	}
	if (h)
#ifdef IPTABLES_143
		iptc_free(h);
#else
		iptc_free(&h);
#endif
	return miniupnpd_restore_errno_on_failure(r, failure_errno);
}

/* delete_redirect_and_filter_rules()
 */

/*
 * PEER teardown owns only DSCP entries for its exact IPv4/TCP-or-UDP tuple.
 * Do not remove interface-qualified, inverted or broad firewall policy.
 */
struct miniupnpd_peer_dscp_rule {
	unsigned int index;
	unsigned char dscp;
	int direction;
};

static int
miniupnpd_peer_dscp_rule_has_unrestricted_interfaces(const struct ipt_ip *ip)
{
	size_t i;

	if (ip->flags != 0 || ip->invflags != 0)
		return 0;
	for (i = 0; i < sizeof(ip->iniface); i++) {
		if (ip->iniface[i] != '\0' || ip->outiface[i] != '\0' ||
		    ip->iniface_mask[i] != '\0' || ip->outiface_mask[i] != '\0')
			return 0;
	}
	return 1;
}

static int
miniupnpd_modify_peer_dscp_rules2(const char *iaddr, unsigned short iport,
                                  const char *rhost, unsigned short rport,
                                  int proto, int remove_all,
                                  unsigned char dscp_up, unsigned char dscp_down,
                                  int remove_upstream, int remove_downstream)
{
	IPTC_HANDLE h;
	const struct ipt_entry *e;
	const struct ipt_entry_match *match;
	const struct ipt_entry_target *target;
	const struct xt_DSCP_info *dscp_info;
	struct in_addr internal_address;
	struct in_addr peer_address;
	struct miniupnpd_peer_dscp_rule *rules = NULL;
	struct miniupnpd_peer_dscp_rule *new_rules;
	size_t count = 0;
	size_t capacity = 0;
	size_t new_capacity;
	size_t i;
	unsigned int index = 0;
	unsigned int last_upstream = 0;
	unsigned int previous_upstream = 0;
	unsigned int last_downstream = 0;
	unsigned int previous_downstream = 0;
	unsigned int selected[2];
	int have_last_upstream = 0;
	int have_previous_upstream = 0;
	int have_last_downstream = 0;
	int have_previous_downstream = 0;
	int selected_count = 0;
	int direction;
	int saved_errno = 0;
	unsigned short source_port_min;
	unsigned short source_port_max;
	unsigned short destination_port_min;
	unsigned short destination_port_max;

	if (!iaddr || !rhost || iport == 0 || rport == 0 ||
	    (!remove_all && !remove_upstream && !remove_downstream)) {
		errno = EINVAL;
		return -1;
	}
	if (proto != IPPROTO_TCP && proto != IPPROTO_UDP) {
		errno = EPROTONOSUPPORT;
		return -1;
	}
	if (inet_pton(AF_INET, iaddr, &internal_address) != 1 ||
	    inet_pton(AF_INET, rhost, &peer_address) != 1) {
		errno = EINVAL;
		return -1;
	}

	errno = 0;
	h = iptc_init("mangle");
	if (!h) {
		saved_errno = errno ? errno : EIO;
		/*
		 * PEER teardown also runs when PCP_FLOWP is disabled. If the kernel
		 * has no mangle table, there cannot be any FlowP DSCP rules to remove.
		 * Keep selective rollback fail-closed: only delete-all treats an
		 * unavailable table as an already-clean state.
		 */
		if (remove_all &&
		    (saved_errno == ENOENT || saved_errno == ENOPROTOOPT))
			return 0;
		return miniupnpd_restore_errno_on_failure(-1, saved_errno);
	}

	/* FlowP may be disabled, in which case the custom mangle chain is absent. */
	errno = 0;
	if (!iptc_is_chain(miniupnpd_nat_chain, h)) {
		if (remove_all && (errno == 0 || errno == ENOENT))
			goto cleanup;
		saved_errno = errno ? errno : ENOENT;
		goto cleanup;
	}

#ifdef IPTABLES_143
	for (e = iptc_first_rule(miniupnpd_nat_chain, h);
	     e;
	     e = iptc_next_rule(e, h), index++)
#else
	for (e = iptc_first_rule(miniupnpd_nat_chain, &h);
	     e;
	     e = iptc_next_rule(e, &h), index++)
#endif
	{
		if (e->ip.proto != proto ||
		    !miniupnpd_peer_dscp_rule_has_unrestricted_interfaces(&e->ip))
			continue;

		match = (const struct ipt_entry_match *)&e->elems;
		if (proto == IPPROTO_TCP) {
			const struct ipt_tcp *info;

			if (strncmp(match->u.user.name, "tcp",
			            IPT_FUNCTION_MAXNAMELEN) != 0)
				continue;
			info = (const struct ipt_tcp *)match->data;
			if (miniupnpd_tcp_match_has_non_port_constraints(
				    info->option, info->flg_mask, info->flg_cmp, info->invflags))
				continue;
			source_port_min = info->spts[0];
			source_port_max = info->spts[1];
			destination_port_min = info->dpts[0];
			destination_port_max = info->dpts[1];
		} else {
			const struct ipt_udp *info;

			if (strncmp(match->u.user.name, "udp",
			            IPT_FUNCTION_MAXNAMELEN) != 0)
				continue;
			info = (const struct ipt_udp *)match->data;
			if (info->invflags != 0)
				continue;
			source_port_min = info->spts[0];
			source_port_max = info->spts[1];
			destination_port_min = info->dpts[0];
			destination_port_max = info->dpts[1];
		}

		target = (const struct ipt_entry_target *)
		         ((const char *)e + e->target_offset);
		if (strncmp(target->u.user.name, "DSCP",
		            IPT_FUNCTION_MAXNAMELEN) != 0 ||
		    target->u.target_size <
		     IPT_ALIGN(sizeof(struct ipt_entry_target)) +
		     IPT_ALIGN(sizeof(struct xt_DSCP_info)))
			continue;

		direction = miniupnpd_peer_dscp_tuple_direction(
		        e->ip.src.s_addr, e->ip.smsk.s_addr,
		        e->ip.dst.s_addr, e->ip.dmsk.s_addr,
		        source_port_min, source_port_max,
		        destination_port_min, destination_port_max,
		        internal_address.s_addr, iport,
		        peer_address.s_addr, rport);
		if (direction == 0)
			continue;

		dscp_info = (const struct xt_DSCP_info *)&target->data[0];
		if (count == capacity) {
			if (capacity > (size_t)-1 / 2) {
				saved_errno = ENOMEM;
				goto cleanup;
			}
			new_capacity = capacity == 0 ? 8 : capacity * 2;
			if (new_capacity > (size_t)-1 / sizeof(*rules)) {
				saved_errno = ENOMEM;
				goto cleanup;
			}
			new_rules = realloc(rules, new_capacity * sizeof(*rules));
			if (!new_rules) {
				saved_errno = errno ? errno : ENOMEM;
				goto cleanup;
			}
			rules = new_rules;
			capacity = new_capacity;
		}
		rules[count].index = index;
		rules[count].dscp = dscp_info->dscp;
		rules[count].direction = direction;
		count++;

		if ((direction & MINIUPNPD_PEER_DSCP_INTERNAL_TO_PEER) &&
		    dscp_info->dscp == dscp_up) {
			previous_upstream = last_upstream;
			have_previous_upstream = have_last_upstream;
			last_upstream = index;
			have_last_upstream = 1;
		}
		if ((direction & MINIUPNPD_PEER_DSCP_PEER_TO_INTERNAL) &&
		    dscp_info->dscp == dscp_down) {
			previous_downstream = last_downstream;
			have_previous_downstream = have_last_downstream;
			last_downstream = index;
			have_last_downstream = 1;
		}
	}

	if (remove_all) {
		selected_count = 0;
	} else {
		if ((remove_upstream && !have_last_upstream) ||
		    (remove_downstream && !have_last_downstream)) {
			saved_errno = ENOENT;
			goto cleanup;
		}
		if (remove_upstream)
			selected[selected_count++] = last_upstream;
		if (remove_downstream)
			selected[selected_count++] = last_downstream;

		/*
		 * Identical internal/peer endpoints make each rule match both
		 * directions. When both DSCP values are equal, the newest index
		 * represents the second install; remove the preceding matching
		 * index as the first install, but never an older unrelated rule.
		 */
		if (selected_count == 2 && selected[0] == selected[1]) {
			if (have_previous_upstream && previous_upstream != selected[0])
				selected[1] = previous_upstream;
			else if (have_previous_downstream &&
			         previous_downstream != selected[0])
				selected[1] = previous_downstream;
			else {
				saved_errno = ENOENT;
				goto cleanup;
			}
		}
		if (selected_count == 2 && selected[0] < selected[1]) {
			unsigned int temporary = selected[0];
			selected[0] = selected[1];
			selected[1] = temporary;
		}
	}

	if (remove_all) {
		for (i = count; i > 0; i--) {
			unsigned int delete_index = rules[i - 1].index;
#ifdef IPTABLES_143
			if (!iptc_delete_num_entry(miniupnpd_nat_chain, delete_index, h))
#else
			if (!iptc_delete_num_entry(miniupnpd_nat_chain, delete_index, &h))
#endif
			{
				saved_errno = errno ? errno : EIO;
				break;
			}
		}
	} else {
		for (i = 0; i < (size_t)selected_count; i++) {
#ifdef IPTABLES_143
			if (!iptc_delete_num_entry(miniupnpd_nat_chain, selected[i], h))
#else
			if (!iptc_delete_num_entry(miniupnpd_nat_chain, selected[i], &h))
#endif
			{
				saved_errno = errno ? errno : EIO;
				break;
			}
		}
	}

	if (saved_errno == 0 &&
	    (remove_all ? count > 0 : selected_count > 0)) {
#ifdef IPTABLES_143
		if (!iptc_commit(h))
#else
		if (!iptc_commit(&h))
#endif
			saved_errno = errno ? errno : EIO;
	}

cleanup:
	if (h)
#ifdef IPTABLES_143
		iptc_free(h);
#else
		iptc_free(&h);
#endif
	free(rules);
	if (saved_errno != 0)
		return miniupnpd_restore_errno_on_failure(-1, saved_errno);
	return 0;
}

int
delete_peer_dscp_rules2(const char *iaddr, unsigned short iport,
                        const char *rhost, unsigned short rport, int proto)
{
	return miniupnpd_modify_peer_dscp_rules2(iaddr, iport, rhost, rport,
	                                         proto, 1, 0, 0, 0, 0);
}

int
rollback_peer_dscp_rules2(const char *iaddr, unsigned short iport,
                          const char *rhost, unsigned short rport, int proto,
                          unsigned char dscp_up, unsigned char dscp_down,
                          int remove_upstream, int remove_downstream)
{
	return miniupnpd_modify_peer_dscp_rules2(iaddr, iport, rhost, rport,
	                                         proto, 0, dscp_up, dscp_down,
	                                         remove_upstream, remove_downstream);
}

int
delete_peer_redirect_rule_ex(const struct miniupnpd_peer_rule_key *peer_key)
{
	IPTC_HANDLE h;
	const struct ipt_entry *entry;
	const struct ipt_entry_match *match;
	const struct ipt_entry_target *target;
	const struct ip_nat_multi_range *mr;
	struct ipt_entry *backup = NULL;
	size_t entry_len = 0;
	unsigned int rule_index = 0, index = 0;
	int found = 0, status, dscp_status, rollback_status;
	int saved_errno = 0;
	char internal_ip[INET_ADDRSTRLEN];
	char remote_ip[INET_ADDRSTRLEN];
	unsigned short peer_internal_port, peer_remote_port;
	int has_non_port_constraints;

	if (!miniupnpd_peer_rule_key_is_usable(peer_key)) {
		errno = EINVAL;
		return -1;
	}
	if (!inet_ntop(AF_INET, &peer_key->iaddr, internal_ip, sizeof(internal_ip)) ||
	    !inet_ntop(AF_INET, &peer_key->rhost, remote_ip, sizeof(remote_ip))) {
		if (errno == 0)
			errno = EINVAL;
		return -1;
	}

	h = iptc_init("nat");
	if (h == NULL) {
		saved_errno = errno ? errno : EIO;
		return miniupnpd_restore_errno_on_failure(-1, saved_errno);
	}
	if (!iptc_is_chain(miniupnpd_nat_postrouting_chain, h)) {
		saved_errno = errno ? errno : ENOENT;
#ifdef IPTABLES_143
		iptc_free(h);
#else
		iptc_free(&h);
#endif
		if (saved_errno == ENOENT) {
			miniupnpd_peer_metadata_remove(&peer_metadata_list, peer_key);
			return 0;
		}
		return miniupnpd_restore_errno_on_failure(-1, saved_errno);
	}

	errno = 0;
#ifdef IPTABLES_143
	entry = iptc_first_rule(miniupnpd_nat_postrouting_chain, h);
#else
	entry = iptc_first_rule(miniupnpd_nat_postrouting_chain, &h);
#endif
	while (entry != NULL) {
		if (entry->ip.proto != peer_key->proto ||
		    entry->ip.src.s_addr != peer_key->iaddr ||
		    entry->ip.dst.s_addr != peer_key->rhost ||
		    entry->ip.smsk.s_addr != INADDR_NONE ||
		    entry->ip.dmsk.s_addr != INADDR_NONE ||
		    entry->ip.flags != 0 || entry->ip.invflags != 0)
			goto next_entry;
		if (entry->target_offset < offsetof(struct ipt_entry, elems) ||
		    entry->target_offset > entry->next_offset ||
		    entry->next_offset - entry->target_offset <
			    sizeof(struct ipt_entry_target))
			goto next_entry;
		match = (const struct ipt_entry_match *)&entry->elems;
		if (match->u.user.match_size < sizeof(struct ipt_entry_match) ||
		    match->u.user.match_size !=
			    entry->target_offset - offsetof(struct ipt_entry, elems))
			goto next_entry;
		target = (const struct ipt_entry_target *)
			((const char *)entry + entry->target_offset);
		if (target->u.user.target_size <
			    sizeof(struct ipt_entry_target) +
			    sizeof(struct ip_nat_multi_range) ||
		    target->u.user.target_size !=
			    entry->next_offset - entry->target_offset ||
		    strncmp(target->u.user.name, "SNAT",
			    IPT_FUNCTION_MAXNAMELEN) != 0)
			goto next_entry;
		mr = (const struct ip_nat_multi_range *)&target->data[0];
		if (mr->rangesize != 1 ||
		    mr->range[0].min_ip != peer_key->eaddr ||
		    mr->range[0].max_ip != peer_key->eaddr ||
		    mr->range[0].min.all != htons(peer_key->eport) ||
		    mr->range[0].max.all != htons(peer_key->eport))
			goto next_entry;
		has_non_port_constraints = 0;
		if (peer_key->proto == IPPROTO_TCP &&
		    strncmp(match->u.user.name, "tcp", IPT_FUNCTION_MAXNAMELEN) == 0) {
			const struct ipt_tcp *info;
			if (match->u.user.match_size <
				    sizeof(struct ipt_entry_match) + sizeof(struct ipt_tcp))
				goto next_entry;
			info = (const struct ipt_tcp *)match->data;
			peer_internal_port = info->spts[0];
			peer_remote_port = info->dpts[0];
			has_non_port_constraints =
				miniupnpd_tcp_match_has_non_port_constraints(
					info->option, info->flg_mask,
					info->flg_cmp, info->invflags) ||
				info->spts[0] != info->spts[1] ||
				info->dpts[0] != info->dpts[1];
		} else if (peer_key->proto == IPPROTO_UDP &&
		           strncmp(match->u.user.name, "udp", IPT_FUNCTION_MAXNAMELEN) == 0) {
			const struct ipt_udp *info;
			if (match->u.user.match_size <
				    sizeof(struct ipt_entry_match) + sizeof(struct ipt_udp))
				goto next_entry;
			info = (const struct ipt_udp *)match->data;
			peer_internal_port = info->spts[0];
			peer_remote_port = info->dpts[0];
			has_non_port_constraints =
				info->invflags != 0 ||
				info->spts[0] != info->spts[1] ||
				info->dpts[0] != info->dpts[1];
		} else {
			goto next_entry;
		}
		if (!miniupnpd_peer_rule_is_exact_snat(
			    entry->ip.proto, 1, entry->ip.proto, 1,
			    mr->range[0].min_ip, mr->range[0].max_ip,
			    mr->range[0].min.all, mr->range[0].max.all,
			    peer_internal_port, peer_internal_port,
			    peer_remote_port, peer_remote_port,
			    has_non_port_constraints) ||
		    peer_internal_port != peer_key->iport ||
		    peer_remote_port != peer_key->rport)
			goto next_entry;
		/* next_offset includes the complete validated match/target payload. */
		entry_len = entry->next_offset;
		backup = malloc(entry_len);
		if (backup == NULL) {
			saved_errno = errno ? errno : ENOMEM;
#ifdef IPTABLES_143
			iptc_free(h);
#else
			iptc_free(&h);
#endif
			return miniupnpd_restore_errno_on_failure(-1, saved_errno);
		}
		memcpy(backup, entry, entry_len);
		rule_index = index;
		found = 1;
		break;
next_entry:
		index++;
		errno = 0;
#ifdef IPTABLES_143
		entry = iptc_next_rule(entry, h);
#else
		entry = iptc_next_rule(entry, &h);
#endif
	}
	if (!found && errno != 0) {
		saved_errno = errno;
#ifdef IPTABLES_143
		iptc_free(h);
#else
		iptc_free(&h);
#endif
		return miniupnpd_restore_errno_on_failure(-1, saved_errno);
	}
#ifdef IPTABLES_143
	iptc_free(h);
#else
	iptc_free(&h);
#endif
	if (!found) {
		miniupnpd_peer_metadata_remove(&peer_metadata_list, peer_key);
		return 0;
	}

	h = iptc_init("nat");
	if (h == NULL) {
		saved_errno = errno ? errno : EIO;
		free(backup);
		return miniupnpd_restore_errno_on_failure(-1, saved_errno);
	}
	status = delete_rule_and_commit(rule_index, h,
	                                miniupnpd_nat_postrouting_chain,
	                                "delete_peer_redirect_rule_ex");
	h = NULL;
	if (status != 0) {
		saved_errno = errno ? errno : EIO;
		free(backup);
		return miniupnpd_restore_errno_on_failure(-1, saved_errno);
	}
	dscp_status = delete_peer_dscp_rules2(internal_ip, peer_key->iport,
	                                      remote_ip, peer_key->rport,
	                                      peer_key->proto);
	if (dscp_status != 0) {
		saved_errno = errno ? errno : EIO;
		rollback_status = insert_rule_and_commit(
			rule_index, backup, "nat", miniupnpd_nat_postrouting_chain,
			"delete_peer_redirect_rule_ex");
		if (rollback_status != 0) {
			syslog(LOG_ERR,
			       "failed to restore peer SNAT rule after FlowP cleanup failure (external port=%hu proto=%d)",
			       peer_key->eport, peer_key->proto);
			miniupnpd_peer_metadata_remove(&peer_metadata_list, peer_key);
		}
		free(backup);
		return miniupnpd_restore_errno_on_failure(-1, saved_errno);
	}
	free(backup);
	miniupnpd_peer_metadata_remove(&peer_metadata_list, peer_key);
	return 0;
}

int
delete_redirect_and_filter_rules_ex(unsigned short eport, int proto, int *primary_removed)
{
	int r = 0, r2 = 0;
	int nat_rule_found = 0, peer_rule_found = 0;
	int nat_scan_completed = 0;
	int filter_delete_status = -1;
	int nat_rollback_attempted = 0;
	int primary_mapping_removed = 0;
	int cleanup_status;
	int nat_delete_status = -1;
	int rollback_status = 0;
	int failure_errno;
	int primary_failure_errno = 0;
	int secondary_failure_errno = 0;
	int nat_backup_failed = 0;
	int peer_delete_status = -1;
	unsigned nat_index = 0;
	unsigned peer_index = 0;
	size_t peer_entry_len;
	struct ipt_entry *peer_backup = NULL;
	size_t nat_entry_len;
	struct ipt_entry *nat_backup = NULL;
	unsigned index = 0;
	unsigned i = 0;
	IPTC_HANDLE h;
	const struct ipt_entry * e;
	const struct ipt_entry_target * target;
	const struct ip_nat_multi_range * mr;
	const struct ipt_entry_match *match;
	unsigned short iport = 0;
	uint32_t iaddr = 0;
	struct in_addr peer_internal_address;
	struct in_addr peer_remote_address;
	unsigned short peer_internal_port = 0;
	unsigned short peer_remote_port = 0;
	char peer_internal_ip[INET_ADDRSTRLEN] = "";
	char peer_remote_ip[INET_ADDRSTRLEN] = "";
	int peer_tuple_valid = 0;
	int peer_metadata_key_valid = 0;
	struct miniupnpd_peer_rule_key peer_metadata_key;

	if (primary_removed)
		*primary_removed = 0;

	h = iptc_init("nat");
	if(!h)
	{
		failure_errno = errno;
		syslog(LOG_ERR, "%s() : iptc_init() failed : %s",
		       "delete_redirect_and_filter_rules", iptc_strerror(failure_errno));
		return miniupnpd_restore_errno_on_failure(-1, failure_errno);
	}
	/* First step : find the right nat rule */
	if(!iptc_is_chain(miniupnpd_nat_chain, h))
	{
		primary_failure_errno = miniupnpd_record_first_failure_errno(primary_failure_errno, ENOENT);
		syslog(LOG_ERR, "chain %s not found", miniupnpd_nat_chain);
		r = -1;
	}
	else
	{
#ifdef IPTABLES_143
		for(e = iptc_first_rule(miniupnpd_nat_chain, h);
		    e;
			e = iptc_next_rule(e, h), i++)
#else
		for(e = iptc_first_rule(miniupnpd_nat_chain, &h);
		    e;
			e = iptc_next_rule(e, &h), i++)
#endif
		{
			if(proto==e->ip.proto)
			{
				match = (const struct ipt_entry_match *)&e->elems;
				if(0 == strncmp(match->u.user.name, "tcp", IPT_FUNCTION_MAXNAMELEN))
				{
					const struct ipt_tcp * info;
					info = (const struct ipt_tcp *)match->data;
					if(eport != info->dpts[0])
						continue;
				}
				else
				{
					const struct ipt_udp * info;
					info = (const struct ipt_udp *)match->data;
					if(eport != info->dpts[0])
						continue;
				}
				/* get the index, the internal address and the internal port
				 * of the rule */
				index = i;
				target = (void *)e + e->target_offset;
				mr = (const struct ip_nat_multi_range *)&target->data[0];
				iaddr = mr->range[0].min_ip;
				iport = ntohs(mr->range[0].min.all);
				nat_index = i;
				nat_entry_len = sizeof(struct ipt_entry) +
				                match->u.match_size + target->u.target_size;
				nat_backup = malloc(nat_entry_len);
				if (!nat_backup) {
					failure_errno = errno ? errno : ENOMEM;
					primary_failure_errno = miniupnpd_record_first_failure_errno(primary_failure_errno, failure_errno);
					syslog(LOG_ERR, "delete_redirect_and_filter_rules(): unable to snapshot NAT rule");
					errno = failure_errno;
					nat_backup_failed = 1;
					r = -1;
					break;
				}
				memcpy(nat_backup, e, nat_entry_len);
				r = 0;
				nat_rule_found = 1;
				break;
			}
		}
		nat_scan_completed = 1;
	}
	if(h)
#ifdef IPTABLES_143
		iptc_free(h);
#else
		iptc_free(&h);
#endif
	if (nat_backup_failed)
		return miniupnpd_restore_errno_on_failure(r, primary_failure_errno);
	if(nat_rule_found)
	{
		syslog(LOG_INFO, "Trying to delete nat rule at index %u", index);
		/* Now delete both rules */
		/* first delete the nat rule */
		h = iptc_init("nat");
		if(h)
		{
			r = delete_rule_and_commit(index, h, miniupnpd_nat_chain, "delete_redirect_rule");
			h = NULL; /* delete_rule_and_commit() consumes and frees the handle. */
		}
		else
		{
			failure_errno = errno;
			primary_failure_errno = miniupnpd_record_first_failure_errno(primary_failure_errno, failure_errno);
			syslog(LOG_ERR, "%s() : iptc_init(nat) failed : %s",
			       "delete_redirect_and_filter_rules", iptc_strerror(failure_errno));
			r = -1;
		}
		nat_delete_status = r;
		if (nat_delete_status != 0 && primary_failure_errno == 0)
			primary_failure_errno = miniupnpd_record_first_failure_errno(primary_failure_errno, errno);
		if(r == 0)
		{
			h = iptc_init("filter");
			if(h)
			{
				i = 0;
			/* we must find the right index for the filter rule */
#ifdef IPTABLES_143
			for(e = iptc_first_rule(miniupnpd_forward_chain, h);
			    e;
				e = iptc_next_rule(e, h), i++)
#else
			for(e = iptc_first_rule(miniupnpd_forward_chain, &h);
			    e;
				e = iptc_next_rule(e, &h), i++)
#endif
			{
				if(proto==e->ip.proto)
				{
					match = (const struct ipt_entry_match *)&e->elems;
					/*syslog(LOG_DEBUG, "filter rule #%u: %s %s",
					       i, match->u.user.name, inet_ntoa(e->ip.dst));*/
					if(0 == strncmp(match->u.user.name, "tcp", IPT_FUNCTION_MAXNAMELEN))
					{
						const struct ipt_tcp * info;
						info = (const struct ipt_tcp *)match->data;
						if(iport != info->dpts[0])
							continue;
					}
					else
					{
						const struct ipt_udp * info;
						info = (const struct ipt_udp *)match->data;
						if(iport != info->dpts[0])
							continue;
					}
					if(iaddr != e->ip.dst.s_addr)
						continue;
					index = i;
					syslog(LOG_INFO, "Trying to delete filter rule at index %u", index);
					r = delete_rule_and_commit(index, h, miniupnpd_forward_chain, "delete_filter_rule");
					h = NULL;
					break;
				}
			}
			}
			else
			{
				failure_errno = errno;
				primary_failure_errno = miniupnpd_record_first_failure_errno(primary_failure_errno, failure_errno);
				syslog(LOG_ERR, "%s() : iptc_init(filter) failed : %s",
				       "delete_redirect_and_filter_rules", iptc_strerror(failure_errno));
				r = -1;
			}
		}
		if(h)
#ifdef IPTABLES_143
			iptc_free(h);
#else
			iptc_free(&h);
#endif
		filter_delete_status = r;
		if (r != 0 && primary_failure_errno == 0)
			primary_failure_errno = miniupnpd_record_first_failure_errno(primary_failure_errno, errno);
		if (miniupnpd_nat_delete_rollback_required(nat_delete_status, r)) {
			nat_rollback_attempted = 1;
			failure_errno = errno ? errno : EIO;
			rollback_status = insert_rule_and_commit(
				nat_index, nat_backup, "nat", miniupnpd_nat_chain,
				"delete_redirect_and_filter_rules");
			if (rollback_status != 0) {
				syslog(LOG_ERR,
				       "failed to restore NAT rule after filter deletion failure (port=%hu proto=%d status=%d)",
				       eport, proto, rollback_status);
			}
			r = miniupnpd_nat_delete_failure_result(r, rollback_status);
			errno = failure_errno;
		}
		free(nat_backup);
		nat_backup = NULL;
	}

	primary_mapping_removed = miniupnpd_primary_redirect_removed(
		nat_scan_completed, nat_rule_found, nat_delete_status,
		filter_delete_status, nat_rollback_attempted, rollback_status);

		if (miniupnpd_peer_redirect_cleanup_allowed(primary_mapping_removed)) {
		/*delete PEER rule*/
			h = iptc_init("nat");
			if(h)
			{
				i = 0;
				/* we must find the right index for the filter rule */
		#ifdef IPTABLES_143
				for(e = iptc_first_rule(miniupnpd_nat_postrouting_chain, h);
				    e;
					e = iptc_next_rule(e, h), i++)
		#else
				for(e = iptc_first_rule(miniupnpd_nat_postrouting_chain, &h);
				    e;
					e = iptc_next_rule(e, &h), i++)
		#endif
				{
					if(proto==e->ip.proto)
					{
						target = (void *)e + e->target_offset;
						if (strncmp(target->u.user.name, "SNAT",
						            IPT_FUNCTION_MAXNAMELEN) != 0)
							continue;
						mr = (const struct ip_nat_multi_range *)&target->data[0];
						syslog(LOG_DEBUG, "postrouting rule #%u: %s %s %hu",
						       i, target->u.user.name, inet_ntoa(e->ip.src), ntohs(mr->range[0].min.all));
						if (eport != ntohs(mr->range[0].min.all))
							continue;
						if (e->ip.src.s_addr != iaddr ||
						    e->ip.smsk.s_addr != INADDR_NONE ||
						    e->ip.dmsk.s_addr != INADDR_NONE ||
						    e->ip.flags != 0 || e->ip.invflags != 0)
							continue;
						match = (const struct ipt_entry_match *)&e->elems;
						if (0 == strncmp(match->u.user.name, "tcp", IPT_FUNCTION_MAXNAMELEN))
						{
							const struct ipt_tcp *info;
							info = (const struct ipt_tcp *)match->data;
							if (miniupnpd_tcp_match_has_non_port_constraints(
								    info->option, info->flg_mask, info->flg_cmp, info->invflags) ||
							    info->spts[0] != info->spts[1] ||
							    info->dpts[0] != info->dpts[1])
								continue;
							peer_internal_port = info->spts[0];
							peer_remote_port = info->dpts[0];
						}
						else if (0 == strncmp(match->u.user.name, "udp", IPT_FUNCTION_MAXNAMELEN))
						{
							const struct ipt_udp *info;
							info = (const struct ipt_udp *)match->data;
							if (info->invflags != 0 ||
							    info->spts[0] != info->spts[1] ||
							    info->dpts[0] != info->dpts[1])
								continue;
							peer_internal_port = info->spts[0];
							peer_remote_port = info->dpts[0];
						}
						else
							continue;
						if (!miniupnpd_peer_internal_port_matches(peer_internal_port, iport) ||
						    peer_internal_port == 0 || peer_remote_port == 0 ||
						    e->ip.dst.s_addr == INADDR_ANY)
							continue;
						peer_internal_address.s_addr = e->ip.src.s_addr;
						peer_remote_address.s_addr = e->ip.dst.s_addr;
						peer_metadata_key.eaddr = mr->range[0].min_ip;
						peer_metadata_key.iaddr = e->ip.src.s_addr;
						peer_metadata_key.rhost = e->ip.dst.s_addr;
						peer_metadata_key.eport = ntohs(mr->range[0].min.all);
						peer_metadata_key.iport = peer_internal_port;
						peer_metadata_key.rport = peer_remote_port;
						peer_metadata_key.proto = (uint8_t)e->ip.proto;
						peer_metadata_key_valid = 1;
						peer_tuple_valid = 1;
						peer_index = i;
						peer_entry_len = sizeof(struct ipt_entry) +
						                 match->u.match_size + target->u.target_size;
						peer_backup = malloc(peer_entry_len);
						if (!peer_backup) {
							failure_errno = errno ? errno : ENOMEM;
							secondary_failure_errno = miniupnpd_record_first_failure_errno(secondary_failure_errno, failure_errno);
							syslog(LOG_ERR, "delete_redirect_and_filter_rules(): unable to snapshot peer SNAT rule");
							errno = failure_errno;
							r2 = -1;
							break;
						}
						memcpy(peer_backup, e, peer_entry_len);
						index = i;
						peer_rule_found = 1;
						syslog(LOG_INFO, "Trying to delete peer rule at index %u", index);
						r2 = delete_rule_and_commit(index, h, miniupnpd_nat_postrouting_chain, "delete_peer_rule");
						h = NULL;
						peer_delete_status = r2;
						break;
					}
				}
			}
			else
			{
				secondary_failure_errno = miniupnpd_record_first_failure_errno(secondary_failure_errno, errno);
				syslog(LOG_ERR, "%s() : iptc_init(nat) failed while removing peer rule : %s",
				       "delete_redirect_and_filter_rules", iptc_strerror(secondary_failure_errno));
				r2 = -1;
			}
		
			if(h)
		#ifdef IPTABLES_143
				iptc_free(h);
		#else
				iptc_free(&h);
		#endif
			/* Delete both exact FlowP directions before publishing peer teardown. */
			if (peer_rule_found && r2 == 0) {
				if (!peer_tuple_valid) {
					errno = EPROTO;
					r2 = -1;
				} else if (!inet_ntop(AF_INET, &peer_internal_address,
				                     peer_internal_ip, sizeof(peer_internal_ip)) ||
				           !inet_ntop(AF_INET, &peer_remote_address,
				                      peer_remote_ip, sizeof(peer_remote_ip))) {
					if (errno == 0)
						errno = EIO;
					r2 = -1;
				} else {
					r2 = delete_peer_dscp_rules2(peer_internal_ip,
					                             peer_internal_port,
					                             peer_remote_ip,
					                             peer_remote_port, proto);
				}
				if (r2 != 0) {
					secondary_failure_errno = miniupnpd_record_first_failure_errno(
						secondary_failure_errno, errno);
					syslog(LOG_ERR,
					       "failed to remove PEER DSCP tuple %s:%hu <-> %s:%hu: %s",
					       peer_internal_ip, peer_internal_port,
					       peer_remote_ip, peer_remote_port,
					       iptc_strerror(secondary_failure_errno));
					errno = secondary_failure_errno;
				}
			}
			if (miniupnpd_peer_delete_rollback_required(peer_delete_status, r2)) {
				failure_errno = errno ? errno : EIO;
				rollback_status = insert_rule_and_commit(
					peer_index, peer_backup, "nat", miniupnpd_nat_postrouting_chain,
					"delete_redirect_and_filter_rules");
				if (rollback_status != 0) {
					syslog(LOG_ERR,
					       "failed to restore peer SNAT rule after DSCP deletion failure (port=%hu proto=%d status=%d)",
					       eport, proto, rollback_status);
				}
				r2 = miniupnpd_peer_delete_failure_result(r2, rollback_status);
				errno = failure_errno;
			}
			if (peer_metadata_key_valid &&
			    (r2 == 0 || (peer_delete_status == 0 && rollback_status != 0)))
				miniupnpd_peer_metadata_remove(
					&peer_metadata_list, &peer_metadata_key);
			if (r2 != 0 && secondary_failure_errno == 0)
				secondary_failure_errno = miniupnpd_record_first_failure_errno(secondary_failure_errno, errno);
			free(peer_backup);
			peer_backup = NULL;
		
		
	}
	cleanup_status = miniupnpd_merge_cleanup_status(r, r2);
	cleanup_status = miniupnpd_finalize_redirect_cleanup(
		cleanup_status, primary_mapping_removed, del_redirect_desc,
		eport, proto);
	if (primary_removed)
		*primary_removed = primary_mapping_removed;
	failure_errno = miniupnpd_select_cleanup_failure_errno(
		r, primary_failure_errno, secondary_failure_errno);
	return miniupnpd_restore_errno_on_failure(cleanup_status, failure_errno);
}

/* ==================================== */
/* TODO : add the -m state --state NEW,ESTABLISHED,RELATED
 * only for the filter rule */
static struct ipt_entry_match *
get_tcp_match(unsigned short dport, unsigned short sport)
{
	struct ipt_entry_match *match;
	struct ipt_tcp * tcpinfo;
	size_t size;
	int saved_errno;
	size =   IPT_ALIGN(sizeof(struct ipt_entry_match))
	       + IPT_ALIGN(sizeof(struct ipt_tcp));
	match = calloc(1, size);
	if (!match) {
		saved_errno = errno ? errno : ENOMEM;
		syslog(LOG_ERR, "%s: calloc(%lu) error", "get_tcp_match",
		       (unsigned long)size);
		errno = saved_errno;
		return NULL;
	}
	match->u.match_size = size;
	strncpy(match->u.user.name, "tcp", sizeof(match->u.user.name));
	tcpinfo = (struct ipt_tcp *)match->data;
	if (sport == 0) {
		tcpinfo->spts[0] = 0;		/* all source ports */
		tcpinfo->spts[1] = 0xFFFF;
	} else {
		tcpinfo->spts[0] = sport;	   /* specified source port */
		tcpinfo->spts[1] = sport;
	}
	if (dport == 0) {
		tcpinfo->dpts[0] = 0;	   /* all destination ports */
		tcpinfo->dpts[1] = 0xFFFF;
	} else {
		tcpinfo->dpts[0] = dport;	/* specified destination port */
		tcpinfo->dpts[1] = dport;
	}
	return match;
}

static struct ipt_entry_match *
get_udp_match(unsigned short dport, unsigned short sport)
{
	struct ipt_entry_match *match;
	struct ipt_udp * udpinfo;
	size_t size;
	int saved_errno;
	size =   IPT_ALIGN(sizeof(struct ipt_entry_match))
	       + IPT_ALIGN(sizeof(struct ipt_udp));
	match = calloc(1, size);
	if (!match) {
		saved_errno = errno ? errno : ENOMEM;
		syslog(LOG_ERR, "%s: calloc(%lu) error", "get_udp_match",
		       (unsigned long)size);
		errno = saved_errno;
		return NULL;
	}
	match->u.match_size = size;
	strncpy(match->u.user.name, "udp", sizeof(match->u.user.name));
	udpinfo = (struct ipt_udp *)match->data;
	if (sport == 0) {
		udpinfo->spts[0] = 0;	   /* all source ports */
		udpinfo->spts[1] = 0xFFFF;
	} else {
		udpinfo->spts[0] = sport;	   /* specified source port */
		udpinfo->spts[1] = sport;
	}
	if (dport == 0) {
		udpinfo->dpts[0] = 0;	   /* all destination ports */
		udpinfo->dpts[1] = 0xFFFF;
	} else {
		udpinfo->dpts[0] = dport;   /* specified destination port */
		udpinfo->dpts[1] = dport;
	}
	return match;
}

static struct ipt_entry_target *
get_dnat_target(const char * daddr, unsigned short dport)
{
	struct ipt_entry_target * target;
	struct ip_nat_multi_range * mr;
	struct ip_nat_range * range;
	size_t size;

	int saved_errno;
	size =   IPT_ALIGN(sizeof(struct ipt_entry_target))
	       + IPT_ALIGN(sizeof(struct ip_nat_multi_range));
	target = calloc(1, size);
	if (!target) {
		saved_errno = errno ? errno : ENOMEM;
		syslog(LOG_ERR, "%s: calloc(%lu) error", "get_dnat_target",
		       (unsigned long)size);
		errno = saved_errno;
		return NULL;
	}
	target->u.target_size = size;
	strncpy(target->u.user.name, "DNAT", sizeof(target->u.user.name));
	/* one ip_nat_range already included in ip_nat_multi_range */
	mr = (struct ip_nat_multi_range *)&target->data[0];
	mr->rangesize = 1;
	range = &mr->range[0];
	range->min_ip = range->max_ip = inet_addr(daddr);
	range->flags |= IP_NAT_RANGE_MAP_IPS;
	range->min.all = range->max.all = htons(dport);
	range->flags |= IP_NAT_RANGE_PROTO_SPECIFIED;
	return target;
}

static struct ipt_entry_target *
get_snat_target(const char * saddr, unsigned short sport)
{
	struct ipt_entry_target * target;
	struct ip_nat_multi_range * mr;
	struct ip_nat_range * range;
	size_t size;

	int saved_errno;
	size =   IPT_ALIGN(sizeof(struct ipt_entry_target))
	       + IPT_ALIGN(sizeof(struct ip_nat_multi_range));
	target = calloc(1, size);
	if (!target) {
		saved_errno = errno ? errno : ENOMEM;
		syslog(LOG_ERR, "%s: calloc(%lu) error", "get_snat_target",
		       (unsigned long)size);
		errno = saved_errno;
		return NULL;
	}
	target->u.target_size = size;
	strncpy(target->u.user.name, "SNAT", sizeof(target->u.user.name));
	/* one ip_nat_range already included in ip_nat_multi_range */
	mr = (struct ip_nat_multi_range *)&target->data[0];
	mr->rangesize = 1;
	range = &mr->range[0];
	range->min_ip = range->max_ip = inet_addr(saddr);
	range->flags |= IP_NAT_RANGE_MAP_IPS;
	range->min.all = range->max.all = htons(sport);
	range->flags |= IP_NAT_RANGE_PROTO_SPECIFIED;
	return target;
}

static struct ipt_entry_target *
get_dscp_target(unsigned char dscp)
{
	struct ipt_entry_target * target;
	struct xt_DSCP_info * di;
	size_t size;

	int saved_errno;
	size =   IPT_ALIGN(sizeof(struct ipt_entry_target))
	       + IPT_ALIGN(sizeof(struct xt_DSCP_info));
	target = calloc(1, size);
	if (!target) {
		saved_errno = errno ? errno : ENOMEM;
		syslog(LOG_ERR, "%s: calloc(%lu) error", "get_dscp_target",
		       (unsigned long)size);
		errno = saved_errno;
		return NULL;
	}
	target->u.target_size = size;
	strncpy(target->u.user.name, "DSCP", sizeof(target->u.user.name));
	/* one ip_nat_range already included in ip_nat_multi_range */
	di = (struct xt_DSCP_info *)&target->data[0];
	di->dscp=dscp;
	return target;
}

#ifdef ENABLE_PORT_TRIGGERING
static struct ipt_entry_target *
get_masquerade_target(unsigned short port)
{
	struct ipt_entry_target * target;
	struct ip_nat_multi_range * mr;
	struct ip_nat_range * range;
	size_t size;

	int saved_errno;
	size =   IPT_ALIGN(sizeof(struct ipt_entry_target))
	       + IPT_ALIGN(sizeof(struct ip_nat_multi_range));
	target = calloc(1, size);
	if (!target) {
		saved_errno = errno ? errno : ENOMEM;
		syslog(LOG_ERR, "%s: calloc(%lu) error", "get_masquerade_target",
		       (unsigned long)size);
		errno = saved_errno;
		return NULL;
	}
	target->u.target_size = size;
	strncpy(target->u.user.name, "MASQUERADE", sizeof(target->u.user.name));
	/* one ip_nat_range already included in ip_nat_multi_range */
	mr = (struct ip_nat_multi_range *)&target->data[0];
	mr->rangesize = 1;
	range = &mr->range[0];
	range->min.tcp.port = range->max.tcp.port = htons(port);
	/*range->min.all = range->max.all = htons(port);*/
	range->flags |= IP_NAT_RANGE_PROTO_SPECIFIED;
	return target;
}
#endif /* ENABLE_PORT_TRIGGERING */

/* iptc_init_verify_and_append()
 * return 0 on success, -1 on failure */
static int
iptc_init_verify_and_append(const char * table,
                            const char * miniupnpd_chain,
                            struct ipt_entry * e,
                            const char * logcaller)
{
	IPTC_HANDLE h;
	int saved_errno;

	errno = 0;
	h = iptc_init(table);
	if (!h) {
		saved_errno = errno ? errno : EIO;
		syslog(LOG_ERR, "%s() : iptc_init() error : %s\n",
		       logcaller, iptc_strerror(saved_errno));
		return miniupnpd_restore_errno_on_failure(-1, saved_errno);
	}

	errno = 0;
	if (!iptc_is_chain(miniupnpd_chain, h)) {
		saved_errno = errno ? errno : ENOENT;
		syslog(LOG_ERR, "%s() : chain %s not found",
		       logcaller, miniupnpd_chain);
		if (h)
#ifdef IPTABLES_143
			iptc_free(h);
#else
			iptc_free(&h);
#endif
		return miniupnpd_restore_errno_on_failure(-1, saved_errno);
	}

	/* iptc_insert_entry(miniupnpd_chain, e, n, h/&h) could also be used */
	errno = 0;
#ifdef IPTABLES_143
	if (!iptc_append_entry(miniupnpd_chain, e, h))
#else
	if (!iptc_append_entry(miniupnpd_chain, e, &h))
#endif
	{
		saved_errno = errno ? errno : EIO;
		syslog(LOG_ERR, "%s() : iptc_append_entry() error : %s\n",
		       logcaller, iptc_strerror(saved_errno));
		if (h)
#ifdef IPTABLES_143
			iptc_free(h);
#else
			iptc_free(&h);
#endif
		return miniupnpd_restore_errno_on_failure(-1, saved_errno);
	}

	errno = 0;
#ifdef IPTABLES_143
	if (!iptc_commit(h))
#else
	if (!iptc_commit(&h))
#endif
	{
		saved_errno = errno ? errno : EIO;
		syslog(LOG_ERR, "%s() : iptc_commit() error : %s\n",
		       logcaller, iptc_strerror(saved_errno));
		if (h)
#ifdef IPTABLES_143
			iptc_free(h);
#else
			iptc_free(&h);
#endif
		return miniupnpd_restore_errno_on_failure(-1, saved_errno);
	}

	if (h)
#ifdef IPTABLES_143
		iptc_free(h);
#else
		iptc_free(&h);
#endif
	return 0;
}

/* add nat rule
 * iptables -t nat -A MINIUPNPD -p <proto> [-s <rhost>] --dport <eport> -j DNAT --to <iaddr>:<iport>
 * */
static int
addnatrule(int proto, unsigned short eport,
           const char * iaddr, unsigned short iport,
           const char * rhost)
{
	int r = 0;
	struct ipt_entry * e;
	struct ipt_entry * tmp;
	struct ipt_entry_match *match = NULL;
	struct ipt_entry_target *target = NULL;

	e = calloc(1, sizeof(struct ipt_entry));
	if (!e)
		return miniupnpd_iptcrdr_allocation_failure(
			NULL, NULL, NULL, "addnatrule", "rule entry");
	e->ip.proto = proto;
	if(proto == IPPROTO_TCP) {
		match = get_tcp_match(eport, 0);
	} else {
		match = get_udp_match(eport, 0);
	}
	if (!match)
		return miniupnpd_iptcrdr_allocation_failure(
			e, NULL, NULL, "addnatrule", "protocol match");
	e->nfcache = NFC_IP_DST_PT;
	target = get_dnat_target(iaddr, iport);
	if (!target)
		return miniupnpd_iptcrdr_allocation_failure(
			e, match, NULL, "addnatrule", "DNAT target");
	e->nfcache |= NFC_UNKNOWN;
	tmp = realloc(e, sizeof(struct ipt_entry)
	               + match->u.match_size
				   + target->u.target_size);
	if (!tmp)
		return miniupnpd_iptcrdr_allocation_failure(
			e, match, target, "addnatrule", "rule buffer");
	e = tmp;
	memcpy(e->elems, match, match->u.match_size);
	memcpy(e->elems + match->u.match_size, target, target->u.target_size);
	e->target_offset = sizeof(struct ipt_entry)
	                   + match->u.match_size;
	e->next_offset = sizeof(struct ipt_entry)
	                 + match->u.match_size
					 + target->u.target_size;
	/* remote host */
	if(rhost && (rhost[0] != '\0') && (0 != strcmp(rhost, "*"))) {
		e->ip.src.s_addr = inet_addr(rhost);
		e->ip.smsk.s_addr = INADDR_NONE;
	}

	r = iptc_init_verify_and_append("nat", miniupnpd_nat_chain, e, "addnatrule");
	free(target);
	free(match);
	free(e);
	return r;
}

/* for "Port Triggering"
 * Section 2.5.16 figure 2.2 in UPnP-gw-WANIPConnection-v2-Service.pdf
 *
 *   When a control point creates a port forwarding rule with AddPortMapping()
 *   action for inbound traffic , this rule MUST also be applied when NAT port
 *   triggering occurs for outbound traffic.
 *
 * iptables -t nat -A MINIUPNPD-POSTROUTING {-o <extif>} -s <iaddr>
 *          -p <proto> [-d <rhost>] --sport <iport> -j MASQUERADE --to-ports <eport>
 */
#ifdef ENABLE_PORT_TRIGGERING
static int
addmasqueraderule(int proto,
           unsigned short eport,
           const char * iaddr, unsigned short iport,
           const char * rhost/*, const char * extif*/)
{
	int r = 0;
	struct ipt_entry * e;
	struct ipt_entry * tmp;
	struct ipt_entry_match *match = NULL;
	struct ipt_entry_target *target = NULL;

	e = calloc(1, sizeof(struct ipt_entry));
	if (!e)
		return miniupnpd_iptcrdr_allocation_failure(
			NULL, NULL, NULL, "addmasqueraderule", "rule entry");
	e->ip.proto = proto;
	if(proto == IPPROTO_TCP) {
		match = get_tcp_match(0, iport);
	} else {
		match = get_udp_match(0, iport);
	}
	if (!match)
		return miniupnpd_iptcrdr_allocation_failure(
			e, NULL, NULL, "addmasqueraderule", "protocol match");
	e->nfcache = NFC_IP_DST_PT;
	target = get_masquerade_target(eport);
	if (!target)
		return miniupnpd_iptcrdr_allocation_failure(
			e, match, NULL, "addmasqueraderule", "MASQUERADE target");
	e->nfcache |= NFC_UNKNOWN;
	tmp = realloc(e, sizeof(struct ipt_entry)
	               + match->u.match_size
				   + target->u.target_size);
	if (!tmp)
		return miniupnpd_iptcrdr_allocation_failure(
			e, match, target, "addmasqueraderule", "rule buffer");
	e = tmp;
	memcpy(e->elems, match, match->u.match_size);
	memcpy(e->elems + match->u.match_size, target, target->u.target_size);
	e->target_offset = sizeof(struct ipt_entry)
	                   + match->u.match_size;
	e->next_offset = sizeof(struct ipt_entry)
	                 + match->u.match_size
					 + target->u.target_size;
#if 0
	/* do not add outiface (-o) to rule, as the MINIUPNPD-POSTROUTING chain
	 * should already have matched it */
	if(extif != NULL) {
		strncpy(e->ip.outiface, extif, sizeof(e->ip.outiface));
		memset(e->ip.outiface_mask, 0xff, strlen(e->ip.outiface) + 1);/* Include nul-terminator in match */
	}
#endif
	/* internal host */
	if(iaddr && (iaddr[0] != '\0') && (0 != strcmp(iaddr, "*")))
	{
		e->ip.src.s_addr = inet_addr(iaddr);
		e->ip.smsk.s_addr = INADDR_NONE;
	}
	/* remote host */
	if(rhost && (rhost[0] != '\0') && (0 != strcmp(rhost, "*"))) {
		e->ip.dst.s_addr = inet_addr(rhost);
		e->ip.dmsk.s_addr = INADDR_NONE;
	}

	r = iptc_init_verify_and_append("nat", miniupnpd_nat_postrouting_chain, e, "addmasqueraderule");
	free(target);
	free(match);
	free(e);
	return r;
}
#endif /* ENABLE_PORT_TRIGGERING */

/* called by add_peer_redirect_rule2()
 *
 * iptables -t nat -A MINIUPNPD-POSTROUTING -s <iaddr> -d <rhost>
 *    -p <proto> --sport <iport> --dport <rport> -j SNAT
 *    --to-source <eaddr>:<eport> */
static int
addpeernatrule(int proto,
           const char * eaddr, unsigned short eport,
           const char * iaddr, unsigned short iport,
           const char * rhost, unsigned short rport)
{
	int r = 0;
	struct ipt_entry * e;
	struct ipt_entry * tmp;
	struct ipt_entry_match *match = NULL;
	struct ipt_entry_target *target = NULL;

	e = calloc(1, sizeof(struct ipt_entry));
	if (!e)
		return miniupnpd_iptcrdr_allocation_failure(
			NULL, NULL, NULL, "addpeernatrule", "rule entry");
	e->ip.proto = proto;
	/* TODO: Fill port matches and SNAT */
	if(proto == IPPROTO_TCP) {
		match = get_tcp_match(rport, iport);
	} else {
		match = get_udp_match(rport, iport);
	}
	if (!match)
		return miniupnpd_iptcrdr_allocation_failure(
			e, NULL, NULL, "addpeernatrule", "protocol match");
	e->nfcache = NFC_IP_DST_PT | NFC_IP_SRC_PT;
	target = get_snat_target(eaddr, eport);
	if (!target)
		return miniupnpd_iptcrdr_allocation_failure(
			e, match, NULL, "addpeernatrule", "SNAT target");
	e->nfcache |= NFC_UNKNOWN;
	tmp = realloc(e, sizeof(struct ipt_entry)
	               + match->u.match_size
				   + target->u.target_size);
	if (!tmp)
		return miniupnpd_iptcrdr_allocation_failure(
			e, match, target, "addpeernatrule", "rule buffer");
	e = tmp;
	memcpy(e->elems, match, match->u.match_size);
	memcpy(e->elems + match->u.match_size, target, target->u.target_size);
	e->target_offset = sizeof(struct ipt_entry)
	                   + match->u.match_size;
	e->next_offset = sizeof(struct ipt_entry)
	                 + match->u.match_size
					 + target->u.target_size;

	/* internal host */
	if(iaddr && (iaddr[0] != '\0') && (0 != strcmp(iaddr, "*")))
	{
		e->ip.src.s_addr = inet_addr(iaddr);
		e->ip.smsk.s_addr = INADDR_NONE;
	}
	/* remote host */
	if(rhost && (rhost[0] != '\0') && (0 != strcmp(rhost, "*")))
	{
		e->ip.dst.s_addr = inet_addr(rhost);
		e->ip.dmsk.s_addr = INADDR_NONE;
	}

	r = iptc_init_verify_and_append("nat", miniupnpd_nat_postrouting_chain, e, "addpeernatrule");
	free(target);
	free(match);
	free(e);
	return r;
}

/* called by add_peer_dscp_rule2()
 * iptables -t mangle -A MINIUPNPD -s <iaddr> -d <rhost>
 *    -p <proto> --sport <iport> --dport <rport> -j DSCP
 *    --set-dscp 0xXXXX                   */
static int
addpeerdscprule(int proto, unsigned char dscp,
           const char * iaddr, unsigned short iport,
           const char * rhost, unsigned short rport)
{
	int r = 0;
	struct ipt_entry * e;
	struct ipt_entry * tmp;
	struct ipt_entry_match *match = NULL;
	struct ipt_entry_target *target = NULL;

	e = calloc(1, sizeof(struct ipt_entry));
	if (!e)
		return miniupnpd_iptcrdr_allocation_failure(
			NULL, NULL, NULL, "addpeerdscprule", "rule entry");
	e->ip.proto = proto;
	/* TODO: Fill port matches and SNAT */
	if(proto == IPPROTO_TCP) {
		match = get_tcp_match(rport, iport);
	} else {
		match = get_udp_match(rport, iport);
	}
	if (!match)
		return miniupnpd_iptcrdr_allocation_failure(
			e, NULL, NULL, "addpeerdscprule", "protocol match");
	e->nfcache = NFC_IP_DST_PT | NFC_IP_SRC_PT;
	target = get_dscp_target(dscp);
	if (!target)
		return miniupnpd_iptcrdr_allocation_failure(
			e, match, NULL, "addpeerdscprule", "DSCP target");
	e->nfcache |= NFC_UNKNOWN;
	tmp = realloc(e, sizeof(struct ipt_entry)
	               + match->u.match_size
				   + target->u.target_size);
	if (!tmp)
		return miniupnpd_iptcrdr_allocation_failure(
			e, match, target, "addpeerdscprule", "rule buffer");
	e = tmp;
	memcpy(e->elems, match, match->u.match_size);
	memcpy(e->elems + match->u.match_size, target, target->u.target_size);
	e->target_offset = sizeof(struct ipt_entry)
	                   + match->u.match_size;
	e->next_offset = sizeof(struct ipt_entry)
	                 + match->u.match_size
					 + target->u.target_size;

	/* internal host */
	if(iaddr && (iaddr[0] != '\0') && (0 != strcmp(iaddr, "*")))
	{
		e->ip.src.s_addr = inet_addr(iaddr);
		e->ip.smsk.s_addr = INADDR_NONE;
	}
	/* remote host */
	if(rhost && (rhost[0] != '\0') && (0 != strcmp(rhost, "*")))
	{
		e->ip.dst.s_addr = inet_addr(rhost);
		e->ip.dmsk.s_addr = INADDR_NONE;
	}

	r = iptc_init_verify_and_append("mangle", miniupnpd_nat_chain, e,
	                                "addpeerDSCPrule");
	free(target);
	free(match);
	free(e);
	return r;
}


/* ================================= */
static struct ipt_entry_target *
get_accept_target(void)
{
	struct ipt_entry_target * target = NULL;
	size_t size;
	int saved_errno;
	size =   IPT_ALIGN(sizeof(struct ipt_entry_target))
	       + IPT_ALIGN(sizeof(int));
	target = calloc(1, size);
	if (!target) {
		saved_errno = errno ? errno : ENOMEM;
		syslog(LOG_ERR, "%s: calloc(%lu) error", "get_accept_target",
		       (unsigned long)size);
		errno = saved_errno;
		return NULL;
	}
	target->u.user.target_size = size;
	strncpy(target->u.user.name, "ACCEPT", sizeof(target->u.user.name));
	return target;
}

/* add_filter_rule()
 * iptables -t filter -A MINIUPNPD [-s <rhost>] -p <proto> -d <iaddr> --dport <iport> -j ACCEPT */
static int
add_filter_rule(int proto, const char * rhost,
                const char * iaddr, unsigned short iport)
{
	int r = 0;
	struct ipt_entry * e;
	struct ipt_entry * tmp;
	struct ipt_entry_match *match = NULL;
	struct ipt_entry_target *target = NULL;

	e = calloc(1, sizeof(struct ipt_entry));
	if (!e)
		return miniupnpd_iptcrdr_allocation_failure(
			NULL, NULL, NULL, "add_filter_rule", "rule entry");
	e->ip.proto = proto;
	if(proto == IPPROTO_TCP) {
		match = get_tcp_match(iport,0);
	} else {
		match = get_udp_match(iport,0);
	}
	if (!match)
		return miniupnpd_iptcrdr_allocation_failure(
			e, NULL, NULL, "add_filter_rule", "protocol match");
	e->nfcache = NFC_IP_DST_PT;
	e->ip.dst.s_addr = inet_addr(iaddr);
	e->ip.dmsk.s_addr = INADDR_NONE;
	target = get_accept_target();
	if (!target)
		return miniupnpd_iptcrdr_allocation_failure(
			e, match, NULL, "add_filter_rule", "ACCEPT target");
	e->nfcache |= NFC_UNKNOWN;
	tmp = realloc(e, sizeof(struct ipt_entry)
	               + match->u.match_size
				   + target->u.target_size);
	if (!tmp)
		return miniupnpd_iptcrdr_allocation_failure(
			e, match, target, "add_filter_rule", "rule buffer");
	e = tmp;
	memcpy(e->elems, match, match->u.match_size);
	memcpy(e->elems + match->u.match_size, target, target->u.target_size);
	e->target_offset = sizeof(struct ipt_entry)
	                   + match->u.match_size;
	e->next_offset = sizeof(struct ipt_entry)
	                 + match->u.match_size
					 + target->u.target_size;
	/* remote host */
	if(rhost && (rhost[0] != '\0') && (0 != strcmp(rhost, "*")))
	{
		e->ip.src.s_addr = inet_addr(rhost);
		e->ip.smsk.s_addr = INADDR_NONE;
	}

	r = iptc_init_verify_and_append("filter", miniupnpd_forward_chain, e, "add_filter_rule");
	free(target);
	free(match);
	free(e);
	return r;
}

/* return an (malloc'ed) array of "external" port for which there is
 * a port mapping. number is the size of the array */
unsigned short *
get_portmappings_in_range(unsigned short startport, unsigned short endport,
                          int proto, unsigned int * number)
{
	unsigned short * array;
	unsigned int capacity;
	unsigned short eport;
	IPTC_HANDLE h;
	const struct ipt_entry * e;
	const struct ipt_entry_match *match;

	*number = 0;
	capacity = 128;
	array = calloc(capacity, sizeof(unsigned short));
	if(!array)
	{
		syslog(LOG_ERR, "%s() : calloc error", "get_portmappings_in_range");
		return NULL;
	}

	h = iptc_init("nat");
	if(!h)
	{
		syslog(LOG_ERR, "%s() : iptc_init() failed : %s",
		       "get_portmappings_in_range", iptc_strerror(errno));
		free(array);
		return NULL;
	}
	if(!iptc_is_chain(miniupnpd_nat_chain, h))
	{
		syslog(LOG_ERR, "chain %s not found", miniupnpd_nat_chain);
		free(array);
		array = NULL;
	}
	else
	{
#ifdef IPTABLES_143
		for(e = iptc_first_rule(miniupnpd_nat_chain, h);
		    e;
			e = iptc_next_rule(e, h))
#else
		for(e = iptc_first_rule(miniupnpd_nat_chain, &h);
		    e;
			e = iptc_next_rule(e, &h))
#endif
		{
			if(proto == e->ip.proto)
			{
				match = (const struct ipt_entry_match *)&e->elems;
				if(0 == strncmp(match->u.user.name, "tcp", IPT_FUNCTION_MAXNAMELEN))
				{
					const struct ipt_tcp * info;
					info = (const struct ipt_tcp *)match->data;
					eport = info->dpts[0];
				}
				else
				{
					const struct ipt_udp * info;
					info = (const struct ipt_udp *)match->data;
					eport = info->dpts[0];
				}
				if(startport <= eport && eport <= endport)
				{
					if (*number >= capacity)
					{
						unsigned short *tmp;
						size_t next_capacity;
						int saved_errno;

						if (miniupnpd_portmapping_capacity_next(
								capacity, &next_capacity) != 0) {
							saved_errno = errno ? errno : EOVERFLOW;
							syslog(LOG_ERR,
							       "get_portmappings_in_range(): capacity overflow");
							*number = 0;
							free(array);
							array = NULL;
							errno = saved_errno;
							break;
						}

						tmp = realloc(array,
						              sizeof(unsigned short) * next_capacity);
						if (!tmp) {
							saved_errno = errno ? errno : ENOMEM;
							syslog(LOG_ERR,
							       "get_portmappings_in_range(): realloc(%lu) error",
							       (unsigned long)(sizeof(unsigned short) * next_capacity));
							*number = 0;
							free(array);
							array = NULL;
							errno = saved_errno;
							break;
						}
						array = tmp;
						capacity = (unsigned int)next_capacity;
					}
					array[*number] = eport;
					(*number)++;
				}
			}
		}
	}
	if(h)
#ifdef IPTABLES_143
		iptc_free(h);
#else
		iptc_free(&h);
#endif
	return array;
}

int
update_portmapping_desc_timestamp(const char * ifname,
                   unsigned short eport, int proto,
                   const char * desc, unsigned int timestamp)
{
	struct rdr_desc * desc_entry;

	UNUSED(ifname);
	desc_entry = prepare_redirect_desc(eport, proto, desc, timestamp);
	if(!desc_entry)
		return -1;
	replace_redirect_desc(eport, proto, desc_entry);
	return 0;
}

static int
update_rule_and_commit(const char * table, const char * chain,
                       unsigned index, const struct ipt_entry * e)
{
	IPTC_HANDLE h;
	int r = 0;
	int saved_errno = 0;

	h = iptc_init(table);
	if(!h)
	{
		saved_errno = errno ? errno : EIO;
		syslog(LOG_ERR, "%s() : iptc_init() failed : %s",
		       "update_rule_and_commit", iptc_strerror(saved_errno));
		errno = saved_errno;
		return -1;
	}
#ifdef IPTABLES_143
	if(!iptc_replace_entry(chain, e, index, h))
#else
	if(!iptc_replace_entry(chain, e, index, &h))
#endif
	{
		saved_errno = errno ? errno : EIO;
		syslog(LOG_ERR, "%s(): iptc_replace_entry: %s",
		       "update_rule_and_commit", iptc_strerror(saved_errno));
		r = -1;
	}
#ifdef IPTABLES_143
	else if(!iptc_commit(h))
#else
	else if(!iptc_commit(&h))
#endif
	{
		saved_errno = errno ? errno : EIO;
		syslog(LOG_ERR, "%s(): iptc_commit: %s",
		       "update_rule_and_commit", iptc_strerror(saved_errno));
		r = -1;
	}
#ifdef IPTABLES_143
	iptc_free(h);
#else
	iptc_free(&h);
#endif
	if (r < 0)
		errno = saved_errno;
	return r;
}

int
update_portmapping(const char * ifname, unsigned short eport, int proto,
                   unsigned short iport, const char * desc,
                   unsigned int timestamp)
{
	int r = 0;
	int nat_status = -1;
	int rollback_status;
	int failure_errno;
	unsigned nat_index = 0;
	int found = 0;
	unsigned index = 0;
	unsigned i = 0;
	IPTC_HANDLE h;
	const struct ipt_entry * e;
	struct ipt_entry * new_e = NULL;
	struct ipt_entry *filter_e = NULL;
	size_t entry_len;
	const struct ipt_entry_target * target;
	struct ip_nat_multi_range * mr;
	const struct ipt_entry_match *match;
	uint32_t iaddr = 0;
	unsigned short old_iport = 0;
	struct rdr_desc * desc_entry;

	desc_entry = prepare_redirect_desc(eport, proto, desc, timestamp);
	if(!desc_entry)
		return -1;

	h = iptc_init("nat");
	if(!h)
	{
		syslog(LOG_ERR, "%s() : iptc_init() failed : %s",
		       "update_portmapping", iptc_strerror(errno));
		free(desc_entry);
		return -1;
	}
	/* First step : find the right nat rule */
	if(!iptc_is_chain(miniupnpd_nat_chain, h))
	{
		syslog(LOG_ERR, "chain %s not found", miniupnpd_nat_chain);
		r = -1;
	}
	else
	{
#ifdef IPTABLES_143
		for(e = iptc_first_rule(miniupnpd_nat_chain, h);
		    e;
			e = iptc_next_rule(e, h), i++)
#else
		for(e = iptc_first_rule(miniupnpd_nat_chain, &h);
		    e;
			e = iptc_next_rule(e, &h), i++)
#endif
		{
			if(proto==e->ip.proto)
			{
				match = (const struct ipt_entry_match *)&e->elems;
				if(0 == strncmp(match->u.user.name, "tcp", IPT_FUNCTION_MAXNAMELEN))
				{
					const struct ipt_tcp * info;
					info = (const struct ipt_tcp *)match->data;
					if(eport != info->dpts[0])
						continue;
				}
				else
				{
					const struct ipt_udp * info;
					info = (const struct ipt_udp *)match->data;
					if(eport != info->dpts[0])
						continue;
				}
				/* we found the right rule */
				found = 1;
				index = i;
				target = (void *)e + e->target_offset;
				mr = (struct ip_nat_multi_range *)&target->data[0];
				iaddr = mr->range[0].min_ip;
				old_iport = ntohs(mr->range[0].min.all);
				entry_len = sizeof(struct ipt_entry) + match->u.match_size + target->u.target_size;
				new_e = malloc(entry_len);
				if(new_e == NULL) {
					syslog(LOG_ERR, "%s: malloc(%u) error",
					       "update_portmapping", (unsigned)entry_len);
					r = -1;
				}
				else
				{
					memcpy(new_e, e, entry_len);
				}
				break;
			}
		}
	}
#ifdef IPTABLES_143
	iptc_free(h);
#else
	iptc_free(&h);
#endif
	if(!found || r < 0) {
		free(desc_entry);
		return -1;
	}
	syslog(LOG_INFO, "Trying to update nat rule at index %u", index);
	target = (void *)new_e + new_e->target_offset;
	mr = (struct ip_nat_multi_range *)&target->data[0];
	mr->range[0].min.all = mr->range[0].max.all = htons(iport);
	/* first update the nat rule */
	nat_index = index;
	r = update_rule_and_commit("nat", miniupnpd_nat_chain, nat_index, new_e);
	if (r < 0) {
		free(new_e);
		new_e = NULL;
		free(desc_entry);
		return r;
	}
	nat_status = r;

	/* update filter rule; any failure must roll back the NAT rule */
	h = iptc_init("filter");
	if (!h) {
		syslog(LOG_ERR, "%s() : iptc_init() failed : %s",
		       "update_portmapping", iptc_strerror(errno));
		r = -1;
		goto rollback_nat;
	}
	i = 0; found = 0;
	if (!iptc_is_chain(miniupnpd_forward_chain, h)) {
		syslog(LOG_ERR, "chain %s not found", miniupnpd_forward_chain);
		r = -1;
	}
	else
	{
		/* we must find the right index for the filter rule */
#ifdef IPTABLES_143
		for(e = iptc_first_rule(miniupnpd_forward_chain, h);
		    e;
			e = iptc_next_rule(e, h), i++)
#else
		for(e = iptc_first_rule(miniupnpd_forward_chain, &h);
		    e;
			e = iptc_next_rule(e, &h), i++)
#endif
		{
			if(proto!=e->ip.proto)
				continue;
			target = (void *)e + e->target_offset;
			match = (const struct ipt_entry_match *)&e->elems;
			if(0 == strncmp(match->u.user.name, "tcp", IPT_FUNCTION_MAXNAMELEN))
			{
				const struct ipt_tcp * info;
				info = (const struct ipt_tcp *)match->data;
				if(old_iport != info->dpts[0])
					continue;
			}
			else
			{
				const struct ipt_udp * info;
				info = (const struct ipt_udp *)match->data;
				if(old_iport != info->dpts[0])
					continue;
			}
			if(iaddr != e->ip.dst.s_addr)
				continue;
			index = i;
			found = 1;
			entry_len = sizeof(struct ipt_entry) + match->u.match_size + target->u.target_size;
			filter_e = malloc(entry_len);
			if (filter_e == NULL) {
				syslog(LOG_ERR, "%s: malloc(%u) error",
				       "update_portmapping filter", (unsigned)entry_len);
				r = -1;
			} else {
				memcpy(filter_e, e, entry_len);
			}
			break;
		}
	}
#ifdef IPTABLES_143
	iptc_free(h);
#else
	iptc_free(&h);
#endif
	if (!found || r < 0) {
		if (r == 0)
			r = -1;
		goto rollback_nat;
	}

	syslog(LOG_INFO, "Trying to update filter rule at index %u", index);
	match = (const struct ipt_entry_match *)&filter_e->elems;
	if (0 == strncmp(match->u.user.name, "tcp", IPT_FUNCTION_MAXNAMELEN)) {
		struct ipt_tcp *info;
		info = (struct ipt_tcp *)match->data;
		info->dpts[0] = info->dpts[1] = iport;
	} else {
		struct ipt_udp *info;
		info = (struct ipt_udp *)match->data;
		info->dpts[0] = info->dpts[1] = iport;
	}
	r = update_rule_and_commit("filter", miniupnpd_forward_chain, index, filter_e);
	if (miniupnpd_portmapping_rollback_required(nat_status, r))
		goto rollback_nat;

	replace_redirect_desc(eport, proto, desc_entry);
	desc_entry = NULL;
	free(filter_e);
	filter_e = NULL;
	free(new_e);
	new_e = NULL;
	return 0;

rollback_nat:
	failure_errno = errno ? errno : EIO;
	if (miniupnpd_portmapping_rollback_required(nat_status, r)) {
		target = (void *)new_e + new_e->target_offset;
		mr = (struct ip_nat_multi_range *)&target->data[0];
		mr->range[0].min.all = mr->range[0].max.all = htons(old_iport);
		rollback_status = update_rule_and_commit(
			"nat", miniupnpd_nat_chain, nat_index, new_e);
		if (rollback_status != 0) {
			syslog(LOG_ERR,
			       "failed to roll back NAT port mapping after filter update failure (port=%hu proto=%d status=%d)",
			       eport, proto, rollback_status);
		}
		r = miniupnpd_portmapping_failure_result(r, rollback_status);
	}
	free(desc_entry);
	free(filter_e);
	free(new_e);
	errno = failure_errno;
	return r;
}

/* ================================ */
#ifdef DEBUG
static int
print_match(const struct ipt_entry_match *match)
{
	printf("match %s :\n", match->u.user.name);
	if(0 == strncmp(match->u.user.name, "tcp", IPT_FUNCTION_MAXNAMELEN))
	{
		struct ipt_tcp * tcpinfo;
		tcpinfo = (struct ipt_tcp *)match->data;
		printf("  srcport = %hu:%hu dstport = %hu:%hu\n",
		       tcpinfo->spts[0], tcpinfo->spts[1],
			   tcpinfo->dpts[0], tcpinfo->dpts[1]);
	}
	else if(0 == strncmp(match->u.user.name, "udp", IPT_FUNCTION_MAXNAMELEN))
	{
		struct ipt_udp * udpinfo;
		udpinfo = (struct ipt_udp *)match->data;
		printf("  srcport = %hu:%hu dstport = %hu:%hu\n",
		       udpinfo->spts[0], udpinfo->spts[1],
			   udpinfo->dpts[0], udpinfo->dpts[1]);
	}
	return 0;
}

static void
print_iface(const char * iface, const unsigned char * mask, int invert)
{
	unsigned i;
	if(mask[0] == 0)
		return;
	if(invert)
		printf("! ");
	for(i=0; i<IFNAMSIZ; i++)
	{
		if(mask[i])
		{
			if(iface[i])
				putchar(iface[i]);
		}
		else
		{
			if(iface[i-1])
				putchar('+');
			break;
		}
	}
}

static void
printip(uint32_t ip)
{
	printf("%u.%u.%u.%u", ip >> 24, (ip >> 16) & 0xff,
	       (ip >> 8) & 0xff, ip & 0xff);
}

/* for debug */
/* read the "filter" and "nat" tables */
int
list_redirect_rule(const char * ifname)
{
	IPTC_HANDLE h;
	const struct ipt_entry * e;
	const struct ipt_entry_target * target;
	const struct ip_nat_multi_range * mr;
	const char * target_str;
	char addr[16], mask[16];
	unsigned int index;
	(void)ifname;

	h = iptc_init("nat");
	if(!h)
	{
		printf("iptc_init() error : %s\n", iptc_strerror(errno));
		return -1;
	}
	if(!iptc_is_chain(miniupnpd_nat_chain, h))
	{
		printf("chain %s not found\n", miniupnpd_nat_chain);
#ifdef IPTABLES_143
		iptc_free(h);
#else
		iptc_free(&h);
#endif
		return -1;
	}
	index = 0;
#ifdef IPTABLES_143
	for(e = iptc_first_rule(miniupnpd_nat_chain, h);
		e;
		e = iptc_next_rule(e, h))
	{
		target_str = iptc_get_target(e, h);
#else
	for(e = iptc_first_rule(miniupnpd_nat_chain, &h);
		e;
		e = iptc_next_rule(e, &h))
	{
		target_str = iptc_get_target(e, &h);
#endif
		printf("=== rule #%u ===\n", index);
		inet_ntop(AF_INET, &e->ip.src, addr, sizeof(addr));
		inet_ntop(AF_INET, &e->ip.smsk, mask, sizeof(mask));
		printf("src = %s%s/%s\t", (e->ip.invflags & IPT_INV_SRCIP)?"! ":"",
		       /*inet_ntoa(e->ip.src), inet_ntoa(e->ip.smsk)*/
		       addr, mask);
		inet_ntop(AF_INET, &e->ip.dst, addr, sizeof(addr));
		inet_ntop(AF_INET, &e->ip.dmsk, mask, sizeof(mask));
		printf("dst = %s%s/%s\n", (e->ip.invflags & IPT_INV_DSTIP)?"! ":"",
		       /*inet_ntoa(e->ip.dst), inet_ntoa(e->ip.dmsk)*/
		       addr, mask);
		/*printf("in_if = %s  out_if = %s\n", e->ip.iniface, e->ip.outiface);*/
		printf("in_if = ");
		print_iface(e->ip.iniface, e->ip.iniface_mask,
		            e->ip.invflags & IPT_INV_VIA_IN);
		printf("\tout_if = ");
		print_iface(e->ip.outiface, e->ip.outiface_mask,
		            e->ip.invflags & IPT_INV_VIA_OUT);
		printf("\n");
		printf("ip.proto = %s%d\n", (e->ip.invflags & IPT_INV_PROTO)?"! ":"",
		       e->ip.proto);
		/* display matches stuff */
		if(e->target_offset)
		{
			IPT_MATCH_ITERATE(e, print_match);
			/*printf("\n");*/
		}
		printf("target = %s :\n", target_str);
		target = (void *)e + e->target_offset;
		mr = (const struct ip_nat_multi_range *)&target->data[0];
		printf("  ips ");
		printip(ntohl(mr->range[0].min_ip));
		printf(" ");
		printip(ntohl(mr->range[0].max_ip));
		printf("\n  ports %hu %hu\n", ntohs(mr->range[0].min.all),
		          ntohs(mr->range[0].max.all));
		printf("  flags = %x\n", mr->range[0].flags);
		index++;
	}
	if(h)
#ifdef IPTABLES_143
		iptc_free(h);
#else
		iptc_free(&h);
#endif
	printf("======\n");
	return 0;
}
#endif


/* Keep the legacy API for existing callers that only need aggregate status. */
int
delete_redirect_and_filter_rules(unsigned short eport, int proto)
{
	return delete_redirect_and_filter_rules_ex(eport, proto, NULL);
}
