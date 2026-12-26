#include <assert.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>

#include "../pppd_signal_mask_policy.h"

struct mask_script {
    sigset_t previous_mask;
    sigset_t observed_mask;
    int observed_how;
    int fail;
    int failure_errno;
    unsigned int calls;
    int old_set_was_supplied;
};

static int
fake_sigprocmask(int how, const sigset_t *set, sigset_t *old_set,
                 void *context)
{
    struct mask_script *script = (struct mask_script *)context;

    assert(script != NULL);
    assert(set != NULL);
    script->calls++;
    script->observed_how = how;
    script->observed_mask = *set;
    script->old_set_was_supplied = old_set != NULL;

    if (script->fail) {
        errno = script->failure_errno;
        return -1;
    }
    if (old_set != NULL)
        *old_set = script->previous_mask;
    return 0;
}

static void
init_script(struct mask_script *script)
{
    memset(script, 0, sizeof(*script));
    assert(sigemptyset(&script->previous_mask) == 0);
    assert(sigaddset(&script->previous_mask, SIGUSR2) == 0);
}

static void
test_block_forwards_managed_mask_and_captures_previous_mask(void)
{
    struct mask_script script;
    sigset_t managed;
    sigset_t previous;

    init_script(&script);
    assert(sigemptyset(&managed) == 0);
    assert(sigaddset(&managed, SIGHUP) == 0);
    assert(sigaddset(&managed, SIGINT) == 0);
    assert(sigaddset(&managed, SIGTERM) == 0);
    assert(sigaddset(&managed, SIGCHLD) == 0);
    assert(sigaddset(&managed, SIGUSR1) == 0);
    assert(sigaddset(&managed, SIGUSR2) == 0);

    assert(pppd_signal_mask_apply_with(SIG_BLOCK, &managed, &previous,
                                       fake_sigprocmask, &script) == 0);
    assert(script.calls == 1U);
    assert(script.observed_how == SIG_BLOCK);
    assert(script.old_set_was_supplied == 1);
    assert(sigismember(&script.observed_mask, SIGHUP) == 1);
    assert(sigismember(&script.observed_mask, SIGINT) == 1);
    assert(sigismember(&script.observed_mask, SIGTERM) == 1);
    assert(sigismember(&script.observed_mask, SIGCHLD) == 1);
    assert(sigismember(&script.observed_mask, SIGUSR1) == 1);
    assert(sigismember(&script.observed_mask, SIGUSR2) == 1);
    assert(sigismember(&previous, SIGUSR2) == 1);
}

static void
test_unblock_and_setmask_forward_requested_operation(void)
{
    struct mask_script script;
    sigset_t managed;

    init_script(&script);
    assert(sigemptyset(&managed) == 0);
    assert(sigaddset(&managed, SIGTERM) == 0);

    assert(pppd_signal_mask_apply_with(SIG_UNBLOCK, &managed, NULL,
                                       fake_sigprocmask, &script) == 0);
    assert(script.calls == 1U);
    assert(script.observed_how == SIG_UNBLOCK);
    assert(script.old_set_was_supplied == 0);

    assert(pppd_signal_mask_apply_with(SIG_SETMASK, &managed, NULL,
                                       fake_sigprocmask, &script) == 0);
    assert(script.calls == 2U);
    assert(script.observed_how == SIG_SETMASK);
}

static void
test_toggle_arriving_after_snapshot_is_not_lost_before_apply(void)
{
    sig_atomic_t pending = 1;
    sig_atomic_t taken = 0;
    int debug = 0;

    assert(pppd_signal_toggle_take(&pending, &taken) == 0);
    assert(taken == 1);
    assert(pending == 0);

    /* Mainline applies the consumed toggle while SIGUSR1 remains blocked. */
    if (taken)
        debug = !debug;
    assert(debug == 1);

    /* A new SIGUSR1 after unblocking is retained for the next event turn. */
    pending = !pending;
    assert(pending == 1);

    assert(pppd_signal_toggle_take(&pending, &taken) == 0);
    assert(taken == 1);
    assert(pending == 0);
    if (taken)
        debug = !debug;
    assert(debug == 0);
}

static void
test_empty_toggle_is_a_noop(void)
{
    sig_atomic_t pending = 0;
    sig_atomic_t taken = 1;

    assert(pppd_signal_toggle_take(&pending, &taken) == 0);
    assert(taken == 0);
    assert(pending == 0);
}

static void
test_toggle_take_rejects_invalid_arguments(void)
{
    sig_atomic_t pending = 1;
    sig_atomic_t taken = 0;

    errno = 0;
    assert(pppd_signal_toggle_take(NULL, &taken) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(pppd_signal_toggle_take(&pending, NULL) == -1);
    assert(errno == EINVAL);
    assert(pending == 1);
}

static void
test_hard_mask_error_is_preserved(void)
{
    struct mask_script script;
    sigset_t managed;

    init_script(&script);
    assert(sigemptyset(&managed) == 0);
    script.fail = 1;
    script.failure_errno = EACCES;
    errno = 0;

    assert(pppd_signal_mask_apply_with(SIG_BLOCK, &managed, NULL,
                                       fake_sigprocmask, &script) == -1);
    assert(errno == EACCES);
    assert(script.calls == 1U);
}

static void
test_missing_errno_is_normalized_to_eio(void)
{
    struct mask_script script;
    sigset_t managed;

    init_script(&script);
    assert(sigemptyset(&managed) == 0);
    script.fail = 1;
    script.failure_errno = 0;
    errno = 0;

    assert(pppd_signal_mask_apply_with(SIG_UNBLOCK, &managed, NULL,
                                       fake_sigprocmask, &script) == -1);
    assert(errno == EIO);
}

static void
test_invalid_arguments_are_rejected_without_syscall(void)
{
    struct mask_script script;
    sigset_t managed;

    init_script(&script);
    assert(sigemptyset(&managed) == 0);

    errno = 0;
    assert(pppd_signal_mask_apply_with(SIG_BLOCK, NULL, NULL,
                                       fake_sigprocmask, &script) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(pppd_signal_mask_apply_with(SIG_BLOCK, &managed, NULL,
                                       NULL, &script) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(pppd_signal_mask_apply_with(-1, &managed, NULL,
                                       fake_sigprocmask, &script) == -1);
    assert(errno == EINVAL);
    assert(script.calls == 0U);
}

int
main(void)
{
    test_block_forwards_managed_mask_and_captures_previous_mask();
    test_unblock_and_setmask_forward_requested_operation();
    test_toggle_arriving_after_snapshot_is_not_lost_before_apply();
    test_empty_toggle_is_a_noop();
    test_toggle_take_rejects_invalid_arguments();
    test_hard_mask_error_is_preserved();
    test_missing_errno_is_normalized_to_eio();
    test_invalid_arguments_are_rejected_without_syscall();
    puts("PPPD signal-mask failure policy: PASS");
    return 0;
}
