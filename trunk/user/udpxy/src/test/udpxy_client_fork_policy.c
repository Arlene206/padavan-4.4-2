/* GNU89 regression for all fork(2) outcomes in UDPXY client creation. */
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <sys/types.h>

#include "udpxy_client_fork_policy.h"

static void
test_fork_failure_is_not_a_parent(void)
{
    errno = 0;
    assert(udpxy_client_fork_classify((pid_t)-1, EAGAIN) ==
           UDPXY_CLIENT_FORK_FAILED);
    assert(errno == EAGAIN);

    errno = 0;
    assert(udpxy_client_fork_classify((pid_t)-1, 0) ==
           UDPXY_CLIENT_FORK_FAILED);
    assert(errno == EAGAIN);
}

static void
test_child_and_parent_roles_preserve_errno(void)
{
    errno = EBUSY;
    assert(udpxy_client_fork_classify((pid_t)0, EAGAIN) ==
           UDPXY_CLIENT_FORK_CHILD);
    assert(errno == EBUSY);

    errno = ENOSPC;
    assert(udpxy_client_fork_classify((pid_t)1234, EAGAIN) ==
           UDPXY_CLIENT_FORK_PARENT);
    assert(errno == ENOSPC);
}

static pid_t fake_kill_pid;
static int fake_kill_signal;
static int fake_kill_calls;
static int fake_kill_result;

static int
fake_kill(pid_t child_pid, int signal_number)
{
    fake_kill_pid = child_pid;
    fake_kill_signal = signal_number;
    ++fake_kill_calls;
    return fake_kill_result;
}

static void
reset_fake_kill(void)
{
    fake_kill_pid = 0;
    fake_kill_signal = 0;
    fake_kill_calls = 0;
    fake_kill_result = 0;
}

static void
test_unregistered_worker_is_terminated(void)
{
    reset_fake_kill();
    assert(udpxy_client_abort_unregistered((pid_t)1234, -1, fake_kill) == 0);
    assert(fake_kill_calls == 1);
    assert(fake_kill_pid == (pid_t)1234);
    assert(fake_kill_signal == SIGTERM);

    reset_fake_kill();
    assert(udpxy_client_abort_unregistered((pid_t)1234, 0, fake_kill) == 0);
    assert(fake_kill_calls == 0);
}

static void
test_unregistered_worker_cleanup_rejects_invalid_pid(void)
{
    reset_fake_kill();
    errno = 0;
    assert(udpxy_client_abort_unregistered((pid_t)-1, -1, fake_kill) == -1);
    assert(errno == EINVAL);
    assert(fake_kill_calls == 0);

    errno = 0;
    assert(udpxy_client_abort_unregistered((pid_t)1234, -1, NULL) == -1);
    assert(errno == EINVAL);
    assert(fake_kill_calls == 0);
}

int
main(void)
{
    test_fork_failure_is_not_a_parent();
    test_child_and_parent_roles_preserve_errno();
    test_unregistered_worker_is_terminated();
    test_unregistered_worker_cleanup_rejects_invalid_pid();
    puts("UDPXY client fork failure classification regression: PASS");
    return 0;
}
