#include <assert.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include "../../include/runsvdir_signal_policy.h"
struct mask_script { runsvdir_signal_flags *pending; int fail_block, fail_restore, inject_on_restore, blocked; unsigned int calls; };
static int scripted_sigprocmask(int how, const sigset_t *set, sigset_t *old_set, void *context)
{
    struct mask_script *s = (struct mask_script *)context;
    (void)set; assert(s != NULL); s->calls++;
    if (how == SIG_BLOCK) {
        if (s->fail_block) { errno = EACCES; return -1; }
        assert(s->blocked == 0);
        if (old_set) assert(sigemptyset(old_set) == 0);
        s->blocked = 1; return 0;
    }
    assert(how == SIG_SETMASK && s->blocked == 1);
    if (s->inject_on_restore) assert(runsvdir_record_signal_with(s->pending, SIGHUP) == 0);
    if (s->fail_restore) { errno = EPERM; return -1; }
    s->blocked = 0; return 0;
}
static void test_distinct_signals_accumulate_without_overwrite(void)
{
    runsvdir_signal_flags pending = 0; sigset_t handled; sig_atomic_t received = 0; struct mask_script s;
    memset(&s, 0, sizeof(s)); s.pending = &pending;
    assert(runsvdir_record_signal_with(&pending, SIGTERM) == 0);
    assert(runsvdir_record_signal_with(&pending, SIGHUP) == 0);
    assert(runsvdir_record_signal_with(&pending, SIGUSR1) == 0);
    assert(sigemptyset(&handled) == 0); assert(sigaddset(&handled, SIGTERM) == 0);
    assert(runsvdir_take_pending_signals_with(&pending, &handled, scripted_sigprocmask, &s, &received) == 0);
    assert(received == (RUNSVDIR_PENDING_SIGTERM | RUNSVDIR_PENDING_SIGHUP | RUNSVDIR_PENDING_SIGUSR1));
    assert(pending == 0 && s.calls == 2U && s.blocked == 0);
}
static void test_signal_after_restore_remains_pending(void)
{
    runsvdir_signal_flags pending = 0; sigset_t handled; sig_atomic_t received = 0; struct mask_script s;
    memset(&s, 0, sizeof(s)); s.pending = &pending; s.inject_on_restore = 1;
    assert(runsvdir_record_signal_with(&pending, SIGTERM) == 0); assert(sigemptyset(&handled) == 0);
    assert(runsvdir_take_pending_signals_with(&pending, &handled, scripted_sigprocmask, &s, &received) == 0);
    assert(received == RUNSVDIR_PENDING_SIGTERM && pending == RUNSVDIR_PENDING_SIGHUP);
}
static void test_block_failure_preserves_pending_signals(void)
{
    runsvdir_signal_flags pending = 0; sigset_t handled; sig_atomic_t received = 123; struct mask_script s;
    memset(&s, 0, sizeof(s)); s.pending = &pending; s.fail_block = 1;
    assert(runsvdir_record_signal_with(&pending, SIGTERM) == 0); assert(sigemptyset(&handled) == 0); errno = 0;
    assert(runsvdir_take_pending_signals_with(&pending, &handled, scripted_sigprocmask, &s, &received) == -1);
    assert(errno == EACCES && pending == RUNSVDIR_PENDING_SIGTERM && received == 123 && s.calls == 1U);
}
static void test_restore_failure_requeues_captured_signals(void)
{
    runsvdir_signal_flags pending = 0; sigset_t handled; sig_atomic_t received = 123; struct mask_script s;
    memset(&s, 0, sizeof(s)); s.pending = &pending; s.fail_restore = 1;
    assert(runsvdir_record_signal_with(&pending, SIGTERM) == 0); assert(sigemptyset(&handled) == 0); errno = 0;
    assert(runsvdir_take_pending_signals_with(&pending, &handled, scripted_sigprocmask, &s, &received) == -1);
    assert(errno == EPERM && pending == RUNSVDIR_PENDING_SIGTERM && received == 123 && s.calls == 2U);
}
static void test_newer_signal_survives_restore_failure(void)
{
    runsvdir_signal_flags pending = 0; sigset_t handled; sig_atomic_t received = 123; struct mask_script s;
    memset(&s, 0, sizeof(s)); s.pending = &pending; s.fail_restore = 1; s.inject_on_restore = 1;
    assert(runsvdir_record_signal_with(&pending, SIGTERM) == 0); assert(sigemptyset(&handled) == 0);
    assert(runsvdir_take_pending_signals_with(&pending, &handled, scripted_sigprocmask, &s, &received) == -1);
    assert(pending == (RUNSVDIR_PENDING_SIGTERM | RUNSVDIR_PENDING_SIGHUP));
}
static void test_invalid_signals_and_arguments_fail_closed(void)
{
    runsvdir_signal_flags pending = 0; sigset_t handled; sig_atomic_t received = 0;
    assert(sigemptyset(&handled) == 0); errno = 0;
    assert(runsvdir_record_signal_with(&pending, -1) == -1 && errno == EINVAL);
    assert(runsvdir_take_pending_signals_with(NULL, &handled, scripted_sigprocmask, NULL, &received) == -1 && errno == EINVAL);
    assert(runsvdir_take_pending_signals_with(&pending, &handled, NULL, NULL, &received) == -1 && errno == EINVAL);
}
int main(void)
{
    test_distinct_signals_accumulate_without_overwrite(); test_signal_after_restore_remains_pending();
    test_block_failure_preserves_pending_signals(); test_restore_failure_requeues_captured_signals();
    test_newer_signal_survives_restore_failure(); test_invalid_signals_and_arguments_fail_closed();
    puts("BusyBox runsvdir pending-signal snapshot regression: PASS"); return 0;
}
