/* GNU89 boundary regression for UDPXY select/pselect descriptor safety. */
#include <assert.h>
#include <limits.h>
#include <stdio.h>

#include "udpxy_select_fd_policy.h"

static void
test_select_fd_boundaries(void)
{
    assert(!udpxy_select_fd_is_valid(-1));
    assert(udpxy_select_fd_is_valid(0));
    assert(udpxy_select_fd_is_valid(1));
    assert(udpxy_select_fd_is_valid(FD_SETSIZE - 1));
    assert(!udpxy_select_fd_is_valid(FD_SETSIZE));
    assert(!udpxy_select_fd_is_valid(FD_SETSIZE + 1));
    assert(!udpxy_select_fd_is_valid(INT_MAX));
}

int
main(void)
{
    test_select_fd_boundaries();
    puts("UDPXY select descriptor boundary policy: PASS");
    return 0;
}
