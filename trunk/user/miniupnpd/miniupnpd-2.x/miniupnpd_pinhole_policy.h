#ifndef MINIUPNPD_PINHOLE_POLICY_H
#define MINIUPNPD_PINHOLE_POLICY_H

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <string.h>
#include <sys/types.h>

typedef int (*miniupnpd_pinhole_uid_used_fn)(unsigned short uid,
                                            void *context);

/* Find a free non-zero 16-bit UID without an unbounded wraparound loop. */
static inline int
miniupnpd_pinhole_find_free_uid(unsigned int first_uid,
                                miniupnpd_pinhole_uid_used_fn is_used,
                                void *context, unsigned short *uid_out)
{
	unsigned int candidate;
	unsigned int attempts;

	if (!is_used || !uid_out) {
		errno = EINVAL;
		return -1;
	}
	candidate = first_uid >= 1 && first_uid <= 65535 ? first_uid : 1;
	for (attempts = 0; attempts < 65535; ++attempts) {
		if (!is_used((unsigned short)candidate, context)) {
			*uid_out = (unsigned short)candidate;
			return 0;
		}
		++candidate;
		if (candidate > 65535)
			candidate = 1;
	}
	errno = ENOSPC;
	return -1;
}

/* NULL, empty and '*' mean any remote IPv6 address (the ::/0 mask). */
static inline int
miniupnpd_pinhole_parse_remote_ipv6(const char *text,
                                    struct in6_addr *address_out,
                                    int *wildcard_out)
{
	struct in6_addr parsed;
	int wildcard;

	if (!address_out || !wildcard_out) {
		errno = EINVAL;
		return -1;
	}
	if (!text || text[0] == '\0' || strcmp(text, "*") == 0) {
		memset(&parsed, 0, sizeof(parsed));
		wildcard = 1;
	} else {
		if (inet_pton(AF_INET6, text, &parsed) != 1 ||
		    IN6_IS_ADDR_UNSPECIFIED(&parsed)) {
			/* A literal :: is not a source host; it also aliases "*". */
			errno = EINVAL;
			return -1;
		}
		wildcard = 0;
	}
	*address_out = parsed;
	*wildcard_out = wildcard;
	return 0;
}

/*
 * Prepare the ip6tables input-interface selector. A zero mask means "any
 * interface"; a full mask means exact match; a trailing '+' means prefix
 * match just like ip6tables -i. Validate before modifying either output.
 */
static inline int
miniupnpd_pinhole_prepare_input_interface(char *name, size_t name_capacity,
                                          char *mask, size_t mask_capacity,
                                          const char *ifname)
{
	size_t length = 0;
	size_t prefix_length;
	int wildcard;

	if (!name || !mask || name_capacity == 0 ||
	    mask_capacity != name_capacity) {
		errno = EINVAL;
		return -1;
	}
	if (ifname) {
		while (length < name_capacity && ifname[length] != '\0')
			++length;
		if (length == name_capacity) {
			errno = ENAMETOOLONG;
			return -1;
		}
	}
	wildcard = length > 0 && ifname[length - 1] == '+';
	prefix_length = wildcard ? length - 1 : length;
	if ((wildcard && prefix_length == 0) ||
	    (!wildcard && prefix_length >= name_capacity)) {
		errno = wildcard ? EINVAL : ENAMETOOLONG;
		return -1;
	}

	memset(name, 0, name_capacity);
	memset(mask, 0, mask_capacity);
	if (prefix_length == 0)
		return 0;
	memcpy(name, ifname, prefix_length);
	if (wildcard)
		memset(mask, 0xff, prefix_length);
	else
		memset(mask, 0xff, mask_capacity);
	return 0;
}


/* The internal destination must always be a literal IPv6 address. */
static inline int
miniupnpd_pinhole_parse_internal_ipv6(const char *text,
                                      struct in6_addr *address_out)
{
	struct in6_addr parsed;

	if (!text || !address_out || inet_pton(AF_INET6, text, &parsed) != 1 ||
	    IN6_IS_ADDR_UNSPECIFIED(&parsed)) {
		errno = EINVAL;
		return -1;
	}
	*address_out = parsed;
	return 0;
}


/*
 * Copy a pinhole description into a caller-sized buffer.  The public APIs
 * use signed capacities, so reject non-positive values before converting to
 * size_t.  Truncation is allowed, but the output is always NUL-terminated.
 */
static inline int
miniupnpd_pinhole_copy_description(char *destination, int capacity,
                                    const char *source)
{
	size_t source_length;
	size_t copy_length;

	if (!destination || !source || capacity <= 0) {
		errno = EINVAL;
		return -1;
	}
	source_length = strlen(source);
	copy_length = source_length;
	if (copy_length >= (size_t)capacity)
		copy_length = (size_t)capacity - 1;
	if (copy_length > 0)
		memcpy(destination, source, copy_length);
	destination[copy_length] = '\0';
	return 0;
}


/*
 * Format a stored IPv6 address into a caller-sized buffer without passing a
 * signed API length through inet_ntop's unsigned size parameter.  Do not
 * truncate an address: leave the destination untouched and report ENOSPC.
 */
static inline int
miniupnpd_pinhole_format_ipv6(char *destination, int capacity,
                              const struct in6_addr *address)
{
	char formatted[INET6_ADDRSTRLEN];
	size_t formatted_length;

	if (!destination || !address || capacity <= 0) {
		errno = EINVAL;
		return -1;
	}
	if (!inet_ntop(AF_INET6, address, formatted, sizeof(formatted)))
		return -1;
	formatted_length = strlen(formatted);
	if (formatted_length >= (size_t)capacity) {
		errno = ENOSPC;
		return -1;
	}
	memcpy(destination, formatted, formatted_length + 1);
	return 0;
}

/*
 * PCP MAP has no remote-host/port filter. The pinhole backend formats its
 * stored wildcard IPv6 source as "::"; only that zero address plus port zero
 * is equivalent to an unrestricted PCP MAP pinhole. Invalid text fails closed.
 */
static inline int
miniupnpd_pinhole_remote_endpoint_is_unrestricted(const char *remote_host,
                                                   unsigned short remote_port)
{
	struct in6_addr parsed;

	if (remote_port != 0)
		return 0;
	if (!remote_host || remote_host[0] == '\0' ||
	    strcmp(remote_host, "*") == 0)
		return 1;
	if (inet_pton(AF_INET6, remote_host, &parsed) != 1)
		return 0;
	return IN6_IS_ADDR_UNSPECIFIED(&parsed);
}

/* A registry entry may outlive its firewall rule; absent counters are zero. */
static inline void
miniupnpd_pinhole_reset_counters(u_int64_t *packets, u_int64_t *bytes)
{
	if (packets)
		*packets = 0;
	if (bytes)
		*bytes = 0;
}

/*
 * A pinhole registry record must identify the same ingress selector as the
 * firewall rule before that rule can be read or deleted.
 */
static inline int
miniupnpd_pinhole_interface_matches(const char *rule_name,
                                    const char *rule_mask,
                                    const char *saved_name,
                                    const char *saved_mask,
                                    size_t capacity)
{
	if (!rule_name || !rule_mask || !saved_name || !saved_mask ||
	    capacity == 0) {
		errno = EINVAL;
		return 0;
	}
	return memcmp(rule_name, saved_name, capacity) == 0 &&
	       memcmp(rule_mask, saved_mask, capacity) == 0;
}

/* Select the payload size registered by the kernel for this protocol. */
static inline int
miniupnpd_pinhole_match_data_size(int proto, size_t tcp_size,
                                  size_t udp_size, size_t *size_out)
{
	size_t selected_size;

	if (!size_out || tcp_size == 0 || udp_size == 0) {
		errno = EINVAL;
		return -1;
	}
	switch (proto) {
	case IPPROTO_TCP:
		selected_size = tcp_size;
		break;
	case IPPROTO_UDP:
	case IPPROTO_UDPLITE:
		selected_size = udp_size;
		break;
	default:
		errno = EPROTONOSUPPORT;
		return -1;
	}
	*size_out = selected_size;
	return 0;
}

#endif /* MINIUPNPD_PINHOLE_POLICY_H */
