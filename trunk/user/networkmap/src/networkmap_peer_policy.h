#ifndef NETWORKMAP_PEER_POLICY_H
#define NETWORKMAP_PEER_POLICY_H

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <stddef.h>

/*
 * Discovery replies are untrusted UDP input. Accept them only from the exact
 * IPv4 address and service port queried, and only when recvfrom returned a
 * complete IPv4 peer address.
 */
static inline int
networkmap_discovery_peer_matches(const struct sockaddr_in *peer,
				  socklen_t peer_length,
				  const struct sockaddr_in *expected)
{
	if (!peer || !expected ||
	    peer_length != (socklen_t)sizeof(*peer))
		return 0;

	return peer->sin_family == AF_INET &&
	       expected->sin_family == AF_INET &&
	       peer->sin_addr.s_addr == expected->sin_addr.s_addr &&
	       peer->sin_port == expected->sin_port;
}

/* The outbound NBNS name query uses transaction ID 0x8796. */
#define NETWORKMAP_NBNS_QUERY_TRANSACTION_ID 0x8796U

/*
 * A matching source address/port is not enough: discard stale or unrelated
 * NBNS replies unless their transaction ID and response opcode match.
 */
static inline int
networkmap_nbns_response_header_matches(unsigned short transaction_id,
					const unsigned char *flags,
					 size_t flags_length)
{
	if (!flags || flags_length < 1U)
		return 0;

	return ntohs(transaction_id) == NETWORKMAP_NBNS_QUERY_TRANSACTION_ID &&
	       (flags[0] >> 4) == 8U;
}

/*
 * Return the declared NBNS name records that the fixed parser may inspect
 * only when every selected record is fully present in the received datagram.
 */
static inline unsigned int
networkmap_nbns_complete_name_count(size_t received_length,
				    size_t first_record_offset,
				    size_t record_size,
				    unsigned int declared_count,
				    unsigned int maximum_records)
{
	size_t required_count;

	if (record_size == 0U || maximum_records == 0U ||
	    declared_count == 0U || received_length < first_record_offset)
		return 0U;

	required_count = declared_count < maximum_records ?
		(size_t)declared_count : (size_t)maximum_records;
	if (required_count >
	    (received_length - first_record_offset) / record_size)
		return 0U;

	return (unsigned int)required_count;
}

/*
 * Linux UDP MSG_TRUNC reports the original datagram length. Reject a reply
 * when its complete wire image did not fit in the parser's fixed buffer.
 */
static inline int
networkmap_discovery_datagram_fits(size_t received_length, size_t buffer_capacity)
{
	return buffer_capacity != 0U && received_length <= buffer_capacity;
}

#endif /* NETWORKMAP_PEER_POLICY_H */
