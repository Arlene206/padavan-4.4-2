#include <assert.h>
#include <stdio.h>

#include "../miniupnpd_peer_rule_policy.h"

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
	first.proto = 6;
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
	puts("MiniUPnP PCP PEER full-tuple identity policy: PASS");
	return 0;
}
