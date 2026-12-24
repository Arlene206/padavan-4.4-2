/*
 * MiniUPnP project
 * http://miniupnp.free.fr/ or http://miniupnp.tuxfamily.org/
 * (c) 2015 Tomofumi Hayashi
 * 
 * This software is subject to the conditions detailed
 * in the LICENCE file provided within the distribution.
 */
#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <syslog.h>
#include <sys/errno.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <net/if.h>
#include <dlfcn.h>

#include <linux/version.h>

#include <linux/netfilter.h>
#include <linux/netfilter/nfnetlink.h>
#include <linux/netfilter/nf_tables.h>

#include <libmnl/libmnl.h>
#include <libnftnl/rule.h>
#include <libnftnl/expr.h>

#include "tiny_nf_nat.h"

#include "../macros.h"
#include "../config.h"
#include "nftnlrdr.h"
#include "../upnpglobalvars.h"

#include "nftnlrdr_misc.h"
#include "../netfilter/iptcrdr_capacity_policy.h"
#include "nftnlrdr_output_policy.h"
#include "nftnlrdr_lookup_policy.h"
#include "nftnlrdr_timestamp_policy.h"
#include "../miniupnpd_peer_metadata_policy.h"

static struct miniupnpd_nft_redirect_timestamp *redirect_timestamps;
static struct miniupnpd_peer_metadata *peer_metadata_list;

#ifdef DEBUG
#define d_printf(x) do { printf x; } while (0)
#else
#define d_printf(x)
#endif

/* dummy init and shutdown functions */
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
			       "could not enumerate stale nft PCP PEER rules during initialization: %s",
			       strerror(saved_errno));
			errno = saved_errno;
			return -1;
		}
		if (delete_peer_redirect_rule_ex(&peer_key) != 0) {
			saved_errno = errno ? errno : EIO;
			syslog(LOG_ERR,
			       "could not remove stale nft PCP PEER mapping %hu/%d: %s",
			       eport, proto, strerror(saved_errno));
			errno = saved_errno;
			return -1;
		}
	}
}

int init_redirect(void)
{
	miniupnpd_nft_timestamp_clear(&redirect_timestamps);
	miniupnpd_peer_metadata_clear(&peer_metadata_list);
	/*
	 * Kernel PEER rules from a previous daemon instance have no surviving
	 * process-local expiry metadata; never reinterpret them as permanent.
	 */
	return miniupnpd_clear_stale_peer_rules();
}

void shutdown_redirect(void)
{
	miniupnpd_nft_timestamp_clear(&redirect_timestamps);
	miniupnpd_peer_metadata_clear(&peer_metadata_list);
}


int
add_redirect_rule2(const char * ifname,
		   const char * rhost, unsigned short eport,
		   const char * iaddr, unsigned short iport, int proto,
		   const char * desc, unsigned int timestamp)
{
	struct nft_rule *r;
	struct miniupnpd_nft_redirect_timestamp *timestamp_entry;
	struct in_addr remote_host;
	in_addr_t remote_addr = 0;
	int result;

	/* The SOAP boundary validates and resolves RemoteHost, but keep the
	 * firewall backend fail-closed for any other internal caller as well. */
	if (rhost != NULL && rhost[0] != '\0' && strcmp(rhost, "*") != 0) {
		if (inet_pton(AF_INET, rhost, &remote_host) != 1) {
			errno = EINVAL;
			return -1;
		}
		remote_addr = remote_host.s_addr;
	}
	timestamp_entry = miniupnpd_nft_timestamp_prepare(eport, proto, timestamp);
	if (timestamp_entry == NULL)
		return -1;
        d_printf(("add redirect rule2(%s, %s, %u, %s, %u, %d, %s)!\n",
	          ifname, rhost, eport, iaddr, iport, proto, desc));
	r = rule_set_dnat(NFPROTO_IPV4, ifname, proto,
			  remote_addr, eport,
			  inet_addr(iaddr), iport, desc, NULL);
	result = nft_send_request(r, NFT_MSG_NEWRULE);
	if (result == 0)
		miniupnpd_nft_timestamp_publish(&redirect_timestamps, timestamp_entry);
	else
		free(timestamp_entry);
	return result;
}

/*
 * This function submit the rule as following: 
 * nft add rule nat miniupnpd-pcp-peer ip 
 *    saddr <iaddr> ip daddr <rhost> tcp sport <iport> 
 *    tcp dport <rport> snat <eaddr>:<eport>
 */
int
add_peer_redirect_rule2(const char * ifname,
			const char * rhost, unsigned short rport,
			const char * eaddr, unsigned short eport,
			const char * iaddr, unsigned short iport, int proto,
			const char * desc, unsigned int timestamp)
{
	struct nft_rule *r;
	struct in_addr external_address, internal_address, remote_address;
	struct miniupnpd_peer_rule_key peer_key;
	struct miniupnpd_peer_metadata *metadata;
	int result;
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

        d_printf(("add peer redirect rule2()!\n"));
	r = rule_set_snat(NFPROTO_IPV4, proto,
			  peer_key.rhost, rport,
			  peer_key.eaddr, eport,
			  peer_key.iaddr, iport, desc, NULL);
	result = nft_send_request(r, NFT_MSG_NEWRULE);
	if (result == 0) {
		miniupnpd_peer_metadata_publish(&peer_metadata_list, metadata);
		metadata = NULL;
	}
	free(metadata);
	return result;
}

/*
 * This function submit the rule as following: 
 * nft add rule filter miniupnpd 
 *    ip daddr <iaddr> tcp dport <iport> accept
 * 
 */
int
add_filter_rule2(const char * ifname,
		 const char * rhost, const char * iaddr,
		 unsigned short eport, unsigned short iport,
		 int proto, const char * desc)
{
	struct nft_rule *r = NULL;
	in_addr_t rhost_addr = 0;

	d_printf(("add_filter_rule2(%s, %s, %s, %d, %d, %d, %s)\n",
	          ifname, rhost, iaddr, eport, iport, proto, desc));
	if (rhost != NULL && strcmp(rhost, "") != 0) {
            rhost_addr = inet_addr(rhost);
        }
	r = rule_set_filter(NFPROTO_IPV4, ifname, proto,
			    rhost_addr, inet_addr(iaddr), eport, iport,
			    desc, 0);
	return nft_send_request(r, NFT_MSG_NEWRULE);
}

/*
 * add_peer_dscp_rule2() is not supported due to nft does not support
 * dscp set.
 */
int
add_peer_dscp_rule2(const char * ifname,
		    const char * rhost, unsigned short rport,
		    unsigned char dscp,
		    const char * iaddr, unsigned short iport, int proto,
		    const char * desc, unsigned int timestamp)
{
	UNUSED(ifname); UNUSED(rhost); UNUSED(rport); 
	UNUSED(dscp); UNUSED(iaddr); UNUSED(iport); UNUSED(proto);
	UNUSED(desc); UNUSED(timestamp);
	errno = EOPNOTSUPP;
	syslog(LOG_ERR, "add_peer_dscp_rule2: not supported");
	return -1;
}

/*
 * Format rule handles as decimal text for the rule builders.
 */
static void
format_nft_handle(uint64_t handle, char *buffer, size_t buffer_size)
{
	(void)snprintf(buffer, buffer_size, "%llu",
	               (unsigned long long)handle);
}

/*
 * Replace the description stored in the existing DNAT rule.
 */
int
update_portmapping_desc_timestamp(const char *ifname,
                                  unsigned short eport, int proto,
                                  const char *desc, unsigned int timestamp)
{
	rule_t *p;
	char handle[32];
	struct nft_rule *replacement;
	struct miniupnpd_nft_redirect_timestamp *timestamp_entry;
	int saved_errno;

	timestamp_entry = miniupnpd_nft_timestamp_prepare(eport, proto, timestamp);
	if (timestamp_entry == NULL)
		return -1;
	reflesh_nft_cache(NFPROTO_IPV4);
	if (!nft_cache_is_valid()) {
		saved_errno = errno ? errno : EIO;
		free(timestamp_entry);
		errno = saved_errno;
		return -1;
	}
	LIST_FOREACH(p, &head, entry) {
		if (!miniupnpd_nft_redirect_rule_matches(
				p->table, NFT_TABLE_NAT,
				p->chain, miniupnpd_nft_nat_chain,
				p->type, RULE_NAT,
				p->nat_type, NFT_NAT_DNAT,
				p->proto, proto, p->eport, eport))
			continue;
		format_nft_handle(p->handle, handle, sizeof(handle));
		replacement = rule_set_dnat(p->family, ifname, proto,
					    p->rhost, eport, p->iaddr,
					    p->iport, desc, handle);
		if (nft_send_request_replace(replacement) == 0) {
			miniupnpd_nft_timestamp_publish(&redirect_timestamps, timestamp_entry);
			return 0;
		}
		free(timestamp_entry);
		return -1;
	}
	free(timestamp_entry);
	errno = ENOENT;
	return -1;
}

/*
 * Update both halves of an existing redirect. If filter replacement fails,
 * restore the original DNAT rule before returning an error.
 */
int
update_portmapping(const char *ifname, unsigned short eport, int proto,
                   unsigned short iport, const char *desc,
                   unsigned int timestamp)
{
	rule_t *nat_rule = NULL, *filter_rule = NULL, *p;
	struct nft_rule *replacement;
	char nat_handle[32], filter_handle[32];
	char *old_desc;
	in_addr_t internal_addr, nat_rhost, filter_rhost;
	uint16_t old_iport;
	uint32_t nat_family, filter_family;
	uint64_t nat_rule_handle, filter_rule_handle;
	int rollback_status, saved_errno;
	struct miniupnpd_nft_redirect_timestamp *timestamp_entry;

	timestamp_entry = miniupnpd_nft_timestamp_prepare(eport, proto, timestamp);
	if (timestamp_entry == NULL)
		return -1;
	reflesh_nft_cache(NFPROTO_IPV4);
	if (!nft_cache_is_valid()) {
		saved_errno = errno ? errno : EIO;
		free(timestamp_entry);
		errno = saved_errno;
		return -1;
	}
	LIST_FOREACH(p, &head, entry) {
		if (miniupnpd_nft_redirect_rule_matches(
				p->table, NFT_TABLE_NAT,
				p->chain, miniupnpd_nft_nat_chain,
				p->type, RULE_NAT, p->nat_type, NFT_NAT_DNAT,
				p->proto, proto, p->eport, eport)) {
			nat_rule = p;
			break;
		}
	}
	if (nat_rule == NULL) {
		free(timestamp_entry);
		errno = ENOENT;
		return -1;
	}

	internal_addr = nat_rule->iaddr;
	old_iport = nat_rule->iport;
	nat_rhost = nat_rule->rhost;
	nat_family = nat_rule->family;
	nat_rule_handle = nat_rule->handle;
	old_desc = strdup(nat_rule->desc != NULL ? nat_rule->desc : "");
	if (old_desc == NULL) {
		free(timestamp_entry);
		return -1;
	}

	LIST_FOREACH(p, &head, entry) {
		if (miniupnpd_nft_filter_rule_matches(
				p->table, NFT_TABLE_FILTER,
				p->chain, miniupnpd_nft_forward_chain,
				p->type, RULE_FILTER, p->filter_action, NF_ACCEPT,
				p->ingress_ifidx, nat_rule->ingress_ifidx,
				p->egress_ifidx, 0,
				p->proto, proto,
				p->iaddr, internal_addr, p->eport, old_iport)) {
			filter_rule = p;
			break;
		}
	}
	if (filter_rule == NULL) {
		free(old_desc);
		free(timestamp_entry);
		errno = ENOENT;
		return -1;
	}
	filter_rhost = filter_rule->rhost;
	filter_family = filter_rule->family;
	filter_rule_handle = filter_rule->handle;
	format_nft_handle(nat_rule_handle, nat_handle, sizeof(nat_handle));
	format_nft_handle(filter_rule_handle, filter_handle, sizeof(filter_handle));

	replacement = rule_set_dnat(nat_family, ifname, proto, nat_rhost,
				    eport, internal_addr, iport, desc, nat_handle);
	if (nft_send_request_replace(replacement) != 0) {
		free(old_desc);
		free(timestamp_entry);
		return -1;
	}
	replacement = rule_set_filter(filter_family, ifname, proto,
				      filter_rhost, internal_addr, eport,
				      iport, desc, filter_handle);
	if (nft_send_request_replace(replacement) == 0) {
		miniupnpd_nft_timestamp_publish(&redirect_timestamps, timestamp_entry);
		free(old_desc);
		return 0;
	}

	saved_errno = errno ? errno : EIO;
	replacement = rule_set_dnat(nat_family, ifname, proto, nat_rhost,
				    eport, internal_addr, old_iport, old_desc,
				    nat_handle);
	rollback_status = nft_send_request_replace(replacement);
	if (rollback_status != 0)
		syslog(LOG_ERR, "failed to restore nft DNAT rule after filter update failure (port=%hu proto=%d)",
		       eport, proto);
	free(old_desc);
	free(timestamp_entry);
	errno = saved_errno;
	return -1;
}

/*
 * Delete NAT and filter halves and report whether the primary mapping was
 * removed. This controls lease-file cleanup in _upnp_delete_redir().
 */
int
delete_redirect_and_filter_rules_ex(unsigned short eport, int proto,
                                     int *primary_removed)
{
	rule_t *nat_rule = NULL, *peer_rule = NULL, *p;
	struct nft_rule *deletion, *restore;
	in_addr_t internal_addr, remote_addr;
	uint16_t internal_port;
	uint32_t family, ingress_ifidx;
	char ifname[IF_NAMESIZE];
	const char *ifname_ptr = NULL;
	char *description = NULL;
	int rollback_status, saved_errno;

	if (primary_removed != NULL)
		*primary_removed = 0;
	reflesh_nft_cache(NFPROTO_IPV4);
	if (!nft_cache_is_valid()) {
		if (errno == 0)
			errno = EIO;
		return -1;
	}

	LIST_FOREACH(p, &head, entry) {
		if (miniupnpd_nft_redirect_rule_matches(
				p->table, NFT_TABLE_NAT,
				p->chain, miniupnpd_nft_nat_chain,
				p->type, RULE_NAT, p->nat_type, NFT_NAT_DNAT,
				p->proto, proto, p->eport, eport)) {
			nat_rule = p;
			break;
		}
	}

	if (nat_rule != NULL) {
		internal_addr = nat_rule->iaddr;
		internal_port = nat_rule->iport;
		remote_addr = nat_rule->rhost;
		family = nat_rule->family;
		ingress_ifidx = nat_rule->ingress_ifidx;
		if (nat_rule->desc != NULL) {
			description = strdup(nat_rule->desc);
			if (description == NULL)
				return -1;
		}
		if (ingress_ifidx != 0) {
			if (if_indextoname(ingress_ifidx, ifname) == NULL) {
				free(description);
				errno = ENODEV;
				return -1;
			}
			ifname_ptr = ifname;
		}

		deletion = rule_del_handle(nat_rule);
		if (nft_send_request(deletion, NFT_MSG_DELRULE) != 0) {
			free(description);
			return -1;
		}
		if (primary_removed != NULL)
			*primary_removed = 1;

		reflesh_nft_cache(NFPROTO_IPV4);
		if (!nft_cache_is_valid()) {
			if (errno == 0)
				errno = EIO;
			goto rollback_nat;
		}
		LIST_FOREACH(p, &head, entry) {
			if (!miniupnpd_nft_filter_rule_matches(
					p->table, NFT_TABLE_FILTER,
					p->chain, miniupnpd_nft_forward_chain,
					p->type, RULE_FILTER, p->filter_action, NF_ACCEPT,
					p->ingress_ifidx, ingress_ifidx,
					p->egress_ifidx, 0,
					p->proto, proto,
					p->iaddr, internal_addr, p->eport, internal_port))
				continue;
			deletion = rule_del_handle(p);
			if (nft_send_request(deletion, NFT_MSG_DELRULE) != 0)
				goto rollback_nat;
			break;
		}
	} else if (primary_removed != NULL) {
		/*
		 * PCP peer mappings have no DNAT primary. A completed scan with
		 * no redirect is eligible for peer-chain cleanup below.
		 */
		*primary_removed = 1;
	}

	/* Refresh after NAT/filter mutations before walking the peer SNAT chain. */
	reflesh_nft_cache(NFPROTO_IPV4);
	if (!nft_cache_is_valid()) {
		if (errno == 0)
			errno = EIO;
		if (nat_rule != NULL)
			goto rollback_nat;
		saved_errno = errno;
		free(description);
		errno = saved_errno;
		return -1;
	}
	LIST_FOREACH(p, &head, entry) {
		if (miniupnpd_nft_peer_snat_rule_matches(
				p->table, NFT_TABLE_NAT,
				p->chain, miniupnpd_nft_peer_chain,
				p->type, RULE_NAT, p->nat_type, NFT_NAT_SNAT,
				p->proto, proto, p->eport, eport)) {
			peer_rule = p;
			break;
		}
	}
	if (peer_rule != NULL) {
		struct miniupnpd_peer_rule_key peer_key;

		peer_key.eaddr = peer_rule->eaddr;
		peer_key.iaddr = peer_rule->iaddr;
		peer_key.rhost = peer_rule->rhost;
		peer_key.eport = peer_rule->eport;
		peer_key.iport = peer_rule->iport;
		peer_key.rport = peer_rule->rport;
		peer_key.proto = (uint8_t)peer_rule->proto;
		deletion = rule_del_handle(peer_rule);
		if (nft_send_request(deletion, NFT_MSG_DELRULE) != 0) {
			saved_errno = errno ? errno : EIO;
			free(description);
			errno = saved_errno;
			return -1;
		}
		miniupnpd_peer_metadata_remove(&peer_metadata_list, &peer_key);
	}

	miniupnpd_nft_timestamp_remove(&redirect_timestamps, eport, proto);
	free(description);
	return 0;

rollback_nat:
	saved_errno = errno ? errno : EIO;
	restore = rule_set_dnat(family, ifname_ptr, proto, remote_addr,
				eport, internal_addr, internal_port,
				description, NULL);
	rollback_status = nft_send_request(restore, NFT_MSG_NEWRULE);
	if (rollback_status == 0) {
		if (primary_removed != NULL)
			*primary_removed = 0;
	} else {
		miniupnpd_nft_timestamp_remove(&redirect_timestamps, eport, proto);
		syslog(LOG_ERR,
		       "failed to restore nft DNAT rule after filter deletion failure (port=%hu proto=%d)",
		       eport, proto);
	}
	free(description);
	errno = saved_errno;
	return -1;
}

int
delete_peer_redirect_rule_ex(const struct miniupnpd_peer_rule_key *peer_key)
{
	rule_t *peer_rule;
	struct nft_rule *deletion;
	int i;

	if (peer_key == NULL ||
	    (peer_key->proto != IPPROTO_TCP && peer_key->proto != IPPROTO_UDP)) {
		errno = EINVAL;
		return -1;
	}
	reflesh_nft_cache(NFPROTO_IPV4);
	if (!nft_cache_is_valid()) {
		if (errno == 0)
			errno = EIO;
		return -1;
	}
	for (i = 0; peer_cache != NULL && peer_cache[i] != NULL; i++) {
		peer_rule = peer_cache[i];
		if (peer_rule->eaddr != peer_key->eaddr ||
		    peer_rule->iaddr != peer_key->iaddr ||
		    peer_rule->rhost != peer_key->rhost ||
		    peer_rule->eport != peer_key->eport ||
		    peer_rule->iport != peer_key->iport ||
		    peer_rule->rport != peer_key->rport ||
		    peer_rule->proto != peer_key->proto)
			continue;
		deletion = rule_del_handle(peer_rule);
		if (nft_send_request(deletion, NFT_MSG_DELRULE) != 0)
			return -1;
		miniupnpd_peer_metadata_remove(&peer_metadata_list, peer_key);
		return 0;
	}
	/* Idempotent expiry: no peer with this exact translated flow remains. */
	miniupnpd_peer_metadata_remove(&peer_metadata_list, peer_key);
	return 0;
}

int
delete_redirect_and_filter_rules(unsigned short eport, int proto)
{
	return delete_redirect_and_filter_rules_ex(eport, proto, NULL);
}

/* 
 * get peer by index as array. 
 * return -1 when not found.
 */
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
	int i;
	struct in_addr addr;
	char *addr_str;
	rule_t *r;
	struct miniupnpd_peer_rule_key current_peer_key;
	const struct miniupnpd_peer_metadata *peer_metadata;
	UNUSED(packets); UNUSED(bytes);

        d_printf(("get_peer_rule_by_index()\n"));
	reflesh_nft_cache(NFPROTO_IPV4);
	if (!nft_cache_is_valid()) {
		if (errno == 0)
			errno = EIO;
		return -1;
	}
	if (peer_cache == NULL) {
		errno = ENOENT;
		return -1;
	}

	{
		int peer_index = 0;
		for (i = 0; peer_cache[i] != NULL; i++) {
			r = peer_cache[i];
			/* Only actual PEER SNAT mappings belong in this enumeration. */
			if (r->type != RULE_NAT || r->nat_type != NFT_NAT_SNAT ||
			    (r->proto != IPPROTO_TCP && r->proto != IPPROTO_UDP))
				continue;
			if (index == peer_index) {
				current_peer_key.eaddr = r->eaddr;
			current_peer_key.iaddr = r->iaddr;
			current_peer_key.rhost = r->rhost;
			current_peer_key.eport = r->eport;
			current_peer_key.iport = r->iport;
			current_peer_key.rport = r->rport;
			current_peer_key.proto = (uint8_t)r->proto;
			if (peer_key != NULL)
				*peer_key = current_peer_key;
			peer_metadata = miniupnpd_peer_metadata_find(
				peer_metadata_list, &current_peer_key);
			if (timestamp != NULL)
				*timestamp = peer_metadata != NULL ?
					peer_metadata->timestamp : 0;
			if (ifname != NULL) {
				if_indextoname(r->ingress_ifidx, ifname);
			}
			if (eport != NULL) {
				*eport = r->eport;
			}
			if (iaddr != NULL) {
				addr.s_addr = r->iaddr;
				addr_str = inet_ntoa(addr);
				miniupnpd_nft_copy_output_text(iaddr, iaddrlen, addr_str);
			}
			if (iport != NULL) {
				*iport = r->iport;
			}
			if (proto != NULL) {
				*proto = r->proto;
			}
			if (rhost != NULL) {
				addr.s_addr = r->rhost;
				addr_str = inet_ntoa(addr);
				miniupnpd_nft_copy_output_text(rhost, rhostlen, addr_str);
			}
			if (rport != NULL) {
				*rport = r->rport;
			}
			if (desc != NULL) {
				miniupnpd_nft_copy_output_text(desc, desclen, r->desc);
			}

			/* 
			 * TODO: Implement counter in case of add {nat,filter} 
			 */
			return 0;
			}
			peer_index++;
		}
	}
	errno = ENOENT;
	return -1;
}

/* 
 * get_redirect_rule()
 * returns -1 if the rule is not found 
 */
int
get_redirect_rule(const char * ifname, unsigned short eport, int proto,
		  char * iaddr, int iaddrlen, unsigned short * iport,
		  char * desc, int desclen,
		  char * rhost, int rhostlen,
		  unsigned int * timestamp,
		  u_int64_t * packets, u_int64_t * bytes)
{
	return get_nat_redirect_rule(NFT_TABLE_NAT,
	                             ifname, eport, proto,
	                             iaddr, iaddrlen, iport,
	                             desc, desclen,
	                             rhost, rhostlen,
	                             timestamp, packets, bytes);
}

/*
 * get_redirect_rule_by_index()
 * return -1 when the rule was not found 
 */
int
get_redirect_rule_by_index(int index,
			   char * ifname, unsigned short * eport,
			   char * iaddr, int iaddrlen, unsigned short * iport,
			   int * proto, char * desc, int desclen,
			   char * rhost, int rhostlen,
			   unsigned int * timestamp,
			   u_int64_t * packets, u_int64_t * bytes)
{
	int i;
	struct in_addr addr;
	char *addr_str;
	rule_t *r;
	UNUSED(packets); UNUSED(bytes);

        d_printf(("get_redirect_rule_by_index()\n"));
	reflesh_nft_cache(NFPROTO_IPV4);
	if (!nft_cache_is_valid()) {
		if (errno == 0)
			errno = EIO;
		return -1;
	}
	if (redirect_cache == NULL) {
		errno = ENOENT;
		return -1;
	}

	for (i = 0; redirect_cache[i] != NULL; i++) {
		if (index == i) {
			r = redirect_cache[i];
			if (timestamp != NULL)
				*timestamp = miniupnpd_nft_timestamp_get(redirect_timestamps, r->eport, r->proto);
			if (ifname != NULL) {
				if_indextoname(r->ingress_ifidx, ifname);
			}
			if (eport != NULL) {
				*eport = r->eport;
			}
			if (iaddr != NULL) {
				addr.s_addr = r->iaddr;
				addr_str = inet_ntoa(addr);
				miniupnpd_nft_copy_output_text(iaddr, iaddrlen, addr_str);
			}
			if (iport != NULL) {
				*iport = r->iport;
			}
			if (proto != NULL) {
				*proto = r->proto;
			}
			if (rhost != NULL) {
				addr.s_addr = r->rhost;
				addr_str = inet_ntoa(addr);
				miniupnpd_nft_copy_output_text(rhost, rhostlen, addr_str);
			}
			if (desc != NULL && r->desc) {
				miniupnpd_nft_copy_output_text(desc, desclen, r->desc);
			}

			/* 
			 * TODO: Implement counter in case of add {nat,filter}
			 */
			return 0;
		}
	}
	errno = ENOENT;
	return -1;
}

/*
 * return -1 not found.
 * return 0 found
 */
int
get_nat_redirect_rule(const char * nat_chain_name, const char * ifname,
		      unsigned short eport, int proto,
		      char * iaddr, int iaddrlen, unsigned short * iport,
		      char * desc, int desclen,
		      char * rhost, int rhostlen,
		      unsigned int * timestamp,
		      u_int64_t * packets, u_int64_t * bytes)
{
	rule_t *p;
	struct in_addr addr;
	char *addr_str;
	UNUSED(ifname);
	UNUSED(packets);
	UNUSED(bytes);

        d_printf(("get_nat_redirect_rule()\n"));
	reflesh_nft_cache(NFPROTO_IPV4);
	if (!nft_cache_is_valid()) {
		if (errno == 0)
			errno = EIO;
		return -1;
	}

	LIST_FOREACH(p, &head, entry) {
		if (!miniupnpd_nft_redirect_rule_matches(
				p->table, nat_chain_name,
				p->chain, miniupnpd_nft_nat_chain,
				p->type, RULE_NAT,
				p->nat_type, NFT_NAT_DNAT,
				p->proto, proto,
				p->eport, eport))
			continue;

		if (iaddr != NULL) {
			addr.s_addr = p->iaddr;
			addr_str = inet_ntoa(addr);
			miniupnpd_nft_copy_output_text(iaddr, iaddrlen, addr_str);
		}
		if (p->rhost && rhost) {
			addr.s_addr = p->rhost;
			addr_str = inet_ntoa(addr);
			miniupnpd_nft_copy_output_text(rhost, rhostlen, addr_str);
		}
		if (desc != NULL && p->desc) {
			miniupnpd_nft_copy_output_text(desc, desclen, p->desc);
		}
		if (timestamp != NULL)
			*timestamp = miniupnpd_nft_timestamp_get(redirect_timestamps, p->eport, p->proto);
		if (iport != NULL)
			*iport = p->iport;
		return 0;
	}

	errno = ENOENT;
	return -1;
}

/* 
 * return an (malloc'ed) array of "external" port for which there is
 * a port mapping. number is the size of the array 
 */
unsigned short *
get_portmappings_in_range(unsigned short startport, unsigned short endport,
			  int proto, unsigned int * number)
{
	uint32_t capacity;
	rule_t *p;
	unsigned short *array;
	unsigned short *tmp;

        d_printf(("get_portmappings_in_range()\n"));
	if (number == NULL) {
		errno = EINVAL;
		return NULL;
	}
	*number = 0;
	reflesh_nft_cache(NFPROTO_IPV4);
	if (!nft_cache_is_valid()) {
		if (errno == 0)
			errno = EIO;
		return NULL;
	}
	capacity = 128;
	array = calloc(capacity, sizeof(unsigned short));

	if (array == NULL) {
		syslog(LOG_ERR, "get_portmappings_in_range(): calloc error");
		return NULL;
	}

	LIST_FOREACH(p, &head, entry) {
		if (miniupnpd_nft_is_redirect_dnat(
				p->table, NFT_TABLE_NAT,
				p->chain, miniupnpd_nft_nat_chain,
				p->type, RULE_NAT,
				p->nat_type, NFT_NAT_DNAT) &&
		    p->proto == proto &&
		    startport <= p->eport &&
		    p->eport <= endport) {

			if (*number >= capacity) {
				size_t next_capacity;
				int saved_errno;

				if (miniupnpd_portmapping_capacity_next(
						(unsigned int)capacity, &next_capacity) != 0) {
					saved_errno = errno ? errno : EOVERFLOW;
					syslog(LOG_ERR,
					       "get_portmappings_in_range(): capacity overflow");
					*number = 0;
					free(array);
					array = NULL;
					errno = saved_errno;
					break;
				}

				tmp = realloc(array, sizeof(unsigned short) * next_capacity);
				if (tmp == NULL) {
					saved_errno = errno ? errno : ENOMEM;
					syslog(LOG_ERR,
					       "get_portmappings_in_range(): "
					       "realloc(%lu) error",
					       (unsigned long)(sizeof(unsigned short) * next_capacity));
					*number = 0;
					free(array);
					array = NULL;
					errno = saved_errno;
					break;
				}
				array = tmp;
				capacity = (uint32_t)next_capacity;
			}
			array[*number] = p->eport;
			(*number)++;
		}
	}
	return array;
}

/* for debug */
/* read the "filter" and "nat" tables */
int
list_redirect_rule(const char * ifname)
{
	rule_t *p;
	UNUSED(ifname);

	reflesh_nft_cache(NFPROTO_IPV4);
	if (!nft_cache_is_valid()) {
		if (errno == 0)
			errno = EIO;
		return -1;
	}

	LIST_FOREACH(p, &head, entry) {
		print_rule(p);
	}

	return -1;
	return 0;
}


#if 0
/* delete_rule_and_commit() :
 * subfunction used in delete_redirect_and_filter_rules() */
static int
delete_rule_and_commit(unsigned int index, IPTC_HANDLE h,
		       const char * miniupnpd_chain,
		       const char * logcaller)
{
/* TODO: Implement it */
}

/* TODO: Implement it */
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
	return ;
}

#ifdef DEBUG
static void
printip(uint32_t ip)
{
	printf("%u.%u.%u.%u", ip >> 24, (ip >> 16) & 0xff,
	       (ip >> 8) & 0xff, ip & 0xff);
}
#endif

#endif /* if 0 */
