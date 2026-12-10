/* GNU89 regression tests for partial RTL8367C PHY-enable failures. */
#include <assert.h>
#include <stdio.h>

#include "rtl8367c_phy_power_policy.h"

struct mock_power {
    int results[2];
    int calls;
    int requested[2];
};

static int
mock_set_power(void *context, int power_on)
{
    struct mock_power *mock = (struct mock_power *)context;
    int call = mock->calls;

    assert(call < 2);
    mock->requested[call] = power_on;
    mock->calls++;
    return mock->results[call];
}

static void
test_success_does_not_issue_unnecessary_power_off(void)
{
    struct mock_power mock = {{0, 0}, 0, {0, 0}};
    int rollback_status = 99;

    assert(rtl8367c_phy_power_enable_with_rollback(
               mock_set_power, &mock, &rollback_status) == 0);
    assert(mock.calls == 1);
    assert(mock.requested[0] == 1);
    assert(rollback_status == 0);
}

static void
test_enable_failure_retries_power_off_and_preserves_primary_error(void)
{
    struct mock_power mock = {{7, 0}, 0, {0, 0}};
    int rollback_status = 99;

    assert(rtl8367c_phy_power_enable_with_rollback(
               mock_set_power, &mock, &rollback_status) == 7);
    assert(mock.calls == 2);
    assert(mock.requested[0] == 1);
    assert(mock.requested[1] == 0);
    assert(rollback_status == 0);
}

static void
test_quiesce_failure_is_reported_without_masking_enable_error(void)
{
    struct mock_power mock = {{7, 9}, 0, {0, 0}};
    int rollback_status = 0;

    assert(rtl8367c_phy_power_enable_with_rollback(
               mock_set_power, &mock, &rollback_status) == 7);
    assert(mock.calls == 2);
    assert(mock.requested[0] == 1);
    assert(mock.requested[1] == 0);
    assert(rollback_status == 9);
}

static void
test_missing_callback_fails_closed(void)
{
    int rollback_status = 99;

    assert(rtl8367c_phy_power_enable_with_rollback(
               NULL, NULL, &rollback_status) == -1);
    assert(rollback_status == 0);
}

int
main(void)
{
    test_success_does_not_issue_unnecessary_power_off();
    test_enable_failure_retries_power_off_and_preserves_primary_error();
    test_quiesce_failure_is_reported_without_masking_enable_error();
    test_missing_callback_fails_closed();
    puts("RTL8367C PHY power failure recovery policy: PASS");
    return 0;
}
