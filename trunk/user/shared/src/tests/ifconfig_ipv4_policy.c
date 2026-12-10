#include <assert.h>
#include <stdio.h>

#include "ifconfig_ipv4_policy.h"

int
main(void)
{
	assert(net_ifconfig_ipv4_input_validate(NULL) == 0);
	assert(net_ifconfig_ipv4_input_validate("") == 0);
	assert(net_ifconfig_ipv4_input_validate("0.0.0.0") == 0);
	assert(net_ifconfig_ipv4_input_validate("192.0.2.1") == 0);
	assert(net_ifconfig_ipv4_input_validate("255.255.255.255") == 0);

	assert(net_ifconfig_ipv4_input_validate("192.0.2.999") == EINVAL);
	assert(net_ifconfig_ipv4_input_validate("256.1.2.3") == EINVAL);
	assert(net_ifconfig_ipv4_input_validate("not-an-ipv4-address") == EINVAL);
	assert(net_ifconfig_ipv4_input_validate("192.0.2") == 0);

	puts("ifconfig IPv4 input validation: PASS");
	return 0;
}
