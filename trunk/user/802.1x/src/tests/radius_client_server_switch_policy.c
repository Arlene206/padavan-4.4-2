#include <assert.h>
#include <stdio.h>
#include "../radius_client_server_switch_policy.h"

struct hostapd_radius_server {
	int marker;
};

static void
test_per_bss_server_queue_action(void)
{
	assert(radius_client_server_queue_action(
		2, 1, 1, 1) == RADIUS_CLIENT_SERVER_QUEUE_KEEP);
	assert(radius_client_server_queue_action(
		2, 1, 1, 0) == RADIUS_CLIENT_SERVER_QUEUE_KEEP);
	assert(radius_client_server_queue_action(
		1, 1, 1, 1) == RADIUS_CLIENT_SERVER_QUEUE_DROP);
	assert(radius_client_server_queue_action(
		1, 1, 1, 0) == RADIUS_CLIENT_SERVER_QUEUE_RESET_RETRY);

	/* Non-MULTIPLE_RADIUS builds have one shared server queue. */
	assert(radius_client_server_queue_action(
		0, 3, 0, 1) == RADIUS_CLIENT_SERVER_QUEUE_DROP);
	assert(radius_client_server_queue_action(
		4, 3, 0, 0) == RADIUS_CLIENT_SERVER_QUEUE_RESET_RETRY);
	assert(radius_client_server_queue_action(
		0, 0, 2, 0) == RADIUS_CLIENT_SERVER_QUEUE_INVALID);
	assert(radius_client_server_queue_action(
		0, 0, 1, -1) == RADIUS_CLIENT_SERVER_QUEUE_INVALID);
}

static void
test_retry_deadline_starts_at_server_switch(void)
{
	assert(radius_client_server_queue_retry_deadline(
		(time_t)100, 1) == (time_t)101);
}

int
main(void)
{
	struct hostapd_radius_server primary, backup;

	assert(radius_client_server_after_connect(&backup, &primary, 0) == &primary);
	assert(radius_client_server_after_connect(&backup, &primary, -1) == &backup);
	assert(radius_client_server_after_connect(NULL, &primary, -1) == NULL);
	assert(radius_client_server_after_connect(&backup, NULL, 0) == NULL);

	test_per_bss_server_queue_action();
	test_retry_deadline_starts_at_server_switch();
	puts("802.1x RADIUS failover commit and per-BSS queue policy: PASS");
	return 0;
}
