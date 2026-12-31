#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <netinet/in.h>

#include "../miniupnpd_redirect_query_policy.h"

static void
test_port_probe_is_three_state(void)
{
	assert(miniupnpd_port_probe_status(-1) == MINIUPNPD_PORT_PROBE_UNKNOWN);
	assert(miniupnpd_port_probe_status(-17) == MINIUPNPD_PORT_PROBE_UNKNOWN);
	assert(miniupnpd_port_probe_status(0) == MINIUPNPD_PORT_PROBE_AVAILABLE);
	assert(miniupnpd_port_probe_status(1) == MINIUPNPD_PORT_PROBE_OCCUPIED);
	assert(miniupnpd_port_probe_status(9) == MINIUPNPD_PORT_PROBE_OCCUPIED);
}

static void
test_lookup_miss_is_distinct_from_backend_failure(void)
{
	assert(!miniupnpd_redirect_query_is_backend_error(0, 0));
	assert(!miniupnpd_redirect_query_is_backend_error(0, EIO));
	assert(miniupnpd_redirect_query_is_backend_error(-1, 0));
	assert(miniupnpd_redirect_query_is_backend_error(-2, 0));
	assert(!miniupnpd_redirect_query_is_backend_error(-1, ENOENT));
	assert(miniupnpd_redirect_query_is_backend_error(-1, EIO));
	assert(miniupnpd_redirect_query_is_backend_error(-1, EACCES));
	assert(!miniupnpd_redirect_query_is_backend_error(1, EIO));
}

static void
test_natpmp_redirect_retry_classification(void)
{
	assert(miniupnpd_natpmp_redirect_result_is_retryable(-2));
	assert(miniupnpd_natpmp_redirect_result_is_retryable(-4));
	assert(!miniupnpd_natpmp_redirect_result_is_retryable(-1));
	assert(!miniupnpd_natpmp_redirect_result_is_retryable(-3));
	assert(!miniupnpd_natpmp_redirect_result_is_retryable(0));
	assert(!miniupnpd_natpmp_redirect_result_is_retryable(1));
}

static void
test_natpmp_delete_scope_matches_opcode_and_internal_port(void)
{
	/* A zero internal port deletes only the opcode's protocol. */
	assert(miniupnpd_natpmp_delete_mapping_matches(
		IPPROTO_UDP, 53, IPPROTO_UDP, 0));
	assert(miniupnpd_natpmp_delete_mapping_matches(
		IPPROTO_UDP, 65535, IPPROTO_UDP, 0));
	assert(!miniupnpd_natpmp_delete_mapping_matches(
		IPPROTO_TCP, 53, IPPROTO_UDP, 0));
	assert(miniupnpd_natpmp_delete_mapping_matches(
		IPPROTO_TCP, 443, IPPROTO_TCP, 0));
	assert(!miniupnpd_natpmp_delete_mapping_matches(
		IPPROTO_UDP, 443, IPPROTO_TCP, 0));

	/* A nonzero internal port narrows deletion to the exact protocol/port. */
	assert(miniupnpd_natpmp_delete_mapping_matches(
		IPPROTO_TCP, 443, IPPROTO_TCP, 443));
	assert(!miniupnpd_natpmp_delete_mapping_matches(
		IPPROTO_TCP, 8443, IPPROTO_TCP, 443));
	assert(!miniupnpd_natpmp_delete_mapping_matches(
		IPPROTO_UDP, 443, IPPROTO_TCP, 443));
}

static void
test_natpmp_delete_ownership_classification(void)
{
	assert(miniupnpd_natpmp_delete_mapping_is_owned(1, 1));
	assert(!miniupnpd_natpmp_delete_mapping_is_owned(1, 0));
	assert(!miniupnpd_natpmp_delete_mapping_is_owned(0, 1));
	assert(!miniupnpd_natpmp_delete_mapping_is_owned(0, 0));
}

static void
test_natpmp_optional_description_is_safe(void)
{
	assert(miniupnpd_natpmp_description_is_owned("NAT-PMP"));
	assert(miniupnpd_natpmp_description_is_owned("NAT-PMP 123 tcp"));
	assert(!miniupnpd_natpmp_description_is_owned("UPnP"));
	assert(!miniupnpd_natpmp_description_is_owned(""));
	assert(!miniupnpd_natpmp_description_is_owned(NULL));
}



static void
test_natpmp_failed_response_clears_unassigned_fields(void)
{
	unsigned short external_port;
	unsigned int lifetime;

	external_port = 42000;
	lifetime = 3600;
	miniupnpd_natpmp_clear_failed_mapping_fields(0, &external_port, &lifetime);
	assert(external_port == 42000);
	assert(lifetime == 3600);

	external_port = 42000;
	lifetime = 3600;
	miniupnpd_natpmp_clear_failed_mapping_fields(2, &external_port, &lifetime);
	assert(external_port == 0);
	assert(lifetime == 0);

	external_port = 32000;
	lifetime = 1800;
	miniupnpd_natpmp_clear_failed_mapping_fields(3, &external_port, &lifetime);
	assert(external_port == 0);
	assert(lifetime == 0);

	external_port = 32000;
	lifetime = 1800;
	miniupnpd_natpmp_clear_failed_mapping_fields(4, &external_port, &lifetime);
	assert(external_port == 0);
	assert(lifetime == 0);

	lifetime = 1800;
	miniupnpd_natpmp_clear_failed_mapping_fields(3, NULL, &lifetime);
	assert(lifetime == 0);
	external_port = 32000;
	miniupnpd_natpmp_clear_failed_mapping_fields(3, &external_port, NULL);
	assert(external_port == 0);
}

static void
test_natpmp_existing_mapping_retry_identity(void)
{
	/* A lost-ACK retry can change the suggestion, not the internal endpoint. */
	assert(miniupnpd_natpmp_existing_mapping_matches(
		"192.0.2.10", "192.0.2.10", IPPROTO_TCP, 443,
		IPPROTO_TCP, 443, ""));
	assert(miniupnpd_natpmp_existing_mapping_matches(
		"192.0.2.10", "192.0.2.10", IPPROTO_UDP, 53,
		IPPROTO_UDP, 53, "0.0.0.0"));
	assert(miniupnpd_natpmp_existing_mapping_matches(
		"192.0.2.10", "192.0.2.10", IPPROTO_TCP, 443,
		IPPROTO_TCP, 443, "*"));
	assert(!miniupnpd_natpmp_existing_mapping_matches(
		"192.0.2.10", "192.0.2.11", IPPROTO_TCP, 443,
		IPPROTO_TCP, 443, ""));
	assert(!miniupnpd_natpmp_existing_mapping_matches(
		"192.0.2.10", "192.0.2.10", IPPROTO_UDP, 443,
		IPPROTO_TCP, 443, ""));
	assert(!miniupnpd_natpmp_existing_mapping_matches(
		"192.0.2.10", "192.0.2.10", IPPROTO_TCP, 8443,
		IPPROTO_TCP, 443, ""));
	assert(!miniupnpd_natpmp_existing_mapping_matches(
		"192.0.2.10", "192.0.2.10", IPPROTO_TCP, 443,
		IPPROTO_TCP, 443, "198.51.100.9"));
	assert(!miniupnpd_natpmp_existing_mapping_matches(
		NULL, "192.0.2.10", IPPROTO_TCP, 443,
		IPPROTO_TCP, 443, ""));
	assert(!miniupnpd_natpmp_existing_mapping_matches(
		"192.0.2.10", NULL, IPPROTO_TCP, 443,
		IPPROTO_TCP, 443, ""));
}

static void
test_natpmp_delete_plan_grows_and_preserves_order(void)
{
	struct miniupnpd_natpmp_delete_plan plan;
	size_t i;

	miniupnpd_natpmp_delete_plan_init(&plan);
	for (i = 0; i < 10; i++)
		assert(miniupnpd_natpmp_delete_plan_append(
			&plan, (unsigned short)(4000 + i),
			(i & 1) ? IPPROTO_TCP : IPPROTO_UDP) == 0);
	assert(plan.count == 10);
	assert(plan.capacity >= plan.count);
	for (i = 0; i < 10; i++) {
		assert(plan.entries[i].eport == (unsigned short)(4000 + i));
		assert(plan.entries[i].proto == ((i & 1) ? IPPROTO_TCP : IPPROTO_UDP));
	}
	miniupnpd_natpmp_delete_plan_reset(&plan);
	assert(plan.entries == NULL && plan.count == 0 && plan.capacity == 0);
}

struct natpmp_delete_executor_test_state
{
	size_t calls;
};

static int
natpmp_delete_executor_test_callback(void *context,
                                     unsigned short eport, int proto)
{
	struct natpmp_delete_executor_test_state *state =
		(struct natpmp_delete_executor_test_state *)context;

	state->calls++;
	if (eport == 5000) {
		errno = EACCES;
		return -1;
	}
	if (eport == 5002) {
		errno = EBUSY;
		return -1;
	}
	assert(proto == IPPROTO_TCP || proto == IPPROTO_UDP);
	return 0;
}

static void
test_natpmp_delete_plan_attempts_every_mapping_after_failures(void)
{
	struct miniupnpd_natpmp_delete_plan plan;
	struct natpmp_delete_executor_test_state state;
	size_t failure_count = 0;

	miniupnpd_natpmp_delete_plan_init(&plan);
	state.calls = 0;
	assert(miniupnpd_natpmp_delete_plan_append(
		&plan, 5000, IPPROTO_UDP) == 0);
	assert(miniupnpd_natpmp_delete_plan_append(
		&plan, 5001, IPPROTO_TCP) == 0);
	assert(miniupnpd_natpmp_delete_plan_append(
		&plan, 5002, IPPROTO_UDP) == 0);

	errno = 0;
	assert(miniupnpd_natpmp_delete_plan_apply(
		&plan, natpmp_delete_executor_test_callback,
		&state, &failure_count) < 0);
	assert(state.calls == 3);
	assert(failure_count == 2);
	assert(errno == EACCES); /* retain the first failure */
	miniupnpd_natpmp_delete_plan_reset(&plan);
}

static void
test_natpmp_delete_plan_rejects_capacity_overflow(void)
{
	struct miniupnpd_natpmp_delete_plan plan;

	miniupnpd_natpmp_delete_plan_init(&plan);
	plan.capacity = (size_t)-1 / sizeof(*plan.entries);
	plan.count = plan.capacity;
	errno = 0;
	assert(miniupnpd_natpmp_delete_plan_append(&plan, 1234, IPPROTO_TCP) < 0);
	assert(errno == ENOMEM);
	miniupnpd_natpmp_delete_plan_reset(&plan);
}

int
main(void)
{
	test_port_probe_is_three_state();
	test_lookup_miss_is_distinct_from_backend_failure();
	test_natpmp_redirect_retry_classification();
	test_natpmp_delete_scope_matches_opcode_and_internal_port();
	test_natpmp_delete_ownership_classification();
	test_natpmp_optional_description_is_safe();
	test_natpmp_failed_response_clears_unassigned_fields();
	test_natpmp_existing_mapping_retry_identity();
	test_natpmp_delete_plan_grows_and_preserves_order();
	test_natpmp_delete_plan_attempts_every_mapping_after_failures();
	test_natpmp_delete_plan_rejects_capacity_overflow();
	puts("MiniUPnP redirect query and staged NAT-PMP delete policy: PASS");
	return 0;
}
