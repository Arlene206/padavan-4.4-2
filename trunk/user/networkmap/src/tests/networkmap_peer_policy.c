#include <assert.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>

#include "networkmap_peer_policy.h"

int
main(void)
{
	struct sockaddr_in expected, peer;

	memset(&expected, 0, sizeof(expected));
	expected.sin_family = AF_INET;
	expected.sin_port = htons(9999);
	assert(inet_pton(AF_INET, "192.0.2.10", &expected.sin_addr) == 1);
	peer = expected;

	assert(networkmap_discovery_peer_matches(
		&peer, (socklen_t)sizeof(peer), &expected));

	peer.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	assert(!networkmap_discovery_peer_matches(
		&peer, (socklen_t)sizeof(peer), &expected));
	peer = expected;

	peer.sin_port = htons(10000);
	assert(!networkmap_discovery_peer_matches(
		&peer, (socklen_t)sizeof(peer), &expected));
	peer = expected;

	peer.sin_family = AF_UNSPEC;
	assert(!networkmap_discovery_peer_matches(
		&peer, (socklen_t)sizeof(peer), &expected));
	peer = expected;

	assert(!networkmap_discovery_peer_matches(
		&peer, (socklen_t)(sizeof(peer) - 1U), &expected));
	assert(!networkmap_discovery_peer_matches(
		&peer, (socklen_t)(sizeof(peer) + 1U), &expected));
	assert(!networkmap_discovery_peer_matches(
		NULL, (socklen_t)sizeof(peer), &expected));
	assert(!networkmap_discovery_peer_matches(
		&peer, (socklen_t)sizeof(peer), NULL));

	expected.sin_family = AF_UNSPEC;
	assert(!networkmap_discovery_peer_matches(
		&peer, (socklen_t)sizeof(peer), &expected));

	puts("networkmap UDP discovery peer address/port binding: PASS");
	return 0;
}
