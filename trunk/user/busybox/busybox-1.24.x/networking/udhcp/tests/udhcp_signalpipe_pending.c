/* GNU89 regression tests for self-pipe signal overflow preservation. */
#include <assert.h>
#include <signal.h>
#include <stdio.h>

#include "udhcp_signalpipe_pending.h"

static void
test_release_precedes_termination_when_overflow_flags_coexist(void)
{
    struct udhcp_signalpipe_pending pending = { 0, 0, 0 };

    udhcp_signalpipe_pending_record(&pending, SIGUSR1);
    udhcp_signalpipe_pending_record(&pending, SIGUSR2);
    udhcp_signalpipe_pending_record(&pending, SIGTERM);

    /* SIGUSR2 must run the release/deconfig callback before SIGTERM exits. */
    assert(udhcp_signalpipe_pending_take(&pending) == SIGUSR2);
    assert(udhcp_signalpipe_pending_take(&pending) == SIGTERM);
    assert(udhcp_signalpipe_pending_take(&pending) == SIGUSR1);
    assert(udhcp_signalpipe_pending_take(&pending) == 0);
}

static void
test_existing_priorities_remain_without_release_and_stop_pair(void)
{
    struct udhcp_signalpipe_pending pending = { 0, 0, 0 };

    udhcp_signalpipe_pending_record(&pending, SIGUSR1);
    udhcp_signalpipe_pending_record(&pending, SIGTERM);
    assert(udhcp_signalpipe_pending_take(&pending) == SIGTERM);
    assert(udhcp_signalpipe_pending_take(&pending) == SIGUSR1);
    assert(udhcp_signalpipe_pending_take(&pending) == 0);

    udhcp_signalpipe_pending_record(&pending, SIGUSR1);
    udhcp_signalpipe_pending_record(&pending, SIGUSR2);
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
    test_release_precedes_termination_when_overflow_flags_coexist();
    test_existing_priorities_remain_without_release_and_stop_pair();
    test_repeated_signals_coalesce_and_unknown_signals_are_ignored();
    puts("DHCP self-pipe overflow signal regression: PASS");
    return 0;
}
