#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "storage_optware_revoke_policy.h"
#include "storage_optware_start_policy.h"

static void
test_listener_stop_waits_for_async_containment(void)
{
        assert(storage_optware_revoke_listener_stop_status(0, 0) == 0);
        assert(storage_optware_revoke_listener_stop_status(0, 1) == 0);
        assert(storage_optware_revoke_listener_stop_status(1, 0) == EBUSY);
        assert(storage_optware_revoke_listener_stop_status(1, 1) == 0);
}

static void
test_revoke_start_gate(void)
{
        assert(!storage_optware_revoke_start_allowed(0, 0, 0, 0, 1, 0));
        assert(!storage_optware_revoke_start_allowed(1, 1, 0, 0, 1, 0));
        assert(!storage_optware_revoke_start_allowed(1, 0, 1, 0, 1, 0));
        assert(!storage_optware_revoke_start_allowed(1, 0, 0, 3, 1, 0));
        assert(!storage_optware_revoke_start_allowed(1, 0, 0, 1, 104, 105));
        assert(storage_optware_revoke_start_allowed(1, 0, 0, 1, 105, 105));
}

static void
test_deadline_and_process_group_ownership(void)
{
        assert(!storage_optware_revoke_timed_out(129, 130));
        assert(storage_optware_revoke_timed_out(130, 130));
        assert(storage_optware_revoke_timed_out(131, 130));
        assert(!storage_optware_revoke_timed_out(1000, 0));

        assert(storage_optware_revoke_group_signal_allowed(0, 1));
        assert(!storage_optware_revoke_group_signal_allowed(9, 1));
        assert(!storage_optware_revoke_group_signal_allowed(-1, 1));
        assert(!storage_optware_revoke_group_signal_allowed(0, 0));
}

static void
test_mtd_revoke_worker_timeout_gate(void)
{
        /* Only a live revoke worker with an unread result is subject to it. */
        assert(!storage_optware_revoke_worker_timeout_required(0, 1, 200, 100));
        assert(!storage_optware_revoke_worker_timeout_required(1, 0, 200, 100));
        assert(!storage_optware_revoke_worker_timeout_required(1, 1, 99, 100));
        assert(storage_optware_revoke_worker_timeout_required(1, 1, 100, 100));
        assert(storage_optware_revoke_worker_timeout_required(1, 1, 101, 100));

        /* A failed uptime read or missing/overflowed deadline fails closed. */
        assert(storage_optware_revoke_worker_timeout_required(1, 1, -1, 100));
        assert(storage_optware_revoke_worker_timeout_required(1, 1, 99, 0));
        assert(storage_optware_revoke_worker_timeout_required(1, 1, 99, -1));
}

static void
test_mtd_revoke_worker_completion(void)
{
        assert(storage_optware_revoke_hooks_complete(STORAGE_OPTWARE_START_CHILD_SUCCESS, 0));
        assert(!storage_optware_revoke_hooks_complete(STORAGE_OPTWARE_START_CHILD_FAILURE, 0));
        assert(!storage_optware_revoke_hooks_complete(STORAGE_OPTWARE_START_CHILD_RUNNING, 0));
        assert(!storage_optware_revoke_hooks_complete(STORAGE_OPTWARE_START_CHILD_NONE, 0));
        assert(!storage_optware_revoke_hooks_complete(STORAGE_OPTWARE_START_CHILD_SUCCESS, EIO));
}

static void
test_kill_request_is_not_process_group_cleanup_completion(void)
{
        /* The direct worker may be reaped while killed hooks remain zombies. */
        assert(!storage_optware_revoke_cleanup_quiesced(1, 0));
        assert(!storage_optware_revoke_cleanup_complete(1, 0, 0));
        assert(!storage_optware_revoke_cleanup_complete(0, 1, 0));
        assert(!storage_optware_revoke_cleanup_complete(-1, 1, 0));
        assert(!storage_optware_revoke_cleanup_complete(1, -1, 0));
        assert(!storage_optware_revoke_cleanup_complete(1, 1, EIO));
        assert(storage_optware_revoke_cleanup_quiesced(1, 1));
        assert(storage_optware_revoke_cleanup_complete(1, 1, 0));
}

static void
test_retry_and_resume_gates(void)
{
        assert(storage_optware_revoke_retry_allowed(1, 0));
        assert(!storage_optware_revoke_retry_allowed(0, 0));
        assert(!storage_optware_revoke_retry_allowed(1, 3));

        assert(storage_optware_revoke_retry_wait_required(104, 105));
        assert(!storage_optware_revoke_retry_wait_required(105, 105));
        assert(!storage_optware_revoke_retry_wait_required(106, 105));
        assert(!storage_optware_revoke_retry_wait_required(100, 0));
        assert(storage_optware_revoke_retry_wait_required(-1, 105));
        assert(!storage_optware_revoke_retry_wait_required(-1, 0));

        assert(storage_optware_revoke_resume_allowed(1, 0, 0, 1));
        assert(!storage_optware_revoke_resume_allowed(1, 1, 0, 1));
        assert(!storage_optware_revoke_resume_allowed(1, 0, 1, 1));
        assert(!storage_optware_revoke_resume_allowed(1, 0, 0, 0));
        assert(!storage_optware_revoke_resume_allowed(0, 0, 0, 1));

        assert(storage_optware_revoke_authorization_poll_required(1, 1, 1));
        assert(storage_optware_revoke_authorization_poll_required(1, 1, -1));
        assert(!storage_optware_revoke_authorization_poll_required(1, 1, 0));
        assert(!storage_optware_revoke_authorization_poll_required(0, 1, 1));
        assert(!storage_optware_revoke_authorization_poll_required(1, 0, 1));
}

static void
test_mtd_lookup_errors_are_not_optional_absence(void)
{
	int start_allowed = -1;

	assert(storage_optware_mtd_start_status(-1, 0, &start_allowed) == ENODEV);
	assert(start_allowed == 0);
	assert(storage_optware_mtd_start_status(-1, ENOENT, &start_allowed) == ENOENT);
	assert(start_allowed == 0);
	assert(storage_optware_mtd_start_status(-2, EIO, &start_allowed) == EIO);
	assert(start_allowed == 0);
	assert(storage_optware_mtd_start_status(0, 0, &start_allowed) == 0);
	assert(start_allowed == 0);
	assert(storage_optware_mtd_start_status(2, 0, &start_allowed) == 0);
	assert(start_allowed == 0);
	assert(storage_optware_mtd_start_status(3, 0, &start_allowed) == 0);
	assert(start_allowed == 1);
	assert(storage_optware_mtd_start_status(7, 0, &start_allowed) == 0);
	assert(start_allowed == 1);
	assert(storage_optware_mtd_start_status(3, 0, NULL) == EINVAL);
}

int
main(void)
{
        test_listener_stop_waits_for_async_containment();
        test_revoke_start_gate();
        test_deadline_and_process_group_ownership();
        test_kill_request_is_not_process_group_cleanup_completion();
        test_retry_and_resume_gates();
        test_mtd_revoke_worker_timeout_gate();
        test_mtd_revoke_worker_completion();
        test_mtd_lookup_errors_are_not_optional_absence();
        puts("Removable Optware revoke containment, ownership, deadline and retry gates: PASS");
        return 0;
}
