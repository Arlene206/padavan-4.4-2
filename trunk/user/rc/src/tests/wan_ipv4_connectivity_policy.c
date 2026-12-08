#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "wan_ipv4_connectivity_policy.h"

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


int
main(void)
{
	CHECK(test_address_lookup_distinguishes_absent_from_unknown() == 0);
	CHECK(test_gateway_lookup_distinguishes_absent_from_read_failure() == 0);
	CHECK(test_led_state_requires_a_complete_known_snapshot() == 0);
	puts("WAN IPv4 connectivity status policy: PASS");
	return 0;
}
