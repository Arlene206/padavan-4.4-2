#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "killall5_scan_policy.h"

static void test_omit_pid_requires_a_complete_positive_number(void)
{
    assert(killall5_omit_pid_is_valid(123, 0, 1));
    assert(!killall5_omit_pid_is_valid(123, 0, 0));
    assert(!killall5_omit_pid_is_valid(0, 0, 1));
    assert(!killall5_omit_pid_is_valid(-1, 0, 1));
    assert(!killall5_omit_pid_is_valid(123, ERANGE, 1));
}

static void test_incomplete_inventory_never_authorizes_signals(void)
{
    assert(killall5_inventory_is_complete(0, 1));
    assert(!killall5_inventory_is_complete(EIO, 1));
    assert(!killall5_inventory_is_complete(EACCES, 1));
}

static void test_empty_or_pid1_only_inventory_is_incomplete(void)
{
    /* No non-init PID means procfs may be unmounted or otherwise incomplete. */
    assert(!killall5_inventory_is_complete(0, 0));
}

static void test_resume_requires_a_successful_requested_stop(void)
{
    assert(killall5_should_resume_cohort(1, 1));
    assert(!killall5_should_resume_cohort(1, 0));
    assert(!killall5_should_resume_cohort(0, 1));
    assert(!killall5_should_resume_cohort(0, 0));
}

static void test_staging_allocation_error_is_preserved(void)
{
    assert(killall5_stage_allocation_error(ENOMEM) == ENOMEM);
    assert(killall5_stage_allocation_error(EOVERFLOW) == EOVERFLOW);
    assert(killall5_stage_allocation_error(0) == ENOMEM);
}

static void test_current_pid_generation_is_signalable(void)
{
    assert(killall5_generation_decision(1, 0) ==
           KILLALL5_GENERATION_SIGNAL);
}

static void test_vanished_generation_is_skipped(void)
{
    assert(killall5_generation_decision(0, 0) ==
           KILLALL5_GENERATION_SKIP);
}

static void test_reused_pid_generation_is_skipped(void)
{
    assert(killall5_generation_decision(-1, EAGAIN) ==
           KILLALL5_GENERATION_SKIP);
}

static void test_late_preflight_error_prevents_signal_commit(void)
{
    int identity_status[2];
    int identity_error[2];
    unsigned int i;
    int preflight_error = 0;
    int simulated_signals = 0;

    identity_status[0] = 1;
    identity_error[0] = 0;
    identity_status[1] = -1;
    identity_error[1] = EACCES;

    for (i = 0; i < 2; i++) {
        enum killall5_generation_decision decision =
            killall5_generation_decision(identity_status[i], identity_error[i]);

        if (decision == KILLALL5_GENERATION_ERROR) {
            preflight_error = identity_error[i] ? identity_error[i] : EIO;
            break;
        }
    }

    if (preflight_error == 0) {
        for (i = 0; i < 2; i++) {
            if (killall5_generation_decision(identity_status[i],
                                             identity_error[i]) ==
                KILLALL5_GENERATION_SIGNAL)
                simulated_signals++;
        }
    }

    assert(preflight_error == EACCES);
    assert(simulated_signals == 0);
}

static void test_unexpected_identity_errors_abort_signal_pass(void)
{
    assert(killall5_generation_decision(-1, EIO) ==
           KILLALL5_GENERATION_ERROR);
    assert(killall5_generation_decision(-1, EACCES) ==
           KILLALL5_GENERATION_ERROR);
    assert(killall5_generation_decision(-1, 0) ==
           KILLALL5_GENERATION_ERROR);
}

int main(void)
{
    test_omit_pid_requires_a_complete_positive_number();
    test_incomplete_inventory_never_authorizes_signals();
    test_empty_or_pid1_only_inventory_is_incomplete();
    test_resume_requires_a_successful_requested_stop();
    test_staging_allocation_error_is_preserved();
    test_current_pid_generation_is_signalable();
    test_vanished_generation_is_skipped();
    test_reused_pid_generation_is_skipped();
    test_unexpected_identity_errors_abort_signal_pass();
    test_late_preflight_error_prevents_signal_commit();
    puts("BusyBox killall5 complete-snapshot policy regression: PASS");
    return 0;
}
