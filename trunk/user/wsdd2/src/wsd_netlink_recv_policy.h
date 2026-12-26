#ifndef WSD_NETLINK_RECV_POLICY_H
#define WSD_NETLINK_RECV_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <string.h>
#include <sys/socket.h>
#include <linux/netlink.h>
#include <linux/rtnetlink.h>

static inline int
wsd_netlink_datagram_truncated(int message_flags)
{
	return (message_flags & MSG_TRUNC) != 0;
}

/*
 * Route address notifications are kernel-originated. Return 1 for the
 * reserved kernel port ID, 0 for userspace senders to ignore, and -1 for
 * malformed source metadata.
 */
static inline int
wsd_netlink_sender_is_kernel(const struct sockaddr_nl *sender,
                             size_t address_length)
{
	if (!sender || address_length < sizeof(*sender) ||
	    sender->nl_family != AF_NETLINK) {
		errno = EPROTO;
		return -1;
	}

	return sender->nl_pid == 0;
}

/*
 * Return 1 for an address change, 0 for an irrelevant/old address message,
 * and -1 for malformed input. Parse headers via memcpy so callers do not
 * depend on the alignment of recvmsg()'s byte buffer.
 */
static inline int
wsd_netlink_message_address_change(const unsigned char *message,
                                   size_t message_length)
{
	struct nlmsghdr header;
	const unsigned char *cursor;
	size_t attribute_offset, remaining;
	int is_new = 1;

	if (!message || message_length < sizeof(header)) {
		errno = EPROTO;
		return -1;
	}
	memcpy(&header, message, sizeof(header));
	if (header.nlmsg_len < sizeof(header) ||
	    (size_t)header.nlmsg_len != message_length) {
		errno = EPROTO;
		return -1;
	}

	if (header.nlmsg_type != RTM_NEWADDR &&
	    header.nlmsg_type != RTM_DELADDR)
		return 0;

	attribute_offset = NLMSG_HDRLEN + NLMSG_ALIGN(sizeof(struct ifaddrmsg));
	if (message_length < attribute_offset) {
		errno = EPROTO;
		return -1;
	}

	cursor = message + attribute_offset;
	remaining = message_length - attribute_offset;
	while (remaining != 0) {
		struct rtattr attribute;
		size_t aligned_length;

		if (remaining < sizeof(attribute)) {
			errno = EPROTO;
			return -1;
		}
		memcpy(&attribute, cursor, sizeof(attribute));
		if (attribute.rta_len < sizeof(attribute) ||
		    (size_t)attribute.rta_len > remaining) {
			errno = EPROTO;
			return -1;
		}

		if (attribute.rta_type == IFA_CACHEINFO) {
			struct ifa_cacheinfo cache_info;
			size_t payload_length =
				(size_t)attribute.rta_len - sizeof(attribute);

			if (payload_length < sizeof(cache_info)) {
				errno = EPROTO;
				return -1;
			}
			memcpy(&cache_info, cursor + sizeof(attribute),
			       sizeof(cache_info));
			if (header.nlmsg_type == RTM_NEWADDR &&
			    cache_info.cstamp != cache_info.tstamp)
				is_new = 0;
		}

		aligned_length = RTA_ALIGN(attribute.rta_len);
		if (aligned_length > remaining) {
			/* Linux permits the final attribute without trailing pad bytes. */
			if ((size_t)attribute.rta_len != remaining) {
				errno = EPROTO;
				return -1;
			}
			remaining = 0;
		} else {
			cursor += aligned_length;
			remaining -= aligned_length;
		}
	}

	return header.nlmsg_type == RTM_DELADDR ? 1 : is_new;
}

/* Validate every message boundary, including trailing bytes NLMSG_OK skips. */
static inline int
wsd_netlink_datagram_has_address_change(const void *datagram, size_t length)
{
	const unsigned char *cursor = (const unsigned char *)datagram;
	size_t remaining = length;
	int changed = 0;

	if (!datagram || length == 0) {
		errno = EPROTO;
		return -1;
	}

	while (remaining != 0) {
		struct nlmsghdr header;
		size_t aligned_length;
		int result;

		if (remaining < sizeof(header)) {
			errno = EPROTO;
			return -1;
		}
		memcpy(&header, cursor, sizeof(header));
		if (header.nlmsg_len < sizeof(header) ||
		    (size_t)header.nlmsg_len > remaining) {
			errno = EPROTO;
			return -1;
		}

		result = wsd_netlink_message_address_change(cursor,
							   (size_t)header.nlmsg_len);
		if (result < 0)
			return -1;
		if (result > 0)
			changed = 1;

		aligned_length = NLMSG_ALIGN(header.nlmsg_len);
		if (aligned_length > remaining) {
			/* Allow the last netlink header to omit only its own padding. */
			if ((size_t)header.nlmsg_len != remaining) {
				errno = EPROTO;
				return -1;
			}
			remaining = 0;
		} else {
			cursor += aligned_length;
			remaining -= aligned_length;
		}
	}

	return changed;
}

#endif /* WSD_NETLINK_RECV_POLICY_H */
