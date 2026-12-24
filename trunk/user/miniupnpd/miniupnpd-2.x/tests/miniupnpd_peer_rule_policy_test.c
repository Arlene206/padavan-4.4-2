#include <assert.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>

#include "../miniupnpd_peer_rule_policy.h"

static void
test_exact_snat_peer_candidates(void)
{
	const uint32_t external_address = htonl(0xc6336401U);
	const uint16_t external_port = htons(45000);

	assert(miniupnpd_peer_rule_is_exact_snat(IPPROTO_TCP, 1, IPPROTO_TCP, 1,
		external_address, external_address, external_port, external_port,
		32000, 32000, 443, 443, 0));
	assert(miniupnpd_peer_rule_is_exact_snat(IPPROTO_UDP, 1, IPPROTO_UDP, 1,
		external_address, external_address, external_port, external_port,
		5353, 5353, 5353, 5353, 0));
	assert(!miniupnpd_peer_rule_is_exact_snat(IPPROTO_TCP, 0, IPPROTO_TCP, 1,
		external_address, external_address, external_port, external_port,
		32000, 32000, 443, 443, 0)); /* MASQUERADE */
	assert(!miniupnpd_peer_rule_is_exact_snat(IPPROTO_TCP, 1, IPPROTO_UDP, 1,
		external_address, external_address, external_port, external_port,
		32000, 32000, 443, 443, 0));
	assert(!miniupnpd_peer_rule_is_exact_snat(IPPROTO_TCP, 1, IPPROTO_TCP, 0,
		external_address, external_address, external_port, external_port,
		32000, 32000, 443, 443, 0));
	assert(!miniupnpd_peer_rule_is_exact_snat(IPPROTO_TCP, 1, IPPROTO_TCP, 1,
		external_address, external_address + 1, external_port, external_port,
		32000, 32000, 443, 443, 0));
	assert(!miniupnpd_peer_rule_is_exact_snat(IPPROTO_TCP, 1, IPPROTO_TCP, 1,
		external_address, external_address, external_port, (uint16_t)(external_port + 1),
		32000, 32000, 443, 443, 0));
	assert(!miniupnpd_peer_rule_is_exact_snat(IPPROTO_TCP, 1, IPPROTO_TCP, 1,
		external_address, external_address, external_port, external_port,
		32000, 32001, 443, 443, 0));
	assert(!miniupnpd_peer_rule_is_exact_snat(IPPROTO_TCP, 1, IPPROTO_TCP, 1,
		external_address, external_address, external_port, external_port,
		32000, 32000, 443, 444, 0));
	assert(!miniupnpd_peer_rule_is_exact_snat(IPPROTO_TCP, 1, IPPROTO_TCP, 1,
		external_address, external_address, external_port, external_port,
		32000, 32000, 443, 443, 1));
	assert(!miniupnpd_peer_rule_is_exact_snat(IPPROTO_ICMP, 1, IPPROTO_ICMP, 1,
		external_address, external_address, external_port, external_port,
		0, 0, 0, 0, 0));
}

int
main(void)
{
	struct miniupnpd_peer_rule_key first = {0};
	struct miniupnpd_peer_rule_key second;

	first.eaddr = 0x01020304U;
	first.iaddr = 0x0a000001U;
	first.rhost = 0xc6336401U;
	first.eport = 45000;
	first.iport = 32000;
	first.rport = 443;
	first.proto = IPPROTO_TCP;
	second = first;
	assert(miniupnpd_peer_rule_key_equal(&first, &second));

	second.rhost++;
	assert(!miniupnpd_peer_rule_key_equal(&first, &second));
	second = first;
	second.rport++;
	assert(!miniupnpd_peer_rule_key_equal(&first, &second));
	second = first;
	second.iport++;
	assert(!miniupnpd_peer_rule_key_equal(&first, &second));
	second = first;
	second.eaddr++;
	assert(!miniupnpd_peer_rule_key_equal(&first, &second));
	second = first;
	second.eport++;
	assert(!miniupnpd_peer_rule_key_equal(&first, &second));
	assert(!miniupnpd_peer_rule_key_equal(NULL, &first));
	assert(!miniupnpd_peer_rule_key_equal(&first, NULL));

	test_exact_snat_peer_candidates();
	puts("MiniUPnP PCP PEER full-tuple identity and exact SNAT enumeration policy: PASS");
	return 0;
}
