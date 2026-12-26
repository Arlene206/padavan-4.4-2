#include <assert.h>
#include <stdio.h>

#include "udhcpc_listener_refresh_policy.h"

static void test_no_listener_does_not_reopen(void)
{
	assert(!udhcpc_listener_refresh_required(0, 0, 2, 7));
	assert(!udhcpc_listener_refresh_required(0, 0, 7, 2));
	assert(!udhcpc_listener_refresh_required(0, 0, 0, 7));
}

static void test_active_listener_reopens_when_interface_identity_changes(void)
{
	/* RAW and KERNEL modes both bind a socket to the selected interface. */
	assert(udhcpc_listener_refresh_required(1, 0, 2, 7));
	assert(udhcpc_listener_refresh_required(2, 0, 2, 7));
	assert(udhcpc_listener_refresh_required(1, 0, 7, 2));
}

static void test_stable_interface_does_not_reopen(void)
{
	assert(!udhcpc_listener_refresh_required(1, 0, 7, 7));
	assert(!udhcpc_listener_refresh_required(2, 0, 7, 7));
	assert(!udhcpc_listener_refresh_required(0, 0, 7, 7));
}

static void test_mode_comparison_is_explicit(void)
{
	assert(!udhcpc_listener_refresh_required(3, 3, 1, 2));
	assert(udhcpc_listener_refresh_required(3, 0, 1, 2));
}

int main(void)
{
	test_no_listener_does_not_reopen();
	test_active_listener_reopens_when_interface_identity_changes();
	test_stable_interface_does_not_reopen();
	test_mode_comparison_is_explicit();
	puts("udhcpc interface-index listener refresh policy: PASS");
	return 0;
}
