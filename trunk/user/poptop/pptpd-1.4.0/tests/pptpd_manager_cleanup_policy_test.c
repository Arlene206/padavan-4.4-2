#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include "../pptpd_manager_policy.h"

static void
test_manager_errors_return_to_daemon_cleanup(void)
{
    errno = 0;
    assert(pptpd_manager_error_status(EADDRINUSE) == -1);
    assert(errno == EADDRINUSE);
    errno = 0;
    assert(pptpd_manager_error_status(0) == -1);
    assert(errno == EIO);
    errno = 0;
    assert(pptpd_manager_error_status(EPERM) < 0);
    assert(errno == EPERM);
}
int
main(void)
{
    test_manager_errors_return_to_daemon_cleanup();
    puts("PoPToP manager errors return to top-level cleanup: PASS");
    return 0;
}
