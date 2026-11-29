/* GNU89 regression tests for self-pipe signal overflow preservation. */
#include <assert.h>
#include <signal.h>
#include <stdio.h>

#include "udhcp_signalpipe_pending.h"

static void
test_overflow_preserves_each_handled_signal(void)
{
    struct udhcp_signalpipe_pending pending = { 0, 0, 0 };

    udhcp_signalpipe_pending_record(&pending, SIGUSR1);
    udhcp_signalpipe_pending_record(&pending, SIGUSR2);
    udhcp_signalpipe_pending_record(&pending, SIGTERM);

    assert(udhcp_signalpipe_pending_take(&pending) == SIGTERM);
    assert(udhcp_signalpipe_pending_take(&pending) == SIGUSR1);
    assert(udhcp_signalpipe_pending_take(&pending) == SIGUSR2);
    assert(udhcp_signalpipe_pending_take(&pending) == 0);
}

static void
test_repeated_signals_coalesce_and_unknown_signals_are_ignored(void)
{
    struct udhcp_signalpipe_pending pending = { 0, 0, 0 };

    udhcp_signalpipe_pending_record(&pending, SIGUSR1);
    udhcp_signalpipe_pending_record(&pending, SIGUSR1);
    udhcp_signalpipe_pending_record(&pending, SIGCHLD);
    assert(udhcp_signalpipe_pending_take(&pending) == SIGUSR1);
    assert(udhcp_signalpipe_pending_take(&pending) == 0);
}

int
main(void)
{
    test_overflow_preserves_each_handled_signal();
    test_repeated_signals_coalesce_and_unknown_signals_are_ignored();
    puts("DHCP self-pipe overflow signal regression: PASS");
    return 0;
}
