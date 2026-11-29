#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include "igmpproxy_select_fd_policy.h"
int
main(void)
{
    assert(!igmpproxy_select_fd_is_valid(-1));
    assert(igmpproxy_select_fd_is_valid(0));
    assert(igmpproxy_select_fd_is_valid(FD_SETSIZE - 1));
    assert(!igmpproxy_select_fd_is_valid(FD_SETSIZE));
    assert(!igmpproxy_select_fd_is_valid(FD_SETSIZE + 1));
    assert(!igmpproxy_select_fd_is_valid(INT_MAX));
    puts("IGMPproxy select descriptor boundary policy: PASS");
    return 0;
}
