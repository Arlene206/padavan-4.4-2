#include <assert.h>
#include <stdio.h>

#include "../ntpd_signal_wait_policy.h"

static void
test_zero_or_negative_timeout_does_not_block(void)
{
    assert(ntpd_signal_wait_timeout_ms(0) == 0);
    assert(ntpd_signal_wait_timeout_ms(-1) == 0);
}

static void
test_short_deadline_is_preserved(void)
{
    assert(ntpd_signal_wait_timeout_ms(1) == 1000);
}

static void
test_long_poll_deadline_is_bounded_for_signal_delivery(void)
{
    assert(ntpd_signal_wait_timeout_ms(2) == 1000);
    assert(ntpd_signal_wait_timeout_ms(60) == 1000);
    assert(ntpd_signal_wait_timeout_ms(3600) == 1000);
}

int
main(void)
{
    test_zero_or_negative_timeout_does_not_block();
    test_short_deadline_is_preserved();
    test_long_poll_deadline_is_bounded_for_signal_delivery();
    puts("BusyBox ntpd signal-aware poll timeout policy: PASS");
    return 0;
}
