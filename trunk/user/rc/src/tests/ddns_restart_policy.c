#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "ddns_restart_policy.h"
#include "rc_notify_batch_policy.h"

static int start_calls;
static int stop_calls;
static int start_status;
static int stop_status;
static int start_clear_cache;

static int
mock_start(int clear_cache)
{
    start_calls++;
    start_clear_cache = clear_cache;
    return start_status;
}

static int
mock_stop(void)
{
    stop_calls++;
    return stop_status;
}

static void
reset_case(int start_rc, int stop_rc)
{
    start_calls = 0;
    stop_calls = 0;
    start_status = start_rc;
    stop_status = stop_rc;
    start_clear_cache = -1;
}

static void
test_enabled_router_uses_one_start_transaction(void)
{
    reset_case(0, 0);
    assert(rc_ddns_restart_run(0, 1, mock_start, mock_stop) == 0);
    assert(start_calls == 1 && stop_calls == 0);
    assert(start_clear_cache == 1);
    assert(rc_notify_merge_action_result(0, 0) == 0);
}

static void
test_enabled_router_propagates_start_failure(void)
{
    reset_case(EIO, 0);
    assert(rc_ddns_restart_run(0, 1, mock_start, mock_stop) == EIO);
    assert(start_calls == 1 && stop_calls == 0);
    assert(start_clear_cache == 1);
    assert(rc_notify_merge_action_result(0, start_status) == -1);
}

static void
test_disabled_ddns_stops_without_starting(void)
{
    reset_case(0, 0);
    assert(rc_ddns_restart_run(0, 0, mock_start, mock_stop) == 0);
    assert(start_calls == 0 && stop_calls == 1);
    assert(start_clear_cache == -1);
}

static void
test_disabled_ddns_propagates_stop_failure(void)
{
    reset_case(0, EBUSY);
    assert(rc_ddns_restart_run(0, 0, mock_start, mock_stop) == EBUSY);
    assert(start_calls == 0 && stop_calls == 1);
    assert(rc_notify_merge_action_result(0, stop_status) == -1);
}

static void
test_ap_mode_stops_even_when_ddns_is_enabled(void)
{
    reset_case(0, 0);
    assert(rc_ddns_restart_run(1, 1, mock_start, mock_stop) == 0);
    assert(start_calls == 0 && stop_calls == 1);
}

static void
test_ap_mode_propagates_stop_failure(void)
{
    reset_case(0, EIO);
    assert(rc_ddns_restart_run(1, 1, mock_start, mock_stop) == EIO);
    assert(start_calls == 0 && stop_calls == 1);
    assert(rc_notify_merge_action_result(0, stop_status) == -1);
}

static void
test_invalid_callbacks_fail_without_side_effects(void)
{
    reset_case(0, 0);
    assert(rc_ddns_restart_run(0, 1, NULL, mock_stop) == EINVAL);
    assert(rc_ddns_restart_run(0, 0, mock_start, NULL) == EINVAL);
    assert(start_calls == 0 && stop_calls == 0);
}

static void
test_invalid_mode_values_fail_without_side_effects(void)
{
    reset_case(0, 0);
    assert(rc_ddns_restart_run(-1, 1, mock_start, mock_stop) == EINVAL);
    assert(rc_ddns_restart_run(2, 1, mock_start, mock_stop) == EINVAL);
    assert(rc_ddns_restart_run(0, -1, mock_start, mock_stop) == EINVAL);
    assert(rc_ddns_restart_run(0, 2, mock_start, mock_stop) == EINVAL);
    assert(start_calls == 0 && stop_calls == 0);
}

struct fake_ddns_selectors {
    int ap_mode;
    int enabled;
    int ap_status;
    int enabled_status;
    int ap_reads;
    int enabled_reads;
};

static int
fake_read_ap_mode(void *context, int *value)
{
    struct fake_ddns_selectors *fake =
        (struct fake_ddns_selectors *)context;
    fake->ap_reads++;
    if (fake->ap_status != 0)
        return fake->ap_status;
    *value = fake->ap_mode;
    return 0;
}

static int
fake_read_enabled(void *context, int *value)
{
    struct fake_ddns_selectors *fake =
        (struct fake_ddns_selectors *)context;
    fake->enabled_reads++;
    if (fake->enabled_status != 0)
        return fake->enabled_status;
    *value = fake->enabled;
    return 0;
}

static void
test_checked_restart_reads_selectors_before_action(void)
{
    struct fake_ddns_selectors fake;

    reset_case(0, 0);
    fake.ap_mode = 0;
    fake.enabled = 1;
    fake.ap_status = 0;
    fake.enabled_status = 0;
    fake.ap_reads = 0;
    fake.enabled_reads = 0;
    assert(rc_ddns_restart_checked(fake_read_ap_mode, fake_read_enabled,
                                   mock_start, mock_stop, &fake) == 0);
    assert(fake.ap_reads == 1 && fake.enabled_reads == 1);
    assert(start_calls == 1 && stop_calls == 0 && start_clear_cache == 1);
}

static void
test_checked_restart_stops_for_ap_or_disabled(void)
{
    struct fake_ddns_selectors fake;

    reset_case(0, 0);
    fake.ap_mode = 1;
    fake.enabled = 1;
    fake.ap_status = 0;
    fake.enabled_status = EIO;
    fake.ap_reads = 0;
    fake.enabled_reads = 0;
    assert(rc_ddns_restart_checked(fake_read_ap_mode, fake_read_enabled,
                                   mock_start, mock_stop, &fake) == 0);
    assert(fake.ap_reads == 1 && fake.enabled_reads == 0);
    assert(start_calls == 0 && stop_calls == 1);

    reset_case(0, 0);
    fake.ap_mode = 0;
    fake.enabled = 0;
    fake.ap_status = 0;
    fake.enabled_status = 0;
    fake.ap_reads = 0;
    fake.enabled_reads = 0;
    assert(rc_ddns_restart_checked(fake_read_ap_mode, fake_read_enabled,
                                   mock_start, mock_stop, &fake) == 0);
    assert(fake.ap_reads == 1 && fake.enabled_reads == 1);
    assert(start_calls == 0 && stop_calls == 1);
}

static void
test_checked_restart_read_errors_fail_before_side_effects(void)
{
    struct fake_ddns_selectors fake;

    reset_case(0, 0);
    fake.ap_mode = 0;
    fake.enabled = 1;
    fake.ap_status = EACCES;
    fake.enabled_status = 0;
    fake.ap_reads = 0;
    fake.enabled_reads = 0;
    assert(rc_ddns_restart_checked(fake_read_ap_mode, fake_read_enabled,
                                   mock_start, mock_stop, &fake) == EACCES);
    assert(fake.ap_reads == 1 && fake.enabled_reads == 0);
    assert(start_calls == 0 && stop_calls == 0);

    reset_case(0, 0);
    fake.ap_mode = 0;
    fake.enabled = 1;
    fake.ap_status = 0;
    fake.enabled_status = EIO;
    fake.ap_reads = 0;
    fake.enabled_reads = 0;
    assert(rc_ddns_restart_checked(fake_read_ap_mode, fake_read_enabled,
                                   mock_start, mock_stop, &fake) == EIO);
    assert(fake.ap_reads == 1 && fake.enabled_reads == 1);
    assert(start_calls == 0 && stop_calls == 0);
}

static void
test_checked_restart_rejects_invalid_selector_without_action(void)
{
    struct fake_ddns_selectors fake;

    reset_case(0, 0);
    fake.ap_mode = 2;
    fake.enabled = 1;
    fake.ap_status = 0;
    fake.enabled_status = 0;
    fake.ap_reads = 0;
    fake.enabled_reads = 0;
    assert(rc_ddns_restart_checked(fake_read_ap_mode, fake_read_enabled,
                                   mock_start, mock_stop, &fake) == EINVAL);
    assert(fake.ap_reads == 1 && fake.enabled_reads == 0);
    assert(start_calls == 0 && stop_calls == 0);

    fake.ap_mode = 0;
    fake.enabled = 7;
    fake.ap_reads = 0;
    fake.enabled_reads = 0;
    assert(rc_ddns_restart_checked(fake_read_ap_mode, fake_read_enabled,
                                   mock_start, mock_stop, &fake) == EINVAL);
    assert(fake.ap_reads == 1 && fake.enabled_reads == 1);
    assert(start_calls == 0 && stop_calls == 0);
}

int
main(void)
{
    test_enabled_router_uses_one_start_transaction();
    test_enabled_router_propagates_start_failure();
    test_disabled_ddns_stops_without_starting();
    test_disabled_ddns_propagates_stop_failure();
    test_ap_mode_stops_even_when_ddns_is_enabled();
    test_ap_mode_propagates_stop_failure();
    test_invalid_callbacks_fail_without_side_effects();
    test_invalid_mode_values_fail_without_side_effects();
    test_checked_restart_reads_selectors_before_action();
    test_checked_restart_stops_for_ap_or_disabled();
    test_checked_restart_read_errors_fail_before_side_effects();
    test_checked_restart_rejects_invalid_selector_without_action();
    puts("RC DDNS restart result policy: PASS");
    return 0;
}
