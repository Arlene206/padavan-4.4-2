#include <assert.h>
#include <stdio.h>
#include "../radius_client_response_policy.h"

enum test_radius_rx_result {
	TEST_RADIUS_RX_PROCESSED = 0,
	TEST_RADIUS_RX_QUEUED,
	TEST_RADIUS_RX_UNKNOWN
};

int
main(void)
{
	assert(radius_client_response_should_ack(
		TEST_RADIUS_RX_PROCESSED, TEST_RADIUS_RX_PROCESSED,
		TEST_RADIUS_RX_QUEUED));
	assert(radius_client_response_should_ack(
		TEST_RADIUS_RX_QUEUED, TEST_RADIUS_RX_PROCESSED,
		TEST_RADIUS_RX_QUEUED));
	assert(!radius_client_response_should_ack(
		TEST_RADIUS_RX_UNKNOWN, TEST_RADIUS_RX_PROCESSED,
		TEST_RADIUS_RX_QUEUED));
	assert(!radius_client_response_should_ack(
		-1, TEST_RADIUS_RX_PROCESSED, TEST_RADIUS_RX_QUEUED));

	puts("802.1x RADIUS response ACK policy: PASS");
	return 0;
}
