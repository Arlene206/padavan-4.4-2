#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "wan_ipv4_connectivity_policy.h"
#include "wan_ipv4_endpoint_policy.h"

#define CHECK(condition) do { \
	if (!(condition)) { \
		fprintf(stderr, "FAIL %s:%d: %s\\n", __FILE__, __LINE__, #condition); \
		return 1; \
	} \
} while (0)

static int
test_address_lookup_distinguishes_absent_from_unknown(void)
{
	int available = 9;

	CHECK(wan_ipv4_address_lookup_status(0, 1, &available) == 0);
	CHECK(available == 1);
	CHECK(wan_ipv4_address_lookup_status(0, 0, &available) == 0);
	CHECK(available == 0);

	available = 9;
	CHECK(wan_ipv4_address_lookup_status(EADDRNOTAVAIL, 1,
					     &available) == 0);
	CHECK(available == 0);
	CHECK(wan_ipv4_address_lookup_status(EACCES, 1, &available) == EACCES);
	CHECK(available == 0);
	CHECK(wan_ipv4_address_lookup_status(ENODEV, 1, &available) == ENODEV);
	CHECK(available == 0);
	CHECK(wan_ipv4_address_lookup_status(ENXIO, 1, &available) == ENXIO);
	CHECK(available == 0);
	CHECK(wan_ipv4_address_lookup_status(-1, 1, &available) == EIO);
	CHECK(available == 0);
	CHECK(wan_ipv4_address_lookup_status(0, 2, &available) == EINVAL);
	CHECK(available == 0);
	CHECK(wan_ipv4_address_lookup_status(0, 1, NULL) == EINVAL);
	return 0;
}


static int
test_gateway_lookup_distinguishes_absent_from_read_failure(void)
{
	int available = 9;

	CHECK(wan_ipv4_gateway_lookup_status(0, 1, &available) == 0);
	CHECK(available == 1);
	CHECK(wan_ipv4_gateway_lookup_status(0, 0, &available) == 0);
	CHECK(available == 0);

	available = 9;
	CHECK(wan_ipv4_gateway_lookup_status(EACCES, 1,
					     &available) == EACCES);
	CHECK(available == 0);
	CHECK(wan_ipv4_gateway_lookup_status(-1, 1, &available) == EIO);
	CHECK(available == 0);
	CHECK(wan_ipv4_gateway_lookup_status(0, 2, &available) == EINVAL);
	CHECK(available == 0);
	CHECK(wan_ipv4_gateway_lookup_status(0, 1, NULL) == EINVAL);
	return 0;
}


static int
test_gateway_snapshot_rejects_ambiguous_and_nonunicast_values(void)
{
	CHECK(wan_ipv4_gateway_snapshot_status(NULL) == EINVAL);
	CHECK(wan_ipv4_gateway_snapshot_status("") == 0);
	CHECK(wan_ipv4_gateway_snapshot_status("0.0.0.0") == 0);
	CHECK(wan_ipv4_gateway_snapshot_status("192.0.2.1") == 0);
	CHECK(wan_ipv4_gateway_snapshot_status("10.10.20.1") == 0);

	/* inet_aton() accepts these aliases; route policy must not. */
	CHECK(wan_ipv4_gateway_snapshot_status("192.0.2") == EINVAL);
	CHECK(wan_ipv4_gateway_snapshot_status("0300.0000.0002") == EINVAL);
	CHECK(wan_ipv4_gateway_snapshot_status("0xC0000201") == EINVAL);
	CHECK(wan_ipv4_gateway_snapshot_status("127.0.0.1") == EINVAL);
	CHECK(wan_ipv4_gateway_snapshot_status("224.0.0.1") == EINVAL);
	CHECK(wan_ipv4_gateway_snapshot_status("240.0.0.1") == EINVAL);
	CHECK(wan_ipv4_gateway_snapshot_status("255.255.255.255") == EINVAL);
	CHECK(wan_ipv4_gateway_snapshot_status("not-an-ip") == EINVAL);
	return 0;
}


static int
test_legacy_gateway_cleanup_preserves_old_aliases(void)
{
	/* Teardown must keep accepting historical inet_aton aliases so old routes
	 * can be removed safely after an upgrade to canonical startup validation. */
	CHECK(wan_ipv4_legacy_gateway_snapshot_cleanup_status(NULL) == EINVAL);
	CHECK(wan_ipv4_legacy_gateway_snapshot_cleanup_status("") == 0);
	CHECK(wan_ipv4_legacy_gateway_snapshot_cleanup_status("0.0.0.0") == 0);
	CHECK(wan_ipv4_legacy_gateway_snapshot_cleanup_status("192.0.2.1") == 0);
	CHECK(wan_ipv4_legacy_gateway_snapshot_cleanup_status("192.0.2") == 0);
	CHECK(wan_ipv4_legacy_gateway_snapshot_cleanup_status("0300.0000.0002") == 0);
	CHECK(wan_ipv4_legacy_gateway_snapshot_cleanup_status("0xC0000201") == 0);
	CHECK(wan_ipv4_legacy_gateway_snapshot_cleanup_status("127.1") == EINVAL);
	CHECK(wan_ipv4_legacy_gateway_snapshot_cleanup_status("224.0.0.1") == EINVAL);
	CHECK(wan_ipv4_legacy_gateway_snapshot_cleanup_status("not-an-ip") == EINVAL);
	return 0;
}


static int
test_gateway_route_decision_preserves_classless_direct_default(void)
{
	int required = 7;

	CHECK(wan_ipv4_gateway_route_required_status(NULL, &required) == EINVAL);
	CHECK(required == 0);
	CHECK(wan_ipv4_gateway_route_required_status("", &required) == 0);
	CHECK(required == 0);
	CHECK(wan_ipv4_gateway_route_required_status("0.0.0.0", &required) == 0);
	CHECK(required == 0);
	CHECK(wan_ipv4_gateway_route_required_status("192.0.2.1", &required) == 0);
	CHECK(required == 1);
	CHECK(wan_ipv4_gateway_route_required_status("127.1", &required) == EINVAL);
	CHECK(required == 0);
	CHECK(wan_ipv4_gateway_route_required_status("224.0.0.1", &required) == EINVAL);
	CHECK(required == 0);
	CHECK(wan_ipv4_gateway_route_required_status("192.0.2.999", &required) == EINVAL);
	CHECK(required == 0);
	CHECK(wan_ipv4_gateway_route_required_status("192.0.2.1", NULL) == EINVAL);
	return 0;
}


static int
test_led_state_requires_a_complete_known_snapshot(void)
{
	int state = 7;

	CHECK(wan_ipv4_led_state_status(0, EIO, 2, EACCES, 2,
					&state) == 0);
	CHECK(state == 0);

	state = 7;
	CHECK(wan_ipv4_led_state_status(1, 0, 1, 0, 1,
					&state) == 0);
	CHECK(state == 1);
	CHECK(wan_ipv4_led_state_status(1, 0, 0, EIO, 0,
					&state) == 0);
	CHECK(state == 0);

	state = 7;
	CHECK(wan_ipv4_led_state_status(1, EIO, 0, 0, 0,
					&state) == EIO);
	CHECK(state == 7);
	CHECK(wan_ipv4_led_state_status(1, 0, 1, EACCES, 0,
					&state) == EACCES);
	CHECK(state == 7);
	CHECK(wan_ipv4_led_state_status(1, 0, 2, 0, 1,
					&state) == EINVAL);
	CHECK(state == 7);
	CHECK(wan_ipv4_led_state_status(2, 0, 1, 0, 1,
					&state) == EINVAL);
	CHECK(state == 7);
	CHECK(wan_ipv4_led_state_status(1, 0, 1, 0, 1,
					NULL) == EINVAL);
	return 0;
}




static int
test_ip_interface_source_uses_coherent_modem_and_protocol_state(void)
{
	int source = -1;
	CHECK(wan_ipv4_ip_interface_source_resolve(0, 1, 0, -1, &source) == 0);
	CHECK(source == WAN_IPV4_IP_INTERFACE_CONFIGURED);
	CHECK(wan_ipv4_ip_interface_source_resolve(0, 1, 1, -1, &source) == 0);
	CHECK(source == WAN_IPV4_IP_INTERFACE_CONFIGURED);
	/* Broadband-only lookups ignore modem ownership and use protocol. */
	CHECK(wan_ipv4_ip_interface_source_resolve(1, 1, 1, -1, &source) == 0);
	CHECK(source == WAN_IPV4_IP_INTERFACE_PPP);
	CHECK(wan_ipv4_ip_interface_source_resolve(1, 1, 1, 0, &source) == 0);
	CHECK(source == WAN_IPV4_IP_INTERFACE_CONFIGURED);
	CHECK(wan_ipv4_ip_interface_source_resolve(0, 0, 1, -1, &source) == 0);
	CHECK(source == WAN_IPV4_IP_INTERFACE_PPP);
	CHECK(wan_ipv4_ip_interface_source_resolve(0, 0, 1, 0, &source) == 0);
	CHECK(source == WAN_IPV4_IP_INTERFACE_CONFIGURED);
	CHECK(wan_ipv4_ip_interface_source_resolve(0, 0, 0, -1, &source) == 0);
	CHECK(source == WAN_IPV4_IP_INTERFACE_MANUAL);
	CHECK(wan_ipv4_ip_interface_source_resolve(0, 2, 0, -1, &source) == EINVAL);
	CHECK(wan_ipv4_ip_interface_source_resolve(0, 0, 2, -1, &source) == EINVAL);
	CHECK(wan_ipv4_ip_interface_source_resolve(0, 0, 0, -1, NULL) == EINVAL);
	return 0;
}

int
main(void)
{
	CHECK(test_address_lookup_distinguishes_absent_from_unknown() == 0);
	CHECK(test_gateway_lookup_distinguishes_absent_from_read_failure() == 0);
	CHECK(test_gateway_snapshot_rejects_ambiguous_and_nonunicast_values() == 0);
	CHECK(test_legacy_gateway_cleanup_preserves_old_aliases() == 0);
	CHECK(test_gateway_route_decision_preserves_classless_direct_default() == 0);
	CHECK(test_led_state_requires_a_complete_known_snapshot() == 0);
	CHECK(test_ip_interface_source_uses_coherent_modem_and_protocol_state() == 0);
	puts("WAN IPv4 connectivity status policy: PASS");
	return 0;
}
