#include <assert.h>
#include <stdio.h>

#include "../event_signal_flag_policy.h"

static void
test_signal_event_flag_records_and_consumes_pending_event(void)
{
    rp_l2tp_signal_event_flag pending = 0;

    assert(!rp_l2tp_signal_event_take(&pending));
    rp_l2tp_signal_event_record(&pending);
    assert(rp_l2tp_signal_event_take(&pending));
    assert(!rp_l2tp_signal_event_take(&pending));
}

static void
test_independent_signal_events_do_not_clear_each_other(void)
{
    rp_l2tp_signal_event_flag child_pending = 0;
    rp_l2tp_signal_event_flag termination_pending = 0;

    rp_l2tp_signal_event_record(&child_pending);
    rp_l2tp_signal_event_record(&termination_pending);

    assert(rp_l2tp_signal_event_take(&child_pending));
    assert(rp_l2tp_signal_event_take(&termination_pending));
    assert(!rp_l2tp_signal_event_take(&child_pending));
    assert(!rp_l2tp_signal_event_take(&termination_pending));
}

static void
test_multiple_occurrences_coalesce_until_consumed(void)
{
    rp_l2tp_signal_event_flag pending = 0;

    rp_l2tp_signal_event_record(&pending);
    rp_l2tp_signal_event_record(&pending);
    rp_l2tp_signal_event_record(&pending);
    assert(rp_l2tp_signal_event_take(&pending));
    assert(!rp_l2tp_signal_event_take(&pending));
}

int
main(void)
{
    test_signal_event_flag_records_and_consumes_pending_event();
    test_independent_signal_events_do_not_clear_each_other();
    test_multiple_occurrences_coalesce_until_consumed();
    puts("rp-l2tp async signal flag policy: PASS");
    return 0;
}
