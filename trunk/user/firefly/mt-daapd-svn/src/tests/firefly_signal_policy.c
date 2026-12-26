#include <assert.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>

#include "../firefly_signal_policy.h"

static int scripted_status;
static int scripted_calls;
static int observed_how;
static const sigset_t *observed_set;
static sigset_t *observed_old_set;

static int
scripted_sigmask(int how, const sigset_t *signal_set, sigset_t *old_set)
{
    ++scripted_calls;
    observed_how = how;
    observed_set = signal_set;
    observed_old_set = old_set;
    return scripted_status;
}

static void
reset_script(int status)
{
    scripted_status = status;
    scripted_calls = 0;
    observed_how = -1;
    observed_set = NULL;
    observed_old_set = NULL;
}

static void
test_signal_mask_success_preserves_errno(void)
{
    sigset_t signal_set;

    assert(sigemptyset(&signal_set) == 0);
    assert(sigaddset(&signal_set, SIGTERM) == 0);
    reset_script(0);
    errno = EBUSY;
    assert(firefly_signal_mask_block_with(&signal_set,
                                         scripted_sigmask) == 0);
    assert(errno == EBUSY);
    assert(scripted_calls == 1);
    assert(observed_how == SIG_BLOCK);
    assert(observed_set == &signal_set);
    assert(observed_old_set == NULL);
}

static void
test_signal_mask_uses_returned_error_number(void)
{
    sigset_t signal_set;

    assert(sigemptyset(&signal_set) == 0);
    reset_script(EINVAL);
    errno = EDOM;
    assert(firefly_signal_mask_block_with(&signal_set,
                                         scripted_sigmask) == -1);
    assert(errno == EINVAL);
    assert(scripted_calls == 1);

    reset_script(EPERM);
    errno = EAGAIN;
    assert(firefly_signal_mask_block_with(&signal_set,
                                         scripted_sigmask) == -1);
    assert(errno == EPERM);
}

static void
test_signal_mask_negative_status_fails_closed(void)
{
    sigset_t signal_set;

    assert(sigemptyset(&signal_set) == 0);
    reset_script(-1);
    errno = EDOM;
    assert(firefly_signal_mask_block_with(&signal_set,
                                         scripted_sigmask) == -1);
    assert(errno == EIO);
    assert(scripted_calls == 1);
}

static void
test_signal_mask_rejects_invalid_arguments(void)
{
    sigset_t signal_set;

    assert(sigemptyset(&signal_set) == 0);
    reset_script(0);
    errno = EDOM;
    assert(firefly_signal_mask_block_with(NULL, scripted_sigmask) == -1);
    assert(errno == EINVAL);
    assert(scripted_calls == 0);
    assert(firefly_signal_mask_block_with(&signal_set, NULL) == -1);
    assert(errno == EINVAL);
    assert(scripted_calls == 0);
}

int
main(void)
{
    test_signal_mask_success_preserves_errno();
    test_signal_mask_uses_returned_error_number();
    test_signal_mask_negative_status_fails_closed();
    test_signal_mask_rejects_invalid_arguments();
    puts("Firefly pthread signal-mask return-code regression: PASS");
    return 0;
}
