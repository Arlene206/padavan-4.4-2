/* GNU89 regression tests for DHCP server lease deadline boundaries. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "udhcp_lease_expiry_policy.h"

static void
test_deadline_before_now_is_expired(void)
{
    assert(udhcp_lease_expiry_reached(999U, 1000));
}

static void
test_deadline_equal_to_now_is_expired(void)
{
    assert(udhcp_lease_expiry_reached(1000U, 1000));
}

static void
test_future_deadline_remains_active(void)
{
    assert(!udhcp_lease_expiry_reached(1001U, 1000));
}

static void
test_empty_lease_slot_is_reclaimable(void)
{
    assert(udhcp_lease_expiry_reached(0U, 1000));
    assert(udhcp_lease_expiry_reached(0U, 0));
}

static void
test_invalid_or_unrepresentable_clock_fails_closed(void)
{
    assert(!udhcp_lease_expiry_reached(0U, -1));
    assert(!udhcp_lease_expiry_reached(UINT32_MAX, (int64_t)UINT32_MAX + 1));
}

int
main(void)
{
    test_deadline_before_now_is_expired();
    test_deadline_equal_to_now_is_expired();
    test_future_deadline_remains_active();
    test_empty_lease_slot_is_reclaimable();
    test_invalid_or_unrepresentable_clock_fails_closed();
    puts("DHCP lease deadline policy regression: PASS");
    return 0;
}
