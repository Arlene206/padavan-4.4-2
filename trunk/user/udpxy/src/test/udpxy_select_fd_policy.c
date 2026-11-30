/* GNU89 boundary regression for UDPXY select/pselect descriptor safety. */
#include <assert.h>
#include <limits.h>
#include <stdio.h>

#include "udpxy_select_fd_policy.h"
#include "udpxy_select_eintr_policy.h"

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


static void
test_select_eintr_retry_bound(void)
{
    unsigned int retries = 0;
    unsigned int i;

    for (i = 0; i < UDPXY_SELECT_EINTR_RETRY_LIMIT; ++i) {
        assert(udpxy_select_retry_on_error(EINTR, &retries));
        assert(retries == i + 1);
    }
    assert(retries == UDPXY_SELECT_EINTR_RETRY_LIMIT);
    assert(!udpxy_select_retry_on_error(EINTR, &retries));
    assert(retries == UDPXY_SELECT_EINTR_RETRY_LIMIT);

    assert(!udpxy_select_retry_on_error(EIO, &retries));
    assert(retries == 0);
    assert(udpxy_select_retry_on_error(EINTR, &retries));
    udpxy_select_retry_progress(&retries);
    assert(retries == 0);
    assert(udpxy_select_retry_on_error(EINTR, &retries));
    assert(!udpxy_select_retry_on_error(EINTR, NULL));
}

int
main(void)
{
    test_select_fd_boundaries();
    test_select_eintr_retry_bound();
    puts("UDPXY select descriptor boundary policy: PASS");
    puts("UDPXY select EINTR bounded retry policy: PASS");
    return 0;
}
