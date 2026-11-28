#ifndef NETWORKMAP_PEER_POLICY_H
#define NETWORKMAP_PEER_POLICY_H

#include <netinet/in.h>
#include <sys/socket.h>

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

#endif /* NETWORKMAP_PEER_POLICY_H */
