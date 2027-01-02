#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "ipv6_restart_policy.h"
#include "service_start_status.h"

static int forwarding_disable_result;
static int forwarding_disable_calls;

static int
fake_disable_global_forwarding(void *context)
{
	int *calls = (int *)context;

	++*calls;
	return forwarding_disable_result;
}

static int snapshot_result, flush_result;
static int snapshot_calls, flush_calls, action_order;

static int
fake_prepare_lan_snapshot(void)
{
	assert(action_order == 0);
	action_order = 1;
	++snapshot_calls;
	return snapshot_result;
}

static int
fake_clear_global_addresses(void)
{
	assert(action_order == 1);
	action_order = 2;
	++flush_calls;
	return flush_result;
}

static void
reset_lan_flush_case(int snapshot_status, int flush_status)
{
	snapshot_result = snapshot_status;
	flush_result = flush_status;
	snapshot_calls = 0;
	flush_calls = 0;
	action_order = 0;
}

static void
test_lan_snapshot_failure_prevents_global_address_flush(void)
{
	int clear_status = EBUSY;

	reset_lan_flush_case(EIO, EACCES);
	assert(ipv6_restart_prepare_lan_address_flush(
		fake_prepare_lan_snapshot, fake_clear_global_addresses,
		&clear_status) == EIO);
	assert(clear_status == 0);
	assert(snapshot_calls == 1 && flush_calls == 0);
	assert(action_order == 1);
}

static void
test_lan_snapshot_precedes_flush_and_flush_error_is_separate(void)
{
	int clear_status = 0;

	reset_lan_flush_case(0, EBUSY);
	assert(ipv6_restart_prepare_lan_address_flush(
		fake_prepare_lan_snapshot, fake_clear_global_addresses,
		&clear_status) == 0);
	assert(clear_status == EBUSY);
	assert(snapshot_calls == 1 && flush_calls == 1);
	assert(action_order == 2);
}

static void
test_lan_snapshot_flush_gate_rejects_missing_callbacks(void)
{
	int clear_status = EIO;

	reset_lan_flush_case(0, 0);
	assert(ipv6_restart_prepare_lan_address_flush(
		NULL, fake_clear_global_addresses, &clear_status) == EINVAL);
	assert(snapshot_calls == 0 && flush_calls == 0);
	assert(ipv6_restart_prepare_lan_address_flush(
		fake_prepare_lan_snapshot, NULL, &clear_status) == EINVAL);
	assert(snapshot_calls == 0 && flush_calls == 0);
	assert(ipv6_restart_prepare_lan_address_flush(
		fake_prepare_lan_snapshot, fake_clear_global_addresses, NULL) == EINVAL);
	assert(snapshot_calls == 0 && flush_calls == 0);
	assert(clear_status == EIO);
}

static void
test_ap_restart_disables_forwarding_before_other_work(void)
{
	int calls = 0;

	forwarding_disable_result = 0;
	assert(ipv6_restart_ensure_forwarding_containment(
		1, fake_disable_global_forwarding, &calls) == 0);
	assert(calls == 0);

	assert(ipv6_restart_ensure_forwarding_containment(
		0, fake_disable_global_forwarding, &calls) == 0);
	assert(calls == 1);

	forwarding_disable_result = EIO;
	assert(ipv6_restart_ensure_forwarding_containment(
		0, fake_disable_global_forwarding, &calls) == EIO);
	assert(calls == 2);

	assert(ipv6_restart_ensure_forwarding_containment(
		0, NULL, &calls) == EINVAL);
	assert(ipv6_restart_ensure_forwarding_containment(
		2, fake_disable_global_forwarding, &calls) == EINVAL);
	assert(calls == 2);
}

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


static void
test_ipv6_restart_first_failure_errno_survives_later_operations(void)
{
	int first_status = 0, first_errno = 0;
	int operation_status;

	/* A daemon wrapper can return -1 with a useful errno side channel. */
	errno = 0;
	operation_status = -1;
	errno = ENOSPC;
	rc_service_start_record_first_failure(
		&first_status, &first_errno, operation_status, errno);
	assert(first_status == -1);
	assert(first_errno == ENOSPC);

	/* Simulate logmessage() and a later operation clobbering errno. */
	errno = EBADF;
	operation_status = EIO;
	rc_service_start_record_first_failure(
		&first_status, &first_errno, operation_status, errno);
	assert(first_status == -1);
	assert(first_errno == ENOSPC);

	rc_service_lifecycle_restore_errno(first_errno);
	assert(errno == ENOSPC);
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
	test_ap_restart_disables_forwarding_before_other_work();
	test_ipv6_restart_first_failure_errno_survives_later_operations();
	test_lan_snapshot_failure_prevents_global_address_flush();
	test_lan_snapshot_precedes_flush_and_flush_error_is_separate();
	test_lan_snapshot_flush_gate_rejects_missing_callbacks();
	puts("IPv6 AP restart disables forwarding before teardown: PASS");
	puts("IPv6 restart first-failure errno policy: PASS");
	puts("IPv6 LAN snapshot-before-global-flush policy: PASS");
	puts("IPv6 restart runtime-mode and DHCPv6 stop-failure policy: PASS");
	puts("IPv6 restart runtime-mode, DHCPv6 stop-failure and DNSMasq stop gate policy: PASS");
	return 0;
}
