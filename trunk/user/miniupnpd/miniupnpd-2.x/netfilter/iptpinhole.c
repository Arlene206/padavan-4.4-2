/* $Id: iptpinhole.c,v 1.16 2016/01/19 10:03:30 nanard Exp $ */
/* MiniUPnP project
 * http://miniupnp.free.fr/ or http://miniupnp.tuxfamily.org/
 * (c) 2012-2016 Thomas Bernard
 * This software is subject to the conditions detailed
 * in the LICENCE file provided within the distribution */

#include <stdlib.h>
#include <string.h>
#include <syslog.h>
#include <errno.h>
#include <arpa/inet.h>
#include <sys/queue.h>
#include <net/if.h>

#include "../config.h"
#include "../macros.h"
#include "iptpinhole.h"
#include "../upnpglobalvars.h"
#include "../miniupnpd_pinhole_policy.h"
#include "../miniupnpd_lease_time_policy.h"
#include "../miniupnpd_redirect_cleanup_policy.h"

#ifdef ENABLE_UPNPPINHOLE

#include <xtables.h>
#include <libiptc/libip6tc.h>
#include "tiny_nf_nat.h"

#define IP6TC_HANDLE struct ip6tc_handle *

static int next_uid = 1;

static LIST_HEAD(pinhole_list_t, pinhole_t) pinhole_list;

static struct pinhole_t *
get_pinhole(unsigned short uid);

struct pinhole_t {
	struct in6_addr saddr;
	struct in6_addr daddr;
	char ifname[IFNAMSIZ];
	char ifname_mask[IFNAMSIZ];
	LIST_ENTRY(pinhole_t) entries;
	unsigned int timestamp;
	unsigned short sport;
	unsigned short dport;
	unsigned short uid;
	unsigned char proto;
	char desc[];
};

/* Remove a detached registry entry and release its variable-sized record. */
static void
miniupnpd_pinhole_release_entry(struct pinhole_t *p)
{
	if (!p)
		return;
	LIST_REMOVE(p, entries);
	free(p);
}

static int flush_pinhole_chain(void)
{
	IP6TC_HANDLE h;
	int saved_errno;

	h = ip6tc_init("filter");
	if (!h) {
		saved_errno = errno ? errno : EIO;
		syslog(LOG_ERR,
		       "could not open IPv6 filter table while clearing pinholes: %s",
		       ip6tc_strerror(saved_errno));
		errno = saved_errno;
		return -1;
	}
	if (!ip6tc_is_chain(miniupnpd_v6_filter_chain, h)) {
		saved_errno = errno ? errno : ENOENT;
		goto error;
	}
	if (!ip6tc_flush_entries(miniupnpd_v6_filter_chain, h)) {
		saved_errno = errno ? errno : EIO;
		goto error;
	}
	if (!ip6tc_commit(h)) {
		saved_errno = errno ? errno : EIO;
		goto error;
	}
	ip6tc_free(h);
	return 0;

error:
	syslog(LOG_ERR, "could not clear IPv6 pinhole chain %s: %s",
	       miniupnpd_v6_filter_chain, ip6tc_strerror(saved_errno));
	ip6tc_free(h);
	errno = saved_errno;
	return -1;
}

static struct ip6t_entry *
build_pinhole_rule_entry(const struct pinhole_t *record);

int refresh_iptpinhole(void)
{
	struct pinhole_t *p;
	struct ip6t_entry *entry;
	IP6TC_HANDLE h;
	unsigned int current_time;
	int saved_errno;

	if (miniupnpd_lease_time_to_uint(time(NULL), &current_time) != 0) {
		saved_errno = errno ? errno : EIO;
		syslog(LOG_ERR,
		       "could not read a valid system time before IPv6 pinhole firewall refresh: %s",
		       strerror(saved_errno));
		errno = saved_errno;
		return -1;
	}

	/*
	 * Stage the flush and every live rule in one libip6tc transaction. The
	 * currently installed chain remains active until the complete replacement
	 * commits, so allocation/append failures cannot publish a partial set.
	 */
	errno = 0;
	h = ip6tc_init("filter");
	if (!h) {
		saved_errno = errno ? errno : EIO;
		syslog(LOG_ERR, "could not open IPv6 filter table for pinhole refresh: %s",
		       strerror(saved_errno));
		errno = saved_errno;
		return -1;
	}

	errno = 0;
	if (!ip6tc_is_chain(miniupnpd_v6_filter_chain, h)) {
		saved_errno = errno ? errno : ENOENT;
		syslog(LOG_ERR, "IPv6 pinhole chain %s is unavailable: %s",
		       miniupnpd_v6_filter_chain, strerror(saved_errno));
		goto error;
	}
	errno = 0;
	if (!ip6tc_flush_entries(miniupnpd_v6_filter_chain, h)) {
		saved_errno = errno ? errno : EIO;
		syslog(LOG_ERR, "could not stage IPv6 pinhole chain flush: %s",
		       strerror(saved_errno));
		goto error;
	}

	for (p = pinhole_list.lh_first; p != NULL; p = p->entries.le_next) {
		if (p->timestamp > 0 && p->timestamp <= current_time)
			continue;
		entry = build_pinhole_rule_entry(p);
		if (!entry) {
			saved_errno = errno ? errno : ENOMEM;
			syslog(LOG_ERR,
			       "could not build IPv6 pinhole uid=%hu during firewall refresh: %s",
			       p->uid, strerror(saved_errno));
			goto error;
		}
		errno = 0;
		if (!ip6tc_append_entry(miniupnpd_v6_filter_chain, entry, h)) {
			saved_errno = errno ? errno : EIO;
			free(entry);
			syslog(LOG_ERR,
			       "could not stage IPv6 pinhole uid=%hu during firewall refresh: %s",
			       p->uid, strerror(saved_errno));
			goto error;
		}
		free(entry);
	}

	errno = 0;
	if (!ip6tc_commit(h)) {
		saved_errno = errno ? errno : EIO;
		syslog(LOG_ERR, "could not commit IPv6 pinhole firewall refresh: %s",
		       strerror(saved_errno));
		goto error;
	}
	ip6tc_free(h);
	return 0;

error:
	/* Discard the uncommitted table copy; preserve the old kernel rule set. */
	ip6tc_free(h);
	errno = saved_errno;
	return -1;
}


int init_iptpinhole(void)
{
	if (flush_pinhole_chain() != 0)
		return -1;
	LIST_INIT(&pinhole_list);
	next_uid = 1;
	return 0;
}

void shutdown_iptpinhole(void)
{
	struct pinhole_t * p;

	/* Remove ACCEPT rules before discarding the lease/UID registry. */
	(void)flush_pinhole_chain();
	while(pinhole_list.lh_first != NULL) {
		p = pinhole_list.lh_first;
		miniupnpd_pinhole_release_entry(p);
	}
}

static int
pinhole_uid_is_used(unsigned short uid, void *context)
{
	UNUSED(context);
	return get_pinhole(uid) != NULL;
}

/* Allocate registry state before changing the kernel firewall. */
static struct pinhole_t *
prepare_pinhole_list_entry(const struct in6_addr *saddr,
                           unsigned short sport,
                           const struct in6_addr *daddr,
                           unsigned short dport, int proto,
                           const char *ifname, const char *ifname_mask,
                           const char *desc, unsigned int timestamp)
{
	struct pinhole_t *p;
	unsigned short uid;

	if (!saddr || !daddr || !ifname || !ifname_mask || !desc ||
	    miniupnpd_pinhole_find_free_uid(next_uid, pinhole_uid_is_used,
	                                    NULL, &uid) != 0) {
		syslog(LOG_WARNING, "no available pinhole UID or invalid pinhole data");
		return NULL;
	}
	p = calloc(1, sizeof(struct pinhole_t) + strlen(desc) + 1);
	if (!p) {
		syslog(LOG_ERR, "prepare_pinhole_list_entry calloc() error");
		return NULL;
	}
	strcpy(p->desc, desc);
	memcpy(&p->saddr, saddr, sizeof(p->saddr));
	p->sport = sport;
	memcpy(&p->daddr, daddr, sizeof(p->daddr));
	memcpy(p->ifname, ifname, sizeof(p->ifname));
	memcpy(p->ifname_mask, ifname_mask, sizeof(p->ifname_mask));
	p->dport = dport;
	p->timestamp = timestamp;
	p->proto = (unsigned char)proto;
	p->uid = uid;
	return p;
}

/* Publishing a prepared record cannot fail after the firewall commit. */
static int
publish_pinhole_list_entry(struct pinhole_t *p)
{
	if (!p)
		return -1;
	LIST_INSERT_HEAD(&pinhole_list, p, entries);
	next_uid = (unsigned int)p->uid + 1;
	if (next_uid > 65535)
		next_uid = 1;
	return p->uid;
}

static struct pinhole_t *
get_pinhole(unsigned short uid)
{
	struct pinhole_t * p;

	for(p = pinhole_list.lh_first; p != NULL; p = p->entries.le_next) {
		if(p->uid == uid)
			return p;
	}
	return NULL;	/* not found */
}

/* new_match()
 * Allocate and set a new ip6t_entry_match structure
 * The caller must free() it after usage */
static struct ip6t_entry_match *
new_match(int proto, unsigned short sport, unsigned short dport)
{
	struct ip6t_entry_match *match;
	struct ip6t_tcp *tcp_info;
	struct ip6t_udp *udp_info;
	size_t info_size;
	size_t size;
	const char *name;

	if (miniupnpd_pinhole_match_data_size(
		    proto, sizeof(struct ip6t_tcp), sizeof(struct ip6t_udp),
		    &info_size) != 0) {
		syslog(LOG_WARNING, "new_match: unsupported protocol %d", proto);
		return NULL;
	}
	switch (proto) {
	case IPPROTO_TCP:
		name = "tcp";
		break;
	case IPPROTO_UDP:
		name = "udp";
		break;
	case IPPROTO_UDPLITE:
		name = "udplite";
		break;
	default:
		errno = EPROTONOSUPPORT;
		return NULL;
	}

	size = XT_ALIGN(sizeof(struct ip6t_entry_match)) + XT_ALIGN(info_size);
	match = calloc(1, size);
	if (!match) {
		syslog(LOG_ERR, "new_match calloc() error");
		return NULL;
	}
	match->u.user.match_size = size;
	strncpy(match->u.user.name, name, sizeof(match->u.user.name));

	if (proto == IPPROTO_TCP) {
		tcp_info = (struct ip6t_tcp *)match->data;
		if (sport) {
			tcp_info->spts[0] = sport;
			tcp_info->spts[1] = sport;
		} else {
			tcp_info->spts[0] = 0;
			tcp_info->spts[1] = 0xFFFF;
		}
		tcp_info->dpts[0] = dport;
		tcp_info->dpts[1] = dport;
	} else {
		udp_info = (struct ip6t_udp *)match->data;
		if (sport) {
			udp_info->spts[0] = sport;
			udp_info->spts[1] = sport;
		} else {
			udp_info->spts[0] = 0;
			udp_info->spts[1] = 0xFFFF;
		}
		udp_info->dpts[0] = dport;
		udp_info->dpts[1] = dport;
	}
	return match;
}

static struct ip6t_entry_target *
get_accept_target(void)
{
	struct ip6t_entry_target * target = NULL;
	size_t size;
	size =   XT_ALIGN(sizeof(struct ip6t_entry_target))
	       + XT_ALIGN(sizeof(int));
	target = calloc(1, size);
	if (!target) {
		syslog(LOG_ERR, "get_accept_target calloc() error");
		return NULL;
	}
	target->u.user.target_size = size;
	strncpy(target->u.user.name, "ACCEPT", sizeof(target->u.user.name));
	return target;
}

static int
ip6tc_init_verify_append(const char * table,
                         const char * chain,
                         struct ip6t_entry * e)
{
	IP6TC_HANDLE h;

	h = ip6tc_init(table);
	if(!h) {
		syslog(LOG_ERR, "ip6tc_init error : %s", ip6tc_strerror(errno));
		return -1;
	}
	if(!ip6tc_is_chain(chain, h)) {
		syslog(LOG_ERR, "chain %s not found", chain);
		goto error;
	}
	if(!ip6tc_append_entry(chain, e, h)) {
		syslog(LOG_ERR, "ip6tc_append_entry() error : %s", ip6tc_strerror(errno));
		goto error;
	}
	if(!ip6tc_commit(h)) {
		syslog(LOG_ERR, "ip6tc_commit() error : %s", ip6tc_strerror(errno));
		goto error;
	}
	ip6tc_free(h);
	return 0;	/* ok */
error:
	ip6tc_free(h);
	return -1;
}

/*
ip6tables -I %s %d -p %s -i %s -s %s --sport %hu -d %s --dport %hu -j ACCEPT
ip6tables -I %s %d -p %s -i %s --sport %hu -d %s --dport %hu -j ACCEPT

miniupnpd_forward_chain, line_number, proto, ext_if_name, raddr, rport, iaddr, iport

ip6tables -t raw -I PREROUTING %d -p %s -i %s -s %s --sport %hu -d %s --dport %hu -j TRACE
ip6tables -t raw -I PREROUTING %d -p %s -i %s --sport %hu -d %s --dport %hu -j TRACE
*/
static struct ip6t_entry *
build_pinhole_rule_entry(const struct pinhole_t *record)
{
	struct ip6t_entry *e;
	struct ip6t_entry *tmp;
	struct ip6t_entry_match *match = NULL;
	struct ip6t_entry_target *target = NULL;
	int saved_errno;

	if (!record) {
		errno = EINVAL;
		return NULL;
	}
	e = calloc(1, sizeof(*e));
	if (!e)
		return NULL;

	e->ipv6.proto = record->proto;
	if (record->proto)
		e->ipv6.flags |= IP6T_F_PROTO;
	memcpy(e->ipv6.iniface, record->ifname, sizeof(record->ifname));
	memcpy(e->ipv6.iniface_mask, record->ifname_mask,
	       sizeof(record->ifname_mask));
	memcpy(&e->ipv6.src, &record->saddr, sizeof(record->saddr));
	/* :: is reserved for the parsed wildcard source ("*"). */
	if (!IN6_IS_ADDR_UNSPECIFIED(&record->saddr))
		memset(&e->ipv6.smsk, 0xff, sizeof(e->ipv6.smsk));
	memcpy(&e->ipv6.dst, &record->daddr, sizeof(record->daddr));
	memset(&e->ipv6.dmsk, 0xff, sizeof(e->ipv6.dmsk));

	match = new_match(record->proto, record->sport, record->dport);
	if (!match)
		goto failure;
	target = get_accept_target();
	if (!target)
		goto failure;

	tmp = realloc(e, sizeof(struct ip6t_entry)
	               + match->u.match_size
	               + target->u.target_size);
	if (!tmp)
		goto failure;
	e = tmp;
	memcpy(e->elems, match, match->u.match_size);
	memcpy(e->elems + match->u.match_size, target, target->u.target_size);
	e->target_offset = sizeof(struct ip6t_entry) + match->u.match_size;
	e->next_offset = sizeof(struct ip6t_entry)
	                 + match->u.match_size + target->u.target_size;
	free(match);
	free(target);
	return e;

failure:
	saved_errno = errno ? errno : ENOMEM;
	free(e);
	free(match);
	free(target);
	errno = saved_errno;
	return NULL;
}

static int
append_pinhole_rule(const struct pinhole_t *record)
{
	struct ip6t_entry *e;
	int result;
	int saved_errno;

	e = build_pinhole_rule_entry(record);
	if (!e)
		return -1;
	result = ip6tc_init_verify_append("filter", miniupnpd_v6_filter_chain, e);
	saved_errno = errno ? errno : EIO;
	free(e);
	if (result < 0)
		errno = saved_errno;
	return result;
}


int add_pinhole(const char * ifname,
                const char * rem_host, unsigned short rem_port,
                const char * int_client, unsigned short int_port,
                int proto, const char * desc, unsigned int timestamp)
{
	int uid;
	int wildcard_source;
	struct in6_addr source_address, destination_address;
	struct pinhole_t *record;
	char input_interface[IFNAMSIZ];
	char input_interface_mask[IFNAMSIZ];

	if (proto != IPPROTO_TCP && proto != IPPROTO_UDP
#ifdef IPPROTO_UDPLITE
	    && proto != IPPROTO_UDPLITE
#endif
	   ) {
		syslog(LOG_WARNING, "add_pinhole: unsupported protocol %d", proto);
		return -4;
	}
	if (miniupnpd_pinhole_parse_remote_ipv6(rem_host, &source_address,
	                                        &wildcard_source) != 0 ||
	    miniupnpd_pinhole_parse_internal_ipv6(int_client,
	                                          &destination_address) != 0) {
		syslog(LOG_WARNING, "add_pinhole: invalid IPv6 pinhole address");
		return -4;
	}
	/* A missing WAN identity must never become an any-interface ACCEPT rule. */
	if (!ifname || ifname[0] == '\0') {
		errno = EINVAL;
		syslog(LOG_WARNING, "add_pinhole: missing input interface name");
		return -4;
	}
	if (miniupnpd_pinhole_prepare_input_interface(
		    input_interface, sizeof(input_interface),
		    input_interface_mask, sizeof(input_interface_mask),
		    ifname) != 0) {
		syslog(LOG_WARNING, "add_pinhole: invalid input interface name");
		return -4;
	}

	/* The parsed zero source is the only wildcard representation. */
	UNUSED(wildcard_source);
	record = prepare_pinhole_list_entry(&source_address, rem_port,
	                                    &destination_address, int_port,
	                                    proto, input_interface,
	                                    input_interface_mask, desc, timestamp);
	if (!record)
		return -1;
	if (append_pinhole_rule(record) < 0) {
		free(record);
		return -1;
	}
	uid = publish_pinhole_list_entry(record);
	return uid;
}

int
find_pinhole(const char * ifname,
             const char * rem_host, unsigned short rem_port,
             const char * int_client, unsigned short int_port,
             int proto,
             char *desc, int desc_len, unsigned int * timestamp)
{
	struct pinhole_t *p;
	struct in6_addr saddr;
	struct in6_addr daddr;
	char input_interface[IFNAMSIZ];
	char input_interface_mask[IFNAMSIZ];
	int wildcard_source;

	if (miniupnpd_pinhole_prepare_input_interface(
		    input_interface, sizeof(input_interface),
		    input_interface_mask, sizeof(input_interface_mask),
		    ifname) != 0)
		return -1;
	if (miniupnpd_pinhole_parse_remote_ipv6(rem_host, &saddr,
	                                        &wildcard_source) != 0 ||
	    miniupnpd_pinhole_parse_internal_ipv6(int_client, &daddr) != 0)
		return -2;
	UNUSED(wildcard_source);

	for (p = pinhole_list.lh_first; p != NULL; p = p->entries.le_next) {
		if (miniupnpd_pinhole_interface_matches(
			    input_interface, input_interface_mask,
			    p->ifname, p->ifname_mask, sizeof(p->ifname)) &&
		    (proto == p->proto) && (rem_port == p->sport) &&
		    (0 == memcmp(&saddr, &p->saddr, sizeof(saddr))) &&
		    (int_port == p->dport) &&
		    (0 == memcmp(&daddr, &p->daddr, sizeof(daddr)))) {
			if (desc &&
			    miniupnpd_pinhole_copy_description(desc, desc_len,
			                                       p->desc) != 0)
				return -1;
			if (timestamp)
				*timestamp = p->timestamp;
			return (int)p->uid;
		}
	}
	return -2;	/* not found */
}

int
delete_pinhole(unsigned short uid)
{
	struct pinhole_t * p;
	IP6TC_HANDLE h;
	const struct ip6t_entry * e;
	const struct ip6t_entry_match *match = NULL;
	/*const struct ip6t_entry_target *target = NULL;*/
	unsigned int index;

	p = get_pinhole(uid);
	if(!p)
		return -2;	/* not found */

	h = ip6tc_init("filter");
	if(!h) {
		syslog(LOG_ERR, "ip6tc_init error : %s", ip6tc_strerror(errno));
		return -1;
	}
	if(!ip6tc_is_chain(miniupnpd_v6_filter_chain, h)) {
		syslog(LOG_ERR, "chain %s not found", miniupnpd_v6_filter_chain);
		goto error;
	}
	index = 0;
	for(e = ip6tc_first_rule(miniupnpd_v6_filter_chain, h);
	    e;
	    e = ip6tc_next_rule(e, h)) {
		if (miniupnpd_pinhole_interface_matches(
			    e->ipv6.iniface, e->ipv6.iniface_mask,
			    p->ifname, p->ifname_mask, sizeof(p->ifname)) &&
		    (e->ipv6.proto == p->proto) &&
		    (0 == memcmp(&e->ipv6.src, &p->saddr, sizeof(e->ipv6.src))) &&
		   (0 == memcmp(&e->ipv6.dst, &p->daddr, sizeof(e->ipv6.dst)))) {
			const struct ip6t_tcp * info;
			match = (const struct ip6t_entry_match *)&e->elems;
			info = (const struct ip6t_tcp *)&match->data;
			if((info->spts[0] == p->sport) && (info->dpts[0] == p->dport)) {
				if(!ip6tc_delete_num_entry(miniupnpd_v6_filter_chain, index, h)) {
					syslog(LOG_ERR, "ip6tc_delete_num_entry(%s,%u,...): %s",
					       miniupnpd_v6_filter_chain, index, ip6tc_strerror(errno));
					goto error;
				}
				if(!ip6tc_commit(h)) {
					syslog(LOG_ERR, "ip6tc_commit(): %s",
					       ip6tc_strerror(errno));
					goto error;
				}
				ip6tc_free(h);
				miniupnpd_pinhole_release_entry(p);
				return 0;	/* ok */
			}
		}
		index++;
	}
	ip6tc_free(h);
	syslog(LOG_WARNING, "delete_pinhole() rule with PID=%hu not found", uid);
	miniupnpd_pinhole_release_entry(p);
	return -2;	/* not found */
error:
	ip6tc_free(h);
	return -1;
}

int
update_pinhole(unsigned short uid, unsigned int timestamp)
{
	struct pinhole_t * p;

	p = get_pinhole(uid);
	if(p) {
		p->timestamp = timestamp;
		return 0;
	} else {
		return -2;	/* Not found */
	}
}

int
get_pinhole_info(unsigned short uid,
                 char * rem_host, int rem_hostlen,
                 unsigned short * rem_port,
                 char * int_client, int int_clientlen,
                 unsigned short * int_port,
                 int * proto, char * desc, int desclen,
                 unsigned int * timestamp,
                 u_int64_t * packets, u_int64_t * bytes)
{
	struct pinhole_t * p;

	p = get_pinhole(uid);
	if(!p)
		return -2;	/* Not found */
	if (desc &&
	    miniupnpd_pinhole_copy_description(desc, desclen, p->desc) != 0)
		return -1;
	if (rem_host && rem_hostlen <= 0) {
		errno = EINVAL;
		return -1;
	}
	if (rem_host && rem_host[0] != '\0' &&
	    miniupnpd_pinhole_format_ipv6(rem_host, rem_hostlen,
	                                  &p->saddr) != 0)
		return -1;
	if(rem_port)
		*rem_port = p->sport;
	if (int_client &&
	    miniupnpd_pinhole_format_ipv6(int_client, int_clientlen,
	                                  &p->daddr) != 0)
		return -1;
	if(int_port)
		*int_port = p->dport;
	if(proto)
		*proto = p->proto;
	if(timestamp)
		*timestamp = p->timestamp;
	if(packets || bytes) {
		/* A registry entry can outlive its firewall rule. */
		miniupnpd_pinhole_reset_counters(packets, bytes);
		/* theses informations need to be read from netfilter */
		IP6TC_HANDLE h;
		const struct ip6t_entry * e;
		const struct ip6t_entry_match * match;
		h = ip6tc_init("filter");
		if(!h) {
			syslog(LOG_ERR, "ip6tc_init error : %s", ip6tc_strerror(errno));
			return -1;
		}
		for(e = ip6tc_first_rule(miniupnpd_v6_filter_chain, h);
		    e;
		    e = ip6tc_next_rule(e, h)) {
			if (miniupnpd_pinhole_interface_matches(
				    e->ipv6.iniface, e->ipv6.iniface_mask,
				    p->ifname, p->ifname_mask, sizeof(p->ifname)) &&
			    (e->ipv6.proto == p->proto) &&
			    (0 == memcmp(&e->ipv6.src, &p->saddr, sizeof(e->ipv6.src))) &&
			   (0 == memcmp(&e->ipv6.dst, &p->daddr, sizeof(e->ipv6.dst)))) {
				const struct ip6t_tcp * info;
				match = (const struct ip6t_entry_match *)&e->elems;
				info = (const struct ip6t_tcp *)&match->data;
				if((info->spts[0] == p->sport) && (info->dpts[0] == p->dport)) {
					if(packets)
						*packets = e->counters.pcnt;
					if(bytes)
						*bytes = e->counters.bcnt;
					break;
				}
			}
		}
		ip6tc_free(h);
	}
	return 0;
}

int get_pinhole_uid_by_index(int index)
{
	struct pinhole_t * p;

	for(p = pinhole_list.lh_first; p != NULL; p = p->entries.le_next)
		if (!index--)
			return p->uid;
	return -1;
}

int
clean_pinhole_list(unsigned int * next_timestamp)
{
	unsigned int min_ts = UINT_MAX;
	struct pinhole_t * p;
	unsigned int current_time;
	int cleanup_failed = 0;
	int cleanup_errno = 0;
	int n = 0;

	if (next_timestamp)
		*next_timestamp = 0;
	errno = 0;
	if (miniupnpd_lease_time_to_uint(time(NULL), &current_time) != 0) {
		cleanup_errno = errno ? errno : EIO;
		syslog(LOG_ERR,
		       "could not read a valid system time; skipping IPv6 pinhole cleanup: %s",
		       strerror(cleanup_errno));
		errno = cleanup_errno;
		return -1;
	}
	p = pinhole_list.lh_first;
	while(p != NULL) {
		if(p->timestamp > 0 && p->timestamp <= current_time) {
			unsigned short uid = p->uid;
			int delete_result;
			int delete_errno;

			syslog(LOG_INFO, "removing expired pinhole with uid=%hu", uid);
			p = p->entries.le_next;
			errno = 0;
			delete_result = delete_pinhole(uid);
			/* A missing rule is already closed; its stale record was released. */
			if (delete_result == 0 || delete_result == -2) {
				n++;
			} else {
				delete_errno = errno ? errno : EIO;
				if (!cleanup_failed)
					cleanup_errno = delete_errno;
				cleanup_failed = 1;
				syslog(LOG_ERR,
				       "failed to remove expired pinhole uid=%hu; retry scheduled: %s",
				       uid, strerror(delete_errno));
			}
		} else {
			if(p->timestamp > 0 && p->timestamp < min_ts)
				min_ts = p->timestamp;
			p = p->entries.le_next;
		}
	}
	if (cleanup_failed)
		min_ts = miniupnpd_redirect_cleanup_retry_timestamp(
			current_time, min_ts == UINT_MAX ? 0 : min_ts);
	if(next_timestamp && (min_ts != UINT_MAX))
		*next_timestamp = min_ts;
	if (cleanup_failed)
		errno = cleanup_errno;
	return n;
}

#endif /* ENABLE_UPNPPINHOLE */
