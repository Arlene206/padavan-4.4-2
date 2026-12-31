/* GNU89 regression tests for RTL8367C VLAN mode error handling. */
#include <assert.h>
#include <stdio.h>

#include "rtl8367c_vlan_mode_policy.h"

struct mock_vlan_mode {
    int get_status[2];
    int set_status[2];
    unsigned int get_calls;
    unsigned int set_calls;
    unsigned int get_vids[2];
    unsigned int set_vids[2];
    unsigned int ivl_values[2];
    unsigned int fid_values[2];
};

static int
mock_get_vlan(void *context, unsigned int vid)
{
    struct mock_vlan_mode *mock = (struct mock_vlan_mode *)context;
    unsigned int call = mock->get_calls;

    assert(call < 2U);
    mock->get_vids[call] = vid;
    mock->get_calls++;
    return mock->get_status[call];
}

static int
mock_set_vlan(void *context, unsigned int vid, unsigned int ivl_enable,
              unsigned int fid_msti)
{
    struct mock_vlan_mode *mock = (struct mock_vlan_mode *)context;
    unsigned int call = mock->set_calls;

    assert(call < 2U);
    mock->set_vids[call] = vid;
    mock->ivl_values[call] = ivl_enable;
    mock->fid_values[call] = fid_msti;
    mock->set_calls++;
    return mock->set_status[call];
}

static void
test_ivl_reads_both_entries_before_setting_them(void)
{
    struct mock_vlan_mode mock = {0};

    assert(rtl8367c_vlan_mode_apply(0U, &mock, mock_get_vlan,
               mock_set_vlan, -22) == 0);
    assert(mock.get_calls == 2U && mock.set_calls == 2U);
    assert(mock.get_vids[0] == 1U && mock.get_vids[1] == 2U);
    assert(mock.set_vids[0] == 1U && mock.set_vids[1] == 2U);
    assert(mock.ivl_values[0] == 1U && mock.ivl_values[1] == 1U);
    assert(mock.fid_values[0] == 0U && mock.fid_values[1] == 0U);
}

static void
test_svl_uses_distinct_vlan_two_fid(void)
{
    struct mock_vlan_mode mock = {0};

    assert(rtl8367c_vlan_mode_apply(1U, &mock, mock_get_vlan,
               mock_set_vlan, -22) == 0);
    assert(mock.get_calls == 2U && mock.set_calls == 2U);
    assert(mock.ivl_values[0] == 0U && mock.ivl_values[1] == 0U);
    assert(mock.fid_values[0] == 0U && mock.fid_values[1] == 1U);
}

static void
test_first_get_error_stops_before_second_get_or_any_write(void)
{
    struct mock_vlan_mode mock = {0};
    mock.get_status[0] = -4;

    assert(rtl8367c_vlan_mode_apply(0U, &mock, mock_get_vlan,
               mock_set_vlan, -22) == -4);
    assert(mock.get_calls == 1U && mock.set_calls == 0U);
}

static void
test_second_get_error_stops_before_any_write(void)
{
    struct mock_vlan_mode mock = {0};
    mock.get_status[1] = -5;

    assert(rtl8367c_vlan_mode_apply(1U, &mock, mock_get_vlan,
               mock_set_vlan, -22) == -5);
    assert(mock.get_calls == 2U && mock.set_calls == 0U);
}

static void
test_first_set_error_stops_before_second_write(void)
{
    struct mock_vlan_mode mock = {0};
    mock.set_status[0] = -6;

    assert(rtl8367c_vlan_mode_apply(0U, &mock, mock_get_vlan,
               mock_set_vlan, -22) == -6);
    assert(mock.get_calls == 2U && mock.set_calls == 1U);
}

static void
test_second_set_error_is_returned(void)
{
    struct mock_vlan_mode mock = {0};
    mock.set_status[1] = -7;

    assert(rtl8367c_vlan_mode_apply(1U, &mock, mock_get_vlan,
               mock_set_vlan, -22) == -7);
    assert(mock.get_calls == 2U && mock.set_calls == 2U);
}

static void
test_invalid_mode_and_missing_callbacks_fail_closed(void)
{
    struct mock_vlan_mode mock = {0};

    assert(rtl8367c_vlan_mode_apply(2U, &mock, mock_get_vlan,
               mock_set_vlan, -22) == -22);
    assert(rtl8367c_vlan_mode_apply(0U, &mock, NULL,
               mock_set_vlan, -22) == -22);
    assert(mock.get_calls == 0U && mock.set_calls == 0U);
}

int
main(void)
{
    test_ivl_reads_both_entries_before_setting_them();
    test_svl_uses_distinct_vlan_two_fid();
    test_first_get_error_stops_before_second_get_or_any_write();
    test_second_get_error_stops_before_any_write();
    test_first_set_error_stops_before_second_write();
    test_second_set_error_is_returned();
    test_invalid_mode_and_missing_callbacks_fail_closed();
    puts("RTL8367C VLAN mode status policy: PASS");
    return 0;
}
