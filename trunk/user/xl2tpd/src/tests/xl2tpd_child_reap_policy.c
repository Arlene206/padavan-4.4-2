/* GNU89 regression for stale pppd PID retirement after waitpid(). */
#include <assert.h>
#include <stdio.h>
#include <sys/types.h>

#include "../xl2tpd_child_reap_policy.h"

static void
test_reaped_pppd_pid_is_retired_before_call_cleanup(void)
{
    pid_t tracked_pid = (pid_t)24680;

    assert(xl2tpd_retire_reaped_child((pid_t)24680, &tracked_pid) == 1);
    assert(tracked_pid == 0);
    /* call_close() gates kill_pppd() on a positive c->pppd value. */
    assert(tracked_pid <= 0);
}

static void
test_unrelated_reap_does_not_clear_another_call(void)
{
    pid_t tracked_pid = (pid_t)24680;

    assert(xl2tpd_retire_reaped_child((pid_t)24681, &tracked_pid) == 0);
    assert(tracked_pid == (pid_t)24680);
}

static void
test_invalid_reaped_pid_does_not_clear_identity(void)
{
    pid_t tracked_pid = (pid_t)24680;

    assert(xl2tpd_retire_reaped_child((pid_t)0, &tracked_pid) == 0);
    assert(tracked_pid == (pid_t)24680);
    assert(xl2tpd_retire_reaped_child((pid_t)-1, &tracked_pid) == 0);
    assert(tracked_pid == (pid_t)24680);
}

static void
test_invalid_or_missing_tracked_identity_fails_closed(void)
{
    pid_t tracked_pid = 0;

    assert(xl2tpd_retire_reaped_child((pid_t)24680, &tracked_pid) == 0);
    assert(tracked_pid == 0);
    assert(xl2tpd_retire_reaped_child((pid_t)24680, NULL) == 0);
}

int
main(void)
{
    test_reaped_pppd_pid_is_retired_before_call_cleanup();
    test_unrelated_reap_does_not_clear_another_call();
    test_invalid_reaped_pid_does_not_clear_identity();
    test_invalid_or_missing_tracked_identity_fails_closed();
    puts("xl2tpd stale reaped-child PID regression: PASS");
    return 0;
}
