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

int
main(void)
{
    test_fork_failure_is_not_a_parent();
    test_child_and_parent_roles_preserve_errno();
    puts("UDPXY client fork failure classification regression: PASS");
    return 0;
}
