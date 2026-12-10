#include <assert.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>

#include "../event_signal_flag_policy.h"

struct mask_script {
    rp_l2tp_signal_event_flag *pending;
    sigset_t original_mask;
    int fail_block;
    int fail_restore;
    int inject_on_restore;
    int blocked;
    unsigned int calls;
};

static int
scripted_sigprocmask(int how, const sigset_t *set, sigset_t *old_set,
                     void *context)
{
    struct mask_script *script = (struct mask_script *)context;

    assert(script != NULL);
    assert(set != NULL);
    script->calls++;
    if (how == SIG_BLOCK) {
        if (script->fail_block) {
            errno = EACCES;
            return -1;
        }
        assert(script->blocked == 0);
        if (old_set != NULL)
            *old_set = script->original_mask;
        script->blocked = 1;
        return 0;
    }

    assert(how == SIG_SETMASK);
    assert(script->blocked == 1);
    if (script->inject_on_restore)
        rp_l2tp_signal_event_record(script->pending);
    if (script->fail_restore) {
        errno = EPERM;
        return -1;
    }
    script->blocked = 0;
    return 0;
}

static void
init_script(struct mask_script *script, rp_l2tp_signal_event_flag *pending)
{
    memset(script, 0, sizeof(*script));
    script->pending = pending;
    assert(sigemptyset(&script->original_mask) == 0);
}

static void
test_signal_arriving_during_restore_is_not_lost(void)
{
    rp_l2tp_signal_event_flag pending = 1;
    struct mask_script script;
    int was_pending = 0;

    init_script(&script, &pending);
    script.inject_on_restore = 1;
    errno = EBUSY;
    assert(rp_l2tp_signal_event_take_with(&pending, SIGUSR1,
                                          scripted_sigprocmask, &script,
                                          &was_pending) == 0);
    assert(errno == EBUSY);
    assert(was_pending == 1);
    assert(pending == 1);
    assert(script.calls == 2U);
    assert(script.blocked == 0);
}

static void
test_new_signal_after_empty_snapshot_remains_pending(void)
{
    rp_l2tp_signal_event_flag pending = 0;
    struct mask_script script;
    int was_pending = 123;

    init_script(&script, &pending);
    script.inject_on_restore = 1;
    assert(rp_l2tp_signal_event_take_with(&pending, SIGCHLD,
                                          scripted_sigprocmask, &script,
                                          &was_pending) == 0);
    assert(was_pending == 0);
    assert(pending == 1);
}

static void
test_block_failure_preserves_pending_flag_and_output(void)
{
    rp_l2tp_signal_event_flag pending = 1;
    struct mask_script script;
    int was_pending = 123;

    init_script(&script, &pending);
    script.fail_block = 1;
    errno = 0;
    assert(rp_l2tp_signal_event_take_with(&pending, SIGTERM,
                                          scripted_sigprocmask, &script,
                                          &was_pending) == -1);
    assert(errno == EACCES);
    assert(pending == 1);
    assert(was_pending == 123);
    assert(script.calls == 1U);
    assert(script.blocked == 0);
}

static void
test_restore_failure_requeues_captured_and_new_events(void)
{
    rp_l2tp_signal_event_flag pending = 1;
    struct mask_script script;
    int was_pending = 123;

    init_script(&script, &pending);
    script.fail_restore = 1;
    script.inject_on_restore = 1;
    errno = 0;
    assert(rp_l2tp_signal_event_take_with(&pending, SIGUSR2,
                                          scripted_sigprocmask, &script,
                                          &was_pending) == -1);
    assert(errno == EPERM);
    assert(pending == 1);
    assert(was_pending == 123);
    assert(script.calls == 2U);
}

static void
test_valid_signal_index_is_strictly_bounded(void)
{
    assert(!rp_l2tp_signal_number_valid(-1, 64));
    assert(!rp_l2tp_signal_number_valid(0, 64));
    assert(rp_l2tp_signal_number_valid(1, 64));
    assert(rp_l2tp_signal_number_valid(63, 64));
    assert(!rp_l2tp_signal_number_valid(64, 64));
}

static void
test_invalid_take_arguments_are_rejected(void)
{
    rp_l2tp_signal_event_flag pending = 0;
    struct mask_script script;
    int was_pending = 0;

    init_script(&script, &pending);
    errno = 0;
    assert(rp_l2tp_signal_event_take_with(NULL, SIGUSR1,
                                          scripted_sigprocmask, &script,
                                          &was_pending) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(rp_l2tp_signal_event_take_with(&pending, 0,
                                          scripted_sigprocmask, &script,
                                          &was_pending) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(rp_l2tp_signal_event_take_with(&pending, SIGUSR1, NULL,
                                          &script, &was_pending) == -1);
    assert(errno == EINVAL);
}

int
main(void)
{
    test_signal_arriving_during_restore_is_not_lost();
    test_new_signal_after_empty_snapshot_remains_pending();
    test_block_failure_preserves_pending_flag_and_output();
    test_restore_failure_requeues_captured_and_new_events();
    test_valid_signal_index_is_strictly_bounded();
    test_invalid_take_arguments_are_rejected();
    puts("rp-l2tp masked async signal snapshot policy: PASS");
    return 0;
}
