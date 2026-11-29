/* GNU89 regression tests for DHCP server select/self-pipe interruption. */
#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "udhcp_server_select_policy.h"

static void
test_only_interrupted_select_requests_a_fresh_wait(void)
{
    assert(udhcp_server_select_interrupted(-1, EINTR));
    assert(!udhcp_server_select_interrupted(-1, EIO));
    assert(!udhcp_server_select_interrupted(-1, 0));
    assert(!udhcp_server_select_interrupted(0, EINTR));
    assert(!udhcp_server_select_interrupted(1, EINTR));
}

int
main(void)
{
    test_only_interrupted_select_requests_a_fresh_wait();
    puts("DHCP server select interruption policy regression: PASS");
    return 0;
}
