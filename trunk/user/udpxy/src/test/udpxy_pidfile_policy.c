/* Keep fd 0 eligible for cleanup after a pid-file setup failure. */
#include <assert.h>
#include <stdio.h>

#include "udpxy_pidfile_policy.h"

int
main(void)
{
    assert(udpxy_pidfile_close_on_error(1, 0));
    assert(udpxy_pidfile_close_on_error(-1, 0));
    assert(udpxy_pidfile_close_on_error(1, 1));
    assert(!udpxy_pidfile_close_on_error(0, 0));
    assert(!udpxy_pidfile_close_on_error(1, -1));
    puts("UDPXY pid-file fd-zero cleanup policy: PASS");
    return 0;
}
