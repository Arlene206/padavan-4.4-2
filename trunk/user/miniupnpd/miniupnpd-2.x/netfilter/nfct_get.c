#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <errno.h>
#include <string.h>
#include <arpa/inet.h>

#ifdef USE_NFCT
#include <libmnl/libmnl.h>
#include <libnetfilter_conntrack/libnetfilter_conntrack.h>

#include <linux/netfilter/nf_conntrack_tcp.h>

struct data_cb_s
{
	struct sockaddr_storage *ext;
	sa_family_t family;
	uint8_t found;
};

static int data_cb(const struct nlmsghdr *nlh, void *data)
{
	struct nf_conntrack *ct;
	struct data_cb_s *d = (struct data_cb_s *)data;

	if (d == NULL || d->ext == NULL) {
		errno = EINVAL;
		return MNL_CB_ERROR;
	}
	ct = nfct_new();
	if (ct == NULL) {
		errno = ENOMEM;
		return MNL_CB_ERROR;
	}
	if (nfct_nlmsg_parse(nlh, ct) < 0) {
		int parse_errno = errno ? errno : EIO;
		nfct_destroy(ct);
		errno = parse_errno;
		return MNL_CB_ERROR;
	}
	if (d->family == AF_INET) {
		struct sockaddr_in *ext4 = (struct sockaddr_in *)d->ext;
		const uint32_t *translated = NULL;
		const uint16_t *translated_port = NULL;
		int attr_errno = 0;

		/* Missing integer attributes otherwise look like a valid zero. */
		errno = 0;
		translated = (const uint32_t *)nfct_get_attr(
			ct, ATTR_REPL_IPV4_DST);
		if (translated == NULL)
			attr_errno = errno ? errno : EIO;
		if (attr_errno == 0) {
			errno = 0;
			translated_port = (const uint16_t *)nfct_get_attr(
				ct, ATTR_REPL_PORT_DST);
			if (translated_port == NULL)
				attr_errno = errno ? errno : EIO;
		}
		if (attr_errno != 0) {
			nfct_destroy(ct);
			errno = attr_errno;
			return MNL_CB_ERROR;
		}
		d->ext->ss_family = AF_INET;
		ext4->sin_addr.s_addr = *translated;
		ext4->sin_port = *translated_port;
	} else if (d->family == AF_INET6) {
		struct sockaddr_in6 *ext6 = (struct sockaddr_in6 *)d->ext;
		const struct in6_addr *translated = NULL;
		const uint16_t *translated_port = NULL;
		int attr_errno = 0;

		errno = 0;
		translated = (const struct in6_addr *)nfct_get_attr(
			ct, ATTR_REPL_IPV6_DST);
		if (translated == NULL)
			attr_errno = errno ? errno : EIO;
		if (attr_errno == 0) {
			errno = 0;
			translated_port = (const uint16_t *)nfct_get_attr(
				ct, ATTR_REPL_PORT_DST);
			if (translated_port == NULL)
				attr_errno = errno ? errno : EIO;
		}
		if (attr_errno != 0) {
			nfct_destroy(ct);
			errno = attr_errno;
			return MNL_CB_ERROR;
		}
		d->ext->ss_family = AF_INET6;
		memcpy(&ext6->sin6_addr, translated, sizeof(ext6->sin6_addr));
		ext6->sin6_port = *translated_port;
	} else {
		nfct_destroy(ct);
		errno = EAFNOSUPPORT;
		return MNL_CB_ERROR;
	}
	d->found = 1;
	nfct_destroy(ct);
	return MNL_CB_OK;
}
int get_nat_ext_addr(struct sockaddr* src, struct sockaddr *dst, uint8_t proto,
                     struct sockaddr_storage* ret_ext)
{
	struct mnl_socket *nl = NULL;
	struct nlmsghdr *nlh;
	struct nfgenmsg *nfh;
	char buf[MNL_SOCKET_BUFFER_SIZE];
	unsigned int seq, portid;
	struct nf_conntrack *ct = NULL;
	int ret;
	int result = -1;
	int saved_errno = 0;
	struct data_cb_s data;

	if (src == NULL || dst == NULL || ret_ext == NULL) {
		errno = EINVAL;
		return -1;
	}
	if (src->sa_family != dst->sa_family)
		return 0;
	if (src->sa_family != AF_INET && src->sa_family != AF_INET6) {
		errno = EAFNOSUPPORT;
		return -1;
	}
	memset(ret_ext, 0, sizeof(*ret_ext));
	data.ext = ret_ext;
	data.family = src->sa_family;
	data.found = 0;

	nl = mnl_socket_open(NETLINK_NETFILTER);
	if (nl == NULL)
		goto fail;
	if (mnl_socket_bind(nl, 0, MNL_SOCKET_AUTOPID) < 0)
		goto fail;
	portid = mnl_socket_get_portid(nl);
	memset(buf, 0, sizeof(buf));
	nlh = mnl_nlmsg_put_header(buf);
	nlh->nlmsg_type = (NFNL_SUBSYS_CTNETLINK << 8) | IPCTNL_MSG_CT_GET;
	nlh->nlmsg_flags = NLM_F_REQUEST | NLM_F_ACK;
	nlh->nlmsg_seq = seq = (unsigned int)time(NULL);
	nfh = mnl_nlmsg_put_extra_header(nlh, sizeof(struct nfgenmsg));
	nfh->nfgen_family = src->sa_family;
	nfh->version = NFNETLINK_V0;
	nfh->res_id = 0;

	ct = nfct_new();
	if (ct == NULL) {
		errno = ENOMEM;
		goto fail;
	}
	nfct_set_attr_u8(ct, ATTR_L3PROTO, src->sa_family);
	if (src->sa_family == AF_INET) {
		struct sockaddr_in *src4 = (struct sockaddr_in *)src;
		struct sockaddr_in *dst4 = (struct sockaddr_in *)dst;
		nfct_set_attr_u32(ct, ATTR_IPV4_SRC, src4->sin_addr.s_addr);
		nfct_set_attr_u32(ct, ATTR_IPV4_DST, dst4->sin_addr.s_addr);
		nfct_set_attr_u16(ct, ATTR_PORT_SRC, src4->sin_port);
		nfct_set_attr_u16(ct, ATTR_PORT_DST, dst4->sin_port);
	} else {
		struct sockaddr_in6 *src6 = (struct sockaddr_in6 *)src;
		struct sockaddr_in6 *dst6 = (struct sockaddr_in6 *)dst;
		nfct_set_attr(ct, ATTR_IPV6_SRC, &src6->sin6_addr);
		nfct_set_attr(ct, ATTR_IPV6_DST, &dst6->sin6_addr);
		nfct_set_attr_u16(ct, ATTR_PORT_SRC, src6->sin6_port);
		nfct_set_attr_u16(ct, ATTR_PORT_DST, dst6->sin6_port);
	}
	nfct_set_attr_u8(ct, ATTR_L4PROTO, proto);
	nfct_nlmsg_build(nlh, ct);

	errno = 0;
	ret = mnl_socket_sendto(nl, nlh, nlh->nlmsg_len);
	if (ret < 0)
		goto fail;
	if ((unsigned int)ret != nlh->nlmsg_len) {
		errno = EIO;
		goto fail;
	}
	errno = 0;
	ret = mnl_socket_recvfrom(nl, buf, sizeof(buf));
	if (ret < 0)
		goto fail;
	while (ret > 0) {
		errno = 0;
		ret = mnl_cb_run(buf, ret, seq, portid, data_cb, &data);
		if (ret == MNL_CB_ERROR) {
			if (errno == ENOENT) {
				result = 0;
				goto out;
			}
			if (errno == 0)
				errno = EIO;
			goto fail;
		}
		if (ret == MNL_CB_STOP)
			break;
		errno = 0;
		ret = mnl_socket_recvfrom(nl, buf, sizeof(buf));
		if (ret < 0)
			goto fail;
	}
	result = data.found ? 1 : 0;
	goto out;

fail:
	saved_errno = errno ? errno : EIO;
	result = -1;
out:
	if (ct != NULL)
		nfct_destroy(ct);
	if (nl != NULL)
		mnl_socket_close(nl);
	if (result < 0)
		errno = saved_errno ? saved_errno : EIO;
	else
		errno = 0;
	return result;
}

#else
#define DST "dst="
#define DST_PORT "dport="
#define SRC "src="
#define SRC_PORT "sport="
#define IP_CONNTRACK_LOCATION	"/proc/net/ip_conntrack"
#define NF_CONNTRACK_LOCATION	"/proc/net/nf_conntrack"

int get_nat_ext_addr(struct sockaddr* src, struct sockaddr *dst, uint8_t proto,
                     struct sockaddr_storage* ret_ext)
{
	FILE *f;
	int af;
	int result = 0;
	int scan_errno = 0;

	if (src == NULL || dst == NULL || ret_ext == NULL) {
		errno = EINVAL;
		return -1;
	}
	if (src->sa_family != dst->sa_family)
		return 0;
	af = src->sa_family;
	if (af != AF_INET) {
		errno = EAFNOSUPPORT;
		return -1;
	}
	memset(ret_ext, 0, sizeof(*ret_ext));
	f = fopen(NF_CONNTRACK_LOCATION, "r");
	if (f == NULL)
		f = fopen(IP_CONNTRACK_LOCATION, "r");
	if (f == NULL) {
		if (errno == 0)
			errno = EIO;
		printf("could not read info about connections from the kernel, "
		       "make sure netfilter is enabled in kernel or by modules.\n");
		return -1;
	}

	while (1) {
		char line[256], *str;
		if (fgets(line, sizeof(line), f) == NULL)
			break;
		if (strchr(line, '\n') == NULL && !feof(f)) {
			scan_errno = EOVERFLOW;
			break;
		}
		str = line;
		if (line[0] != 0) {
			char *token, *saveptr = NULL;
			int j;
			uint8_t src_f, src_port_f, dst_f, dst_port_f;
			src_f = src_port_f = dst_f = dst_port_f = 0;
			for (j = 1; ; j++, str = NULL) {
				token = strtok_r(str, " ", &saveptr);
				if (token == NULL)
					break;
				if ((j == 2) && (af != atoi(token)))
					break;
				if ((j == 4) && (proto != atoi(token)))
					break;
				if (j <= 4)
					continue;
				if (strncmp(token, SRC, sizeof(SRC) - 1) == 0) {
					char *srcip = token + sizeof(SRC) - 1;
					uint32_t addr[4];
					memset(addr, 0, sizeof(addr));
					if (inet_pton(af, srcip, addr) != 1)
						break;
					if (!src_f) {
						struct sockaddr_in *src4 = (struct sockaddr_in *)src;
						if (src4->sin_addr.s_addr != addr[0])
							break;
						src_f = 1;
					}
				}
				if (strncmp(token, SRC_PORT, sizeof(SRC_PORT) - 1) == 0) {
					char *src_port = token + sizeof(SRC_PORT) - 1;
					uint16_t port = (uint16_t)atoi(src_port);
					if (!src_port_f) {
						struct sockaddr_in *src4 = (struct sockaddr_in *)src;
						if (ntohs(src4->sin_port) != port)
							break;
						src_port_f = 1;
					}
				}
				if (strncmp(token, DST, sizeof(DST) - 1) == 0) {
					char *dstip = token + sizeof(DST) - 1;
					uint32_t addr[4];
					memset(addr, 0, sizeof(addr));
					if (inet_pton(af, dstip, addr) != 1)
						break;
					if (!dst_f) {
						struct sockaddr_in *dst4 = (struct sockaddr_in *)dst;
						if (dst4->sin_addr.s_addr != addr[0])
							break;
						dst_f = 1;
					} else {
						struct sockaddr_in *ret4 = (struct sockaddr_in *)ret_ext;
						ret_ext->ss_family = AF_INET;
						ret4->sin_addr.s_addr = addr[0];
					}
				}
				if (strncmp(token, DST_PORT, sizeof(DST_PORT) - 1) == 0) {
					char *dst_port = token + sizeof(DST_PORT) - 1;
					uint16_t port = (uint16_t)atoi(dst_port);
					if (!dst_port_f) {
						struct sockaddr_in *dst4 = (struct sockaddr_in *)dst;
						if (ntohs(dst4->sin_port) != port)
							break;
						dst_port_f = 1;
					} else {
						struct sockaddr_in *ret4 = (struct sockaddr_in *)ret_ext;
						ret_ext->ss_family = AF_INET;
						ret4->sin_port = htons(port);
					}
				}
			}
			if (src_f && src_port_f && dst_f && dst_port_f) {
				result = 1;
				break;
			}
		}
	}
	if (ferror(f))
		scan_errno = errno ? errno : EIO;
	if (fclose(f) != 0 && scan_errno == 0)
		scan_errno = errno ? errno : EIO;
	if (scan_errno != 0) {
		errno = scan_errno;
		return -1;
	}
	errno = 0;
	return result;
}
#endif
