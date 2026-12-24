/*
 * MiniUPnP project
 * http://miniupnp.free.fr/ or http://miniupnp.tuxfamily.org/
 * (c) 2015 Tomofumi Hayashi
 * 
 * This software is subject to the conditions detailed
 * in the LICENCE file provided within the distribution.
 */
#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>
#include <time.h>
#include <string.h>
#include <stddef.h>
#include <syslog.h>
#include <net/if.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <netinet/udp.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/queue.h>
#include <errno.h>

#include <linux/netfilter.h>
#include <linux/netfilter/nfnetlink.h>
#include <linux/netfilter/nf_tables.h>

#include <libmnl/libmnl.h>
#include <libnftnl/rule.h>
#include <libnftnl/expr.h>

#include "nftnlrdr_misc.h"
#include "nftnlrdr_cache_policy.h"
#include "nftnlrdr_rule_policy.h"
#include "nftnlrdr_expr_policy.h"
#include "nftnlrdr_builder_policy.h"
#include "nftnlrdr_lookup_policy.h"
#include "../macros.h"
#include "../upnpglobalvars.h"

#ifdef DEBUG
#define d_printf(x) do { printf x; } while (0)
#else
#define d_printf(x)
#endif

#define RULE_CACHE_INVALID  0
#define RULE_CACHE_VALID    1
#define NFT_RULE_DUMP_MAX_RETRIES 3

const char * miniupnpd_nft_nat_chain = "miniupnpd";
const char * miniupnpd_nft_peer_chain = "miniupnpd-pcp-peer";
const char * miniupnpd_nft_forward_chain = "miniupnpd";

static struct mnl_socket *nl = NULL;
struct rule_list head = LIST_HEAD_INITIALIZER(head);
static uint32_t rule_list_validate = RULE_CACHE_INVALID;

int
nft_cache_is_valid(void)
{
	return rule_list_validate == RULE_CACHE_VALID;
}

uint32_t rule_list_length = 0;
uint32_t rule_list_peer_length = 0;

rule_t **redirect_cache;
rule_t **peer_cache;


static const char *
get_family_string(uint32_t family)
{
	switch (family) {
	case NFPROTO_IPV4:
		return "ipv4";
	}
	return "unknown family";
}

static const char *
get_proto_string(uint32_t proto)
{
	switch (proto) {
	case IPPROTO_TCP:
		return "tcp";
	case IPPROTO_UDP:
		return "udp";
	}
	return "unknown proto";
}

static const char *
get_verdict_string(uint32_t val)
{
	switch (val) {
	case NF_ACCEPT:
		return "accept";
	case NF_DROP:
		return "drop";
	default:
		return "unknown verdict";
	}
}

void 
print_rule(rule_t *r) 
{
	struct in_addr addr;
	char *iaddr_str = NULL, *rhost_str = NULL, *eaddr_str = NULL;
	char ifname_buf[IF_NAMESIZE];

	switch (r->type) {
	case RULE_NAT:
		if (r->iaddr != 0) {
			addr.s_addr = r->iaddr;
			iaddr_str = strdupa(inet_ntoa(addr));
		}
		if (r->rhost != 0) {
			addr.s_addr = r->rhost;
			rhost_str = strdupa(inet_ntoa(addr));
		}
		if (r->eaddr != 0) {
			addr.s_addr = r->eaddr;
			eaddr_str = strdupa(inet_ntoa(addr));
		}
		if (r->nat_type == NFT_NAT_DNAT) {
			printf("%"PRIu64":[%s/%s] iif %s, %s/%s, %d -> "
			       "%s:%d (%s)\n",
			       r->handle,
			       r->table, r->chain, 
			       if_indextoname(r->ingress_ifidx, ifname_buf),
			       get_family_string(r->family),
			       get_proto_string(r->proto), r->eport, 
			       iaddr_str, r->iport,
			       r->desc);
		} else if (r->nat_type == NFT_NAT_SNAT) {
			printf("%"PRIu64":[%s/%s] "
			       "nat type:%d, family:%d, ifidx: %d, "
			       "eaddr: %s, eport:%d, "
			       "proto:%d, iaddr: %s, "
			       "iport:%d, rhost:%s rport:%d (%s)\n",
			       r->handle, r->table, r->chain,
			       r->nat_type, r->family, r->ingress_ifidx,
			       eaddr_str, r->eport,
			       r->proto, iaddr_str, r->iport, 
			       rhost_str, r->rport,
			       r->desc);
		} else {
			printf("%"PRIu64":[%s/%s] "
			       "nat type:%d, family:%d, ifidx: %d, "
			       "eaddr: %s, eport:%d, "
			       "proto:%d, iaddr: %s, iport:%d, rhost:%s (%s)\n",
			       r->handle, r->table, r->chain,
			       r->nat_type, r->family, r->ingress_ifidx,
			       eaddr_str, r->eport,
			       r->proto, iaddr_str, r->iport, rhost_str,
			       r->desc);
		}
		break;
	case RULE_FILTER:
		if (r->iaddr != 0) {
			addr.s_addr = r->iaddr;
			iaddr_str = strdupa(inet_ntoa(addr));
		}
		if (r->rhost != 0) {
			addr.s_addr = r->rhost;
			rhost_str = strdupa(inet_ntoa(addr));
		}
		printf("%"PRIu64":[%s/%s] %s/%s, %s %s:%d: %s (%s)\n",
		       r->handle, r->table, r->chain, 
		       get_family_string(r->family), get_proto_string(r->proto),
                       rhost_str, 
		       iaddr_str, r->eport, 
		       get_verdict_string(r->filter_action),
		       r->desc);
		break;
	case RULE_COUNTER:
		if (r->iaddr != 0) {
			addr.s_addr = r->iaddr;
			iaddr_str = strdupa(inet_ntoa(addr));
		}
		if (r->rhost != 0) {
			addr.s_addr = r->iaddr;
			rhost_str = strdupa(inet_ntoa(addr));
		}
		printf("%"PRIu64":[%s/%s] %s/%s, %s:%d: "
		       "packets:%"PRIu64", bytes:%"PRIu64"\n",
		       r->handle, r->table, r->chain, 
		       get_family_string(r->family), get_proto_string(r->proto),
		       iaddr_str, r->eport, r->packets, r->bytes);
		break;
	default:
		printf("nftables: unknown type: %d\n", r->type);
	}
}

static enum rule_reg_type *
get_reg_type_ptr(rule_t *r, uint32_t dreg) 
{
	switch (dreg) {
	case NFT_REG_1:
		return &r->reg1_type;
	case NFT_REG_2:
		return &r->reg2_type;
	default:
		return NULL;
	}
}

static uint32_t *
get_reg_val_ptr(rule_t *r, uint32_t dreg) 
{
	switch (dreg) {
	case NFT_REG_1:
		return &r->reg1_val;
	case NFT_REG_2:
		return &r->reg2_val;
	default:
		return NULL;
	}
}

static int
resolve_nft_ifindex(const char *ifname, uint32_t *if_idx)
{
	if (if_idx == NULL) {
		errno = EINVAL;
		return -1;
	}
	*if_idx = 0;
	if (ifname == NULL)
		return 0;

	errno = 0;
	*if_idx = (uint32_t)if_nametoindex(ifname);
	if (!miniupnpd_nft_ifindex_is_valid(*if_idx)) {
		if (errno == 0)
			errno = ENODEV;
		return -1;
	}
	return 0;
}

static int
get_expr_u32_attr(struct nft_rule_expr *e, uint16_t attr, uint32_t *value)
{
	uint32_t data_len = 0;
	const void *data;

	if (value == NULL) {
		errno = EINVAL;
		return -1;
	}
	data = nft_rule_expr_get(e, attr, &data_len);
	if (data == NULL || data_len != sizeof(*value)) {
		errno = EINVAL;
		return -1;
	}
	memcpy(value, data, sizeof(*value));
	return 0;
}

static int
get_expr_u64_attr(struct nft_rule_expr *e, uint16_t attr, uint64_t *value)
{
	uint32_t data_len = 0;
	const void *data;

	if (value == NULL) {
		errno = EINVAL;
		return -1;
	}
	data = nft_rule_expr_get(e, attr, &data_len);
	if (data == NULL || data_len != sizeof(*value)) {
		errno = EINVAL;
		return -1;
	}
	memcpy(value, data, sizeof(*value));
	return 0;
}



static int
set_reg(rule_t *r, uint32_t dreg, enum rule_reg_type type, uint32_t val)
{
	enum rule_reg_type *type_ptr;
	uint32_t *value_ptr;

	if (dreg == NFT_REG_VERDICT) {
		if (r->type != RULE_FILTER || type != RULE_REG_IMM_VAL) {
			errno = EINVAL;
			return -1;
		}
		r->filter_action = val;
		return 0;
	}

	type_ptr = get_reg_type_ptr(r, dreg);
	value_ptr = get_reg_val_ptr(r, dreg);
	if (type_ptr == NULL || value_ptr == NULL) {
		errno = EINVAL;
		return -1;
	}

	*type_ptr = type;
	if (type == RULE_REG_IMM_VAL)
		*value_ptr = val;
	else
		*value_ptr = 0;
	return 0;
}

static int
parse_rule_immediate(struct nft_rule_expr *e, rule_t *r)
{
	uint32_t dreg, reg_val, reg_len = 0;
	uint16_t reg_val16;
	const void *data;

	if (get_expr_u32_attr(e, NFT_EXPR_IMM_DREG, &dreg) != 0)
		return -1;

	if (dreg == NFT_REG_VERDICT) {
		if (get_expr_u32_attr(e, NFT_EXPR_IMM_VERDICT, &reg_val) != 0)
			return -1;
		return set_reg(r, dreg, RULE_REG_IMM_VAL, reg_val);
	}

	if (dreg == NFT_REG_1) {
		data = nft_rule_expr_get(e, NFT_EXPR_IMM_DATA, &reg_len);
		if (data == NULL || reg_len != sizeof(reg_val)) {
			errno = EINVAL;
			return -1;
		}
		memcpy(&reg_val, data, sizeof(reg_val));
		return set_reg(r, dreg, RULE_REG_IMM_VAL, reg_val);
	}

	/* The backend writes port values to NFT_REG_2 as 16-bit immediates. */
	if (dreg == NFT_REG_2) {
		data = nft_rule_expr_get(e, NFT_EXPR_IMM_DATA, &reg_len);
		if (data == NULL || reg_len != sizeof(reg_val16)) {
			errno = EINVAL;
			return -1;
		}
		memcpy(&reg_val16, data, sizeof(reg_val16));
		return set_reg(r, dreg, RULE_REG_IMM_VAL, (uint32_t)reg_val16);
	}

	errno = EINVAL;
	return -1;
}

static int
parse_rule_counter(struct nft_rule_expr *e, rule_t *r)
{
	if (get_expr_u64_attr(e, NFT_EXPR_CTR_BYTES, &r->bytes) != 0 ||
	    get_expr_u64_attr(e, NFT_EXPR_CTR_PACKETS, &r->packets) != 0)
		return -1;
	return 0;
}

static int
parse_rule_meta(struct nft_rule_expr *e, rule_t *r)
{
	uint32_t key, dreg;
	enum rule_reg_type reg_type;

	if (get_expr_u32_attr(e, NFT_EXPR_META_KEY, &key) != 0 ||
	    get_expr_u32_attr(e, NFT_EXPR_META_DREG, &dreg) != 0)
		return -1;

	switch (key) {
	case NFT_META_IIF:
		reg_type = RULE_REG_IIF;
		break;
	case NFT_META_OIF:
		reg_type = RULE_REG_OIF;
		break;
	default:
		errno = EOPNOTSUPP;
		return -1;
	}

	return set_reg(r, dreg, reg_type, 0);
}

static int
parse_rule_nat(struct nft_rule_expr *e, rule_t *r)
{
	uint32_t addr_min_reg, addr_max_reg, proto_min_reg, proto_max_reg;
	uint32_t nat_type, family;
	uint32_t *addr_value, *proto_value;
	enum rule_reg_type *addr_type, *proto_type;
	uint16_t proto_min_val;

	if (get_expr_u32_attr(e, NFT_EXPR_NAT_TYPE, &nat_type) != 0 ||
	    get_expr_u32_attr(e, NFT_EXPR_NAT_FAMILY, &family) != 0 ||
	    get_expr_u32_attr(e, NFT_EXPR_NAT_REG_ADDR_MIN, &addr_min_reg) != 0 ||
	    get_expr_u32_attr(e, NFT_EXPR_NAT_REG_ADDR_MAX, &addr_max_reg) != 0 ||
	    get_expr_u32_attr(e, NFT_EXPR_NAT_REG_PROTO_MIN, &proto_min_reg) != 0 ||
	    get_expr_u32_attr(e, NFT_EXPR_NAT_REG_PROTO_MAX, &proto_max_reg) != 0)
		return -1;

	if ((nat_type != NFT_NAT_DNAT && nat_type != NFT_NAT_SNAT) ||
	    addr_min_reg != addr_max_reg || proto_min_reg != proto_max_reg) {
		errno = EOPNOTSUPP;
		return -1;
	}

	addr_type = get_reg_type_ptr(r, addr_min_reg);
	proto_type = get_reg_type_ptr(r, proto_min_reg);
	addr_value = get_reg_val_ptr(r, addr_min_reg);
	proto_value = get_reg_val_ptr(r, proto_min_reg);
	if (addr_type == NULL || proto_type == NULL ||
	    addr_value == NULL || proto_value == NULL ||
	    *addr_type != RULE_REG_IMM_VAL ||
	    *proto_type != RULE_REG_IMM_VAL) {
		errno = EINVAL;
		return -1;
	}

	r->type = RULE_NAT;
	r->nat_type = nat_type;
	r->family = family;
	proto_min_val = htons((uint16_t)*proto_value);
	if (r->nat_type == NFT_NAT_DNAT) {
		r->iaddr = (in_addr_t)*addr_value;
		r->iport = proto_min_val;
	} else {
		r->eaddr = (in_addr_t)*addr_value;
		r->eport = proto_min_val;
	}

	if (set_reg(r, NFT_REG_1, RULE_REG_NONE, 0) != 0 ||
	    set_reg(r, NFT_REG_2, RULE_REG_NONE, 0) != 0)
		return -1;
	return 0;
}

static int
parse_rule_payload(struct nft_rule_expr *e, rule_t *r)
{
	uint32_t base, dreg, offset, len;
	enum rule_reg_type *regptr;

	if (get_expr_u32_attr(e, NFT_EXPR_PAYLOAD_DREG, &dreg) != 0 ||
	    get_expr_u32_attr(e, NFT_EXPR_PAYLOAD_BASE, &base) != 0 ||
	    get_expr_u32_attr(e, NFT_EXPR_PAYLOAD_OFFSET, &offset) != 0 ||
	    get_expr_u32_attr(e, NFT_EXPR_PAYLOAD_LEN, &len) != 0)
		return -1;

	regptr = get_reg_type_ptr(r, dreg);
	if (regptr == NULL) {
		errno = EINVAL;
		return -1;
	}

	switch (base) {
	case NFT_PAYLOAD_NETWORK_HEADER:
		if (offset == offsetof(struct iphdr, daddr) &&
		    len == sizeof(in_addr_t)) {
			*regptr = RULE_REG_IP_DEST_ADDR;
			return 0;
		}
		if (offset == offsetof(struct iphdr, saddr) &&
		    len == sizeof(in_addr_t)) {
			*regptr = RULE_REG_IP_SRC_ADDR;
			return 0;
		}
		if (offset == offsetof(struct iphdr, saddr) &&
		    len == sizeof(in_addr_t) * 2) {
			*regptr = RULE_REG_IP_SD_ADDR;
			return 0;
		}
		if (offset == offsetof(struct iphdr, protocol) &&
		    len == sizeof(uint8_t)) {
			*regptr = RULE_REG_IP_PROTO;
			return 0;
		}
		break;
	case NFT_PAYLOAD_TRANSPORT_HEADER:
		if (offset == offsetof(struct tcphdr, dest) &&
		    len == sizeof(uint16_t)) {
			*regptr = RULE_REG_TCP_DPORT;
			return 0;
		}
		if (offset == offsetof(struct tcphdr, source) &&
		    len == sizeof(uint16_t) * 2) {
			*regptr = RULE_REG_TCP_SD_PORT;
			return 0;
		}
		break;
	default:
		break;
	}

	errno = EOPNOTSUPP;
	return -1;
}

/*
 *
 * Note: Currently support only NFT_REG_1
 */
static int
parse_rule_cmp(struct nft_rule_expr *e, rule_t *r)
{
	uint32_t data_len = 0;
	const void *data_val;
	uint32_t op, sreg;
	uint16_t ports[2];
	uint32_t ifindex;
	in_addr_t address_pair[2];

	data_val = nft_rule_expr_get(e, NFT_EXPR_CMP_DATA, &data_len);
	if (data_val == NULL ||
	    get_expr_u32_attr(e, NFT_EXPR_CMP_SREG, &sreg) != 0 ||
	    get_expr_u32_attr(e, NFT_EXPR_CMP_OP, &op) != 0) {
		errno = EINVAL;
		return -1;
	}

	if (sreg != NFT_REG_1 || op != NFT_CMP_EQ) {
		errno = EOPNOTSUPP;
		return -1;
	}

	switch (r->reg1_type) {
	case RULE_REG_IIF:
		if (data_len != sizeof(ifindex))
			break;
		memcpy(&ifindex, data_val, sizeof(ifindex));
		r->ingress_ifidx = ifindex;
		r->reg1_type = RULE_REG_NONE;
		return 0;
	case RULE_REG_OIF:
		if (data_len != sizeof(ifindex))
			break;
		memcpy(&ifindex, data_val, sizeof(ifindex));
		r->egress_ifidx = ifindex;
		r->reg1_type = RULE_REG_NONE;
		return 0;
	case RULE_REG_IP_SRC_ADDR:
		if (data_len != sizeof(in_addr_t))
			break;
		memcpy(&r->rhost, data_val, sizeof(r->rhost));
		r->reg1_type = RULE_REG_NONE;
		return 0;
	case RULE_REG_IP_DEST_ADDR:
		if (data_len != sizeof(in_addr_t))
			break;
		if (r->type == RULE_FILTER)
			memcpy(&r->iaddr, data_val, sizeof(r->iaddr));
		else
			memcpy(&r->rhost, data_val, sizeof(r->rhost));
		r->reg1_type = RULE_REG_NONE;
		return 0;
	case RULE_REG_IP_SD_ADDR:
		if (data_len != sizeof(address_pair))
			break;
		memcpy(address_pair, data_val, sizeof(address_pair));
		r->iaddr = address_pair[0];
		r->rhost = address_pair[1];
		r->reg1_type = RULE_REG_NONE;
		return 0;
	case RULE_REG_IP_PROTO:
		if (data_len != sizeof(r->proto))
			break;
		memcpy(&r->proto, data_val, sizeof(r->proto));
		r->reg1_type = RULE_REG_NONE;
		return 0;
	case RULE_REG_TCP_DPORT:
		if (data_len != sizeof(ports[0]))
			break;
		memcpy(&ports[0], data_val, sizeof(ports[0]));
		r->eport = ntohs(ports[0]);
		r->reg1_type = RULE_REG_NONE;
		return 0;
	case RULE_REG_TCP_SD_PORT:
		if (data_len != sizeof(ports))
			break;
		memcpy(ports, data_val, sizeof(ports));
		r->iport = ntohs(ports[0]);
		r->rport = ntohs(ports[1]);
		r->reg1_type = RULE_REG_NONE;
		return 0;
	default:
		break;
	}

	errno = EOPNOTSUPP;
	return -1;
}

static int
rule_expr_cb(struct nft_rule_expr *e, void *data)
{
	rule_t *r = data;
	const char *attr_name = nft_rule_expr_get_str(
		e, NFT_RULE_EXPR_ATTR_NAME);
	int result = -1;

	if (!miniupnpd_nft_expr_name_is_valid(attr_name)) {
		syslog(LOG_ERR, "nft rule callback: expression name is missing or unsupported");
		errno = EOPNOTSUPP;
		return MNL_CB_ERROR;
	}

	if (strcmp("cmp", attr_name) == 0) {
		result = parse_rule_cmp(e, r);
	} else if (strcmp("nat", attr_name) == 0) {
		result = parse_rule_nat(e, r);
	} else if (strcmp("meta", attr_name) == 0) {
		result = parse_rule_meta(e, r);
	} else if (strcmp("counter", attr_name) == 0) {
		result = parse_rule_counter(e, r);
	} else if (strcmp("payload", attr_name) == 0) {
		result = parse_rule_payload(e, r);
	} else if (strcmp("immediate", attr_name) == 0) {
		result = parse_rule_immediate(e, r);
	}

	if (result != 0) {
		syslog(LOG_ERR, "nft rule callback: invalid or unsupported %s expression",
		       attr_name);
		if (errno == 0)
			errno = EINVAL;
		return MNL_CB_ERROR;
	}
	return MNL_CB_OK;
}


static int
table_cb(const struct nlmsghdr *nlh, void *data)
{
	struct nft_rule *t = NULL;
	uint32_t len;
	struct nft_rule_expr *expr;
	struct nft_rule_expr_iter *itr = NULL;
	rule_t *r = NULL;
	const char *chain;
	const char *table;
	const void *attr_data;
	int callback_status = MNL_CB_OK;
	int callback_errno = 0;
	UNUSED(data);

	errno = 0;
	r = calloc(1, sizeof(*r));
	if (r == NULL) {
		callback_errno = miniupnpd_nft_refresh_error_code(errno, ENOMEM);
		syslog(LOG_ERR, "nft rule callback: rule allocation failed");
		errno = callback_errno;
		return MNL_CB_ERROR;
	}

	errno = 0;
	t = nft_rule_alloc();
	if (t == NULL) {
		callback_errno = miniupnpd_nft_refresh_error_code(errno, ENOMEM);
		syslog(LOG_ERR, "nft rule callback: nft_rule_alloc failed");
		callback_status = MNL_CB_ERROR;
		goto cleanup;
	}

	errno = 0;
	if (nft_rule_nlmsg_parse(nlh, t) < 0) {
		callback_errno = miniupnpd_nft_refresh_error_code(errno, EINVAL);
		syslog(LOG_ERR, "nft rule callback: nft_rule_nlmsg_parse failed");
		callback_status = MNL_CB_ERROR;
		goto cleanup;
	}

	len = 0;
	chain = (const char *)nft_rule_attr_get_data(t, NFT_RULE_ATTR_CHAIN, &len);
	if (chain == NULL) {
		callback_errno = EINVAL;
		syslog(LOG_ERR, "nft rule callback: missing chain attribute");
		callback_status = MNL_CB_ERROR;
		goto cleanup;
	}
	if (strcmp(chain, miniupnpd_nft_nat_chain) != 0 &&
	    strcmp(chain, miniupnpd_nft_peer_chain) != 0 &&
	    strcmp(chain, miniupnpd_nft_forward_chain) != 0) {
		goto cleanup;
	}

	len = 0;
	table = (const char *)nft_rule_attr_get_data(t, NFT_RULE_ATTR_TABLE, &len);
	if (table == NULL) {
		callback_errno = EINVAL;
		syslog(LOG_ERR, "nft rule callback: missing table attribute");
		callback_status = MNL_CB_ERROR;
		goto cleanup;
	}
	errno = 0;
	r->table = strdup(table);
	r->chain = strdup(chain);
	if (r->table == NULL || r->chain == NULL) {
		callback_errno = miniupnpd_nft_refresh_error_code(errno, ENOMEM);
		syslog(LOG_ERR, "nft rule callback: table/chain allocation failed");
		callback_status = MNL_CB_ERROR;
		goto cleanup;
	}

	len = 0;
	attr_data = nft_rule_attr_get_data(t, NFT_RULE_ATTR_FAMILY, &len);
	if (attr_data == NULL || len < sizeof(r->family)) {
		callback_errno = EINVAL;
		syslog(LOG_ERR, "nft rule callback: invalid family attribute");
		callback_status = MNL_CB_ERROR;
		goto cleanup;
	}
	memcpy(&r->family, attr_data, sizeof(r->family));

	len = 0;
	attr_data = nft_rule_attr_get_data(t, NFT_RULE_ATTR_USERDATA, &len);
	errno = 0;
	if (attr_data != NULL &&
	    miniupnpd_nft_userdata_dup(attr_data, (size_t)len, &r->desc) != 0) {
		callback_errno = miniupnpd_nft_refresh_error_code(errno, ENOMEM);
		syslog(LOG_ERR, "nft rule callback: userdata allocation failed");
		callback_status = MNL_CB_ERROR;
		goto cleanup;
	}

	len = 0;
	attr_data = nft_rule_attr_get_data(t, NFT_RULE_ATTR_HANDLE, &len);
	if (attr_data == NULL || len < sizeof(r->handle)) {
		callback_errno = EINVAL;
		syslog(LOG_ERR, "nft rule callback: invalid handle attribute");
		callback_status = MNL_CB_ERROR;
		goto cleanup;
	}
	memcpy(&r->handle, attr_data, sizeof(r->handle));

	if (strcmp(r->table, NFT_TABLE_NAT) == 0) {
		r->type = RULE_NAT;
	} else if (strcmp(r->table, NFT_TABLE_FILTER) == 0) {
		r->type = RULE_FILTER;
	}

	errno = 0;
	itr = nft_rule_expr_iter_create(t);
	if (itr == NULL) {
		callback_errno = miniupnpd_nft_refresh_error_code(errno, ENOMEM);
		syslog(LOG_ERR, "nft rule callback: expression iterator allocation failed");
		callback_status = MNL_CB_ERROR;
		goto cleanup;
	}
	while ((expr = nft_rule_expr_iter_next(itr)) != NULL) {
		errno = 0;
		if (rule_expr_cb(expr, r) != MNL_CB_OK) {
			callback_errno = miniupnpd_nft_refresh_error_code(errno, EINVAL);
			callback_status = MNL_CB_ERROR;
			goto cleanup;
		}
	}
	nft_rule_expr_iter_destroy(itr);
	itr = NULL;

	if (r->type == RULE_NONE)
		goto cleanup;

	/* Do not publish a rule whose register pipeline was only partly decoded. */
	if (r->reg1_type != RULE_REG_NONE ||
	    r->reg2_type != RULE_REG_NONE) {
		callback_errno = EINVAL;
		errno = callback_errno;
		syslog(LOG_ERR, "nft rule callback: rule has unresolved register state");
		callback_status = MNL_CB_ERROR;
		goto cleanup;
	}

	if (rule_list_length == UINT32_MAX ||
	    (strcmp(r->chain, miniupnpd_nft_peer_chain) == 0 &&
	     rule_list_peer_length == UINT32_MAX)) {
		callback_errno = EOVERFLOW;
		errno = callback_errno;
		syslog(LOG_ERR, "nft rule callback: rule counter overflow");
		callback_status = MNL_CB_ERROR;
		goto cleanup;
	}
	if (strcmp(r->chain, miniupnpd_nft_peer_chain) == 0)
		rule_list_peer_length++;
	LIST_INSERT_HEAD(&head, r, entry);
	rule_list_length++;
	r = NULL;

cleanup:
	if (itr != NULL)
		nft_rule_expr_iter_destroy(itr);
	if (r != NULL) {
		free(r->desc);
		free(r->table);
		free(r->chain);
		free(r);
	}
	if (t != NULL)
		nft_rule_free(t);
	if (callback_status == MNL_CB_ERROR)
		errno = miniupnpd_nft_refresh_error_code(callback_errno, EIO);
	return callback_status;
}

static int
reflesh_nft_redirect_cache(void)
{
	rule_t *p;
	size_t i;
	size_t slots;
	uint32_t len;
	int saved_errno;

	if (redirect_cache != NULL) {
		free(redirect_cache);
		redirect_cache = NULL;
	}
	if (rule_list_peer_length > rule_list_length) {
		saved_errno = EINVAL;
		syslog(LOG_ERR, "nft redirect cache: peer count exceeds total rule count");
		errno = saved_errno;
		return -1;
	}
	len = rule_list_length - rule_list_peer_length;
	if (len == 0)
		return 0;
	if (miniupnpd_nft_cache_slots((size_t)len,
	                              sizeof(*redirect_cache), &slots) != 0) {
		saved_errno = errno ? errno : EOVERFLOW;
		syslog(LOG_ERR, "nft redirect cache: slot count overflow");
		errno = saved_errno;
		return -1;
	}

	redirect_cache = calloc(slots, sizeof(*redirect_cache));
	if (redirect_cache == NULL) {
		saved_errno = errno ? errno : ENOMEM;
		syslog(LOG_ERR, "nft redirect cache: allocation failed");
		errno = saved_errno;
		return -1;
	}

	i = 0;
	LIST_FOREACH(p, &head, entry) {
		if (miniupnpd_nft_is_redirect_dnat(
				p->table, NFT_TABLE_NAT,
				p->chain, miniupnpd_nft_nat_chain,
				p->type, RULE_NAT,
				p->nat_type, NFT_NAT_DNAT)) {
			if (i >= (size_t)len) {
				saved_errno = EOVERFLOW;
				syslog(LOG_ERR, "nft redirect cache: rule count changed during refresh");
				free(redirect_cache);
				redirect_cache = NULL;
				errno = saved_errno;
				return -1;
			}
			redirect_cache[i++] = p;
		}
	}
	/* calloc() keeps redirect_cache[i] as the required NULL terminator. */	return 0;
}


static int
reflesh_nft_peer_cache(void)
{
	rule_t *p;
	size_t i;
	size_t slots;
	int saved_errno;

	if (peer_cache != NULL) {
		free(peer_cache);
		peer_cache = NULL;
	}
	if (rule_list_peer_length == 0)
		return 0;
	if (miniupnpd_nft_cache_slots((size_t)rule_list_peer_length,
	                              sizeof(*peer_cache), &slots) != 0) {
		saved_errno = errno ? errno : EOVERFLOW;
		syslog(LOG_ERR, "nft peer cache: slot count overflow");
		errno = saved_errno;
		return -1;
	}

	peer_cache = calloc(slots, sizeof(*peer_cache));
	if (peer_cache == NULL) {
		saved_errno = errno ? errno : ENOMEM;
		syslog(LOG_ERR, "nft peer cache: allocation failed");
		errno = saved_errno;
		return -1;
	}

	i = 0;
	LIST_FOREACH(p, &head, entry) {
		if (strcmp(p->chain, miniupnpd_nft_peer_chain) == 0) {
			if (i >= (size_t)rule_list_peer_length) {
				saved_errno = EOVERFLOW;
				syslog(LOG_ERR, "nft peer cache: rule count changed during refresh");
				free(peer_cache);
				peer_cache = NULL;
				errno = saved_errno;
				return -1;
			}
			peer_cache[i++] = p;
		}
	}
	/* calloc() keeps peer_cache[i] as the required NULL terminator. */	return 0;
}


static void
clear_nft_cache_views(void)
{
	free(peer_cache);
	peer_cache = NULL;
	free(redirect_cache);
	redirect_cache = NULL;
}

static void
clear_nft_rule_list(void)
{
	rule_t *p1, *p2;

	p1 = LIST_FIRST(&head);
	while (p1 != NULL) {
		p2 = (rule_t *)LIST_NEXT(p1, entry);
		free(p1->desc);
		free(p1->table);
		free(p1->chain);
		free(p1);
		p1 = p2;
	}
	LIST_INIT(&head);
	rule_list_peer_length = 0;
	rule_list_length = 0;
}

static void
nft_cache_refresh_failed(int error_code, const char *operation)
{
	int saved_errno = miniupnpd_nft_refresh_error_code(error_code, EIO);

	if (nl != NULL) {
		mnl_socket_close(nl);
		nl = NULL;
	}
	clear_nft_cache_views();
	clear_nft_rule_list();
	rule_list_validate = RULE_CACHE_INVALID;
	syslog(LOG_ERR, "nft rule cache refresh failed during %s: %s",
	       operation, strerror(saved_errno));
	errno = saved_errno;
}

void
reflesh_nft_cache(uint32_t family)
{
	char buf[MNL_SOCKET_BUFFER_SIZE];
	struct nlmsghdr *nlh;
	uint32_t portid, seq, type = NFT_OUTPUT_DEFAULT;
	struct nft_rule *t;
	int ret;
	int dump_complete;
	int saved_errno;
	unsigned int dump_retries;
	int peer_cache_status;
	int redirect_cache_status;
	int peer_cache_errno = 0;
	int redirect_cache_errno = 0;

	if (rule_list_validate == RULE_CACHE_VALID) {
		return;
	}

	rule_list_validate = RULE_CACHE_INVALID;
	/*
	 * Cache entries point into the rule list. Unpublish the arrays before
	 * replacing that list so no getter can retain pointers into freed rules.
	 */
	clear_nft_cache_views();
	clear_nft_rule_list();

	dump_retries = 0;
	for (;;) {
		errno = 0;
		t = nft_rule_alloc();
		if (t == NULL) {
			saved_errno = miniupnpd_nft_refresh_error_code(errno, ENOMEM);
			nft_cache_refresh_failed(saved_errno, "rule allocation");
			return;
		}

		seq = (uint32_t)time(NULL) + dump_retries;
		nlh = nft_rule_nlmsg_build_hdr(buf, NFT_MSG_GETRULE, family,
					       NLM_F_DUMP, seq);
		nft_rule_nlmsg_build_payload(nlh, t);
		nft_rule_free(t);

		if (nl == NULL) {
			errno = 0;
			nl = mnl_socket_open(NETLINK_NETFILTER);
			if (nl == NULL) {
				saved_errno = miniupnpd_nft_refresh_error_code(errno, EIO);
				nft_cache_refresh_failed(saved_errno, "socket open");
				return;
			}

			errno = 0;
			if (mnl_socket_bind(nl, 0, MNL_SOCKET_AUTOPID) < 0) {
				saved_errno = miniupnpd_nft_refresh_error_code(errno, EIO);
				nft_cache_refresh_failed(saved_errno, "socket bind");
				return;
			}
		}
		portid = mnl_socket_get_portid(nl);

		errno = 0;
		if (mnl_socket_sendto(nl, nlh, nlh->nlmsg_len) < 0) {
			saved_errno = miniupnpd_nft_refresh_error_code(errno, EIO);
			nft_cache_refresh_failed(saved_errno, "request send");
			return;
		}

		dump_complete = 0;
		errno = 0;
		ret = mnl_socket_recvfrom(nl, buf, sizeof(buf));
		while (ret > 0) {
			/*
			 * mnl_cb_run() propagates errno for interrupted dumps. Clear
			 * stale errno first so callback validation failures cannot be
			 * mistaken for an EINTR that is safe to retry.
			 */
			errno = 0;
			ret = mnl_cb_run(buf, ret, seq, portid, table_cb, &type);
			if (ret == MNL_CB_STOP) {
				dump_complete = 1;
				break;
			}
			if (ret == MNL_CB_ERROR)
				break;
			errno = 0;
			ret = mnl_socket_recvfrom(nl, buf, sizeof(buf));
		}

		if (ret < 0) {
			saved_errno = miniupnpd_nft_refresh_error_code(errno, EIO);
			if (miniupnpd_nft_dump_should_retry(
					saved_errno, dump_retries,
					NFT_RULE_DUMP_MAX_RETRIES)) {
				syslog(LOG_WARNING,
				       "nft rule dump interrupted; retrying (%u/%u)",
				       dump_retries + 1, NFT_RULE_DUMP_MAX_RETRIES);
				mnl_socket_close(nl);
				nl = NULL;
				clear_nft_rule_list();
				dump_retries++;
				continue;
			}
			nft_cache_refresh_failed(saved_errno, "netlink dump");
			return;
		}

		if (!dump_complete) {
			nft_cache_refresh_failed(EIO, "missing NLMSG_DONE");
			return;
		}
		break;
	}

	errno = 0;
	peer_cache_status = reflesh_nft_peer_cache();
	if (peer_cache_status != 0)
		peer_cache_errno = miniupnpd_nft_refresh_error_code(errno, EIO);
	errno = 0;
	redirect_cache_status = reflesh_nft_redirect_cache();
	if (redirect_cache_status != 0)
		redirect_cache_errno = miniupnpd_nft_refresh_error_code(errno, EIO);
	if (!miniupnpd_nft_cache_refresh_ready(peer_cache_status,
	                                       redirect_cache_status)) {
		/*
		 * Neither pointer array is a complete snapshot unless both views
		 * built successfully. Drop the full snapshot and retain the first
		 * view-construction error for the caller's fail-closed path.
		 */
		saved_errno = peer_cache_status != 0 ?
			peer_cache_errno : redirect_cache_errno;
		nft_cache_refresh_failed(saved_errno, "cache view construction");
		return;
	}
	rule_list_validate = RULE_CACHE_VALID;
	return;
}

static int
nft_expr_allocation_failed(const char *name)
{
	int saved_errno = errno ? errno : ENOMEM;
	syslog(LOG_ERR, "nft rule: unable to allocate %s expression: %s",
	       name, strerror(saved_errno));
	errno = saved_errno;
	return -1;
}

static struct nft_rule *
nft_rule_allocation_failed(void)
{
	int saved_errno = errno ? errno : ENOMEM;
	syslog(LOG_ERR, "nft rule: unable to allocate rule: %s",
	       strerror(saved_errno));
	errno = saved_errno;
	return NULL;
}

static struct nft_rule *
nft_rule_free_error(struct nft_rule *r)
{
	int saved_errno = errno ? errno : ENOMEM;
	if (r != NULL)
		nft_rule_free(r);
	errno = saved_errno;
	return NULL;
}

static int
expr_add_payload(struct nft_rule *r, uint32_t base, uint32_t dreg,
		 uint32_t offset, uint32_t len)
{
	struct nft_rule_expr *e;
	errno = 0;
	e = nft_rule_expr_alloc("payload");
	if (e == NULL)
		return nft_expr_allocation_failed("payload");
	nft_rule_expr_set_u32(e, NFT_EXPR_PAYLOAD_BASE, base);
	nft_rule_expr_set_u32(e, NFT_EXPR_PAYLOAD_DREG, dreg);
	nft_rule_expr_set_u32(e, NFT_EXPR_PAYLOAD_OFFSET, offset);
	nft_rule_expr_set_u32(e, NFT_EXPR_PAYLOAD_LEN, len);
	nft_rule_add_expr(r, e);
	return 0;
}

#if 0
static void
expr_add_bitwise(struct nft_rule *r, uint32_t sreg, uint32_t dreg,
		 uint32_t len, uint32_t mask, uint32_t xor)
{
	struct nft_rule_expr *e;

	e = nft_rule_expr_alloc("bitwise");
	if (e == NULL) {
		perror("expr cmp bitwise");
		exit(EXIT_FAILURE);
	}

	nft_rule_expr_set_u32(e, NFT_EXPR_BITWISE_SREG, sreg);
	nft_rule_expr_set_u32(e, NFT_EXPR_BITWISE_DREG, dreg);
	nft_rule_expr_set_u32(e, NFT_EXPR_BITWISE_LEN, len);
	nft_rule_expr_set(e, NFT_EXPR_BITWISE_MASK, &mask, sizeof(mask));
	nft_rule_expr_set(e, NFT_EXPR_BITWISE_XOR, &xor, sizeof(xor));

	nft_rule_add_expr(r, e);
}
#endif

static int
expr_add_cmp(struct nft_rule *r, uint32_t sreg, uint32_t op,
	     const void *data, uint32_t data_len)
{
	struct nft_rule_expr *e;
	errno = 0;
	e = nft_rule_expr_alloc("cmp");
	if (e == NULL)
		return nft_expr_allocation_failed("cmp");
	nft_rule_expr_set_u32(e, NFT_EXPR_CMP_SREG, sreg);
	nft_rule_expr_set_u32(e, NFT_EXPR_CMP_OP, op);
	nft_rule_expr_set(e, NFT_EXPR_CMP_DATA, data, data_len);
	nft_rule_add_expr(r, e);
	return 0;
}

static int
expr_add_meta(struct nft_rule *r, uint32_t meta_key, uint32_t dreg)
{
	struct nft_rule_expr *e;
	errno = 0;
	e = nft_rule_expr_alloc("meta");
	if (e == NULL)
		return nft_expr_allocation_failed("meta");
	nft_rule_expr_set_u32(e, NFT_EXPR_META_KEY, meta_key);
	nft_rule_expr_set_u32(e, NFT_EXPR_META_DREG, dreg);
	nft_rule_add_expr(r, e);
	return 0;
}

static int
expr_set_reg_val_u32(struct nft_rule *r, enum nft_registers dreg, uint32_t val)
{
	struct nft_rule_expr *e;
	errno = 0;
	e = nft_rule_expr_alloc("immediate");
	if (e == NULL)
		return nft_expr_allocation_failed("immediate-u32");
	nft_rule_expr_set_u32(e, NFT_EXPR_IMM_DREG, dreg);
	nft_rule_expr_set_u32(e, NFT_EXPR_IMM_DATA, val);
	nft_rule_add_expr(r, e);
	return 0;
}

static int
expr_set_reg_val_u16(struct nft_rule *r, enum nft_registers dreg, uint32_t val)
{
	struct nft_rule_expr *e;
	errno = 0;
	e = nft_rule_expr_alloc("immediate");
	if (e == NULL)
		return nft_expr_allocation_failed("immediate-u16");
	nft_rule_expr_set_u32(e, NFT_EXPR_IMM_DREG, dreg);
	nft_rule_expr_set_u16(e, NFT_EXPR_IMM_DATA, val);
	nft_rule_add_expr(r, e);
	return 0;
}

static int
expr_set_reg_verdict(struct nft_rule *r, uint32_t val)
{
	struct nft_rule_expr *e;
	errno = 0;
	e = nft_rule_expr_alloc("immediate");
	if (e == NULL)
		return nft_expr_allocation_failed("immediate-verdict");
	nft_rule_expr_set_u32(e, NFT_EXPR_IMM_DREG, NFT_REG_VERDICT);
	nft_rule_expr_set_u32(e, NFT_EXPR_IMM_VERDICT, val);
	nft_rule_add_expr(r, e);
	return 0;
}

static int
expr_add_nat(struct nft_rule *r, uint32_t t, uint32_t family,
	     in_addr_t addr_min, uint32_t proto_min, uint32_t flags)
{
	struct nft_rule_expr *e;
	UNUSED(flags);
	/* Register expressions are appended before the NAT expression. */
	if (expr_set_reg_val_u32(r, NFT_REG_1, (uint32_t)addr_min) < 0)
		return -1;
	if (expr_set_reg_val_u16(r, NFT_REG_2, proto_min) < 0)
		return -1;
	errno = 0;
	e = nft_rule_expr_alloc("nat");
	if (e == NULL)
		return nft_expr_allocation_failed("nat");
	nft_rule_expr_set_u32(e, NFT_EXPR_NAT_TYPE, t);
	nft_rule_expr_set_u32(e, NFT_EXPR_NAT_FAMILY, family);
	nft_rule_expr_set_u32(e, NFT_EXPR_NAT_REG_ADDR_MIN, NFT_REG_1);
	nft_rule_expr_set_u32(e, NFT_EXPR_NAT_REG_ADDR_MAX, NFT_REG_1);
	nft_rule_expr_set_u32(e, NFT_EXPR_NAT_REG_PROTO_MIN, NFT_REG_2);
	nft_rule_expr_set_u32(e, NFT_EXPR_NAT_REG_PROTO_MAX, NFT_REG_2);
	nft_rule_add_expr(r, e);
	return 0;
}


/*
 * Todo: add expr for rhost
 */
struct nft_rule *
rule_set_snat(uint8_t family, uint8_t proto,
	      in_addr_t rhost, unsigned short rport,
	      in_addr_t ehost, unsigned short eport,
	      in_addr_t ihost, unsigned short iport,
	      const char *descr,
	      const char *handle)
{
	struct nft_rule *r = NULL;
	uint32_t destport;
	in_addr_t addr[2];
	uint16_t port[2];
	uint32_t descr_len;
	UNUSED(handle);

	if (!miniupnpd_nft_family_is_supported(family)) {
		errno = EAFNOSUPPORT;
		return NULL;
	}
	if (!miniupnpd_nft_protocol_is_supported(proto)) {
		errno = EPROTONOSUPPORT;
		return NULL;
	}

	errno = 0;
	r = nft_rule_alloc();
	if (r == NULL)
		return nft_rule_allocation_failed();

	nft_rule_attr_set_str(r, NFT_RULE_ATTR_TABLE, NFT_TABLE_NAT);
	nft_rule_attr_set_str(r, NFT_RULE_ATTR_CHAIN, miniupnpd_nft_peer_chain);
	if (descr != NULL) {
		descr_len = strlen(descr);
		nft_rule_attr_set_data(r, NFT_RULE_ATTR_USERDATA, 
				       descr, descr_len);
	}
	nft_rule_attr_set_u32(r, NFT_RULE_ATTR_FAMILY, family);

	addr[0] = ihost;
	addr[1] = rhost;
	if (expr_add_payload(r, NFT_PAYLOAD_NETWORK_HEADER, NFT_REG_1,
			 offsetof(struct iphdr, saddr), sizeof(uint32_t)*2) < 0)
		return nft_rule_free_error(r);
	if (expr_add_cmp(r, NFT_REG_1, NFT_CMP_EQ, addr, sizeof(uint32_t)*2) < 0)
		return nft_rule_free_error(r);

	if (expr_add_payload(r, NFT_PAYLOAD_NETWORK_HEADER, NFT_REG_1,
			 offsetof(struct iphdr, protocol), sizeof(uint8_t)) < 0)
		return nft_rule_free_error(r);
	if (expr_add_cmp(r, NFT_REG_1, NFT_CMP_EQ, &proto, sizeof(uint8_t)) < 0)
		return nft_rule_free_error(r);

	port[0] = htons(iport);
	port[1] = htons(rport);
	if (proto == IPPROTO_TCP) {
		if (expr_add_payload(r, NFT_PAYLOAD_TRANSPORT_HEADER, NFT_REG_1,
				 offsetof(struct tcphdr, source), 
				 sizeof(uint32_t)) < 0)
		return nft_rule_free_error(r);
	} else if (proto == IPPROTO_UDP) {
		if (expr_add_payload(r, NFT_PAYLOAD_TRANSPORT_HEADER, NFT_REG_1,
				 offsetof(struct udphdr, source), 
				 sizeof(uint32_t)) < 0)
		return nft_rule_free_error(r);
	}
	if (expr_add_cmp(r, NFT_REG_1, NFT_CMP_EQ, port, sizeof(uint32_t)) < 0)
		return nft_rule_free_error(r);

	destport = htons(eport);
	if (expr_add_nat(r, NFT_NAT_SNAT, AF_INET, ehost, destport, 0) < 0)
		return nft_rule_free_error(r);

	return r;
}

/*
 * Build a DNAT rule with the supplied IPv4 RemoteHost source match.
 */
struct nft_rule *
rule_set_dnat(uint8_t family, const char *ifname, uint8_t proto,
	      in_addr_t rhost, unsigned short eport,
	      in_addr_t ihost, uint32_t iport,
	      const char *descr,
	      const char *handle)
{
	struct nft_rule *r = NULL;
	uint16_t dport;
	uint64_t handle_num;
	uint32_t if_idx;
	uint32_t descr_len;

	UNUSED(handle);

	if (!miniupnpd_nft_family_is_supported(family)) {
		errno = EAFNOSUPPORT;
		return NULL;
	}
	if (!miniupnpd_nft_protocol_is_supported(proto)) {
		errno = EPROTONOSUPPORT;
		return NULL;
	}
	if (resolve_nft_ifindex(ifname, &if_idx) != 0)
		return NULL;

	errno = 0;
	r = nft_rule_alloc();
	if (r == NULL)
		return nft_rule_allocation_failed();

	nft_rule_attr_set_str(r, NFT_RULE_ATTR_TABLE, NFT_TABLE_NAT);
	nft_rule_attr_set_str(r, NFT_RULE_ATTR_CHAIN, miniupnpd_nft_nat_chain);
	nft_rule_attr_set_u32(r, NFT_RULE_ATTR_FAMILY, family);
	if (descr != NULL) {
		descr_len = strlen(descr);
		nft_rule_attr_set_data(r, NFT_RULE_ATTR_USERDATA,
				       descr, descr_len);
	}

	if (handle != NULL) {
		handle_num = atoll(handle);
		nft_rule_attr_set_u64(r, NFT_RULE_ATTR_HANDLE, handle_num);
	}

	if (ifname != NULL) {
		if (expr_add_meta(r, NFT_META_IIF, NFT_REG_1) < 0)
		return nft_rule_free_error(r);
		if (expr_add_cmp(r, NFT_REG_1, NFT_CMP_EQ, &if_idx, sizeof(if_idx)) < 0)
		return nft_rule_free_error(r);
	}

	/* Match RemoteHost at the NAT stage as well as the forward filter;
	 * the cached NAT rule is also the SOAP mapping-key source of truth. */
	if (rhost != 0) {
		if (expr_add_payload(r, NFT_PAYLOAD_NETWORK_HEADER, NFT_REG_1,
				 offsetof(struct iphdr, saddr), sizeof(in_addr_t)) < 0)
			return nft_rule_free_error(r);
		if (expr_add_cmp(r, NFT_REG_1, NFT_CMP_EQ, &rhost,
				 sizeof(in_addr_t)) < 0)
			return nft_rule_free_error(r);
	}

	if (expr_add_payload(r, NFT_PAYLOAD_NETWORK_HEADER, NFT_REG_1,
			 offsetof(struct iphdr, protocol), sizeof(uint8_t)) < 0)
		return nft_rule_free_error(r);
	if (expr_add_cmp(r, NFT_REG_1, NFT_CMP_EQ, &proto, sizeof(uint8_t)) < 0)
		return nft_rule_free_error(r);

	if (proto == IPPROTO_TCP) {
		dport = htons(eport);
		if (expr_add_payload(r, NFT_PAYLOAD_TRANSPORT_HEADER, NFT_REG_1,
				 offsetof(struct tcphdr, dest), sizeof(uint16_t)) < 0)
		return nft_rule_free_error(r);
	} else {
		dport = htons(eport);
		if (expr_add_payload(r, NFT_PAYLOAD_TRANSPORT_HEADER, NFT_REG_1,
				 offsetof(struct udphdr, dest), sizeof(uint16_t)) < 0)
		return nft_rule_free_error(r);
	}
	if (expr_add_cmp(r, NFT_REG_1, NFT_CMP_EQ, &dport, sizeof(uint16_t)) < 0)
		return nft_rule_free_error(r);

	if (expr_add_nat(r, NFT_NAT_DNAT, AF_INET, ihost, htons(iport), 0) < 0)
		return nft_rule_free_error(r);
	return r;
}

struct nft_rule *
rule_set_filter(uint8_t family, const char *ifname, uint8_t proto,
		in_addr_t rhost, in_addr_t iaddr, unsigned short eport,
		unsigned short iport, const char *descr, const char *handle)
{
	struct nft_rule *r = NULL;
	uint16_t dport;
	uint64_t handle_num;
	uint32_t if_idx;
	uint32_t descr_len;
	UNUSED(eport);

	if (!miniupnpd_nft_family_is_supported(family)) {
		errno = EAFNOSUPPORT;
		return NULL;
	}
	if (!miniupnpd_nft_protocol_is_supported(proto)) {
		errno = EPROTONOSUPPORT;
		return NULL;
	}
	if (resolve_nft_ifindex(ifname, &if_idx) != 0)
		return NULL;

	errno = 0;
	r = nft_rule_alloc();
	if (r == NULL)
		return nft_rule_allocation_failed();

	nft_rule_attr_set_str(r, NFT_RULE_ATTR_TABLE, NFT_TABLE_FILTER);
	nft_rule_attr_set_str(r, NFT_RULE_ATTR_CHAIN, miniupnpd_nft_forward_chain);
	nft_rule_attr_set_u32(r, NFT_RULE_ATTR_FAMILY, family);
	if (descr != NULL) {
		descr_len = strlen(descr);
		nft_rule_attr_set_data(r, NFT_RULE_ATTR_USERDATA,
				       descr, descr_len);
	}

	if (handle != NULL) {
		handle_num = atoll(handle);
		nft_rule_attr_set_u64(r, NFT_RULE_ATTR_HANDLE, handle_num);
	}

	if (ifname != NULL) {
		if (expr_add_meta(r, NFT_META_IIF, NFT_REG_1) < 0)
		return nft_rule_free_error(r);
		if (expr_add_cmp(r, NFT_REG_1, NFT_CMP_EQ, &if_idx, sizeof(if_idx)) < 0)
		return nft_rule_free_error(r);
	}

	if (expr_add_payload(r, NFT_PAYLOAD_NETWORK_HEADER, NFT_REG_1,
			 offsetof(struct iphdr, daddr), sizeof(uint32_t)) < 0)
		return nft_rule_free_error(r);
	if (expr_add_cmp(r, NFT_REG_1, NFT_CMP_EQ, &iaddr, sizeof(uint32_t)) < 0)
		return nft_rule_free_error(r);

	if (expr_add_payload(r, NFT_PAYLOAD_NETWORK_HEADER, NFT_REG_1,
			 offsetof(struct iphdr, protocol), sizeof(uint8_t)) < 0)
		return nft_rule_free_error(r);
	if (expr_add_cmp(r, NFT_REG_1, NFT_CMP_EQ, &proto, sizeof(uint8_t)) < 0)
		return nft_rule_free_error(r);

	dport = htons(iport);
	if (proto == IPPROTO_TCP) {
		if (expr_add_payload(r, NFT_PAYLOAD_TRANSPORT_HEADER, NFT_REG_1,
				 offsetof(struct tcphdr, dest), sizeof(uint16_t)) < 0)
		return nft_rule_free_error(r);
	} else {
		if (expr_add_payload(r, NFT_PAYLOAD_TRANSPORT_HEADER, NFT_REG_1,
				 offsetof(struct udphdr, dest), sizeof(uint16_t)) < 0)
		return nft_rule_free_error(r);
	}
	if (expr_add_cmp(r, NFT_REG_1, NFT_CMP_EQ, &dport, sizeof(uint16_t)) < 0)
		return nft_rule_free_error(r);

	if (rhost != 0) {
		if (expr_add_payload(r, NFT_PAYLOAD_NETWORK_HEADER, NFT_REG_1,
				 offsetof(struct iphdr, saddr),
				 sizeof(in_addr_t)) < 0)
		return nft_rule_free_error(r);
		if (expr_add_cmp(r, NFT_REG_1, NFT_CMP_EQ, &rhost,
			     sizeof(in_addr_t)) < 0)
		return nft_rule_free_error(r);
	}

	if (expr_set_reg_verdict(r, NF_ACCEPT) < 0)
		return nft_rule_free_error(r);
	return r;
}

struct nft_rule *
rule_del_handle(rule_t *rule)
{
	struct nft_rule *r = NULL;

	errno = 0;
	r = nft_rule_alloc();
	if (r == NULL)
		return nft_rule_allocation_failed();

	nft_rule_attr_set_str(r, NFT_RULE_ATTR_TABLE, rule->table);
	nft_rule_attr_set_str(r, NFT_RULE_ATTR_CHAIN, rule->chain);
	nft_rule_attr_set_u32(r, NFT_RULE_ATTR_FAMILY, rule->family);
	nft_rule_attr_set_u64(r, NFT_RULE_ATTR_HANDLE, rule->handle);

	return r;
}

static void
nft_mnl_batch_put(char *buf, uint16_t type, uint32_t seq)
{
	struct nlmsghdr *nlh;
	struct nfgenmsg *nfg;

	nlh = mnl_nlmsg_put_header(buf);
	nlh->nlmsg_type = type;
	nlh->nlmsg_flags = NLM_F_REQUEST;
	nlh->nlmsg_seq = seq;

	nfg = mnl_nlmsg_put_extra_header(nlh, sizeof(*nfg));
	nfg->nfgen_family = AF_INET;
	nfg->version = NFNETLINK_V0;
	nfg->res_id = NFNL_SUBSYS_NFTABLES;
}

static int
nft_send_request_flags(struct nft_rule *rule, uint16_t cmd, uint16_t flags)
{
	struct nlmsghdr *nlh;
	struct mnl_nlmsg_batch *batch;
	char buf[MNL_SOCKET_BUFFER_SIZE];
	uint32_t seq = time(NULL);
	int ret, saved_errno;

	if (rule == NULL) {
		errno = miniupnpd_nft_null_rule_errno(errno);
		return -1;
	}
	rule_list_validate = RULE_CACHE_INVALID;
	if (nl == NULL) {
		errno = 0;
		nl = mnl_socket_open(NETLINK_NETFILTER);
		if (nl == NULL) {
			saved_errno = errno ? errno : EIO;
			nft_rule_free(rule);
			errno = saved_errno;
			return -1;
		}
		errno = 0;
		if (mnl_socket_bind(nl, 0, MNL_SOCKET_AUTOPID) < 0) {
			saved_errno = errno ? errno : EIO;
			mnl_socket_close(nl);
			nl = NULL;
			nft_rule_free(rule);
			errno = saved_errno;
			return -1;
		}
	}
	errno = 0;
	batch = mnl_nlmsg_batch_start(buf, sizeof(buf));
	if (batch == NULL) {
		saved_errno = errno ? errno : ENOMEM;
		nft_rule_free(rule);
		errno = saved_errno;
		return -1;
	}
	nft_mnl_batch_put(mnl_nlmsg_batch_current(batch),
			  NFNL_MSG_BATCH_BEGIN, seq++);
	mnl_nlmsg_batch_next(batch);
	nlh = nft_rule_nlmsg_build_hdr(mnl_nlmsg_batch_current(batch), cmd,
				       nft_rule_attr_get_u32(rule, NFT_RULE_ATTR_FAMILY),
				       flags, seq++);
	nft_rule_nlmsg_build_payload(nlh, rule);
	nft_rule_free(rule);
	mnl_nlmsg_batch_next(batch);
	nft_mnl_batch_put(mnl_nlmsg_batch_current(batch), NFNL_MSG_BATCH_END,
			  seq++);
	mnl_nlmsg_batch_next(batch);
	errno = 0;
	ret = mnl_socket_sendto(nl, mnl_nlmsg_batch_head(batch),
				mnl_nlmsg_batch_size(batch));
	if (ret < 0) {
		saved_errno = errno ? errno : EIO;
		mnl_nlmsg_batch_stop(batch);
		if (nl != NULL) {
			mnl_socket_close(nl);
			nl = NULL;
		}
		syslog(LOG_ERR, "mnl_socket_sendto: %s", strerror(saved_errno));
		errno = saved_errno;
		return -1;
	}
	mnl_nlmsg_batch_stop(batch);
	errno = 0;
	ret = mnl_socket_recvfrom(nl, buf, sizeof(buf));
	if (ret <= 0) {
		saved_errno = ret < 0 && errno != 0 ? errno : EIO;
		if (nl != NULL) {
			mnl_socket_close(nl);
			nl = NULL;
		}
		syslog(LOG_ERR, "mnl_socket_recvfrom: %s", strerror(saved_errno));
		errno = saved_errno;
		return -1;
	}
	errno = 0;
	ret = mnl_cb_run(buf, ret, 0, mnl_socket_get_portid(nl), NULL, NULL);
	if (ret < 0) {
		saved_errno = errno ? errno : EIO;
		syslog(LOG_ERR, "mnl_cb_run: %s", strerror(saved_errno));
		errno = saved_errno;
		return -1;
	}
	return 0;
}

int
nft_send_request(struct nft_rule *rule, uint16_t cmd)
{
	uint16_t flags = NLM_F_ACK;
	if (cmd == NFT_MSG_NEWRULE)
		flags |= NLM_F_APPEND | NLM_F_CREATE;
	return nft_send_request_flags(rule, cmd, flags);
}

int
nft_send_request_replace(struct nft_rule *rule)
{
	return nft_send_request_flags(rule, NFT_MSG_NEWRULE,
	                              NLM_F_CREATE | NLM_F_REPLACE | NLM_F_ACK);
}
