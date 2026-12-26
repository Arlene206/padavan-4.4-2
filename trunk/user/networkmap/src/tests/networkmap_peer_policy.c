#include <assert.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>

#include "networkmap_peer_policy.h"


static int
test_discovery_datagram_size_must_fit(void)
{
	assert(networkmap_discovery_datagram_fits(75U, 512U));
	assert(networkmap_discovery_datagram_fits(512U, 512U));
	assert(!networkmap_discovery_datagram_fits(513U, 512U));
	assert(!networkmap_discovery_datagram_fits(65535U, 512U));
	assert(!networkmap_discovery_datagram_fits(0U, 0U));
	assert(!networkmap_discovery_datagram_fits(1U, 0U));
	return 0;
}

static int
test_nbns_reply_must_match_query_transaction_id(void)
{
	unsigned char response_flags[2] = {0x80, 0x00};

	assert(networkmap_nbns_response_header_matches(
		htons(NETWORKMAP_NBNS_QUERY_TRANSACTION_ID),
		response_flags, sizeof(response_flags)));
	assert(!networkmap_nbns_response_header_matches(
		htons(NETWORKMAP_NBNS_QUERY_TRANSACTION_ID + 1U),
		response_flags, sizeof(response_flags)));
	response_flags[0] = 0x70;
	assert(!networkmap_nbns_response_header_matches(
		htons(NETWORKMAP_NBNS_QUERY_TRANSACTION_ID),
		response_flags, sizeof(response_flags)));
	response_flags[0] = 0x80;
	assert(!networkmap_nbns_response_header_matches(
		htons(NETWORKMAP_NBNS_QUERY_TRANSACTION_ID),
		NULL, 0U));
	return 0;
}

static int
test_nbns_reply_requires_complete_declared_name_records(void)
{
	const size_t first_record = 57U;
	const size_t record_size = 18U;

	assert(networkmap_nbns_complete_name_count(75U, first_record, record_size,
						   1U, 4U) == 1U);
	assert(networkmap_nbns_complete_name_count(74U, first_record, record_size,
						   1U, 4U) == 0U);
	assert(networkmap_nbns_complete_name_count(93U, first_record, record_size,
						   2U, 4U) == 2U);
	assert(networkmap_nbns_complete_name_count(92U, first_record, record_size,
						   2U, 4U) == 0U);
	assert(networkmap_nbns_complete_name_count(129U, first_record, record_size,
						   9U, 4U) == 4U);
	assert(networkmap_nbns_complete_name_count(128U, first_record, record_size,
						   9U, 4U) == 0U);
	assert(networkmap_nbns_complete_name_count(56U, first_record, record_size,
						   1U, 4U) == 0U);
	assert(networkmap_nbns_complete_name_count(200U, first_record, record_size,
						   0U, 4U) == 0U);
	assert(networkmap_nbns_complete_name_count(200U, first_record, 0U,
						   1U, 4U) == 0U);
	assert(networkmap_nbns_complete_name_count(200U, first_record, record_size,
						   1U, 0U) == 0U);
	return 0;
}

int
main(void)
{
	struct sockaddr_in expected, peer;
	assert(test_discovery_datagram_size_must_fit() == 0);
	assert(test_nbns_reply_must_match_query_transaction_id() == 0);
	assert(test_nbns_reply_requires_complete_declared_name_records() == 0);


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
	puts("networkmap NBNS query transaction-ID/opcode correlation: PASS");
	puts("networkmap NBNS reply complete-name bounds: PASS");
	return 0;
}
