#ifndef RADIUS_CLIENT_PACKET_DEBUG_POLICY_H
#define RADIUS_CLIENT_PACKET_DEBUG_POLICY_H

/*
 * The diagnostic prefix must never include bytes beyond the received UDP
 * datagram. A zero-length datagram also has no valid first byte to inspect.
 */
static inline int radius_client_packet_debug_length(int datagram_length,
					    int prefix_limit)
{
	if (datagram_length <= 0 || prefix_limit <= 0)
		return 0;
	return datagram_length < prefix_limit ? datagram_length : prefix_limit;
}

#endif
