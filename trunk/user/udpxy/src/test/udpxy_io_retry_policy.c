/* GNU89 boundary regression for bounded UDPXY utility I/O retries. */
#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "udpxy_io_retry_policy.h"

static void
test_consecutive_eintr_limit(void)
{
    unsigned int retries = 0;
    unsigned int i;

    for (i = 0; i < UDPXY_IO_EINTR_RETRY_LIMIT; ++i) {
        assert(udpxy_io_retry_on_error(EINTR, &retries));
        assert(retries == i + 1);
    }
    assert(retries == UDPXY_IO_EINTR_RETRY_LIMIT);
    assert(!udpxy_io_retry_on_error(EINTR, &retries));
    assert(retries == UDPXY_IO_EINTR_RETRY_LIMIT);
}

static void
test_progress_and_non_eintr_reset(void)
{
    unsigned int retries = UDPXY_IO_EINTR_RETRY_LIMIT;
    assert(!udpxy_io_retry_on_error(EIO, &retries));
    assert(retries == 0);
    assert(udpxy_io_retry_on_error(EINTR, &retries));
    assert(retries == 1);
    udpxy_io_retry_progress(&retries);
    assert(retries == 0);
    assert(udpxy_io_retry_on_error(EINTR, &retries));
    assert(retries == 1);
    assert(!udpxy_io_retry_on_error(EINTR, NULL));
}

int
main(void)
{
    test_consecutive_eintr_limit();
    test_progress_and_non_eintr_reset();
    puts("UDPXY utility I/O bounded EINTR retry policy: PASS");
    return 0;
}
