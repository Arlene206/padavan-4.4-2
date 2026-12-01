#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include "watchdog_wireless_state_policy.h"
static void test_snapshot_preserves_cache_on_backend_error(void)
{
	int cached = 1;
	assert(watchdog_wireless_state_snapshot(EIO, 0, &cached) == EIO);
	assert(cached == 1);
	assert(watchdog_wireless_state_snapshot(EACCES, 0, &cached) == EACCES);
	assert(cached == 1);
}
static void test_snapshot_rejects_unknown_values_without_mutating_cache(void)
{
	int cached = 0;
	assert(watchdog_wireless_state_snapshot(0, -1, &cached) == EINVAL);
	assert(cached == 0);
	assert(watchdog_wireless_state_snapshot(0, 2, &cached) == EINVAL);
	assert(cached == 0);
	assert(watchdog_wireless_state_snapshot(0, 1, NULL) == EINVAL);
}
static void test_verified_snapshot_updates_cache(void)
{
	int cached = -1;
	assert(watchdog_wireless_state_snapshot(0, 1, &cached) == 0);
	assert(cached == 1);
	assert(watchdog_wireless_state_snapshot(0, 0, &cached) == 0);
	assert(cached == 0);
}
static void test_notifications_require_known_state_changes(void)
{
	int requested = -1, changed = 0;
	assert(watchdog_wireless_state_change(0, 0, 1, &requested, &changed) == 0);
	assert(requested == 1 && changed == 1);
	assert(watchdog_wireless_state_change(0, 1, 1, &requested, &changed) == 0);
	assert(requested == 1 && changed == 0);
	assert(watchdog_wireless_state_change(0, -1, 0, &requested, &changed) == 0);
	assert(requested == 0 && changed == 1);
}
static void test_failed_guest_snapshot_preserves_cache_and_never_requests_on(void)
{
	int requested = 0, changed = 1;
	assert(watchdog_wireless_state_change(EIO, 0, 1, &requested, &changed) == EIO);
	assert(requested == 0 && changed == 0);
	assert(watchdog_wireless_state_change(EACCES, -1, 1, &requested, &changed) == EACCES);
	assert(requested == -1 && changed == 0);
}
static void test_unknown_guest_value_preserves_cache(void)
{
	int requested = 1, changed = 1;
	assert(watchdog_wireless_state_change(0, 0, -1, &requested, &changed) == EINVAL);
	assert(requested == 0 && changed == 0);
	assert(watchdog_wireless_state_change(0, 1, 2, &requested, &changed) == EINVAL);
	assert(requested == 1 && changed == 0);
}
int main(void)
{
	test_snapshot_preserves_cache_on_backend_error();
	test_snapshot_rejects_unknown_values_without_mutating_cache();
	test_verified_snapshot_updates_cache();
	test_notifications_require_known_state_changes();
	test_failed_guest_snapshot_preserves_cache_and_never_requests_on();
	test_unknown_guest_value_preserves_cache();
	puts("watchdog wireless tri-state cache policy: PASS");
	return 0;
}
