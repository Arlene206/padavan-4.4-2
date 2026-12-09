#include <assert.h>
#include <signal.h>
#include <string.h>
#include "../dhcp6c_signal_policy.h"
static void test_distinct_signals_are_preserved_and_coalesced(void)
{
	dhcp6c_pending_signals p;
	unsigned int events;
	memset(&p, 0, sizeof(p));
	dhcp6c_signal_record(&p, SIGHUP);
	dhcp6c_signal_record(&p, SIGTERM);
	dhcp6c_signal_record(&p, SIGTERM);
	dhcp6c_signal_record(&p, SIGQUIT);
	events = dhcp6c_signal_take(&p);
	assert(events == (DHCP6C_SIGNAL_RESTART | DHCP6C_SIGNAL_SHUTDOWN));
	assert(dhcp6c_signal_take(&p) == 0U);
}
static void test_signal_after_snapshot_survives_for_next_turn(void)
{
	dhcp6c_pending_signals p;
	unsigned int events;
	memset(&p, 0, sizeof(p));
	dhcp6c_signal_record(&p, SIGHUP);
	events = dhcp6c_signal_take(&p);
	assert(events == DHCP6C_SIGNAL_RESTART);
	dhcp6c_signal_record(&p, SIGTERM);
	assert(dhcp6c_signal_shutdown_pending(&p));
	assert(dhcp6c_signal_take(&p) == DHCP6C_SIGNAL_SHUTDOWN);
}
static void test_failed_mask_restore_can_requeue_snapshot(void)
{
	dhcp6c_pending_signals p;
	unsigned int events;
	memset(&p, 0, sizeof(p));
	dhcp6c_signal_record(&p, SIGHUP);
	events = dhcp6c_signal_take(&p);
	dhcp6c_signal_requeue(&p, events);
	assert(dhcp6c_signal_take(&p) == DHCP6C_SIGNAL_RESTART);
}
static void test_unknown_and_null_signal_inputs_are_ignored(void)
{
	dhcp6c_pending_signals p;
	memset(&p, 0, sizeof(p));
	dhcp6c_signal_record(NULL, SIGHUP);
	dhcp6c_signal_record(&p, SIGUSR1);
	dhcp6c_signal_requeue(NULL, DHCP6C_SIGNAL_SHUTDOWN);
	assert(dhcp6c_signal_take(NULL) == 0U);
	assert(dhcp6c_signal_take(&p) == 0U);
	assert(!dhcp6c_signal_shutdown_pending(NULL));
	assert(!dhcp6c_signal_shutdown_pending(&p));
}
int main(void)
{
	test_distinct_signals_are_preserved_and_coalesced();
	test_signal_after_snapshot_survives_for_next_turn();
	test_failed_mask_restore_can_requeue_snapshot();
	test_unknown_and_null_signal_inputs_are_ignored();
	return 0;
}
