#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "ipv6_restart_policy.h"

static void
check_runtime_type(int restart_status, int previous_type,
		   int configured_type, int expected_type)
{
	int runtime_type = previous_type;

	if (ipv6_restart_should_publish_type(restart_status))
		runtime_type = configured_type;

	assert(runtime_type == expected_type);
}

static void
check_dhcp6c_stop_gate(int stop_status, int expected)
{
	assert(ipv6_restart_may_continue_after_dhcp6c_stop(stop_status) == expected);
}

static void
check_dnsmasq_start_gate(int stop_status, int expected)
{
	assert(ipv6_restart_may_start_dnsmasq_after_stop(stop_status) == expected);
}

int
main(void)
{
	check_runtime_type(0, 0, 1, 1);
	check_runtime_type(0, 1, 0, 0);
	check_runtime_type(EBUSY, 0, 1, 0);
	check_runtime_type(EIO, 1, 0, 1);
	check_runtime_type(-1, 0, 1, 0);
	check_runtime_type(-1, 1, 0, 1);
	check_dhcp6c_stop_gate(0, 1);
	check_dhcp6c_stop_gate(EBUSY, 0);
	check_dhcp6c_stop_gate(EIO, 0);
	check_dhcp6c_stop_gate(-1, 0);
	check_dnsmasq_start_gate(0, 1);
	check_dnsmasq_start_gate(EBUSY, 0);
	check_dnsmasq_start_gate(EIO, 0);
	check_dnsmasq_start_gate(-1, 0);
	puts("IPv6 restart runtime-mode and DHCPv6 stop-failure policy: PASS");
	puts("IPv6 restart runtime-mode, DHCPv6 stop-failure and DNSMasq stop gate policy: PASS");
	return 0;
}
