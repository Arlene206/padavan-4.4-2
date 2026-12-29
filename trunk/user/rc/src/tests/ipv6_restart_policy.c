#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "ipv6_restart_policy.h"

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
	test_lan_snapshot_failure_prevents_global_address_flush();
	test_lan_snapshot_precedes_flush_and_flush_error_is_separate();
	test_lan_snapshot_flush_gate_rejects_missing_callbacks();
	puts("IPv6 LAN snapshot-before-global-flush policy: PASS");
	puts("IPv6 restart runtime-mode and DHCPv6 stop-failure policy: PASS");
	puts("IPv6 restart runtime-mode, DHCPv6 stop-failure and DNSMasq stop gate policy: PASS");
	return 0;
}
