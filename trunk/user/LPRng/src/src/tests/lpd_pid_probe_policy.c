#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <sys/types.h>

#include "lpd_pid_probe_policy.h"

static void
test_success_means_alive_even_with_stale_errno(void)
{
    assert(lpd_pid_probe_is_alive((pid_t)123, 0, EPERM) == 1);
}

static void
test_permission_denied_still_means_alive(void)
{
    assert(lpd_pid_probe_is_alive((pid_t)123, -1, EPERM) == 1);
}

static void
test_only_esrch_proves_disappearance(void)
{
    assert(lpd_pid_probe_is_alive((pid_t)123, -1, ESRCH) == 0);
}

static void
test_unexpected_probe_errors_fail_closed(void)
{
    assert(lpd_pid_probe_is_alive((pid_t)123, -1, EACCES) == 1);
    assert(lpd_pid_probe_is_alive((pid_t)123, -1, EIO) == 1);
    /* A failed probe without a trustworthy errno is also UNKNOWN. */
    assert(lpd_pid_probe_is_alive((pid_t)123, -1, 0) == 1);
}

static void
test_only_positive_pid_values_are_accepted(void)
{
    assert(lpd_pid_probe_is_alive((pid_t)0, 0, 0) == 0);
    assert(lpd_pid_probe_is_alive((pid_t)-1, 0, 0) == 0);
    assert(lpd_pid_probe_is_alive((pid_t)-123, -1, EPERM) == 0);
}

int
main(void)
{
    test_success_means_alive_even_with_stale_errno();
    test_permission_denied_still_means_alive();
    test_only_esrch_proves_disappearance();
    test_unexpected_probe_errors_fail_closed();
    test_only_positive_pid_values_are_accepted();
    puts("LPRng positive-PID fail-closed liveness classification: PASS");
    return 0;
}
