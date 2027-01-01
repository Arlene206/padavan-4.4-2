#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <signal.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>

#include "lpd_child_reap_policy.h"

struct fake_wait_state {
    pid_t results[16];
    int statuses[16];
    int errors[16];
    unsigned int length;
    unsigned int calls;
    unsigned int callback_count;
    pid_t last_child;
    int last_status;
};

static pid_t fake_waitpid(pid_t child, int *status, int options, void *context)
{
    struct fake_wait_state *fake = (struct fake_wait_state *)context;
    unsigned int index = fake->calls++;

    assert(child == -1);
    assert(options == WNOHANG);
    assert(index < fake->length);
    if (fake->results[index] < 0) {
        errno = fake->errors[index];
        return -1;
    }
    if (status)
        *status = fake->statuses[index];
    return fake->results[index];
}

static void fake_reaped(pid_t child, int status, void *context)
{
    struct fake_wait_state *fake = (struct fake_wait_state *)context;
    ++fake->callback_count;
    fake->last_child = child;
    fake->last_status = status;
}

static void test_reaps_all_ready_children_in_process_context(void)
{
    struct fake_wait_state fake;
    unsigned int reaped = 0;

    memset(&fake, 0, sizeof(fake));
    fake.length = 3;
    fake.results[0] = 101;
    fake.statuses[0] = 0x2100;
    fake.results[1] = 202;
    fake.statuses[1] = 0x4300;
    fake.results[2] = 0;

    assert(lpd_reap_children_with_retry(fake_waitpid, fake_reaped,
                                        &fake, &reaped) == 0);
    assert(fake.calls == 3);
    assert(fake.callback_count == 2);
    assert(fake.last_child == 202);
    assert(fake.last_status == 0x4300);
    assert(reaped == 2);
}

static void test_eintr_retries_are_bounded_then_child_is_reaped(void)
{
    struct fake_wait_state fake;
    unsigned int i;
    unsigned int reaped = 0;

    memset(&fake, 0, sizeof(fake));
    fake.length = LPD_CHILD_REAP_MAX_EINTR_RETRIES + 2U;
    for (i = 0; i < LPD_CHILD_REAP_MAX_EINTR_RETRIES; ++i) {
        fake.results[i] = -1;
        fake.errors[i] = EINTR;
    }
    fake.results[i] = 303;
    fake.statuses[i] = 0x5500;
    fake.results[i + 1] = 0;

    assert(lpd_reap_children_with_retry(fake_waitpid, fake_reaped,
                                        &fake, &reaped) == 0);
    assert(fake.calls == LPD_CHILD_REAP_MAX_EINTR_RETRIES + 2U);
    assert(fake.callback_count == 1);
    assert(fake.last_child == 303);
    assert(fake.last_status == 0x5500);
    assert(reaped == 1);
}

static void test_eintr_exhaustion_returns_with_bounded_work(void)
{
    struct fake_wait_state fake;
    unsigned int i;
    unsigned int reaped = 99;

    memset(&fake, 0, sizeof(fake));
    fake.length = LPD_CHILD_REAP_MAX_EINTR_RETRIES + 1U;
    for (i = 0; i < fake.length; ++i) {
        fake.results[i] = -1;
        fake.errors[i] = EINTR;
    }
    errno = 0;
    assert(lpd_reap_children_with_retry(fake_waitpid, fake_reaped,
                                        &fake, &reaped) == -1);
    assert(errno == EINTR);
    assert(fake.calls == LPD_CHILD_REAP_MAX_EINTR_RETRIES + 1U);
    assert(fake.callback_count == 0);
    assert(reaped == 0);
}

static void test_echild_means_no_children_without_error(void)
{
    struct fake_wait_state fake;
    unsigned int reaped = 99;

    memset(&fake, 0, sizeof(fake));
    fake.length = 1;
    fake.results[0] = -1;
    fake.errors[0] = ECHILD;
    assert(lpd_reap_children_with_retry(fake_waitpid, fake_reaped,
                                        &fake, &reaped) == 0);
    assert(fake.calls == 1);
    assert(reaped == 0);
}

static void test_non_eintr_error_is_not_retried(void)
{
    struct fake_wait_state fake;
    unsigned int reaped = 99;

    memset(&fake, 0, sizeof(fake));
    fake.length = 1;
    fake.results[0] = -1;
    fake.errors[0] = EIO;
    errno = 0;
    assert(lpd_reap_children_with_retry(fake_waitpid, fake_reaped,
                                        &fake, &reaped) == -1);
    assert(errno == EIO);
    assert(fake.calls == 1);
    assert(reaped == 0);
}

static void test_missing_callbacks_fail_closed(void)
{
    errno = 0;
    assert(lpd_reap_children_with_retry(NULL, fake_reaped, NULL, NULL) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(lpd_reap_children_with_retry(fake_waitpid, NULL, NULL, NULL) == -1);
    assert(errno == EINVAL);
}

static void test_reaped_owner_pid_is_detached_only_for_matching_child(void)
{
    int owner_pid = 432;

    assert(lpd_reap_owner_pid_detach((pid_t)431, &owner_pid) == 0);
    assert(owner_pid == 432);
    assert(lpd_reap_owner_pid_detach((pid_t)432, &owner_pid) == 1);
    assert(owner_pid == 0);
    assert(lpd_reap_owner_pid_detach((pid_t)432, &owner_pid) == 0);
    assert(owner_pid == 0);
}

static void test_reaped_owner_pid_detach_rejects_invalid_inputs(void)
{
    int owner_pid = 432;

    errno = 0;
    assert(lpd_reap_owner_pid_detach((pid_t)0, &owner_pid) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(lpd_reap_owner_pid_detach((pid_t)432, NULL) == -1);
    assert(errno == EINVAL);
    assert(owner_pid == 432);
}


static void
test_signal_pid_snapshot_uses_sig_atomic_storage(void)
{
    volatile sig_atomic_t worker_pid = 0;

    assert(sizeof(pid_t) <= sizeof(sig_atomic_t));
    assert(lpd_child_remove_signal_action(0, (pid_t)worker_pid) ==
           LPD_CHILD_REMOVE_SIGNAL_NONE);
    worker_pid = (sig_atomic_t)432;
    assert((pid_t)worker_pid == (pid_t)432);
    assert(lpd_child_remove_signal_action(0, (pid_t)worker_pid) ==
           LPD_CHILD_REMOVE_SIGNAL_IMMEDIATE);
    worker_pid = 0;
    assert(lpd_child_remove_signal_action(0, (pid_t)worker_pid) ==
           LPD_CHILD_REMOVE_SIGNAL_NONE);
}


static void
test_remove_signal_is_deferred_for_the_entire_worker_admission_window(void)
{
    /* Before reservation publication there is no accepted worker to cancel. */
    assert(lpd_child_remove_signal_action(0, (pid_t)0) ==
           LPD_CHILD_REMOVE_SIGNAL_NONE);

    /* From reservation publication through fork/PID generation, latch only. */
    assert(lpd_child_remove_signal_action(1, (pid_t)0) ==
           LPD_CHILD_REMOVE_SIGNAL_DEFERRED);
    assert(lpd_child_remove_signal_action(1, (pid_t)432) ==
           LPD_CHILD_REMOVE_SIGNAL_DEFERRED);

    /* Outside publication, only an already-published PID is signalled now. */
    assert(lpd_child_remove_signal_action(0, (pid_t)432) ==
           LPD_CHILD_REMOVE_SIGNAL_IMMEDIATE);
    assert(lpd_child_remove_signal_action(0, (pid_t)1) ==
           LPD_CHILD_REMOVE_SIGNAL_NONE);

    /* The deferred main-loop decision still sees no PID until publication. */
    assert(lpd_child_remove_signal_decision(1, (pid_t)0, 0ULL) == 0);
    assert(lpd_child_remove_signal_decision(1, (pid_t)432, 987654ULL) == 1);
}

static void
test_remove_signal_without_a_pending_request_is_a_noop(void)
{
    assert(lpd_child_remove_signal_decision(0, (pid_t)432, 987654ULL) == 0);
    assert(lpd_child_remove_signal_decision(0, (pid_t)0, 0ULL) == 0);
}

static void
test_remove_signal_rejects_unverified_worker_identity(void)
{
    errno = 0;
    assert(lpd_child_remove_signal_decision(1, (pid_t)432, 0ULL) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(lpd_child_remove_signal_decision(1, (pid_t)1, 987654ULL) == -1);
    errno = 0;
    assert(lpd_child_remove_signal_decision(1, (pid_t)-1, 987654ULL) == -1);
    assert(errno == EINVAL);
    assert(errno == EINVAL);
}

static void
test_untracked_child_termination_requires_a_safe_direct_child_result(void)
{
    assert(lpd_untracked_child_kill_result((pid_t)432, 0, 0) == 0);
    assert(errno == 0);

    /* The child exited before signalling; SIGCHLD will still reap it. */
    assert(lpd_untracked_child_kill_result((pid_t)432, -1, ESRCH) == 0);
    assert(errno == 0);

    errno = 0;
    assert(lpd_untracked_child_kill_result((pid_t)432, -1, EPERM) == -1);
    assert(errno == EPERM);

    errno = 0;
    assert(lpd_untracked_child_kill_result((pid_t)432, -1, 0) == -1);
    assert(errno == EIO);

    errno = 0;
    assert(lpd_untracked_child_kill_result((pid_t)432, 1, 0) == -1);
    assert(errno == EIO);

    errno = 0;
    assert(lpd_untracked_child_kill_result((pid_t)1, 0, 0) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(lpd_untracked_child_kill_result((pid_t)-1, 0, 0) == -1);
    assert(errno == EINVAL);
}

int main(void)
{
    test_reaps_all_ready_children_in_process_context();
    test_eintr_retries_are_bounded_then_child_is_reaped();
    test_eintr_exhaustion_returns_with_bounded_work();
    test_echild_means_no_children_without_error();
    test_non_eintr_error_is_not_retried();
    test_missing_callbacks_fail_closed();
    test_reaped_owner_pid_is_detached_only_for_matching_child();
    test_reaped_owner_pid_detach_rejects_invalid_inputs();
    test_untracked_child_termination_requires_a_safe_direct_child_result();
    test_signal_pid_snapshot_uses_sig_atomic_storage();
    test_remove_signal_is_deferred_for_the_entire_worker_admission_window();
    test_remove_signal_without_a_pending_request_is_a_noop();
    test_remove_signal_rejects_unverified_worker_identity();
    puts("LPRng process-context bounded SIGCHLD reaper policy: PASS");
    return 0;
}
