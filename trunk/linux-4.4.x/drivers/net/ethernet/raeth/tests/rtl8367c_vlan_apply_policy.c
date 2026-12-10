/* GNU89 regression tests for RTL8367C VLAN ioctl status propagation. */
#include <assert.h>
#include <stdio.h>

#include "rtl8367c_vlan_apply_policy.h"

struct mock_vlan {
    int clear_status;
    int pvid_status[7];
    int publish_status;
    unsigned int clear_calls;
    unsigned int pvid_calls;
    unsigned int publish_calls;
    unsigned int ports[7];
};

static int
mock_clear(void *context, unsigned int vid)
{
    struct mock_vlan *mock = (struct mock_vlan *)context;

    assert(vid == 37U);
    mock->clear_calls++;
    return mock->clear_status;
}

static int
mock_set_pvid(void *context, unsigned int port, unsigned int vid)
{
    struct mock_vlan *mock = (struct mock_vlan *)context;
    unsigned int call = mock->pvid_calls;

    assert(vid == 37U);
    assert(call < 7U);
    mock->ports[call] = port;
    mock->pvid_calls++;
    return mock->pvid_status[call];
}

static int
mock_publish(void *context, unsigned int vid)
{
    struct mock_vlan *mock = (struct mock_vlan *)context;

    assert(vid == 37U);
    mock->publish_calls++;
    return mock->publish_status;
}

static void
test_success_maps_logical_wan_lan_ports_and_publishes(void)
{
    struct mock_vlan mock = {{0}};
    unsigned int mask = (1U << 0) | (1U << 5) | (1U << 6);

    assert(rtl8367c_vlan_apply_status(37U, mask, 5U, &mock,
               mock_clear, mock_set_pvid, mock_publish) == 0);
    assert(mock.clear_calls == 1U);
    assert(mock.pvid_calls == 3U);
    assert(mock.ports[0] == 0U);
    assert(mock.ports[1] == 5U);
    assert(mock.ports[2] == 6U);
    assert(mock.publish_calls == 1U);
}

static void
test_clear_error_stops_before_pvid_or_publish(void)
{
    struct mock_vlan mock = {{0}};
    mock.clear_status = -4;

    assert(rtl8367c_vlan_apply_status(37U, 0x7fU, 5U, &mock,
               mock_clear, mock_set_pvid, mock_publish) == -4);
    assert(mock.clear_calls == 1U);
    assert(mock.pvid_calls == 0U);
    assert(mock.publish_calls == 0U);
}

static void
test_pvid_error_stops_remaining_ports_and_publish(void)
{
    struct mock_vlan mock = {{0}};
    mock.pvid_status[1] = -5;

    assert(rtl8367c_vlan_apply_status(37U, 0x07U, 5U, &mock,
               mock_clear, mock_set_pvid, mock_publish) == -5);
    assert(mock.clear_calls == 1U);
    assert(mock.pvid_calls == 2U);
    assert(mock.publish_calls == 0U);
}

static void
test_publish_error_is_returned(void)
{
    struct mock_vlan mock = {{0}};
    mock.publish_status = -6;

    assert(rtl8367c_vlan_apply_status(37U, 0U, 5U, &mock,
               mock_clear, mock_set_pvid, mock_publish) == -6);
    assert(mock.clear_calls == 1U);
    assert(mock.pvid_calls == 0U);
    assert(mock.publish_calls == 1U);
}

static void
test_missing_callback_fails_closed(void)
{
    struct mock_vlan mock = {{0}};

    assert(rtl8367c_vlan_apply_status(37U, 1U, 5U, &mock,
               mock_clear, NULL, mock_publish) == -1);
    assert(mock.clear_calls == 0U);
}

int
main(void)
{
    test_success_maps_logical_wan_lan_ports_and_publishes();
    test_clear_error_stops_before_pvid_or_publish();
    test_pvid_error_stops_remaining_ports_and_publish();
    test_publish_error_is_returned();
    test_missing_callback_fails_closed();
    puts("RTL8367C VLAN apply status policy: PASS");
    return 0;
}
