#include <assert.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include "../udpxy_signal_mask_policy.h"
struct mask_script {
    sigset_t previous_mask, observed_mask;
    int observed_how, fail, failure_errno;
    unsigned int calls;
    int old_set_supplied;
};
static int
fake_sigprocmask(int how, const sigset_t *set, sigset_t *old_set, void *context)
{
    struct mask_script *script = (struct mask_script *)context;
    assert(script != NULL && set != NULL);
    script->calls++;
    script->observed_how = how;
    script->observed_mask = *set;
    script->old_set_supplied = old_set != NULL;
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
    assert(sigaddset(&script->previous_mask, SIGUSR1) == 0);
}
static void
test_block_forwards_all_managed_signals_and_saves_old_mask(void)
{
    struct mask_script script;
    sigset_t managed, previous;
    init_script(&script);
    assert(sigemptyset(&managed) == 0);
    assert(sigaddset(&managed, SIGINT) == 0);
    assert(sigaddset(&managed, SIGQUIT) == 0);
    assert(sigaddset(&managed, SIGCHLD) == 0);
    assert(sigaddset(&managed, SIGTERM) == 0);
    assert(udpxy_signal_mask_apply_with(SIG_BLOCK, &managed, &previous,
                                        fake_sigprocmask, &script) == 0);
    assert(script.calls == 1U && script.observed_how == SIG_BLOCK);
    assert(script.old_set_supplied == 1);
    assert(sigismember(&script.observed_mask, SIGINT) == 1);
    assert(sigismember(&script.observed_mask, SIGQUIT) == 1);
    assert(sigismember(&script.observed_mask, SIGCHLD) == 1);
    assert(sigismember(&script.observed_mask, SIGTERM) == 1);
    assert(sigismember(&previous, SIGUSR1) == 1);
}
static void
test_unblock_and_restore_are_forwarded(void)
{
    struct mask_script script;
    sigset_t managed;
    init_script(&script);
    assert(sigemptyset(&managed) == 0);
    assert(sigaddset(&managed, SIGTERM) == 0);
    assert(udpxy_signal_mask_apply_with(SIG_UNBLOCK, &managed, NULL,
                                        fake_sigprocmask, &script) == 0);
    assert(script.observed_how == SIG_UNBLOCK && !script.old_set_supplied);
    assert(udpxy_signal_mask_apply_with(SIG_SETMASK, &managed, NULL,
                                        fake_sigprocmask, &script) == 0);
    assert(script.observed_how == SIG_SETMASK && script.calls == 2U);
}
static void
test_hard_failure_preserves_errno(void)
{
    struct mask_script script;
    sigset_t managed;
    init_script(&script);
    assert(sigemptyset(&managed) == 0);
    script.fail = 1; script.failure_errno = EPERM; errno = 0;
    assert(udpxy_signal_mask_apply_with(SIG_BLOCK, &managed, NULL,
                                        fake_sigprocmask, &script) == -1);
    assert(errno == EPERM && script.calls == 1U);
}
static void
test_missing_errno_becomes_eio(void)
{
    struct mask_script script;
    sigset_t managed;
    init_script(&script);
    assert(sigemptyset(&managed) == 0);
    script.fail = 1; script.failure_errno = 0; errno = 0;
    assert(udpxy_signal_mask_apply_with(SIG_UNBLOCK, &managed, NULL,
                                        fake_sigprocmask, &script) == -1);
    assert(errno == EIO);
}
static void
test_invalid_arguments_fail_without_system_call(void)
{
    struct mask_script script;
    sigset_t managed;
    init_script(&script);
    assert(sigemptyset(&managed) == 0);
    errno = 0;
    assert(udpxy_signal_mask_apply_with(SIG_BLOCK, NULL, NULL,
                                        fake_sigprocmask, &script) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(udpxy_signal_mask_apply_with(SIG_BLOCK, &managed, NULL,
                                        NULL, &script) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(udpxy_signal_mask_apply_with(-1, &managed, NULL,
                                        fake_sigprocmask, &script) == -1);
    assert(errno == EINVAL && script.calls == 0U);
}
int
main(void)
{
    test_block_forwards_all_managed_signals_and_saves_old_mask();
    test_unblock_and_restore_are_forwarded();
    test_hard_failure_preserves_errno();
    test_missing_errno_becomes_eio();
    test_invalid_arguments_fail_without_system_call();
    puts("UDPXY signal-mask failure policy: PASS");
    return 0;
}
