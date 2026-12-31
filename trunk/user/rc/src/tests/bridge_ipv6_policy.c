#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "bridge_ipv6_policy.h"

static const char *expected_ifnames[3];
static int expected_enable[3], expected_status[3], expected_count;
static int control_calls, control_mismatch;
static const char *expected_read_ifnames[3];
static int expected_read_value[3], expected_read_status[3], expected_read_count;
static int read_calls, read_mismatch;

static void reset(void)
{
    int i;

    for (i = 0; i < 3; i++) {
        expected_ifnames[i] = NULL;
        expected_enable[i] = 0;
        expected_status[i] = 0;
        expected_read_ifnames[i] = NULL;
        expected_read_value[i] = 0;
        expected_read_status[i] = 0;
    }
    expected_count = 0;
    control_calls = 0;
    control_mismatch = 0;
    expected_read_count = 0;
    read_calls = 0;
    read_mismatch = 0;
}

static void expect_control(int i, const char *name, int enable, int status)
{
    assert(i >= 0 && i < 3);
    expected_ifnames[i] = name;
    expected_enable[i] = enable;
    expected_status[i] = status;
    if (expected_count <= i)
        expected_count = i + 1;
}

static void expect_read(int i, const char *name, int value, int status)
{
    assert(i >= 0 && i < 3);
    expected_read_ifnames[i] = name;
    expected_read_value[i] = value;
    expected_read_status[i] = status;
    if (expected_read_count <= i)
        expected_read_count = i + 1;
}

static int fake_control(const char *name, int enable)
{
    int i = control_calls++;

    if (i >= expected_count || !name ||
        strcmp(name, expected_ifnames[i]) != 0 ||
        enable != expected_enable[i]) {
        control_mismatch = 1;
        return EINVAL;
    }
    return expected_status[i];
}

static int fake_read_state(const char *name, int *disable_ipv6)
{
    int i = read_calls++;

    if (i >= expected_read_count || !name || !disable_ipv6 ||
        strcmp(name, expected_read_ifnames[i]) != 0) {
        read_mismatch = 1;
        return EINVAL;
    }
    if (expected_read_status[i] == 0)
        *disable_ipv6 = expected_read_value[i];
    return expected_read_status[i];
}

static void test_disable_success_order(void)
{
    const char *names[] = { "eth2", "eth2.20" };

    reset();
    expect_control(0, "eth2", 0, 0);
    expect_control(1, "eth2.20", 0, 0);
    assert(bridge_ipv6_disable_interfaces(names, 2, fake_control) == 0);
    assert(control_calls == 2 && !control_mismatch);
}

static void test_disable_stops_at_first_failure(void)
{
    const char *names[] = { "eth2", "eth2.20" };

    reset();
    expect_control(0, "eth2", 0, EACCES);
    expect_control(1, "eth2.20", 0, 0);
    assert(bridge_ipv6_disable_interfaces(names, 2, fake_control) == EACCES);
    assert(control_calls == 1 && !control_mismatch);
}

static void test_disable_validates_all_names_before_writes(void)
{
    const char *names[] = { "eth2", "" };

    reset();
    assert(bridge_ipv6_disable_interfaces(names, 2, fake_control) == EINVAL);
    assert(bridge_ipv6_disable_interfaces(NULL, 1, fake_control) == EINVAL);
    assert(bridge_ipv6_disable_interfaces(names, 1, NULL) == EINVAL);
    assert(control_calls == 0 && !control_mismatch);
}

static void test_snapshot_and_restore_preserve_prior_states(void)
{
    const char *names[] = { "eth2.1", "eth3.1" };
    int previous[2] = { -1, -1 };

    reset();
    expect_read(0, "eth2.1", 0, 0);
    expect_read(1, "eth3.1", 1, 0);
    assert(bridge_ipv6_snapshot_disable_state(
        names, 2, fake_read_state, previous) == 0);
    assert(read_calls == 2 && !read_mismatch);
    assert(previous[0] == 0 && previous[1] == 1);

    reset();
    expect_control(0, "eth2.1", 1, 0);
    expect_control(1, "eth3.1", 0, 0);
    assert(bridge_ipv6_restore_disable_state(
        names, 2, previous, fake_control) == 0);
    assert(control_calls == 2 && !control_mismatch);
}

static void test_snapshot_stops_when_state_read_fails(void)
{
    const char *names[] = { "eth2.1", "eth3.1", "eth4.1" };
    int previous[3] = { -1, -1, -1 };

    reset();
    expect_read(0, "eth2.1", 1, 0);
    expect_read(1, "eth3.1", 0, EACCES);
    expect_read(2, "eth4.1", 1, 0);
    assert(bridge_ipv6_snapshot_disable_state(
        names, 3, fake_read_state, previous) == EACCES);
    assert(read_calls == 2 && !read_mismatch && control_calls == 0);
}

static void test_snapshot_rejects_non_boolean_kernel_value(void)
{
    const char *names[] = { "eth2.1" };
    int previous[1] = { -1 };

    reset();
    expect_read(0, "eth2.1", 2, 0);
    assert(bridge_ipv6_snapshot_disable_state(
        names, 1, fake_read_state, previous) == EINVAL);
    assert(read_calls == 1 && !read_mismatch);
}

static void test_snapshot_validates_all_names_before_reads(void)
{
    const char *names[] = { "eth2.1", "" };
    int previous[2] = { -1, -1 };

    reset();
    assert(bridge_ipv6_snapshot_disable_state(
        names, 2, fake_read_state, previous) == EINVAL);
    assert(bridge_ipv6_snapshot_disable_state(
        names, 1, NULL, previous) == EINVAL);
    assert(read_calls == 0 && !read_mismatch);
}

static void test_restore_stops_at_first_failed_write(void)
{
    const char *names[] = { "eth2.1", "eth3.1" };
    const int previous[] = { 0, 1 };

    reset();
    expect_control(0, "eth2.1", 1, EPERM);
    expect_control(1, "eth3.1", 0, 0);
    assert(bridge_ipv6_restore_disable_state(
        names, 2, previous, fake_control) == EPERM);
    assert(control_calls == 1 && !control_mismatch);
}

static void test_restore_validates_all_states_before_writes(void)
{
    const char *names[] = { "eth2.1", "eth3.1" };
    const int previous[] = { 0, 2 };

    reset();
    assert(bridge_ipv6_restore_disable_state(
        names, 2, previous, fake_control) == EINVAL);
    assert(control_calls == 0 && !control_mismatch);
}

static void test_rollback_restore_mask_restores_all_safe_existing_objects(void)
{
    unsigned int mask;

    mask = bridge_ipv6_rollback_restore_mask(
        1, 1, 1, 0, 1, 0, 1, 0, 1, 1);
    assert(mask == (BRIDGE_IPV6_RESTORE_WAN_MEMBER |
                    BRIDGE_IPV6_RESTORE_BWAN_MEMBER |
                    BRIDGE_IPV6_RESTORE_BRIDGE));
}

static void test_rollback_restore_mask_keeps_ambiguous_members_disabled(void)
{
    unsigned int mask;

    mask = bridge_ipv6_rollback_restore_mask(
        1, 1, 0, 0, 1, 0, 1, 0, 1, 0);
    assert(mask == BRIDGE_IPV6_RESTORE_BWAN_MEMBER);
}

static void test_rollback_restore_mask_skips_removed_vlan_and_new_bridge(void)
{
    unsigned int mask;

    mask = bridge_ipv6_rollback_restore_mask(
        1, 1, 1, 0, 1, 1, 1, 1, 0, 1);
    assert(mask == BRIDGE_IPV6_RESTORE_WAN_MEMBER);
}

static void test_rollback_restore_mask_requires_snapshot_and_disable_attempt(void)
{
    assert(bridge_ipv6_rollback_restore_mask(
        0, 1, 1, 0, 1, 0, 1, 0, 1, 1) == 0);
    assert(bridge_ipv6_rollback_restore_mask(
        1, 0, 1, 0, 1, 0, 0, 0, 1, 1) == 0);
}

static void test_rollback_restore_mask_rejects_invalid_flags(void)
{
    assert(bridge_ipv6_rollback_restore_mask(
        1, 1, 2, 0, 1, 0, 1, 0, 1, 1) == 0);
}

static void test_read_eintr_retry_is_bounded(void)
{
    unsigned int retries = 0;
    unsigned int i;

    for (i = 0; i < BRIDGE_IPV6_READ_EINTR_RETRY_LIMIT; i++)
        assert(bridge_ipv6_read_retry_eintr(EINTR, &retries) == 1);
    assert(retries == BRIDGE_IPV6_READ_EINTR_RETRY_LIMIT);
    assert(bridge_ipv6_read_retry_eintr(EINTR, &retries) == 0);
    assert(retries == BRIDGE_IPV6_READ_EINTR_RETRY_LIMIT);
}

static void test_read_eintr_retry_ignores_other_errors(void)
{
    unsigned int retries = 0;

    assert(bridge_ipv6_read_retry_eintr(EIO, &retries) == 0);
    assert(bridge_ipv6_read_retry_eintr(EAGAIN, &retries) == 0);
    assert(bridge_ipv6_read_retry_eintr(EINTR, NULL) == 0);
    assert(retries == 0);
}

static void test_empty_lists_are_noops(void)
{
    reset();
    assert(bridge_ipv6_disable_interfaces(NULL, 0, NULL) == 0);
    assert(bridge_ipv6_snapshot_disable_state(NULL, 0, NULL, NULL) == 0);
    assert(bridge_ipv6_restore_disable_state(NULL, 0, NULL, NULL) == 0);
    assert(control_calls == 0 && read_calls == 0);
}

int main(void)
{
    test_disable_success_order();
    test_disable_stops_at_first_failure();
    test_disable_validates_all_names_before_writes();
    test_snapshot_and_restore_preserve_prior_states();
    test_snapshot_stops_when_state_read_fails();
    test_snapshot_rejects_non_boolean_kernel_value();
    test_snapshot_validates_all_names_before_reads();
    test_restore_stops_at_first_failed_write();
    test_restore_validates_all_states_before_writes();
    test_rollback_restore_mask_restores_all_safe_existing_objects();
    test_rollback_restore_mask_keeps_ambiguous_members_disabled();
    test_rollback_restore_mask_skips_removed_vlan_and_new_bridge();
    test_rollback_restore_mask_requires_snapshot_and_disable_attempt();
    test_rollback_restore_mask_rejects_invalid_flags();
    test_read_eintr_retry_is_bounded();
    test_read_eintr_retry_ignores_other_errors();
    test_empty_lists_are_noops();
    puts("bridge IPv6 snapshot/disable/restore policy: PASS");
    return 0;
}
