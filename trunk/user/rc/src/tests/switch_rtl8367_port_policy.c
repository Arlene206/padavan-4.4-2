#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

#include "../switch_rtl8367_port_policy.h"

static const switch_rtl8367_port_entry_t test_ports[] = {
	{0U, "WAN"},
	{2U, "LAN1"},
	{5U, "LAN2"},
	{13U, "CPU WAN"}
};

static void
test_known_port_selectors_resolve_to_their_names(void)
{
	assert(strcmp(switch_rtl8367_find_port_name(0U, test_ports, 4U), "WAN") == 0);
	assert(strcmp(switch_rtl8367_find_port_name(2U, test_ports, 4U), "LAN1") == 0);
	assert(strcmp(switch_rtl8367_find_port_name(5U, test_ports, 4U), "LAN2") == 0);
	assert(strcmp(switch_rtl8367_find_port_name(13U, test_ports, 4U), "CPU WAN") == 0);
}

static void
test_unknown_and_out_of_range_selectors_are_rejected(void)
{
	assert(switch_rtl8367_find_port_name(1U, test_ports, 4U) == NULL);
	assert(switch_rtl8367_find_port_name(3U, test_ports, 4U) == NULL);
	assert(switch_rtl8367_find_port_name(14U, test_ports, 4U) == NULL);
	assert(switch_rtl8367_find_port_name(255U, test_ports, 4U) == NULL);
	assert(switch_rtl8367_find_port_name(UINT_MAX, test_ports, 4U) == NULL);
}

static void
test_empty_maps_fail_closed(void)
{
	assert(switch_rtl8367_find_port_name(0U, NULL, 4U) == NULL);
	assert(switch_rtl8367_find_port_name(0U, test_ports, 0U) == NULL);
}

int
main(void)
{
	test_known_port_selectors_resolve_to_their_names();
	test_unknown_and_out_of_range_selectors_are_rejected();
	test_empty_maps_fail_closed();
	puts("RTL8367 port selector whitelist rejects unmapped IDs: PASS");
	return 0;
}
