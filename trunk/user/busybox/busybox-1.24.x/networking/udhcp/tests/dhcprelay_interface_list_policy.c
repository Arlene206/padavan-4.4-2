/* GNU89 regression tests for DHCP relay interface argument validation. */
#include <assert.h>
#include <net/if.h>
#include <stdio.h>

#include "udhcp_relay_interface_list_policy.h"

static void
test_valid_interface_lists(void)
{
	assert(udhcp_relay_interface_list_valid("br0", "eth0", IFNAMSIZ));
	assert(udhcp_relay_interface_list_valid(
		"br0,eth2.2,eth0:1", "eth0:1", IFNAMSIZ));
	assert(udhcp_relay_interface_list_valid("eth0", "br0.100", IFNAMSIZ));
}

static void
test_empty_csv_elements_are_rejected(void)
{
	assert(!udhcp_relay_interface_list_valid("", "eth0", IFNAMSIZ));
	assert(!udhcp_relay_interface_list_valid(",eth0", "br0", IFNAMSIZ));
	assert(!udhcp_relay_interface_list_valid("eth0,", "br0", IFNAMSIZ));
	assert(!udhcp_relay_interface_list_valid("eth0,,eth1", "br0", IFNAMSIZ));
	assert(!udhcp_relay_interface_list_valid("eth0", "", IFNAMSIZ));
}

static void
test_names_that_would_remove_device_binding_are_rejected(void)
{
	assert(!udhcp_relay_interface_list_valid(":1", "eth0", IFNAMSIZ));
	assert(!udhcp_relay_interface_list_valid("eth0,:1", "br0", IFNAMSIZ));
	assert(!udhcp_relay_interface_list_valid("eth0", ":1", IFNAMSIZ));
}

static void
test_overlong_and_missing_arguments_are_rejected(void)
{
	assert(!udhcp_relay_interface_list_valid(
		"1234567890123456", "eth0", IFNAMSIZ));
	assert(!udhcp_relay_interface_list_valid(
		"eth0", "1234567890123456", IFNAMSIZ));
	assert(!udhcp_relay_interface_list_valid("eth0", "br0", 0U));
	assert(!udhcp_relay_interface_list_valid(NULL, "br0", IFNAMSIZ));
	assert(!udhcp_relay_interface_list_valid("eth0", NULL, IFNAMSIZ));
}

int
main(void)
{
	test_valid_interface_lists();
	test_empty_csv_elements_are_rejected();
	test_names_that_would_remove_device_binding_are_rejected();
	test_overlong_and_missing_arguments_are_rejected();
	puts("DHCP relay interface-list fail-closed policy regression: PASS");
	return 0;
}
